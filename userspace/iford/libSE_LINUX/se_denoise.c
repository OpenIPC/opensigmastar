#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "se.h"

#define BIAS 1.66f
#define MIN_RATIO_LIMIT 4.6f
#define ZETA_LIMIT 1.67f
#define NOISE_FLOOR 1e-10f
#define WINDOWS 8
#define WINDOW_FRAMES 15
#define LONG_KEEP 0.99f
#define PRIOR_SNR_FLOOR 0.015848933f
#define LOWEST_PRESENCE 0.005f
#define PRESENCE_LOW_DB (-10.0f)
#define PRESENCE_HIGH_DB (-5.0f)
#define LOCAL_WINDOW 3
#define GLOBAL_WINDOW 31

/* Speech amplitude estimator with a noise estimate by improved minima controlled recursive averaging */
struct se_denoise {
	unsigned long long frame;
	int window_frame;
	float noise_factor;
	float suppression;
	int first_bin;
	int last_bin;
	float keep;
	float peak_db;
	float average;
	float s[SE_BINS];
	float s_min[SE_BINS];
	float s_window[SE_BINS];
	float st[SE_BINS];
	float st_min[SE_BINS];
	float st_window[SE_BINS];
	float s_history[SE_BINS][WINDOWS];
	float st_history[SE_BINS][WINDOWS];
	float noise_average[SE_BINS];
	float noise_long[SE_BINS];
	float noise[SE_BINS];
	float smoothed[SE_BINS];
	float local[SE_BINS];
	float global[SE_BINS];
	float post_snr[SE_BINS];
	float v[SE_BINS];
	float average_snr[SE_BINS];
	float prior_snr[SE_BINS];
	float clean_snr[SE_BINS];
};

static const float local_window[LOCAL_WINDOW] = { 0.25f, 0.5f, 0.25f };

static const float global_window[GLOBAL_WINDOW] = {
	0.00060046f, 0.0023787646f, 0.0052665747f, 0.0091529135f, 0.01388843f, 0.019291142f, 0.025153428f, 0.03125f,
	0.03734657f, 0.043208856f, 0.04861157f, 0.05334709f, 0.057233427f, 0.060121235f, 0.06189954f, 0.0625f,
	0.06189954f, 0.060121235f, 0.057233427f, 0.05334709f, 0.04861157f, 0.043208856f, 0.03734657f, 0.03125f,
	0.025153428f, 0.019291142f, 0.01388843f, 0.0091529135f, 0.0052665747f, 0.0023787646f, 0.00060046f,
};

/* Full convolution, n + width - 1 results */
static void convolve(float *out, const float *in, int n, const float *window, int width)
{
	int i;
	int j;

	for (i = 0; i < n + width - 1; i++) {
		out[i] = 0.0f;
		for (j = i < width ? 0 : i - width + 1; j <= i && j < n; j++)
			out[i] += in[j] * window[i - j];
	}
}

/* Exponential integral E1 for x > 0 */
static float exponential_integral(double x)
{
	static const double p[9] = {
		-3.602693626336023e-09, -4.81953845214096e-07, -2.569498322115933e-05, -0.000697379085953419,
		-0.01019573529845792, -0.07811863559248197, -0.3012432892762715, -0.7773807325735529, 8.267661952366478,
	};
	double x2 = x * x;
	double x4 = x2 * x2;
	double x5 = x2 * x * x2;
	double x6 = x2 * x2 * x2;
	double border = x2 * x6 * p[0] + x2 * x5 * p[1] + x6 * p[2] + x5 * p[3] + x4 * p[4] + x * x2 * p[5] +
			x2 * p[6] + x * p[7] + p[8];
	double fraction;

	if (border >= 0.0) {
		double sum = -0.5772156649015329 - log(x);
		double term = x;
		double add = x;
		int i;

		for (i = 2;; i++) {
			double size = fabs(sum);
			double precision = 2.2204e-16;
			double power = 1.0;

			if (size > 1.0) {
				while (power < size) {
					power *= 2.0;
					precision *= 2.0;
				}
			} else {
				while (power > size) {
					power *= 0.5;
					precision *= 0.5;
				}
			}
			if (fabs(add) <= precision)
				break;
			sum += add;
			term = -x * term / i;
			add = term / i;
		}
		return sum;
	}
	fraction = 1.0 / x;
	return exp(-x) * fraction;
}

