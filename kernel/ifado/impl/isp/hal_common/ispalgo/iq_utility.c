#include <linux/kernel.h>
#include "../ispalgo_types.h"
#include "../iq_utility.h"
#include "cam_os_wrapper.h"

MS_S32 Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);
MS_U64 InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX);
MS_S32 Interp_LUT(INTP_LUT strLUT, MS_S32 XX);
MS_S32 Interp_LUT_P(INTP_LUT_P strLUT, MS_S32 XX);
int compare(const void *a, const void *b);
MS_U32 Calc_STDEV_Power(MS_U16 *Ratio, MS_U8 size, MS_U16 average);
MS_U16 Get_Color_Ratio(MS_U16 *Ratio, MS_U8 size, MS_U8 UniformRow, char *ratioPrint, MS_U32 *Diff);
void Check_Shading_Init(IQ_autoshading_ctrl *ALSC_adj, MS_BOOL reset);
MS_U16 Get_Uniform_Rows_average(IQ_autoshading *S_H, IQ_autoshading *S_V, MS_U8 *Uniformlinecheck, MS_U8 num, MS_BOOL print, IQ_autoshading_fitting *UlineRatio);
MS_U8 Check_Shading_Performance(ISPAESample1_t *tAvgs, IQ_autoshading *R_V, IQ_autoshading *B_V, IQ_autoshading *R_H, IQ_autoshading *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH, IQ_autoshading_fitting *UlineRatio);
MS_S32 Interp_IQ(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);
MS_S32 Interp_LUT_IQ(INTP_LUT_IQ strLUT, MS_S32 XX);
MS_S32 _exp(MS_S32 a, MS_S32 b);
MS_S32 TwoComp2Int(MS_S32 in, MS_S32 range);
MS_S64 roundRSl(MS_S64 indata, MS_U32 n);
MS_S32 interto_twos_complement(MS_S32 in);
MS_U32 IQ_InterpXBase(MS_U32 Xin, MS_U32 XinL, MS_U32 XinR, MS_U32 YinL, MS_U32 YinR, MS_U32 Base, MS_S32 BaseHalf);
MS_U32 IQ_para_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
MS_U32 IQ_para_interS(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_S32 yinL, MS_S32 yinR);
void **Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size);
void Decallocate2dArray(void **ptr);
MS_S32 MinMaxNormalizationS32(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax);
MS_U64 MinMaxNormalizationU64(MS_U64 inValue, MS_U64 inXMin, MS_U64 inXMax, MS_U64 outYMin, MS_U64 outYMax);
MS_U32 Leading_Detect(MS_U32 input, MS_U8 mbit);
int Ceil_Log2(int val);

MS_S32 Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX)
{
    MS_S64 nBase = 10;
    MS_S64 sX1 = X1;
    MS_S64 sX2 = X2;
    MS_S64 sY1 = Y1;
    MS_S64 sY2 = Y2;
    MS_S64 i4Min = (sX2 < sX1) ? sX2 : sX1;
    MS_S64 i4Max = (sX1 < sX2) ? sX2 : sX1;
    MS_S64 i4MinY = (i4Min < sX1) ? sY2 : sY1;
    MS_S64 i4MaxY = (sX1 < i4Max) ? sY2 : sY1;
    MS_S64 nDividend, nDivisor, nRemainder, first_out;

    if (X1 == X2)
        return Y1;
    else if (XX <= i4Min)
        return i4MinY;
    else if (XX >= i4Max)
        return i4MaxY;
    else
    {
        nDividend = ((XX - sX1) * (sY2 - sY1)) << nBase;
        nDivisor = sX2 - sX1;
        nRemainder = 0;
        first_out = CamOsMathDivS64(nDividend, nDivisor, &nRemainder);
        first_out = first_out >> nBase;

        return sY1 + first_out;
    }
}

