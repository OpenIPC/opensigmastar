#ifndef BF100_OMLSA_H
#define BF100_OMLSA_H

#define OMLSA_BINS 257
#define OMLSA_WINDOWS 8
#define OMLSA_WINDOW_FRAMES 15

/* Speech amplitude estimator with a noise estimate by improved minima controlled recursive averaging */
struct omlsa {
	unsigned long long frame;
	int window_frame;
	float intensity;
	float prior_snr[OMLSA_BINS];
	float clean_snr[OMLSA_BINS];
	float v[OMLSA_BINS];
	float post_snr[OMLSA_BINS];
	float min_ratio[OMLSA_BINS];
	float zeta[OMLSA_BINS];
	float absence[OMLSA_BINS];
	float presence[OMLSA_BINS];
	float smoothed[OMLSA_BINS];
	float s[OMLSA_BINS];
	float st[OMLSA_BINS];
	float s_min[OMLSA_BINS];
	float st_min[OMLSA_BINS];
	float s_window[OMLSA_BINS];
	float st_window[OMLSA_BINS];
	float noise_average[OMLSA_BINS];
	float noise[OMLSA_BINS];
	float s_history[OMLSA_WINDOWS][OMLSA_BINS];
	float st_history[OMLSA_WINDOWS][OMLSA_BINS];
};

#pragma GCC visibility push(hidden)

struct omlsa *omlsa_init(int intensity);
void omlsa_run(struct omlsa *o, const float *spectrum, float *gain);
void omlsa_free(struct omlsa *o);

#pragma GCC visibility pop

#endif
