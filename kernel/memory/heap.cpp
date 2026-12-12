#include <triton/memory/heap.h>
#include <triton/core/panic.h>

namespace triton {
namespace memory {

MemoryManager* MemoryManager::active_memory_manager_ = nullptr;

size_t MemoryManager::AlignUp(size_t value, size_t alignment) {
    return (value + (alignment - 1)) & ~(alignment - 1);
}

MemoryManager::MemoryManager(size_t start_address, size_t size)
    : first_(nullptr),
      total_size_(0),
      allocation_count_(0)
{
    active_memory_manager_ = this;

    size_t aligned_start = AlignUp(start_address, ALIGNMENT);
    size_t shift = aligned_start - start_address;
    if (size <= shift + sizeof(MemoryChunk)) {
        return;
    }

    size_t usable_size = size - shift;
    first_ = reinterpret_cast<MemoryChunk*>(aligned_start);
    first_->magic     = MemoryChunk::MAGIC;
    first_->allocated = false;
    first_->prev      = nullptr;
    first_->next      = nullptr;
    first_->size      = usable_size - sizeof(MemoryChunk);
    total_size_       = first_->size;
}

MemoryManager::~MemoryManager() {
    if (active_memory_manager_ == this) {
        active_memory_manager_ = nullptr;
    }
}

void* MemoryManager::Allocate(size_t size) {
    if (size == 0 || !first_) {
        return nullptr;
    }

    const size_t aligned_size = AlignUp(size, ALIGNMENT);
    MemoryChunk* result = nullptr;

    for (MemoryChunk* chunk = first_; chunk != nullptr; chunk = chunk->next) {
        if (chunk->magic != MemoryChunk::MAGIC) {
            TRITON_PANIC("Kernel heap corruption detected during Allocate()");
        }
        if (!chunk->allocated && chunk->size >= aligned_size) {
            result = chunk;
            break;
        }
    }

    if (result == nullptr) {
        return nullptr; // Out of heap memory
    }

    // Split chunk if remaining space can hold another header + minimum block
    if (result->size >= aligned_size + sizeof(MemoryChunk) + ALIGNMENT) {
        MemoryChunk* remainder = reinterpret_cast<MemoryChunk*>(
            reinterpret_cast<uintptr_t>(result) + sizeof(MemoryChunk) + aligned_size
        );
        remainder->magic     = MemoryChunk::MAGIC;
        remainder->allocated = false;
        remainder->size      = result->size - aligned_size - sizeof(MemoryChunk);
        remainder->prev      = result;
        remainder->next      = result->next;

        if (remainder->next != nullptr) {
            remainder->next->prev = remainder;
        }
        result->size = aligned_size;
        result->next = remainder;
    }

    result->allocated = true;
    ++allocation_count_;
    return reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(result) + sizeof(MemoryChunk));
}

void MemoryManager::Free(void* ptr) {
    if (ptr == nullptr) {
        return;
    }

    MemoryChunk* chunk = reinterpret_cast<MemoryChunk*>(
        reinterpret_cast<uintptr_t>(ptr) - sizeof(MemoryChunk)
    );

    if (chunk->magic != MemoryChunk::MAGIC) {
        TRITON_PANIC("Invalid pointer or heap corruption in Free()");
    }
    if (!chunk->allocated) {
        TRITON_PANIC("Double free detected in kernel heap");
    }

    chunk->allocated = false;
    if (allocation_count_ > 0) {
        --allocation_count_;
    }

    // Coalesce with previous free block
    if (chunk->prev != nullptr && !chunk->prev->allocated) {
        chunk->prev->next = chunk->next;
        chunk->prev->size += chunk->size + sizeof(MemoryChunk);
        if (chunk->next != nullptr) {
            chunk->next->prev = chunk->prev;
        }
        chunk = chunk->prev;
    }

    // Coalesce with next free block
    if (chunk->next != nullptr && !chunk->next->allocated) {
        chunk->size += chunk->next->size + sizeof(MemoryChunk);
        chunk->next = chunk->next->next;
        if (chunk->next != nullptr) {
            chunk->next->prev = chunk;
        }
    }
}

HeapStats MemoryManager::GetStats() const {
    HeapStats stats = { total_size_, 0, 0, allocation_count_ };
    for (MemoryChunk* chunk = first_; chunk != nullptr; chunk = chunk->next) {
        if (chunk->allocated) {
            stats.used_bytes += chunk->size;
        } else {
            stats.free_bytes += chunk->size;
        }
    }
    return stats;
}

bool MemoryManager::ValidateHeap() const {
    for (MemoryChunk* chunk = first_; chunk != nullptr; chunk = chunk->next) {
        if (chunk->magic != MemoryChunk::MAGIC) {
            return false;
        }
        if (chunk->next && chunk->next->prev != chunk) {
            return false;
        }
    }
    return true;
}

void* kmalloc(size_t size) {
    if (!MemoryManager::Active()) return nullptr;
    return MemoryManager::Active()->Allocate(size);
}

void kfree(void* ptr) {
    if (!MemoryManager::Active()) return;
    MemoryManager::Active()->Free(ptr);
}

} // namespace memory
} // namespace triton

void* operator new(triton::size_t size) {
    return triton::memory::kmalloc(size);
}

void* operator new[](triton::size_t size) {
    return triton::memory::kmalloc(size);
}

void* operator new(triton::size_t, void* ptr) {
    return ptr;
}

void* operator new[](triton::size_t, void* ptr) {
    return ptr;
}

void operator delete(void* ptr) {
    triton::memory::kfree(ptr);
}

void operator delete[](void* ptr) {
    triton::memory::kfree(ptr);
}

void operator delete(void* ptr, triton::size_t) {
    triton::memory::kfree(ptr);
}

void operator delete[](void* ptr, triton::size_t) {
    triton::memory::kfree(ptr);
}
