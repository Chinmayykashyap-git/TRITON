/*
 * TRITON Operating System — Main Kernel Entry
 * Integrates Phases 1–6: Boot, GDT, IDT/PIC, Drivers, PCI, VGA/GUI,
 * Multitasking, Heap/Paging, Networking, ATA/MBR/FAT32/VFS, and Syscalls.
 */

#include <triton/common/types.h>
#include <triton/common/multiboot.h>
#include <triton/common/string.h>
#include <triton/core/console.h>
#include <triton/core/serial.h>
#include <triton/core/panic.h>
#include <triton/gdt/gdt.h>
#include <triton/memory/heap.h>
#include <triton/memory/paging.h>
#include <triton/multitasking/multitasking.h>
#include <triton/interrupts/interrupts.h>
#include <triton/syscall/syscall.h>
#include <triton/drivers/driver.h>
#include <triton/drivers/keyboard.h>
#include <triton/drivers/mouse.h>
#include <triton/drivers/pci.h>
#include <triton/drivers/vga.h>
#include <triton/drivers/ata.h>
#include <triton/drivers/amd_am79c973.h>
#include <triton/graphics/desktop.h>
#include <triton/graphics/window.h>
#include <triton/networking/ethernet.h>
#include <triton/networking/arp.h>
#include <triton/networking/ipv4.h>
#include <triton/networking/icmp.h>
#include <triton/networking/udp.h>
#include <triton/networking/tcp.h>
#include <triton/filesystem/partition.h>
#include <triton/filesystem/fat32.h>
#include <triton/filesystem/vfs.h>
#include "../../tests/kernel_selftest.h"

using namespace triton;

typedef void (*constructor)();
extern "C" constructor start_ctors;
extern "C" constructor end_ctors;

extern "C" void call_constructors() {
    for (constructor* i = &start_ctors; i != &end_ctors; ++i) {
        (*i)();
    }
}

namespace {

class ConsoleKeyboardHandler : public drivers::KeyboardEventHandler {
public:
    void OnKeyDown(char c) override {
        core::Console::PutChar(c);
    }
};

class ConsoleMouseHandler : public drivers::MouseEventHandler {
public:
    void OnMouseMove(int32_t, int32_t) override {}
};

void BackgroundTaskA() {
    volatile uint32_t counter = 0;
    for (;;) {
        ++counter;
        if ((counter % 50000000U) == 0) {
            syscall::sys_yield();
        }
    }
}

void BackgroundTaskB() {
    volatile uint32_t counter = 0;
    for (;;) {
        ++counter;
        if ((counter % 50000000U) == 0) {
            syscall::sys_yield();
        }
    }
}

} // namespace

