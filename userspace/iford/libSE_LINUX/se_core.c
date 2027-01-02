#include <math.h>
#include <string.h>

#include "algo_log.h"
#include "se.h"

#define SMALLEST 1e-12
#define FULL_SCALE_SQUARE 1073741824.0f

int se_debug;

static void normalize(struct se *s, short *data, int count)
{
	float energy = 0.0f;
	float level;
	int i;

	if (!s->level)
		return;
	for (i = 0; i < count; i++)
		energy += (float)data[i] * (float)data[i];
	level = 10.0 * log10(energy / (count * FULL_SCALE_SQUARE));
	if (se_debug > 2)
		ALGO_LOG("DEBUG", 143, "rms:%f, vad threshold:%f\n", level, s->level_threshold);
	if (level < s->level_threshold)
		return;
	if (s->level_mode) {
		se_level_run(s->leveller, data, count);
		return;
	}
	for (i = 0; i < count; i++)
		data[i] = data[i] * s->level_gain;
}

static float square(const float *a)
{
	return a[0] * a[0] + a[1] * a[1];
}

/* Logarithmic spectrum, scaled to mean 0 and deviation 1 over time */
static void extract_feature(struct se *s)
{
	float keep = s->frame < s->start_frames ? s->start_smooth : s->smooth;
	int k;

	for (k = 0; k < SE_BINS; k++) {
		s->power[k] = square(&s->spectrum[2 * k]);
		s->power[k] = s->power[k] > SMALLEST ? s->power[k] : SMALLEST;
		s->feature[k] = log(s->power[k]);
	}
	if (s->frame == 1) {
		for (k = 0; k < SE_BINS; k++) {
			s->mean[k] = s->feature[k];
			s->mean_square[k] = s->feature[k] * s->feature[k];
		}
	}
	for (k = 0; k < SE_BINS; k++) {
		s->mean[k] = s->mean[k] * keep + (1.0f - keep) * s->feature[k];
		s->mean_square[k] = s->mean_square[k] * keep + (1.0f - keep) * (s->feature[k] * s->feature[k]);
		s->deviation[k] = s->mean_square[k] - s->mean[k] * s->mean[k];
		s->deviation[k] = s->deviation[k] > SMALLEST ? s->deviation[k] : SMALLEST;
		s->deviation[k] = sqrt(s->deviation[k]);
		s->normal[k] = (s->feature[k] - s->mean[k]) / s->deviation[k];
	}
}

static void apply_gain(struct se *s, const float *gain)
{
	int k;

	for (k = 0; k < SE_BINS; k++) {
		s->spectrum[2 * k] *= gain[k];
		s->spectrum[2 * k + 1] *= gain[k];
	}
}

static void run_network(struct se *s)
{
	float gain[SE_BINS] = { 0 };
	int k;

	se_rnn_run(s->rnn, gain, s->normal);
	for (k = 0; k < SE_BINS; k++)
		gain[k] = s->rnn->lowest_gain < gain[k] ? gain[k] : s->rnn->lowest_gain;
	apply_gain(s, gain);
}

static void reduce_rest(struct se *s)
{
	float gain[SE_BINS] = { 0 };
	float power[SE_BINS];
	int k;

	for (k = 0; k < SE_BINS; k++)
		power[k] = square(&s->spectrum[2 * k]);
	se_denoise_run(s->denoise, power, gain);
	apply_gain(s, gain);
}

void se_process(struct se *s, short *data)
{
	float *weight = s->fft->weight;
	int i;

	if (!s->level_position)
		normalize(s, data, SE_FRAME);
	memcpy(s->analysis, s->analysis + SE_FRAME, SE_FRAME * sizeof(float));
	for (i = 0; i < SE_FRAME; i++)
		s->analysis[SE_FRAME + i] = data[i] / 32768.0f;
	memcpy(s->fft_in, s->analysis, sizeof(s->fft_in));
	fft_run(s->fft, s->fft_in, s->spectrum, FFT_FORWARD);
	extract_feature(s);
	run_network(s);
	reduce_rest(s);
	fft_run(s->fft, s->spectrum, s->fft_in, FFT_BACKWARD);
	for (i = 0; i < SE_FFT; i++)
		s->synthesis[i] += s->fft_in[i];
	for (i = 0; i < SE_FRAME; i++) {
		s->out[i] = s->synthesis[i] / (weight[i] + SMALLEST);
		data[i] = s->out[i] * 32767.0f;
	}
	if (s->level_position == 1)
		normalize(s, data, SE_FRAME);
	if (s->frame == 1)
		memset(data, 0, SE_FRAME * sizeof(*data));
	memcpy(s->synthesis, s->synthesis + SE_FRAME, SE_FRAME * sizeof(float));
	memset(s->synthesis + SE_FRAME, 0, SE_FRAME * sizeof(float));
	memcpy(weight, weight + SE_FRAME, SE_FRAME * sizeof(float));
	memset(weight + SE_FRAME, 0, SE_FRAME * sizeof(float));
	if (s->frame < 100)
		s->frame++;
}
