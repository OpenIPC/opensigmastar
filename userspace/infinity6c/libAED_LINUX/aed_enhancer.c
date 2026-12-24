#include <string.h>

#include "aed_internal.h"

#define AGC_FILTER_MIN 0.4

void aed_enhancer_init(struct aed_enhancer *enhancer)
{
    memset(enhancer, 0, sizeof(*enhancer));
    aed_ns_init(&enhancer->ns);
}

static void apply_window(float *data, const float *window, int half)
{
    int i;

    for (i = 0; i < half; i++)
    {
        data[i] *= window[i];
        data[half + i] *= window[half - i];
    }
}

static void overlap_add(float *data, float *tail, int16_t *out, int half)
{
    int i;

    for (i = 0; i < half; i++)
        out[i] = saturate16((int)(tail[i] + data[i]));
    memcpy(tail, data + half, half * sizeof(*tail));
}

static void reduce_noise(struct aed_enhancer *enhancer, struct aed_fft *fft, float *frame, int16_t *audio)
{
    int i;

    memmove(enhancer->history, enhancer->history + AED_HOP, AED_HOP * sizeof(*audio));
    memcpy(enhancer->history + AED_HOP, audio, AED_HOP * sizeof(*audio));
    for (i = 0; i < AED_FFT_POINTS; i++)
        frame[i] = enhancer->history[i];

    apply_window(frame, aed_overlap_window, AED_HOP);
    aed_fft_forward(fft, frame);
    aed_ns_process(&enhancer->ns, frame);
    aed_fft_inverse(fft, frame);
    apply_window(frame, aed_overlap_window, AED_HOP);
    overlap_add(frame, enhancer->tail, audio, AED_HOP);
}

static void control_gain(struct aed_enhancer *enhancer, int16_t *block)
{
    float data[2 * AGC_BLOCK];
    int   i;

    memcpy(enhancer->agc_history, enhancer->agc_history + AGC_BLOCK, AGC_BLOCK * sizeof(*block));
    memcpy(enhancer->agc_history + AGC_BLOCK, block, AGC_BLOCK * sizeof(*block));
    aed_agc_process(&enhancer->agc, block);

    for (i = 0; i < 2 * AGC_BLOCK; i++)
        data[i] = enhancer->agc_history[i];
    apply_window(data, aed_agc_window, AGC_BLOCK);
    if (enhancer->agc_active)
    {
        float factor = aed_agc_factor(&enhancer->agc);

        for (i = 0; i < 2 * AGC_BLOCK; i++)
            data[i] *= factor;
    }
    apply_window(data, aed_agc_window, AGC_BLOCK);
    overlap_add(data, enhancer->agc_tail, block, AGC_BLOCK);
}

void aed_enhancer_run(struct aed_enhancer *enhancer, struct aed_fft *fft, float *frame, int16_t *audio)
{
    int i;

    reduce_noise(enhancer, fft, frame, audio);

    if (enhancer->agc_started || (double)enhancer->ns.last_filter < AGC_FILTER_MIN)
        enhancer->agc_active = 1;
    enhancer->agc_started = 1;
    for (i = 0; i < AED_HOP; i += AGC_BLOCK)
        control_gain(enhancer, audio + i);
}
