#include "isp_macros.h"

MS_S32 IQ_UTILITY_Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX)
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

MS_U64 IQ_UTILITY_InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX)
{
    MS_U64 nBase = 10;
    MS_U64 u4Min = (X1 < X2) ? X1 : X2;
    MS_U64 u4Max = (X2 < X1) ? X1 : X2;
    MS_U64 u4MinY = (u4Min < X1) ? Y2 : Y1;
    MS_U64 u4MaxY = (X1 < u4Max) ? Y2 : Y1;
    MS_U64 nDiffY = (Y1 < Y2) ? Y2 - Y1 : Y1 - Y2;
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
            nDividend = ((XX - X1) * nDiffY) << nBase;
        else
            nDividend = ((X1 - XX) * nDiffY) << nBase;
        nDivisor = u4Max - u4Min;
        nRemainder = 0;
        first_out = CamOsMathDivU64(nDividend, nDivisor, &nRemainder);
        if (Y2 >= Y1)
            return Y1 + (first_out >> nBase);
        else
            return Y1 - (first_out >> nBase);
    }
}

MS_S32 IQ_UTILITY_InterpLut(INTP_LUT strLUT, MS_S32 XX)
{
    MS_S32 i;
    MS_U16 u2Max = IQ_CLIP(strLUT.u2NumOfPoints, 1, 16);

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
                    return IQ_UTILITY_Interp(strLUT.i4X[i - 1], strLUT.i4X[i], strLUT.i4Y[i - 1], strLUT.i4Y[i], XX);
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
                    return IQ_UTILITY_Interp(strLUT.i4X[i - 1], strLUT.i4X[i], strLUT.i4Y[i - 1], strLUT.i4Y[i], XX);
                }
            }
        }
    }

    return strLUT.i4Y[0];
}

MS_S32 IQ_UTILITY_InterpLutP(INTP_LUT_P strLUT, MS_S32 XX)
{
    MS_S32 i;
    MS_U16 u2Max = strLUT.u2NumOfPoints;

    if (strLUT.i4X[0] < strLUT.i4X[u2Max - 1])
    {
        if (XX <= strLUT.i4X[0])
        {
            return strLUT.i4Y[0];
        }
        if (XX >= strLUT.i4X[u2Max - 1])
        {
            return strLUT.i4Y[u2Max - 1];
        }
        for (i = 1; i < u2Max; i++)
        {
            if (XX >= strLUT.i4X[i - 1] && XX < strLUT.i4X[i])
            {
                return IQ_UTILITY_Interp(strLUT.i4X[i - 1], strLUT.i4X[i], strLUT.i4Y[i - 1], strLUT.i4Y[i], XX);
            }
        }
    }
    else
    {
        if (XX >= strLUT.i4X[0])
        {
            return strLUT.i4Y[0];
        }
        if (XX <= strLUT.i4X[u2Max - 1])
        {
            return strLUT.i4Y[u2Max - 1];
        }
        for (i = 1; i < u2Max; i++)
        {
            if (XX < strLUT.i4X[i - 1] && XX >= strLUT.i4X[i])
            {
                return IQ_UTILITY_Interp(strLUT.i4X[i - 1], strLUT.i4X[i], strLUT.i4Y[i - 1], strLUT.i4Y[i], XX);
            }
        }
    }
    return strLUT.i4Y[0];
}

int IQ_UTILITY_Compare(const void *a, const void *b)
{
    if (*(int *)a < *(int *)b)
    {
        return -1;
    }
    return (u32)(*(int *)a != *(int *)b);
}

MS_U8 IQ_UTILITY_SelectKSRangeIndex(MS_U32 iso, MS_S32 *KS_Curve_node)
{
    if (*KS_Curve_node < 0 || iso < (u32)*KS_Curve_node)
    {
        return 0;
    }
    if (KS_Curve_node[1] < 0 || (u32)KS_Curve_node[1] > iso)
    {
        return 1;
    }
    if (KS_Curve_node[2] < 0)
    {
        return 2;
    }
    if (iso < (u32)KS_Curve_node[2])
    {
        return 2;
    }
    return 3;
}

