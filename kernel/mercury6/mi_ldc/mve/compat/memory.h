#ifndef _MVE_COMPAT_MEMORY_H_
#define _MVE_COMPAT_MEMORY_H_

#include <stddef.h>

extern "C"
{
    void *memcpy(void *dest, const void *src, size_t n);
    void *memset(void *s, int c, size_t n);
}

#endif
