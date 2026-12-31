#include <linux/string.h>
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
    MS_S32 MVar1;
    int iVar2;
    MS_S32 X2;
    u32 uVar3;
    int *piVar4;

    uVar3 = (u32)strLUT.u2NumOfPoints;
    MVar1 = strLUT.i4X[0];
    iVar2 = *(int *)(((u8 *)&strLUT + 64) + uVar3 * 4);
    if (MVar1 < iVar2)
    {
        if (XX <= MVar1)
            return strLUT.i4Y[0];
        if (XX < iVar2)
        {
            piVar4 = (int *)((u8 *)&strLUT + 68);
            iVar2 = 1;
            while ( 1 )
            {
                if ((int)uVar3 <= iVar2)
                    return strLUT.i4Y[0];
                MVar1 = *piVar4;
                piVar4 = piVar4 + 1;
                X2 = *piVar4;
                if ((-1 < XX - MVar1) && (XX - X2 < 0))
                    break;
                iVar2 = iVar2 + 1;
            }
        LAB_6003c470:
            MVar1 = Interp(MVar1,X2,strLUT.i4Y[iVar2 - 1],strLUT.i4Y[iVar2],XX);
            return MVar1;
        }
    }
    else
    {
        if (MVar1 <= XX)
            return strLUT.i4Y[0];
        if (iVar2 < XX)
        {
            piVar4 = (int *)((u8 *)&strLUT + 68);
            iVar2 = 1;
            while ( 1 )
            {
                if ((int)uVar3 <= iVar2)
                    return strLUT.i4Y[0];
                MVar1 = *piVar4;
                piVar4 = piVar4 + 1;
                X2 = *piVar4;
                if ((XX - MVar1 < 0) && (-1 < XX - X2))
                    break;
                iVar2 = iVar2 + 1;
            }
            goto LAB_6003c470;
        }
    }
    return strLUT.i4Y[uVar3 - 1];
}