MS_U32 IQ_UTILITY_CalcStdevPower(MS_U16 *Ratio, MS_U8 size, MS_U16 average)
{
    MS_U32 power = 0;
    MS_U32 diff;
    MS_U8 counter = 0;
    int j;

    for (j = 0; j < size; j++)
    {
        if (Ratio[j] == 0)
        {
            counter++;
        }
        else
        {
            diff = IQ_ABS_DIFF(Ratio[j], average) * 4;
            power += diff * diff;
        }
    }
    return power / (size - counter);
}

MS_U16 IQ_UTILITY_GetColorRatio(MS_U16 *Ratio, MS_U8 size, MS_U8 UniformRow, char *ratioPrint, MS_U32 *Diff)
{
    int i;
    MS_S32 a;
    MS_S32 b;
    MS_S32 sumx = 0;
    MS_S32 sumy = 0;
    MS_S32 sumxy = 0;
    MS_S32 sumx2 = 0;
    MS_S32 count;
    MS_S32 det;
    MS_U8 zerocount = 0;
    MS_U16 base = 256;
    MS_U16 tRatio;

    for (i = 0; i < size; i++)
    {
        if (Ratio[i] == 0)
        {
            zerocount++;
        }
        else
        {
            sumx += i + 1;
            sumy += Ratio[i] * 32;
            sumxy += (i + 1) * Ratio[i] * 32;
            sumx2 += (i + 1) * (i + 1);
        }
    }
    count = size - zerocount;
    det = sumx2 * count - sumx * sumx;
    if (det == 0)
    {
        ratioPrint[0] = 0;
        return base;
    }
    a = (sumx2 * sumy - sumxy * sumx) / det;
    b = (sumxy * count - sumy * sumx) / det;
    for (i = 0; i < size; i++)
    {
        if (Ratio[i] != 0)
        {
            *Diff += abs(a + b * (i + 1) - Ratio[i] * 32);
        }
    }
    *Diff /= (MS_U32)count;
    if (UniformRow < 16)
    {
        tRatio = base - (b + 4) / 8;
    }
    else
    {
        tRatio = base + (b + 4) / 8;
    }
    CamOsSnprintf(ratioPrint, 160, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", Ratio[0], Ratio[1], Ratio[2], Ratio[3], Ratio[4], Ratio[5], Ratio[6], Ratio[7], Ratio[8], Ratio[9], Ratio[10], Ratio[11], Ratio[12], Ratio[13], Ratio[14], Ratio[15], a, b);
    return tRatio;
}

void IQ_UTILITY_CheckShadingInit(IQ_AUTOSHADING_CTRL *ALSC_adj, MS_BOOL reset)
{
    ALSC_adj->LastStableFcount = 30;
    ALSC_adj->StableCount = 0;
    ALSC_adj->ComplexCount = 0;
    if (reset == 0)
    {
        return;
    }
    ALSC_adj->InverseR = 0;
    ALSC_adj->InverseB = 0;
    ALSC_adj->LastRatioR = 0xffff;
    ALSC_adj->LastRatioB = 0xffff;
    ALSC_adj->NoImproveCount = 0;
}

MS_U16 IQ_UTILITY_GetUniformRowsAverage(IQ_AUTOSHADING *S_H, IQ_AUTOSHADING *S_V, MS_U8 *uniformlinecheck, MS_U8 num, MS_BOOL print, IQ_AUTOSHADING_FITTING *UlineRatio)
{
    char ratioPrint[160];
    IQ_AUTOSHADING_FITTING temp;
    MS_U32 sum = 0;
    MS_U16 weight = 0;
    MS_U8 UniformRow;
    int i;
    int j;
    int max;

    for (i = 0; i < num; i++)
    {
        UlineRatio[i].Diff = 0;
        if (uniformlinecheck[i] < 64)
        {
            UniformRow = uniformlinecheck[i];
            UlineRatio[i].Ratio = IQ_UTILITY_GetColorRatio(S_H[UniformRow].ratio, 16, UniformRow, ratioPrint, &UlineRatio[i].Diff);
        }
        else
        {
            UniformRow = uniformlinecheck[i] - 64;
            UlineRatio[i].Ratio = IQ_UTILITY_GetColorRatio(S_V[UniformRow].ratio, 16, UniformRow, ratioPrint, &UlineRatio[i].Diff);
        }
        if (print == 1)
        {
            CamOsPrintf("%d %d %s \n", uniformlinecheck[i], UlineRatio[i].Ratio, ratioPrint);
        }
    }
    for (i = 0; i < num - 1; i++)
    {
        max = i;
        for (j = i + 1; j < num; j++)
        {
            if (UlineRatio[max].Diff < UlineRatio[j].Diff)
            {
                max = j;
            }
        }
        temp = UlineRatio[i];
        UlineRatio[i] = UlineRatio[max];
        UlineRatio[max] = temp;
    }
    for (i = 0; i < num; i++)
    {
        sum += (i + 1) * UlineRatio[i].Ratio;
        weight += i + 1;
    }
    return (sum + (weight >> 1)) / weight;
}

MS_U8 IQ_UTILITY_ChkShadPerformance(ISPAESample1_t *tAvgs, IQ_AUTOSHADING *R_V, IQ_AUTOSHADING *B_V, IQ_AUTOSHADING *R_H, IQ_AUTOSHADING *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH, IQ_AUTOSHADING_FITTING *UlineRatio)
{
    int i;
    int j;
    int k;
    ISPAESample1_t *pAvgH;
    ISPAESample1_t *pAvgV;
    MS_U8 uniformlinecheck[128] = {255};
    MS_U8 uLineIdx = 0;
    MS_U16 averageRH;
    MS_U16 averageBH;
    MS_U16 averageRV;
    MS_U16 averageBV;
    MS_U16 averageY = 0;
    MS_U32 u32RHPower;
    MS_U32 u32RVPower;
    MS_U32 u32BHPower;
    MS_U32 u32BVPower;
    MS_U8 brightDarkCountH;
    MS_U8 brightDarkCountV;
    MS_BOOL printflag = framecount % 5 == 0;
    MS_U8 startLine = 16 - SearchRange;
    MS_U8 line;

    for (i = 0; i < 1024; i++)
    {
        averageY += tAvgs[i].y;
    }
    if (DebugLevel == 1 && printflag)
    {
        CamOsPrintf("#######Uniform line index:#######\n");
    }
    for (k = 0; k < 2; k++)
    {
        for (j = startLine; j < startLine + SearchRange * 2; j++)
        {
            line = k * 32 + j;
            brightDarkCountH = 0;
            brightDarkCountV = 0;
            averageRH = 0;
            averageBH = 0;
            averageRV = 0;
            averageBV = 0;
            for (i = 0; i < 16; i++)
            {
                pAvgH = &tAvgs[j * 32 + k * 16 + i];
                pAvgV = &tAvgs[(k * 16 + i) * 32 + j];
                if (pAvgH->g == 0)
                {
                    R_H[line].ratio[i] = pAvgH->r * 255;
                    B_H[line].ratio[i] = pAvgH->b * 255;
                }
                else
                {
                    R_H[line].ratio[i] = (pAvgH->r * 255 + (pAvgH->g >> 1)) / pAvgH->g;
                    B_H[line].ratio[i] = (pAvgH->b * 255 + (pAvgH->g >> 1)) / pAvgH->g;
                }
                if (pAvgV->g == 0)
                {
                    R_V[line].ratio[i] = pAvgV->r * 255;
                    B_V[line].ratio[i] = pAvgV->b * 255;
                }
                else
                {
                    R_V[line].ratio[i] = (pAvgV->r * 255 + (pAvgV->g >> 1)) / pAvgV->g;
                    B_V[line].ratio[i] = (pAvgV->b * 255 + (pAvgV->g >> 1)) / pAvgV->g;
                }
                if (pAvgH->y < 10 || pAvgH->y > 128)
                {
                    R_H[line].ratio[i] = 0;
                    B_H[line].ratio[i] = 0;
                    brightDarkCountH++;
                }
                if (pAvgV->y < 10 || pAvgV->y > 128)
                {
                    R_V[line].ratio[i] = 0;
                    B_V[line].ratio[i] = 0;
                    brightDarkCountV++;
                }
                averageRH += R_H[line].ratio[i];
                averageBH += B_H[line].ratio[i];
                averageRV += R_V[line].ratio[i];
                averageBV += B_V[line].ratio[i];
            }
            u32RHPower = 0;
            u32BHPower = 0;
            u32RVPower = 0;
            u32BVPower = 0;
            if (brightDarkCountH < 8)
            {
                u32RHPower = IQ_UTILITY_CalcStdevPower(R_H[line].ratio, 16, (averageRH + ((16 - brightDarkCountH) >> 1)) / (16 - brightDarkCountH));
                u32BHPower = IQ_UTILITY_CalcStdevPower(B_H[line].ratio, 16, (averageBH + ((16 - brightDarkCountH) >> 1)) / (16 - brightDarkCountH));
            }
            if (brightDarkCountV < 8)
            {
                u32RVPower = IQ_UTILITY_CalcStdevPower(R_V[line].ratio, 16, (averageRV + ((16 - brightDarkCountV) >> 1)) / (16 - brightDarkCountV));
                u32BVPower = IQ_UTILITY_CalcStdevPower(B_V[line].ratio, 16, (averageBV + ((16 - brightDarkCountV) >> 1)) / (16 - brightDarkCountV));
            }
            if (DebugLevel == 4)
            {
                CamOsPrintf("[%s]Num=%d, Complex R_H=%d, B_H=%d, BDCount_H= %d, R_V=%d, B_V=%d, BDCount_V= %d\n", __FUNCTION__, line, u32RHPower, u32BHPower, brightDarkCountH, u32RVPower, u32BVPower, brightDarkCountV);
            }
            if (u32RHPower < ComplexTH && u32BHPower < ComplexTH && brightDarkCountH < 8)
            {
                uniformlinecheck[uLineIdx] = line;
                if (DebugLevel == 1 && printflag)
                {
                    CamOsPrintf("Counter:%d, Lineindex:%d R_value:%d , B_value:%d\n", uLineIdx + 1, line, u32RHPower, u32BHPower);
                }
                uLineIdx++;
            }
            if (u32RVPower < ComplexTH && u32BVPower < ComplexTH && brightDarkCountV < 8)
            {
                uniformlinecheck[uLineIdx] = line + 64;
                if (DebugLevel == 1 && printflag)
                {
                    CamOsPrintf("Counter:%d, Lineindex:%d R_value:%d , B_value:%d\n", uLineIdx + 1, line + 64, u32RVPower, u32BVPower);
                }
                uLineIdx++;
            }
        }
    }
    if (uLineIdx <= UniformLineTH || averageY < 0x3c00)
    {
        return 0;
    }
    *RCurr = IQ_UTILITY_GetUniformRowsAverage(R_H, R_V, uniformlinecheck, uLineIdx, DebugLevel == 255, UlineRatio);
    *BCurr = IQ_UTILITY_GetUniformRowsAverage(B_H, B_V, uniformlinecheck, uLineIdx, DebugLevel == 255, UlineRatio);
    return 1;
}

MS_S32 IQ_UTILITY_InterpIq(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX)
{
    return IQ_UTILITY_Interp(X1, X2, Y1, Y2, XX);
}

MS_S32 IQ_UTILITY_InterpLutIq(INTP_LUT_IQ strLUT, MS_S32 XX)
{
    MS_S32 i;
    MS_U16 u2Max = IQ_CLIP(strLUT.u2NumOfPoints, 1, 16);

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
                    return IQ_UTILITY_Interp(strLUT.i4X[i - 1], strLUT.i4X[i], strLUT.i4Y[i - 1], strLUT.i4Y[i], XX);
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
                    return IQ_UTILITY_Interp(strLUT.i4X[i - 1], strLUT.i4X[i], strLUT.i4Y[i - 1], strLUT.i4Y[i], XX);
                }
            }
        }
    }

    return strLUT.i4Y[0];
}

