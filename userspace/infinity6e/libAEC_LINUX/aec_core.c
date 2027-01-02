/*
 *  Copyright (c) 2011 The WebRTC project authors. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

/*
 * The core AEC algorithm, which is presented with time-aligned signals.
 */

#include <arm_neon.h>
#include <math.h>
#include <string.h>

#include "aec_internal.h"
#include "audio_neon.h"

#define NOISE_FLOOR 0.0002f
#define NOISE_SCALE 6.1035156e-05f
#define FIRST_BIN   4
#define BAND_BINS   24

struct suppression_mode
{
    float target;
    float min_overdrive;
};

static const struct suppression_mode suppression_modes[] = {
    {0.0f, 0.0f},   {-0.5f, 0.0f},  {-1.0f, 0.0f},  {0.0f, 1.0f},   {-3.0f, 1.0f},  {0.0f, 2.0f},   {-1.5f, 2.0f},
    {-5.0f, 1.0f},  {0.0f, 3.0f},   {-1.5f, 3.0f},  {-6.9f, 1.0f},  {-6.9f, 2.0f},  {0.0f, 4.0f},   {0.0f, 5.0f},
    {-11.5f, 1.0f}, {-11.5f, 5.0f}, {-15.0f, 8.0f}, {-20.0f, 8.0f}, {-25.0f, 8.0f}, {-30.0f, 8.0f}, {-45.0f, 8.0f},
    {-50.0f, 8.0f}, {-55.0f, 8.0f}, {-60.0f, 8.0f}, {-70.0f, 8.0f}, {-80.0f, 90.0f},
};

static float sum_bins(const float *bins)
{
    float sum = 0;
    int   i;

    for (i = 0; i < AEC_BINS; i++)
        sum += bins[i];
    return sum;
}

static void fill(float *out, float value, int count)
{
    int i;

    for (i = 0; i < count; i++)
        out[i] = value;
}

void aec_core_init(struct aec_object *aec, unsigned int sample_rate)
{
    aec->fft.ready = 0;
    audio_fft_init(&aec->fft);
    aec->sample_rate = sample_rate;
    aec->multiple    = sample_rate / 8000;

    memset(aec->error, 0, sizeof(aec->error));
    memset(aec->echo, 0, sizeof(aec->echo));
    memset(aec->far_power, 0, sizeof(aec->far_power));
    memset(aec->near_power, 0, sizeof(aec->near_power));
    fill(aec->noise_min, 500000.0f, AEC_BINS);
    memset(aec->noise_start, 0, sizeof(aec->noise_start));
    aec->noise_power   = aec->noise_start;
    aec->noise_counter = 0;
    memset(aec->filter, 0, sizeof(aec->filter));

    memset(aec->sde, 0, sizeof(aec->sde));
    memset(aec->sxd, 0, sizeof(aec->sxd));
    fill(aec->sx, 1.0f, AEC_BINS);
    fill(aec->sd, 1.0f, AEC_BINS);
    memset(aec->se, 0, sizeof(aec->se));

    aec->feedback_min       = 1.0f;
    aec->feedback_local_min = 1.0f;
    aec->xd_average_min     = 1.0f;
    aec->new_min            = 0;
    aec->min_counter        = 0;
    fill(aec->overdrive, 2.0f, AEC_BANDS);
    fill(aec->overdrive_smooth, 2.0f, AEC_BANDS);
    fill(aec->target_suppression, -1.5f, AEC_BANDS);
    fill(aec->min_overdrive, 1.0f, AEC_BANDS);
    memset(aec->overlap, 0, sizeof(aec->overlap));
    aec->diverged       = 0;
    memset(&aec->noise, 0, sizeof(aec->noise));
}

int aec_set_suppression(struct aec_object *aec, const unsigned int *intensity)
{
    unsigned int i;

    for (i = 0; i < AEC_BANDS; i++)
    {
        if (intensity[i] >= sizeof(suppression_modes) / sizeof(suppression_modes[0]))
            return -1;
        aec->target_suppression[i] = suppression_modes[intensity[i]].target;
        aec->min_overdrive[i]      = suppression_modes[intensity[i]].min_overdrive;
    }
    return 0;
}

