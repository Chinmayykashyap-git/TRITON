#include <triton/memory/paging.h>
#include <triton/common/string.h>

namespace triton {
namespace memory {

PhysicalFrameAllocator::PhysicalFrameAllocator() : free_frames_(0) {
    // Default all frames to used until regions are explicitly freed
    memset(bitmap_, 0xFF, sizeof(bitmap_));
}

void PhysicalFrameAllocator::SetBit(size_t frame) {
    if (frame >= MAX_FRAMES) return;
    if (!TestBit(frame)) {
        bitmap_[frame / 32] |= (1U << (frame % 32));
        if (free_frames_ > 0) --free_frames_;
    }
}

void PhysicalFrameAllocator::ClearBit(size_t frame) {
    if (frame >= MAX_FRAMES) return;
    if (TestBit(frame)) {
        bitmap_[frame / 32] &= ~(1U << (frame % 32));
        ++free_frames_;
    }
}

bool PhysicalFrameAllocator::TestBit(size_t frame) const {
    if (frame >= MAX_FRAMES) return true;
    return (bitmap_[frame / 32] & (1U << (frame % 32))) != 0;
}

void PhysicalFrameAllocator::MarkRegionFree(uintptr_t base, size_t length) {
    size_t start_frame = (base + PAGE_SIZE - 1) / PAGE_SIZE;
    size_t end_frame   = (base + length) / PAGE_SIZE;
    if (end_frame > MAX_FRAMES) end_frame = MAX_FRAMES;
    for (size_t f = start_frame; f < end_frame; ++f) {
        ClearBit(f);
    }
}

void PhysicalFrameAllocator::MarkRegionUsed(uintptr_t base, size_t length) {
    size_t start_frame = base / PAGE_SIZE;
    size_t end_frame   = (base + length + PAGE_SIZE - 1) / PAGE_SIZE;
    if (end_frame > MAX_FRAMES) end_frame = MAX_FRAMES;
    for (size_t f = start_frame; f < end_frame; ++f) {
        SetBit(f);
    }
}

uintptr_t PhysicalFrameAllocator::AllocateFrame() {
    for (size_t i = 0; i < MAX_FRAMES / 32; ++i) {
        if (bitmap_[i] != 0xFFFFFFFFU) {
            for (size_t bit = 0; bit < 32; ++bit) {
                size_t frame = i * 32 + bit;
                if (!TestBit(frame)) {
                    SetBit(frame);
                    return frame * PAGE_SIZE;
                }
            }
        }
    }
    return 0; // Out of physical frames
}

void PhysicalFrameAllocator::FreeFrame(uintptr_t frame_addr) {
    ClearBit(frame_addr / PAGE_SIZE);
}

PagingManager::PagingManager() : enabled_(false) {
    memset(page_directory_, 0, sizeof(page_directory_));
    memset(page_tables_, 0, sizeof(page_tables_));
}

void PagingManager::InitializeIdentityMap16MiB() {
    for (uint32_t table = 0; table < 4; ++table) {
        for (uint32_t page = 0; page < 1024; ++page) {
            uint32_t phys_addr = (table * 1024 + page) * PAGE_SIZE;
            page_tables_[table][page] = phys_addr | FLAG_PRESENT | FLAG_WRITABLE;
        }
        page_directory_[table] =
            reinterpret_cast<uint32_t>(page_tables_[table]) | FLAG_PRESENT | FLAG_WRITABLE;
    }
}

void PagingManager::EnablePaging() {
    uint32_t pd_addr = reinterpret_cast<uint32_t>(page_directory_);
    __asm__ volatile(
        "mov %0, %%cr3\n\t"
        "mov %%cr0, %%eax\n\t"
        "or $0x80000000, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        :
        : "r"(pd_addr)
        : "eax", "memory"
    );
    enabled_ = true;
}

} // namespace memory
} // namespace triton
