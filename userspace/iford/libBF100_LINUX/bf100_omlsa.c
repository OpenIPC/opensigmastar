#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "bf100.h"
#include "bf100_neon.h"

#define MIN_RATIO_LIMIT 4.6
#define ZETA_LIMIT 1.67
#define BIAS 1.66f
#define NOISE_FLOOR 1e-10f
#define PRIOR_SNR_FLOOR 0.0158f
#define LOWEST_GAIN 0.12569805089976535

struct omlsa *omlsa_init(int intensity)
{
	static const float factor[] = { 0.0f, 0.1f, 0.5f, 1.0f, 1.25f, 1.5f, 2.0f, 2.5f, 3.0f, 4.0f, 5.0f };
	struct omlsa *o = calloc(1, sizeof(*o));
	int k;

	if (!o)
		return NULL;
	o->intensity = factor[intensity];
	for (k = 0; k < OMLSA_BINS; k++)
		o->clean_snr[k] = 1.0f;
	o->frame = 1;
	return o;
}

void omlsa_free(struct omlsa *o)
{
	free(o);
}

static float32x4_t neon_exp(float32x4_t x)
{
	float32x4_t fx, m, y, z;

	x = vmaxq_f32(vminq_f32(x, V(88.37627f)), V(-88.37626f));
	fx = vmlaq_f32(V(0.5f), x, V(1.442695f));
	m = vcvtq_f32_s32(vcvtq_s32_f32(fx));
	m = vsubq_f32(m, vreinterpretq_f32_u32(vandq_u32(vcltq_f32(fx, m), vreinterpretq_u32_f32(V(1.0f)))));
	x = vmlsq_f32(x, m, V(0.693359375f));
	x = vmlsq_f32(x, m, V(-2.121944e-4f));
	z = vmulq_f32(x, x);
	y = vmlaq_f32(V(1.3981999e-3f), x, V(1.9875691e-4f));
	y = vmlaq_f32(V(8.333452e-3f), y, x);
	y = vmlaq_f32(V(4.1665796e-2f), y, x);
	y = vmlaq_f32(V(1.6666666e-1f), y, x);
	y = vmlaq_f32(V(0.5f), y, x);
	y = vmulq_f32(y, z);
	y = vaddq_f32(y, x);
	y = vaddq_f32(y, V(1.0f));
	return vmulq_f32(y, vreinterpretq_f32_s32(vshlq_n_s32(vaddq_s32(vcvtq_s32_f32(m), vdupq_n_s32(127)), 23)));
}

static float larger(float a, float b)
{
	return a < b ? b : a;
}

static float smaller(float a, float b)
{
	return b < a ? b : a;
}

static void smooth(float *d, const float *add, float keep, float take)
{
	FOR_BINS(d, vaddq_f32(vmulq_f32(V(keep), LD(d)), vmulq_f32(V(take), LD(add))), keep * d[k] + take * add[k]);
}

static void minimum(float *d, const float *a)
{
	FOR_BINS(d, vminq_f32(LD(d), LD(a)), smaller(d[k], a[k]));
}

static void divide(float *d, const float *a, const float *b)
{
	FOR_BINS(d, neon_divide(LD(a), LD(b)), a[k] / b[k]);
}

static void track_minimum(float *min, float *window, const float *a, int start)
{
	if (start) {
		memcpy(min, a, OMLSA_BINS * sizeof(*min));
		memcpy(window, a, OMLSA_BINS * sizeof(*window));
	} else {
		minimum(min, a);
		minimum(window, a);
	}
}

/* Both ratios to a tracked minimum, for the decision whether a bin holds speech */
static void minimum_ratios(struct omlsa *o, const float *spectrum, const float *min)
{
	float t[OMLSA_BINS];

	FOR_BINS(t, neon_divide(LD(spectrum), V(BIAS)), spectrum[k] / BIAS);
	divide(o->min_ratio, t, min);
	FOR_BINS(t, neon_divide(LD(o->s), V(BIAS)), o->s[k] / BIAS);
	divide(o->zeta, t, min);
}

