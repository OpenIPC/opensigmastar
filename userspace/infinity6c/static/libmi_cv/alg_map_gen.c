#include <string.h>
#include "cam_os_wrapper.h"
#include "alg_cv.h"

#define ALG_Q15_ONE        (1 << 15)
#define ALG_CENTER_MAX_Q15 (4096 << 15)
#define ALG_MAP_SIDE_MAX   8192
#define ALG_CROP_MAX       (ALG_MAP_SIDE_MAX * 16)
#define ALG_CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#define ALG_SWAP(a, b) \
    do                 \
    {                  \
        int _t = (a);  \
        (a)    = (b);  \
        (b)    = _t;   \
    } while (0)

int ALG_MAP_Multi_3x1(const int *ps32Mat, const int *ps32Vec, int *ps32Out)
{
    ps32Out[0] = Q15_add(Q15_mul(ps32Mat[0], ps32Vec[0]), Q15_add(Q15_mul(ps32Mat[1], ps32Vec[1]), Q15_mul(ps32Mat[2], ps32Vec[2])));
    ps32Out[1] = Q15_add(Q15_mul(ps32Mat[3], ps32Vec[0]), Q15_add(Q15_mul(ps32Mat[4], ps32Vec[1]), Q15_mul(ps32Mat[5], ps32Vec[2])));
    ps32Out[2] = Q15_add(Q15_mul(ps32Mat[6], ps32Vec[0]), Q15_add(Q15_mul(ps32Mat[7], ps32Vec[1]), Q15_mul(ps32Mat[8], ps32Vec[2])));
    return 1;
}

int ALG_MAP_Invert_3x3(const int *ps32Mat, int *ps32Inv)
{
    const int *m = ps32Mat;
    int        s32Det;

    if (m[0] == 0)
    {
        ALG_ERR(63, "matrix can not invert, first element = 0\n");
        return -1;
    }

    s32Det = Q15_sub(Q15_sub(Q15_mul(m[4], m[8]), Q15_mul(m[5], m[7])),
                     Q15_sub(Q15_mul(Q15_div(m[1], m[0]), Q15_sub(Q15_mul(m[3], m[8]), Q15_mul(m[5], m[6]))),
                             Q15_mul(Q15_div(m[2], m[0]), Q15_sub(Q15_mul(m[3], m[7]), Q15_mul(m[4], m[6])))));
    if (s32Det == 0)
    {
        ALG_ERR(64, "matrix can not invert, det = 0\n");
        return -1;
    }

    ps32Inv[0] = Q15_div(Q15_sub(Q15_mul(Q15_div(m[4], m[0]), m[8]), Q15_mul(Q15_div(m[5], m[0]), m[7])), s32Det);
    ps32Inv[1] = Q15_div(Q15_sub(Q15_mul(Q15_div(m[2], m[0]), m[7]), Q15_mul(Q15_div(m[1], m[0]), m[8])), s32Det);
    ps32Inv[2] = Q15_div(Q15_sub(Q15_mul(Q15_div(m[1], m[0]), m[5]), Q15_mul(Q15_div(m[2], m[0]), m[4])), s32Det);
    ps32Inv[3] = Q15_div(Q15_sub(Q15_mul(Q15_div(m[5], m[0]), m[6]), Q15_mul(Q15_div(m[3], m[0]), m[8])), s32Det);
    ps32Inv[4] = Q15_div(Q15_sub(m[8], Q15_mul(Q15_div(m[2], m[0]), m[6])), s32Det);
    ps32Inv[5] = Q15_div(Q15_sub(Q15_mul(Q15_div(m[2], m[0]), m[3]), m[5]), s32Det);
    ps32Inv[6] = Q15_div(Q15_sub(Q15_mul(Q15_div(m[3], m[0]), m[7]), Q15_mul(Q15_div(m[4], m[0]), m[6])), s32Det);
    ps32Inv[7] = Q15_div(Q15_sub(Q15_mul(Q15_div(m[1], m[0]), m[6]), m[7]), s32Det);
    ps32Inv[8] = Q15_div(Q15_sub(m[4], Q15_mul(Q15_div(m[1], m[0]), m[3])), s32Det);
    return 1;
}

