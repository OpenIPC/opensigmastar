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
 * The core AEC algorithm, which is presented with time-aligned signals:
 * a partitioned block filter and the suppression of the remaining echo.
 */
#pragma GCC optimize("fp-contract=off")

#include <arm_neon.h>
#include <math.h>
#include <string.h>

#include "aec.h"

struct suppression_mode
{
    float target;
    float min_overdrive;
};

static const struct suppression_mode suppression_modes[] = {
    {0.0f, 0.0f},  {-0.5f, 0.0f}, {-1.0f, 0.0f}, {0.0f, 1.0f}, {-3.0f, 1.0f},  {0.0f, 2.0f},
    {-1.5f, 2.0f}, {-5.0f, 1.0f}, {0.0f, 3.0f},  {-1.5f, 3.0f}, {-6.9f, 1.0f}, {-6.9f, 2.0f},
    {0.0f, 4.0f},  {0.0f, 5.0f},  {-11.5f, 1.0f}, {-11.5f, 5.0f}, {3.0f, 1.0f},
};

static float window[AEC_BINS];
static float weight_curve[AEC_BINS];
static float overdrive_curve[AEC_BINS];

static float four_digits(double value)
{
    return (float)(floor(value * 1e4 + 0.5) / 1e4);
}

static void make_tables(void)
{
    int i;

    for (i = 0; i < AEC_BINS; i++)
    {
        window[i]          = (float)sin(M_PI * i / AEC_WINDOW);
        weight_curve[i]    = i ? four_digits(0.1 + 0.3 * sqrt((i - 1) / 255.0)) : 0;
        overdrive_curve[i] = four_digits(1 + sqrt(i / 256.0));
    }
}

static void fill(float *out, float value, int count)
{
    int i;

    for (i = 0; i < count; i++)
        out[i] = value;
}

int aec_set_suppression(struct aec_state *aec, int mode)
{
    if (mode < 0 || mode >= (int)(sizeof(suppression_modes) / sizeof(suppression_modes[0])))
        return -1;
    aec->error_limit        = mode == 15 ? 1.5e-4f : 1.5e-6f;
    aec->target_suppression = suppression_modes[mode].target;
    aec->min_overdrive      = suppression_modes[mode].min_overdrive;
    return 0;
}

int aec_core_init(struct aec_state *aec, int sample_rate)
{
    make_tables();
    memset(aec->reserved6, 0, sizeof(aec->reserved6));
    aec->fft.ready = 0;
    audio_fft_init(&aec->fft);
    if (!aec->fft.ready)
        return -1;

    aec->sample_rate        = sample_rate;
    aec->multiple           = sample_rate == 32000 ? 2 : (int16_t)sample_rate / 8000;
    aec->error_limit        = 1.5e-6f;
    aec->reserved3          = 0;
    aec->target_suppression = -1.5f;
    aec->min_overdrive      = 1.0f;

    memset(aec->reserved0, 0, sizeof(aec->reserved0));
    memset(aec->error, 0, sizeof(aec->error));
    memset(aec->echo, 0, sizeof(aec->echo));
    memset(aec->far_power, 0, sizeof(aec->far_power));
    memset(aec->near_power, 0, sizeof(aec->near_power));
    fill(aec->noise_min, 500000.0f, AEC_BINS);
    memset(aec->noise_start, 0, sizeof(aec->noise_start));
    aec->noise_power   = aec->noise_start;
    aec->noise_counter = 0;

    aec->far_position = 0;
    memset(aec->far_re, 0, sizeof(aec->far_re));
    memset(aec->far_im, 0, sizeof(aec->far_im));
    memset(aec->filter_re, 0, sizeof(aec->filter_re));
    memset(aec->filter_im, 0, sizeof(aec->filter_im));
    memset(aec->reserved1, 0, sizeof(aec->reserved1));
    memset(aec->sde, 0, sizeof(aec->sde));
    memset(aec->sxd, 0, sizeof(aec->sxd));
    memset(aec->far_window, 0, sizeof(aec->far_window));
    fill(aec->sx, 1.0f, AEC_BINS);
    fill(aec->sd, 1.0f, AEC_BINS);
    memset(aec->se, 0, sizeof(aec->se));
    memset(aec->reserved2, 0, sizeof(aec->reserved2));
    memset(aec->overlap, 0, sizeof(aec->overlap));

    aec->feedback_min       = 1.0f;
    aec->feedback_local_min = 1.0f;
    aec->xd_average_min     = 1.0f;
    aec->new_min            = 0;
    aec->min_counter        = 0;
    aec->overdrive          = 2.0f;
    aec->overdrive_smooth   = 2.0f;
    aec->delay_block        = 0;
    aec->near_only          = 0;
    aec->echo_found         = 0;
    aec->diverged           = 0;
    aec->seed               = 777;
    aec->delay_counter      = 0;
    return 0;
}

