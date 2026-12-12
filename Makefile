# TRITON Operating System — Modular 32-bit x86 Build System

CXX      ?= g++
AS       ?= as
LD       ?= ld
QEMU     ?= qemu-system-i386
GRUB_MK  ?= grub-mkrescue

BUILD_DIR := build
ISO_DIR   := iso
KERNEL    := $(BUILD_DIR)/triton.bin
ISO_IMAGE := $(BUILD_DIR)/triton.iso
DISK_IMG  := $(BUILD_DIR)/triton_disk.img

# Optional: set GRAPHICS=1 to boot into VGA Mode 13h desktop
GRAPHICS ?= 0
EXTRA_FLAGS :=
ifeq ($(GRAPHICS),1)
EXTRA_FLAGS += -DTRITON_GRAPHICS_MODE
endif

CXXFLAGS := -m32 -std=c++17 -Iinclude -ffreestanding -fno-use-cxa-atexit \
            -nostdlib -fno-builtin -fno-rtti -fno-exceptions \
            -fno-leading-underscore -fno-stack-protector -fno-pic \
            -Wall -Wextra -Wno-write-strings -O2 $(EXTRA_FLAGS)
ASFLAGS  := --32
LDFLAGS  := -m elf_i386 -T boot/linker.ld

ASM_SRCS := \
	boot/loader.s \
	kernel/interrupts/interruptstubs.s

CPP_SRCS := \
	kernel/core/kernel.cpp \
	kernel/core/string.cpp \
	kernel/core/serial.cpp \
	kernel/core/console.cpp \
	kernel/core/panic.cpp \
	kernel/hal/port.cpp \
	kernel/gdt/gdt.cpp \
	kernel/interrupts/interrupts.cpp \
	kernel/memory/heap.cpp \
	kernel/memory/paging.cpp \
	kernel/multitasking/multitasking.cpp \
	kernel/syscall/syscall.cpp \
	kernel/drivers/driver.cpp \
	kernel/drivers/keyboard.cpp \
	kernel/drivers/mouse.cpp \
	kernel/drivers/pci.cpp \
	kernel/drivers/vga.cpp \
	kernel/drivers/ata.cpp \
	kernel/drivers/amd_am79c973.cpp \
	graphics/widget.cpp \
	graphics/window.cpp \
	graphics/desktop.cpp \
	networking/ethernet.cpp \
	networking/arp.cpp \
	networking/ipv4.cpp \
	networking/icmp.cpp \
	networking/udp.cpp \
	networking/tcp.cpp \
	networking/http.cpp \
	filesystem/partition.cpp \
	filesystem/fat32.cpp \
	filesystem/vfs.cpp \
	tests/kernel_selftest.cpp

OBJS := $(patsubst %.s,$(BUILD_DIR)/%.o,$(ASM_SRCS)) \
        $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(CPP_SRCS))

.PHONY: all clean iso run debug disk test verify

all: $(KERNEL)

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(KERNEL): boot/linker.ld $(OBJS)
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

iso: $(ISO_IMAGE)

$(ISO_IMAGE): $(KERNEL) $(ISO_DIR)/boot/grub/grub.cfg
	@mkdir -p $(BUILD_DIR)/isodir/boot/grub
	cp $(KERNEL) $(BUILD_DIR)/isodir/boot/triton.bin
	cp $(ISO_DIR)/boot/grub/grub.cfg $(BUILD_DIR)/isodir/boot/grub/grub.cfg
	$(GRUB_MK) -o $(ISO_IMAGE) $(BUILD_DIR)/isodir

disk:
	bash scripts/create_disk.sh $(DISK_IMG)

run: $(ISO_IMAGE)
	$(QEMU) -cdrom $(ISO_IMAGE) -m 64M -serial stdio \
		-netdev user,id=net0 -device pcnet,netdev=net0 \
		$(if $(wildcard $(DISK_IMG)),-drive file=$(DISK_IMG),format=raw,index=0,media=disk,)

debug: $(ISO_IMAGE)
	bash scripts/debug_qemu.sh $(ISO_IMAGE) $(KERNEL)

test: $(ISO_IMAGE)
	bash scripts/test_qemu.sh $(ISO_IMAGE)

verify:
	python3 tests/verify_project.py

clean:
	rm -rf $(BUILD_DIR)
