#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <exception>

#include "decoder/params.h"
#include "kws_internal.h"

#define VAD_THRESHOLD_MIN -80
#define KWS_THRESHOLD_MIN -100
#define BREAK_DURATION_MAX 16000
#define PCM_SIZE 1000
#define RULER "========================================================================\n"

int kws_debug = 0;

__attribute__((visibility("default"))) void IaaKws_GetLibVersion()
{
	printf("Sigmastar %s Algorithm Library Version: %s-%s-%s, v%s, %s\n", "KWS_CN", "2023", "12", "12", "2.1.7",
	       "kws_cn#6e727");
}

static int kws_skip_frames(float seconds)
{
	return seconds * KWS_SAMPLE_RATE / KWS_FRAME;
}

static int kws_break_frames(float ms)
{
	return ms / 1000.0 * KWS_SAMPLE_RATE / KWS_FRAME;
}

static bool kws_threshold_ok(float threshold)
{
	return !(threshold < KWS_THRESHOLD_MIN || threshold > 0);
}

static bool kws_vad_threshold_ok(float threshold, int mode)
{
	if (mode == VAD_ENERGY)
		return !(threshold > 0 || threshold < VAD_THRESHOLD_MIN);
	return !(threshold < 0 || threshold > 1);
}

static FILE *kws_dump_open(const char *path, const char *text)
{
	FILE *f = NULL;

	if (path) {
		puts(text);
		f = fopen(path, "wb");
		if (!f)
			perror(path);
	}
	return f;
}

int IaaKws_GetBufferSize()
{
	char text[256];

	sprintf(text, "Working buffer size is %d bytes\n", (int)sizeof(struct kws));
	KWS_INFO(40, "%s\n", text);
	return sizeof(struct kws);
}

KWS_HANDLE IaaKws_Init(AudioKwsInit_t *kwsInit)
{
	struct kws *k;
	int i;

	if (!kwsInit) {
		KWS_ERR(52, "The kwsInit is NULL\n\n");
		return NULL;
	}
	if (kwsInit->keywordNum > KWS_MAX_NUM) {
		KWS_ERR(52, "Too many keywords: %d, at most %d\n\n", kwsInit->keywordNum, KWS_MAX_NUM);
		return NULL;
	}
	k = new kws();
	if (setenv("ALGO_KWS_DEBUG", "0", 0))
		KWS_ERR(58, "setenv serror\n");
	kws_debug = atoi(getenv("ALGO_KWS_DEBUG"));
	k->dump_input = kws_dump_open(getenv("ALGO_KWS_DUMP_PATH"), "Sstar KWS dump enable");
	k->dump_vad = kws_dump_open(getenv("ALGO_KWS_VAD_DUMP_PATH"), "Sstar KWS vad dump enable");
	k->sample_rate = kwsInit->sampleRate;
	k->channel = kwsInit->channel;
	k->bits = kwsInit->bitWidth;
	k->ipu_max_size = kwsInit->ipuMaxSize;
	k->model_path = kwsInit->modelPath;
	k->graph_path = kwsInit->graphPath;
	k->dict_path = kwsInit->dictPath;
	for (i = 0; i < kwsInit->keywordNum; i++)
		k->keywords.push_back(std::string(kwsInit->keywords[i]));
	return k;
}

int IaaKws_GetInputSamples(KWS_HANDLE handle, int *samples)
{
	struct kws *k = (struct kws *)handle;

	if (!k) {
		KWS_ERR(109, "The handle is NULL\n\n");
		return ALGO_KWS_RET_INVALID_HANDLE;
	}
	*samples = k->channel * KWS_FRAME;
	return ALGO_KWS_RET_SUCCESS;
}

