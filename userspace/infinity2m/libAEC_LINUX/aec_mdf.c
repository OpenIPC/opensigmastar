/* Copyright (C) 2003-2008 Jean-Marc Valin

   File: mdf.c
   Echo canceller based on the MDF algorithm (see below)

   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions are
   met:

   1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

   2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

   3. The name of the author may not be used to endorse or promote products
   derived from this software without specific prior written permission.

   THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
   IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
   OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
   DISCLAIMED. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT,
   INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
   (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
   SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
   HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
   STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
   ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
   POSSIBILITY OF SUCH DAMAGE.
*/

/*
   The echo canceller is based on the MDF algorithm described in:

   J. S. Soo, K. K. Pang Multidelay block frequency adaptive filter,
   IEEE Trans. Acoust. Speech Signal Process., Vol. ASSP-38, No. 2,
   February 1990.

   We use the Alternatively Updated MDF (AUMDF) variant. Robustness to
   double-talk is achieved using a variable learning rate as described in:

   Valin, J.-M., On Adjusting the Learning Rate in Frequency Domain Echo
   Cancellation With Double-Talk. IEEE Transactions on Audio,
   Speech and Language Processing, Vol. 15, No. 3, pp. 1030-1034, 2007.
   http://people.xiph.org/~jm/papers/valin_taslp2006.pdf

   There is no explicit double-talk detection, but a continuous variation
   in the learning rate based on residual echo, double-talk and background
   noise.

   About the fixed-point version:
   All the signals are represented with 16-bit words. The filter weights
*/

#include <arm_neon.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aec_internal.h"
#include "audio_neon.h"

#define FRAME       AEC_FRAME
#define WINDOW_SIZE AEC_WINDOW
#define M           AEC_BLOCKS

#define MIN_LEAK      .005f
#define VAR1_SMOOTH   .36f
#define VAR2_SMOOTH   .7225f
#define VAR1_UPDATE   .5f
#define VAR2_UPDATE   .25f
#define VAR_BACKTRACK 4.f

static void scale_conjugate(float *data, float factor)
{
    int i;

    for (i = 0; i < WINDOW_SIZE; i += 8)
    {
        float32x4x2_t v = vld2q_f32(data + i);

        v.val[0] = vmulq_n_f32(v.val[0], factor);
        v.val[1] = audio_negate(vmulq_n_f32(v.val[1], factor));
        vst2q_f32(data + i, v);
    }
    data[WINDOW_SIZE] *= factor;
    data[WINDOW_SIZE + 1] = -(data[WINDOW_SIZE + 1] * factor);
}

static void mdf_fft(struct aec_object *aec, const float *in, float *out)
{
    memcpy(aec->work, in, WINDOW_SIZE * sizeof(float));
    audio_fft_forward(&aec->fft, aec->work);
    scale_conjugate(aec->work, 1.f / WINDOW_SIZE);
    memcpy(out, aec->work, sizeof(aec->work));
}

static void mdf_ifft(struct aec_object *aec, const float *in, float *out)
{
    memcpy(aec->work, in, sizeof(aec->work));
    scale_conjugate(aec->work, WINDOW_SIZE);
    audio_fft_inverse(&aec->fft, aec->work);
    memcpy(out, aec->work, WINDOW_SIZE * sizeof(float));
}

static void mdf_subtract(const float *a, const float *b, float *out)
{
    int i;

    for (i = 0; i < FRAME; i += 4)
        vst1q_f32(out + i, vsubq_f32(vld1q_f32(a + i), vld1q_f32(b + i)));
}

/* This inner product is slightly different from the codec version because of fixed-point */
static float mdf_inner_prod(const float *x, const float *y)
{
    float32x4_t sum = vdupq_n_f32(0);
    float       lanes[4];
    int         i;

    for (i = 0; i < FRAME; i += 4)
        sum = vmlaq_f32(sum, vld1q_f32(x + i), vld1q_f32(y + i));
    vst1q_f32(lanes, sum);
    return lanes[0] + lanes[1] + lanes[2] + lanes[3];
}

/* Compute power spectrum of a half-complex (packed) vector */
static void power_spectrum(const float *X, float *ps)
{
    int i;

    for (i = 0; i < FRAME; i += 4)
    {
        float32x4x2_t v = vld2q_f32(X + 2 * i);

        vst1q_f32(ps + i, vmlaq_f32(vmulq_f32(v.val[1], v.val[1]), v.val[0], v.val[0]));
    }
    ps[FRAME] = X[2 * FRAME + 1] * X[2 * FRAME + 1] + X[2 * FRAME] * X[2 * FRAME];
}

