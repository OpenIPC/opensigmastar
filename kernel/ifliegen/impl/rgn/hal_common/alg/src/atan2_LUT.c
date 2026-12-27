#include "atan2_lut.h"

#define ATAN2_LUT_LAST 360

void ATAN2_LUT_Init(ATAN2_LUT_Handle_t *aptatan2Handle, int *atan2_table)
{
    aptatan2Handle->atan2Table = atan2_table;
    aptatan2Handle->piQ15      = 105414360;
    aptatan2Handle->piHalfQ15  = 52707180;
    aptatan2Handle->D1_Q15     = Q15_IntoQ15(1);
}

Q15 ATAN2_LUT_LinearInterpolation(ATAN2_LUT_Handle_t *aptatan2Handle, Q15 xy)
{
    Q15  xyIntQ15;
    Q15  xyFloatQ15;
    Q15  wQ15;
    Q15  curLutQ15;
    Q15  nxtLutQ15;
    Q15  angleNewQ15;
    int  xyInt;
    int  curIndex;
    int  nxtIndex;
    int *atan2Table = aptatan2Handle->atan2Table;

    xy         = xy * ATAN2_LUT_LAST;
    xyInt      = Q15_Q15toInt(xy);
    xyIntQ15   = Q15_IntoQ15(xyInt);
    xyFloatQ15 = Q15_Sub(xy, xyIntQ15);
    curIndex   = xyInt;
    nxtIndex   = (xyInt + 1 >= ATAN2_LUT_LAST) ? ATAN2_LUT_LAST : (xyInt + 1);
    curLutQ15  = atan2Table[curIndex];
    nxtLutQ15  = atan2Table[nxtIndex];
    wQ15       = nxtLutQ15 - curLutQ15;

    angleNewQ15 = curLutQ15 + Q15_Mul(xyFloatQ15, wQ15);
    return angleNewQ15;
}

Q15 ATAN2_LUT_Cal(ATAN2_LUT_Handle_t *aptatan2Handle, Q15 yx_Q15, Q15 xy_Q15)
{
    Q15 arctanQ15;
    Q15 q1;
    Q15 degQ15;
    Q15 piHalfQ15 = aptatan2Handle->piHalfQ15;

    q1 = (yx_Q15 < 0) ? -yx_Q15 : yx_Q15;
    if (q1 > aptatan2Handle->D1_Q15)
    {
        if (yx_Q15 > 0)
        {
            degQ15    = ATAN2_LUT_LinearInterpolation(aptatan2Handle, xy_Q15);
            arctanQ15 = Q15_Sub(piHalfQ15, degQ15);
        }
        else
        {
            degQ15    = ATAN2_LUT_LinearInterpolation(aptatan2Handle, -xy_Q15);
            arctanQ15 = Q15_Sub(degQ15, piHalfQ15);
        }
    }
    else
    {
        if (yx_Q15 > 0)
        {
            arctanQ15 = ATAN2_LUT_LinearInterpolation(aptatan2Handle, yx_Q15);
        }
        else
        {
            arctanQ15 = -ATAN2_LUT_LinearInterpolation(aptatan2Handle, -yx_Q15);
        }
    }
    return arctanQ15;
}

Q15 ATAN2_LUT_Arctangent2Cal(ATAN2_LUT_Handle_t *aptatan2Handle, Q15 y_Q15, Q15 x_Q15, Q15 arct_Q15)
{
    Q15 thetaQ15;
    Q15 piQ15     = aptatan2Handle->piQ15;
    Q15 piHalfQ15 = aptatan2Handle->piHalfQ15;

    if (x_Q15 > 0)
    {
        thetaQ15 = arct_Q15;
    }
    else if (y_Q15 >= 0)
    {
        if (x_Q15 != 0)
        {
            thetaQ15 = Q15_Add(piQ15, arct_Q15);
        }
        else
        {
            thetaQ15 = (y_Q15 != 0) ? piHalfQ15 : 0;
        }
    }
    else
    {
        if (x_Q15 != 0)
        {
            thetaQ15 = Q15_Sub(arct_Q15, piQ15);
        }
        else
        {
            thetaQ15 = -piHalfQ15;
        }
    }
    return thetaQ15;
}

Q15 ATAN2_LUT_Lut(ATAN2_LUT_Handle_t *aptatan2Handle, Q15 y_Q15, Q15 x_Q15)
{
    Q15 yxQ15;
    Q15 xyQ15;
    Q15 thetaQ15;

    if (x_Q15 != 0)
    {
        yxQ15    = Q15_Div(y_Q15, x_Q15);
        xyQ15    = (y_Q15 != 0) ? Q15_Div(x_Q15, y_Q15) : 0;
        thetaQ15 = ATAN2_LUT_Cal(aptatan2Handle, yxQ15, xyQ15);
    }
    else
    {
        thetaQ15 = 0;
    }
    thetaQ15 = ATAN2_LUT_Arctangent2Cal(aptatan2Handle, y_Q15, x_Q15, thetaQ15);
    return thetaQ15;
}
