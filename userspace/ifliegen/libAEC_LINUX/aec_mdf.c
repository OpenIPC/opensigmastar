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
    return audio_dot(x, y, FRAME);
}

/* Compute power spectrum of a half-complex (packed) vector */
static void power_spectrum(const float *X, float *ps)
{
    int i;

    for (i = 0; i < FRAME; i += 4)
    {
        float32x4x2_t v = vld2q_f32(X + 2 * i);

        vst1q_f32(ps + i, vfmaq_f32(vmulq_f32(v.val[1], v.val[1]), v.val[0], v.val[0]));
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
        acc[i] = (acc[i] + x[i] * y[i]) - x[i + 1] * y[i + 1];
        acc[i + 1] += x[i] * y[i + 1] + x[i + 1] * y[i];
    }
}

/* Compute weighted cross-power spectrum of a half-complex (packed) vector with conjugate */
static void weighted_spectral_mul_conj(const float *w, float p, const float *X, const float *Y, float *prod)
{
    float W;
    int   i;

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
    W               = p * w[i];
    prod[2 * i]     = (X[2 * i + 1] * Y[2 * i + 1] + X[2 * i] * Y[2 * i]) * W;
    prod[2 * i + 1] = (X[2 * i] * Y[2 * i + 1] - X[2 * i + 1] * Y[2 * i]) * W;
}

