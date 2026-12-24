#include <arm_neon.h>
#include "FastOperation.h"

void inner_product(float *in1, float *in2, float *out, int length)
{
    int i;

    for (i = 0; i < length; i += 4)
        vst1q_f32(out + i, vmulq_f32(vld1q_f32(in1 + i), vld1q_f32(in2 + i)));
}

void constant_mul(float *in1, const float const_in2, float *out, int length)
{
    float32x4_t mul = vdupq_n_f32(const_in2);
    int i;

    for (i = 0; i < length; i += 4)
        vst1q_f32(out + i, vmulq_f32(vld1q_f32(in1 + i), mul));
}
