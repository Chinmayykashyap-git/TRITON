# Storage, FAT32 Filesystem & System Calls

## Storage & Filesystem Architecture

```mermaid
flowchart TD
    Syscall["INT 0x80 Syscalls\n(sys_open, sys_read, sys_close)"] --> VFS["VirtualFileSystem\n(FD Table 3..15)"]
    VFS --> FAT["Fat32FileSystem\n(BPB Parser, Cluster Chain, 8.3 Lookup)"]
    FAT --> MBR["MbrParser\n(MBR Magic 0xAA55 + Partition Bounds)"]
    MBR --> ATA["AdvancedTechnologyAttachment\n(ATA PIO 28-bit LBA Read28/Write28/Flush)"]
```

### Supported Storage Features
- **ATA PIO**: 28-bit LBA `Identify()`, `Read28()`, `Write28()`, and `Flush()` with bounded busy-wait timeouts so absent drives fail cleanly without hanging boot.
- **MBR**: Parses the 512-byte Master Boot Record, verifies `0xAA55` signature, and validates partition LBA bounds against 32-bit overflow.
- **FAT32**: Parses `BiosParameterBlock32`, lists root directory entries (skipping deleted `0xE5` and LFN `0x0F` entries), resolves 8.3 filenames, and follows FAT cluster chains (`0x0FFFFFF8` EOC) to read files. FAT32 write support is not yet implemented (read-only mount).

## System Call Interface (`INT 0x80`)

TRITON uses an IA-32 Linux-inspired software interrupt ABI (`EAX` = syscall number, `EBX`/`ECX`/`EDX` = arguments, `EAX` = return value). Note that TRITON currently executes tasks in Ring 0; `INT 0x80` provides a clean kernel-service boundary rather than hardware Ring-3 privilege isolation.

| Number | Name | Arguments | Description |
| --- | --- | --- | --- |
| `3` | `SYS_READ` | `fd, buf, len` | Read bytes from an open VFS file descriptor |
| `4` | `SYS_WRITE` | `fd, buf, len` | Write bytes to stdout (`1`) or stderr (`2`) |
| `5` | `SYS_OPEN` | `name_8_3` | Open a FAT32 root file by 8.3 name |
| `6` | `SYS_CLOSE` | `fd` | Close an open VFS file descriptor |
| `20` | `SYS_GETPID` | — | Return the active task ID |
| `158` | `SYS_YIELD` | — | Voluntarily yield CPU to the round-robin scheduler |
