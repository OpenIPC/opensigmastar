#ifndef KWS_INTERNAL_H
#define KWS_INTERNAL_H

#include <stdio.h>

#include <queue>
#include <string>
#include <vector>

#include "decoder/asr_decoder.h"
#include "frontend/fbank.h"

#pragma GCC visibility push(default)
extern "C" {
#include "AudioKwsProcess.h"
}
#pragma GCC visibility pop

extern "C" {
#include "algo_log.h"
#include "audio_fft.h"
#include "audio_vad.h"
}

#define KWS_ERR(line, ...) ALGO_ERR(line, __VA_ARGS__)
#define KWS_INFO(line, ...) (kws_debug > 1 ? ALGO_LOG("INFO", line, __VA_ARGS__) : 0)
#define KWS_DEBUG(line, ...) (kws_debug > 2 ? ALGO_LOG("DEBUG", line, __VA_ARGS__) : 0)

#define KWS_SAMPLE_RATE 16000
#define KWS_FRAME 400
#define KWS_SHIFT 160
#define KWS_FFT_LENGTH 512
#define KWS_BINS (KWS_FFT_LENGTH / 2 + 1)
#define KWS_MELS 80
/* Sizes of the network: frames in, frames and units out */
#define KWS_CHUNK 131
#define KWS_PROBS 32
#define KWS_UNITS 406
/* Frames of one chunk that the next one starts with */
#define KWS_CACHED 3

struct kws {
	int sample_rate;
	int channel;
	int bits;
	int ipu_max_size;
	size_t frame_index;
	int keyword;
	float threshold[KWS_MAX_NUM];
	std::string model_path;
	std::string graph_path;
	std::string dict_path;
	struct vad *vad;
	float fft_in[KWS_FFT_LENGTH] __attribute__((aligned(16)));
	float fft_out[KWS_FFT_LENGTH + 2] __attribute__((aligned(16)));
	float spectrum[KWS_BINS] __attribute__((aligned(16)));
	int speech;
	int vad_mode;
	float vad_threshold;
	float skip_duration;
	int skip_frames;
	int skip_count;
	int silent_frames;
	int break_duration;
	int break_frames;
	int decode_index;
	float offset[1];
	int wanted;
	Fbank *fbank;
	struct fft *fft;
	int samples;
	std::vector<float> pcm;
	std::vector<float> left;
	std::vector<std::vector<float>> cached;
	std::queue<std::vector<float>> features;
	std::vector<std::string> keywords;
	int last;
	void *ipu;
	wenet::AsrDecoder *decoder;
	FILE *dump_input;
	FILE *dump_vad;
};

#pragma GCC visibility push(hidden)

extern int kws_debug;

void kws_process_frame(struct kws *k);
void *kws_ipu_init(std::string path, int max_size);
void kws_ipu_run(void *handle, void *chunk, void *offset, void **out, int *out_size);
void kws_ipu_free(void *handle);

#pragma GCC visibility pop

#endif
