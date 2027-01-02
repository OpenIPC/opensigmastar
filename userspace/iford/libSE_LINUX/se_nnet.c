/* Copyright (c) 2018 Mozilla
                 2008-2011 Octasic Inc.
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
#include <stdlib.h>
#include <string.h>

#include "se.h"
#include "se_nnet.h"

#define MAX_NEURONS 256

static const float tansig_table[201] = {
	0.000000f, 0.039979f, 0.079830f, 0.119427f, 0.158649f,
	0.197375f, 0.235496f, 0.272905f, 0.309507f, 0.345214f,
	0.379949f, 0.413644f, 0.446244f, 0.477700f, 0.507977f,
	0.537050f, 0.564900f, 0.591519f, 0.616909f, 0.641077f,
	0.664037f, 0.685809f, 0.706419f, 0.725897f, 0.744277f,
	0.761594f, 0.777888f, 0.793199f, 0.807569f, 0.821040f,
	0.833655f, 0.845456f, 0.856485f, 0.866784f, 0.876393f,
	0.885352f, 0.893698f, 0.901468f, 0.908698f, 0.915420f,
	0.921669f, 0.927473f, 0.932862f, 0.937863f, 0.942503f,
	0.946806f, 0.950795f, 0.954492f, 0.957917f, 0.961090f,
	0.964028f, 0.966747f, 0.969265f, 0.971594f, 0.973749f,
	0.975743f, 0.977587f, 0.979293f, 0.980869f, 0.982327f,
	0.983675f, 0.984921f, 0.986072f, 0.987136f, 0.988119f,
	0.989027f, 0.989867f, 0.990642f, 0.991359f, 0.992020f,
	0.992631f, 0.993196f, 0.993718f, 0.994199f, 0.994644f,
	0.995055f, 0.995434f, 0.995784f, 0.996108f, 0.996407f,
	0.996682f, 0.996937f, 0.997172f, 0.997389f, 0.997590f,
	0.997775f, 0.997946f, 0.998104f, 0.998249f, 0.998384f,
	0.998508f, 0.998623f, 0.998728f, 0.998826f, 0.998916f,
	0.999000f, 0.999076f, 0.999147f, 0.999213f, 0.999273f,
	0.999329f, 0.999381f, 0.999428f, 0.999472f, 0.999513f,
	0.999550f, 0.999585f, 0.999617f, 0.999646f, 0.999673f,
	0.999699f, 0.999722f, 0.999743f, 0.999763f, 0.999781f,
	0.999798f, 0.999813f, 0.999828f, 0.999841f, 0.999853f,
	0.999865f, 0.999875f, 0.999885f, 0.999893f, 0.999902f,
	0.999909f, 0.999916f, 0.999923f, 0.999929f, 0.999934f,
	0.999939f, 0.999944f, 0.999948f, 0.999952f, 0.999956f,
	0.999959f, 0.999962f, 0.999965f, 0.999968f, 0.999970f,
	0.999973f, 0.999975f, 0.999977f, 0.999978f, 0.999980f,
	0.999982f, 0.999983f, 0.999984f, 0.999986f, 0.999987f,
	0.999988f, 0.999989f, 0.999990f, 0.999990f, 0.999991f,
	0.999992f, 0.999992f, 0.999993f, 0.999994f, 0.999994f,
	0.999994f, 0.999995f, 0.999995f, 0.999996f, 0.999996f,
	0.999996f, 0.999997f, 0.999997f, 0.999997f, 0.999997f,
	0.999997f, 0.999998f, 0.999998f, 0.999998f, 0.999998f,
	0.999998f, 0.999998f, 0.999999f, 0.999999f, 0.999999f,
	0.999999f, 0.999999f, 0.999999f, 0.999999f, 0.999999f,
	0.999999f, 0.999999f, 0.999999f, 0.999999f, 0.999999f,
	1.000000f, 1.000000f, 1.000000f, 1.000000f, 1.000000f,
	1.000000f, 1.000000f, 1.000000f, 1.000000f, 1.000000f,
	1.000000f,
};

static float tansig_approx(float x)
{
	float sign = 1.0f;
	float dy;
	float y;
	int i;

	if (x < 0.0f) {
		x = -x;
		sign = -1.0f;
	}
	i = (int)floorf(0.5f + 25.0f * x);
	i = i > 200 ? 200 : i;
	i = i < 0 ? 0 : i;
	x -= 0.04f * i;
	y = tansig_table[i];
	dy = 1.0f - y * y;
	y = y + x * dy * (1.0f - y * x);
	return sign * y;
}

static void activate(float *data, int n, enum se_activation activation)
{
	int i;

	for (i = 0; i < n; i++) {
		if (activation == ACTIVATION_SIGMOID)
			data[i] = 0.5f + 0.5f * tansig_approx(0.5f * data[i]);
		else if (activation == ACTIVATION_TANH)
			data[i] = tansig_approx(data[i]);
		else if (activation == ACTIVATION_RELU)
			data[i] = data[i] < 0.0f ? 0.0f : data[i];
	}
}

/* out += weights * x, one column of weights per input */
static void sgemv_accum(float *out, const float *weights, int rows, int cols, int stride, const float *x)
{
	int i;
	int j;
	int k;

	if (rows % 16) {
		for (i = 0; i < rows; i++)
			for (j = 0; j < cols; j++)
				out[i] += weights[j * stride + i] * x[j];
		return;
	}
	for (i = 0; i < rows; i += 16) {
		float32x4_t y[4];

		for (k = 0; k < 4; k++)
			y[k] = vld1q_f32(out + i + 4 * k);
		for (j = 0; j < cols; j++)
			for (k = 0; k < 4; k++)
				y[k] = vmlaq_n_f32(y[k], vld1q_f32(weights + j * stride + i + 4 * k), x[j]);
		for (k = 0; k < 4; k++)
			vst1q_f32(out + i + 4 * k, y[k]);
	}
}

