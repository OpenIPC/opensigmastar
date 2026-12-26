#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "agc_internal.h"

#define LEVEL_MIN    -120.0f
#define LN10         2.302585092994046
#define SAMPLE_SCALE 3.0517578125e-05f
#define SMOOTH_REACH 5
#define SMOOTH_TAPS  (2 * SMOOTH_REACH + 1)

static float from_db(float db)
{
    return (float)exp((double)(db * 0.05f) * LN10);
}

void agc_spectrum_init(struct agc_spectrum *spectrum)
{
    static const int   end[]    = {64, 96, 128};
    static const float input[]  = {-80.0f, -60.0f, -40.0f, -20.0f, 0.0f, 0.0f, 0.0f};
    static const float output[] = {-20.0f, -20.0f, -20.0f, -20.0f, -20.0f, 0.0f, 0.0f};
    int                i;

    memset(spectrum, 0, sizeof(*spectrum));
    audio_fill(spectrum->bin_gain, AGC_BINS, 1.0f);
    for (i = 0; i < _AGC_FREQ_BAND_NUM; i++)
    {
        spectrum->band[i].end = end[i];
        memcpy(spectrum->band[i].curve_input, input, sizeof(input));
        memcpy(spectrum->band[i].curve_output, output, sizeof(output));
    }
}

void agc_spectrum_config(struct agc_spectrum *spectrum, const AudioAgcConfig *config)
{
    int band, i;

    spectrum->config = *config;
    for (band = 0; band < _AGC_FREQ_BAND_NUM; band++)
    {
        spectrum->band[band].gain = config->gain_info.gain_init;
        for (i = 0; i < _AGC_CR_NUM; i++)
        {
            spectrum->band[band].curve_input[i]  = config->compression_ratio_input[i];
            spectrum->band[band].curve_output[i] = config->compression_ratio_output[i];
        }
    }
}

void agc_spectrum_set_bands(struct agc_spectrum *spectrum, const int *frequency, unsigned int sample_rate)
{
    float period = 1.0f / (float)sample_rate;
    float bin[_AGC_FREQ_BAND_NUM];
    int   i;

    bin[0] = (float)frequency[0] * (2 * AGC_BINS) * period;
    bin[1] = (float)frequency[1] * (2 * AGC_BINS) * period;
    bin[2] = (float)frequency[2] * period * (2 * AGC_BINS);
    for (i = 0; i < _AGC_FREQ_BAND_NUM; i++)
        spectrum->band[i].end = bin[i] < AGC_FRAME ? (int)bin[i] : AGC_FRAME;
}

void agc_spectrum_set_curve(struct agc_band *band, const int *input, const int *output)
{
    int i;

    for (i = 0; i < _AGC_CR_NUM; i++)
    {
        band->curve_input[i]  = input[i];
        band->curve_output[i] = output[i];
    }
}

static void measure_bands(struct agc_spectrum *spectrum, const float *analysis)
{
    struct agc_band *band = spectrum->band;
    int              last = spectrum->band[_AGC_FREQ_BAND_NUM - 1].end;
    float            sum  = 0.0f;
    int              i;

    for (i = 0; i <= last; i++)
    {
        const float *bin = analysis + 2 * i;

        if (band->end <= i)
        {
            band->level = LEVEL_MIN;
            if (sum != 0.0f)
                band->level = (float)(log10(sqrt((double)(sum * SAMPLE_SCALE)) * SAMPLE_SCALE) * 20.0);
            sum = 0.0f;
            band++;
        }
        sum += fmaf(bin[0], bin[0], bin[1] * bin[1]);
    }
}

static void find_target(struct agc_band *band)
{
    const float *in  = band->curve_input;
    const float *out = band->curve_output;
    int          low = 0;
    int          high;

    if (!(band->level >= LEVEL_MIN))
        return;
    while (low < _AGC_CR_NUM - 2 && (int)in[low + 1] < (int)band->level)
        low++;
    high = low + 1;
    if (low == 0)
    {
        low  = 1;
        high = 0;
    }
    band->target = out[low];
    if (in[high] != in[low])
        band->target = fmaf((out[high] - out[low]) / (in[high] - in[low]), band->level - in[low], out[low]);
}

static void update_gain(struct agc_band *band, const AudioAgcConfig *config)
{
    float step = (float)((double)config->gain_step * 0.5);
    float delta;

    band->gated = (float)config->noise_gate_db > band->level;
    if (band->gated)
        delta = -band->gain;
    else
        delta = band->target - (band->gain + band->level);
    if (delta > 0.0f)
    {
        band->fall_count = 0;
        if (band->rise_count <= config->release_time)
            band->rise_count++;
        if (band->rise_count <= config->release_time)
            return;
    }
    else if (delta < 0.0f)
    {
        band->rise_count = 0;
        if (band->fall_count <= config->release_time || band->fall_count <= config->attack_time)
            band->fall_count++;
        if (band->fall_count <= config->attack_time)
            return;
    }
    else
    {
        band->rise_count = 0;
        band->fall_count = 0;
        return;
    }
    if (delta > step)
        delta = step;
    if (delta < -step)
        delta = -step;
    band->gain += delta;
    if (band->gain > config->gain_info.gain_max)
        band->gain = config->gain_info.gain_max;
    if (band->gain < config->gain_info.gain_min)
        band->gain = config->gain_info.gain_min;
}

static float to_level(float peak)
{
    return (float)(log10((double)(peak * SAMPLE_SCALE)) * 20.0);
}