static void apply_window(const float *in, float *out)
{
    int i;

    for (i = 0; i < AEC_FRAME; i++)
    {
        out[i]             = in[i] * window[i];
        out[AEC_FRAME + i] = in[AEC_FRAME + i] * window[AEC_FRAME - i];
    }
}

static void unpack(const float *data, struct aec_spectrum *bins)
{
    int i;

    bins->re[0]         = data[0];
    bins->im[0]         = 0;
    bins->re[AEC_FRAME] = data[1];
    bins->im[AEC_FRAME] = 0;
    for (i = 1; i < AEC_FRAME; i++)
    {
        bins->re[i] = data[2 * i];
        bins->im[i] = data[2 * i + 1];
    }
}

static void pack(const struct aec_spectrum *bins, float *data, float sign)
{
    int i;

    data[0] = bins->re[0];
    data[1] = bins->re[AEC_FRAME];
    for (i = 1; i < AEC_FRAME; i++)
    {
        data[2 * i]     = bins->re[i];
        data[2 * i + 1] = sign * bins->im[i];
    }
}

static void forward(struct aec_state *aec, float *data)
{
    audio_fft_forward(&aec->fft, data, &aec->peak);
}

void aec_take_far(struct aec_state *aec, const float *frame)
{
    memcpy(aec->work, frame, sizeof(aec->work));
    forward(aec, aec->work);
    unpack(aec->work, &aec->far_now);
    apply_window(frame, aec->work);
    forward(aec, aec->work);
    unpack(aec->work, &aec->far_delayed);
}

static float bin_power(float re, float im)
{
    re *= 0.5f;
    im *= 0.5f;
    return audio_fused(im * im, re, re);
}

static void track_far_power(struct aec_state *aec)
{
    int i;

    for (i = 0; i < AEC_BINS; i++)
    {
        float old  = aec->far_power[i];
        float step = audio_fused(-old, bin_power(aec->far_now.re[i], aec->far_now.im[i]), 8.0f);

        aec->far_power[i] = audio_fused(old, step, 0.1f);
    }
}

static int far_block(const struct aec_state *aec, int block)
{
    block += aec->far_position;
    return block >= AEC_BLOCKS ? block - AEC_BLOCKS : block;
}

static void filter_far(struct aec_state *aec)
{
    float *yr = aec->echo_bins.re;
    float *yi = aec->echo_bins.im;
    int    block, i;

    memset(&aec->echo_bins, 0, sizeof(aec->echo_bins));
    for (block = 0; block < AEC_BLOCKS; block++)
    {
        const float *xr = aec->far_re[far_block(aec, block)];
        const float *xi = aec->far_im[far_block(aec, block)];
        const float *wr = aec->filter_re[block];
        const float *wi = aec->filter_im[block];

        for (i = 0; i < AEC_FRAME; i += 4)
        {
            float32x4_t far_re = vld1q_f32(xr + i), far_im = vld1q_f32(xi + i);
            float32x4_t tap_re = vld1q_f32(wr + i), tap_im = vld1q_f32(wi + i);
            float32x4_t re = vmlsq_f32(vmulq_f32(far_re, tap_re), far_im, tap_im);
            float32x4_t im = vmlaq_f32(vmulq_f32(far_re, tap_im), far_im, tap_re);

            vst1q_f32(yr + i, vaddq_f32(vld1q_f32(yr + i), re));
            vst1q_f32(yi + i, vaddq_f32(vld1q_f32(yi + i), im));
        }
        yr[i] += audio_fused(-(wi[i] * xi[i]), xr[i], wr[i]);
        yi[i] += audio_fused(xi[i] * wr[i], xr[i], wi[i]);
    }
}

