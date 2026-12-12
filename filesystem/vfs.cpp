#include <triton/filesystem/vfs.h>
#include <triton/common/string.h>
#include <triton/memory/heap.h>

namespace triton {
namespace filesystem {

VirtualFileSystem::VirtualFileSystem() : fat32_(nullptr) {
    for (size_t i = 0; i < MAX_FDS; ++i) {
        fds_[i].in_use = false;
        fds_[i].offset = 0;
    }
}

int32_t VirtualFileSystem::Open(const char* name_8_3) {
    if (!fat32_ || !fat32_->IsMounted() || !name_8_3) {
        return -1;
    }

    DirectoryEntryFat32 entry;
    if (!fat32_->FindFile(name_8_3, entry)) {
        return -1;
    }

    // Reserve FDs 0, 1, 2 for stdin, stdout, stderr
    for (size_t i = 3; i < MAX_FDS; ++i) {
        if (!fds_[i].in_use) {
            fds_[i].in_use = true;
            fds_[i].entry  = entry;
            fds_[i].offset = 0;
            return static_cast<int32_t>(i);
        }
    }
    return -1;
}

ssize_t VirtualFileSystem::Read(int32_t fd, uint8_t* buf, size_t count) {
    if (!fat32_ || !buf || fd < 3 || static_cast<size_t>(fd) >= MAX_FDS) {
        return -1;
    }
    if (!fds_[fd].in_use) {
        return -1;
    }

    const size_t file_size = fds_[fd].entry.size;
    if (fds_[fd].offset >= file_size) {
        return 0;
    }

    uint8_t* tmp = static_cast<uint8_t*>(memory::kmalloc(file_size));
    if (!tmp) return -1;

    size_t read_total = fat32_->ReadFile(fds_[fd].entry, tmp, file_size);
    size_t avail = (fds_[fd].offset < read_total) ? (read_total - fds_[fd].offset) : 0;
    size_t to_copy = (count < avail) ? count : avail;

    memcpy(buf, tmp + fds_[fd].offset, to_copy);
    fds_[fd].offset += to_copy;
    memory::kfree(tmp);
    return static_cast<ssize_t>(to_copy);
}

int32_t VirtualFileSystem::Close(int32_t fd) {
    if (fd < 3 || static_cast<size_t>(fd) >= MAX_FDS || !fds_[fd].in_use) {
        return -1;
    }
    fds_[fd].in_use = false;
    fds_[fd].offset = 0;
    return 0;
}

} // namespace filesystem
} // namespace triton
