#ifndef SE_H
#define SE_H

#include "AudioSeProcess.h"
#include "audio_fft.h"

#define SE_FFT 256
#define SE_FRAME 128
#define SE_BINS (SE_FFT / 2 + 1)
#define SE_LEVEL_HISTORY 400

struct se_level;
struct se_denoise;
struct se_model;

struct se_rnn {
	float lowest_gain;
	int noise_type;
	const struct se_model *model;
	float *state[3];
};

struct se {
	int sample_rate;
	int bits;
	int channels;
	int intensity;
	int noise_type;
	unsigned long long frame;
	float start_frames;
	float start_smooth;
	float smooth;
	int level;
	int level_smooth;
	int level_mode;
	int level_position;
	float level_threshold;
	float level_gain;
	struct se_level *leveller;
	struct fft *fft;
	struct se_rnn *rnn;
	struct se_denoise *denoise;
	float out[SE_FFT];
	float analysis[SE_FFT];
	float synthesis[SE_FFT];
	float fft_in[SE_FFT];
	float spectrum[SE_BINS * 2];
	float power[SE_BINS];
	float feature[SE_BINS];
	float normal[SE_BINS];
	float mean[SE_BINS];
	float deviation[SE_BINS];
	float mean_square[SE_BINS];
};

#pragma GCC visibility push(hidden)

extern int se_debug;

void se_process(struct se *s, short *data);

struct se_level *se_level_init(int target, int smooth);
void se_level_run(struct se_level *l, short *data, int count);
void se_level_free(struct se_level *l);

struct se_denoise *se_denoise_init(int sample_rate, int fft_length, int intensity);
void se_denoise_run(struct se_denoise *d, const float *power, float *gain);
void se_denoise_free(struct se_denoise *d);

struct se_rnn *se_rnn_init(int sample_rate);
void se_rnn_run(struct se_rnn *r, float *gain, const float *feature);
void se_rnn_free(struct se_rnn *r);

#pragma GCC visibility pop

#endif
