# Memory Management & Multitasking

## Memory Layout & Management

TRITON uses a 32-bit flat memory model configured in `kernel/gdt/gdt.cpp`, with a freestanding doubly-linked heap (`MemoryManager`) and a 4 KiB bitmap `PhysicalFrameAllocator`. An optional identity-mapped 16 MiB `PagingManager` is provided for kernel-space paging experiments (full Ring-3 per-process virtual address isolation is not yet implemented).

```mermaid
flowchart LR
    Low["0x00000000 - 0x000FFFFF\nBIOS / VGA 0xA0000 / Text 0xB8000"] --> Kern["0x00100000\nTRITON Kernel (.multiboot, .text, .rodata, .data, .bss + 2 MiB Stack)"]
    Kern --> Heap["0x00A00000 (10 MiB)\nKernel Heap (MemoryManager, 16-byte aligned, magic canary)"]
    Heap --> Frames["0x01400000 (20 MiB)\nPhysical Frame Pool (4 KiB Bitmap Allocator)"]
```

### Heap Integrity Protections
- Every `MemoryChunk` stores a `0x54524954` (`"TRIT"`) magic canary verified on `Allocate()` and `Free()`.
- Double-free and corrupted-chunk checks trigger `TRITON_PANIC`.
- Adjacent free blocks are coalesced immediately on `Free()` to reduce fragmentation.

## Preemptive Round-Robin Task Scheduling

Timer interrupts (IRQ0 / vector `0x20`) invoke `TaskManager::Schedule(CPUState*)`. The assembly stub (`kernel/interrupts/interruptstubs.s`) switches `%esp` to the returned `CPUState*` before popping registers and executing `iret`.

```mermaid
sequenceDiagram
    participant PIT as 8254 PIT (IRQ0)
    participant Stub as interruptstubs.s
    participant IM as InterruptManager
    participant TM as TaskManager

    PIT->>Stub: Hardware IRQ0 (Vector 0x20)
    Stub->>Stub: Push dummy error + EBP..EAX (CPUState)
    Stub->>IM: triton_handle_interrupt(0x20, esp)
    IM->>TM: Schedule(current_cpu_state)
    TM->>TM: Save current esp, pick next Ready Task
    TM-->>IM: Return next_task->cpu_state_
    IM->>IM: Send EOI (0x20) to Master PIC
    IM-->>Stub: Return new %esp in %eax
    Stub->>Stub: mov %eax, %esp; pop EAX..EBP; iret
```
