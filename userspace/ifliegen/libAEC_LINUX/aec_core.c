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

#define NOISE_SHIFT 14

#define ECHO_LEVEL_MIN -60.0f
#define FAR_HOLD_MAX   64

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
    float32x4_t sum = vdupq_n_f32(0);
    int         i;

    for (i = 0; i < AEC_FRAME; i += 4)
        sum = vaddq_f32(sum, vld1q_f32(bins + i));
    return audio_sum_lanes(sum) + bins[i];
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
#ifndef CHIP_IFORD
    aec->far_blend     = 1;
    aec->far_hold      = FAR_HOLD_MAX;
#endif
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

void aec_set_suppression(struct aec_object *aec, const unsigned int *intensity)
{
    int i;

    for (i = 0; i < AEC_BANDS; i++)
    {
        aec->target_suppression[i] = suppression_modes[intensity[i]].target;
        aec->min_overdrive[i]      = suppression_modes[intensity[i]].min_overdrive;
    }
}

void aec_estimate_noise(struct aec_object *aec)
{
    const float ramp = 1.0003f;
    const float gain = 0.1f;
#ifdef CHIP_IFORD
    const float rate = 0.1f;
#else
    const float rate = 0.001f;
#endif
    float *     bins = aec->work;
    float       power, step;
    int         i;

    memcpy(bins, aec->near_frame[0], AEC_WINDOW * sizeof(float));
    audio_fft_forward(&aec->fft, bins);
    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4x2_t v   = vld2q_f32(bins + 2 * i);
        float32x4_t   old = vld1q_f32(aec->near_power + i);
        float32x4_t   now = vfmaq_f32(vmulq_f32(v.val[1], v.val[1]), v.val[0], v.val[0]);

        now = vfmaq_f32(audio_negate(old), now, vdupq_n_f32(0.25f));
        vst1q_f32(aec->near_power + i, vfmaq_f32(old, now, vdupq_n_f32(gain)));
    }
    power = (bins[2 * i + 1] * bins[2 * i + 1] + bins[2 * i] * bins[2 * i]) * 0.25f;
    aec->near_power[i] += (power - aec->near_power[i]) * gain;

    if (aec->noise_counter > 50)
    {
        for (i = 0; i < AEC_FRAME; i += 4)
        {
            float32x4_t now  = vld1q_f32(aec->near_power + i);
            float32x4_t low  = vld1q_f32(aec->noise_min + i);
            float32x4_t rise = vmulq_n_f32(low, ramp);
            float32x4_t fall = vmulq_n_f32(vfmaq_f32(now, vsubq_f32(low, now), vdupq_n_f32(gain)), ramp);

            vst1q_f32(aec->noise_min + i, vbslq_f32(audio_greater(low, now), fall, rise));
        }
        if (aec->near_power[i] < aec->noise_min[i])
            aec->noise_min[i] =
                (aec->near_power[i] + (aec->noise_min[i] - aec->near_power[i]) * gain) * ramp;
        else
            aec->noise_min[i] *= ramp;
    }

    if (aec->noise_counter >= 500 * aec->multiple)
    {
        aec->noise_power = aec->noise_min;
        return;
    }
    aec->noise_counter++;
    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4_t start = vld1q_f32(aec->noise_start + i);
        float32x4_t low   = vld1q_f32(aec->noise_min + i);
        float32x4_t next  = vfmaq_f32(start, vsubq_f32(low, start), vdupq_n_f32(rate));

        vst1q_f32(aec->noise_start + i, vbslq_f32(audio_greater_equal(start, low), low, next));
    }
    step = aec->noise_min[i] - aec->noise_start[i];
    if (step > 0)
        aec->noise_start[i] += step * rate;
    else
        aec->noise_start[i] = aec->noise_min[i];
    aec->noise_power = aec->noise_start;
}

static void mix_channels(float *left, const float *right)
{
    int i;

    for (i = 0; i < AEC_FRAME; i += 4)
        vst1q_f32(left + i, vmulq_n_f32(vaddq_f32(vld1q_f32(left + i), vld1q_f32(right + i)), 0.5f));
}

#ifndef CHIP_IFORD
static float echo_level(const float *echo)
{
    float32x4_t sum = vdupq_n_f32(0);
    int         i;

    for (i = 0; i < AEC_FRAME; i += 4)
        sum = vfmaq_f32(sum, vld1q_f32(echo + i), vld1q_f32(echo + i));
    return (float)(log10(sqrt((double)((audio_sum_lanes(sum) + 1e-10f) * (1.0f / AEC_FRAME))) * (1.0 / 32767.0)) * 20.0);
}

