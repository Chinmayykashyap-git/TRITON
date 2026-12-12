#ifndef TRITON_SYSCALL_SYSCALL_H
#define TRITON_SYSCALL_SYSCALL_H

#include <triton/common/types.h>
#include <triton/interrupts/interrupts.h>
#include <triton/multitasking/multitasking.h>
#include <triton/filesystem/vfs.h>

namespace triton {
namespace syscall {

enum SyscallNumber : uint32_t {
    SYS_READ   = 3,
    SYS_WRITE  = 4,
    SYS_OPEN   = 5,
    SYS_CLOSE  = 6,
    SYS_GETPID = 20,
    SYS_YIELD  = 158
};

class SyscallHandler : public interrupts::InterruptHandler {
public:
    SyscallHandler(interrupts::InterruptManager* interrupt_manager,
                   multitasking::TaskManager* task_manager,
                   filesystem::VirtualFileSystem* vfs);
    ~SyscallHandler() override;

    uint32_t HandleInterrupt(uint32_t esp) override;

private:
    multitasking::TaskManager* task_manager_;
    filesystem::VirtualFileSystem* vfs_;
};

// POSIX-like subset syscall wrappers (IA-32 INT 0x80 ABI: EAX=num, EBX=arg1, ECX=arg2, EDX=arg3)
ssize_t sys_write(int32_t fd, const char* buf, size_t len);
ssize_t sys_read(int32_t fd, uint8_t* buf, size_t len);
int32_t sys_open(const char* name_8_3);
int32_t sys_close(int32_t fd);
uint32_t sys_getpid();
void sys_yield();

} // namespace syscall
} // namespace triton

#endif // TRITON_SYSCALL_SYSCALL_H
