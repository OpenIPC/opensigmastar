#include "hal_disp_color.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_os.h"
#include "hal_disp.h"
#include "hal_disp_utility.h"

#define HAL_DISP_COLOR_PATH_MAX 1

#define ACE_ENABLE_HUE_256_STEP 0x04

HAL_DISP_COLOR_Config_t g_tColorCfg[HAL_DISP_DEVICE_MAX][HAL_DISP_COLOR_PATH_MAX];

MI_S16 g_stSDTVYuv2rgb[3][3] = {
    {0x0CC4, 0x0950, 0x0000},
    {-0x0682, 0x0950, -0x0320},
    {0x0000, 0x0950, 0x1024},
};

MI_S16 g_stHDTVYuv2rgb[3][3] = {
    {0x0E58, 0x0950, 0x0000},
    {-0x0446, 0x0950, -0x01B4},
    {0x0000, 0x0950, 0x10EC},
};

MI_S16 g_stByPassYuv2rgb[3][3] = {
    {0x0800, 0x0000, 0x0000},
    {0x0000, 0x0800, 0x0000},
    {0x0000, 0x0000, 0x0800},
};

static MI_S16 _HAL_DISP_COLOR_CalSine(MI_U16 u16Hue, MI_U8 b256Step)
{
    MI_S16 s16Ret;
    MI_S16 tHueToSine100[101] = {
        784, 772, 760, 748, 736, 724, 711, 698, 685, 671, 658, 644, 630, 616, 601, 587, 572, 557, 542, 527,
        511, 496, 480, 464, 448, 432, 416, 400, 383, 366, 350, 333, 316, 299, 282, 265, 247, 230, 212, 195,
        177, 160, 142, 124, 107, 89, 71, 53, 35, 17, 0, -17, -35, -53, -71, -89, -107, -124, -142, -160, -177,
        -195, -212, -230, -247, -265, -282, -299, -316, -333, -350, -366, -383, -400, -416, -432, -448, -464,
        -480, -496, -512, -527, -542, -557, -572, -587, -601, -616, -630, -644, -658, -671, -685, -698, -711,
        -724, -736, -748, -760, -772, -784,
    };
    MI_S16 tHueToSine256[257] = {
        806, 817, 828, 838, 848, 858, 868, 877, 886, 895, 904, 912, 920, 928, 935, 942, 949, 955, 962, 968,
        973, 979, 984, 989, 993, 997, 1001, 1005, 1008, 1011, 1014, 1016, 1018, 1020, 1021, 1022, 1023, 1023,
        1023, 1023, 1023, 1022, 1021, 1020, 1018, 1016, 1014, 1011, 1008, 1005, 1001, 997, 993, 989, 984, 979,
        973, 968, 962, 955, 949, 942, 935, 928, 920, 912, 904, 895, 886, 877, 868, 858, 848, 838, 828, 817,
        806, 795, 784, 772, 760, 748, 736, 724, 711, 698, 685, 671, 658, 644, 630, 616, 601, 587, 572, 557,
        542, 527, 511, 496, 480, 464, 448, 432, 416, 400, 383, 366, 350, 333, 316, 299, 282, 265, 247, 230,
        212, 195, 177, 160, 142, 124, 107, 89, 71, 53, 35, 17, 0, -17, -35, -53, -71, -89, -107, -124, -142,
        -160, -177, -195, -212, -230, -247, -265, -282, -299, -316, -333, -350, -366, -383, -400, -416, -432,
        -448, -464, -480, -496, -511, -527, -542, -557, -572, -587, -601, -616, -630, -644, -658, -671, -685,
        -698, -711, -724, -736, -748, -760, -772, -784, -795, -806, -817, -828, -838, -848, -858, -868, -877,
        -886, -895, -904, -912, -920, -928, -935, -942, -949, -955, -962, -968, -973, -979, -984, -989, -993,
        -997, -1001, -1005, -1008, -1011, -1014, -1016, -1018, -1020, -1021, -1022, -1023, -1023, -1023,
        -1023, -1023, -1022, -1021, -1020, -1018, -1016, -1014, -1011, -1008, -1005, -1001, -997, -993, -989,
        -984, -979, -973, -968, -962, -955, -949, -942, -935, -928, -920, -912, -904, -895, -886, -877, -868,
        -858, -848, -838, -828, -817, -806,
    };

    if (b256Step)
    {
        s16Ret = tHueToSine256[u16Hue];
    }
    else
    {
        if (u16Hue > 100)
        {
            u16Hue = 100;
        }
        s16Ret = tHueToSine100[u16Hue];
    }
    return s16Ret;
}

