#include <complex.h>
#include <math.h>
#include <string.h>

#include "bf100.h"
#include "bf100_neon.h"

#define SMALL 1e-11f
#define MVDR_KEEP 0.99f
#define MVDR_TAKE 0.01f
#define DIAGONAL_LOAD 0.0001

#define LDC(p) vld1q_f32((const float *)(p))
#define STC(p, v) vst1q_f32((float *)(p), (v))

static cfloat scale(cfloat a, float s)
{
	return CMPLXF(crealf(a) * s, cimagf(a) * s);
}

static float square(cfloat a)
{
	return cimagf(a) * cimagf(a) + crealf(a) * crealf(a);
}

/* Phase of a plane wave from b->angle at each microphone */
static void steer(struct bf100 *b)
{
	const float32x4_t speed = V((float)b->sound_speed);
	float delay[BF100_MICS + 2] = { 0 };
	int whole = b->mics & ~3;
	int k;
	int m;

	if (b->geometry == IAA_BF_LINEAR_ARRAY) {
		float direction = cos(b->angle * M_PI / 180.0);

		for (m = 0; m < b->mics; m++)
			delay[m] = direction * (b->mic[m][0] - b->mic[0][0]);
		for (m = 0; m < whole; m += 4)
			vst1q_f32(delay + m, neon_divide(vld1q_f32(delay + m), speed));
		for (; m < b->mics; m++)
			delay[m] /= b->sound_speed;
	} else if (b->geometry == IAA_BF_CIRCULAR_ARRAY) {
		float radius = fabsf(b->mic[0][0]);
		float direction = b->angle * M_PI / 180.0;
		float side[BF100_MICS + 2];

		for (m = 0; m < b->mics; m++)
			side[m] = b->mic[m][1];
		for (m = 0; m < whole; m += 4)
			vst1q_f32(side + m, neon_divide(vmulq_f32(vld1q_f32(side + m), V((float)M_PI)), V(180.0f)));
		for (; m < b->mics; m++)
			side[m] = side[m] * (float)M_PI / 180.0f;
		for (m = 0; m < b->mics; m++)
			delay[m] = cosf(direction - side[m]);
		for (m = 0; m < whole; m += 4)
			vst1q_f32(delay + m, neon_divide(vmulq_f32(V(radius), vld1q_f32(delay + m)), speed));
		for (; m < b->mics; m++)
			delay[m] = radius * delay[m] / b->sound_speed;
	} else {
		printf("Wrong microphone array geometry!\n");
		return;
	}
	for (k = 0; k < BF100_BINS; k++) {
		float omega = k * (2 * M_PI) * b->sample_rate * (1.0 / BF100_FFT);

		for (m = 0; m < b->mics; m++) {
			float phase = omega * delay[m];

			b->steer[k][m] = CMPLXF(cosf(phase), -sinf(phase));
		}
	}
}

static void detect_voice(struct bf100 *b)
{
	float power[BF100_BINS];
	int k;

	for (k = 0; k < BF100_BINS; k++)
		power[k] = square(b->spectrum[0][k]);
	vad_run(b->vad, power, 0.0f);
}

static void fixed_beam(struct bf100 *b, cfloat *y)
{
	int k;
	int m;

	steer(b);
	for (k = 0; k < BF100_BINS; k++) {
		cfloat sum = b->steer[k][0] * b->spectrum[0][k];

		for (m = 1; m < b->mics; m++)
			sum += b->steer[k][m] * b->spectrum[m][k];
		y[k] = CMPLXF(crealf(sum) / b->mics, cimagf(sum) / b->mics);
	}
}