static void replace_silent_echo(struct aec_object *aec, const float *far_end, float *echo)
{
    float weight, rest;
    int   i;

    if (echo_level(echo) < ECHO_LEVEL_MIN)
    {
        if (aec->far_hold < FAR_HOLD_MAX)
            aec->far_hold += 2;
        if (aec->far_hold == FAR_HOLD_MAX)
            aec->far_blend = 1;
    }
    else
        aec->far_blend = 1;
    if (aec->far_hold <= 0)
        aec->far_blend = 0;
    if (!aec->far_blend)
        return;
    weight = (float)aec->far_hold-- / FAR_HOLD_MAX;
    rest   = 1.0f - weight;
    for (i = 0; i < AEC_FRAME; i += 4)
        vst1q_f32(echo + i, vfmaq_f32(vmulq_n_f32(vld1q_f32(far_end + i), weight), vdupq_n_f32(rest),
                                      vld1q_f32(echo + i)));
}
#endif

void aec_cancel_echo(struct aec_object *aec, float *echo)
{
    float *near_frame = aec->near_frame[0];
    float  error[AEC_FRAME];

    aec->clipped_now = aec->clipped_hold;
    if (aec->near_channels == 2)
        mix_channels(near_frame + AEC_FRAME, aec->near_frame[1] + AEC_FRAME);
    if (aec->far_channels == 2)
        mix_channels(aec->far[0] + AEC_FRAME, aec->far[1] + AEC_FRAME);
    if (aec->comfort_noise == 1)
        aec_estimate_noise(aec);
    aec_mdf_run(aec, near_frame + AEC_FRAME, aec->far[0] + AEC_FRAME, error, echo);
#ifndef CHIP_IFORD
    replace_silent_echo(aec, aec->far[0] + AEC_FRAME, echo);
#endif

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

static float32x4_t reciprocal_window(float32x4_t *last_step)
{
    float32x4_t size  = vdupq_n_f32(AEC_WINDOW);
    float32x4_t value = vrecpeq_f32(size);
    int         i;

    for (i = 0; i < 4; i++)
        value = vmulq_f32(value, vrecpsq_f32(size, value));
    *last_step = vrecpsq_f32(size, value);
    return value;
}

static float32x4_t smooth(float32x4_t old, float32x4_t value, float gain, float32x4_t step, float32x4_t scale)
{
    float32x4_t change = vmulq_f32(vmulq_n_f32(vsubq_f32(value, old), gain), step);

    return vfmaq_f32(old, change, scale);
}

void aec_update_spectra(struct aec_object *aec)
{
    const float *d    = aec->near_spectrum;
    const float *e    = aec->error_spectrum;
    const float *x    = aec->echo_spectrum;
    float        gain = (float)(((double)aec->recursive_ratio - 0.03) * 256.0);
    float32x4_t  step, scale;
    float        value;
    int          i;

    scale = reciprocal_window(&step);
    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4x2_t dv = vld2q_f32(d + 2 * i);
        float32x4x2_t ev = vld2q_f32(e + 2 * i);
        float32x4x2_t xv = vld2q_f32(x + 2 * i);
        float32x4x2_t cross;
        float32x4_t   power, re, im;

        power = vmlaq_f32(vmulq_f32(dv.val[0], dv.val[0]), dv.val[1], dv.val[1]);
        vst1q_f32(aec->sd + i, smooth(vld1q_f32(aec->sd + i), power, gain, step, scale));
        power = vmlaq_f32(vmulq_f32(ev.val[0], ev.val[0]), ev.val[1], ev.val[1]);
        vst1q_f32(aec->se + i, smooth(vld1q_f32(aec->se + i), power, gain, step, scale));
        power = vmlaq_f32(vmulq_f32(xv.val[0], xv.val[0]), xv.val[1], xv.val[1]);
        power = vmaxq_f32(power, vdupq_n_f32(15));
        vst1q_f32(aec->sx + i, smooth(vld1q_f32(aec->sx + i), power, gain, step, scale));

        cross        = vld2q_f32(aec->sde + 2 * i);
        re           = vmlaq_f32(vmulq_f32(dv.val[0], ev.val[0]), dv.val[1], ev.val[1]);
        im           = vmlaq_f32(vmulq_f32(dv.val[0], ev.val[1]), audio_negate(ev.val[0]), dv.val[1]);
        cross.val[0] = smooth(cross.val[0], re, gain, step, scale);
        cross.val[1] = smooth(cross.val[1], im, gain, step, scale);
        vst2q_f32(aec->sde + 2 * i, cross);

        cross        = vld2q_f32(aec->sxd + 2 * i);
        re           = vmlaq_f32(vmulq_f32(dv.val[0], xv.val[0]), dv.val[1], xv.val[1]);
        im           = vmlaq_f32(vmulq_f32(dv.val[0], xv.val[1]), audio_negate(xv.val[0]), dv.val[1]);
        cross.val[0] = smooth(cross.val[0], re, gain, step, scale);
        cross.val[1] = smooth(cross.val[1], im, gain, step, scale);
        vst2q_f32(aec->sxd + 2 * i, cross);
    }

    gain  = gain * 0.00390625f;
    value = d[2 * i] * d[2 * i] + d[2 * i + 1] * d[2 * i + 1];
    aec->sd[i] += (value - aec->sd[i]) * gain;
    value = e[2 * i] * e[2 * i] + e[2 * i + 1] * e[2 * i + 1];
    aec->se[i] += (value - aec->se[i]) * gain;
    value = x[2 * i] * x[2 * i] + x[2 * i + 1] * x[2 * i + 1];
    if (value < 15.0f)
        value = 15.0f;
    aec->sx[i] += (value - aec->sx[i]) * gain;
    value = d[2 * i] * e[2 * i] + d[2 * i + 1] * e[2 * i + 1];
    aec->sde[2 * i] += (value - aec->sde[2 * i]) * gain;
    value = d[2 * i] * e[2 * i + 1] - e[2 * i] * d[2 * i + 1];
    aec->sde[2 * i + 1] += (value - aec->sde[2 * i + 1]) * gain;
    value = d[2 * i] * x[2 * i] + d[2 * i + 1] * x[2 * i + 1];
    aec->sxd[2 * i] += (value - aec->sxd[2 * i]) * gain;
    value = d[2 * i] * x[2 * i + 1] - x[2 * i] * d[2 * i + 1];
    aec->sxd[2 * i + 1] += (value - aec->sxd[2 * i + 1]) * gain;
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
        cohxd[i] = fmaf(xd[0], xd[0], xd[1] * xd[1]) / fmaf(aec->sd[i], aec->sx[i], 1e-10f);
        cohde[i] = fmaf(de[0], de[0], de[1] * de[1]) / fmaf(aec->sd[i], aec->se[i], 1e-10f);
    }
}

