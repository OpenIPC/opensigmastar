#include <arm_neon.h>

#include "FastOperation.h"

void inner_product(const float *a, const float *b, float *out, int num)
{
    int i;

    for (i = 0; i < num; i += 4)
        vst1q_f32(out + i, vmulq_f32(vld1q_f32(a + i), vld1q_f32(b + i)));
}

void constant_mul(const float *in, float *out, int num, float value)
{
    const float32x4_t factor = vdupq_n_f32(value);
    int i;

    for (i = 0; i < num; i += 4)
        vst1q_f32(out + i, vmulq_f32(vld1q_f32(in + i), factor));
}
