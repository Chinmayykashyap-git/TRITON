#ifndef TRITON_INTERRUPTS_INTERRUPTS_H
#define TRITON_INTERRUPTS_INTERRUPTS_H

#include <triton/common/types.h>
#include <triton/gdt/gdt.h>
#include <triton/hal/port.h>
#include <triton/multitasking/multitasking.h>

namespace triton {
namespace interrupts {

class InterruptManager;

class InterruptHandler {
protected:
    uint8_t interrupt_number_;
    InterruptManager* interrupt_manager_;

    InterruptHandler(InterruptManager* interrupt_manager, uint8_t interrupt_number);
    virtual ~InterruptHandler();

public:
    virtual uint32_t HandleInterrupt(uint32_t esp);
};

class InterruptManager {
    friend class InterruptHandler;

public:
    InterruptManager(uint16_t hardware_interrupt_offset,
                     gdt::GlobalDescriptorTable* gdt,
                     multitasking::TaskManager* task_manager);
    ~InterruptManager();

    uint16_t HardwareInterruptOffset() const;
    void Activate();
    void Deactivate();
    uint32_t TickCount() const { return tick_count_; }

    static uint32_t HandleInterrupt(uint8_t interrupt_number, uint32_t esp);

protected:
    static InterruptManager* active_interrupt_manager_;
    InterruptHandler* handlers_[256];
    multitasking::TaskManager* task_manager_;
    uint32_t tick_count_;

    struct GateDescriptor {
        uint16_t handler_address_low_bits;
        uint16_t gdt_code_segment_selector;
        uint8_t  reserved;
        uint8_t  access;
        uint16_t handler_address_high_bits;
    } __attribute__((packed));

    static GateDescriptor interrupt_descriptor_table_[256];

    struct InterruptDescriptorTablePointer {
        uint16_t size;
        uint32_t base;
    } __attribute__((packed));

    uint16_t hardware_interrupt_offset_;

    static void SetInterruptDescriptorTableEntry(
        uint8_t interrupt_number,
        uint16_t code_segment_selector_offset,
        void (*handler)(),
        uint8_t descriptor_privilege_level,
        uint8_t descriptor_type);

    uint32_t DoHandleInterrupt(uint8_t interrupt_number, uint32_t esp);

    hal::Port8BitSlow pic_master_command_;
    hal::Port8BitSlow pic_master_data_;
    hal::Port8BitSlow pic_slave_command_;
    hal::Port8BitSlow pic_slave_data_;
};

} // namespace interrupts
} // namespace triton

extern "C" {
void triton_interrupt_ignore();
triton::uint32_t triton_handle_interrupt(triton::uint8_t interrupt_number, triton::uint32_t esp);

// CPU Exceptions (0x00 .. 0x13)
void triton_handle_exception_0x00();
void triton_handle_exception_0x01();
void triton_handle_exception_0x02();
void triton_handle_exception_0x03();
void triton_handle_exception_0x04();
void triton_handle_exception_0x05();
void triton_handle_exception_0x06();
void triton_handle_exception_0x07();
void triton_handle_exception_0x08();
void triton_handle_exception_0x09();
void triton_handle_exception_0x0A();
void triton_handle_exception_0x0B();
void triton_handle_exception_0x0C();
void triton_handle_exception_0x0D();
void triton_handle_exception_0x0E();
void triton_handle_exception_0x0F();
void triton_handle_exception_0x10();
void triton_handle_exception_0x11();
void triton_handle_exception_0x12();
void triton_handle_exception_0x13();

// Hardware IRQs (remapped to 0x20 .. 0x2F)
void triton_handle_irq_0x00();
void triton_handle_irq_0x01();
void triton_handle_irq_0x02();
void triton_handle_irq_0x03();
void triton_handle_irq_0x04();
void triton_handle_irq_0x05();
void triton_handle_irq_0x06();
void triton_handle_irq_0x07();
void triton_handle_irq_0x08();
void triton_handle_irq_0x09();
void triton_handle_irq_0x0A();
void triton_handle_irq_0x0B();
void triton_handle_irq_0x0C();
void triton_handle_irq_0x0D();
void triton_handle_irq_0x0E();
void triton_handle_irq_0x0F();

// Software System Call Interrupt (INT 0x80)
void triton_handle_syscall_0x80();
}

#endif // TRITON_INTERRUPTS_INTERRUPTS_H
