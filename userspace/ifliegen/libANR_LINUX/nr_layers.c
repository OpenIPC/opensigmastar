/* Copyright (c) 2008-2011 Octasic Inc.
                 2012-2017 Jean-Marc Valin */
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
   A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR
   CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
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

#define WEIGHT_SCALE (1.0f / 256)

static const float tansig[201] = {
    0.000000f, 0.039979f, 0.079830f, 0.119427f, 0.158649f, 0.197375f, 0.235496f, 0.272905f, 0.309507f,
    0.345214f, 0.379949f, 0.413644f, 0.446244f, 0.477700f, 0.507977f, 0.537050f, 0.564900f, 0.591519f,
    0.616909f, 0.641077f, 0.664037f, 0.685809f, 0.706419f, 0.725897f, 0.744277f, 0.761594f, 0.777888f,
    0.793199f, 0.807569f, 0.821040f, 0.833655f, 0.845456f, 0.856485f, 0.866784f, 0.876393f, 0.885352f,
    0.893698f, 0.901468f, 0.908698f, 0.915420f, 0.921669f, 0.927473f, 0.932862f, 0.937863f, 0.942503f,
    0.946806f, 0.950795f, 0.954492f, 0.957917f, 0.961090f, 0.964028f, 0.966747f, 0.969265f, 0.971594f,
    0.973749f, 0.975743f, 0.977587f, 0.979293f, 0.980869f, 0.982327f, 0.983675f, 0.984921f, 0.986072f,
    0.987136f, 0.988119f, 0.989027f, 0.989867f, 0.990642f, 0.991359f, 0.992020f, 0.992631f, 0.993196f,
    0.993718f, 0.994199f, 0.994644f, 0.995055f, 0.995434f, 0.995784f, 0.996108f, 0.996407f, 0.996682f,
    0.996937f, 0.997172f, 0.997389f, 0.997590f, 0.997775f, 0.997946f, 0.998104f, 0.998249f, 0.998384f,
    0.998508f, 0.998623f, 0.998728f, 0.998826f, 0.998916f, 0.999000f, 0.999076f, 0.999147f, 0.999213f,
    0.999273f, 0.999329f, 0.999381f, 0.999428f, 0.999472f, 0.999513f, 0.999550f, 0.999585f, 0.999617f,
    0.999646f, 0.999673f, 0.999699f, 0.999722f, 0.999743f, 0.999763f, 0.999781f, 0.999798f, 0.999813f,
    0.999828f, 0.999841f, 0.999853f, 0.999865f, 0.999875f, 0.999885f, 0.999893f, 0.999902f, 0.999909f,
    0.999916f, 0.999923f, 0.999929f, 0.999934f, 0.999939f, 0.999944f, 0.999948f, 0.999952f, 0.999956f,
    0.999959f, 0.999962f, 0.999965f, 0.999968f, 0.999970f, 0.999973f, 0.999975f, 0.999977f, 0.999978f,
    0.999980f, 0.999982f, 0.999983f, 0.999984f, 0.999986f, 0.999987f, 0.999988f, 0.999989f, 0.999990f,
    0.999990f, 0.999991f, 0.999992f, 0.999992f, 0.999993f, 0.999994f, 0.999994f, 0.999994f, 0.999995f,
    0.999995f, 0.999996f, 0.999996f, 0.999996f, 0.999997f, 0.999997f, 0.999997f, 0.999997f, 0.999997f,
    0.999998f, 0.999998f, 0.999998f, 0.999998f, 0.999998f, 0.999998f, 0.999999f, 0.999999f, 0.999999f,
    0.999999f, 0.999999f, 0.999999f, 0.999999f, 0.999999f, 0.999999f, 0.999999f, 0.999999f, 0.999999f,
    0.999999f, 1.000000f, 1.000000f, 1.000000f, 1.000000f, 1.000000f, 1.000000f, 1.000000f, 1.000000f,
    1.000000f, 1.000000f, 1.000000f
};

static float32x4_t load_weights(const int8_t *weights)
{
    int32x2_t bytes = vld1_dup_s32((const int32_t *)(const void *)weights);

    return vcvtq_f32_s32(vmovl_s16(vget_low_s16(vmovl_s8(vreinterpret_s8_s32(bytes)))));
}

