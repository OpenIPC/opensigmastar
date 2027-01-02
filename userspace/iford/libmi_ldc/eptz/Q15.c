#include "q15.h"

#define Q 15

short int sat16(int x)
{
    if (x > 0x7FFF) return 0x7FFF;
    else if (x < -0x8000) return -0x8000;
    else return (short int)x;
}

Q15 Q15_div(Q15 a, Q15 b)
{
    Q15 q = 0;
    long long aTimes2N = 0;
    long long roundedATimes2N = 0;

    aTimes2N = (long long)a << Q;

    if ((aTimes2N >= 0 && b >= 0) || (aTimes2N < 0 && b < 0))
    {
        roundedATimes2N = aTimes2N + (b / 2);
    }
    else
    {
        roundedATimes2N = aTimes2N - (b / 2);
    }

    q = (Q15)(roundedATimes2N / b);

    return q;
}

Q15 Q15_mul(Q15 a, Q15 b)
{
    Q15 q = 0;
    long long aTimes2N = 0;
    long long roundedATimes2N = 0;

    aTimes2N = (long long)a * (long long)b;

    if (aTimes2N >= 0)
    {
        roundedATimes2N = aTimes2N + (1 << (Q - 1));
    }
    else
    {
        roundedATimes2N = aTimes2N - (1 << (Q - 1));
    }

    q = (Q15)(roundedATimes2N >> Q);

    return q;
}

Q15 Q15_sub(Q15 a, Q15 b)
{
    Q15 q = 0;

    q = a - b;
    return q;
}

Q15 Q15_add(Q15 a, Q15 b)
{
    Q15 q = 0;

    q = a + b;
    return q;
}

Q15 FloatoQ15(float f)
{
    Q15 q = 0;

    q = (Q15)(f * (float)(1 << Q));
    return q;
}

float Q15toFloat(Q15 q)
{
    float f = 0.0f;

    f = (float)q / (float)(1 << Q);
    return f;
}

Q15 IntoQ15(int d)
{
    return d << Q;
}

int Q15toInt(Q15 q)
{
    return q >> Q;
}

int Q15toQn(Q15 q)
{
    int d = 0;

    if (q < 0)
    {
        q = -q;
        d = Q15toInt(q);
        d = -d;
    }
    else
    {
        d = Q15toInt(q);
    }
    return d;
}
