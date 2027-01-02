#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "algo_log.h"
#include "ssl100.h"

void IaaSsl_GetLibVersion(void)
{
	printf("Sigmastar %s Algorithm Library Version: %s-%s-%s, v%s\n", "SSL", "2023", "09", "18", "2.0.2");
}

int IaaSsl_GetBufferSize(void)
{
	return sizeof(struct ssl100);
}

SSL_HANDLE IaaSsl_Init(char *workBufAddress, AudioSslInit_t *sslInit)
{
	struct ssl100 *s = (struct ssl100 *)workBufAddress;
	const char *path;

	if (!workBufAddress || !sslInit) {
		ALGO_ERR(52, "The workBufAddress or sslInit is NULL\n\n");
		return NULL;
	}
	if (sslInit->micNum < 0 || sslInit->micNum > (int)(sizeof(s->mic) / sizeof(s->mic[0]))) {
		ALGO_ERR(52, "Invalid number of microphones %d\n\n", sslInit->micNum);
		return NULL;
	}
	memset(s, 0, sizeof(*s));
	s->sample_rate = sslInit->sampleRate;
	s->bits = sslInit->bitWidth;
	s->sound_speed = sslInit->soundSpeed;
	s->mics = sslInit->micNum;
	s->geometry = sslInit->micGeometry;
	memcpy(s->mic, sslInit->micCoordinate, s->mics * sizeof(s->mic[0]));
	s->dump = NULL;
	path = getenv("ALGO_SSL_DUMP_PATH");
	if (path) {
		s->dump = fopen(path, "wb");
		if (!s->dump) {
			perror(path);
			return NULL;
		}
	}
	return s;
}

int IaaSsl_GetInputSamples(SSL_HANDLE handle, int *samples)
{
	struct ssl100 *s = handle;

	if (!s) {
		ALGO_ERR(89, "The handle is NULL\n\n");
		return ALGO_SSL_RET_INVALID_HANDLE;
	}
	*samples = s->mics * SSL100_FRAME;
	return ALGO_SSL_RET_SUCCESS;
}

int IaaSsl_SetConfig(SSL_HANDLE handle, AudioSslConfig_t *sslConfig)
{
	struct ssl100 *s = handle;
	struct fft_config fft;
	int i;

	if (!s) {
		ALGO_ERR(104, "The handle is NULL\n\n");
		return ALGO_SSL_RET_INVALID_HANDLE;
	}
	if (s->sample_rate < 8000 || s->sample_rate > 48000) {
		ALGO_ERR(113, "Invalid sample rate %d\n\n", s->sample_rate);
		return ALGO_SSL_RET_INVALID_SAMPLERATE;
	}
	if (s->bits != 16) {
		ALGO_ERR(119, "Invalid bit width\n\n");
		return ALGO_SSL_RET_INVALID_BITWIDTH;
	}
	if (sslConfig->vadThreshold < -100 || sslConfig->vadThreshold > 0) {
		ALGO_ERR(131, "Invalid vad thresoldl\n\n");
		return ALGO_SSL_RET_INVALID_VAD_THRESHOLD;
	}
	if (sslConfig->lowFreq < 0 || sslConfig->highFreq > s->sample_rate >> 1) {
		ALGO_ERR(137, "Invalid frequency range\n\n");
		return ALGO_SSL_RET_INVALID_FREQRANGE;
	}
	if (sslConfig->sslResolution <= 0) {
		ALGO_ERR(143, "Invalid search resolution\n\n");
		return ALGO_SSL_RET_INVALID_RESOLUTION;
	}
	if (sslConfig->interval < 0) {
		ALGO_ERR(149, "Invalid interval\n\n");
		return ALGO_SSL_RET_INVALID_INTERVAL;
	}
	if (sslConfig->trackSpeed < IAA_SSL_TRACK_SPEED_SLOW || sslConfig->trackSpeed > IAA_SSL_TRACK_SPEED_FAST) {
		ALGO_ERR(155, "Invalid track speed\n\n");
		return ALGO_SSL_RET_INVALID_INTERVAL;
	}
	s->vad_threshold = sslConfig->vadThreshold;
	s->energy_threshold = sslConfig->vadThreshold;
	s->low = (float)sslConfig->lowFreq * SSL100_FFT / s->sample_rate;
	s->high = (float)sslConfig->highFreq * SSL100_FFT / s->sample_rate;
	s->bins = s->high - s->low + 1;
	s->resolution = sslConfig->sslResolution;
	s->interval = 4;
	s->sources = 1;
	s->alpha = 0.8f;
	s->track_speed = sslConfig->trackSpeed;
	if (s->track_speed == IAA_SSL_TRACK_SPEED_SLOW)
		s->history_length = SSL100_HISTORY;
	else if (s->track_speed == IAA_SSL_TRACK_SPEED_NORM)
		s->history_length = 10;
	else
		s->history_length = 1;
	s->history_count = 0;
	s->azimuth = 90;
	memset(s->work, 0, sizeof(s->work));
	memset(s->history, 0, sizeof(s->history));
	fft.symmetric = 0;
	fft.length = SSL100_FFT;
	fft.hop = SSL100_FRAME;
	fft.window = WINDOW_HAMMING;
	if (s->fft) /* that of a call before */
		fft_free(s->fft);
	s->fft = fft_init(&fft);
	memset(s->fft_in, 0, sizeof(s->fft_in));
	memset(s->fft_out, 0, sizeof(s->fft_out));
	s->to_speech = 3;
	s->to_silence = 3;
	s->silent_frames = 0;
	s->speech_frames = 0;
	s->frames = 0;
	s->state = SSL100_SPEECH;
	if (s->geometry == IAA_SSL_LINEAR_ARRAY) {
		for (i = 0; i < s->mics; i++)
			s->distance[i] = s->mic[i][0] - s->mic[0][0];
		s->radius = 0.0f;
		s->range = 180;
	} else {
		for (i = 0; i < s->mics; i++)
			s->distance[i] = s->mic[i][1] * M_PI / 180;
		s->radius = fabsf(s->mic[0][0]);
		s->range = 360;
	}
	s->frame_index = 1;
	return ALGO_SSL_RET_SUCCESS;
}

