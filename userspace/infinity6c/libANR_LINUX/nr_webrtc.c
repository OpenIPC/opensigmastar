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

#define BLOCK_BINS        (NR_BINS - 1)
#define MODEL_WINDOW      50
#define QUANTILE_WINDOW   200
#define QUIET_FRAMES      120
#define TINY              (0.0001f / 65536)
#define VARIANCE_TINY     (0.0001f / 65536 / 65536)
#define FORGET            (1.0f - 0.99f)
#define MAGNITUDE_OFFSET  1.52587890625e-05
#define PRIOR_WEIGHT      0.98f
#define PRIOR_MAX         0.999f
#define PRIOR_MIN         0.01f
#define SPEECH_LOG_RANGE  6.9078002f
#define SPEECH_PAUSE      0.3f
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
#ifndef CHIP_IFORD
    audio_fill(state->gain, NR_BINS, 1.0f);
#endif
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
    state->window_left          = MODEL_WINDOW;
}

#ifdef CHIP_IFORD
static float prior_weight(const struct nr_state *nr)
{
    return nr->parameters.prior_weight;
}

static float speech_pause(const struct nr_state *nr)
{
    return nr->parameters.pause_limit;
}

static int model_window(const struct nr_state *nr)
{
    return nr->parameters.model_window;
}

static const float *feature_magnitude(const struct nr_state *nr, const struct nr_webrtc_work *work)
{
    return nr->parameters.farfield ? nr->webrtc.magnitude : work->magnitude;
}

static void smooth_magnitude(struct nr_state *nr, const struct nr_webrtc_work *work)
{
    float *smooth = nr->webrtc.magnitude;

    if (nr->parameters.farfield)
        nr_smooth(work->magnitude, smooth, smooth, NR_BINS, nr->parameters.farfield_alpha[0]);
}
#else
#define prior_weight(nr)            PRIOR_WEIGHT
#define speech_pause(nr)            SPEECH_PAUSE
#define model_window(nr)            MODEL_WINDOW
#define feature_magnitude(nr, work) ((work)->magnitude)
#define smooth_magnitude(nr, work)
#endif

static void measure(struct nr_state *nr, struct nr_webrtc_work *work, const float *input)
{
    struct nr_webrtc *state = &nr->webrtc;
    const float scale     = 1.0f / NR_BINS;
    const float last      = input[2 * (NR_BINS - 1)];
    float *     magnitude = work->magnitude;
    float       energy;
    float       sum;
    float       logs = 0;
    float       rest;
    double      mean;
    int         i;

    magnitude[0]           = (float)abs((int)input[0]) + (float)MAGNITUDE_OFFSET;
    magnitude[NR_BINS - 1] = (float)abs((int)last) + (float)MAGNITUDE_OFFSET;
    energy                 = (input[0] * input[0] + last * last) / NR_BINS;
    sum                    = magnitude[NR_BINS - 1] + magnitude[0];
    for (i = 1; i < NR_BINS; i += 2)
    {
        const float *bin    = input + 2 * i;
        float        first  = bin[0] * bin[0] + bin[1] * bin[1];
        float        second = bin[2] * bin[2] + bin[3] * bin[3];

        magnitude[i]     = (float)(sqrt((double)first) + MAGNITUDE_OFFSET);
        magnitude[i + 1] = (float)(sqrt((double)second) + MAGNITUDE_OFFSET);
        energy += (first + second) * scale;
        sum += magnitude[i] + magnitude[i + 1];
    }
    state->energy_sum += energy;
    state->magnitude_sum = sum;

    smooth_magnitude(nr, work);
    magnitude = (float *)feature_magnitude(nr, work);
    for (i = 0; i < NR_BINS; i++)
        work->log_magnitude[i] = (float)log((double)magnitude[i]);
    for (i = 1; i < NR_BINS && magnitude[i] > 0.0f; i++)
        logs += work->log_magnitude[i];
    if (i < NR_BINS)
    {
        state->flatness = (float)((double)state->flatness * 0.7);
        return;
    }
    mean            = (double)logs + (double)(float)(NR_BINS - 1) * 11.090354888959125;
    mean            = exp((double)((float)mean / NR_BINS));
    rest            = (sum - magnitude[0]) / NR_BINS;
    rest            = (float)(mean / (double)rest) * 1.5258789e-05f;
    state->flatness = (float)((double)state->flatness + (double)(rest - state->flatness) * 0.3);
}