static void mvdr(struct bf100 *b, cfloat *y)
{
	struct bf100_mvdr *s = &b->mvdr;
	int n = b->mics;
	int i;
	int j;
	int k;

	steer(b);
	detect_voice(b);
	for (k = 0; k < BF100_BINS; k++) {
		cfloat *covariance = s->covariance[k][0];
		cfloat a[BF100_MICS * BF100_MICS];
		cfloat inverse[BF100_MICS * BF100_MICS];
		cfloat w[BF100_MICS];
		cfloat power;
		cfloat sum;

		if (b->vad->result == VAD_SPEECH) {
			float trace = 0.0f;
			cfloat factor;

			for (j = 0; j < n; j++)
				for (i = 0; i < n; i++)
					a[j * n + i] = b->spectrum[i][k] * conjf(b->spectrum[j][k]);
			trace = crealf(a[0]);
			for (i = 1; i < n; i++)
				trace += crealf(a[i * n + i]);
			factor = 1.0f / trace;
			for (i = 0; i < n * n; i++)
				a[i] *= factor;
			for (i = 0; i < n * n; i++)
				covariance[i] = scale(covariance[i], MVDR_KEEP) + scale(a[i], MVDR_TAKE);
		}
		memcpy(a, covariance, n * n * sizeof(*a));
		for (i = 0; i < n; i++)
			a[i * n + i] = CMPLXF(crealf(a[i * n + i]) + DIAGONAL_LOAD, cimagf(a[i * n + i]));
		bf100_invert(inverse, a, n);
		bf100_multiply(w, inverse, b->steer[k], n);
		power = 0;
		{
			float32x4_t pairs = V(0.0f);
			float32x2_t two;

			for (i = 0; i + 2 <= n; i += 2)
				pairs = vaddq_f32(pairs, neon_cmul(neon_conj(LDC(b->steer[k] + i)), LDC(w + i)));
			two = vadd_f32(vget_low_f32(pairs), vget_high_f32(pairs));
			vst1_f32((float *)&power, two);
			for (; i < n; i++)
				power += conjf(b->steer[k][i]) * w[i];
		}
		power = (cfloat)1.0f / power;
		for (i = 0; i < n; i++)
			w[i] *= power;
		sum = b->spectrum[0][k] * conjf(w[0]);
		for (i = 1; i < n; i++)
			sum += b->spectrum[i][k] * conjf(w[i]);
		y[k] = sum;
	}
}

static void gsc(struct bf100 *b, cfloat *y)
{
	struct bf100_gsc *s = &b->gsc;
	cfloat blocked[BF100_BINS][BF100_MICS];
	int n = b->mics - 1;
	int i;
	int k;

	fixed_beam(b, y);
	detect_voice(b);
	for (k = 0; k < BF100_BINS; k++) {
		float power = 0.0f;

		for (i = 0; i < n; i++) {
			blocked[k][i] = b->spectrum[i][k] - b->spectrum[i + 1][k];
			power += square(blocked[k][i]);
		}
		y[k] -= bf100_dot(s->filter[k], blocked[k], n);
		s->power[k] = CMPLXF((1.0f - s->alpha) * power + s->alpha * crealf(s->power[k]),
				     s->alpha * cimagf(s->power[k]));
	}
	if (b->vad->result == VAD_SPEECH)
		return;
	for (i = 0; i < n; i++) {
		cfloat step[BF100_BINS];

		for (k = 0; k < BF100_BINS; k++)
			step[k] = blocked[k][i] * conjf(y[k]);
		for (k = 0; k + 2 <= BF100_BINS; k += 2)
			STC(step + k, neon_cdiv(LDC(step + k), LDC(s->power + k)));
		for (; k < BF100_BINS; k++)
			step[k] /= s->power[k];
		for (k = 0; k < BF100_BINS; k++)
			s->filter[k][i] += scale(step[k], s->mu);
	}
}

static void estimate_transfer(struct bf100 *b, const cfloat *y)
{
	struct bf100_transfer *s = &b->tf_gsc.transfer;
	const float *indicator = b->vad->noise->ikl;
	float power[BF100_BINS];
	float gain[BF100_BINS];
	int i;
	int k;

	for (k = 0; k < BF100_BINS; k++)
		power[k] = square(y[k]);
	if (!s->ready) {
		for (i = 1; i < b->mics; i++) {
			for (k = 0; k < BF100_BINS; k++) {
				s->phi_zz[k][i] = b->spectrum[i][k] * conjf(b->spectrum[0][k]);
				s->phi_nn[k][i] = s->phi_zz[k][i];
			}
		}
		memcpy(s->phi_ss, power, sizeof(power));
		s->ready = 1;
		return;
	}
	omlsa_run(b->omlsa, power, gain);
	for (k = 0; k < BF100_BINS; k++)
		power[k] = square(scale(y[k], gain[k]));
	FOR_BINS(s->phi_ss, vaddq_f32(vmulq_f32(V(s->alpha_s), LD(s->phi_ss)),
				      vmulq_f32(V(1.0f - s->alpha_s), vmulq_f32(LD(indicator), LD(power)))),
		 s->alpha_s * s->phi_ss[k] + (1.0f - s->alpha_s) * (indicator[k] * power[k]));
	for (i = 1; i < b->mics; i++) {
		for (k = 0; k < BF100_BINS; k++) {
			cfloat cross = b->spectrum[i][k] * conjf(b->spectrum[0][k]);
			cfloat error;

			s->phi_zz[k][i] = scale(s->phi_zz[k][i], s->alpha_s) + scale(cross, 1.0f - s->alpha_s);
			s->phi_nn[k][i] = scale(s->phi_nn[k][i], s->alpha_u) + scale(cross, 1.0f - s->alpha_u);
			error = s->phi_zz[k][i] - s->phi_nn[k][i] - scale(s->ratio[k][i], s->phi_ss[k]);
			error = scale(error, indicator[k]) / (cfloat)(s->phi_ss[k] + SMALL);
			s->ratio[k][i] += scale(error, s->mu);
		}
	}
}

