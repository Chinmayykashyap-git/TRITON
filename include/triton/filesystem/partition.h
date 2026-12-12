#ifndef TRITON_FILESYSTEM_PARTITION_H
#define TRITON_FILESYSTEM_PARTITION_H

#include <triton/common/types.h>
#include <triton/drivers/ata.h>

namespace triton {
namespace filesystem {

struct PartitionTableEntry {
    uint8_t  bootable;
    uint8_t  start_head;
    uint8_t  start_sector : 6;
    uint16_t start_cylinder : 10;
    uint8_t  partition_id;
    uint8_t  end_head;
    uint8_t  end_sector : 6;
    uint16_t end_cylinder : 10;
    uint32_t start_lba;
    uint32_t length;
} __attribute__((packed));

struct MasterBootRecord {
    uint8_t             bootloader[440];
    uint32_t            signature;
    uint16_t            unused;
    PartitionTableEntry primary_partition[4];
    uint16_t            magic_number;
} __attribute__((packed));

static_assert(sizeof(PartitionTableEntry) == 16, "MBR PartitionTableEntry must be 16 bytes");
static_assert(sizeof(MasterBootRecord) == 512, "MasterBootRecord must be 512 bytes");

class MbrParser {
public:
    static constexpr uint16_t MBR_MAGIC = 0xAA55;

    static bool ParseFromBuffer(const uint8_t* sector_buf, size_t len, MasterBootRecord& out_mbr);
    static bool ReadPartitions(drivers::AdvancedTechnologyAttachment* disk, MasterBootRecord& out_mbr);
};

} // namespace filesystem
} // namespace triton

#endif // TRITON_FILESYSTEM_PARTITION_H
