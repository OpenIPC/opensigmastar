#include <math.h>
#include <string.h>

#include "dh_internal.h"

#define DH_MAX_RATIO       80
#define DH_MAX_SUPPRESSION (DH_HISTORY * (2 * DH_NEIGHBOURS + 1))
#define DH_MAX_BINS        100
#define DH_MAX_HOWLING_MS  1600
#define DH_MAX_CLEAR_MS    8000
#define DH_NEIGHBOURS      2

static int outside(int value, int max)
{
    return value < 0 || value > max;
}

ALGO_DH_RET dh_check_config(const AudioDhConfig *config, int sample_rate)
{
    if (!config->dh_enable)
        return ALGO_DH_RET_SUCCESS;
    if (config->dh_enable != 1)
        return ALGO_DH_RET_INVALID_ENABLE;
    if (config->lower_freq > (unsigned int)sample_rate / 2)
        return ALGO_DH_RET_INVALID_LOWERFREQ;
    if (outside(config->PTPR_thres, DH_MAX_RATIO))
        return ALGO_DH_RET_INVALID_PTPR;
    if (outside(config->PAPR_thres, DH_MAX_RATIO))
        return ALGO_DH_RET_INVALID_PAPR;
    if (outside(config->PHPR_thres, DH_MAX_RATIO))
        return ALGO_DH_RET_INVALID_PHPR;
    if (outside(config->suppression_thres, DH_MAX_SUPPRESSION))
        return ALGO_DH_RET_INVALID_SUPTHRESHLOD;
    if (outside(config->supbins, DH_MAX_BINS))
        return ALGO_DH_RET_INVALID_SUPBINS;
    if (outside(config->excess_supbins_time, DH_MAX_HOWLING_MS))
        return ALGO_DH_RET_INVALID_EXCESS_SUPBINS_TIME;
    if (outside(config->within_supbins_time, DH_MAX_CLEAR_MS))
        return ALGO_DH_RET_INVALID_WITHIN_SUPBINS_TIME;
    return ALGO_DH_RET_SUCCESS;
}

static int frames_in(int milliseconds, int sample_rate)
{
    return (int)(milliseconds * 0.001f / DH_FRAME * sample_rate);
}

void dh_detector_config(struct dh_detector *detector, const AudioDhConfig *config, int sample_rate)
{
    detector->lowest_bin       = (int)(2.0f * config->lower_freq / sample_rate * DH_FRAME);
    detector->max_howling_bins = (int)(DH_FRAME * 0.01 * config->supbins);
    detector->howling_frames   = frames_in(config->excess_supbins_time, sample_rate);
    detector->clear_frames     = frames_in(config->within_supbins_time, sample_rate);
}

static float decibel(float ratio)
{
    return (float)(10.0 * log10(ratio));
}

static float bin_power(const float *spectrum, int bin)
{
    float re = spectrum[2 * bin], im = spectrum[2 * bin + 1];

    return __builtin_fmaf(re, re, im * im);
}

static float power_over_harmonic(const float *power, int bin)
{
    int even = bin & ~1;

    return bin < DH_BINS / 2 ? power[bin] / power[2 * bin] : power[even] / power[even / 2];
}

static void add_history(struct dh_detector *detector, const uint8_t *peaks)
{
    memcpy(detector->history[detector->history_next], peaks, DH_BINS);
    if (++detector->history_next == DH_HISTORY)
    {
        detector->history_next = 0;
        detector->history_full = 1;
    }
}

static int peaks_around(const struct dh_detector *detector, int bin)
{
    int first = bin < DH_NEIGHBOURS ? 0 : bin - DH_NEIGHBOURS;
    int frame, near, count = 0;

    if (!detector->history_full || bin < detector->lowest_bin || bin + DH_NEIGHBOURS >= DH_BINS)
        return 0;
    for (frame = 0; frame < DH_HISTORY; frame++)
        for (near = first; near <= bin + DH_NEIGHBOURS; near++)
            count += detector->history[frame][near];
    return count;
}

static enum dh_event update_state(struct dh_detector *detector, int howling_bins)
{
    if (howling_bins > detector->max_howling_bins)
    {
        detector->frames_above++;
        detector->frames_below = 0;
    }
    else
    {
        detector->frames_above = 0;
        detector->frames_below++;
    }
    if (!detector->howling && detector->frames_above > detector->howling_frames)
    {
        detector->howling = 1;
        return DH_EVENT_HOWLING;
    }
    if (detector->howling && detector->frames_below >= detector->clear_frames)
    {
        detector->howling = 0;
        return DH_EVENT_CLEAR;
    }
    return DH_EVENT_NONE;
}

enum dh_event dh_detect(struct dh_detector *detector, const AudioDhConfig *config, const float *spectrum)
{
    float   power[DH_BINS];
    uint8_t peaks[DH_BINS];
    float   mean = 0.0f, average;
    int     bin, howling_bins = 0;

    for (bin = 0; bin < DH_BINS; bin++)
    {
        power[bin] = bin_power(spectrum, bin);
        mean       = (float)(mean + sqrt(power[bin]));
    }
    mean *= 1.0f / DH_BINS;
    if (mean == 0.0f)
    {
        for (bin = 0; bin < DH_BINS; bin++)
            detector->gain[bin] = 1.0f;
        return DH_EVENT_NONE;
    }
    average = 1.0f / (mean * mean);
    for (bin = 0; bin < DH_BINS; bin++)
        peaks[bin] = decibel(power[bin]) > config->PTPR_thres && decibel(average * power[bin]) > config->PAPR_thres &&
                     decibel(power_over_harmonic(power, bin)) > config->PHPR_thres;
    add_history(detector, peaks);
    for (bin = 0; bin < DH_BINS; bin++)
    {
        int howling = peaks_around(detector, bin) > config->suppression_thres;

        detector->gain[bin] = howling ? DH_SUPPRESSED : 1.0f;
        howling_bins += howling;
    }
    return update_state(detector, howling_bins);
}

void dh_suppress(const struct dh_detector *detector, float *spectrum)
{
    int bin;

    for (bin = 0; bin < DH_BINS; bin++)
    {
        spectrum[2 * bin] *= detector->gain[bin];
        spectrum[2 * bin + 1] *= detector->gain[bin];
    }
}
