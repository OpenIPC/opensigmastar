#ifndef BF100_H
#define BF100_H

#include <stdio.h>

#include "AudioBFProcess.h"
#include "audio_fft.h"
#include "audio_vad.h"
#include "bf100_omlsa.h"

#define BF100_MICS MAX_MIC_CHANNEL_NUM
#define BF100_FFT 512
#define BF100_FRAME 128
#define BF100_BINS (BF100_FFT / 2 + 1)

typedef float _Complex cfloat;

struct bf100_mvdr {
	cfloat covariance[BF100_BINS][BF100_MICS][BF100_MICS];
};

struct bf100_gsc {
	float mu;
	float alpha;
	cfloat filter[BF100_BINS][BF100_MICS];
	cfloat power[BF100_BINS];
};

/* Transfer function estimate of the microphones against the first one */
struct bf100_transfer {
	int ready;
	float alpha_s;
	float alpha_u;
	float mu;
	float phi_ss[BF100_BINS];
	cfloat ratio[BF100_BINS][BF100_MICS];
	cfloat phi_zz[BF100_BINS][BF100_MICS];
	cfloat phi_nn[BF100_BINS][BF100_MICS];
};

struct bf100_tf_gsc {
	float mu;
	float alpha;
	cfloat filter[BF100_BINS][BF100_MICS];
	float power[BF100_BINS];
	struct bf100_transfer transfer;
};

struct bf100 {
	int sample_rate;
	int bits;
	int mics;
	int sound_speed;
	int intensity;
	float vad_threshold;
	int angle;
	BfAlgorithm_e algorithm;
	float gain;
	BfMicGeometry_e geometry;
	float mic[BF100_MICS][COORDINATE_DIM];
	struct fft *fft;
	struct vad *vad;
	struct omlsa *omlsa;
	FILE *dump;
	float work[BF100_MICS][BF100_FFT];
	float fft_in[BF100_FFT];
	cfloat spectrum[BF100_MICS][BF100_BINS];
	cfloat steer[BF100_BINS][BF100_MICS];
	short out[BF100_FFT];
	union {
		struct bf100_mvdr mvdr;
		struct bf100_gsc gsc;
		struct bf100_tf_gsc tf_gsc;
	};
};

#pragma GCC visibility push(hidden)

void bf100_setup(struct bf100 *b);
void bf100_process(struct bf100 *b);
void bf100_invert(cfloat *inverse, cfloat *a, int n);
void bf100_multiply(cfloat *y, const cfloat *a, const cfloat *x, int n);
cfloat bf100_dot(const cfloat *a, const cfloat *b, int n);
cfloat bf100_dot_conj(const cfloat *a, const cfloat *b, int n);

#pragma GCC visibility pop

#endif