int IaaKws_SetConfig(KWS_HANDLE handle, AudioKwsConfig_t *kwsConfig)
{
	struct kws *k = (struct kws *)handle;
	struct vad_config vad;
	struct fft_config fft;
	int i;

	if (!k) {
		KWS_ERR(123, "The handle is NULL\n\n");
		return ALGO_KWS_RET_INVALID_HANDLE;
	}
	KWS_INFO(128, "Enter IaaKws_SetConfig\n");
	/* WeNet ends the program when one of them is missing; it can do without a graph */
	if (access(k->model_path.c_str(), R_OK) || (!k->graph_path.empty() && access(k->graph_path.c_str(), R_OK)) ||
	    access(k->dict_path.c_str(), R_OK)) {
		KWS_ERR(128, "Can not read %s, %s or %s\n\n", k->model_path.c_str(), k->graph_path.c_str(), k->dict_path.c_str());
		return -1;
	}
	if (k->sample_rate != KWS_SAMPLE_RATE) {
		KWS_ERR(132, "Invalid sample rate\n\n");
		return ALGO_KWS_RET_INVALID_SAMPLERATE;
	}
	if (k->bits != 16) {
		KWS_ERR(138, "Invalid bitwidth\n\n");
		return ALGO_KWS_RET_INVALID_BITWIDTH;
	}
	if (k->channel != 1) {
		KWS_ERR(144, "Invalid channel\n\n");
		return ALGO_KWS_RET_INVALID_CHANNEL;
	}
	if (kwsConfig->skipDuration < 0) {
		KWS_ERR(150, "Invalid ship duration\n\n");
		return ALGO_KWS_RET_INVALID_SKIP_DURATION;
	}
	k->skip_duration = kwsConfig->skipDuration;
	k->skip_frames = kws_skip_frames(kwsConfig->skipDuration);
	k->skip_count = 0;
	if (kwsConfig->vadMode < 0 || kwsConfig->vadMode > 1) {
		KWS_ERR(160, "Invalid vad mode\n\n");
		return ALGO_KWS_RET_INVALID_VAD_MODE;
	}
	k->vad_mode = kwsConfig->vadMode;
	if (!kws_vad_threshold_ok(kwsConfig->vadThreshold, k->vad_mode)) {
		KWS_ERR(k->vad_mode ? 176 : 169, "Invalid vad threshold\n\n");
		return ALGO_KWS_RET_INVALID_VAD_THRESHOLD;
	}
	k->vad_threshold = kwsConfig->vadThreshold;
	if (kwsConfig->breakDuration < 0 || kwsConfig->breakDuration > BREAK_DURATION_MAX) {
		KWS_ERR(184, "Invalid break duration\n\n");
		return ALGO_KWS_RET_INVALID_BREAK_DURATION;
	}
	k->break_duration = kwsConfig->breakDuration;
	k->break_frames = kws_break_frames(kwsConfig->breakDuration);
	KWS_DEBUG(189, "break frame num: %d\n", k->break_frames);
	memset(k->threshold, 0, sizeof(k->threshold));
	for (i = 0; i < (int)k->keywords.size(); i++) {
		if (!kws_threshold_ok(kwsConfig->kwsThreshold[i])) {
			KWS_ERR(196, "Invalid kws threshold with value %d:%f\n\n", i, kwsConfig->kwsThreshold[i]);
			return ALGO_KWS_RET_INVALID_KWS_THRESHOLD;
		}
		k->threshold[i] = kwsConfig->kwsThreshold[i];
	}

	vad.sample_rate = k->sample_rate;
	vad.frame = KWS_FRAME;
	vad.bins = KWS_BINS;
	vad.threshold = k->vad_threshold;
	vad.mode = k->vad_mode;
	vad.to_speech = 1;
	vad.to_silence = 10;
	k->vad = vad_init(&vad);
	if (k->vad_mode == VAD_STATISTIC) {
		memset(k->fft_in, 0, sizeof(k->fft_in));
		memset(k->fft_out, 0, sizeof(k->fft_out));
		memset(k->spectrum, 0, sizeof(k->spectrum));
	}
	k->keyword = -1;
	k->decode_index = 1;
	k->last = 0;
	k->speech = 0;
	k->offset[0] = 0;
	KWS_INFO(229, "Init FBANK\n");
	k->wanted = KWS_CHUNK;
	k->samples = 0;
	k->pcm.resize(PCM_SIZE, 0);
	k->left.clear();
	k->cached.clear();
	k->fbank = new Fbank(KWS_MELS, KWS_SAMPLE_RATE, KWS_FRAME, KWS_SHIFT);
	KWS_INFO(238, "Init decoder\n");

	static auto options = wenet::InitDecodeOptionsFromFlags();
	auto resource = wenet::InitDecodeResourceFromFlags(k->graph_path, k->dict_path);

	delete k->decoder;
	k->decoder = new wenet::AsrDecoder(resource, *options);
	KWS_INFO(243, "Init FFT\n");
	fft.symmetric = 0;
	fft.length = KWS_FFT_LENGTH;
	fft.hop = KWS_FRAME;
	fft.window = WINDOW_RECTANGLE;
	k->fft = fft_init(&fft);
	KWS_INFO(251, "Init VAD\n");
	k->speech = 0;
	k->silent_frames = 0;
	KWS_INFO(264, "Init IPU\n");
	try {
		k->ipu = kws_ipu_init(k->model_path.c_str(), k->ipu_max_size);
	} catch (const std::exception &e) {
		KWS_ERR(264, "%s\n", e.what());
		k->ipu = NULL;
	}
	k->frame_index = 0;
	return k->ipu ? ALGO_KWS_RET_SUCCESS : -1;
}