MS_U64 InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX)
{
    MS_U64 nBase = 10;
    MS_U64 u4Min = (X1 < X2) ? X1 : X2;
    MS_U64 u4Max = (X2 < X1) ? X1 : X2;
    MS_U64 u4MinY = (u4Min < X1) ? Y2 : Y1;
    MS_U64 u4MaxY = (X1 < u4Max) ? Y2 : Y1;
    MS_U64 nDividend, nDivisor, nRemainder, first_out;

    if (X1 == X2)
        return Y1;
    else if (XX <= u4Min)
        return u4MinY;
    else if (XX >= u4Max)
        return u4MaxY;
    else
    {
        if (XX >= X1)
            nDividend = ((XX - X1) * (u4MaxY - u4MinY)) << nBase;
        else
            nDividend = ((X1 - XX) * (u4MaxY - u4MinY)) << nBase;
        nDivisor = u4Max - u4Min;
        nRemainder = 0;
        first_out = CamOsMathDivU64(nDividend, nDivisor, &nRemainder);
        if (Y2 >= Y1)
            return Y1 + (first_out >> nBase);
        else
            return Y1 - (first_out >> nBase);
    }
}

MS_S32 Interp_LUT(INTP_LUT strLUT, MS_S32 XX)
{
    MS_U16 u2Start = 0;
    MS_U16 u2End = strLUT.u2NumOfPoints - 1;
    MS_U16 u2Mid;

    if (strLUT.i4X[0] < strLUT.i4X[strLUT.u2NumOfPoints - 1])
    {
        if (XX <= strLUT.i4X[0])
        {
            return strLUT.i4Y[0];
        }
        else if (XX >= strLUT.i4X[strLUT.u2NumOfPoints - 1])
        {
            return strLUT.i4Y[strLUT.u2NumOfPoints - 1];
        }

        while (u2Start < u2End)
        {
            u2Mid = u2Start + ((u2End - u2Start) >> 1);
            if (strLUT.i4X[u2Mid] < XX)
            {
                u2Start = u2Mid + 1;
            }
            else
            {
                u2End = u2Mid;
            }
        }
    }
    else
    {
        if (XX >= strLUT.i4X[0])
        {
            return strLUT.i4Y[0];
        }
        else if (XX <= strLUT.i4X[strLUT.u2NumOfPoints - 1])
        {
            return strLUT.i4Y[strLUT.u2NumOfPoints - 1];
        }

        while (u2Start < u2End)
        {
            u2Mid = u2Start + ((u2End - u2Start) >> 1);
            if (strLUT.i4X[u2Mid] > XX)
            {
                u2Start = u2Mid + 1;
            }
            else
            {
                u2End = u2Mid;
            }
        }
    }

    return Interp(strLUT.i4X[u2Start - 1], strLUT.i4X[u2Start], strLUT.i4Y[u2Start - 1], strLUT.i4Y[u2Start], XX);
}

MS_S32 Interp_LUT_P(INTP_LUT_P strLUT, MS_S32 XX)
{
    MS_U16 u2Start = 0;
    MS_U16 u2End = strLUT.u2NumOfPoints - 1;
    MS_U16 u2Mid;

    if (strLUT.i4X[0] < strLUT.i4X[strLUT.u2NumOfPoints - 1])
    {
        if (XX <= strLUT.i4X[0])
        {
            return strLUT.i4Y[0];
        }
        else if (XX >= strLUT.i4X[strLUT.u2NumOfPoints - 1])
        {
            return strLUT.i4Y[strLUT.u2NumOfPoints - 1];
        }

        while (u2Start < u2End)
        {
            u2Mid = u2Start + ((u2End - u2Start) >> 1);
            if (strLUT.i4X[u2Mid] < XX)
            {
                u2Start = u2Mid + 1;
            }
            else
            {
                u2End = u2Mid;
            }
        }
    }
    else
    {
        if (XX >= strLUT.i4X[0])
        {
            return strLUT.i4Y[0];
        }
        else if (XX <= strLUT.i4X[strLUT.u2NumOfPoints - 1])
        {
            return strLUT.i4Y[strLUT.u2NumOfPoints - 1];
        }

        while (u2Start < u2End)
        {
            u2Mid = u2Start + ((u2End - u2Start) >> 1);
            if (strLUT.i4X[u2Mid] > XX)
            {
                u2Start = u2Mid + 1;
            }
            else
            {
                u2End = u2Mid;
            }
        }
    }

    return Interp(strLUT.i4X[u2Start - 1], strLUT.i4X[u2Start], strLUT.i4Y[u2Start - 1], strLUT.i4Y[u2Start], XX);
}

