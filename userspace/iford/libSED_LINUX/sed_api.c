#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "mi_sys.h"
#include "sed_internal.h"

int g_sed_flag;

void sed_log_prefix(const char *level, int line)
{
	struct timeval tv;
	struct tm *t;
	time_t now;

	gettimeofday(&tv, NULL);
	time(&now);
	t = localtime(&now);
	printf("[%d-%02d-%02d %02d:%02d:%02d %.04f] %s, LINE: %d. ", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
	       t->tm_hour, t->tm_min, t->tm_sec, (int)tv.tv_usec / 1000.0, level, line);
}

void IaaSed_GetLibVersion(void) __asm__("_Z20IaaSed_GetLibVersionv");

void IaaSed_GetLibVersion(void)
{
	printf("Sigmastar %s Algorithm Library Version: %s-%s-%s, v%s, %s\n", "SED", "2024", "01", "23", "1.2.1",
	       "sed#225c7");
}

SED_HANDLE IaaSed_Init(AudioSedInit_t *sedInit)
{
	struct sed *s;

	MI_SYS_Init(0);
	if (!sedInit) {
		SED_ERR(51, "The WorkBuf or sedInit is NULL \n");
		return NULL;
	}
	if (setenv("ALGO_SED_DEBUG", "0", 0)) {
		SED_ERR(56, "setenv serror\n");
		return NULL;
	}
	g_sed_flag = atoi(getenv("ALGO_SED_DEBUG"));

	s = calloc(1, sizeof(*s));
	if (!s)
		return NULL;
	SED_INFO(63, "initParam sampleRate:[%d] bitWidth:[%d] modelPath:[%s]\n", sedInit->sampleRate,
		 sedInit->bitWidth, sedInit->modelPath);
	s->init.sampleRate = sedInit->sampleRate;
	s->init.bitWidth = sedInit->bitWidth;
	s->init.ipuMaxSize = sedInit->ipuMaxSize;
	s->init.hadCreateDevice = sedInit->hadCreateDevice;
	if (sedInit->modelPath[0])
		s->model_path = strdup(sedInit->modelPath);

	SED_INFO(83, "Init IPU model START\n");
	s->ipu = sed_ipu_init(s->model_path, s->init.ipuMaxSize, s->init.hadCreateDevice);
	SED_INFO(85, "Init IPU model END\n");
	return s;
}

int IaaSed_GetBufferSize()
{
	SED_INFO(39, "Working buffer size is %d bytes\n\n", SED_BUFFER_SIZE);
	return SED_BUFFER_SIZE;
}

int IaaSed_GetConfig(SED_HANDLE handle)
{
	struct sed *s = handle;

	if (!s) {
		SED_ERR(97, "The handle is NULL\n");
		return ALGO_SED_RET_INVALID_HANDLE;
	}
	puts("========================================================================");
	IaaSed_GetLibVersion();
	printf("%s Parameters:\n", "SED");
	printf("\tSample Rate: %d\n", s->init.sampleRate);
	printf("\tBit Width: %d\n", s->init.bitWidth);
	printf("\tModel Path: %s\n", s->model_path ? s->model_path : "(null)");
	printf("\tIPU Model Max Size: %d\n", s->init.ipuMaxSize);
	printf("\tHad Create IPU Device: %d\n", s->init.hadCreateDevice);
	printf("\tSmooth Length: %d\n", s->smooth_length);
	printf("\tVad threshold: %f\n", s->vad_threshold);
	printf("\tThreshold: ");
	printf("%f\t", s->threshold[0]);
	printf("%f\t", s->threshold[1]);
	printf("\n");
	printf("\tDetection mode: %s\n", s->mode == IAA_SENSTITVE_MODE ? "IAA_SENSTITVE_MODE" : "IAA_ROBUST_MODE");
	puts("\tRun Mode: ARM_NEON_MODE");
	puts("========================================================================");
	return ALGO_SED_RET_SUCCESS;
}

