# Interrupt Handling & Driver Architecture

## Interrupt Flow

CPU exceptions (`0x00–0x13`) are separated into error-code and no-error-code stubs in `kernel/interrupts/interruptstubs.s` to preserve a uniform `CPUState` stack frame. The 8259A PIC is remapped from `0x08–0x0F` to `0x20–0x2F` so hardware IRQs do not collide with CPU exceptions.

```mermaid
flowchart TD
    HW["CPU Exception / Hardware IRQ / INT 0x80"] --> Stub["interruptstubs.s\n(Save CPUState)"]
    Stub --> Dispatch["InterruptManager::DoHandleInterrupt"]
    Dispatch -->|Handler Registered| Handler["InterruptHandler::HandleInterrupt\n(Keyboard, Mouse, NIC, Syscall)"]
    Dispatch -->|IRQ0 Timer| Sched["TaskManager::Schedule"]
    Dispatch -->|Vector < 0x20| Panic["TRITON_PANIC"]
    Handler --> EOI["Send EOI to Master/Slave 8259A PIC"]
    Sched --> EOI
    EOI --> Restore["interruptstubs.s\n(Restore CPUState + iret)"]
```

## Hardware Drivers

| Driver | Interface | Hardware Resource |
| --- | --- | --- |
| `Serial` | COM1 16550 UART | I/O Ports `0x3F8–0x3FD` |
| `Console` | VGA Text Mode (80x25) | MMIO `0x000B8000` |
| `VideoGraphicsArray` | VGA Mode 13h (320x200x256) | Ports `0x3C0–0x3DA`, FB `0xA0000` |
| `KeyboardDriver` | PS/2 Scancode Set 1 + Ring Buffer | Ports `0x60/0x64`, IRQ1 (`0x21`) |
| `MouseDriver` | PS/2 3-Byte Packet Decoder | Ports `0x60/0x64`, IRQ12 (`0x2C`) |
| `PeripheralComponentInterconnectController` | PCI Config Space & BARs | Ports `0xCF8/0xCFC` |
| `AmdAm79c973` | AMD PCnet-FAST III NIC | PCI VID `0x1022` DID `0x2000` |
| `AdvancedTechnologyAttachment` | ATA PIO 28-bit LBA | Ports `0x1F0–0x1F7`, `0x3F6` |
