#include <stdbool.h>
#include <string.h>
#include "MemcpyFast.h"

#define CACHE_LINE 64
#define FAST_MIN 256

#define COPY_LINE(d, s, ahead)                                  \
    __asm__ __volatile__("pld [%1, #" ahead "]\n"               \
                         "vldmia %1!, {d0-d7}\n"                \
                         "vstmia %0!, {d0-d7}\n"                \
                         : "+r"(d), "+r"(s)                     \
                         :                                      \
                         : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "memory")

static bool is_both_address_align_to(unsigned int a, unsigned int b, int align)
{
    return ((a ^ b) & (align - 1)) == 0;
}

static int get_align_pedding(unsigned int address, int align)
{
    return align - (address & (align - 1));
}

void *memcpy_fast(void *destination, const void *source, size_t num)
{
    int line = CACHE_LINE;
    unsigned char *dst = destination;
    const unsigned char *src = source;
    int padding = 0;
    int lines;
    int rest;

    if (num < FAST_MIN || !is_both_address_align_to((unsigned int)destination, (unsigned int)source, 4))
        return memcpy(destination, source, num);

    padding = get_align_pedding((unsigned int)destination, line);
    memcpy(dst, src, padding);
    dst += padding;
    src += padding;
    lines = (num - padding) / line;
    rest = (num - padding) % line;

    padding = get_align_pedding((unsigned int)src, line);
    switch (padding)
    {
    case 52:
    case 56:
    case 60:
        while (lines-- > 0)
            COPY_LINE(dst, src, "204");
        break;
    default:
        while (lines-- > 0)
            COPY_LINE(dst, src, "192");
        break;
    }

    if (rest)
        memcpy(dst, src, rest);

    return destination;
}