MS_S32 IQ_UTILITY_InterpLutIqP(INTP_LUT_IQ_P strLUT, MS_S32 XX)
{
    MS_S32 i;
    MS_U16 u2Max = strLUT.u2NumOfPoints;

    if (strLUT.u16X[0] < strLUT.u16X[u2Max - 1])
    {
        if (XX <= strLUT.u16X[0])
        {
            return strLUT.u16Y[0];
        }
        if (XX >= strLUT.u16X[u2Max - 1])
        {
            return strLUT.u16Y[u2Max - 1];
        }
        for (i = 1; i < u2Max; i++)
        {
            if (XX >= strLUT.u16X[i - 1] && XX < strLUT.u16X[i])
            {
                return IQ_UTILITY_Interp(strLUT.u16X[i - 1], strLUT.u16X[i], strLUT.u16Y[i - 1], strLUT.u16Y[i], XX);
            }
        }
    }
    else
    {
        if (XX >= strLUT.u16X[0])
        {
            return strLUT.u16Y[0];
        }
        if (XX <= strLUT.u16X[u2Max - 1])
        {
            return strLUT.u16Y[u2Max - 1];
        }
        for (i = 1; i < u2Max; i++)
        {
            if (XX < strLUT.u16X[i - 1] && XX >= strLUT.u16X[i])
            {
                return IQ_UTILITY_Interp(strLUT.u16X[i - 1], strLUT.u16X[i], strLUT.u16Y[i - 1], strLUT.u16Y[i], XX);
            }
        }
    }
    return strLUT.u16Y[0];
}

