#include <arm_neon.h>
#include "../../../../include/common/mhal_common.h"

MS_U32 MHAL_NEON_VENC_ACCMAP(MS_U8 *pCustomMap, MS_S32 size, MS_S32 *sumqp);

MS_U32 MHAL_NEON_VENC_ACCMAP(MS_U8 *pCustomMap, MS_S32 size, MS_S32 *sumqp)
{
    MS_U32 result_accum;
    uint8x16_t v0, v1, v2, v3;
    uint16x8_t acc16;
    uint32x4_t acc32;
    uint8x16_t mask;

    mask = vdupq_n_u8(0x3F);
    acc32 = vdupq_n_u32(0);

    while (size >= 64)
    {
        v0 = vandq_u8(vld1q_u8(pCustomMap), mask);
        v1 = vandq_u8(vld1q_u8(pCustomMap + 16), mask);
        v2 = vandq_u8(vld1q_u8(pCustomMap + 32), mask);
        v3 = vandq_u8(vld1q_u8(pCustomMap + 48), mask);
        size -= 64;
        pCustomMap += 64;

        acc16 = vpaddlq_u8(v0);
        acc16 = vpadalq_u8(acc16, v1);
        acc16 = vpadalq_u8(acc16, v2);
        acc16 = vpadalq_u8(acc16, v3);
        acc32 = vpadalq_u16(acc32, acc16);
    }

    result_accum = vgetq_lane_u32(acc32, 0) + vgetq_lane_u32(acc32, 1) + vgetq_lane_u32(acc32, 2) + vgetq_lane_u32(acc32, 3);

    while (size > 0)
    {
        result_accum += (*pCustomMap & 0x3F);
        pCustomMap++;
        size--;
    }

    *sumqp = result_accum;

    return 0;
}
EXPORT_SYMBOL(MHAL_NEON_VENC_ACCMAP);
