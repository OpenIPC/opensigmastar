
#define DISP_DBG_LEVEL_COLOR        0x00000010

#ifdef HAL_DISP_C

extern MI_DISP_IMPL_MhalDeviceConfig_t g_stInterCfg[1];

HAL_DISP_PICTURE_NonLinearCurveConfig_t g_stPictureNonLinearSetting[1] = {
    {
        .stDispDevice = {
            {.u16OSD_25 = 80, .u16OSD_50 = 128, .u16OSD_75 = 160, .u16OSD_100 = 255},
            {.u16OSD_25 = 64, .u16OSD_50 = 128, .u16OSD_75 = 192, .u16OSD_100 = 255},
            {.u16OSD_25 = 64, .u16OSD_50 = 128, .u16OSD_75 = 192, .u16OSD_100 = 255},
            {.u16OSD_25 = 64, .u16OSD_50 = 128, .u16OSD_75 = 192, .u16OSD_100 = 255},
            {.u16OSD_25 = 96, .u16OSD_50 = 128, .u16OSD_75 = 160, .u16OSD_100 = 255},
            {.u16OSD_25 = 8, .u16OSD_50 = 24, .u16OSD_75 = 44, .u16OSD_100 = 63},
            {.u16OSD_25 = 8, .u16OSD_50 = 24, .u16OSD_75 = 44, .u16OSD_100 = 63},
            {.u16OSD_0 = 30, .u16OSD_25 = 40, .u16OSD_50 = 50, .u16OSD_75 = 60, .u16OSD_100 = 100},
        },
    },
};


HAL_DISP_PICTURE_PqConfig_t g_stPicturePqCfg[1] = {
    {
        .u16GainR = 50,
        .u16GainG = 128,
        .u16GainB = 128,
        .u16BrightnessR = 128,
        .u16BrightnessG = 128,
        .u16BrightnessB = 128,
        .u16Hue = 128,
        .u16Saturation = 128,
        .u16Contrast = 128,
        .u16Sharpness = 24,
        .u16Sharpness1 = 24,
        .as16Coef = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024},
    },
};

static MI_U16 _HAL_DISP_PICTURE_CalculateNonLInear(HAL_DISP_PICTURE_NonLinearCurveType_t *pNonLinearCurve, MI_U8 u8AdjustValue)
{
    MI_U16 MVar1;
    s8 cVar2;
    u8 bVar3;
    MI_U16 MVar4;
    u16 uVar5;
    s8 cVar6;

    MVar1 = 0;
    if (pNonLinearCurve != NULL)
    {
        if (u8AdjustValue < 0x19)
        {
            cVar2 = 25;
            cVar6 = 0;
            MVar4 = pNonLinearCurve->u16OSD_0;
            MVar1 = pNonLinearCurve->u16OSD_25;
        }
        else if (u8AdjustValue < 0x32)
        {
            cVar2 = '2';
            cVar6 = 25;
            MVar4 = pNonLinearCurve->u16OSD_25;
            MVar1 = pNonLinearCurve->u16OSD_50;
        }
        else if (u8AdjustValue < 0x4b)
        {
            cVar2 = 'K';
            cVar6 = '2';
            MVar4 = pNonLinearCurve->u16OSD_50;
            MVar1 = pNonLinearCurve->u16OSD_75;
        }
        else
        {
            MVar1 = pNonLinearCurve->u16OSD_100;
            cVar2 = 'd';
            cVar6 = 'K';
            MVar4 = pNonLinearCurve->u16OSD_75;
        }
        if (MVar4 < MVar1)
        {
            uVar5 = MVar1 - MVar4;
            bVar3 = u8AdjustValue - cVar6;
            MVar1 = MVar4;
        }
        else
        {
            uVar5 = MVar4 - MVar1;
            bVar3 = cVar2 - u8AdjustValue;
        }
        MVar1 = MVar1 + (short)(((u32)uVar5 * (u32)bVar3) / 0x19);
    }
    return MVar1;
}

static void _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(HAL_DISP_PICTURE_NonLinearCurveType_t *pstNonLinerCurve,
                                                         MI_U16 u16Osd50)
{
    pstNonLinerCurve->u16OSD_50 = u16Osd50;
    pstNonLinerCurve->u16OSD_25 = u16Osd50 > pstNonLinerCurve->u16OSD_0
                                      ? u16Osd50 - (u16Osd50 - pstNonLinerCurve->u16OSD_0) / 2
                                      : u16Osd50 + (pstNonLinerCurve->u16OSD_0 - u16Osd50) / 2;
    pstNonLinerCurve->u16OSD_75 = u16Osd50 < pstNonLinerCurve->u16OSD_100
                                      ? u16Osd50 + (pstNonLinerCurve->u16OSD_100 - u16Osd50) / 2
                                      : u16Osd50 - (u16Osd50 - pstNonLinerCurve->u16OSD_100) / 2;
}