static void tf_gsc(struct bf100 *b, cfloat *y)
{
	struct bf100_tf_gsc *s = &b->tf_gsc;
	cfloat blocked[BF100_BINS][BF100_MICS];
	float power[BF100_BINS];
	int n = b->mics - 1;
	int i;
	int k;

	detect_voice(b);
	for (k = 0; k < BF100_BINS; k++) {
		const cfloat *ratio = s->transfer.ratio[k];
		cfloat beam[BF100_MICS];
		cfloat z[BF100_MICS];
		float norm = square(ratio[0]);

		for (i = 0; i < b->mics; i++)
			z[i] = b->spectrum[i][k];
		for (i = 1; i < b->mics; i++)
			norm += square(ratio[i]);
		norm = sqrtf(norm);
		for (i = 0; i < b->mics; i++)
			beam[i] = CMPLXF(crealf(ratio[i]) / norm, cimagf(ratio[i]) / norm);
		y[k] = bf100_dot(beam, z, b->mics);
		for (i = 0; i < n; i++)
			blocked[k][i] = z[i + 1] - ratio[i] * z[0];
		y[k] -= bf100_dot_conj(s->filter[k], blocked[k], n);
		power[k] = square(z[0]);
		for (i = 1; i < b->mics; i++)
			power[k] += square(z[i]);
	}
	FOR_BINS(s->power, vaddq_f32(vmulq_f32(V(s->alpha), LD(s->power)), vmulq_f32(V(1.0f - s->alpha), LD(power))),
		 s->alpha * s->power[k] + (1.0f - s->alpha) * power[k]);
	if (b->vad->result == VAD_SPEECH) {
		estimate_transfer(b, y);
		return;
	}
	for (i = 0; i < n; i++) {
		for (k = 0; k < BF100_BINS; k++) {
			cfloat step = blocked[k][i] * conjf(y[k]) / (cfloat)(s->power[k] + SMALL);

			s->filter[k][i] += scale(step, s->mu);
		}
	}
}

void bf100_setup(struct bf100 *b)
{
	struct bf100_transfer *t = &b->tf_gsc.transfer;
	float x;
	int i;
	int k;

	b->angle = 90;
	memset(b->work, 0, sizeof(b->work));
	memset(b->spectrum, 0, sizeof(b->spectrum));
	memset(b->steer, 0, sizeof(b->steer));
	memset(b->out, 0, sizeof(b->out));
	switch (b->algorithm) {
	case IAA_ADAPTIVE_BF:
		memset(&b->mvdr, 0, sizeof(b->mvdr));
		break;
	case IAA_ADAPTIVE_FAST_BF:
		memset(&b->gsc, 0, sizeof(b->gsc));
		b->gsc.mu = 3e-4f;
		b->gsc.alpha = 0.98f;
		break;
	case IAA_ADAPTIVE_NORMAL_BF:
		memset(&b->tf_gsc, 0, sizeof(b->tf_gsc));
		b->tf_gsc.mu = 3e-4f;
		b->tf_gsc.alpha = 0.98f;
		x = b->sample_rate * 0.2f / BF100_FRAME;
		t->alpha_s = (x - 1.0f) / (x + 1.0f);
		t->alpha_u = 0.85f;
		t->mu = 3e-4f;
		for (k = 0; k < BF100_BINS; k++)
			for (i = 0; i < BF100_MICS; i++)
				t->ratio[k][i] = 1.0f;
		break;
	default:
		break;
	}
}

void bf100_process(struct bf100 *b)
{
	cfloat y[BF100_BINS];
	float samples[BF100_FFT + 2];
	int k;

	switch (b->algorithm) {
	case IAA_ADAPTIVE_BF:
		mvdr(b, y);
		break;
	case IAA_ADAPTIVE_NORMAL_BF:
		tf_gsc(b, y);
		break;
	case IAA_ADAPTIVE_FAST_BF:
		gsc(b, y);
		break;
	default:
		fixed_beam(b, y);
		break;
	}
	if (b->intensity) {
		float power[BF100_BINS];
		float gain[BF100_BINS];

		for (k = 0; k < BF100_BINS; k++)
			power[k] = square(y[k]);
		omlsa_run(b->omlsa, power, gain);
		for (k = 0; k < BF100_BINS; k++)
			y[k] = scale(y[k], gain[k]);
	}
	fft_run(b->fft, (float *)y, samples, FFT_BACKWARD);
	for (k = 0; k < BF100_FFT; k++)
		b->out[k] += (short)(int)(samples[k] * b->gain);
}