/* Compute cross-power spectrum of a half-complex (packed) vectors and add to acc */
static void spectral_mul_accum(float X[][2 * AEC_BINS], float Y[][2 * AEC_BINS], float *acc)
{
    int i, j;

    memset(acc, 0, 2 * AEC_BINS * sizeof(float));
    for (j = 0; j < M; j++)
    {
        const float *x = X[j];
        const float *y = Y[j];

        for (i = 0; i < WINDOW_SIZE; i += 8)
        {
            float32x4x2_t a = vld2q_f32(x + i);
            float32x4x2_t b = vld2q_f32(y + i);
            float32x4x2_t s = vld2q_f32(acc + i);
            float32x4_t   re, im;

            re       = vmlsq_f32(vmulq_f32(a.val[0], b.val[0]), a.val[1], b.val[1]);
            im       = vmlaq_f32(vmulq_f32(a.val[0], b.val[1]), a.val[1], b.val[0]);
            s.val[0] = vaddq_f32(re, s.val[0]);
            s.val[1] = vaddq_f32(im, s.val[1]);
            vst2q_f32(acc + i, s);
        }
        acc[i] += x[i] * y[i] - x[i + 1] * y[i + 1];
        acc[i + 1] = acc[i + 1] + x[i] * y[i + 1] + x[i + 1] * y[i];
    }
}

/* Compute weighted cross-power spectrum of a half-complex (packed) vector with conjugate */
static void weighted_spectral_mul_conj(const float *w, float p, const float *X, const float *Y, float *prod)
{
    int i;

    for (i = 0; i < FRAME; i += 4)
    {
        float32x4x2_t x      = vld2q_f32(X + 2 * i);
        float32x4x2_t y      = vld2q_f32(Y + 2 * i);
        float32x4_t   weight = vmulq_n_f32(vld1q_f32(w + i), p);
        float32x4x2_t out;

        out.val[0] = vmulq_f32(vmlaq_f32(vmulq_f32(x.val[0], y.val[0]), x.val[1], y.val[1]), weight);
        out.val[1] = vmulq_f32(vmlsq_f32(vmulq_f32(x.val[0], y.val[1]), x.val[1], y.val[0]), weight);
        vst2q_f32(prod + 2 * i, out);
    }
    prod[2 * i]     = (X[2 * i + 1] * Y[2 * i + 1] + X[2 * i] * Y[2 * i]) * w[i] * p;
    prod[2 * i + 1] = (X[2 * i] * Y[2 * i + 1] - X[2 * i + 1] * Y[2 * i]) * p * w[i];
}

static void mdf_adjust_prop(struct aec_object *aec)
{
    float *prop     = aec->mdf.prop;
    float  max_sum  = 1;
    float  prop_sum = 1;
    int    i, j;

    for (i = 0; i < M; i++)
    {
        const float *W   = aec->filter[i];
        float        tmp = 1;

        for (j = 0; j < 2 * AEC_BINS; j++)
            tmp += W[j] * W[j];
        prop[i] = sqrtf(tmp);
        if (prop[i] > max_sum)
            max_sum = prop[i];
    }
    for (i = 0; i < M; i++)
    {
        prop[i] += .1f * max_sum;
        prop_sum += prop[i];
    }
    for (i = 0; i < M; i++)
        prop[i] = .99f * prop[i] / prop_sum;
}

static void mdf_clear_adaptation(struct aec_mdf *st)
{
    int i;

    for (i = 0; i < AEC_BINS; i++)
        st->power_1[i] = 1.f;
    st->Pey          = 1.f;
    st->Pyy          = 1.f;
    st->Davg1        = 0;
    st->Davg2        = 0;
    st->Dvar1        = 0;
    st->Dvar2        = 0;
    st->memX         = 0;
    st->memD         = 0;
    st->memE         = 0;
    st->notch_mem[0] = 0;
    st->notch_mem[1] = 0;
    st->adapted      = 0;
}