struct se_denoise *se_denoise_init(int sample_rate, int fft_length, int intensity)
{
	static const float factors[11][2] = {
		{ 0.0f, 0.0f }, { 0.5f, 2.0f }, { 0.75f, 4.0f }, { 1.2f, 6.0f }, { 1.4685f, 1.0f }, { 1.4685f, 10.0f },
		{ 1.6685f, 20.0f }, { 1.7324f, 100.0f }, { 2.0f, 200.0f }, { 2.5f, 300.0f }, { 3.0f, 1000.0f },
	};
	struct se_denoise *d = calloc(1, sizeof(*d));
	float rate = sample_rate / 16000.0;
	float window;
	int k;

	if (!d)
		return NULL;
	d->frame = 1;
	d->first_bin = round(500.0 / sample_rate * fft_length);
	d->last_bin = round(3500.0 / sample_rate * fft_length);
	window = pow(2.0, round(log2(rate * 512.0f)));
	d->keep = pow(0.9f, window / 512.0f * rate);
	d->noise_factor = factors[intensity][0];
	d->suppression = factors[intensity][1];
	for (k = 0; k < SE_BINS; k++)
		d->clean_snr[k] = 1.0f;
	return d;
}

void se_denoise_free(struct se_denoise *d)
{
	free(d);
}

static float smaller(float a, float b)
{
	return a < b ? a : b;
}

static float mix(float keep, float old, float value)
{
	return keep * old + (1.0f - keep) * value;
}

static void track_minimum(float *min, float *window, const float *a, int start)
{
	int k;

	for (k = 0; k < SE_BINS; k++) {
		min[k] = start ? a[k] : smaller(min[k], a[k]);
		window[k] = start ? a[k] : smaller(window[k], a[k]);
	}
}

static void next_window(float history[SE_BINS][WINDOWS], float *min, float *window, const float *a, int start)
{
	int i;
	int k;

	for (k = 0; k < SE_BINS; k++) {
		float *h = history[k];

		if (start) {
			for (i = 0; i < WINDOWS; i++)
				h[i] = a[k];
			continue;
		}
		memmove(h + 1, h, (WINDOWS - 1) * sizeof(*h));
		h[0] = window[k];
		min[k] = window[k];
		for (i = WINDOWS - 1; i >= 0; i--)
			min[k] = smaller(h[i], min[k]);
		window[k] = a[k];
	}
}

/* Smoothed spectrum of the bins and their neighbours that hold noise only */
static void average_noise_bins(struct se_denoise *d, const float *power, float *out)
{
	float noise[SE_BINS];
	float count[SE_BINS + LOCAL_WINDOW - 1];
	float sum[SE_BINS + LOCAL_WINDOW - 1];
	int k;

	for (k = 0; k < SE_BINS; k++)
		noise[k] = power[k] < d->s_min[k] * (MIN_RATIO_LIMIT * BIAS) &&
			   d->s[k] < d->s_min[k] * (ZETA_LIMIT * BIAS) ? 1.0f : 0.0f;
	convolve(count, noise, SE_BINS, local_window, LOCAL_WINDOW);
	for (k = 0; k < SE_BINS; k++)
		noise[k] = power[k] * noise[k];
	convolve(sum, noise, SE_BINS, local_window, LOCAL_WINDOW);
	for (k = 0; k < SE_BINS; k++)
		out[k] = count[k + 1] != 0.0f ? sum[k + 1] / count[k + 1] : d->st[k];
}

static float speech_presence(const struct se_denoise *d, float power, int k)
{
	float min = d->st_min[k] > NOISE_FLOOR ? d->st_min[k] : NOISE_FLOOR;
	float ratio = power / BIAS / min;
	float zeta = d->s[k] / BIAS / min;
	float absence;

	if (ratio > 1.0f && ratio < 3.0f && zeta < ZETA_LIMIT) {
		absence = (3.0f - ratio) / 2.0f;
		return 1.0f / (1.0f + absence / (1.0f - absence) * (1.0f + d->prior_snr[k]) * (float)exp(-d->v[k]));
	}
	return ratio >= 3.0f || zeta >= ZETA_LIMIT ? 1.0f : 0.0f;
}

