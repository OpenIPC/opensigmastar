/*Copyright (c) 2003-2004, Mark Borgerding
  Lots of modifications by Jean-Marc Valin
  Copyright (c) 2005-2007, Xiph.Org Foundation
  Copyright (c) 2008,      Xiph.Org Foundation, CSIRO

  All rights reserved.

  Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
       this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the
       documentation and/or other materials provided with the distribution.

  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
  POSSIBILITY OF SUCH DAMAGE.*/

/* This code is originally from Mark Borgerding's KISS-FFT but has been
   heavily modified to better suit Opus */


#include <arm_neon.h>
#include <math.h>

#include "nr_network.h"
#include "nr_vector.h"

#pragma GCC optimize("fp-contract=off")

#define STAGES 4

struct stage
{
    int radix;
    int length;
};

static const struct stage stages[STAGES] = {{5, 64}, {4, 16}, {4, 4}, {4, 1}};

static uint16_t *order_samples(uint16_t *order, int first, int step, const struct stage *stage)
{
    int i;

    for (i = 0; i < stage->radix; i++)
    {
        if (stage->length == 1)
            *order++ = first;
        else
            order = order_samples(order, first, step * stage->radix, stage + 1);
        first += step;
    }
    return order;
}

void nr_fft_init(struct nr_fft *fft)
{
    const double step = -6.283185307179586 / NN_WINDOW;
    int          i;

    fft->twiddles[0] = 1.0f;
    fft->twiddles[1] = 0;
    for (i = 1; i < NN_WINDOW; i++)
    {
        fft->twiddles[2 * i]     = (float)cos(i * step);
        fft->twiddles[2 * i + 1] = (float)sin(i * step);
    }
    order_samples(fft->order, 0, 1, stages);
}

static void butterfly4_first(float *data, int groups)
{
    int i;

    for (i = 0; i < groups; i++, data += 8)
    {
        float32x2_t f0   = vld1_f32(data);
        float32x2_t f1   = vld1_f32(data + 2);
        float32x2_t f2   = vld1_f32(data + 4);
        float32x2_t f3   = vld1_f32(data + 6);
        float32x2_t sum  = vadd_f32(f0, f2);
        float32x2_t rest = vsub_f32(f0, f2);
        float32x2_t odd  = vadd_f32(f1, f3);
        float32x2_t a    = vext_f32(f3, f1, 1);
        float32x2_t b    = vext_f32(f1, f3, 1);

        vst1_f32(data, vadd_f32(sum, odd));
        vst1_f32(data + 2, vadd_f32(vsub_f32(rest, a), b));
        vst1_f32(data + 4, vsub_f32(sum, odd));
        vst1_f32(data + 6, vadd_f32(vsub_f32(rest, b), a));
    }
}

static float real_product(const float *x, const float *twiddle)
{
    return nr_fused(-(twiddle[1] * x[1]), x[0], twiddle[0]);
}

static float imaginary_product(const float *x, const float *twiddle)
{
    return nr_fused(x[1] * twiddle[0], x[0], twiddle[1]);
}

static float add_real(float value, const float *x, const float *twiddle)
{
    return nr_fused(nr_fused(value, -x[1], twiddle[1]), x[0], twiddle[0]);
}

static float subtract_real(float value, const float *x, const float *twiddle)
{
    return nr_fused(nr_fused(value, -x[0], twiddle[0]), x[1], twiddle[1]);
}

static void butterfly4(float *f0, const float *twiddles, int length, int step)
{
    float *f1 = f0 + 2 * length;
    float *f2 = f1 + 2 * length;
    float *f3 = f2 + 2 * length;
    int    i;

    for (i = 0; i < 2 * length; i += 2)
    {
        const float *t1   = twiddles + i * step;
        const float *t2   = twiddles + 2 * i * step;
        const float *t3   = twiddles + 3 * i * step;
        float        re1  = real_product(f1 + i, t1);
        float        im1  = imaginary_product(f1 + i, t1);
        float        im2  = imaginary_product(f2 + i, t2);
        float        im3  = imaginary_product(f3 + i, t3);
        float        re   = nr_fused(nr_fused(f0[i], f2[i], t2[0]), -f2[i + 1], t2[1]);
        float        left = nr_fused(nr_fused(f0[i], f2[i + 1], t2[1]), -f2[i], t2[0]);
        float        im   = im2 + f0[i + 1];
        float        low  = f0[i + 1] - im2;
        float        sum  = add_real(re1, f3 + i, t3);
        float        rest = subtract_real(re1, f3 + i, t3);

        f2[i]     = re - sum;
        f2[i + 1] = im - (im1 + im3);
        f0[i]     = re + sum;
        f0[i + 1] = im + (im1 + im3);
        f1[i]     = (left - im3) + im1;
        f1[i + 1] = low - rest;
        f3[i]     = (left - im1) + im3;
        f3[i + 1] = low + rest;
    }
}