extern "C" void kernel_main(const void* multiboot_structure, uint32_t magic_number) {
    // 1. Initialize Serial (COM1) and VGA Text Console
    core::Serial::Initialize(core::COM1_PORT);
    core::Console::Initialize();
    core::Console::SetColor(core::VgaColor::LightCyan, core::VgaColor::Black);
    core::kprint("============================================================\n");
    core::kprint("  TRITON — Modular 32-bit x86 Operating System              \n");
    core::kprint("============================================================\n");
    core::Console::SetColor(core::VgaColor::LightGrey, core::VgaColor::Black);

    // 2. Verify Multiboot v1 Bootloader Magic
    if (magic_number != MULTIBOOT_BOOTLOADER_MAGIC) {
        core::kprint("[BOOT] Invalid Multiboot magic: ");
        core::kprint_hex(magic_number);
        core::kprint("\n");
        TRITON_PANIC("Kernel must be loaded by a Multiboot v1 compliant bootloader");
    }
    const MultibootInfo* mb_info = static_cast<const MultibootInfo*>(multiboot_structure);
    core::kprint("[BOOT] Multiboot magic verified (0x2BADB002)\n");

    // 3. Global Descriptor Table (GDT)
    gdt::GlobalDescriptorTable gdt;
    core::kprint("[GDT ] Loaded 32-bit flat code/data segments\n");

    // 4. Kernel Heap & Physical Frame Allocator
    const uint32_t heap_start = 10 * 1024 * 1024; // 10 MiB
    uint32_t mem_upper_kb = (mb_info && (mb_info->flags & 0x1)) ? mb_info->mem_upper : (32 * 1024);
    uint32_t heap_size = (mem_upper_kb > 16 * 1024) ? (10 * 1024 * 1024) : (4 * 1024 * 1024);
    memory::MemoryManager heap(heap_start, heap_size);

    memory::PhysicalFrameAllocator pfa;
    pfa.MarkRegionFree(20 * 1024 * 1024, 16 * 1024 * 1024);
    core::kprint("[MEM ] Kernel heap initialized at ");
    core::kprint_hex(heap_start);
    core::kprint(" (");
    core::kprint_dec(static_cast<int32_t>(heap_size / (1024 * 1024)));
    core::kprint(" MiB)\n");

    // 5. Multitasking & Interrupt Descriptor Table (IDT + PIC 8259A)
    multitasking::TaskManager task_manager;
    multitasking::Task task_a(&gdt, BackgroundTaskA);
    multitasking::Task task_b(&gdt, BackgroundTaskB);
    task_manager.AddTask(&task_a);
    task_manager.AddTask(&task_b);

    interrupts::InterruptManager interrupt_mgr(0x20, &gdt, &task_manager);
    core::kprint("[IDT ] Interrupts & 8259A PIC remapped to 0x20..0x2F\n");

    // 6. Storage (ATA PIO) + MBR + FAT32 + VFS
    filesystem::Fat32FileSystem fat32;
    filesystem::VirtualFileSystem vfs;
    drivers::AdvancedTechnologyAttachment ata0m(true, 0x1F0);
    if (ata0m.Identify()) {
        core::kprint("[ATA ] Primary Master detected\n");
        filesystem::MasterBootRecord mbr;
        if (filesystem::MbrParser::ReadPartitions(&ata0m, mbr)) {
            core::kprint("[MBR ] Valid MBR partition table found\n");
            for (int i = 0; i < 4; ++i) {
                if (mbr.primary_partition[i].partition_id == 0x0B ||
                    mbr.primary_partition[i].partition_id == 0x0C) {
                    if (fat32.Mount(&ata0m, mbr.primary_partition[i].start_lba)) {
                        core::kprint("[FAT ] Mounted FAT32 partition\n");
                        fat32.ListRootDirectory();
                        vfs.AttachFat32(&fat32);
                        break;
                    }
                }
            }
        }
    } else {
        core::kprint("[ATA ] No Primary Master disk attached\n");
    }

    // 7. System Call Handler (INT 0x80)
    syscall::SyscallHandler syscalls(&interrupt_mgr, &task_manager, &vfs);
    core::kprint("[SYS ] INT 0x80 syscall dispatcher registered\n");

    // 8. Hardware Drivers & PCI Enumeration
    drivers::DriverManager driver_mgr;

#ifdef TRITON_GRAPHICS_MODE
    graphics::Desktop desktop(320, 200, 0x00, 0x00, 0xA8);
    graphics::Window win1(&desktop, 10, 10, 80, 50, 0xA8, 0x00, 0x00);
    graphics::Window win2(&desktop, 50, 40, 90, 60, 0x00, 0xA8, 0x00);
    desktop.AddChild(&win1);
    desktop.AddChild(&win2);
    drivers::KeyboardDriver keyboard(&interrupt_mgr, &desktop);
    drivers::MouseDriver mouse(&interrupt_mgr, &desktop);
#else
    ConsoleKeyboardHandler kb_handler;
    ConsoleMouseHandler mouse_handler;
    drivers::KeyboardDriver keyboard(&interrupt_mgr, &kb_handler);
    drivers::MouseDriver mouse(&interrupt_mgr, &mouse_handler);
#endif

    driver_mgr.AddDriver(&keyboard);
    driver_mgr.AddDriver(&mouse);

    drivers::PeripheralComponentInterconnectController pci;
    pci.SelectDrivers(&driver_mgr, &interrupt_mgr);

    core::kprint("[DRV ] Activating ");
    core::kprint_dec(static_cast<int32_t>(driver_mgr.Count()));
    core::kprint(" registered drivers\n");
    driver_mgr.ActivateAll();

    // 8b. Initialize Networking Stack if AMD Am79C973 NIC was bound
    drivers::AmdAm79c973* nic = static_cast<drivers::AmdAm79c973*>(pci.GetNetworkDriver());
    networking::EtherFrameProvider* eth = nullptr;
    networking::AddressResolutionProtocol* arp = nullptr;
    networking::InternetProtocolProvider* ipv4 = nullptr;
    networking::InternetControlMessageProtocol* icmp = nullptr;
    networking::UserDatagramProtocolProvider* udp = nullptr;
    networking::TransmissionControlProtocolProvider* tcp = nullptr;
    if (nic != nullptr) {
        // Default QEMU user-mode networking: guest 10.0.2.15, gateway 10.0.2.2, mask 255.255.255.0
        uint32_t ip_be      = (15U << 24) | (2U << 16) | (0U << 8) | 10U;
        uint32_t gateway_be = (2U  << 24) | (2U << 16) | (0U << 8) | 10U;
        uint32_t subnet_be  = (0U  << 24) | (255U << 16) | (255U << 8) | 255U;
        nic->SetIpAddress(ip_be);

        eth  = new networking::EtherFrameProvider(nic);
        arp  = new networking::AddressResolutionProtocol(eth);
        ipv4 = new networking::InternetProtocolProvider(eth, arp, gateway_be, subnet_be);
        icmp = new networking::InternetControlMessageProtocol(ipv4);
        udp  = new networking::UserDatagramProtocolProvider(ipv4);
        tcp  = new networking::TransmissionControlProtocolProvider(ipv4);
        (void)icmp;
        (void)udp;
        (void)tcp;
        core::kprint("[NET ] Ethernet/ARP/IPv4/ICMP/UDP/TCP stack active (10.0.2.15)\n");
    } else {
        core::kprint("[NET ] No supported PCI NIC detected\n");
    }

    // 9. Run Automated In-Kernel Self-Tests
    tests::RunKernelSelfTests(heap, pfa, task_manager);

    // 10. Enable Hardware Interrupts & Verify INT 0x80 Syscall
    interrupt_mgr.Activate();
    const char* boot_msg = "[SYS ] INT 0x80 sys_write operational\n";
    syscall::sys_write(1, boot_msg, strlen(boot_msg));

    core::kprint("[TRITON] Kernel boot complete. Entering idle loop.\n");

#ifdef TRITON_GRAPHICS_MODE
    drivers::VideoGraphicsArray vga;
    if (vga.SetMode(320, 200, 8)) {
        for (;;) {
            desktop.Draw(&vga);
        }
    }
#endif

    for (;;) {
        __asm__ volatile("hlt");
    }
}
