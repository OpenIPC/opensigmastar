#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio_vad.h"

#define FULL_SCALE_POWER 1073741824.0f

struct vad *vad_init(const struct vad_config *config)
{
	struct mcra2_config noise;
	struct vad *vad;
	int i;

	if (!config) {
		printf("vadInit is NULL\n");
		return NULL;
	}
	vad = malloc(sizeof(*vad));
	vad->sample_rate = config->sample_rate;
	vad->frame = config->frame;
	vad->bins = config->bins;
	vad->threshold = config->threshold;
	vad->mode = config->mode;
	vad->to_speech = config->to_speech;
	vad->to_silence = config->to_silence;
	vad->result = 0;
	vad->silent_frames = 0;
	vad->speech_frames = 0;
	vad->state = VAD_SILENCE;
	if (vad->mode == VAD_STATISTIC) {
		vad->snr_max = 1000.0f;
		vad->snr_min = 0.001f;
		vad->a01 = vad->frame / (vad->sample_rate * 0.05);
		vad->a00 = 1 - vad->a01;
		vad->a10 = vad->frame / (vad->sample_rate * 0.1);
		vad->a11 = 1 - vad->a10;
		vad->b01 = vad->a01 / vad->a00;
		vad->b10 = vad->a11 - vad->a10 * vad->b01;
		vad->smooth = 0.99f;
		vad->gamma = 0.0f;
		vad->weight = calloc(vad->bins, sizeof(float));
		vad->v = calloc(vad->bins, sizeof(float));
		vad->ratio = calloc(vad->bins, sizeof(float));
		vad->likelihood = calloc(vad->bins, sizeof(float));
		vad->weighted_snr = calloc(vad->bins, sizeof(float));
		vad->post_snr = calloc(vad->bins, sizeof(float));
		vad->prior_snr = calloc(vad->bins, sizeof(float));
		for (i = 0; i < vad->bins; i++)
			vad->weighted_snr[i] = 1.0f;
		noise.sample_rate = vad->sample_rate;
		noise.bins = vad->bins;
		vad->noise = mcra2_init(&noise);
	}
	return vad;
}

void vad_run(struct vad *vad, const float *spectrum, float energy)
{
	int speech;
	int i;

	if (!vad) {
		printf("Vad handle is NULL\n");
		return;
	}
	if (vad->mode == VAD_STATISTIC) {
		mcra2_run(vad->noise, spectrum);
		vad->mean = 0.0f;
		for (i = 0; i < vad->bins; i++) {
			vad->post_snr[i] = vad->noise->spectrum[i] / vad->noise->noise[i];
			vad->post_snr[i] = vad->post_snr[i] < vad->snr_max ? vad->post_snr[i] : vad->snr_max;
			vad->post_snr[i] = vad->post_snr[i] > vad->snr_min ? vad->post_snr[i] : vad->snr_min;
			vad->likelihood[i] = vad->post_snr[i] - 1;
			vad->prior_snr[i] = vad->smooth * vad->post_snr[i] + (1 - vad->smooth) * vad->likelihood[i];
			vad->v[i] = 0.1 * vad->prior_snr[i] * vad->post_snr[i];
			vad->v[i] = 2 * (vad->v[i] / (1 + vad->prior_snr[i]));
			vad->ratio[i] = log(1 + vad->prior_snr[i]);
			vad->ratio[i] = vad->v[i] - vad->ratio[i];
			vad->weight[i] = 0.886226925452758 * sqrt(vad->v[i]) / vad->post_snr[i] * exp(-vad->v[i] / 2) *
					 ((1 + vad->v[i]) * j0(vad->v[i] / 2) + vad->v[i] * j1(vad->v[i] / 2));
			vad->weighted_snr[i] = vad->weight[i] * vad->post_snr[i];
			vad->weighted_snr[i] = vad->weight[i] * vad->weighted_snr[i];
			vad->mean += vad->ratio[i];
		}
		vad->mean /= vad->bins;
		vad->gamma = log(vad->a10 / vad->a01) + vad->mean +
			     log(vad->b10 / (vad->a10 + vad->a00 * exp(-vad->gamma)) + vad->b01);
		speech = vad->threshold < (float)(1 / (1 + exp(-vad->gamma)));
	} else {
		speech = vad->threshold < (float)(10 * log10(energy / (vad->frame * FULL_SCALE_POWER)));
	}
	if (speech) {
		if (vad->state == VAD_SPEECH) {
			vad->silent_frames = 0;
		} else if (vad->state == VAD_SILENCE) {
			vad->speech_frames++;
			if (vad->speech_frames >= vad->to_speech) {
				vad->state = VAD_SPEECH;
				vad->silent_frames = 0;
			}
		}
	} else {
		if (vad->state == VAD_SPEECH) {
			vad->silent_frames++;
			if (vad->silent_frames >= vad->to_silence) {
				vad->state = VAD_SILENCE;
				vad->speech_frames = 0;
			}
		} else if (vad->state == VAD_SILENCE) {
			vad->speech_frames = 0;
		}
	}
	vad->result = vad->state == VAD_SPEECH;
}

void vad_free(struct vad *vad)
{
	if (!vad) {
		printf("Vad handle is NULL\n");
		return;
	}
	if (vad->mode == VAD_STATISTIC) {
		free(vad->weight);
		free(vad->v);
		free(vad->ratio);
		free(vad->likelihood);
		free(vad->weighted_snr);
		free(vad->post_snr);
		free(vad->prior_snr);
		mcra2_free(vad->noise);
	}
	free(vad);
}