static void copy_quantiles(struct nr_webrtc *state)
{
    int i;

    for (i = 0; i < NR_BINS; i++)
        state->quantile[i] = (float)exp((double)state->log_quantile[i]);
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
            level = (float)((double)level + down * (double)delta);
        else
            level = level + up * delta;
        state->log_quantile[i] = level;
        if ((float)abs((int)(target - level)) < 0.1f)
            state->density[i] = (5.0f + (float)count * density) * scale;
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

static float32x4_t reciprocal(float32x4_t x)
{
    float32x4_t estimate = vrecpeq_f32(x);

    estimate = vmulq_f32(estimate, vrecpsq_f32(estimate, x));
    return vmulq_f32(estimate, vrecpsq_f32(estimate, x));
}

static void estimate_snr(struct nr_state *nr, struct nr_webrtc_work *work)
{
    struct nr_webrtc *state = &nr->webrtc;
    const float32x4_t tiny = vdupq_n_f32(TINY);
    int               i;

    for (i = 0; i + 4 <= NR_BINS; i += 4)
    {
        float32x4_t magnitude = vld1q_f32(work->magnitude + i);
        float32x4_t noise     = vld1q_f32(work->noise + i);
        float32x4_t post      = vmulq_f32(magnitude, reciprocal(vaddq_f32(noise, tiny)));
        float32x4_t previous;

        post     = audio_mask(vaddq_f32(vdupq_n_f32(-1.0f), post), audio_greater(magnitude, noise));
        previous = vmulq_f32(vld1q_f32(state->previous_gain + i), vld1q_f32(state->previous_magnitude + i));
        previous = vmulq_f32(previous, reciprocal(vaddq_f32(vld1q_f32(state->previous_noise + i), tiny)));
        vst1q_f32(work->post + i, post);
        vst1q_f32(work->previous + i, previous);
        vst1q_f32(work->prior + i, vmlaq_n_f32(post, vsubq_f32(previous, post), prior_weight(nr)));
    }
    for (; i < NR_BINS; i++)
    {
        float post     = 0;
        float previous = state->previous_gain[i] * state->previous_magnitude[i];

        if (work->noise[i] < work->magnitude[i])
            post = work->magnitude[i] / (work->noise[i] + TINY) - 1.0f;
        previous          = previous / (state->previous_noise[i] + TINY);
        work->post[i]     = post;
        work->previous[i] = previous;
        work->prior[i]    = post + (previous - post) * prior_weight(nr);
    }
}

static void measure_difference(struct nr_state *nr, const struct nr_webrtc_work *work)
{
    struct nr_webrtc *state = &nr->webrtc;
    const float *magnitude_in = feature_magnitude(nr, work);
    const float scale          = 1.0f / NR_BINS;
    float       mean_pause     = scale * nr_sum(state->pause, NR_BINS);
    float       mean_magnitude = state->magnitude_sum * scale;
    float32x4_t covariances    = vdupq_n_f32(0);
    float32x4_t pauses         = vdupq_n_f32(0);
    float32x4_t magnitudes     = vdupq_n_f32(0);
    float       covariance;
    float       variance_pause;
    float       variance_magnitude;
    float       difference;
    int         i;

    for (i = 0; i + 4 <= NR_BINS; i += 4)
    {
        float32x4_t pause     = vsubq_f32(vld1q_f32(state->pause + i), vdupq_n_f32(mean_pause));
        float32x4_t magnitude = vsubq_f32(vld1q_f32(magnitude_in + i), vdupq_n_f32(mean_magnitude));

        covariances = vmlaq_f32(covariances, pause, magnitude);
        pauses      = vmlaq_f32(pauses, pause, pause);
        magnitudes  = vmlaq_f32(magnitudes, magnitude, magnitude);
    }
    covariance         = audio_sum_lanes(covariances);
    variance_pause     = audio_sum_lanes(pauses);
    variance_magnitude = audio_sum_lanes(magnitudes);
    for (; i < NR_BINS; i++)
    {
        float pause     = state->pause[i] - mean_pause;
        float magnitude = magnitude_in[i] - mean_magnitude;

        covariance += pause * magnitude;
        variance_pause += pause * pause;
        variance_magnitude += magnitude * magnitude;
    }
    covariance *= scale;
    difference = covariance * covariance / (VARIANCE_TINY + scale * variance_pause);
    if (difference < 0)
        difference = 0;
    difference = (scale * variance_magnitude - difference) / (state->energy_mean + VARIANCE_TINY);
    if (difference < 0)
        difference = 0;
    state->difference += (difference - state->difference) * 0.3f;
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
        squares += position * position * count;
        complete += count * position;
    }
    if (total > 0)
        average /= (float)total;
    fluctuation = squares / window - complete / window * average;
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
    if (fluctuation >= RATIO_FLUCTUATION && peaks.count[0] >= PEAK_COUNT)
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
    state->energy_mean = (state->energy_sum / window + state->energy_mean) * 0.5f;
    state->energy_sum = 0;
}