static void estimate_noise(struct aec_object *aec)
{
    const float ramp = 1.0003f;
    const float gain = 0.1f;
    float *     bins = aec->work;
    float *     low  = aec->noise_min;
    int         i;

    memcpy(bins, aec->near_frame[0], AEC_WINDOW * sizeof(float));
    audio_fft_forward(&aec->fft, bins);
    for (i = 0; i < AEC_BINS; i++)
    {
        float re    = bins[2 * i];
        float im    = bins[2 * i + 1];
        float power = im * 0.5f * im * 0.5f + re * 0.5f * re * 0.5f;

        aec->near_power[i] += (power - aec->near_power[i]) * gain;
    }
    if (aec->noise_counter > 50)
        for (i = 0; i < AEC_BINS; i++)
        {
            float power = aec->near_power[i];

            low[i] = (power < low[i] ? power + (low[i] - power) * gain : low[i]) * ramp;
        }
    if (aec->noise_counter >= 500 * aec->multiple)
    {
        aec->noise_power = low;
        return;
    }
    aec->noise_counter++;
    for (i = 0; i < AEC_BINS; i++)
    {
        float *start = &aec->noise_start[i];

        *start = low[i] > *start ? *start + (low[i] - *start) * gain : low[i];
    }
    aec->noise_power = aec->noise_start;
}

void aec_cancel_echo(struct aec_object *aec)
{
    float *near_frame = aec->near_frame[0];
    float  error[AEC_FRAME], echo[AEC_FRAME];

    aec->clipped_now = aec->clipped_hold;
    if (aec->comfort_noise == 1)
        estimate_noise(aec);
    aec_mdf_run(aec, near_frame + AEC_FRAME, aec->far[0] + AEC_FRAME, error, echo);

    memcpy(aec->echo_overlap, aec->echo_overlap + AEC_FRAME, AEC_FRAME * sizeof(float));
    memcpy(aec->error_overlap, aec->error_overlap + AEC_FRAME, AEC_FRAME * sizeof(float));
    memcpy(aec->echo_overlap + AEC_FRAME, echo, AEC_FRAME * sizeof(float));
    memcpy(aec->error_overlap + AEC_FRAME, error, AEC_FRAME * sizeof(float));
    memcpy(aec->error, aec->error_overlap, sizeof(aec->error));
    memcpy(aec->echo, aec->echo_overlap, sizeof(aec->echo));
}

static float32x4_t reverse(float32x4_t v)
{
    v = vrev64q_f32(v);
    return vcombine_f32(vget_high_f32(v), vget_low_f32(v));
}

static void windowed_spectrum(struct aec_object *aec, const float *in, float *spectrum)
{
    int i;

    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4_t rise = vld1q_f32(audio_window + i);
        float32x4_t fall = reverse(vld1q_f32(audio_window + AEC_FRAME - 3 - i));

        vst1q_f32(aec->work + i, vmulq_f32(vld1q_f32(in + i), rise));
        vst1q_f32(aec->work + AEC_FRAME + i, vmulq_f32(vld1q_f32(in + AEC_FRAME + i), fall));
    }
    audio_fft_forward(&aec->fft, aec->work);
    memcpy(spectrum, aec->work, sizeof(aec->work));
}

static float32x4_t smooth(float32x4_t old, float32x4_t value, float gain)
{
    return vaddq_f32(vmulq_n_f32(vmulq_n_f32(vsubq_f32(value, old), gain), 1.0f / AEC_WINDOW), old);
}