int IaaSsl_GetConfig(SSL_HANDLE handle)
{
	struct ssl100 *s = handle;
	char geometry[2][128] = { "IAA_SSL_LINEAR_ARRAY", "IAA_SSL_CIRCULAR_ARRAY" };
	int i;

	if (!s) {
		ALGO_ERR(245, "The handle is NULL\n\n");
		return ALGO_SSL_RET_INVALID_HANDLE;
	}
	printf("========================================================================\n");
	IaaSsl_GetLibVersion();
	printf("%s Parameters:\n", "SSL");
	printf("\tSample Rate: %d Hz\n", s->sample_rate);
	printf("\tSound Speed: %.2f m/s\n", s->sound_speed);
	printf("\tMic Geometry: %s\n", geometry[s->geometry]);
	printf("\tSSL Resolution: %d\n", s->resolution);
	printf("\tSSL interval: %d\n", s->interval);
	printf("\tSSL Track Speed: %d\n", s->track_speed);
	printf("\tFrame Length: %d\n", SSL100_FRAME);
	printf("\tFrequency Range: %d~%d Hz\n", s->low * s->sample_rate / SSL100_FFT,
	       s->high * s->sample_rate / SSL100_FFT);
	printf("\tVAD Level: %d dB\n", s->vad_threshold);
	printf("\tArray Coordinate: ");
	for (i = 0; i < s->mics; i++)
		printf("[%.4f, %.4f] ", s->mic[i][0], s->mic[i][1]);
	printf("\n");
	printf("\tRun Mode: ARM_NEON_MODE\n");
	printf("========================================================================\n");
	return ALGO_SSL_RET_SUCCESS;
}

int IaaSsl_Run(SSL_HANDLE handle, const short *data, int *doa)
{
	struct ssl100 *s = handle;
	int i;
	int m;

	if (!s) {
		ALGO_ERR(291, "The handle is NULL\n\n");
		return ALGO_SSL_RET_INVALID_HANDLE;
	}
	if (s->dump)
		fwrite(data, sizeof(*data), s->mics * SSL100_FRAME, s->dump);
	for (m = 0; m < s->mics; m++) {
		memset(s->fft_in[m], 0, sizeof(s->fft_in[m]));
		memcpy(s->work[m], s->work[m] + SSL100_FRAME, SSL100_FRAME * sizeof(float));
		for (i = 0; i < SSL100_FRAME; i++)
			s->work[m][SSL100_FRAME + i] = data[i * s->mics + m];
		memcpy(s->fft_in[m], s->work[m], sizeof(s->fft_in[m]));
		fft_run(s->fft, s->fft_in[m], s->fft_out[m], FFT_FORWARD);
	}
	ssl100_is_speech(s, s->work[0]);
	if (s->state == SSL100_SPEECH) {
		if (s->frame_index % s->interval == 0) {
			ssl100_process(s);
			s->frame_index = 1;
		}
	}
	s->frame_index++;
	*doa = s->azimuth;
	return ALGO_SSL_RET_SUCCESS;
}

int IaaSsl_Free(SSL_HANDLE handle)
{
	struct ssl100 *s = handle;

	if (!s) {
		ALGO_ERR(346, "The handle is NULL\n\n");
		return ALGO_SSL_RET_INVALID_HANDLE;
	}
	fft_free(s->fft);
	if (s->dump)
		fclose(s->dump);
	memset(s, 0, sizeof(*s));
	return ALGO_SSL_RET_SUCCESS;
}