static void accumulate(const int8_t *weights, const float *in, const float *mask, float *out, int inputs, int neurons,
                       int stride)
{
    int i;
    int j;

    for (i = 0; i + 4 <= (neurons & ~7); i += 4)
    {
        float32x4_t sums = vld1q_f32(out + i);

        for (j = 0; j < inputs; j++)
        {
            float32x4_t value = vld1q_dup_f32(in + j);

            if (mask)
                value = vdupq_n_f32(in[j] * mask[j]);
            sums = vmlaq_f32(sums, load_weights(weights + j * stride + i), value);
        }
        vst1q_f32(out + i, sums);
    }
    for (; i < neurons; i++)
        for (j = 0; j < inputs; j++)
            out[i] = nr_fused(out[i], (float)weights[j * stride + i], in[j]);
}

static void scale_bias(const int8_t *bias, float *data, int neurons)
{
    int i;

    for (i = 0; i + 4 <= (neurons & ~7); i += 4)
        vst1q_f32(data + i, vmulq_n_f32(vaddq_f32(vld1q_f32(data + i), load_weights(bias + i)), WEIGHT_SCALE));
    for (; i < neurons; i++)
        data[i] = ((float)bias[i] + data[i]) * WEIGHT_SCALE;
}

static float tansig_approximate(float x)
{
    float sign = 1.0f;
    float y;
    int   i;

    if (x >= 8.0f)
        return 1.0f;
    if (x <= -8.0f)
        return -1.0f;
    if (x != x)
        return 0;
    if (x < 0.0f)
    {
        x    = -x;
        sign = -1.0f;
    }
    i = (int)nr_fused(0.5f, x, 25.0f);
    x = nr_fused(x, -(float)i, 0.04f);
    y = tansig[i];
    return nr_fused(y, x * nr_fused(1.0f, -y, y), nr_fused(1.0f, -x, y)) * sign;
}

static float sigmoid_approximate(float x)
{
    return (float)(0.5 + (double)tansig_approximate(x * 0.5f) * 0.5);
}

static float32x4_t divide(float32x4_t a, float32x4_t b)
{
    float32x4_t estimate = vrecpeq_f32(b);

    return vmulq_f32(vmulq_f32(a, estimate), vrecpsq_f32(b, estimate));
}

static float32x4_t hyperbolic_tangent(float32x4_t x)
{
    static const float numerator[]   = {-2.7607684e-16f, 2.000188e-13f,   -8.604672e-11f, 5.1222973e-08f,
                                        1.48572235e-05f, 0.00063726195f, 0.0048935246f};
    static const float denominator[] = {1.1982584e-06f, 0.00011853471f, 0.0022684347f, 0.004893525f};
    float32x4_t        size          = vabsq_f32(x);
    float32x4_t        limit         = vdupq_n_f32(9.0f);
    float32x4_t        y             = vbslq_f32(audio_greater_equal(limit, size), size, limit);
    float32x4_t        square        = vmulq_f32(y, y);
    float32x4_t        p             = vdupq_n_f32(numerator[0]);
    float32x4_t        q             = vdupq_n_f32(denominator[0]);
    unsigned int       i;

    for (i = 1; i < sizeof(numerator) / sizeof(*numerator); i++)
        p = vmlaq_f32(vdupq_n_f32(numerator[i]), p, square);
    for (i = 1; i < sizeof(denominator) / sizeof(*denominator); i++)
        q = vmlaq_f32(vdupq_n_f32(denominator[i]), q, square);
    y = vmulq_f32(divide(p, q), y);
    y = vbslq_f32(vdupq_n_u32(0x80000000), x, y);
    return vbslq_f32(audio_greater_equal(size, vdupq_n_f32(0.0001f)), y, x);
}

static void apply_tanh(float *data, int count)
{
    int i;

    for (i = 0; i < count; i += 4)
        vst1q_f32(data + i, hyperbolic_tangent(vld1q_f32(data + i)));
}

static float32x4_t sigmoid(float32x4_t x)
{
    static const float series[] = {0.00019875691f, 0.0013981999f, 0.008333452f, 0.041665796f, 0.16666666f, 0.5f};
    const float32x4_t  one      = vdupq_n_f32(1.0f);
    const float32x4_t  high     = vdupq_n_f32(88.37626f);
    float32x4_t        value    = vmaxq_f32(vminq_f32(audio_negate(x), high), audio_negate(high));
    float32x4_t        scaled   = vmlaq_f32(vdupq_n_f32(0.5f), value, vdupq_n_f32(1.442695f));
    float32x4_t        whole    = vcvtq_f32_s32(vcvtq_s32_f32(scaled));
    float32x4_t        power;
    float32x4_t        sum = vdupq_n_f32(series[0]);
    unsigned int       i;

    whole = vsubq_f32(whole, audio_mask(one, audio_greater(whole, scaled)));
    power = vreinterpretq_f32_s32(vshlq_n_s32(vaddq_s32(vcvtq_s32_f32(whole), vdupq_n_s32(127)), 23));
    value = vfmsq_f32(value, whole, vdupq_n_f32(0.6931472f));
    for (i = 1; i < sizeof(series) / sizeof(*series); i++)
        sum = vmlaq_f32(vdupq_n_f32(series[i]), sum, value);
    sum = vmlaq_f32(value, sum, vmulq_f32(value, value));
    sum   = vfmaq_f32(one, vaddq_f32(one, sum), power);
    power = vrecpeq_f32(sum);
    return vmulq_f32(power, vrecpsq_f32(sum, power));
}

