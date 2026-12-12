#include <triton/core/console.h>
#include <triton/core/serial.h>

namespace triton {
namespace core {

uint16_t* const Console::video_memory_ = reinterpret_cast<uint16_t*>(0x000B8000);
uint8_t Console::cursor_x_ = 0;
uint8_t Console::cursor_y_ = 0;
uint8_t Console::attribute_ = 0x07; // Light grey on black
bool Console::serial_mirror_ = true;

void Console::Initialize() {
    SetColor(VgaColor::LightGrey, VgaColor::Black);
    Clear();
}

void Console::SetColor(VgaColor fg, VgaColor bg) {
    attribute_ = static_cast<uint8_t>((static_cast<uint8_t>(bg) << 4) |
                                      (static_cast<uint8_t>(fg) & 0x0F));
}

void Console::SetSerialMirror(bool enabled) {
    serial_mirror_ = enabled;
}

void Console::Clear() {
    const uint16_t blank = static_cast<uint16_t>((attribute_ << 8) | ' ');
    for (uint16_t i = 0; i < WIDTH * HEIGHT; ++i) {
        video_memory_[i] = blank;
    }
    cursor_x_ = 0;
    cursor_y_ = 0;
}

void Console::ScrollIfNeeded() {
    if (cursor_y_ < HEIGHT) return;

    for (uint8_t y = 1; y < HEIGHT; ++y) {
        for (uint8_t x = 0; x < WIDTH; ++x) {
            video_memory_[(y - 1) * WIDTH + x] = video_memory_[y * WIDTH + x];
        }
    }

    const uint16_t blank = static_cast<uint16_t>((attribute_ << 8) | ' ');
    for (uint8_t x = 0; x < WIDTH; ++x) {
        video_memory_[(HEIGHT - 1) * WIDTH + x] = blank;
    }
    cursor_y_ = HEIGHT - 1;
}

void Console::PutChar(char c) {
    if (serial_mirror_ && Serial::IsInitialized()) {
        Serial::WriteChar(c);
    }

    if (c == '\n') {
        cursor_x_ = 0;
        ++cursor_y_;
        ScrollIfNeeded();
        return;
    }

    if (c == '\r') {
        cursor_x_ = 0;
        return;
    }

    if (c == '\b') {
        if (cursor_x_ > 0) {
            --cursor_x_;
            video_memory_[cursor_y_ * WIDTH + cursor_x_] =
                static_cast<uint16_t>((attribute_ << 8) | ' ');
        }
        return;
    }

    video_memory_[cursor_y_ * WIDTH + cursor_x_] =
        static_cast<uint16_t>((attribute_ << 8) | static_cast<uint8_t>(c));
    ++cursor_x_;
    if (cursor_x_ >= WIDTH) {
        cursor_x_ = 0;
        ++cursor_y_;
        ScrollIfNeeded();
    }
}

void Console::Write(const char* str) {
    if (!str) return;
    while (*str) {
        PutChar(*str++);
    }
}

void Console::WriteHex(uint32_t value) {
    static const char* hex = "0123456789ABCDEF";
    Write("0x");
    for (int i = 28; i >= 0; i -= 4) {
        PutChar(hex[(value >> i) & 0xF]);
    }
}

void Console::WriteHex8(uint8_t value) {
    static const char* hex = "0123456789ABCDEF";
    PutChar(hex[(value >> 4) & 0xF]);
    PutChar(hex[value & 0xF]);
}

void Console::WriteUInt(uint32_t value) {
    if (value == 0) {
        PutChar('0');
        return;
    }
    char buf[12];
    int idx = 0;
    while (value > 0) {
        buf[idx++] = static_cast<char>('0' + (value % 10));
        value /= 10;
    }
    for (int i = idx - 1; i >= 0; --i) {
        PutChar(buf[i]);
    }
}

void Console::WriteDec(int32_t value) {
    if (value < 0) {
        PutChar('-');
        uint32_t mag = static_cast<uint32_t>(-(value + 1)) + 1;
        WriteUInt(mag);
        return;
    }
    WriteUInt(static_cast<uint32_t>(value));
}

void kprint(const char* str) { Console::Write(str); }
void kprint_hex(uint32_t val) { Console::WriteHex(val); }
void kprint_hex8(uint8_t val) { Console::WriteHex8(val); }
void kprint_dec(int32_t val) { Console::WriteDec(val); }

} // namespace core
} // namespace triton