MS_S32 Interp_LUT_P(INTP_LUT_P strLUT, MS_S32 XX)
{
    int iVar1;
    MS_S32 MVar2;
    MS_S32 *pMVar3;
    MS_S32 X2;
    int *piVar4;
    int iVar5;
    u32 uVar6;

    piVar4 = strLUT.i4X;
    pMVar3 = strLUT.i4Y;
    uVar6 = *(u32 *)&strLUT & 0xffff;
    iVar5 = *piVar4;
    iVar1 = piVar4[uVar6 + 0x3fffffff];
    if (iVar5 < iVar1)
    {
        if (iVar5 < XX)
        {
            if (iVar1 <= XX)
            {
            LAB_6003c554:
                return pMVar3[uVar6 + 0x3fffffff];
            }
            for (iVar1 = 1; iVar1 < (int)uVar6; iVar1 = iVar1 + 1)
            {
                MVar2 = *piVar4;
                piVar4 = piVar4 + 1;
                X2 = *piVar4;
                if ((-1 < XX - MVar2) && (XX - X2 < 0))
                {
                LAB_6003c510:
                    MVar2 = Interp(MVar2,X2,pMVar3[iVar1 + -1],pMVar3[iVar1],XX);
                    return MVar2;
                }
            }
        }
    }
    else if (XX < iVar5)
    {
        if (XX <= iVar1)
            goto LAB_6003c554;
        for (iVar1 = 1; iVar1 < (int)uVar6; iVar1 = iVar1 + 1)
        {
            MVar2 = *piVar4;
            piVar4 = piVar4 + 1;
            X2 = *piVar4;
            if ((XX - MVar2 < 0) && (-1 < XX - X2))
                goto LAB_6003c510;
        }
    }
    return *pMVar3;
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
    short sVar1;
    int iVar2;
    u32 uVar3;
    int iVar4;
    int iVar5;
    u32 uVar6;
    int iVar7;
    u32 uVar8;
    int iVar9;
    int iVar10;

    uVar3 = (u32)size;
    uVar8 = 0;
    iVar2 = 0;
    iVar5 = 0;
    iVar10 = 0;
    iVar9 = 0;
    iVar4 = 0;
    while (iVar4 < (int)uVar3)
    {
        uVar6 = (u32)Ratio[iVar4];
        iVar7 = iVar4 + 1;
        if (uVar6 == 0)
        {
            uVar8 = (uVar8 + 1) & 0xff;
            iVar4 = iVar7;
        }
        else
        {
            iVar10 = iVar10 + uVar6 * 0x20;
            iVar9 = iVar9 + iVar4 + 1;
            iVar2 = iVar7 * iVar7 + iVar2;
            iVar5 = iVar5 + iVar7 * uVar6 * 0x20;
            iVar4 = iVar7;
        }
    }
    uVar8 = uVar3 - uVar8;
    iVar4 = iVar2 * uVar8 - iVar9 * iVar9;
    iVar2 = ((int)(iVar2 * iVar10 - iVar5 * iVar9) / (int)(iVar4));
    iVar5 = ((int)(iVar5 * uVar8 - iVar10 * iVar9) / (int)(iVar4));
    iVar9 = 0;
    iVar10 = iVar2 + iVar5;
    iVar4 = -iVar10;
    while (iVar9 < (int)uVar3)
    {
        uVar6 = (u32)Ratio[iVar9];
        iVar9 = iVar9 + 1;
        if (uVar6 != 0)
        {
            iVar7 = iVar10 + uVar6 * -0x20;
            if (iVar7 < 0)
                iVar7 = iVar4 + uVar6 * 0x20;
            *Diff = iVar7 + *Diff;
        }
        iVar4 = iVar4 - iVar5;
        iVar10 = iVar10 + iVar5;
    }
    uVar3 = ((u32)(*Diff) / (u32)(uVar8));
    iVar4 = iVar5 + 4;
    *Diff = uVar3;
    if (UniformRow < 0x10)
    {
        if (iVar4 < 0)
            iVar4 = iVar5 + 0xb;
        sVar1 = -(short)(iVar4 >> 3);
    }
    else
    {
        if (iVar4 < 0)
            iVar4 = iVar5 + 0xb;
        sVar1 = (short)(iVar4 >> 3);
    }
    CamOsSprintf(ratioPrint,"%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",(u32)*Ratio, (u32)Ratio[1],(u32)Ratio[2],(u32)Ratio[3],(u32)Ratio[4],(u32)Ratio[5], (u32)Ratio[6],(u32)Ratio[7],(u32)Ratio[8],(u32)Ratio[9],(u32)Ratio[10], (u32)Ratio[0xb],(u32)Ratio[0xc],(u32)Ratio[0xd],(u32)Ratio[0xe],(u32)Ratio[0xf], iVar2,iVar5);
    return sVar1 + 0x100;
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
    u8 bVar1;
    MS_U16 MVar2;
    u16 uVar3;
    MS_U16 MVar4;
    u32 uVar5;
    IQ_autoshading *pIVar6;
    u32 uVar7;
    MS_U8 UniformRow;
    int iVar8;
    int iVar9;
    IQ_autoshading_fitting *pIVar10;
    int iVar11;
    IQ_autoshading_fitting *pIVar12;
    MS_U32 MVar13;
    char ratioPrint[160];

    uVar5 = (u32)num;
    pIVar12 = UlineRatio;
    for (iVar11 = 0; iVar11 < (int)uVar5; iVar11 = iVar11 + 1)
    {
        bVar1 = Uniformlinecheck[iVar11];
        pIVar12->Diff = 0;
        if (bVar1 < 0x40)
        {
            uVar7 = (u32)Uniformlinecheck[iVar11];
            UniformRow = Uniformlinecheck[iVar11];
            pIVar6 = S_H;
        }
        else
        {
            UniformRow = Uniformlinecheck[iVar11] - 0x40;
            uVar7 = Uniformlinecheck[iVar11] + 0x7ffffc0;
            pIVar6 = S_V;
        }
        MVar4 = Get_Color_Ratio(pIVar6[uVar7].ratio,16,UniformRow,ratioPrint,&pIVar12->Diff);
        pIVar12->Ratio = MVar4;
        if (print == 1)
            CamOsPrintf("%d %d %s \n",(u32)Uniformlinecheck[iVar11],(u32)pIVar12->Ratio,ratioPrint);
        pIVar12 = pIVar12 + 1;
    }
    iVar11 = 0;
    while (iVar11 < (int)(uVar5 - 1))
    {
        iVar9 = iVar11;
        for (iVar8 = iVar11 + 1; pIVar12 = UlineRatio + iVar9, iVar8 < (int)uVar5; iVar8 = iVar8 + 1)
        {
            if (UlineRatio[iVar9].Diff < UlineRatio[iVar8].Diff)
                iVar9 = iVar8;
        }
        MVar13 = UlineRatio[iVar11].Diff;
        MVar4 = UlineRatio[iVar11].Ratio;
        pIVar10 = UlineRatio + iVar11;
        MVar2 = pIVar12->Ratio;
        uVar3 = *(u16 *)((u8 *)pIVar12 + 0x6);
        pIVar10->Diff = pIVar12->Diff;
        pIVar10->Ratio = MVar2;
        *(u16 *)((u8 *)pIVar10 + 0x6) = uVar3;
        pIVar12->Diff = MVar13;
        pIVar12->Ratio = MVar4;
        iVar11 = iVar11 + 1;
    }
    uVar7 = 0;
    iVar11 = 0;
    iVar9 = 0;
    while (iVar9 < (int)uVar5)
    {
        pIVar12 = UlineRatio + iVar9;
        iVar9 = iVar9 + 1;
        iVar11 = iVar9 * (u32)pIVar12->Ratio + iVar11;
        uVar7 = (uVar7 + iVar9) & 0xffff;
    }
    uVar5 = ((u32)(iVar11 + (uVar7 >> 1)) / (u32)(uVar7));
    return (MS_U16)uVar5;
}

