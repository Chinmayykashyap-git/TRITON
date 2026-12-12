#!/usr/bin/env bash
# Launches TRITON in QEMU paused for GDB remote debugging on tcp::1234.
set -euo pipefail

ISO="${1:-build/triton.iso}"
KERNEL="${2:-build/triton.bin}"

echo "Starting QEMU GDB stub on localhost:1234..."
echo "In another terminal run:"
echo "  gdb $KERNEL -ex 'target remote :1234' -ex 'break kernel_main' -ex 'continue'"

qemu-system-i386 \
    -cdrom "$ISO" \
    -m 64M \
    -serial stdio \
    -s -S