static void update_spectra(struct aec_object *aec)
{
    const float *d    = aec->near_spectrum;
    const float *e    = aec->error_spectrum;
    const float *x    = aec->echo_spectrum;
    float        gain = aec->multiple > 1 ? 17.92f : 25.6f;
    float        value;
    int          i;

    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4x2_t dv = vld2q_f32(d + 2 * i);
        float32x4x2_t ev = vld2q_f32(e + 2 * i);
        float32x4x2_t xv = vld2q_f32(x + 2 * i);
        float32x4x2_t cross;
        float32x4_t   power, re, im;

        power = vmlaq_f32(vmulq_f32(dv.val[0], dv.val[0]), dv.val[1], dv.val[1]);
        vst1q_f32(aec->sd + i, smooth(vld1q_f32(aec->sd + i), power, gain));
        power = vmlaq_f32(vmulq_f32(ev.val[0], ev.val[0]), ev.val[1], ev.val[1]);
        vst1q_f32(aec->se + i, smooth(vld1q_f32(aec->se + i), power, gain));
        power = vmlaq_f32(vmulq_f32(xv.val[0], xv.val[0]), xv.val[1], xv.val[1]);
        power = vmaxq_f32(power, vdupq_n_f32(15));
        vst1q_f32(aec->sx + i, smooth(vld1q_f32(aec->sx + i), power, gain));

        cross        = vld2q_f32(aec->sde + 2 * i);
        re           = vmlaq_f32(vmulq_f32(dv.val[0], ev.val[0]), dv.val[1], ev.val[1]);
        im           = vmlaq_f32(vmulq_f32(dv.val[0], ev.val[1]), audio_negate(ev.val[0]), dv.val[1]);
        cross.val[0] = smooth(cross.val[0], re, gain);
        cross.val[1] = smooth(cross.val[1], im, gain);
        vst2q_f32(aec->sde + 2 * i, cross);

        cross        = vld2q_f32(aec->sxd + 2 * i);
        re           = vmlaq_f32(vmulq_f32(dv.val[0], xv.val[0]), dv.val[1], xv.val[1]);
        im           = vmlaq_f32(vmulq_f32(dv.val[0], xv.val[1]), audio_negate(xv.val[0]), dv.val[1]);
        cross.val[0] = smooth(cross.val[0], re, gain);
        cross.val[1] = smooth(cross.val[1], im, gain);
        vst2q_f32(aec->sxd + 2 * i, cross);
    }

    value = d[2 * i] * d[2 * i] + d[2 * i + 1] * d[2 * i + 1];
    aec->sd[i] += (value - aec->sd[i]) * gain * (1.0f / AEC_WINDOW);
    value = e[2 * i] * e[2 * i] + e[2 * i + 1] * e[2 * i + 1];
    aec->se[i] += (value - aec->se[i]) * gain * (1.0f / AEC_WINDOW);
    value = x[2 * i] * x[2 * i] + x[2 * i + 1] * x[2 * i + 1];
    if (value < 15.0f)
        value = 15.0f;
    aec->sx[i] += (value - aec->sx[i]) * gain * (1.0f / AEC_WINDOW);
    value = d[2 * i] * e[2 * i] + d[2 * i + 1] * e[2 * i + 1];
    aec->sde[2 * i] += (value - aec->sde[2 * i]) * gain * (1.0f / AEC_WINDOW);
    value = d[2 * i] * e[2 * i + 1] - e[2 * i] * d[2 * i + 1];
    aec->sde[2 * i + 1] += (value - aec->sde[2 * i + 1]) * gain * (1.0f / AEC_WINDOW);
    value = d[2 * i] * x[2 * i] + d[2 * i + 1] * x[2 * i + 1];
    aec->sxd[2 * i] += (value - aec->sxd[2 * i]) * gain * (1.0f / AEC_WINDOW);
    value = d[2 * i] * x[2 * i + 1] - x[2 * i] * d[2 * i + 1];
    aec->sxd[2 * i + 1] += (value - aec->sxd[2 * i + 1]) * gain * (1.0f / AEC_WINDOW);
}

static void check_divergence(struct aec_object *aec)
{
    float near_sum  = sum_bins(aec->sd);
    float error_sum = sum_bins(aec->se);

    if (!aec->diverged)
        aec->diverged = near_sum < error_sum;
    else if (error_sum * 1.05f < near_sum)
        aec->diverged = 0;
    if (aec->diverged)
        memcpy(aec->error_spectrum, aec->near_spectrum, sizeof(aec->error_spectrum));
}

static void compute_coherence(const struct aec_object *aec, float *cohde, float *cohxd)
{
    int i;

    for (i = 0; i < AEC_BINS; i++)
    {
        const float *de = aec->sde + 2 * i;
        const float *xd = aec->sxd + 2 * i;

        if (aec->sd[i] == 0)
        {
            cohde[i] = 0;
            cohxd[i] = 0;
            continue;
        }
        cohxd[i] = (xd[1] * xd[1] + xd[0] * xd[0]) / (1e-10f + aec->sd[i] * aec->sx[i]);
        cohde[i] = (de[1] * de[1] + de[0] * de[0]) / (1e-10f + aec->sd[i] * aec->se[i]);
    }
}

