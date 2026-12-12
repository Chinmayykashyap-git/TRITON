# TRITON Architecture & Boot Sequence

## Boot Sequence

TRITON is loaded at physical address `0x00100000` (1 MiB) by a Multiboot v1 compliant bootloader (GRUB2).

```mermaid
sequenceDiagram
    participant BIOS as BIOS / Firmware
    participant GRUB as GRUB2 (Multiboot v1)
    participant Loader as boot/loader.s
    participant Kernel as kernel_main()

    BIOS->>GRUB: Load bootloader from ISO/Disk
    GRUB->>GRUB: Verify Multiboot Header (0x1BADB002)
    GRUB->>Loader: Jump to loader (EAX=0x2BADB002, EBX=MultibootInfo*)
    Loader->>Loader: cli & set %esp = 2 MiB kernel_stack
    Loader->>Loader: call call_constructors (start_ctors..end_ctors)
    Loader->>Kernel: call kernel_main(mb_info, magic)
    Kernel->>Kernel: Init COM1 Serial + VGA Console
    Kernel->>Kernel: Load GDT, Heap, PFA, TaskManager, IDT/PIC
    Kernel->>Kernel: Probe ATA/MBR/FAT32, Register INT 0x80, Enumerate PCI
    Kernel->>Kernel: Run Kernel Self-Tests & sti
    Kernel->>Kernel: Enter Graphics Loop or Idle HLT Loop
```

## Kernel Architecture

```mermaid
flowchart TD
    Boot["boot/loader.s + linker.ld"] --> Core["kernel/core (Console, Serial, Panic)"]
    Core --> GDT["kernel/gdt (Flat 32-bit Segments)"]
    Core --> Mem["kernel/memory (Heap + Frame Allocator + Paging)"]
    Core --> Int["kernel/interrupts (IDT + 8259A PIC + Stubs)"]
    Int --> Sched["kernel/multitasking (Round-Robin Scheduler)"]
    Int --> Sys["kernel/syscall (INT 0x80 Dispatcher)"]
    Int --> Drv["kernel/drivers (Keyboard, Mouse, PCI, VGA, ATA, Am79C973)"]
    Drv --> GUI["graphics (GraphicsContext, Widget, Window, Desktop)"]
    Drv --> Net["networking (Ethernet -> ARP -> IPv4 -> ICMP/UDP/TCP -> HTTP)"]
    Drv --> FS["filesystem (MBR -> FAT32 -> VFS)"]
    Sys --> FS
    Sys --> Sched
```