static void update_model(struct nr_webrtc *state, int window)
{
    if (--state->window_left > 0)
    {
        count_feature(state->histogram_ratio, state->ratio, BIN_RATIO);
        count_feature(state->histogram_flatness, state->flatness, BIN_FLATNESS);
        count_feature(state->histogram_difference, state->difference, BIN_DIFFERENCE);
    }
    else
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
        float doubled = work->prior[i] + work->prior[i];
        float total   = doubled + 1.0f;
        float post    = work->post[i];
        float ratio   = state->log_ratio[i];
        float log_sum = (float)log((double)total);

        ratio += ((doubled - post) / total + ((post - log_sum) - ratio)) * 0.5f;
        state->log_ratio[i] = ratio;
        sum += ratio;
    }
    state->ratio = 1.0f / NR_BINS * sum;

    value     = (state->ratio - state->threshold_ratio) * (state->threshold_ratio > state->ratio ? 8.0f : 4.0f);
    indicator = 0.5f + (float)tanh((double)value) * 0.5f;
    combined  = indicator * state->weight_ratio;
    value     = state->threshold_flatness < indicator ? 8.0f : 4.0f;
    value     = (state->threshold_flatness - state->flatness) * value;
    indicator = 0.5f + (float)tanh((double)value) * 0.5f;
    combined  = indicator * state->weight_flatness + combined;
    value     = state->threshold_difference <= indicator ? 4.0f : 8.0f;
    value     = (float)tanh((double)((state->difference - state->threshold_difference) * value));
    indicator = state->weight_difference * 0.5f;
    combined += indicator + value * indicator;
    state->prior = (float)((double)state->prior + (double)(combined - state->prior) * 0.1);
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
        log_odds = (float)log((double)odds);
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
            float value = 1.0f / (1.0f + (float)exp((double)-ratio) * odds);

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
        float mixed     = previous * speech + magnitude * silence;
        float noise     = previous * last + mixed * (1.0f - last);
        float gamma     = GAMMA_SPEECH;

        if (speech <= limit)
        {
            gamma = GAMMA_PAUSE;
            if (speech < limit)
            {
                float pause = state->pause[i];

                state->pause[i] = (float)((double)pause + (double)(magnitude - pause) * 0.05);
                gamma           = (float)(0.9 + ((double)silence - 0.7) * (1.0 / 6.0));
            }
        }
        if (gamma != last)
        {
            float other = previous * gamma + mixed * (1.0f - gamma);

            if (other <= noise)
                noise = other;
        }
        work->noise[i] = noise;
        last           = gamma;
    }
}

#ifdef CHIP_IFORD
static int is_counted(const struct nr_state *nr, int bin)
{
    const struct nr_parameters *p = &nr->parameters;

    return !p->sinetone.enable || !p->farfield || bin * (nr->sample_rate / (2 * NR_BINS)) >= p->farfield_bound;
}

