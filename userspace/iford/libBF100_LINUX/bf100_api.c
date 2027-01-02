#include <stdlib.h>
#include <string.h>

#include "algo_log.h"
#include "bf100.h"

#define BF100_BUFFER 50800

/* A C++ function of the original library, kept under its name */
void IaaBf_GetLibVersion(void) __asm__("_Z19IaaBf_GetLibVersionv");

void IaaBf_GetLibVersion(void)
{
	printf("Sigmastar %s Algorithm Library Version: %s-%s-%s, v%s,%s\n", "BF", "2023", "11", "28", "2.2.1",
	       "bf#6e727");
}

int IaaBf_GetBufferSize(void)
{
	return BF100_BUFFER;
}

BF_HANDLE IaaBf_Init(char *workBufAddress, AudioBfInit_t *bfInit)
{
	struct bf100 *b;
	const char *path;

	if (!bfInit) {
		ALGO_ERR(47, "The WorkBuf is NULL\n");
		return NULL;
	}
	if (bfInit->micNum < 0 || bfInit->micNum > BF100_MICS) {
		ALGO_ERR(180, "Invalid Microphone numbers\n");
		return NULL;
	}
	b = calloc(1, sizeof(*b));
	if (!b)
		return NULL;
	b->sample_rate = bfInit->sampleRate;
	b->bits = bfInit->bitWidth;
	b->mics = bfInit->micNum;
	b->geometry = bfInit->micGeometry;
	memcpy(b->mic, bfInit->micCoordinate, b->mics * sizeof(b->mic[0]));
	b->algorithm = bfInit->bfAlgorithm;
	b->sound_speed = bfInit->soundSpeed;
	path = getenv("ALGO_BF_DUMP_PATH");
	if (path) {
		printf("Sstar BF dump enable\n");
		b->dump = fopen(path, "wb");
		if (!b->dump)
			perror(path);
	}
	return b;
}

int IaaBf_GetConfig(BF_HANDLE handle)
{
	/* Both lists stand together: a geometry past its two names prints the next one */
	static const char names[][32] = {
		"IAA_BF_LINEAR_ARRAY", "IAA_BF_CIRCULAR_ARRAY",
		"IAA_FIXED_BF", "IAA_ADAPTIVE_BF", "IAA_ADAPTIVE_NORMAL_BF", "IAA_ADAPTIVE_FAST_BF",
	};
	struct bf100 *b = handle;
	int i;

	if (!b) {
		ALGO_ERR(104, "The handle is NULL\n");
		return ALGO_BF_RET_INVALID_HANDLE;
	}
	printf("========================================================================\n");
	IaaBf_GetLibVersion();
	printf("%s Parameters:\n", "BF");
	printf("\tSample Rate: %d\n", b->sample_rate);
	printf("\tBit Width: %d\n", b->bits);
	printf("\tVad Threshold: %f\n", b->vad_threshold);
	printf("\tBF Intensity: %d\n", b->intensity);
	printf("\tBF Gain: %f\n", b->gain);
	printf("\tBF Algorithm: %s\n", names[2 + b->algorithm]);
	printf("\tMic Num: %d\n", b->mics);
	printf("\tMic Geometry: %s\n", names[b->geometry]);
	printf("\tMic Coordinate:\n\t");
	for (i = 0; i < b->mics; i++)
		printf("[%.4f, %.4f] ", b->mic[i][0], b->mic[i][1]);
	printf("\n");
	printf("\tRun Mode: ARM_NEON_MODE\n");
	printf("========================================================================\n");
	return ALGO_BF_RET_SUCCESS;
}

int IaaBf_GetInputSamples(BF_HANDLE handle, int *samples)
{
	if (!handle) {
		ALGO_ERR(363, "The handle is NULL\n");
		return ALGO_BF_RET_INVALID_HANDLE;
	}
	*samples = BF100_FRAME;
	return ALGO_BF_RET_SUCCESS;
}

