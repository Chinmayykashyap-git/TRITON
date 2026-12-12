#include <triton/syscall/syscall.h>
#include <triton/core/console.h>

namespace triton {
namespace syscall {

SyscallHandler::SyscallHandler(interrupts::InterruptManager* interrupt_manager,
                               multitasking::TaskManager* task_manager,
                               filesystem::VirtualFileSystem* vfs)
    : interrupts::InterruptHandler(interrupt_manager, 0x80),
      task_manager_(task_manager),
      vfs_(vfs)
{}

SyscallHandler::~SyscallHandler() {}

uint32_t SyscallHandler::HandleInterrupt(uint32_t esp) {
    multitasking::CPUState* cpu = reinterpret_cast<multitasking::CPUState*>(esp);

    switch (cpu->eax) {
        case SYS_WRITE: {
            int32_t fd = static_cast<int32_t>(cpu->ebx);
            const char* buf = reinterpret_cast<const char*>(cpu->ecx);
            size_t len = cpu->edx;
            if ((fd == 1 || fd == 2) && buf != nullptr) {
                for (size_t i = 0; i < len; ++i) {
                    core::Console::PutChar(buf[i]);
                }
                cpu->eax = len;
            } else {
                cpu->eax = static_cast<uint32_t>(-1);
            }
            break;
        }

        case SYS_READ: {
            if (vfs_) {
                int32_t fd = static_cast<int32_t>(cpu->ebx);
                uint8_t* buf = reinterpret_cast<uint8_t*>(cpu->ecx);
                size_t len = cpu->edx;
                cpu->eax = static_cast<uint32_t>(vfs_->Read(fd, buf, len));
            } else {
                cpu->eax = static_cast<uint32_t>(-1);
            }
            break;
        }

        case SYS_OPEN: {
            if (vfs_) {
                const char* path = reinterpret_cast<const char*>(cpu->ebx);
                cpu->eax = static_cast<uint32_t>(vfs_->Open(path));
            } else {
                cpu->eax = static_cast<uint32_t>(-1);
            }
            break;
        }

        case SYS_CLOSE: {
            if (vfs_) {
                int32_t fd = static_cast<int32_t>(cpu->ebx);
                cpu->eax = static_cast<uint32_t>(vfs_->Close(fd));
            } else {
                cpu->eax = static_cast<uint32_t>(-1);
            }
            break;
        }

        case SYS_GETPID:
            cpu->eax = task_manager_ ? task_manager_->CurrentTaskId() : 0;
            break;

        case SYS_YIELD:
            if (task_manager_) {
                return reinterpret_cast<uint32_t>(task_manager_->Schedule(cpu));
            }
            break;

        default:
            cpu->eax = static_cast<uint32_t>(-1);
            break;
    }

    return esp;
}

ssize_t sys_write(int32_t fd, const char* buf, size_t len) {
    ssize_t ret;
    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(SYS_WRITE), "b"(fd), "c"(buf), "d"(len)
        : "memory"
    );
    return ret;
}

ssize_t sys_read(int32_t fd, uint8_t* buf, size_t len) {
    ssize_t ret;
    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(SYS_READ), "b"(fd), "c"(buf), "d"(len)
        : "memory"
    );
    return ret;
}

int32_t sys_open(const char* name_8_3) {
    int32_t ret;
    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(SYS_OPEN), "b"(name_8_3)
        : "memory"
    );
    return ret;
}

int32_t sys_close(int32_t fd) {
    int32_t ret;
    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(SYS_CLOSE), "b"(fd)
        : "memory"
    );
    return ret;
}

uint32_t sys_getpid() {
    uint32_t ret;
    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(SYS_GETPID)
        : "memory"
    );
    return ret;
}

void sys_yield() {
    __asm__ volatile(
        "int $0x80"
        :
        : "a"(SYS_YIELD)
        : "memory"
    );
}

} // namespace syscall
} // namespace triton
