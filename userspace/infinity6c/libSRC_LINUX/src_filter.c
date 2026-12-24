#pragma GCC target("fpu=neon-vfpv4")

#include <arm_neon.h>
#include <string.h>

#include "src_internal.h"

void src_repeat(const int16_t *in, int16_t *out, int factor, int count)
{
    int i, k;

    for (i = 0; i < count; i++)
        for (k = 0; k < factor; k++)
            *out++ = in[i];
}

static float32x4_t reverse(float32x4_t v)
{
    v = vrev64q_f32(v);
    return vcombine_f32(vget_high_f32(v), vget_low_f32(v));
}

static float symmetric_fir(const float *x, const float *h, unsigned int taps)
{
    const float *end    = x + taps;
    unsigned int half   = taps / 2;
    float32x4_t  sums   = vdupq_n_f32(0);
    float32x2_t  folded;
    float        sum;
    unsigned int i;

    for (i = 0; i + 4 <= half; i += 4)
        sums = vfmaq_f32(sums, vld1q_f32(h + i), vaddq_f32(vld1q_f32(x + i), reverse(vld1q_f32(end - i - 3))));
    folded = vadd_f32(vget_low_f32(sums), vget_high_f32(sums));
    sum    = vget_lane_f32(vpadd_f32(folded, folded), 0);
    for (; i < half; i++)
        sum = __builtin_fmaf(h[i], x[i] + end[-(int)i], sum);
    return __builtin_fmaf(x[half], h[half], sum);
}

int src_filter(struct src_filter *filter, int channel, const int16_t *in, int16_t *out, int count, int step)
{
    float *line     = filter->line[channel];
    int    position = filter->position[channel];
    int    made     = 0;
    int    i;

    for (i = 0; i < count; i++)
        line[filter->taps + i] = in[i];
    for (; position < count; position += step)
    {
        float sum = symmetric_fir(line + position, filter->coefficients, filter->taps);

        if (sum < -32768.0f)
            sum = -32768.0f;
        if (sum > 32767.0f)
            sum = 32767.0f;
        out[made++] = (int)sum;
    }
    filter->position[channel] = position - count;
    memmove(line, line + count, filter->taps * sizeof(*line));
    return made;
}