int compare(const void *a, const void *b)
{
    int c = *(int *)a;
    int d = *(int *)b;

    if (c < d)
    {
        return -1;
    }
    else if (c == d)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

MS_S32 Interp_IQ(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX)
{
    MS_S64 nBase = 10;
    MS_S64 sX1 = X1;
    MS_S64 sX2 = X2;
    MS_S64 sY1 = Y1;
    MS_S64 sY2 = Y2;
    MS_S64 i4Min = (sX2 < sX1) ? sX2 : sX1;
    MS_S64 i4Max = (sX1 < sX2) ? sX2 : sX1;
    MS_S64 i4MinY = (i4Min < sX1) ? sY2 : sY1;
    MS_S64 i4MaxY = (sX1 < i4Max) ? sY2 : sY1;
    MS_S64 nDividend, nDivisor, nRemainder, first_out;

    if (X1 == X2)
        return Y1;
    else if (XX <= i4Min)
        return i4MinY;
    else if (XX >= i4Max)
        return i4MaxY;
    else
    {
        nDividend = ((XX - sX1) * (sY2 - sY1)) << nBase;
        nDivisor = sX2 - sX1;
        nRemainder = 0;
        first_out = CamOsMathDivS64(nDividend, nDivisor, &nRemainder);
        first_out = first_out >> nBase;

        return sY1 + first_out;
    }
}

MS_S32 Interp_LUT_IQ(INTP_LUT_IQ strLUT, MS_S32 XX)
{
    MS_S32 i;
    MS_U16 u2Max = strLUT.u2NumOfPoints;

    if (strLUT.i4X[0] < strLUT.i4X[u2Max - 1])
    {
        if (XX <= strLUT.i4X[0])
        {
            return strLUT.i4Y[0];
        }
        else if (XX >= strLUT.i4X[u2Max - 1])
        {
            return strLUT.i4Y[u2Max - 1];
        }
        else
        {
            for (i = 1; i < u2Max; i++)
            {
                MS_BOOL b1 = (XX - strLUT.i4X[i - 1]) >= 0;
                MS_BOOL b2 = (XX - strLUT.i4X[i]) < 0;

                if (b1 && b2)
                {
                    return Interp(strLUT.i4X[i - 1], strLUT.i4X[i], strLUT.i4Y[i - 1], strLUT.i4Y[i], XX);
                }
            }
        }
    }
    else
    {
        if (XX >= strLUT.i4X[0])
        {
            return strLUT.i4Y[0];
        }
        else if (XX <= strLUT.i4X[u2Max - 1])
        {
            return strLUT.i4Y[u2Max - 1];
        }
        else
        {
            for (i = 1; i < u2Max; i++)
            {
                MS_BOOL b1 = (XX - strLUT.i4X[i - 1]) < 0;
                MS_BOOL b2 = (XX - strLUT.i4X[i]) >= 0;

                if (b1 && b2)
                {
                    return Interp(strLUT.i4X[i - 1], strLUT.i4X[i], strLUT.i4Y[i - 1], strLUT.i4Y[i], XX);
                }
            }
        }
    }

    return strLUT.i4Y[0];
}

MS_S32 _exp(MS_S32 a, MS_S32 b)
{
    MS_S32 tmp = a;

    while (1)
    {
        if (b == 0)
        {
            return 1;
        }
        else if (b == 1)
        {
            return tmp;
        }
        tmp = tmp * a;
        b--;
    }
}

MS_S32 TwoComp2Int(MS_S32 in, MS_S32 range)
{
    MS_S32 out = 0;

    if (range < 256)
    {
        if (in & 0x100)
            out = in | 0xFFFFFF00;
        else
            out = in;
    }
    else if ((range - 256) < 256)
    {
        if (in & 0x200)
            out = in | 0xFFFFFE00;
        else
            out = in;
    }
    else if ((range - 512) < 512)
    {
        if (in & 0x400)
            out = in | 0xFFFFFC00;
        else
            out = in;
    }

    return out;
}

MS_S64 roundRSl(MS_S64 indata, MS_U32 n)
{
    MS_S64 Out;

    if (indata >= 0)
    {
        Out = indata >> (n - 1);
        if (Out & 1)
        {
            Out = Out + 1;
        }
        Out = Out >> 1;
    }
    else
    {
        Out = (-indata) >> (n - 1);
        if (Out & 1)
        {
            Out = Out + 1;
        }
        Out = Out >> 1;
        Out = -Out;
    }

    return Out;
}

MS_S32 interto_twos_complement(MS_S32 in)
{
    MS_S32 out = in;

    if (in < 0)
    {
        out = in & 0xFFF;
        out = out + 0x1000;
    }

    return out;
}

MS_U32 IQ_InterpXBase(MS_U32 Xin, MS_U32 XinL, MS_U32 XinR, MS_U32 YinL, MS_U32 YinR, MS_U32 Base, MS_S32 BaseHalf)
{
    MS_S64 nDividend = Base * (Xin - XinL);
    MS_S64 nDivisor = XinR - XinL;
    MS_S64 nRemainder = 0;
    MS_S64 first_out = CamOsMathDivS64(nDividend, nDivisor, &nRemainder);
    MS_U32 nResult = CamOsMathDivS64((MS_S64)Base * YinL + BaseHalf + first_out * ((MS_S64)YinR - YinL), Base, &nRemainder);

    return nResult;
}

MS_U32 IQ_para_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    MS_U32 out2 = 0;
    MS_U32 scale;
    MS_U32 result;
    MS_S32 rangeY;
    MS_S32 shift = 0;
    MS_U8 pos;
    MS_U8 i;
    MS_U8 doCalc = 1;
    MS_U8 Td;
    MS_U8 interid;

    if (doInter == 1)
    {
        if (yinR == yinL)
        {
            out2 = yinR;
        }
        else if (xin > xinR)
        {
            out2 = yinR;
        }
        else if (xin < xinL)
        {
            out2 = yinL;
        }
        else
        {
            scale = (xinR - xinL) >> 4;
            result = xin - xinL;
            rangeY = yinR - yinL;

            for (i = 0; i <= 16; i++)
            {
                pos = i;
                if ((result >= scale) && doCalc)
                {
                    result = result - scale;
                }
                else if ((result < scale) && doCalc)
                {
                    doCalc = 0;

                    if (pos == 0)
                    {
                        out2 = yinL;
                    }
                    else if (pos == 16)
                    {
                        out2 = yinR;
                    }
                    else if (pos == 8)
                    {
                        out2 = yinL + ((rangeY + 1) >> 1);
                    }
                    else
                    {
                        if (pos > 8)
                        {
                            Td = 1;
                            interid = 16 - pos;
                        }
                        else
                        {
                            Td = 0;
                            interid = pos;
                        }

                        if (interid > 4)
                        {
                            out2 = (rangeY + 2) >> 2;
                            interid = interid - 4;
                        }
                        else
                        {
                            out2 = 0;
                        }

                        switch (interid)
                        {
                            case 1:
                                shift = (rangeY + 8) >> 4;
                                break;
                            case 2:
                                shift = (rangeY + 4) >> 3;
                                break;
                            case 3:
                                shift = ((rangeY + 8) >> 4) + ((rangeY + 4) >> 3);
                                break;
                            case 4:
                                shift = (rangeY + 2) >> 2;
                                break;
                        }

                        if (Td)
                            out2 = yinR - out2 - shift;
                        else
                            out2 = out2 + yinL + shift;
                    }
                }
            }
        }
    }
    else
    {
        out2 = yinR;
    }

    return out2;
}

