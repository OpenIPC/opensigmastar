#ifndef AUDIO_VAD_H
#define AUDIO_VAD_H

#include "audio_mcra2.h"

enum vad_state {
	VAD_SPEECH,
	VAD_SILENCE,
};

enum vad_mode {
	VAD_ENERGY,
	VAD_STATISTIC,
};

struct vad_config {
	int sample_rate;
	int frame;
	int bins;
	float threshold;
	int mode;
	int to_speech;
	int to_silence;
};

/* Voice detector: frame energy, or likelihood ratio of a hidden Markov model with two states */
struct vad {
	int sample_rate;
	int frame;
	int bins;
	float snr_max;
	float snr_min;
	float a01;
	float a00;
	float a10;
	float a11;
	float b01;
	float b10;
	float smooth;
	float gamma;
	float mean;
	float *v;
	float *ratio;
	float *likelihood;
	float *weight;
	float *weighted_snr;
	float *post_snr;
	float *prior_snr;
	float threshold;
	int result;
	int mode;
	int to_speech;
	int to_silence;
	int silent_frames;
	int speech_frames;
	enum vad_state state;
	struct mcra2 *noise;
};

#pragma GCC visibility push(hidden)

struct vad *vad_init(const struct vad_config *config);
void vad_run(struct vad *vad, const float *spectrum, float energy);
void vad_free(struct vad *vad);

#pragma GCC visibility pop

#endif