MS_U8 Check_Shading_Performance(ISPAESample1_t *tAvgs, IQ_autoshading *R_V, IQ_autoshading *B_V, IQ_autoshading *R_H, IQ_autoshading *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH, IQ_autoshading_fitting *UlineRatio)
{
    MS_U8 *pMVar1;
    u8 bVar2;
    unsigned char bVar3;
    MS_U8 MVar4;
    u16 uVar5;
    MS_U16 MVar6;
    int iVar7;
    MS_U32 v2;
    MS_U32 v3;
    MS_U32 v5;
    MS_U32 v6;
    int iVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    ISPAESample1_t *pIVar12;
    MS_U16 *pMVar13;
    u32 uVar14;
    u32 uVar15;
    u32 v7;
    int iVar16;
    ISPAESample1_t *pIVar17;
    u16 *puVar18;
    MS_U16 *pMVar19;
    MS_U16 *pMVar20;
    u32 uVar21;
    u64 uVar22;
    u32 local_12c;
    u32 local_128;
    MS_U16 *local_124;
    IQ_autoshading *local_11c;
    IQ_autoshading *local_118;
    u32 local_114;
    IQ_autoshading *local_10c;
    u32 local_108;
    u32 local_f8;
    u32 local_f4;
    u32 local_f0;
    int local_e8;
    int local_e0;
    ISPAESample1_t *local_dc;
    MS_U8 Uniformlinecheck[128];

    uVar10 = (u32)ComplexTH;
    Uniformlinecheck[0] = 0xff;
    Uniformlinecheck[1] = 0;
    Uniformlinecheck[2] = 0;
    Uniformlinecheck[3] = 0;
    memset(Uniformlinecheck + 4,0,0x7c);
    uVar5 = 0;
    uVar11 = (0x10 - SearchRange) & 0xff;
    pIVar12 = tAvgs;
    do
    {
        pMVar1 = &pIVar12->y;
        pIVar12 = pIVar12 + 1;
        uVar5 = uVar5 + *pMVar1;
    } while (pIVar12 != tAvgs + 0x400);
    uVar22 = (((u64)((u32)(framecount) % (u32)(5)) << 32) | ((u32)(framecount) / (u32)(5)));
    iVar8 = (int)(uVar22 >> 0x20);
    if ((DebugLevel == 1) && (iVar8 == 0))
        CamOsPrintf("#######Uniform line index:#######\n");
    uVar15 = 0;
    local_e0 = uVar11 << 5;
    bVar3 = 0;
    uVar21 = uVar11;
    local_dc = tAvgs;
    while ( 1 )
    {
        local_11c = R_V + uVar21;
        local_118 = B_V + uVar21;
        local_10c = B_H + uVar21;
        local_124 = R_H[uVar21].ratio + 0xf;
        local_e8 = local_e0;
        local_128 = uVar21;
        uVar14 = uVar21;
        for (local_114 = uVar11; local_108 = uVar14 & 0xff, (int)local_114 < (int)(uVar11 + (u32)SearchRange * 2); local_114 = local_114 + 1)
        {
            v7 = 0;
            pIVar17 = tAvgs + local_e8;
            pMVar20 = local_11c[-1].ratio + 0xf;
            puVar18 = local_124 + -0x10;
            pMVar19 = local_118[-1].ratio + 0xf;
            pMVar13 = local_10c[-1].ratio + 0xf;
            local_12c = 0;
            pIVar12 = local_dc + local_114;
            uVar9 = 0;
            local_f4 = 0;
            local_f0 = 0;
            local_f8 = 0;
            do
            {
                bVar2 = pIVar17->g;
                if (bVar2 == 0)
                {
                    puVar18[1] = (u16)pIVar17->r * 0xff;
                    pMVar13[1] = (u16)pIVar17->b * 0xff;
                    pMVar20[1] = (u16)pIVar12->r * 0xff;
                    pMVar19[1] = (u16)pIVar12->b * 0xff;
                }
                else
                {
                    iVar7 = ((int)((u32)pIVar17->r * 0xff + (u32)(bVar2 >> 1)) / (int)((u32)bVar2));
                    puVar18[1] = (u16)iVar7;
                    iVar7 = ((int)((u32)pIVar17->b * 0xff + (u32)(pIVar17->g >> 1)) / (int)((u32)pIVar17->g));
                    pMVar13[1] = (u16)iVar7;
                    iVar7 = ((int)((u32)pIVar12->r * 0xff + (u32)(pIVar12->g >> 1)) / (int)((u32)pIVar12->g));
                    pMVar20[1] = (u16)iVar7;
                    iVar7 = ((int)((u32)pIVar12->b * 0xff + (u32)(pIVar12->g >> 1)) / (int)((u32)pIVar12->g));
                    pMVar19[1] = (u16)iVar7;
                }
                bVar2 = pIVar12->y;
                if (0x76 < pIVar17->y - 10U)
                {
                    local_12c = (local_12c + 1) & 0xff;
                    puVar18[1] = 0;
                    pMVar13[1] = 0;
                }
                if (0x76 < bVar2 - 10U)
                {
                    pMVar20[1] = 0;
                    v7 = (v7 + 1) & 0xff;
                    pMVar19[1] = 0;
                }
                puVar18 = puVar18 + 1;
                pIVar17 = pIVar17 + 1;
                pIVar12 = pIVar12 + 0x20;
                pMVar13 = pMVar13 + 1;
                uVar9 = (uVar9 + *puVar18) & 0xffff;
                local_f8 = (local_f8 + *pMVar13) & 0xffff;
                pMVar20 = pMVar20 + 1;
                local_f4 = (local_f4 + *pMVar20) & 0xffff;
                pMVar19 = pMVar19 + 1;
                local_f0 = (local_f0 + *pMVar19) & 0xffff;
            } while (puVar18 != local_124);
            if (local_12c < 8)
            {
                iVar16 = 0x10 - local_12c;
                iVar7 = ((int)(uVar9 + (iVar16 >> 1)) / (int)(iVar16));
                v2 = Calc_STDEV_Power((MS_U16 *)(local_124 + -0xf),16,(MS_U16)iVar7);
                iVar7 = ((int)(local_f8 + (iVar16 >> 1)) / (int)(iVar16));
                v3 = Calc_STDEV_Power(local_10c->ratio,16,(MS_U16)iVar7);
            }
            else
            {
                v3 = 0;
                v2 = 0;
            }
            if (v7 < 8)
            {
                iVar16 = 0x10 - v7;
                iVar7 = ((int)(local_f4 + (iVar16 >> 1)) / (int)(iVar16));
                v5 = Calc_STDEV_Power(local_11c->ratio,16,(MS_U16)iVar7);
                iVar7 = ((int)(local_f0 + (iVar16 >> 1)) / (int)(iVar16));
                v6 = Calc_STDEV_Power(local_118->ratio,16,(MS_U16)iVar7);
            }
            else
            {
                v6 = 0;
                v5 = 0;
            }
            if (DebugLevel == 4)
                CamOsPrintf("[%s]Num=%d, Complex R_H=%d, B_H=%d, BDCount_H= %d, R_V=%d, B_V=%d, BDCount_V= %d\n" ,"Check_Shading_Performance",local_128,v2,v3,local_12c,v5,v6,v7);
            if (((v2 < uVar10) && (v3 < uVar10)) && (local_12c < 8))
            {
                Uniformlinecheck[uVar15] = (MS_U8)uVar14;
                if ((DebugLevel == 1) && (iVar8 == 0))
                    CamOsPrintf("Counter:%d, Lineindex:%d R_value:%d , B_value:%d\n",uVar15 + 1, local_128 + 0x40,v2,v3);
                uVar15 = (uVar15 + 1) & 0xff;
            }
            if (((v5 < uVar10) && (v6 < uVar10)) && (v7 < 8))
            {
                Uniformlinecheck[uVar15] = (MS_U8)uVar14 + '@';
                if ((DebugLevel == 1) && (iVar8 == 0))
                    CamOsPrintf("Counter:%d, Lineindex:%d R_value:%d , B_value:%d\n",uVar15 + 1, local_128 + 0x40,v2,v3);
                uVar15 = (uVar15 + 1) & 0xff;
            }
            local_128 = local_128 + 1;
            local_11c = local_11c + 1;
            local_118 = local_118 + 1;
            local_10c = local_10c + 1;
            local_124 = local_124 + 0x10;
            local_e8 = local_e8 + 0x20;
            uVar14 = local_108 + 1;
        }
        uVar21 = uVar21 + 0x20;
        local_e0 = local_e0 + 0x10;
        local_dc = local_dc + 0x200;
        if (bVar3)
            break;
        bVar3 = 1;
    }
    if ((UniformLineTH < uVar15) && (0x3bff < uVar5))
    {
        MVar6 = Get_Uniform_Rows_average(R_H,R_V,Uniformlinecheck,(MS_U8)uVar15,DebugLevel == 0xff,UlineRatio);
        *RCurr = MVar6;
        MVar6 = Get_Uniform_Rows_average(B_H,B_V,Uniformlinecheck,(MS_U8)uVar15,DebugLevel == 0xff,UlineRatio);
        *BCurr = MVar6;
        MVar4 = 1;
    }
    else
        MVar4 = 0;
    return MVar4;
}

