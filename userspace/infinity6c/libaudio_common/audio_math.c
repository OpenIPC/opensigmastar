#include <math.h>
#include <string.h>

#include "audio_common.h"
#include "audio_neon.h"

static float32x4_t constant(uint32_t bits)
{
    return vreinterpretq_f32_u32(vdupq_n_u32(bits));
}

static float32x4_t polynomial(float32x4_t x, const uint32_t *coefficients, int count)
{
    float32x4_t y = constant(coefficients[0]);

    for (int i = 1; i < count; i++)
        y = vmlaq_f32(constant(coefficients[i]), y, x);
    return y;
}

static float32x4_t power_of_two(int32x4_t exponent)
{
    return vreinterpretq_f32_s32(vshlq_n_s32(vaddq_s32(exponent, vdupq_n_s32(127)), 23));
}

void audio_exp(const float *in, float *out, unsigned int count)
{
    static const uint32_t p[] = {0x39506967, 0x3ab743ce, 0x3c088908, 0x3d2aa9c1, 0x3e2aaaaa, 0x3f000000};
    unsigned int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t x, n, y, scale;

        x = vminq_f32(vld1q_f32(in + i), constant(0x42b0c0a5));
        x = vmaxq_f32(x, constant(0xc2b0c0a5));
        y = vmlaq_f32(vdupq_n_f32(0.5f), x, constant(0x3fb8aa3b));
        n = vcvtq_f32_s32(vcvtq_s32_f32(y));
        n = vsubq_f32(n, audio_mask(vdupq_n_f32(1.0f), audio_greater(n, y)));
        x = vmlsq_f32(x, n, constant(0x3f317218));
        scale = power_of_two(vcvtq_s32_f32(n));
        y = vmlaq_f32(x, polynomial(x, p, 6), vmulq_f32(x, x));
        vst1q_f32(out + i, vmlaq_f32(scale, y, scale));
    }
    for (; i < count; i++)
        out[i] = (float)exp(in[i]);
}

void audio_pow(const float *base, const float *exponent, float *out, unsigned int count)
{
    static const uint32_t p[] = {0xbd0d0cc5, 0x3ea2ecdd, 0xbf9da2c9, 0x4026537b, 0xc054bfad, 0x4047691a};
    static const uint32_t q[] = {0x3eaca418, 0x3f285ada, 0x3f803884};
    const float32x4_t one = vdupq_n_f32(1.0f);
    unsigned int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        uint32x4_t bits = vreinterpretq_u32_f32(vld1q_f32(base + i));
        float32x4_t m, e;
        int32x4_t n;

        m = vreinterpretq_f32_u32(vorrq_u32(vandq_u32(bits, vdupq_n_u32(0x7fffff)), vreinterpretq_u32_f32(one)));
        bits = vshrq_n_u32(vandq_u32(bits, vdupq_n_u32(0x7f800000)), 8);
        e = vsubq_f32(vreinterpretq_f32_u32(vorrq_u32(bits, vdupq_n_u32(0x43800000))), vdupq_n_f32(383.0f));
        e = vmlaq_f32(e, vsubq_f32(m, one), polynomial(m, p, 6));
        e = vmulq_f32(e, vld1q_f32(exponent + i));
        e = vminq_f32(e, vdupq_n_f32(129.0f));
        e = vmaxq_f32(e, constant(0xc2fdffff));
        n = vcvtq_s32_f32(vsubq_f32(e, vdupq_n_f32(0.5f)));
        e = vsubq_f32(e, vcvtq_f32_s32(n));
        vst1q_f32(out + i, vmulq_f32(polynomial(e, q, 3), power_of_two(n)));
    }
    for (; i < count; i++)
        out[i] = (float)pow(base[i], exponent[i]);
}

