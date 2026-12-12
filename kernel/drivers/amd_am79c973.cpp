#include <triton/drivers/amd_am79c973.h>
#include <triton/core/console.h>

namespace triton {
namespace drivers {

RawDataHandler::RawDataHandler(AmdAm79c973* backend) : backend_(backend) {
    if (backend_) {
        backend_->SetHandler(this);
    }
}

RawDataHandler::~RawDataHandler() {
    if (backend_) {
        backend_->SetHandler(nullptr);
    }
}

bool RawDataHandler::OnRawDataReceived(uint8_t*, uint32_t) {
    return false;
}

void RawDataHandler::Send(uint8_t* buffer, uint32_t size) {
    if (backend_) {
        backend_->Send(buffer, static_cast<int>(size));
    }
}

AmdAm79c973::AmdAm79c973(PeripheralComponentInterconnectDeviceDescriptor* dev,
                         interrupts::InterruptManager* interrupts)
    : Driver(),
      interrupts::InterruptHandler(
          interrupts,
          static_cast<uint8_t>(dev->interrupt + interrupts->HardwareInterruptOffset())),
      mac_address0_port_(static_cast<uint16_t>(dev->port_base)),
      mac_address2_port_(static_cast<uint16_t>(dev->port_base + 0x02)),
      mac_address4_port_(static_cast<uint16_t>(dev->port_base + 0x04)),
      register_data_port_(static_cast<uint16_t>(dev->port_base + 0x10)),
      register_address_port_(static_cast<uint16_t>(dev->port_base + 0x12)),
      reset_port_(static_cast<uint16_t>(dev->port_base + 0x14)),
      bus_control_register_data_port_(static_cast<uint16_t>(dev->port_base + 0x16)),
      current_send_buffer_(0),
      current_recv_buffer_(0),
      handler_(nullptr)
{
    uint64_t mac0 = mac_address0_port_.Read() % 256;
    uint64_t mac1 = mac_address0_port_.Read() / 256;
    uint64_t mac2 = mac_address2_port_.Read() % 256;
    uint64_t mac3 = mac_address2_port_.Read() / 256;
    uint64_t mac4 = mac_address4_port_.Read() % 256;
    uint64_t mac5 = mac_address4_port_.Read() / 256;

    uint64_t mac = (mac5 << 40) | (mac4 << 32) | (mac3 << 24) |
                   (mac2 << 16) | (mac1 << 8)  | mac0;

    // Switch to 32-bit mode
    register_address_port_.Write(20);
    bus_control_register_data_port_.Write(0x102);

    // STOP reset
    register_address_port_.Write(0);
    register_data_port_.Write(0x04);

    // Initialize InitializationBlock
    init_block_.mode             = 0x0000;
    init_block_.reserved1        = 0;
    init_block_.num_send_buffers = 3; // 2^3 = 8
    init_block_.reserved2        = 0;
    init_block_.num_recv_buffers = 3; // 2^3 = 8
    init_block_.physical_address = mac;
    init_block_.reserved3        = 0;
    init_block_.logical_address  = 0;

    send_buffer_descr_ = reinterpret_cast<BufferDescriptor*>(
        (reinterpret_cast<uintptr_t>(&send_buffer_descr_memory_[0]) + 15) & ~0xFU);
    init_block_.send_buffer_descr_address = reinterpret_cast<uint32_t>(send_buffer_descr_);

    recv_buffer_descr_ = reinterpret_cast<BufferDescriptor*>(
        (reinterpret_cast<uintptr_t>(&recv_buffer_descr_memory_[0]) + 15) & ~0xFU);
    init_block_.recv_buffer_descr_address = reinterpret_cast<uint32_t>(recv_buffer_descr_);

    for (uint8_t i = 0; i < 8; ++i) {
        send_buffer_descr_[i].address =
            (reinterpret_cast<uint32_t>(&send_buffers_[i][0]) + 15) & ~0xFU;
        send_buffer_descr_[i].flags  = 0x7FF | 0xF000;
        send_buffer_descr_[i].flags2 = 0;
        send_buffer_descr_[i].avail  = 0;

        recv_buffer_descr_[i].address =
            (reinterpret_cast<uint32_t>(&recv_buffers_[i][0]) + 15) & ~0xFU;
        recv_buffer_descr_[i].flags  = 0xF7FF | 0x80000000U;
        recv_buffer_descr_[i].flags2 = 0;
        recv_buffer_descr_[i].avail  = 0;
    }

    uint32_t init_addr = reinterpret_cast<uint32_t>(&init_block_);
    register_address_port_.Write(1);
    register_data_port_.Write(static_cast<uint16_t>(init_addr & 0xFFFF));
    register_address_port_.Write(2);
    register_data_port_.Write(static_cast<uint16_t>((init_addr >> 16) & 0xFFFF));
}

AmdAm79c973::~AmdAm79c973() {}

void AmdAm79c973::Activate() {
    register_address_port_.Write(0);
    register_data_port_.Write(0x41); // INIT + IENA

    register_address_port_.Write(4);
    uint32_t temp = register_data_port_.Read();
    register_address_port_.Write(4);
    register_data_port_.Write(static_cast<uint16_t>(temp | 0xC00));

    register_address_port_.Write(0);
    register_data_port_.Write(0x42); // STRT + IENA
}

int AmdAm79c973::Reset() {
    reset_port_.Read();
    reset_port_.Write(0);
    return 10;
}

uint32_t AmdAm79c973::HandleInterrupt(uint32_t esp) {
    register_address_port_.Write(0);
    uint32_t temp = register_data_port_.Read();

    if ((temp & 0x8000) == 0x8000) core::kprint("[NIC] Error\n");
    if ((temp & 0x2000) == 0x2000) core::kprint("[NIC] Collision Error\n");
    if ((temp & 0x1000) == 0x1000) core::kprint("[NIC] Missed Frame\n");
    if ((temp & 0x0800) == 0x0800) core::kprint("[NIC] Memory Error\n");
    if ((temp & 0x0400) == 0x0400) Receive();
    if ((temp & 0x0200) == 0x0200) { /* Packet sent */ }

    // Acknowledge interrupt flags
    register_address_port_.Write(0);
    register_data_port_.Write(static_cast<uint16_t>(temp));

    return esp;
}

void AmdAm79c973::Send(uint8_t* buffer, int count) {
    if (!buffer || count <= 0) return;

    int send_descr = current_send_buffer_;
    current_send_buffer_ = static_cast<uint8_t>((current_send_buffer_ + 1) % 8);

    if (count > 1518) {
        count = 1518;
    }

    uint8_t* dst = reinterpret_cast<uint8_t*>(send_buffer_descr_[send_descr].address);
    for (int i = 0; i < count; ++i) {
        dst[i] = buffer[i];
    }

    send_buffer_descr_[send_descr].avail  = 0;
    send_buffer_descr_[send_descr].flags2 = 0;
    send_buffer_descr_[send_descr].flags  = 0x8300F000U | (static_cast<uint16_t>((-count) & 0xFFF));

    register_address_port_.Write(0);
    register_data_port_.Write(0x48); // TDMD + IENA
}

void AmdAm79c973::Receive() {
    for (; (recv_buffer_descr_[current_recv_buffer_].flags & 0x80000000U) == 0;
         current_recv_buffer_ = static_cast<uint8_t>((current_recv_buffer_ + 1) % 8)) {
        if (!(recv_buffer_descr_[current_recv_buffer_].flags & 0x40000000U) &&
            (recv_buffer_descr_[current_recv_buffer_].flags & 0x03000000U) == 0x03000000U) {
            uint32_t size = recv_buffer_descr_[current_recv_buffer_].flags & 0xFFF;
            if (size > 64) {
                size -= 4; // Strip Ethernet FCS
            }
            uint8_t* buffer = reinterpret_cast<uint8_t*>(
                recv_buffer_descr_[current_recv_buffer_].address);

            if (handler_ != nullptr) {
                if (handler_->OnRawDataReceived(buffer, size)) {
                    Send(buffer, static_cast<int>(size));
                }
            }
        }

        recv_buffer_descr_[current_recv_buffer_].flags2 = 0;
        recv_buffer_descr_[current_recv_buffer_].flags  = 0x8000F7FFU;
    }
}

uint64_t AmdAm79c973::GetMacAddress() const {
    return init_block_.physical_address;
}

void AmdAm79c973::SetIpAddress(uint32_t ip) {
    init_block_.logical_address = ip;
}

uint32_t AmdAm79c973::GetIpAddress() const {
    return static_cast<uint32_t>(init_block_.logical_address);
}

} // namespace drivers
} // namespace triton
