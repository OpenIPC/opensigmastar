#include "sine_lut.h"

#define SINE_LUT_LAST 360

void SINE_LUT_Init(SINE_LUT_SineHandle_t *aptsineHandle, int *sine_table)
{
    aptsineHandle->sineTable = sine_table;
    aptsineHandle->piQ15     = 105414360;
    aptsineHandle->piInvQ15  = 10680707;
    aptsineHandle->d90Q15    = Q15_IntoQ15(90);
    aptsineHandle->d180_Q15  = Q15_IntoQ15(180);
    aptsineHandle->d270_Q15  = Q15_IntoQ15(270);
    aptsineHandle->d360_Q15  = Q15_IntoQ15(360);
}

Q15 SINE_LUT_LinearInterpolation(SINE_LUT_SineHandle_t *aptsineHandle, Q15 x)
{
    Q15 xIntQ15;
    Q15 xFloatQ15;
    Q15 wQ15;
    Q15 curLutQ15;
    Q15 nxtLutQ15;
    Q15 angleNewQ15;
    int xInt;
    int curIndex;
    int nxtIndex;

    xInt      = Q15_Q15toInt(x);
    xIntQ15   = Q15_IntoQ15(xInt);
    xFloatQ15 = Q15_Sub(x, xIntQ15);
    curIndex  = xInt * SINE_LUT_LAST / 90;
    nxtIndex  = ((xInt * SINE_LUT_LAST + SINE_LUT_LAST) / 90 > SINE_LUT_LAST) ? SINE_LUT_LAST
                                                                           : (xInt * SINE_LUT_LAST + SINE_LUT_LAST) / 90;
    curLutQ15 = aptsineHandle->sineTable[curIndex];
    nxtLutQ15 = aptsineHandle->sineTable[nxtIndex];
    wQ15      = nxtLutQ15 - curLutQ15;

    angleNewQ15 = curLutQ15 + Q15_Mul(xFloatQ15, wQ15);
    return angleNewQ15;
}

Q15 SINE_LUT_Cal(SINE_LUT_SineHandle_t *aptsineHandle, Q15 deg_Q15)
{
    Q15        s_thetaQ15;
    Q15        s_xQ15;
    Q15        s_yQ15;
    Q15        s_d90Q15  = aptsineHandle->d90Q15;
    Q15        s_d180Q15 = aptsineHandle->d180_Q15;
    Q15        s_d270Q15 = aptsineHandle->d270_Q15;
    Q15        s_d360Q15 = aptsineHandle->d360_Q15;
    static Q15 s_dataQ15;
    Q15        s_degQ15Abs;

    s_degQ15Abs = (deg_Q15 < 0) ? -deg_Q15 : deg_Q15;
    s_thetaQ15  = s_degQ15Abs % s_d360Q15;
    s_xQ15      = s_degQ15Abs % s_d90Q15;
    if (s_thetaQ15 < s_d90Q15)
    {
        s_yQ15 = SINE_LUT_LinearInterpolation(aptsineHandle, s_xQ15);
    }
    else if (s_thetaQ15 < s_d180Q15)
    {
        s_yQ15 = SINE_LUT_LinearInterpolation(aptsineHandle, Q15_Sub(s_d90Q15, s_xQ15));
    }
    else if (s_thetaQ15 < s_d270Q15)
    {
        s_yQ15 = -SINE_LUT_LinearInterpolation(aptsineHandle, s_xQ15);
    }
    else
    {
        s_yQ15 = -SINE_LUT_LinearInterpolation(aptsineHandle, Q15_Sub(s_d90Q15, s_xQ15));
    }
    if (deg_Q15 >= 0)
    {
        s_dataQ15 = s_yQ15;
    }
    else
    {
        s_dataQ15 = -s_yQ15;
    }
    return s_dataQ15;
}

Q15 SINE_LUT_Lut(SINE_LUT_SineHandle_t *aptsineHandle, Q15 x_Q15)
{
    Q15 dataQ15;
    Q15 degQ15;
    Q15 piInvQ15 = aptsineHandle->piInvQ15;

    degQ15  = Q15_Mul(x_Q15, piInvQ15 * 180);
    dataQ15 = SINE_LUT_Cal(aptsineHandle, degQ15);
    return dataQ15;
}
