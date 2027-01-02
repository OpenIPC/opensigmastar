/*
 *  Copyright (c) 2011 The WebRTC project authors. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

/* noise suppression in the frequency domain; quantiles for the noise, three features for the speech */
#pragma GCC optimize("fp-contract=off")

#include <math.h>
#include <string.h>

#include "apc.h"

#define QUANTILE_WINDOW  200
#define FEATURE_WINDOW   50
#define TINY             (0.0001f / 65536)
#define VARIANCE_TINY    (0.0001f / 65536 / 65536)
#define FEATURE_UPDATE   0.3f
#define PRIOR_WEIGHT     0.98f
#define PRIOR_UPDATE     0.1
#define PRIOR_MAX        0.999f
#define PRIOR_MIN        0.01f
#define SPEECH_LOG_RANGE 6.9078f
#define SPEECH_PAUSE     0.2f
#define GAMMA_SPEECH     0.99f
#define GAMMA_PAUSE      0.9f
#define MODE_MAX         30
#define BINS_MIN         10

static const struct nr_limits default_limits = {
    .bin_ratio          = 0.1f,
    .bin_flatness       = 0.05f,
    .bin_difference     = 0.1f,
    .ratio_range        = 1.0f,
    .ratio_factor       = 1.2f,
    .flatness_factor    = 0.9f,
    .flatness_lowest    = 0.6f,
    .spacing_flatness   = 0.1f,
    .spacing_difference = 0.2f,
    .weight_flatness    = 0.5f,
    .weight_difference  = 0.5f,
    .ratio_fluctuation  = 0.05f,
    .ratio_max          = 1.0f,
    .ratio_min          = 0.2f,
    .flatness_max       = 0.95f,
    .flatness_min       = 0.1f,
    .difference_max     = 1.0f,
    .difference_min     = 0.16f,
    .count_flatness     = 15,
    .count_difference   = 15,
};

int nr_set_mode(struct nr_state *nr, int mode)
{
    nr->mode = mode;
    if (mode < 0 || mode > MODE_MAX)
    {
        printf("NR mode must between [0 , %d].\n", MODE_MAX);
        return -1;
    }
    if (mode < 10)
    {
        nr->overdrive = 1.0f;
        nr->floor     = 0.5f - (float)(mode * 0.025);
    }
    else if (mode < 20)
    {
        nr->overdrive = (float)((mode - 10) * 0.01) + 1.0f;
        nr->floor     = 0.25f - (float)((mode - 10) * 0.0125);
    }
    else
    {
        nr->overdrive = (float)((mode - 20) * 0.015) + 1.1f;
        nr->floor     = 0.125f - (float)((mode - 20) * 0.0124);
    }
    nr->gain_map = 1;
    return 0;
}

/* gains are averaged over so many bins and the one in the middle */
void nr_set_smoothing(struct nr_state *nr, int points)
{
    if (points < 0 || points > APC_FRAME)
        points = APC_FRAME;
    nr->smoothing       = points;
    nr->smoothing_scale = 1.0f / (float)(points + 1);
}

/* the bins above the used ones get the gain of the last one */
void nr_set_cost_down(struct nr_state *nr, int level)
{
    int bins = nr->bins;

    if (level > 0)
        bins = level > 24 ? BINS_MIN : 250 - 10 * level;
    nr->used_bins = bins < BINS_MIN ? BINS_MIN : bins;
}

