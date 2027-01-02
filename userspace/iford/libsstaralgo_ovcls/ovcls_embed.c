#include <arm_neon.h>
#include <math.h>

#include "ovcls_internal.h"

#define MATCH_SCALE 100.0f

float embed_norm(const float *v)
{
	float32x4_t a = vmulq_f32(vld1q_f32(v), vld1q_f32(v));
	float32x4_t b = vmulq_f32(vld1q_f32(v + 4), vld1q_f32(v + 4));
	float32x2_t sum;
	int i;

	for (i = 8; i < EMBED_SIZE; i += 8) {
		float32x4_t c = vld1q_f32(v + i);
		float32x4_t d = vld1q_f32(v + i + 4);

		a = vaddq_f32(a, vmulq_f32(c, c));
		b = vaddq_f32(b, vmulq_f32(d, d));
	}
	a = vaddq_f32(a, b);
	sum = vpadd_f32(vget_low_f32(a), vget_high_f32(a));
	return sqrtf(vget_lane_f32(vpadd_f32(sum, sum), 0));
}

/* Divides by the length with one step of refinement, not exactly */
void embed_normalize(float *v)
{
	float32x4_t norm = vdupq_n_f32(embed_norm(v));
	float32x4_t inverse = vrecpeq_f32(norm);
	int i;

	inverse = vmulq_f32(vrecpsq_f32(norm, inverse), inverse);
	for (i = 0; i < EMBED_SIZE; i += 4)
		vst1q_f32(v + i, vmulq_f32(vld1q_f32(v + i), inverse));
}

/*
 * out = 100 * matrix * v, four columns at a time. The order of the additions depends on how the columns are
 * aligned to each other, as in Eigen
 */
void embed_match(const float *matrix, int rows, const float *v, float *out)
{
	int odd = rows & 1;
	int end = rows & ~3;
	int second = (-rows & 3) == 1 ? 3 : 1;
	int fourth = 4 - second;
	int i, k;

	for (i = 0; i < rows; i++)
		out[i] = 0.0f;
	for (k = 0; k < EMBED_SIZE; k += 4) {
		const float *a = matrix + k * rows;
		const float *b = matrix + (k + second) * rows;
		const float *c = matrix + (k + 2) * rows;
		const float *d = matrix + (k + fourth) * rows;
		float fa = v[k] * MATCH_SCALE;
		float fb = v[k + second] * MATCH_SCALE;
		float fc = v[k + 2] * MATCH_SCALE;
		float fd = v[k + fourth] * MATCH_SCALE;

		i = 0;
		if (odd) {
			int pairs = end > 11 ? (end - 4) & ~7 : 0;

			for (; i < pairs; i += 4) {
				float32x4_t sum = vld1q_f32(out + i);

				sum = vaddq_f32(sum, vmulq_n_f32(vld1q_f32(a + i), fa));
				sum = vaddq_f32(sum, vmulq_n_f32(vld1q_f32(b + i), fb));
				sum = vaddq_f32(sum, vmulq_n_f32(vld1q_f32(c + i), fc));
				sum = vaddq_f32(sum, vmulq_n_f32(vld1q_f32(d + i), fd));
				vst1q_f32(out + i, sum);
			}
		}
		for (; i < end; i += 4) {
			float32x4_t ab = vaddq_f32(vmulq_n_f32(vld1q_f32(a + i), fa), vmulq_n_f32(vld1q_f32(b + i), fb));
			float32x4_t cd = vaddq_f32(vmulq_n_f32(vld1q_f32(c + i), fc), vmulq_n_f32(vld1q_f32(d + i), fd));

			vst1q_f32(out + i, vaddq_f32(vld1q_f32(out + i), vaddq_f32(ab, cd)));
		}
		for (; i < rows; i++) {
			float sum = out[i] + a[i] * fa;

			sum += b[i] * fb;
			sum += c[i] * fc;
			out[i] = sum + d[i] * fd;
		}
	}
}

/* Softmax in place; the highest result and its place, 0 when none is above 0 */
int embed_best(float *score, int count, float *best)
{
	float sum = 0.0f;
	int at = 0;
	int i;

	for (i = 0; i < count; i++) {
		score[i] = expf(score[i]);
		sum += score[i];
	}
	*best = 0.0f;
	for (i = 0; i < count; i++) {
		score[i] /= sum;
		if (score[i] > *best) {
			*best = score[i];
			at = i;
		}
	}
	return at;
}
