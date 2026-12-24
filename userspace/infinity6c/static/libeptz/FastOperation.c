#include "FastOperation.h"

void inner_product(float *in1, float *in2, float *out, int length)
{
    int i;

    for (i = 0; i < length; i++)
    {
        out[i] = in1[i] * in2[i];
    }
}

void constant_mul(float *in1, const float const_in2, float *out, int length)
{
    int i;

    for (i = 0; i < length; i++)
    {
        out[i] = in1[i] * const_in2;
    }
}
