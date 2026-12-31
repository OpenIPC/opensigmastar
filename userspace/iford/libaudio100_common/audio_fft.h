#ifndef AUDIO_FFT_H
#define AUDIO_FFT_H

#include "NE10_fft_float32.h"

enum fft_mode {
	FFT_FORWARD = 1,
	FFT_BACKWARD = -1,
};

enum fft_window {
	WINDOW_POVEY,
	WINDOW_HAMMING,
	WINDOW_HANNING,
	WINDOW_RECTANGLE,
};

struct fft_config {
	int symmetric;
	int length;
	int hop;
	enum fft_window window;
};

struct fft {
	ne10_fft_r2c_cfg_float32_t cfg;
	float *window;
	float *window_square;
	float *weight;
	int length;
	int hop;
	int ready;
};

#pragma GCC visibility push(hidden)

struct fft *fft_init(const struct fft_config *config);
void fft_run(struct fft *fft, float *in, float *out, enum fft_mode mode);
void fft_free(struct fft *fft);

#pragma GCC visibility pop

#endif
