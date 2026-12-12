#include <triton/interrupts/interrupts.h>
#include <triton/core/console.h>
#include <triton/core/panic.h>

namespace triton {
namespace interrupts {

InterruptHandler::InterruptHandler(InterruptManager* interrupt_manager,
                                   uint8_t interrupt_number)
    : interrupt_number_(interrupt_number),
      interrupt_manager_(interrupt_manager)
{
    if (interrupt_manager_) {
        interrupt_manager_->handlers_[interrupt_number_] = this;
    }
}

InterruptHandler::~InterruptHandler() {
    if (interrupt_manager_ &&
        interrupt_manager_->handlers_[interrupt_number_] == this) {
        interrupt_manager_->handlers_[interrupt_number_] = nullptr;
    }
}

uint32_t InterruptHandler::HandleInterrupt(uint32_t esp) {
    return esp;
}

InterruptManager::GateDescriptor InterruptManager::interrupt_descriptor_table_[256];
InterruptManager* InterruptManager::active_interrupt_manager_ = nullptr;

void InterruptManager::SetInterruptDescriptorTableEntry(
    uint8_t interrupt_number,
    uint16_t code_segment_selector_offset,
    void (*handler)(),
    uint8_t descriptor_privilege_level,
    uint8_t descriptor_type)
{
    const uint32_t addr = reinterpret_cast<uint32_t>(handler);
    interrupt_descriptor_table_[interrupt_number].handler_address_low_bits =
        static_cast<uint16_t>(addr & 0xFFFF);
    interrupt_descriptor_table_[interrupt_number].handler_address_high_bits =
        static_cast<uint16_t>((addr >> 16) & 0xFFFF);
    interrupt_descriptor_table_[interrupt_number].gdt_code_segment_selector =
        code_segment_selector_offset;

    const uint8_t IDT_DESC_PRESENT = 0x80;
    interrupt_descriptor_table_[interrupt_number].access =
        static_cast<uint8_t>(IDT_DESC_PRESENT |
                             ((descriptor_privilege_level & 0x03) << 5) |
                             descriptor_type);
    interrupt_descriptor_table_[interrupt_number].reserved = 0;
}

InterruptManager::InterruptManager(uint16_t hardware_interrupt_offset,
                                   gdt::GlobalDescriptorTable* gdt,
                                   multitasking::TaskManager* task_manager)
    : task_manager_(task_manager),
      tick_count_(0),
      hardware_interrupt_offset_(hardware_interrupt_offset),
      pic_master_command_(0x20),
      pic_master_data_(0x21),
      pic_slave_command_(0xA0),
      pic_slave_data_(0xA1)
{
    const uint16_t code_segment = gdt->CodeSegmentSelector();
    constexpr uint8_t IDT_INTERRUPT_GATE = 0x0E;

    for (uint16_t i = 0; i < 256; ++i) {
        handlers_[i] = nullptr;
        SetInterruptDescriptorTableEntry(
            static_cast<uint8_t>(i), code_segment, &triton_interrupt_ignore, 0,
            IDT_INTERRUPT_GATE);
    }

    // Register CPU exception handlers (0x00 .. 0x13)
    SetInterruptDescriptorTableEntry(0x00, code_segment, &triton_handle_exception_0x00, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x01, code_segment, &triton_handle_exception_0x01, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x02, code_segment, &triton_handle_exception_0x02, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x03, code_segment, &triton_handle_exception_0x03, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x04, code_segment, &triton_handle_exception_0x04, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x05, code_segment, &triton_handle_exception_0x05, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x06, code_segment, &triton_handle_exception_0x06, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x07, code_segment, &triton_handle_exception_0x07, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x08, code_segment, &triton_handle_exception_0x08, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x09, code_segment, &triton_handle_exception_0x09, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x0A, code_segment, &triton_handle_exception_0x0A, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x0B, code_segment, &triton_handle_exception_0x0B, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x0C, code_segment, &triton_handle_exception_0x0C, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x0D, code_segment, &triton_handle_exception_0x0D, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x0E, code_segment, &triton_handle_exception_0x0E, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x0F, code_segment, &triton_handle_exception_0x0F, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x10, code_segment, &triton_handle_exception_0x10, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x11, code_segment, &triton_handle_exception_0x11, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x12, code_segment, &triton_handle_exception_0x12, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(0x13, code_segment, &triton_handle_exception_0x13, 0, IDT_INTERRUPT_GATE);

    // Register remapped hardware IRQs
    const uint8_t off = static_cast<uint8_t>(hardware_interrupt_offset_);
    SetInterruptDescriptorTableEntry(off + 0x00, code_segment, &triton_handle_irq_0x00, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x01, code_segment, &triton_handle_irq_0x01, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x02, code_segment, &triton_handle_irq_0x02, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x03, code_segment, &triton_handle_irq_0x03, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x04, code_segment, &triton_handle_irq_0x04, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x05, code_segment, &triton_handle_irq_0x05, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x06, code_segment, &triton_handle_irq_0x06, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x07, code_segment, &triton_handle_irq_0x07, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x08, code_segment, &triton_handle_irq_0x08, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x09, code_segment, &triton_handle_irq_0x09, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x0A, code_segment, &triton_handle_irq_0x0A, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x0B, code_segment, &triton_handle_irq_0x0B, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x0C, code_segment, &triton_handle_irq_0x0C, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x0D, code_segment, &triton_handle_irq_0x0D, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x0E, code_segment, &triton_handle_irq_0x0E, 0, IDT_INTERRUPT_GATE);
    SetInterruptDescriptorTableEntry(off + 0x0F, code_segment, &triton_handle_irq_0x0F, 0, IDT_INTERRUPT_GATE);

    // Software syscall gate (INT 0x80)
    SetInterruptDescriptorTableEntry(0x80, code_segment, &triton_handle_syscall_0x80, 0, IDT_INTERRUPT_GATE);

    // Remap 8259A PIC Master (0x20..0x27) & Slave (0x28..0x2F)
    pic_master_command_.Write(0x11);
    pic_slave_command_.Write(0x11);

    pic_master_data_.Write(off);
    pic_slave_data_.Write(static_cast<uint8_t>(off + 8));

    pic_master_data_.Write(0x04);
    pic_slave_data_.Write(0x02);

    pic_master_data_.Write(0x01);
    pic_slave_data_.Write(0x01);

    // Unmask all IRQs
    pic_master_data_.Write(0x00);
    pic_slave_data_.Write(0x00);

    InterruptDescriptorTablePointer idt_ptr;
    idt_ptr.size = static_cast<uint16_t>(256 * sizeof(GateDescriptor) - 1);
    idt_ptr.base = reinterpret_cast<uint32_t>(interrupt_descriptor_table_);

    __asm__ volatile("lidt %0" : : "m"(idt_ptr));
}

InterruptManager::~InterruptManager() {
    Deactivate();
}

uint16_t InterruptManager::HardwareInterruptOffset() const {
    return hardware_interrupt_offset_;
}

void InterruptManager::Activate() {
    if (active_interrupt_manager_ != nullptr) {
        active_interrupt_manager_->Deactivate();
    }
    active_interrupt_manager_ = this;
    __asm__ volatile("sti");
}

void InterruptManager::Deactivate() {
    if (active_interrupt_manager_ == this) {
        active_interrupt_manager_ = nullptr;
        __asm__ volatile("cli");
    }
}

uint32_t InterruptManager::HandleInterrupt(uint8_t interrupt_number, uint32_t esp) {
    if (active_interrupt_manager_ != nullptr) {
        return active_interrupt_manager_->DoHandleInterrupt(interrupt_number, esp);
    }
    return esp;
}

uint32_t InterruptManager::DoHandleInterrupt(uint8_t interrupt_number, uint32_t esp) {
    if (handlers_[interrupt_number] != nullptr) {
        esp = handlers_[interrupt_number]->HandleInterrupt(esp);
    } else if (interrupt_number == hardware_interrupt_offset_) {
        // PIT Timer IRQ0
        ++tick_count_;
        if (task_manager_ != nullptr) {
            esp = reinterpret_cast<uint32_t>(
                task_manager_->Schedule(reinterpret_cast<multitasking::CPUState*>(esp)));
        }
    } else if (interrupt_number < hardware_interrupt_offset_) {
        // Unhandled CPU exception
        core::kprint("[EXCEPTION] Vector ");
        core::kprint_hex8(interrupt_number);
        core::kprint("\n");
        TRITON_PANIC("Unhandled CPU exception");
    }

    // Send End-Of-Interrupt (EOI) to PICs for hardware IRQs
    if (interrupt_number >= hardware_interrupt_offset_ &&
        interrupt_number < hardware_interrupt_offset_ + 16) {
        pic_master_command_.Write(0x20);
        if (interrupt_number >= hardware_interrupt_offset_ + 8) {
            pic_slave_command_.Write(0x20);
        }
    }

    return esp;
}

} // namespace interrupts
} // namespace triton

extern "C" triton::uint32_t triton_handle_interrupt(
    triton::uint8_t interrupt_number, triton::uint32_t esp)
{
    return triton::interrupts::InterruptManager::HandleInterrupt(interrupt_number, esp);
}