void audio_sin(const float *in, float *out, unsigned int count)
{
    static const uint32_t c[] = {0x37ccf5ce, 0xbab6061a, 0x3d2aaaa5};
    static const uint32_t s[] = {0xb94ca1f9, 0x3c08839e, 0xbe2aaaa3};
    unsigned int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t v = vld1q_f32(in + i), x = vabsq_f32(v), y, z, sine, cosine;
        uint32x4_t octant, negative;

        octant = vcvtq_u32_f32(vmulq_f32(x, constant(0x3fa2f983)));
        octant = vbicq_u32(vaddq_u32(octant, vdupq_n_u32(1)), vdupq_n_u32(1));
        y = vcvtq_f32_u32(octant);
        negative = veorq_u32(audio_greater(vdupq_n_f32(0.0f), v), vtstq_u32(octant, vdupq_n_u32(4)));
        x = vmlaq_f32(x, y, constant(0xbf490000));
        x = vmlaq_f32(x, y, constant(0xb97da000));
        x = vmlaq_f32(x, y, constant(0xb3222169));
        z = vmulq_f32(x, x);
        cosine = vmulq_f32(vmulq_f32(z, z), polynomial(z, c, 3));
        cosine = vaddq_f32(vmlsq_f32(cosine, z, vdupq_n_f32(0.5f)), vdupq_n_f32(1.0f));
        sine = vmlaq_f32(x, vmulq_f32(z, polynomial(z, s, 3)), x);
        x = vbslq_f32(vtstq_u32(octant, vdupq_n_u32(2)), cosine, sine);
        vst1q_f32(out + i, vbslq_f32(negative, audio_negate(x), x));
    }
    for (; i < count; i++)
        out[i] = (float)sin(in[i]);
}

void audio_log10(const float *in, float *out, unsigned int count)
{
    static const uint32_t p[] = {0x3d9021bb, 0xbdebd1b8, 0x3def251a, 0xbdfe5d4f, 0x3e11e9bf, 0xbe2aae50, 0x3e4cceac, 0xbe7ffffc, 0x3eaaaaaa};
    const float32x4_t zero = vdupq_n_f32(0.0f), one = vdupq_n_f32(1.0f);
    unsigned int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t x = vmaxq_f32(vld1q_f32(in + i), zero), m, e, y, z;
        uint32x4_t invalid = audio_greater_equal(zero, x), low;

        e = vcvtq_f32_s32(vsubq_s32(vshrq_n_s32(vreinterpretq_s32_f32(x), 23), vdupq_n_s32(127)));
        m = vreinterpretq_f32_u32(vorrq_u32(vandq_u32(vreinterpretq_u32_f32(x), vdupq_n_u32(0x807fffff)), vdupq_n_u32(0x3f000000)));
        low = audio_greater(constant(0x3f3504f3), m);
        x = vaddq_f32(vsubq_f32(m, one), audio_mask(m, low));
        e = vsubq_f32(vaddq_f32(one, e), audio_mask(one, low));
        z = vmulq_f32(x, x);
        y = vmulq_f32(vmulq_f32(x, polynomial(x, p, 9)), z);
        y = vmlaq_f32(y, e, constant(0xb95e8083));
        y = vmlsq_f32(y, z, vdupq_n_f32(0.5f));
        x = vmlaq_f32(vaddq_f32(x, y), e, constant(0x3f318000));
        x = vreinterpretq_f32_u32(vorrq_u32(invalid, vreinterpretq_u32_f32(x)));
        vst1q_f32(out + i, vmulq_f32(constant(0x3ede5bd9), x));
    }
    for (; i < count; i++)
        out[i] = (float)log10(in[i]);
}

void audio_sqrt(const float *in, float *out, unsigned int count)
{
    unsigned int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t x = vld1q_f32(in + i), estimate = vrsqrteq_f32(x);

        x = vmulq_f32(estimate, x);
        vst1q_f32(out + i, vmulq_f32(vrsqrtsq_f32(x, estimate), x));
    }
    for (; i < count; i++)
        __asm__("vsqrt.f32 %0, %1" : "=t"(out[i]) : "t"(in[i]));
}

void audio_multiply(const float *a, const float *b, float *out, unsigned int count)
{
    unsigned int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vmulq_f32(vld1q_f32(b + i), vld1q_f32(a + i)));
    for (; i < count; i++)
        out[i] = a[i] * b[i];
}

void audio_fill(float *out, unsigned int count, float value)
{
    for (unsigned int i = 0; i < count; i++)
        out[i] = value;
}

void audio_scale(float *data, unsigned int count, float factor)
{
    unsigned int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(data + i, vmulq_n_f32(vld1q_f32(data + i), factor));
    for (; i < count; i++)
        data[i] *= factor;
}

float audio_dot(const float *a, const float *b, int count)
{
    float32x4_t sum = vdupq_n_f32(0.0f);
    float result;
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        sum = vmlaq_f32(sum, vld1q_f32(a + i), vld1q_f32(b + i));
    result = vgetq_lane_f32(sum, 0) + vgetq_lane_f32(sum, 1);
    result += vgetq_lane_f32(sum, 2);
    result += vgetq_lane_f32(sum, 3);
    result += 0.0f;
    for (; i < count; i++)
        result += a[i] * b[i];
    return result;
}
