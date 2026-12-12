#ifndef TRITON_CORE_CONSOLE_H
#define TRITON_CORE_CONSOLE_H

#include <triton/common/types.h>

namespace triton {
namespace core {

enum class VgaColor : uint8_t {
    Black        = 0x0,
    Blue         = 0x1,
    Green        = 0x2,
    Cyan         = 0x3,
    Red          = 0x4,
    Magenta      = 0x5,
    Brown        = 0x6,
    LightGrey    = 0x7,
    DarkGrey     = 0x8,
    LightBlue    = 0x9,
    LightGreen   = 0xA,
    LightCyan    = 0xB,
    LightRed     = 0xC,
    LightMagenta = 0xD,
    Yellow       = 0xE,
    White        = 0xF
};

class Console {
public:
    static constexpr uint8_t WIDTH  = 80;
    static constexpr uint8_t HEIGHT = 25;

    static void Initialize();
    static void Clear();
    static void SetColor(VgaColor fg, VgaColor bg);
    static void PutChar(char c);
    static void Write(const char* str);
    static void WriteHex(uint32_t value);
    static void WriteHex8(uint8_t value);
    static void WriteDec(int32_t value);
    static void WriteUInt(uint32_t value);
    static void SetSerialMirror(bool enabled);

private:
    static void ScrollIfNeeded();
    static uint16_t* const video_memory_;
    static uint8_t cursor_x_;
    static uint8_t cursor_y_;
    static uint8_t attribute_;
    static bool serial_mirror_;
};

// Convenience kernel logging helpers (mirrors to COM1 when enabled)
void kprint(const char* str);
void kprint_hex(uint32_t val);
void kprint_hex8(uint8_t val);
void kprint_dec(int32_t val);

} // namespace core
} // namespace triton

#endif // TRITON_CORE_CONSOLE_H
