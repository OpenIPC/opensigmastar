/*
 *  Copyright (c) 2012 The WebRTC project authors. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#include <math.h>
#include <string.h>

#include "aed_internal.h"

#define SPECTRUM_SCALE   0x1p-16f
#define SPECTRUM_RESTORE 65536.0f
#define LOG_SCALE        11.090354888959125
#define SMALL            1.52587890625e-09f
#define SMALL_SQUARE     2.3283064365386963e-14f

#define STARTUP_FRAMES       200
#define UPDATE_PERIOD        2
#define QUANTILE             0.25
#define QUANTILE_STEP        40.0f
#define DENSITY_WIDTH        0.1f
#define FEATURE_RATE         0.3f
#define FEATURE_WINDOW       50
#define SMOOTHING_HALF_WIDTH 10

#define PRIOR_UPDATE       0.1
#define PRIOR_MIN          0.01f
#define PRIOR_MAX          0.999f
#define NOISE_UPDATE       0.9f
#define SPEECH_UPDATE      0.99f
#define PROBABILITY_RANGE  0.2f
#define PAUSE_UPDATE       0.05
#define DECISION_DIRECTED  0.98f
#define OVERDRIVE          1.1f
#define FILTER_MIN         0.125f
#define ESTIMATE_JUMP      4.0f
#define GAIN_MAP_START     200
#define LIKELIHOOD_RANGE   6.9078f
#define TANH_WIDTH         4.0f
#define TANH_WIDTH_PAUSE   8.0f

#define LIKELIHOOD_BIN          0.1f
#define FLATNESS_BIN            0.05f
#define DIFFERENCE_BIN          0.1f
#define LIKELIHOOD_AVERAGE_MAX  1.0f
#define LIKELIHOOD_FACTOR       1.2f
#define FLATNESS_FACTOR         0.9f
#define FLATNESS_POSITION_MIN   0.6f
#define FLATNESS_PEAK_SPACING   0.1f
#define DIFFERENCE_PEAK_SPACING 0.2f
#define PEAK_WEIGHT_RATIO       0.5f
#define FLUCTUATION_MIN         0.05f
#define LIKELIHOOD_MAX          1.0f
#define LIKELIHOOD_MIN          0.2f
#define FLATNESS_MAX            0.95f
#define FLATNESS_MIN            0.1f
#define DIFFERENCE_MAX          1.0f
#define DIFFERENCE_MIN          0.16f
#define PEAK_WEIGHT_MIN         15

static void fill(float *data, float value)
{
    int i;

    for (i = 0; i < AED_BINS; i++)
        data[i] = value;
}

void aed_ns_init(struct aed_ns *ns)
{
    memset(ns, 0, sizeof(*ns));
    fill(ns->density, 0.3f);
    fill(ns->log_quantile, 8.0f);
    fill(ns->previous_filter, 0.9999f);
    fill(ns->log_likelihood, 0.5f);
    fill(ns->gain, 1.0f);
    ns->quantile_count       = STARTUP_FRAMES;
    ns->speech_prior         = 0.5f;
    ns->flatness             = 0.5f;
    ns->likelihood           = 0.5f;
    ns->difference           = 0.5f;
    ns->likelihood_threshold = 0.5f;
    ns->flatness_threshold   = 0.5f;
    ns->difference_threshold = 0.5f;
    ns->likelihood_weight    = 1.0f;
    ns->window_left          = FEATURE_WINDOW;
    ns->block                = -1;
}

static float32x4_t reciprocal(float32x4_t v)
{
    float32x4_t r = vrecpeq_f32(v);

    r = vmulq_f32(r, vrecpsq_f32(r, v));
    return vmulq_f32(r, vrecpsq_f32(r, v));
}

static float sum_bins(const float *data)
{
    float32x4_t sums = vdupq_n_f32(0);
    int         i;

    for (i = 0; i + 4 <= AED_BINS; i += 4)
        sums = vaddq_f32(sums, vld1q_f32(data + i));
    return sum_lanes(sums) + data[AED_BINS - 1];
}

static float spectrum_energy(const float *re, const float *im, float scale)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       a, b;
    int         i;

    for (i = 0; i + 4 <= AED_BINS; i += 4)
    {
        float32x4_t x = vmulq_n_f32(vld1q_f32(re + i), scale);
        float32x4_t y = vmulq_n_f32(vld1q_f32(im + i), scale);

        sums = vaddq_f32(sums, vmlaq_f32(vmulq_f32(x, x), y, y));
    }
    a = re[AED_BINS - 1] * scale;
    b = im[AED_BINS - 1] * scale;
    return sum_lanes(sums) + (a * a + b * b);
}

static void scale_bins(float *data, float factor, int count)
{
    int i;

    for (i = 0; i < count / 4 * 4; i += 4)
        vst1q_f32(data + i, vmulq_n_f32(vld1q_f32(data + i), factor));
    for (; i < count; i++)
        data[i] *= factor;
}

static float bin_magnitude(const struct aed_ns *ns, int i, float *power)
{
    *power = ns->re[i] * ns->re[i] + ns->im[i] * ns->im[i];
    return (float)(sqrt((double)*power) + (double)SPECTRUM_SCALE);
}

static float measure_spectrum(struct aed_ns *ns, float *energy)
{
    const int   last  = AED_BINS - 1;
    const float share = 1.0f / AED_BINS;
    float       total, logs = 0, rest, ratio;
    int         i;

    ns->magnitude[0]    = (float)((double)fabsf(ns->re[0]) + (double)SPECTRUM_SCALE);
    ns->magnitude[last] = (float)((double)fabsf(ns->re[last]) + (double)SPECTRUM_SCALE);

    total   = ns->magnitude[last] + ns->magnitude[0];
    *energy = (ns->re[0] * ns->re[0] + ns->re[last] * ns->re[last]) / AED_BINS;
    for (i = 1; i < last; i += 2)
    {
        float power[2];

        ns->magnitude[i]     = bin_magnitude(ns, i, &power[0]);
        ns->magnitude[i + 1] = bin_magnitude(ns, i + 1, &power[1]);
        *energy += (power[0] + power[1]) * share;
        total += ns->magnitude[i] + ns->magnitude[i + 1];
    }

    for (i = 0; i < AED_BINS; i++)
        ns->log_magnitude[i] = (float)log((double)ns->magnitude[i]);
    for (i = 1; i < AED_BINS; i++)
        logs += ns->log_magnitude[i];

    logs  = (float)((double)logs + last * LOG_SCALE) / AED_BINS;
    rest  = (total - ns->magnitude[0]) / AED_BINS;
    ratio = (float)(exp((double)logs) / (double)rest);

    ns->flatness = (float)((double)ns->flatness + (double)(ratio * SPECTRUM_SCALE - ns->flatness) * 0.3);
    return total;
}

static void estimate_noise(struct aed_ns *ns)
{
    const float  count    = ns->quantile_count;
    const float  share    = 1.0f / (ns->quantile_count + 1);
    const double step     = 1.0 / (ns->quantile_count + 1);
    const double decrease = step * (1.0 - QUANTILE);
    const double increase = step * QUANTILE;
    int          refresh  = 0;
    int          i;

    if (ns->quantile_updates < STARTUP_FRAMES)
        ns->quantile_updates++;
    for (i = 0; i < AED_BINS; i++)
    {
        double delta = QUANTILE_STEP;

        if (ns->density[i] > 1.0f)
            delta = (double)(QUANTILE_STEP / ns->density[i]);
        if (ns->log_magnitude[i] > ns->log_quantile[i])
            ns->log_quantile[i] = (float)((double)ns->log_quantile[i] + increase * delta);
        else
            ns->log_quantile[i] = (float)((double)ns->log_quantile[i] - decrease * delta);
        if (fabsf(ns->log_magnitude[i] - ns->log_quantile[i]) < DENSITY_WIDTH)
            ns->density[i] = (count * ns->density[i] + 1.0f / (2.0f * DENSITY_WIDTH)) * share;
    }
    if (ns->quantile_count >= STARTUP_FRAMES)
    {
        ns->quantile_count = 0;
        refresh            = 1;
    }
    ns->quantile_count++;
    if (refresh || ns->quantile_updates < STARTUP_FRAMES)
        for (i = 0; i < AED_BINS; i++)
            ns->quantile[i] = (float)exp((double)ns->log_quantile[i]);
    memcpy(ns->noise, ns->quantile, sizeof(ns->noise));
}

static void estimate_snr(struct aed_ns *ns)
{
    const float32x4_t small = vdupq_n_f32(SMALL);
    const int         last  = AED_BINS - 1;
    float             post  = 0;
    int               i;

    for (i = 0; i + 4 <= AED_BINS; i += 4)
    {
        float32x4_t magnitude = vld1q_f32(ns->magnitude + i);
        float32x4_t noise     = vld1q_f32(ns->noise + i);
        float32x4_t previous  = vmulq_f32(vld1q_f32(ns->previous_filter + i), vld1q_f32(ns->previous_magnitude + i));
        float32x4_t ratio     = vmlaq_f32(vdupq_n_f32(-1.0f), magnitude, reciprocal(vaddq_f32(noise, small)));

        ratio    = vbslq_f32(vcgtq_f32(magnitude, noise), ratio, vdupq_n_f32(0));
        previous = vmulq_f32(previous, reciprocal(vaddq_f32(vld1q_f32(ns->previous_noise + i), small)));
        vst1q_f32(ns->snr_post + i, ratio);
        vst1q_f32(ns->previous_estimate + i, previous);
        vst1q_f32(ns->snr_prior + i, vmlaq_n_f32(ratio, vsubq_f32(previous, ratio), DECISION_DIRECTED));
    }
    if (ns->magnitude[last] > ns->noise[last])
        post = ns->magnitude[last] / (ns->noise[last] + SMALL) - 1.0f;
    ns->snr_post[last] = post;
    ns->previous_estimate[last] =
        ns->previous_magnitude[last] * ns->previous_filter[last] / (ns->previous_noise[last] + SMALL);
    ns->snr_prior[last] = post + (ns->previous_estimate[last] - post) * DECISION_DIRECTED;
}

static void measure_difference(struct aed_ns *ns, float total)
{
    const float share     = 1.0f / AED_BINS;
    const int   last      = AED_BINS - 1;
    float       pause     = sum_bins(ns->pause_magnitude) * share;
    float       average   = total * share;
    float32x4_t variances = vdupq_n_f32(0), pause_variances = variances, covariances = variances;
    float       variance, pause_variance, covariance, a, b, value;
    int         i;

    for (i = 0; i + 4 <= AED_BINS; i += 4)
    {
        float32x4_t x = vsubq_f32(vld1q_f32(ns->magnitude + i), vdupq_n_f32(average));
        float32x4_t y = vsubq_f32(vld1q_f32(ns->pause_magnitude + i), vdupq_n_f32(pause));

        variances       = vmlaq_f32(variances, x, x);
        covariances     = vmlaq_f32(covariances, x, y);
        pause_variances = vmlaq_f32(pause_variances, y, y);
    }
    a              = ns->magnitude[last] - average;
    b              = ns->pause_magnitude[last] - pause;
    variance       = sum_lanes(variances) + a * a;
    pause_variance = sum_lanes(pause_variances) + b * b;
    covariance     = (sum_lanes(covariances) + a * b) * share;

    value = covariance * covariance / (SMALL_SQUARE + pause_variance * share);
    if (value < 0)
        value = 0;
    value = (variance * share - value) / (ns->energy_average + SMALL_SQUARE);
    if (value < 0)
        value = 0;
    ns->difference += (value - ns->difference) * FEATURE_RATE;
}

static void count_feature(int *histogram, float value, float bin)
{
    int index;

    if (!(value < bin * NS_HISTOGRAM_SIZE) || value < 0)
        return;
    index = (int)(value / bin);
    if (index < NS_HISTOGRAM_SIZE)
        histogram[index]++;
}

struct peak
{
    float position;
    int   weight;
};

static struct peak find_peak(const int *histogram, float bin, float spacing)
{
    struct peak first = {0, 0}, second = {0, 0};
    int         i;

    for (i = 0; i < NS_HISTOGRAM_SIZE; i++)
    {
        float middle = ((float)i + 0.5f) * bin;

        if (histogram[i] > first.weight)
        {
            second         = first;
            first.weight   = histogram[i];
            first.position = middle;
        }
        else if (histogram[i] > second.weight)
        {
            second.weight   = histogram[i];
            second.position = middle;
        }
    }
    if (fabsf(second.position - first.position) < spacing &&
        (float)second.weight > (float)first.weight * PEAK_WEIGHT_RATIO)
    {
        first.weight += second.weight;
        first.position = (second.position + first.position) * 0.5f;
    }
    return first;
}

static float clamp(float value, float min, float max)
{
    return value < min ? min : value > max ? max : value;
}

static float likelihood_fluctuation(struct aed_ns *ns)
{
    float low = 0, all = 0, squares = 0, fluctuation;
    int   count = 0;
    int   i;

    for (i = 0; i < NS_HISTOGRAM_SIZE; i++)
    {
        float middle = ((float)i + 0.5f) * LIKELIHOOD_BIN;
        float weight = ns->likelihood_histogram[i];

        squares += middle * middle * weight;
        all += weight * middle;
        if (middle <= LIKELIHOOD_AVERAGE_MAX)
        {
            low += weight * middle;
            count += ns->likelihood_histogram[i];
        }
    }
    if (count > 0)
        low /= (float)count;
    fluctuation = squares / FEATURE_WINDOW - all / FEATURE_WINDOW * low;
    if (fluctuation < FLUCTUATION_MIN)
        ns->likelihood_threshold = LIKELIHOOD_MAX;
    else
        ns->likelihood_threshold = clamp(low * LIKELIHOOD_FACTOR, LIKELIHOOD_MIN, LIKELIHOOD_MAX);
    return fluctuation;
}

static void learn_thresholds(struct aed_ns *ns)
{
    float       fluctuation    = likelihood_fluctuation(ns);
    struct peak flatness       = find_peak(ns->flatness_histogram, FLATNESS_BIN, FLATNESS_PEAK_SPACING);
    struct peak difference     = find_peak(ns->difference_histogram, DIFFERENCE_BIN, DIFFERENCE_PEAK_SPACING);
    int         use_flatness   = flatness.weight >= PEAK_WEIGHT_MIN && flatness.position >= FLATNESS_POSITION_MIN;
    int         use_difference = fluctuation >= FLUCTUATION_MIN && difference.weight >= PEAK_WEIGHT_MIN;

    if (use_flatness)
        ns->flatness_threshold = clamp(flatness.position * FLATNESS_FACTOR, FLATNESS_MIN, FLATNESS_MAX);
    ns->difference_threshold = clamp(difference.position * LIKELIHOOD_FACTOR, DIFFERENCE_MIN, DIFFERENCE_MAX);
    ns->likelihood_weight    = 1.0f / (float)(1 + use_flatness + use_difference);
    ns->flatness_weight      = (float)use_flatness * ns->likelihood_weight;
    ns->difference_weight    = (float)use_difference * ns->likelihood_weight;

    memset(ns->likelihood_histogram, 0, sizeof(ns->likelihood_histogram));
    memset(ns->flatness_histogram, 0, sizeof(ns->flatness_histogram));
    memset(ns->difference_histogram, 0, sizeof(ns->difference_histogram));
    ns->window_left    = FEATURE_WINDOW;
    ns->energy_average = (ns->energy_sum / FEATURE_WINDOW + ns->energy_average) * 0.5f;
    ns->energy_sum     = 0;
}

static float indicator(float distance, int pause)
{
    return 0.5f + (float)tanh((double)(distance * (pause ? TANH_WIDTH_PAUSE : TANH_WIDTH))) * 0.5f;
}

static void estimate_speech(struct aed_ns *ns)
{
    float sum = 0;
    float likelihood, flatness, difference, prior, odds, center;
    int   i;

    for (i = 0; i < AED_BINS; i++)
    {
        float twice = ns->snr_prior[i] + ns->snr_prior[i];
        float whole = twice + 1.0f;
        float value = ns->snr_post[i] - (float)log((double)whole);

        value = value - ns->log_likelihood[i] + (twice - ns->snr_post[i]) / whole;
        ns->log_likelihood[i] += value * 0.5f;
        sum += ns->log_likelihood[i];
    }
    ns->likelihood = sum * (1.0f / AED_BINS);

    likelihood = indicator(ns->likelihood - ns->likelihood_threshold, ns->likelihood_threshold > ns->likelihood);
    flatness   = indicator(ns->flatness_threshold - ns->flatness, ns->flatness_threshold < likelihood);
    difference = ns->difference_weight * 0.5f;
    difference +=
        (float)tanh((double)((ns->difference - ns->difference_threshold) *
                             (ns->difference_threshold > flatness ? TANH_WIDTH_PAUSE : TANH_WIDTH))) *
        difference;
    prior = flatness * ns->flatness_weight + likelihood * ns->likelihood_weight + difference;

    ns->speech_prior = (float)((double)ns->speech_prior + (double)(prior - ns->speech_prior) * PRIOR_UPDATE);
    if (ns->speech_prior >= 1.0f)
        ns->speech_prior = PRIOR_MAX;
    if (ns->speech_prior < PRIOR_MIN)
        ns->speech_prior = PRIOR_MIN;

    odds   = (1.0f - ns->speech_prior) / (ns->speech_prior + 0.0001f);
    center = (float)log((double)odds);
    for (i = 0; i < AED_BINS; i++)
    {
        float value = ns->log_likelihood[i];

        if (value < center - LIKELIHOOD_RANGE)
        {
            ns->speech[i] = 0;
            continue;
        }
        ns->speech[i] = PRIOR_MAX;
        if (value > center + LIKELIHOOD_RANGE)
            continue;
        value = 1.0f / (1.0f + (float)exp((double)-value) * odds);
        if (value < 1.0f)
            ns->speech[i] = value;
    }
}

static void update_noise(struct aed_ns *ns)
{
    float rate = NOISE_UPDATE;
    int   i;

    for (i = 0; i < AED_BINS; i++)
    {
        float speech   = ns->speech[i];
        float pause    = 1.0f - speech;
        float previous = ns->previous_noise[i];
        float mixed    = previous * speech + ns->magnitude[i] * pause;
        float noise    = previous * rate + mixed * (1.0f - rate);
        float wanted   = speech > PROBABILITY_RANGE ? SPEECH_UPDATE : NOISE_UPDATE;

        if (speech < PROBABILITY_RANGE)
            ns->pause_magnitude[i] = (float)((double)ns->pause_magnitude[i] +
                                             (double)(ns->magnitude[i] - ns->pause_magnitude[i]) * PAUSE_UPDATE);
        if (wanted != rate)
        {
            float slower = previous * wanted + mixed * (1.0f - wanted);

            if (slower <= noise)
                noise = slower;
        }
        ns->noise[i] = noise;
        rate         = wanted;
    }
}

static void compute_filter(struct aed_ns *ns)
{
    int i;

    for (i = 0; i < AED_BINS; i++)
    {
        float ratio = ns->magnitude[i] / (ns->noise[i] + SMALL);
        float snr   = ns->magnitude[i] > ns->noise[i] ? ratio - 1.0f : 0;

        if (ratio < ESTIMATE_JUMP && fabsf(snr - ns->previous_estimate[i]) < ESTIMATE_JUMP)
            snr += (ns->previous_estimate[i] - snr) * DECISION_DIRECTED;
        ns->filter[i] = snr / (snr + OVERDRIVE);
    }
    ns->last_filter = ns->filter[AED_BINS - 1];
    for (i = 0; i < AED_BINS; i++)
    {
        ns->filter[i]          = clamp(ns->filter[i], FILTER_MIN, 1.0f);
        ns->previous_filter[i] = ns->filter[i];
    }
}

static void apply_filter(struct aed_ns *ns)
{
    const int    half   = SMOOTHING_HALF_WIDTH;
    const int    last   = AED_BINS - 1;
    const float *filter = ns->filter;
    float32x4_t  sums   = vdupq_n_f32(0);
    float        sum;
    int          i;

    for (i = 1; i + 3 <= half; i += 4)
    {
        float32x4_t v = vld1q_f32(filter + i);

        sums = vaddq_f32(sums, vaddq_f32(v, v));
    }
    sum = sum_lanes(sums);
    for (; i <= half; i++)
        sum += filter[i] + filter[i];
    sum += filter[0];

    for (i = 0; i < AED_BINS; i++)
    {
        if (i)
        {
            int next    = i + half;
            int removed = i - half - 1;

            sum += filter[next > last ? 2 * last - next : next];
            sum -= filter[removed < 0 ? -removed : removed];
        }
        ns->gain[i] = sum * (1.0f / (2 * SMOOTHING_HALF_WIDTH + 1));
        ns->re[i] *= ns->gain[i];
        ns->im[i] *= ns->gain[i];
    }
    memcpy(ns->previous_noise, ns->noise, sizeof(ns->previous_noise));
    memcpy(ns->previous_magnitude, ns->magnitude, sizeof(ns->previous_magnitude));
}

static float overall_gain(const struct aed_ns *ns, float energy)
{
    float gain, speech = 1.0f, pause = 1.0f;

    if (ns->block <= GAIN_MAP_START)
        return 1.0f;
    gain = (float)sqrt((double)(spectrum_energy(ns->re, ns->im, 0x1p-8f) / energy));
    if (gain > 0.5f)
    {
        speech = 1.0f + (gain - 0.5f) * 1.3f;
        if (gain * speech > 1.0f)
            speech = 1.0f / gain;
    }
    if (gain < 0.5f)
    {
        if (gain <= FILTER_MIN)
            gain = FILTER_MIN;
        pause = 1.0f + (gain - 0.5f) * 0.3f;
    }
    return pause + (speech - pause) * ns->speech_prior;
}

static void update_filter(struct aed_ns *ns, float energy)
{
    float total, block_energy, factor;

    total = measure_spectrum(ns, &block_energy);
    estimate_noise(ns);
    if (ns->block < STARTUP_FRAMES)
        ns->energy_average = (block_energy + (float)ns->block * ns->energy_average) / (float)(ns->block + 1);
    estimate_snr(ns);
    measure_difference(ns, total);
    ns->energy_sum += block_energy;

    ns->window_left--;
    if (ns->window_left > 0)
    {
        count_feature(ns->likelihood_histogram, ns->likelihood, LIKELIHOOD_BIN);
        count_feature(ns->flatness_histogram, ns->flatness, FLATNESS_BIN);
        count_feature(ns->difference_histogram, ns->difference, DIFFERENCE_BIN);
    }
    else
        learn_thresholds(ns);

    estimate_speech(ns);
    update_noise(ns);
    compute_filter(ns);
    apply_filter(ns);

    factor = overall_gain(ns, energy);
    scale_bins(ns->re, factor, AED_BINS);
    scale_bins(ns->im, factor, AED_BINS);
    scale_bins(ns->gain, factor, AED_BINS);
}

void aed_ns_process(struct aed_ns *ns, float *spectrum)
{
    float energy;
    int   i;

    if (++ns->frame >= UPDATE_PERIOD)
        ns->frame = 0;

    for (i = 0; i < AED_BINS; i++)
    {
        ns->re[i] = spectrum[2 * i];
        ns->im[i] = spectrum[2 * i + 1];
    }
    energy = spectrum_energy(ns->re, ns->im, 0x1p-24f);
    if (energy == 0)
        return;

    ns->block++;
    scale_bins(ns->re, SPECTRUM_SCALE, AED_BINS);
    scale_bins(ns->im, SPECTRUM_SCALE, AED_BINS);
    if (ns->frame == 1)
        update_filter(ns, energy);
    else
        for (i = 0; i < AED_BINS; i++)
        {
            ns->re[i] *= ns->gain[i];
            ns->im[i] *= ns->gain[i];
        }

    for (i = 0; i < AED_BINS; i++)
    {
        spectrum[2 * i]     = ns->re[i] * SPECTRUM_RESTORE;
        spectrum[2 * i + 1] = ns->im[i] * SPECTRUM_RESTORE;
    }
}
