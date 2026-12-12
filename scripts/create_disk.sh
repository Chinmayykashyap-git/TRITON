#!/usr/bin/env bash
# Creates a 32 MiB MBR-partitioned disk image with a FAT32 partition and sample file.
set -euo pipefail

IMG="${1:-build/triton_disk.img}"
mkdir -p "$(dirname "$IMG")"

dd if=/dev/zero of="$IMG" bs=1M count=32 status=none
parted -s "$IMG" mklabel msdos
parted -s "$IMG" mkpart primary fat32 1MiB 100%

# Format partition starting at sector 2048 (offset 1048576 bytes) using mtools
export MTOOLS_SKIP_CHECK=1
mkfs.fat -F 32 --offset=2048 "$IMG" >/dev/null
echo "Hello from TRITON FAT32!" | mcopy -i "${IMG}@@1048576" - ::HELLO.TXT

echo "[OK] Created FAT32 test disk image: $IMG"