static float average_band(const float *coherence, int first, int size)
{
    float sum = 0;
    int   i;

    for (i = first; i < first + size; i++)
        sum += coherence[2 * i - 1];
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
    {
        double inverse = 1.0 / (log((double)(aec->feedback_min + 1e-10f)) + (double)1e-10f);

        for (i = 0; i < AEC_BANDS; i++)
        {
            double overdrive = (double)aec->target_suppression[i] * inverse;

            if (!(overdrive >= (double)aec->min_overdrive[i]))
                overdrive = (double)aec->min_overdrive[i];
            aec->overdrive[i] = (float)overdrive;
        }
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
        aec->overdrive_smooth[i] = fmaf(goal - aec->overdrive_smooth[i], change, aec->overdrive_smooth[i]);
    }
}

static float choose_suppression(struct aec_object *aec, const float *cohde, const float *cohxd)
{
    int   size   = 48 / aec->multiple;
    int   first  = 6 / aec->multiple;
    float xd_raw = average_band(cohxd, first, size);
    float xd     = 1.0f - xd_raw;
    float de     = average_band(cohde, first, size);
    float feedback, low;
    int   i;

    if (xd_raw > 0.25f && xd < aec->xd_average_min)
        aec->xd_average_min = xd;
    if (aec->xd_average_min == 1.0f)
        memcpy(aec->overdrive, aec->min_overdrive, sizeof(aec->overdrive));

    if (de > 0.98f && xd_raw < 0.10000002f)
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
        float band[48];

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

void aec_apply_suppression(struct aec_object *aec, float feedback)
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

        mixed = vfmaq_f32(vmulq_f32(vsubq_f32(vdupq_n_f32(1), weight), value), limit, weight);
        vst1q_f32(base + i, vbslq_f32(audio_greater(value, limit), mixed, value));
        vst1q_f32(exponent + i, vmulq_f32(vld1q_f32(aec_overdrive_curve + i), vld1q_f32(exponent + i)));
    }
    audio_pow(base, exponent, h, AEC_FRAME);
    if (h[i] > feedback)
        h[i] = fmaf(feedback, 0.4f, h[i] * 0.6f);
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

void aec_add_noise(struct aec_object *aec)
{
    audio_add_noise(&aec->noise, aec->error_spectrum, aec->noise_power, aec->noise_floor, 1.0f / (1 << NOISE_SHIFT));
}

void aec_suppress_residual(struct aec_object *aec, float *out)
{
    float cohde[AEC_BINS], cohxd[AEC_BINS];
    float feedback;
    int   i;

    windowed_spectrum(aec, aec->near_frame[0], aec->near_spectrum);
    windowed_spectrum(aec, aec->error, aec->error_spectrum);
    windowed_spectrum(aec, aec->echo, aec->echo_spectrum);
    aec_update_spectra(aec);
    check_divergence(aec);
    compute_coherence(aec, cohde, cohxd);
    feedback = choose_suppression(aec, cohde, cohxd);
    smooth_overdrive(aec);
    aec_apply_suppression(aec, feedback);
    if (aec->comfort_noise == 1)
        aec_add_noise(aec);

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

        vst1q_f32(out + i, vfmaq_f32(vld1q_f32(aec->overlap + i), vld1q_f32(aec->work + i), rise));
        vst1q_f32(aec->overlap + i, vmulq_f32(vld1q_f32(aec->work + AEC_FRAME + i), fall));
    }
    memcpy(aec->error, aec->error + AEC_FRAME, AEC_FRAME * sizeof(float));
}
