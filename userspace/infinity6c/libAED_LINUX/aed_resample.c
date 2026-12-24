#include <string.h>

#include "aed_internal.h"

void aed_resampler_init(struct aed_resampler *resampler, int ratio)
{
    memset(resampler, 0, sizeof(*resampler));
    resampler->ratio        = ratio;
    resampler->coefficients = ratio == 2 ? aed_half_band : ratio == 4 ? aed_quarter_band : aed_sixth_band;
}

static float32x4_t reverse(float32x4_t v)
{
    v = vrev64q_f32(v);
    return vcombine_f32(vget_high_f32(v), vget_low_f32(v));
}

static float symmetric_fir(const float *x, const float *h)
{
    const float *end  = x + AED_SRC_TAPS;
    const int    half = AED_SRC_TAPS / 2;
    float32x4_t  sums = vdupq_n_f32(0);
    float        sum;
    int          i;

    for (i = 0; i + 4 <= half; i += 4)
        sums = vmlaq_f32(sums, vaddq_f32(vld1q_f32(x + i), reverse(vld1q_f32(end - i - 3))), vld1q_f32(h + i));
    sum = sum_lanes(sums);
    for (; i < half; i++)
        sum += (x[i] + end[-i]) * h[i];
    return sum + x[half] * h[half];
}

void aed_resampler_run(struct aed_resampler *resampler, const int16_t *in, int16_t *out, int count)
{
    float *line = resampler->line;
    int    i;

    for (i = 0; i < count; i++)
        line[AED_SRC_TAPS + i] = in[i];
    for (i = resampler->position; i < count; i += resampler->ratio)
    {
        float sum = symmetric_fir(line + i, resampler->coefficients);

        if (sum < -32768.0f)
            sum = -32768.0f;
        if (sum > 32767.0f)
            sum = 32767.0f;
        *out++ = (int)sum;
    }
    resampler->position = i - count;
    memmove(line, line + count, AED_SRC_TAPS * sizeof(*line));
}