int ALG_MAP_Undist_Map_Model_1D_TestBD_Dynamic(MI_CV_Map_Gen_Conf *pstConf, ALG_IntrQ15_t stIntr, ALG_ExtrQ15_t stRot, ALG_MapBuf_t *pstMap)
{
    int      s32Grid = pstConf->gridSize;
    int      bCropEn = pstConf->crop_En;
    int      s32InW, s32InH, s32CropW, s32CropH, s32OutW, s32OutH;
    int      s32OffX, s32OffY;
    int      s32Cx, s32Cy;
    int      s32Rows, s32Cols, s32Stride;
    int      as32InvP[9];
    int *    ps32Map;
    float *  pfTmp;
    int16_t *ps16Data;
    int      i, j;

    switch (pstConf->rotationtype)
    {
        case E_ALG_ROTATE_90:
        case E_ALG_ROTATE_270:
        case E_ALG_ROTATE_90_MIRROR:
        case E_ALG_ROTATE_270_MIRROR:
            s32InW   = pstConf->imgHeight;
            s32InH   = pstConf->imgWidth;
            s32CropW = pstConf->cropheight;
            s32CropH = pstConf->cropwidth;
            break;
        default:
            s32InW   = pstConf->imgWidth;
            s32InH   = pstConf->imgHeight;
            s32CropW = pstConf->cropwidth;
            s32CropH = pstConf->cropheight;
            break;
    }
    if (s32Grid <= 0 || s32Grid > ALG_MAP_SIDE_MAX || s32CropW > ALG_CROP_MAX || s32CropH > ALG_CROP_MAX)
    {
        ALG_ERR(520, "invalid grid %d or crop size %d x %d\n", s32Grid, s32CropW, s32CropH);
        return -1;
    }
    s32OutW = ALG_ALIGN_UP(s32CropW, s32Grid) + 1;
    s32OutH = ALG_ALIGN_UP(s32CropH, s32Grid) + 1;

    switch (pstConf->rotationtype)
    {
        case E_ALG_ROTATE_90:
            s32OffX = s32InW - pstConf->offy - s32OutW;
            s32OffY = pstConf->offx;
            ALG_SWAP(stIntr.P[0][0], stIntr.P[1][1]);
            ALG_SWAP(stIntr.P[0][2], stIntr.P[1][2]);
            stIntr.P[0][2] = IntoQ15(s32InW) - stIntr.P[0][2] - ALG_Q15_ONE;
            ALG_SWAP(stIntr.K[0][0], stIntr.K[1][1]);
            ALG_SWAP(stIntr.K[0][2], stIntr.K[1][2]);
            stIntr.K[0][2] = IntoQ15(s32InW) - stIntr.K[0][2] - ALG_Q15_ONE;
            break;
        case E_ALG_ROTATE_180:
            s32OffX        = s32InW - pstConf->offx - s32OutW;
            s32OffY        = s32InH - pstConf->offy - s32OutH;
            stIntr.P[0][2] = IntoQ15(s32InW) - stIntr.P[0][2] - ALG_Q15_ONE;
            stIntr.P[1][2] = IntoQ15(s32InH) - stIntr.P[1][2] - ALG_Q15_ONE;
            stIntr.K[0][2] = IntoQ15(s32InW) - stIntr.K[0][2] - ALG_Q15_ONE;
            stIntr.K[1][2] = IntoQ15(s32InH) - stIntr.K[1][2] - ALG_Q15_ONE;
            break;
        case E_ALG_ROTATE_270:
            s32OffX = pstConf->offy;
            s32OffY = s32InH - pstConf->offx - s32OutH;
            ALG_SWAP(stIntr.P[0][0], stIntr.P[1][1]);
            ALG_SWAP(stIntr.P[0][2], stIntr.P[1][2]);
            stIntr.P[1][2] = IntoQ15(s32InH) - stIntr.P[1][2] - ALG_Q15_ONE;
            ALG_SWAP(stIntr.K[0][0], stIntr.K[1][1]);
            ALG_SWAP(stIntr.K[0][2], stIntr.K[1][2]);
            stIntr.K[1][2] = IntoQ15(s32InH) - stIntr.K[1][2] - ALG_Q15_ONE;
            break;
        case E_ALG_ROTATE_MIRROR:
            s32OffX        = s32InW - pstConf->offx - s32OutW;
            s32OffY        = pstConf->offy;
            stIntr.P[0][2] = IntoQ15(s32InW) - stIntr.P[0][2] - ALG_Q15_ONE;
            stIntr.K[0][2] = IntoQ15(s32InW) - stIntr.K[0][2] - ALG_Q15_ONE;
            break;
        case E_ALG_ROTATE_FLIP:
            s32OffX        = pstConf->offx;
            s32OffY        = s32InH - pstConf->offy - s32OutH;
            stIntr.P[1][2] = IntoQ15(s32InH) - stIntr.P[1][2] - ALG_Q15_ONE;
            stIntr.K[1][2] = IntoQ15(s32InH) - stIntr.K[1][2] - ALG_Q15_ONE;
            break;
        case E_ALG_ROTATE_90_MIRROR:
            s32OffX = pstConf->offy;
            s32OffY = pstConf->offx;
            ALG_SWAP(stIntr.P[0][0], stIntr.P[1][1]);
            ALG_SWAP(stIntr.P[0][2], stIntr.P[1][2]);
            ALG_SWAP(stIntr.K[0][0], stIntr.K[1][1]);
            ALG_SWAP(stIntr.K[0][2], stIntr.K[1][2]);
            break;
        case E_ALG_ROTATE_270_MIRROR:
            s32OffX = s32InW - pstConf->offy - s32OutW;
            s32OffY = s32InH - pstConf->offx - s32OutH;
            ALG_SWAP(stIntr.P[0][0], stIntr.P[1][1]);
            ALG_SWAP(stIntr.P[0][2], stIntr.P[1][2]);
            stIntr.P[0][2] = IntoQ15(s32InW) - stIntr.P[0][2] - ALG_Q15_ONE;
            stIntr.P[1][2] = IntoQ15(s32InH) - stIntr.P[1][2] - ALG_Q15_ONE;
            ALG_SWAP(stIntr.K[0][0], stIntr.K[1][1]);
            ALG_SWAP(stIntr.K[0][2], stIntr.K[1][2]);
            stIntr.K[0][2] = IntoQ15(s32InW) - stIntr.K[0][2] - ALG_Q15_ONE;
            stIntr.K[1][2] = IntoQ15(s32InH) - stIntr.K[1][2] - ALG_Q15_ONE;
            break;
        default:
            s32OffX = pstConf->offx;
            s32OffY = pstConf->offy;
            break;
    }

    ALG_MAP_Invert_3x3(&stIntr.P[0][0], as32InvP);

    s32Cx = ALG_CLAMP(stIntr.K[0][2], 0, ALG_CENTER_MAX_Q15);
    s32Cy = ALG_CLAMP(stIntr.K[1][2], 0, ALG_CENTER_MAX_Q15);

    s32Rows   = s32OutH / s32Grid + 1;
    s32Cols   = s32OutW / s32Grid + 1;
    s32Stride = ALG_ALIGN_UP(s32Cols, 32);

    if (s32Rows <= 0 || s32Rows > ALG_MAP_SIDE_MAX || s32Cols <= 0 || s32Cols > ALG_MAP_SIDE_MAX)
    {
        ALG_ERR(700, "invalid map size %d x %d\n", s32Cols, s32Rows);
        return -1;
    }

    ps32Map = ALG_MallocBy(pstMap->pstMemCb, s32Rows * s32Cols * sizeof(int));
    pfTmp   = ALG_MallocBy(pstMap->pstMemCb, s32Rows * s32Cols * sizeof(float));
    if (ps32Map == NULL || pfTmp == NULL)
    {
        ALG_Free(ps32Map);
        ALG_Free(pfTmp);
        return -1;
    }

    kernel_neon_begin();
    ALG_MapX_Correction(s32Rows, s32Cols, ps32Map, pfTmp, s32Cx, s32Cy, s32Grid, s32InW, s32InH, s32OffX, s32OffY, s32OutW, s32OutH, pstConf->correctAlpha, pstConf->correctBeta, bCropEn);
    kernel_neon_end();
    ALG_Free(pfTmp);

    pstMap->s32Width  = s32Stride;
    pstMap->s32Height = s32Rows;
    pstMap->ps16Data  = ALG_MallocBy(pstMap->pstMemCb, s32Stride * s32Rows * sizeof(int16_t));
    ps16Data          = pstMap->ps16Data;
    if (ps16Data == NULL)
    {
        ALG_Free(ps32Map);
        return -1;
    }

    for (i = 0; i < s32Rows; i++)
    {
        for (j = 0; j < s32Stride; j++)
        {
            if (j < s32Cols)
            {
                ps16Data[i * s32Stride + j] = ((ps32Map[i * s32Cols + j] >> 15) - j * s32Grid) << ALG_MAP_FIX_POINT_BITS;
            }
            else
            {
                ps16Data[i * s32Stride + j] = 0;
            }
        }
    }

    ALG_Free(ps32Map);
    return 0;
}

