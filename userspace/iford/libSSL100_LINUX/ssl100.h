#ifndef SSL100_H
#define SSL100_H

#include <stdio.h>

#include "AudioSSLProcess.h"
#include "audio_fft.h"

#define SSL100_FFT 8192
#define SSL100_FRAME (SSL100_FFT / 2)
#define SSL100_BINS (SSL100_FFT / 2 + 1)
#define SSL100_HISTORY 20

enum ssl100_state {
	SSL100_SPEECH,
	SSL100_SILENCE,
};

struct ssl100 {
	int resolution;
	int sources;
	int sample_rate;
	int bits;
	int vad_threshold;
	int low;
	int high;
	int interval;
	int track_speed;
	int history_length;
	int mics;
	float sound_speed;
	int azimuth;
	int range;
	int frame_index;
	int bins;
	float radius;
	int history_count;
	int history[SSL100_HISTORY];
	float distance[SSL_MAX_MIC_CHANNEL_NUM];
	float alpha;
	float update_threshold;
	struct fft *fft;
	float work[SSL_MAX_MIC_CHANNEL_NUM][SSL100_FFT] __attribute__((aligned(16)));
	float fft_in[SSL_MAX_MIC_CHANNEL_NUM][SSL100_FFT];
	float fft_out[SSL_MAX_MIC_CHANNEL_NUM][SSL100_FFT + 2];
	float srp_real[SSL100_BINS];
	float srp_imag[SSL100_BINS];
	float mic[SSL_MAX_MIC_CHANNEL_NUM][SSL_COORDINATE_DIM];
	SslMicGeometry_e geometry;
	float energy_threshold;
	int to_speech;
	int to_silence;
	int silent_frames;
	int speech_frames;
	int frames;
	enum ssl100_state state;
	FILE *dump;
};

#pragma GCC visibility push(hidden)

int ssl100_is_speech(struct ssl100 *s, const float *frame);
void ssl100_process(struct ssl100 *s);

#pragma GCC visibility pop

#endif
