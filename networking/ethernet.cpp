#include <triton/networking/ethernet.h>
#include <triton/memory/heap.h>
#include <triton/common/string.h>

namespace triton {
namespace networking {

EtherFrameHandler::EtherFrameHandler(EtherFrameProvider* backend, uint16_t ether_type)
    : backend_(backend),
      ether_type_be_(Swap16(ether_type))
{
    if (backend_) {
        for (size_t i = 0; i < EtherFrameProvider::MAX_HANDLERS; ++i) {
            if (backend_->handlers_[i].handler == nullptr) {
                backend_->handlers_[i].ether_type_be = ether_type_be_;
                backend_->handlers_[i].handler = this;
                break;
            }
        }
    }
}

EtherFrameHandler::~EtherFrameHandler() {
    if (backend_) {
        for (size_t i = 0; i < EtherFrameProvider::MAX_HANDLERS; ++i) {
            if (backend_->handlers_[i].handler == this) {
                backend_->handlers_[i].handler = nullptr;
                backend_->handlers_[i].ether_type_be = 0;
            }
        }
    }
}

bool EtherFrameHandler::OnEtherFrameReceived(uint8_t*, uint32_t) {
    return false;
}

void EtherFrameHandler::Send(uint64_t dst_mac_be, uint8_t* data, uint32_t size) {
    if (backend_) {
        backend_->Send(dst_mac_be, ether_type_be_, data, size);
    }
}

uint32_t EtherFrameHandler::GetIpAddress() const {
    return backend_ ? backend_->GetIpAddress() : 0;
}

EtherFrameProvider::EtherFrameProvider(drivers::AmdAm79c973* backend)
    : drivers::RawDataHandler(backend)
{
    for (size_t i = 0; i < MAX_HANDLERS; ++i) {
        handlers_[i].ether_type_be = 0;
        handlers_[i].handler = nullptr;
    }
}

EtherFrameProvider::~EtherFrameProvider() {}

bool EtherFrameProvider::OnRawDataReceived(uint8_t* buffer, uint32_t size) {
    if (!buffer || size < sizeof(EtherFrameHeader)) {
        return false;
    }

    EtherFrameHeader* frame = reinterpret_cast<EtherFrameHeader*>(buffer);
    bool send_back = false;

    const uint64_t my_mac = GetMacAddress();
    const uint64_t broadcast = 0xFFFFFFFFFFFFULL;
    if (frame->dst_mac_be == broadcast || frame->dst_mac_be == my_mac) {
        for (size_t i = 0; i < MAX_HANDLERS; ++i) {
            if (handlers_[i].handler != nullptr &&
                handlers_[i].ether_type_be == frame->ether_type_be) {
                send_back = handlers_[i].handler->OnEtherFrameReceived(
                    buffer + sizeof(EtherFrameHeader),
                    size - sizeof(EtherFrameHeader));
                break;
            }
        }
    }

    if (send_back) {
        frame->dst_mac_be = frame->src_mac_be;
        frame->src_mac_be = my_mac;
    }
    return send_back;
}

void EtherFrameProvider::Send(uint64_t dst_mac_be, uint16_t ether_type_be,
                              uint8_t* buffer, uint32_t size)
{
    if (!buffer || size > 1500) return;

    uint8_t* frame_buf = static_cast<uint8_t*>(
        memory::kmalloc(sizeof(EtherFrameHeader) + size));
    if (!frame_buf) return;

    EtherFrameHeader* frame = reinterpret_cast<EtherFrameHeader*>(frame_buf);
    frame->dst_mac_be    = dst_mac_be;
    frame->src_mac_be    = GetMacAddress();
    frame->ether_type_be = ether_type_be;

    memcpy(frame_buf + sizeof(EtherFrameHeader), buffer, size);
    drivers::RawDataHandler::Send(frame_buf, sizeof(EtherFrameHeader) + size);
    memory::kfree(frame_buf);
}

uint64_t EtherFrameProvider::GetMacAddress() const {
    return backend_ ? backend_->GetMacAddress() : 0;
}

uint32_t EtherFrameProvider::GetIpAddress() const {
    return backend_ ? backend_->GetIpAddress() : 0;
}

} // namespace networking
} // namespace triton