MS_S32 IQ_UTILITY_Exp(MS_S32 a, MS_S32 b)
{
    MS_S32 result = a;

    if (b == 0)
    {
        return 1;
    }
    for (; b != 1; b--)
    {
        result *= a;
    }
    return result;
}

MS_S32 IQ_UTILITY_Int2TwoComp(MS_S32 in, MS_S32 range)
{
    if (range < 512)
    {
        if (in < 0)
        {
            return (in & 0x1ffU) + 768;
        }
        return 0;
    }
    if (range > 1023)
    {
        return in;
    }
    if (in < 0)
    {
        return (in & 0x3ffU) + 0x400;
    }
    return 0;
}

MS_S32 IQ_UTILITY_TwoComp2Int(MS_S32 in, MS_S32 range)
{
    if (range < 64)
    {
        if ((in << 25) < 0)
        {
            return in | 0xffffffc0;
        }
        return in;
    }
    if (range < 128)
    {
        if ((in << 24) < 0)
        {
            return in | 0xffffff80;
        }
        return in;
    }
    if (range < 256)
    {
        if ((in << 23) < 0)
        {
            return in | 0xffffff00;
        }
        return in;
    }
    if (range - 256 < 256)
    {
        if ((in << 22) < 0)
        {
            return ~((u32)~(in << 23) >> 23);
        }
        return in;
    }
    if ((u32)range - 512 >= 512)
    {
        return 0;
    }
    if ((in << 21) < 0)
    {
        return ~((u32)~(in << 22) >> 22);
    }
    return in;
}

