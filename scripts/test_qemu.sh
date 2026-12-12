#!/usr/bin/env bash
# Automated headless QEMU boot and serial output verification for TRITON OS.
set -euo pipefail

ISO="${1:-build/triton.iso}"
LOG="build/qemu_serial.log"

if [ ! -f "$ISO" ]; then
    echo "[ERROR] ISO image not found: $ISO"
    exit 1
fi

echo "[TEST] Booting TRITON in headless QEMU (timeout 8s)..."
timeout 8s qemu-system-i386 \
    -cdrom "$ISO" \
    -m 64M \
    -display none \
    -serial file:"$LOG" \
    -netdev user,id=net0 \
    -device pcnet,netdev=net0 \
    -no-reboot || true

echo "--- Serial Output ---"
cat "$LOG"
echo "---------------------"

REQUIRED_MARKERS=(
    "Multiboot magic verified"
    "Loaded 32-bit flat code/data segments"
    "Kernel heap initialized"
    "Interrupts & 8259A PIC remapped"
    "PASS: Kernel Heap Alloc/Free/Coalesce"
    "PASS: Physical Frame Allocator"
    "PASS: IPv4 Checksum & HTTP Parser"
    "PASS: MBR & FAT32 BPB Parsers"
    "INT 0x80 sys_write operational"
    "Kernel boot complete"
)

for marker in "${REQUIRED_MARKERS[@]}"; do
    if ! grep -q "$marker" "$LOG"; then
        echo "[FAIL] Missing expected boot marker: $marker"
        exit 1
    fi
done

if grep -q "\[TEST\] FAIL:" "$LOG"; then
    echo "[FAIL] One or more kernel self-tests failed!"
    exit 1
fi

echo "[PASS] All TRITON QEMU boot and self-test assertions succeeded."