MS_S32 Interp_LUT_IQ_P(INTP_LUT_IQ_P strLUT, MS_S32 XX)
{
    u32 uVar1;
    MS_S32 MVar2;
    u16 *puVar3;
    u32 uVar4;
    u16 *puVar5;
    int iVar6;
    u32 uVar7;

    puVar5 = strLUT.u16X;
    puVar3 = strLUT.u16Y;
    uVar7 = *(u32 *)&strLUT & 0xffff;
    uVar1 = (u32)*puVar5;
    uVar4 = (u32)puVar5[uVar7 + 0x7fffffff];
    if (uVar1 < uVar4)
    {
        if ((int)uVar1 < XX)
        {
            if ((int)uVar4 <= XX)
            {
            LAB_6003cd1e:
                return (u32)puVar3[uVar7 + 0x7fffffff];
            }
            for (iVar6 = 1; iVar6 < (int)uVar7; iVar6 = iVar6 + 1)
            {
                uVar1 = (u32)*puVar5;
                puVar5 = puVar5 + 1;
                uVar4 = (u32)*puVar5;
                if ((-1 < (int)(XX - uVar1)) && ((int)(XX - uVar4) < 0))
                {
                LAB_6003ccda:
                    MVar2 = Interp(uVar1,uVar4,(u32)puVar3[iVar6 + -1],(u32)puVar3[iVar6],XX);
                    return MVar2;
                }
            }
        }
    }
    else if (XX < (int)uVar1)
    {
        if (XX <= (int)uVar4)
            goto LAB_6003cd1e;
        for (iVar6 = 1; iVar6 < (int)uVar7; iVar6 = iVar6 + 1)
        {
            uVar1 = (u32)*puVar5;
            puVar5 = puVar5 + 1;
            uVar4 = (u32)*puVar5;
            if (((int)(XX - uVar1) < 0) && (-1 < (int)(XX - uVar4)))
                goto LAB_6003ccda;
        }
    }
    return (u32)*puVar3;
}

