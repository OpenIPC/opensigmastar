#ifndef AUDIO_MCRA2_H
#define AUDIO_MCRA2_H

struct mcra2_config {
	int sample_rate;
	int bins;
};

/* Noise estimate by minima controlled recursive averaging, second version of the method */
struct mcra2 {
	unsigned long long frame;
	int bins;
	float ad;
	float ap;
	float beta;
	float beta1;
	float gamma;
	float alpha;
	float *delta;
	float *spectrum;
	float *noise;
	float *pk;
	float *pxk_old;
	float *pxk;
	float *pnk_old;
	float *pnk;
	float *adk;
	float *srk;
	float *ikl;
};

#pragma GCC visibility push(hidden)

struct mcra2 *mcra2_init(const struct mcra2_config *config);
void mcra2_run(struct mcra2 *m, const float *spectrum);
void mcra2_free(struct mcra2 *m);

#pragma GCC visibility pop

#endif