static float average_band(const float *coherence, int first, int size)
{
    float sum = 0;
    int   i;

    for (i = 0; i < size; i++)
        sum += coherence[2 * (first + i) - 1];
    return sum / size;
}

static void sort(float *values, int count)
{
    int i, k;

    for (i = 1; i < count; i++)
    {
        float value = values[i];

        for (k = i; k > 0 && values[k - 1] > value; k--)
            values[k] = values[k - 1];
        values[k] = value;
    }
}

static void track_minimum(struct aec_object *aec, float feedback)
{
    float sum;
    int   i;

    if (feedback < 0.6f && feedback < aec->feedback_local_min)
    {
        aec->feedback_min       = feedback;
        aec->feedback_local_min = feedback;
        aec->new_min            = 1;
        aec->min_counter        = 0;
    }
    sum                     = aec->feedback_local_min + 0.0008f / aec->multiple;
    aec->feedback_local_min = sum > 1.0f ? 1.0f : sum;
    sum                     = aec->xd_average_min + 0.0004f / aec->multiple;
    aec->xd_average_min     = sum > 1.0f ? 1.0f : sum;
    if (aec->new_min == 1)
        aec->min_counter++;
    if (aec->min_counter != 2)
        return;
    aec->new_min     = 0;
    aec->min_counter = 0;
    for (i = 0; i < AEC_BANDS; i++)
    {
        double overdrive = (double)aec->target_suppression[i]
                           / (log((double)(aec->feedback_min + 1e-10f)) + (double)1e-10f);

        aec->overdrive[i] = overdrive > (double)aec->min_overdrive[i] ? (float)overdrive : aec->min_overdrive[i];
    }
}

static void smooth_overdrive(struct aec_object *aec)
{
    int i;

    for (i = 0; i < AEC_BANDS; i++)
    {
        float goal   = aec->overdrive[i];
        float change = 0.01f;

        if (aec->clipped_now == 1)
            goal *= 4.0f;
        if (goal >= aec->overdrive_smooth[i])
            change = 0.1f;
        aec->overdrive_smooth[i] += (goal - aec->overdrive_smooth[i]) * change;
    }
}

static float choose_suppression(struct aec_object *aec, const float *cohde, const float *cohxd)
{
    int   size  = BAND_BINS / aec->multiple;
    int   first = FIRST_BIN / aec->multiple;
    float xd    = 1.0f - average_band(cohxd, first, size);
    float de    = average_band(cohde, first, size);
    float feedback, low;
    int   i;

    if (xd < 0.75f && xd < aec->xd_average_min)
        aec->xd_average_min = xd;
    if (aec->xd_average_min == 1.0f)
        memcpy(aec->overdrive, aec->min_overdrive, sizeof(aec->overdrive));

    if (de > 0.98f && xd > 0.9f)
    {
        memcpy(aec->suppression, cohde, sizeof(aec->suppression));
        feedback = low = de;
    }
    else if (aec->xd_average_min == 1.0f)
    {
        for (i = 0; i < AEC_BINS; i++)
            aec->suppression[i] = 1.0f - cohxd[i];
        feedback = low = xd;
    }
    else
    {
        float band[BAND_BINS];

        for (i = 0; i < AEC_BINS; i++)
        {
            float value = 1.0f - cohxd[i];

            aec->suppression[i] = cohde[i] < value ? cohde[i] : value;
        }
        for (i = 0; i < size; i++)
            band[i] = aec->suppression[2 * (first + i) - 1];
        sort(band, size);
        feedback = band[(96 * (size - 1)) >> 7];
        low      = band[(size - 1) >> 1];
    }
    track_minimum(aec, low);
    return feedback;
}