/* the state is zero */
void nr_init(struct nr_state *nr, struct nr_work *work, int sample_rate)
{
    int i;

    nr->work        = work;
    nr->sample_rate = sample_rate;
    nr->points      = APC_WINDOW;
    nr->bins        = APC_BINS;
    nr->used_bins   = APC_BINS;
    nr->interval    = 1;
    for (i = 0; i < APC_BINS; i++)
    {
        nr->density[i]       = 0.3f;
        nr->log_quantile[i]  = 8.0f;
        nr->previous_gain[i] = 0.9999f;
        nr->log_ratio[i]     = 0.5f;
    }
    nr->quantile_count       = QUANTILE_WINDOW;
    nr->smoothing_scale      = 1.0f;
    nr->noise_gain           = 1.0f;
    nr->prior                = 0.5f;
    nr->flatness             = 0.5f;
    nr->ratio                = 0.5f;
    nr->difference           = 0.5f;
    nr->frame                = -1;
    nr->threshold_ratio      = 0.5f;
    nr->threshold_flatness   = 0.5f;
    nr->flatness_sign        = 1.0f;
    nr->threshold_difference = 0.5f;
    nr->weight_ratio         = 1.0f;
    nr->update_model         = 2;
    nr->model_window         = FEATURE_WINDOW;
    nr->window_left          = FEATURE_WINDOW;
    nr->limits               = default_limits;
    nr_set_mode(nr, 0);
    nr->initialized = 1;
}

static void measure(struct nr_state *nr, struct nr_work *work)
{
    const float offset    = 1.0f / 65536;
    float *     magnitude = work->magnitude;
    float       re        = work->re[0];
    float       last      = work->re[APC_FRAME];
    float       energy, sum;
    int         i;

    magnitude[0]         = (float)((double)fabsf(re) + offset);
    magnitude[APC_FRAME] = (float)((double)fabsf(last) + offset);
    if (nr->used_bins == APC_BINS)
    {
        sum    = magnitude[0] + magnitude[APC_FRAME];
        energy = audio_fused(last * last, re, re);
    }
    else
    {
        sum    = magnitude[0];
        energy = re * re;
    }
    energy /= APC_BINS;
    for (i = 1; i < nr->used_bins && i < APC_FRAME; i++)
    {
        float power = audio_fused(work->im[i] * work->im[i], work->re[i], work->re[i]);

        magnitude[i] = (float)(sqrt((double)power) + offset);
        sum += magnitude[i];
        energy += power / APC_BINS;
    }
    nr->energy        = energy;
    nr->magnitude_sum = sum;
}

/* geometric by arithmetic mean */
static void measure_flatness(struct nr_state *nr, struct nr_work *work)
{
    float  sum = 0;
    float  mean, change;
    double logs;
    int    i;

    for (i = 0; i < nr->used_bins; i++)
        work->log_magnitude[i] = logf(work->magnitude[i]);
    for (i = 1; i < nr->used_bins; i++)
    {
        if (!(work->magnitude[i] > 0))
        {
            nr->flatness = (float)audio_fused_double(nr->flatness, -(double)nr->flatness, 0.3);
            return;
        }
        sum += work->log_magnitude[i];
    }
    logs         = audio_fused_double(sum, APC_FRAME, 11.090354888959125);
    logs         = exp((double)((float)logs / APC_BINS));
    mean         = (nr->magnitude_sum - work->magnitude[0]) / APC_BINS;
    change       = audio_fused(-nr->flatness, (float)(logs / (double)mean), 1.0f / 65536);
    nr->flatness = (float)audio_fused_double(nr->flatness, change, 0.3);
}

static void estimate_quantiles(struct nr_state *nr, struct nr_work *work)
{
    int count = nr->quantile_count;
    int finished;
    int i;

    if (nr->quantile_updates < QUANTILE_WINDOW)
        nr->quantile_updates++;
    for (i = 0; i < nr->used_bins; i++)
    {
        float  target  = work->log_magnitude[i];
        float  density = nr->density[i];
        float  level   = nr->log_quantile[i];
        double delta   = density > 1.0f ? (double)(40.0f / density) : 40.0;

        if (target > level)
            level = (float)((double)level + delta * 0.25 / (double)(count + 1));
        else
            level = (float)((double)level - delta * 0.75 / (double)(count + 1));
        nr->log_quantile[i] = level;
        if (fabsf(target - level) < 0.1f)
            nr->density[i] = audio_fused(5.0f, count, density) / (float)(count + 1);
    }
    finished = count >= QUANTILE_WINDOW;
    if (finished)
        count = 0;
    nr->quantile_count = count + 1;
    if (finished || nr->quantile_updates < QUANTILE_WINDOW)
        for (i = 0; i < nr->used_bins; i++)
            nr->quantile[i] = (float)exp((double)nr->log_quantile[i]);
    memcpy(work->noise, nr->quantile, nr->used_bins * sizeof(*work->noise));
}

