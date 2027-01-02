#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "algo_log.h"
#include "se.h"

#define SE_BUFFER 8576

_Static_assert(sizeof(struct se) <= SE_BUFFER, "the handle lives in the caller's buffer");

void IaaSe_GetLibVersion(void)
{
	printf("Sigmastar %s Algorithm Library Version: %s-%s-%s, v%s, %s\n", "SE", "2023", "12", "12", "2.3.0",
	       "se_8k_16k#6e727");
}

int IaaSe_GetBufferSize(void)
{
	return SE_BUFFER;
}

SE_HANDLE IaaSe_Init(char *workBufAddress, AudioSeInit_t *seInit)
{
	struct se *s = (struct se *)workBufAddress;

	if (!s || !seInit) {
		ALGO_ERR(49, "The workBufAddress or seInit is NULL\n\n");
		return NULL;
	}
	s->sample_rate = seInit->sampleRate;
	s->bits = seInit->bitWidth;
	s->channels = seInit->channel;
	s->rnn = se_rnn_init(s->sample_rate);
	s->leveller = NULL;
	s->denoise = NULL;
	s->fft = NULL;
	if (setenv("ALGO_SE_DEBUG", "0", 0))
		ALGO_ERR(63, "setenv serror\n");
	se_debug = atoi(getenv("ALGO_SE_DEBUG"));
	return s;
}

int IaaSe_GetInputSamples(SE_HANDLE handle, int *samples)
{
	struct se *s = handle;

	if (!s) {
		ALGO_ERR(79, "The handle is NULL\n\n");
		return -1;
	}
	*samples = s->channels * SE_FRAME;
	return ALGO_SE_RET_SUCCESS;
}

static int check_config(const struct se *s, const AudioSeConfig_t *c)
{
	if (s->sample_rate != 8000 && s->sample_rate != 16000) {
		ALGO_ERR(115, "Invalid sample rate: %d\n\n", s->sample_rate);
		return ALGO_SE_RET_INVALID_SAMPLERATE;
	}
	if (s->bits != 16) {
		ALGO_ERR(121, "Invalid bitwidth: %d\n\n", s->bits);
		return ALGO_SE_RET_INVALID_BITWIDTH;
	}
	if ((unsigned int)c->noiseType > 3) {
		ALGO_ERR(133, "Invalid noise type: %d\n\n", c->noiseType);
		return ALGO_SE_RET_INVALID_NOISETYPE;
	}
	if ((unsigned int)c->intensity > 10) {
		ALGO_ERR(139, "Invalid intensity: %d\n\n", c->intensity);
		return ALGO_SE_RET_INVALID_INTENSITY;
	}
	if ((unsigned int)c->normalizePosition > 1) {
		ALGO_ERR(145, "Invalid normalize position: %d\n\n", c->normalizePosition);
		return ALGO_SE_RET_INVALID_NORMALIZE_POS;
	}
	if ((unsigned int)c->normalizeMode > 1) {
		ALGO_ERR(151, "Invalid normalize mode: %d\n\n", c->normalizeMode);
		return ALGO_SE_RET_INVALID_NORMALIZE_MODE;
	}
	if ((unsigned int)c->normalize > (c->normalizeMode ? 32700 : 60)) {
		ALGO_ERR(c->normalizeMode ? 166 : 159, "Invalid normalize: %d\n\n", c->normalize);
		return ALGO_SE_RET_INVALID_NORMALIZE_TARGET;
	}
	if ((unsigned int)c->smooth > 10) {
		ALGO_ERR(179, "Invalid smooth level: %d\n\n", c->smooth);
		return ALGO_SE_RET_INVALID_NORMALIZE_SMOOTH;
	}
	return ALGO_SE_RET_SUCCESS;
}

