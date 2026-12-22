#include "cam_os_wrapper.h"
#include "../../common/ispalgo_types.h"
#include "../../inc/camalgo/iq_utility.h"

MS_S32 Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);
MS_U64 InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX);
MS_S32 Interp_LUT(INTP_LUT strLUT, MS_S32 XX);
int compare(const void *a, const void *b);
MS_S32 Interp_IQ(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);
MS_S32 Interp_LUT_IQ(INTP_LUT_IQ strLUT, MS_S32 XX);
MS_S32 Interp_LUT_IQ_P(INTP_LUT_IQ_P strLUT, MS_S32 XX);
MS_S32 _exp(MS_S32 a, MS_S32 b);
MS_S32 Int2TwoComp(MS_S32 in, MS_S32 range);
MS_S32 TwoComp2Int(MS_S32 in, MS_S32 range);
MS_S64 roundRSl(MS_S64 indata, MS_U32 n);
MS_S32 twos_complement_to_inter(MS_S32 in);
MS_S32 interto_twos_complement(MS_S32 in);
MS_U32 IQ_InterpXBase(MS_U32 Xin, MS_U32 XinL, MS_U32 XinR, MS_U32 YinL, MS_U32 YinR, MS_U32 Base, MS_S32 BaseHalf);
MS_U32 IQ_para_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
void **Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size);
void Decallocate2dArray(void **ptr);
MS_S32 MinMaxNormalization(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax);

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
            nDividend = ((XX - X1) * ((Y2 >= Y1) ? (Y2 - Y1) : (Y1 - Y2))) << nBase;
        else
            nDividend = ((X1 - XX) * ((Y2 >= Y1) ? (Y2 - Y1) : (Y1 - Y2))) << nBase;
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

MS_U32 Calc_STDEV_Power(MS_U16 *Ratio, MS_U8 size, MS_U16 average)
{
    int i;
    MS_U32 diff;
    MS_U32 sum = 0;
    MS_U8 zerocount = 0;

    for (i = 0; i < size; i++)
    {
        if (Ratio[i] != 0)
        {
            diff = ((Ratio[i] >= average) ? (Ratio[i] - average) : (average - Ratio[i])) * 4;
            sum += diff * diff;
        }
        else
        {
            zerocount++;
        }
    }

    return sum / (size - zerocount);
}