int ALG_MAP_Process(MI_CV_Map_Gen_Conf *pstConf, ALG_MapGenPara_t *pstPara, int s32Mode)
{
    ALG_IntrQ15_t stIntr;
    ALG_ExtrQ15_t stExtr;
    ALG_ExtrQ15_t stRot;
    int           as32InvR[9];
    int           as32Pos[3];
    int           i, j;

    if (pstConf->moduleType != ALG_MODULE_SINGLE)
    {
        return 0;
    }

    stIntr = pstPara->stIntr;
    stExtr = pstPara->stExtr;
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            stRot.R[i][j] = i == j ? ALG_Q15_ONE : 0;
        }
    }

    ALG_MAP_Invert_3x3(&stExtr.R[0][0], as32InvR);
    ALG_MAP_Multi_3x1(as32InvR, stExtr.T, as32Pos);

    if (ALG_MAP_Undist_Map_Model_1D_TestBD_Dynamic(pstConf, stIntr, stRot, &pstPara->stMap) != 0)
    {
        ALG_ERR(942, "I6C undist error!!!\n");
        return 1;
    }
    return 0;
}

int ALG_MAP_Release(MI_CV_Map_Gen_Conf *pstConf, ALG_MapGenPara_t *pstPara)
{
    if (pstPara && pstPara->stMap.ps16Data)
    {
        ALG_Free(pstPara->stMap.ps16Data);
        pstPara->stMap.ps16Data = NULL;
    }
    return pstConf && pstConf->moduleType != 0;
}
