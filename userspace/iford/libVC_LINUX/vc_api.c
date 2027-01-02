#include <string.h>

#pragma GCC visibility push(default)
#include "AudioVcProcess.h"
void IaaVc_GetLibVersion(void);
#pragma GCC visibility pop
#include "algo_log.h"
#include "sonic.h"

#define VC_FRAME 512
#define VC_LONGEST 2048

struct vc {
	int sample_rate;
	int bits;
	int channels;
	int count;
	float speed;
	float pitch;
	float rate;
	float volume;
	int reserved;
	int chord_pitch;
	int quality;
	int reserved2;
	sonicStream stream;
	short in[VC_FRAME];
	short part[VC_FRAME];
	short out[VC_LONGEST];
};

void IaaVc_GetLibVersion(void)
{
	printf("Sigmastar %s Algorithm Library Version: %s-%s-%s, v%s\n", "VC", "2023", "09", "01", "2.1.0");
}

int IaaVc_GetBufferSize(void)
{
	return sizeof(struct vc);
}

VC_HANDLE IaaVc_Init(char *workBufAddress, AudioVcInit_t *vcInit)
{
	struct vc *v = (struct vc *)workBufAddress;

	if (!v || !vcInit) {
		ALGO_ERR(47, "The SslWorkBuf is NULL\n\n");
		return NULL;
	}
	memset(v, 0, sizeof(*v));
	v->sample_rate = vcInit->sampleRate;
	v->bits = vcInit->bitWidth;
	v->channels = 1;
	return v;
}

int IaaVc_GetConfig(VC_HANDLE handle)
{
	struct vc *v = handle;

	if (!v) {
		ALGO_ERR(67, "The handle is NULL\n\n");
		return ALGO_VC_RET_INVALID_HANDLE;
	}
	printf("========================================================================\n");
	IaaVc_GetLibVersion();
	printf("%s Parameters:\n", "VC");
	printf("\tSample Rate: %d Hz\n", v->sample_rate);
	printf("\tBit Width: %d \n", v->bits);
	printf("\tSpeed Factor: %.4f \n", v->speed);
	printf("\tPitch Factor: %.4f \n", v->pitch);
	printf("\tRun Mode: ARM_NEON_MODE\n");
	printf("========================================================================\n");
	return ALGO_VC_RET_SUCCESS;
}

int IaaVc_SetConfig(VC_HANDLE handle, AudioVcConfig_t *vcConfig)
{
	struct vc *v = handle;

	if (!v) {
		ALGO_ERR(102, "The handle is NULL\n\n");
		return ALGO_VC_RET_INVALID_HANDLE;
	}
	if (v->sample_rate < 8000 || v->sample_rate > 48000) {
		ALGO_ERR(111, "Invalid Sample Rate\n\n");
		return ALGO_VC_RET_INVALID_SAMPLERATE;
	}
	if (v->bits < 16) {
		ALGO_ERR(117, "Invalid Bit Width\n\n");
		return ALGO_VC_RET_INVALID_BITWIDTH;
	}
	if ((unsigned int)v->channels > 2) {
		ALGO_ERR(123, "Invalid Channel Number\n\n");
		return ALGO_VC_RET_INVALID_CHANNEL;
	}
	if (vcConfig->speedFactor < 0.5f || vcConfig->speedFactor > 2.0f) {
		ALGO_ERR(129, "Invalid Pitch Factor\n\n");
		return ALGO_VC_RET_INVALID_SPEEDFACTOR;
	}
	if (vcConfig->pitchFactor < 0.5f || vcConfig->pitchFactor > 2.0f) {
		ALGO_ERR(135, "Invalid Channel Number\n\n");
		return ALGO_VC_RET_INVALID_PITCHFACTOR;
	}
	v->count = 0;
	v->speed = vcConfig->speedFactor;
	v->pitch = vcConfig->pitchFactor;
	v->rate = 1.0f;
	v->volume = 1.0f;
	v->chord_pitch = 0;
	v->quality = 1;
	memset(v->in, 0, sizeof(v->in));
	memset(v->part, 0, sizeof(v->part));
	v->stream = sonicCreateStream(v->sample_rate, v->channels);
	sonicSetSpeed(v->stream, v->speed);
	sonicSetPitch(v->stream, v->pitch);
	sonicSetRate(v->stream, v->rate);
	sonicSetVolume(v->stream, v->volume);
	sonicSetChordPitch(v->stream, v->chord_pitch);
	sonicSetQuality(v->stream, v->quality);
	return ALGO_VC_RET_SUCCESS;
}

int IaaVc_GetInputSamples(VC_HANDLE handle, int *samples)
{
	if (!handle) {
		ALGO_ERR(176, "The handle is NULL\n\n");
		return ALGO_VC_RET_INVALID_HANDLE;
	}
	*samples = VC_FRAME;
	return ALGO_VC_RET_SUCCESS;
}

static void convert(struct vc *v)
{
	int count;

	v->count = 0;
	memset(v->out, 0, sizeof(v->out));
	sonicWriteShortToStream(v->stream, v->in, VC_FRAME);
	while ((count = sonicReadShortFromStream(v->stream, v->part, VC_FRAME / v->channels)) > 0) {
		memcpy(v->out + v->count, v->part, count * sizeof(short));
		v->count += count;
	}
}

int IaaVc_Run(VC_HANDLE handle, short *data, int *length)
{
	struct vc *v = handle;

	if (!v) {
		ALGO_ERR(190, "The handle is NULL\n\n");
		return ALGO_VC_RET_INVALID_HANDLE;
	}
	memcpy(v->in, data, sizeof(v->in));
	convert(v);
	memcpy(data, v->out, v->count * sizeof(short));
	*length = v->count;
	return ALGO_VC_RET_SUCCESS;
}

int IaaVc_Free(VC_HANDLE handle)
{
	struct vc *v = handle;

	if (!v) {
		ALGO_ERR(210, "The handle is NULL\n\n");
		return ALGO_VC_RET_INVALID_HANDLE;
	}
	sonicDestroyStream(v->stream);
	memset(v, 0, sizeof(*v));
	return ALGO_VC_RET_SUCCESS;
}