static void subtract_echo(struct aec_state *aec)
{
    const float *near = aec->near_frame[0] + AEC_FRAME;
    int          i;

    pack(&aec->echo_bins, aec->work, 1.0f);
    audio_fft_inverse(&aec->fft, aec->work, &aec->peak);
    memcpy(aec->echo, aec->echo + AEC_FRAME, AEC_FRAME * sizeof(float));
    memcpy(aec->echo + AEC_FRAME, aec->work + AEC_FRAME, AEC_FRAME * sizeof(float));
    for (i = 0; i < AEC_FRAME; i++)
    {
        float echo = aec->work[AEC_FRAME + i];

        if (echo > 32767.0f)
            echo = 32767.0f;
        else if (echo < -32768.0f)
            echo = -32768.0f;
        aec->error[AEC_FRAME + i] = near[i] - echo;
    }

    memset(aec->work, 0, AEC_FRAME * sizeof(float));
    memcpy(aec->work + AEC_FRAME, aec->error + AEC_FRAME, AEC_FRAME * sizeof(float));
    forward(aec, aec->work);
    unpack(aec->work, &aec->error_bins);
}

static float32x4_t reciprocal(float32x4_t value)
{
    float32x4_t result = vrecpeq_f32(value);
    int         i;

    for (i = 0; i < 5; i++)
        result = vmulq_f32(vrecpsq_f32(value, result), result);
    return result;
}

static float32x4_t square_root(float32x4_t value)
{
    const uint32x4_t infinite = vdupq_n_u32(0x7f800000);
    float32x4_t      root     = vrsqrteq_f32(value);
    uint32x4_t       zero     = vceqq_u32(infinite, vreinterpretq_u32_f32(root));
    int              i;

    root = vreinterpretq_f32_u32(vbicq_u32(vreinterpretq_u32_f32(root), zero));
    for (i = 0; i < 2; i++)
        root = vmulq_f32(vrsqrtsq_f32(vmulq_f32(root, root), value), root);
    return vmulq_f32(value, root);
}

static void scale_error(struct aec_state *aec)
{
    float *           er      = aec->error_bins.re;
    float *           ei      = aec->error_bins.im;
    const float32x4_t limit   = vdupq_n_f32(aec->error_limit);
    const float32x4_t quarter = reciprocal(vdupq_n_f32(4.0f));
    float             re, im, level;
    int               i;

    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4_t power = reciprocal(vaddq_f32(vld1q_f32(aec->far_power + i), vdupq_n_f32(0.001f)));
        float32x4_t vr    = vmulq_f32(vmulq_f32(vld1q_f32(er + i), power), quarter);
        float32x4_t vi    = vmulq_f32(vmulq_f32(vld1q_f32(ei + i), power), quarter);
        float32x4_t size  = square_root(vmlaq_f32(vmulq_f32(vr, vr), vi, vi));
        float32x4_t scale = vmulq_f32(limit, reciprocal(vaddq_f32(size, vdupq_n_f32(1e-10f))));
        uint32x4_t  large = vcgtq_f32(size, limit);

        vr = vbslq_f32(large, vmulq_f32(vr, scale), vr);
        vi = vbslq_f32(large, vmulq_f32(vi, scale), vi);
        vst1q_f32(er + i, vmulq_n_f32(vr, 0.5f));
        vst1q_f32(ei + i, vmulq_n_f32(vi, 0.5f));
    }

    level = aec->far_power[i] + 0.001f;
    re    = er[i] / level * 0.25f;
    im    = ei[i] / level * 0.25f;
    level = sqrtf(audio_fused(im * im, re, re));
    if (level > aec->error_limit)
    {
        level = aec->error_limit / (level + 1e-10f);
        re *= level;
        im *= level;
    }
    er[i] = re * 0.5f;
    ei[i] = im * 0.5f;
}

/* conjugate far spectrum multiplied by the error */
static void adapt_filter(struct aec_state *aec)
{
    const float *er = aec->error_bins.re;
    const float *ei = aec->error_bins.im;
    int          block, i;

    for (block = 0; block < AEC_BLOCKS; block++)
    {
        const float *xr = aec->far_re[far_block(aec, block)];
        const float *xi = aec->far_im[far_block(aec, block)];
        float *      wr = aec->filter_re[block];
        float *      wi = aec->filter_im[block];

        for (i = 0; i < AEC_BINS; i++)
            wr[i] += audio_fused(xi[i] * ei[i], xr[i], er[i]);
        for (i = 1; i < AEC_FRAME; i++)
            wi[i] += audio_fused(-xi[i] * er[i], xr[i], ei[i]);
    }
}