MS_U32 IQ_para_interS(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_S32 yinL, MS_S32 yinR)
{
    MS_U32 out2 = 0;
    MS_U32 scale;
    MS_U32 result;
    MS_S32 rangeY;
    MS_S32 shift = 0;
    MS_U8 pos;
    MS_U8 i;
    MS_U8 doCalc = 1;
    MS_U8 Td;
    MS_U8 interid;

    if (doInter == 1)
    {
        if (yinR == yinL)
        {
            out2 = yinR;
        }
        else if (xin > xinR)
        {
            out2 = yinR;
        }
        else if (xin < xinL)
        {
            out2 = yinL;
        }
        else
        {
            scale = (xinR - xinL) >> 4;
            result = xin - xinL;
            rangeY = yinR - yinL;

            for (i = 0; i <= 16; i++)
            {
                pos = i;
                if ((result >= scale) && doCalc)
                {
                    result = result - scale;
                }
                else if ((result < scale) && doCalc)
                {
                    doCalc = 0;

                    if (pos == 0)
                    {
                        out2 = yinL;
                    }
                    else if (pos == 16)
                    {
                        out2 = yinR;
                    }
                    else if (pos == 8)
                    {
                        out2 = yinL + ((rangeY + 1) >> 1);
                    }
                    else
                    {
                        if (pos > 8)
                        {
                            Td = 1;
                            interid = 16 - pos;
                        }
                        else
                        {
                            Td = 0;
                            interid = pos;
                        }

                        if (interid > 4)
                        {
                            out2 = (rangeY + 2) >> 2;
                            interid = interid - 4;
                        }
                        else
                        {
                            out2 = 0;
                        }

                        switch (interid)
                        {
                            case 1:
                                shift = (rangeY + 8) >> 4;
                                break;
                            case 2:
                                shift = (rangeY + 4) >> 3;
                                break;
                            case 3:
                                shift = ((rangeY + 8) >> 4) + ((rangeY + 4) >> 3);
                                break;
                            case 4:
                                shift = (rangeY + 2) >> 2;
                                break;
                        }

                        if (Td)
                            out2 = yinR - out2 - shift;
                        else
                            out2 = out2 + yinL + shift;
                    }
                }
            }
        }
    }
    else
    {
        out2 = yinR;
    }

    return out2;
}

