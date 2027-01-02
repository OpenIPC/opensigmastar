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

#include "apc_common.h"

#define SPECTRUM_SCALE   0x1p-16f
#define SPECTRUM_RESTORE 65536.0f
#define LOG_SCALE        11.090354888959125
#define SMALL            1.52587890625e-09f
#define SMALL_SQUARE     2.3283064365386963e-14f

#define STARTUP_FRAMES 200
#define QUANTILE       0.25
#define QUANTILE_STEP  40.0f
#define DENSITY_WIDTH  0.1f
#define FEATURE_RATE   0.3f
#define FEATURE_WINDOW 50
#define INTENSITY_MAX  30

#define PRIOR_UPDATE      0.1
#define PRIOR_MIN         0.01f
#define PRIOR_MAX         0.999f
#define NOISE_UPDATE      0.9f
#define SPEECH_UPDATE     0.99f
#define PAUSE_UPDATE      0.05
#ifdef APC_API_2021
#define PROBABILITY_RANGE 0.3f
#define PAUSE_SURE        0.7
#define QUANTILE_SETTLED  0.15f
#define QUIET_FRAMES      120
#define QUIET_KEEP        0.99f
#define FILTER_SPEECH     0.4
#define INITIAL_GAIN      0.1f
#else
#define PROBABILITY_RANGE 0.2f
#endif
#define DECISION_DIRECTED 0.98f
#define ESTIMATE_JUMP     4.0f
#define GAIN_MAP_START    200
#define LIKELIHOOD_RANGE  6.9078f
#define TANH_WIDTH        4.0f
#define TANH_WIDTH_PAUSE  8.0f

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

    for (i = 0; i < APC_BINS; i++)
        data[i] = value;
}

void apc_ns_init(struct apc_ns *ns)
{
    memset(ns, 0, sizeof(*ns));
    fill(ns->density, 0.3f);
    fill(ns->log_quantile, 8.0f);
    fill(ns->previous_filter, 0.9999f);
    fill(ns->log_likelihood, 0.5f);
    ns->period               = 1;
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
    ns->overdrive            = 1.0f;
    ns->filter_min           = 0.5f;
#ifdef APC_API_2021
    ns->quantile_share = QUANTILE;
#endif
}

int apc_ns_set_intensity(struct apc_ns *ns, unsigned int intensity)
{
    double step = intensity;

    if (intensity > INTENSITY_MAX)
    {
        ALGO_MSG("NR mode must between [0 , %d].", INTENSITY_MAX);
        return -1;
    }
    ns->overdrive  = 1.0f;
    ns->filter_min = 0.5f - (float)(step * 0.025);
    if (intensity >= 20)
    {
        ns->overdrive  = (float)((step - 20) * 0.015) + 1.1f;
        ns->filter_min = 0.125f - (float)((step - 20) * 0.0124);
    }
    else if (intensity >= 10)
    {
        ns->overdrive  = (float)((step - 10) * 0.01) + 1.0f;
        ns->filter_min = 0.25f - (float)((step - 10) * 0.0125);
    }
    ns->gain_map = 1;
    return 0;
}

static float spectrum_energy(const float *re, const float *im, float scale)
{
    float sum = 0;
    int   i;

    for (i = 0; i < APC_BINS; i++)
    {
        float a = re[i] * scale;
        float b = im[i] * scale;

        sum += b * b + a * a;
    }
    return sum;
}

static float output_energy(const float *re, const float *im)
{
    float sum = 0;
    int   i;

    for (i = 0; i < APC_BINS; i++)
    {
        float a = re[i] * 0x1p-8f;
        float b = im[i] * 0x1p-8f;

        sum = sum + a * a + b * b;
    }
    return sum;
}

static void scale_bins(float *data, float factor)
{
    int i;

    for (i = 0; i < APC_BINS; i++)
        data[i] *= factor;
}

static float bin_magnitude(const struct apc_ns_work *work, int i, float *power)
{
    *power = work->re[i] * work->re[i] + work->im[i] * work->im[i];
    return (float)(sqrt((double)*power) + (double)SPECTRUM_SCALE);
}

