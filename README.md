# TRITON — A Modular 32-bit x86 Operating System

## 1. Project Introduction

**TRITON** is a freestanding, modular 32-bit x86 (IA-32) operating system written from scratch in C++17 and GNU x86 Assembly. It boots via a Multiboot v1 compliant bootloader (GRUB2) and interacts directly with x86 hardware without relying on any hosted C/C++ standard library, STL, RTTI, or C++ exceptions.

## 2. Technical Overview

- **Target Architecture**: 32-bit x86 (IA-32 Protected Mode)
- **Languages**: Freestanding C++17 (`-ffreestanding -nostdlib -fno-rtti -fno-exceptions`) and GNU AT&T x86 Assembly
- **Boot Protocol**: Multiboot v1 (`0x1BADB002`) loaded at `0x00100000` (1 MiB)
- **Virtualization & Debugging**: QEMU (`qemu-system-i386`), GDB remote stub (`-s -S`), COM1 serial telemetry (`0x3F8`)

## 3. Architecture

TRITON separates hardware abstraction, kernel core services, device drivers, graphics, networking, and storage into independent modules with zero circular header dependencies.

```mermaid
flowchart TD
    Boot["boot/ (Multiboot Loader & Linker Script)"] --> Core["kernel/core (Console, Serial, Panic, String)"]
    Core --> GDT["kernel/gdt (32-bit Flat Segments)"]
    Core --> Mem["kernel/memory (Heap, Frame Allocator, Paging)"]
    Core --> Int["kernel/interrupts (IDT, 8259A PIC, ASM Stubs)"]
    Int --> Sched["kernel/multitasking (Round-Robin Scheduler)"]
    Int --> Sys["kernel/syscall (INT 0x80 Dispatcher)"]
    Int --> Drv["kernel/drivers (PS/2 KB & Mouse, PCI, VGA, ATA, Am79C973)"]
    Drv --> GUI["graphics/ (GraphicsContext, Widget, Window, Desktop)"]
    Drv --> Net["networking/ (Ethernet, ARP, IPv4, ICMP, UDP, TCP, HTTP)"]
    Drv --> FS["filesystem/ (MBR, FAT32, VFS)"]
```

See [docs/architecture.md](docs/architecture.md) for the full boot sequence and system diagrams.

## 4. Feature List & Implementation Status

| Subsystem | Features Implemented | Status |
| --- | --- | --- |
| **Boot & Core** | Multiboot v1 header, 2 MiB stack, C++ static constructors, COM1 serial, VGA 80x25 console, kernel panic/assert | Implemented (static verified; QEMU test pending Linux/Docker) |
| **GDT & HAL** | Flat 32-bit code/data GDT, segment register reload, 8/16/32-bit x86 I/O port classes | Implemented |
| **Interrupts** | 256-entry IDT, 8259A PIC remapping (`0x20–0x2F`), error-code-accurate CPU exception stubs, IRQ dispatch | Implemented |
| **Input & PCI** | PS/2 keyboard (scancode translation + ring buffer), PS/2 3-byte mouse, PCI bus/dev/fn & BAR discovery | Implemented |
| **Graphics & GUI** | VGA Mode 13h (`320x200x256`) hardware register driver, `GraphicsContext`, `Widget`, draggable `Window`, `Desktop` | Implemented (opt-in via `GRAPHICS=1`) |
| **Multitasking** | `CPUState` context switching via IRQ0 timer, `Task` (4 KiB stack), round-robin `TaskManager` | Implemented |
| **Memory** | 16-byte aligned kernel heap (`kmalloc`/`kfree`, coalescing, magic canary), 4 KiB frame bitmap, 16 MiB identity paging | Implemented |
| **Networking** | AMD Am79C973 PCI NIC, Ethernet II, ARP cache, IPv4 + RFC 1071 checksum, ICMP, UDP, TCP state machine, HTTP/1.0 | Implemented |
| **Storage & FS** | ATA PIO 28-bit LBA (read/write/flush), MBR parser, FAT32 (read-only mount, dir list, cluster chains), VFS | Implemented |
| **System Calls** | `INT 0x80` dispatcher (`sys_read`, `sys_write`, `sys_open`, `sys_close`, `sys_getpid`, `sys_yield`) | Implemented |

Detailed audit and verification status is tracked in [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md).

## 5. Hardware Interaction Model

