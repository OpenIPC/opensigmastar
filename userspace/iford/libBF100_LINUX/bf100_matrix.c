#include <complex.h>
#include <math.h>
#include <string.h>

#include "bf100.h"
#include "bf100_neon.h"

#define LDC(p) vld1q_f32((const float *)(p))
#define STC(p, v) vst1q_f32((float *)(p), (v))

/* Small complex matrices, column after column: a[column * n + row]. The order of the sums decides the last bits. */

static float32x4_t twice(cfloat a)
{
	return vcombine_f32(vld1_f32((float *)&a), vld1_f32((float *)&a));
}

static cfloat half_sum(float32x4_t a)
{
	cfloat r;

	vst1_f32((float *)&r, vadd_f32(vget_low_f32(a), vget_high_f32(a)));
	return r;
}

static cfloat dot(const cfloat *a, const cfloat *b, int n, int conjugate)
{
	int pairs = n & ~1;
	int fours = n & ~3;
	float32x4_t sum[2];
	cfloat r;
	int i;

#define TERM(i) neon_cmul(conjugate ? neon_conj(LDC(a + (i))) : LDC(a + (i)), LDC(b + (i)))
#define TAIL(i) ((conjugate ? conjf(a[i]) : a[i]) * b[i])
	if (n < 1)
		return 0;
	if (n == 1)
		return TAIL(0);
	sum[0] = TERM(0);
	if (fours) {
		sum[1] = TERM(2);
		for (i = 4; i < fours; i += 4) {
			sum[0] = vaddq_f32(sum[0], TERM(i));
			sum[1] = vaddq_f32(sum[1], TERM(i + 2));
		}
		sum[0] = vaddq_f32(sum[0], sum[1]);
		if (fours < pairs)
			sum[0] = vaddq_f32(sum[0], TERM(fours));
	}
	r = half_sum(sum[0]);
	for (i = pairs; i < n; i++)
		r += TAIL(i);
	return r;
#undef TERM
#undef TAIL
}

cfloat bf100_dot(const cfloat *a, const cfloat *b, int n)
{
	return dot(a, b, n, 0);
}

cfloat bf100_dot_conj(const cfloat *a, const cfloat *b, int n)
{
	return dot(a, b, n, 1);
}

/* y = a * x */
void bf100_multiply(cfloat *y, const cfloat *a, const cfloat *x, int n)
{
	int c;
	int r;

	memset(y, 0, n * sizeof(*y));
	for (c = 0; c + 4 <= n; c += 4, a += 4 * n) {
		for (r = 0; r + 2 <= n; r += 2) {
			float32x4_t p = vaddq_f32(neon_cmul(LDC(a + r), twice(x[c])), neon_cmul(LDC(a + n + r), twice(x[c + 1])));
			float32x4_t q = vaddq_f32(neon_cmul(LDC(a + 2 * n + r), twice(x[c + 2])),
						  neon_cmul(LDC(a + 3 * n + r), twice(x[c + 3])));

			STC(y + r, vaddq_f32(LDC(y + r), vaddq_f32(p, q)));
		}
		for (; r < n; r++) {
			y[r] += a[r] * x[c];
			y[r] += a[n + r] * x[c + 1];
			y[r] += a[2 * n + r] * x[c + 2];
			y[r] += a[3 * n + r] * x[c + 3];
		}
	}
	for (; c < n; c++, a += n) {
		for (r = 0; r + 2 <= n; r += 2)
			STC(y + r, vaddq_f32(LDC(y + r), neon_cmul(LDC(a + r), twice(x[c]))));
		for (; r < n; r++)
			y[r] += a[r] * x[c];
	}
}

/* Factors a into lower and upper triangle, swap[] gets the row exchanged with each row */
static void factor(cfloat *a, int n, int *swap)
{
	cfloat t;
	int c;
	int i;
	int k;

	for (k = 0; k < n; k++) {
		cfloat *column = a + k * n;
		float best = cabsf(column[k]);

		swap[k] = k;
		for (i = k + 1; i < n; i++) {
			float size = cabsf(column[i]);

			if (size > best) {
				best = size;
				swap[k] = i;
			}
		}
		if (best != 0.0f) {
			if (swap[k] != k) {
				for (c = 0; c < n; c++) {
					t = a[c * n + k];
					a[c * n + k] = a[c * n + swap[k]];
					a[c * n + swap[k]] = t;
				}
			}
			t = column[k];
			i = k + 1;
			if (((k * n + i) & 1) && i < n)
				column[i++] /= t;
			for (; i + 2 <= n; i += 2)
				STC(column + i, neon_cdiv(LDC(column + i), twice(t)));
			for (; i < n; i++)
				column[i] /= t;
		}
		for (c = k + 1; c < n; c++)
			for (i = k + 1; i < n; i++)
				a[c * n + i] -= column[i] * a[c * n + k];
	}
}

/* Rows first to last - 1 of x lose the product of a's columns from..from + 3 and x's rows from..from + 3 */
static void subtract_block(cfloat *x, const cfloat *a, int n, int first, int last, int from)
{
	const cfloat minus = -1.0f;
	int c;
	int d;
	int r;

	for (c = 0; c < n; c++, x += n) {
		for (r = first; r + 2 <= last; r += 2) {
			float32x4_t real = V(0.0f);
			float32x4_t imag = V(0.0f);

			for (d = from; d < from + 4; d++) {
				real = vmlaq_f32(real, LDC(a + d * n + r), V(crealf(x[d])));
				imag = vmlaq_f32(imag, LDC(a + d * n + r), V(cimagf(x[d])));
			}
			real = vaddq_f32(real, vrev64q_f32(neon_conj(imag)));
			STC(x + r, vaddq_f32(LDC(x + r), neon_cmul(real, twice(minus))));
		}
		for (; r < last; r++) {
			cfloat sum = 0;

			for (d = from; d < from + 4; d++)
				sum += a[d * n + r] * x[d];
			x[r] += minus * sum;
		}
	}
}

/* a is overwritten with its factors */
void bf100_invert(cfloat *inverse, cfloat *a, int n)
{
	const cfloat one = 1.0f;
	int swap[BF100_MICS];
	int row[BF100_MICS];
	int end;
	int start;
	int c;
	int i;
	int r;

	factor(a, n, swap);
	for (i = 0; i < n; i++)
		row[i] = i;
	for (i = n - 1; i >= 0; i--) {
		int t = row[i];

		row[i] = row[swap[i]];
		row[swap[i]] = t;
	}
	memset(inverse, 0, n * n * sizeof(*inverse));
	for (i = 0; i < n; i++)
		inverse[i * n + row[i]] = one;
	for (start = 0; start < n; start = end) {
		end = start + 4 < n ? start + 4 : n;
		for (c = 0; c < n; c++) {
			cfloat *x = inverse + c * n;

			for (i = start; i < end; i++) {
				x[i] *= one;
				for (r = i + 1; r < end; r++)
					x[r] -= x[i] * a[i * n + r];
			}
		}
		if (end < n)
			subtract_block(inverse, a, n, end, n, start);
	}
	for (end = n; end > 0; end = start) {
		start = end > 4 ? end - 4 : 0;
		for (i = end - 1; i >= start; i--) {
			cfloat scale = one / a[i * n + i];

			for (c = 0; c < n; c++) {
				cfloat *x = inverse + c * n;

				x[i] *= scale;
				for (r = start; r < i; r++)
					x[r] -= x[i] * a[i * n + r];
			}
		}
		if (start > 0)
			subtract_block(inverse, a, n, 0, start, start);
	}
}