static void apply_suppression(struct aec_object *aec, float feedback)
{
    float *     h = aec->suppression;
    float *     e = aec->error_spectrum;
    float       base[AEC_FRAME], exponent[AEC_BINS];
    float32x4_t limit = vdupq_n_f32(feedback);
    int         band  = 0;
    int         i;

    for (i = 0; i < AEC_BINS; i++)
    {
        exponent[i] = aec->overdrive_smooth[band];
        if (band < AEC_BANDS - 1 && i == (int)aec->band_frequency[band])
            band++;
    }
    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4_t value  = vld1q_f32(h + i);
        float32x4_t weight = vld1q_f32(aec_suppression_weight + i);
        float32x4_t mixed;

        mixed = vmlaq_f32(vmulq_f32(limit, weight), vsubq_f32(vdupq_n_f32(1), weight), value);
        vst1q_f32(base + i, vbslq_f32(audio_greater(value, limit), mixed, value));
        vst1q_f32(exponent + i, vmulq_f32(vld1q_f32(aec_overdrive_curve + i), vld1q_f32(exponent + i)));
    }
    audio_pow(base, exponent, h, AEC_FRAME);
    if (h[i] > feedback)
        h[i] = h[i] * 0.6f + feedback * 0.4f;
    h[i] = (float)pow((double)h[i], (double)(exponent[i] + exponent[i]));

    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4_t   gain = vld1q_f32(h + i);
        float32x4x2_t bins = vld2q_f32(e + 2 * i);

        bins.val[0] = vmulq_f32(gain, bins.val[0]);
        bins.val[1] = vmulq_f32(audio_negate(gain), bins.val[1]);
        vst2q_f32(e + 2 * i, bins);
    }
    e[2 * i] *= h[i];
    e[2 * i + 1] = -(e[2 * i + 1] * h[i]);
}

static void add_noise(struct aec_object *aec)
{
    struct audio_noise *noise = &aec->noise;
    int                 i;

    for (i = 0; i < AEC_BINS; i++)
    {
        float *bin   = aec->error_spectrum + 2 * i;
        float  gain  = 0.9999f - aec->suppression[i] * aec->suppression[i];
        float  power = aec->noise_power[i] > NOISE_FLOOR ? aec->noise_power[i] : NOISE_FLOOR;
        float  level = gain > 0 ? sqrtf(power * gain) : 0;

        bin[0] += audio_noise_cos[noise->index] * level * NOISE_SCALE;
        bin[1] -= audio_noise_sin[noise->index] * level * NOISE_SCALE;
        if (noise->index++ == AUDIO_NOISE_SAMPLES - 1)
        {
            noise->index    = audio_noise_cos[noise->position] & 0xff;
            noise->position = (noise->position + 1) % AUDIO_NOISE_SAMPLES;
        }
    }
}

void aec_suppress_residual(struct aec_object *aec, float *out)
{
    float cohde[AEC_BINS], cohxd[AEC_BINS];
    float feedback;
    int   i;

    windowed_spectrum(aec, aec->near_frame[0], aec->near_spectrum);
    windowed_spectrum(aec, aec->error, aec->error_spectrum);
    windowed_spectrum(aec, aec->echo, aec->echo_spectrum);
    update_spectra(aec);
    check_divergence(aec);
    compute_coherence(aec, cohde, cohxd);
    feedback = choose_suppression(aec, cohde, cohxd);
    smooth_overdrive(aec);
    apply_suppression(aec, feedback);
    if (aec->comfort_noise == 1)
        add_noise(aec);

    for (i = 0; i < AEC_WINDOW; i += 8)
    {
        float32x4x2_t bins = vld2q_f32(aec->error_spectrum + i);

        bins.val[1] = audio_negate(bins.val[1]);
        vst2q_f32(aec->work + i, bins);
    }
    aec->work[i]     = aec->error_spectrum[i];
    aec->work[i + 1] = -aec->error_spectrum[i + 1];
    audio_fft_inverse(&aec->fft, aec->work);
    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4_t rise = vld1q_f32(audio_window + i);
        float32x4_t fall = reverse(vld1q_f32(audio_window + AEC_FRAME - 3 - i));

        vst1q_f32(out + i, vmlaq_f32(vld1q_f32(aec->overlap + i), vld1q_f32(aec->work + i), rise));
        vst1q_f32(aec->overlap + i, vmulq_f32(vld1q_f32(aec->work + AEC_FRAME + i), fall));
    }
    memcpy(aec->error, aec->error + AEC_FRAME, AEC_FRAME * sizeof(float));
}