static void update_snr(struct omlsa *o, const float *spectrum, float keep, float take)
{
	float t[OMLSA_BINS];

	FOR_BINS(t, vmaxq_f32(LD(o->noise), V(NOISE_FLOOR)), larger(o->noise[k], NOISE_FLOOR));
	divide(o->post_snr, spectrum, t);
	FOR_BINS(t, vsubq_f32(LD(o->post_snr), V(1.0f)), o->post_snr[k] - 1.0f);
	FOR_BINS(t, vmaxq_f32(LD(t), V(0.0f)), larger(t[k], 0.0f));
	FOR_BINS(o->prior_snr, vaddq_f32(vmulq_f32(V(keep), LD(o->clean_snr)), vmulq_f32(V(take), LD(t))),
		 keep * o->clean_snr[k] + take * t[k]);
	FOR_BINS(o->prior_snr, vmaxq_f32(LD(o->prior_snr), V(PRIOR_SNR_FLOOR)),
		 larger(o->prior_snr[k], PRIOR_SNR_FLOOR));
	FOR_BINS(t, vaddq_f32(LD(o->prior_snr), V(1.0f)), o->prior_snr[k] + 1.0f);
	FOR_BINS(o->v, vmulq_f32(LD(o->post_snr), LD(o->prior_snr)), o->post_snr[k] * o->prior_snr[k]);
	divide(o->v, o->v, t);
}

static void update_presence(struct omlsa *o)
{
	float t[OMLSA_BINS];
	float e[OMLSA_BINS];
	int i;

	FOR_BINS(o->absence, vsubq_f32(vmulq_f32(V(1.0f), V(3.0f)), LD(o->min_ratio)), 3.0f - o->min_ratio[k]);
	FOR_BINS(o->absence, neon_divide(LD(o->absence), V(2.0f)), o->absence[k] / 2.0f);
	for (i = 0; i < OMLSA_BINS; i++) {
		if (o->min_ratio[i] < 1.0f || o->min_ratio[i] < 3.0f || o->zeta[i] < ZETA_LIMIT)
			o->absence[i] = 1.0f;
		if (o->min_ratio[i] >= 3.0f || o->zeta[i] >= ZETA_LIMIT)
			o->absence[i] = 0.0f;
	}
	FOR_BINS(e, neon_exp(vmulq_f32(LD(o->v), V(-1.0f))), expf(-o->v[k]));
	FOR_BINS(e, vmulq_f32(LD(e), vaddq_f32(LD(o->prior_snr), V(1.0f))), e[k] * (o->prior_snr[k] + 1.0f));
	FOR_BINS(t, vsubq_f32(V(1.0f), LD(o->absence)), 1.0f - o->absence[k]);
	FOR_BINS(t, vmaxq_f32(LD(t), V(NOISE_FLOOR)), larger(t[k], NOISE_FLOOR));
	divide(t, o->absence, t);
	FOR_BINS(t, vaddq_f32(V(1.0f), vmulq_f32(LD(t), LD(e))), 1.0f + t[k] * e[k]);
	FOR_BINS(o->presence, neon_divide(V(1.0f), LD(t)), 1.0f / t[k]);
	for (i = 0; i < OMLSA_BINS; i++)
		if (o->min_ratio[i] >= 3.0f || o->zeta[i] >= ZETA_LIMIT)
			o->presence[i] = 1.0f;
}

static void update_noise(struct omlsa *o, const float *spectrum)
{
	float keep[OMLSA_BINS];
	float take[OMLSA_BINS];

	FOR_BINS(keep, vaddq_f32(V(0.85f), vmulq_f32(V(0.15f), LD(o->presence))), 0.85f + 0.15f * o->presence[k]);
	FOR_BINS(take, vsubq_f32(V(1.0f), LD(keep)), 1.0f - keep[k]);
	FOR_BINS(o->noise_average, vaddq_f32(vmulq_f32(LD(keep), LD(o->noise_average)), vmulq_f32(LD(take), LD(spectrum))),
		 keep[k] * o->noise_average[k] + take[k] * spectrum[k]);
	FOR_BINS(o->noise, vmulq_f32(LD(o->noise_average), V(2.0f)), o->noise_average[k] * 2.0f);
	FOR_BINS(o->noise, vmulq_f32(LD(o->noise), V(o->intensity)), o->noise[k] * o->intensity);
}