int IaaKws_ResetConfig(KWS_HANDLE handle, AudioKwsConfig_t *kwsConfig)
{
	struct kws *k = (struct kws *)handle;
	int i;

	if (!k) {
		KWS_ERR(276, "The handle is NULL\n\n");
		return ALGO_KWS_RET_INVALID_HANDLE;
	}
	KWS_INFO(280, "Enter IaaKws_ResetConfig\n");
	if (kwsConfig->vadMode < 0 || kwsConfig->vadMode > 1) {
		KWS_ERR(284, "Invalid vad mode\n\n");
		return ALGO_KWS_RET_INVALID_VAD_MODE;
	}
	k->vad_mode = kwsConfig->vadMode;
	if (!kws_vad_threshold_ok(kwsConfig->vadThreshold, k->vad_mode)) {
		KWS_ERR(k->vad_mode ? 300 : 293, "Invalid vad threshold\n\n");
		return ALGO_KWS_RET_INVALID_VAD_THRESHOLD;
	}
	k->vad_threshold = kwsConfig->vadThreshold;
	if (kwsConfig->breakDuration < 0 || kwsConfig->breakDuration > BREAK_DURATION_MAX) {
		KWS_ERR(308, "Invalid break duration\n\n");
		return ALGO_KWS_RET_INVALID_BREAK_DURATION;
	}
	k->break_duration = kwsConfig->breakDuration;
	k->break_frames = kws_break_frames(kwsConfig->breakDuration);
	KWS_DEBUG(313, "break frame num: %d\n", k->break_frames);
	memset(k->threshold, 0, sizeof(k->threshold));
	for (i = 0; i < (int)k->keywords.size(); i++) {
		if (!kws_threshold_ok(kwsConfig->kwsThreshold[i])) {
			KWS_ERR(320, "Invalid kws threshold with value %d:%f\n\n", i, kwsConfig->kwsThreshold[i]);
			return ALGO_KWS_RET_INVALID_KWS_THRESHOLD;
		}
		k->threshold[i] = kwsConfig->kwsThreshold[i];
	}
	if (kwsConfig->skipDuration < 0) {
		KWS_ERR(329, "Invalid skip duration with value %f\n\n", kwsConfig->skipDuration);
		return ALGO_KWS_RET_INVALID_SKIP_DURATION;
	}
	k->skip_duration = kwsConfig->skipDuration;
	k->skip_frames = kws_skip_frames(kwsConfig->skipDuration);
	k->skip_count = 0;
	return ALGO_KWS_RET_SUCCESS;
}