static void mdf_adjust_prop(struct aec_object *aec)
{
    float *     prop     = aec->mdf.prop;
    float       max_sum  = 1;
    float       prop_sum = 1;
    float32x4_t low, high;
    int         i, j;

    for (i = 0; i < M; i++)
    {
        const float *W   = aec->filter[i];
        float32x4_t  sum = vdupq_n_f32(0);
        float        tmp;

        for (j = 0; j < WINDOW_SIZE; j += 4)
            sum = vfmaq_f32(sum, vld1q_f32(W + j), vld1q_f32(W + j));
        tmp     = W[j + 1] * W[j + 1] + W[j] * W[j];
        tmp     = (tmp + 1.f) + audio_sum_lanes(sum);
        prop[i] = (float)sqrt((double)tmp);
        if (prop[i] > max_sum)
            max_sum = prop[i];
    }
    max_sum *= .1f;
    low      = vaddq_f32(vld1q_f32(prop), vdupq_n_f32(max_sum));
    high     = vaddq_f32(vld1q_f32(prop + 4), vdupq_n_f32(max_sum));
    prop_sum = 1.f / (audio_sum_lanes(vaddq_f32(low, high)) + prop_sum);
    vst1q_f32(prop, vmulq_n_f32(vmulq_n_f32(low, .99f), prop_sum));
    vst1q_f32(prop + 4, vmulq_n_f32(vmulq_n_f32(high, .99f), prop_sum));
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
        st->prop[i] = .8f * st->prop[i] * (1.f / sum);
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
    memset(aec->filter, 0, sizeof(aec->filter));
    memset(st->foreground, 0, sizeof(st->foreground));
    memset(st->X, 0, sizeof(st->X));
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
static void filter_dc_notch16(struct aec_mdf *st, const float *in, float *out)
{
    float radius = st->notch_radius;
    float mem0   = st->notch_mem[0];
    float mem1   = st->notch_mem[1];
    float den2;
    int   i;

    den2 = (float)((double)(radius * radius) + (double)(1.f - radius) * (double)(1.f - radius) * .7);
    for (i = 0; i < FRAME; i++)
    {
        float vin  = in[i];
        float vout = vin + mem0;

        out[i] = radius * vout;
        mem0   = fmaf(out[i] - vin, 2, mem1);
        mem1   = fmaf(-den2, vout, vin);
    }
    st->notch_mem[0] = mem0;
    st->notch_mem[1] = mem1;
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
        if (j != 0 && st->cancel_count % (M - 1) != j - 1)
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
    int             i;

    /* For two time windows, compute the mean of the energy difference, as well as the variance */
    st->Davg1 = fmaf(st->Davg1, .6f, diff * .4f);
    st->Davg2 = fmaf(st->Davg2, .85f, diff * .15f);
    st->Dvar1 = fmaf(st->Dvar1, VAR1_SMOOTH, var * (.4f * .4f));
    st->Dvar2 = fmaf(st->Dvar2, VAR2_SMOOTH, var * (.15f * .15f));
    mag1      = fabsf(st->Davg1) * st->Davg1;
    mag2      = fabsf(st->Davg2) * st->Davg2;

    if (var < diff * fabsf(diff) || mag1 > st->Dvar1 * VAR1_UPDATE || mag2 > st->Dvar2 * VAR2_UPDATE)
    {
        /* Copy background filter to foreground filter */
        memcpy(st->foreground, aec->filter, sizeof(st->foreground));
        /* Apply a smooth transition so as to not introduce blocking artifacts */
        for (i = 0; i < FRAME; i += 4)
        {
            float32x4_t v = vmulq_f32(vld1q_f32(y + FRAME + i), vld1q_f32(st->window + i));

            v = vfmaq_f32(v, vld1q_f32(st->window + FRAME + i), vld1q_f32(e + FRAME + i));
            vst1q_f32(e + FRAME + i, v);
        }
    }
    else if (-mag1 > st->Dvar1 * VAR_BACKTRACK || (*See - Sff) * fabsf(diff) > var * VAR_BACKTRACK
             || -mag2 > st->Dvar2 * VAR_BACKTRACK)
    {
        /* Copy foreground filter to background filter */
        memcpy(aec->filter, st->foreground, sizeof(st->foreground));
        /* We also need to copy the output so as to get correct adaptation */
        memcpy(y + FRAME, e + FRAME, FRAME * sizeof(float));
        mdf_subtract(st->input, y + FRAME, e);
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

static void mdf_write_output(struct aec_object *aec, float *out)
{
    struct aec_mdf *st = &aec->mdf;
    int             i;

    for (i = 0; i < FRAME; i++)
    {
        /* Compute error signal (for the output with de-emphasis) */
        float tmp = fmaf(st->memE, st->preemph, st->input[i]) - aec->error[FRAME + i];

        if (tmp < -32768.f)
            tmp = -32768.f;
        if (tmp > 32767.f)
            tmp = 32767.f;
        out[i]   = tmp;
        st->memE = tmp;
    }
}

/* Update leak estimate from the correlation between residual and echo */
static void mdf_update_leak(struct aec_mdf *st, float See, float Syy)
{
    float       average   = st->spec_average;
    float       average_1 = 1.f - average;
    float32x4_t sum_ey    = vdupq_n_f32(0);
    float32x4_t sum_yy    = vdupq_n_f32(0);
    float       Eh, Yh, Pey, Pyy, alpha, alpha_1;
    int         j;

    for (j = FRAME - 3; j > 0; j -= 4)
    {
        float32x4_t rf  = vld1q_f32(st->Rf + j);
        float32x4_t yf  = vld1q_f32(st->Yf + j);
        float32x4_t eh  = vld1q_f32(st->Eh + j);
        float32x4_t yh  = vld1q_f32(st->Yh + j);
        float32x4_t deh = vsubq_f32(rf, eh);
        float32x4_t dyh = vsubq_f32(yf, yh);

        sum_ey = vfmaq_f32(sum_ey, deh, dyh);
        sum_yy = vfmaq_f32(sum_yy, dyh, dyh);
        vst1q_f32(st->Eh + j, vfmaq_f32(vmulq_n_f32(rf, average), eh, vdupq_n_f32(average_1)));
        vst1q_f32(st->Yh + j, vfmaq_f32(vmulq_n_f32(yf, average), yh, vdupq_n_f32(average_1)));
    }
    Eh        = st->Rf[0] - st->Eh[0];
    Yh        = st->Yf[0] - st->Yh[0];
    Pey       = fmaf(Eh, Yh, 1.f) + audio_sum_lanes(sum_ey);
    Pyy       = fmaf(Yh, Yh, 1.f) + audio_sum_lanes(sum_yy);
    st->Eh[0] = fmaf(st->Eh[0], average_1, average * st->Rf[0]);
    st->Yh[0] = fmaf(st->Yh[0], average_1, average * st->Yf[0]);
    Pyy       = (float)sqrt((double)Pyy);
    Pey       = Pey / Pyy;

    /* Compute correlation updatete rate */
    alpha = Syy * st->beta0;
    if (See * st->beta_max <= alpha)
        alpha = See * st->beta_max;
    alpha   = alpha / See;
    alpha_1 = 1.f - alpha;
    /* Update correlations (recursive average) */
    st->Pey = fmaf(st->Pey, alpha_1, Pey * alpha);
    st->Pyy = fmaf(st->Pyy, alpha_1, Pyy * alpha);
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
        float RER   = (float)(fma(leak, 3., (double)Sxx * .0001) / (double)See);
        float bound = (Sey * Sey) / fmaf(Syy, See, 1.f);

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
            r              = fma(r, .7, (double)(RER * e) * .3);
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
        for (i = 0; i < FRAME; i += 4)
        {
            float32x4_t power = vaddq_f32(vld1q_f32(st->power + i), vdupq_n_f32(10));
            float32x4_t r     = vrecpeq_f32(power);

            r = vmulq_f32(r, vrecpsq_f32(r, power));
            r = vmulq_f32(r, vrecpsq_f32(r, power));
            vst1q_f32(st->power_1 + i, vmulq_n_f32(r, adapt_rate));
        }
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

    for (j = 0; j < FRAME; j += 4)
    {
        float32x4_t v = vfmaq_f32(vdupq_n_f32(1), vld1q_f32(st->power + j), vdupq_n_f32(ss_1));

        vst1q_f32(st->power + j, vfmaq_f32(v, vld1q_f32(aec->far_power + j), vdupq_n_f32(ss)));
    }
    st->power[j] = fmaf(st->power[j], ss_1, aec->far_power[j] * ss) + 1.f;
}

/* Performs echo cancellation on a frame */
void aec_mdf_run(struct aec_object *aec, const float *in, const float *far_end, float *out, float *echo)
{
    struct aec_mdf *st = &aec->mdf;
    float *         e  = aec->error;
    float *         y  = aec->echo;
    float           Sxx, Sff, Dbf, See, Sey, Syy, Sdd;
    int             i, j;

    if (++st->cancel_count > M - 1)
        st->cancel_count = 0;

    /* Apply a notch filter to make sure DC doesn't end up causing problems */
    filter_dc_notch16(st, in, st->input);
    /* Copy input data to buffer and apply pre-emphasis */
    for (i = 0; i < FRAME; i++)
    {
        float sample = st->input[i];

        st->x[FRAME + i] = fmaf(-st->preemph, st->memX, far_end[i]);
        st->memX         = far_end[i];
        st->input[i]     = fmaf(-st->preemph, st->memD, sample);
        st->memD         = sample;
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
    mdf_subtract(st->input, e + FRAME, e);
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
    mdf_subtract(e + FRAME, y + FRAME, e);
    Dbf = 10.f + mdf_inner_prod(e, e);
    mdf_subtract(st->input, y + FRAME, e);
    memcpy(echo, y + FRAME, FRAME * sizeof(float));
    See = mdf_inner_prod(e, e);
    mdf_select_filter(aec, Sff, Dbf, &See);

    mdf_write_output(aec, out);

    /* Compute error signal (filter update version) */
    memcpy(e + FRAME, e, FRAME * sizeof(float));
    memset(e, 0, FRAME * sizeof(float));

    /* Compute a bunch of correlations */
    Sey = mdf_inner_prod(e + FRAME, y + FRAME);
    Syy = mdf_inner_prod(y + FRAME, y + FRAME);
    Sdd = mdf_inner_prod(st->input, st->input);

    /* Do some sanity check */
    if (Syy < 0 || Sxx < 0 || See < 0 || Sff >= WINDOW_SIZE * 1e9f || Syy >= WINDOW_SIZE * 1e9f
        || Sxx >= WINDOW_SIZE * 1e9f)
    {
        /* Things have gone really bad */
        st->screwed_up += 50;
        memset(out, 0, FRAME * sizeof(float));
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
            vst1q_f32(st->last_y + FRAME + i, vsubq_f32(vld1q_f32(in + i), vld1q_f32(out + i)));
    }
}