MS_S64 IQ_UTILITY_RoundRSl(MS_S64 indata, MS_U32 n)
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

MS_S32 IQ_UTILITY_TwosComplementToInter(MS_S32 in)
{
    if ((in << 19) < 0)
    {
        in = ~((u32)~(in << 20) >> 20);
    }
    return in;
}

MS_S32 IQ_UTILITY_IntertoTwosComplement(MS_S32 in)
{
    if (in < 0)
    {
        in = (in & 0xfffU) + 0x1000;
    }
    return in;
}

MS_U32 IQ_UTILITY_IqParaInter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    MS_U32 out2 = 0;
    MS_U32 scale;
    MS_U32 result;
    MS_S32 rangeY;
    MS_S32 shift;
    MS_U8 pos;
    MS_U8 interid;

    if (doInter != 1 || yinR == yinL || xin > xinR)
    {
        return yinR;
    }
    if (xin < xinL)
    {
        return yinL;
    }
    scale = (xinR - xinL) >> 4;
    result = xin - xinL;
    rangeY = yinR - yinL;
    for (pos = 0; pos <= 16 && result >= scale; pos++)
    {
        result -= scale;
    }
    if (pos > 16)
    {
        return 0;
    }
    if (pos == 0)
    {
        return yinL;
    }
    if (pos == 16)
    {
        return yinR;
    }
    if (pos == 8)
    {
        return yinL + ((rangeY + 1) >> 1);
    }
    interid = pos > 8 ? 16 - pos : pos;
    if (interid > 4)
    {
        out2 = (rangeY + 2) >> 2;
        interid -= 4;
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
        default:
            shift = (rangeY + 2) >> 2;
            break;
    }
    return pos > 8 ? yinR - out2 - shift : yinL + out2 + shift;
}