/* the partition of the filter with the most energy tells the delay */
static void find_delay(struct aec_state *aec)
{
    float highest = 0;
    int   block, i;

    if (++aec->delay_counter == 10 * aec->multiple)
        aec->delay_counter = 0;
    if (aec->delay_counter != 0)
        return;
    aec->delay_block = 0;
    for (block = 0; block < AEC_BLOCKS; block++)
    {
        float energy = 0;

        for (i = 0; i < AEC_BINS; i++)
            energy += bin_power(aec->filter_re[block][i], aec->filter_im[block][i]);
        if (energy > highest)
        {
            highest          = energy;
            aec->delay_block = block;
        }
    }
}

/* NEON takes tiny numbers for zero, the last few values keep them */
static void multiply(const float *a, const float *b, float *out, int count)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(out + i, vmulq_f32(vld1q_f32(a + i), vld1q_f32(b + i)));
    for (; i < count; i++)
        out[i] = a[i] * b[i];
}

static void multiply_bins(const struct aec_spectrum *a, const struct aec_spectrum *b, struct aec_spectrum *out)
{
    multiply((const float *)a, (const float *)b, (float *)out, sizeof(*out) / sizeof(float));
}

static float smooth(float old, float value, float gain)
{
    return audio_fused(old, (value - old) * gain, 1.0f / AEC_FRAME);
}

static void update_cross(const struct aec_spectrum *a, const struct aec_spectrum *b, float gain, float (*cross)[2])
{
    struct aec_spectrum same, turned;
    int                 i;

    multiply_bins(a, b, &same);
    multiply(a->re, b->im, turned.re, AEC_BINS);
    multiply(a->im, b->re, turned.im, AEC_BINS);
    for (i = 0; i < AEC_BINS; i++)
    {
        cross[i][0] = smooth(cross[i][0], same.re[i] + same.im[i], gain);
        cross[i][1] = smooth(cross[i][1], turned.re[i] - turned.im[i], gain);
    }
}

static void update_spectra(struct aec_state *aec)
{
    const float         gain = AEC_FRAME * (aec->multiple == 1 ? 0.1f : 0.07f);
    struct aec_spectrum near, error, echo;
    int                 i;

    multiply_bins(&aec->near_window, &aec->near_window, &near);
    multiply_bins(&aec->error_window, &aec->error_window, &error);
    multiply_bins(&aec->echo_window, &aec->echo_window, &echo);
    for (i = 0; i < AEC_BINS; i++)
    {
        float power = echo.re[i] + echo.im[i];

        aec->sd[i] = smooth(aec->sd[i], near.re[i] + near.im[i], gain);
        aec->se[i] = smooth(aec->se[i], error.re[i] + error.im[i], gain);
        aec->sx[i] = smooth(aec->sx[i], power > 15.0f ? power : 15.0f, gain);
    }
    update_cross(&aec->near_window, &aec->error_window, gain, aec->sde);
    update_cross(&aec->near_window, &aec->echo_window, gain, aec->sxd);
}

static void check_divergence(struct aec_state *aec)
{
    float near = 0, error = 0;
    int   i;

    for (i = 0; i < AEC_BINS; i++)
    {
        near += aec->sd[i];
        error += aec->se[i];
    }
    if (!aec->diverged)
        aec->diverged = error > near;
    else if (error * 1.05f < near)
        aec->diverged = 0;
    if (aec->diverged == 1)
        memcpy(&aec->error_window, &aec->near_window, sizeof(aec->error_window));
}

static float coherence(const float *cross, float a, float b)
{
    return audio_fused(cross[1] * cross[1], cross[0], cross[0]) / audio_fused(1e-10f, a, b);
}

static void compute_coherence(struct aec_state *aec)
{
    int i;

    for (i = 0; i < AEC_BINS; i++)
    {
        if (aec->sd[i] == 0)
        {
            aec->coherence_de[i] = 0;
            aec->coherence_xd[i] = 0;
            continue;
        }
        aec->coherence_de[i] = coherence(aec->sde[i], aec->sd[i], aec->se[i]);
        aec->coherence_xd[i] = coherence(aec->sxd[i], aec->sd[i], aec->sx[i]);
    }
}