static void apply_sigmoid(float *data, int count)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(data + i, sigmoid(vld1q_f32(data + i)));
    for (; i < count; i++)
        data[i] = sigmoid_approximate(data[i]);
}

static void run_dense(const struct nr_dense *layer, const float *in, float *out)
{
    memset(out, 0, layer->neurons * sizeof(*out));
    accumulate(layer->weights, in, NULL, out, layer->inputs, layer->neurons, layer->neurons);
    scale_bias(layer->bias, out, layer->neurons);
}

static void run_gru(const struct nr_gru *layer, struct nr_layers *layers, const float *in, float *state)
{
    int neurons = layer->neurons;
    int stride  = 3 * neurons;
    int i;

    memset(layers->update, 0, sizeof(layers->update));
    memset(layers->reset, 0, sizeof(layers->reset));
    memset(layers->candidate, 0, sizeof(layers->candidate));
    accumulate(layer->weights, in, NULL, layers->update, layer->inputs, neurons, stride);
    accumulate(layer->recurrent, state, NULL, layers->update, neurons, neurons, stride);
    scale_bias(layer->bias, layers->update, neurons);
    apply_sigmoid(layers->update, neurons);

    accumulate(layer->weights + neurons, in, NULL, layers->reset, layer->inputs, neurons, stride);
    accumulate(layer->recurrent + neurons, state, NULL, layers->reset, neurons, neurons, stride);
    scale_bias(layer->bias + neurons, layers->reset, neurons);
    apply_sigmoid(layers->reset, neurons);

    accumulate(layer->recurrent + 2 * neurons, state, layers->reset, layers->candidate, neurons, neurons, stride);
    accumulate(layer->weights + 2 * neurons, in, NULL, layers->candidate, layer->inputs, neurons, stride);
    scale_bias(layer->bias + 2 * neurons, layers->candidate, neurons);
    apply_tanh(layers->candidate, neurons);

    for (i = 0; i < neurons; i += 4)
    {
        float32x4_t update    = vld1q_f32(layers->update + i);
        float32x4_t candidate = vld1q_f32(layers->candidate + i);
        float32x4_t rest      = vsubq_f32(vdupq_n_f32(1.0f), update);
        float32x4_t value     = vfmaq_f32(vmulq_f32(rest, candidate), update, vld1q_f32(state + i));

        vst1q_f32(layers->candidate + i, value);
        vst1q_f32(state + i, value);
    }
}

void nr_layers_run(struct nr_layers *layers, const float *features)
{
    float noise_input[NN_NOISE_INPUTS];
    float denoise_input[NN_DENOISE_INPUTS];

    run_dense(&nr_model.input_dense, features, layers->dense);
    apply_tanh(layers->dense, NN_DENSE);
    run_gru(&nr_model.vad_gru, layers, layers->dense, layers->vad);

    memcpy(noise_input, layers->dense, sizeof(layers->dense));
    memcpy(noise_input + NN_DENSE, layers->vad, sizeof(layers->vad));
    memcpy(noise_input + NN_DENSE + NN_VAD, features, NN_FEATURES * sizeof(*features));
    run_gru(&nr_model.noise_gru, layers, noise_input, layers->noise);

    memcpy(denoise_input, layers->vad, sizeof(layers->vad));
    memcpy(denoise_input + NN_VAD, layers->noise, sizeof(layers->noise));
    memcpy(denoise_input + NN_VAD + NN_NOISE, features, NN_FEATURES * sizeof(*features));
    run_gru(&nr_model.denoise_gru, layers, denoise_input, layers->denoise);

    run_dense(&nr_model.denoise_output, layers->denoise, layers->gains);
    apply_sigmoid(layers->gains, NN_BANDS);
}