MS_U32 IQ_UTILITY_IqParaInterS(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_S32 yinL, MS_S32 yinR)
{
    MS_U32 out2 = 0;
    MS_U32 scale;
    MS_U32 result;
    MS_S32 rangeY;
    MS_S32 shift;
    MS_U8 pos;
    MS_U8 interid;

    if (doInter != 1 || yinR == yinL || xin > xinR)
    {
        return yinR;
    }
    if (xin < xinL)
    {
        return yinL;
    }
    scale = (xinR - xinL) >> 4;
    result = xin - xinL;
    rangeY = yinR - yinL;
    for (pos = 0; pos <= 16 && result >= scale; pos++)
    {
        result -= scale;
    }
    if (pos > 16)
    {
        return 0;
    }
    if (pos == 0)
    {
        return yinL;
    }
    if (pos == 16)
    {
        return yinR;
    }
    if (pos == 8)
    {
        return yinL + ((rangeY + 1) >> 1);
    }
    interid = pos > 8 ? 16 - pos : pos;
    if (interid > 4)
    {
        out2 = (rangeY + 2) >> 2;
        interid -= 4;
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
        default:
            shift = (rangeY + 2) >> 2;
            break;
    }
    return pos > 8 ? yinR - out2 - shift : yinL + out2 + shift;
}

void **IQ_UTILITY_Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size)
{
    MS_U32 i;
    void **p;
    MS_U8 *pData;

    p = CamOsMemCalloc(h * sizeof(void *) + h * w * size, 1);
    if (p == NULL)
    {
        return NULL;
    }
    pData = (MS_U8 *)&p[h];
    for (i = 0; i < h; i++)
    {
        p[i] = &pData[i * w * size];
    }
    return p;
}

void IQ_UTILITY_Decallocate2dArray(void **ptr)
{
    if (ptr != NULL)
    {
        CamOsMemRelease(ptr);
    }
}

MS_S32 IQ_UTILITY_MinMaxNormalizationS32(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax)
{
    MS_S32 nDividend = (outYMax - outYMin) * (inValue - inXMin);
    MS_S32 nDivisor = inXMax == inXMin ? 1 : inXMax - inXMin;

    return nDividend / nDivisor + outYMin;
}

MS_U64 IQ_UTILITY_MinMaxNormalizationU64(MS_U64 inValue, MS_U64 inXMin, MS_U64 inXMax, MS_U64 outYMin, MS_U64 outYMax)
{
    MS_U64 nRemainder = 0;
    MS_U64 nDivisor = inXMax - inXMin;
    MS_U64 nDividend = (inValue - inXMin) * (outYMax - outYMin);

    if (nDivisor == 0)
    {
        nDivisor = 1;
    }
    return CamOsMathDivU64(nDividend, nDivisor, &nRemainder) + outYMin;
}

MS_S64 IQ_UTILITY_BezierCurve(MS_S64 p0, MS_S64 p1, MS_S64 p2, MS_S64 t, MS_S64 l, MS_U32 minVal, MS_U32 maxVal)
{
    MS_S64 nRemainder = 0;
    MS_S64 nDivisor = l * l;
    MS_S64 nDividend;
    MS_S64 outValue;

    if (nDivisor == 0)
    {
        nDivisor = 1;
    }
    nDividend = (l - t) * ((l - t) * p0 + 2 * t * p1) + t * t * p2;
    outValue = CamOsMathDivS64(nDividend + nDivisor / 2, nDivisor, &nRemainder);
    outValue = IQ_CLIP(outValue, minVal, maxVal);
    return outValue;
}

MS_U32 IQ_UTILITY_LeadingDetect(MS_U32 input, MS_U8 mbit)
{
    MS_U32 indexMask = 1 << mbit;
    MS_U32 index = mbit;

    if (input == 0)
    {
        return 0;
    }
    while ((input & indexMask) == 0)
    {
        input <<= 1;
        index--;
    }
    return index;
}

