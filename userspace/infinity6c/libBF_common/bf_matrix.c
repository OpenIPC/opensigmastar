#include "bf_internal.h"

#if BF_MICS == 4
#define matrix_multiply(out, a, b) ne10_mulmat_4x4f_neon(out, a, b, 1)
#define matrix_invert(out, in)     ne10_invmat_4x4f_neon(out, in, 1)
#else
#define matrix_multiply(out, a, b) ne10_mulmat_2x2f_neon(out, a, b, 1)
#define matrix_invert(out, in)     ne10_invmat_2x2f_neon(out, in, 1)
#endif

struct parts
{
    float re[BF_ENTRIES];
    float im[BF_ENTRIES];
};

static void split(const struct bf_matrix *in, struct parts *out)
{
    int i;

    for (i = 0; i < BF_ENTRIES; i++)
    {
        out->re[i] = in->value[i][0];
        out->im[i] = in->value[i][1];
    }
}

static void join(const struct parts *in, struct bf_matrix *out)
{
    int i;

    for (i = 0; i < BF_ENTRIES; i++)
    {
        out->value[i][0] = in->re[i];
        out->value[i][1] = in->im[i];
    }
}

void bf_matrix_multiply(const struct bf_matrix *a, const struct bf_matrix *b, struct bf_matrix *out)
{
    struct parts x, y, z;
    float        product[BF_ENTRIES];

    split(a, &x);
    split(b, &y);
    matrix_multiply(z.re, y.re, x.re);
    matrix_multiply(product, y.im, x.im);
    ne10_sub_float_neon(z.re, z.re, product, BF_ENTRIES);
    matrix_multiply(product, y.im, x.re);
    matrix_multiply(z.im, y.re, x.im);
    ne10_add_float_neon(z.im, z.im, product, BF_ENTRIES);
    join(&z, out);
}

void bf_matrix_invert(const struct bf_matrix *in, struct bf_matrix *out)
{
    struct parts x, z;
    float        inverse[BF_ENTRIES], ratio[BF_ENTRIES], sum[BF_ENTRIES];
    int          i;

    split(in, &x);
    matrix_invert(inverse, x.re);
    matrix_multiply(ratio, inverse, x.im);
    matrix_multiply(sum, x.im, ratio);
    ne10_add_float_neon(sum, x.re, sum, BF_ENTRIES);
    matrix_invert(z.re, sum);
    matrix_multiply(z.im, ratio, z.re);
    for (i = 0; i < BF_ENTRIES; i++)
        z.im[i] = -z.im[i];
    join(&z, out);
}
