#include "audio_neon.h"
#include "bf_internal.h"

static float32x4_t reciprocal(float32x4_t divisor)
{
    float32x4_t estimate = vrecpeq_f32(divisor);

    estimate = vmulq_f32(vrecpsq_f32(divisor, estimate), estimate);
    return vmulq_f32(vrecpsq_f32(divisor, estimate), estimate);
}

void bf_power(const float *spectrum, float *out, int bins)
{
    bf_correlation(spectrum, spectrum, out, bins);
}

void bf_correlation(const float *a, const float *b, float *out, int bins)
{
    int i;

    for (i = 0; i + 4 <= bins; i += 4)
    {
        float32x4x2_t x = vld2q_f32(a + 2 * i);
        float32x4x2_t y = vld2q_f32(b + 2 * i);

        vst1q_f32(out + i, vfmaq_f32(vmulq_f32(x.val[1], y.val[1]), x.val[0], y.val[0]));
    }
    for (; i < bins; i++)
        out[i] = __builtin_fmaf(a[2 * i], b[2 * i], a[2 * i + 1] * b[2 * i + 1]);
}

void bf_smooth(const float *a, const float *b, float *out, int count, float weight)
{
    float rest = 1.0f - weight;
    int   i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vmlaq_n_f32(vmulq_n_f32(vld1q_f32(b + i), rest), vld1q_f32(a + i), weight));
    for (; i < count; i++)
        out[i] = __builtin_fmaf(a[i], weight, b[i] * rest);
}

void bf_blend(const float *a, const float *b, const float *weight, float *out, int count)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t w    = vld1q_f32(weight + i);
        float32x4_t rest = vsubq_f32(vdupq_n_f32(1.0f), w);

        vst1q_f32(out + i, vfmaq_f32(vmulq_f32(rest, vld1q_f32(b + i)), w, vld1q_f32(a + i)));
    }
    for (; i < count; i++)
        out[i] = __builtin_fmaf(a[i], weight[i], (1.0f - weight[i]) * b[i]);
}

void bf_multiply(const float *a, const float *b, float *out, int bins)
{
    int i;

    for (i = 0; i + 4 <= bins; i += 4)
    {
        float32x4x2_t x = vld2q_f32(a + 2 * i);
        float32x4x2_t y = vld2q_f32(b + 2 * i);
        float32x4x2_t z;

        z.val[0] = vfmaq_f32(vnegq_f32(vmulq_f32(x.val[1], y.val[1])), x.val[0], y.val[0]);
        z.val[1] = vfmaq_f32(vmulq_f32(x.val[0], y.val[1]), x.val[1], y.val[0]);
        vst2q_f32(out + 2 * i, z);
    }
    for (; i < bins; i++)
    {
        float re = __builtin_fmaf(a[2 * i], b[2 * i], -(a[2 * i + 1] * b[2 * i + 1]));
        float im = __builtin_fmaf(a[2 * i + 1], b[2 * i], a[2 * i] * b[2 * i + 1]);

        out[2 * i]     = re;
        out[2 * i + 1] = im;
    }
}

void bf_multiply_conjugate(const float *a, const float *b, float *out, int bins)
{
    int i;

    for (i = 0; i + 4 <= bins; i += 4)
    {
        float32x4x2_t x = vld2q_f32(a + 2 * i);
        float32x4x2_t y = vld2q_f32(b + 2 * i);
        float32x4x2_t z;

        z.val[0] = vfmaq_f32(vmulq_f32(x.val[1], y.val[1]), x.val[0], y.val[0]);
        z.val[1] = vfmaq_f32(vnegq_f32(vmulq_f32(x.val[0], y.val[1])), x.val[1], y.val[0]);
        vst2q_f32(out + 2 * i, z);
    }
    for (; i < bins; i++)
    {
        float re = __builtin_fmaf(a[2 * i], b[2 * i], a[2 * i + 1] * b[2 * i + 1]);
        float im = __builtin_fmaf(a[2 * i + 1], b[2 * i], -(a[2 * i] * b[2 * i + 1]));

        out[2 * i]     = re;
        out[2 * i + 1] = im;
    }
}

void bf_divide(const float *a, const float *b, float *out, int count)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t divisor  = vld1q_f32(b + i);
        float32x4_t estimate = vrecpeq_f32(divisor);

        estimate = vmulq_f32(vrecpsq_f32(divisor, estimate), estimate);
        vst1q_f32(out + i, vmulq_f32(vmulq_f32(vrecpsq_f32(divisor, estimate), vld1q_f32(a + i)), estimate));
    }
    for (; i < count; i++)
        out[i] = a[i] / b[i];
}

void bf_divide_spectrum(const float *spectrum, const float *divisor, float *out, int bins)
{
    int i;

    for (i = 0; i + 4 <= bins; i += 4)
    {
        float32x4x2_t x     = vld2q_f32(spectrum + 2 * i);
        float32x4_t   scale = reciprocal(vld1q_f32(divisor + i));

        x.val[0] = vmulq_f32(x.val[0], scale);
        x.val[1] = vmulq_f32(x.val[1], scale);
        vst2q_f32(out + 2 * i, x);
    }
    for (; i < bins; i++)
    {
        out[2 * i]     = spectrum[2 * i] / divisor[i];
        out[2 * i + 1] = spectrum[2 * i + 1] / divisor[i];
    }
}

void bf_ratio_limited(const float *a, const float *b, float *out, int count)
{
    const float32x4_t one = vdupq_n_f32(1.0f);
    int               i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t x = vld1q_f32(a + i), y = vld1q_f32(b + i);

        vst1q_f32(out + i, vbslq_f32(audio_greater_equal(y, x), vmulq_f32(x, reciprocal(y)), one));
    }
    for (; i < count; i++)
        out[i] = b[i] < a[i] ? 1.0f : a[i] / b[i];
}

void bf_add_constant(const float *in, float *out, int count, float value)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vaddq_f32(vld1q_f32(in + i), vdupq_n_f32(value)));
    for (; i < count; i++)
        out[i] = in[i] + value;
}