int IQ_UTILITY_CeilLog2(int val)
{
    int ret;

    ret = 0;
    for (; val != 0; val >>= 1)
    {
        ret++;
    }
    return ret;
}

void IQ_UTILITY_FindCurveMinMax(MS_S32 *Input, MS_S16 *IndexMin, MS_S16 *IndexMax)
{
    MS_S32 i;
    MS_S32 slope[64];
    MS_S32 slopeDiff;
    MS_S32 slopeSum = 0;
    MS_S32 slopeAvg;

    CamOsMemset(slope, 0, sizeof(slope));
    for (i = 1; i < 64; i++)
    {
        slope[i] = Input[i] - Input[i - 1];
        slopeSum += slope[i];
    }
    slopeAvg = (slopeSum + 31) / 63;
    for (i = 63; i > 1; i--)
    {
        slopeDiff = IQ_ABS_DIFF(slope[i], slope[i - 1]);
        if (slope[i] > slopeAvg && slopeDiff > 3)
        {
            *IndexMin = i + 1;
            *IndexMax = 63;
            break;
        }
    }
    if (*IndexMin == -1)
    {
        *IndexMin = 0;
    }
    if (*IndexMax == -1)
    {
        *IndexMax = 63;
    }
}

MS_S32 IQ_UTILITY_WdrCurve20To16(MS_S32 *Input, MS_S32 *f_curve_y, MS_U8 *f_curve_x_node)
{
    MS_S32 i;
    MS_S32 j;
    MS_S32 ret = -1;
    MS_S32 idx;
    MS_S32 index;
    MS_S32 slope;
    MS_U8 fcInXNode[64] = {
        14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
        14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
        14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
        14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
    };
    MS_S32 *fcInX;
    MS_S32 *fCurveX;
    MS_S32 *fcEqualY;

    fcInX = CamOsMemCalloc(65, sizeof(MS_S32));
    fCurveX = CamOsMemCalloc(64, sizeof(MS_S32));
    fcEqualY = CamOsMemCalloc(64, sizeof(MS_S32));
    if (fcInX != NULL && Input != NULL && fCurveX != NULL && fcEqualY != NULL)
    {
        ret = 0;
        fcInX[0] = 0;
        for (i = 1; i < 65; i++)
        {
            fcInX[i] = fcInX[i - 1] + (1 << fcInXNode[i - 1]);
        }
        fCurveX[0] = 0;
        for (i = 1; i < 64; i++)
        {
            fCurveX[i] = fCurveX[i - 1] + (1 << f_curve_x_node[i - 1]);
        }
        idx = 1;
        for (i = 0; i < 64; i++)
        {
            for (j = idx; j < 64; j++)
            {
                if (fCurveX[j] >= fcInX[i] || fCurveX[j] >= 0x100000)
                {
                    idx = j;
                    break;
                }
            }
            fcEqualY[i] = IQ_UTILITY_MinMaxNormalizationU64(fcInX[i], fCurveX[idx - 1], fCurveX[idx], f_curve_y[idx - 1], f_curve_y[idx]);
        }
        for (i = 0; i < 65; i++)
        {
            index = i == 0 ? Input[i] : Input[i] >> fcInXNode[i - 1];
            index = index < 0 ? 0 : index > 63 ? 64 : index;
            if (index == 64 || index == 63)
            {
                slope = fcEqualY[63] - fcEqualY[62];
            }
            else
            {
                slope = fcEqualY[index + 1] - fcEqualY[index];
            }
            if (i == 0)
            {
                Input[i] = slope * (Input[i] - fcInX[i]) + fcEqualY[index];
            }
            else if (index == 64)
            {
                Input[i] = ((slope * (Input[i] - fcInX[i]) + (1 << (fcInXNode[i - 1] - 1))) >> fcInXNode[i - 1]) + fcEqualY[63];
            }
            else
            {
                Input[i] = ((slope * (Input[i] - fcInX[i]) + (1 << (fcInXNode[i - 1] - 1))) >> fcInXNode[i - 1]) + fcEqualY[index];
            }
        }
    }
    CamOsMemRelease(fcInX);
    CamOsMemRelease(fCurveX);
    CamOsMemRelease(fcEqualY);
    return ret;
}

