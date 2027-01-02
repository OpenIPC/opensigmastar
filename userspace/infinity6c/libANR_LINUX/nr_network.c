/* Copyright (c) 2018 Gregor Richards
 * Copyright (c) 2017 Mozilla */
/*
   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions
   are met:

   - Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

   - Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
   ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
   LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
   A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR
   CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
   EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
   PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
   PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
   LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
   NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
   SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include <math.h>
#include <string.h>

#include "anr_internal.h"
#include "audio_neon.h"
#include "nr_vector.h"

#define AVERAGE_FRAMES 10
#define SPREAD         5
#define SPREAD_SCALE   0.09091
#define QUIET_FRAMES   127
#define PASSBAND       0.9959999918937683
#define FEEDBACK       1.9959900379180908

static const uint8_t band_edges[NN_BANDS] = {0,  4,  8,  12, 16, 20, 24,  28,  32,
                                             40, 48, 56, 64, 80, 96, 112, 136, 160};

#ifndef CHIP_IFORD
static const struct nr_tracker tracker = {AVERAGE_FRAMES, 31.622776f, 0.9f, 0.8f};
#endif

void nr_network_init(struct nr_network *network)
{
    float *weights = network->band_weights;
    int    band;
    int    i;

    memset(network, 0, sizeof(*network));
    nr_fft_init(&network->fft);
    for (i = 0; i < NN_BINS; i++)
        network->extra_gains[i] = 1.0f;
    for (i = 0; i < NN_FRAME; i++)
    {
        double value = sin((i + 0.5) * (1.5707963267948966 / NN_FRAME));

        network->window[i]                 = (float)sin((value * value) * 1.5707963267948966);
        network->window[NN_WINDOW - 1 - i] = network->window[i];
    }
    for (band = 0; band < NN_BANDS - 1; band++)
    {
        int size = band_edges[band + 1] - band_edges[band];

        for (i = 0; i < size; i++)
        {
            weights[i]        = (float)(rint(1e6 * (size - i) / size) / 1e6);
            weights[size + i] = (float)(rint(1e6 * i / size) / 1e6);
        }
        weights += 2 * size;
    }
}

static void high_pass(struct nr_network *network, const float *in, float *out)
{
    float *memory = network->filter;
    int    i;

    for (i = 0; i < NN_FRAME; i++)
    {
        float x = in[i];
        float y = x + memory[0];

        memory[0] = (float)(((double)memory[1] + (double)x * -2.0) - (double)y * -FEEDBACK);
        memory[1] = (float)((double)x - (double)y * PASSBAND);
        out[i]    = y;
    }
}

static void multiply_window(const struct nr_network *network, float *samples)
{
    audio_multiply(samples, network->window, samples, NN_WINDOW);
}

static void transform(struct nr_network *network, float *samples, float *spectrum)
{
    int i;

    multiply_window(network, samples);
    for (i = 0; i < NN_WINDOW; i += 4)
    {
        float32x4x2_t x = {{vld1q_f32(samples + i), vdupq_n_f32(0)}};

        vst2q_f32(network->input + 2 * i, x);
    }
    nr_fft_run(&network->fft, network->input, network->output);
    memcpy(spectrum, network->output, 2 * NN_BINS * sizeof(*spectrum));
}

static void synthesise(struct nr_network *network, const float *spectrum, float *audio)
{
    const float scale = NN_WINDOW;
    float *     in    = network->input;
    float *     out   = network->output;
    float       samples[NN_WINDOW];
    int         i;

    memcpy(in, spectrum, 2 * NN_BINS * sizeof(*spectrum));
    for (i = NN_BINS; i < NN_WINDOW; i++)
    {
        in[2 * i]     = in[2 * (NN_WINDOW - i)];
        in[2 * i + 1] = -in[2 * (NN_WINDOW - i) + 1];
    }
    nr_fft_run(&network->fft, in, out);
    samples[0] = out[0] * scale;
    for (i = 1; i < NN_WINDOW; i++)
        samples[i] = out[2 * (NN_WINDOW - i)] * scale;
    multiply_window(network, samples);
    nr_add(samples, network->synthesis, audio, NN_FRAME);
    memcpy(network->synthesis, samples + NN_FRAME, sizeof(network->synthesis));
}

static void sum_bands(const struct nr_network *network, const float *values, float *bands)
{
    const float *weights = network->band_weights;
    int          band;

    for (band = 0; band < NN_BANDS; band++)
    {
        int first = band_edges[band ? band - 1 : 0];
        int count = band_edges[band < NN_BANDS - 1 ? band + 1 : band] - first;

        bands[band] = audio_dot(weights, values + first, count);
        weights += count;
    }
    bands[0]            = bands[0] + bands[0];
    bands[NN_BANDS - 1] = bands[NN_BANDS - 1] + bands[NN_BANDS - 1];
}

static void band_energy(const struct nr_network *network, const float *spectrum, float *bands)
{
    float power[NN_FRAME];

    nr_power(spectrum, power, NN_FRAME);
    sum_bands(network, power, bands);
}

static void spread_bands(const struct nr_network *network, const float *bands, float *bins)
{
    const float *weights = network->band_weights;
    int          band;
    int          i;

    memset(bins, 0, NN_BINS * sizeof(*bins));
    for (band = 0; band < NN_BANDS - 1; band++)
    {
        int first = band_edges[band];
        int size  = band_edges[band + 1] - first;

        for (i = 0; i < size; i += 4)
            vst1q_f32(bins + first + i, vmlaq_n_f32(vmulq_n_f32(vld1q_f32(weights + size + i), bands[band + 1]),
                                                    vld1q_f32(weights + i), bands[band]));
        weights += 2 * size;
    }
}

static void comb_filter(const struct nr_network *network, float *out)
{
    static const float taps[] = {0.25f, 0.5f, 0.25f};
    const float *      center = network->history + NN_HISTORY - NN_FRAME - NN_WINDOW;
    int                k;
    int                i;

    memset(out, 0, NN_WINDOW * sizeof(*out));
    for (k = 0; k < 3; k++)
    {
        int lag = (1 - k) * network->period;

        if (lag < 1 - NN_FRAME || lag > NN_FRAME - 1)
            continue;
        for (i = 0; i < NN_WINDOW; i += 4)
            vst1q_f32(out + i, vmlaq_n_f32(vld1q_f32(out + i), vld1q_f32(center + lag + i), taps[k]));
    }
}

static void correlate_bands(const struct nr_network *network, const float *spectrum, const float *comb,
                            const float *energy, const float *comb_energy, float *out)
{
    float products[NN_FRAME];
    int   i;

    nr_correlation(spectrum, comb, products, NN_FRAME);
    sum_bands(network, products, out);
    for (i = 0; i < NN_BANDS; i++)
    {
        double value = (double)out[i] / (sqrt((double)(energy[i] * comb_energy[i])) + 1e-8);

        if (value < 0.0)
            value = 0;
        out[i] = (float)(value > 1.0 ? 1.0 : value);
    }
}

static int is_quiet(const float *energy)
{
    float32x4_t sums = vaddq_f32(vld1q_f32(energy), vld1q_f32(energy + 4));

    sums = vaddq_f32(sums, vld1q_f32(energy + 8));
    sums = vaddq_f32(sums, vld1q_f32(energy + 12));
    return !((double)((energy[17] + energy[16]) + audio_sum_lanes(sums)) >= 0.1);
}

static void log_bands(float *bands)
{
    float follow  = -2.0f;
    float highest = -2.0f;
    int   i;

    for (i = 0; i < NN_BANDS; i++)
    {
        double level = (double)(float)log10((double)bands[i] + 0.01);
        double low   = (double)(highest - 7.0f);
        double decay = (double)follow - 1.5;

        if (level < low)
            level = low;
        if (level < decay)
            level = decay;
        bands[i] = (float)level;
        follow   = (float)((double)bands[i] >= decay ? (double)bands[i] : decay);
        if (highest < bands[i])
            highest = bands[i];
    }
    for (i = 0; i < NN_BANDS; i++)
    {
        bands[i] = bands[i] > 10.0f ? 1.0f : (bands[i] + 2.0f) * 0.083333336f;
        if (bands[i] < 0.0f)
            bands[i] = 0;
    }
}

static void find_features(struct nr_network *network, const float *correlation, float period_correlation,
                          float *features)
{
    float samples[NN_WINDOW];
    float spectrum[2 * NN_BINS];
    int   i;

    memcpy(samples, network->history + NN_HISTORY - NN_WINDOW, sizeof(samples));
    transform(network, samples, spectrum);
    band_energy(network, spectrum, features);
    log_bands(features);
    memcpy(features + NN_BANDS, correlation, NN_BANDS * sizeof(*features));
    features[2 * NN_BANDS]     = (float)network->period * (1.0f / NN_PERIOD_MAX);
    features[2 * NN_BANDS + 1] = period_correlation;
    for (i = 0; i < NN_FEATURES; i++)
        if (features[i] != features[i])
            features[i] = 0;
}

#ifdef CHIP_IFORD
static void hold_gains(const struct nr_state *nr, struct nr_network *network)
{
    float *gains = network->layers.gains;
    float  exponent[NN_BANDS];

    audio_fill(exponent, NN_BANDS, nr->parameters.network_exponent);
    audio_pow(gains, exponent, gains, NN_BANDS);
    nr_remember_gain(gains, network->previous_gains, NN_BANDS, nr->parameters.network_alpha);
}
#endif

static void shape_gains(struct nr_network *network, const float *energy)
{
    float *gains  = network->layers.gains;
    float  shaped = 0;
    float  linear = 0;
    float  bends[NN_BANDS];
    float  ratio;
    int    i;

#ifndef CHIP_IFORD
    nr_remember_gain(gains, network->previous_gains, NN_BANDS, 0.1f);
#endif
    for (i = 0; i < NN_BANDS; i++)
    {
        bends[i] = (float)((double)gains[i] * sin((double)gains[i] * 1.5707963267948966));
        shaped += bends[i] * energy[i];
        linear += gains[i] * energy[i];
    }
    ratio = linear / (shaped + 1e-6f);
    audio_scale(bends, NN_BANDS, (float)sqrt(((double)ratio * 1.02) / (1.0 + (double)(ratio * ratio) * 0.02)));
    memcpy(gains, bends, sizeof(bends));
}

static void add_comb(const struct nr_network *network, float *spectrum, const float *comb, const float *energy,
                     const float *comb_energy, const float *correlation)
{
    const float *gains = network->layers.gains;
    float        bands[NN_BANDS];
    float        bins[NN_BINS];
    int          i;

    for (i = 0; i < NN_BANDS; i++)
    {
        float  gain   = gains[i] * gains[i];
        float  square = correlation[i] * correlation[i];
        double amount = 1.0;

        if (!(gains[i] < correlation[i]))
        {
            float value = (float)((double)((1.0f - gain) * square) / ((double)((1.0f - square) * gain) + 1e-8));

            if (value < 0.0f)
                value = 0;
            amount = (double)(float)sqrt((double)(value > 1.0f ? 1.0f : value));
        }
        bands[i] = (float)(sqrt((double)energy[i] / ((double)comb_energy[i] + 1e-8)) * amount);
    }
    spread_bands(network, bands, bins);
    for (i = 0; i < NN_BINS; i++)
        vst1_f32(spectrum + 2 * i, vmla_n_f32(vld1_f32(spectrum + 2 * i), vld1_f32(comb + 2 * i), bins[i]));

    band_energy(network, spectrum, bands);
    for (i = 0; i < NN_BANDS; i++)
        bands[i] = (float)sqrt((double)energy[i] / ((double)bands[i] + 1e-8));
    spread_bands(network, bands, bins);
    nr_complex_scale(spectrum, bins, spectrum, NN_BINS);
}

static void spread_gain(float *gain)
{
    float sum = (((gain[2] + gain[1]) + gain[3]) + gain[4]) + gain[5];
    int   i;

    sum     = (sum + sum) + gain[0];
    gain[0] = (float)((double)sum * SPREAD_SCALE);
    for (i = 1; i < NN_BINS; i++)
    {
        float leaving  = gain[i > SPREAD ? i - SPREAD - 1 : SPREAD + 1 - i];
        float entering = 0;

        if (i + SPREAD < NN_BINS)
            entering = gain[i + SPREAD];
        else if (i + SPREAD > NN_BINS)
            entering = gain[2 * NN_BINS - SPREAD - i];
        if (i + SPREAD > NN_BINS)
            sum = (sum - leaving) + entering;
        else
            sum = (sum + entering) - leaving;
        gain[i] = (float)((double)sum * SPREAD_SCALE);
    }
}

static void filter_noise(struct nr_state *nr, const float *spectrum, float *gain)
{
    struct nr_imcra *state = &nr->imcra;
    float            limited[NN_BINS];
    float            mask[NN_BINS];
#ifdef CHIP_IFORD
    const struct nr_tracker tracker = nr->parameters.mode5;
#endif

    if (!(state->frames & 0x8000))
        state->frames++;
    nr_power(spectrum, state->power, NN_BINS);
    if (!nr_average_noise(state, NN_BINS, tracker.average_frames))
        nr_track_noise(state, NN_BINS, &tracker);
#ifdef CHIP_IFORD
    nr_update_prior(state, NN_BINS, tracker.alpha_prior);
#else
    nr_update_prior(state, NN_BINS, 0.98f);
#endif
    nr_wiener_gain(state, NN_BINS);
    nr_limit_gain(state, NN_BINS, limited);
    audio_multiply(state->gain, limited, state->gain, NN_BINS);
    audio_multiply(state->gain, limited, state->gain, NN_BINS);
    nr_limit_max(state->gain, state->gain, NN_BINS, 1.0f);
    nr_limit_min(state->gain, state->gain, NN_BINS, 0);
    spread_gain(state->gain);
    if (nr->fade && nr_is_starting(nr))
        audio_scale(state->gain, NN_BINS, nr->fade_gain);
    audio_fill(mask, NN_BINS, state->frames <= QUIET_FRAMES ? 0 : 1.0f);
    audio_multiply(state->gain, mask, mask, NN_BINS);
    nr_blend(gain, mask, nr->nn_bias, gain, NN_BINS);
}

#ifdef CHIP_IFORD
static void limit_gains(struct nr_state *nr, const float *spectrum, float *gain)
{
    float lowest[NN_BINS];

    if (nr->parameters.sinetone.enable)
    {
        nr_power(spectrum, nr->imcra.power, NN_BINS);
        nr_find_tones(nr, nr->imcra.power, NN_BINS);
        nr_keep_tones(nr, gain, NN_BINS);
    }
    audio_fill(lowest, NN_BINS, nr->parameters.network_lowest);
    nr_add(gain, lowest, gain, NN_BINS);
    nr_limit_max(gain, gain, NN_BINS, 1.0f);
}
#endif

static void reduce_noise(struct nr_state *nr, float *audio)
{
    struct nr_network *network = &nr->network;
    float              samples[NN_WINDOW];
    float              spectrum[2 * NN_BINS];
    float              comb[2 * NN_BINS];
    float              energy[NN_BANDS];
    float              comb_energy[NN_BANDS];
    float              correlation[NN_BANDS];
    float              features[NN_FEATURES];
    float              gain[NN_BINS];
    float              pitch[NN_PITCH_SAMPLES / 2];
    float              period_correlation;
    int                period;

    memmove(network->history, network->history + NN_FRAME, (NN_HISTORY - NN_FRAME) * sizeof(float));
    high_pass(network, audio, network->history + NN_HISTORY - NN_FRAME);

    memcpy(samples, network->history + NN_HISTORY - NN_FRAME - NN_WINDOW, sizeof(samples));
    transform(network, samples, spectrum);
    band_energy(network, spectrum, energy);

    nr_pitch_downsample(network->history, pitch, NN_PITCH_SAMPLES);
    period = NN_PERIOD_MAX - nr_pitch_search(pitch + NN_PERIOD_MAX / 2, pitch, NN_WINDOW,
                                             NN_PERIOD_MAX - 3 * NN_PERIOD_MIN, &period_correlation);
    network->period_gain = nr_pitch_period(pitch, NN_PERIOD_MAX, NN_PERIOD_MIN, NN_WINDOW, &period, network->period,
                                           network->period_gain);
    network->period      = period;

    comb_filter(network, samples);
    transform(network, samples, comb);
    band_energy(network, comb, comb_energy);
    correlate_bands(network, spectrum, comb, energy, comb_energy, correlation);

    if (!is_quiet(energy))
    {
        find_features(network, correlation, period_correlation, features);
        nr_layers_run(&network->layers, features);
#ifdef CHIP_IFORD
        hold_gains(nr, network);
#endif
        shape_gains(network, energy);
        add_comb(network, spectrum, comb, energy, comb_energy, correlation);
        spread_bands(network, network->layers.gains, gain);
        if (nr->nn_filter)
            filter_noise(nr, spectrum, gain);
#ifdef CHIP_IFORD
        limit_gains(nr, spectrum, gain);
#endif
        nr_complex_scale(spectrum, gain, spectrum, NN_BINS);
        if (network->has_extra_gains)
            nr_complex_scale(spectrum, network->extra_gains, spectrum, NN_BINS);
    }
    synthesise(network, spectrum, audio);
}

static float frame_energy(const float *audio)
{
    float32x4_t sums = vdupq_n_f32(0);
    int         i;

    for (i = 0; i < NN_FRAME; i += 4)
    {
        float32x4_t x = vmulq_n_f32(vld1q_f32(audio + i), 1.0f / 65536);

        sums = vmlaq_f32(sums, x, x);
    }
    return audio_sum_lanes(sums);
}

void nr_network_run(struct nr_state *nr, float *audio)
{
    int run = nr_next_frame(nr);
    int i;

    if (!run || frame_energy(audio) == 0.0f)
        return;
    reduce_noise(nr, audio);
    if (nr->fade && nr_is_starting(nr))
        for (i = 0; i < NN_FRAME; i++)
            audio[i] = nr->fade_gain * audio[i];
}
