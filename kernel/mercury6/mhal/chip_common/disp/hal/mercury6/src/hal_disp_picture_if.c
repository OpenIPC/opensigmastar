#define _HAL_DISP_PICTURE_IF_C_

#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../pub/disp_debug.h"
#include "../../pub/hal_disp_st.h"
#include "../inc/hal_disp_color.h"
#include "../inc/hal_disp_util.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../inc/hal_disp_picture_if.h"
#include "../inc/hal_disp_mace.h"

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_MAX  2

extern HalDispInternalConfig_t gstInterCfg[HAL_DISP_DEVICE_MAX];

HalDispPictureIfNonLinearCurveConfig_t stPictureNonLinearSetting =
{
    {
        {0,  80, 128, 160, 255},
        {0,  64, 128, 192, 255},
        {0,  64, 128, 192, 255},
        {0,  64, 128, 192, 255},
        {0,  96, 128, 160, 255},
        {0,  8,   24, 44,  63},
        {0,  8,   24, 44,  63},
        {30, 40, 50,  60,  100},
    },

    {
        {0,  80, 128, 160, 255},
        {0,  64, 128, 192, 255},
        {0,  64, 128, 192, 255},
        {0,  64, 128, 192, 255},
        {0,  96, 128, 160, 255},
        {0,  8,   24, 44,  63},
        {0,  8,   24, 44,  63},
        {30, 40, 50,  60,  100},
    },
};

HalDispPicturePqConfig_t gstPicturePqCfg[HAL_DISP_DEVICE_MAX] =
{
    {0x0000, 0x0032, 0x0080, 0x0080, 0x0080, 0x0080, 0x0080, 0x0080, 0x0080, 0x0080, 0x0018, 0x0018,
     {0x0400, 0x0000, 0x0000, 0x0000, 0x0400, 0x0000, 0x0000, 0x0000, 0x0400}},

    {0x0000, 0x0032, 0x0080, 0x0080, 0x0080, 0x0080, 0x0080, 0x0080, 0x0080, 0x0080, 0x0018, 0x0018,
     {0x0400, 0x0000, 0x0000, 0x0000, 0x0400, 0x0000, 0x0000, 0x0000, 0x0400}},
};

short unsigned int _HalDispPictureIfCalculateNonLInear(HalDispPictureIfNonLinearCurveType_t *pNonLinearCurve, unsigned char u8AdjustValue)
{
    short unsigned int u16Value,u16Y0,u16Y1,u16X0,u16X1,u16Intercept;
    short unsigned int u16DistanceOfY, u16DistanceOfX;

    if(pNonLinearCurve == NULL)
    {
        return 0;
    }

    if (u8AdjustValue < 25)
    {
        u16Y0 = pNonLinearCurve->u16OSD_0;
        u16Y1 = pNonLinearCurve->u16OSD_25;
        u16X0 = 0;
        u16X1 = 25;
    }
    else if (u8AdjustValue < 50)
    {
        u16Y0 = pNonLinearCurve->u16OSD_25;
        u16Y1 = pNonLinearCurve->u16OSD_50;
        u16X0 = 25;
        u16X1 = 50;
    }
    else if (u8AdjustValue < 75)
    {
        u16Y0 = pNonLinearCurve->u16OSD_50;
        u16Y1 = pNonLinearCurve->u16OSD_75;
        u16X0 = 50;
        u16X1 = 75;
    }
    else
    {
        u16Y0 = pNonLinearCurve->u16OSD_75;
        u16Y1 = pNonLinearCurve->u16OSD_100;
        u16X0 = 75;
        u16X1 = 100;
    }

    if (u16Y1 > u16Y0)
    {
        u16DistanceOfY = u16Y1 - u16Y0;
        u16DistanceOfX = u16X1 - u16X0;
        u16Intercept  = u16Y0;
        u8AdjustValue  = u8AdjustValue - u16X0;
    }
    else
    {
        u16DistanceOfY = u16Y0 - u16Y1;
        u16DistanceOfX = u16X1 - u16X0;
        u16Intercept  = u16Y1;
        u8AdjustValue  = u16X1 - u8AdjustValue;
    }

    u16Value = ((short unsigned int)u16DistanceOfY*u8AdjustValue/(u16DistanceOfX)) + u16Intercept;
    return u16Value;
}