static void compute_dense(const struct se_dense *d, float *out, const float *in)
{
	memcpy(out, d->bias, d->neurons * sizeof(*out));
	sgemv_accum(out, d->weights, d->neurons, d->inputs, d->neurons, in);
	activate(out, d->neurons, d->activation);
}

static void add_bias(float *out, const struct se_gru *g, int gate)
{
	int i;

	for (i = 0; i < g->neurons; i++)
		out[i] = g->bias[gate * g->neurons + i] + g->bias[(3 + gate) * g->neurons + i];
}

static void compute_gru(const struct se_gru *g, float *state, const float *in)
{
	float reset_state[MAX_NEURONS];
	float update[MAX_NEURONS];
	float reset[MAX_NEURONS];
	float out[MAX_NEURONS];
	int n = g->neurons;
	int stride = 3 * n;
	int i;

	add_bias(update, g, 0);
	sgemv_accum(update, g->weights, n, g->inputs, stride, in);
	sgemv_accum(update, g->recurrent, n, n, stride, state);
	activate(update, n, ACTIVATION_SIGMOID);

	add_bias(reset, g, 1);
	sgemv_accum(reset, g->weights + n, n, g->inputs, stride, in);
	sgemv_accum(reset, g->recurrent + n, n, n, stride, state);
	activate(reset, n, ACTIVATION_SIGMOID);

	memcpy(reset_state, g->bias + 5 * n, n * sizeof(*reset_state));
	sgemv_accum(reset_state, g->recurrent + 2 * n, n, n, stride, state);
	for (i = 0; i < n; i++)
		out[i] = g->bias[2 * n + i] + reset_state[i] * reset[i];
	sgemv_accum(out, g->weights + 2 * n, n, g->inputs, stride, in);
	activate(out, n, g->activation);
	for (i = 0; i < n; i++)
		state[i] = update[i] * state[i] + (1.0f - update[i]) * out[i];
}

struct se_rnn *se_rnn_init(int sample_rate)
{
	struct se_rnn *r = calloc(1, sizeof(*r));
	int i;

	if (!r)
		return NULL;
	r->model = sample_rate == 16000 ? &se_model_16k : &se_model_8k;
	for (i = 0; i < 3; i++)
		r->state[i] = calloc(r->model->gru[i].neurons, sizeof(float));
	return r;
}

void se_rnn_run(struct se_rnn *r, float *gain, const float *feature)
{
	float in[MAX_NEURONS];
	const float *next = in;
	int i;

	compute_dense(&r->model->in, in, feature);
	for (i = 0; i < 3; i++) {
		compute_gru(&r->model->gru[i], r->state[i], next);
		next = r->state[i];
	}
	compute_dense(&r->model->out, gain, next);
}

void se_rnn_free(struct se_rnn *r)
{
	int i;

	for (i = 0; i < 3; i++)
		free(r->state[i]);
	free(r);
}
