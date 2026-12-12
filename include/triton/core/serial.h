#ifndef TRITON_CORE_SERIAL_H
#define TRITON_CORE_SERIAL_H

#include <triton/common/types.h>

namespace triton {
namespace core {

constexpr uint16_t COM1_PORT = 0x3F8;

class Serial {
public:
    static bool Initialize(uint16_t port = COM1_PORT);
    static bool IsInitialized();
    static void WriteChar(char c);
    static void WriteString(const char* str);
    static void WriteHex(uint32_t value);
    static void WriteDec(int32_t value);

private:
    static bool IsTransmitEmpty();
    static uint16_t active_port_;
    static bool initialized_;
};

} // namespace core
} // namespace triton

#endif // TRITON_CORE_SERIAL_H