MS_U16 Get_Color_Ratio(MS_U16 *Ratio, MS_U8 size, MS_U8 UniformRow, char *ratioPrint, MS_U32 *Diff)
{
    int i;
    int xsum = 0;
    int ysum = 0;
    int xysum = 0;
    int xxsum = 0;
    int num;
    int a;
    int b;
    int diff;
    MS_U16 out;
    MS_U8 zerocount = 0;

    for (i = 0; i < size; i++)
    {
        if (Ratio[i] != 0)
        {
            xsum += i + 1;
            ysum += Ratio[i] * 32;
            xysum += Ratio[i] * 32 * (i + 1);
            xxsum += (i + 1) * (i + 1);
        }
        else
        {
            zerocount++;
        }
    }

    num = size - zerocount;
    a = (xxsum * ysum - xysum * xsum) / (xxsum * num - xsum * xsum);
    b = (xysum * num - ysum * xsum) / (xxsum * num - xsum * xsum);

    for (i = 0; i < size; i++)
    {
        if (Ratio[i] != 0)
        {
            diff = a + b * (i + 1) - Ratio[i] * 32;
            *Diff += (diff < 0) ? -diff : diff;
        }
    }

    *Diff = *Diff / num;

    if (UniformRow < 16)
    {
        out = 256 - (b + 4) / 8;
    }
    else
    {
        out = 256 + (b + 4) / 8;
    }

    sprintf(ratioPrint, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", Ratio[0], Ratio[1], Ratio[2], Ratio[3], Ratio[4], Ratio[5], Ratio[6], Ratio[7], Ratio[8], Ratio[9], Ratio[10], Ratio[11], Ratio[12], Ratio[13], Ratio[14], Ratio[15], a, b);

    return out;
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

MS_U16 Get_Uniform_Rows_average(IQ_autoshading *S_H, IQ_autoshading *S_V, MS_U8 *Uniformlinecheck, MS_U8 num, MS_BOOL print)
{
    int i;
    int j;
    int max;
    MS_U32 sum = 0;
    MS_U16 weight = 0;
    IQ_autoshading_fitting tmp;
    IQ_autoshading_fitting UlineRatio[128];
    char ratioPrint[160];

    for (i = 0; i < num; i++)
    {
        UlineRatio[i].Diff = 0;
        if (Uniformlinecheck[i] < 64)
        {
            UlineRatio[i].Ratio = Get_Color_Ratio(S_H[Uniformlinecheck[i]].ratio, 16, Uniformlinecheck[i], ratioPrint, &UlineRatio[i].Diff);
        }
        else
        {
            UlineRatio[i].Ratio = Get_Color_Ratio(S_V[Uniformlinecheck[i] - 64].ratio, 16, Uniformlinecheck[i] - 64, ratioPrint, &UlineRatio[i].Diff);
        }

        if (print == 1)
        {
            CamOsPrintf("%d %d %s \n", Uniformlinecheck[i], UlineRatio[i].Ratio, ratioPrint);
        }
    }

    for (i = 0; i < num - 1; i++)
    {
        max = i;
        for (j = i + 1; j < num; j++)
        {
            if (UlineRatio[j].Diff > UlineRatio[max].Diff)
            {
                max = j;
            }
        }
        tmp = UlineRatio[i];
        UlineRatio[i] = UlineRatio[max];
        UlineRatio[max] = tmp;
    }

    for (i = 0; i < num; i++)
    {
        weight += i + 1;
        sum += UlineRatio[i].Ratio * (i + 1);
    }

    return (sum + (weight >> 1)) / weight;
}

MS_U8 Check_Shading_Performance(ISPAESample1_t *tAvgs, IQ_autoshading *R_V, IQ_autoshading *B_V, IQ_autoshading *R_H, IQ_autoshading *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH)
{
    int i;
    int j;
    int k;
    MS_U8 ULineIdx;
    MS_U16 Y_H;
    MS_U16 Y_V;
    MS_U16 AverageR_H;
    MS_U16 AverageB_H;
    MS_U16 AverageR_V;
    MS_U16 AverageB_V;
    MS_U32 ComplexR_H;
    MS_U32 ComplexB_H;
    MS_U32 ComplexR_V;
    MS_U32 ComplexB_V;
    MS_U8 BDCount_H;
    MS_U8 BDCount_V;
    MS_U8 ULineNum = 0;
    MS_U8 Start = 16 - SearchRange;
    MS_U32 YSum = 0;
    ISPAESample1_t *pH;
    ISPAESample1_t *pV;
    MS_U32 LineComplexR[128] = {65536};
    MS_U32 LineComplexB[128] = {65536};
    MS_U8 Uniformlinecheck[128] = {255};

    for (i = 0; i < 1024; i++)
    {
        YSum += tAvgs[i].y;
    }

    for (k = 0; k < 2; k++)
    {
        for (i = Start; i < Start + SearchRange * 2; i++)
        {
            ULineIdx = k * 32 + i;
            AverageR_H = 0;
            AverageB_H = 0;
            AverageR_V = 0;
            AverageB_V = 0;
            BDCount_H = 0;
            BDCount_V = 0;

            for (j = 0; j < 16; j++)
            {
                pH = &tAvgs[i * 32 + k * 16 + j];
                pV = &tAvgs[(k * 16 + j) * 32 + i];

                if (pH->g != 0)
                {
                    R_H[ULineIdx].ratio[j] = (pH->r * 255 + (pH->g >> 1)) / pH->g;
                    B_H[ULineIdx].ratio[j] = (pH->b * 255 + (pH->g >> 1)) / pH->g;
                }
                else
                {
                    R_H[ULineIdx].ratio[j] = pH->r * 255;
                    B_H[ULineIdx].ratio[j] = pH->b * 255;
                }
                if (pV->g != 0)
                {
                    R_V[ULineIdx].ratio[j] = (pV->r * 255 + (pV->g >> 1)) / pV->g;
                    B_V[ULineIdx].ratio[j] = (pV->b * 255 + (pV->g >> 1)) / pV->g;
                }
                else
                {
                    R_V[ULineIdx].ratio[j] = pV->r * 255;
                    B_V[ULineIdx].ratio[j] = pV->b * 255;
                }

                Y_H = pH->y;
                Y_V = pV->y;
                if (Y_H < 10 || Y_H > 128)
                {
                    BDCount_H++;
                    R_H[ULineIdx].ratio[j] = 0;
                    B_H[ULineIdx].ratio[j] = 0;
                }
                if (Y_V < 10 || Y_V > 128)
                {
                    BDCount_V++;
                    R_V[ULineIdx].ratio[j] = 0;
                    B_V[ULineIdx].ratio[j] = 0;
                }

                AverageR_H += R_H[ULineIdx].ratio[j];
                AverageB_H += B_H[ULineIdx].ratio[j];
                AverageR_V += R_V[ULineIdx].ratio[j];
                AverageB_V += B_V[ULineIdx].ratio[j];
            }

            if (BDCount_H < 8)
            {
                AverageR_H = (AverageR_H + ((16 - BDCount_H) >> 1)) / (16 - BDCount_H);
                ComplexR_H = Calc_STDEV_Power(R_H[ULineIdx].ratio, 16, AverageR_H);
                AverageB_H = (AverageB_H + ((16 - BDCount_H) >> 1)) / (16 - BDCount_H);
                ComplexB_H = Calc_STDEV_Power(B_H[ULineIdx].ratio, 16, AverageB_H);
            }
            else
            {
                ComplexR_H = 0;
                ComplexB_H = 0;
            }

            if (BDCount_V < 8)
            {
                AverageR_V = (AverageR_V + ((16 - BDCount_V) >> 1)) / (16 - BDCount_V);
                ComplexR_V = Calc_STDEV_Power(R_V[ULineIdx].ratio, 16, AverageR_V);
                AverageB_V = (AverageB_V + ((16 - BDCount_V) >> 1)) / (16 - BDCount_V);
                ComplexB_V = Calc_STDEV_Power(B_V[ULineIdx].ratio, 16, AverageB_V);
            }
            else
            {
                ComplexR_V = 0;
                ComplexB_V = 0;
            }

            if (DebugLevel == 4)
            {
                CamOsPrintf("[%s]Num=%d, Complex R_H=%d, B_H=%d, BDCount_H= %d, R_V=%d, B_V=%d, BDCount_V= %d\n", __FUNCTION__, k * 32 + i, ComplexR_H, ComplexB_H, BDCount_H, ComplexR_V, ComplexB_V, BDCount_V);
            }

            if (ComplexR_H < ComplexTH && ComplexB_H < ComplexTH && BDCount_H < 8)
            {
                Uniformlinecheck[ULineNum] = ULineIdx;
                LineComplexR[ULineNum] = ComplexR_H;
                LineComplexB[ULineNum] = ComplexB_H;
                ULineNum++;
            }
            if (ComplexR_V < ComplexTH && ComplexB_V < ComplexTH && BDCount_V < 8)
            {
                Uniformlinecheck[ULineNum] = ULineIdx + 64;
                LineComplexR[ULineNum] = ComplexR_V;
                LineComplexB[ULineNum] = ComplexB_V;
                ULineNum++;
            }
        }
    }

    if (DebugLevel == 1 && framecount % 5 == 0)
    {
        CamOsPrintf("#######Uniform line index:#######\n");
        for (i = 0; i < ULineNum; i++)
        {
            CamOsPrintf("Counter:%d, Lineindex:%d R_value:%d , B_value:%d  \n", i + 1, Uniformlinecheck[i], LineComplexR[i], LineComplexB[i]);
        }
    }

    if (ULineNum > UniformLineTH && YSum >= 15 * 1024)
    {
        *RCurr = Get_Uniform_Rows_average(R_H, R_V, Uniformlinecheck, ULineNum, DebugLevel == 255);
        *BCurr = Get_Uniform_Rows_average(B_H, B_V, Uniformlinecheck, ULineNum, DebugLevel == 255);

        return 1;
    }

    return 0;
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

MS_S32 Interp_LUT_IQ_P(INTP_LUT_IQ_P strLUT, MS_S32 XX)
{
    MS_S32 i;
    MS_U16 u2Max = strLUT.u2NumOfPoints;

    if (strLUT.u16X[0] < strLUT.u16X[u2Max - 1])
    {
        if (XX <= strLUT.u16X[0])
        {
            return strLUT.u16Y[0];
        }
        else if (XX >= strLUT.u16X[u2Max - 1])
        {
            return strLUT.u16Y[u2Max - 1];
        }
        else
        {
            for (i = 1; i < u2Max; i++)
            {
                MS_BOOL b1 = (XX - strLUT.u16X[i - 1]) >= 0;
                MS_BOOL b2 = (XX - strLUT.u16X[i]) < 0;

                if (b1 && b2)
                {
                    return Interp(strLUT.u16X[i - 1], strLUT.u16X[i], strLUT.u16Y[i - 1], strLUT.u16Y[i], XX);
                }
            }
        }
    }
    else
    {
        if (XX >= strLUT.u16X[0])
        {
            return strLUT.u16Y[0];
        }
        else if (XX <= strLUT.u16X[u2Max - 1])
        {
            return strLUT.u16Y[u2Max - 1];
        }
        else
        {
            for (i = 1; i < u2Max; i++)
            {
                MS_BOOL b1 = (XX - strLUT.u16X[i - 1]) < 0;
                MS_BOOL b2 = (XX - strLUT.u16X[i]) >= 0;

                if (b1 && b2)
                {
                    return Interp(strLUT.u16X[i - 1], strLUT.u16X[i], strLUT.u16Y[i - 1], strLUT.u16Y[i], XX);
                }
            }
        }
    }

    return strLUT.u16Y[0];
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

MS_S32 Int2TwoComp(MS_S32 in, MS_S32 range)
{
    MS_S32 out = 0;

    if (range < 512)
    {
        if (in < 0)
        {
            out = in & 0x1FF;
            out = out + 0x300;
        }
    }
    else if (range < 1024)
    {
        if (in < 0)
        {
            out = in & 0x3FF;
            out = out + 0x400;
        }
    }
    else
    {
        out = in;
    }

    return out;
}

MS_S32 TwoComp2Int(MS_S32 in, MS_S32 range)
{
    MS_S32 out = 0;

    if (range < 512)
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

MS_S32 twos_complement_to_inter(MS_S32 in)
{
    MS_S32 out = in;

    if (in & 0x1000)
    {
        out = in | 0xFFFFF000;
    }

    return out;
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

                    if (showMSG == 1)
                        CamOsPrintf("//** pos(%d)\n", pos);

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

    if (showMSG == 1)
    {
        CamOsPrintf("\n//******[%s do: %u](S)******//\n", __FUNCTION__, doInter);
        CamOsPrintf("//** x = %u->%u->%u\n", xinL, xin, xinR);
        CamOsPrintf("//** y = %u->%u->%u\n", yinL, out2, yinR);
        CamOsPrintf("//******[%s](E)******//\n\n", __FUNCTION__);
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

MS_S32 MinMaxNormalization(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax)
{
    MS_S32 outValue = (outYMax - outYMin) * (inValue - inXMin) / (inXMax - inXMin) + outYMin;

    return outValue;
}
