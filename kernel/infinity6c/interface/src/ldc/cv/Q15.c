#include "alg_cv.h"

#define Q15_BITS 15
#define Q15_ONE  (1 << Q15_BITS)

int sat16(int s32Val)
{
    if (s32Val > 32767)
    {
        return 32767;
    }
    if (s32Val < -32768)
    {
        return -32768;
    }
    return (int16_t)s32Val;
}

int Q15_div(int s32A, int s32B)
{
    int64_t s64Tmp = (int64_t)s32A << Q15_BITS;

    if ((s64Tmp >= 0 && s32B >= 0) || (s64Tmp < 0 && s32B < 0))
    {
        s64Tmp += s32B / 2;
    }
    else
    {
        s64Tmp -= s32B / 2;
    }
    return (int)(s64Tmp / s32B);
}

int Q15_mul(int s32A, int s32B)
{
    int64_t s64Tmp = (int64_t)s32A * s32B;

    if (s64Tmp >= 0)
    {
        s64Tmp += 1 << (Q15_BITS - 1);
    }
    else
    {
        s64Tmp -= 1 << (Q15_BITS - 1);
    }
    return (int)(s64Tmp >> Q15_BITS);
}

int Q15_sub(int s32A, int s32B)
{
    return s32A - s32B;
}

int Q15_add(int s32A, int s32B)
{
    return s32A + s32B;
}

int FloatoQ15(float fVal)
{
    return (int)(fVal * Q15_ONE);
}

float Q15toFloat(int s32Val)
{
    return (float)s32Val / Q15_ONE;
}

int IntoQ15(int s32Val)
{
    return s32Val << Q15_BITS;
}

int Q15toInt(int s32Val)
{
    return s32Val >> Q15_BITS;
}

int Q15toQn(int s32Val)
{
    if (s32Val < 0)
    {
        return -(-s32Val >> Q15_BITS);
    }
    return s32Val >> Q15_BITS;
}
