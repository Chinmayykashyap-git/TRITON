/*
 * TRITON Operating System — Custom 32-bit x86 Linker Script
 * Loads the kernel at 1 MiB (0x00100000) for GRUB Multiboot compliance.
 */

ENTRY(loader)
OUTPUT_FORMAT(elf32-i386)
OUTPUT_ARCH(i386:i386)

SECTIONS
{
    /* Conventional 1 MiB load address for protected-mode x86 kernels */
    . = 0x00100000;

    kernel_start = .;

    .text ALIGN(4K) :
    {
        *(.multiboot)
        *(.text*)
    }

    .rodata ALIGN(4K) :
    {
        *(.rodata*)
    }

    .data ALIGN(4K) :
    {
        start_ctors = .;
        KEEP(*( .init_array ))
        KEEP(*(SORT_BY_INIT_PRIORITY( .init_array.* )))
        KEEP(*( .ctors ))
        end_ctors = .;

        *(.data*)
    }

    .bss ALIGN(4K) :
    {
        bss_start = .;
        *(COMMON)
        *(.bss*)
        bss_end = .;
    }

    kernel_end = .;

    /DISCARD/ :
    {
        *(.fini_array*)
        *(.comment)
        *(.eh_frame*)
        *(.note*)
    }
}
