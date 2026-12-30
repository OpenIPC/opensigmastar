#include "math-sll.h"

float sine_sll(float x)
{
    return (float)sll2dbl(sllsin(dbl2sll((double)x)));
}

float cosine_sll(float x)
{
    return (float)sll2dbl(sllcos(dbl2sll((double)x)));
}

float tan_sll(float x)
{
    return (float)sll2dbl(slltan(dbl2sll((double)x)));
}

float atan2_sll(float y, float x)
{
    return (float)sll2dbl(sllatan2(dbl2sll((double)y), dbl2sll((double)x)));
}

float sqrt_sll(float x)
{
    return (float)sll2dbl(sllsqrt(dbl2sll((double)x)));
}