static void next_window(float history[OMLSA_WINDOWS][OMLSA_BINS], float *min, float *window, const float *a, int start)
{
	int i;

	if (start) {
		for (i = 0; i < OMLSA_WINDOWS; i++)
			memcpy(history[i], a, sizeof(history[i]));
		return;
	}
	memmove(history[0], history[1], (OMLSA_WINDOWS - 1) * sizeof(history[0]));
	memcpy(history[OMLSA_WINDOWS - 1], window, sizeof(history[0]));
	memcpy(min, history[0], sizeof(history[0]));
	for (i = 1; i < OMLSA_WINDOWS; i++)
		minimum(min, history[i]);
	memcpy(window, a, sizeof(history[0]));
}

void omlsa_run(struct omlsa *o, const float *spectrum, float *gain)
{
	float around[OMLSA_BINS];
	float silent[OMLSA_BINS];
	int k;

	around[0] = spectrum[0];
	for (k = 1; k < OMLSA_BINS - 1; k++)
		around[k] = spectrum[k - 1] * 0.25 + spectrum[k] * 0.5 + spectrum[k + 1] * 0.25;
	around[k] = spectrum[k];
	memcpy(o->smoothed, around, sizeof(o->smoothed));
	smooth(o->smoothed, o->smoothed, 0.9f, 0.1f);
	if (o->frame == 1) {
		memcpy(o->noise_average, spectrum, sizeof(o->noise_average));
		memcpy(o->noise, spectrum, sizeof(o->noise));
		memcpy(o->s, o->smoothed, sizeof(o->s));
		memcpy(o->st, o->smoothed, sizeof(o->st));
		track_minimum(o->s_min, o->s_window, o->smoothed, 1);
		track_minimum(o->st_min, o->st_window, o->smoothed, 1);
	}
	update_snr(o, spectrum, 0.92f, 0.08f);
	smooth(o->s, o->smoothed, 0.9f, 0.1f);
	track_minimum(o->s_min, o->s_window, o->s, o->frame < OMLSA_WINDOW_FRAMES);
	minimum_ratios(o, spectrum, o->s_min);
	for (k = 0; k < OMLSA_BINS; k++) {
		int noise = o->min_ratio[k] < MIN_RATIO_LIMIT || o->zeta[k] < ZETA_LIMIT;

		silent[k] = noise ? (float)(noise * spectrum[k] / (noise + 1e-10)) : o->st[k];
	}
	smooth(o->st, silent, 0.9f, 0.1f);
	track_minimum(o->st_min, o->st_window, o->st, o->frame < OMLSA_WINDOW_FRAMES + 1);
	minimum_ratios(o, spectrum, o->st_min);
	update_presence(o);
	update_noise(o, spectrum);
	if (o->window_frame == OMLSA_WINDOW_FRAMES) {
		o->window_frame = 0;
		next_window(o->s_history, o->s_min, o->s_window, o->s, o->frame == OMLSA_WINDOW_FRAMES + 1);
		next_window(o->st_history, o->st_min, o->st_window, o->st, o->frame == OMLSA_WINDOW_FRAMES + 1);
	}
	update_snr(o, spectrum, 0.92f, 0.08f);
	FOR_BINS(silent, vaddq_f32(LD(o->prior_snr), V(1.0f)), o->prior_snr[k] + 1.0f);
	divide(o->clean_snr, o->prior_snr, silent);
	FOR_BINS(silent, vsubq_f32(V(1.0f), LD(o->presence)), 1.0f - o->presence[k]);
	for (k = 0; k < OMLSA_BINS; k++)
		gain[k] = powf(o->clean_snr[k], o->presence[k]) * (float)pow(LOWEST_GAIN, silent[k]);
	FOR_BINS(o->clean_snr, vmulq_f32(LD(o->clean_snr), LD(o->clean_snr)), o->clean_snr[k] * o->clean_snr[k]);
	FOR_BINS(o->clean_snr, vmulq_f32(LD(o->clean_snr), LD(o->post_snr)), o->clean_snr[k] * o->post_snr[k]);
	o->window_frame++;
	if (o->frame < 100)
		o->frame++;
}