/* Creates a new echo canceller state */
void aec_mdf_init(struct aec_object *aec)
{
    struct aec_mdf *st   = &aec->mdf;
    float           rate = 1.f / (int)aec->sample_rate;
    float           decay, sum;
    int             i;

    memset(st, 0, sizeof(*st));
    st->spec_average  = rate * FRAME;
    st->beta0         = rate * (2.f * FRAME);
    st->beta_max      = rate * (.5f * FRAME);
    st->leak_estimate = 0;
    for (i = 0; i < WINDOW_SIZE; i++)
        st->window[i] = (float)(.5 * (1 - cos(i * (2 * M_PI / WINDOW_SIZE))));
    memset(aec->filter, 0, sizeof(aec->filter));
    /* Ratio of ~10 between adaptation rate of first and last block */
    decay       = (float)exp(-2.4 / M);
    st->prop[0] = .7f;
    sum         = st->prop[0];
    for (i = 1; i < M; i++)
    {
        st->prop[i] = st->prop[i - 1] * decay;
        sum         = sum + st->prop[i];
    }
    for (i = M - 1; i >= 0; i--)
        st->prop[i] = .8f * st->prop[i] / sum;
    st->preemph = .9f;
    if (aec->sample_rate < 12000)
        st->notch_radius = .9f;
    else if (aec->sample_rate < 24000)
        st->notch_radius = .982f;
    else
        st->notch_radius = .992f;
    mdf_clear_adaptation(st);
}

/* Resets echo canceller state */
static void mdf_reset(struct aec_object *aec)
{
    struct aec_mdf *st = &aec->mdf;

    st->cancel_count = 0;
    st->screwed_up   = 0;
    /* As in Speex: the last bins of the last block stay */
    memset(aec->filter, 0, M * WINDOW_SIZE * sizeof(float));
    memset(st->foreground, 0, M * WINDOW_SIZE * sizeof(float));
    memset(st->X, 0, (M + 1) * WINDOW_SIZE * sizeof(float));
    memset(st->power, 0, sizeof(st->power));
    memset(st->Eh, 0, sizeof(st->Eh));
    memset(st->Yh, 0, sizeof(st->Yh));
    memset(st->last_y, 0, FRAME * sizeof(float));
    memset(aec->E, 0, WINDOW_SIZE * sizeof(float));
    memset(st->x, 0, sizeof(st->x));
    mdf_clear_adaptation(st);
    st->saturated = 0;
    st->sum_adapt = 0;
}

/* Notch filter with strong DC rejection: a second-order high-pass */
static void filter_dc_notch16(const float *in, float radius, float *out, float *mem)
{
    float mem0 = mem[0];
    float mem1 = mem[1];
    float den2;
    int   i;

    den2 = (float)((double)(radius * radius) + .7 * (double)(1.f - radius) * (double)(1.f - radius));
    for (i = 0; i < FRAME; i++)
    {
        float vin  = in[i];
        float vout = vin + mem0;

        out[i] = radius * vout;
        mem0   = 2 * (out[i] - vin) + mem1;
        mem1   = vin - den2 * vout;
    }
    mem[0] = mem0;
    mem[1] = mem1;
}

/* The echo in the second microphone is the one of the first, delay_sample later */
static void mdf_delay(const struct aec_object *aec, const float *in, float *last, float *out)
{
    int delay = abs(aec->delay_sample);
    int i;

    for (i = 0; i < FRAME; i++)
        out[i] = i < delay ? last[FRAME + i - delay] : in[i - delay];
    memcpy(last, in, FRAME * sizeof(float));
}

static void mdf_crossfade(const struct aec_mdf *st, float *e, const float *y)
{
    int i;

    for (i = 0; i < FRAME; i += 4)
    {
        float32x4_t v = vmulq_f32(vld1q_f32(st->window + FRAME + i), vld1q_f32(e + i));

        v = vmlaq_f32(v, vld1q_f32(y + i), vld1q_f32(st->window + i));
        vst1q_f32(e + i, v);
    }
}

static void mdf_gradient(struct aec_object *aec)
{
    struct aec_mdf *st = &aec->mdf;
    int             i, j;

    for (j = M - 1; j >= 0; j--)
    {
        float *W = aec->filter[j];

        weighted_spectral_mul_conj(st->power_1, st->prop[j], st->X[j + 1], aec->E, st->PHI);
        for (i = 0; i < WINDOW_SIZE; i += 4)
            vst1q_f32(W + i, vaddq_f32(vld1q_f32(W + i), vld1q_f32(st->PHI + i)));
        W[i] += st->PHI[i];
        W[i + 1] += st->PHI[i + 1];
    }
}

