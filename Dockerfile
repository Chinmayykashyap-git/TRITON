# Reproducible 32-bit x86 build and QEMU test environment for TRITON OS
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ \
    g++-multilib \
    binutils \
    make \
    grub-pc-bin \
    grub-common \
    xorriso \
    mtools \
    dosfstools \
    parted \
    qemu-system-x86 \
    gdb \
    python3 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
COPY . /workspace

CMD ["make", "test"]