static float estimate_gain(struct nr_state *nr, struct nr_webrtc_work *work)
{
    const struct nr_parameters *p      = &nr->parameters;
    const struct nr_webrtc *    state  = &nr->webrtc;
    float                       weight = p->prior_weight;
    float                       total  = 0;
    int                         i;

    if (p->sinetone.enable)
        nr_find_tones(nr, work->magnitude, NR_BINS);
    for (i = 0; i < NR_BINS; i++)
    {
        float magnitude = work->magnitude[i];
        float noise     = work->noise[i];
        float previous  = work->previous[i];
        float ratio     = magnitude > noise ? magnitude / (noise + TINY) : 0;
        float snr       = magnitude > noise ? ratio - 1.0f : 0;

        if (weight != 0.0f && ratio < 4.0f && (float)abs((int)(snr - previous)) < 4.0f)
            snr += (previous - snr) * weight;
        work->gain[i] = snr / (snr + state->overdrive[i]);
        if (!is_counted(nr, i))
            continue;
        if (p->sinetone.enable && nr->tones[i] >= p->sinetone.frames)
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
    float ratio = 0;
    int   i;

    for (i = 0; i < NR_BINS; i++)
    {
        float value = work->magnitude[i] * work->gain[i] * (1.0f / 256);

        ratio += value * value;
    }
    ratio /= energy;
    nr->smoothing = 1;
    if (ratio < 0.4f)
        nr->smoothing = (int)((float)round((1.0 - (double)ratio * 2.5) * 10.0) * 2.0f + 1.0f);
    nr->smoothing_scale = 1.0f / (float)(nr->smoothing + 1);
}
#else
static float estimate_gain(struct nr_webrtc *state, struct nr_webrtc_work *work)
{
    float total = 0;
    int   i;

    for (i = 0; i < NR_BINS; i++)
    {
        float magnitude = work->magnitude[i];
        float noise     = work->noise[i];
        float previous  = work->previous[i];
        float snr       = 0;
        float gain;

        if (magnitude > noise)
            snr = magnitude / (noise + TINY);
        if (snr < 4.0f)
        {
            if (magnitude > noise)
                snr -= 1.0f;
            if ((float)abs((int)(snr - previous)) < 4.0f)
                snr += (previous - snr) * PRIOR_WEIGHT;
        }
        else
            snr -= 1.0f;
        gain = snr / (state->overdrive[i] + snr);
        total += gain;
        if (gain < state->floor[i])
            gain = state->floor[i];
        else if (gain > 1.0f)
            gain = 1.0f;
        work->gain[i]           = gain;
        state->previous_gain[i] = gain;
    }
    return total;
}
#endif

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
    struct nr_webrtc *state    = &nr->webrtc;
    const float *     gain     = work->gain;
    int               half     = nr->smoothing / 2;
    int               starting = nr->fade && !nr->settled;
    float             sum      = 0;
    int               i;

    for (i = 0; i < NR_BINS; i++)
    {
        float value = gain[i];

        if (half)
        {
            if (i)
                sum = sum + gain[i + half < NR_BINS ? i + half : 2 * (NR_BINS - 1) - i - half] -
                      gain[i > half ? i - half - 1 : half - i + 1];
            else
                sum = nr_window_sum(gain, half);
            value = sum * nr->smoothing_scale;
        }
        if (starting)
            value *= nr->fade_gain;
#ifdef CHIP_IFORD
        if (nr->parameters.farfield)
            value = (1.0f - nr->parameters.farfield_alpha[1]) * state->gain[i] + value * nr->parameters.farfield_alpha[1];
#endif
        nr->output[2 * i]            = value * nr->output[2 * i];
        nr->output[2 * i + 1]        = value * nr->output[2 * i + 1];
        state->gain[i]               = value;
        state->previous_noise[i]     = work->noise[i];
#ifdef CHIP_IFORD
        if (nr->parameters.prior_weight != 0.0f)
#endif
            state->previous_magnitude[i] = feature_magnitude(nr, work)[i];
    }
}

