#ifdef __KERNEL__
#include <linux/types.h>
#include <linux/string.h>
#else
#include <stdint.h>
#include <string.h>
#endif

#define MVE_MEMCPY_NEON_COPY(pld_offset)                                                                           \
    asm volatile("1:                             \n"                                                               \
                 "    pld     [%1, #" #pld_offset "] \n"                                                           \
                 "    vldmia  %1!, {d0-d7}        \n"                                                              \
                 "    vstmia  %0!, {d0-d7}        \n"                                                              \
                 "    subs    %2, %2, #1          \n"                                                              \
                 "    bne     1b                  \n"                                                              \
                 : "+r"(pu8Dst), "+r"(pu8Src), "+r"(u32Blocks)                                                     \
                 :                                                                                                 \
                 : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "cc", "memory")

void *MVE_Memcpy(void *pDst, const void *pSrc, uint32_t u32Size)
{
    uint8_t *pu8Dst = pDst;
    const uint8_t *pu8Src = pSrc;
    uint32_t u32Head;
    uint32_t u32Blocks;
    uint32_t u32Remain;

    if (u32Size < 256 || (((uintptr_t)pDst ^ (uintptr_t)pSrc) & 3))
        return memcpy(pDst, pSrc, u32Size);

    u32Head = 64 - ((uintptr_t)pu8Dst & 63);
    memcpy(pu8Dst, pu8Src, u32Head);
    pu8Dst += u32Head;
    pu8Src += u32Head;
    u32Size -= u32Head;

    u32Blocks = u32Size >> 6;
    u32Remain = u32Size & 63;

    switch ((uintptr_t)pu8Src & 63)
    {
        case 4:
        case 8:
        case 12:
            MVE_MEMCPY_NEON_COPY(204);
            break;
        default:
            MVE_MEMCPY_NEON_COPY(192);
            break;
    }

    if (u32Remain)
        memcpy(pu8Dst, pu8Src, u32Remain);

    return pDst;
}