static MI_S16 _HAL_DISP_COLOR_CalCosine(MI_U16 u16Hue, MI_U8 b256Step)
{
    MI_S16 s16Ret;
    MI_S16 tHueToCosine100[101] = {
        658, 671, 685, 698, 711, 724, 736, 748, 760, 772, 784, 795, 806, 817, 828, 838, 848, 858, 868, 877,
        886, 895, 904, 912, 920, 928, 935, 942, 949, 955, 962, 968, 973, 979, 984, 989, 993, 997, 1001, 1005,
        1008, 1011, 1014, 1016, 1018, 1020, 1021, 1022, 1023, 1023, 1024, 1023, 1023, 1022, 1021, 1020, 1018,
        1016, 1014, 1011, 1008, 1005, 1001, 997, 993, 989, 984, 979, 973, 968, 962, 955, 949, 942, 935, 928,
        920, 912, 904, 895, 886, 877, 868, 858, 848, 838, 828, 817, 806, 795, 784, 772, 760, 748, 736, 724,
        711, 698, 685, 671, 658,
    };
    MI_S16 tHueToCosine256[257] = {
        -630, -616, -601, -587, -572, -557, -542, -527, -511, -496, -480, -464, -448, -432, -416, -400, -383,
        -366, -350, -333, -316, -299, -282, -265, -247, -230, -212, -195, -177, -160, -142, -124, -107, -89,
        -71, -53, -35, -17, 0, 17, 35, 53, 71, 89, 107, 124, 142, 160, 177, 195, 212, 230, 247, 265, 282, 299,
        316, 333, 350, 366, 383, 400, 416, 432, 448, 464, 480, 496, 512, 527, 542, 557, 572, 587, 601, 616,
        630, 644, 658, 671, 685, 698, 711, 724, 736, 748, 760, 772, 784, 795, 806, 817, 828, 838, 848, 858,
        868, 877, 886, 895, 904, 912, 920, 928, 935, 942, 949, 955, 962, 968, 973, 979, 984, 989, 993, 997,
        1001, 1005, 1008, 1011, 1014, 1016, 1018, 1020, 1021, 1022, 1023, 1023, 1024, 1023, 1023, 1022, 1021,
        1020, 1018, 1016, 1014, 1011, 1008, 1005, 1001, 997, 993, 989, 984, 979, 973, 968, 962, 955, 949, 942,
        935, 928, 920, 912, 904, 895, 886, 877, 868, 858, 848, 838, 828, 817, 806, 795, 784, 772, 760, 748,
        736, 724, 711, 698, 685, 671, 658, 644, 630, 616, 601, 587, 572, 557, 542, 527, 512, 496, 480, 464,
        448, 432, 416, 400, 383, 366, 350, 333, 316, 299, 282, 265, 247, 230, 212, 195, 177, 160, 142, 124,
        107, 89, 71, 53, 35, 17, 0, -17, -35, -53, -71, -89, -107, -124, -142, -160, -177, -195, -212, -230,
        -247, -265, -282, -299, -316, -333, -350, -366, -383, -400, -416, -432, -448, -464, -480, -496, -511,
        -527, -542, -557, -572, -587, -601, -616, -630,
    };

    if (b256Step)
    {
        s16Ret = tHueToCosine256[u16Hue];
    }
    else
    {
        if (u16Hue > 100)
        {
            u16Hue = 100;
        }
        s16Ret = tHueToCosine100[u16Hue];
    }
    return s16Ret;
}