static void measure_spectrum(struct apc_ns *ns, struct apc_ns_work *work)
{
    const int last      = APC_BINS - 1;
    float *   magnitude = work->magnitude;
    float     logs = 0, rest, ratio;
    int       i;

    magnitude[0]    = fabsf(work->re[0]) + SPECTRUM_SCALE;
    magnitude[last] = fabsf(work->re[last]) + SPECTRUM_SCALE;
    work->total     = magnitude[last] + magnitude[0];
    work->energy    = (work->re[last] * work->re[last] + work->re[0] * work->re[0]) / APC_BINS;
    for (i = 1; i < last; i += 2)
    {
        float power[2];

        magnitude[i]     = bin_magnitude(work, i, &power[0]);
        magnitude[i + 1] = bin_magnitude(work, i + 1, &power[1]);
        work->energy = work->energy + power[0] / APC_BINS + power[1] / APC_BINS;
        work->total  = work->total + magnitude[i] + magnitude[i + 1];
    }

    for (i = 0; i < APC_BINS; i++)
        work->log_magnitude[i] = (float)log((double)magnitude[i]);
    for (i = 1; i < APC_BINS; i++)
        logs += work->log_magnitude[i];

    logs  = (float)((double)logs + last * LOG_SCALE) / APC_BINS;
    rest  = (work->total - magnitude[0]) / APC_BINS;
    ratio = (float)(exp((double)logs) / (double)rest);

    ns->flatness = (float)((double)ns->flatness + (double)(ratio * SPECTRUM_SCALE - ns->flatness) * 0.3);
}

#ifdef APC_API_2021
static float move_quantile(const struct apc_ns *ns, float level, float delta, int raise)
{
    int frames = ns->quantile_count + 1;

    if (raise)
        return delta * ns->quantile_share / (float)frames + level;
    return (float)((double)level - (1.0 - (double)ns->quantile_share) * (double)delta / (double)frames);
}
#else
static float move_quantile(const struct apc_ns *ns, float level, double delta, int raise)
{
    double frames = ns->quantile_count + 1;

    if (raise)
        return (float)((double)level + delta * QUANTILE / frames);
    return (float)((double)level - delta * (1.0 - QUANTILE) / frames);
}
#endif

static void estimate_noise(struct apc_ns *ns, struct apc_ns_work *work)
{
    const float count   = ns->quantile_count;
    const float frames  = ns->quantile_count + 1;
    int         refresh = 0;
    int         i;

    if (ns->quantile_updates < STARTUP_FRAMES)
        ns->quantile_updates++;
#ifdef APC_API_2021
    else
        ns->quantile_share = QUANTILE_SETTLED;
#endif
    for (i = 0; i < APC_BINS; i++)
    {
        float delta = ns->density[i] > 1.0f ? QUANTILE_STEP / ns->density[i] : QUANTILE_STEP;
        float level = ns->log_quantile[i];

        ns->log_quantile[i] = move_quantile(ns, level, delta, work->log_magnitude[i] > level);
        if (fabsf(work->log_magnitude[i] - ns->log_quantile[i]) < DENSITY_WIDTH)
            ns->density[i] = (count * ns->density[i] + 1.0f / (2.0f * DENSITY_WIDTH)) / frames;
    }
    if (ns->quantile_count >= STARTUP_FRAMES)
    {
        ns->quantile_count = 0;
        refresh            = 1;
    }
    ns->quantile_count++;
    if (refresh || ns->quantile_updates < STARTUP_FRAMES)
        for (i = 0; i < APC_BINS; i++)
            ns->quantile[i] = (float)exp((double)ns->log_quantile[i]);
    memcpy(work->noise, ns->quantile, sizeof(work->noise));
}

static void estimate_snr(struct apc_ns *ns, struct apc_ns_work *work)
{
    int i;

    for (i = 0; i < APC_BINS; i++)
    {
        float previous = ns->previous_magnitude[i] * ns->previous_filter[i] / (ns->previous_noise[i] + SMALL);
        float post     = 0;

        if (work->magnitude[i] > work->noise[i])
            post = work->magnitude[i] / (work->noise[i] + SMALL) - 1.0f;
        work->snr_post[i]          = post;
        work->previous_estimate[i] = previous;
        work->snr_prior[i]         = post + (previous - post) * DECISION_DIRECTED;
    }
}

