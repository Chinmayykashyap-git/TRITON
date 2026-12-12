#include <triton/filesystem/fat32.h>
#include <triton/common/string.h>
#include <triton/core/console.h>

namespace triton {
namespace filesystem {

Fat32FileSystem::Fat32FileSystem()
    : disk_(nullptr),
      partition_offset_(0),
      fat_start_(0),
      data_start_(0),
      root_start_(0),
      mounted_(false)
{
    memset(&bpb_, 0, sizeof(bpb_));
}

bool Fat32FileSystem::ParseBpb(const uint8_t* sector_buf, size_t len, uint32_t partition_offset) {
    if (!sector_buf || len < 512) return false;
    if (sector_buf[510] != 0x55 || sector_buf[511] != 0xAA) return false;

    memcpy(&bpb_, sector_buf, sizeof(BiosParameterBlock32));
    if (bpb_.bytes_per_sector != 512 || bpb_.sectors_per_cluster == 0 ||
        bpb_.fat_copies == 0 || bpb_.table_size == 0 || bpb_.root_cluster < 2) {
        return false;
    }

    partition_offset_ = partition_offset;
    fat_start_  = partition_offset + bpb_.reserved_sectors;
    data_start_ = fat_start_ + bpb_.table_size * bpb_.fat_copies;
    root_start_ = data_start_ + bpb_.sectors_per_cluster * (bpb_.root_cluster - 2);
    return true;
}

bool Fat32FileSystem::Mount(drivers::AdvancedTechnologyAttachment* disk, uint32_t partition_offset) {
    if (!disk) return false;
    uint8_t sector[512];
    if (!disk->Read28(partition_offset, sector, sizeof(sector))) {
        return false;
    }
    if (!ParseBpb(sector, sizeof(sector), partition_offset)) {
        return false;
    }
    disk_ = disk;
    mounted_ = true;
    return true;
}

uint32_t Fat32FileSystem::FirstClusterOf(const DirectoryEntryFat32& entry) const {
    return (static_cast<uint32_t>(entry.first_cluster_hi) << 16) | entry.first_cluster_lo;
}

uint32_t Fat32FileSystem::ClusterToLba(uint32_t cluster) const {
    return data_start_ + bpb_.sectors_per_cluster * (cluster - 2);
}

uint32_t Fat32FileSystem::NextCluster(uint32_t cluster) {
    if (!disk_) return 0x0FFFFFF8U;
    uint32_t fat_offset = cluster * 4;
    uint32_t fat_sector = fat_start_ + (fat_offset / 512);
    uint32_t ent_offset = fat_offset % 512;

    uint8_t buf[512];
    if (!disk_->Read28(fat_sector, buf, sizeof(buf))) {
        return 0x0FFFFFF8U;
    }
    uint32_t val = *reinterpret_cast<uint32_t*>(&buf[ent_offset]);
    return val & 0x0FFFFFFFU;
}

void Fat32FileSystem::ListRootDirectory() {
    if (!mounted_ || !disk_) return;

    DirectoryEntryFat32 entries[16];
    if (!disk_->Read28(root_start_, reinterpret_cast<uint8_t*>(entries), sizeof(entries))) {
        return;
    }

    for (int i = 0; i < 16; ++i) {
        if (entries[i].name[0] == 0x00) break;
        if (entries[i].name[0] == 0xE5) continue;      // Deleted
        if ((entries[i].attributes & 0x0F) == 0x0F) continue; // Long File Name entry

        char name_buf[13];
        memcpy(name_buf, entries[i].name, 8);
        name_buf[8] = '.';
        memcpy(name_buf + 9, entries[i].ext, 3);
        name_buf[12] = '\0';

        core::kprint("[FAT32] ");
        core::kprint(name_buf);
        core::kprint(" (");
        core::kprint_dec(static_cast<int32_t>(entries[i].size));
        core::kprint(" bytes)\n");
    }
}

bool Fat32FileSystem::FindFile(const char* name_8_3, DirectoryEntryFat32& out_entry) {
    if (!mounted_ || !disk_ || !name_8_3) return false;

    DirectoryEntryFat32 entries[16];
    if (!disk_->Read28(root_start_, reinterpret_cast<uint8_t*>(entries), sizeof(entries))) {
        return false;
    }

    for (int i = 0; i < 16; ++i) {
        if (entries[i].name[0] == 0x00) break;
        if (entries[i].name[0] == 0xE5) continue;
        if ((entries[i].attributes & 0x0F) == 0x0F) continue;

        char formatted[12];
        memcpy(formatted, entries[i].name, 8);
        memcpy(formatted + 8, entries[i].ext, 3);
        formatted[11] = '\0';

        if (strncmp(formatted, name_8_3, 11) == 0) {
            out_entry = entries[i];
            return true;
        }
    }
    return false;
}

size_t Fat32FileSystem::ReadFile(const DirectoryEntryFat32& entry,
                                 uint8_t* out_buffer, size_t max_bytes)
{
    if (!mounted_ || !disk_ || !out_buffer || max_bytes == 0) return 0;

    size_t remaining = (entry.size < max_bytes) ? entry.size : max_bytes;
    size_t total_read = 0;
    uint32_t cluster = FirstClusterOf(entry);

    uint8_t sector_buf[512];
    while (remaining > 0 && cluster >= 2 && cluster < 0x0FFFFFF8U) {
        uint32_t lba = ClusterToLba(cluster);
        for (uint8_t s = 0; s < bpb_.sectors_per_cluster && remaining > 0; ++s) {
            if (!disk_->Read28(lba + s, sector_buf, sizeof(sector_buf))) {
                return total_read;
            }
            size_t to_copy = (remaining < 512) ? remaining : 512;
            memcpy(out_buffer + total_read, sector_buf, to_copy);
            total_read += to_copy;
            remaining -= to_copy;
        }
        if (remaining > 0) {
            cluster = NextCluster(cluster);
        }
    }
    return total_read;
}

} // namespace filesystem
} // namespace triton
