#include <stdint.h>
#include <string.h>
#include "MemcpyFast.h"

#define CACHE_LINE 64
#define FAST_MIN 256

#define COPY_LINES(d, s, n, ahead)                      \
    do                                                  \
    {                                                   \
        __asm__ __volatile__("1:\n"                     \
                             "pld [%1, #" ahead "]\n"   \
                             "vldmia %1!, {d0-d7}\n"    \
                             "vstmia %0!, {d0-d7}\n"    \
                             "subs %2, %2, #1\n"        \
                             "bne 1b\n"                 \
                             : "+r"(d), "+r"(s), "+r"(n) \
                             :                          \
                             : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "cc", "memory"); \
    } while (0)

void *memcpy_fast(void *destination, const void *source, size_t num)
{
    unsigned char *dst = (unsigned char *)destination;
    const unsigned char *src = (const unsigned char *)source;
    size_t offset, lines, rest;

    if (num < FAST_MIN || (((uintptr_t)source ^ (uintptr_t)destination) & 3) != 0)
        return memcpy(destination, source, num);

    offset = (uintptr_t)dst & (CACHE_LINE - 1);
    num = num - CACHE_LINE + offset;
    offset = CACHE_LINE - offset;
    memcpy(dst, src, offset);
    src += offset;
    dst += offset;
    lines = num / CACHE_LINE;
    rest = num & (CACHE_LINE - 1);

    switch ((uintptr_t)src & (CACHE_LINE - 1))
    {
    case 4:
    case 8:
    case 12:
        COPY_LINES(dst, src, lines, "204");
        break;
    default:
        COPY_LINES(dst, src, lines, "192");
        break;
    }

    if (rest)
        memcpy(dst, src, rest);

    return destination;
}
