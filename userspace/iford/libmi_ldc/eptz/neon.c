#include <arm_neon.h>
#include "neon.h"

void map2bin_map_float2Q15_neon(float *mapx, float *mapy, Q15 *mapx_Q15, Q15 *mapy_Q15, int size)
{
    int32x4_t val;
    int rest = size % 4;
    int i;
    int count = size - rest;

    i = 0;
retry:
    for (; i < count; i += 4)
    {
        val = vcvtq_s32_f32(vmulq_n_f32(vld1q_f32(mapx + i), 32768.0f));
        vst1q_s32(mapx_Q15 + i, val);
        val = vcvtq_s32_f32(vmulq_n_f32(vld1q_f32(mapy + i), 32768.0f));
        vst1q_s32(mapy_Q15 + i, val);
    }
    if (count > 0 && rest)
    {
        i -= 4 - rest;
        rest = 0;
        goto retry;
    }
}