static void forget_quantiles(struct nr_webrtc *state)
{
    float32x4_t keep = vdupq_n_f32(0.99f);
    int         i;

    for (i = 0; i < BLOCK_BINS; i += 4)
    {
        vst1q_f32(state->log_quantile + i,
                  vmlaq_f32(vdupq_n_f32(8.0f * FORGET), vld1q_f32(state->log_quantile + i), keep));
        vst1q_f32(state->density + i,
                  vmlaq_f32(vdupq_n_f32(0.3f * FORGET), vld1q_f32(state->density + i), keep));
    }
    state->log_quantile[i]  = 8.0f * FORGET + state->log_quantile[i] * 0.99f;
    state->density[i]       = 0.3f * FORGET + state->density[i] * 0.99f;
    state->quantile_updates = 0;
    state->quantile_count   = QUANTILE_WINDOW;
}

static void map_gain(struct nr_state *nr, float energy)
{
    struct nr_webrtc *state  = &nr->webrtc;
    float             gain   = (float)sqrt((double)(nr_energy(nr->output, NR_BINS, 1.0f / 256) / energy));
    float             speech = 1.0f;
    float             noise  = 1.0f;
    int               i;

    if (gain > 0.5f)
    {
        speech = 1.0f + (gain - 0.5f) * 1.3f;
        if (gain * speech > 1.0f)
            speech = 1.0f / gain;
    }
    if (gain < 0.5f)
        noise = 1.0f + (gain - 0.5f) * 0.3f;
    noise += (speech - noise) * state->prior;
    for (i = 0; i < 2 * BLOCK_BINS; i += 4)
        vst1q_f32(nr->output + i, vmulq_n_f32(vld1q_f32(nr->output + i), noise));
    for (i = 0; i < BLOCK_BINS; i += 4)
        vst1q_f32(state->gain + i, vmulq_n_f32(vld1q_f32(state->gain + i), noise));
}

static void recover_gain(struct nr_webrtc *state)
{
    int i;

    for (i = 0; i < BLOCK_BINS; i += 4)
        vst1q_f32(state->gain + i,
                  vmlaq_n_f32(vdupq_n_f32(FORGET), vld1q_f32(state->gain + i), 0.99f));
}

static int output_present(const float *spectrum)
{
    const float  scale = 1.5258789e-05f;
    const float *last  = spectrum + 2 * BLOCK_BINS;
    float        sum   = nr_energy(spectrum, BLOCK_BINS, scale);
    float        re    = last[0] * scale;
    float        im    = last[1] * scale;

    return !(sum + re * re + im * im < 1.0f);
}

void nr_webrtc_run(struct nr_state *nr, float *spectrum)
{
    struct nr_webrtc *    state = &nr->webrtc;
    struct nr_webrtc_work work;
    float                 energy;
    int                   run = nr_next_frame(nr);

    energy = nr_energy(nr->input, NR_BINS, 1.0f / 256);
    if (energy == 0.0f)
        return;
    if (state->quiet_frames > QUIET_FRAMES)
        recover_gain(state);
    nr_copy_input(nr);
    if (run)
    {
        measure(nr, &work, nr->input);
        estimate_quantiles(state, &work);
        estimate_snr(nr, &work);
        measure_difference(nr, &work);
        update_model(state, model_window(nr));
        update_prior(state, &work);
        estimate_speech(state, &work);
        update_noise(state, &work, speech_pause(nr));
#ifdef CHIP_IFORD
        nr->gain_sum = estimate_gain(nr, &work);
        limit_gain(nr, &work);
        if (nr->auto_smooth)
            select_smoothing(nr, &work, energy);
#else
        nr->gain_sum = estimate_gain(state, &work);
#endif
        apply_gain(nr, &work);
        if (state->quiet_frames > QUIET_FRAMES)
            forget_quantiles(state);
#ifdef CHIP_IFORD
        if (nr->webrtc.keep_level == 1)
#endif
            map_gain(nr, energy);
    }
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
