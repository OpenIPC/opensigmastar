#pragma GCC optimize("fp-contract=off")

#include <math.h>

#include "audio_common.h"
#include "audio_neon.h"
#include "nr_vector.h"

void nr_power(const float *spectrum, float *out, int bins)
{
    int i;

    for (i = 0; i + 4 <= bins; i += 4)
    {
        float32x4x2_t x = vld2q_f32(spectrum + 2 * i);

        vst1q_f32(out + i, vfmaq_f32(vmulq_f32(x.val[1], x.val[1]), x.val[0], x.val[0]));
    }
    for (; i < bins; i++)
        out[i] = fmaf(spectrum[2 * i], spectrum[2 * i], spectrum[2 * i + 1] * spectrum[2 * i + 1]);
}

void nr_correlation(const float *a, const float *b, float *out, int bins)
{
    int i;

    for (i = 0; i + 4 <= bins; i += 4)
    {
        float32x4x2_t x = vld2q_f32(a + 2 * i);
        float32x4x2_t y = vld2q_f32(b + 2 * i);

        vst1q_f32(out + i, vfmaq_f32(vmulq_f32(x.val[1], y.val[1]), x.val[0], y.val[0]));
    }
    for (; i < bins; i++)
        out[i] = fmaf(a[2 * i], b[2 * i], a[2 * i + 1] * b[2 * i + 1]);
}

void nr_complex_scale(const float *spectrum, const float *gain, float *out, int bins)
{
    int i;

    for (i = 0; i + 4 <= bins; i += 4)
    {
        float32x4x2_t x = vld2q_f32(spectrum + 2 * i);
        float32x4_t   g = vld1q_f32(gain + i);

        x.val[0] = vmulq_f32(x.val[0], g);
        x.val[1] = vmulq_f32(x.val[1], g);
        vst2q_f32(out + 2 * i, x);
    }
    for (; i < bins; i++)
    {
        out[2 * i]     = spectrum[2 * i] * gain[i];
        out[2 * i + 1] = spectrum[2 * i + 1] * gain[i];
    }
}

void nr_convolve(const float *in, const float *filter, int count, int taps, float *out)
{
    int i, k;

    for (i = 0; i < count + taps - 1; i++)
    {
        float32x4_t sums = vdupq_n_f32(0);
        float       lanes[4];
        float       sum;

        for (k = 0; k + 4 <= taps; k += 4)
            sums = vmlaq_f32(sums, vld1q_f32(in + i + k), vld1q_f32(filter + k));
        vst1q_f32(lanes, sums);
        sum = lanes[0] + lanes[1] + lanes[2] + lanes[3] + 0.0f;
        for (; k < taps; k++)
            sum = fmaf(in[i + k], filter[k], sum);
        out[i] = sum;
    }
}

void nr_minimum(const float *a, const float *b, float *out, int count)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vminq_f32(vld1q_f32(a + i), vld1q_f32(b + i)));
    for (; i < count; i++)
        out[i] = a[i] <= b[i] ? a[i] : b[i];
}

void nr_limit_min(const float *in, float *out, int count, float low)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vmaxq_f32(vld1q_f32(in + i), vdupq_n_f32(low)));
    for (; i < count; i++)
        out[i] = in[i] < low ? low : in[i];
}

void nr_limit_max(const float *in, float *out, int count, float high)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vminq_f32(vld1q_f32(in + i), vdupq_n_f32(high)));
    for (; i < count; i++)
        out[i] = in[i] > high ? high : in[i];
}

void nr_divide(const float *a, const float *b, float *out, int count)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t divisor  = vld1q_f32(b + i);
        float32x4_t estimate = vrecpeq_f32(divisor);

        vst1q_f32(out + i, vmulq_f32(vmulq_f32(estimate, vld1q_f32(a + i)), vrecpsq_f32(divisor, estimate)));
    }
    for (; i < count; i++)
        out[i] = a[i] / b[i];
}

void nr_add(const float *a, const float *b, float *out, int count)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vaddq_f32(vld1q_f32(a + i), vld1q_f32(b + i)));
    for (; i < count; i++)
        out[i] = a[i] + b[i];
}

void nr_smooth(const float *a, const float *b, float *out, int count, float weight)
{
    float rest = 1.0f - weight;
    int   i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vmlaq_n_f32(vmulq_n_f32(vld1q_f32(b + i), rest), vld1q_f32(a + i), weight));
    for (; i < count; i++)
        out[i] = fmaf(a[i], weight, b[i] * rest);
}

void nr_blend(const float *a, const float *b, const float *weight, float *out, int count)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t w    = vld1q_f32(weight + i);
        float32x4_t rest = vsubq_f32(vdupq_n_f32(1.0f), w);

        vst1q_f32(out + i, vfmaq_f32(vmulq_f32(rest, vld1q_f32(b + i)), w, vld1q_f32(a + i)));
    }
    for (; i < count; i++)
        out[i] = fmaf(weight[i], a[i], (1.0f - weight[i]) * b[i]);
}

float nr_sum(const float *in, int count)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       sum;
    int         i;

    for (i = 0; i + 4 <= count; i += 4)
        sums = vaddq_f32(sums, vld1q_f32(in + i));
    sum = audio_sum_lanes(sums);
    for (; i < count; i++)
        sum += in[i];
    return sum;
}

float nr_sum_serial(const float *in, int count)
{
    float sum = in[0];
    int   i;

    for (i = 1; i < count; i++)
        sum += in[i];
    return sum;
}

void nr_scale_bins(float *spectrum, int bins, float factor)
{
    int i;

    for (i = 0; i < bins; i++)
        vst1_f32(spectrum + 2 * i, vmul_n_f32(vld1_f32(spectrum + 2 * i), factor));
}

float nr_energy(const float *spectrum, int bins, float factor)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       sum;
    int         i;

    for (i = 0; i + 4 <= bins; i += 4)
    {
        float32x4x2_t x  = vld2q_f32(spectrum + 2 * i);
        float32x4_t   re = vmulq_n_f32(x.val[0], factor);
        float32x4_t   im = vmulq_n_f32(x.val[1], factor);

        sums = vaddq_f32(sums, vfmaq_f32(vmulq_f32(im, im), re, re));
    }
    sum = audio_sum_lanes(sums);
    for (; i < bins; i++)
    {
        float re = spectrum[2 * i] * factor;
        float im = spectrum[2 * i + 1] * factor;

        sum += fmaf(re, re, im * im);
    }
    return sum;
}
