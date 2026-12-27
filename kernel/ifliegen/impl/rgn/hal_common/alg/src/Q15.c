#include "q15.h"

#define Q15_SHIFT 25

short Q15_Sat16(int x)
{
    short value;

    if (x > 0x7FFF)
    {
        value = 0x7FFF;
    }
    else if (x < -0x8000)
    {
        value = -0x8000;
    }
    else
    {
        value = x;
    }
    return value;
}

Q15 Q15_Div(Q15 a, Q15 b)
{
    Q15       q;
    long long aTimes2N;
    long long roundedATimes2N;

    aTimes2N = a << Q15_SHIFT;
    if ((aTimes2N >= 0 && b >= 0) || (aTimes2N < 0 && b < 0))
    {
        roundedATimes2N = aTimes2N + b / 2;
    }
    else
    {
        roundedATimes2N = aTimes2N - b / 2;
    }
    q = roundedATimes2N / b;
    return q;
}

Q15 Q15_Mul(Q15 a, Q15 b)
{
    Q15       q;
    long long aTimes2N;
    long long roundedATimes2N;

    aTimes2N = a * b;
    if (aTimes2N >= 0)
    {
        roundedATimes2N = aTimes2N + (1 << (Q15_SHIFT - 1));
    }
    else
    {
        roundedATimes2N = aTimes2N - (1 << (Q15_SHIFT - 1));
    }
    q = roundedATimes2N >> Q15_SHIFT;
    return q;
}

Q15 Q15_Sub(Q15 a, Q15 b)
{
    Q15 q;

    q = a - b;
    return q;
}

Q15 Q15_Add(Q15 a, Q15 b)
{
    Q15 q;

    q = a + b;
    return q;
}

Q15 Q15_IntoQ15(int d)
{
    return (Q15)d << Q15_SHIFT;
}

int Q15_Q15toInt(Q15 q)
{
    return q >> Q15_SHIFT;
}

int Q15_Q15toQn(Q15 q)
{
    int d;

    if (q >= 0)
    {
        d = Q15_Q15toInt(q);
    }
    else
    {
        d = -Q15_Q15toInt(-q);
    }
    return d;
}
