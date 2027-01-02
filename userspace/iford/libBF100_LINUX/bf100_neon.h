#ifndef BF100_NEON_H
#define BF100_NEON_H

#include <arm_neon.h>

/* The estimate and one refinement step: about 16 good bits, so results differ from a real division */
static inline float32x4_t neon_reciprocal(float32x4_t d)
{
	float32x4_t r = vrecpeq_f32(d);

	return vmulq_f32(vrecpsq_f32(d, r), r);
}

static inline float32x4_t neon_divide(float32x4_t a, float32x4_t d)
{
	return vmulq_f32(a, neon_reciprocal(d));
}

/* Two complex numbers in one register: real, imaginary, real, imaginary */
static inline float32x4_t neon_conj(float32x4_t a)
{
	const uint32x4_t sign = { 0, 0x80000000, 0, 0x80000000 };

	return vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(a), sign));
}

static inline float32x4_t neon_cmul(float32x4_t a, float32x4_t b)
{
	float32x4x2_t t = vtrnq_f32(a, a);

	return vaddq_f32(vmulq_f32(t.val[0], b), vrev64q_f32(neon_conj(vmulq_f32(t.val[1], b))));
}

static inline float32x4_t neon_cdiv(float32x4_t a, float32x4_t b)
{
	float32x4_t square = vmulq_f32(b, b);

	return neon_divide(neon_cmul(a, neon_conj(b)), vaddq_f32(square, vrev64q_f32(square)));
}

/* dst[k] for all bins: p for the groups of four, s for the last bin */
#define FOR_BINS(dst, p, s) do { \
	int k; \
	for (k = 0; k + 4 <= BF100_BINS; k += 4) \
		vst1q_f32((dst) + k, (p)); \
	for (; k < BF100_BINS; k++) \
		(dst)[k] = (s); \
} while (0)

#define LD(a) vld1q_f32((a) + k)
#define V(c) vdupq_n_f32(c)

#endif
