// The compiler may call these even in code that uses no C runtime.
#include <stddef.h>
extern "C" {
void* memcpy(void* d, const void* s, size_t n) {
    for (size_t i = 0; i < n; ++i) ((volatile char*)d)[i] = ((const char*)s)[i];
    return d;
}
void* memset(void* d, int c, size_t n) {
    for (size_t i = 0; i < n; ++i) ((volatile char*)d)[i] = (char)c;
    return d;
}
int _fltused = 0;
}