static void estimate_snr(struct nr_state *nr, struct nr_work *work)
{
    int i;

    for (i = 0; i < nr->used_bins; i++)
    {
        float post = 0;
        float previous;

        if (work->magnitude[i] > work->noise[i])
            post = work->magnitude[i] / (work->noise[i] + TINY) - 1.0f;
        previous          = nr->previous_magnitude[i] * nr->previous_gain[i] / (nr->previous_noise[i] + TINY);
        work->post[i]     = post;
        work->previous[i] = previous;
        work->prior[i]    = audio_fused(post, previous - post, PRIOR_WEIGHT);
    }
}

/* difference from the spectrum of the pauses */
static void measure_difference(struct nr_state *nr, const struct nr_work *work)
{
    float bins               = nr->used_bins;
    float mean_pause         = 0;
    float mean_magnitude     = nr->magnitude_sum / bins;
    float covariance         = 0;
    float variance_pause     = 0;
    float variance_magnitude = 0;
    float value;
    int   i;

    for (i = 0; i < nr->used_bins; i++)
        mean_pause += nr->pause[i];
    mean_pause /= bins;
    for (i = 0; i < nr->used_bins; i++)
    {
        float magnitude = work->magnitude[i] - mean_magnitude;
        float pause     = nr->pause[i] - mean_pause;

        variance_magnitude = audio_fused(variance_magnitude, magnitude, magnitude);
        covariance         = audio_fused(covariance, magnitude, pause);
        variance_pause     = audio_fused(variance_pause, pause, pause);
    }
    covariance /= bins;
    variance_pause /= bins;
    variance_magnitude /= bins;
    nr->energy_sum += nr->energy;

    value = covariance * covariance / (variance_pause + VARIANCE_TINY);
    if (value < 0)
        value = 0;
    value = (variance_magnitude - value) / (nr->energy_mean + VARIANCE_TINY);
    if (value < 0)
        value = 0;
    nr->difference = audio_fused(nr->difference, value - nr->difference, FEATURE_UPDATE);
}

static void count_feature(int *histogram, float value, float width)
{
    if (value < width * NR_HISTOGRAM && value >= 0)
        histogram[(int)(value / width)]++;
}

/* the two highest places of a histogram, taken as one when they are close */
static int find_peak(const int *histogram, float width, float spacing, float weight, float *position)
{
    int   count[2] = {0, 0};
    float place[2] = {0, 0};
    int   i;

    for (i = 0; i < NR_HISTOGRAM; i++)
    {
        float middle = ((float)i + 0.5f) * width;

        if (histogram[i] > count[0])
        {
            count[1] = count[0];
            place[1] = place[0];
            count[0] = histogram[i];
            place[0] = middle;
        }
        else if (histogram[i] > count[1])
        {
            count[1] = histogram[i];
            place[1] = middle;
        }
    }
    if (fabsf(place[1] - place[0]) < spacing && (float)count[1] > (float)count[0] * weight)
    {
        count[0] += count[1];
        place[0] = (place[0] + place[1]) * 0.5f;
    }
    *position = place[0];
    return count[0];
}

static float clamp(float value, float low, float high)
{
    if (value < low)
        return low;
    return value > high ? high : value;
}

