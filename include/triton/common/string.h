#ifndef TRITON_COMMON_STRING_H
#define TRITON_COMMON_STRING_H

#include <triton/common/types.h>

namespace triton {

void* memcpy(void* dest, const void* src, size_t n);
void* memmove(void* dest, const void* src, size_t n);
void* memset(void* dest, int value, size_t n);
int   memcmp(const void* a, const void* b, size_t n);

size_t strlen(const char* str);
int    strcmp(const char* a, const char* b);
int    strncmp(const char* a, const char* b, size_t n);
char*  strncpy(char* dest, const char* src, size_t n);

} // namespace triton

#endif // TRITON_COMMON_STRING_H
