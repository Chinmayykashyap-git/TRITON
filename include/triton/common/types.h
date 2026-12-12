#ifndef TRITON_COMMON_TYPES_H
#define TRITON_COMMON_TYPES_H

namespace triton {

using int8_t   = signed char;
using uint8_t  = unsigned char;
using int16_t  = short;
using uint16_t = unsigned short;
using int32_t  = int;
using uint32_t = unsigned int;
using int64_t  = long long;
using uint64_t = unsigned long long;

using size_t    = uint32_t;
using ssize_t   = int32_t;
using uintptr_t = uint32_t;
using intptr_t  = int32_t;

static_assert(sizeof(int8_t) == 1, "int8_t must be 1 byte");
static_assert(sizeof(uint8_t) == 1, "uint8_t must be 1 byte");
static_assert(sizeof(int16_t) == 2, "int16_t must be 2 bytes");
static_assert(sizeof(uint16_t) == 2, "uint16_t must be 2 bytes");
static_assert(sizeof(int32_t) == 4, "int32_t must be 4 bytes");
static_assert(sizeof(uint32_t) == 4, "uint32_t must be 4 bytes");
static_assert(sizeof(int64_t) == 8, "int64_t must be 8 bytes");
static_assert(sizeof(uint64_t) == 8, "uint64_t must be 8 bytes");

} // namespace triton

#endif // TRITON_COMMON_TYPES_H
