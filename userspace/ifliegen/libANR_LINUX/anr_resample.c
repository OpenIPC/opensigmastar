#include <string.h>

#include "anr_internal.h"

static void start_filter(struct anr_filter *filter, SrcFilterOrder order)
{
    memset(filter->line, 0, sizeof(filter->line));
    filter->filter.taps         = order == ORDER_LOW ? SRC_TAPS_LOW : SRC_TAPS_HIGH;
    filter->filter.line[0]      = filter->line;
    filter->filter.position[0]  = 0;
    filter->filter.coefficients = src_filter_coefficients(order, 2);
}

void anr_resampler_order(struct anr_resampler *resampler, unsigned int order)
{
    if (resampler->sample_rate != IAA_ANR_SAMPLE_RATE_8000 && resampler->sample_rate != IAA_ANR_SAMPLE_RATE_32000)
        return;
    if (order != ORDER_LOW && order != ORDER_HIGH)
    {
        ALGO_ERR("[ANR]Fail! Unsupported fmode5SrcOrder %u. [0 or 1]", order);
        return;
    }
    start_filter(&resampler->input, order);
    start_filter(&resampler->output, order);
}

void anr_resampler_init(struct anr_resampler *resampler, int sample_rate)
{
    memset(resampler, 0, sizeof(*resampler));
    resampler->sample_rate = sample_rate;
    anr_resampler_order(resampler, ORDER_LOW);
}

static void double_rate(struct anr_filter *filter, const short *in, short *out)
{
    short repeated[2 * ANR_POINTS];

    src_repeat(in, repeated, 2, ANR_POINTS);
    src_filter(&filter->filter, 0, repeated, out, 2 * ANR_POINTS, 1);
}

static void halve_rate(struct anr_filter *filter, const short *in, short *out)
{
    short converted[ANR_POINTS];

    src_filter(&filter->filter, 0, in, converted, 2 * ANR_POINTS, 2);
    memcpy(out, converted, sizeof(converted));
}

static void append(short *out, const short *in)
{
    memcpy(out, out + ANR_POINTS, ANR_POINTS * sizeof(*out));
    memcpy(out + ANR_POINTS, in, ANR_POINTS * sizeof(*out));
}

void anr_resample_input(struct anr_resampler *resampler, const short *in, short *out)
{
    resampler->odd = !resampler->odd;
    if (resampler->sample_rate == IAA_ANR_SAMPLE_RATE_8000)
        double_rate(&resampler->input, in, out);
    else
        append(out, in);
    if (resampler->sample_rate == IAA_ANR_SAMPLE_RATE_32000)
    {
        if (resampler->odd)
            return;
        halve_rate(&resampler->input, out, out + ANR_POINTS);
    }
    resampler->ready = 1;
}

void anr_resample_output(struct anr_resampler *resampler, const short *in, short *out)
{
    resampler->ready = 0;
    if (resampler->sample_rate == IAA_ANR_SAMPLE_RATE_8000)
    {
        halve_rate(&resampler->output, in, out);
        return;
    }
    memcpy(out, out + ANR_POINTS, ANR_POINTS * sizeof(*out));
    if (!resampler->odd)
        double_rate(&resampler->output, in, out);
}
