#include <math.h>
#include <string.h>

#include "bf_internal.h"

#ifdef BF_NO_VAD
#define BF_EPSILON 1e-10f
#else
#define BF_EPSILON 1e-6f
#endif

struct parts
{
    float re[BF_ENTRIES];
    float im[BF_ENTRIES];
};

static void split(float (*in)[2], struct parts *out)
{
    int i;

    for (i = 0; i < BF_ENTRIES; i++)
    {
        out->re[i] = in[i][0];
        out->im[i] = in[i][1];
    }
}

static void multiply(const struct parts *a, const struct parts *b, struct parts *out)
{
    float product[BF_ENTRIES];

    ne10_mulmat_2x2f_neon(out->re, b->re, a->re, 1);
    ne10_mulmat_2x2f_neon(product, b->im, a->im, 1);
    ne10_sub_float_neon(out->re, out->re, product, BF_ENTRIES);
    ne10_mulmat_2x2f_neon(product, b->im, a->re, 1);
    ne10_mulmat_2x2f_neon(out->im, b->re, a->im, 1);
    ne10_add_float_neon(out->im, out->im, product, BF_ENTRIES);
}

static void invert_part(const float *a, const float *b, float *out)
{
    float inverse[BF_ENTRIES], product[BF_ENTRIES], sum[BF_ENTRIES];

    ne10_invmat_2x2f_neon(inverse, a, 1);
    ne10_mulmat_2x2f_neon(sum, inverse, b, 1);
    ne10_mulmat_2x2f_neon(product, b, sum, 1);
    ne10_add_float_neon(sum, a, product, BF_ENTRIES);
    sum[0] = (float)((double)sum[0] + 1e-10);
    sum[3] = (float)((double)sum[3] + 1e-10);
    ne10_invmat_2x2f_neon(out, sum, 1);
}

static void invert(const struct parts *in, struct parts *out)
{
    int i;

    invert_part(in->re, in->im, out->re);
    invert_part(in->im, in->re, out->im);
    for (i = 0; i < BF_ENTRIES; i++)
        out->im[i] = -out->im[i];
}

static void correlate(float (*spectrum)[2], float (*out)[2])
{
    struct parts column = {{0}}, row = {{0}}, product;
    float        re, im, scale;
    int          i;

    for (i = 0; i < BF_MICS; i++)
    {
        row.re[i]              = spectrum[i][0];
        row.im[i]              = -spectrum[i][1];
        column.re[i * BF_MICS] = spectrum[i][0];
        column.im[i * BF_MICS] = spectrum[i][1];
    }
    multiply(&column, &row, &product);
    im    = product.im[0] + 0.0f + product.im[3];
    re    = product.re[0] + 0.0f + product.re[3];
#ifdef BF_NO_VAD
    scale = re * re - im * im + BF_EPSILON;
#else
    scale = im * im + re * re;
    if (scale == 0.0f)
        scale = BF_EPSILON;
#endif
    for (i = 0; i < BF_ENTRIES; i++)
    {
        out[i][0] = (product.im[i] * im + product.re[i] * re) / scale;
        out[i][1] = (product.im[i] * re - product.re[i] * im) / scale;
    }
}

#ifdef BF_NO_VAD
static void add_covariance(struct bf_object *bf, float *average, const float *current)
{
    float count = (float)bf->covariance_count, keep = (count - 1.0f) / count;
    int   i;

    for (i = 0; i < 2 * BF_ENTRIES; i++)
        average[i] = bf->noise_estimation ? current[i] / count + keep * average[i]
                                          : (float)((double)average[i] * 0.9 + (double)current[i] * 0.1);
}
#else
static void add_covariance(struct bf_object *bf, float *average, float *oldest, const float *current)
{
    int i;

    for (i = 0; i < 2 * BF_ENTRIES; i++)
    {
        if (!bf->noise_estimation)
        {
            average[i] = (float)((double)average[i] * 0.9 + (double)current[i] * 0.1);
            continue;
        }
        average[i] += current[i] / BF_COVARIANCES;
        if (bf->covariance_full)
            average[i] -= oldest[i] / BF_COVARIANCES;
        oldest[i] = current[i];
    }
}
#endif

void bf_update_covariance(struct bf_object *bf)
{
#ifndef BF_NO_VAD
    unsigned int slot = bf->covariance_slot;
#endif
    int          bin, i;

    for (bin = 0; bin < BF_BINS; bin++)
    {
        float  current[BF_ENTRIES][2];
        float *average = bf->covariance[bin][0];

        correlate(bf->spectrum[bin], current);
#ifdef BF_NO_VAD
        add_covariance(bf, average, current[0]);
#else
        add_covariance(bf, average, bf->covariances[slot][bin][0], current[0]);
#endif
        for (i = 0; i < 2; i++)
        {
            if (average[i] == 0.0f)
                average[i] += BF_EPSILON;
            if (average[2 * 3 + i] == 0.0f)
                average[2 * 3 + i] += BF_EPSILON;
        }
    }
#ifndef BF_NO_VAD
    bf->covariance_slot++;
    if (!bf->covariance_full)
        bf->covariance_count++;
#endif
}

void bf_update_weights(struct bf_object *bf)
{
    int bin, mic;

    for (bin = 0; bin < BF_BINS; bin++)
    {
        struct parts column = {{1.0f}}, row = {{1.0f}}, covariance, inverse, product, left, power;
        double       frequency = (bf->sample_rate * bin) >> 9;
        double       angle     = frequency * 6.2831852 * (double)bf->delay;
        float        re, im, scale;

        column.re[2] = (float)cos(angle);
        row.im[1]    = (float)sin(angle);
        column.im[2] = -row.im[1];
        row.re[1]    = column.re[2];
        split(bf->covariance[bin], &covariance);
        invert(&covariance, &inverse);
        multiply(&inverse, &column, &product);
        multiply(&row, &inverse, &left);
        multiply(&left, &column, &power);

        re    = power.re[0];
        im    = power.im[0];
        scale = im * im + re * re;
        for (mic = 0; mic < BF_MICS; mic++)
        {
            float *weight = bf->weight[bin][mic];
            float  x = product.re[mic * BF_MICS], y = product.im[mic * BF_MICS];

            weight[0] = (im * y + re * x) / scale;
            weight[1] = (im * x - re * y) / scale;
        }
    }
}

void bf_combine(struct bf_object *bf)
{
    int bin, mic;

    memset(bf->output, 0, sizeof(bf->output));
    for (bin = 0; bin < BF_BINS; bin++)
        for (mic = 0; mic < BF_MICS; mic++)
        {
            const float *x = bf->spectrum[bin][mic], *w = bf->weight[bin][mic];

            bf->output[2 * bin] += x[0] * w[0] - w[1] * x[1];
            bf->output[2 * bin + 1] += x[0] * w[1] + w[0] * x[1];
        }
}