void **Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size)
{
    MS_U32 i;
    void **p = (void **)CamOsMemCalloc(h * sizeof(void *) + h * w * size, 1);

    for (i = 0; i < h; i++)
    {
        p[i] = (MS_U8 *)(p + h) + i * w * size;
    }

    return p;
}

void Decallocate2dArray(void **ptr)
{
    if (ptr != NULL)
    {
        CamOsMemRelease(ptr);
    }
}

MS_S32 MinMaxNormalizationS32(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax)
{
    MS_S32 outValue = (outYMax - outYMin) * (inValue - inXMin) / (inXMax - inXMin) + outYMin;

    return outValue;
}

int Ceil_Log2(int val)
{
    int ret = 0, x = val;

    while (x)
    {
        x >>= 1;
        ret++;
    }

    return ret;
}

MS_U32 Calc_STDEV_Power(MS_U16 *Ratio, MS_U8 size, MS_U16 average)
{
    MS_U32 sum = 0;
    MS_U8 bad = 0;
    MS_S32 diff;
    int i;

    for (i = 0; i < size; i++)
    {
        if (Ratio[i] == 0)
        {
            bad++;
        }
        else
        {
            diff = (Ratio[i] >= average) ? (Ratio[i] - average) : (average - Ratio[i]);
            sum += (diff * 4) * (diff * 4);
        }
    }
    return sum / (MS_U32)(size - bad);
}

