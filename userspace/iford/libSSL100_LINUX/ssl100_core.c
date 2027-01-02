#include <math.h>
#include <string.h>

#include "ssl100.h"

#define DEGREES(x) ((x) * M_PI / 180)

static void sort(int *v, int left, int right)
{
	int middle;
	int i;
	int j;
	int t;

	if (left >= right)
		return;
	middle = v[(left + right) / 2];
	i = left - 1;
	j = right + 1;
	while (1) {
		while (v[++i] < middle)
			;
		while (v[--j] > middle)
			;
		if (i >= j)
			break;
		t = v[i];
		v[i] = v[j];
		v[j] = t;
	}
	sort(v, left, i - 1);
	sort(v, j + 1, right);
}

/* Steered response power with phase transform: adds one microphone, delayed by tau, to the sum */
static void add_mic(struct ssl100 *s, int ref, int mic, float tau)
{
	const float *a = s->fft_out[ref];
	const float *b = s->fft_out[mic];
	int k;

	for (k = s->low; k <= s->high; k++) {
		double phase = 2 * M_PI * s->sample_rate * k * tau / SSL100_FFT;
		float steer_real = cos(phase);
		float steer_imag = -sin(phase);
		float real = a[2 * k] * b[2 * k] + a[2 * k + 1] * b[2 * k + 1];
		float imag = a[2 * k] * b[2 * k + 1] - a[2 * k + 1] * b[2 * k];
		float phat = sqrtf(real * real + imag * imag);

		real /= phat;
		imag /= phat;
		s->srp_real[k] += real * steer_real - imag * steer_imag;
		s->srp_imag[k] += real * steer_imag + imag * steer_real;
	}
}

static float power(const struct ssl100 *s)
{
	float sum = 0.0f;
	int k;

	for (k = s->low; k <= s->high; k++)
		sum += s->srp_real[k] * s->srp_real[k] + s->srp_imag[k] * s->srp_imag[k];
	return sum;
}

static void linear(struct ssl100 *s)
{
	float best = 0.0f;
	int doa = 0;
	int angle;
	int m;

	for (angle = 0; angle <= s->range; angle += s->resolution) {
		float theta = DEGREES(angle);
		float srp;

		memset(s->srp_real, 0, sizeof(s->srp_real));
		memset(s->srp_imag, 0, sizeof(s->srp_imag));
		for (m = 0; m < s->mics; m++)
			add_mic(s, 0, m, s->distance[m] * cos(theta) / s->sound_speed);
		srp = power(s);
		if (srp > best) {
			best = srp;
			doa = angle;
		}
	}
	s->azimuth = doa;
}

static void circular(struct ssl100 *s)
{
	const float elevation = M_PI / 2;
	float best = 0.0f;
	int doa = 0;
	int angle;
	int m;

	for (angle = 0; angle <= s->range; angle += s->resolution) {
		float theta = DEGREES(angle);
		float srp;

		memset(s->srp_real, 0, sizeof(s->srp_real));
		memset(s->srp_imag, 0, sizeof(s->srp_imag));
		for (m = 0; m < s->mics; m++)
			add_mic(s, 0, m, s->radius * sin(elevation) * cos(theta - s->distance[m]) / s->sound_speed);
		srp = power(s);
		if (srp > best) {
			best = srp;
			doa = angle;
		}
	}
	s->azimuth = doa;
}

/* The most frequent of the last directions */
static void smooth(struct ssl100 *s)
{
	int doa = s->azimuth;

	memmove(s->history, s->history + 1, (s->history_length - 1) * sizeof(int));
	s->history[s->history_length - 1] = doa;
	if (s->history_count >= s->history_length) {
		int v[SSL100_HISTORY] = { 0 };
		int most = 1;
		int count = 1;
		int i;

		s->history_count = 0;
		memcpy(v, s->history, s->history_length * sizeof(int));
		sort(v, 0, s->history_length - 1);
		for (i = 1; i < s->history_length; i++) {
			if (v[i] != v[i - 1]) {
				count = 1;
				continue;
			}
			count++;
			if (count > most) {
				most = count;
				doa = v[i];
			}
		}
	}
	s->azimuth = doa;
	s->history_count++;
}

void ssl100_process(struct ssl100 *s)
{
	if (s->geometry == IAA_SSL_LINEAR_ARRAY)
		linear(s);
	else
		circular(s);
	smooth(s);
}
