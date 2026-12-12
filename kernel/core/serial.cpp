#include <triton/core/serial.h>
#include <triton/hal/port.h>

namespace triton {
namespace core {

using hal::Port8Bit;

uint16_t Serial::active_port_ = COM1_PORT;
bool Serial::initialized_ = false;

bool Serial::Initialize(uint16_t port) {
    active_port_ = port;

    Port8Bit::Write8(port + 1, 0x00); // Disable all interrupts
    Port8Bit::Write8(port + 3, 0x80); // Enable DLAB (set baud rate divisor)
    Port8Bit::Write8(port + 0, 0x03); // Set divisor to 3 (38400 baud) low byte
    Port8Bit::Write8(port + 1, 0x00); //                               high byte
    Port8Bit::Write8(port + 3, 0x03); // 8 bits, no parity, one stop bit (8N1)
    Port8Bit::Write8(port + 2, 0xC7); // Enable FIFO, clear them, 14-byte threshold
    Port8Bit::Write8(port + 4, 0x0B); // IRQs enabled, RTS/DSR set

    // Loopback test to verify UART presence
    Port8Bit::Write8(port + 4, 0x1E); // Enable loopback mode
    Port8Bit::Write8(port + 0, 0xAE); // Send test byte
    if (Port8Bit::Read8(port + 0) != 0xAE) {
        initialized_ = false;
        return false;
    }

    // Normal operation mode
    Port8Bit::Write8(port + 4, 0x0F);
    initialized_ = true;
    return true;
}

bool Serial::IsInitialized() {
    return initialized_;
}

bool Serial::IsTransmitEmpty() {
    return (Port8Bit::Read8(active_port_ + 5) & 0x20) != 0;
}

void Serial::WriteChar(char c) {
    if (!initialized_) return;
    if (c == '\n') {
        while (!IsTransmitEmpty()) {}
        Port8Bit::Write8(active_port_, '\r');
    }
    while (!IsTransmitEmpty()) {}
    Port8Bit::Write8(active_port_, static_cast<uint8_t>(c));
}

void Serial::WriteString(const char* str) {
    if (!initialized_ || !str) return;
    while (*str) {
        WriteChar(*str++);
    }
}

void Serial::WriteHex(uint32_t value) {
    static const char* hex = "0123456789ABCDEF";
    WriteString("0x");
    for (int i = 28; i >= 0; i -= 4) {
        WriteChar(hex[(value >> i) & 0xF]);
    }
}

void Serial::WriteDec(int32_t value) {
    if (value < 0) {
        WriteChar('-');
        uint32_t mag = static_cast<uint32_t>(-(value + 1)) + 1;
        char buf[12];
        int idx = 0;
        while (mag > 0) {
            buf[idx++] = static_cast<char>('0' + (mag % 10));
            mag /= 10;
        }
        for (int i = idx - 1; i >= 0; --i) WriteChar(buf[i]);
        return;
    }
    if (value == 0) {
        WriteChar('0');
        return;
    }
    char buf[12];
    int idx = 0;
    uint32_t uval = static_cast<uint32_t>(value);
    while (uval > 0) {
        buf[idx++] = static_cast<char>('0' + (uval % 10));
        uval /= 10;
    }
    for (int i = idx - 1; i >= 0; --i) WriteChar(buf[i]);
}

} // namespace core
} // namespace triton
