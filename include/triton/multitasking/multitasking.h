#ifndef TRITON_MULTITASKING_MULTITASKING_H
#define TRITON_MULTITASKING_MULTITASKING_H

#include <triton/common/types.h>
#include <triton/gdt/gdt.h>

namespace triton {
namespace multitasking {

struct CPUState {
    // Pushed by interruptstubs.s
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t esi;
    uint32_t edi;
    uint32_t ebp;

    // Pushed by stub (dummy 0) or CPU (for error-code exceptions)
    uint32_t error;

    // Pushed automatically by CPU on interrupt
    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
    uint32_t esp;
    uint32_t ss;
} __attribute__((packed));

enum class TaskState : uint8_t {
    Ready      = 0,
    Running    = 1,
    Terminated = 2
};

class Task {
    friend class TaskManager;

public:
    static constexpr size_t STACK_SIZE = 4096;

    Task(gdt::GlobalDescriptorTable* gdt, void (*entry_point)());
    ~Task();

    uint32_t Id() const { return id_; }
    TaskState State() const { return state_; }
    void Terminate() { state_ = TaskState::Terminated; }

private:
    alignas(16) uint8_t stack_[STACK_SIZE];
    CPUState* cpu_state_;
    uint32_t id_;
    TaskState state_;
    static uint32_t next_id_;
};

class TaskManager {
public:
    static constexpr size_t MAX_TASKS = 256;

    TaskManager();
    ~TaskManager();

    bool AddTask(Task* task);
    CPUState* Schedule(CPUState* cpu_state);

    size_t TaskCount() const { return num_tasks_; }
    int32_t CurrentTaskIndex() const { return current_task_; }
    uint32_t CurrentTaskId() const;

private:
    Task* tasks_[MAX_TASKS];
    size_t num_tasks_;
    int32_t current_task_;
};

} // namespace multitasking
} // namespace triton

#endif // TRITON_MULTITASKING_MULTITASKING_H
