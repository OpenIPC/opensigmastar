#ifndef __AUDIO_NEON_H__
#define __AUDIO_NEON_H__

#include <arm_neon.h>

static inline uint32x4_t audio_greater(float32x4_t a, float32x4_t b)
{
    uint32x4_t mask;

    __asm__("vcgt.f32 %q0, %q1, %q2" : "=w"(mask) : "w"(a), "w"(b));
    return mask;
}

static inline uint32x4_t audio_greater_equal(float32x4_t a, float32x4_t b)
{
    uint32x4_t mask;

    __asm__("vcge.f32 %q0, %q1, %q2" : "=w"(mask) : "w"(a), "w"(b));
    return mask;
}

static inline float32x4_t audio_negate(float32x4_t a)
{
    return vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(a), vdupq_n_u32(0x80000000)));
}

static inline float32x4_t audio_mask(float32x4_t a, uint32x4_t mask)
{
    return vreinterpretq_f32_u32(vandq_u32(vreinterpretq_u32_f32(a), mask));
}

static inline float audio_sum_lanes(float32x4_t v)
{
    float32x2_t sum = vadd_f32(vget_low_f32(v), vget_high_f32(v));

    return vget_lane_f32(vpadd_f32(sum, sum), 0);
}

#endif
