#include <math.h>
#include <string.h>

#include "audio_neon.h"
#include "bf_internal.h"

#define SAMPLE_SCALE   3.0517578125e-05f
#define SPECTRUM_SCALE 256.0f
#define OUTPUT_SCALE   (1.0 / 0.7)
#define FILTER_TAPS    22
#define FILTER_DELAY   (FILTER_TAPS / 2)
#define EDGE_BINS      8

static const float gain_filter[FILTER_TAPS] = {
    0.0018f, 0.0072f, 0.0157f, 0.0266f, 0.039f,  0.0519f, 0.0643f, 0.0752f, 0.0837f, 0.0891f, 0.091f,
    0.0891f, 0.0837f, 0.0752f, 0.0643f, 0.0519f, 0.039f,  0.0266f, 0.0157f, 0.0072f, 0.0018f, 0.0f,
};

static const float edge_level[EDGE_BINS] = {
    0.5455f, 0.6346f, 0.7183f, 0.7935f, 0.8578f, 0.9097f, 0.9487f, 0.9753f,
};

static void apply_window(float *data)
{
    int i;

    for (i = 0; i < BF_WINDOW / 2; i++)
    {
        data[i] *= audio_window[i];
        data[BF_WINDOW / 2 + i] *= audio_window[BF_WINDOW / 2 - i];
    }
}

void bf_push_audio(struct bf_object *bf)
{
    int mic, i;

    for (mic = 0; mic < BF_MICS; mic++)
    {
        float *history = bf->history[mic];

        memcpy(history, history + BF_FRAME, BF_FRAME * sizeof(float));
        for (i = 0; i < BF_FRAME; i++)
            history[BF_FRAME + i] = (float)bf->pcm[mic][i] * SAMPLE_SCALE;
    }
    bf->level = sqrtf(audio_dot(bf->history[0], bf->history[0], BF_WINDOW) * (1.0f / BF_WINDOW));
}

void bf_analyse(struct bf_object *bf)
{
    int mic;

    for (mic = 0; mic < BF_MICS; mic++)
    {
        float data[BF_SPECTRUM] = {0};

        memcpy(data, bf->history[mic], sizeof(bf->history[mic]));
        apply_window(data);
        audio_fft_forward(&bf->fft, data);
        memcpy(bf->spectrum[mic], data, sizeof(bf->spectrum[mic]));
    }
    memcpy(bf->raw, bf->spectrum[1], sizeof(bf->raw));
}

void bf_calibrate(struct bf_object *bf)
{
    float reference[BF_BINS], ratio[BF_BINS], work[BF_SPECTRUM];
    int   mic;

    if (!bf->calibration)
        return;
    for (mic = 0; mic < BF_MICS; mic++)
    {
        memcpy(work, bf->spectrum[mic], sizeof(work));
        audio_scale(work, BF_SPECTRUM, SPECTRUM_SCALE);
        nr_power(work, mic ? ratio : reference, BF_BINS);
        if (!mic)
            continue;
        bf_add_constant(ratio, ratio, BF_BINS, BF_EPSILON);
        bf_divide(reference, ratio, ratio, BF_BINS);
        audio_sqrt(ratio, ratio, BF_BINS);
        nr_complex_scale(bf->spectrum[mic], ratio, bf->spectrum[mic], BF_BINS);
    }
}

void bf_combine(struct bf_object *bf)
{
    float product[BF_SPECTRUM];
    int   mic;

    memset(bf->output, 0, sizeof(bf->output));
    for (mic = 0; mic < BF_MICS; mic++)
    {
        bf_multiply(bf->weight[mic], bf->spectrum[mic], product, BF_BINS);
        nr_add(bf->output, product, bf->output, BF_SPECTRUM);
    }
}

static void smooth_gain(struct bf_object *bf)
{
    float       padded[BF_BINS + 2 * (FILTER_TAPS - 1)] = {0};
    float       filtered[BF_BINS + FILTER_TAPS - 1];
    float *     gain = bf->gain;
    float32x4_t level, scale;
    int         i;

    memcpy(padded + FILTER_TAPS - 1, bf->mask, sizeof(bf->mask));
    nr_convolve(padded, gain_filter, BF_BINS, FILTER_TAPS, filtered);
    memcpy(gain, filtered + FILTER_DELAY, sizeof(bf->gain));

    for (i = 0; i < EDGE_BINS; i += 4)
    {
        float *low = gain + i, *high = gain + BF_BINS - 4 - i;

        level = vld1q_f32(edge_level + i);
        scale = vrecpeq_f32(level);
        scale = vmulq_f32(scale, vrecpsq_f32(scale, level));
        scale = vmulq_f32(scale, vrecpsq_f32(scale, level));
        vst1q_f32(low, vmulq_f32(vld1q_f32(low), scale));
        scale = vrev64q_f32(scale);
        scale = vcombine_f32(vget_high_f32(scale), vget_low_f32(scale));
        vst1q_f32(high, vmulq_f32(vld1q_f32(high), scale));
    }
    gain[EDGE_BINS] *= 1.0090817f;
    gain[EDGE_BINS + 1] *= 1.0018033f;
    gain[BF_BINS - 1 - EDGE_BINS] *= 1.0090817f;
    gain[BF_BINS - 2 - EDGE_BINS] *= 1.0018033f;
}

void bf_postfilter(struct bf_object *bf)
{
    float ones[BF_BINS], filtered[BF_SPECTRUM];

    if (bf->workflow == BF_WORKFLOW_AFTER_BF)
        audio_multiply(bf->speech_mask, bf->residual, bf->mask, BF_BINS);
    else
        memcpy(bf->mask, bf->speech_mask, sizeof(bf->mask));
    nr_limit_min(bf->mask, bf->mask, BF_BINS, BF_EPSILON);
    smooth_gain(bf);
    audio_fill(ones, BF_BINS, 1.0f);
    if (bf->workflow == BF_WORKFLOW_AFTER_BF)
    {
        nr_complex_scale(bf->output, bf->gain, filtered, BF_BINS);
        nr_smooth(bf->output, filtered, bf->output, BF_SPECTRUM, bf->gain_memory);
        memcpy(bf->gain, ones, sizeof(bf->gain));
    }
    else
        nr_smooth(ones, bf->gain, bf->gain, BF_BINS, bf->gain_memory);
}

void bf_synthesise(struct bf_object *bf, int16_t *out)
{
    float data[BF_SPECTRUM];
    int   i;

    memcpy(data, bf->output, sizeof(data));
    audio_fft_inverse(&bf->fft, data);
    apply_window(data);
    audio_scale(data, BF_WINDOW, 32768.0f);
    nr_add(data, bf->overlap, bf->overlap, BF_WINDOW);
    for (i = 0; i < BF_FRAME; i++)
    {
        double value = (double)(bf->overlap[i] * bf->config.output_gain) * OUTPUT_SCALE;

        out[i] = value > INT16_MAX ? INT16_MAX : value < INT16_MIN ? INT16_MIN : (int16_t)value;
    }
    memcpy(bf->overlap, bf->overlap + BF_FRAME, BF_FRAME * sizeof(float));
    memset(bf->overlap + BF_FRAME, 0, BF_FRAME * sizeof(float));
}