static void _HAL_DISP_COLOR_ArrayMultiply(MI_S16 sFirst[3][3], MI_S16 sSecond[3][3], MI_S16 sResult[3][3])
{
    MI_U8 u8Row, u8Col;

    for (u8Row = 0; u8Row != 3; u8Row++)
    {
        for (u8Col = 0; u8Col != 3; u8Col++)
        {
            sResult[u8Row][u8Col] =
                (((MI_U32)sFirst[u8Row][0] * sSecond[0][u8Col]) + ((MI_U32)sFirst[u8Row][1] * sSecond[1][u8Col])
                 + ((MI_U32)sFirst[u8Row][2] * sSecond[2][u8Col]))
                >> 11;
        }
    }
}

static HAL_DISP_COLOR_Config_t *_HAL_DISP_COLOR_GetColorConfig(MI_U8 u8Id, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    HAL_DISP_COLOR_Config_t *pstColorCfg = NULL;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];

    if (pstDevContain->u32DevId < HAL_DISP_DEVICE_MAX && u8Id < HAL_DISP_COLOR_PATH_MAX)
    {
        pstColorCfg = &g_tColorCfg[pstDevContain->u32DevId][u8Id];
    }
    else
    {
        DISP_ERR(871, ", CtxType is not Device, path:%d\n", pstDevContain->u32DevId);
    }
    return pstColorCfg;
}

static void _HAL_DISP_COLOR_SetVideoSatHueMatrix(MI_U8 u8Id, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    MI_U16 u16Hue;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    void *pCmdqCtx = NULL;
    MI_U8 b256Step = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx)->u8ACEConfig & ACE_ENABLE_HUE_256_STEP ? 1 : 0;

    pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
    HAL_DISP_GetCmdqByCtx(pstDispCtx, &pCmdqCtx);
    u16Hue = pstColorCfg->u8VideoHue;
    pstColorCfg->sVideoSatHueMatrix[2][2] = ((MI_U32)_HAL_DISP_COLOR_CalCosine(u16Hue, b256Step)
                                             * pstColorCfg->u8VideoSaturation * pstColorCfg->u8VideoCb)
                                            >> 13;
    pstColorCfg->sVideoSatHueMatrix[0][0] = ((MI_U32)_HAL_DISP_COLOR_CalCosine(u16Hue, b256Step)
                                             * pstColorCfg->u8VideoSaturation * pstColorCfg->u8VideoCr)
                                            >> 13;
    pstColorCfg->sVideoSatHueMatrix[2][0] = ((MI_U32)_HAL_DISP_COLOR_CalSine(u16Hue, b256Step)
                                             * pstColorCfg->u8VideoSaturation * pstColorCfg->u8VideoCr)
                                            >> 13;
    pstColorCfg->sVideoSatHueMatrix[0][2] = (-(MI_U32)_HAL_DISP_COLOR_CalSine(u16Hue, b256Step)
                                             * pstColorCfg->u8VideoSaturation * pstColorCfg->u8VideoCb)
                                            >> 13;
    pstColorCfg->sVideoSatHueMatrix[1][1] = 0x800;
    pstColorCfg->sVideoSatHueMatrix[0][1] = pstColorCfg->sVideoSatHueMatrix[1][0] =
        pstColorCfg->sVideoSatHueMatrix[1][2] = pstColorCfg->sVideoSatHueMatrix[2][1] = 0;
}

static void _HAL_DISP_COLOR_SetVideoContrastMatrix(MI_U8 u8Id, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    void *pCmdqCtx = NULL;

    pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
    HAL_DISP_GetCmdqByCtx(pstDispCtx, &pCmdqCtx);
    DISP_DBG(938, DISP_DBG_LEVEL_COLOR, ": DevId:%d, Id:%d, Con=%d, RCon=%d, GCon=%d BCon=%d\n",
             HAL_DISP_GetDeviceId(pstDispCtx, 0), u8Id, pstColorCfg->u8VideoContrast, pstColorCfg->u8VideoRCon,
             pstColorCfg->u8VideoGCon, pstColorCfg->u8VideoBCon);
    pstColorCfg->sVideoContrastMatrix[0][0] = ((MI_U16)pstColorCfg->u8VideoRCon * pstColorCfg->u8VideoContrast) >> 3;
    pstColorCfg->sVideoContrastMatrix[1][1] = ((MI_U16)pstColorCfg->u8VideoGCon * pstColorCfg->u8VideoContrast) >> 3;
    pstColorCfg->sVideoContrastMatrix[2][2] = ((MI_U16)pstColorCfg->u8VideoBCon * pstColorCfg->u8VideoContrast) >> 3;
}