int IaaBf_SetConfig(BF_HANDLE handle, AudioBfConfig_t *bfConfig)
{
	struct bf100 *b = handle;
	struct vad_config vad;
	struct fft_config fft;

	if (!b) {
		ALGO_ERR(151, "The handle is NULL\n");
		return ALGO_BF_RET_INVALID_HANDLE;
	}
	if (b->sample_rate < 8000 || b->sample_rate > 48000) {
		ALGO_ERR(159, "Invalid Sample Rate\n");
		return ALGO_BF_RET_INVALID_SAMPLERATE;
	}
	if (b->bits != 16) {
		ALGO_ERR(164, "Invalid bit width\n");
		return ALGO_BF_RET_INVALID_BITWIDTH;
	}
	if (b->sound_speed < 1) {
		ALGO_ERR(175, "Invalid Sound Speed\n");
		return ALGO_BF_RET_INVALID_SOUNDSPEED;
	}
	if (b->mics > BF100_MICS) {
		ALGO_ERR(180, "Invalid Microphone numbers\n");
		return ALGO_BF_RET_INVALID_MIC_NUM;
	}
	if ((unsigned int)b->geometry > 3) {
		ALGO_ERR(186, "Invalid Microphone numbers\n");
		return ALGO_BF_RET_INVALID_MIC_GEOMETRY;
	}
	if (bfConfig->vadThreshold < 0.0f || bfConfig->vadThreshold > 1.0f) {
		ALGO_ERR(192, "Invalid Vad Threshold\n");
		return ALGO_BF_RET_INVALID_VAD_THRESHOLD;
	}
	if ((unsigned int)bfConfig->intensity > 10) {
		ALGO_ERR(198, "Invalid Intensity\n");
		return ALGO_BF_RET_INVALID_INTENSITY;
	}
	if (bfConfig->gain < 0.0f || bfConfig->gain > 1.0f) {
		ALGO_ERR(204, "Invalid gain\n");
		return ALGO_BF_RET_INVALID_GAIN;
	}
	b->gain = bfConfig->gain;
	b->intensity = bfConfig->intensity;
	b->vad_threshold = bfConfig->vadThreshold;
	vad.sample_rate = b->sample_rate;
	vad.frame = BF100_FRAME;
	vad.bins = BF100_BINS;
	vad.threshold = bfConfig->vadThreshold;
	vad.mode = VAD_STATISTIC;
	vad.to_speech = 1;
	vad.to_silence = 10;
	/* those of a call before */
	if (b->vad) {
		vad_free(b->vad);
		fft_free(b->fft);
		omlsa_free(b->omlsa);
	}
	b->vad = vad_init(&vad);
	fft.symmetric = 0;
	fft.length = BF100_FFT;
	fft.hop = BF100_FRAME;
	fft.window = WINDOW_HANNING;
	b->fft = fft_init(&fft);
	b->omlsa = omlsa_init(b->intensity);
	bf100_setup(b);
	return ALGO_BF_RET_SUCCESS;
}

int IaaBf_Run(BF_HANDLE handle, short *input, short *output, int angle)
{
	struct bf100 *b = handle;
	int saturated = 0;
	int energy = 0;
	int i;
	int m;

	if (!b) {
		ALGO_ERR(380, "The handle is NULL\n");
		return ALGO_BF_RET_INVALID_HANDLE;
	}
	b->angle = angle;
	if (b->dump)
		fwrite(input, sizeof(*input), b->mics * BF100_FRAME, b->dump);
	for (i = 0; i < BF100_FRAME; i++) {
		if (input[i] > 32700)
			saturated = 1;
		energy += input[i] * input[i];
	}
	if (saturated)
		ALGO_LOG("WARN", 405, "Saturation frame\n");
	if (!energy) {
		memset(output, 0, BF100_FRAME * sizeof(*output));
		ALGO_LOG("WARN", 411, "Zero frame\n");
		return ALGO_BF_RET_SUCCESS;
	}
	for (m = 0; m < b->mics; m++) {
		float *work = b->work[m];

		memmove(work, work + BF100_FRAME, (BF100_FFT - BF100_FRAME) * sizeof(*work));
		for (i = 0; i < BF100_FRAME; i++)
			work[BF100_FFT - BF100_FRAME + i] = input[i * b->mics + m] * 0.9;
		memcpy(b->fft_in, work, sizeof(b->fft_in));
		fft_run(b->fft, b->fft_in, (float *)b->spectrum[m], FFT_FORWARD);
	}
	bf100_process(b);
	memcpy(output, b->out, BF100_FRAME * sizeof(*output));
	memmove(b->out, b->out + BF100_FRAME, (BF100_FFT - BF100_FRAME) * sizeof(*output));
	memset(b->out + BF100_FFT - BF100_FRAME, 0, BF100_FRAME * sizeof(*output));
	return ALGO_BF_RET_SUCCESS;
}

int IaaBf_Free(BF_HANDLE handle)
{
	struct bf100 *b = handle;

	if (!b) {
		ALGO_ERR(451, "The handle is NULL\n");
		return ALGO_BF_RET_INVALID_HANDLE;
	}
	vad_free(b->vad);
	fft_free(b->fft);
	omlsa_free(b->omlsa);
	if (b->dump)
		fclose(b->dump);
	free(b);
	return ALGO_BF_RET_SUCCESS;
}