static void estimate_noise(struct se_denoise *d, const float *power)
{
	float around[SE_BINS + LOCAL_WINDOW - 1];
	float average[SE_BINS];
	int start = d->frame < WINDOW_FRAMES;
	int k;

	if (d->frame == 1) {
		memcpy(d->noise, power, sizeof(d->noise));
		memcpy(d->noise_average, power, sizeof(d->noise_average));
	}
	convolve(around, power, SE_BINS, local_window, LOCAL_WINDOW);
	if (d->frame == 1) {
		memcpy(d->smoothed, power, sizeof(d->smoothed));
		memcpy(d->s, around + 1, sizeof(d->s));
		memcpy(d->st, around + 1, sizeof(d->st));
	} else {
		for (k = 0; k < SE_BINS; k++)
			d->s[k] = mix(d->keep, d->s[k], around[k + 1]);
	}
	track_minimum(d->s_min, d->s_window, d->s, start);
	average_noise_bins(d, power, average);
	if (start) {
		memcpy(d->st, d->s, sizeof(d->st));
	} else {
		for (k = 0; k < SE_BINS; k++)
			d->st[k] = mix(d->keep, d->st[k], average[k]);
	}
	track_minimum(d->st_min, d->st_window, d->st, start);
	for (k = 0; k < SE_BINS; k++) {
		float presence = speech_presence(d, power[k], k);
		float keep = d->keep + (1.0f - d->keep) * presence;

		d->noise_average[k] = mix(keep, d->noise_average[k], power[k]);
		if (start) {
			d->noise_long[k] = d->noise_average[k];
		} else {
			keep = LONG_KEEP + (1.0f - LONG_KEEP) * presence;
			d->noise_long[k] = mix(keep, d->noise_long[k], power[k]);
		}
	}
	if (++d->window_frame == WINDOW_FRAMES) {
		d->window_frame = 0;
		next_window(d->s_history, d->s_min, d->s_window, d->s, d->frame == WINDOW_FRAMES);
		next_window(d->st_history, d->st_min, d->st_window, d->st, d->frame == WINDOW_FRAMES);
	}
	for (k = 0; k < SE_BINS; k++)
		d->noise[k] = d->noise_factor * d->noise_average[k];
	if (d->frame < 100)
		d->frame++;
}

/* 0.005 to 1 from the level of the averaged signal to noise ratio */
static float presence_from_level(float test, float snr)
{
	float db = test > 0.0f ? (float)log10(snr) * 10.0f : -100.0f;

	if (db <= PRESENCE_LOW_DB)
		return LOWEST_PRESENCE;
	if (db < PRESENCE_HIGH_DB)
		return LOWEST_PRESENCE + (db + 10.0f) / 5.0f * 0.995f;
	return 1.0f;
}

static float frame_presence(struct se_denoise *d, float before)
{
	float db = d->average > 0.0f ? (float)log10(d->average) * 10.0f : -100.0f;

	if (db <= PRESENCE_LOW_DB)
		return LOWEST_PRESENCE;
	if (before <= d->average) {
		d->peak_db = db > 0.0f ? db < 10.0f ? db : 10.0f : 0.0f;
		return 1.0f;
	}
	if (db >= d->peak_db - 5.0f)
		return 1.0f;
	if (db <= d->peak_db - 10.0f)
		return LOWEST_PRESENCE;
	return LOWEST_PRESENCE + (db + 10.0f - d->peak_db) / 5.0f * 0.995f;
}

