#include <arm_neon.h>
#include "FastOperation.h"

void inner_product(float *in1, float *in2, float *out, int length)
{
    int i;
    float32x4_t a;
    float32x4_t b;
    float32x4_t c;

    for (i = 0; i < length; i += 4)
    {
        a = vld1q_f32(in1 + i);
        b = vld1q_f32(in2 + i);
        c = vmulq_f32(a, b);
        vst1q_f32(out + i, c);
    }
    for (; i < length; i++)
        out[i] = in1[i] * in2[i];
}

void constant_mul(float *in1, const float const_in2, float *out, int length)
{
    int i;
    float32x4_t a;
    float32x4_t b = vdupq_n_f32(const_in2);
    float32x4_t c;

    for (i = 0; i < length; i += 4)
    {
        a = vld1q_f32(in1 + i);
        c = vmulq_f32(a, b);
        vst1q_f32(out + i, c);
    }
    for (; i < length; i++)
        out[i] = in1[i] * const_in2;
}
