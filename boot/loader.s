/*
 * TRITON Operating System — Bootloader Entry (Multiboot v1)
 * Preserves and extends the original loader.s entry sequence.
 */

.set MAGIC,    0x1BADB002
.set FLAGS,    (1 << 0) | (1 << 1)     /* Page-align modules + provide memory map */
.set CHECKSUM, -(MAGIC + FLAGS)

.section .multiboot
    .align 4
    .long MAGIC
    .long FLAGS
    .long CHECKSUM

.section .text
.extern kernel_main
.extern call_constructors
.global loader

loader:
    /* Disable interrupts until IDT and PIC are configured */
    cli

    /* Initialize 16-byte aligned kernel stack */
    mov $kernel_stack, %esp

    /* Preserve Multiboot registers (EAX = magic, EBX = multiboot_info*) */
    push %eax
    push %ebx

    /* Run C++ global static constructors */
    call call_constructors

    /* Restore Multiboot registers onto stack as C++ arguments:
     * kernel_main(const void* multiboot_structure, uint32_t magic_number)
     * Note: %ebx is already at (%esp) and %eax at 4(%esp), which matches
     * cdecl parameter order (arg1 = multiboot_structure, arg2 = magic).
     */
    call kernel_main

_stop:
    cli
    hlt
    jmp _stop

.section .bss
.align 16
kernel_stack_bottom:
    .space 2 * 1024 * 1024             /* 2 MiB kernel stack */
kernel_stack:
