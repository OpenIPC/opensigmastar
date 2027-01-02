#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "AudioVADProcess.h"
#include "algo_log.h"
#include "audio_fft.h"
#include "audio_vad.h"

#define ENERGY_MIN 10.0f

struct vad100 {
	int sample_rate;
	int bits;
	int frame;
	int fft_length;
	int bins;
	float *in;
	float *out;
	float *spectrum;
	int mode;
	float threshold;
	struct vad *vad;
	struct fft *fft;
};

void IaaVad_GetLibVersion(void)
{
	printf("Sigmastar %s Algorithm Library Debug Version: %s-%s-%s, v%s\n", "VAD", "2023", "08", "03", "2.0.2");
}

int IaaVad_GetBufferSize(void)
{
	return sizeof(struct vad100);
}

VAD_HANDLE IaaVad_Init(char *workBufAddress, AudioVadInit_t *vadInit)
{
	struct vad100 *v = (struct vad100 *)workBufAddress;

	if (!workBufAddress || !vadInit) {
		ALGO_ERR(50, "The WorkBuf is NULL\n\n");
		return NULL;
	}
	memset(v, 0, sizeof(*v));
	v->sample_rate = vadInit->sampleRate;
	v->bits = vadInit->bitWidth;
	v->frame = vadInit->frameLen;
	v->fft_length = pow(2, ceil(log(v->frame * 2) / log(2)));
	v->bins = (v->fft_length >> 1) + 1;
	return v;
}

int IaaVad_GetConfig(VAD_HANDLE handle)
{
	struct vad100 *v = handle;

	if (!v) {
		ALGO_ERR(74, "The handle is NULL\n\n");
		return ALGO_VAD_RET_INVALID_HANDLE;
	}
	printf("========================================================================\n");
	IaaVad_GetLibVersion();
	printf("%s Parameters:\n", "VAD");
	printf("\tSample Rate: %d\n", v->sample_rate);
	printf("\tBit width: %d\n", v->bits);
	printf("\tFrame Length: %d\n", v->frame);
	printf("\tVad Mode: %d\n", v->mode);
	printf("\tVad Threshold: %f\n", v->threshold);
	printf("\tRun Mode: ARM_NEON_MODE\n");
	printf("========================================================================\n");
	return ALGO_VAD_RET_SUCCESS;
}

int IaaVad_SetConfig(VAD_HANDLE handle, AudioVadConfig_t *vadConfig)
{
	struct vad100 *v = handle;
	struct vad_config config;
	struct fft_config fft;

	if (!v) {
		ALGO_ERR(109, "The handle is NULL\n\n");
		return ALGO_VAD_RET_INVALID_HANDLE;
	}
	if (v->bits != 16) {
		ALGO_ERR(122, "Invalid bit width\n\n");
		return ALGO_VAD_RET_INVALID_BITWIDTH;
	}
	if (vadConfig->vadMode != VAD_ENERGY && vadConfig->vadMode != VAD_STATISTIC) {
		ALGO_ERR(128, "Invalid vad mode\n\n");
		return ALGO_VAD_RET_INVALID_MODE;
	}
	v->mode = vadConfig->vadMode;
	if (v->mode == VAD_ENERGY) {
		if (vadConfig->vadThreshold > 0 || vadConfig->vadThreshold < -100) {
			ALGO_ERR(137, "Invalid vad threshold\n\n");
			return ALGO_VAD_RET_INVALID_THRESHOLD;
		}
	} else if (vadConfig->vadThreshold < 0 || vadConfig->vadThreshold > 1) {
		ALGO_ERR(144, "Invalid vad threshold\n\n");
		return ALGO_VAD_RET_INVALID_THRESHOLD;
	}
	v->threshold = vadConfig->vadThreshold;
	config.sample_rate = v->sample_rate;
	config.frame = v->frame;
	config.bins = v->bins;
	config.threshold = v->threshold;
	config.mode = v->mode;
	config.to_speech = 3;
	config.to_silence = 5;
	v->vad = vad_init(&config);
	if (v->mode == VAD_STATISTIC) {
		fft.symmetric = 0;
		fft.length = v->fft_length;
		fft.hop = v->frame;
		fft.window = WINDOW_HAMMING;
		v->fft = fft_init(&fft);
		v->in = calloc(v->fft_length, sizeof(float));
		v->out = calloc(v->fft_length + 2, sizeof(float));
		v->spectrum = calloc(v->bins, sizeof(float));
	}
	return ALGO_VAD_RET_SUCCESS;
}

int IaaVad_GetInputSamples(VAD_HANDLE handle, int *samples)
{
	struct vad100 *v = handle;

	if (!v) {
		ALGO_ERR(182, "The handle is NULL\n\n");
		return ALGO_VAD_RET_INVALID_HANDLE;
	}
	*samples = v->frame;
	return ALGO_VAD_RET_SUCCESS;
}

int IaaVad_Run(VAD_HANDLE handle, const short *input, int *vadFlag)
{
	struct vad100 *v = handle;
	float energy = 0.0f;
	int i;

	if (!v) {
		ALGO_ERR(198, "The handle is NULL\n\n");
		return ALGO_VAD_RET_INVALID_HANDLE;
	}
	for (i = 0; i < v->frame; i++)
		energy += (float)input[i] * input[i];
	if (energy < ENERGY_MIN) {
		ALGO_LOG("WARN", 211, "Zero Frame!\n\n");
		return ALGO_VAD_RET_SUCCESS;
	}
	if (v->mode == VAD_STATISTIC) {
		memset(v->in, 0, v->fft_length * sizeof(float));
		for (i = 0; i < v->frame; i++)
			v->in[i] = input[i] / 32768.0f;
		fft_run(v->fft, v->in, v->out, FFT_FORWARD);
		for (i = 0; i < v->bins; i++)
			v->spectrum[i] = v->out[2 * i] * v->out[2 * i] + v->out[2 * i + 1] * v->out[2 * i + 1];
	}
	vad_run(v->vad, v->spectrum, energy);
	*vadFlag = v->vad->result;
	return ALGO_VAD_RET_SUCCESS;
}

int IaaVad_Free(VAD_HANDLE handle)
{
	struct vad100 *v = handle;

	if (!v) {
		ALGO_ERR(245, "The handle is NULL\n\n");
		return ALGO_VAD_RET_INVALID_HANDLE;
	}
	if (v->mode == VAD_STATISTIC) {
		free(v->in);
		free(v->out);
		free(v->spectrum);
		fft_free(v->fft);
	}
	vad_free(v->vad);
	return ALGO_VAD_RET_SUCCESS;
}
