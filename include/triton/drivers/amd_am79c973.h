#ifndef TRITON_DRIVERS_AMD_AM79C973_H
#define TRITON_DRIVERS_AMD_AM79C973_H

#include <triton/common/types.h>
#include <triton/drivers/driver.h>
#include <triton/drivers/pci.h>
#include <triton/hal/port.h>
#include <triton/interrupts/interrupts.h>

namespace triton {
namespace drivers {

class AmdAm79c973;

class RawDataHandler {
public:
    explicit RawDataHandler(AmdAm79c973* backend);
    virtual ~RawDataHandler();

    virtual bool OnRawDataReceived(uint8_t* buffer, uint32_t size);
    void Send(uint8_t* buffer, uint32_t size);

protected:
    AmdAm79c973* backend_;
};

class AmdAm79c973 : public Driver, public interrupts::InterruptHandler {
    struct InitializationBlock {
        uint16_t mode;
        unsigned reserved1 : 4;
        unsigned num_send_buffers : 4;
        unsigned reserved2 : 4;
        unsigned num_recv_buffers : 4;
        uint64_t physical_address : 48;
        uint16_t reserved3;
        uint64_t logical_address;
        uint32_t recv_buffer_descr_address;
        uint32_t send_buffer_descr_address;
    } __attribute__((packed));

    struct BufferDescriptor {
        uint32_t address;
        uint32_t flags;
        uint32_t flags2;
        uint32_t avail;
    } __attribute__((packed));

public:
    AmdAm79c973(PeripheralComponentInterconnectDeviceDescriptor* dev,
                interrupts::InterruptManager* interrupts);
    ~AmdAm79c973() override;

    void Activate() override;
    int  Reset() override;
    uint32_t HandleInterrupt(uint32_t esp) override;

    void Send(uint8_t* buffer, int count);
    void Receive();

    void SetHandler(RawDataHandler* handler) { handler_ = handler; }
    uint64_t GetMacAddress() const;
    void SetIpAddress(uint32_t ip);
    uint32_t GetIpAddress() const;

private:
    hal::Port16Bit mac_address0_port_;
    hal::Port16Bit mac_address2_port_;
    hal::Port16Bit mac_address4_port_;
    hal::Port16Bit register_data_port_;
    hal::Port16Bit register_address_port_;
    hal::Port16Bit reset_port_;
    hal::Port16Bit bus_control_register_data_port_;

    InitializationBlock init_block_;

    BufferDescriptor* send_buffer_descr_;
    uint8_t send_buffer_descr_memory_[2048 + 15];
    uint8_t send_buffers_[8][2048 + 15];
    uint8_t current_send_buffer_;

    BufferDescriptor* recv_buffer_descr_;
    uint8_t recv_buffer_descr_memory_[2048 + 15];
    uint8_t recv_buffers_[8][2048 + 15];
    uint8_t current_recv_buffer_;

    RawDataHandler* handler_;
};

} // namespace drivers
} // namespace triton

#endif // TRITON_DRIVERS_AMD_AM79C973_H