static HAL_DISP_PICTURE_NonLinearCurveType_t *_HAL_DISP_PICTURE_GetPictureNonLinearCurve(MI_U32 u32DevId, HAL_DISP_PICTURE_Type_e enType)
{
    if (u32DevId == 0)
        return g_stPictureNonLinearSetting[0].stDispDevice + enType;
    return NULL;
}

MI_U8 HAL_DISP_PICTURE_TransNonLinear(void *pCtx, MI_DISP_Csc_t *pstCsc, MI_U32 *pu32Sharpness,
                                      HAL_DISP_PICTURE_Config_t *pstPictureCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain =
        pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_PICTURE_NonLinearCurveType_t *pstNonLinearCurve;
    MI_U8 bRet = 1;

    if (pstCsc)
    {
        pstNonLinearCurve = _HAL_DISP_PICTURE_GetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_CONTRAST);
        if (pstNonLinearCurve)
        {
            pstPictureCfg->u16Contrast = _HAL_DISP_PICTURE_CalculateNonLInear(pstNonLinearCurve, pstCsc->u32Contrast);
        }
        else
        {
            bRet = 0;
        }
        pstNonLinearCurve = _HAL_DISP_PICTURE_GetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_HUE);
        if (pstNonLinearCurve)
        {
            pstPictureCfg->u16Hue = _HAL_DISP_PICTURE_CalculateNonLInear(pstNonLinearCurve, pstCsc->u32Hue);
        }
        else
        {
            bRet = 0;
        }
        pstNonLinearCurve = _HAL_DISP_PICTURE_GetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_SATURATION);
        if (pstNonLinearCurve)
        {
            pstPictureCfg->u16Saturation = _HAL_DISP_PICTURE_CalculateNonLInear(pstNonLinearCurve, pstCsc->u32Saturation);
        }
        else
        {
            bRet = 0;
        }
        pstNonLinearCurve = _HAL_DISP_PICTURE_GetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_R_BRIGHTNESS);
        if (pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessR = _HAL_DISP_PICTURE_CalculateNonLInear(pstNonLinearCurve, pstCsc->u32Luma);
        }
        else
        {
            bRet = 0;
        }
        pstNonLinearCurve = _HAL_DISP_PICTURE_GetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_G_BRIGHTNESS);
        if (pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessG = _HAL_DISP_PICTURE_CalculateNonLInear(pstNonLinearCurve, pstCsc->u32Luma);
        }
        else
        {
            bRet = 0;
        }
        pstNonLinearCurve = _HAL_DISP_PICTURE_GetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_B_BRIGHTNESS);
        if (pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessB = _HAL_DISP_PICTURE_CalculateNonLInear(pstNonLinearCurve, pstCsc->u32Luma);
        }
        else
        {
            bRet = 0;
        }
    }
    if (pu32Sharpness)
    {
        pstNonLinearCurve = _HAL_DISP_PICTURE_GetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_SHARPNESS);
        if (pstNonLinearCurve)
        {
            pstPictureCfg->u16Sharpness[0] = _HAL_DISP_PICTURE_CalculateNonLInear(pstNonLinearCurve, *pu32Sharpness);
        }
        else
        {
            bRet = 0;
        }
        pstNonLinearCurve = _HAL_DISP_PICTURE_GetPictureNonLinearCurve(pstDevContain->u32DevId, E_HAL_DISP_PICTURE_SHARPNESS1);
        if (pstNonLinearCurve)
        {
            pstPictureCfg->u16Sharpness[1] = _HAL_DISP_PICTURE_CalculateNonLInear(pstNonLinearCurve, *pu32Sharpness);
        }
        else
        {
            bRet = 0;
        }
    }
    return bRet;
}

