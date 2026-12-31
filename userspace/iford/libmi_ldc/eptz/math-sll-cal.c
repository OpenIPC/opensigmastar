#include "math-sll.h"

#define CONST_2PI_S11 0x00000006487ed510LL

float sine_sll(float x)
{
    float ret = 0.0f;
    sll x_sll = 0;
    sll ret_sll = 0;

    x_sll = dbl2sll(x);
    ret_sll = sllsin(x_sll);
    ret = sll2dbl(ret_sll);
    return ret;
}

float cosine_sll(float x)
{
    float ret = 0.0f;
    sll x_sll = 0;
    sll ret_sll = 0;

    x_sll = dbl2sll(x);
    ret_sll = sllcos(x_sll);
    ret = sll2dbl(ret_sll);
    return ret;
}

float tan_sll(float x)
{
    float ret = 0.0f;
    sll x_sll = 0;
    sll ret_sll = 0;

    x_sll = dbl2sll(x);
    ret_sll = slltan(x_sll);
    ret = sll2dbl(ret_sll);
    return ret;
}

float asine_sll(float x)
{
    float ret = 0.0f;
    sll x_sll = 0;
    sll ret_sll = 0;

    x_sll = dbl2sll(x);
    ret_sll = sllasin(x_sll);
    ret = sll2dbl(ret_sll);
    return ret;
}

float sqrt_sll(float x)
{
    float ret = 0.0f;
    sll x_sll = 0;
    sll ret_sll = 0;

    x_sll = dbl2sll(x);
    ret_sll = sllsqrt(x_sll);
    ret = sll2dbl(ret_sll);
    return ret;
}

float log_sll(float x)
{
    float ret = 0.0f;
    sll x_sll = 0;
    sll ret_sll = 0;

    x_sll = dbl2sll(x);
    ret_sll = slllog(x_sll);
    ret = sll2dbl(ret_sll);
    return ret;
}

float atan2_sll(float y, float x)
{
    float ret = 0.0f;
    sll y_sll = 0;
    sll x_sll = 0;
    sll ret_sll = 0;

    y_sll = dbl2sll(y);
    x_sll = dbl2sll(x);
    ret_sll = sllatan2(y_sll, x_sll);
    ret = sll2dbl(ret_sll);
    return ret;
}

float theta_restrict_2PI_s11(float theta)
{
    sll theta_sll = dbl2sll(theta);
    long long turns = 0;

    if (theta_sll < 0)
    {
        turns = (0 - theta_sll) / CONST_2PI_S11;
        theta_sll = theta_sll + (turns + 1) * CONST_2PI_S11;
    }
    else
    {
        turns = theta_sll / CONST_2PI_S11;
        theta_sll = theta_sll - turns * CONST_2PI_S11;
    }
    return sll2dbl(theta_sll);
}

float theta_restrict_PI_s11(float theta)
{
    return sll2dbl(sllsub((sll)theta_restrict_2PI_s11(theta), CONST_PI));
}
