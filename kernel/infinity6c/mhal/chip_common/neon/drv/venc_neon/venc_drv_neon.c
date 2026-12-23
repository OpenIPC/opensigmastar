#include <arm_neon.h>

#include "../../../../include/common/mhal_common.h"

MS_U32 MHAL_NEON_AccQpMap(MS_U8 *pu8MapBuffer, MS_S32 u32Size, MS_S32 *u32QpSum)
{
    MS_U32     u32ResultAccum;
    uint8x16_t v0, v1, v2, v3;
    uint16x8_t stAcc16;
    uint32x4_t stAcc32;
    uint8x16_t stMask;

    stMask  = vdupq_n_u8(0x3F);
    stAcc32 = vdupq_n_u32(0);

    while (u32Size >= 64)
    {
        v0 = vandq_u8(vld1q_u8(pu8MapBuffer), stMask);
        v1 = vandq_u8(vld1q_u8(pu8MapBuffer + 16), stMask);
        v2 = vandq_u8(vld1q_u8(pu8MapBuffer + 32), stMask);
        v3 = vandq_u8(vld1q_u8(pu8MapBuffer + 48), stMask);
        u32Size -= 64;
        pu8MapBuffer += 64;

        stAcc16 = vpaddlq_u8(v0);
        stAcc16 = vpadalq_u8(stAcc16, v1);
        stAcc16 = vpadalq_u8(stAcc16, v2);
        stAcc16 = vpadalq_u8(stAcc16, v3);
        stAcc32 = vpadalq_u16(stAcc32, stAcc16);
    }

    u32ResultAccum = vgetq_lane_u32(stAcc32, 0) + vgetq_lane_u32(stAcc32, 1) + vgetq_lane_u32(stAcc32, 2)
                     + vgetq_lane_u32(stAcc32, 3);

    while (u32Size > 0)
    {
        MS_U8 u8Val = *pu8MapBuffer & 0x3F;

        u32ResultAccum += u8Val;
        pu8MapBuffer++;
        u32Size--;
    }

    *u32QpSum = u32ResultAccum;

    return 0;
}
EXPORT_SYMBOL(MHAL_NEON_AccQpMap);
