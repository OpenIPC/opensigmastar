#include "alg_cv.h"

int ALG_MAP_Prepare(MI_CV_Map_Gen_Conf *pstConf, ALG_MapGenPara_t *pstPara)
{
    MI_CV_Intr *pstIntr = &pstConf->arrIntr[0];
    MI_CV_Extr *pstExtr = &pstConf->arrExtr[0];
    int         i, j;

    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            pstPara->stIntr.K[i][j] = FloatoQ15(pstIntr->K[i][j]);
        }
    }
    for (i = 0; i < 14; i++)
    {
        pstPara->stIntr.D[i] = FloatoQ15(pstIntr->D[i]);
    }
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            pstPara->stIntr.P[i][j] = FloatoQ15(pstIntr->P[i][j]);
        }
    }
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            pstPara->stExtr.R[i][j] = FloatoQ15(pstExtr->R[i][j]);
        }
    }
    for (i = 0; i < 3; i++)
    {
        pstPara->stExtr.T[i] = FloatoQ15(pstExtr->T[i]);
    }
    return 1;
}

void ALG_MapX_Correction(int s32Rows, int s32Cols, int *ps32Map, float *pfTmp, int s32Cx, int s32Cy, int s32Grid, int s32InW, int s32InH, int s32OffX, int s32OffY, int s32OutW, int s32OutH, int s32Alpha, int s32Beta, int bCropEn)
{
    float fCy    = Q15toFloat(s32Cy);
    float fCx    = Q15toFloat(s32Cx);
    float fAlpha = s32Alpha / 100.0;
    float fBeta  = s32Beta / 100.0;
    int   i, j;

    for (i = 0; i < s32Rows; i++)
    {
        float fDy = (float)(s32OffY + i * s32Grid) - fCy;

        for (j = 0; j < s32Cols; j++)
        {
            float fX    = (float)(s32OffX + j * s32Grid);
            float fDist = fX - fCx;
            float fCoef;

            if (fDist < 0)
            {
                fDist = -fDist;
            }
            fCoef = (fAlpha - fBeta * fDist / (float)s32InW) * (fCx - fX) / (float)(s32InW * 1000);

            pfTmp[i * s32Cols + j] = fX + fCoef * fDy * fDy - (float)s32OffX;
        }
    }

    for (i = 0; i < s32Rows; i++)
    {
        for (j = 0; j < s32Cols; j++)
        {
            ps32Map[i * s32Cols + j] = FloatoQ15(pfTmp[i * s32Cols + j]);
        }
    }

    if (bCropEn && s32Rows > 0)
    {
        int   s32Left  = 0;
        int   s32Right = s32Cols;
        int   s32Start, s32End;
        float fStart, fScale;

        for (i = 0; i < s32Rows; i++)
        {
            for (j = 0; j < s32Cols; j++)
            {
                float fVal = pfTmp[i * s32Cols + j];

                if (fVal < 0 && j > s32Left)
                {
                    s32Left = j;
                }
                if (fVal > (float)s32OutW && j < s32Right)
                {
                    s32Right = j;
                }
            }
        }

        s32Start = ALG_ALIGN_UP(s32Left * s32Grid + 1, s32Grid);
        s32Start = s32Start < s32OutW ? s32Start : s32OutW;
        s32End   = ALG_ALIGN_DOWN(s32Right * s32Grid - 1, s32Grid);
        s32End   = s32End > 0 ? s32End : 0;
        fStart   = (float)s32Start;
        fScale   = (double)(s32End - s32Start) / (double)s32OutW;

        for (i = 0; i < s32Rows; i++)
        {
            for (j = 0; j < s32Cols; j++)
            {
                float fPos  = (fStart + (float)(j * s32Grid) * fScale) / (float)s32Grid;
                int   s32X  = (int)fPos;
                int   s32N  = i * s32Cols + s32X;
                int   s32M  = s32N + 1 < s32Rows * s32Cols ? s32N + 1 : s32N;
                float fFrac = fPos - (float)s32X;

                ps32Map[i * s32Cols + j] = FloatoQ15((1.0f - fFrac) * pfTmp[s32N] + fFrac * pfTmp[s32M]);
            }
        }
    }
}