MS_U16 Get_Color_Ratio(MS_U16 *Ratio, MS_U8 size, MS_U8 UniformRow, char *ratioPrint, MS_U32 *Diff)
{
    MS_S32 sumY = 0;
    MS_S32 sumX = 0;
    MS_S32 sumXX = 0;
    MS_S32 sumXY = 0;
    MS_S32 intercept, slope, num, det;
    MS_U8 bad = 0;
    MS_S16 delta;
    int i;

    for (i = 0; i < size; i++)
    {
        if (Ratio[i] == 0)
        {
            bad++;
        }
        else
        {
            sumY += Ratio[i] * 32;
            sumX += i + 1;
            sumXX += (i + 1) * (i + 1);
            sumXY += (i + 1) * Ratio[i] * 32;
        }
    }
    num = size - bad;
    det = sumXX * num - sumX * sumX;
    if (det == 0)
    {
        ratioPrint[0] = 0;
        return 0x400;
    }
    intercept = (sumXX * sumY - sumXY * sumX) / det;
    slope = (sumXY * num - sumY * sumX) / det;
    for (i = 0; i < size; i++)
    {
        if (Ratio[i] != 0)
        {
            *Diff += abs(intercept + slope * (i + 1) - Ratio[i] * 32);
        }
    }
    *Diff = *Diff / (MS_U32)num;
    if (UniformRow < 16)
    {
        delta = -(MS_S16)((slope + 4) / 8);
    }
    else
    {
        delta = (MS_S16)((slope + 4) / 8);
    }
    CamOsSprintf(ratioPrint, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", Ratio[0], Ratio[1], Ratio[2], Ratio[3], Ratio[4], Ratio[5], Ratio[6], Ratio[7], Ratio[8], Ratio[9], Ratio[10], Ratio[11], Ratio[12], Ratio[13], Ratio[14], Ratio[15], intercept, slope);
    return delta + 0x400;
}

void Check_Shading_Init(IQ_autoshading_ctrl *ALSC_adj, MS_BOOL reset)
{
    ALSC_adj->LastStableFcount = 30;
    ALSC_adj->StableCount = 0;
    ALSC_adj->ComplexCount = 0;
    if (reset)
    {
        ALSC_adj->InverseR = 0;
        ALSC_adj->InverseB = 0;
        ALSC_adj->LastRatioR = 0xffff;
        ALSC_adj->LastRatioB = 0xffff;
        ALSC_adj->NoImproveCount = 0;
    }
}

MS_U16 Get_Uniform_Rows_average(IQ_autoshading *S_H, IQ_autoshading *S_V, MS_U8 *Uniformlinecheck, MS_U8 num, MS_BOOL print, IQ_autoshading_fitting *UlineRatio)
{
    char ratioPrint[160];
    MS_U32 sum = 0;
    MS_U32 weight = 0;
    int i;

    for (i = 0; i < num; i++)
    {
        UlineRatio[i].Diff = 0;
        if (Uniformlinecheck[i] >= 64)
        {
            UlineRatio[i].Ratio = Get_Color_Ratio(S_V[Uniformlinecheck[i] - 64].ratio, 16, Uniformlinecheck[i] - 64, ratioPrint, &UlineRatio[i].Diff);
        }
        else
        {
            UlineRatio[i].Ratio = Get_Color_Ratio(S_H[Uniformlinecheck[i]].ratio, 16, Uniformlinecheck[i], ratioPrint, &UlineRatio[i].Diff);
        }
        if (print == 1)
        {
            CamOsPrintf("%d %d %s \n", Uniformlinecheck[i], UlineRatio[i].Ratio, ratioPrint);
        }
    }
    for (i = 0; i < num; i++)
    {
        sum += UlineRatio[i].Diff * UlineRatio[i].Ratio;
        weight += UlineRatio[i].Diff;
    }
    if (weight == 0)
    {
        for (i = 0; i < num; i++)
        {
            sum += UlineRatio[i].Ratio;
        }
        weight = num;
    }
    return weight ? (sum + (weight >> 1)) / weight : 0x400;
}

MS_U8 Check_Shading_Performance(ISPAESample1_t *tAvgs, IQ_autoshading *R_V, IQ_autoshading *B_V, IQ_autoshading *R_H, IQ_autoshading *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH, IQ_autoshading_fitting *UlineRatio)
{
    MS_U8 Uniformline[128] = {0xff};
    MS_U8 start = 16 - SearchRange;
    MS_U8 count = 0;
    MS_U8 badH, badV;
    MS_U32 sumY = 0;
    MS_U32 powRH, powBH, powRV, powBV;
    MS_U16 sumRH, sumBH, sumRV, sumBV;
    MS_U8 frame = framecount % 5;
    ISPAESample1_t *H, *V;
    int half, pos, line, i;

    for (i = 0; i < 0x400; i++)
    {
        sumY += tAvgs[i].y;
    }
    if (DebugLevel == 1 && frame == 0)
    {
        CamOsPrintf("#######Uniform line index:#######\n");
    }
    for (half = 0; half < 2; half++)
    {
        for (pos = start; pos < start + SearchRange * 2; pos++)
        {
            line = pos + half * 32;
            badH = 0;
            badV = 0;
            sumRH = 0;
            sumBH = 0;
            sumRV = 0;
            sumBV = 0;
            for (i = 0; i < 16; i++)
            {
                H = &tAvgs[pos * 32 + half * 16 + i];
                V = &tAvgs[(half * 16 + i) * 32 + pos];
                if (H->g == 0)
                {
                    R_H[line].ratio[i] = H->r * 0x3ff;
                    B_H[line].ratio[i] = H->b * 0x3ff;
                }
                else
                {
                    R_H[line].ratio[i] = (H->r * 0x3ff + (H->g >> 1)) / H->g;
                    B_H[line].ratio[i] = (H->b * 0x3ff + (H->g >> 1)) / H->g;
                }
                if (V->g == 0)
                {
                    R_V[line].ratio[i] = V->r * 0x3ff;
                    B_V[line].ratio[i] = V->b * 0x3ff;
                }
                else
                {
                    R_V[line].ratio[i] = (V->r * 0x3ff + (V->g >> 1)) / V->g;
                    B_V[line].ratio[i] = (V->b * 0x3ff + (V->g >> 1)) / V->g;
                }
                if (H->y < 10 || H->y > 128)
                {
                    R_H[line].ratio[i] = 0;
                    B_H[line].ratio[i] = 0;
                    badH++;
                }
                if (V->y < 10 || V->y > 128)
                {
                    R_V[line].ratio[i] = 0;
                    B_V[line].ratio[i] = 0;
                    badV++;
                }
                sumRH += R_H[line].ratio[i];
                sumBH += B_H[line].ratio[i];
                sumRV += R_V[line].ratio[i];
                sumBV += B_V[line].ratio[i];
            }
            powRH = 0;
            powBH = 0;
            powRV = 0;
            powBV = 0;
            if (badH < 8)
            {
                powRH = Calc_STDEV_Power(R_H[line].ratio, 16, (sumRH + ((16 - badH) >> 1)) / (16 - badH));
                powBH = Calc_STDEV_Power(B_H[line].ratio, 16, (sumBH + ((16 - badH) >> 1)) / (16 - badH));
            }
            if (badV < 8)
            {
                powRV = Calc_STDEV_Power(R_V[line].ratio, 16, (sumRV + ((16 - badV) >> 1)) / (16 - badV));
                powBV = Calc_STDEV_Power(B_V[line].ratio, 16, (sumBV + ((16 - badV) >> 1)) / (16 - badV));
            }
            if (DebugLevel == 4)
            {
                CamOsPrintf("[%s]Num=%d, Complex R_H=%d, B_H=%d, BDCount_H= %d, R_V=%d, B_V=%d, BDCount_V= %d\n", __FUNCTION__, line, powRH, powBH, badH, powRV, powBV, badV);
            }
            if (powRH < ComplexTH && powBH < ComplexTH && badH < 8)
            {
                Uniformline[count] = line;
                if (DebugLevel == 1 && frame == 0)
                {
                    CamOsPrintf("Counter:%d, Lineindex:%d R_value:%d , B_value:%d\n", count + 1, line, powRH, powBH);
                }
                count++;
            }
            if (powRV < ComplexTH && powBV < ComplexTH && badV < 8)
            {
                Uniformline[count] = line + 64;
                if (DebugLevel == 1 && frame == 0)
                {
                    CamOsPrintf("Counter:%d, Lineindex:%d R_value:%d , B_value:%d\n", count + 1, line + 64, powRV, powBV);
                }
                count++;
            }
        }
    }
    if (count > UniformLineTH && sumY >= 0x3c00)
    {
        *RCurr = Get_Uniform_Rows_average(R_H, R_V, Uniformline, count, DebugLevel == 0xff, UlineRatio);
        *BCurr = Get_Uniform_Rows_average(B_H, B_V, Uniformline, count, DebugLevel == 0xff, UlineRatio);
        return 1;
    }
    return 0;
}

MS_U64 MinMaxNormalizationU64(MS_U64 inValue, MS_U64 inXMin, MS_U64 inXMax, MS_U64 outYMin, MS_U64 outYMax)
{
    MS_U64 remainder = 0;

    return CamOsMathDivU64((inValue - inXMin) * (outYMax - outYMin), inXMax - inXMin, &remainder) + outYMin;
}

MS_U32 Leading_Detect(MS_U32 input, MS_U8 mbit)
{
    MS_U32 pos = mbit;

    if (input == 0)
    {
        return 0;
    }
    while (!(input & (1 << mbit)))
    {
        input <<= 1;
        pos--;
    }
    return pos;
}
