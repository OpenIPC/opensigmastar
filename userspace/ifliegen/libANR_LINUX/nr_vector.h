#ifndef __NR_VECTOR_H__
#define __NR_VECTOR_H__

#include <math.h>

static inline float nr_fused(float sum, float a, float b)
{
    return fmaf(a, b, sum);
}

static inline double nr_fused_double(double sum, double a, double b)
{
    return fma(a, b, sum);
}

#pragma GCC visibility push(hidden)

void nr_power(const float *spectrum, float *out, int bins);
void nr_correlation(const float *a, const float *b, float *out, int bins);
void nr_complex_scale(const float *spectrum, const float *gain, float *out, int bins);
void nr_convolve(const float *in, const float *filter, int count, int taps, float *out);
void nr_minimum(const float *a, const float *b, float *out, int count);
void nr_limit_min(const float *in, float *out, int count, float low);
void nr_limit_max(const float *in, float *out, int count, float high);
void nr_divide(const float *a, const float *b, float *out, int count);
void nr_add(const float *a, const float *b, float *out, int count);
void nr_smooth(const float *a, const float *b, float *out, int count, float weight);
void nr_blend(const float *a, const float *b, const float *weight, float *out, int count);
void nr_scale_bins(float *spectrum, int bins, float factor);
float nr_energy(const float *spectrum, int bins, float factor);
float nr_sum(const float *in, int count);
float nr_sum_serial(const float *in, int count);

#pragma GCC visibility pop

#endif
