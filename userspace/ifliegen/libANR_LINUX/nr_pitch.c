/* Copyright (c) 2007-2008 CSIRO
   Copyright (c) 2007-2009 Xiph.Org Foundation
   Written by Jean-Marc Valin */
/**
   @file pitch.c
   @brief Pitch analysis
 */

/*
   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions
   are met:

   - Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

   - Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
   ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
   LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
   A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
   OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
   EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
   PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
   PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
   LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
   NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
   SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include <arm_neon.h>
#include <math.h>
#include <string.h>

#include "audio_neon.h"
#include "nr_network.h"
#include "nr_vector.h"

#pragma GCC optimize("fp-contract=off")

#define LPC_ORDER     4
#define SEARCH_COUNT  (NN_WINDOW / 4)
#define SEARCH_PERIOD ((NN_PERIOD_MAX - 3 * NN_PERIOD_MIN) / 2)
#define SEARCH_LAGS   ((NN_WINDOW + 2 * SEARCH_PERIOD) / 4)
#define PERIOD_COUNT  (NN_PERIOD_MAX / 2)

static float inner_product(const float *a, const float *b, int count)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       sum;
    int         i;

    for (i = 0; i + 4 <= count; i += 4)
        sums = vfmaq_f32(sums, vld1q_f32(a + i), vld1q_f32(b + i));
    sum = audio_sum_lanes(sums);
    for (; i < count; i++)
        sum = nr_fused(sum, a[i], b[i]);
    return sum;
}

static void correlate4(const float *x, const float *y, int count, float *out)
{
    float sums[4] = {0};
    int   i;
    int   k;

    for (i = 0; i + 4 <= count; i += 4)
        for (k = 0; k < 4; k++)
        {
            sums[k] += nr_fused(x[i + 1] * y[i + k + 1], x[i], y[i + k]);
            sums[k] = nr_fused(nr_fused(sums[k], x[i + 2], y[i + k + 2]), x[i + 3], y[i + k + 3]);
        }
    for (; i < count; i++)
        for (k = 0; k < 4; k++)
            sums[k] = nr_fused(sums[k], x[i], y[i + k]);
    memcpy(out, sums, sizeof(sums));
}

static void correlate(const float *x, const float *y, float *out, int count, int lags)
{
    int i;

    for (i = 0; i + 4 <= lags; i += 4)
        correlate4(x, y + i, count, out + i);
    for (; i < lags; i++)
        out[i] = inner_product(x, y + i, count);
}

static void autocorrelate(const float *x, float *out, int count)
{
    int fixed = count - LPC_ORDER;
    int lag;

    correlate(x, x, out, fixed, LPC_ORDER + 1);
    for (lag = 0; lag <= LPC_ORDER; lag++)
        out[lag] += inner_product(x + fixed + lag, x + fixed, LPC_ORDER - lag);
}

static void linear_prediction(const float *correlation, float *lpc)
{
    float error = correlation[0];
    int   i;
    int   j;

    memset(lpc, 0, LPC_ORDER * sizeof(*lpc));
    if (error == 0.0f)
        return;
    for (i = 0; i < LPC_ORDER; i++)
    {
        float reflection = 0;

        for (j = 0; j < i; j++)
            reflection = nr_fused(reflection, lpc[j], correlation[i - j]);
        reflection = -(reflection + correlation[i + 1]) / error;
        lpc[i]     = reflection;
        for (j = 0; j < (i + 1) / 2; j++)
        {
            float a = lpc[j];
            float b = lpc[i - 1 - j];

            lpc[j]         = nr_fused(a, b, reflection);
            lpc[i - 1 - j] = nr_fused(b, a, reflection);
        }
        error = error * nr_fused(1.0f, -reflection, reflection);
        if (error < 0.001f * correlation[0])
            break;
    }
}

static void whiten(float *x, const float *lpc, int count)
{
    const float zero = 0.8f;
    float       taps[LPC_ORDER + 1];
    float       memory[LPC_ORDER + 1] = {0};
    int         i;

    taps[0] = lpc[0] + zero;
    taps[1] = nr_fused(lpc[1], lpc[0], zero);
    taps[2] = nr_fused(lpc[2], lpc[1], zero);
    taps[3] = nr_fused(lpc[3], lpc[2], zero);
    taps[4] = lpc[3] * zero;
    for (i = 0; i < count; i++)
    {
        float sum = nr_fused(taps[1] * memory[1], memory[0], taps[0]);

        sum       = nr_fused(nr_fused(nr_fused(sum, taps[4], memory[4]), taps[2], memory[2]), taps[3], memory[3]);
        memory[4] = memory[3];
        memory[3] = memory[2];
        memory[2] = memory[1];
        memory[1] = memory[0];
        memory[0] = x[i];
        x[i]      = sum + memory[0];
    }
}

void nr_pitch_downsample(const float *in, float *out, int count)
{
    static const float lag_window[LPC_ORDER] = {0.999935985f, 0.999743998f, 0.999423981f, 0.998975992f};
    static const float expansion[LPC_ORDER]  = {0.9f, 0.809999943f, 0.728999913f, 0.656099916f};
    const float32x4_t  half                  = vdupq_n_f32(0.5f);
    float              correlation[LPC_ORDER + 1];
    float              lpc[LPC_ORDER];
    int                i;

    for (i = 1; i + 4 < count / 2; i += 4)
    {
        float32x4x2_t left  = vld2q_f32(in + 2 * i - 1);
        float32x4x2_t right = vld2q_f32(in + 2 * i + 1);
        float32x4_t   sides = vaddq_f32(right.val[0], left.val[0]);

        vst1q_f32(out + i, vmulq_f32(vfmaq_f32(left.val[1], sides, half), half));
    }
    for (; i < count / 2; i++)
        out[i] = nr_fused(in[2 * i], in[2 * i - 1] + in[2 * i + 1], 0.5f) * 0.5f;
    out[0] = nr_fused(in[0], in[1], 0.5f) * 0.5f;

    autocorrelate(out, correlation, count / 2);
    correlation[0] *= 1.0001f;
    vst1q_f32(correlation + 1, vmulq_f32(vld1q_f32(correlation + 1), vld1q_f32(lag_window)));
    linear_prediction(correlation, lpc);
    for (i = 0; i < LPC_ORDER; i++)
        lpc[i] *= expansion[i];
    whiten(out, lpc, count / 2);
}

static void find_best(const float *correlation, const float *y, int count, int lags, int best[2])
{
    float numerator[2]   = {-1.0f, -1.0f};
    float denominator[2] = {0, 0};
    float energy         = inner_product(y, y, count & ~3) + 1.0f;
    int   i;

    for (i = count & ~3; i < count; i++)
        energy = nr_fused(energy, y[i], y[i]);
    best[0] = 0;
    best[1] = 1;
    for (i = 0; i < lags; i++)
    {
        if (correlation[i] > 0.0f)
        {
            float value  = correlation[i] * 1e-12f;
            float square = value * value;

            if (square * denominator[1] > numerator[1] * energy)
            {
                int place = !(square * denominator[0] > numerator[0] * energy);

                if (!place)
                {
                    numerator[1]   = numerator[0];
                    denominator[1] = denominator[0];
                    best[1]        = best[0];
                }
                numerator[place]   = square;
                denominator[place] = energy;
                best[place]        = i;
            }
        }
        energy = nr_fused(nr_fused(energy, y[i + count], y[i + count]), -y[i], y[i]);
        if (energy < 1.0f)
            energy = 1.0f;
    }
}

static int refine(float before, float value, float after)
{
    if (after - before > (value - before) * 0.7f)
        return 1;
    if (before - after > (value - after) * 0.7f)
        return -1;
    return 0;
}

int nr_pitch_search(const float *x, const float *y, int count, int max_period, float *correlation)
{
    float coarse_x[SEARCH_COUNT];
    float coarse_y[SEARCH_LAGS];
    float values[SEARCH_PERIOD];
    int   lags   = max_period / 2;
    int   offset = 0;
    int   best[2];
    int   i;

    for (i = 0; i < count / 4; i++)
        coarse_x[i] = x[2 * i];
    for (i = 0; i < (count + max_period) / 4; i++)
        coarse_y[i] = y[2 * i];
    correlate(coarse_x, coarse_y, values, count / 4, max_period / 4);
    find_best(values, coarse_y, count / 4, max_period / 4, best);

    memset(values, 0, sizeof(values));
    for (i = 0; i < lags; i++)
    {
        int a = i - 2 * best[0];
        int b = i - 2 * best[1];

        if ((a < -2 || a > 2) && (b < -2 || b > 2))
            continue;
        values[i] = inner_product(x, y + i, count / 2);
        if (values[i] < -1.0f)
            values[i] = -1.0f;
    }
    find_best(values, y, count / 2, lags, best);
    if (best[0] > 0 && best[0] < lags - 1)
        offset = refine(values[best[0] - 1], values[best[0]], values[best[0] + 1]);

    *correlation = values[best[0]] * 9.31322575e-10f;
    if (*correlation < 0.0f)
        *correlation = 0;
    else if (values[best[0]] > 1073741824.0f)
        *correlation = 1.0f;
    return 2 * best[0] - offset;
}

static float normalise(float product, float energy_a, float energy_b)
{
    return (float)((double)product / sqrt((double)nr_fused(1.0f, energy_a, energy_b)));
}

float nr_pitch_period(const float *x, int max_period, int min_period, int count, int *period, int previous,
                      float previous_gain)
{
    static const int second_check[16] = {0, 0, 3, 2, 3, 2, 5, 2, 3, 2, 3, 2, 5, 2, 3, 2};
    const int        lowest           = min_period;
    float            energies[PERIOD_COUNT + 1];
    float            around[3];
    float            energy;
    float            best_energy;
    float            best_product;
    float            first_gain;
    float            gain;
    float            result;
    int              start;
    int              best;
    int              i;
    int              k;

    max_period /= 2;
    min_period /= 2;
    count /= 2;
    previous /= 2;
    start = *period / 2;
    if (start >= max_period)
        start = max_period - 1;
    best = start;
    x += max_period;

    energies[0]  = inner_product(x, x, count);
    best_product = inner_product(x, x - start, count);
    energy       = energies[0];
    for (i = 1; i <= max_period; i++)
    {
        energy      = energy + nr_fused(-(x[count - i] * x[count - i]), x[-i], x[-i]);
        energies[i] = energy >= 0.0f ? energy : 0;
    }
    best_energy = energies[start];
    first_gain  = normalise(best_product, best_energy, energies[0]);
    gain        = first_gain;

    for (k = 2; k <= 15; k++)
    {
        int   candidate = (2 * start + k) / (2 * k);
        int   distance  = candidate - previous;
        int   second;
        float product;
        float value;
        float bonus;
        float threshold;

        if (candidate < min_period)
            break;
        if (k == 2)
            second = candidate + start > max_period ? start : start + candidate;
        else
            second = (2 * second_check[k] * start + k) / (2 * k);
        product = inner_product(x, x - second, count) + inner_product(x, x - candidate, count);
        product *= 0.5f;
        energy = (energies[second] + energies[candidate]) * 0.5f;
        value  = normalise(product, energy, energies[0]);

        if (distance >= -1 && distance <= 1)
            bonus = previous_gain;
        else if (distance >= -2 && distance <= 2 && 5 * k * k < start)
            bonus = previous_gain * 0.5f;
        else
            bonus = 0;
        if (candidate < 3 * min_period)
        {
            threshold = first_gain * 0.85f - bonus;
            if (threshold < 0.4f)
                threshold = 0.4f;
        }
        else
        {
            threshold = first_gain * 0.7f - bonus;
            if (threshold < 0.3f)
                threshold = 0.3f;
        }
        if (value > threshold)
        {
            best_product = product;
            best_energy  = energy;
            best         = candidate;
            gain         = value;
        }
    }
    if (best_product < 0.0f)
        best_product = 0;
    result = best_energy <= best_product ? 1.0f : best_product / (best_energy + 1.0f);
    for (k = 0; k < 3; k++)
        around[k] = inner_product(x, x - (best + k - 1), count);
    if (result > gain)
        result = gain;
    *period = 2 * best + refine(around[0], around[1], around[2]);
    if (*period < lowest)
        *period = lowest;
    return result;
}