static void update_thresholds(struct nr_state *nr)
{
    const struct nr_limits *limits  = &nr->limits;
    float                   window  = nr->model_window;
    float                   average = 0;
    float                   sum     = 0;
    float                   squares = 0;
    int                     total   = 0;
    int                     flatness, difference, count, i;
    float                   fluctuation, position, features;

    for (i = 0; i < NR_HISTOGRAM; i++)
    {
        float middle = ((float)i + 0.5f) * limits->bin_ratio;
        float number = nr->histogram_ratio[i];

        if (middle <= limits->ratio_range)
        {
            total += nr->histogram_ratio[i];
            average += middle * number;
        }
        sum += middle * number;
        squares = audio_fused(squares, middle * middle, number);
    }
    if (total > 0)
        average /= (float)total;
    fluctuation = audio_fused(squares / window, -(sum / window), average);
    if (fluctuation < limits->ratio_fluctuation)
        nr->threshold_ratio = limits->ratio_max;
    else
        nr->threshold_ratio = clamp(average * limits->ratio_factor, limits->ratio_min, limits->ratio_max);

    count = find_peak(nr->histogram_flatness, limits->bin_flatness, limits->spacing_flatness, limits->weight_flatness, &position);
    flatness = count >= limits->count_flatness && position >= limits->flatness_lowest;
    if (flatness)
        nr->threshold_flatness = clamp(position * limits->flatness_factor, limits->flatness_min, limits->flatness_max);

    count = find_peak(nr->histogram_difference, limits->bin_difference, limits->spacing_difference, limits->weight_difference,
                      &position);
    nr->threshold_difference = clamp(position * limits->ratio_factor, limits->difference_min, limits->difference_max);
    difference               = !(fluctuation < limits->ratio_fluctuation) && count >= limits->count_difference;

    features              = 1 + flatness + difference;
    nr->weight_ratio      = 1.0f / features;
    nr->weight_flatness   = flatness / features;
    nr->weight_difference = difference / features;
    memset(nr->histogram_ratio, 0, sizeof(nr->histogram_ratio));
    memset(nr->histogram_flatness, 0, sizeof(nr->histogram_flatness));
    memset(nr->histogram_difference, 0, sizeof(nr->histogram_difference));
    nr->window_left = nr->model_window;
    nr->energy_mean = (nr->energy_sum / window + nr->energy_mean) * 0.5f;
    nr->energy_sum  = 0;
}

static void update_model(struct nr_state *nr)
{
    if (--nr->window_left <= 0)
    {
        update_thresholds(nr);
        return;
    }
    count_feature(nr->histogram_ratio, nr->ratio, nr->limits.bin_ratio);
    count_feature(nr->histogram_flatness, nr->flatness, nr->limits.bin_flatness);
    count_feature(nr->histogram_difference, nr->difference, nr->limits.bin_difference);
}

static float indicate(float distance, int steep)
{
    return (tanhf(distance * (steep ? 8.0f : 4.0f)) + 1.0f) * 0.5f;
}

static void update_prior(struct nr_state *nr, const struct nr_work *work)
{
    float sum = 0;
    float ratio, flatness, difference;
    int   i;

    for (i = 0; i < nr->used_bins; i++)
    {
        float total = audio_fused(1.0f, work->prior[i], 2.0f);
        float value = audio_fused(-work->post[i], work->prior[i], 2.0f) / (total + TINY);

        value            = work->post[i] + value - logf(total);
        nr->log_ratio[i] = audio_fused(nr->log_ratio[i], value - nr->log_ratio[i], 0.5f);
        sum += nr->log_ratio[i];
    }
    nr->ratio = sum / (float)nr->used_bins;

    ratio      = indicate(nr->ratio - nr->threshold_ratio, nr->threshold_ratio > nr->ratio);
    flatness   = indicate(nr->threshold_flatness - nr->flatness, nr->threshold_flatness < ratio);
    difference = indicate(nr->difference - nr->threshold_difference, nr->threshold_difference > flatness);

    nr->speech_now = audio_fused(nr->weight_flatness * flatness, nr->weight_ratio, ratio);
    nr->speech_now = audio_fused(nr->speech_now, nr->weight_difference, difference);
    nr->prior      = (float)audio_fused_double(nr->prior, nr->speech_now - nr->prior, PRIOR_UPDATE);
}