All port-mapped I/O goes through `triton::hal` (`Port8Bit`, `Port8BitSlow`, `Port16Bit`, `Port32Bit`) wrapping inline `inb`/`outb`/`inw`/`outw`/`inl`/`outl`. Device drivers inherit from `drivers::Driver` and optionally `interrupts::InterruptHandler`, registered centrally in `DriverManager`.

## 6. Boot Sequence

1. GRUB2 verifies the Multiboot header in `boot/loader.s` and loads the ELF32 kernel at `0x00100000`.
2. `loader` disables interrupts (`cli`), sets `%esp` to the top of the 2 MiB `.bss` stack, runs global C++ constructors (`call_constructors`), and invokes `kernel_main(multiboot_info, magic)`.
3. `kernel_main` initializes COM1 serial, VGA console, GDT, heap, frame allocator, tasks, IDT/PIC, ATA/MBR/FAT32/VFS, `INT 0x80` syscalls, PS/2 drivers, PCI/NIC, and the networking stack, then runs in-kernel self-tests and enables interrupts (`sti`).

## 7. Kernel Architecture

Core services live in `kernel/core/` (`console.cpp`, `serial.cpp`, `panic.cpp`, `string.cpp`, `kernel.cpp`). Panic handling halts all interrupts (`cli; hlt`) and prints diagnostics to both VGA text memory and COM1 serial.

## 8. Memory Management

- **Kernel Heap** (`kernel/memory/heap.cpp`): Doubly-linked free/allocated chunk list with 16-byte alignment, block splitting, immediate coalescing on `kfree`, `0x54524954` canary validation, and freestanding global `operator new`/`delete`.
- **Physical Frames & Paging** (`kernel/memory/paging.cpp`): 4 KiB bitmap frame allocator (up to 128 MiB) and a 16 MiB identity-mapped 32-bit x86 `PagingManager`.
- See [docs/memory_and_scheduling.md](docs/memory_and_scheduling.md).

## 9. Interrupt Handling

`kernel/interrupts/interruptstubs.s` distinguishes CPU exceptions that push a hardware error code (`0x08`, `0x0A–0x0E`, `0x11`) from those that do not, ensuring an exact `CPUState` layout across exceptions, remapped PIC IRQs (`0x20–0x2F`), and `INT 0x80`. See [docs/interrupts_and_drivers.md](docs/interrupts_and_drivers.md).

## 10. Multitasking

Preemptive round-robin scheduling is driven by PIT IRQ0 (`0x20`). `InterruptManager` passes the saved `CPUState*` to `TaskManager::Schedule()`, which returns the next runnable task's stack pointer for `interruptstubs.s` to load into `%esp` before `iret`.

## 11. Graphics Subsystem

`VideoGraphicsArray` programs the VGA Misc, Sequencer, CRTC, Graphics Controller, and Attribute Controller registers into standard **Mode 13h (`320x200x256`)** at linear framebuffer `0xA0000`. Built on `GraphicsContext`, the GUI layer (`graphics/`) provides `Widget`, `CompositeWidget`, draggable `Window`s with title bars, and a mouse-driven `Desktop`. Build with `make iso GRAPHICS=1` to boot directly into the GUI desktop.

## 12. Networking Architecture

Backed by the **AMD Am79C973 (PCnet-FAST III)** PCI Ethernet NIC driver (`VID 0x1022`, `DID 0x2000`), TRITON implements `Ethernet II -> ARP -> IPv4 -> ICMP / UDP / TCP -> HTTP/1.0`. See [docs/networking.md](docs/networking.md) for architecture diagrams and protocol limitations.

## 13. Storage and FAT32

`AdvancedTechnologyAttachment` communicates with IDE/ATA disks over 28-bit LBA PIO (`0x1F0`). `MbrParser` validates `0xAA55` and partition bounds, `Fat32FileSystem` mounts FAT32 partitions (`0x0B`/`0x0C`), lists root entries, and follows cluster chains to read files through `VirtualFileSystem`. See [docs/storage_and_syscalls.md](docs/storage_and_syscalls.md).

## 14. System Call Architecture

`SyscallHandler` intercepts `INT 0x80` using the IA-32 register convention (`EAX` = syscall number, `EBX/ECX/EDX` = arguments) and implements a clearly defined POSIX-like subset: `sys_read`, `sys_write`, `sys_open`, `sys_close`, `sys_getpid`, and `sys_yield`.

## 15. Repository Structure

