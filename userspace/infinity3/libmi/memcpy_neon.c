#include <arm_neon.h>
#include <string.h>
#include "mi_sys.h"

/* 64 bytes at a time, with the source read ahead; the picture buffers are often not cached */
void *MI_SYS_MemcpyFast(void *dest, const void *src, size_t n)
{
    U8 *d = dest;
    const U8 *s = src;

    for (; n >= 64; n -= 64, d += 64, s += 64)
    {
        uint8x16_t a, b, c, e;

        __builtin_prefetch(s + 256);
        a = vld1q_u8(s);
        b = vld1q_u8(s + 16);
        c = vld1q_u8(s + 32);
        e = vld1q_u8(s + 48);
        vst1q_u8(d, a);
        vst1q_u8(d + 16, b);
        vst1q_u8(d + 32, c);
        vst1q_u8(d + 48, e);
    }
    for (; n >= 8; n -= 8, d += 8, s += 8)
        vst1_u8(d, vld1_u8(s));
    for (; n > 0; n--)
        *d++ = *s++;
    return dest;
}