static void estimate_speech(struct nr_state *nr, struct nr_work *work)
{
    float odds, middle, low, high;
    int   i;

    if (nr->prior >= 1.0f)
    {
        nr->prior = PRIOR_MAX;
        odds      = 0.001000888f;
    }
    else if (nr->prior < PRIOR_MIN)
    {
        nr->prior = PRIOR_MIN;
        odds      = 98.019806f;
    }
    else
    {
        odds = (1.0f - nr->prior) / (nr->prior + 0.0001f);
    }
    middle = logf(odds);
    low    = middle - SPEECH_LOG_RANGE;
    high   = middle + SPEECH_LOG_RANGE;
    for (i = 0; i < nr->used_bins; i++)
    {
        float ratio  = nr->log_ratio[i];
        float speech = PRIOR_MAX;

        if (low > ratio)
        {
            speech = 0;
        }
        else if (!(high < ratio))
        {
            float value = 1.0f / audio_fused(1.0f, (float)exp((double)-ratio), odds);

            if (value < 1.0f)
                speech = value;
        }
        work->speech[i] = speech;
    }
}

static void update_noise(struct nr_state *nr, struct nr_work *work)
{
    float last = GAMMA_PAUSE;
    int   i;

    for (i = 0; i < nr->used_bins; i++)
    {
        float magnitude = work->magnitude[i];
        float previous  = nr->previous_noise[i];
        float speech    = work->speech[i];
        float silence   = 1.0f - speech;
        float gamma     = speech > SPEECH_PAUSE ? GAMMA_SPEECH : GAMMA_PAUSE;
        float mixed;

        if (speech < SPEECH_PAUSE)
            nr->pause[i] = (float)audio_fused_double(nr->pause[i], magnitude - nr->pause[i], 0.05);
        if (gamma == last)
        {
            mixed          = audio_fused(speech * previous, magnitude, silence);
            work->noise[i] = audio_fused((1.0f - gamma) * mixed, previous, gamma);
        }
        else
        {
            mixed          = audio_fused(previous, magnitude - previous, silence);
            work->noise[i] = audio_fused(mixed, previous - mixed, gamma);
        }
        last = gamma;
    }
}

static float remove_reverb(const struct nr_state *nr, float gain, float reverb, float magnitude, int bin)
{
    float lowest = 0.05f;

    if (!(reverb > 0))
        return gain;
    reverb = reverb / magnitude * (1.0f / 65536);
    if (!(reverb > 0))
        return gain;
    if (bin < 8)
    {
        reverb += reverb;
    }
    else if (bin <= APC_FRAME / 2)
    {
        lowest = nr->floor;
        if (reverb > 0.125f)
            reverb = 0.125f;
    }
    else
    {
        reverb *= 8.0f;
    }
    gain -= reverb;
    return lowest > gain ? lowest : gain;
}

static void estimate_gain(struct nr_state *nr, struct nr_work *work, const float *reverb)
{
    int i;

    for (i = 0; i < nr->used_bins; i++)
    {
        float magnitude = work->magnitude[i];
        float noise     = work->noise[i];
        float previous  = work->previous[i];
        float snr       = 0;
        float gain;

        if (magnitude > noise)
            snr = magnitude / (noise + TINY) - 1.0f;
        if (snr < 3.0f && fabsf(snr - previous) < 4.0f)
            snr = audio_fused(snr, previous - snr, PRIOR_WEIGHT);
        gain = snr / (snr + nr->overdrive);
        if (gain < nr->floor)
            gain = nr->floor;
        else if (gain > 1.0f)
            gain = 1.0f;
        nr->previous_gain[i] = gain;
        work->gain[i]        = remove_reverb(nr, gain, reverb[i], magnitude, i);
    }
    for (; i < APC_BINS; i++)
        work->gain[i] = work->gain[nr->used_bins - 1];
}

static void apply_gain(struct nr_state *nr, struct nr_work *work)
{
    const float *gain = work->gain;
    int          half = nr->smoothing / 2;
    float        sum  = 0;
    int          i;

    for (i = 1; i <= half; i++)
        sum = audio_fused(sum, gain[i], 2.0f);
    sum += gain[0];
    for (i = 0; i < nr->used_bins; i++)
    {
        float value = gain[i];

        if (half)
        {
            if (i > half)
                sum += gain[i + half < APC_BINS ? i + half : 2 * APC_FRAME - i - half] - gain[i - half - 1];
            else if (i)
                sum += gain[i + half] - gain[half - i + 1];
            value = sum * nr->smoothing_scale;
        }
        work->re[i] *= value;
        work->im[i] *= value;
        nr->gain[i]               = value;
        nr->previous_noise[i]     = work->noise[i];
        nr->previous_magnitude[i] = work->magnitude[i];
    }
}