void _HalDispPictureIfUpdateNoneLinearCurveOsd50(HalDispPictureIfNonLinearCurveType_t *pstNonLinerCurve, short unsigned int u16Osd50)
{
    pstNonLinerCurve->u16OSD_25 = (u16Osd50 > pstNonLinerCurve->u16OSD_0) ?
                                  u16Osd50 - (u16Osd50 - pstNonLinerCurve->u16OSD_0) / 2 :
                                  (pstNonLinerCurve->u16OSD_0 - u16Osd50) / 2 + u16Osd50;

    pstNonLinerCurve->u16OSD_50 = u16Osd50;

    pstNonLinerCurve->u16OSD_75 = (pstNonLinerCurve->u16OSD_100 > u16Osd50) ?
                                  (pstNonLinerCurve->u16OSD_100 - u16Osd50) / 2 + u16Osd50:
                                  u16Osd50 - (u16Osd50 - pstNonLinerCurve->u16OSD_100) / 2;

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, (%d %d %d %d %d)\n",
        __FUNCTION__, 157,
        pstNonLinerCurve->u16OSD_0, pstNonLinerCurve->u16OSD_25, pstNonLinerCurve->u16OSD_50,
        pstNonLinerCurve->u16OSD_75, pstNonLinerCurve->u16OSD_100);
}

inline HalDispPictureIfNonLinearCurveType_t *_HalDispIfGetPictureNonLinearCurve(long unsigned int u32DevId, HalDispPictureIfType_e enType)
{
    HalDispPictureIfNonLinearCurveType_t *pNonLinearCruve = NULL;

    pNonLinearCruve = u32DevId == 1 ? &stPictureNonLinearSetting.stDispDevice1[enType] :
                      u32DevId == 0 ? &stPictureNonLinearSetting.stDispDevice0[enType] :
                                      NULL;
    return pNonLinearCruve;
}

unsigned char HalDispPictureIfTransNonLinear(void *pCtx, HalDispCsc_t *pstCsc, long unsigned int *pu32Sharpness, HalDispPictureConfig_t *pstPictureCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispPictureIfNonLinearCurveType_t *pstNonLinearCurve = NULL;
    unsigned char bRet = 1;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];

    if(pstCsc)
    {
        pstNonLinearCurve = _HalDispIfGetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_CONTRAST);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Contrast = _HalDispPictureIfCalculateNonLInear(pstNonLinearCurve, (unsigned char)pstCsc->u32Contrast);
        }
        else
        {
            DISP_ERR("%s %d:: DevId:%ld, Contrast NonLinearCurve NULL\n", __FUNCTION__, 195, pstDevContain->u32DevId);
            bRet = 0;
        }

        pstNonLinearCurve = _HalDispIfGetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_HUE);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Hue = _HalDispPictureIfCalculateNonLInear(pstNonLinearCurve, (unsigned char)pstCsc->u32Hue);
        }
        else
        {
            DISP_ERR("%s %d:: DevId:%ld, Hue NonLinearCurve NULL\n", __FUNCTION__, 206, pstDevContain->u32DevId);
            bRet = 0;
        }

        pstNonLinearCurve = _HalDispIfGetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_SATURATION);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Saturation = _HalDispPictureIfCalculateNonLInear(pstNonLinearCurve, (unsigned char)pstCsc->u32Saturation);
        }
        else
        {
            DISP_ERR("%s %d:: DevId:%ld, Saturation NonLinearCurve NULL\n", __FUNCTION__, 217, pstDevContain->u32DevId);
            bRet = 0;
        }

        pstNonLinearCurve = _HalDispIfGetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_R_BRIGHTNESS);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessR = _HalDispPictureIfCalculateNonLInear(pstNonLinearCurve, (unsigned char)pstCsc->u32Luma);
        }
        else
        {
            DISP_ERR("%s %d:: DevId:%ld, Bri_R NonLinearCurve NULL\n", __FUNCTION__, 228, pstDevContain->u32DevId);
            bRet = 0;
        }

        pstNonLinearCurve = _HalDispIfGetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_G_BRIGHTNESS);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessG = _HalDispPictureIfCalculateNonLInear(pstNonLinearCurve, (unsigned char)pstCsc->u32Luma);
        }
        else
        {
            DISP_ERR("%s %d:: DevId:%ld, Bri_G NonLinearCurve NULL\n", __FUNCTION__, 239, pstDevContain->u32DevId);
            bRet = 0;
        }

        pstNonLinearCurve = _HalDispIfGetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_B_BRIGHTNESS);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessB = _HalDispPictureIfCalculateNonLInear(pstNonLinearCurve, (unsigned char)pstCsc->u32Luma);
        }
        else
        {
            DISP_ERR("%s %d:: DevId:%ld, Bri_B NonLinearCurve NULL\n", __FUNCTION__, 250, pstDevContain->u32DevId);
            bRet = 0;
        }

        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, Con:%d, Bri:(%d %d %d) Hue:%d Sat:%d\n",
            __FUNCTION__, 254,
            pstPictureCfg->u16Contrast, pstPictureCfg->u16BrightnessR,
            pstPictureCfg->u16BrightnessG, pstPictureCfg->u16BrightnessB,
            pstPictureCfg->u16Hue, pstPictureCfg->u16Saturation);
    }

    if(pu32Sharpness)
    {
        pstNonLinearCurve = _HalDispIfGetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_SHARPNESS);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Sharpness[0] = _HalDispPictureIfCalculateNonLInear(pstNonLinearCurve, (unsigned char)*pu32Sharpness);
        }
        else
        {
            DISP_ERR("%s %d:: DevId:%ld, Sharpness NonLinearCurve NULL\n", __FUNCTION__, 270, pstDevContain->u32DevId);
            bRet = 0;
        }

        pstNonLinearCurve = _HalDispIfGetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_SHARPNESS1);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Sharpness[1] = _HalDispPictureIfCalculateNonLInear(pstNonLinearCurve, (unsigned char)*pu32Sharpness);
        }
        else
        {
            DISP_ERR("%s %d:: DevId:%ld, Sharpness NonLinearCurve NULL\n", __FUNCTION__, 281, pstDevContain->u32DevId);
            bRet = 0;
        }

        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, Sharpness:%d %d\n", __FUNCTION__, 286, pstPictureCfg->u16Sharpness[0], pstPictureCfg->u16Sharpness[1]);
    }
    return bRet;
}

