#include <triton/filesystem/partition.h>
#include <triton/common/string.h>

namespace triton {
namespace filesystem {

bool MbrParser::ParseFromBuffer(const uint8_t* sector_buf, size_t len, MasterBootRecord& out_mbr) {
    if (!sector_buf || len < sizeof(MasterBootRecord)) {
        return false;
    }

    memcpy(&out_mbr, sector_buf, sizeof(MasterBootRecord));
    if (out_mbr.magic_number != MBR_MAGIC) {
        return false;
    }

    // Validate partition bounds against 28-bit LBA overflow
    for (int i = 0; i < 4; ++i) {
        const PartitionTableEntry& p = out_mbr.primary_partition[i];
        if (p.partition_id != 0) {
            if (p.start_lba == 0 || p.length == 0) {
                return false;
            }
            if (p.start_lba + p.length < p.start_lba) {
                return false; // Overflow
            }
        }
    }
    return true;
}

bool MbrParser::ReadPartitions(drivers::AdvancedTechnologyAttachment* disk,
                               MasterBootRecord& out_mbr)
{
    if (!disk) return false;
    uint8_t sector0[512];
    if (!disk->Read28(0, sector0, sizeof(sector0))) {
        return false;
    }
    return ParseFromBuffer(sector0, sizeof(sector0), out_mbr);
}

} // namespace filesystem
} // namespace triton