/* overall gain: louder speech, softer noise */
static float map_gain(const struct nr_state *nr, const struct nr_work *work, float energy)
{
    float left   = 0;
    float speech = 1.0f;
    float noise  = 1.0f;
    float gain;
    int   i;

    if (nr->gain_map != 1 || nr->frame <= 200)
        return 1.0f;
    for (i = 0; i < APC_BINS; i++)
    {
        float re = work->re[i] * (1.0f / 256);
        float im = work->im[i] * (1.0f / 256);

        left = audio_fused(left, re, re);
        left = audio_fused(left, im, im);
    }
    gain = sqrtf(left / energy);
    if (gain > 0.5f)
    {
        speech = audio_fused(1.0f, gain - 0.5f, 1.3f);
        if (gain * speech > 1.0f)
            speech = 1.0f / gain;
    }
    if (gain < 0.5f)
        noise = audio_fused(1.0f, -(0.5f - (gain > nr->floor ? gain : nr->floor)), 0.3f);
    return audio_fused(noise, nr->prior, speech - noise);
}

static float energy_of(const float *spectrum)
{
    float energy = 0;
    int   i;

    for (i = 0; i < APC_WINDOW; i++)
    {
        float value = spectrum[i] * (1.0f / 256) * (1.0f / 65536);

        energy = audio_fused(energy, value, value);
    }
    return energy;
}

static void suppress(struct nr_state *nr, struct nr_work *work, const float *reverb, float energy)
{
    float gain;
    int   i;

    measure(nr, work);
    measure_flatness(nr, work);
    estimate_quantiles(nr, work);
    if (nr->frame < 200)
        nr->energy_mean = audio_fused(nr->energy, nr->energy_mean, nr->frame) / (float)(nr->frame + 1);
    estimate_snr(nr, work);
    measure_difference(nr, work);
    update_model(nr);
    update_prior(nr, work);
    estimate_speech(nr, work);
    update_noise(nr, work);
    estimate_gain(nr, work, reverb);
    apply_gain(nr, work);
    gain = map_gain(nr, work, energy);

    nr->noise_history = nr->noise_history << 1 | (nr->speech_now < 0.1f);
    for (i = 0; i < APC_BINS; i++)
    {
        work->re[i] *= gain;
        work->im[i] *= gain;
        nr->gain[i] *= gain;
    }
}

void nr_run(struct nr_state *nr, float *spectrum, const float *reverb)
{
    struct nr_work *work = nr->work;
    int             due  = ++nr->skipped == 1;
    float           energy;
    int             i;

    if (nr->skipped >= nr->interval)
        nr->skipped = 0;
    energy = energy_of(spectrum);
    if (energy == 0)
        return;
    nr->frame++;

    work->re[0]         = spectrum[0];
    work->im[0]         = 0;
    work->re[APC_FRAME] = spectrum[1];
    work->im[APC_FRAME] = 0;
    for (i = 1; i < APC_FRAME; i++)
    {
        work->re[i] = spectrum[2 * i];
        work->im[i] = spectrum[2 * i + 1];
    }
    for (i = 0; i < APC_BINS; i++)
    {
        work->re[i] *= 1.0f / 65536;
        work->im[i] *= 1.0f / 65536;
    }
    if (due)
        suppress(nr, work, reverb, energy);
    else
        for (i = 0; i < APC_BINS; i++)
        {
            work->re[i] *= nr->gain[i];
            work->im[i] *= nr->gain[i];
        }
    for (i = 0; i < APC_BINS; i++)
    {
        work->re[i] *= 65536.0f;
        work->im[i] *= 65536.0f;
    }

    spectrum[0] = work->re[0];
    spectrum[1] = work->re[APC_FRAME];
    for (i = 1; i < APC_FRAME; i++)
    {
        spectrum[2 * i]     = work->re[i];
        spectrum[2 * i + 1] = work->im[i];
    }
}
