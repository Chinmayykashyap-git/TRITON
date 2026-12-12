#ifndef TRITON_CORE_PANIC_H
#define TRITON_CORE_PANIC_H

#include <triton/common/types.h>

namespace triton {
namespace core {

[[noreturn]] void KernelPanic(const char* message, const char* file, uint32_t line);

} // namespace core
} // namespace triton

#define TRITON_PANIC(msg) ::triton::core::KernelPanic((msg), __FILE__, __LINE__)
#define TRITON_ASSERT(cond) \
    do { \
        if (!(cond)) { \
            ::triton::core::KernelPanic("Assertion failed: " #cond, __FILE__, __LINE__); \
        } \
    } while (0)

#endif // TRITON_CORE_PANIC_H
