#include <string.h>

#include "anr_internal.h"
#include "audio_neon.h"

#define HALF (ANR_FILTER_TAPS / 2)

static const float coefficients[HALF + 1] = {
    -0.00019112969f, -0.00044589918f, 8.114505e-05f, 0.0009430434f, 0.000144116f,  -0.0018196355f, -0.00072956044f,
    0.0030720087f,   0.0019186564f,   -0.0047263606f, -0.0040076547f, 0.0067457412f, 0.007395582f, -0.009044843f,
    -0.012629984f,   0.011482231f,    0.020586917f,  -0.013876881f, -0.032981254f, 0.016026225f,   0.05416699f,
    -0.017732771f,   -0.10018506f,    0.018830648f,  0.31640872f,   0.48103797f,
};

static void init_filter(struct anr_filter *filter, int up, int down, int from, int to)
{
    filter->up   = up;
    filter->down = down;
    ALGO_MSG("[SRC]SRC IC check pass. ver.2023.1107.0000");
    ALGO_MSG("[SRC]Channel: 1");
    ALGO_MSG("[SRC]Frame size: %d", ANR_POINTS * down);
    ALGO_MSG("Filter order: LOW ");
    ALGO_MSG("Sample rate conversion : %d-> %d kHz", from, to);
}

void anr_resampler_init(struct anr_resampler *resampler, int sample_rate)
{
    memset(resampler, 0, sizeof(*resampler));
    resampler->sample_rate = sample_rate;
    if (sample_rate == 32000)
    {
        init_filter(&resampler->input, 1, 2, 32, 16);
        init_filter(&resampler->output, 2, 1, 16, 32);
    }
    else if (sample_rate == 8000)
    {
        init_filter(&resampler->input, 2, 1, 8, 16);
        init_filter(&resampler->output, 1, 2, 16, 8);
    }
}

static float filter_sample(const float *line)
{
    const float *last = line + ANR_FILTER_TAPS;
    float32x4_t  sums = vdupq_n_f32(0);
    float        sum;
    int          i;

    for (i = 0; i + 4 <= HALF; i += 4)
    {
        float32x4_t reversed = vrev64q_f32(vld1q_f32(last - i - 3));

        reversed = vcombine_f32(vget_high_f32(reversed), vget_low_f32(reversed));
        sums     = vmlaq_f32(sums, vaddq_f32(vld1q_f32(line + i), reversed), vld1q_f32(coefficients + i));
    }
    sum = audio_sum_lanes(sums);
    for (; i < HALF; i++)
        sum += (line[i] + last[-i]) * coefficients[i];
    return sum + line[HALF] * coefficients[HALF];
}

static void run_filter(struct anr_filter *filter, const short *in, short *out)
{
    const int count = ANR_POINTS * filter->down * filter->up;
    float *   line  = filter->line;
    int       i;

    for (i = 0; i < count; i++)
        line[ANR_FILTER_TAPS + i] = in[i / filter->up];
    for (i = 0; i < count; i += filter->down)
        *out++ = audio_to_sample(filter_sample(line + i));
    memcpy(line, line + count, ANR_FILTER_TAPS * sizeof(*line));
}

static void append(short *out, const short *in)
{
    memcpy(out, out + ANR_POINTS, ANR_POINTS * sizeof(*out));
    memcpy(out + ANR_POINTS, in, ANR_POINTS * sizeof(*out));
}

void anr_resample_input(struct anr_resampler *resampler, const short *in, short *out)
{
    short converted[ANR_POINTS];

    resampler->odd = !resampler->odd;
    if (resampler->sample_rate == 8000)
        run_filter(&resampler->input, in, out);
    else
        append(out, in);
    if (resampler->sample_rate == 32000)
    {
        if (resampler->odd)
            return;
        run_filter(&resampler->input, out, converted);
        memcpy(out + ANR_POINTS, converted, sizeof(converted));
    }
    resampler->ready = 1;
}

void anr_resample_output(struct anr_resampler *resampler, const short *in, short *out)
{
    short converted[2 * ANR_POINTS];

    resampler->ready = 0;
    if (resampler->sample_rate == 8000)
    {
        run_filter(&resampler->output, in, converted);
        memcpy(out, converted, ANR_POINTS * sizeof(*out));
        return;
    }
    memcpy(out, out + ANR_POINTS, ANR_POINTS * sizeof(*out));
    if (!resampler->odd)
        run_filter(&resampler->output, in, out);
}
