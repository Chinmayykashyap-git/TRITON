/*
 * TRITON Operating System — x86 Interrupt & Exception Stubs
 * Saves full CPUState compatible with multitasking::CPUState and
 * calls triton_handle_interrupt(interrupt_number, esp), then switches
 * %esp to the returned stack pointer (supporting preemptive context switches).
 */

.set IRQ_BASE, 0x20

.section .text

.extern triton_handle_interrupt

.macro HANDLE_EXCEPTION_NOERR num
.global triton_handle_exception_\num
triton_handle_exception_\num:
    movb $\num, (interrupt_number)
    pushl $0                /* Dummy error code for uniform CPUState layout */
    jmp int_bottom
.endm

.macro HANDLE_EXCEPTION_ERR num
.global triton_handle_exception_\num
triton_handle_exception_\num:
    movb $\num, (interrupt_number)
    /* CPU already pushed error code */
    jmp int_bottom
.endm

.macro HANDLE_IRQ num
.global triton_handle_irq_\num
triton_handle_irq_\num:
    movb $\num + IRQ_BASE, (interrupt_number)
    pushl $0                /* Dummy error code for uniform CPUState layout */
    jmp int_bottom
.endm

.global triton_handle_syscall_0x80
triton_handle_syscall_0x80:
    movb $0x80, (interrupt_number)
    pushl $0
    jmp int_bottom

/* CPU Exceptions (Intel SDM Vol. 3A Table 6-1 error code rules) */
HANDLE_EXCEPTION_NOERR 0x00
HANDLE_EXCEPTION_NOERR 0x01
HANDLE_EXCEPTION_NOERR 0x02
HANDLE_EXCEPTION_NOERR 0x03
HANDLE_EXCEPTION_NOERR 0x04
HANDLE_EXCEPTION_NOERR 0x05
HANDLE_EXCEPTION_NOERR 0x06
HANDLE_EXCEPTION_NOERR 0x07
HANDLE_EXCEPTION_ERR   0x08
HANDLE_EXCEPTION_NOERR 0x09
HANDLE_EXCEPTION_ERR   0x0A
HANDLE_EXCEPTION_ERR   0x0B
HANDLE_EXCEPTION_ERR   0x0C
HANDLE_EXCEPTION_ERR   0x0D
HANDLE_EXCEPTION_ERR   0x0E
HANDLE_EXCEPTION_NOERR 0x0F
HANDLE_EXCEPTION_NOERR 0x10
HANDLE_EXCEPTION_ERR   0x11
HANDLE_EXCEPTION_NOERR 0x12
HANDLE_EXCEPTION_NOERR 0x13

/* Remapped PIC Hardware IRQs */
HANDLE_IRQ 0x00
HANDLE_IRQ 0x01
HANDLE_IRQ 0x02
HANDLE_IRQ 0x03
HANDLE_IRQ 0x04
HANDLE_IRQ 0x05
HANDLE_IRQ 0x06
HANDLE_IRQ 0x07
HANDLE_IRQ 0x08
HANDLE_IRQ 0x09
HANDLE_IRQ 0x0A
HANDLE_IRQ 0x0B
HANDLE_IRQ 0x0C
HANDLE_IRQ 0x0D
HANDLE_IRQ 0x0E
HANDLE_IRQ 0x0F

int_bottom:
    /* Push general-purpose registers matching multitasking::CPUState */
    pushl %ebp
    pushl %edi
    pushl %esi
    pushl %edx
    pushl %ecx
    pushl %ebx
    pushl %eax

    /* Call C++ dispatcher: uint32_t triton_handle_interrupt(uint8_t num, uint32_t esp) */
    pushl %esp
    xorl %eax, %eax
    movb (interrupt_number), %al
    pushl %eax
    call triton_handle_interrupt
    movl %eax, %esp         /* Potentially switched to another task's stack */

    /* Restore general-purpose registers */
    popl %eax
    popl %ebx
    popl %ecx
    popl %edx
    popl %esi
    popl %edi
    popl %ebp

    /* Pop dummy error code */
    addl $4, %esp

.global triton_interrupt_ignore
triton_interrupt_ignore:
    iret

.section .data
interrupt_number:
    .byte 0