void HalDispPictureIfSetConfig(HalDispCscmatrix_e eCscMatrix, HalDispPictureConfig_t *pstPictureCfg, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispPicturePqConfig_t *pstPqPictureCfg = NULL;

    pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];

    pstPqPictureCfg = &gstPicturePqCfg[pstDevContain->u32DevId];

    if(pstPqPictureCfg->bUpdate == 0)
    {
        if(eCscMatrix == E_HAL_DISP_CSC_MATRIX_BYPASS)
        {
            HalDispColorSeletYuvToRgbMatrix(gstInterCfg[pstDevContain->u32DevId].u8ColorId, E_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS, NULL, pCtx);
        }
        else if(eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC)
        {
            HalDispColorSeletYuvToRgbMatrix(gstInterCfg[pstDevContain->u32DevId].u8ColorId, E_DISP_COLOR_YUV_2_RGB_MATRIX_SDTV, NULL, pCtx);
        }
        else if(eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
        {
            HalDispColorSeletYuvToRgbMatrix(gstInterCfg[pstDevContain->u32DevId].u8ColorId, E_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV, NULL, pCtx);
        }
    }

    HalDispColorAdjustHCS(gstInterCfg[pstDevContain->u32DevId].u8ColorId,
        pstPictureCfg->u16Hue,
        pstPictureCfg->u16Saturation,
        pstPictureCfg->u16Contrast,
        pCtx);

    HalDispColorAdjustBrightness(gstInterCfg[pstDevContain->u32DevId].u8ColorId,
        pstPictureCfg->u16BrightnessR,
        pstPictureCfg->u16BrightnessG,
        pstPictureCfg->u16BrightnessB,
        pCtx);

    if(pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_0)
    {
        _HalDispMacePeakingSetBand1Coef(pstPictureCfg->u16Sharpness[0], pCtx);
        _HalDispMacePeakingSetBand2Coef(pstPictureCfg->u16Sharpness[1], pCtx);
    }
    else
    {
        HalDispHpqSetPeakingCoef(pCtx, pstPictureCfg->u16Sharpness[0], pstPictureCfg->u16Sharpness[1]);
    }
}

unsigned char HalDispPictureIfIsPqUpdate(long unsigned int u32DevId)
{
    unsigned char bRet;

    if(u32DevId < HAL_DISP_DEVICE_MAX)
    {
        bRet = gstPicturePqCfg[u32DevId].bUpdate;
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Dev Id(%d) out of rage\n", __FUNCTION__, 352, u32DevId);
    }

    return bRet;
}