static void _HAL_DISP_COLOR_WriteColorMatrix(MI_U8 u8Id, MI_S16 *psMatrix, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    void *pCmdqCtx = NULL;
    MI_U8 i, j;
    MI_U32 u32Addr = 0x123C36;
    MI_S16 s16Tmp;

    if (HAL_DISP_GetCmdqByCtx(pstDispCtx, &pCmdqCtx) && pCmdqCtx)
    {
        for (i = 0; i != 3; i++)
        {
            for (j = 0; j != 3; j++)
            {
                s16Tmp = psMatrix[i * 3 + j];
                HAL_DISP_UTILITY_W2BYTEMSK(u32Addr, s16Tmp, 0x3FFF, pCmdqCtx);
                u32Addr += 2;
            }
        }
    }
}

static void _HAL_DISP_COLOR_SetVideoColorMatrix(MI_U8 u8Id, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_S16 sResultTmp1[3][3];
    MI_S16 sResultTmp2[3][3];
    MI_S16 *psOutTab = NULL;
    MI_U32 u32DevId = pstDispCtx && pstDispCtx->pstCtxContain ? HAL_DISP_GetDeviceId(pstDispCtx, 0) : 0;

    pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
    _HAL_DISP_COLOR_ArrayMultiply(pstColorCfg->sYuvToRGBMatrix, pstColorCfg->sVideoSatHueMatrix, sResultTmp1);
    _HAL_DISP_COLOR_ArrayMultiply(pstColorCfg->sVideoContrastMatrix, sResultTmp1, sResultTmp2);
    if (pstColorCfg->bColorCorrectMatrixUpdate)
    {
        _HAL_DISP_COLOR_ArrayMultiply(pstColorCfg->sColorCorrrectMatrix, sResultTmp2, sResultTmp1);
        psOutTab = (MI_S16 *)sResultTmp1;
    }
    if (psOutTab)
    {
        _HAL_DISP_COLOR_WriteColorMatrix(u8Id, psOutTab, pstDispCtx);
    }
    HAL_DISP_COLOR_SetColorMatrixMd(u8Id, pstColorCfg->enMatrixType, u32DevId, pstDispCtx);
    HAL_DISP_COLOR_SetColorMatrixEn(u8Id, 1, u32DevId, pstDispCtx);
}

static void _HAL_DISP_COLOR_SetBrightnessEn(MI_U8 u8Id, MI_U8 bEn, DRV_DISP_CTX_Config_t *pstDispCtx) {}

static void _HAL_DISP_COLOR_SetBrightness(MI_U8 u8Id, MI_U8 u8BrightnessR, MI_U8 u8BrightnessG, MI_U8 u8BrightnessB,
                                          DRV_DISP_CTX_Config_t *pstDispCtx)
{
    void *pCmdqCtx = NULL;

    if (HAL_DISP_GetCmdqByCtx(pstDispCtx, &pCmdqCtx) == 0)
    {
        return;
    }
    HAL_DISP_UTILITY_W2BYTEMSK(0x123C30, u8BrightnessR, 0x00FF, pCmdqCtx);
}

