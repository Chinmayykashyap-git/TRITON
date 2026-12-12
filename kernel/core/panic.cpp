#include <triton/core/panic.h>
#include <triton/core/console.h>

namespace triton {
namespace core {

[[noreturn]] void KernelPanic(const char* message, const char* file, uint32_t line) {
    __asm__ volatile("cli");

    Console::SetColor(VgaColor::White, VgaColor::Red);
    Console::Write("\n============================================================\n");
    Console::Write("                    TRITON KERNEL PANIC                     \n");
    Console::Write("============================================================\n");
    Console::Write("Reason : ");
    Console::Write(message ? message : "(null)");
    Console::Write("\nFile   : ");
    Console::Write(file ? file : "(unknown)");
    Console::Write("\nLine   : ");
    Console::WriteUInt(line);
    Console::Write("\nSystem halted.\n");

    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

} // namespace core
} // namespace triton