/* Update weight to prevent circular convolution (MDF / AUMDF) */
static void mdf_constrain(struct aec_object *aec)
{
    struct aec_mdf *st = &aec->mdf;
    int             j;

    for (j = 0; j < M; j++)
    {
        if (j != 0 && st->cancel_count % (M - 1) != (unsigned int)j - 1)
            continue;
        mdf_ifft(aec, aec->filter[j], st->wtmp);
        memset(st->wtmp + FRAME, 0, FRAME * sizeof(float));
        mdf_fft(aec, st->wtmp, aec->filter[j]);
    }
}

/* Logic for updating the foreground filter */
static void mdf_select_filter(struct aec_object *aec, float Sff, float Dbf, float *See)
{
    struct aec_mdf *st   = &aec->mdf;
    float *         e    = aec->error;
    float *         y    = aec->echo;
    float           diff = Sff - *See;
    float           var  = Sff * Dbf;
    float           mag1, mag2;

    /* For two time windows, compute the mean of the energy difference, as well as the variance */
    st->Davg1 = diff * .4f + st->Davg1 * .6f;
    st->Davg2 = diff * .15f + st->Davg2 * .85f;
    st->Dvar1 = st->Dvar1 * VAR1_SMOOTH + (Sff * .4f) * (Dbf * .4f);
    st->Dvar2 = st->Dvar2 * VAR2_SMOOTH + (Sff * .15f) * (Dbf * .15f);
    mag1      = fabsf(st->Davg1) * st->Davg1;
    mag2      = fabsf(st->Davg2) * st->Davg2;

    if (var < diff * fabsf(diff) || mag1 > st->Dvar1 * VAR1_UPDATE || mag2 > st->Dvar2 * VAR2_UPDATE)
    {
        /* Copy background filter to foreground filter */
        memcpy(st->foreground, aec->filter, sizeof(st->foreground));
        /* Apply a smooth transition so as to not introduce blocking artifacts */
        mdf_crossfade(st, e + FRAME, y + FRAME);
        mdf_crossfade(st, aec->error_2 + FRAME, aec->echo_2 + FRAME);
    }
    else if (-mag1 > st->Dvar1 * VAR_BACKTRACK || -(diff * fabsf(diff)) > var * VAR_BACKTRACK
             || -mag2 > st->Dvar2 * VAR_BACKTRACK)
    {
        /* Copy foreground filter to background filter */
        memcpy(aec->filter, st->foreground, sizeof(st->foreground));
        /* We also need to copy the output so as to get correct adaptation */
        memcpy(y + FRAME, e + FRAME, FRAME * sizeof(float));
        memcpy(aec->echo_2 + FRAME, aec->error_2 + FRAME, FRAME * sizeof(float));
        mdf_subtract(st->input[0], y + FRAME, e);
        mdf_subtract(st->input[1], aec->echo_2 + FRAME, aec->error_2);
        *See = Sff;
    }
    else
    {
        return;
    }
    st->Davg1 = 0;
    st->Davg2 = 0;
    st->Dvar1 = 0;
    st->Dvar2 = 0;
}

static void mdf_write_output(const float *in, const float *echo, float preemph, float *mem, float *out)
{
    int i;

    for (i = 0; i < FRAME; i++)
    {
        /* Compute error signal (for the output with de-emphasis) */
        float tmp = (in[i] - echo[i]) + *mem * preemph;

        if (tmp < -32768.f)
            tmp = -32768.f;
        if (tmp > 32767.f)
            tmp = 32767.f;
        out[i] = tmp;
        *mem   = tmp;
    }
}

/* Update leak estimate from the correlation between residual and echo */
static void mdf_update_leak(struct aec_mdf *st, float See, float Syy)
{
    float Pey = 1.f, Pyy = 1.f;
    float alpha, alpha_1;
    int   j;

    for (j = FRAME; j >= 0; j--)
    {
        float Eh = st->Rf[j] - st->Eh[j];
        float Yh = st->Yf[j] - st->Yh[j];

        Pey += Eh * Yh;
        Pyy += Yh * Yh;
        st->Eh[j] = (1.f - st->spec_average) * st->Eh[j] + st->spec_average * st->Rf[j];
        st->Yh[j] = (1.f - st->spec_average) * st->Yh[j] + st->spec_average * st->Yf[j];
    }
    Pyy = sqrtf(Pyy);
    Pey = Pey / Pyy;

    /* Compute correlation updatete rate */
    alpha = Syy * st->beta0;
    if (See * st->beta_max <= alpha)
        alpha = See * st->beta_max;
    alpha   = alpha / See;
    alpha_1 = 1.f - alpha;
    /* Update correlations (recursive average) */
    st->Pey = Pey * alpha + alpha_1 * st->Pey;
    st->Pyy = Pyy * alpha + alpha_1 * st->Pyy;
    if (st->Pyy < 1.f)
        st->Pyy = 1.f;
    /* We don't really hope to get better than 33 dB (MIN_LEAK-3dB) attenuation anyway */
    if (st->Pey < MIN_LEAK * st->Pyy)
        st->Pey = MIN_LEAK * st->Pyy;
    if (st->Pey > st->Pyy)
        st->Pey = st->Pyy;
    /* leak_estimate is the linear regression result */
    st->leak_estimate = st->Pey / st->Pyy;
}

