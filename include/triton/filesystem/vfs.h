#ifndef TRITON_FILESYSTEM_VFS_H
#define TRITON_FILESYSTEM_VFS_H

#include <triton/common/types.h>
#include <triton/filesystem/fat32.h>

namespace triton {
namespace filesystem {

class VirtualFileSystem {
public:
    static constexpr size_t MAX_FDS = 16;

    VirtualFileSystem();
    void AttachFat32(Fat32FileSystem* fs) { fat32_ = fs; }

    int32_t Open(const char* name_8_3);
    ssize_t Read(int32_t fd, uint8_t* buf, size_t count);
    int32_t Close(int32_t fd);

private:
    struct FileDescriptor {
        bool in_use;
        DirectoryEntryFat32 entry;
        size_t offset;
    };

    Fat32FileSystem* fat32_;
    FileDescriptor fds_[MAX_FDS];
};

} // namespace filesystem
} // namespace triton

#endif // TRITON_FILESYSTEM_VFS_H
