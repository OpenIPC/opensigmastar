#include <math.h>
#include <string.h>

#include "apc_internal.h"

#define DB_PER_AMPLITUDE 3.3219
#define SPEECH_FILTER    0.4

static void read_history(int16_t *history, int points, const short *samples, int channels)
{
    int i;

    memmove(history, history + points, points * sizeof(*history));
    for (i = 0; i < points; i++)
        history[points + i] = samples[i * channels];
}

static void apply_window(float *frame, int points)
{
    int step = APC_POINTS / points;
    int i;

    for (i = 0; i < points; i++)
    {
        frame[i] *= APC_WINDOW_TABLE[i * step];
        frame[points + i] *= APC_WINDOW_TABLE[(points - i) * step];
    }
}

static void add_tail(short *samples, int channels, const float *frame, float *tail, int points)
{
    int i;

    for (i = 0; i < points; i++)
    {
        int value = (int)(frame[i] + tail[i]);

        samples[i * channels] = value < INT16_MIN ? INT16_MIN : value > INT16_MAX ? INT16_MAX : value;
    }
    memcpy(tail, frame + points, points * sizeof(*tail));
}

static void multiply_bins(float *spectrum, const float *gain)
{
    int i;

    for (i = 0; i < APC_BINS; i++)
    {
        spectrum[2 * i]     = spectrum[2 * i] * gain[i] * (1.0f / APC_WINDOW);
        spectrum[2 * i + 1] = spectrum[2 * i + 1] * gain[i] * (1.0f / APC_WINDOW);
    }
}

static void process_channel(struct apc_object *apc, int channel, short *samples)
{
    float *frame = apc->frame[channel];
    int    i;

    read_history(apc->history[channel], APC_POINTS, samples, apc->init.channel);
    for (i = 0; i < APC_WINDOW; i++)
        frame[i] = apc->history[channel][i];
    apply_window(frame, APC_POINTS);
    apc_fft_forward(&apc->fft, frame);
    if (apc->nr && apc->nr->config.anr_enable)
        apc_ns_process(&apc->nr->ns[channel], &apc->nr->work, frame);
    if (apc->eq && apc->eq->config.eq_enable)
        multiply_bins(frame, apc->eq->gain);
    if (apc->eq && apc->eq->high_pass.hpf_enable)
        multiply_bins(frame, apc->eq->high_pass_gain);
    apc_fft_inverse(&apc->fft, frame);
    apply_window(frame, APC_POINTS);
    add_tail(samples, apc->init.channel, frame, apc->tail[channel], APC_POINTS);
}

#ifdef AGC_HISTORY
static void run_leveller(struct apc_object *apc, short *samples)
{
    static short         silence[APC_CHANNELS * APC_POINTS];
    struct apc_leveller *leveller = apc->leveller;
    int                  started;

    if ((double)leveller->samples <= apc->init.sample_rate * 0.5)
        leveller->samples += APC_POINTS;
    started = (double)leveller->samples >= apc->init.sample_rate * 0.5;
    IaaAgc_Run(leveller->agc, started ? samples : silence);
    if (!apc->nr || !apc->nr->config.anr_enable || apc->nr->config.user_mode == 2)
        apc_agc_apply(leveller->agc, samples);
}
#else
static void level_block(struct apc_object *apc, int channel, short *samples)
{
    struct apc_leveller *leveller = apc->leveller;
    struct apc_agc *     agc      = &leveller->agc[channel];
    int                  points   = agc->init.point_number;
    float                frame[2 * AGC_POINTS_MAX];
    int                  i;

    read_history(leveller->history[channel], points, samples, apc->init.channel);
#ifdef AGC_FIRST_BLOCK
    IaaAgc_Run(agc, leveller->history[channel] + points + leveller->block * points * apc->init.channel);
#else
    IaaAgc_Run(agc, leveller->history[channel] + points);
#endif
    for (i = 0; i < 2 * points; i++)
        frame[i] = leveller->history[channel][i];
    apply_window(frame, points);
    if (leveller->active && (!apc->nr || !apc->nr->config.anr_enable || apc->nr->config.user_mode == 2))
    {
        float factor = (float)pow(2.0, (double)((float)agc->gain * 0.5f / 20.0f) * DB_PER_AMPLITUDE);

        for (i = 0; i < 2 * points; i++)
            frame[i] *= factor;
    }
    apply_window(frame, points);
    add_tail(samples, apc->init.channel, frame, leveller->tail[channel], points);
}

static void run_leveller(struct apc_object *apc, short *samples)
{
    struct apc_leveller *leveller = apc->leveller;
    int                  points   = leveller->agc[0].init.point_number;
    unsigned int         channel;
    int                  block;

    if ((double)leveller->samples <= apc->init.sample_rate * 0.5)
        leveller->samples += APC_POINTS;
    else
        leveller->active = 1;
    if (apc->nr && apc->nr->config.anr_enable && apc->nr->ns[0].last_filter < SPEECH_FILTER)
        leveller->active = 1;
    for (channel = 0; channel < apc->init.channel; channel++)
        for (block = 0; block < APC_POINTS / points; block++)
        {
#ifdef AGC_FIRST_BLOCK
            leveller->block = block;
#endif
            level_block(apc, channel, samples + block * points * apc->init.channel + channel);
        }
}
#endif

int IaaApc_Run(APC_HANDLE handle, short *samples)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (!apc)
    {
        ALGO_MSG("[%s]The ApcHandle is NULL\t", __func__);
        return -1;
    }
    if (apc->magic != APC_MAGIC)
    {
        ALGO_MSG("[%s]The ApcHandle is dirty in IaaApc_Run\t", __func__);
        return -1;
    }
    if (!apc->initialised)
        return -1;
    for (channel = 0; channel < apc->init.channel; channel++)
        process_channel(apc, channel, samples + channel);
    if (apc->leveller && apc->leveller->enable)
        run_leveller(apc, samples);
    return 0;
}