/* A later error leaves the earlier values set. The running sum of the scores is not cleared. */
int IaaSed_SetConfig(SED_HANDLE handle, AudioSedConfig_t *sedConfig)
{
	struct sed *s = handle;
	int i;

	if (!s) {
		SED_ERR(168, "The handle is NULL\n\n");
		return ALGO_SED_RET_INVALID_HANDLE;
	}
	if (s->init.sampleRate != 16000) {
		SED_ERR(176, "Invalid sample rate\n");
		return ALGO_SED_RET_INVALID_SAMPLERATE;
	}
	if (s->init.bitWidth != 16) {
		SED_ERR(182, "Invalid bit width\n");
		return ALGO_SED_RET_INVALID_BITWIDTH;
	}
	if (s->init.ipuMaxSize < 0) {
		SED_ERR(188, "Invalid ipu max size\n");
		return ALGO_SED_RET_INVALID_IPU_MAX_SIZE;
	}
	if (sedConfig->detectMode != IAA_SENSTITVE_MODE && sedConfig->detectMode != IAA_ROBUST_MODE) {
		SED_ERR(194, "Invalid detect mode\n");
		return ALGO_SED_RET_INVALID_DETECT_MODE;
	}
	if (sedConfig->vadThreshold > 0) {
		SED_ERR(200, "Invalid valid threshold\n");
		return ALGO_SED_RET_INVALID_VAD_THRESHOLD;
	}
	s->mode = sedConfig->detectMode;
	s->smooth_length = s->mode == IAA_ROBUST_MODE ? sedConfig->smoothLength : 0;
	s->vad_threshold = sedConfig->vadThreshold;
	sed_history_clear(s);

	for (i = 0; i < SED_MAX_EVENT_NUM; i++) {
		if (sedConfig->eventThreshold[i] < 0 || sedConfig->eventThreshold[i] > 1) {
			SED_ERR(232, "Invalid thresold\n");
			return ALGO_SED_RET_INVALID_THRESHOLD;
		}
		s->threshold[i] = sedConfig->eventThreshold[i];
	}
	memset(s->peak, 0, sizeof(s->peak));
	memset(s->pcm, 0, sizeof(s->pcm));
	memset(s->input, 0, sizeof(s->input));
	s->result = 0;
	s->blocks = 0;
	s->runs = 0;
	return ALGO_SED_RET_SUCCESS;
}

int IaaSed_GetInputSamples(SED_HANDLE handle, int *samples)
{
	if (!handle) {
		SED_ERR(287, "The handle is NULL\n");
		return ALGO_SED_RET_INVALID_HANDLE;
	}
	*samples = SED_BLOCK;
	return ALGO_SED_RET_SUCCESS;
}

/* detectFlag stays as it was when the block is too quiet */
int IaaSed_LoadData(SED_HANDLE handle, const short *data, int *detectFlag)
{
	struct sed *s = handle;
	float *pcm, level = 0, peak = -1;
	int i;

	if (!s) {
		SED_ERR(302, "The handle is NULL\n");
		return ALGO_SED_RET_INVALID_HANDLE;
	}
	for (i = 0; i < SED_BLOCK; i++)
		level += (float)data[i] * (float)data[i];
	level = log10f(level * (1.0f / ((float)SED_BLOCK * (1 << 30)))) * 10.0f;
	if (s->vad_threshold > level) {
		SED_DBG(316, "Current RMS is %f dB\n", level);
		return ALGO_SED_RET_SUCCESS;
	}

	memmove(s->pcm, s->pcm + SED_BLOCK, sizeof(s->pcm) - SED_BLOCK * sizeof(float));
	memmove(s->peak, s->peak + 1, sizeof(s->peak) - sizeof(float));
	pcm = s->pcm + SED_SAMPLES - SED_BLOCK;
	for (i = 0; i < SED_BLOCK; i++) {
		pcm[i] = data[i] * (1.0f / 32768);
		if (fabsf(pcm[i]) > peak)
			peak = fabsf(pcm[i]);
	}
	s->peak[SED_BLOCKS - 1] = peak;
	s->blocks++;
	*detectFlag = s->blocks % SED_RUN_BLOCKS == 0;
	return ALGO_SED_RET_SUCCESS;
}

int IaaSed_Run(SED_HANDLE handle, int *eventIndex)
{
	struct sed *s = handle;

	if (!s) {
		SED_ERR(371, "The handle is NULL\n");
		return ALGO_SED_RET_INVALID_HANDLE;
	}
	s->result = -1;
	sed_process(s);
	*eventIndex = s->result;
	return ALGO_SED_RET_SUCCESS;
}

/* The first score is the background class. eventScore gets one more value, 0, after the last event. */
int IaaSed_GetScore(SED_HANDLE handle, float *eventScore, int *eventNum)
{
	struct sed *s = handle;
	struct sed_scores *from;

	if (!s) {
		SED_ERR(388, "The handle is NULL\n");
		return ALGO_SED_RET_INVALID_HANDLE;
	}
	from = s->mode == IAA_ROBUST_MODE && s->smooth_length ? &s->smoothed : &s->score;
	if (from->count) {
		memcpy(eventScore, from->v + 1, (from->count - 1) * sizeof(float));
		eventScore[from->count - 1] = 0;
	}
	*eventNum = from->count - 1;
	return ALGO_SED_RET_SUCCESS;
}

int IaaSed_Free(SED_HANDLE handle)
{
	struct sed *s = handle;

	if (!s) {
		SED_ERR(420, "The handle is NULL\n");
		return ALGO_SED_RET_INVALID_HANDLE;
	}
	sed_history_clear(s);
	sed_ipu_free(s->ipu, s->init.hadCreateDevice);
	free(s->score.v);
	free(s->smoothed.v);
	free(s->sum.v);
	free(s->model_path);
	free(s);
	return ALGO_SED_RET_SUCCESS;
}
