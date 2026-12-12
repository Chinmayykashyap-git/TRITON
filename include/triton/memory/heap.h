#ifndef TRITON_MEMORY_HEAP_H
#define TRITON_MEMORY_HEAP_H

#include <triton/common/types.h>

namespace triton {
namespace memory {

struct MemoryChunk {
    static constexpr uint32_t MAGIC = 0x54524954; // "TRIT"

    uint32_t     magic;
    MemoryChunk* prev;
    MemoryChunk* next;
    bool         allocated;
    size_t       size;
};

struct HeapStats {
    size_t total_bytes;
    size_t used_bytes;
    size_t free_bytes;
    size_t allocation_count;
};

class MemoryManager {
public:
    static constexpr size_t ALIGNMENT = 16;

    MemoryManager(size_t start_address, size_t size);
    ~MemoryManager();

    void* Allocate(size_t size);
    void  Free(void* ptr);
    HeapStats GetStats() const;
    bool ValidateHeap() const;

    static MemoryManager* Active() { return active_memory_manager_; }

private:
    static size_t AlignUp(size_t value, size_t alignment);
    MemoryChunk* first_;
    size_t total_size_;
    size_t allocation_count_;

    static MemoryManager* active_memory_manager_;
};

void* kmalloc(size_t size);
void  kfree(void* ptr);

} // namespace memory
} // namespace triton

void* operator new(triton::size_t size);
void* operator new[](triton::size_t size);
void* operator new(triton::size_t size, void* ptr);
void* operator new[](triton::size_t size, void* ptr);
void  operator delete(void* ptr);
void  operator delete[](void* ptr);
void  operator delete(void* ptr, triton::size_t size);
void  operator delete[](void* ptr, triton::size_t size);

#endif // TRITON_MEMORY_HEAP_H