void HalDispPictureIfSetPqConfig(long unsigned int u32DevId, HalDispPicturePqConfig_t *pstPqInCfg)
{
    HalDispPicturePqConfig_t *pstPqPictureCfg = NULL;

    pstPqPictureCfg = &gstPicturePqCfg[u32DevId];

    memcpy(pstPqPictureCfg, pstPqInCfg, sizeof(HalDispPicturePqConfig_t));

    if(u32DevId == HAL_DISP_DEVICE_ID_0)
    {
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice0[E_HAL_DISP_PICTURE_CONTRAST], pstPqPictureCfg->u16Contrast);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice0[E_HAL_DISP_PICTURE_R_BRIGHTNESS], pstPqPictureCfg->u16BrightnessR);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice0[E_HAL_DISP_PICTURE_G_BRIGHTNESS], pstPqPictureCfg->u16BrightnessG);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice0[E_HAL_DISP_PICTURE_B_BRIGHTNESS], pstPqPictureCfg->u16BrightnessB);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice0[E_HAL_DISP_PICTURE_SATURATION], pstPqPictureCfg->u16Saturation);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice0[E_HAL_DISP_PICTURE_HUE], pstPqPictureCfg->u16Hue);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice0[E_HAL_DISP_PICTURE_SHARPNESS], pstPqPictureCfg->u16Sharpness);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice0[E_HAL_DISP_PICTURE_SHARPNESS1], pstPqPictureCfg->u16Sharpness1);
    }
    else
    {
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice1[E_HAL_DISP_PICTURE_CONTRAST], pstPqPictureCfg->u16Contrast);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice1[E_HAL_DISP_PICTURE_R_BRIGHTNESS], pstPqPictureCfg->u16BrightnessR);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice1[E_HAL_DISP_PICTURE_G_BRIGHTNESS], pstPqPictureCfg->u16BrightnessG);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice1[E_HAL_DISP_PICTURE_B_BRIGHTNESS], pstPqPictureCfg->u16BrightnessB);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice1[E_HAL_DISP_PICTURE_SATURATION], pstPqPictureCfg->u16Saturation);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice1[E_HAL_DISP_PICTURE_HUE], pstPqPictureCfg->u16Hue);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice1[E_HAL_DISP_PICTURE_SHARPNESS], pstPqPictureCfg->u16Sharpness);
        _HalDispPictureIfUpdateNoneLinearCurveOsd50(&stPictureNonLinearSetting.stDispDevice1[E_HAL_DISP_PICTURE_SHARPNESS1], pstPqPictureCfg->u16Sharpness1);
    }

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, DeviceId:%ld, Gain(0x%02x 0x%02x 0x%02x) Bri(0x%02x 0x%02x 0x%02x), Hue:0x%02x, Sat:0x%02x, Contrast:0x%02x, Sharp(0x%02x 0x%02x), Coef(0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x)\n",
        __FUNCTION__, 391,
        u32DevId,
        pstPqPictureCfg->u16GainR, pstPqPictureCfg->u16GainG, pstPqPictureCfg->u16GainB,
        pstPqPictureCfg->u16BrightnessR, pstPqPictureCfg->u16BrightnessG, pstPqPictureCfg->u16BrightnessB,
        pstPqPictureCfg->u16Hue, pstPqPictureCfg->u16Saturation, pstPqPictureCfg->u16Contrast,
        pstPqPictureCfg->u16Sharpness, pstPqPictureCfg->u16Sharpness1,
        pstPqPictureCfg->as16Coef[0], pstPqPictureCfg->as16Coef[1], pstPqPictureCfg->as16Coef[2],
        pstPqPictureCfg->as16Coef[3], pstPqPictureCfg->as16Coef[4], pstPqPictureCfg->as16Coef[5],
        pstPqPictureCfg->as16Coef[6], pstPqPictureCfg->as16Coef[7], pstPqPictureCfg->as16Coef[8]);
}

void HalDispPictureIfApplyPqConfig(void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispPicturePqConfig_t *pstPqPictureCfg = NULL;

    pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];
    pstPqPictureCfg = &gstPicturePqCfg[pstDevContain->u32DevId];

    HalDispColorSeletYuvToRgbMatrix(gstInterCfg[pstDevContain->u32DevId].u8ColorId,
        E_DISP_COLOR_YUV_2_RGB_MATRIX_USER, pstPqPictureCfg->as16Coef, pCtx);

    HalDispColorAdjustVideoRGB(gstInterCfg[pstDevContain->u32DevId].u8ColorId,
        pstPqPictureCfg->u16GainR,
        pstPqPictureCfg->u16GainG,
        pstPqPictureCfg->u16GainB,
        pCtx);

    HalDispColorAdjustHCS(gstInterCfg[pstDevContain->u32DevId].u8ColorId,
        pstPqPictureCfg->u16Hue,
        pstPqPictureCfg->u16Saturation,
        pstPqPictureCfg->u16Contrast,
        pCtx);

    HalDispColorAdjustBrightness(gstInterCfg[pstDevContain->u32DevId].u8ColorId,
        pstPqPictureCfg->u16BrightnessR,
        pstPqPictureCfg->u16BrightnessG,
        pstPqPictureCfg->u16BrightnessB,
        pCtx);

    if(pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_0)
    {
        _HalDispMacePeakingSetBand1Coef(pstPqPictureCfg->u16Sharpness, pCtx);
        _HalDispMacePeakingSetBand2Coef(pstPqPictureCfg->u16Sharpness1, pCtx);
    }
    else
    {
        HalDispHpqSetPeakingCoef(pCtx, pstPqPictureCfg->u16Sharpness, pstPqPictureCfg->u16Sharpness1);
    }
}
