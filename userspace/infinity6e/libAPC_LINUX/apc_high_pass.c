#include <math.h>

#include "apc_internal.h"

#define SEARCH_START 8
#define LEVEL_MIN    (-120.0f)
#define LEVEL_START  (-200.0f)
#define TO_FULL      32767.0f
#define BIN_SCALE    0.0078125f

struct levels
{
    float        peak;
    float        low_peak;
    float        low_mean;
    float        high_mean;
    unsigned int peak_bin;
};

static struct levels measure_levels(const float *spectrum, unsigned int first)
{
    struct levels levels = {LEVEL_START, LEVEL_START};
    float         low = 0, high = 0;
    unsigned int  i;

    for (i = 0; i < APC_POINTS; i++)
    {
        float re    = spectrum[2 * i];
        float im    = spectrum[2 * i + 1];
        float level = (float)(log10((double)(sqrtf(im * im + re * re) / TO_FULL * BIN_SCALE)) * 20.0);

        if (level < LEVEL_MIN)
            level = LEVEL_MIN;
        if (level > levels.peak)
        {
            levels.peak     = level;
            levels.peak_bin = i;
        }
        if (i >= first)
            high += level;
        else
        {
            low += level;
            if (level > levels.low_peak)
                levels.low_peak = level;
        }
    }
    levels.high_mean = high / (float)(APC_BINS - first);
    levels.low_mean  = low / (float)(first + 1);
    return levels;
}

void apc_adapt_high_pass(const float *gain, const float *spectrum, float *factor)
{
    unsigned int  first = SEARCH_START;
    struct levels levels;
    unsigned int  i;

    while (first < APC_POINTS && gain[first] == 0)
        first++;
    levels = measure_levels(spectrum, first);
    if (levels.peak_bin > first)
    {
        int open = levels.high_mean - levels.peak < -65.0f && levels.low_mean < -40.0f;

        for (i = 0; i < APC_BINS; i++)
            factor[i] = open || (i >= first && i < APC_POINTS);
        return;
    }
    for (i = 0; i < APC_BINS; i++)
        if (levels.high_mean - levels.low_peak < -75.0f && levels.low_peak > -70.0f)
            factor[i] = 0;
        else if (levels.high_mean - levels.low_peak < -80.0f && levels.low_mean > -30.0f)
            factor[i] = 0.01f;
        else
            factor[i] = gain[i] * (1.0f / APC_WINDOW);
}