```text
triton/
├── boot/                   # Multiboot v1 entry (loader.s) & custom linker script (linker.ld)
├── include/triton/         # Modular public headers (common, core, hal, gdt, interrupts, memory,
│                           #   multitasking, syscall, drivers, graphics, networking, filesystem)
├── kernel/                 # Core kernel, HAL, GDT, IDT/PIC, heap/paging, scheduler, syscalls, drivers
├── graphics/               # GUI Widget, Window, and Desktop implementations
├── networking/             # Ethernet, ARP, IPv4, ICMP, UDP, TCP, HTTP implementations
├── filesystem/             # MBR partition parser, FAT32 reader, and VFS
├── tests/                  # In-kernel self-tests & Python static/structural verification suite
├── scripts/                # Disk image creation, headless QEMU test, and GDB debug helpers
├── iso/boot/grub/          # GRUB2 Multiboot configuration
├── docs/                   # Subsystem documentation with Mermaid diagrams
├── Dockerfile              # Reproducible Ubuntu 24.04 32-bit build + QEMU test environment
├── Makefile                # Modular build system
├── IMPLEMENTATION_STATUS.md
└── README.md
```

## 16. Dependencies

On Debian/Ubuntu/Linux Mint:

```bash
sudo apt-get update
sudo apt-get install g++ g++-multilib binutils make grub-pc-bin xorriso \
                     mtools dosfstools parted qemu-system-x86 gdb python3
```

Alternatively, use the included `Dockerfile` for a zero-setup reproducible environment.

## 17. Build Instructions

```bash
# Compile ELF32 kernel binary (build/triton.bin)
make all

# Build bootable GRUB ISO image (build/triton.iso)
make iso

# Build bootable ISO with VGA Mode 13h GUI Desktop enabled
make iso GRAPHICS=1

# Create a 32 MiB MBR + FAT32 test disk image (build/triton_disk.img)
make disk

# Clean all build artifacts
make clean
```

## 18. QEMU Execution Instructions

```bash
# Boot TRITON in QEMU with serial console, PCnet NIC, and optional FAT32 disk
make run
```

Or run QEMU directly:

```bash
qemu-system-i386 -cdrom build/triton.iso -m 64M -serial stdio \
    -netdev user,id=net0 -device pcnet,netdev=net0 \
    -drive file=build/triton_disk.img,format=raw,index=0,media=disk
```

## 19. GDB Debugging Instructions

```bash
# Terminal 1: Start QEMU paused with GDB server on tcp::1234
make debug

# Terminal 2: Attach GDB with kernel symbols
gdb build/triton.bin -ex "target remote :1234" -ex "break kernel_main" -ex "continue"
```

## 20. Testing Instructions

```bash
# Host-side static, freestanding, include-cycle, and protocol checks (Windows/Linux/macOS)
python3 tests/verify_project.py

# Automated headless QEMU boot + serial self-test verification (Linux/WSL/Docker)
make test

# Reproducible containerized build & test via Docker
docker build -t triton-os . && docker run --rm triton-os
```

## 21. Known Limitations

- **Privilege Isolation**: Tasks and `INT 0x80` syscalls currently run in Ring 0; Ring-3 user-mode processes and per-process virtual address space isolation are not yet implemented.
- **Paging**: `PagingManager` implements 16 MiB identity-mapped kernel paging and is not enabled by default at boot.
- **FAT32**: Supports read-only 8.3 root-directory lookup and cluster-chain reading; Long File Names (LFN), subdirectories, and file creation/writing are not yet implemented.
- **TCP/IP**: IPv4 fragmentation, TCP retransmission timers, congestion control, and TLS/HTTPS are not implemented.
- **POSIX Subset**: Only `read`, `write`, `open`, `close`, `getpid`, and `yield` are exposed; TRITON does not claim full POSIX compliance.

## 22. Development Roadmap

1. Enable `PagingManager` by default and add higher-half kernel mapping.
2. Implement Ring-3 user mode (TSS, user GDT descriptors, ELF32 user binary loader).
3. Extend FAT32 with subdirectory traversal, LFN decoding, and write support.
4. Add TCP retransmission timers and DHCP/DNS client support.
5. Add double-buffered VBE/LFB high-resolution graphics mode alongside VGA Mode 13h.

## 23. References & Acknowledgements

- [Write Your Own Operating System](http://wyoos.org)
- [OSDev Wiki](https://wiki.osdev.org)
- [Lowlevel.eu](https://www.lowlevel.eu)
- Intel 64 and IA-32 Architectures Software Developer's Manual (Vol. 3A)
