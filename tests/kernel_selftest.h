#ifndef TRITON_TESTS_KERNEL_SELFTEST_H
#define TRITON_TESTS_KERNEL_SELFTEST_H

#include <triton/common/types.h>
#include <triton/memory/heap.h>
#include <triton/memory/paging.h>
#include <triton/multitasking/multitasking.h>

namespace triton {
namespace tests {

struct TestSummary {
    uint32_t passed;
    uint32_t failed;
};

TestSummary RunKernelSelfTests(memory::MemoryManager& heap,
                               memory::PhysicalFrameAllocator& pfa,
                               multitasking::TaskManager& tasks);

} // namespace tests
} // namespace triton

#endif // TRITON_TESTS_KERNEL_SELFTEST_H