/* every fourth bin of the band that is preferred for the decisions */
static float band_average(const float *values, int first, int size)
{
    float sum = 0;
    int   i;

    for (i = first; i < first + size; i++)
        sum += values[4 * i - 1];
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

/* the gains before overdrive; returns the level for it, low gets the one for the minimum statistics */
static float choose_suppression(struct aec_state *aec, float *low)
{
    const int size  = AEC_BAND_MAX / aec->multiple;
    const int first = 4 / aec->multiple;
    float     xd    = 1.0f - band_average(aec->coherence_xd, first, size);
    float     de    = band_average(aec->coherence_de, first, size);
    int       i;

    if (xd < 0.75f && xd < aec->xd_average_min)
        aec->xd_average_min = xd;
    if (de > 0.98f && xd > 0.9f)
        aec->near_only = 1;
    else if (de < 0.95f || xd < 0.8f)
        aec->near_only = 0;

    aec->echo_found = aec->xd_average_min != 1.0f && aec->near_only != 1;
    if (aec->xd_average_min == 1.0f)
        aec->overdrive = aec->min_overdrive;
    if (aec->near_only == 1)
    {
        memcpy(aec->suppression, aec->coherence_de, sizeof(aec->suppression));
        *low = de;
        return de;
    }
    if (!aec->echo_found)
    {
        for (i = 0; i < AEC_BINS; i++)
            aec->suppression[i] = 1.0f - aec->coherence_xd[i];
        *low = xd;
        return xd;
    }
    for (i = 0; i < AEC_BINS; i++)
    {
        float value = 1.0f - aec->coherence_xd[i];

        aec->suppression[i] = aec->coherence_de[i] < value ? aec->coherence_de[i] : value;
    }
    for (i = 0; i < size; i++)
        aec->band[i] = aec->suppression[4 * (first + i) - 1];
    sort(aec->band, size);
    *low = aec->band[(size - 1) / 2];
    return aec->band[(size - 1) * 3 / 4];
}

static float rise(float value, float step)
{
    value += step;
    return value < 1.0f ? value : 1.0f;
}

static void update_overdrive(struct aec_state *aec, float low)
{
    float goal, change;

    if (low < 0.6f && low < aec->feedback_local_min)
    {
        aec->feedback_min       = low;
        aec->feedback_local_min = low;
        aec->new_min            = 1;
        aec->min_counter        = 0;
    }
    aec->feedback_local_min = rise(aec->feedback_local_min, 0.0008f / aec->multiple);
    aec->xd_average_min     = rise(aec->xd_average_min, 0.0004f / aec->multiple);
    if (aec->new_min == 1)
        aec->min_counter++;
    if (aec->min_counter == 2)
    {
        double overdrive = aec->target_suppression / (log(aec->feedback_min + 1e-10f) + 1e-10f);

        aec->new_min     = 0;
        aec->min_counter = 0;
        aec->overdrive   = overdrive > aec->min_overdrive ? (float)overdrive : aec->min_overdrive;
    }

    goal = aec->overdrive;
    if (aec->near_clipped == 1)
        goal *= 4.0f;
    change                = goal < aec->overdrive_smooth ? 0.01f : 0.1f;
    aec->overdrive_smooth = audio_fused(aec->overdrive_smooth, goal - aec->overdrive_smooth, change);
}

/* approximation of pow() */
static float32x4_t power(float32x4_t base, float32x4_t exponent)
{
    uint32x4_t  bits     = vreinterpretq_u32_f32(base);
    float32x4_t mantissa = vreinterpretq_f32_u32(vorrq_u32(vandq_u32(bits, vdupq_n_u32(0x7fffff)), vdupq_n_u32(0x3f800000)));
    float32x4_t scale    = vreinterpretq_f32_u32(vorrq_u32(vshrq_n_u32(vandq_u32(bits, vdupq_n_u32(0x7f800000)), 8), vdupq_n_u32(0x43800000)));
    float32x4_t p, value, rest;
    int32x4_t   whole;

    p     = vmlaq_f32(vdupq_n_f32(0.31821337f), mantissa, vdupq_n_f32(-3.4436006e-2f));
    p     = vmlaq_f32(vdupq_n_f32(-1.2315303f), mantissa, p);
    p     = vmlaq_f32(vdupq_n_f32(2.5988452f), mantissa, p);
    p     = vmlaq_f32(vdupq_n_f32(-3.3241990f), mantissa, p);
    p     = vmlaq_f32(vdupq_n_f32(3.1157899f), mantissa, p);
    value = vmulq_f32(vsubq_f32(mantissa, vdupq_n_f32(1.0f)), p);
    value = vaddq_f32(vsubq_f32(scale, vdupq_n_f32(383.0f)), value);

    value = vmulq_f32(exponent, value);
    value = vmaxq_f32(vminq_f32(value, vdupq_n_f32(129.0f)), vdupq_n_f32(-126.99999f));
    whole = vcvtq_s32_f32(vsubq_f32(value, vdupq_n_f32(0.5f)));
    rest  = vsubq_f32(value, vcvtq_f32_s32(whole));
    p     = vmlaq_f32(vdupq_n_f32(6.5763628e-1f), rest, vdupq_n_f32(3.3718944e-1f));
    p     = vmlaq_f32(vdupq_n_f32(1.0017247f), rest, p);
    return vmulq_f32(p, vreinterpretq_f32_s32(vshlq_n_s32(vaddq_s32(whole, vdupq_n_s32(127)), 23)));
}

static void apply_suppression(struct aec_state *aec, float feedback)
{
    const float32x4_t level = vdupq_n_f32(feedback);
    float *           h     = aec->suppression;
    float *           er    = aec->error_window.re;
    float *           ei    = aec->error_window.im;
    int               i;

    for (i = 0; i < AEC_FRAME; i += 4)
    {
        float32x4_t gain   = vld1q_f32(h + i);
        float32x4_t weight = vld1q_f32(weight_curve + i);
        float32x4_t mixed  = vmulq_f32(vsubq_f32(vdupq_n_f32(1.0f), weight), gain);

        mixed = vaddq_f32(vmulq_f32(weight, level), mixed);
        gain  = vbslq_f32(vcgtq_f32(gain, level), mixed, gain);
        gain  = power(gain, vmulq_n_f32(vld1q_f32(overdrive_curve + i), aec->overdrive_smooth));
        vst1q_f32(h + i, gain);
    }
    if (h[i] > feedback)
        h[i] = audio_fused(h[i] * 0.6f, feedback, 0.4f);
    h[i] = (float)pow(h[i], aec->overdrive_smooth + aec->overdrive_smooth);

    multiply(er, h, er, AEC_BINS);
    multiply(ei, h, ei, AEC_BINS);
    for (i = 0; i < AEC_BINS; i++)
        ei[i] = -ei[i];
}

static void suppress_residual(struct aec_state *aec)
{
    float *out = aec->near_frame[0];
    float  low, feedback;
    int    i;

    compute_coherence(aec);
    feedback = choose_suppression(aec, &low);
    update_overdrive(aec, low);
    apply_suppression(aec, feedback);

    pack(&aec->error_window, aec->work, -1.0f);
    audio_fft_inverse(&aec->fft, aec->work, &aec->peak);
    for (i = 0; i < AEC_FRAME; i++)
    {
        aec->work[i]    = audio_fused(aec->overlap[i], aec->work[i], window[i]);
        out[i]          = aec->work[i];
        aec->overlap[i] = aec->work[AEC_FRAME + i] * window[AEC_FRAME - i];
    }
}

/* near: two frames, the first one gets the result; side: difference of the near channels for the dereverberation */
void aec_process(struct aec_state *aec, float *near, float *side, int clipped)
{
    float level = 0;
    int   i;

    aec->near_frame[0] = near;
    aec->near_frame[1] = side;
    aec->near_clipped  = clipped;
    track_far_power(aec);

    aec->far_position = (aec->far_position ? aec->far_position : AEC_BLOCKS) - 1;
    memcpy(aec->far_re[aec->far_position], aec->far_now.re, sizeof(aec->far_now.re));
    memcpy(aec->far_im[aec->far_position], aec->far_now.im, sizeof(aec->far_now.im));
    filter_far(aec);
    subtract_echo(aec);
    scale_error(aec);
    adapt_filter(aec);
    find_delay(aec);
    aec->far_window[0] = aec->far_delayed;
    aec->far_delayed   = aec->far_window[aec->delay_block];

    apply_window(near, aec->work);
    forward(aec, aec->work);
    unpack(aec->work, &aec->near_window);
    if (aec->side_enabled == 1)
    {
        memcpy(aec->side_near, aec->work, sizeof(aec->work));
        apply_window(side, aec->side_far);
        forward(aec, aec->side_far);
    }
    apply_window(aec->error, aec->work);
    forward(aec, aec->work);
    unpack(aec->work, &aec->error_window);
    for (i = 0; i < AEC_FRAME; i++)
        level += fabsf(aec->echo[i]);
    apply_window(aec->echo, aec->work);
    forward(aec, aec->work);
    if (level > 0.001)
        unpack(aec->work, &aec->echo_window);
    else
        aec->echo_window = aec->far_delayed;

    update_spectra(aec);
    check_divergence(aec);
    suppress_residual(aec);
    memcpy(aec->error, aec->error + AEC_FRAME, AEC_FRAME * sizeof(float));
    memmove(aec->far_window + 1, aec->far_window, (AEC_BLOCKS - 1) * sizeof(aec->far_window[0]));
}
