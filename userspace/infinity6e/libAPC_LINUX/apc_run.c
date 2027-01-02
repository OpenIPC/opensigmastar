#include <math.h>
#include <string.h>

#include "apc_internal.h"

#define DB_PER_AMPLITUDE 3.3219
#define SPEECH_FILTER    0.4

static void read_history(int16_t *history, int points, const short *samples, int channels)
{
    int i;

    memcpy(history, history + points, points * sizeof(*history));
    for (i = 0; i < points; i++)
        history[points + i] = samples[i * channels];
}

static void apply_window(float *frame, int points)
{
    int step = APC_POINTS / points;
    int i;

    for (i = 0; i < points; i++)
    {
        frame[i] *= audio_window[i * step];
        frame[points + i] *= audio_window[(points - i) * step];
    }
}

static void add_tail(short *samples, int channels, const float *frame, float *tail, int points)
{
    int i;

    for (i = 0; i < points; i++)
        samples[i * channels] = audio_to_sample(frame[i] + tail[i]);
    memcpy(tail, frame + points, points * sizeof(*tail));
}

static void multiply_bins(float *spectrum, const float *gain, float scale)
{
    int i;

    for (i = 0; i < APC_BINS; i++)
    {
        float factor = gain[i] * scale;

        spectrum[2 * i] *= factor;
        spectrum[2 * i + 1] *= factor;
    }
}

struct apc_object *apc_ready(void *handle, const char *kind, const char *dirty, const char *name)
{
    struct apc_object *apc = handle;

    if (!apc)
        ALGO_MSG("[%s]The %s is NULL\t", name, kind);
    else if (apc->magic != APC_MAGIC)
        ALGO_MSG("[%s]The %s is dirty in IaaApc_Run\t", name, dirty);
    else if (!apc->initialised)
        ALGO_MSG("[%s]Need init before IaaApc_Run\t", name);
    else
        return apc;
    return NULL;
}

void apc_filter_channel(struct apc_object *apc, unsigned int channel, short *samples)
{
    float *frame = apc->frame;
    int    i;

    read_history(apc->history[channel], APC_POINTS, samples, apc->init.channel);
    for (i = 0; i < APC_WINDOW; i++)
        frame[i] = apc->history[channel][i];
    apply_window(frame, APC_POINTS);
    apc_fft_forward(&apc->fft, frame);
    if (apc->noise && apc->anr.anr_enable)
    {
        apc_ns_process(&apc->noise->ns[channel], &apc->noise->work, frame);
        memcpy(apc->nr_spectrum[channel], frame, sizeof(apc->nr_spectrum[channel]));
    }
    if (apc->filter && apc->eq.eq_enable)
        multiply_bins(frame, apc->filter->gain, 1.0f / APC_WINDOW);
    if (apc->filter && apc->hpf.hpf_enable)
    {
        float factor[APC_BINS];

        if (apc->hpf.cutoff_frequency == AUDIO_HPF_FREQ_500)
        {
            apc_adapt_high_pass(apc->filter->high_pass, frame, factor);
            multiply_bins(frame, factor, 1.0f);
        }
        else
            multiply_bins(frame, apc->filter->high_pass, 1.0f / APC_WINDOW);
    }
    apc_fft_inverse(&apc->fft, frame);
    apply_window(frame, APC_POINTS);
    add_tail(samples, apc->init.channel, frame, apc->tail[channel], APC_POINTS);
}

void apc_count_samples(struct apc_object *apc)
{
    struct apc_leveller *leveller = apc->leveller;

    if (leveller->samples > (unsigned int)apc->init.sample_rate / 2)
        leveller->active = 1;
    else
        leveller->samples += APC_POINTS;
}

void apc_level_channel(struct apc_object *apc, unsigned int channel, short *samples)
{
    struct apc_leveller *leveller = apc->leveller;
    struct apc_level *   level    = &leveller->level[channel];
    int16_t *            history  = leveller->history[channel];
    int                  channels = apc->init.channel;
    int                  hop      = level->hop;
    int                  block, i;

    for (block = 0; block < level->blocks; block++, samples += hop * channels)
    {
        float frame[APC_WINDOW];
        float gain;

        read_history(history, hop, samples, channels);
        gain = AGC_Process(level, history + hop);
        for (i = 0; i < 2 * hop; i++)
            frame[i] = history[i];
        apply_window(frame, hop);
        if (leveller->active)
        {
            float factor = (float)pow(2.0, (double)(gain * 0.5f / 20.0f) * DB_PER_AMPLITUDE);

            for (i = 0; i < 2 * hop; i++)
                frame[i] *= factor;
        }
        apply_window(frame, hop);
        add_tail(samples, channels, frame, leveller->tail[channel], hop);
    }
}

int IaaApc_Run(APC_HANDLE handle, short *samples)
{
    struct apc_object *apc = apc_ready(handle, "ApcHandle", "ApcHandle", __func__);
    unsigned int       channel;

    if (!apc || !samples)
        return -1;
    for (channel = 0; channel < apc->init.channel; channel++)
        apc_filter_channel(apc, channel, samples + channel);
    if (apc->eq.eq_enable || apc->hpf.hpf_enable)
        memcpy(apc->eq_result, samples, apc->init.channel * APC_POINTS * sizeof(*samples));
    if (!apc->leveller || !apc->agc.agc_enable)
        return 0;
    apc_count_samples(apc);
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        if (apc->noise && apc->anr.anr_enable)
        {
            float speech = apc->noise->ns[channel].last_filter;

            if (speech > 0 && (double)speech < SPEECH_FILTER)
                apc->leveller->active = 1;
        }
        apc_level_channel(apc, channel, samples + channel);
    }
    return 0;
}

int IaaApc_GetNrResult(APC_HANDLE handle, short *samples)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (!apc || !samples)
    {
        ALGO_MSG("[%s]The ApcHandle or the audio buffer is NULL\t", __func__);
        return -1;
    }
    if (apc->anr.anr_enable != 1 || !apc->noise)
    {
        ALGO_MSG("[%s]Please enable NR\t", __func__);
        return -1;
    }
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        float *frame = apc->nr_spectrum[channel];

        apc_fft_inverse(&apc->fft, frame);
        apply_window(frame, APC_POINTS);
        add_tail(samples + channel, apc->init.channel, frame, apc->nr_tail[channel], APC_POINTS);
    }
    return 0;
}

int IaaApc_GetNrEqResult(APC_HANDLE handle, short *samples)
{
    struct apc_object *apc = handle;

    if (!apc || !samples)
    {
        ALGO_MSG("[%s]The ApcHandle or the audio buffer is NULL\t", __func__);
        return -1;
    }
    if (apc->eq.eq_enable != 1 && apc->hpf.hpf_enable != 1)
    {
        ALGO_MSG("[%s]Please enable EQ or HPF\t", __func__);
        return -1;
    }
    memcpy(samples, apc->eq_result, apc->init.channel * APC_POINTS * sizeof(*samples));
    return 0;
}