static void mdf_update_rate(struct aec_mdf *st, float Sxx, float See, float Sey, float Syy)
{
    float leak = Syy * st->leak_estimate;
    int   i;

    /* We consider that the filter has had minimal adaptation if the following is true*/
    if (!st->adapted && st->sum_adapt > M && leak > .03f * Syy)
        st->adapted = 1;

    if (st->adapted)
    {
        /* Normal learning rate calculation once we're past the minimal adaptation phase */
        float RER   = (float)(((double)leak * 3. + (double)Sxx * .0001) / (double)See);
        float bound = (Sey * Sey) / (1.f + Syy * See);

        /* Check for y in e (lower bound on RER) */
        if (bound >= RER)
            RER = bound;
        if (RER > .5f)
            RER = .5f;
        for (i = 0; i < AEC_BINS; i++)
        {
            /* Compute frequency-domain adaptation mask */
            float  e = st->Rf[i] + 1.f;
            double r = (double)(st->leak_estimate * st->Yf[i]);

            if (r > .5 * (double)e)
                r = (double)(e * .5f);
            r              = r * .7 + (double)(RER * e) * .3;
            st->power_1[i] = (float)r / ((st->power[i] + 10.f) * e);
        }
    }
    else
    {
        /* Temporary adaption rate if filter is not yet adapted enough */
        float adapt_rate = 0;

        if (Sxx > WINDOW_SIZE * 1000.f)
        {
            float tmp = .25f * Sxx;

            if (tmp > .25f * See)
                tmp = .25f * See;
            adapt_rate = tmp / See;
        }
        for (i = 0; i < AEC_BINS; i++)
            st->power_1[i] = adapt_rate / (st->power[i] + 10.f);
        /* How much have we adapted so far? */
        st->sum_adapt += adapt_rate;
    }
}

static void mdf_smooth_power(struct aec_object *aec)
{
    struct aec_mdf *st   = &aec->mdf;
    float           ss   = .35f / M;
    float           ss_1 = 1.f - ss;
    int             j;

    for (j = 0; j < AEC_BINS; j++)
        st->power[j] = ss_1 * st->power[j] + 1.f + ss * aec->far_power[j];
}

