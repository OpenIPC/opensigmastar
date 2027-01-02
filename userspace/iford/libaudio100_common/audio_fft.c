#include <math.h>

#include "algo_log.h"
#include "audio_fft.h"

struct fft *fft_init(const struct fft_config *config)
{
	struct fft *fft;
	int i;

	if (!config) {
		ALGO_ERR(19, "The fftInit is NULL\n\n");
		return NULL;
	}
	fft = malloc(sizeof(*fft));
	fft->length = config->length;
	fft->hop = config->length;
	fft->window = calloc(config->length, sizeof(float));
	fft->window_square = calloc(config->length, sizeof(float));
	fft->weight = calloc(config->length, sizeof(float));
	fft->cfg = ne10_fft_alloc_r2c_float32(config->length);
	fft->ready = 1;
	for (i = 0; i < config->length; i++) {
		switch (config->window) {
		case WINDOW_POVEY:
			fft->window[i] = pow(0.5 - 0.5 * cos(2 * M_PI / (config->length - 1) * i), 0.85);
			break;
		case WINDOW_HAMMING:
			if (config->symmetric)
				fft->window[i] = 0.54 - 0.46 * cos(2 * M_PI * i / (config->length - 1));
			else
				fft->window[i] = 0.54 - 0.46 * cos(2 * M_PI * i / config->length);
			break;
		case WINDOW_HANNING:
			if (config->symmetric)
				fft->window[i] = 0.5 - 0.5 * cos(2 * M_PI * i / (config->length - 1));
			else
				fft->window[i] = 0.5 - 0.5 * cos(2 * M_PI * i / config->length);
			break;
		case WINDOW_RECTANGLE:
			fft->window[i] = 1.0f;
			break;
		default:
			ALGO_ERR(80, "Error window type\n\n");
			break;
		}
		fft->window_square[i] = fft->window[i] * fft->window[i];
	}
	return fft;
}

void fft_run(struct fft *fft, float *in, float *out, enum fft_mode mode)
{
	int i;

	if (!fft) {
		ALGO_ERR(96, "FFT work buffer is NULL\n\n");
		return;
	}
	if (fft->ready != 1) {
		ALGO_ERR(102, "FFT work buffer hasn't been initialized\n\n");
		return;
	}
	if (mode == FFT_FORWARD) {
		for (i = 0; i < fft->length; i++)
			in[i] *= fft->window[i];
		ne10_fft_r2c_1d_float32_neon((ne10_fft_cpx_float32_t *)out, in, fft->cfg);
	} else if (mode == FFT_BACKWARD) {
		ne10_fft_c2r_1d_float32_neon(out, (ne10_fft_cpx_float32_t *)in, fft->cfg);
		for (i = 0; i < fft->length; i++) {
			out[i] *= fft->window[i];
			fft->weight[i] += fft->window_square[i];
		}
	} else {
		ALGO_ERR(140, "FFT mode is invalid\n\n");
	}
}

void fft_free(struct fft *fft)
{
	if (!fft) {
		ALGO_ERR(150, "The handle is NULL\n\n");
		return;
	}
	free(fft->cfg);
	free(fft->window);
	free(fft->window_square);
	free(fft->weight);
	free(fft);
}
