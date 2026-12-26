/*
 *  Copyright (c) 2011 The WebRTC project authors. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "anr_internal.h"
#include "audio_neon.h"
#include "nr_vector.h"

#pragma GCC optimize("fp-contract=off")

#define BLOCK_BINS        (NR_BINS - 1)
#define FIRST_WINDOW      50
#define QUANTILE_WINDOW   200
#define QUIET_FRAMES      120
#define INPUT_SCALE       (1.0f / 256)
#define TINY              (0.0001f / 65536)
#define VARIANCE_TINY     (0.0001f / 65536 / 65536)
#define FORGET            (1.0f - 0.99f)
#define MAGNITUDE_OFFSET  1.52587890625e-05
#define SMALLEST          1e-6f
#define START_FRAMES      200
#define PRIOR_MAX         0.999f
#define PRIOR_MIN         0.01f
#define SPEECH_LOG_RANGE  6.9078002f
#define GAMMA_SPEECH      0.99f
#define GAMMA_PAUSE       0.9f
#define BIN_RATIO         0.1f
#define BIN_FLATNESS      0.05f
#define BIN_DIFFERENCE    0.1f
#define RATIO_RANGE       1.0f
#define RATIO_FLUCTUATION 0.05f
#define RATIO_FACTOR      1.2f
#define RATIO_MIN         0.2f
#define RATIO_MAX         1.0f
#define FLATNESS_FACTOR   0.9f
#define FLATNESS_LOWEST   0.6f
#define FLATNESS_MIN      0.1f
#define FLATNESS_MAX      0.95f
#define DIFFERENCE_MIN    0.16f
#define DIFFERENCE_MAX    1.0f
#define PEAK_COUNT        15

void nr_webrtc_init(struct nr_webrtc *state)
{
    memset(state, 0, sizeof(*state));
    audio_fill(state->density, NR_BINS, 0.3f);
    audio_fill(state->log_quantile, NR_BINS, 8.0f);
    audio_fill(state->previous_gain, NR_BINS, 0.9999f);
    audio_fill(state->log_ratio, NR_BINS, 0.5f);
    state->quantile_count       = QUANTILE_WINDOW;
    state->quantile_step        = 0.25f;
    state->prior                = 0.5f;
    state->ratio                = 0.5f;
    state->flatness             = 0.5f;
    state->difference           = 0.5f;
    state->threshold_ratio      = 0.5f;
    state->threshold_flatness   = 0.5f;
    state->threshold_difference = 0.5f;
    state->weight_ratio         = 1.0f;
    state->window_left          = FIRST_WINDOW;
}

static const float *smooth_magnitude(struct nr_state *nr, struct nr_webrtc_work *work)
{
    float *smooth = nr->webrtc.magnitude;

    if (!nr->parameters.farfield)
        return work->magnitude;
    nr_smooth(work->magnitude, smooth, smooth, NR_BINS, nr->parameters.farfield_alpha[0]);
    return smooth;
}

static float measure(struct nr_webrtc *state, struct nr_webrtc_work *work, const float *input)
{
    const float scale     = 1.0f / NR_BINS;
    const float last      = input[2 * (NR_BINS - 1)];
    float *     magnitude = work->magnitude;
    float       energy;
    float       sum;
    int         i;

    magnitude[0]           = (float)abs((int)input[0]) + (float)MAGNITUDE_OFFSET;
    magnitude[NR_BINS - 1] = (float)abs((int)last) + (float)MAGNITUDE_OFFSET;
    energy                 = nr_fused(last * last, input[0], input[0]) / NR_BINS;
    sum                    = magnitude[NR_BINS - 1] + magnitude[0];
    for (i = 1; i < NR_BINS; i += 2)
    {
        const float *bin    = input + 2 * i;
        float        first  = nr_fused(bin[1] * bin[1], bin[0], bin[0]);
        float        second = nr_fused(bin[3] * bin[3], bin[2], bin[2]);

        magnitude[i]     = (float)(sqrt((double)first) + MAGNITUDE_OFFSET);
        magnitude[i + 1] = (float)(sqrt((double)second) + MAGNITUDE_OFFSET);
        energy           = nr_fused(energy, scale, first + second);
        sum += magnitude[i] + magnitude[i + 1];
    }
    state->magnitude_sum = sum;
    return energy;
}

static void measure_flatness(struct nr_webrtc *state, struct nr_webrtc_work *work, const float *magnitude)
{
    float  logs = 0;
    float  rest;
    double mean;
    int    i;

    for (i = 0; i < NR_BINS; i++)
        work->log_magnitude[i] = logf(magnitude[i]);
    for (i = 1; i < NR_BINS && magnitude[i] > 0.0f; i++)
        logs += work->log_magnitude[i];
    if (i < NR_BINS)
    {
        state->flatness = (float)((double)state->flatness * 0.7);
        return;
    }
    mean            = nr_fused_double((double)logs, (double)(float)(NR_BINS - 1), 11.090354888959125);
    mean            = exp((double)((float)mean / NR_BINS));
    rest            = (state->magnitude_sum - magnitude[0]) / NR_BINS;
    rest            = nr_fused(-state->flatness, (float)(mean / (double)rest), 1.5258789e-05f);
    state->flatness = (float)nr_fused_double((double)state->flatness, (double)rest, 0.3);
}

static void copy_quantiles(struct nr_webrtc *state)
{
    int i;

    for (i = 0; i < NR_BINS; i++)
        state->quantile[i] = expf(state->log_quantile[i]);
}

static void estimate_quantiles(struct nr_webrtc *state, struct nr_webrtc_work *work)
{
    int    count = state->quantile_count;
    float  scale;
    float  up;
    double down;
    int    i;

    if (state->quantile_updates < QUANTILE_WINDOW)
        state->quantile_updates++;
    else
        state->quantile_step = 0.15f;
    scale = 1.0f / (float)(count + 1);
    up    = scale * state->quantile_step;
    down  = ((double)state->quantile_step - 1.0) / (double)(count + 1);
    for (i = 0; i < NR_BINS; i++)
    {
        float level   = state->log_quantile[i];
        float target  = work->log_magnitude[i];
        float density = state->density[i];
        float delta   = density > 1.0f ? 40.0f / density : 40.0f;

        if (level >= target)
            level = (float)nr_fused_double((double)level, down, (double)delta);
        else
            level = nr_fused(level, up, delta);
        state->log_quantile[i] = level;
        if ((float)abs((int)(target - level)) < 0.1f)
            state->density[i] = nr_fused(5.0f, (float)count, density) * scale;
    }
    if (count >= QUANTILE_WINDOW)
    {
        count = 0;
        if (state->quantile_updates >= QUANTILE_WINDOW)
            copy_quantiles(state);
    }
    state->quantile_count = count + 1;
    if (state->quantile_updates < QUANTILE_WINDOW)
        copy_quantiles(state);
    memcpy(work->noise, state->quantile, sizeof(work->noise));
}

static void estimate_snr(struct nr_state *nr, struct nr_webrtc_work *work)
{
    struct nr_webrtc *state  = &nr->webrtc;
    const float       weight = nr->parameters.prior_weight;
    int               i;

    for (i = 0; i < NR_BINS; i++)
    {
        float post = 0;

        if (work->noise[i] < work->magnitude[i])
            post = work->magnitude[i] / (work->noise[i] + TINY) - 1.0f;
        work->post[i]  = post;
        work->prior[i] = post;
        if (weight != 0.0f)
        {
            work->previous[i] =
                state->previous_gain[i] * state->previous_magnitude[i] / (state->previous_noise[i] + TINY);
            work->prior[i] = nr_fused(post, weight, work->previous[i] - post);
        }
    }
}

static void measure_difference(struct nr_webrtc *state, const float *magnitudes, float energy)
{
    const float scale          = 1.0f / NR_BINS;
    float       mean_pause     = scale * nr_sum(state->pause, NR_BINS);
    float       mean_magnitude = state->magnitude_sum * scale;
    float32x4_t covariances    = vdupq_n_f32(0);
    float32x4_t pauses         = vdupq_n_f32(0);
    float32x4_t squares        = vdupq_n_f32(0);
    float       covariance;
    float       variance_pause;
    float       variance_magnitude;
    float       difference;
    int         i;

    for (i = 0; i + 4 <= NR_BINS; i += 4)
    {
        float32x4_t pause     = vsubq_f32(vld1q_f32(state->pause + i), vdupq_n_f32(mean_pause));
        float32x4_t magnitude = vsubq_f32(vld1q_f32(magnitudes + i), vdupq_n_f32(mean_magnitude));

        covariances = vfmaq_f32(covariances, pause, magnitude);
        pauses      = vfmaq_f32(pauses, pause, pause);
        squares     = vfmaq_f32(squares, magnitude, magnitude);
    }
    covariance         = audio_sum_lanes(covariances);
    variance_pause     = audio_sum_lanes(pauses);
    variance_magnitude = audio_sum_lanes(squares);
    for (; i < NR_BINS; i++)
    {
        float pause     = state->pause[i] - mean_pause;
        float magnitude = magnitudes[i] - mean_magnitude;

        covariance         = nr_fused(covariance, pause, magnitude);
        variance_pause     = nr_fused(variance_pause, pause, pause);
        variance_magnitude = nr_fused(variance_magnitude, magnitude, magnitude);
    }
    covariance *= scale;
    difference = covariance * covariance / nr_fused(VARIANCE_TINY, scale, variance_pause);
    if (difference < 0)
        difference = 0;
    difference = nr_fused(-difference, scale, variance_magnitude) / (state->energy_mean + VARIANCE_TINY);
    if (difference < 0)
        difference = 0;
    state->difference = nr_fused(state->difference, difference - state->difference, 0.3f);
    state->energy_sum += energy;
}

static void count_feature(int *histogram, float value, float width)
{
    if (value < NR_HISTOGRAM * width && value >= 0)
        histogram[(int)(value / width)]++;
}

struct peaks
{
    int   count[2];
    float position[2];
};

static void find_peaks(struct peaks *peaks, const int *histogram, float width, float spacing)
{
    int i;

    memset(peaks, 0, sizeof(*peaks));
    for (i = 0; i < NR_HISTOGRAM; i++)
    {
        float position = ((float)i + 0.5f) * width;

        if (histogram[i] > peaks->count[0])
        {
            peaks->count[1]    = peaks->count[0];
            peaks->position[1] = peaks->position[0];
            peaks->count[0]    = histogram[i];
            peaks->position[0] = position;
        }
        else if (histogram[i] > peaks->count[1])
        {
            peaks->count[1]    = histogram[i];
            peaks->position[1] = position;
        }
    }
    if ((float)abs((int)(peaks->position[1] - peaks->position[0])) < spacing &&
        (float)peaks->count[1] > (float)peaks->count[0] * 0.5f)
    {
        peaks->count[0] += peaks->count[1];
        peaks->position[0] = (peaks->position[1] + peaks->position[0]) * 0.5f;
    }
}

static float clamp(float value, float low, float high)
{
    if (value < low)
        return low;
    return value <= high ? value : high;
}

static void update_thresholds(struct nr_webrtc *state, int window)
{
    struct peaks peaks;
    float        average    = 0;
    float        complete   = 0;
    float        squares    = 0;
    float        flatness   = 0;
    float        difference = 0;
    float        fluctuation;
    int          total    = 0;
    int          features = 1;
    int          i;

    for (i = 0; i < NR_HISTOGRAM; i++)
    {
        float position = ((float)i + 0.5f) * BIN_RATIO;
        float count    = (float)state->histogram_ratio[i];

        if (position <= RATIO_RANGE)
        {
            average += count * position;
            total += state->histogram_ratio[i];
        }
        squares = nr_fused(squares, position * position, count);
        complete += count * position;
    }
    if (total > 0)
        average /= (float)total;
    fluctuation = nr_fused(squares / (float)window, -(complete / (float)window), average);
    if (fluctuation < RATIO_FLUCTUATION)
        state->threshold_ratio = RATIO_MAX;
    else
        state->threshold_ratio = clamp(average * RATIO_FACTOR, RATIO_MIN, RATIO_MAX);

    find_peaks(&peaks, state->histogram_flatness, BIN_FLATNESS, 0.1f);
    if (peaks.count[0] >= PEAK_COUNT && peaks.position[0] >= FLATNESS_LOWEST)
    {
        state->threshold_flatness = clamp(peaks.position[0] * FLATNESS_FACTOR, FLATNESS_MIN, FLATNESS_MAX);
        flatness                  = 1.0f;
        features++;
    }
    find_peaks(&peaks, state->histogram_difference, BIN_DIFFERENCE, 0.2f);
    state->threshold_difference = clamp(peaks.position[0] * RATIO_FACTOR, DIFFERENCE_MIN, DIFFERENCE_MAX);
    if (!(fluctuation < RATIO_FLUCTUATION) && peaks.count[0] >= PEAK_COUNT)
    {
        difference = 1.0f;
        features++;
    }
    state->weight_ratio      = 1.0f / (float)features;
    state->weight_flatness   = state->weight_ratio * flatness;
    state->weight_difference = state->weight_ratio * difference;
    memset(state->histogram_ratio, 0, sizeof(state->histogram_ratio));
    memset(state->histogram_flatness, 0, sizeof(state->histogram_flatness));
    memset(state->histogram_difference, 0, sizeof(state->histogram_difference));
    state->window_left = window;
    state->energy_mean = (state->energy_sum / (float)window + state->energy_mean) * 0.5f;
    state->energy_sum = 0;
}

static void update_model(struct nr_webrtc *state, int window)
{
    int left = --state->window_left;

    if (left > 0)
    {
        count_feature(state->histogram_ratio, state->ratio, BIN_RATIO);
        count_feature(state->histogram_flatness, state->flatness, BIN_FLATNESS);
        count_feature(state->histogram_difference, state->difference, BIN_DIFFERENCE);
    }
    else if (left == 0)
        update_thresholds(state, window);
}

static void update_prior(struct nr_webrtc *state, struct nr_webrtc_work *work)
{
    float sum = 0;
    float indicator;
    float combined;
    float value;
    int   i;

    for (i = 0; i < NR_BINS; i++)
    {
        float total   = nr_fused(1.0f, work->prior[i], 2.0f);
        float post    = work->post[i];
        float ratio   = state->log_ratio[i];
        float log_sum = logf(total);

        ratio = nr_fused(ratio, nr_fused(-post, work->prior[i], 2.0f) / total + ((post - log_sum) - ratio), 0.5f);
        state->log_ratio[i] = ratio;
        sum += ratio;
    }
    state->ratio = sum / NR_BINS;

    value     = (state->ratio - state->threshold_ratio) * (state->threshold_ratio > state->ratio ? 8.0f : 4.0f);
    indicator = 0.5f + tanhf(value) * 0.5f;
    combined  = indicator;
    value     = state->threshold_flatness < indicator ? 8.0f : 4.0f;
    value     = (state->threshold_flatness - state->flatness) * value;
    indicator = 0.5f + tanhf(value) * 0.5f;
    combined  = nr_fused(indicator * state->weight_flatness, combined, state->weight_ratio);
    value     = state->threshold_difference <= indicator ? 4.0f : 8.0f;
    value     = tanhf((state->difference - state->threshold_difference) * value);
    combined  = nr_fused(combined, state->weight_difference * 0.5f, value + 1.0f);
    state->prior = (float)nr_fused_double((double)state->prior, (double)(combined - state->prior), 0.1);
}

static void estimate_speech(struct nr_webrtc *state, struct nr_webrtc_work *work)
{
    float high;
    float low;
    float odds;
    int   i;

    if (state->prior >= 1.0f)
    {
        state->prior = PRIOR_MAX;
        high         = 0.0009326935f;
        low          = -13.814668f;
        odds         = 0.001000888f;
    }
    else if (state->prior >= PRIOR_MIN)
    {
        float log_odds;

        odds     = (1.0f - state->prior) / (state->prior + 0.0001f);
        log_odds = logf(odds);
        high     = log_odds + SPEECH_LOG_RANGE;
        low      = log_odds - SPEECH_LOG_RANGE;
    }
    else
    {
        state->prior = PRIOR_MIN;
        high         = 11.4929695f;
        low          = -2.3226304f;
        odds         = 98.019806f;
    }
    for (i = 0; i < NR_BINS; i++)
    {
        float ratio  = state->log_ratio[i];
        float speech = PRIOR_MAX;

        if (ratio < low)
            speech = 0;
        else if (ratio <= high)
        {
            float value = 1.0f / nr_fused(1.0f, expf(-ratio), odds);

            if (value < 1.0f)
                speech = value;
        }
        work->speech[i] = speech;
    }
}

static void update_noise(struct nr_webrtc *state, struct nr_webrtc_work *work, float limit)
{
    float last = GAMMA_PAUSE;
    int   i;

    for (i = 0; i < NR_BINS; i++)
    {
        float speech    = work->speech[i];
        float silence   = 1.0f - speech;
        float previous  = state->previous_noise[i];
        float magnitude = work->magnitude[i];
        float mixed     = nr_fused(previous * speech, magnitude, silence);
        float noise     = nr_fused((1.0f - last) * mixed, previous, last);
        float gamma     = GAMMA_SPEECH;

        if (speech <= limit)
        {
            gamma = GAMMA_PAUSE;
            if (speech != limit)
            {
                float pause = state->pause[i];

                state->pause[i] = (float)nr_fused_double((double)pause, (double)(magnitude - pause), 0.05);
                gamma           = (float)nr_fused_double(0.9, (double)silence - 0.7, 1.0 / 6.0);
            }
        }
        if (gamma != last)
        {
            float other = nr_fused((1.0f - gamma) * mixed, previous, gamma);

            if (other <= noise)
                noise = other;
        }
        work->noise[i] = noise;
        last           = gamma;
    }
}

static int is_counted(const struct nr_state *nr, int bin)
{
    const struct nr_parameters *p = &nr->parameters;

    return !p->sinetone.enable || !p->farfield || bin * (nr->sample_rate / (2 * NR_BINS)) >= p->farfield_bound;
}

static float estimate_gain(struct nr_state *nr, struct nr_webrtc_work *work)
{
    const struct nr_parameters *parameters = &nr->parameters;
    const struct nr_webrtc *    state      = &nr->webrtc;
    const float                 weight     = parameters->prior_weight;
    float                       total      = 0;
    int                         i;

    for (i = 0; i < NR_BINS; i++)
    {
        float magnitude = work->magnitude[i];
        float noise     = work->noise[i];
        float ratio     = magnitude > noise ? magnitude / (noise + TINY) : 0;
        float snr       = magnitude > noise ? ratio - 1.0f : 0;

        if (weight != 0.0f && ratio < 4.0f && (float)abs((int)(snr - work->previous[i])) < 4.0f)
            snr = nr_fused(snr, work->previous[i] - snr, weight);
        work->gain[i] = snr / (snr + state->overdrive[i]);
        if (!is_counted(nr, i))
            continue;
        if (parameters->sinetone.enable && nr->tones[i] >= parameters->sinetone.frames)
            work->gain[i] = 1.0f;
        total += work->gain[i];
    }
    return total;
}

static void limit_gain(struct nr_state *nr, struct nr_webrtc_work *work)
{
    struct nr_webrtc *state = &nr->webrtc;
    float             exponent[NR_BINS];
    int               i;

    if (nr->parameters.farfield)
    {
        nr_limit_min(work->gain, work->gain, NR_BINS, SMALLEST);
        audio_fill(exponent, NR_BINS, nr->parameters.farfield_delta[0]);
        audio_pow(work->gain, exponent, work->gain, NR_BINS);
    }
    for (i = 0; i < NR_BINS; i++)
    {
        if (work->gain[i] < state->floor[i])
            work->gain[i] = state->floor[i];
        else if (work->gain[i] > 1.0f)
            work->gain[i] = 1.0f;
        if (nr->parameters.prior_weight != 0.0f)
            state->previous_gain[i] = work->gain[i];
    }
}

static void select_smoothing(struct nr_state *nr, const struct nr_webrtc_work *work, float energy)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       ratio;
    int         i;

    for (i = 0; i + 4 <= NR_BINS; i += 4)
    {
        float32x4_t value = vmulq_n_f32(vld1q_f32(work->magnitude + i), INPUT_SCALE);

        value = vmulq_f32(vld1q_f32(work->gain + i), value);
        sums  = vfmaq_f32(sums, value, value);
    }
    ratio = audio_sum_lanes(sums);
    for (; i < NR_BINS; i++)
    {
        float value = work->magnitude[i] * work->gain[i] * INPUT_SCALE;

        ratio = nr_fused(ratio, value, value);
    }
    ratio /= energy;
    nr->smoothing = 1;
    if (ratio < 0.4f)
        nr->smoothing = (int)nr_fused(1.0f, (float)round(nr_fused_double(1.0, -(double)ratio, 2.5) * 10.0), 2.0f);
    nr->smoothing_scale = 1.0f / (float)(nr->smoothing + 1);
}

float nr_window_sum(const float *gain, int half)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       sum  = 0;
    int         i    = 0;

    if (half >= 4)
    {
        for (; i + 4 <= half; i += 4)
        {
            float32x4_t value = vld1q_f32(gain + 1 + i);

            sums = vaddq_f32(sums, vaddq_f32(value, value));
        }
        sum = audio_sum_lanes(sums);
    }
    for (; i < half; i++)
        sum += gain[1 + i] + gain[1 + i];
    return sum + gain[0];
}

static void apply_gain(struct nr_state *nr, struct nr_webrtc_work *work)
{
    const struct nr_parameters *parameters = &nr->parameters;
    struct nr_webrtc *          state      = &nr->webrtc;
    const float *               gain       = work->gain;
    const float *               magnitude  = parameters->farfield ? state->magnitude : work->magnitude;
    int                         half       = nr->smoothing >> 1;
    int                         starting   = nr->fade && !nr->settled;
    float                       sum        = 0;
    int                         i;

    for (i = 0; i < NR_BINS; i++)
    {
        float value = gain[i];

        if (half)
        {
            float leaving = gain[i > half ? i - half - 1 : half - i + 1];

            if (!i)
                sum = nr_window_sum(gain, half);
            else if (i + half < NR_BINS)
                sum = (sum + gain[i + half]) - leaving;
            else
                sum = (sum - leaving) + gain[2 * (NR_BINS - 1) - i - half];
            value = sum * nr->smoothing_scale;
        }
        if (starting)
            value *= nr->fade_gain;
        if (parameters->farfield)
            value = nr_fused((1.0f - parameters->farfield_alpha[1]) * state->gain[i], value,
                         parameters->farfield_alpha[1]);
        nr->output[2 * i]        = value * nr->output[2 * i];
        nr->output[2 * i + 1]    = value * nr->output[2 * i + 1];
        state->gain[i]           = value;
        state->previous_noise[i] = work->noise[i];
        if (parameters->prior_weight != 0.0f)
            state->previous_magnitude[i] = magnitude[i];
    }
}

static void forget_quantiles(struct nr_webrtc *state)
{
    float32x4_t keep = vdupq_n_f32(0.99f);
    int         i;

    for (i = 0; i < BLOCK_BINS; i += 4)
    {
        vst1q_f32(state->log_quantile + i,
                  vfmaq_f32(vdupq_n_f32(8.0f * FORGET), vld1q_f32(state->log_quantile + i), keep));
        vst1q_f32(state->density + i,
                  vfmaq_f32(vdupq_n_f32(0.3f * FORGET), vld1q_f32(state->density + i), keep));
    }
    state->log_quantile[i]  = nr_fused(8.0f * FORGET, state->log_quantile[i], 0.99f);
    state->density[i]       = nr_fused(0.3f * FORGET, state->density[i], 0.99f);
    state->quantile_updates = 0;
    state->quantile_count   = QUANTILE_WINDOW;
}

static void recover_gain(struct nr_webrtc *state)
{
    int i;

    for (i = 0; i < BLOCK_BINS; i++)
        state->gain[i] = nr_fused(FORGET, state->gain[i], 0.99f);
}

static int output_present(const float *spectrum)
{
    const float  scale = 1.5258789e-05f;
    const float *last  = spectrum + 2 * BLOCK_BINS;
    float        sum   = nr_energy(spectrum, BLOCK_BINS, scale);
    float        re    = last[0] * scale;
    float        im    = last[1] * scale;

    return !(nr_fused(nr_fused(sum, re, re), im, im) < 1.0f);
}

static void reduce_noise(struct nr_state *nr, float energy)
{
    struct nr_webrtc *    state = &nr->webrtc;
    struct nr_webrtc_work work;
    const float *         magnitude;
    float                 mean = measure(state, &work, nr->input);

    magnitude = smooth_magnitude(nr, &work);
    measure_flatness(state, &work, magnitude);
    estimate_quantiles(state, &work);
    if (state->frames < START_FRAMES)
        state->energy_mean =
            nr_fused(mean, state->energy_mean, (float)state->frames) / (float)(state->frames + 1);
    estimate_snr(nr, &work);
    measure_difference(state, magnitude, mean);
    update_model(state, nr->parameters.model_window);
    update_prior(state, &work);
    estimate_speech(state, &work);
    update_noise(state, &work, nr->parameters.pause_limit);
    if (nr->parameters.sinetone.enable)
        nr_find_tones(nr, work.magnitude, NR_BINS);
    nr->gain_sum = estimate_gain(nr, &work);
    limit_gain(nr, &work);
    if (nr->auto_smooth)
        select_smoothing(nr, &work, energy);
    apply_gain(nr, &work);
    if (state->quiet_frames > QUIET_FRAMES)
        forget_quantiles(state);
}

void nr_webrtc_run(struct nr_state *nr, float *spectrum)
{
    struct nr_webrtc *state = &nr->webrtc;
    int               run   = nr_next_frame(nr);
    float             energy;

    energy = nr_energy(nr->input, NR_BINS, INPUT_SCALE);
    if (energy == 0.0f)
        return;
    if (state->quiet_frames > QUIET_FRAMES)
        recover_gain(state);
    if (state->frames < START_FRAMES)
        state->frames++;
    nr_copy_input(nr);
    if (run)
        reduce_noise(nr, energy);
    else
        nr_complex_scale(nr->output, state->gain, nr->output, BLOCK_BINS);
    if ((nr->gain_sum > 0 && (double)nr->gain_sum < 0.4) || nr_has_started(nr))
        nr->settled = 1;
    nr_scale_bins(nr->output, NR_BINS, 65536.0f);
    memcpy(spectrum, nr->output, sizeof(nr->output));
    if (output_present(spectrum))
        state->quiet_frames = 0;
    else if (state->quiet_frames < 32767)
        state->quiet_frames++;
    else
        state->quiet_frames = QUIET_FRAMES + 1;
}
