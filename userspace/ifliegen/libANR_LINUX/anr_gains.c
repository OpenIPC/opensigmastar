#include <string.h>

#include "anr_internal.h"
#include "nr_vector.h"

#define GAINS_MODE_16K 4

void anr_gains_start(struct anr_filter_gains *filter, int sample_rate, int filter_mode)
{
    filter->delay  = 1;
    filter->offset = 0;
    if (filter_mode != ANR_MODE_NN)
        return;
    switch (sample_rate)
    {
        case IAA_ANR_SAMPLE_RATE_8000:
            filter->delay  = 3;
            filter->offset = 32;
            break;
        case IAA_ANR_SAMPLE_RATE_32000:
            filter->delay = 6;
            break;
        default:
            filter->delay  = 4;
            filter->offset = 64;
            break;
    }
}

void anr_gains_init(struct anr_filter_gains *filter, int sample_rate)
{
    int i;

    for (i = 0; i < ANR_GAINS; i++)
        audio_fill(filter->gain[i], NR_BINS, 1.0f);
    anr_gains_start(filter, sample_rate, ANR_MODE_NN);
}

static int find_delay(int type, int sample_rate, int filter_mode)
{
    static const int delays[2][4] = {
        {2, 4, 5, 7},
        {5, 7, 8, 10},
    };
    const int *delay = delays[type - 2];

    if (filter_mode != ANR_MODE_NN)
        return delay[0];
    switch (sample_rate)
    {
        case IAA_ANR_SAMPLE_RATE_8000:
            return delay[1];
        case IAA_ANR_SAMPLE_RATE_16000:
            return delay[2];
        case IAA_ANR_SAMPLE_RATE_32000:
            return delay[3];
        default:
            return 0;
    }
}

int anr_gains_set(struct anr_filter_gains *filter, const struct anr_gains *gains, int enable, int sample_rate,
                  int filter_mode, const char *function)
{
    int delay;

    if (gains->mode == GAINS_MODE_16K && sample_rate != IAA_ANR_SAMPLE_RATE_16000)
    {
        ALGO_ERR("[_%s]Fail! The AIBF uses 16kHz while ANR uses %d Hz.", function, sample_rate);
        return -1;
    }
    filter->enable = enable;
    if (enable || gains->type == ANR_GAINS_WITHOUT_ANR)
        memcpy(filter->gain[filter->update], gains->gain, sizeof(gains->gain));
    else
        audio_fill(filter->gain[filter->update], NR_BINS, 1.0f);
    if (gains->type == ANR_GAINS_WITHOUT_ANR)
    {
        ALGO_WRN("[_%s]Warning! ANR is closed because of the settings of BF and post filter.", function);
        filter->enable = 0;
        return 0;
    }
    if (gains->type != 2 && gains->type != 3)
        return 0;
    delay = find_delay(gains->type, sample_rate, filter_mode);
    if (!delay)
    {
        ALGO_ERR("[_%s]Fail! The anr_filter_mode 5 only supports sample rate 8/16/32 kHz.", function);
        return -1;
    }
    filter->delay = delay;
    return 0;
}

void anr_gains_next(struct anr_filter_gains *filter)
{
    if (++filter->update > filter->delay)
        filter->update = 0;
}

void anr_gains_count(struct anr_filter_gains *filter, unsigned int channel)
{
    if (filter->frames[channel] >= 2 * (filter->delay + 1))
        filter->frames[channel] = filter->delay + 1;
    filter->frames[channel]++;
}

const short *anr_gains_window(struct anr_filter_gains *filter, unsigned int channel, int sample_rate,
                              const short *processed)
{
    const short *last    = processed + ANR_POINTS;
    short *      delayed = filter->delayed[channel];
    short *      rest    = filter->rest[channel];
    int          kept    = ANR_POINTS - filter->offset;
    int          frames  = filter->frames[channel];

    if (!filter->enable || sample_rate == IAA_ANR_SAMPLE_RATE_32000)
        return processed;
    if (frames <= filter->delay)
        memset(delayed, 0, sizeof(filter->delayed[channel]));
    else
    {
        if (frames == filter->delay + 1)
            memset(delayed, 0, ANR_POINTS * sizeof(*delayed));
        else
            memcpy(delayed, delayed + ANR_POINTS, ANR_POINTS * sizeof(*delayed));
        memcpy(delayed + ANR_POINTS, rest, kept * sizeof(*delayed));
        memcpy(delayed + ANR_POINTS + kept, last, filter->offset * sizeof(*delayed));
    }
    if (frames >= filter->delay)
        memcpy(rest, last + filter->offset, kept * sizeof(*rest));
    return delayed;
}

void anr_gains_apply(const struct anr_filter_gains *filter, unsigned int channel, float *bins)
{
    if (filter->enable && filter->frames[channel] > filter->delay)
        nr_complex_scale(bins, filter->gain[filter->update], bins, NR_BINS);
}
