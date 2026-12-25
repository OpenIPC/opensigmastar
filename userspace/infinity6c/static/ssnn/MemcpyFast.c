#include <arm_neon.h>
#include <stdint.h>
#include <string.h>

#include "MemcpyFast.h"

#define BLOCK 64

void *memcpy_fast(void *dst, const void *src, size_t size)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    size_t head;

    if (size < 256 || (((uintptr_t)dst ^ (uintptr_t)src) & 3))
        return memcpy(dst, src, size);

    head = BLOCK - ((uintptr_t)d & (BLOCK - 1));
    memcpy(d, s, head);
    d += head;
    s += head;
    size -= head;

    for (; size >= BLOCK; size -= BLOCK)
    {
        __builtin_prefetch(s + 3 * BLOCK);
        vst1q_u32((uint32_t *)d, vld1q_u32((const uint32_t *)s));
        vst1q_u32((uint32_t *)(d + 16), vld1q_u32((const uint32_t *)(s + 16)));
        vst1q_u32((uint32_t *)(d + 32), vld1q_u32((const uint32_t *)(s + 32)));
        vst1q_u32((uint32_t *)(d + 48), vld1q_u32((const uint32_t *)(s + 48)));
        d += BLOCK;
        s += BLOCK;
    }
    if (size)
        memcpy(d, s, size);
    return dst;
}
