#ifndef TRITON_FILESYSTEM_FAT32_H
#define TRITON_FILESYSTEM_FAT32_H

#include <triton/common/types.h>
#include <triton/drivers/ata.h>

namespace triton {
namespace filesystem {

struct BiosParameterBlock32 {
    uint8_t  jump[3];
    uint8_t  soft_name[8];
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t  fat_copies;
    uint16_t root_dir_entries;
    uint16_t total_sectors;
    uint8_t  media_type;
    uint16_t fat_sector_count;
    uint16_t sectors_per_track;
    uint16_t head_count;
    uint32_t hidden_sectors;
    uint32_t total_sector_count;

    uint32_t table_size;
    uint16_t ext_flags;
    uint16_t fat_version;
    uint32_t root_cluster;
    uint16_t fat_info;
    uint16_t backup_sector;
    uint8_t  reserved0[12];
    uint8_t  drive_number;
    uint8_t  reserved;
    uint8_t  boot_signature;
    uint32_t volume_id;
    uint8_t  volume_label[11];
    uint8_t  fat_type_label[8];
} __attribute__((packed));

struct DirectoryEntryFat32 {
    uint8_t  name[8];
    uint8_t  ext[3];
    uint8_t  attributes;
    uint8_t  reserved;
    uint8_t  c_time_tenth;
    uint16_t c_time;
    uint16_t c_date;
    uint16_t a_time;
    uint16_t first_cluster_hi;
    uint16_t w_time;
    uint16_t w_date;
    uint16_t first_cluster_lo;
    uint32_t size;
} __attribute__((packed));

static_assert(sizeof(BiosParameterBlock32) == 90, "FAT32 BPB must be 90 bytes");
static_assert(sizeof(DirectoryEntryFat32) == 32, "FAT32 DirectoryEntry must be 32 bytes");

class Fat32FileSystem {
public:
    Fat32FileSystem();

    bool Mount(drivers::AdvancedTechnologyAttachment* disk, uint32_t partition_offset);
    bool ParseBpb(const uint8_t* sector_buf, size_t len, uint32_t partition_offset);
    bool IsMounted() const { return mounted_; }

    void ListRootDirectory();
    bool FindFile(const char* name_8_3, DirectoryEntryFat32& out_entry);
    size_t ReadFile(const DirectoryEntryFat32& entry, uint8_t* out_buffer, size_t max_bytes);

    uint32_t FirstClusterOf(const DirectoryEntryFat32& entry) const;
    uint32_t ClusterToLba(uint32_t cluster) const;

private:
    uint32_t NextCluster(uint32_t cluster);

    drivers::AdvancedTechnologyAttachment* disk_;
    BiosParameterBlock32 bpb_;
    uint32_t partition_offset_;
    uint32_t fat_start_;
    uint32_t data_start_;
    uint32_t root_start_;
    bool mounted_;
};

} // namespace filesystem
} // namespace triton

#endif // TRITON_FILESYSTEM_FAT32_H