void HAL_DISP_COLOR_SetColorMatrixEn(MI_U8 u8Id, MI_U8 bEn, MI_U32 u32DevId, void *pstDispCtx)
{
    MI_U32 u32CtrlReg;
    DRV_DISP_CTX_Config_t *pCtx = (DRV_DISP_CTX_Config_t *)pstDispCtx;
    void *pCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32DevId = pCtx && pCtx->pstCtxContain ? HAL_DISP_GetDeviceId(pCtx, 0) : 0;
    u32CtrlReg = u8Id == 0 ? 0x123C32 : 0;
    HAL_DISP_UTILITY_W2BYTEMSK(u32CtrlReg, bEn ? 0x0001 : 0x0000, 0x0001, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(u32CtrlReg, 0x1000, 0x1000, pCmdqCtx);
}

void HAL_DISP_COLOR_SetColorMatrixMd(MI_U8 u8Id, HAL_DISP_COLOR_YuvToRgbMatrixType_e enMatrixType, MI_U32 u32DevId,
                                     void *pstDispCtx)
{
    MI_U32 u32CtrlReg;
    DRV_DISP_CTX_Config_t *pCtx = (DRV_DISP_CTX_Config_t *)pstDispCtx;
    void *pCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32DevId = pCtx && pCtx->pstCtxContain ? HAL_DISP_GetDeviceId(pCtx, 0) : 0;
    u32CtrlReg = u8Id == 0 ? 0x123C34 : 0;
    HAL_DISP_UTILITY_W2BYTEMSK(u32CtrlReg, 0x8080, 0xFFFF, pCmdqCtx);
}

MI_U8 HAL_DISP_COLOR_InitVar(void *pCtx)
{
    MI_U8 i;
    static MI_U8 s_bInit[HAL_DISP_DEVICE_MAX] = {0};
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx && pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        if (s_bInit[pstDispCtx->u32ContainIdx] == 0)
        {
            for (i = 0; i < HAL_DISP_COLOR_PATH_MAX; i++)
            {
                pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(i, pstDispCtx);
                pstColorCfg->enMatrixType = E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS;
                pstColorCfg->u8VideoRCon = 0x80;
                pstColorCfg->u8VideoGCon = 0x80;
                pstColorCfg->u8VideoBCon = 0x80;
                pstColorCfg->u8VideoContrast = 0x80;
                pstColorCfg->u8VideoSaturation = 0x80;
                pstColorCfg->u8BrightnessR = 0x80;
                pstColorCfg->u8BrightnessG = 0x80;
                pstColorCfg->u8BrightnessB = 0x80;
                pstColorCfg->u8VideoCb = 0x80;
                pstColorCfg->u8VideoCr = 0x80;
                pstColorCfg->u8VideoHue = 50;
                pstColorCfg->sYuvToRGBMatrix[0][0] = 0x800;
                pstColorCfg->sYuvToRGBMatrix[0][1] = 0;
                pstColorCfg->sYuvToRGBMatrix[0][2] = 0;
                pstColorCfg->sYuvToRGBMatrix[1][0] = 0;
                pstColorCfg->sYuvToRGBMatrix[1][1] = 0x800;
                pstColorCfg->sYuvToRGBMatrix[1][2] = 0;
                pstColorCfg->sYuvToRGBMatrix[2][0] = 0;
                pstColorCfg->sYuvToRGBMatrix[2][1] = 0;
                pstColorCfg->sYuvToRGBMatrix[2][2] = 0x800;
                pstColorCfg->sVideoSatHueMatrix[0][0] = 0x800;
                pstColorCfg->sVideoSatHueMatrix[0][1] = 0;
                pstColorCfg->sVideoSatHueMatrix[0][2] = 0;
                pstColorCfg->sVideoSatHueMatrix[1][0] = 0;
                pstColorCfg->sVideoSatHueMatrix[1][1] = 0x800;
                pstColorCfg->sVideoSatHueMatrix[1][2] = 0;
                pstColorCfg->sVideoSatHueMatrix[2][0] = 0;
                pstColorCfg->sVideoSatHueMatrix[2][1] = 0;
                pstColorCfg->sVideoSatHueMatrix[2][2] = 0x800;
                pstColorCfg->sVideoContrastMatrix[0][0] = 0x800;
                pstColorCfg->sVideoContrastMatrix[0][1] = 0;
                pstColorCfg->sVideoContrastMatrix[0][2] = 0;
                pstColorCfg->sVideoContrastMatrix[1][0] = 0;
                pstColorCfg->sVideoContrastMatrix[1][1] = 0x800;
                pstColorCfg->sVideoContrastMatrix[1][2] = 0;
                pstColorCfg->sVideoContrastMatrix[2][0] = 0;
                pstColorCfg->sVideoContrastMatrix[2][1] = 0;
                pstColorCfg->sVideoContrastMatrix[2][2] = 0x800;
                pstColorCfg->sColorCorrrectMatrix[0][0] = 0x800;
                pstColorCfg->sColorCorrrectMatrix[0][1] = 0;
                pstColorCfg->sColorCorrrectMatrix[0][2] = 0;
                pstColorCfg->sColorCorrrectMatrix[1][0] = 0;
                pstColorCfg->sColorCorrrectMatrix[1][1] = 0x800;
                pstColorCfg->sColorCorrrectMatrix[1][2] = 0;
                pstColorCfg->sColorCorrrectMatrix[2][0] = 0;
                pstColorCfg->sColorCorrrectMatrix[2][1] = 0;
                pstColorCfg->sColorCorrrectMatrix[2][2] = 0x800;
                pstColorCfg->u8PCRCon = 0x80;
                pstColorCfg->u8PCGCon = 0x80;
                pstColorCfg->u8PCBCon = 0x80;
                pstColorCfg->u8PCContrast = 0x80;
                pstColorCfg->sPCConRGBMatrix[0][0] = 0x800;
                pstColorCfg->sPCConRGBMatrix[0][1] = 0;
                pstColorCfg->sPCConRGBMatrix[0][2] = 0;
                pstColorCfg->sPCConRGBMatrix[1][0] = 0;
                pstColorCfg->sPCConRGBMatrix[1][1] = 0x800;
                pstColorCfg->sPCConRGBMatrix[1][2] = 0;
                pstColorCfg->sPCConRGBMatrix[2][0] = 0;
                pstColorCfg->sPCConRGBMatrix[2][1] = 0;
                pstColorCfg->sPCConRGBMatrix[2][2] = 0x800;
                pstColorCfg->tSrgbMatrix = NULL;
                pstColorCfg->bColorCorrectMatrixUpdate = 0;
                pstColorCfg->u8ACEConfig = 0;
            }
            s_bInit[pstDispCtx->u32ContainIdx] = 1;
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(1158, ", CtxType is not Device, %s\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 HAL_DISP_COLOR_SetColorCorrectMatrix(MI_U8 u8Id, MI_S16 *psColorCorrectMatrix, void *pCtx)
{
    MI_U8 i, j;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
        if (psColorCorrectMatrix)
        {
            for (i = 0; i < 3; i++)
            {
                for (j = 0; j < 3; j++)
                {
                    pstColorCfg->sColorCorrrectMatrix[i][j] = *(psColorCorrectMatrix + (i * 3) + j);
                }
            }
            pstColorCfg->bColorCorrectMatrixUpdate = 1;
        }
        DISP_DBG(1187, DISP_DBG_LEVEL_COLOR, ": DevId:%d Id:%d, \n %d %d %d \n %d %d %d \n %d %d %d \n",
                 HAL_DISP_GetDeviceId(pstDispCtx, 0), u8Id, pstColorCfg->sColorCorrrectMatrix[0][0],
                 pstColorCfg->sColorCorrrectMatrix[0][1], pstColorCfg->sColorCorrrectMatrix[0][2],
                 pstColorCfg->sColorCorrrectMatrix[1][0], pstColorCfg->sColorCorrrectMatrix[1][1],
                 pstColorCfg->sColorCorrrectMatrix[1][2], pstColorCfg->sColorCorrrectMatrix[2][0],
                 pstColorCfg->sColorCorrrectMatrix[2][1], pstColorCfg->sColorCorrrectMatrix[2][2]);
    }
    else
    {
        bRet = 0;
        DISP_ERR(1197, ", CtxType is not Device, %s\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 HAL_DISP_COLOR_SeletYuvToRgbMatrix(MI_U8 u8Id, HAL_DISP_COLOR_YuvToRgbMatrixType_e enType, MI_S16 *psYuv2RgbMatrix,
                                         void *pCtx)
{
    MI_S16 *psMatrix = NULL;
    MI_U8 i, j;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
        if (enType == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_USER)
        {
            psMatrix = psYuv2RgbMatrix;
        }
        else if (enType == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_SDTV)
        {
            psMatrix = (MI_S16 *)g_stSDTVYuv2rgb;
        }
        else if (enType == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS)
        {
            psMatrix = (MI_S16 *)g_stByPassYuv2rgb;
        }
        else if (enType == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV)
        {
            psMatrix = (MI_S16 *)g_stHDTVYuv2rgb;
        }
        else
        {
            bRet = 0;
            DISP_ERR(1233, ", MatrixType(%d) is not correct\n", enType);
        }
        if (psMatrix)
        {
            pstColorCfg->enMatrixType = enType;
            for (i = 0; i < 3; i++)
            {
                for (j = 0; j < 3; j++)
                {
                    pstColorCfg->sYuvToRGBMatrix[i][j] = *(psMatrix + (i * 3) + j);
                }
            }
        }
        DISP_DBG(1250, DISP_DBG_LEVEL_COLOR,
                 ": DevId:%d Id:%d, \n %04x %04x %04x \n %04x %04x %04x \n %04x %04x %04x \n",
                 HAL_DISP_GetDeviceId(pstDispCtx, 0), u8Id, pstColorCfg->sYuvToRGBMatrix[0][0],
                 pstColorCfg->sYuvToRGBMatrix[0][1], pstColorCfg->sYuvToRGBMatrix[0][2],
                 pstColorCfg->sYuvToRGBMatrix[1][0], pstColorCfg->sYuvToRGBMatrix[1][1],
                 pstColorCfg->sYuvToRGBMatrix[1][2], pstColorCfg->sYuvToRGBMatrix[2][0],
                 pstColorCfg->sYuvToRGBMatrix[2][1], pstColorCfg->sYuvToRGBMatrix[2][2]);
    }
    else
    {
        bRet = 0;
        DISP_ERR(1260, ", CtxType is not Device, %s\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 HAL_DISP_COLOR_AdjustBrightness(MI_U8 u8Id, MI_U8 u8BrightnessR, MI_U8 u8BrightnessG, MI_U8 u8BrightnessB, void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
        DISP_DBG(1276, DISP_DBG_LEVEL_COLOR, ": DevId:%d, Id:%d, Brightness=%d %d %d\n",
                 HAL_DISP_GetDeviceId(pstDispCtx, 0), u8Id, u8BrightnessR, u8BrightnessG, u8BrightnessB);
        pstColorCfg->u8BrightnessR = u8BrightnessR;
        pstColorCfg->u8BrightnessG = u8BrightnessG;
        pstColorCfg->u8BrightnessB = u8BrightnessB;
        _HAL_DISP_COLOR_SetBrightnessEn(u8Id, 1, pstDispCtx);
        _HAL_DISP_COLOR_SetBrightness(u8Id, u8BrightnessR, u8BrightnessG, u8BrightnessB, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR(1289, ", CtxType is not Device, %s\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 HAL_DISP_COLOR_AdjustHCS(MI_U8 u8Id, MI_U8 u8Hue, MI_U8 u8Saturation, MI_U8 u8Contrast, void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(1302, DISP_DBG_LEVEL_COLOR, ": DevId:%d, Id:%d, Hue=%d, Sat=%d, Con=%d\n",
                 HAL_DISP_GetDeviceId(pstDispCtx, 0), u8Id, u8Hue, u8Saturation, u8Contrast);
        pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoSaturation = u8Saturation;
        pstColorCfg->u8VideoContrast = u8Contrast;
        pstColorCfg->u8VideoHue = u8Hue;
        _HAL_DISP_COLOR_SetVideoSatHueMatrix(u8Id, pstDispCtx);
        _HAL_DISP_COLOR_SetVideoContrastMatrix(u8Id, pstDispCtx);
        _HAL_DISP_COLOR_SetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR(1316, ", CtxType is not Device, %s\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 HAL_DISP_COLOR_AdjustVideoRGB(MI_U8 u8Id, MI_U8 u8RCon, MI_U8 u8GCon, MI_U8 u8BCon, void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(1329, DISP_DBG_LEVEL_COLOR, ": DevId:%d Id:%d, R=%d G=%d B=%d\n", HAL_DISP_GetDeviceId(pstDispCtx, 0),
                 u8Id, u8RCon, u8GCon, u8BCon);
        pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoRCon = u8RCon;
        pstColorCfg->u8VideoGCon = u8GCon;
        pstColorCfg->u8VideoBCon = u8BCon;
        _HAL_DISP_COLOR_SetVideoContrastMatrix(u8Id, pstDispCtx);
        _HAL_DISP_COLOR_SetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR(1342, ", CtxType is not Device, %s\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}
