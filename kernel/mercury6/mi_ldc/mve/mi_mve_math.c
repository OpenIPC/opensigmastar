#include <arm_neon.h>

void MVE_MulF32(const float *pf32Src0, const float *pf32Src1, float *pf32Dst, int s32Len)
{
    int i;

    for (i = 0; i < s32Len; i += 4)
        vst1q_f32(pf32Dst + i, vmulq_f32(vld1q_f32(pf32Src0 + i), vld1q_f32(pf32Src1 + i)));
}

void MVE_ScaleF32(const float *pf32Src, float f32Scale, float *pf32Dst, int s32Len)
{
    int i;
    float32x4_t scale = vdupq_n_f32(f32Scale);

    for (i = 0; i < s32Len; i += 4)
        vst1q_f32(pf32Dst + i, vmulq_f32(scale, vld1q_f32(pf32Src + i)));
}
