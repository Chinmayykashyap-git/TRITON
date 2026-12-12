#ifndef TRITON_HAL_PORT_H
#define TRITON_HAL_PORT_H

#include <triton/common/types.h>

namespace triton {
namespace hal {

class Port {
protected:
    uint16_t port_number_;
    explicit Port(uint16_t port_number);
    ~Port();
};

class Port8Bit : public Port {
public:
    explicit Port8Bit(uint16_t port_number);
    ~Port8Bit();

    virtual void Write(uint8_t data);
    virtual uint8_t Read();

    static inline uint8_t Read8(uint16_t port) {
        uint8_t result;
        __asm__ volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
        return result;
    }

    static inline void Write8(uint16_t port, uint8_t data) {
        __asm__ volatile("outb %0, %1" : : "a"(data), "Nd"(port));
    }
};

class Port8BitSlow : public Port8Bit {
public:
    explicit Port8BitSlow(uint16_t port_number);
    ~Port8BitSlow();

    void Write(uint8_t data) override;

    static inline void Write8Slow(uint16_t port, uint8_t data) {
        __asm__ volatile("outb %0, %1\njmp 1f\n1: jmp 1f\n1:" : : "a"(data), "Nd"(port));
    }
};

class Port16Bit : public Port {
public:
    explicit Port16Bit(uint16_t port_number);
    ~Port16Bit();

    virtual void Write(uint16_t data);
    virtual uint16_t Read();

    static inline uint16_t Read16(uint16_t port) {
        uint16_t result;
        __asm__ volatile("inw %1, %0" : "=a"(result) : "Nd"(port));
        return result;
    }

    static inline void Write16(uint16_t port, uint16_t data) {
        __asm__ volatile("outw %0, %1" : : "a"(data), "Nd"(port));
    }
};

class Port32Bit : public Port {
public:
    explicit Port32Bit(uint16_t port_number);
    ~Port32Bit();

    virtual void Write(uint32_t data);
    virtual uint32_t Read();

    static inline uint32_t Read32(uint16_t port) {
        uint32_t result;
        __asm__ volatile("inl %1, %0" : "=a"(result) : "Nd"(port));
        return result;
    }

    static inline void Write32(uint16_t port, uint32_t data) {
        __asm__ volatile("outl %0, %1" : : "a"(data), "Nd"(port));
    }
};

} // namespace hal
} // namespace triton

#endif // TRITON_HAL_PORT_H