void IQ_UTILITY_WdrInverseDeGammaTo16(MS_S32 *Input, MS_U32 *LinearCurve)
{
    MS_S32 i;
    MS_S32 j;
    MS_S32 idx = 1;
    MS_U32 range;

    for (i = 0; i < 65; i++)
    {
        for (j = idx; j < 33; j++)
        {
            if (LinearCurve[j] >= Input[i])
            {
                idx = j;
                break;
            }
        }
        range = LinearCurve[idx] - LinearCurve[idx - 1];
        if (i == 0)
        {
            Input[i] = (Input[i] - LinearCurve[idx - 1] + (range >> 1)) / IQ_MAX(range, 1) + (idx - 1);
        }
        else
        {
            Input[i] = ((Input[i] - LinearCurve[idx - 1]) * 2048 + (range >> 1)) / IQ_MAX(range, 1) + (idx - 1) * 2048;
        }
    }
}

MS_S32 IQ_UTILITY_GenerateWdrCurve(MS_S32 *Input, MS_S32 *Output, MS_S32 *f_curve_y, MS_U8 *f_curve_node)
{
    MS_S32 i;
    MS_S32 j;
    MS_S32 ret = -1;
    MS_S32 idx;
    MS_S32 rangeX;
    MS_U8 fcXNode[64] = {
        14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
        14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
    };
    MS_S32 *fcY = CamOsMemCalloc(64, sizeof(MS_S32));
    MS_S32 *fcX = CamOsMemCalloc(64, sizeof(MS_S32));
    MS_S32 *fcXIn = CamOsMemCalloc(64, sizeof(MS_S32));
    MS_S32 *fCurveX = CamOsMemCalloc(64, sizeof(MS_S32));
    MS_S32 *fCurveYEqual = CamOsMemCalloc(64, sizeof(MS_S32));

    if (fcY != NULL && fcX != NULL && fcXIn != NULL && fCurveX != NULL && fCurveYEqual != NULL)
    {
        ret = 0;
        fcX[0] = 0;
        for (i = 0; i < 63; i++)
        {
            fcX[i + 1] = fcX[i] + (1 << fcXNode[i]);
        }
        fCurveX[0] = 0;
        for (i = 0; i < 63; i++)
        {
            fCurveX[i + 1] = fCurveX[i] + (1 << f_curve_node[i]);
        }
        for (i = 0; i < 64; i++)
        {
            fcXIn[i] = (Input[i] + (1 << (fcXNode[i] - 1))) >> fcXNode[i];
        }
        for (i = 0; i < 64; i++)
        {
            fcY[i] = Output[i];
        }
        CamOsMemset(fCurveYEqual, 0, 64 * sizeof(MS_S32));
        idx = 1;
        for (i = 1; i < 64; i++)
        {
            for (j = idx; j < 64; j++)
            {
                if (i >= fcXIn[j - 1] && i <= fcXIn[j] && fCurveYEqual[i] == 0)
                {
                    rangeX = fcXIn[j] - fcXIn[j - 1];
                    fCurveYEqual[i] = ((i - fcXIn[j - 1]) * (fcY[j] - fcY[j - 1]) + (rangeX >> 1)) / IQ_MAX(rangeX, 1) + fcY[j - 1];
                    idx = j;
                    break;
                }
            }
        }
        idx = 1;
        for (i = 0; i < 64; i++)
        {
            for (j = idx; j < 64; j++)
            {
                if (fcX[j] >= fCurveX[i])
                {
                    idx = j;
                    break;
                }
            }
            f_curve_y[i] = IQ_UTILITY_MinMaxNormalizationU64(fCurveX[i], fcX[idx - 1], fcX[idx], fCurveYEqual[idx - 1], fCurveYEqual[idx]);
        }
    }
    CamOsMemRelease(fcY);
    CamOsMemRelease(fcX);
    CamOsMemRelease(fcXIn);
    CamOsMemRelease(fCurveX);
    CamOsMemRelease(fCurveYEqual);
    return ret;
}
