#ifndef TRITON_MEMORY_PAGING_H
#define TRITON_MEMORY_PAGING_H

#include <triton/common/types.h>

namespace triton {
namespace memory {

constexpr size_t PAGE_SIZE = 4096;

/*
 * PhysicalFrameAllocator: Simple bitmap allocator for 4 KiB physical frames
 * up to 128 MiB of RAM (32768 frames = 4096 bytes bitmap).
 */
class PhysicalFrameAllocator {
public:
    static constexpr size_t MAX_FRAMES = 32768;

    PhysicalFrameAllocator();

    void MarkRegionFree(uintptr_t base, size_t length);
    void MarkRegionUsed(uintptr_t base, size_t length);

    uintptr_t AllocateFrame();
    void FreeFrame(uintptr_t frame_addr);

    size_t FreeFrameCount() const { return free_frames_; }

private:
    void SetBit(size_t frame);
    void ClearBit(size_t frame);
    bool TestBit(size_t frame) const;

    uint32_t bitmap_[MAX_FRAMES / 32];
    size_t free_frames_;
};

/*
 * PagingManager: Sets up an identity-mapped 32-bit x86 Page Directory (first 16 MiB).
 * Note: This provides kernel-space identity paging, NOT Ring-3 per-process isolation.
 */
class PagingManager {
public:
    static constexpr uint32_t FLAG_PRESENT   = 0x1;
    static constexpr uint32_t FLAG_WRITABLE  = 0x2;
    static constexpr uint32_t FLAG_USER      = 0x4;

    PagingManager();
    void InitializeIdentityMap16MiB();
    void EnablePaging();
    bool IsEnabled() const { return enabled_; }

private:
    alignas(PAGE_SIZE) uint32_t page_directory_[1024];
    alignas(PAGE_SIZE) uint32_t page_tables_[4][1024]; // 4 * 4 MiB = 16 MiB
    bool enabled_;
};

} // namespace memory
} // namespace triton

#endif // TRITON_MEMORY_PAGING_H