void HAL_DISP_PICTURE_SetConfig(MI_DISP_CscMatrix_e eCscMatrix, HAL_DISP_PICTURE_Config_t *pstPictureCfg, void *pCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;
    DRV_DISP_CTX_Config_t *pstDispCtx = pCtx;

    pDVar2 = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    if (g_stPicturePqCfg[pDVar2->u32DevId].bUpdate == 0)
    {
        MVar1 = 0;
        if (eCscMatrix != E_MI_DISP_CSC_MATRIX_BYPASS)
        {
            if (eCscMatrix == E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC)
            {
                MVar1 = 2;
            }
            else if (eCscMatrix == E_MI_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
            {
                MVar1 = 1;
            }
            else
                MVar1 = 4;
        }
        g_stInterCfg[pDVar2->u32DevId].u8CscMd = MVar1;
        HAL_DISP_COLOR_SeletYuvToRgbMatrix(g_stInterCfg[pDVar2->u32DevId].u8ColorId,(u32)g_stInterCfg[pDVar2->u32DevId].u8CscMd ,NULL,pstDispCtx);
    }
    HAL_DISP_COLOR_AdjustHCS(g_stInterCfg[pDVar2->u32DevId].u8ColorId,(MI_U8)pstPictureCfg->u16Hue, (MI_U8)pstPictureCfg->u16Saturation,(MI_U8)pstPictureCfg->u16Contrast,pstDispCtx);
    HAL_DISP_COLOR_AdjustBrightness(g_stInterCfg[pDVar2->u32DevId].u8ColorId,(MI_U8)pstPictureCfg->u16BrightnessR, (MI_U8)pstPictureCfg->u16BrightnessG,(MI_U8)pstPictureCfg->u16BrightnessB,pstDispCtx);
}

MI_U8 HAL_DISP_PICTURE_IsPqUpdate(MI_U32 u32DevId)
{
    if (u32DevId == 0)
        return g_stPicturePqCfg[0].bUpdate;
    return 0;
}

void HAL_DISP_PICTURE_SetPqConfig(MI_U32 u32DevId, HAL_DISP_PICTURE_PqConfig_t *pstPqInCfg)
{
    CamOsMemcpy(g_stPicturePqCfg + u32DevId,pstPqInCfg,0x2a);
    _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(g_stPictureNonLinearSetting[u32DevId].stDispDevice, g_stPicturePqCfg[u32DevId].u16Contrast);
    _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(g_stPictureNonLinearSetting[u32DevId].stDispDevice + 1, g_stPicturePqCfg[u32DevId].u16BrightnessR);
    _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(g_stPictureNonLinearSetting[u32DevId].stDispDevice + 2, g_stPicturePqCfg[u32DevId].u16BrightnessG);
    _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(g_stPictureNonLinearSetting[u32DevId].stDispDevice + 3, g_stPicturePqCfg[u32DevId].u16BrightnessB);
    _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(g_stPictureNonLinearSetting[u32DevId].stDispDevice + 4, g_stPicturePqCfg[u32DevId].u16Saturation);
    _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(g_stPictureNonLinearSetting[u32DevId].stDispDevice + 7, g_stPicturePqCfg[u32DevId].u16Hue);
    _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(g_stPictureNonLinearSetting[u32DevId].stDispDevice + 5, g_stPicturePqCfg[u32DevId].u16Sharpness);
    _HAL_DISP_PICTURE_UpdateNoneLinearCurveOsd50(g_stPictureNonLinearSetting[u32DevId].stDispDevice + 6, g_stPicturePqCfg[u32DevId].u16Sharpness1);
}

void HAL_DISP_PICTURE_ApplyPqConfig(void *pCtx)
{
    MI_U32 MVar1;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;
    DRV_DISP_CTX_Config_t *pstDispCtx = pCtx;

    pDVar2 = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    MVar1 = pDVar2->u32DevId;
    HAL_DISP_COLOR_SeletYuvToRgbMatrix(g_stInterCfg[MVar1].u8ColorId,E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_USER, g_stPicturePqCfg[MVar1].as16Coef,pstDispCtx);
    g_stInterCfg[pDVar2->u32DevId].u8CscMd = 3;
    HAL_DISP_COLOR_AdjustVideoRGB(g_stInterCfg[pDVar2->u32DevId].u8ColorId,(MI_U8)g_stPicturePqCfg[MVar1].u16GainR, (MI_U8)g_stPicturePqCfg[MVar1].u16GainG,(MI_U8)g_stPicturePqCfg[MVar1].u16GainB,pstDispCtx);
    HAL_DISP_COLOR_AdjustHCS(g_stInterCfg[pDVar2->u32DevId].u8ColorId,(MI_U8)g_stPicturePqCfg[MVar1].u16Hue, (MI_U8)g_stPicturePqCfg[MVar1].u16Saturation,(MI_U8)g_stPicturePqCfg[MVar1].u16Contrast ,pstDispCtx);
    HAL_DISP_COLOR_AdjustBrightness(g_stInterCfg[pDVar2->u32DevId].u8ColorId,(MI_U8)g_stPicturePqCfg[MVar1].u16BrightnessR, (MI_U8)g_stPicturePqCfg[MVar1].u16BrightnessG, (MI_U8)g_stPicturePqCfg[MVar1].u16BrightnessB,pstDispCtx);
}

#endif
