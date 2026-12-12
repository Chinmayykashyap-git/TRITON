#include <triton/drivers/ata.h>

namespace triton {
namespace drivers {

AdvancedTechnologyAttachment::AdvancedTechnologyAttachment(bool master, uint16_t port_base)
    : master_(master),
      present_(false),
      data_port_(port_base),
      error_port_(static_cast<uint16_t>(port_base + 0x1)),
      sector_count_port_(static_cast<uint16_t>(port_base + 0x2)),
      lba_low_port_(static_cast<uint16_t>(port_base + 0x3)),
      lba_mid_port_(static_cast<uint16_t>(port_base + 0x4)),
      lba_hi_port_(static_cast<uint16_t>(port_base + 0x5)),
      device_port_(static_cast<uint16_t>(port_base + 0x6)),
      command_port_(static_cast<uint16_t>(port_base + 0x7)),
      control_port_(static_cast<uint16_t>(port_base + 0x206))
{}

AdvancedTechnologyAttachment::~AdvancedTechnologyAttachment() {}

bool AdvancedTechnologyAttachment::WaitReady(uint32_t timeout) {
    for (uint32_t i = 0; i < timeout; ++i) {
        uint8_t status = command_port_.Read();
        if (status & 0x01) { // ERR bit
            return false;
        }
        if (!(status & 0x80)) { // BSY cleared
            return true;
        }
    }
    return false;
}

bool AdvancedTechnologyAttachment::Identify() {
    device_port_.Write(master_ ? 0xA0 : 0xB0);
    control_port_.Write(0);

    device_port_.Write(0xA0);
    uint8_t status = command_port_.Read();
    if (status == 0xFF) {
        present_ = false;
        return false;
    }

    device_port_.Write(master_ ? 0xA0 : 0xB0);
    sector_count_port_.Write(0);
    lba_low_port_.Write(0);
    lba_mid_port_.Write(0);
    lba_hi_port_.Write(0);
    command_port_.Write(0xEC); // IDENTIFY

    status = command_port_.Read();
    if (status == 0x00) {
        present_ = false;
        return false;
    }

    if (!WaitReady()) {
        present_ = false;
        return false;
    }

    // Drain 256 words of IDENTIFY data
    for (int i = 0; i < 256; ++i) {
        data_port_.Read();
    }

    present_ = true;
    return true;
}

bool AdvancedTechnologyAttachment::Read28(uint32_t sector, uint8_t* buffer, size_t count) {
    if (!buffer || count == 0 || count > SECTOR_SIZE) return false;
    if (sector & 0xF0000000U) return false; // 28-bit LBA limit

    device_port_.Write(static_cast<uint8_t>((master_ ? 0xE0 : 0xF0) | ((sector & 0x0F000000U) >> 24)));
    error_port_.Write(0);
    sector_count_port_.Write(1);
    lba_low_port_.Write(static_cast<uint8_t>(sector & 0xFF));
    lba_mid_port_.Write(static_cast<uint8_t>((sector >> 8) & 0xFF));
    lba_hi_port_.Write(static_cast<uint8_t>((sector >> 16) & 0xFF));
    command_port_.Write(0x20); // READ SECTORS

    if (!WaitReady()) {
        return false;
    }

    for (size_t i = 0; i < count; i += 2) {
        uint16_t word = data_port_.Read();
        buffer[i] = static_cast<uint8_t>(word & 0xFF);
        if (i + 1 < count) {
            buffer[i + 1] = static_cast<uint8_t>((word >> 8) & 0xFF);
        }
    }

    // Drain remaining words of the 512-byte sector
    for (size_t i = count + (count % 2); i < SECTOR_SIZE; i += 2) {
        data_port_.Read();
    }
    return true;
}

bool AdvancedTechnologyAttachment::Write28(uint32_t sector, const uint8_t* data, size_t count) {
    if (!data || count == 0 || count > SECTOR_SIZE) return false;
    if (sector & 0xF0000000U) return false;

    device_port_.Write(static_cast<uint8_t>((master_ ? 0xE0 : 0xF0) | ((sector & 0x0F000000U) >> 24)));
    error_port_.Write(0);
    sector_count_port_.Write(1);
    lba_low_port_.Write(static_cast<uint8_t>(sector & 0xFF));
    lba_mid_port_.Write(static_cast<uint8_t>((sector >> 8) & 0xFF));
    lba_hi_port_.Write(static_cast<uint8_t>((sector >> 16) & 0xFF));
    command_port_.Write(0x30); // WRITE SECTORS

    for (size_t i = 0; i < count; i += 2) {
        uint16_t word = data[i];
        if (i + 1 < count) {
            word |= static_cast<uint16_t>(data[i + 1]) << 8;
        }
        data_port_.Write(word);
    }

    for (size_t i = count + (count % 2); i < SECTOR_SIZE; i += 2) {
        data_port_.Write(0x0000);
    }

    return Flush();
}

bool AdvancedTechnologyAttachment::Flush() {
    device_port_.Write(master_ ? 0xE0 : 0xF0);
    command_port_.Write(0xE7); // CACHE FLUSH
    return WaitReady();
}

} // namespace drivers
} // namespace triton