static void estimate_presence(struct se_denoise *d)
{
	float around[SE_BINS + LOCAL_WINDOW - 1];
	float wide[SE_BINS + GLOBAL_WINDOW - 1];
	float sum = 0.0f;
	int k;

	convolve(around, d->average_snr, SE_BINS, local_window, LOCAL_WINDOW);
	convolve(wide, d->average_snr, SE_BINS, global_window, GLOBAL_WINDOW);
	for (k = 0; k < SE_BINS; k++) {
		d->local[k] = presence_from_level(around[k], around[k + 1]);
		d->global[k] = presence_from_level(wide[k], wide[k + GLOBAL_WINDOW / 2]);
	}
	for (k = 2; k < d->first_bin + d->last_bin - 3; k++)
		sum += d->local[k];
	sum /= d->first_bin + d->last_bin - 5;
	if (sum < 0.25f)
		for (k = d->first_bin; k < d->last_bin; k++)
			d->local[k] = LOWEST_PRESENCE;
	if (sum < 0.5f && d->frame > 120) {
		for (k = 8; k < SE_BINS - 8; k++) {
			if (d->noise_long[k] > 2.5f * (d->noise_long[k] + d->noise_long[k - 2])) {
				d->local[k + 6] = LOWEST_PRESENCE;
				d->local[k + 7] = LOWEST_PRESENCE;
				d->local[k + 8] = LOWEST_PRESENCE;
			}
		}
	}
}

static void update_snr(struct se_denoise *d, const float *power)
{
	int k;

	for (k = 0; k < SE_BINS; k++) {
		float snr;

		d->post_snr[k] = power[k] / (d->noise[k] > NOISE_FLOOR ? d->noise[k] : NOISE_FLOOR);
		snr = d->post_snr[k] - 1.0f > 0.0f ? d->post_snr[k] - 1.0f : 0.0f;
		snr = mix(d->keep, d->clean_snr[k], snr);
		d->prior_snr[k] = snr > PRIOR_SNR_FLOOR ? snr : PRIOR_SNR_FLOOR;
		d->v[k] = d->post_snr[k] * d->prior_snr[k] / (1.0f + d->prior_snr[k]);
	}
}

static float speech_gain(float snr, float v)
{
	if (v > 5.0f)
		return snr / (1.0f + snr);
	if (v < 5.0f && v > 0.0f)
		return snr / (1.0f + snr) * (float)exp(0.5 * exponential_integral(v));
	return 1.0f;
}

static void compute_gain(struct se_denoise *d, const float *power, float *gain)
{
	float noise[SE_BINS];
	float before = d->average;
	float frame;
	int k;

	d->average = 0.0f;
	for (k = 0; k < SE_BINS; k++) {
		d->average_snr[k] = mix(d->keep, d->average_snr[k], d->prior_snr[k]);
		if (k > 1)
			d->average += d->average_snr[k];
	}
	d->average /= SE_BINS - 2;
	estimate_presence(d);
	frame = frame_presence(d, before);
	update_snr(d, power);
	memcpy(noise, d->noise, sizeof(noise));
	for (k = 3; k < SE_BINS - 3; k++)
		noise[k] = smaller(d->noise[k + 3], smaller(d->noise[k - 3], d->noise[k]));
	for (k = 0; k < SE_BINS; k++) {
		float absence = 1.0f - d->global[k] * frame * d->local[k];
		float presence = 0.0f;
		float speech = speech_gain(d->prior_snr[k], d->v[k]);
		float silence;

		if (absence < 0.9f)
			presence = 1.0f / (1.0f + absence / (1.0f - absence) * (1.0f + d->prior_snr[k]) *
						  (float)exp(-d->v[k]));
		d->smoothed[k] = 0.8f * d->smoothed[k] + 0.2f * power[k];
		silence = (float)sqrt(noise[k] / (d->smoothed[k] * d->suppression + NOISE_FLOOR)) * 0.1259f;
		gain[k] = powf(speech, presence) * powf(silence, 1.0f - presence);
		d->clean_snr[k] = speech * speech * d->post_snr[k];
		gain[k] = gain[k] < 1.0f ? gain[k] : 1.0f;
		gain[k] = gain[k] > 0.0f ? gain[k] : 0.0f;
	}
}

void se_denoise_run(struct se_denoise *d, const float *power, float *gain)
{
	estimate_noise(d, power);
	compute_gain(d, power, gain);
}