static void butterfly5(float *f0, const float *twiddles, int length, int step)
{
    const float *y  = twiddles + 2 * length * step;
    const float *z  = twiddles + 4 * length * step;
    float *      f1 = f0 + 2 * length;
    float *      f2 = f1 + 2 * length;
    float *      f3 = f2 + 2 * length;
    float *      f4 = f3 + 2 * length;
    int          i;

    for (i = 0; i < 2 * length; i += 2)
    {
        const float *t1   = twiddles + i * step;
        const float *t2   = twiddles + 2 * i * step;
        const float *t3   = twiddles + 3 * i * step;
        const float *t4   = twiddles + 4 * i * step;
        float        re0  = f0[i];
        float        im0  = f0[i + 1];
        float        re1  = real_product(f1 + i, t1);
        float        im1  = imaginary_product(f1 + i, t1);
        float        re2  = real_product(f2 + i, t2);
        float        im2  = imaginary_product(f2 + i, t2);
        float        im3  = imaginary_product(f3 + i, t3);
        float        im4  = imaginary_product(f4 + i, t4);
        float        re14 = add_real(re1, f4 + i, t4);
        float        im14 = im1 + im4;
        float        re23 = add_real(re2, f3 + i, t3);
        float        im23 = im2 + im3;
        float        dr14 = subtract_real(re1, f4 + i, t4);
        float        di14 = im1 - im4;
        float        dr23 = subtract_real(re2, f3 + i, t3);
        float        di23 = im2 - im3;
        float        re;
        float        im;
        float        turn;

        f0[i]     = (re14 + re23) + re0;
        f0[i + 1] = (im14 + im23) + im0;

        re        = nr_fused(z[0] * re23, y[0], re14) + re0;
        im        = nr_fused(z[0] * im23, y[0], im14) + im0;
        turn      = nr_fused(z[1] * di23, y[1], di14);
        f1[i]     = re - turn;
        f1[i + 1] = nr_fused(z[1] * dr23, y[1], dr14) + im;
        f4[i]     = re + turn;
        f4[i + 1] = nr_fused(im, -y[1], dr14) - z[1] * dr23;

        re        = nr_fused(y[0] * re23, z[0], re14) + re0;
        im        = nr_fused(y[0] * im23, z[0], im14) + im0;
        turn      = z[1] * di14;
        f2[i]     = nr_fused(-turn, y[1], di23) + re;
        f2[i + 1] = nr_fused(nr_fused(im, -y[1], dr23), z[1], dr14);
        f3[i]     = nr_fused(turn, -y[1], di23) + re;
        f3[i + 1] = nr_fused(nr_fused(im, -z[1], dr14), y[1], dr23);
    }
}

void nr_fft_run(const struct nr_fft *fft, const float *in, float *out)
{
    int stage;
    int i;

    for (i = 0; i < NN_WINDOW; i++)
        vst1_f32(out + 2 * i, vmul_n_f32(vld1_f32(in + 2 * fft->order[i]), 1.0f / NN_WINDOW));
    butterfly4_first(out, NN_WINDOW / 4);
    for (stage = STAGES - 2; stage > 0; stage--)
    {
        int length = stages[stage].length;
        int groups = NN_WINDOW / (4 * length);

        for (i = 0; i < groups; i++)
            butterfly4(out + 8 * length * i, fft->twiddles, length, groups);
    }
    butterfly5(out, fft->twiddles, stages[0].length, 1);
}