/* Performs echo cancellation on a frame */
void aec_mdf_run(struct aec_object *aec, float out[][AEC_FRAME], float *echo)
{
    struct aec_mdf *st      = &aec->mdf;
    const float *   in      = aec->near[0] + FRAME;
    const float *   far_end = aec->far[0] + FRAME;
    float *         e  = aec->error;
    float *         y  = aec->echo;
    float           Sxx, Sff, Dbf, See, Sey, Syy, Sdd;
    int             i, j;

    st->cancel_count++;

    /* Apply a notch filter to make sure DC doesn't end up causing problems */
    filter_dc_notch16(in, st->notch_radius, st->input[0], st->notch_mem);
    filter_dc_notch16(aec->near[1] + FRAME, st->notch_radius, st->input[1], st->notch_mem_2);
    /* Copy input data to buffer and apply pre-emphasis */
    for (i = 0; i < FRAME; i++)
    {
        float sample   = st->input[0][i];
        float sample_2 = st->input[1][i];

        st->x[FRAME + i] = far_end[i] - st->preemph * st->memX;
        st->memX         = far_end[i];
        st->input[0][i]  = sample - st->preemph * st->memD;
        st->memD         = sample;
        st->input[1][i]  = sample_2 - st->preemph * st->memD_2;
        st->memD_2       = sample_2;
    }

    /* Shift memory: this could be optimized eventually*/
    for (j = M; j > 0; j--)
        memcpy(st->X[j], st->X[j - 1], WINDOW_SIZE * sizeof(float));
    /* Convert x (echo input) to frequency domain */
    mdf_fft(aec, st->x, st->X[0]);
    memcpy(st->last_y, st->x, sizeof(st->x));
    Sxx = mdf_inner_prod(st->x + FRAME, st->x + FRAME);
    memcpy(st->x, st->x + FRAME, FRAME * sizeof(float));

    /* Compute foreground filter */
    spectral_mul_accum(st->X, st->foreground, aec->Y);
    mdf_ifft(aec, aec->Y, e);
    mdf_delay(aec, e + FRAME, aec->last_error, aec->error_2 + FRAME);
    mdf_subtract(st->input[0], e + FRAME, e);
    Sff = mdf_inner_prod(e, e);

    /* Adjust proportional adaption rate */
    mdf_adjust_prop(aec);
    /* Compute weight gradient */
    if (st->saturated == 0)
        mdf_gradient(aec);
    else
        st->saturated--;
    mdf_constrain(aec);

    /* Difference in response, this is used to estimate the variance of our residual power estimate */
    spectral_mul_accum(st->X, aec->filter, aec->Y);
    mdf_ifft(aec, aec->Y, y);
    mdf_delay(aec, y + FRAME, aec->last_echo, aec->echo_2 + FRAME);
    mdf_subtract(e + FRAME, y + FRAME, e);
    Dbf = 10.f + mdf_inner_prod(e, e);
    mdf_subtract(st->input[0], y + FRAME, e);
    mdf_subtract(st->input[1], aec->echo_2 + FRAME, aec->error_2);
    memcpy(echo, y + FRAME, FRAME * sizeof(float));
    See = mdf_inner_prod(e, e);
    mdf_select_filter(aec, Sff, Dbf, &See);

    mdf_write_output(st->input[0], e + FRAME, st->preemph, &st->memE, out[0]);
    mdf_write_output(st->input[1], aec->error_2 + FRAME, st->preemph, &st->memE_2, out[1]);

    /* Compute error signal (filter update version) */
    memcpy(e + FRAME, e, FRAME * sizeof(float));
    memset(e, 0, FRAME * sizeof(float));
    memcpy(aec->error_2 + FRAME, aec->error_2, FRAME * sizeof(float));
    memset(aec->error_2, 0, FRAME * sizeof(float));

    /* Compute a bunch of correlations */
    Sey = mdf_inner_prod(e + FRAME, y + FRAME);
    Syy = mdf_inner_prod(y + FRAME, y + FRAME);
    Sdd = mdf_inner_prod(st->input[0], st->input[0]);

    /* Do some sanity check */
    if (Syy < 0 || Sxx < 0 || See < 0 || Sff >= WINDOW_SIZE * 1e9f || Syy >= WINDOW_SIZE * 1e9f
        || Sxx >= WINDOW_SIZE * 1e9f)
    {
        /* Things have gone really bad */
        st->screwed_up += 50;
        memset(out[0], 0, FRAME * sizeof(float));
    }
    else if (Sff > Sdd + WINDOW_SIZE * 10000.f)
    {
        /* AEC seems to add lots of echo instead of removing it, let's see if it will improve */
        st->screwed_up++;
    }
    else
    {
        /* Everything's fine */
        st->screwed_up = 0;
    }
    if (st->screwed_up >= 50)
    {
        fprintf(stderr, "warning: %s\n",
                "The echo canceller started acting funny and got slapped (reset). It swears it will behave now.");
        mdf_reset(aec);
        return;
    }

    /* Add a small noise floor to make sure not to have problems when dividing */
    if (See < WINDOW_SIZE * 100.f)
        See = WINDOW_SIZE * 100.f;

    /* Convert error to frequency domain */
    mdf_fft(aec, e, aec->E);
    memset(y, 0, FRAME * sizeof(float));
    mdf_fft(aec, y, aec->Y);

    /* Compute power spectrum of echo (X), error (E) and filter response (Y) */
    power_spectrum(aec->E, st->Rf);
    power_spectrum(aec->Y, st->Yf);
    power_spectrum(st->X[0], aec->far_power);
    mdf_smooth_power(aec);

    mdf_update_leak(st, See, Syy);
    mdf_update_rate(st, Sxx, See, Sey, Syy);

    /* Save residual echo so it can be used by the nonlinear processor */
    if (st->adapted)
    {
        memcpy(st->last_y, st->last_y + FRAME, FRAME * sizeof(float));
        for (i = 0; i < FRAME; i += 4)
            vst1q_f32(st->last_y + FRAME + i, vsubq_f32(vld1q_f32(in + i), vld1q_f32(out[0] + i)));
    }
}