int IaaKws_GetConfig(KWS_HANDLE handle)
{
	struct kws *k = (struct kws *)handle;
	int i;

	if (!k) {
		KWS_ERR(344, "The handle is NULL\n\n");
		return ALGO_KWS_RET_INVALID_HANDLE;
	}
	KWS_INFO(348, "Enter IaaKws_GetConfig\n");
	printf(RULER);
	IaaKws_GetLibVersion();
	printf("%s Parameters:\n", "KWS_CN");
	printf("\tLanguage Type: Mandarin\n");
	printf("\tSample Rate: %d Hz\n", k->sample_rate);
	printf("\tBit Width: %d\n", k->bits);
	printf("\tFrame Length: %d\n", KWS_FRAME);
	printf("\tChannel: %d\n", k->channel);
	printf("\tKWS Model Path: %s\n", k->model_path.c_str());
	printf("\tKWS Graph Path: %s\n", k->graph_path.c_str());
	printf("\tKWS Dictionary Path: %s\n", k->dict_path.c_str());
	printf("\tKWS Number: %d\n", (int)k->keywords.size());
	printf("\tKWS IPU Max Size: %d\n", k->ipu_max_size);
	printf("\tSkip Duration: %.2fs\n", k->skip_duration);
	printf("\tVAD Threshold: %.2f\n", k->vad_threshold);
	printf("\tVAD Mode: %d\n", k->vad_mode);
	printf("\tBreak Duration: %d ms\n", k->break_duration);
	for (i = 0; i < (int)k->keywords.size(); i++)
		printf("\t\t%s: %.2f\n", k->keywords[i].c_str(), k->threshold[i]);
	printf("\tRun Mode: ARM_NEON_MODE\n");
	printf(RULER);
	return ALGO_KWS_RET_SUCCESS;
}

int IaaKws_Run(KWS_HANDLE handle, short *input, int *kwsIndex)
{
	struct kws *k = (struct kws *)handle;
	float energy = 0;
	int i;

	if (!k) {
		KWS_ERR(395, "The handle is NULL\n\n");
		return ALGO_KWS_RET_INVALID_HANDLE;
	}
	if (!k->ipu) {
		KWS_ERR(395, "No successful IaaKws_SetConfig before\n\n");
		return ALGO_KWS_RET_INVALID_HANDLE;
	}
	memset(k->fft_in, 0, sizeof(k->fft_in));
	for (i = 0; i < KWS_FRAME; i++) {
		k->pcm[k->samples + i] = input[i];
		energy += (float)input[i] * input[i];
		k->fft_in[i] = input[i] / 32768.0f;
	}
	k->samples += KWS_FRAME;
	if (k->vad_mode == VAD_STATISTIC) {
		fft_run(k->fft, k->fft_in, k->fft_out, FFT_FORWARD);
		for (i = 0; i < KWS_BINS; i++)
			k->spectrum[i] = k->fft_out[2 * i] * k->fft_out[2 * i] + k->fft_out[2 * i + 1] * k->fft_out[2 * i + 1];
	}
	vad_run(k->vad, k->spectrum, energy);
	k->speech = k->vad->result;
	if (k->speech)
		k->silent_frames = 0;
	else
		k->silent_frames++;
	if (k->dump_input)
		fwrite(input, sizeof(short), KWS_FRAME, k->dump_input);
	if (k->dump_vad) {
		short level[KWS_FRAME];

		for (i = 0; i < KWS_FRAME; i++)
			level[i] = k->speech * 32000;
		fwrite(level, sizeof(short), KWS_FRAME, k->dump_vad);
	}
	k->keyword = -1;
	kws_process_frame(k);
	k->frame_index++;
	*kwsIndex = k->keyword;
	return ALGO_KWS_RET_SUCCESS;
}

int IaaKws_Free(KWS_HANDLE handle)
{
	struct kws *k = (struct kws *)handle;

	KWS_INFO(458, "Enter IaaKws_Free\n");
	if (!k) {
		KWS_ERR(461, "The handle is NULL\n\n");
		return ALGO_KWS_RET_INVALID_HANDLE;
	}
	if (k->dump_input)
		fclose(k->dump_input);
	if (k->dump_vad)
		fclose(k->dump_vad);
	if (k->ipu)
		kws_ipu_free(k->ipu);
	if (k->fft)
		fft_free(k->fft);
	if (k->vad)
		vad_free(k->vad);
	delete k->decoder;
	delete k->fbank;
	delete k;
	return ALGO_KWS_RET_SUCCESS;
}
