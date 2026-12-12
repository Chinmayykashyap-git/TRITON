#include <triton/multitasking/multitasking.h>

namespace triton {
namespace multitasking {

uint32_t Task::next_id_ = 1;

Task::Task(gdt::GlobalDescriptorTable* gdt, void (*entry_point)())
    : id_(next_id_++),
      state_(TaskState::Ready)
{
    cpu_state_ = reinterpret_cast<CPUState*>(stack_ + STACK_SIZE - sizeof(CPUState));

    cpu_state_->eax    = 0;
    cpu_state_->ebx    = 0;
    cpu_state_->ecx    = 0;
    cpu_state_->edx    = 0;
    cpu_state_->esi    = 0;
    cpu_state_->edi    = 0;
    cpu_state_->ebp    = 0;
    cpu_state_->error  = 0;
    cpu_state_->eip    = reinterpret_cast<uint32_t>(entry_point);
    cpu_state_->cs     = gdt ? gdt->CodeSegmentSelector() : 0x10;
    cpu_state_->eflags = 0x202; // Interrupt Flag (IF) enabled + reserved bit 1
    cpu_state_->esp    = 0;
    cpu_state_->ss     = 0;
}

Task::~Task() {}

TaskManager::TaskManager()
    : num_tasks_(0),
      current_task_(-1)
{
    for (size_t i = 0; i < MAX_TASKS; ++i) {
        tasks_[i] = nullptr;
    }
}

TaskManager::~TaskManager() {}

bool TaskManager::AddTask(Task* task) {
    if (!task || num_tasks_ >= MAX_TASKS) {
        return false;
    }
    tasks_[num_tasks_++] = task;
    return true;
}

uint32_t TaskManager::CurrentTaskId() const {
    if (current_task_ < 0 || static_cast<size_t>(current_task_) >= num_tasks_) {
        return 0;
    }
    return tasks_[current_task_]->Id();
}

CPUState* TaskManager::Schedule(CPUState* cpu_state) {
    if (num_tasks_ == 0) {
        return cpu_state;
    }

    if (current_task_ >= 0) {
        tasks_[current_task_]->cpu_state_ = cpu_state;
        if (tasks_[current_task_]->state_ == TaskState::Running) {
            tasks_[current_task_]->state_ = TaskState::Ready;
        }
    }

    // Round-robin selection skipping terminated tasks
    for (size_t attempt = 0; attempt < num_tasks_; ++attempt) {
        current_task_ = static_cast<int32_t>((current_task_ + 1) % static_cast<int32_t>(num_tasks_));
        if (tasks_[current_task_]->state_ != TaskState::Terminated) {
            tasks_[current_task_]->state_ = TaskState::Running;
            return tasks_[current_task_]->cpu_state_;
        }
    }

    return cpu_state;
}

} // namespace multitasking
} // namespace triton