static void limit_gain(struct agc_band *band, const AudioAgcConfig *config, int peak)
{
    float threshold = config->drop_gain_threshold;
    float max       = config->drop_gain_max;
    float remaining = max;
    float share[_AGC_FREQ_BAND_NUM];
    float unit, level;
    int   i;

    share[1] = from_db(band[1].level - band[0].level);
    share[2] = from_db(band[2].level - band[0].level);
    unit     = (float)peak / (share[2] + share[1] + 1.0f);
    share[0] = unit;
    share[1] = unit * share[1];
    share[2] = unit * share[2];
    level    = to_level(fmaf(from_db(band[0].gain), share[0],
                             fmaf(from_db(band[1].gain), share[1], from_db(band[2].gain) * share[2])));
    while (level > threshold)
    {
        float drop = level - threshold;

        if (drop > max)
            drop = max;
        if (drop < 0.5f)
            drop = 0.5f;
        remaining -= drop;
        for (i = 0; i < _AGC_FREQ_BAND_NUM; i++)
            band[i].gain -= drop;
        level = to_level(fmaf(from_db(band[2].gain), share[2],
                              fmaf(from_db(band[0].gain), share[0], from_db(band[1].gain) * share[1])));
        if (remaining <= 0.0f)
            break;
    }
}

static void spread_gain(struct agc_spectrum *spectrum)
{
    const struct agc_band *band = spectrum->band;
    int                    last = band[_AGC_FREQ_BAND_NUM - 1].end;
    float                  gain[_AGC_FREQ_BAND_NUM];
    int                    index = 0;
    int                    i;

    for (i = 0; i < _AGC_FREQ_BAND_NUM; i++)
        gain[i] = from_db(band[i].gain);
    for (i = 0; i <= last; i++)
    {
        if (band[index].end < i)
            index++;
        spectrum->bin_gain[i] = gain[index];
    }
}

static void apply_gain(const float *gain, float *bins)
{
    float sum = fmaf(gain[2] + gain[1] + gain[3] + gain[4] + gain[5], 2.0f, gain[0]);
    int   i;

    for (i = 0; i < AGC_BINS; i++)
    {
        float average;

        if (i >= AGC_BINS - SMOOTH_REACH)
        {
            sum -= gain[i - SMOOTH_REACH - 1];
            sum += gain[2 * (AGC_BINS - 1) - i - SMOOTH_REACH];
        }
        else if (i > 0)
        {
            sum += gain[i + SMOOTH_REACH];
            sum -= gain[abs(i - SMOOTH_REACH - 1)];
        }
        average = sum * (1.0f / SMOOTH_TAPS);
        bins[2 * i] *= average;
        bins[2 * i + 1] *= average;
    }
}

static void attenuate_noise(const struct agc_spectrum *spectrum, float *bins)
{
    double factor = 1.0 - (double)((float)spectrum->config.noise_gate_attenuation_db * 0.01f);
    int    start  = 0;
    int    band, i;

    for (band = 0; band < _AGC_FREQ_BAND_NUM; band++)
    {
        int end = spectrum->band[band].end;

        if (spectrum->band[band].gated)
            for (i = 2 * start; i < 2 * end; i++)
                bins[i] = (float)((double)bins[i] * factor);
        start = end;
    }
}

static int find_peak(const int16_t *samples)
{
    int peak = 0;
    int i;

    for (i = 0; i < AGC_WINDOW; i++)
        if (abs(samples[i]) > peak)
            peak = abs(samples[i]);
    return peak;
}

void agc_spectrum_process(struct agc_object *agc, unsigned int channel, const int16_t *frame, float *bins)
{
    struct agc_spectrum *spectrum = &agc->spectrum[channel];
    int                  i;

    for (i = 0; i < AGC_WINDOW; i++)
        agc->analysis[i] = frame[i];
    audio_fft_forward(&agc->fft, agc->analysis);
    measure_bands(spectrum, agc->analysis);
    for (i = 0; i < _AGC_FREQ_BAND_NUM; i++)
    {
        find_target(&spectrum->band[i]);
        update_gain(&spectrum->band[i], &spectrum->config);
    }
    limit_gain(spectrum->band, &spectrum->config, find_peak(frame));
    spread_gain(spectrum);
    apply_gain(spectrum->bin_gain, bins);
    attenuate_noise(spectrum, bins);
}

static void apply_window(float *samples)
{
    int i;

    for (i = 0; i < AGC_FRAME; i++)
    {
        samples[i] *= audio_window[i];
        samples[AGC_FRAME + i] *= audio_window[AGC_FRAME - i];
    }
}

void agc_spectrum_run(struct agc_object *agc, unsigned int channel, int16_t *audio)
{
    struct agc_spectrum *spectrum = &agc->spectrum[channel];
    int16_t *            frame    = agc->frame[channel];
    float *              work     = agc->work;
    float *              overlap  = spectrum->overlap;
    unsigned int         channels = agc->init.channel;
    int                  points   = agc->init.point_number;
    int                  rest     = AGC_WINDOW - points;
    int                  i;

    memmove(frame, frame + points, rest * sizeof(*frame));
    for (i = 0; i < points; i++)
        frame[rest + i] = audio[i * channels + channel];
    for (i = 0; i < AGC_WINDOW; i++)
        work[i] = frame[i];
    apply_window(work);
    audio_fft_forward(&agc->fft, work);
    if (!agc->debug.bypass)
        agc_spectrum_process(agc, channel, frame, work);
    audio_fft_inverse(&agc->fft, work);
    apply_window(work);
    if (points != AGC_FRAME)
        audio_scale(work, AGC_WINDOW, (float)points / AGC_FRAME);
    for (i = 0; i < AGC_WINDOW; i++)
        overlap[i] = work[i] + (i < rest ? overlap[i] : 0.0f);
    for (i = 0; i < points; i++)
        audio[i * channels + channel] = audio_to_sample(overlap[i]);
    memmove(overlap, overlap + points, rest * sizeof(*overlap));
}