static void measure_difference(struct apc_ns *ns, struct apc_ns_work *work)
{
    float average = work->total / APC_BINS;
    float pause = 0, variance = 0, pause_variance = 0, covariance = 0;
    float value;
    int   i;

    for (i = 0; i < APC_BINS; i++)
        pause += ns->pause_magnitude[i];
    pause /= APC_BINS;
    for (i = 0; i < APC_BINS; i++)
    {
        float a = work->magnitude[i] - average;
        float b = ns->pause_magnitude[i] - pause;

        variance += a * a;
        covariance += a * b;
        pause_variance += b * b;
    }
    variance /= APC_BINS;
    covariance /= APC_BINS;
    pause_variance /= APC_BINS;

    value = covariance * covariance / (pause_variance + SMALL_SQUARE);
    if (value < 0)
        value = 0;
    value = (variance - value) / (ns->energy_average + SMALL_SQUARE);
    if (value < 0)
        value = 0;
    ns->difference += (value - ns->difference) * FEATURE_RATE;
}

static void count_feature(int *histogram, float value, float bin)
{
    int index;

    if (!(value < bin * NS_HISTOGRAM) || value < 0)
        return;
    index = (int)(value / bin);
    if (index < NS_HISTOGRAM)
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

    for (i = 0; i < NS_HISTOGRAM; i++)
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

static float likelihood_fluctuation(struct apc_ns *ns)
{
    float low = 0, all = 0, squares = 0, fluctuation;
    int   count = 0;
    int   i;

    for (i = 0; i < NS_HISTOGRAM; i++)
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

static void learn_thresholds(struct apc_ns *ns)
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
    return ((float)tanh((double)(distance * (pause ? TANH_WIDTH_PAUSE : TANH_WIDTH))) + 1.0f) * 0.5f;
}

static void estimate_speech(struct apc_ns *ns, struct apc_ns_work *work)
{
    float sum = 0;
    float likelihood, flatness, difference, prior, odds, center;
    int   i;

    for (i = 0; i < APC_BINS; i++)
    {
        float twice = work->snr_prior[i] + work->snr_prior[i];
        float whole = twice + 1.0f;
        float post  = work->snr_post[i];
        float value = post + (twice - post) / (whole + SMALL) - (float)log((double)whole);

        ns->log_likelihood[i] += (value - ns->log_likelihood[i]) * 0.5f;
        sum += ns->log_likelihood[i];
    }
    ns->likelihood = sum / APC_BINS;

    likelihood = indicator(ns->likelihood - ns->likelihood_threshold, ns->likelihood_threshold > ns->likelihood);
    flatness   = indicator(ns->flatness_threshold - ns->flatness, ns->flatness_threshold < likelihood);
    difference = indicator(ns->difference - ns->difference_threshold, ns->difference_threshold > flatness);
    prior = flatness * ns->flatness_weight + likelihood * ns->likelihood_weight + difference * ns->difference_weight;

    ns->speech_prior = (float)((double)ns->speech_prior + (double)(prior - ns->speech_prior) * PRIOR_UPDATE);
    if (ns->speech_prior >= 1.0f)
        ns->speech_prior = PRIOR_MAX;
    if (ns->speech_prior < PRIOR_MIN)
        ns->speech_prior = PRIOR_MIN;

    odds   = (1.0f - ns->speech_prior) / (ns->speech_prior + 0.0001f);
    center = (float)log((double)odds);
    for (i = 0; i < APC_BINS; i++)
    {
        float value = ns->log_likelihood[i];

        if (value < center - LIKELIHOOD_RANGE)
        {
            work->speech[i] = 0;
            continue;
        }
        work->speech[i] = PRIOR_MAX;
        if (value > center + LIKELIHOOD_RANGE)
            continue;
        value = 1.0f / ((float)exp((double)-value) * odds + 1.0f);
        if (value < 1.0f)
            work->speech[i] = value;
    }
}

static void update_noise(struct apc_ns *ns, struct apc_ns_work *work)
{
    float rate = NOISE_UPDATE;
    int   i;

    for (i = 0; i < APC_BINS; i++)
    {
        float speech   = work->speech[i];
        float previous = ns->previous_noise[i];
        float mixed    = speech * previous + work->magnitude[i] * (1.0f - speech);
        float noise    = (1.0f - rate) * mixed + previous * rate;
        float wanted   = speech > PROBABILITY_RANGE ? SPEECH_UPDATE : NOISE_UPDATE;

        if (speech < PROBABILITY_RANGE)
        {
            ns->pause_magnitude[i] = (float)((double)ns->pause_magnitude[i] +
                                             (double)(work->magnitude[i] - ns->pause_magnitude[i]) * PAUSE_UPDATE);
#ifdef APC_API_2021
            wanted = (float)(((double)(1.0f - speech) - PAUSE_SURE) / 6.0 + 0.9);
#endif
        }
        if (wanted != rate)
        {
            float slower = mixed * (1.0f - wanted) + wanted * previous;

            if (slower <= noise)
                noise = slower;
        }
        work->noise[i] = noise;
        rate           = wanted;
    }
}

static void compute_filter(struct apc_ns *ns, struct apc_ns_work *work)
{
    int i;

    for (i = 0; i < APC_BINS; i++)
    {
        float snr = 0;

        if (work->magnitude[i] > work->noise[i])
            snr = work->magnitude[i] / (work->noise[i] + SMALL) - 1.0f;
        if (snr < ESTIMATE_JUMP - 1.0f && fabsf(snr - work->previous_estimate[i]) < ESTIMATE_JUMP)
            snr += (work->previous_estimate[i] - snr) * DECISION_DIRECTED;
        work->filter[i] = snr / (snr + ns->overdrive);
    }
#ifdef APC_API_2021
    ns->last_filter = 0;
    for (i = 0; i < APC_BINS; i++)
        ns->last_filter += work->filter[i];
#else
    ns->last_filter = work->filter[APC_BINS - 1];
#endif
    for (i = 0; i < APC_BINS; i++)
    {
        work->filter[i]        = clamp(work->filter[i], ns->filter_min, 1.0f);
        ns->previous_filter[i] = work->filter[i];
    }
}

static void smooth_filter(struct apc_ns *ns, const float *filter)
{
    const int   half  = ns->smoothing >> 1;
    const int   last  = APC_BINS - 1;
    const float scale = 1.0f / (float)(ns->smoothing + 1);
    float       sum   = 0;
    int         i;

#ifdef APC_API_2021
    if (ns->initial_filter && !ns->settled)
    {
        fill(ns->gain, INITIAL_GAIN);
        return;
    }
#endif
    if (!half)
    {
        memcpy(ns->gain, filter, sizeof(ns->gain));
        return;
    }
    for (i = 1; i <= half; i++)
        sum += filter[i] + filter[i];
    sum += filter[0];
    ns->gain[0] = sum * scale;
    for (i = 1; i < APC_BINS; i++)
    {
        int next    = i + half;
        int removed = i - half - 1;

        sum += filter[next > last ? 2 * last - next : next] - filter[removed < 0 ? -removed : removed];
        ns->gain[i] = sum * scale;
    }
}

static float overall_gain(const struct apc_ns *ns, const struct apc_ns_work *work, float energy)
{
    float gain, speech = 1.0f, pause = 1.0f;

    if (!ns->gain_map || ns->block <= GAIN_MAP_START)
        return 1.0f;
    gain = (float)sqrt((double)(output_energy(work->re, work->im) / energy));
    if (gain > 0.5f)
    {
        speech = 1.0f + (gain - 0.5f) * 1.3f;
        if (gain * speech > 1.0f)
            speech = 1.0f / gain;
    }
    if (gain < 0.5f)
    {
        if (gain <= ns->filter_min)
            gain = ns->filter_min;
        pause = 1.0f - (0.5f - gain) * 0.3f;
    }
    return pause + (speech - pause) * ns->speech_prior;
}

#ifdef APC_API_2021
static void recover_gain(struct apc_ns *ns)
{
    int i;

    for (i = 0; i < APC_BINS; i++)
        ns->gain[i] = ns->gain[i] * QUIET_KEEP + (1.0f - QUIET_KEEP);
}

static void forget_noise(struct apc_ns *ns)
{
    int i;

    for (i = 0; i < APC_BINS; i++)
    {
        ns->log_quantile[i] = ns->log_quantile[i] * QUIET_KEEP + 8.0f * (1.0f - QUIET_KEEP);
        ns->density[i]      = ns->density[i] * QUIET_KEEP + 0.3f * (1.0f - QUIET_KEEP);
    }
    ns->quantile_updates = 0;
    ns->quantile_count   = STARTUP_FRAMES;
}

static void check_settled(struct apc_ns *ns)
{
    if ((ns->last_filter > 0 && (double)ns->last_filter < FILTER_SPEECH) || ns->runs > ns->start_runs)
        ns->settled = 1;
}

static void count_quiet(struct apc_ns *ns, const float *spectrum)
{
    float sum = 0;
    int   i;

    for (i = 0; i < 2 * APC_BINS; i++)
        sum += spectrum[i] * SPECTRUM_SCALE * (spectrum[i] * SPECTRUM_SCALE);
    if (sum >= 1.0f)
        ns->quiet_frames = 0;
    else if (ns->quiet_frames <= QUIET_FRAMES)
        ns->quiet_frames++;
}
#endif

static void apply_gain(const struct apc_ns *ns, struct apc_ns_work *work)
{
    int i;

    for (i = 0; i < APC_BINS; i++)
    {
        work->re[i] *= ns->gain[i];
        work->im[i] *= ns->gain[i];
    }
}

static void update_filter(struct apc_ns *ns, struct apc_ns_work *work, float energy)
{
    float factor;

    measure_spectrum(ns, work);
    estimate_noise(ns, work);
    if (ns->block < STARTUP_FRAMES)
        ns->energy_average =
            (work->energy + (float)ns->block * ns->energy_average) / (float)(ns->block + 1);
    estimate_snr(ns, work);
    measure_difference(ns, work);
    ns->energy_sum += work->energy;

    ns->window_left--;
    if (ns->window_left > 0)
    {
        count_feature(ns->likelihood_histogram, ns->likelihood, LIKELIHOOD_BIN);
        count_feature(ns->flatness_histogram, ns->flatness, FLATNESS_BIN);
        count_feature(ns->difference_histogram, ns->difference, DIFFERENCE_BIN);
    }
    else
        learn_thresholds(ns);

    estimate_speech(ns, work);
    update_noise(ns, work);
    compute_filter(ns, work);
    smooth_filter(ns, work->filter);
    memcpy(ns->previous_noise, work->noise, sizeof(ns->previous_noise));
    memcpy(ns->previous_magnitude, work->magnitude, sizeof(ns->previous_magnitude));
    apply_gain(ns, work);
#ifdef APC_API_2021
    if (ns->quiet_frames > QUIET_FRAMES)
        forget_noise(ns);
#endif

    factor = overall_gain(ns, work, energy);
    scale_bins(work->re, factor);
    scale_bins(work->im, factor);
    scale_bins(ns->gain, factor);
}

void apc_ns_process(struct apc_ns *ns, struct apc_ns_work *work, float *spectrum)
{
    int   update = !ns->frame;
    float energy;
    int   i;

    if (++ns->frame >= ns->period)
        ns->frame = 0;
#ifdef APC_API_2021
    ns->runs++;
#endif

    for (i = 0; i < APC_BINS; i++)
    {
        work->re[i] = spectrum[2 * i];
        work->im[i] = spectrum[2 * i + 1];
    }
    energy = spectrum_energy(work->re, work->im, 0x1p-24f);
    if (energy == 0)
        return;
#ifdef APC_API_2021
    if (ns->quiet_frames > QUIET_FRAMES)
        recover_gain(ns);
#endif

    ns->block++;
    scale_bins(work->re, SPECTRUM_SCALE);
    scale_bins(work->im, SPECTRUM_SCALE);
    if (update)
        update_filter(ns, work, energy);
    else
        apply_gain(ns, work);

    for (i = 0; i < APC_BINS; i++)
    {
        spectrum[2 * i]     = work->re[i] * SPECTRUM_RESTORE;
        spectrum[2 * i + 1] = work->im[i] * SPECTRUM_RESTORE;
    }
#ifdef APC_API_2021
    check_settled(ns);
    count_quiet(ns, spectrum);
#endif
}
