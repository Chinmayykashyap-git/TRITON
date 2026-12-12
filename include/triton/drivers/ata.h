#ifndef TRITON_DRIVERS_ATA_H
#define TRITON_DRIVERS_ATA_H

#include <triton/common/types.h>
#include <triton/hal/port.h>

namespace triton {
namespace drivers {

class AdvancedTechnologyAttachment {
public:
    static constexpr uint16_t SECTOR_SIZE = 512;

    AdvancedTechnologyAttachment(bool master, uint16_t port_base);
    ~AdvancedTechnologyAttachment();

    bool Identify();
    bool Read28(uint32_t sector, uint8_t* buffer, size_t count);
    bool Write28(uint32_t sector, const uint8_t* data, size_t count);
    bool Flush();

    bool IsPresent() const { return present_; }

private:
    bool WaitReady(uint32_t timeout = 100000);

    bool master_;
    bool present_;

    hal::Port16Bit data_port_;
    hal::Port8Bit  error_port_;
    hal::Port8Bit  sector_count_port_;
    hal::Port8Bit  lba_low_port_;
    hal::Port8Bit  lba_mid_port_;
    hal::Port8Bit  lba_hi_port_;
    hal::Port8Bit  device_port_;
    hal::Port8Bit  command_port_;
    hal::Port8Bit  control_port_;
};

} // namespace drivers
} // namespace triton

#endif // TRITON_DRIVERS_ATA_H