MS_S32 Int2TwoComp(MS_S32 in, MS_S32 range)
{
    if (range < 0x200)
    {
        if (in < 0)
            return (in & 0x1ffU) + 0x300;
    }
    else
    {
        if (0x3ff < range)
            return in;
        if (in < 0)
            return (in & 0x3ffU) + 0x400;
    }
    return 0;
}

MS_S32 twos_complement_to_inter(MS_S32 in)
{
    if (in << 0x13 < 0)
        in = ~((u32)~(in << 0x14) >> 0x14);
    return in;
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

void FindCurveMinMax(MS_S16 *Input, MS_S16 *IndexMin, MS_S16 *IndexMax)
{
    short *psVar1;
    short sVar2;
    int iVar3;
    int iVar4;
    int iVar5;
    int iVar6;
    int iVar7;
    int *piVar8;
    short *psVar9;
    MS_S32 slope[32];

    piVar8 = slope;
    CamOsMemset(slope,0,0x80);
    iVar4 = 0;
    psVar9 = Input + 0x1f;
    iVar3 = 0;
    do
    {
        piVar8 = piVar8 + 1;
        psVar1 = Input + 1;
        sVar2 = *Input;
        Input = Input + 1;
        iVar6 = (int)*psVar1 - (int)sVar2;
        *piVar8 = iVar6;
        if (0 < iVar6)
        {
            iVar4 = iVar4 + iVar6;
            iVar3 = iVar3 + 1;
        }
    } while (psVar9 != Input);
    piVar8 = slope + 0x1f;
    if (0x1f < iVar3)
        iVar3 = 0x20;
    if (iVar3 < 1)
        iVar3 = 1;
    iVar3 = ((int)(iVar4 + (iVar3 >> 1)) / (int)(iVar3));
    iVar4 = 0x1f;
    while ( 1 )
    {
        iVar6 = *piVar8;
        piVar8 = piVar8 + -1;
        iVar7 = *piVar8;
        iVar5 = iVar4 + -1;
        if (iVar7 < iVar6)
        {
            iVar7 = iVar6 - iVar7;
        }
        else
            iVar7 = iVar7 - iVar6;
        if ((iVar3 < iVar6) && (3 < iVar7))
            break;
        iVar4 = iVar5;
        if (iVar5 == 1)
        {
        LAB_6003d1b4:
            if (*IndexMin == -1)
                *IndexMin = 0;
            if (*IndexMax == -1)
                *IndexMax = 0x1f;
            return;
        }
    }
    *IndexMin = (MS_S16)iVar4;
    *IndexMax = 0x1f;
    goto LAB_6003d1b4;
}

void WDRCurve16To12(MS_S32 *Input, MS_S16 *f_curve_y, MS_U8 *f_curve_x_node)
{
    int *p0;
    int *p0_00;
    void *p0_01;
    int iVar1;
    int *piVar2;
    MS_S32 MVar3;
    int iVar5;
    int iVar8;
    s8 *psVar9;
    s8 *psVar10;
    MS_S32 *local_54;
    MS_U8 fc_in_x_node[32] = {[0 ... 31] = 11};

    psVar9 = (s8 *)fc_in_x_node;
    psVar10 = psVar9;
    p0 = CamOsMemCalloc(0x21,4);
    p0_00 = CamOsMemCalloc(0x20,4);
    p0_01 = CamOsMemCalloc(0x20,4);
    *p0 = 0;
    psVar10 = psVar9;
    piVar2 = p0;
    do
    {
        iVar1 = *piVar2;
        piVar2 = piVar2 + 1;
        *piVar2 = (1 << *psVar10) + iVar1;
        psVar10 = psVar10 + 1;
    } while (p0 + 0x20 != piVar2);
    psVar10 = (s8 *)(f_curve_x_node + -1);
    *p0_00 = 0;
    piVar2 = p0_00;
    do
    {
        psVar10 = psVar10 + 1;
        iVar1 = *piVar2;
        piVar2 = piVar2 + 1;
        *piVar2 = (1 << *psVar10) + iVar1;
    } while ((s8 *)(f_curve_x_node + 0x1e) != psVar10);
    local_54 = (MS_S32 *)((int)p0_01 + -4);
    iVar1 = 1;
    piVar2 = p0;
    do
    {
        MVar3 = *piVar2;
        for (iVar8 = iVar1; ((iVar5 = iVar1, iVar8 < 0x20 && (iVar5 = iVar8, p0_00[iVar8] < MVar3)) && (p0_00[iVar8] < 0x10000)); iVar8 = iVar8 + 1)
            ;
        iVar1 = iVar5;
        piVar2 = piVar2 + 1;
        MVar3 = MinMaxNormalizationS32(MVar3,p0_00[iVar1 + 0x3fffffff],p0_00[iVar1 + 0x40000000], (int)f_curve_y[iVar1 + 0x7fffffff],(int)f_curve_y[iVar1 + (-0x7fffffff - 1)]);
        local_54 = local_54 + 1;
        *local_54 = MVar3;
    } while (p0 + 0x20 != piVar2);
    iVar1 = 0;
    do
    {
        if (iVar1 == 0)
        {
            iVar8 = *Input;
            if (-1 < iVar8)
                goto LAB_6003d2f8;
        LAB_6003d34c:
            iVar8 = 0;
        LAB_6003d34e:
            iVar5 = *(int *)((int)p0_01 + (iVar8 + 1) * 4) - *(int *)((int)p0_01 + (iVar8 + 1) * 4 + -4);
        LAB_6003d36a:
            if (iVar1 != 0)
            {
                MVar3 = ((iVar5 * (Input[iVar1] - p0[iVar1]) + (1 << (u32)(u8)(psVar9[-1] - 1))) >> psVar9[-1]) + *(int *)((int)p0_01 + iVar8 * 4);
                goto LAB_6003d3b4;
            }
        LAB_6003d30c:
            *Input = iVar5 * (*Input - *p0) + *(int *)((int)p0_01 + iVar8 * 4);
        }
        else
        {
            iVar8 = Input[iVar1] >> psVar9[-1];
            if (iVar8 < 0)
                goto LAB_6003d34c;
        LAB_6003d2f8:
            if (0x1f < iVar8)
                iVar8 = 0x20;
            if (iVar8 != 0x20)
            {
                if (iVar8 != 0x1f)
                    goto LAB_6003d34e;
                iVar5 = *(int *)((int)p0_01 + 0x7c) - *(int *)((int)p0_01 + 0x78);
                goto LAB_6003d36a;
            }
            iVar5 = *(int *)((int)p0_01 + 0x7c) - *(int *)((int)p0_01 + 0x78);
            if (iVar1 == 0)
                goto LAB_6003d30c;
            MVar3 = ((iVar5 * (Input[iVar1] - p0[iVar1]) + (1 << (u32)(u8)(psVar9[-1] - 1))) >> psVar9[-1]) + *(int *)((int)p0_01 + 0x7c);
        LAB_6003d3b4:
            Input[iVar1] = MVar3;
        }
        iVar1 = iVar1 + 1;
        psVar9 = psVar9 + 1;
        if (iVar1 == 0x21)
        {
            CamOsMemRelease(p0);
            CamOsMemRelease(p0_00);
            CamOsMemRelease(p0_01);
            return;
        }
    } while ( 1 );
}

void WDRInverseDeGammaTo12(MS_S32 *Input, MS_U16 *LinearCurve)
{
    int iVar1;
    u32 uVar2;
    int iVar3;
    MS_S32 *pMVar4;
    int iVar5;
    int iVar6;

    iVar5 = 1;
    iVar6 = 0;
    iVar1 = iVar5;
    pMVar4 = Input;
    do
    {
        for (; (iVar3 = iVar1, iVar5 < 0x21 && (iVar3 = iVar5, (int)(u32)LinearCurve[iVar5] < *pMVar4)) ; iVar5 = iVar5 + 1)
            ;
        iVar5 = iVar3;
        uVar2 = (u32)LinearCurve[iVar5 + 0x7fffffff];
        if (iVar6 == 0)
        {
            iVar3 = LinearCurve[iVar5 + (-0x7fffffff - 1)] - uVar2;
            iVar1 = iVar3 >> 1;
            if (iVar3 < 1)
                iVar3 = 1;
            iVar1 = ((int)((*Input - uVar2) + iVar1) / (int)(iVar3));
            *Input = iVar1 + iVar5 + -1;
        }
        else
        {
            iVar3 = LinearCurve[iVar5 + (-0x7fffffff - 1)] - uVar2;
            iVar1 = iVar3 >> 1;
            if (iVar3 < 1)
                iVar3 = 1;
            iVar1 = ((int)(iVar1 + (*pMVar4 - uVar2) * 0x80) / (int)(iVar3));
            *pMVar4 = iVar1 + (iVar5 + -1) * 0x80;
        }
        iVar6 = iVar6 + 1;
        pMVar4 = pMVar4 + 1;
        iVar1 = iVar5;
    } while (iVar6 != 0x21);
}

void GenerateWDRCurve(MS_S32 *Input, MS_S32 *Output, MS_S16 *f_curve_y, MS_U8 *f_curve_node)
{
    void *p0;
    int *p0_00;
    void *p0_01;
    MS_S32 *p0_02;
    int *p0_03;
    int *piVar1;
    MS_S32 MVar2;
    int iVar4;
    int iVar5;
    int iVar6;
    int iVar9;
    int iVar10;
    MS_S16 *pMVar11;
    int iVar12;
    MS_S32 *pMVar13;
    s8 *psVar14;
    MS_U8 fc_x_node[32] = {[0 ... 31] = 11};

    psVar14 = (s8 *)fc_x_node;
    p0 = CamOsMemCalloc(0x20,4);
    p0_00 = CamOsMemCalloc(0x20,4);
    p0_01 = CamOsMemCalloc(0x20,4);
    p0_02 = CamOsMemCalloc(0x20,4);
    p0_03 = CamOsMemCalloc(0x20,4);
    *p0_00 = 0;
    piVar1 = p0_00;
    psVar14 = (s8 *)fc_x_node;
    do
    {
        iVar4 = *piVar1;
        piVar1 = piVar1 + 1;
        *piVar1 = (1 << *psVar14) + iVar4;
        psVar14 = psVar14 + 1;
    } while (piVar1 != p0_00 + 0x1f);
    psVar14 = (s8 *)(f_curve_node + -1);
    *p0_02 = 0;
    pMVar13 = p0_02;
    do
    {
        psVar14 = psVar14 + 1;
        iVar4 = *pMVar13;
        pMVar13 = pMVar13 + 1;
        *pMVar13 = (1 << *psVar14) + iVar4;
    } while ((s8 *)(f_curve_node + 0x1e) != psVar14);
    iVar4 = 0;
    psVar14 = (s8 *)fc_x_node;
    do
    {
        *(int *)((int)p0_01 + iVar4 * 4) = ((1 << (u32)(u8)(*psVar14 - 1)) + Input[iVar4]) >> *psVar14;
        iVar4 = iVar4 + 1;
        psVar14 = psVar14 + 1;
    } while (iVar4 != 0x20);
    iVar4 = 0;
    do
    {
        *(MS_S32 *)((int)p0 + iVar4 * 4) = Output[iVar4];
        iVar4 = iVar4 + 1;
    } while (iVar4 != 0x20);
    iVar4 = 1;
    iVar12 = 1;
    piVar1 = p0_03;
    do
    {
        piVar1 = piVar1 + 1;
        for (iVar10 = iVar4; iVar10 < 0x20; iVar10 = iVar10 + 1)
        {
            iVar9 = *(int *)((int)p0_01 + iVar10 * 4 + -4);
            if (((iVar9 <= iVar12) && (iVar5 = *(int *)((int)p0_01 + iVar10 * 4), iVar12 <= iVar5)) && (*piVar1 == 0))
            {
                iVar6 = *(int *)((int)p0 + iVar10 * 4 + -4);
                iVar5 = iVar5 - iVar9;
                iVar4 = iVar5 >> 1;
                if (iVar5 < 1)
                    iVar5 = 1;
                iVar4 = ((int)((iVar12 - iVar9) * (*(int *)((int)p0 + iVar10 * 4) - iVar6) + iVar4) / (int)(iVar5));
                *piVar1 = iVar4 + iVar6;
                iVar4 = iVar10;
                break;
            }
        }
        iVar12 = iVar12 + 1;
        if (iVar12 == 0x20)
        {
            pMVar11 = f_curve_y + -1;
            iVar4 = 1;
            pMVar13 = p0_02;
            do
            {
                MVar2 = *pMVar13;
                for (iVar12 = iVar4; (iVar10 = iVar4, iVar12 < 0x20 && (iVar10 = iVar12, p0_00[iVar12] < MVar2)); iVar12 = iVar12 + 1)
                    ;
                pMVar13 = pMVar13 + 1;
                MVar2 = MinMaxNormalizationS32(MVar2,p0_00[iVar10 + 0x3fffffff],p0_00[iVar10 + 0x40000000], p0_03[iVar10 + 0x3fffffff],p0_03[iVar10 + 0x40000000]);
                pMVar11 = pMVar11 + 1;
                *pMVar11 = (MS_S16)MVar2;
                iVar4 = iVar10;
            } while (p0_02 + 0x20 != pMVar13);
            CamOsMemRelease(p0);
            CamOsMemRelease(p0_00);
            CamOsMemRelease(p0_01);
            CamOsMemRelease(p0_02);
            CamOsMemRelease(p0_03);
            return;
        }
    } while ( 1 );
}