int IaaSe_SetConfig(SE_HANDLE handle, AudioSeConfig_t *seConfig)
{
	/* For each intensity: the lowest gain of the network and the step of the noise estimator after it */
	static const struct {
		float lowest_gain;
		int denoise;
	} steps[] = {
		{ 1.0f, 0 }, { 0.4f, 1 }, { 0.35f, 1 }, { 0.25f, 2 }, { 0.1f, 3 }, { 0.0f, 4 },
		{ 0.0f, 5 }, { 0.0f, 6 }, { 0.0f, 7 }, { 0.0f, 8 }, { 0.0f, 10 },
	};
	const struct fft_config fft = {
		.length = SE_FFT,
		.hop = SE_FRAME,
		.window = WINDOW_HANNING,
	};
	struct se *s = handle;
	int ret;

	if (!s) {
		ALGO_ERR(107, "The handle is NULL\n\n");
		return ALGO_SE_RET_INVALID_HANDLE;
	}
	ret = check_config(s, seConfig);
	if (ret)
		return ret;
	s->noise_type = seConfig->noiseType;
	s->intensity = seConfig->intensity;
	s->level = seConfig->normalize;
	s->level_smooth = seConfig->smooth;
	s->level_mode = seConfig->normalizeMode;
	s->level_position = seConfig->normalizePosition;
	s->level_threshold = seConfig->normalizeVadThreshold;
	s->level_gain = exp(seConfig->normalize / 10);
	/* those of a call before */
	se_denoise_free(s->denoise);
	se_level_free(s->leveller);
	if (s->fft)
		fft_free(s->fft);
	s->leveller = se_level_init(s->level, s->level_smooth);
	s->rnn->lowest_gain = steps[s->intensity].lowest_gain;
	s->denoise = se_denoise_init(s->sample_rate, SE_FFT, steps[s->intensity].denoise);
	s->fft = fft_init(&fft);
	memset(s->out, 0, sizeof(*s) - offsetof(struct se, out));
	s->frame = 1;
	s->start_frames = 25.0f;
	s->start_smooth = 0.96078944f;
	s->smooth = 0.99866754f;
	return ALGO_SE_RET_SUCCESS;
}

int IaaSe_GetConfig(SE_HANDLE handle)
{
	static const char *const names[] = { "OFFICE", "TRAFFIC", "ALL" };
	struct se *s = handle;

	if (!s) {
		ALGO_ERR(345, "The handle is NULL\n\n");
		return ALGO_SE_RET_INVALID_HANDLE;
	}
	printf("========================================================================\n");
	IaaSe_GetLibVersion();
	printf("%s Parameters:\n", "SE");
	printf("\tSample Rate: %d Hz\n", s->sample_rate);
	printf("\tBit Width: 16\n");
	printf("\tFrame Length: %d\n", SE_FRAME);
	printf("\tChannel: %d\n", s->channels);
	printf("\tDenosie Type: %s\n", names[s->noise_type > 2 ? 2 : s->noise_type]);
	printf("\tIntensity: %d\n", s->intensity);
	printf("\tNormalize Level: %d\n", s->level);
	printf("\tNormalize Smooth: %d\n", s->level_smooth);
	printf("\tNormalize Position: %d\n", s->level_position);
	printf("\tNormalize Mode: %d\n", s->level_mode);
	printf("\tNormalize Vad Threshold: %f dB\n", s->level_threshold);
	printf("\tRun Mode: ARM_NEON_MODE\n");
	printf("========================================================================\n");
	return ALGO_SE_RET_SUCCESS;
}

int IaaSe_Run(SE_HANDLE handle, short *input)
{
	struct se *s = handle;
	short mono[SE_FRAME];
	float energy = 0.0f;
	int i;

	if (!s) {
		ALGO_ERR(387, "The handle is NULL\n\n");
		return ALGO_SE_RET_INVALID_HANDLE;
	}
	for (i = 0; i < SE_FRAME; i++)
		energy += (float)(input[i] * input[i]);
	if (energy == 0.0f)
		return ALGO_SE_RET_SUCCESS;
	if (s->channels == 1) {
		se_process(s, input);
		return ALGO_SE_RET_SUCCESS;
	}
	for (i = 0; i < SE_FRAME; i++)
		mono[i] = (input[2 * i] + input[2 * i + 1]) / 2;
	se_process(s, mono);
	for (i = 0; i < SE_FRAME; i++) {
		input[2 * i] = mono[i];
		input[2 * i + 1] = mono[i];
	}
	return ALGO_SE_RET_SUCCESS;
}

int IaaSe_Free(SE_HANDLE handle)
{
	struct se *s = handle;

	if (!s) {
		ALGO_ERR(443, "The handle is NULL\n\n");
		return ALGO_SE_RET_INVALID_HANDLE;
	}
	se_rnn_free(s->rnn);
	se_denoise_free(s->denoise);
	se_level_free(s->leveller);
	fft_free(s->fft);
	return ALGO_SE_RET_SUCCESS;
}
