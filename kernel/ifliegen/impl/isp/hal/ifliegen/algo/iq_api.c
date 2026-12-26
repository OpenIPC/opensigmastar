#include "isp_macros.h"

MS_S32 IQ_API_SetAll(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind);

MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t g_strHdrWdrCurve = {
    .bEnable = E_SS_IQ_FALSE,
    .u32HDRRatio = 0x4000,
    .u8CompleteFlag = 1,
    .u16WDRCurve2 = {
        0, 127, 255, 383, 511, 639, 767, 895, 1023, 1151, 1279, 1407, 1535, 1663, 1791, 1919, 2047, 2175, 2303, 2431, 2559, 2687, 2815, 2943, 3071, 3199, 3327,
        3455, 3583, 3711, 3839, 3967, 4095,
    },
    .u8WDRCurveSft = {
        6, 6, 7, 7, 7, 7, 8, 8, 9, 8, 9, 10, 10, 11, 11, 12, 12, 12, 13, 13, 13, 13, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
        4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 13, 12,
    },
    .u8Reserve = 0,
    .strWDRCompStrLut = {
        .u16NumOfPoints = 10,
        .s32Y = {128, 128, 128, 128, 128, 128, 128, 128, 128, 128},
        .s32X = {1024, 2048, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000, 0x80000},
    },
    .strWDRImproveDRStrLut = {
        .u16NumOfPoints = 10,
        .s32Y = {100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
        .s32X = {1024, 2048, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000, 0x80000},
    },
    .u32WDRCurve = {
        0, 1024, 2048, 0x11b7, 0x19b7, 0x236e, 0x3125, 0x4000, 0x5249, 0x68fb, 0x7f43, 0x9456, 0xa7ef, 0xb827, 0xc6f8, 0xd1ec, 0xd86c, 0xdf0b, 0xe547, 0xeb4c,
        0xf01f, 0xf411, 0xf74e, 0xf971, 0xfabc, 0xfb54, 0xfb56, 0xfb58, 0xfb5a, 0xfb5c, 0xfb5e, 0xfb60, 0xfb62, 0xfb64, 0xfb66, 0xfb68, 0xfb6a, 0xfb6b, 0xfb6d,
        0xfb6f, 0xfb71, 0xfb73, 0xfb75, 0xfb77, 0xfb79, 0xfb7b, 0xfb7d, 0xfb7f, 0xfb81, 0xfb83, 0xfb84, 0xfb86, 0xfb88, 0xfb8a, 0xfb8c, 0xfb8e, 0xfb90, 0xfb92,
        0xfb94, 0xfc18, 0xfcba, 0xfb9a, 0xff2a, 213,
    },
};

MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t g_strLdrWdrCurve = {
    .bEnable = E_SS_IQ_FALSE,
    .u32HDRRatio = 0x4000,
    .u8ImproveStr = 1,
    .u8CompleteFlag = 1,
    .u16WDRCurve2 = {
        0, 127, 255, 383, 511, 639, 767, 895, 1023, 1151, 1279, 1407, 1535, 1663, 1791, 1919, 2047, 2175, 2303, 2431, 2559, 2687, 2815, 2943, 3071, 3199, 3327,
        3455, 3583, 3711, 3839, 3967, 4095,
    },
    .u16HDRAvgYx10 = 100,
    .u16LDRAvgYx10 = 1600,
    .u8WDRCurveSft = {
        6, 6, 7, 7, 7, 7, 8, 8, 9, 8, 9, 10, 10, 11, 11, 12, 12, 12, 13, 13, 13, 13, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
        4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 13, 12,
    },
    .u8Reserve = 0,
    .u32HDRWDRCurve = {
        0, 1024, 2048, 0x11b7, 0x19b7, 0x236e, 0x3125, 0x4000, 0x5249, 0x68fb, 0x7f43, 0x9456, 0xa7ef, 0xb827, 0xc6f8, 0xd1ec, 0xd86c, 0xdf0b, 0xe547, 0xeb4c,
        0xf01f, 0xf411, 0xf74e, 0xf971, 0xfabc, 0xfb54, 0xfb56, 0xfb58, 0xfb5a, 0xfb5c, 0xfb5e, 0xfb60, 0xfb62, 0xfb64, 0xfb66, 0xfb68, 0xfb6a, 0xfb6b, 0xfb6d,
        0xfb6f, 0xfb71, 0xfb73, 0xfb75, 0xfb77, 0xfb79, 0xfb7b, 0xfb7d, 0xfb7f, 0xfb81, 0xfb83, 0xfb84, 0xfb86, 0xfb88, 0xfb8a, 0xfb8c, 0xfb8e, 0xfb90, 0xfb92,
        0xfb94, 0xfc18, 0xfcba, 0xfb9a, 0xff2a, 213,
    },
    .u32LDRWDRCurve = {
        0, 292, 585, 1295, 1880, 2622, 3783, 0x13e1, 0x1c00, 0x2a20, 0x3bac, 0x5106, 0x67c7, 0x7fad, 0x93e8, 0xa2c8, 0xb136, 0xbdf8, 0xc7cd, 0xce32, 0xd18e,
        0xd795, 0xdf86, 0xe17d, 0xe147, 0xdf6f, 0xdec0, 0xde11, 0xdd62, 0xdcb3, 0xdc05, 0xdb56, 0xdaa7, 0xd9f8, 0xd949, 0xd89a, 0xd7ec, 0xd73d, 0xd68e, 0xd5df,
        0xd530, 0xd482, 0xd3d3, 0xd324, 0xd275, 0xd1c6, 0xd118, 0xd069, 0xcfba, 0xcf0b, 0xce5c, 0xcdad, 0xccff, 0xcc50, 0xcba1, 0xcaf2, 0xca43, 0xc995, 0xc8e6,
        0xd01a, 0xd7c7, 0xc6d9, 0xfd62, 669,
    },
};

int IQ_API_LogPrint(IQAPI20_t *phandle, MS_U8 u8ApiId, MS_U8 u8TblScl, MS_U8 u8IsoInd)
{
    return 0;
}

MS_S32 IQ_API_SetDemosaic(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_DemosaicParam_t *pParam;
    int i;
    IQ_DM_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_FCOLOR] == 1 || handle->IQAPI20.FCOLOR.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 255)
        {
            IQ_API_SetAll(handle, E_API20_FCOLOR, 255);
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DM] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_DM[i].data[IQ_DM_EN] = 0;
        }
    }
    else if (handle->IQAPI20.DM.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_DM[i];
            pParam = handle->IQAPI20.DM.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.DM.stAuto.stParaAPI[i] : &handle->IQAPI20.DM.stManual.stParaAPI;
            pCfg->data[IQ_DM_GRADIENT_THRD] = pParam->u8GradientTh;
            pCfg->data[IQ_DM_DETAIL_INTP_EN] = pParam->bDetailIntpEn;
            pCfg->data[IQ_DM_BRATIO] = pParam->u8BRatio;
            pCfg->data[IQ_DM_SMOOTH_EN] = pParam->bSmoEn2;
            pCfg->data[IQ_DM_SMOOTH_RANGE] = pParam->u8SmoRange;
            pCfg->data[IQ_DM_SMOOTH_STR] = pParam->u8SmoStrength;
            pCfg->data[IQ_DM_VAR_TH_EN] = pParam->bVarThEn;
            CamOsMemcpy(&pCfg->data[IQ_DM_VAR_TH_REMAP_X], pParam->u8VarThX, sizeof(pParam->u8VarThX));
            CamOsMemcpy(&pCfg->data[IQ_DM_VAR_TH_REMAP_Y], pParam->u16VarThY, sizeof(pParam->u16VarThY));
            pCfg->data[IQ_DM_LPFG_EN] = pParam->bSmoEn1;
            pCfg->data[IQ_DM_VAR_GRAY_MODE_EN] = pParam->bGrayEn;
            pCfg->data[IQ_DM_DBG_MODE] = handle->IQAPI20.DM.u8DbgMode;
            pCfg->data[IQ_DM_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetFalseColor(iq_handle_t *handle, MS_U8 isoind)
{
    int i;
    MS_U8 dbgMode;
    MI_ISP_IQ_OpType_e opType;
    MI_U8 strength;
    IQ_DM_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DM] == 1 || handle->IQAPI20.DM.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 255)
        {
            IQ_API_SetAll(handle, E_API20_DM, 255);
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_FCOLOR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_DM[i].data[IQ_DM_DEMOIRE_EN] = 0;
        }
    }
    else if (handle->IQAPI20.FCOLOR.bEnable == E_SS_IQ_TRUE)
    {
        opType = handle->IQAPI20.FCOLOR.enOpType;
        if (handle->IQAPI20.FCOLOR.bDbgEn == E_SS_IQ_FALSE)
        {
            dbgMode = 0;
        }
        else
        {
            dbgMode = 3;
        }
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_DM[i];
            if (opType == E_SS_IQ_OP_TYP_AUTO)
            {
                pCfg->data[IQ_DM_DEMOIRE_COLOR_SPACE_SEL] = handle->IQAPI20.FCOLOR.stAuto.stParaAPI[i].u8ColorSpaceSel;
                pCfg->data[IQ_DM_DEMOIRE_PRESERVE] = handle->IQAPI20.FCOLOR.stAuto.stParaAPI[i].u8Preserve;
                strength = handle->IQAPI20.FCOLOR.stAuto.stParaAPI[i].u8Strength;
            }
            else
            {
                pCfg->data[IQ_DM_DEMOIRE_COLOR_SPACE_SEL] = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8ColorSpaceSel;
                pCfg->data[IQ_DM_DEMOIRE_PRESERVE] = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8Preserve;
                strength = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8Strength;
            }
            pCfg->data[IQ_DM_DEMOIRE_STR] = strength;
            pCfg->data[IQ_DM_DBG_MODE] = dbgMode;
            pCfg->data[IQ_DM_DEMOIRE_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetFpn(iq_handle_t *handle, MS_U8 isoind)
{
    int i;
    int j;
    IQ_FPN_CFG *pCfg;

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_FPN] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_FPN[i].data[IQ_FPN_EN] = 0;
            handle->iq_api20.IQ_FPN[i].data[IQ_FPN_FP_EN] = 0;
        }
        return 0;
    }
    if (handle->IQAPI20.FPN.bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    for (i = 0; i < 16; i++)
    {
        pCfg = &handle->iq_api20.IQ_FPN[i];
        for (j = 0; j < 3840; j++)
        {
            pCfg->data[IQ_FPN_FP_TABLE + j] = handle->IQAPI20.FPN.u8Table[j];
        }
        pCfg->data[IQ_FPN_EN] = 1;
        pCfg->data[IQ_FPN_FP_EN] = 1;
        pCfg->data[IQ_FPN_FORMAT] = handle->IQAPI20.FPN.u8FpnFormat;
        pCfg->data[IQ_FPN_DECOMP_EN] = handle->IQAPI20.FPN.u8DecompEnable;
        pCfg->data[IQ_FPN_DECOMP_RANGE0] = handle->IQAPI20.FPN.u8DecompRange0;
        pCfg->data[IQ_FPN_DECOMP_RANGE1] = handle->IQAPI20.FPN.u8DecompRange1;
        pCfg->data[IQ_FPN_DECOMP_RANGE2] = handle->IQAPI20.FPN.u8DecompRange2;
        pCfg->data[IQ_FPN_DECOMP_R0_F0] = handle->IQAPI20.FPN.u8DecompRange0F0;
        pCfg->data[IQ_FPN_DECOMP_R1_F0] = handle->IQAPI20.FPN.u8DecompRange1F0;
        pCfg->data[IQ_FPN_DECOMP_R2_F0] = handle->IQAPI20.FPN.u8DecompRange2F0;
        pCfg->data[IQ_FPN_DECOMP_R3_F0] = handle->IQAPI20.FPN.u8DecompRange3F0;
        pCfg->data[IQ_FPN_DECOMP_R0_F1] = handle->IQAPI20.FPN.u8DecompRange0F1;
        pCfg->data[IQ_FPN_DECOMP_R1_F1] = handle->IQAPI20.FPN.u8DecompRange1F1;
        pCfg->data[IQ_FPN_DECOMP_R2_F1] = handle->IQAPI20.FPN.u8DecompRange2F1;
        pCfg->data[IQ_FPN_DECOMP_R3_F1] = handle->IQAPI20.FPN.u8DecompRange3F1;
        IQCFG_U16(*pCfg, IQ_FPN_DECOMP_R0_F2) = handle->IQAPI20.FPN.u16DecompRange0F2;
        IQCFG_U16(*pCfg, IQ_FPN_DECOMP_R1_F2) = handle->IQAPI20.FPN.u16DecompRange1F2;
        IQCFG_U16(*pCfg, IQ_FPN_DECOMP_R2_F2) = handle->IQAPI20.FPN.u16DecompRange2F2;
        IQCFG_U16(*pCfg, IQ_FPN_DECOMP_R3_F2) = handle->IQAPI20.FPN.u16DecompRange3F2;
    }
    return 0;
}

MS_S32 IQ_API_SetFpnP1(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetSiir(iq_handle_t *handle, MS_U8 isoind)
{
    static const MS_U8 u8MotionColorReduceLutMax[16] = {0, 0, 1, 2, 3, 5, 6, 9, 12, 16, 21, 27, 42, 64, 95, 128};
    MI_ISP_IQ_NrChromaAdvParam_t *pParam;
    IQ_SIIR_CFG *pSiir;
    IQ_XNR_CFG *pXnr;
    MS_U8 u8StrengthByY[8];
    MS_U8 u8StrengthByYEdge[8];
    MS_U8 u8StrengthByCEdge[8];
    MS_U8 u8StrengthByMot[16];
    MS_U8 u8MotionColorReduceLut[16];
    MS_U8 u8MotionColorRecoverLutMax[16];
    MS_U8 u8MotionColorRecoverLut[16];
    MS_S32 val;
    MS_S32 i;
    MS_S32 j;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SIIR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_SIIR[i].data[IQ_SIIR_EN] = 0;
            handle->iq_api20.IQ_XNR[i].data[IQ_XNR_SAT_MOT_EN] = 0;
        }
        return 0;
    }
    if (handle->IQAPI20.SIIR.bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    for (i = 0; i < 16; i++)
    {
        pSiir = &handle->iq_api20.IQ_SIIR[i];
        pXnr = &handle->iq_api20.IQ_XNR[i];
        pParam = handle->IQAPI20.SIIR.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.SIIR.stAuto.stParaAPI[i] : &handle->IQAPI20.SIIR.stManual.stParaAPI;
        CamOsMemcpy(u8StrengthByY, pParam->u8StrengthByY, sizeof(u8StrengthByY));
        CamOsMemcpy(u8StrengthByYEdge, pParam->u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
        CamOsMemcpy(u8StrengthByCEdge, pParam->u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
        CamOsMemcpy(u8StrengthByMot, pParam->u8StrengthByMot, sizeof(u8StrengthByMot));
        CamOsMemcpy(&pSiir->data[IQ_SIIR_WEIGHT_Y_Y], u8StrengthByY, sizeof(u8StrengthByY));
        CamOsMemcpy(&pSiir->data[IQ_SIIR_KER_DYLIM], u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
        pSiir->data[IQ_SIIR_WEIGHT_Y_DY] = IQ_MIN(u8StrengthByYEdge[0] * 4, 255);
        for (j = 1; j < 8; j++)
        {
            pSiir->data[IQ_SIIR_WEIGHT_Y_DY + j] = IQ_MIN(u8StrengthByYEdge[j] * 32 / 10, 255);
        }
        CamOsMemcpy(&pSiir->data[IQ_SIIR_WEIGHT_Y_CB], u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
        CamOsMemcpy(&pSiir->data[IQ_SIIR_WEIGHT_Y_CR], u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
        pSiir->data[IQ_SIIR_SIGMAX_X] = pParam->u8MaxStrength;
        pSiir->data[IQ_SIIR_SIGMAX_Y] = pParam->u8MaxStrength;
        for (j = 0; j < 16; j++)
        {
            pSiir->data[IQ_SIIR_KER_MOTLIM + j] = u8StrengthByMot[15 - j];
        }
        pSiir->data[IQ_SIIR_MOTION_CLIP] = pParam->u8MotionClip;
        IQCFG_U16(*pSiir, IQ_SIIR_MOTION_CLIP_GAIN) = pParam->u8MotionClip * 3 >> 1;
        for (j = 0; j < 16; j++)
        {
            u8MotionColorReduceLut[j] = 128 - pParam->u8MotionColorReduce * (128 - u8MotionColorReduceLutMax[j]) / 255;
        }
        CamOsMemcpy(&pXnr->data[IQ_XNR_DESAT_BYMOT], u8MotionColorReduceLut, sizeof(u8MotionColorReduceLut));
        CamOsMemcpy(u8MotionColorRecoverLutMax, &pXnr->data[IQ_XNR_DESAT_BYMOT], sizeof(u8MotionColorRecoverLutMax));
        for (j = 0; j < 16; j++)
        {
            val = u8MotionColorRecoverLutMax[15 - j] ? u8MotionColorRecoverLutMax[15 - j] : 1;
            val = pParam->u8MotionColorRecover * (0x4000 / val - 128) / 255 + 128;
            u8MotionColorRecoverLut[j] = IQ_MIN(val, 255);
        }
        CamOsMemcpy(&pSiir->data[IQ_SIIR_MOTION_CGAIN], u8MotionColorRecoverLut, sizeof(u8MotionColorRecoverLut));
        pXnr->data[IQ_XNR_UVM_STRENGTH] = pParam->u8PreStrength;
        pSiir->data[IQ_SIIR_EN] = 1;
        pXnr->data[IQ_XNR_SAT_MOT_EN] = 1;
    }
    return 0;
}

MS_S32 IQ_API_SetXnr(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_NrChromaPreParam_t *pParam;
    MS_U8 u8MotionEnhance[2];
    MS_U16 u16MaskGenTh;
    MS_U16 u16MeanFilterTh[2];
    MS_U16 u16MedianFilterTh[2];
    MS_U16 u16BlendTh;
    MS_U8 u8BlendGap;
    MI_U16 strength;
    int i;
    MS_U8 mode;
    IQ_XNR_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_XNR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_XNR[i].data[IQ_XNR_EN] = 0;
        }
    }
    else if (handle->IQAPI20.XNR.bEnable == E_SS_IQ_TRUE)
    {
        if (handle->IQAPI20.XNR.bDbgEn == E_SS_IQ_FALSE)
        {
            mode = 2;
        }
        else
        {
            mode = 3;
        }
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_XNR[i];
            pParam = handle->IQAPI20.XNR.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.XNR.stAuto.stParaAPI[i] : &handle->IQAPI20.XNR.stManual.stParaAPI;
            strength = pParam->u16Strength;
            CamOsMemcpy(u8MotionEnhance, pParam->u8MotionEnhance, sizeof(u8MotionEnhance));
            u16MaskGenTh = pParam->u16MaskGenTh;
            CamOsMemcpy(u16MeanFilterTh, pParam->u16MeanFilterTh, sizeof(u16MeanFilterTh));
            CamOsMemcpy(u16MedianFilterTh, pParam->u16MedianFilterTh, sizeof(u16MedianFilterTh));
            u16BlendTh = pParam->u16BlendTh;
            u8BlendGap = pParam->u8BlendGap;
            pCfg->data[IQ_XNR_DUV_GAP] = u8BlendGap;
            pCfg->data[IQ_XNR_MODE] = mode;
            pCfg->data[IQ_XNR_MOT_Y_TH_INC] = u8MotionEnhance[0];
            IQCFG_U16(*pCfg, IQ_XNR_BLEND) = 256 - strength;
            IQCFG_U16(*pCfg, IQ_XNR_DW_TH_U) = u16MaskGenTh;
            pCfg->data[IQ_XNR_MOT_U_TH_INC] = u8MotionEnhance[1];
            pCfg->data[IQ_XNR_MOT_V_TH_INC] = u8MotionEnhance[1];
            IQCFG_U16(*pCfg, IQ_XNR_DW_TH_V) = u16MaskGenTh;
            IQCFG_U16(*pCfg, IQ_XNR_DW_TH_BND_U) = u16MaskGenTh;
            IQCFG_U16(*pCfg, IQ_XNR_MEAN_YTH) = u16MeanFilterTh[0];
            IQCFG_U16(*pCfg, IQ_XNR_DW_TH_BND_V) = u16MaskGenTh;
            IQCFG_U16(*pCfg, IQ_XNR_DUV_LW) = u16BlendTh;
            IQCFG_U16(*pCfg, IQ_XNR_MEAN_UTH) = u16MeanFilterTh[1];
            IQCFG_U16(*pCfg, IQ_XNR_MEAN_VTH) = u16MeanFilterTh[1];
            IQCFG_U16(*pCfg, IQ_XNR_MED_YTH) = u16MedianFilterTh[0];
            IQCFG_U16(*pCfg, IQ_XNR_MED_UTH) = u16MedianFilterTh[1];
            IQCFG_U16(*pCfg, IQ_XNR_MED_VTH) = u16MedianFilterTh[1];
            pCfg->data[IQ_XNR_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetMXNR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetNr3d(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_Nr3dParam_t *pParam;
    IQ_NR3D_CFG *pCfg;
    MS_U8 blurTh;
    int i;
    int j;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_NR_3D] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_NR3D[i];
            pCfg->data[IQ_NR3D_TNR_STR_Y] = 0;
            pCfg->data[IQ_NR3D_TNR_STR_C] = 0;
            pCfg->data[IQ_NR3D_S2M_LUMA_STR] = 0;
            pCfg->data[IQ_NR3D_S2M_LUMA_STR + 1] = 0;
            pCfg->data[IQ_NR3D_S2M_MOT_STR] = 0;
            pCfg->data[IQ_NR3D_S2M_MOT_STR + 1] = 0;
            pCfg->data[IQ_NR3D_SW_K1] = 0;
            pCfg->data[IQ_NR3D_SW_K2] = 0;
            pCfg->data[IQ_NR3D_SW_K2 + 1] = 0;
            pCfg->data[IQ_NR3D_SW_K1_X] = 0;
            pCfg->data[IQ_NR3D_SW_K2_X] = 0;
            pCfg->data[IQ_NR3D_SW_K2_X + 1] = 0;
            pCfg->data[IQ_NR3D_SW_K3] = 0;
            for (j = 0; j < 16; j++)
            {
                pCfg->data[IQ_NR3D_MOTION_TH_X_BY_PREHIST + j] = 16;
                pCfg->data[IQ_NR3D_MOTION_TH_BY_PREHIST + j] = 16;
                if (j < 5)
                {
                    pCfg->data[IQ_NR3D_MOTION_TH_BY_EDGE + j] = 16;
                    pCfg->data[IQ_NR3D_MOTION_TH_X_BY_EDGE + j] = 16;
                    pCfg->data[IQ_NR3D_MOTION_GAIN_BY_EDGE + j] = 16;
                    pCfg->data[IQ_NR3D_MOTION_GAIN_X_BY_EDGE + j] = 16;
                }
                pCfg->data[IQ_NR3D_MOTION_GAIN_X_BY_PREHIST + j] = 16;
                pCfg->data[IQ_NR3D_MOTION_GAIN_BY_PREHIST + j] = 16;
                pCfg->data[IQ_NR3D_MOTION_TH_BY_NBM + j] = 16;
                pCfg->data[IQ_NR3D_MOTION_GAIN_BY_NBM + j] = 16;
            }
        }
        handle->doIP1st[E_NR3D] = 0;
        return 0;
    }
    if (handle->IQAPI20.NR3D.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_NR3D[i];
            pParam = handle->IQAPI20.NR3D.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.NR3D.stAuto.stParaAPI[i] : &handle->IQAPI20.NR3D.stManual.stParaAPI;
            pCfg->data[IQ_NR3D_TNR_STR_Y] = pParam->u8TfStrY;
            pCfg->data[IQ_NR3D_TNR_STR_C] = pParam->u8TfStrC;
            pCfg->data[IQ_NR3D_SW_K1] = pParam->u8MdThd;
            pCfg->data[IQ_NR3D_SW_K1_X] = pParam->u8MdThd;
            pCfg->data[IQ_NR3D_MOTION_SFT] = pParam->u8MdSft;
            IQCFG_U16(*pCfg, IQ_NR3D_SW_K2) = pParam->u16MdGain;
            IQCFG_U16(*pCfg, IQ_NR3D_SW_K2_X) = pParam->u16MotEdgeRefineStr + pParam->u16MdGain;
            pCfg->data[IQ_NR3D_SW_K3] = pParam->u8StillAreaEnhance;
            CamOsMemcpy(handle->ne0.cal_motion_th[i], pParam->u8MdThdByY, sizeof(pParam->u8MdThdByY));
            CamOsMemcpy(handle->ne0.cal_motion_gain[i], pParam->u8MdGainByY, sizeof(pParam->u8MdGainByY));
            CamOsMemcpy(&pCfg->data[IQ_NR3D_MOTION_TH_BY_PREHIST], pParam->u8MdThdByMot, sizeof(pParam->u8MdThdByMot));
            CamOsMemcpy(&pCfg->data[IQ_NR3D_MOTION_TH_X_BY_PREHIST], pParam->u8MdThdByMot, sizeof(pParam->u8MdThdByMot));
            CamOsMemcpy(&pCfg->data[IQ_NR3D_MOTION_TH_BY_NBM], pParam->u8MdThdByNbrMot, sizeof(pParam->u8MdThdByNbrMot));
            CamOsMemcpy(&pCfg->data[IQ_NR3D_MOTION_TH_BY_EDGE], pParam->u8MdThdByEdge, sizeof(pParam->u8MdThdByEdge));
            for (j = 0; j < 16; j++)
            {
                pCfg->data[IQ_NR3D_MOTION_GAIN_BY_PREHIST + j] = 48 - pParam->u8MdGainByMot[j];
                pCfg->data[IQ_NR3D_MOTION_GAIN_X_BY_PREHIST + j] = 48 - pParam->u8MdGainByMot[j];
                pCfg->data[IQ_NR3D_MOTION_GAIN_BY_NBM + j] = 48 - pParam->u8MdGainByNbrMot[j];
            }
            for (j = 0; j < 5; j++)
            {
                pCfg->data[IQ_NR3D_MOTION_GAIN_BY_EDGE + j] = 48 - pParam->u8MdGainByEdge[j];
            }
            if (handle->IQAPI20.NR3D.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                CamOsMemcpy(&pCfg->data[IQ_NR3D_MOTION_TH_X_BY_EDGE], pParam->u8MdThdByEdge, sizeof(pParam->u8MdThdByEdge));
                for (j = 0; j < 5; j++)
                {
                    pCfg->data[IQ_NR3D_MOTION_GAIN_X_BY_EDGE + j] = 48 - pParam->u8MdGainByEdge[j];
                }
            }
            CamOsMemcpy(&pCfg->data[IQ_NR3D_HISTW_LUT_M2S], pParam->u16M2SLut, sizeof(pParam->u16M2SLut));
            IQCFG_U16(*pCfg, IQ_NR3D_S2M_LUMA_TH) = pParam->u8S2MLumaTh;
            pCfg->data[IQ_NR3D_S2M_LUMA_STEP] = pParam->u8S2MLumaStep;
            pCfg->data[IQ_NR3D_S2M_LUMA_STR] = pParam->u8S2MLumaStr0;
            pCfg->data[IQ_NR3D_S2M_LUMA_STR + 1] = pParam->u8S2MLumaStr1;
            IQCFG_U16(*pCfg, IQ_NR3D_S2M_MOT_TH) = pParam->u16S2MMotTh;
            pCfg->data[IQ_NR3D_S2M_MOT_STEP] = pParam->u8S2MMotStep;
            pCfg->data[IQ_NR3D_S2M_MOT_STR] = pParam->u8S2MMotStr0;
            pCfg->data[IQ_NR3D_S2M_MOT_STR + 1] = pParam->u8S2MMotStr1;
            CamOsMemcpy(&pCfg->data[IQ_NR3D_HIST_UPDATE_PERIOD_M2S], pParam->u8M2SHistDelayByDiff, sizeof(pParam->u8M2SHistDelayByDiff));
            for (j = 0; j < 15; j++)
            {
                pCfg->data[IQ_NR3D_MOT_LUT + j] = pParam->u8TfLut[14 - j];
            }
            CamOsMemcpy(&pCfg->data[IQ_NR3D_TNR_EE_BLENDING_W], pParam->u8MotShpBlendLut, sizeof(pParam->u8MotShpBlendLut));
            pCfg->data[IQ_NR3D_MD_SENSITIVITY] = pParam->u8MdSensitivity;
            blurTh = 63 - pParam->u8PreFilterTh;
            for (j = 0; j < 3; j++)
            {
                pCfg->data[IQ_NR3D_DIFFBLUR_ADAP_TH + j] = blurTh;
                pCfg->data[IQ_NR3D_SAD_MERGE_TH + j] = pParam->u8WinBlendTh;
                pCfg->data[IQ_NR3D_SAD_MERGE_TH1 + j] = pParam->u8WinBlendTh << 1;
                pCfg->data[IQ_NR3D_SAD_MERGE_GAIN + j] = pParam->u8WinBlendGain;
                pCfg->data[IQ_NR3D_SAD_MERGE_GAIN1 + j] = pParam->u8WinBlendGain;
            }
            pCfg->data[IQ_NR3D_TNR_DBG] = handle->IQAPI20.NR3D.bDbgEn;
            pCfg->data[IQ_NR3D_EN] = 1;
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_NR3D, handle->iq.IQ_NR3D, sizeof(handle->iq_api20.IQ_NR3D));
    }
    return 0;
}

MS_S32 IQ_API_SetNr3dEx(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetNr3dP1(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

static void _IQ_API_CcmRowSum(MI_U16 ccm[12])
{
    MI_U16 coeff;
    MI_U16 sum = 0;
    int i;

    for (i = 0; i < 12; i++)
    {
        if (i % 4 == 3)
        {
            ccm[i] = sum;
            sum = 0;
        }
        else
        {
            coeff = ccm[i];
            if (coeff > 0xfff)
            {
                coeff += 0xe000;
            }
            sum += coeff;
        }
    }
}

static void _IQ_API_CcmSum(MI_ISP_IQ_RgbMatrixType_t *pCcm)
{
    int i;

    for (i = 0; i < 16; i++)
    {
        _IQ_API_CcmRowSum(pCcm->stAuto.stParaAPI[i].u16CCM);
    }
    _IQ_API_CcmRowSum(pCcm->stManual.u16CCM);
}

MS_S32 IQ_API_SetCcm(iq_handle_t *handle, MS_U8 isoind)
{
    int i;
    int j;
    MI_U8 ccmSat;
    MS_U16 ccm;
    MS_U16 ucm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    IQ_CCM_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_CCM] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_CCM[i].data[IQ_CCM_EN] = 0;
        }
    }
    else
    {
        if (handle->IQAPI20.CCM.bEnable == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                pCfg = &handle->iq_api20.IQ_CCM[i];
                if (handle->IQAPI20.CCM.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    for (j = 0; j < 9; j++)
                    {
                        if (handle->IQAPI20.CCM.stAuto.bISOActEn == E_SS_IQ_TRUE && handle->iq_info3a.IQ_ParaMode == E_IQ_PMOD_NIG)
                        {
                            ccm = ucm[j];
                        }
                        else
                        {
                            ccm = handle->IQAPI20.CCM.stAuto.stParaAPI[i].u16CCM[j + j / 3];
                        }
                        IQCFG_U16(*pCfg, IQ_CCM_COEFF + j * 2) = ccm;
                    }
                    IQCFG_U16(*pCfg, IQ_CCM_CCT_THR + i * 2) = handle->IQAPI20.CCM.stAuto.stParaAPI[i].u16CCTthr;
                    ccmSat = handle->IQAPI20.CCM.stAuto.stParaAPI[i].u8CCMSat;
                }
                else
                {
                    for (j = 0; j < 9; j++)
                    {
                        IQCFG_U16(*pCfg, IQ_CCM_COEFF + j * 2) = handle->IQAPI20.CCM.stManual.u16CCM[j + j / 3];
                    }
                    ccmSat = handle->IQAPI20.CCM.stManual.u8CCMSat;
                }
                handle->iq_api20.IQ_CCM_CCMSat[i] = ccmSat;
                pCfg->data[IQ_CCM_EN] = 1;
                pCfg->data[IQ_CCM_SAT_GAIN] = 0;
                pCfg->data[IQ_CCM_SAT_GAIN + 1] = 1;
            }
        }
        _IQ_API_CcmSum(&handle->IQAPI20.CCM);
    }
    return 0;
}

MS_S32 IQ_API_SetColorToGray(iq_handle_t *handle, MS_U8 isoind)
{
    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_CTG] != 1 && handle->IQAPI20.CTG.bEnable == E_SS_IQ_TRUE)
    {
        handle->IQAPI20.CTG_Flag.uColorToGray = 1;
        return 0;
    }
    handle->IQAPI20.CTG_Flag.uColorToGray = 0;
    return 0;
}

MS_S32 IQ_API_SetYcuvm10(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U32 tempSat = 32;
    MS_U32 tempHue = 50;
    MS_S16 level;
    MS_S16 matCos;
    MS_S16 matSin;
    MS_S16 gain00;
    MS_S16 gain01;
    MS_S16 gain10;
    MS_S16 gCOSTbl[91] = {
        32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 31, 31, 31, 31, 31, 31, 31, 30, 30, 30, 30, 30, 29, 29, 29, 29, 29, 28, 28, 28,
        27, 27, 27, 27, 26, 26, 26, 25, 25, 25, 24, 24, 23, 23, 23, 22, 22, 21, 21, 21, 20, 20, 19, 19, 18, 18, 17, 17, 16, 16, 16,
        15, 15, 14, 14, 13, 13, 12, 11, 11, 10, 10, 9, 9, 8, 8, 7, 7, 6, 6, 5, 4, 4, 3, 3, 2, 2, 1, 1, 0,
    };

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SAT] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_YCUVM10[i].data[IQ_UVM10_M] = 32;
            handle->iq_api20.IQ_YCUVM10[i].data[IQ_UVM10_M + 1] = 0;
            handle->iq_api20.IQ_YCUVM10[i].data[IQ_UVM10_M + 2] = 0;
            handle->iq_api20.IQ_YCUVM10[i].data[IQ_UVM10_M + 3] = 32;
        }
        return 0;
    }
    if (handle->IQAPI20.SAT.bEnable != E_SS_IQ_TRUE && handle->IQAPI20.HUE.bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    for (i = 0; i < 16; i++)
    {
        if (handle->IQAPI20.SAT.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            tempSat = handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatAllStr;
        }
        else
        {
            tempSat = handle->IQAPI20.SAT.stManual.stParaAPI.u8SatAllStr;
        }
        if (handle->IQAPI20.HUE.bEnable == E_SS_IQ_TRUE)
        {
            if (handle->IQAPI20.HUE.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                tempHue = handle->IQAPI20.HUE.stAuto.stParaAPI[i].u32Lev;
            }
            else
            {
                tempHue = handle->IQAPI20.HUE.stManual.stParaAPI.u32Lev;
            }
        }
        level = IQ_CLIP(((MS_S16)tempHue - 50) * 2, -100, 100);
        if (level >= 0 && level <= 90)
        {
            matCos = gCOSTbl[level];
            matSin = gCOSTbl[90 - level];
        }
        else if (level > 90 && level <= 180)
        {
            matCos = -gCOSTbl[180 - level];
            matSin = gCOSTbl[level - 90];
        }
        else if (level >= -90 && level < 0)
        {
            matCos = gCOSTbl[-level];
            matSin = -gCOSTbl[90 + level];
        }
        else
        {
            matCos = -gCOSTbl[180 + level];
            matSin = -gCOSTbl[-90 - level];
        }
        gain00 = (MS_S16)tempSat * matCos / 32;
        gain01 = -((MS_S16)tempSat * matSin) / 32;
        gain10 = (MS_S16)tempSat * matSin / 32;
        gain00 = gain00 < 0 ? 128 - gain00 : gain00;
        gain01 = gain01 < 0 ? 128 - gain01 : gain01;
        gain10 = gain10 < 0 ? 128 - gain10 : gain10;
        handle->iq_api20.IQ_YCUVM10[i].data[IQ_YC10_EN] = 1;
        handle->iq_api20.IQ_YCUVM10[i].data[IQ_UVM10_M] = gain00;
        handle->iq_api20.IQ_YCUVM10[i].data[IQ_UVM10_M + 1] = gain01;
        handle->iq_api20.IQ_YCUVM10[i].data[IQ_UVM10_M + 2] = gain10;
        handle->iq_api20.IQ_YCUVM10[i].data[IQ_UVM10_M + 3] = gain00;
    }
    return 0;
}

static MS_BOOL _IQ_API_IsSatSftValid(MI_ISP_IQ_SaturationParam_t *pParam)
{
    MS_U16 rangeY = 0;
    MS_U16 rangeS = 0;
    int i;

    for (i = 0; i < 5; i++)
    {
        rangeY += IQ_UTILITY_Exp(2, pParam->u8SatByYSFTAdv[i]);
        rangeS += IQ_UTILITY_Exp(2, pParam->u8SatBySSFTAdv[i]);
        if (i == 3 && (rangeY > 255 || rangeS > 255))
        {
            return 0;
        }
    }
    return rangeY >= 256 && rangeS >= 256;
}

MS_S32 IQ_API_SetAdjuv(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_SaturationParam_t *pParam;
    IQ_ADJUV_CFG *pCfg;
    MS_U8 satCoringLUT[6];
    int i;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SAT] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_ADJUV[i].data[IQ_ADJUV_UV_BY_Y_EN] = 0;
            handle->iq_api20.IQ_ADJUV[i].data[IQ_ADJUV_UV_BY_S_OPT] = 0;
        }
    }
    else if (handle->IQAPI20.SAT.bEnable == E_SS_IQ_TRUE)
    {
        if (!_IQ_API_IsSatSftValid(&handle->IQAPI20.SAT.stManual.stParaAPI))
        {
            return 256;
        }
        for (i = 0; i < 16; i++)
        {
            if (!_IQ_API_IsSatSftValid(&handle->IQAPI20.SAT.stAuto.stParaAPI[i]))
            {
                return 256;
            }
        }
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_ADJUV[i];
            pParam = handle->IQAPI20.SAT.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.SAT.stAuto.stParaAPI[i] : &handle->IQAPI20.SAT.stManual.stParaAPI;
            CamOsMemset(satCoringLUT, pParam->u8SatCoring, sizeof(satCoringLUT));
            CamOsMemcpy(&pCfg->data[IQ_ADJUV_UV_BY_Y_SFT_X], pParam->u8SatByYSFTAdv, sizeof(pParam->u8SatByYSFTAdv));
            CamOsMemcpy(&pCfg->data[IQ_ADJUV_U_BY_Y_TBL_Y], pParam->u8SatByYLUTAdv, sizeof(pParam->u8SatByYLUTAdv));
            CamOsMemcpy(&pCfg->data[IQ_ADJUV_V_BY_Y_TBL_Y], pParam->u8SatByYLUTAdv, sizeof(pParam->u8SatByYLUTAdv));
            CamOsMemcpy(&pCfg->data[IQ_ADJUV_UV_BY_UV_SFT_X], pParam->u8SatBySSFTAdv, sizeof(pParam->u8SatBySSFTAdv));
            CamOsMemcpy(&pCfg->data[IQ_ADJUV_U_BY_UV_TBL_Y], pParam->u8SatBySLUTAdv, sizeof(pParam->u8SatBySLUTAdv));
            CamOsMemcpy(&pCfg->data[IQ_ADJUV_V_BY_UV_TBL_Y], pParam->u8SatBySLUTAdv, sizeof(pParam->u8SatBySLUTAdv));
            CamOsMemcpy(&pCfg->data[IQ_ADJUV_CORING_UV_BY_UV], satCoringLUT, sizeof(satCoringLUT));
            pCfg->data[IQ_ADJUV_UV_BY_Y_EN] = 1;
            pCfg->data[IQ_ADJUV_UV_BY_S_OPT] = 1;
        }
    }
    return 0;
}

static MS_U16 _IQ_API_ObcGain(MS_U16 ofst)
{
    int range = 0xffff - ofst;

    range = IQ_MAX(range, 1);
    return (0xffff * 0x400 + range - 1) / range;
}

MS_S32 IQ_API_SetDobc(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_DobcParam_t *pParam;
    int i;
    MS_U16 obOfstGR;
    MS_U16 obOfstGB;
    MS_U16 obOfstB;
    MS_U16 obOfstR;
    IQMode_e nMode;
    MS_U8 u8ValByYRSft[7];
    MS_U8 u8ValByYGSft[7];
    MS_U8 u8ValByYBSft[7];
    MS_U16 u16ValByYR[8];
    MS_U16 u16ValByYG[8];
    MS_U16 u16ValByYB[8];
    int j;
    IQ_DOBC_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DOBC] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_DOBC[i].data[IQ_DOBC_EN] = 0;
        }
    }
    else if (handle->IQAPI20.DOBC.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_DOBC[i];
            pParam = handle->IQAPI20.DOBC.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.DOBC.stAuto.stParaAPI[i] : &handle->IQAPI20.DOBC.stManual.stParaAPI;
            obOfstR = pParam->u16ValR;
            obOfstGR = pParam->u16ValGr;
            obOfstGB = pParam->u16ValGb;
            obOfstB = pParam->u16ValB;
            CamOsMemcpy(u16ValByYR, pParam->u16ValByYR, sizeof(u16ValByYR));
            CamOsMemcpy(u16ValByYG, pParam->u16ValByYG, sizeof(u16ValByYG));
            CamOsMemcpy(u16ValByYB, pParam->u16ValByYB, sizeof(u16ValByYB));
            CamOsMemcpy(u8ValByYRSft, pParam->u8ValByYRSft, sizeof(u8ValByYRSft));
            CamOsMemcpy(u8ValByYGSft, pParam->u8ValByYGSft, sizeof(u8ValByYGSft));
            CamOsMemcpy(u8ValByYBSft, pParam->u8ValByYBSft, sizeof(u8ValByYBSft));
            IQCFG_U16(*pCfg, IQ_DOBC_R_OFST) = obOfstR;
            IQCFG_U16(*pCfg, IQ_DOBC_GR_OFST) = obOfstGR;
            IQCFG_U16(*pCfg, IQ_DOBC_GB_OFST) = obOfstGB;
            IQCFG_U16(*pCfg, IQ_DOBC_B_OFST) = obOfstB;
            nMode = handle->IqInput->nMode;
            if (pParam->bValByYEn == E_SS_IQ_TRUE && nMode != IQ_MODE_HDR && nMode != IQ_MODE_AIHDR && handle->IqInput->nAibnrMode != 1)
            {
                obOfstR = u16ValByYR[7];
                obOfstGR = u16ValByYG[7];
                obOfstGB = u16ValByYG[7];
                obOfstB = u16ValByYB[7];
            }
            IQCFG_U16(*pCfg, IQ_DOBC_R_GAIN) = _IQ_API_ObcGain(obOfstR);
            IQCFG_U16(*pCfg, IQ_DOBC_GR_GAIN) = _IQ_API_ObcGain(obOfstGR);
            IQCFG_U16(*pCfg, IQ_DOBC_GB_GAIN) = _IQ_API_ObcGain(obOfstGB);
            IQCFG_U16(*pCfg, IQ_DOBC_B_GAIN) = _IQ_API_ObcGain(obOfstB);
            for (j = 0; j < 8; j++)
            {
                IQCFG_U32(*pCfg, IQ_DOBC_LUMA_OFST_R + j * 4) = (u32)u16ValByYR[j] << 4;
                IQCFG_U32(*pCfg, IQ_DOBC_LUMA_OFST_G + j * 4) = (u32)u16ValByYG[j] << 4;
                IQCFG_U32(*pCfg, IQ_DOBC_LUMA_OFST_B + j * 4) = (u32)u16ValByYB[j] << 4;
            }
            CamOsMemcpy(&pCfg->data[IQ_DOBC_LUMA_STEP_R], u8ValByYRSft, sizeof(u8ValByYRSft));
            CamOsMemcpy(&pCfg->data[IQ_DOBC_LUMA_STEP_G], u8ValByYGSft, sizeof(u8ValByYGSft));
            CamOsMemcpy(&pCfg->data[IQ_DOBC_LUMA_STEP_B], u8ValByYBSft, sizeof(u8ValByYBSft));
            pCfg->data[IQ_DOBC_BY_LUMA_EN] = pParam->bValByYEn;
            pCfg->data[IQ_DOBC_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetObcP1(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_ObcParam_t *pParam;
    int i;
    IQ_OBC_P1_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_OBC_P1] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_OBC_P1[i].data[IQ_OBC_P1_EN] = 0;
        }
    }
    else if (handle->IQAPI20.OBC_P1.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_OBC_P1[i];
            pParam = handle->IQAPI20.OBC_P1.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.OBC_P1.stAuto.stParaAPI[i] : &handle->IQAPI20.OBC_P1.stManual.stParaAPI;
            IQCFG_U16(*pCfg, IQ_OBC_P1_R_OFST) = pParam->u16ValR;
            IQCFG_U16(*pCfg, IQ_OBC_P1_GR_OFST) = pParam->u16ValGr;
            IQCFG_U16(*pCfg, IQ_OBC_P1_GB_OFST) = pParam->u16ValGb;
            IQCFG_U16(*pCfg, IQ_OBC_P1_B_OFST) = pParam->u16ValB;
            IQCFG_U16(*pCfg, IQ_OBC_P1_R_GAIN) = _IQ_API_ObcGain(pParam->u16ValR);
            IQCFG_U16(*pCfg, IQ_OBC_P1_GR_GAIN) = _IQ_API_ObcGain(pParam->u16ValGr);
            IQCFG_U16(*pCfg, IQ_OBC_P1_GB_GAIN) = _IQ_API_ObcGain(pParam->u16ValGb);
            IQCFG_U16(*pCfg, IQ_OBC_P1_B_GAIN) = _IQ_API_ObcGain(pParam->u16ValB);
            pCfg->data[IQ_OBC_P1_EN] = 1;
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_OBC_P1, handle->iq.IQ_OBC_P1, sizeof(handle->iq_api20.IQ_OBC_P1));
    }
    return 0;
}

MS_S32 IQ_API_SetObcP2(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetAibnr(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_AiBnrParam_t *pParam;
    MI_U8 dbgMode;
    int i;
    IQ_AIBNR_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_AIBNR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_AIBNR[i].data[IQ_AIBNR_ANF_EN] = 0;
        }
    }
    else if (handle->IQAPI20.AIBNR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_AIBNR[i];
            pParam = handle->IQAPI20.AIBNR.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.AIBNR.stAuto.stParaAPI[i] : &handle->IQAPI20.AIBNR.stManual.stParaAPI;
            pCfg->data[IQ_AIBNR_ANF_SRC_AC_MF_SUB_HF_W] = pParam->u8SrcNoiseLevel;
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_SRC_AC_GAIN], pParam->u8SrcDetailByMot, sizeof(pParam->u8SrcDetailByMot));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_SRC_AC_GAIN_BY_Y], pParam->u8SrcDetailByY, sizeof(pParam->u8SrcDetailByY));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_SRC_AC_GAIN_BY_EDGE], pParam->u8SrcDetailByEdge, sizeof(pParam->u8SrcDetailByEdge));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_SRC_AC_FREQ_BY_M], pParam->u8SrcFreqByMot, sizeof(pParam->u8SrcFreqByMot));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_SRC_AC_FREQ_BY_EDGE], pParam->u8SrcFreqByEdge, sizeof(pParam->u8SrcFreqByEdge));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_DC_W], pParam->u8BlendSrcByMot, sizeof(pParam->u8BlendSrcByMot));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_DC_W_BY_Y], pParam->u8BlendSrcByY, sizeof(pParam->u8BlendSrcByY));
            pCfg->data[IQ_AIBNR_ANF_EN] = 1;
        }
        dbgMode = handle->IQAPI20.AIBNR.u8DbgMode;
        if (handle->uAIBNRDbg != dbgMode)
        {
            handle->bIsRetrigger = 1;
            handle->uAIBNRDbg = dbgMode;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetAibnrEx(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_AiBnrExParam_t *pParam;
    int i;
    IQ_AIBNR_CFG *pCfg;
    IQ_AIBNR_CFG *pIq;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_AIBNR] == 1 || handle->IQAPI20.AIBNR.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 255)
        {
            IQ_API_SetAll(handle, E_API20_AIBNR, 255);
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_AIBNR, handle->iq.IQ_AIBNR, sizeof(handle->iq_api20.IQ_AIBNR));
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_AIBNR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_AIBNR[i].data[IQ_AIBNR_ANF_EN] = 0;
        }
    }
    else if (handle->IQAPI20.AIBNR_EX.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_AIBNR[i];
            pParam = handle->IQAPI20.AIBNR_EX.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.AIBNR_EX.stAuto.stParaAPI[i] : &handle->IQAPI20.AIBNR_EX.stManual.stParaAPI;
            pCfg->data[IQ_AIBNR_ANF_AI_AC_MF_SUB_HF_W] = pParam->u8AiNoiseLevel;
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN], pParam->u8AiDetailByMot, sizeof(pParam->u8AiDetailByMot));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN_BY_Y], pParam->u8AiDetailByY, sizeof(pParam->u8AiDetailByY));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN_BY_EDGE], pParam->u8AiDetailByEdge, sizeof(pParam->u8AiDetailByEdge));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_FREQ_BY_M], pParam->u8AiFreqByMot, sizeof(pParam->u8AiFreqByMot));
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_FREQ_BY_EDGE], pParam->u8AiFreqByEdge, sizeof(pParam->u8AiFreqByEdge));
            pCfg->data[IQ_AIBNR_ANF_EN] = 1;
        }
    }
    else
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_AIBNR[i];
            pIq = &handle->iq.IQ_AIBNR[i];
            pCfg->data[IQ_AIBNR_ANF_AI_AC_MF_SUB_HF_W] = pIq->data[IQ_AIBNR_ANF_AI_AC_MF_SUB_HF_W];
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN], &pIq->data[IQ_AIBNR_ANF_AI_AC_GAIN], 16);
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN_BY_Y], &pIq->data[IQ_AIBNR_ANF_AI_AC_GAIN_BY_Y], 8);
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN_BY_EDGE], &pIq->data[IQ_AIBNR_ANF_AI_AC_GAIN_BY_EDGE], 8);
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_FREQ_BY_M], &pIq->data[IQ_AIBNR_ANF_AI_AC_FREQ_BY_M], 16);
            CamOsMemcpy(&pCfg->data[IQ_AIBNR_ANF_AI_AC_FREQ_BY_EDGE], &pIq->data[IQ_AIBNR_ANF_AI_AC_FREQ_BY_EDGE], 8);
        }
    }
    return 0;
}

MS_S32 IQ_API_SetGe(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_CrosstalkParam_t *pParam;
    int i;
    IQ_ANTICT_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_CR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_ANTICT[i].data[IQ_ANTICT_EN] = 0;
        }
    }
    else if (handle->IQAPI20.CR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_ANTICT[i];
            pParam = handle->IQAPI20.CR.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.CR.stAuto.stParaAPI[i] : &handle->IQAPI20.CR.stManual.stParaAPI;
            pCfg->data[IQ_ANTICT_SFT] = 31 - pParam->u8Strength;
            CamOsMemcpy(&pCfg->data[IQ_ANTICT_Y_LUT], pParam->u8StrengthByY, sizeof(pParam->u8StrengthByY));
            pCfg->data[IQ_ANTICT_TH] = pParam->u8Threshold;
            IQCFG_U16(*pCfg, IQ_ANTICT_TH_OFFSET) = pParam->u16Offset;
            pCfg->data[IQ_ANTICT_VAR_TH] = pParam->u8VarThreshold;
            pCfg->data[IQ_ANTICT_VAR_SFT] = ~pParam->u8VarStrength;
            IQCFG_U16(*pCfg, IQ_ANTICT_VAR_TH_OFFSET) = handle->IQAPI20.CR.stManual.stParaAPI.u16VarOffset;
            pCfg->data[IQ_ANTICT_SMO_STR_BASE] = pParam->u8SmoBase + 3;
            CamOsMemcpy(&pCfg->data[IQ_ANTICT_SMO_STR_LUT], pParam->u8SmoStrength, sizeof(pParam->u8SmoStrength));
            pCfg->data[IQ_ANTICT_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetSpikenr(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_NrDespikeParam_t *pParam;
    int i;
    MS_U8 u8BlendRatio;
    MS_U16 u16EdgeGain;
    MS_U8 u8NrSlope;
    MS_U8 u8NrLowerBound;
    MI_U8 dbgMode;
    MS_U8 u8StrengthByY[15];
    MS_U8 u8StrengthByEdge[16];
    MS_U16 u16EdgeThByY[12];
    MS_U16 u16NrThByY[12];
    int j;
    IQ_SPIKENR_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_NR_DESPIKE] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_SPIKENR[i].data[IQ_SPIKENR_EN] = 0;
        }
    }
    else if (handle->IQAPI20.NRDeSpike.bEnable == E_SS_IQ_TRUE)
    {
        dbgMode = handle->IQAPI20.NRDeSpike.u8DbgMode;
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_SPIKENR[i];
            pParam = handle->IQAPI20.NRDeSpike.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i] : &handle->IQAPI20.NRDeSpike.stManual.stParaAPI;
            u8BlendRatio = pParam->u8BlendRatio;
            CamOsMemcpy(u16EdgeThByY, pParam->u16EdgeThByY, sizeof(u16EdgeThByY));
            u16EdgeGain = pParam->u16EdgeGain;
            CamOsMemcpy(u8StrengthByEdge, pParam->u8StrengthByEdge, sizeof(u8StrengthByEdge));
            u8NrSlope = pParam->u8NrSlope;
            u8NrLowerBound = pParam->u8NrLowerBound;
            CamOsMemcpy(u16NrThByY, pParam->u16NrThByY, sizeof(u16NrThByY));
            CamOsMemcpy(u8StrengthByY, pParam->u8StrengthByY, sizeof(u8StrengthByY));
            pCfg->data[IQ_SPIKENR_NR_COEF] = u8BlendRatio;
            CamOsMemcpy(&pCfg->data[IQ_SPIKENR_EDGE_TH], u16EdgeThByY, sizeof(u16EdgeThByY));
            for (j = 0; j < 12; j++)
            {
                IQCFG_U16(*pCfg, IQ_SPIKENR_EDGE_GN + j * 2) = u16EdgeGain;
            }
            CamOsMemcpy(&pCfg->data[IQ_SPIKENR_EDGE_STR], u8StrengthByEdge, sizeof(u8StrengthByEdge));
            pCfg->data[IQ_SPIKENR_NR_STEP] = u8NrSlope;
            pCfg->data[IQ_SPIKENR_NR_STR_LB] = u8NrLowerBound;
            CamOsMemcpy(&pCfg->data[IQ_SPIKENR_NR_TH], u16NrThByY, sizeof(u16NrThByY));
            CamOsMemcpy(&pCfg->data[IQ_SPIKENR_Y_LUT], u8StrengthByY, sizeof(u8StrengthByY));
            pCfg->data[IQ_SPIKENR_EN] = 1;
            pCfg->data[IQ_SPIKENR_DBG_SEL] = dbgMode;
        }
    }
    return 0;
}

static void _IQ_API_DeringShift(MS_U16 u16DerShiftByY[9], const MS_U8 *deringSftX)
{
    MS_U32 shift = 0;
    int i;

    CamOsMemset(u16DerShiftByY, 0, 9 * sizeof(u16DerShiftByY[0]));
    for (i = 1; i < 9; i++)
    {
        shift += 1 << IQ_MIN(deringSftX[i - 1], 15);
        shift = IQ_MIN(shift, 0xffff);
        u16DerShiftByY[i] = shift;
    }
}

MS_S32 IQ_API_SetYee(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_SharpnessParam_t *pParam;
    int i;
    MS_U16 u16DerShiftByY[9];
    int j;
    IQ_YEE_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SHP] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_YEE[i].data[IQ_YEE_EN] = 0;
        }
    }
    else if (handle->IQAPI20.SHP.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_YEE[i];
            pParam = handle->IQAPI20.SHP.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.SHP.stAuto.stParaAPI[i] : &handle->IQAPI20.SHP.stManual.stParaAPI;
            pCfg->data[IQ_YEE_EE_BRANCH_STR] = pParam->u8BranchStrength;
            IQCFG_U16(*pCfg, IQ_YEE_EDGE_GAIN) = pParam->u16EdgeGain;
            pCfg->data[IQ_YEE_H_ALL_GAIN] = pParam->u8SharpnessUD[0];
            pCfg->data[IQ_YEE_M_ALL_GAIN] = pParam->u8SharpnessUD[1];
            pCfg->data[IQ_YEE_ML_ALL_GAIN] = pParam->u8SharpnessUD[2];
            pCfg->data[IQ_YEE_H_DIR_GAIN] = pParam->u8SharpnessD[0];
            pCfg->data[IQ_YEE_M_DIR_GAIN] = pParam->u8SharpnessD[1];
            pCfg->data[IQ_YEE_ML_DIR_GAIN] = pParam->u8SharpnessD[2];
            pCfg->data[IQ_YEE_DA_STATE_GAIN] = pParam->u8StateByGain[0];
            pCfg->data[IQ_YEE_DA_STATE_COR] = pParam->u8StateByOffset[0];
            pCfg->data[IQ_YEE_FREQ_STATE_GAIN] = pParam->u8StateByGain[1];
            pCfg->data[IQ_YEE_FREQ_STATE_COR] = pParam->u8StateByOffset[1];
            CamOsMemcpy(&pCfg->data[IQ_YEE_STDV_Y], pParam->u8StdvByY, sizeof(pParam->u8StdvByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE_STDV_GAIN_MOT], pParam->u8StdvByMot, sizeof(pParam->u8StdvByMot));
            IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_ALL_S) = pParam->u16UDWeiByState[0];
            IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_ALL_S + 2) = pParam->u16UDWeiByState[1];
            IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_ALL_M) = pParam->u16UDWeiByState[2];
            IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_ALL_M + 2) = pParam->u16UDWeiByState[3];
            IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_DIR_S) = pParam->u16DWeiByState[0];
            IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_DIR_S + 2) = pParam->u16DWeiByState[1];
            IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_DIR_M) = pParam->u16DWeiByState[2];
            IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_DIR_M + 2) = pParam->u16DWeiByState[3];
            CamOsMemcpy(&pCfg->data[IQ_YEE_FREQ_WEI_MOT_ALL], pParam->u16UDWeiByMot, sizeof(pParam->u16UDWeiByMot));
            CamOsMemcpy(&pCfg->data[IQ_YEE_FREQ_WEI_MOT_DIR], pParam->u16DWeiByMot, sizeof(pParam->u16DWeiByMot));
            CamOsMemcpy(&pCfg->data[IQ_YEE_STDV_GAIN_A], pParam->u8UDGainByStd, sizeof(pParam->u8UDGainByStd));
            CamOsMemcpy(&pCfg->data[IQ_YEE_STDV_GAIN_D], pParam->u8DGainByStd, sizeof(pParam->u8DGainByStd));
            CamOsMemcpy(&pCfg->data[IQ_YEE_ETC_P_A], pParam->u16UDEdgeKillLutUp, sizeof(pParam->u16UDEdgeKillLutUp));
            CamOsMemcpy(&pCfg->data[IQ_YEE_ETC_P_D], pParam->u16DEdgeKillLutUp, sizeof(pParam->u16DEdgeKillLutUp));
            CamOsMemcpy(&pCfg->data[IQ_YEE_LABELE_WEI_STR], pParam->u16DRatioByState, sizeof(pParam->u16DRatioByState));
            for (j = 0; j < 7; j++)
            {
                IQCFG_U16(*pCfg, IQ_YEE_ETC_N_A + j * 2) = -pParam->u16UDEdgeKillLutDown[j];
                IQCFG_U16(*pCfg, IQ_YEE_ETC_N_D + j * 2) = -pParam->u16DEdgeKillLutDown[j];
            }
            CamOsMemcpy(&pCfg->data[IQ_YEE_EE_STDV_GAIN], pParam->u8GainByStd, sizeof(pParam->u8GainByStd));
            CamOsMemcpy(&pCfg->data[IQ_YEE_EE_STDV_GAIN_SFT_X], pParam->u8GainByStdSft, sizeof(pParam->u8GainByStdSft));
            CamOsMemcpy(&pCfg->data[IQ_YEE_COR_P], pParam->u8CorByY, sizeof(pParam->u8CorByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE_COR_N], pParam->u8CorByY, sizeof(pParam->u8CorByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE_SCALE_P], pParam->u8SclByY, sizeof(pParam->u8SclByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE_SCALE_N], pParam->u8SclByY, sizeof(pParam->u8SclByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE_GAIN_BYMOT], pParam->u8GainByMot, sizeof(pParam->u8GainByMot));
            for (j = 0; j < 9; j++)
            {
                pCfg->data[IQ_YEE_MOT_GAIN_WEI + j] = ~pParam->u8MotGainByY[j];
            }
            pCfg->data[IQ_YEE_DERING_YMIN_IDX] = pParam->u8DerRmNRCnt[0];
            pCfg->data[IQ_YEE_DERING_YMAX_IDX] = pParam->u8DerRmNRCnt[1];
            _IQ_API_DeringShift(u16DerShiftByY, handle->IQAPI20.SHP.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->iq.IQ_YEE[i].data[IQ_YEE_DERING_SFT_X] : &handle->iq_sub.IQ_YEE.data[IQ_YEE_DERING_SFT_X]);
            CamOsMemcpy(&pCfg->data[IQ_YEE_DERING_PGAIN], pParam->u8DerOverShootGain, sizeof(pParam->u8DerOverShootGain));
            CamOsMemcpy(&pCfg->data[IQ_YEE_DERING_NGAIN], pParam->u8DerUnderShootGain, sizeof(pParam->u8DerUnderShootGain));
            CamOsMemcpy(&pCfg->data[IQ_YEE_DERING_MOT], pParam->u8DerGainByMot, sizeof(pParam->u8DerGainByMot));
            for (j = 0; j < 9; j++)
            {
                IQCFG_U16(*pCfg, IQ_YEE_DERING_UB + j * 2) = IQ_MIN(pParam->u16DerOverShootLimitByY[j] + u16DerShiftByY[j], 0x7ff);
                IQCFG_U16(*pCfg, IQ_YEE_DERING_LB + j * 2) = IQ_CLIP(u16DerShiftByY[j] - pParam->u16DerUnderShootLimitByY[j], 0, 0x7ff);
            }
            pCfg->data[IQ_YEE_DERING_BLEND_RATIO] = pParam->u8DerBlendRatio;
            CamOsMemcpy(&pCfg->data[IQ_YEE_EE_ADJBYHUE], pParam->u8StrengthByHue, sizeof(pParam->u8StrengthByHue));
            CamOsMemcpy(&pCfg->data[IQ_YEE_EE_SAT_TH], pParam->u8StrengthBySat, sizeof(pParam->u8StrengthBySat));
            CamOsMemcpy(&pCfg->data[IQ_YEE_EE_BRANCH_STDV_GAIN], pParam->u8BranchGainByStd, sizeof(pParam->u8BranchGainByStd));
            pCfg->data[IQ_YEE_EN] = 1;
            pCfg->data[IQ_YEE_EE_DBG_EN] = handle->IQAPI20.SHP.bDbgEn;
        }
        if (handle->iq_api20.IQ_YEE[handle->iq_info3a.iq_ind_now].data[IQ_YEE_EE_DBG_EN] != handle->bIsYEEDbg)
        {
            handle->bIsRetrigger = 1;
            handle->bIsYEEDbg = ~handle->bIsYEEDbg;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetYeeEx(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_SharpnessExParam_t *pParam;
    int j;
    int i;
    MS_U8 u8Sharpness[2];
    MS_U16 u16WeiByState[4];
    MI_U8 stateByGain;
    MI_U8 stateByOffset;
    MI_U8 derBlendRatio;
    MI_U16 edgeGain;
    MI_ISP_IQ_Bool_e dbgEn;
    MS_U8 u8StrengthBySat[2];
    MS_U8 u8GainByStdSft[6];
    MS_U8 u8EdgeKillLutSft[6];
    MS_U8 u8GainByStd[7];
    MS_U8 u8DerOverShootGain[7];
    MS_U8 u8DerUnderShootGain[7];
    MS_U8 u8StdvByY[9];
    MS_U8 u8CorByY[9];
    MS_U8 u8SclByY[9];
    MS_U16 u16EdgeKillLutUp[7];
    MS_U16 u16EdgeKillLutDown[7];
    MS_U8 u8StdvByMot[16];
    MS_U8 u8GainByMot[16];
    MS_U8 u8DerGainByMot[16];
    MS_U16 u16DerShiftByY[9];
    MS_U16 u16DerOverShootLimitByY[9];
    MS_U16 u16DerUnderShootLimitByY[9];
    MS_U8 u8StrengthByHue[24];
    MS_U16 u16WeiByMot[16];
    IQ_YEE1_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SHP_EX] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_YEE1[i].data[IQ_YEE1_EN] = 0;
        }
    }
    else if (handle->IQAPI20.SHP_EX.bEnable == E_SS_IQ_TRUE)
    {
        dbgEn = handle->IQAPI20.SHP_EX.bDbgEn;
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_YEE1[i];
            pParam = handle->IQAPI20.SHP_EX.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i] : &handle->IQAPI20.SHP_EX.stManual.stParaAPI;
            stateByGain = pParam->u8StateByGain;
            stateByOffset = pParam->u8StateByOffset;
            edgeGain = pParam->u16EdgeGain;
            derBlendRatio = pParam->u8DerBlendRatio;
            CamOsMemcpy(u8Sharpness, pParam->u8Sharpness, sizeof(u8Sharpness));
            CamOsMemcpy(u8StdvByY, pParam->u8StdvByY, sizeof(u8StdvByY));
            CamOsMemcpy(u8StdvByMot, pParam->u8StdvByMot, sizeof(u8StdvByMot));
            CamOsMemcpy(u16WeiByState, pParam->u16WeiByState, sizeof(u16WeiByState));
            CamOsMemcpy(u16WeiByMot, pParam->u16WeiByMot, sizeof(u16WeiByMot));
            CamOsMemcpy(u8GainByStd, pParam->u8GainByStd, sizeof(u8GainByStd));
            CamOsMemcpy(u8GainByStdSft, pParam->u8GainByStdSft, sizeof(u8GainByStdSft));
            CamOsMemcpy(u8CorByY, pParam->u8CorByY, sizeof(u8CorByY));
            CamOsMemcpy(u8SclByY, pParam->u8SclByY, sizeof(u8SclByY));
            CamOsMemcpy(u8GainByMot, pParam->u8GainByMot, sizeof(u8GainByMot));
            CamOsMemcpy(u8DerOverShootGain, pParam->u8DerOverShootGain, sizeof(u8DerOverShootGain));
            CamOsMemcpy(u8DerUnderShootGain, pParam->u8DerUnderShootGain, sizeof(u8DerUnderShootGain));
            CamOsMemcpy(u8DerGainByMot, pParam->u8DerGainByMot, sizeof(u8DerGainByMot));
            CamOsMemcpy(u16DerOverShootLimitByY, pParam->u16DerOverShootLimitByY, sizeof(u16DerOverShootLimitByY));
            CamOsMemcpy(u16DerUnderShootLimitByY, pParam->u16DerUnderShootLimitByY, sizeof(u16DerUnderShootLimitByY));
            _IQ_API_DeringShift(u16DerShiftByY, handle->IQAPI20.SHP_EX.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->iq.IQ_YEE1[i].data[IQ_YEE1_DERING_SFT_X] : &handle->iq_sub.IQ_YEE1.data[IQ_YEE1_DERING_SFT_X]);
            CamOsMemcpy(u16EdgeKillLutUp, pParam->u16EdgeKillLutUp, sizeof(u16EdgeKillLutUp));
            CamOsMemcpy(u16EdgeKillLutDown, pParam->u16EdgeKillLutDown, sizeof(u16EdgeKillLutDown));
            CamOsMemcpy(u8EdgeKillLutSft, pParam->u8EdgeKillLutSft, sizeof(u8EdgeKillLutSft));
            CamOsMemcpy(u8StrengthByHue, pParam->u8StrengthByHue, sizeof(u8StrengthByHue));
            CamOsMemcpy(u8StrengthBySat, pParam->u8StrengthBySat, sizeof(u8StrengthBySat));
            pCfg->data[IQ_YEE1_EE_DBG_EN] = dbgEn;
            pCfg->data[IQ_YEE1_H_ALL_GAIN] = u8Sharpness[0];
            pCfg->data[IQ_YEE1_M_ALL_GAIN] = u8Sharpness[1];
            pCfg->data[IQ_YEE1_FREQ_STATE_GAIN] = stateByGain;
            pCfg->data[IQ_YEE1_FREQ_STATE_COR] = stateByOffset;
            IQCFG_U16(*pCfg, IQ_YEE1_FREQ_WEI_ALL_S) = u16WeiByState[0];
            IQCFG_U16(*pCfg, IQ_YEE1_FREQ_WEI_ALL_S + 2) = u16WeiByState[1];
            IQCFG_U16(*pCfg, IQ_YEE1_FREQ_WEI_ALL_M) = u16WeiByState[2];
            IQCFG_U16(*pCfg, IQ_YEE1_FREQ_WEI_ALL_M + 2) = u16WeiByState[3];
            IQCFG_U16(*pCfg, IQ_YEE1_EDGE_GAIN) = edgeGain;
            CamOsMemcpy(&pCfg->data[IQ_YEE1_STDV_Y], u8StdvByY, sizeof(u8StdvByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_STDV_GAIN_MOT], u8StdvByMot, sizeof(u8StdvByMot));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_FREQ_WEI_MOT_ALL], u16WeiByMot, sizeof(u16WeiByMot));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_EE_STDV_GAIN], u8GainByStd, sizeof(u8GainByStd));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_EE_STDV_GAIN_SFT_X], u8GainByStdSft, sizeof(u8GainByStdSft));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_COR_P], u8CorByY, sizeof(u8CorByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_COR_N], u8CorByY, sizeof(u8CorByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_SCALE_P], u8SclByY, sizeof(u8SclByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_SCALE_N], u8SclByY, sizeof(u8SclByY));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_GAIN_BYMOT], u8GainByMot, sizeof(u8GainByMot));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_DERING_PGAIN], u8DerOverShootGain, sizeof(u8DerOverShootGain));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_DERING_NGAIN], u8DerUnderShootGain, sizeof(u8DerUnderShootGain));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_DERING_MOT], u8DerGainByMot, sizeof(u8DerGainByMot));
            for (j = 0; j < 9; j++)
            {
                IQCFG_U16(*pCfg, IQ_YEE1_DERING_UB + j * 2) = IQ_MIN(u16DerOverShootLimitByY[j] + u16DerShiftByY[j], 0x7ff);
                IQCFG_U16(*pCfg, IQ_YEE1_DERING_LB + j * 2) = IQ_CLIP(u16DerShiftByY[j] - u16DerUnderShootLimitByY[j], 0, 0x7ff);
            }
            pCfg->data[IQ_YEE1_DERING_BLEND_RATIO] = derBlendRatio;
            CamOsMemcpy(&pCfg->data[IQ_YEE1_EE_ADJBYHUE], u8StrengthByHue, sizeof(u8StrengthByHue));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_EE_SAT_TH], u8StrengthBySat, sizeof(u8StrengthBySat));
            CamOsMemcpy(&pCfg->data[IQ_YEE1_ETC_P], u16EdgeKillLutUp, sizeof(u16EdgeKillLutUp));
            for (j = 0; j < 6; j++)
            {
                pCfg->data[IQ_YEE1_ETC_SFT_X + j] = IQ_MIN(u8EdgeKillLutSft[j], 15);
            }
            for (j = 0; j < 7; j++)
            {
                IQCFG_U16(*pCfg, IQ_YEE1_ETC_N + j * 2) = -u16EdgeKillLutDown[j];
            }
            pCfg->data[IQ_YEE1_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetDarkshading(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U8 smoothBoundary;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DARKSHADING] == 1)
    {
        handle->iq_api20.IQ_DARK_SHADING[0].data[IQ_DARK_SHADING_EN] = 0;
    }
    else if (handle->IQAPI20.DARK_SHADING.bEnable == E_SS_IQ_TRUE)
    {
        IQCFG_U16(handle->iq_api20.IQ_DARK_SHADING[0], IQ_DARK_SHADING_RADIUS) = handle->IQAPI20.DARK_SHADING.stManual.stParaAPI.u16Radius;
        smoothBoundary = handle->IQAPI20.DARK_SHADING.stManual.stParaAPI.u8SmoothBoundary;
        handle->iq_api20.IQ_DARK_SHADING[0].data[IQ_DARK_SHADING_EN] = 1;
        handle->iq_api20.IQ_DARK_SHADING[0].data[IQ_DARK_SHADING_BLEND_R] = smoothBoundary;
    }
    return 0;
}

static void _IQ_API_LutGenLevel(iq_handle_t *handle, MS_U16 lut[256], MS_U32 levBri, MS_U32 levLig, MS_U32 levCst)
{
    MS_U32 linear;
    MS_U32 val;
    int briGain;
    int out;
    int i;

    levBri = IQ_CLIP(levBri + 14, 14, 114);
    levLig = IQ_CLIP(levLig + 14, 14, 114);
    for (i = 0; i < 256; i++)
    {
        linear = i == 255 ? 1023 : i * 4;
        if (levCst < 50)
        {
            val = handle->GAMA_BUFF.CstMINI3[i] * (50 - levCst) + linear * (levCst + 14);
            val = (val & 0x3fffff) >> 6;
            if (i != 0 && val <= lut[i - 1])
            {
                val = IQ_MIN(lut[i - 1] + 1, 1023);
            }
        }
        else
        {
            val = handle->GAMA_BUFF.CstMAXI3[i] * (IQ_CLIP(levCst + 14, 14, 114) - 64) + linear * (128 - IQ_CLIP(levCst + 14, 14, 114));
            val = (val & 0x3fffff) >> 6;
            if (i != 0 && val == lut[i - 1])
            {
                val = IQ_MIN(val + 1, 1023);
            }
        }
        lut[i] = val;
    }
    briGain = levBri < 65 ? -((64 - (int)levBri) * 500 / 50) : ((int)levBri - 64) * 1500 / 50;
    for (i = 0; i < 256; i++)
    {
        out = (int)levLig * 6 - 384 + ((briGain + 1000) * lut[i] + 500) / 1000;
        lut[i] = IQ_CLIP(out, 0, 1023);
    }
}

MS_S32 IQ_API_SetYuvgama(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_YuvGammaParam_t *pParam;
    IQ_YUVGAMA_CFG *pCfg;
    MS_U16 *pLutOut;
    MS_U16 *pLutLev;
    MS_U32 levBri = 50;
    MS_U32 levLig = 50;
    MS_U32 levCst = 50;
    MS_U32 lutY;
    int ret = 0;
    int i;
    int j;

    pLutOut = ISP_SYS_MemCalloc(1, 512);
    pLutLev = ISP_SYS_MemCalloc(1, 512);
    if (pLutOut == NULL || pLutLev == NULL)
    {
        ret = -1;
        goto RELEASE;
    }
    if (handle->iq_op == E_IQ_OP_STOP)
    {
        ret = -1;
        goto RELEASE;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_YUVGMA] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_YUVGAMA[i].data[IQ_YUVGAMA_EN] = 0;
        }
        goto RELEASE;
    }
    if (handle->IQAPI20.YUVGMA.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_YUVGAMA[i];
            pParam = handle->IQAPI20.YUVGMA.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.YUVGMA.stAuto.stParaAPI[i] : &handle->IQAPI20.YUVGMA.stManual.stParaAPI;
            CamOsMemcpy(&pCfg->data[IQ_YUVGAMA_LUT_Y], pParam->u16LutY, sizeof(pParam->u16LutY));
            for (j = 0; j < 128; j++)
            {
                IQCFG_S16(*pCfg, IQ_YUVGAMA_LUT_U + j * 2) = pParam->s16LutU[j] + 512;
                IQCFG_S16(*pCfg, IQ_YUVGAMA_LUT_V + j * 2) = pParam->s16LutV[j] + 512;
            }
            pCfg->data[IQ_YUVGAMA_EN] = 1;
        }
    }
    else
    {
        for (i = 0; i < 16; i++)
        {
            CamOsMemcpy(&handle->iq_api20.IQ_YUVGAMA[i].data[IQ_YUVGAMA_LUT_Y], &handle->iq.IQ_YUVGAMA[i].data[IQ_YUVGAMA_LUT_Y], 512);
            CamOsMemcpy(&handle->iq_api20.IQ_YUVGAMA[i].data[IQ_YUVGAMA_LUT_U], &handle->iq.IQ_YUVGAMA[i].data[IQ_YUVGAMA_LUT_U], 256);
            CamOsMemcpy(&handle->iq_api20.IQ_YUVGAMA[i].data[IQ_YUVGAMA_LUT_V], &handle->iq.IQ_YUVGAMA[i].data[IQ_YUVGAMA_LUT_V], 256);
        }
    }
    if (handle->IQAPI20.BRI.bEnable != E_SS_IQ_FALSE || handle->IQAPI20.LIG.bEnable != E_SS_IQ_FALSE || handle->IQAPI20.CST.bEnable != E_SS_IQ_FALSE)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_LEV_BRI[i] = handle->IQAPI20.BRI.bEnable != E_SS_IQ_TRUE ? 50 : handle->IQAPI20.BRI.enOpType == E_SS_IQ_OP_TYP_AUTO ? handle->IQAPI20.BRI.stAuto.stParaAPI[i].u32Lev : handle->IQAPI20.BRI.stManual.stParaAPI.u32Lev;
            handle->iq_api20.IQ_LEV_LIG[i] = handle->IQAPI20.LIG.bEnable != E_SS_IQ_TRUE ? 50 : handle->IQAPI20.LIG.enOpType == E_SS_IQ_OP_TYP_AUTO ? handle->IQAPI20.LIG.stAuto.stParaAPI[i].u32Lev : handle->IQAPI20.LIG.stManual.stParaAPI.u32Lev;
            handle->iq_api20.IQ_LEV_CST[i] = handle->IQAPI20.CST.bEnable != E_SS_IQ_TRUE ? 50 : handle->IQAPI20.CST.enOpType == E_SS_IQ_OP_TYP_AUTO ? handle->IQAPI20.CST.stAuto.stParaAPI[i].u32Lev : handle->IQAPI20.CST.stManual.stParaAPI.u32Lev;
            handle->iq_api20.IQ_YUVGAMA[i].data[IQ_YUVGAMA_EN] = 1;
        }
    }
    else if (handle->IQAPI20.YUVGMA.bEnable == E_SS_IQ_FALSE)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_YUVGAMA[i].data[IQ_YUVGAMA_EN] = handle->bYUVGammaEnInit;
        }
    }
    if (handle->IQAPI20.BRI.bEnable != E_SS_IQ_TRUE && handle->IQAPI20.LIG.bEnable != E_SS_IQ_TRUE && handle->IQAPI20.CST.bEnable != E_SS_IQ_TRUE)
    {
        goto RELEASE;
    }
    for (i = 0; i < 16; i++)
    {
        pCfg = &handle->iq_api20.IQ_YUVGAMA[i];
        if (handle->IQAPI20.BRI.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_BRI] == 0)
        {
            levBri = handle->iq_api20.IQ_LEV_BRI[i];
        }
        if (handle->IQAPI20.LIG.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_LIG] == 0)
        {
            levLig = handle->iq_api20.IQ_LEV_LIG[i];
        }
        if (handle->IQAPI20.CST.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_CST] == 0)
        {
            levCst = handle->iq_api20.IQ_LEV_CST[i];
        }
        _IQ_API_LutGenLevel(handle, pLutLev, levBri, levLig, levCst);
        for (j = 0; j < 256; j++)
        {
            lutY = IQCFG_U16(*pCfg, IQ_YUVGAMA_LUT_Y + (pLutLev[j] * 255 + 511) / 1023 * 2);
            if (j != 0 && lutY <= pLutOut[j - 1])
            {
                lutY = pLutOut[j - 1] + 1;
            }
            pLutOut[j] = IQ_MIN(lutY, 1023);
        }
        CamOsMemcpy(&pCfg->data[IQ_YUVGAMA_LUT_Y], pLutOut, 512);
    }
RELEASE:
    if (pLutOut != NULL)
    {
        ISP_SYS_MemRelease(&pLutOut);
    }
    if (pLutLev != NULL)
    {
        ISP_SYS_MemRelease(&pLutLev);
    }
    return ret;
}

MS_S32 IQ_API_SetNlm(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetGnr(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_NrLumaAdvParam_t *pParam;
    int j;
    int i;
    IQ_GNR_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_GNR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_GNR[i].data[IQ_GNR_EN] = 0;
        }
    }
    else
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_GNR[i].data[IQ_GNR_EN] = 1;
        }
        if (handle->IQAPI20.GNR.bEnable == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                pCfg = &handle->iq_api20.IQ_GNR[i];
                pParam = handle->IQAPI20.GNR.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.GNR.stAuto.stParaAPI[i] : &handle->IQAPI20.GNR.stManual.stParaAPI;
                pCfg->data[IQ_GNR_DFT_LCNT] = IQ_SUBCLIP(12, pParam->u8HotPixCnt);
                pCfg->data[IQ_GNR_DFT_DCNT] = pParam->u8DarkPixCnt;
                CamOsMemcpy(&pCfg->data[IQ_GNR_DFT_LTH], pParam->u8HotPix, sizeof(pParam->u8HotPix));
                CamOsMemcpy(&pCfg->data[IQ_GNR_DFT_DTH], pParam->u8DarkPix, sizeof(pParam->u8DarkPix));
                CamOsMemcpy(&pCfg->data[IQ_GNR_EDGT], pParam->u16EdgeThByLuma, sizeof(pParam->u16EdgeThByLuma));
                CamOsMemcpy(&pCfg->data[IQ_GNR_LUMA_DIST], pParam->u8LumaSft, sizeof(pParam->u8LumaSft));
                CamOsMemcpy(&pCfg->data[IQ_GNR_EDGT_BY_MOT_LUT], pParam->u8EdgeThByMot, sizeof(pParam->u8EdgeThByMot));
                CamOsMemcpy(&pCfg->data[IQ_GNR_EDGT_BY_MOT_LUT1], pParam->u8EdgeThByMot1, sizeof(pParam->u8EdgeThByMot1));
                CamOsMemcpy(&pCfg->data[IQ_GNR_DIST_SFT_X], pParam->u8EdgeThByRadius_Sft, sizeof(pParam->u8EdgeThByRadius_Sft));
                CamOsMemcpy(&pCfg->data[IQ_GNR_DIST_LUT_Y], pParam->u8EdgeThByRadius, sizeof(pParam->u8EdgeThByRadius));
                IQCFG_U16(*pCfg, IQ_GNR_SMO_STR) = IQ_SUBCLIP(0x800, pParam->u16SF1_Str);
                pCfg->data[IQ_GNR_SMOX] = pParam->u8SF1_KerStr;
                pCfg->data[IQ_GNR_SMOX_NORM] = IQ_SUBCLIP(128, pParam->u8SF1_KerStrFine);
                CamOsMemcpy(&pCfg->data[IQ_GNR_SMOW], pParam->u8SF1_KerWei, sizeof(pParam->u8SF1_KerWei));
                pCfg->data[IQ_GNR_SMO_FLAT_STR] = IQ_SUBCLIP(128, pParam->u8SF1_flat_str[0]);
                pCfg->data[IQ_GNR_SMO_FLAT_STR + 1] = IQ_SUBCLIP(128, pParam->u8SF1_flat_str[1]);
                pCfg->data[IQ_GNR_SMO_FLAT_SLP] = pParam->u8SF1_Flat_slp;
                pCfg->data[IQ_GNR_SMO_FLAT_TH] = pParam->u8SF1_Flat_th;
                for (j = 0; j < 16; j++)
                {
                    pCfg->data[IQ_GNR_SMO_STR_BY_MOT_LUT + j] = IQ_SUBCLIP(128, pParam->u8SF1_StrByMot[j]);
                }
                for (j = 0; j < 8; j++)
                {
                    pCfg->data[IQ_GNR_SMO_STR_BY_LUMA_LUT + j] = IQ_SUBCLIP(128, pParam->u8SF1_StrByLuma[j]);
                }
                IQCFG_U16(*pCfg, IQ_GNR_SMO_STR + 2) = IQ_SUBCLIP(0x800, pParam->u16SF2_Str);
                pCfg->data[IQ_GNR_SMO1X] = pParam->u8SF2_KerStr;
                pCfg->data[IQ_GNR_SMO1X_NORM] = IQ_SUBCLIP(128, pParam->u8SF2_KerStrFine);
                CamOsMemcpy(&pCfg->data[IQ_GNR_SMO1W], pParam->u8SF2_KerWei, sizeof(pParam->u8SF2_KerWei));
                pCfg->data[IQ_GNR_SMO1_FLAT_STR] = IQ_SUBCLIP(128, pParam->u8SF2_flat_str[0]);
                pCfg->data[IQ_GNR_SMO1_FLAT_STR + 1] = IQ_SUBCLIP(128, pParam->u8SF2_flat_str[1]);
                pCfg->data[IQ_GNR_SMO1_FLAT_SLP] = pParam->u8SF2_Flat_slp;
                pCfg->data[IQ_GNR_SMO1_FLAT_TH] = pParam->u8SF2_Flat_th;
                pCfg->data[IQ_GNR_SMO1_FLAT1_STR] = IQ_SUBCLIP(128, pParam->u8SF2_Grad_str[0]);
                pCfg->data[IQ_GNR_SMO1_FLAT1_STR + 1] = IQ_SUBCLIP(128, pParam->u8SF2_Grad_str[1]);
                pCfg->data[IQ_GNR_SMO1_FLAT1_SLP] = pParam->u8SF2_Grad_slp;
                pCfg->data[IQ_GNR_SMO1_FLAT1_TH] = pParam->u8SF2_Grad_th;
                for (j = 0; j < 16; j++)
                {
                    pCfg->data[IQ_GNR_SMO1_STR_BY_MOT_LUT + j] = IQ_SUBCLIP(128, pParam->u8SF2_StrByMot[j]);
                }
                for (j = 0; j < 8; j++)
                {
                    pCfg->data[IQ_GNR_SMO1_STR_BY_LUMA_LUT + j] = IQ_SUBCLIP(128, pParam->u8SF2_StrByLuma[j]);
                }
                pCfg->data[IQ_GNR_SMO_DIR_SLP] = pParam->u8SF3_Dir_slp;
                pCfg->data[IQ_GNR_SMO_DIR_TH] = pParam->u8SF3_Dir_th;
                pCfg->data[IQ_GNR_SMO_DIR_STR] = IQ_SUBCLIP(128, pParam->u8SF3_StrByDir[0]);
                pCfg->data[IQ_GNR_SMO_DIR_STR + 1] = IQ_SUBCLIP(128, pParam->u8SF3_StrByDir[1]);
                pCfg->data[IQ_GNR_SMO_DIR_SNS] = IQ_CLIP(64 - pParam->u8SF3_Dir_Sns, 1, 63);
                pCfg->data[IQ_GNR_SMO_DIR_SFT] = pParam->u8SF3_StrByDir_Sft;
                pCfg->data[IQ_GNR_SMO1_DIR_SLP] = pParam->u8SF4_Dir_slp;
                pCfg->data[IQ_GNR_SMO1_DIR_TH] = pParam->u8SF4_Dir_th;
                pCfg->data[IQ_GNR_SMO1_DIR_STR] = IQ_SUBCLIP(128, pParam->u8SF4_StrByDir[0]);
                pCfg->data[IQ_GNR_SMO1_DIR_STR + 1] = IQ_SUBCLIP(128, pParam->u8SF4_StrByDir[1]);
                pCfg->data[IQ_GNR_SMO2X] = pParam->u8SF5_KerStr;
                CamOsMemcpy(&pCfg->data[IQ_GNR_SMO2W], pParam->u8SF5_KerWei, sizeof(pParam->u8SF5_KerWei));
                IQCFG_U16(*pCfg, IQ_GNR_SMO2_STR) = IQ_SUBCLIP(0x800, pParam->u16SF5_Str);
                CamOsMemcpy(&pCfg->data[IQ_GNR_SMO2_STR_BY_MOT_LUT], pParam->u8SF5_StrByMot, sizeof(pParam->u8SF5_StrByMot));
                CamOsMemcpy(&pCfg->data[IQ_GNR_SMO2_STR_BY_LUMA_LUT], pParam->u8SF5_StrByLuma, sizeof(pParam->u8SF5_StrByLuma));
                pCfg->data[IQ_GNR_SMO3_SLP] = pParam->u8SF6_Dir_slp;
                pCfg->data[IQ_GNR_SMO3_TH] = pParam->u8SF6_Dir_th;
                CamOsMemcpy(&pCfg->data[IQ_GNR_SMO3_STR], pParam->u8SF6_StrByDir, sizeof(pParam->u8SF6_StrByDir));
                pCfg->data[IQ_GNR_DESTRIPE_EN] = pParam->bDestripeEn;
                for (j = 0; j < 24; j++)
                {
                    pCfg->data[IQ_GNR_STR_BY_HUE_LUT + j] = IQ_SUBCLIP(128, pParam->u8StrByHue[j]);
                }
                CamOsMemcpy(&pCfg->data[IQ_GNR_STR_BY_SAT_TH], pParam->u8StrByHue_SatTh, sizeof(pParam->u8StrByHue_SatTh));
                CamOsMemcpy(&pCfg->data[IQ_GNR_NRSTR_BY_MOT_LUT], pParam->u8StrengthByMot, sizeof(pParam->u8StrengthByMot));
                CamOsMemcpy(&pCfg->data[IQ_GNR_NRSTR_BY_LUMA_LUT], pParam->u8StrengthByLuma, sizeof(pParam->u8StrengthByLuma));
                for (j = 0; j < 16; j++)
                {
                    pCfg->data[IQ_GNR_NRSTR_BY_TXT + j] = (u8)IQ_MIN(pParam->u8StrengthByText[j], 128);
                }
                pCfg->data[IQ_GNR_TXT_TH] = pParam->u8StrengthByText_Th;
                pCfg->data[IQ_GNR_TXT_GAIN] = pParam->u8StrengthByText_Slp;
                CamOsMemcpy(&pCfg->data[IQ_GNR_NRSTR], pParam->u16Strength, sizeof(pParam->u16Strength));
                pCfg->data[IQ_GNR_SMO_WEI_E2] = pParam->u8CombinationRatio;
                pCfg->data[IQ_GNR_EN] = 1;
                pCfg->data[IQ_GNR_EDGE_DBG_SEL] = handle->IQAPI20.GNR.u8DbgMode;
            }
        }
    }
    return 0;
}

MS_S32 IQ_API_SetDpc(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_DynamicDpParam_t *pParam;
    int j;
    MS_U16 u16DiffLut[6];
    MS_U16 u16YLut[6];
    MS_U8 dpcThSft[7];
    MS_U16 dpcThLut[8];
    MS_U16 lightRatio;
    MS_U16 darkRatio;
    int thrEnd;
    int yEnd;
    int i;
    IQ_DPC_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DPC_CLUSTER] == 1 || handle->IQAPI20.DPC_CLUSTER.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 255)
        {
            IQ_API_SetAll(handle, E_API20_DPC_CLUSTER, 255);
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DPC] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_DPC[i].data[IQ_DPC_DARK_EN] = 0;
            handle->iq_api20.IQ_DPC[i].data[IQ_DPC_LIGHT_EN] = 0;
        }
    }
    else if (handle->IQAPI20.DPC.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_DPC[i];
            pParam = handle->IQAPI20.DPC.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.DPC.stAuto.stParaAPI[i] : &handle->IQAPI20.DPC.stManual.stParaAPI;
            CamOsMemcpy(dpcThSft, pParam->u8DpcThSft, sizeof(dpcThSft));
            CamOsMemcpy(dpcThLut, pParam->u16DpcThLut, sizeof(dpcThLut));
            for (j = 0; j < 6; j++)
            {
                u16DiffLut[j] = pParam->u16DiffLut[j];
                u16YLut[j] = pParam->u16YLut[j];
            }
            lightRatio = IQ_MIN(pParam->u16HotPixCompSlpoe << 4, 0xfff);
            darkRatio = IQ_MIN(pParam->u16DarkPixCompSlpoe << 4, 0xfff);
            pCfg->data[IQ_DPC_LIGHT_EN] = pParam->bHotPixEn;
            pCfg->data[IQ_DPC_DARK_EN] = pParam->bDarkPixEn;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_LR) = lightRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_LGR) = lightRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_LGB) = lightRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_LB) = lightRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_LOFF) = lightRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_DR) = darkRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_DGR) = darkRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_DGB) = darkRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_DB) = darkRatio;
            IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_DOFF) = darkRatio;
            CamOsMemcpy(&pCfg->data[IQ_DPC_TH_X], dpcThSft, sizeof(dpcThSft));
            CamOsMemcpy(&pCfg->data[IQ_DPC_TH_Y], dpcThLut, sizeof(dpcThLut));
            pCfg->data[IQ_DPC_BLEND_EN] = pParam->bBlendEn != E_SS_IQ_FALSE;
            for (j = 0; j < 5; j++)
            {
                IQCFG_U16(*pCfg, IQ_DPC_THR_LUT_OUT + j * 2) = u16DiffLut[j];
                IQCFG_U16(*pCfg, IQ_DPC_Y_LUT_OUT + j * 2) = u16YLut[j];
            }
            IQCFG_U16(*pCfg, IQ_DPC_THR_LUT_SLOPE) = (u16DiffLut[0] << 10) / IQCFG_U16(*pCfg, IQ_DPC_THR_LUT_IN);
            IQCFG_U16(*pCfg, IQ_DPC_Y_LUT_SLOPE) = (u16YLut[0] - 0x400) * 0x400 / IQCFG_U16(*pCfg, IQ_DPC_Y_LUT_IN);
            for (j = 1; j < 6; j++)
            {
                thrEnd = j == 5 ? 0xfff : IQCFG_U16(*pCfg, IQ_DPC_THR_LUT_IN + j * 2);
                yEnd = j == 5 ? 0xfff : IQCFG_U16(*pCfg, IQ_DPC_Y_LUT_IN + j * 2);
                IQCFG_U16(*pCfg, IQ_DPC_THR_LUT_SLOPE + j * 2) = (u16DiffLut[j] - u16DiffLut[j - 1]) * 0x400 / (thrEnd - IQCFG_U16(*pCfg, IQ_DPC_THR_LUT_IN + (j - 1) * 2));
                IQCFG_U16(*pCfg, IQ_DPC_Y_LUT_SLOPE + j * 2) = (u16YLut[j] - u16YLut[j - 1]) * 0x400 / (yEnd - IQCFG_U16(*pCfg, IQ_DPC_Y_LUT_IN + (j - 1) * 2));
            }
            pCfg->data[IQ_DPC_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetDpcCluster(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_DynamicDpClusterAttr_t *pParam;
    IQ_DPC_CFG *pCfg;
    int i;
    int j;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DPC] == 1 || handle->IQAPI20.DPC.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 255)
        {
            IQ_API_SetAll(handle, E_API20_DPC, 255);
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DPC] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_DPC[i].data[IQ_DPC_DARK_EN] = 0;
            handle->iq_api20.IQ_DPC[i].data[IQ_DPC_LIGHT_EN] = 0;
        }
        return 0;
    }
    if (handle->IQAPI20.DPC_CLUSTER.bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    for (i = 0; i < 16; i++)
    {
        pCfg = &handle->iq_api20.IQ_DPC[i];
        pParam = handle->IQAPI20.DPC_CLUSTER.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i] : &handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI;
        pCfg->data[IQ_DPC_EN] = 1;
        pCfg->data[IQ_DPC_LIGHT_EN] = 1;
        pCfg->data[IQ_DPC_DARK_EN] = 1;
        pCfg->data[IQ_DPC_SORT_EN] = pParam->bSortEn;
        pCfg->data[IQ_DPC_SORT_R_EN] = pParam->bSortRGGBEn[0];
        pCfg->data[IQ_DPC_SORT_GR_EN] = pParam->bSortRGGBEn[1];
        pCfg->data[IQ_DPC_SORT_GB_EN] = pParam->bSortRGGBEn[2];
        pCfg->data[IQ_DPC_SORT_B_EN] = pParam->bSortRGGBEn[3];
        for (j = 0; j < 6; j++)
        {
            IQCFG_U16(*pCfg, IQ_DPC_SORT_LUMTBL_L + j * 2) = pParam->u16SortLumTblL[j];
            IQCFG_U16(*pCfg, IQ_DPC_SORT_LUMTBL_D + j * 2) = pParam->u16SortLumTblD[j];
        }
    }
    return 0;
}

MS_S32 IQ_API_SetHsv(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_HsvParam_t *pParam;
    int i;
    IQ_HSV_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HSV] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_HSV[i].data[IQ_HSV_EN] = 0;
        }
    }
    else if (handle->IQAPI20.HSV.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_HSV[i];
            pParam = handle->IQAPI20.HSV.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.HSV.stAuto.stParaAPI[i] : &handle->IQAPI20.HSV.stManual.stParaAPI;
            CamOsMemcpy(&pCfg->data[IQ_HSV_HUE], pParam->s8HueByHueLut, sizeof(pParam->s8HueByHueLut));
            CamOsMemcpy(&pCfg->data[IQ_HSV_SAT], pParam->u8SatByHueLut, sizeof(pParam->u8SatByHueLut));
            CamOsMemcpy(&pCfg->data[IQ_HSV_SAT_BY_SAT_TABLE], pParam->u8SatBySatLut, sizeof(pParam->u8SatBySatLut));
            CamOsMemcpy(&pCfg->data[IQ_HSV_SAT_BY_SV_TABLE], pParam->u8SatBySVLut, sizeof(pParam->u8SatBySVLut));
            CamOsMemcpy(&pCfg->data[IQ_HSV_YBYH_HIGH], pParam->u16YHighbyHueLut, sizeof(pParam->u16YHighbyHueLut));
            CamOsMemcpy(&pCfg->data[IQ_HSV_YBYH_MED], pParam->u16YMedbyHueLut, sizeof(pParam->u16YMedbyHueLut));
            CamOsMemcpy(&pCfg->data[IQ_HSV_YBYH_LOW], pParam->u16YLowbyHueLut, sizeof(pParam->u16YLowbyHueLut));
            CamOsMemcpy(&pCfg->data[IQ_HSV_YBYH_TH], pParam->u16YThbyHue, sizeof(pParam->u16YThbyHue));
            pCfg->data[IQ_HSV_HUE_GP_EN] = pParam->u8GrayProtectEn_Hue;
            pCfg->data[IQ_HSV_SAT_GP_EN] = pParam->u8GrayProtectEn_Sat;
            pCfg->data[IQ_HSV_LIG_GP_EN] = pParam->u8GrayProtectEn_Y;
            pCfg->data[IQ_HSV_HUE_LOWYPROTECT_EN] = pParam->u8YProtectEn_Hue;
            pCfg->data[IQ_HSV_SAT_LOWYPROTECT_EN] = pParam->u8YProtectEn_Sat;
            pCfg->data[IQ_HSV_LIG_LOWYPROTECT_EN] = pParam->u8YProtectEn_Y;
            CamOsMemcpy(&pCfg->data[IQ_HSV_GP_TH], pParam->u16GrayProtectTh, sizeof(pParam->u16GrayProtectTh));
            CamOsMemcpy(&pCfg->data[IQ_HSV_LOWYPROTECT_TH], pParam->u16YProtectTh, sizeof(pParam->u16YProtectTh));
            pCfg->data[IQ_HSV_EN] = 1;
            pCfg->data[IQ_HSV_DEBUG_MODE] = handle->IQAPI20.HSV.u8DebugMode;
        }
        if ((handle->iq_api20.IQ_HSV[isoind].data[IQ_HSV_DEBUG_MODE] != 0) != handle->bIsHSVDbg)
        {
            handle->bIsRetrigger = 1;
            handle->bIsHSVDbg = ~handle->bIsHSVDbg;
        }
    }
    return 0;
}

static MS_S32 _IQ_API_LutGenWdrBGWeight(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV)
{
    if (FltCoef == 0)
    {
        MS_U8 bgWs[12] = {6, 6, 6, 5, 8, 6, 7, 7, 7, 7, 9, 11};
        MS_U16 bgWv[13] = {4095, 4016, 3787, 3433, 3221, 1359, 993, 471, 191, 66, 19, 0, 0};

        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    else if (FltCoef == 1)
    {
        MS_U8 bgWs[12] = {7, 6, 6, 8, 7, 7, 7, 8, 7, 8, 9, 11};
        MS_U16 bgWv[13] = {4095, 3927, 3727, 3463, 2093, 1435, 904, 524, 137, 61, 9, 0, 0};

        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    else if (FltCoef == 2)
    {
        MS_U8 bgWs[12] = {7, 6, 6, 8, 8, 7, 7, 7, 8, 8, 9, 11};
        MS_U16 bgWv[13] = {4095, 4000, 3890, 3700, 2800, 1900, 1500, 1150, 845, 480, 230, 8, 1};

        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    else if (FltCoef == 3)
    {
        MS_U8 bgWs[12] = {7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 9, 11};
        MS_U16 bgWv[13] = {4095, 4025, 3870, 3600, 2900, 2180, 1500, 960, 570, 320, 140, 10, 1};

        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    else
    {
        MS_U8 bgWs[12] = {8, 7, 8, 9, 8, 8, 8, 8, 8, 9, 9, 10};
        MS_U16 bgWv[13] = {4095, 3969, 3817, 3369, 2175, 1591, 1093, 706, 428, 244, 65, 13, 1};

        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    return 0;
}

static MS_S32 _IQ_API_LutGenWdrBG2Trans(MS_U8 *LutSft, MS_U16 *LutV)
{
    int x = 0;
    int i;

    for (i = 0; i < 13; i++)
    {
        LutV[i] = x * (0x1000 - LutV[i]) >> 12;
        if (i < 12)
        {
            x += 1 << LutSft[i];
        }
    }
    if (LutV[12] > 0xfff)
    {
        LutV[12] -= LutV[11];
    }
    return 0;
}

static MS_S32 _IQ_API_LutGenWdrBG2Weight(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV)
{
    if (FltCoef == 0)
    {
        MS_U8 bgWs[12] = {6, 6, 6, 7, 7, 7, 7, 7, 7, 8, 11, 10};
        MS_U16 bgWv[13] = {4095, 4085, 4011, 3816, 2953, 1669, 608, 125, 13, 0, 0, 0, 0};

        _IQ_API_LutGenWdrBG2Trans(bgWs, bgWv);
        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    else if (FltCoef == 1)
    {
        MS_U8 bgWs[12] = {7, 6, 6, 7, 7, 7, 7, 7, 7, 8, 11, 10};
        MS_U16 bgWv[13] = {4095, 4059, 3816, 3568, 2804, 1831, 942, 362, 98, 18, 0, 0, 0};

        _IQ_API_LutGenWdrBG2Trans(bgWs, bgWv);
        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    else if (FltCoef == 2)
    {
        MS_U8 bgWs[12] = {7, 7, 7, 7, 7, 8, 7, 7, 7, 8, 11, 9};
        MS_U16 bgWv[13] = {4095, 4077, 3951, 3629, 3075, 2341, 882, 414, 156, 46, 1, 0, 0};

        _IQ_API_LutGenWdrBG2Trans(bgWs, bgWv);
        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    else if (FltCoef == 3)
    {
        MS_U8 bgWs[12] = {7, 7, 7, 7, 7, 8, 8, 7, 7, 8, 11, 9};
        MS_U16 bgWv[13] = {4095, 4085, 4012, 3821, 3474, 2969, 1695, 628, 312, 133, 14, 0, 0};

        _IQ_API_LutGenWdrBG2Trans(bgWs, bgWv);
        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    else
    {
        MS_U8 bgWs[12] = {7, 7, 7, 7, 7, 9, 7, 7, 7, 8, 11, 8};
        MS_U16 bgWv[13] = {4095, 4089, 4043, 3921, 3694, 3348, 1264, 817, 479, 252, 49, 0, 0};

        _IQ_API_LutGenWdrBG2Trans(bgWs, bgWv);
        CamOsMemcpy(LutSft, bgWs, sizeof(bgWs));
        CamOsMemcpy(LutV, bgWv, sizeof(bgWv));
    }
    return 0;
}

static MS_S32 _IQ_API_LutGenWdrBG2LY1Weight(MS_U8 FltCoef, MS_U8 LocalDetailEnhance, MS_U8 *LutSft, MS_U16 *LutV)
{
    int level;
    MS_U8 bgWs[10][12] = {
  {5, 5, 5, 6, 7, 6, 6, 7, 8, 8, 11, 10},
  {5, 5, 5, 6, 7, 6, 6, 6, 6, 9, 11, 10},
  {5, 5, 5, 6, 7, 7, 6, 6, 8, 8, 11, 10},
  {6, 6, 6, 7, 7, 6, 6, 6, 7, 8, 11, 10},
  {6, 6, 6, 7, 7, 7, 7, 7, 7, 8, 11, 10},
  {6, 6, 6, 7, 7, 7, 7, 7, 7, 8, 11, 10},
  {7, 6, 6, 7, 7, 7, 7, 7, 7, 8, 11, 10},
  {7, 7, 7, 7, 7, 8, 7, 7, 7, 8, 11, 9},
  {7, 7, 7, 7, 7, 8, 8, 7, 7, 8, 11, 9},
  {7, 7, 7, 7, 7, 9, 7, 7, 7, 8, 11, 8},
 };
    MS_U16 bgWv[10][13] = {
  {4095, 4085, 4011, 3816, 2953, 608, 125, 13},
  {4095, 4089, 4042, 3917, 3333, 1231, 456, 109, 15, 1},
  {4095, 4091, 4059, 3975, 3568, 1831, 362, 98, 18},
  {4095, 4077, 3950, 3625, 2327, 868, 404, 151, 44, 1},
  {4095, 4085, 4011, 3816, 2953, 1669, 608, 125, 13},
  {4095, 4089, 4042, 3917, 3333, 2327, 1232, 456, 109, 15},
  {4095, 4059, 3816, 3568, 2804, 1831, 942, 362, 98, 18},
  {4095, 4077, 3951, 3629, 3075, 2341, 882, 414, 156, 46, 1},
  {4095, 4085, 4012, 3821, 3474, 2969, 1695, 628, 312, 133, 14},
  {4095, 4089, 4043, 3921, 3694, 3348, 1264, 817, 479, 252, 49},
 };

    level = IQ_MIN(LocalDetailEnhance, 9);
    if (FltCoef != 0)
    {
        level = IQ_MIN(level + 1 + FltCoef, 9);
    }
    _IQ_API_LutGenWdrBG2Trans(bgWs[level], bgWv[level]);
    CamOsMemcpy(LutSft, bgWs[level], sizeof(bgWs[level]));
    CamOsMemcpy(LutV, bgWv[level], sizeof(bgWv[level]));
    return 0;
}

MS_S32 IQ_API_SetWdrloc(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_WdrParam_t *pParam;
    IQ_WDRLOC_CFG *pCfg;
    INTP_LUT_IQ wdrStrengthMapping;
    IqInput_t *pIqInput;
    MS_BOOL bMaxStrength;
    int i;
    int j;

    memset(&wdrStrengthMapping, 0, sizeof(wdrStrengthMapping));
    wdrStrengthMapping.u2NumOfPoints = 3;
    wdrStrengthMapping.i4Y[1] = 128;
    wdrStrengthMapping.i4Y[2] = 255;
    wdrStrengthMapping.i4X[1] = 40;
    wdrStrengthMapping.i4X[2] = 255;
    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[E_API_CALL_3D_RECONVERGE] != -1)
    {
        handle->D3DCount = handle->D3DCounterThr;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_EN] = 0;
        }
    }
    else if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
    {
        pIqInput = handle->IqInput;
        bMaxStrength = (pIqInput->nMode == IQ_MODE_HDR && pIqInput->bHdrOnlyLongMode == 0) || pIqInput->nMode == IQ_MODE_HDR_EMBED || (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx4 != -1);
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_WDRLOC[i];
            pParam = handle->IQAPI20.WDR.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.WDR.stAuto.stParaAPI[i] : &handle->IQAPI20.WDR.stManual.stParaAPI;
            pCfg->data[IQ_WDRLOC_STRENGTH] = bMaxStrength ? 255 : IQ_UTILITY_InterpLutIq(wdrStrengthMapping, pParam->u8Strength);
            pCfg->data[IQ_WDRLOC_AMPLIMIT_BRIGHT] = IQ_MAX(255 - pParam->u8BrightLimit, 1);
            pCfg->data[IQ_WDRLOC_AMPBASE_BRIGHT] = pParam->u8BrightLimitSft;
            pCfg->data[IQ_WDRLOC_AMPLIMIT_DARK] = IQ_MAX(255 - pParam->u8DarkLimit, 1);
            pCfg->data[IQ_WDRLOC_AMPBASE_DARK] = pParam->u8DarkLimitSft;
            for (j = 0; j < 16; j++)
            {
                IQCFG_U16(*pCfg, IQ_WDRLOC_ALPHA_V + j * 2) = pParam->u16WDRStrByY[j];
            }
            for (j = 0; j < 15; j++)
            {
                pCfg->data[IQ_WDRLOC_ALPHA_S + j] = pParam->u8WDRStrByYSft[j];
            }
            if (handle->IQAPI20.WDRCurveFull.bEnable[2] != E_SS_IQ_TRUE)
            {
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_LINEAR_C], &handle->iq.IQ_WDRLOC[IQ_MIN(pParam->u8GlobalDarkToneEnhance, 15)].data[IQ_WDRLOC_LINEAR_C], 132);
            }
            IQCFG_U16(*pCfg, IQ_WDRLOC_ALPHA_I) = pParam->u16WDRStrByYOft;
            pCfg->data[IQ_WDRLOC_SAT_SRC] = pParam->u8DeSatSrcSel;
            pCfg->data[IQ_WDRLOC_SAT_YMODE] = pParam->u8DeSatYMode;
            for (j = 0; j < 16; j++)
            {
                pCfg->data[IQ_WDRLOC_SAT_CB + j * 2] = pParam->u8DeSatCbLut[j];
                pCfg->data[IQ_WDRLOC_SAT_CR + j * 2] = pParam->bDeSatCrEn == E_SS_IQ_TRUE ? pParam->u8DeSatCrLut[j] : pParam->u8DeSatCbLut[j];
            }
            for (j = 0; j < 15; j++)
            {
                pCfg->data[IQ_WDRLOC_SAT_S + j] = pParam->u8DeSatSft[j];
            }
            IQCFG_U16(*pCfg, IQ_WDRLOC_SAT_I) = pParam->u16DeSatOft;
            pCfg->data[IQ_WDRLOC_SAT_BLEND_V] = pParam->u8DeSatBlendV;
            pCfg->data[IQ_WDRLOC_EN] = 1;
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
        if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
        {
            IQ_API_SetAll(handle, E_API20_WDR_LTM, isoind);
        }
        if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
        {
            IQ_API_SetAll(handle, E_API20_WDR_NR, isoind);
        }
        if (handle->IQAPI20.AIWDR_FINE.bEnable == E_SS_IQ_TRUE)
        {
            IQ_API_SetAll(handle, E_API20_AIWDR_FINE, isoind);
        }
        if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
        {
            IQ_API_SetAll(handle, E_API20_WDR_CURVE_FULL, isoind);
        }
        if (handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE && handle->IQAPI20.PFC.u8DbgEn != 0)
        {
            for (i = 0; i < 16; i++)
            {
                handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_DBG_MODE] = 1;
            }
        }
    }
    return 0;
}

MS_S32 IQ_API_SetWdrLtm(iq_handle_t *handle, MS_U8 isoind)
{
    static const MS_U8 strongSynL[4] = {230, 154, 63, 30};
    static const MS_U8 strongSynC1[4] = {135, 90, 0, 0};
    static const MS_U16 strongSynC2[4] = {900, 600, 0, 0};
    MI_ISP_IQ_WdrLtmParam_t *pParam;
    IQ_WDRLOC_CFG *pCfg;
    INTP_LUT_IQ wdrSlopeMapping;
    MS_U8 dbgMode;
    int synLMax;
    int synC1Max;
    int synC2Max;
    int level;
    int i;
    int j;

    memset(&wdrSlopeMapping, 0, sizeof(wdrSlopeMapping));
    wdrSlopeMapping.u2NumOfPoints = 3;
    wdrSlopeMapping.i4Y[1] = 128;
    wdrSlopeMapping.i4Y[2] = 255;
    wdrSlopeMapping.i4X[1] = 40;
    wdrSlopeMapping.i4X[2] = 255;
    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[E_API_CALL_3D_RECONVERGE] != -1)
    {
        handle->D3DCount = handle->D3DCounterThr;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] != 1)
    {
        if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                pCfg = &handle->iq_api20.IQ_WDRLOC[i];
                pParam = handle->IQAPI20.WDR_LTM.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i] : &handle->IQAPI20.WDR_LTM.stManual.stParaAPI;
                level = handle->IQAPI20.WDR_LTM.enOpType == E_SS_IQ_OP_TYP_AUTO ? i : 16;
                pCfg->data[IQ_WDRLOC_BG1_BOXNUM] = handle->IQAPI20.WDR_LTM.u8CoarseBoxNum;
                pCfg->data[IQ_WDRLOC_BG2_BOXNUM] = handle->IQAPI20.WDR_LTM.u8FineBoxNum;
                pCfg->data[IQ_WDRLOC_BG2_LY3_BOXNUM] = handle->IQAPI20.WDR_LTM.u8MediumBoxNum;
                if (handle->IQAPI20.WDR_LTM.bDbgEn == E_SS_IQ_FALSE)
                {
                    if (handle->IQAPI20.PFC.bEnable == E_SS_IQ_FALSE || handle->IQAPI20.PFC.u8DbgEn == 0)
                    {
                        dbgMode = 0;
                    }
                    else
                    {
                        dbgMode = 1;
                    }
                }
                else
                {
                    dbgMode = 2;
                }
                pCfg->data[IQ_WDRLOC_DBG_MODE] = dbgMode;
                pCfg->data[IQ_WDRLOC_SYN_SLP] = IQ_UTILITY_InterpLutIq(wdrSlopeMapping, pParam->u8LocalStr);
                for (j = 0; j < 4; j++)
                {
                    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[E_STRONGER_WDR_LTM] == -1)
                    {
                        synLMax = handle->IQAPI20.u8LevelDefStr[level][j];
                        synC1Max = handle->IQAPI20.u8CoaseTMDefStr[level][j];
                        synC2Max = handle->IQAPI20.u16FineTMDefStr[level][j];
                    }
                    else
                    {
                        synLMax = strongSynL[j];
                        synC1Max = strongSynC1[j];
                        synC2Max = strongSynC2[j];
                    }
                    pCfg->data[IQ_WDRLOC_SYN_L + j] = IQ_UTILITY_Interp(0, 255, 0, synLMax, pParam->u8LevelStr);
                    pCfg->data[IQ_WDRLOC_SYN_C1 + j] = IQ_UTILITY_Interp(0, 255, 0, synC1Max, pParam->u8CoarseToneMapStr);
                    IQCFG_U16(*pCfg, IQ_WDRLOC_SYN_C2 + j * 2) = IQ_UTILITY_Interp(0, 255, 0, synC2Max, pParam->u8FineToneMapStr);
                }
                _IQ_API_LutGenWdrBGWeight(pParam->u8CoarseFltCoef, &pCfg->data[IQ_WDRLOC_BG1_WS], (MS_U16 *)&pCfg->data[IQ_WDRLOC_BG1_WV]);
                _IQ_API_LutGenWdrBG2Weight(pParam->u8FineFltCoef, &pCfg->data[IQ_WDRLOC_BG2_WS], (MS_U16 *)&pCfg->data[IQ_WDRLOC_BG2_WV]);
                _IQ_API_LutGenWdrBG2LY1Weight(pParam->u8FineFltCoef, pParam->u8LocalDetailEnhance, &pCfg->data[IQ_WDRLOC_BG2_LY1_WS], (MS_U16 *)&pCfg->data[IQ_WDRLOC_BG2_LY1_WV]);
                pCfg->data[IQ_WDRLOC_EN] = 1;
            }
        }
        else
        {
            CamOsMemcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
            if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_LOC, isoind);
            }
            if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_NR, isoind);
            }
            if (handle->IQAPI20.AIWDR_FINE.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_AIWDR_FINE, isoind);
            }
            if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_CURVE_FULL, isoind);
            }
            if (handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE && handle->IQAPI20.PFC.u8DbgEn != 0)
            {
                for (i = 0; i < 16; i++)
                {
                    handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_DBG_MODE] = 1;
                }
            }
        }
    }
    return 0;
}

MS_S32 IQ_API_SetWdrNr(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_WdrNrParam_t *pParam;
    int i;
    IQ_WDRLOC_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] != 1)
    {
        if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                pCfg = &handle->iq_api20.IQ_WDRLOC[i];
                pCfg->data[IQ_WDRLOC_NR_EN] = 1;
                pParam = handle->IQAPI20.WDR_NR.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i] : &handle->IQAPI20.WDR_NR.stManual.stParaAPI;
                pCfg->data[IQ_WDRLOC_NR_STR] = pParam->u8Strength;
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_NR_STR_MOT], pParam->u8NrStrMot, sizeof(pParam->u8NrStrMot));
                pCfg->data[IQ_WDRLOC_NR_SLP] = pParam->u8NrSlp;
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_NOISE_LEVEL_LUT_X], pParam->u8NoiseLevelLut_X, sizeof(pParam->u8NoiseLevelLut_X));
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_NOISE_LEVEL_LUT_Y], pParam->u16NoiseLevelLut_Y, sizeof(pParam->u16NoiseLevelLut_Y));
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_NR_NOS_MOT], pParam->u8NoiseLevelMot, sizeof(pParam->u8NoiseLevelMot));
                pCfg->data[IQ_WDRLOC_EN] = 1;
            }
        }
        else
        {
            CamOsMemcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
            if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_LOC, isoind);
            }
            if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_LTM, isoind);
            }
            if (handle->IQAPI20.AIWDR_FINE.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_AIWDR_FINE, isoind);
            }
            if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_CURVE_FULL, isoind);
            }
            if (handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE && handle->IQAPI20.PFC.u8DbgEn != 0)
            {
                for (i = 0; i < 16; i++)
                {
                    handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_DBG_MODE] = 1;
                }
            }
        }
    }
    return 0;
}

MS_S32 IQ_API_SetWdrCurveAdv(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetWdrCurveFull(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U16 *pCurve2;
    MI_U16 *pCurve1;
    u8 globalDarkToneEnhance;
    MI_ISP_IQ_WdrCurveFullParam_t *pParam;
    MS_U8 u8GlobalToneSft[63];
    MS_U16 u16Curve1[33];
    MS_U16 u16Curve2[33];
    MS_U16 u16GlobalToneLut[64];
    int i;
    int j;
    IQ_WDRLOC_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[E_API_CALL_3D_RECONVERGE] != -1)
    {
        handle->D3DCount = handle->D3DCounterThr;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] != 1)
    {
        if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                pCfg = &handle->iq_api20.IQ_WDRLOC[i];
                pParam = handle->IQAPI20.WDRCurveFull.enOpType[0] == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i] : &handle->IQAPI20.WDRCurveFull.stManual.stParaAPI;
                for (j = 0; j < 63; j++)
                {
                    u8GlobalToneSft[j] = IQ_MIN(pParam->u8GlobalToneSft[j] + 4, 19);
                }
                for (j = 0; j < 64; j++)
                {
                    u16GlobalToneLut[j] = pParam->u16GlobalToneLut[j] >> 4;
                }
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_FB_S], u8GlobalToneSft, sizeof(u8GlobalToneSft));
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_FB_S_HDR], u8GlobalToneSft, sizeof(u8GlobalToneSft));
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_FB_V], u16GlobalToneLut, sizeof(u16GlobalToneLut));
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_FB_V_HDR], u16GlobalToneLut, sizeof(u16GlobalToneLut));
            }
        }
        else
        {
            for (i = 0; i < 16; i++)
            {
                pCfg = &handle->iq_api20.IQ_WDRLOC[i];
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_FB_S], &handle->iq.IQ_WDRLOC[0].data[IQ_WDRLOC_FB_S], 63);
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_FB_S_HDR], &handle->iq.IQ_WDRLOC[0].data[IQ_WDRLOC_FB_S_HDR], 63);
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_FB_V], &handle->iq.IQ_WDRLOC[0].data[IQ_WDRLOC_FB_V], 128);
                CamOsMemcpy(&pCfg->data[IQ_WDRLOC_FB_V_HDR], &handle->iq.IQ_WDRLOC[0].data[IQ_WDRLOC_FB_V_HDR], 128);
            }
        }
        if (handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                pCurve1 = handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16Curve1;
                if (handle->IQAPI20.WDRCurveFull.enOpType[1] == E_SS_IQ_OP_TYP_AUTO)
                {
                    pCurve1 = handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i].u16Curve1;
                }
                CamOsMemcpy(u16Curve1, pCurve1, sizeof(u16Curve1));
                for (j = 0; j < 32; j++)
                {
                    IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C + j * 2) = u16Curve1[j] >> 4;
                }
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C + 32 * 2) = 0xfff;
            }
        }
        else
        {
            for (i = 0; i < 16; i++)
            {
                CamOsMemcpy(&handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_NONLINEAR_C], &handle->iq.IQ_WDRLOC[0].data[IQ_WDRLOC_NONLINEAR_C], 66);
            }
        }
        if (handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                pCfg = &handle->iq_api20.IQ_WDRLOC[i];
                pCurve2 = handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16Curve2;
                if (handle->IQAPI20.WDRCurveFull.enOpType[2] == E_SS_IQ_OP_TYP_AUTO)
                {
                    pCurve2 = handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i].u16Curve2;
                }
                CamOsMemcpy(u16Curve2, pCurve2, sizeof(u16Curve2));
                for (j = 0; j < 32; j++)
                {
                    IQCFG_U32(*pCfg, IQ_WDRLOC_LINEAR_C + j * 4) = (u32)u16Curve2[j] << 4;
                }
                IQCFG_U32(*pCfg, IQ_WDRLOC_LINEAR_C + 32 * 4) = 0xfffff;
            }
        }
        else if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                if (handle->IQAPI20.WDR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    globalDarkToneEnhance = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance;
                }
                else
                {
                    globalDarkToneEnhance = handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance;
                }
                CamOsMemcpy(&handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_LINEAR_C], &handle->iq.IQ_WDRLOC[IQ_MIN(globalDarkToneEnhance, 15)].data[IQ_WDRLOC_LINEAR_C], 132);
            }
        }
        else
        {
            for (i = 0; i < 16; i++)
            {
                CamOsMemcpy(&handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_LINEAR_C], &handle->iq.IQ_WDRLOC[0].data[IQ_WDRLOC_LINEAR_C], 132);
            }
        }
    }
    return 0;
}

MS_S32 IQ_API_SetAiWdrFine(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U16 aiBlendRatio;
    int i;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] != 1)
    {
        if (handle->IQAPI20.AIWDR_FINE.bEnable == E_SS_IQ_TRUE)
        {
            for (i = 0; i < 16; i++)
            {
                if (handle->IQAPI20.AIWDR_FINE.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    aiBlendRatio = handle->IQAPI20.AIWDR_FINE.stAuto.stParaAPI[i].u16AiBlendRatio;
                }
                else
                {
                    aiBlendRatio = handle->IQAPI20.AIWDR_FINE.stManual.stParaAPI.u16AiBlendRatio;
                }
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AIBG2_BLEND) = aiBlendRatio;
                handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_AIBG2_POS] = handle->IQAPI20.AIWDR_FINE.bSmoothEnable;
                handle->u8AIWDR_Scope = handle->IQAPI20.AIWDR_FINE.u8Strength;
                handle->u8AIWDR_Sigma_6 = IQ_MIN(handle->IQAPI20.AIWDR_FINE.u8LargeScopeStr, 10);
                handle->u8AIWDR_Sigma_1 = IQ_MIN(handle->IQAPI20.AIWDR_FINE.u8SmallScopeStr, 10);
                handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_EN] = 1;
            }
        }
        else
        {
            CamOsMemcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
            if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_LOC, isoind);
            }
            if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_NR, isoind);
            }
            if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_LTM, isoind);
            }
            if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
            {
                IQ_API_SetAll(handle, E_API20_WDR_CURVE_FULL, isoind);
            }
            if (handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE && handle->IQAPI20.PFC.u8DbgEn != 0)
            {
                for (i = 0; i < 16; i++)
                {
                    handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_DBG_MODE] = 1;
                }
            }
        }
    }
    return 0;
}

MS_S32 IQ_API_SetAiWdrCoarse(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetStitchLpf(iq_handle_t *handle)
{
    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    CamOsMemcpy(&handle->StitchParam, &handle->IQAPI20.STITCH, sizeof(MI_ISP_IQ_STITCH_LPF_TYPE_t));
    return 0;
}

static MS_U16 _IQ_API_AdaptGamma(MI_ISP_IQ_AdaptiveGammaType_t *pAdapt, MS_U32 blendRatio, int index, MS_U32 lut)
{
    if (pAdapt->bEnable == E_SS_IQ_TRUE)
    {
        if (blendRatio < 512)
        {
            lut = (lut * blendRatio + pAdapt->u16BTGamma[index] * (512 - blendRatio)) >> 9;
        }
        else
        {
            lut = (lut * (1024 - blendRatio) + pAdapt->u16DTGamma[index] * (blendRatio - 512)) >> 9;
        }
    }
    return IQ_MIN(lut, 1023);
}

MS_S32 IQ_API_SetGamaC2aIsp(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_RgbGammaParam_t *pParam;
    IQ_GAMA_C2A_ISP_CFG *pCfg;
    MS_U32 blendRatio;
    int i;
    int j;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[E_API_CALL_3D_RECONVERGE] != -1)
    {
        handle->D3DCount = handle->D3DCounterThr;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_GMA] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_GAMA_C2A_ISP[i].data[IQ_GAMA_C2A_ISP_EN] = 0;
        }
    }
    else if (handle->IQAPI20.GMA.bEnable == E_SS_IQ_TRUE)
    {
        blendRatio = handle->IqInput->nGMBlendRatio;
        blendRatio = blendRatio == 0 || blendRatio > 1025 ? 513 : blendRatio - 1;
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_GAMA_C2A_ISP[i];
            pParam = handle->IQAPI20.GMA.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.GMA.stAuto.stParaAPI[i] : &handle->IQAPI20.GMA.stManual.stParaAPI;
            for (j = 0; j < 256; j++)
            {
                IQCFG_U16(*pCfg, IQ_GAMA_C2A_ISP_LUT_R + j * 2) = _IQ_API_AdaptGamma(&handle->IQAPI20.ADAPT_GMA, blendRatio, j, pParam->u16LutR[j]);
                IQCFG_U16(*pCfg, IQ_GAMA_C2A_ISP_LUT_G + j * 2) = _IQ_API_AdaptGamma(&handle->IQAPI20.ADAPT_GMA, blendRatio, j, pParam->u16LutG[j]);
                IQCFG_U16(*pCfg, IQ_GAMA_C2A_ISP_LUT_B + j * 2) = _IQ_API_AdaptGamma(&handle->IQAPI20.ADAPT_GMA, blendRatio, j, pParam->u16LutB[j]);
            }
            pCfg->data[IQ_GAMA_C2A_ISP_EN] = 1;
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_GAMA_C2A_ISP, handle->iq.IQ_GAMA_C2A_ISP, sizeof(handle->iq_api20.IQ_GAMA_C2A_ISP));
    }
    return 0;
}

MS_S32 IQ_API_SetPfc(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_PfcParam_t *pParam;
    IQ_PFC_CFG *pCfg;
    MS_S32 i;
    MS_U8 u8DbgEn;
    MS_U16 u16PFCByY[14];
    MS_U8 u8PFCByHue[32];
    MS_U16 u16PFCByContrast[9];
    MS_U16 u16BLCCByY[14];
    MS_U8 u8BLCCByHue[32];
    MS_U16 u16BLCCByContrast[9];
    MS_U8 u8ByYSft[13];
    MS_U8 u8ByContrastSft[8];

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_PFC] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_PFC[i].data[IQ_PFC_EN] = 0;
        }
        return 0;
    }
    if (handle->IQAPI20.PFC.bEnable != E_SS_IQ_TRUE)
    {
        IQ_API_SetAll(handle, E_API20_WDR_LTM, isoind);
        return 0;
    }
    u8DbgEn = handle->IQAPI20.PFC.u8DbgEn;
    for (i = 0; i < 16; i++)
    {
        pCfg = &handle->iq_api20.IQ_PFC[i];
        pParam = handle->IQAPI20.PFC.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.PFC.stAuto.stParaAPI[i] : &handle->IQAPI20.PFC.stManual.stParaAPI;
        CamOsMemcpy(u16PFCByY, pParam->u16PFCByY, sizeof(u16PFCByY));
        CamOsMemcpy(u8PFCByHue, pParam->u8PFCByHue, sizeof(u8PFCByHue));
        CamOsMemcpy(u16PFCByContrast, pParam->u16PFCByContrast, sizeof(u16PFCByContrast));
        CamOsMemcpy(u16BLCCByY, pParam->u16BLCCByY, sizeof(u16BLCCByY));
        CamOsMemcpy(u8BLCCByHue, pParam->u8BLCCByHue, sizeof(u8BLCCByHue));
        CamOsMemcpy(u16BLCCByContrast, pParam->u16BLCCByContrast, sizeof(u16BLCCByContrast));
        CamOsMemcpy(u8ByYSft, pParam->u8ByYSft, sizeof(u8ByYSft));
        CamOsMemcpy(u8ByContrastSft, pParam->u8ByContrastSft, sizeof(u8ByContrastSft));
        if (u8DbgEn)
        {
            handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_DBG_MODE] = 1;
            pCfg->data[IQ_PFC_DBG_MODE] = u8DbgEn - 1;
        }
        else if (handle->IQAPI20.WDR_LTM.bEnable && handle->IQAPI20.WDR_LTM.bDbgEn)
        {
            handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_DBG_MODE] = 2;
            pCfg->data[IQ_PFC_DBG_MODE] = 0;
        }
        else
        {
            handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_DBG_MODE] = 0;
            pCfg->data[IQ_PFC_DBG_MODE] = 0;
        }
        pCfg->data[IQ_PFC_KERNEL] = pParam->u8MaskSel;
        pCfg->data[IQ_PFC_USTR] = pParam->u8UStrength;
        pCfg->data[IQ_PFC_VSTR] = pParam->u8VStrength;
        pCfg->data[IQ_PFC_USTR_HCLIP] = pParam->u8UStrengthLimit;
        pCfg->data[IQ_PFC_VSTR_HCLIP] = pParam->u8VStrengthLimit;
        CamOsMemcpy(&pCfg->data[IQ_PFC_VARL_V], u16PFCByY, sizeof(u16PFCByY));
        CamOsMemcpy(&pCfg->data[IQ_PFC_HUE_STR], u8PFCByHue, sizeof(u8PFCByHue));
        CamOsMemcpy(&pCfg->data[IQ_PFC_DR_V], u16PFCByContrast, sizeof(u16PFCByContrast));
        CamOsMemcpy(&pCfg->data[IQ_PFC_VARL_V2], u16BLCCByY, sizeof(u16BLCCByY));
        CamOsMemcpy(&pCfg->data[IQ_PFC_HUE_STR2], u8BLCCByHue, sizeof(u8BLCCByHue));
        CamOsMemcpy(&pCfg->data[IQ_PFC_DR_V2], u16BLCCByContrast, sizeof(u16BLCCByContrast));
        CamOsMemcpy(&pCfg->data[IQ_PFC_VARL_S], u8ByYSft, sizeof(u8ByYSft));
        CamOsMemcpy(&pCfg->data[IQ_PFC_DR_S], u8ByContrastSft, sizeof(u8ByContrastSft));
        pCfg->data[IQ_PFC_EN] = 1;
    }
    return 0;
}

MS_S32 IQ_API_SetPfcEx(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetDefog(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_DefogParam_t *pParam;
    MS_U16 u16ATMColor[3];
    int i;
    MS_U8 u8StrengthByYSft[6];
    MS_U16 u16StrengthByY[7];
    IQ_DEFOG_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DEFOG] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_DEFOG[i].data[IQ_DEFOG_EN] = 0;
        }
    }
    else if (handle->IQAPI20.DEFOG.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_DEFOG[i];
            pParam = handle->IQAPI20.DEFOG.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.DEFOG.stAuto.stParaAPI[i] : &handle->IQAPI20.DEFOG.stManual.stParaAPI;
            CamOsMemcpy(u16StrengthByY, pParam->u16StrengthByY, sizeof(u16StrengthByY));
            CamOsMemcpy(u8StrengthByYSft, pParam->u8StrengthByYSft, sizeof(u8StrengthByYSft));
            CamOsMemcpy(u16ATMColor, pParam->u16ATMColor, sizeof(u16ATMColor));
            CamOsMemcpy(&pCfg->data[IQ_DEFOG_DCM_V], u16StrengthByY, sizeof(u16StrengthByY));
            CamOsMemcpy(&pCfg->data[IQ_DEFOG_DCM_S], u8StrengthByYSft, sizeof(u8StrengthByYSft));
            IQCFG_U16(*pCfg, IQ_DEFOG_ATMR) = u16ATMColor[0];
            IQCFG_U16(*pCfg, IQ_DEFOG_ATMG) = u16ATMColor[1];
            IQCFG_U16(*pCfg, IQ_DEFOG_ATMB) = u16ATMColor[2];
            pCfg->data[IQ_DEFOG_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetRgbir(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetThermalIR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetR2Y(iq_handle_t *handle, MS_U8 isoind)
{
    int i;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_R2Y] == 1)
    {
        handle->iq_api20.IQ_R2Y[0].data[IQ_R2Y_EN] = 0;
        return 0;
    }
    if (handle->IQAPI20.R2Y.bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    handle->iq_api20.IQ_R2Y[0].data[IQ_R2Y_Y_ADD_16_POST_EN] = handle->IQAPI20.R2Y.stManual.stParaAPI.u8AddY16;
    for (i = 0; i < 9; i++)
    {
        IQCFG_U16(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_COEFF + i * 2) = handle->IQAPI20.R2Y.stManual.stParaAPI.u16Matrix[i];
    }
    handle->iq_api20.IQ_R2Y[0].data[IQ_R2Y_EN] = 1;
    return 0;
}

MS_S32 IQ_API_SetColortrans(iq_handle_t *handle, MS_U8 isoind)
{
    int m;
    int i;
    int k;
    MS_S32 in;
    MS_S32 y2r[3][3] = {{256, 0, 359}, {256, -88, -183}, {256, 453, 0}};
    MS_S32 r2y[3][3] = {{77, 150, 29}, {-43, -85, 128}, {128, -107, -21}};
    MS_S32 limit2Full[3][3] = {{256, 0, 0}, {0, 290, 0}, {0, 0, 290}};
    MI_U16 y_OFST;
    MI_U16 u_OFST;
    MI_U16 v_OFST;
    MI_ISP_IQ_Bool_e enable;
    MS_S32 matrix[9] = {0};
    MS_S32 matrix2[9] = {0};
    int j;
    MI_ISP_IQ_ColorTransParam_t *pManual;

    pManual = &handle->IQAPI20.COLORTRANS.stManual.stParaAPI;
    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    enable = handle->IQAPI20.COLORTRANS_EX.bEnable;
    if (enable == E_SS_IQ_TRUE)
    {
        return 0;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_COLORTRANS] == 1)
    {
        handle->iq_api20.IQ_COLORTRANS[0].data[IQ_COLORTRANS_MIX_EN] = 0;
        return 0;
    }
    if (enable != E_SS_IQ_FALSE)
    {
        return 0;
    }
    if (handle->IQAPI20.COLORTRANS.bEnable != E_SS_IQ_TRUE)
    {
        for (j = 0; j < 16; j++)
        {
            handle->iq_api20.IQ_YCUVM10[j].data[IQ_YC10_EN] = 1;
            handle->iq_api20.IQ_YCUVM10[j].data[IQ_YC10_OFFSET] = 0;
            handle->iq_api20.IQ_YCUVM10[j].data[IQ_YC10_GAIN] = 64;
        }
        handle->iq_api20.IQ_COLORTRANS[0].data[IQ_COLORTRANS_MIX_EN] = 0;
        return 0;
    }
    y_OFST = pManual->u16Y_OFST;
    u_OFST = pManual->u16U_OFST;
    v_OFST = pManual->u16V_OFST;
    for (i = 0; i < 9; i++)
    {
        r2y[i / 3][i % 3] = IQ_UTILITY_TwoComp2Int(pManual->u16Matrix[i], 511);
    }
    for (j = 0; j < 3; j++)
    {
        for (k = 0; k < 3; k++)
        {
            for (m = 0; m < 3; m++)
            {
                matrix[j * 3 + k] += IQ_UTILITY_RoundRSl(r2y[j][m] * y2r[m][k], 8);
            }
        }
    }
    for (j = 0; j < 3; j++)
    {
        for (k = 0; k < 3; k++)
        {
            for (m = 0; m < 3; m++)
            {
                matrix2[j * 3 + k] += IQ_UTILITY_RoundRSl(limit2Full[m][k] * matrix[j * 3 + k], 8);
            }
        }
    }
    for (j = 0; j < 16; j++)
    {
        handle->iq_api20.IQ_YCUVM10[j].data[IQ_YC10_EN] = 1;
        handle->iq_api20.IQ_YCUVM10[j].data[IQ_YC10_OFFSET] = 192;
        handle->iq_api20.IQ_YCUVM10[j].data[IQ_YC10_GAIN] = 74;
    }
    IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_Y_OFFSET) = y_OFST;
    IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_U_OFFSET) = u_OFST;
    IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_V_OFFSET) = v_OFST;
    for (j = 0; j < 9; j++)
    {
        in = IQ_CLIP(matrix2[j], -512, 511);
        IQCFG_S16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M + j * 2) = IQ_UTILITY_IntertoTwosComplement(in);
    }
    handle->iq_api20.IQ_COLORTRANS[0].data[IQ_COLORTRANS_MIX_EN] = 1;
    return 0;
}

MS_S32 IQ_API_SetColortransEx(iq_handle_t *handle, MS_U8 isoind)
{
    static const MS_U16 ctMatrix[6][10] = {
  {256, 0, 0, 0, 256, 0, 0, 0, 256},
  {256, 0, 0, 0, 290, 0, 0, 0, 290},
  {220, 994, 970, 0, 261, 29, 0, 19, 262, 64},
  {256, 990, 962, 0, 295, 33, 0, 22, 297},
  {220, 991, 994, 0, 258, 16, 0, 22, 263, 64},
  {256, 987, 990, 0, 293, 18, 0, 25, 299},
 };
    MS_U8 type = 0;
    int i;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.COLORTRANS_EX.bEnable == E_SS_IQ_TRUE)
    {
        handle->iq_api20.IQ_COLORTRANS[0].data[IQ_COLORTRANS_MIX_EN] = 1;
        type = handle->IQAPI20.COLORTRANS_EX.stManual.stParaAPI.u8Type;
        if (type > 5)
        {
            type = 0;
        }
    }
    else if (handle->IQAPI20.COLORTRANS.bEnable == E_SS_IQ_FALSE)
    {
        handle->iq_api20.IQ_COLORTRANS[0].data[IQ_COLORTRANS_MIX_EN] = 0;
    }
    else
    {
        return 0;
    }
    for (i = 0; i < 10; i++)
    {
        IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M + i * 2) = ctMatrix[type][i];
    }
    for (i = 0; i < 16; i++)
    {
        handle->iq_api20.IQ_YCUVM10[i].data[IQ_YC10_EN] = 1;
        handle->iq_api20.IQ_YCUVM10[i].data[IQ_YC10_OFFSET] = type == 0 ? 0 : 192;
        handle->iq_api20.IQ_YCUVM10[i].data[IQ_YC10_GAIN] = type == 0 ? 64 : 74;
    }
    return 0;
}

MS_S32 IQ_API_SetRoi(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetHdr(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_HdrParam_t *pParam;
    int i;
    IQ_HDR_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HDR_EX] == 1 || handle->IQAPI20.HDR_EX.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 255)
        {
            IQ_API_SetAll(handle, E_API20_HDR_EX, 255);
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_HDR, handle->iq.IQ_HDR, sizeof(handle->iq_api20.IQ_HDR));
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HDR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_HDR[i].data[IQ_HDR_EN] = 0;
        }
    }
    else if (handle->IQAPI20.HDR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_HDR[i];
            pParam = handle->IQAPI20.HDR.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.HDR.stAuto.stParaAPI[i] : &handle->IQAPI20.HDR.stManual.stParaAPI;
            IQCFG_U16(*pCfg, IQ_HDR_YWT_TH1) = pParam->u16YwtTh1;
            IQCFG_U16(*pCfg, IQ_HDR_YWT_TH2) = pParam->u16YwtTh2;
            CamOsMemcpy(&pCfg->data[IQ_HDR_NOISE_LEVEL], pParam->u16NoiseLevel, sizeof(pParam->u16NoiseLevel));
            pCfg->data[IQ_HDR_L_BLEND_V] = pParam->u8YSrcStr[0];
            pCfg->data[IQ_HDR_S_BLEND_V] = pParam->u8YSrcStr[1];
            pCfg->data[IQ_HDR_BNR_FILTER_STR] = pParam->u8NrStr;
            pCfg->data[IQ_HDR_BNR_PREFLT_STR] = pParam->u8NrPreStr;
            IQCFG_U16(*pCfg, IQ_HDR_YWT_NR_TH1) = pParam->u16NrYTh1;
            IQCFG_U16(*pCfg, IQ_HDR_YWT_NR_TH2) = pParam->u16NrYTh2;
            CamOsMemcpy(&pCfg->data[IQ_HDR_BNR_LUMA_GAIN_Y], pParam->u8NrYGain, sizeof(pParam->u8NrYGain));
            CamOsMemcpy(&pCfg->data[IQ_HDR_BNR_LUMA_DIST_X], pParam->u8NrYSft, sizeof(pParam->u8NrYSft));
            pCfg->data[IQ_HDR_BNR_WEI_X] = pParam->u8NrKernelStr;
            CamOsMemcpy(&pCfg->data[IQ_HDR_BNR_WEI_Y], pParam->u8NrKernelStrWei, sizeof(pParam->u8NrKernelStrWei));
            CamOsMemcpy(&pCfg->data[IQ_HDR_MOTIONL_ADJ_X], pParam->u8MotAdjSft1, sizeof(pParam->u8MotAdjSft1));
            CamOsMemcpy(&pCfg->data[IQ_HDR_MOTIONL_ADJ_Y], pParam->u16MotAdj1, sizeof(pParam->u16MotAdj1));
            CamOsMemcpy(&pCfg->data[IQ_HDR_MOTIONP_ADJ_Y], pParam->u16MotAdj2, sizeof(pParam->u16MotAdj2));
            CamOsMemcpy(&pCfg->data[IQ_HDR_MOTIONN_ADJ_Y], pParam->u16MotAdj3, sizeof(pParam->u16MotAdj3));
            CamOsMemcpy(&pCfg->data[IQ_HDR_BLEND_RATIO_Y], pParam->u16MoLuBlendY, sizeof(pParam->u16MoLuBlendY));
            CamOsMemcpy(&pCfg->data[IQ_HDR_BLEND_RATIO_X], pParam->u8MoLuBlendSft, sizeof(pParam->u8MoLuBlendSft));
            pCfg->data[IQ_HDR_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetHdrEx(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U16 postGain;
    int i;
    MI_ISP_IQ_HdrExParam_t *pManual;
    IQ_HDR_CFG *pCfg;

    pManual = &handle->IQAPI20.HDR_EX.stManual.stParaAPI;
    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HDR] == 1 || handle->IQAPI20.HDR.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 255)
        {
            IQ_API_SetAll(handle, E_API20_HDR, 255);
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_HDR, handle->iq.IQ_HDR, sizeof(handle->iq_api20.IQ_HDR));
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HDR] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_HDR[i].data[IQ_HDR_EN] = 0;
        }
    }
    else if (handle->IQAPI20.HDR_EX.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            pCfg = &handle->iq_api20.IQ_HDR[i];
            pCfg->data[IQ_HDR_DBG_MODE] = pManual->bDbgEn;
            pCfg->data[IQ_HDR_DYN_RATIO_EN] = pManual->bDynRatioEn;
            pCfg->data[IQ_HDR_BNR_EN] = pManual->bNrEn;
            pCfg->data[IQ_HDR_C_REF_SEL] = pManual->u8DynRatioSrcSel;
            pCfg->data[IQ_HDR_Y_SRC_SEL] = pManual->u8YSrcSel;
            pCfg->data[IQ_HDR_NOISE_LEVEL_LUMA_SEL] = pManual->u8NoiseLevelSrcSel;
            pCfg->data[IQ_HDR_MOTION_MAXVAL_MODE] = pManual->u8MotMaxVal;
            CamOsMemcpy(&pCfg->data[IQ_HDR_MOTIONP_ADJ_X], pManual->u8MotAdjSft2, sizeof(pManual->u8MotAdjSft2));
            CamOsMemcpy(&pCfg->data[IQ_HDR_MOTIONN_ADJ_X], pManual->u8MotAdjSft2, sizeof(pManual->u8MotAdjSft2));
            pCfg->data[IQ_HDR_Y_SRC_SCALE] = pManual->u8MotScale;
            postGain = pManual->u16PostGain;
            pCfg->data[IQ_HDR_EN] = 1;
            IQCFG_U16(*pCfg, IQ_HDR_AE_GAIN) = postGain;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetLsc(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    int j;
    IQ_LSC_CFG *pCfg;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_LSC] == 1)
    {
        handle->iq_api20.IQ_LSC[0].data[IQ_LSC_EN] = 0;
        handle->iq_api20.IQ_LSC[1].data[IQ_LSC_EN] = 0;
        handle->iq_api20.IQ_LSC[2].data[IQ_LSC_EN] = 0;
    }
    else if (handle->IQAPI20.LSC.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < 3; i++)
        {
            pCfg = &handle->iq_api20.IQ_LSC[i];
            IQCFG_U16(*pCfg, IQ_LSC_CENTER_X) = handle->IQAPI20.LSC.u16CenterX;
            IQCFG_U16(*pCfg, IQ_LSC_CENTER_Y) = handle->IQAPI20.LSC.u16CenterY;
            IQCFG_U16(*pCfg, IQ_LSC_RATE_X) = handle->IQAPI20.LSC.u16RateX;
            IQCFG_U16(*pCfg, IQ_LSC_RATE_Y) = handle->IQAPI20.LSC.u16RateY;
            pCfg->data[IQ_LSC_SHIFT] = handle->IQAPI20.LSC.u8Shift;
            for (j = 0; j < 32; j++)
            {
                IQCFG_U16(*pCfg, IQ_LSC_R_GAIN_TABLE + j * 2) = handle->IQAPI20.LSC.u16RGainTable[i * 32 + j];
                IQCFG_U16(*pCfg, IQ_LSC_G_GAIN_TABLE + j * 2) = handle->IQAPI20.LSC.u16GGainTable[i * 32 + j];
                IQCFG_U16(*pCfg, IQ_LSC_B_GAIN_TABLE + j * 2) = handle->IQAPI20.LSC.u16BGainTable[i * 32 + j];
            }
            pCfg->data[IQ_LSC_EN] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API_SetLscCtrl(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

static void _IQ_API_AlscDeltaLut(MI_ISP_IQ_AlscType_t *pAlsc)
{
    static const MS_U8 halfLutX[16][13] = {
  {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4},
  {2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 8},
  {2, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 8, 8},
  {2, 2, 2, 2, 2, 2, 4, 4, 4, 4, 8, 8, 8},
  {2, 2, 2, 2, 2, 2, 2, 2, 4, 8, 8, 8, 8},
  {1, 1, 2, 4, 4, 4, 4, 4, 4, 4, 4, 8, 8},
  {1, 1, 2, 2, 2, 4, 4, 4, 4, 4, 8, 8, 8},
  {1, 1, 2, 2, 2, 2, 2, 4, 4, 8, 8, 8, 8},
  {1, 1, 1, 1, 2, 2, 4, 4, 4, 8, 8, 8, 8},
  {1, 1, 1, 1, 4, 4, 4, 4, 4, 4, 8, 8, 8},
  {1, 1, 1, 1, 1, 1, 2, 4, 8, 8, 8, 8, 8},
  {1, 1, 1, 1, 1, 1, 2, 4, 4, 4, 8, 8, 16},
  {1, 1, 1, 1, 1, 1, 1, 1, 4, 8, 8, 8, 16},
  {1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 16, 16},
  {1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 8, 16, 16},
  {1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 8, 16, 16}
 };
    static const MS_U8 halfLutY[16][8] = {
  {4, 4, 4, 4, 4, 4, 4, 4},
  {4, 4, 4, 4, 4, 4, 4, 4},
  {2, 2, 4, 4, 4, 4, 4, 8},
  {2, 2, 4, 4, 4, 4, 4, 8},
  {2, 2, 2, 2, 4, 4, 8, 8},
  {2, 2, 2, 2, 4, 4, 8, 8},
  {1, 1, 2, 4, 4, 4, 8, 8},
  {1, 1, 2, 4, 4, 4, 8, 8},
  {1, 1, 2, 2, 2, 8, 8, 8},
  {1, 1, 2, 2, 2, 8, 8, 8},
  {1, 1, 1, 1, 4, 8, 8, 8},
  {1, 1, 1, 1, 4, 8, 8, 8},
  {1, 1, 1, 1, 4, 4, 4, 16},
  {1, 1, 1, 1, 4, 4, 4, 16},
  {1, 1, 1, 1, 2, 2, 8, 16},
  {1, 1, 1, 1, 2, 2, 8, 16}
 };
    int mode = pAlsc->u8DeltaMode < 16 ? pAlsc->u8DeltaMode : 0;
    int i;

    for (i = 0; i < 13; i++)
    {
        pAlsc->u8DeltaLutX[i] = halfLutX[mode][i];
        pAlsc->u8DeltaLutX[25 - i] = halfLutX[mode][i];
    }
    for (i = 0; i < 8; i++)
    {
        pAlsc->u8DeltaLutY[i] = halfLutY[mode][i];
        pAlsc->u8DeltaLutY[15 - i] = halfLutY[mode][i];
    }
}

MS_S32 IQ_API_SetAlsc(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_AlscType_t *pAlsc = &handle->IQAPI20.ALSC;
    IQ_ALSC_CFG *pCfg;
    int rowSize;
    int i;
    int j;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_ALSC] == 1 || pAlsc->bEnable == E_SS_IQ_FALSE)
    {
        for (i = 0; i < 3; i++)
        {
            handle->iq_api20.IQ_ALSC[i].data[IQ_ALSC_EN] = 0;
        }
        return 0;
    }
    if (pAlsc->bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    if (pAlsc->u8GridX == 0 || pAlsc->u8GridX > 27 || pAlsc->u8GridY == 0 || pAlsc->u8GridY > 17)
    {
        return -1;
    }
    handle->uALSCTblW = pAlsc->u8GridX;
    handle->uALSCTblH = pAlsc->u8GridY;
    if (pAlsc->bDeltaModeAdvEn == E_SS_IQ_FALSE && pAlsc->u8GridX == 27 && pAlsc->u8GridY == 17)
    {
        _IQ_API_AlscDeltaLut(pAlsc);
    }
    rowSize = handle->uALSCTblW * sizeof(MI_U16);
    for (i = 0; i < 3; i++)
    {
        pCfg = &handle->iq_api20.IQ_ALSC[i];
        pCfg->data[IQ_ALSC_GTBL_WIDTH_M1] = pAlsc->u8GridX - 1;
        pCfg->data[IQ_ALSC_GTBL_HEIGHT_M1] = pAlsc->u8GridY - 1;
        IQCFG_U16(*pCfg, IQ_ALSC_CCT_THR) = pAlsc->u16CCTthr[i];
        CamOsMemcpy(&pCfg->data[IQ_ALSC_DEL_X_LUT], pAlsc->u8DeltaLutX, sizeof(pAlsc->u8DeltaLutX));
        CamOsMemcpy(&pCfg->data[IQ_ALSC_DEL_Y_LUT], pAlsc->u8DeltaLutY, sizeof(pAlsc->u8DeltaLutY));
        for (j = 0; j < handle->uALSCTblH; j++)
        {
            CamOsMemcpy(&pCfg->data[IQ_ALSC_R_GAIN_TABLE + j * rowSize], &pAlsc->u16TableR[i][j * 27], rowSize);
            CamOsMemcpy(&pCfg->data[IQ_ALSC_G_GAIN_TABLE + j * rowSize], &pAlsc->u16TableG[i][j * 27], rowSize);
            CamOsMemcpy(&pCfg->data[IQ_ALSC_B_GAIN_TABLE + j * rowSize], &pAlsc->u16TableB[i][j * 27], rowSize);
        }
        pCfg->data[IQ_ALSC_EN] = 1;
    }
    return 0;
}

MS_S32 IQ_API_SetAlscCtrl(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetEffect(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetDummy(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_DummyAttr_t *pParam;
    IQ_WDRLOC_CFG *pCfg;
    int sigma;
    int i;
    int j;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        handle->bAIBNR_INFO_Changed = 1;
        return -1;
    }
    for (i = 0; i < 16; i++)
    {
        pCfg = &handle->iq_api20.IQ_WDRLOC[i];
        pParam = handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO ? &handle->IQAPI20.DUMMY.stAuto.stParaAPI[i] : &handle->IQAPI20.DUMMY.stManual.stParaAPI;
        for (j = 0; j < 3; j++)
        {
            sigma = 256;
            if (handle->IQAPI20.DUMMY.bEnable == E_SS_IQ_TRUE && pParam->s16Dummy2[j + 1] >= 0)
            {
                sigma = IQ_MIN(0x1000 / IQ_CLIP(pParam->s16Dummy2[j + 1], 1, 256), 0xfff);
            }
            IQCFG_U16(*pCfg, IQ_WDRLOC_BG1_SIGMA + j * 2) = sigma;
        }
    }
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_WDRLOC);
    handle->bAIBNR_INFO_Changed = 1;
    return 0;
}

static MS_S32 _IQ_API_DummyValue(MS_S16 val, MS_S32 def, MS_S32 min, MS_S32 max)
{
    return val == -1 ? def : IQ_CLIP(val, min, max);
}

MS_S32 IQ_API_SetDummyEx(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_DummyExAttr_t *pParam = &handle->IQAPI20.DUMMY_EX.stManual.stParaAPI;
    const INTP_LUT_IQ *pKeepLumaLut = &handle->strWDRCurveKeepLumaInitLUT;
    MS_S16 *dummy = pParam->s16DummyEx2;
    MS_S32 keepLuma;
    int i;

    if (handle->iq_op == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE)
    {
        if (pParam->s16DummyEx0[E_FORCE_3D_RECONVERGE] != -1)
        {
            handle->bIsRetrigger = 1;
        }
        handle->uNEHdrIsoIndexEn = _IQ_API_DummyValue(dummy[0], 0, 0, 1);
        handle->uLogOutputMode = _IQ_API_DummyValue(dummy[1], E_IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE, E_IQ_LOG_MODE_DISABLE, E_IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE);
        handle->u2LogOutputRatioBase = _IQ_API_DummyValue(dummy[2], 16, 1, 256);
        handle->uEnLogDebugMsg = _IQ_API_DummyValue(dummy[3], 0, 0, 1);
        handle->uEnInsideWDRCurve2 = _IQ_API_DummyValue(dummy[4], 1, 0, 1);
        if (dummy[5] == -1)
        {
            CamOsMemcpy(handle->D3DPercentLUT, handle->D3DPercentLUTInit, sizeof(handle->D3DPercentLUT));
        }
        else
        {
            for (i = 0; i < 16; i++)
            {
                handle->D3DPercentLUT[i] = dummy[i + 6];
            }
        }
        handle->uEnWBGCheckTNRReconverge = _IQ_API_DummyValue(dummy[22], 0, 0, 1);
        handle->D3DCounterThr = _IQ_API_DummyValue(dummy[23], 3, 0, 255);
        if (dummy[26] == -1)
        {
            handle->u4FCurveMaxRatio = 0x10000;
        }
        else
        {
            handle->u4FCurveMaxRatio = IQ_CLIP((MS_U32)dummy[26] << 10, 0x400, 0x80000);
            handle->uFCurveSmoEnInit = 0;
        }
        if (dummy[27] != -1)
        {
            for (i = 0; i < 16; i++)
            {
                handle->strWDRCurveKeepLumaLUT.i4Y[i] = IQ_CLIP(dummy[i + 28] * 256, 0, 0xffff);
            }
            pKeepLumaLut = &handle->strWDRCurveKeepLumaLUT;
            handle->uFCurveSmoEnInit = 0;
        }
        if (pParam->s16DummyEx4 == 1)
        {
            for (i = 0; i < 16; i++)
            {
                handle->iq_api20.IQ_WDRLOC[i].data[IQ_WDRLOC_STRENGTH] = 255;
            }
        }
    }
    else
    {
        handle->uLogOutputMode = E_IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE;
        handle->uEnLogDebugMsg = 0;
        handle->uNEHdrIsoIndexEn = 0;
        handle->u2LogOutputRatioBase = 16;
        handle->uEnInsideWDRCurve2 = 1;
        CamOsMemcpy(handle->D3DPercentLUT, handle->D3DPercentLUTInit, sizeof(handle->D3DPercentLUT));
        handle->D3DCounterThr = 3;
        handle->u4FCurveMaxRatio = 0x10000;
        handle->uEnWBGCheckTNRReconverge = 0;
    }
    keepLuma = IQ_UTILITY_InterpLutIq(*pKeepLumaLut, handle->u4CurTotalHDRRatioVal);
    handle->u4WDRCurveKeepLuma = IQ_CLIP(keepLuma, 0, 0xffff);
    IQ_API_SetWdrLtm(handle, isoind);
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_LOG);
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_WDRLOC);
    return 0;
}

MS_S32 IQ_API_SetTemp(iq_handle_t *handle, MS_U8 isoind)
{
    handle->pIQ_IQTrigger(handle, IQ_PA_ALL, E_BLKMAX);
    return 0;
}

MS_S32 IQ_API_SetDarkframe(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetCSA(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetWDRCurveAlignHDRtoLDR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API_SetWDRCurveAlignLDRtoHDR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

int IQ_API_CaliObcApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size)
{
    MI_ISP_IQ_DobcType_t *pDobc = &iq_handle->IQAPI20.DOBC;
    OBC_CALI_DATA_V3 *pCali = pData;
    MS_S32 ret;
    int i;

    if ((s8)pCali->strHeader.u4Version != 3)
    {
        return -1;
    }
    if (u32Size < sizeof(*pCali))
    {
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    pDobc->bEnable = E_SS_IQ_TRUE;
    pDobc->enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i < 16; i++)
    {
        pDobc->stAuto.stParaAPI[i].u16ValR = pCali->result[i].u2R;
        pDobc->stAuto.stParaAPI[i].u16ValGr = pCali->result[i].u2Gr;
        pDobc->stAuto.stParaAPI[i].u16ValGb = pCali->result[i].u2Gb;
        pDobc->stAuto.stParaAPI[i].u16ValB = pCali->result[i].u2B;
    }
    pDobc->stManual.stParaAPI.u16ValR = pCali->result[0].u2R;
    pDobc->stManual.stParaAPI.u16ValGr = pCali->result[0].u2Gr;
    pDobc->stManual.stParaAPI.u16ValGb = pCali->result[0].u2Gb;
    pDobc->stManual.stParaAPI.u16ValB = pCali->result[0].u2B;
    ret = IQ_API_SetDobc(iq_handle, iq_handle->iq_info3a.iq_ind_now);
    iq_handle->IQAPI20.APITrigger.APICHK[E_API20_DOBC] = 1;
    return ret;
}

int IQ_API_CaliAlscApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = pData;
    ALSC_CALI_DATA_V5 *pCaliData = pData;
    ALSC_CALI_DATA_V5 *data;
    MS_U8 calibration_version = pHeader->u4Version;
    MS_U8 idx;
    MS_U8 ind;
    MS_U8 idxTotal = 0;
    MS_U8 idxResult[3] = {0};
    MS_U8 idxAlscRel[3] = {0, 1, 2};
    MS_U16 idxAlscRelCctThr[3] = {0, 1, 2};
    MS_U16 idxAlscRelCctThrMap[3] = {0, 1, 2};
    MS_U8 flag[3] = {0};
    MS_U32 offset;
    MS_U32 u32TableSize;
    MS_U8 u8CctNum;
    MS_U8 u8GridX;
    MS_U8 u8GridY;
    MS_U8 u8DelLutSize;

    if (calibration_version != 5)
    {
        return -1;
    }
    data = ISP_SYS_MemCalloc(1, sizeof(ALSC_CALI_DATA_V5));
    if (data == NULL)
    {
        return -1;
    }
    u8CctNum = pCaliData->strHeader.u4Rsvd[0];
    u8GridX = pCaliData->strHeader.u4Rsvd[1] & 0xff;
    u8GridY = (pCaliData->strHeader.u4Rsvd[1] >> 8) & 0xff;
    u32TableSize = u8GridX * u8GridY;
    u8DelLutSize = u8GridX > u8GridY ? u8GridX : u8GridY;
    if (u8CctNum > 3)
    {
        ret = -1;
    }
    if (u8GridX > 27)
    {
        ret = -1;
    }
    if (u8GridY > 17)
    {
        ret = -1;
    }
    if (u32TableSize == 0)
    {
        ret = -1;
    }
    if (ret == 0 && u32Size < sizeof(ISP_CALI_HEADER) + u8CctNum * (sizeof(ALSC_CALI_CTRL) + 4 + u32TableSize * 3 * sizeof(U16) + u8DelLutSize * 2))
    {
        ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    if (ret != 0)
    {
        ISP_SYS_MemRelease(&data);
        return ret;
    }
    data->param = ISP_SYS_MemCalloc(u8CctNum, sizeof(ALSC_CALI_CTRL));
    data->result = ISP_SYS_MemCalloc(u8CctNum, sizeof(ALSC_CALI_INFO_V5));
    if (data->param == NULL || data->result == NULL)
    {
        u8CctNum = 0;
        ret = -1;
        goto RELEASE;
    }
    for (idx = 0; idx < u8CctNum; idx++)
    {
        data->result[idx].u2Tbl = (U16 **)IQ_UTILITY_Callocate2dArray(3, u32TableSize, sizeof(U16));
        data->result[idx].uDelLUT[0] = ISP_SYS_MemCalloc(u8DelLutSize, sizeof(U8));
        data->result[idx].uDelLUT[1] = ISP_SYS_MemCalloc(u8DelLutSize, sizeof(U8));
        if (data->result[idx].u2Tbl == NULL || data->result[idx].uDelLUT[0] == NULL || data->result[idx].uDelLUT[1] == NULL)
        {
            ret = -1;
        }
    }
    if (ret != 0)
    {
        goto RELEASE;
    }
    CamOsMemcpy(&data->strHeader, &pCaliData->strHeader, sizeof(ISP_CALI_HEADER));
    offset = sizeof(ISP_CALI_HEADER);
    for (idx = 0; idx < u8CctNum; idx++)
    {
        CamOsMemcpy(&data->param[idx], (MS_U8 *)pData + offset, sizeof(ALSC_CALI_CTRL));
        offset += sizeof(ALSC_CALI_CTRL);
    }
    for (idx = 0; idx < u8CctNum; idx++)
    {
        CamOsMemcpy(&data->result[idx].uFlag, (MS_U8 *)pData + offset, sizeof(U8));
        offset += 2;
        CamOsMemcpy(&data->result[idx].u2CCT, (MS_U8 *)pData + offset, sizeof(U16));
        offset += 2;
        CamOsMemcpy(data->result[idx].u2Tbl[0], (MS_U8 *)pData + offset, u32TableSize * 3 * sizeof(U16));
        offset += u32TableSize * 3 * sizeof(U16);
        CamOsMemcpy(data->result[idx].uDelLUT[0], (MS_U8 *)pData + offset, u8DelLutSize);
        offset += u8DelLutSize;
        CamOsMemcpy(data->result[idx].uDelLUT[1], (MS_U8 *)pData + offset, u8DelLutSize);
        offset += u8DelLutSize;
    }
    for (idx = 0; idx < u8CctNum; idx++)
    {
        flag[idx] = (data->result[idx].uFlag >> idx) & 1;
        idxTotal += flag[idx];
    }
    if (idxTotal < 1 || idxTotal > 3)
    {
        ret = -1;
    }
    if (idxTotal == 1)
    {
        ind = 0;
        if (flag[1] == 1)
        {
            ind = 1;
        }
        if (flag[2] == 1)
        {
            ind = 2;
        }
        idxResult[0] = ind;
        idxResult[1] = ind;
        idxResult[2] = ind;
    }
    else if (idxTotal == 2)
    {
        if (flag[0] == 0)
        {
            idxResult[0] = 1;
        }
        idxResult[1] = flag[1] == 0 ? 2 : 1;
        idxResult[2] = flag[2] == 0 ? 1 : 2;
    }
    else
    {
        idxResult[1] = 1;
        idxResult[2] = 2;
    }
    if (ret == 0)
    {
        MI_ISP_IQ_AlscType_t *pAlsc = &iq_handle->IQAPI20.ALSC;
        MI_ISP_IQ_AlscRelType_t *pRel = &iq_handle->IQAPI20.ALSC_REL;

        iq_handle->uALSCTblW = u8GridX;
        iq_handle->uALSCTblH = u8GridY;
        pAlsc->bEnable = E_SS_IQ_TRUE;
        pAlsc->bDeltaModeAdvEn = E_SS_IQ_TRUE;
        pAlsc->u8GridX = u8GridX;
        pAlsc->u8GridY = u8GridY;
        pAlsc->u8DeltaMode = 0;
        CamOsMemset(pAlsc->u8DeltaLutX, 0, sizeof(pAlsc->u8DeltaLutX));
        CamOsMemset(pAlsc->u8DeltaLutY, 0, sizeof(pAlsc->u8DeltaLutY));
        CamOsMemcpy(pAlsc->u8DeltaLutX, data->result[idxResult[0]].uDelLUT[0], IQ_MIN(u8DelLutSize, sizeof(pAlsc->u8DeltaLutX)));
        CamOsMemcpy(pAlsc->u8DeltaLutY, data->result[idxResult[0]].uDelLUT[1], IQ_MIN(u8DelLutSize, sizeof(pAlsc->u8DeltaLutY)));
        for (idx = 0; idx < 3; idx++)
        {
            CamOsMemset(pAlsc->u16TableR[idx], 0, sizeof(pAlsc->u16TableR[idx]));
            CamOsMemset(pAlsc->u16TableG[idx], 0, sizeof(pAlsc->u16TableG[idx]));
            CamOsMemset(pAlsc->u16TableB[idx], 0, sizeof(pAlsc->u16TableB[idx]));
        }
        if (pRel->bEnable == E_SS_IQ_TRUE && idxTotal == 1)
        {
            MS_U8 n;
            MS_U8 x;
            MS_U8 y;
            MS_U8 u8Tmp;
            MS_U16 u16Tmp;

            for (idx = 0; idx < 3; idx++)
            {
                idxAlscRelCctThr[idx] = pRel->u16CCTthr[idx];
            }
            for (n = 2; n > 0; n--)
            {
                for (ind = 0; ind < n; ind++)
                {
                    if (idxAlscRelCctThr[ind + 1] < idxAlscRelCctThr[ind])
                    {
                        u16Tmp = idxAlscRelCctThr[ind + 1];
                        idxAlscRelCctThr[ind + 1] = idxAlscRelCctThr[ind];
                        idxAlscRelCctThr[ind] = u16Tmp;
                        u16Tmp = idxAlscRelCctThrMap[idxAlscRel[ind]];
                        idxAlscRelCctThrMap[idxAlscRel[ind]] = idxAlscRelCctThrMap[idxAlscRel[ind + 1]];
                        idxAlscRelCctThrMap[idxAlscRel[ind + 1]] = u16Tmp;
                        u8Tmp = idxAlscRel[ind + 1];
                        idxAlscRel[ind + 1] = idxAlscRel[ind];
                        idxAlscRel[ind] = u8Tmp;
                    }
                }
            }
            for (idx = 0; idx < 3; idx++)
            {
                MS_U16 map = idxAlscRelCctThrMap[idx];
                MI_U16 *pGoldenR = &pRel->u16RGainTable[0];
                MI_U16 *pGoldenG = &pRel->u16GGainTable[0];
                MI_U16 *pGoldenB = &pRel->u16BGainTable[0];
                MI_U16 *pUnitR = &pRel->u16RGainTable[(idx + 1) * 128];
                MI_U16 *pUnitG = &pRel->u16GGainTable[(idx + 1) * 128];
                MI_U16 *pUnitB = &pRel->u16BGainTable[(idx + 1) * 128];
                MS_U32 index = 0;

                pAlsc->u16CCTthr[map] = pRel->u16CCTthr[idx];
                for (y = 0; y < u8GridY; y++)
                {
                    for (x = 0; x < u8GridX; x++)
                    {
                        MS_U32 dx = x * iq_handle->IqInput->nCropSizeW / u8GridX - (iq_handle->IqInput->nCropSizeW >> 1);
                        MS_U32 dy = y * iq_handle->IqInput->nCropSizeH / u8GridY - (iq_handle->IqInput->nCropSizeH >> 1);
                        MS_S32 distance;
                        MS_S32 lutIdx0;
                        MS_S32 lutIdx1;
                        MS_S32 factor;
                        MS_S32 goldenR;
                        MS_S32 goldenG;
                        MS_S32 goldenB;
                        MS_S32 unitR;
                        MS_S32 unitG;
                        MS_S32 unitB;

                        dx = dx * 128 / 128;
                        dy = dy * 128 / 128;
                        distance = (MS_S32)(dx * dx + dy * dy) >> pRel->u8Shift;
                        distance = distance < 0 ? 0 : distance > 255 ? 255 : distance;
                        lutIdx0 = distance >> 3;
                        lutIdx1 = lutIdx0 + 1 > 31 ? 31 : lutIdx0 + 1;
                        factor = distance & 7;
                        goldenR = ((8 - factor) * pGoldenR[lutIdx0] + factor * pGoldenR[lutIdx1]) >> 3;
                        goldenG = ((8 - factor) * pGoldenG[lutIdx0] + factor * pGoldenG[lutIdx1]) >> 3;
                        goldenB = ((8 - factor) * pGoldenB[lutIdx0] + factor * pGoldenB[lutIdx1]) >> 3;
                        unitR = ((8 - factor) * pUnitR[lutIdx0] + factor * pUnitR[lutIdx1]) >> 3;
                        unitG = ((8 - factor) * pUnitG[lutIdx0] + factor * pUnitG[lutIdx1]) >> 3;
                        unitB = ((8 - factor) * pUnitB[lutIdx0] + factor * pUnitB[lutIdx1]) >> 3;
                        pAlsc->u16TableR[map][y * 27 + x] = (MS_S32)(data->result[0].u2Tbl[0][index] * (unitR + 256)) / (goldenR + 256);
                        pAlsc->u16TableG[map][y * 27 + x] = (MS_S32)(data->result[0].u2Tbl[1][index] * (unitG + 256)) / (goldenG + 256);
                        pAlsc->u16TableB[map][y * 27 + x] = (MS_S32)(data->result[0].u2Tbl[2][index] * (unitB + 256)) / (goldenB + 256);
                        index++;
                    }
                }
            }
        }
        else
        {
            for (idx = 0; idx < 3; idx++)
            {
                ALSC_CALI_INFO_V5 *pInfo = &data->result[idxResult[idx]];

                pAlsc->u16CCTthr[idx] = pInfo->u2CCT;
                for (ind = 0; ind < u8GridY; ind++)
                {
                    CamOsMemcpy(&pAlsc->u16TableR[idx][ind * 27], &pInfo->u2Tbl[0][ind * u8GridX], u8GridX * sizeof(U16));
                    CamOsMemcpy(&pAlsc->u16TableG[idx][ind * 27], &pInfo->u2Tbl[1][ind * u8GridX], u8GridX * sizeof(U16));
                    CamOsMemcpy(&pAlsc->u16TableB[idx][ind * 27], &pInfo->u2Tbl[2][ind * u8GridX], u8GridX * sizeof(U16));
                }
            }
        }
        ret = IQ_API_SetAlsc(iq_handle, iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[E_API20_ALSC] = 1;
    }
    else
    {
        ret = -1;
    }
RELEASE:
    for (idx = 0; idx < u8CctNum; idx++)
    {
        ISP_SYS_MemRelease(&data->result[idx].uDelLUT[1]);
        ISP_SYS_MemRelease(&data->result[idx].uDelLUT[0]);
        IQ_UTILITY_Decallocate2dArray((void **)data->result[idx].u2Tbl);
    }
    if (data->result)
    {
        ISP_SYS_MemRelease(&data->result);
        data->result = NULL;
    }
    if (data->param)
    {
        ISP_SYS_MemRelease(&data->param);
        data->param = NULL;
    }
    if (data)
    {
        ISP_SYS_MemRelease(&data);
    }
    return ret;
}

int IQ_API_CaliLscApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = pData;
    LSC_CALI_DATA_V5 *pCaliData = pData;
    LSC_CALI_DATA_V5 *data;
    MS_U8 calibration_version = pHeader->u4Version;
    MS_U8 idx;
    MS_U8 ind;
    MS_U8 idxTotal = 0;
    MS_U8 idxResult[3] = {0};
    MS_U8 flag[3] = {0};
    MS_U32 offset;
    MS_U32 u32TableSize;
    MS_U8 u8CctNum;
    MS_U8 u8RefineDummy;
    MS_U8 u8InfoSize;
    MS_U8 u8InfoGap;

    if (calibration_version != 5)
    {
        return -1;
    }
    data = ISP_SYS_MemCalloc(1, sizeof(LSC_CALI_DATA_V5));
    if (data == NULL)
    {
        return -1;
    }
    u8CctNum = pCaliData->strHeader.u4Rsvd[0];
    u32TableSize = pCaliData->strHeader.u4Rsvd[1] & 0xff;
    u8RefineDummy = (pCaliData->strHeader.u4Rsvd[1] >> 16) & 0xff;
    if (u8CctNum > 3)
    {
        ret = -1;
    }
    if (u32TableSize == 0 || u32TableSize > 32)
    {
        ret = -1;
    }
    u8InfoSize = (u8RefineDummy == 1 ? 10 : 9) + u32TableSize * 3 * sizeof(U16);
    u8InfoGap = u8RefineDummy == 0 ? 3 : u8RefineDummy == 1 ? 2 : 0;
    if (ret == 0 && u8CctNum != 0 && u32Size < sizeof(ISP_CALI_HEADER) + u8CctNum * (sizeof(LSC_CALI_CTRL) + u8InfoSize + u8InfoGap) - u8InfoGap)
    {
        ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    if (ret != 0)
    {
        ISP_SYS_MemRelease(&data);
        return ret;
    }
    data->param = ISP_SYS_MemCalloc(u8CctNum, sizeof(LSC_CALI_CTRL));
    data->result = ISP_SYS_MemCalloc(u8CctNum, sizeof(LSC_CALI_INFO_V5));
    if (data->param == NULL || data->result == NULL)
    {
        u8CctNum = 0;
        ret = -1;
        goto RELEASE;
    }
    for (idx = 0; idx < u8CctNum; idx++)
    {
        data->result[idx].u2Tbl = (U16 **)IQ_UTILITY_Callocate2dArray(3, u32TableSize, sizeof(U16));
        if (data->result[idx].u2Tbl == NULL)
        {
            ret = -1;
        }
    }
    if (ret != 0)
    {
        goto RELEASE;
    }
    CamOsMemcpy(&data->strHeader, &pCaliData->strHeader, sizeof(ISP_CALI_HEADER));
    offset = sizeof(ISP_CALI_HEADER);
    for (idx = 0; idx < u8CctNum; idx++)
    {
        CamOsMemcpy(&data->param[idx], (MS_U8 *)pData + offset, sizeof(LSC_CALI_CTRL));
        offset += sizeof(LSC_CALI_CTRL);
    }
    for (idx = 0; idx < u8CctNum; idx++)
    {
        CamOsMemcpy(&data->result[idx].uFlag, (MS_U8 *)pData + offset, sizeof(U8));
        offset += 1;
        CamOsMemcpy(&data->result[idx].uIntervalShift, (MS_U8 *)pData + offset, sizeof(U8));
        offset += 1;
        CamOsMemcpy(&data->result[idx].uOutOrientation, (MS_U8 *)pData + offset, sizeof(U8));
        offset += 1;
        if (u8RefineDummy == 1)
        {
            offset += 1;
        }
        CamOsMemcpy(&data->result[idx].u2OutCenterX, (MS_U8 *)pData + offset, sizeof(U16));
        offset += 2;
        CamOsMemcpy(&data->result[idx].u2OutCenterY, (MS_U8 *)pData + offset, sizeof(U16));
        offset += 2;
        CamOsMemcpy(&data->result[idx].u2CCT, (MS_U8 *)pData + offset, sizeof(U16));
        offset += 2;
        CamOsMemcpy(data->result[idx].u2Tbl[0], (MS_U8 *)pData + offset, u32TableSize * 3 * sizeof(U16));
        offset += u32TableSize * 3 * sizeof(U16);
        offset += u8InfoGap;
    }
    for (idx = 0; idx < u8CctNum; idx++)
    {
        flag[idx] = (data->result[idx].uFlag >> idx) & 1;
        idxTotal += flag[idx];
    }
    if (idxTotal < 1 || idxTotal > 3)
    {
        ret = -1;
    }
    if (idxTotal == 1)
    {
        ind = 0;
        if (flag[1] == 1)
        {
            ind = 1;
        }
        if (flag[2] == 1)
        {
            ind = 2;
        }
        idxResult[0] = ind;
        idxResult[1] = ind;
        idxResult[2] = ind;
    }
    else if (idxTotal == 2)
    {
        if (flag[0] == 0)
        {
            idxResult[0] = 1;
        }
        idxResult[1] = flag[1] == 0 ? 2 : 1;
        idxResult[2] = flag[2] == 0 ? 1 : 2;
    }
    else
    {
        idxResult[1] = 1;
        idxResult[2] = 2;
    }
    if (ret == 0)
    {
        MI_ISP_IQ_LscType_t *pLsc = &iq_handle->IQAPI20.LSC;

        pLsc->bEnable = E_SS_IQ_TRUE;
        pLsc->u16CenterX = data->result[idxResult[0]].u2OutCenterX;
        pLsc->u16CenterY = data->result[idxResult[0]].u2OutCenterY;
        pLsc->u8Shift = data->result[idxResult[0]].uIntervalShift;
        CamOsMemset(pLsc->u16RGainTable, 0, sizeof(pLsc->u16RGainTable));
        CamOsMemset(pLsc->u16GGainTable, 0, sizeof(pLsc->u16GGainTable));
        CamOsMemset(pLsc->u16BGainTable, 0, sizeof(pLsc->u16BGainTable));
        for (idx = 0; idx < 3; idx++)
        {
            LSC_CALI_INFO_V5 *pInfo = &data->result[idxResult[idx]];

            iq_handle->IQAPI20.ALSC.u16CCTthr[idx] = pInfo->u2CCT;
            CamOsMemcpy(&pLsc->u16RGainTable[idx * 32], pInfo->u2Tbl[0], u32TableSize * sizeof(U16));
            CamOsMemcpy(&pLsc->u16GGainTable[idx * 32], pInfo->u2Tbl[1], u32TableSize * sizeof(U16));
            CamOsMemcpy(&pLsc->u16BGainTable[idx * 32], pInfo->u2Tbl[2], u32TableSize * sizeof(U16));
        }
        IQ_API_SetLsc(iq_handle, iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[E_API20_LSC] = 1;
        IQ_API_SetAlsc(iq_handle, iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[E_API20_ALSC] = 1;
    }
RELEASE:
    for (idx = 0; idx < u8CctNum; idx++)
    {
        IQ_UTILITY_Decallocate2dArray((void **)data->result[idx].u2Tbl);
    }
    if (data->result)
    {
        ISP_SYS_MemRelease(&data->result);
        data->result = NULL;
    }
    if (data->param)
    {
        ISP_SYS_MemRelease(&data->param);
        data->param = NULL;
    }
    if (data)
    {
        ISP_SYS_MemRelease(&data);
    }
    return ret;
}

int IQ_API_CaliSdcApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size)
{
    return -1;
}

int IQ_API_CaliAwbApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size)
{
    AWB_CALI_DATA_V6 *pCali = pData;

    if (pCali == NULL)
    {
        return 6;
    }
    if ((s8)pCali->strHeader.u4Version != 4)
    {
        return 7;
    }
    if (u32Size < sizeof(*pCali))
    {
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    if (pCali->sModule.u2AvgR == 0 || pCali->sModule.u2AvgG == 0 || pCali->sModule.u2AvgB == 0)
    {
        return -1;
    }
    iq_handle->AWBCalidata.uBrightnessCaliMode = pCali->param.uBrightnessCaliMode;
    iq_handle->AWBCalidata.bIsApplied = 1;
    iq_handle->AWBCalidata.u32RRatio = ((u32)pCali->sGolden.u2AvgR << 10) / pCali->sModule.u2AvgR;
    iq_handle->AWBCalidata.u32GRatio = ((u32)pCali->sGolden.u2AvgG << 10) / pCali->sModule.u2AvgG;
    iq_handle->AWBCalidata.u32BRatio = ((u32)pCali->sGolden.u2AvgB << 10) / pCali->sModule.u2AvgB;
    return 0;
}

typedef struct
{
    ISP_CALI_HEADER strHeader;
    FPN_CALI_CTRL param;
    FPN_CALI_INFO result;
} FPN_CALI_DATA;

int IQ_API_CaliFpnApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size)
{
    MI_ISP_IQ_FpnType_t *pFpn = &iq_handle->IQAPI20.FPN;

    FPN_CALI_DATA * pCali = pData;
    void *pTbl;
    MS_S32 ret;

    if (pCali == NULL)
    {
        return 6;
    }
    if ((s8)pCali->strHeader.u4Version != 3)
    {
        return 7;
    }
    pTbl = &pCali->result.u2decomp_range3_f2 + 1;
    if (u32Size < sizeof(*pCali) || u32Size - ((MS_U8 *)pTbl - (MS_U8 *)pData) < pCali->param.u2ColNum || pCali->param.u2ColNum > sizeof(pFpn->u8Table))
    {
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    pFpn->bEnable = E_SS_IQ_TRUE;
    pFpn->u8FpnFormat = IQ_MIN(pCali->result.ufpn_format, 2);
    pFpn->u8DecompEnable = pCali->result.udecomp_enable != 0;
    pFpn->u8DecompRange0 = pCali->result.udecomp_range0;
    pFpn->u8DecompRange1 = pCali->result.udecomp_range1;
    pFpn->u8DecompRange2 = pCali->result.udecomp_range2;
    pFpn->u8DecompRange0F0 = pCali->result.udecomp_range0_f0;
    pFpn->u8DecompRange1F0 = pCali->result.udecomp_range1_f0;
    pFpn->u8DecompRange2F0 = pCali->result.udecomp_range2_f0;
    pFpn->u8DecompRange3F0 = pCali->result.udecomp_range3_f0;
    pFpn->u8DecompRange0F1 = IQ_MIN(pCali->result.udecomp_range0_f1, 15);
    pFpn->u8DecompRange1F1 = IQ_MIN(pCali->result.udecomp_range1_f1, 15);
    pFpn->u8DecompRange2F1 = IQ_MIN(pCali->result.udecomp_range2_f1, 15);
    pFpn->u8DecompRange3F1 = IQ_MIN(pCali->result.udecomp_range3_f1, 15);
    pFpn->u16DecompRange0F2 = pCali->result.u2decomp_range0_f2;
    pFpn->u16DecompRange1F2 = pCali->result.u2decomp_range1_f2;
    pFpn->u16DecompRange2F2 = pCali->result.u2decomp_range2_f2;
    pFpn->u16DecompRange3F2 = pCali->result.u2decomp_range3_f2;
    CamOsMemcpy(pFpn->u8Table, pTbl, pCali->param.u2ColNum);
    ret = IQ_API_SetFpn(iq_handle, iq_handle->iq_info3a.iq_ind_now);
    iq_handle->IQAPI20.APITrigger.APICHK[E_API20_FPN] = 1;
    return ret;
}

int IQ_API_CaliNeApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = pData;
    NE_CALI_DATA *pCaliData = pData;
    NE_CALI_DATA *data = NULL;
    MS_U32 offset;
    MS_U32 u32ParamSize;
    MS_U8 calibration_version = pHeader->u4Version;
    MS_U8 uSegNumber;
    MS_U8 uNodeNumber;
    IQ_NR3D_CFG *pIq;
    IQ_NR3D_CFG *pIqApi20;
    MS_U32 hdrOfst;
    MS_U8 iso_idx;
    MS_U8 i;
    MS_U32 k;

    if (calibration_version != 4)
    {
        return -1;
    }
    if (u32Size < 36)
    {
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    uSegNumber = pCaliData->param.uNodeNumber;
    if (uSegNumber > 11)
    {
        return -1;
    }
    uNodeNumber = uSegNumber + 1;
    u32ParamSize = uNodeNumber * 16 * sizeof(U16);
    if (u32Size < 36 + uSegNumber + u32ParamSize * 6)
    {
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    data = ISP_SYS_MemCalloc(1, sizeof(NE_CALI_DATA));
    if (data == NULL)
    {
        return -1;
    }
    data->result.motion_node_dist = ISP_SYS_MemCalloc(1, uSegNumber);
    data->result.motion_th_r = ISP_SYS_MemCalloc(1, u32ParamSize);
    data->result.motion_th_g = ISP_SYS_MemCalloc(1, u32ParamSize);
    data->result.motion_th_b = ISP_SYS_MemCalloc(1, u32ParamSize);
    data->result.motion_gain_r = ISP_SYS_MemCalloc(1, u32ParamSize);
    data->result.motion_gain_g = ISP_SYS_MemCalloc(1, u32ParamSize);
    data->result.motion_gain_b = ISP_SYS_MemCalloc(1, u32ParamSize);
    if (data->result.motion_node_dist == NULL || data->result.motion_th_r == NULL || data->result.motion_th_g == NULL || data->result.motion_th_b == NULL || data->result.motion_gain_r == NULL || data->result.motion_gain_g == NULL || data->result.motion_gain_b == NULL)
    {
        ret = -1;
        goto RELEASE;
    }
    CamOsMemcpy(&data->strHeader, &pCaliData->strHeader, sizeof(ISP_CALI_HEADER));
    CamOsMemcpy(&data->param, &pCaliData->param, sizeof(NE_CALI_CTRL));
    offset = 32;
    CamOsMemcpy(&data->result.node_num, (MS_U8 *)pData + offset, 4);
    offset += 4;
    CamOsMemcpy(data->result.motion_node_dist, (MS_U8 *)pData + offset, uSegNumber);
    offset += uSegNumber;
    CamOsMemcpy(data->result.motion_th_r, (MS_U8 *)pData + offset, u32ParamSize);
    offset += u32ParamSize;
    CamOsMemcpy(data->result.motion_th_g, (MS_U8 *)pData + offset, u32ParamSize);
    offset += u32ParamSize;
    CamOsMemcpy(data->result.motion_th_b, (MS_U8 *)pData + offset, u32ParamSize);
    offset += u32ParamSize;
    CamOsMemcpy(data->result.motion_gain_r, (MS_U8 *)pData + offset, u32ParamSize);
    offset += u32ParamSize;
    CamOsMemcpy(data->result.motion_gain_g, (MS_U8 *)pData + offset, u32ParamSize);
    offset += u32ParamSize;
    CamOsMemcpy(data->result.motion_gain_b, (MS_U8 *)pData + offset, u32ParamSize);
    for (iso_idx = 0; iso_idx < 16; iso_idx++)
    {
        pIq = &iq_handle->iq.IQ_NR3D[iso_idx];
        pIqApi20 = &iq_handle->iq_api20.IQ_NR3D[iso_idx];
        for (i = 0; i < uSegNumber; i++)
        {
            pIq->data[IQ_NR3D_NPF_NODE_DIST + i] = data->result.motion_node_dist[i];
            pIqApi20->data[IQ_NR3D_NPF_NODE_DIST + i] = data->result.motion_node_dist[i];
        }
        hdrOfst = iq_handle->IqInput->nMode == IQ_MODE_HDR || iq_handle->IqInput->nMode == IQ_MODE_HDR_EMBED ? IQ_NR3D_NOISE_MEAN_R_HDR - IQ_NR3D_NOISE_MEAN_R : 0;
        for (i = 0; i < uNodeNumber; i++)
        {
            k = iso_idx * uNodeNumber + i;
            IQCFG_U16(*pIq, hdrOfst + IQ_NR3D_NOISE_MEAN_R + i * 2) = data->result.motion_th_r[k];
            IQCFG_U16(*pIq, hdrOfst + IQ_NR3D_NOISE_MEAN_G + i * 2) = data->result.motion_th_g[k];
            IQCFG_U16(*pIq, hdrOfst + IQ_NR3D_NOISE_MEAN_B + i * 2) = data->result.motion_th_b[k];
            IQCFG_U16(*pIq, hdrOfst + IQ_NR3D_NOISE_STD_R + i * 2) = data->result.motion_gain_r[k];
            IQCFG_U16(*pIq, hdrOfst + IQ_NR3D_NOISE_STD_G + i * 2) = data->result.motion_gain_g[k];
            IQCFG_U16(*pIq, hdrOfst + IQ_NR3D_NOISE_STD_B + i * 2) = data->result.motion_gain_b[k];
            IQCFG_U16(*pIqApi20, hdrOfst + IQ_NR3D_NOISE_MEAN_R + i * 2) = data->result.motion_th_r[k];
            IQCFG_U16(*pIqApi20, hdrOfst + IQ_NR3D_NOISE_MEAN_G + i * 2) = data->result.motion_th_g[k];
            IQCFG_U16(*pIqApi20, hdrOfst + IQ_NR3D_NOISE_MEAN_B + i * 2) = data->result.motion_th_b[k];
            IQCFG_U16(*pIqApi20, hdrOfst + IQ_NR3D_NOISE_STD_R + i * 2) = data->result.motion_gain_r[k];
            IQCFG_U16(*pIqApi20, hdrOfst + IQ_NR3D_NOISE_STD_G + i * 2) = data->result.motion_gain_g[k];
            IQCFG_U16(*pIqApi20, hdrOfst + IQ_NR3D_NOISE_STD_B + i * 2) = data->result.motion_gain_b[k];
        }
    }
RELEASE:
    ISP_SYS_MemRelease(&data->result.motion_node_dist);
    ISP_SYS_MemRelease(&data->result.motion_th_r);
    ISP_SYS_MemRelease(&data->result.motion_th_g);
    ISP_SYS_MemRelease(&data->result.motion_th_b);
    ISP_SYS_MemRelease(&data->result.motion_gain_r);
    ISP_SYS_MemRelease(&data->result.motion_gain_g);
    ISP_SYS_MemRelease(&data->result.motion_gain_b);
    ISP_SYS_MemRelease(&data);
    if (ret != 0)
    {
        return ret;
    }
    iq_handle->NR3D_CALI_NE_LOADED = E_IQ_ON;
    ret = IQ_API_SetNr3d(iq_handle, iq_handle->iq_info3a.iq_ind_now);
    iq_handle->IQAPI20.APITrigger.APICHK[E_API20_NR_3D] = 1;
    return ret;
}

int IQ_API_CaliAibnrApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size)
{
    MI_ISP_IQ_AiBnrInfoType_t *pInfo = &iq_handle->IQAPI20.AIBNR_INFO;
    AIBNR_CALI_DATA *pCali = pData;
    int i;

    if (pCali == NULL)
    {
        return 6;
    }
    if ((s8)pCali->strHeader.u4Version != 4)
    {
        return 7;
    }
    if (u32Size < sizeof(*pCali))
    {
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    for (i = 0; i < 4; i++)
    {
        pInfo->s32Uint8AkFixed[i] = pCali->result.uint8_k_a_fixed[i];
        pInfo->s32Uint8AkShift[i] = pCali->result.uint8_k_a_shift[i];
        pInfo->s32Uint8BkFixed[i] = pCali->result.uint8_k_b_fixed[i];
        pInfo->s32Uint8BkShift[i] = pCali->result.uint8_k_b_shift[i];
        pInfo->s32Uint8AsFixed[i] = pCali->result.uint8_s_a_fixed[i];
        pInfo->s32Uint8AsShift[i] = pCali->result.uint8_s_a_shift[i];
        pInfo->s32Uint8BsFixed[i] = pCali->result.uint8_s_b_fixed[i];
        pInfo->s32Uint8BsShift[i] = pCali->result.uint8_s_b_shift[i];
        pInfo->s32Int16AkFixed[i] = pCali->result.int16_k_a_fixed[i];
        pInfo->s32Int16AkShift[i] = pCali->result.int16_k_a_shift[i];
        pInfo->s32Int16BkFixed[i] = pCali->result.int16_k_b_fixed[i];
        pInfo->s32Int16BkShift[i] = pCali->result.int16_k_b_shift[i];
        pInfo->s32Int16AsFixed[i] = pCali->result.int16_s_a_fixed[i];
        pInfo->s32Int16AsShift[i] = pCali->result.int16_s_a_shift[i];
        pInfo->s32Int16BsFixed[i] = pCali->result.int16_s_b_fixed[i];
        pInfo->s32Int16BsShift[i] = pCali->result.int16_s_b_shift[i];
    }
    for (i = 0; i < 3; i++)
    {
        pInfo->s32KSCurveNode[i] = pCali->result.s4KSCurveNode[i];
    }
    pInfo->u8PreGainNodeNum = pCali->result.uPreGainNodeNum;
    for (i = 0; i < 7; i++)
    {
        pInfo->u8PreGain[i] = pCali->result.uPreGain[i];
        pInfo->u32TotalGain[i] = pCali->result.u4TotalGain[i];
    }
    iq_handle->bAIBNR_INFO_Changed = 1;
    return 0;
}

static void _IQ_API_BitSet(MS_U32 *number, MS_U8 n)
{
    number[n >> 5] |= 1 << (n & 0x1f);
}

void IQ_API_IP2API(iq_handle_t *handle, MS_U32 blk_ind)
{
    switch (blk_ind)
    {
        case 2:
            _IQ_API_BitSet(handle->IP2API[E_NR3D], E_API20_SHP);
            _IQ_API_BitSet(handle->IP2API[E_NR3D], E_API20_HSV);
            _IQ_API_BitSet(handle->IP2API[E_NR3D], E_API20_NR_3D_EX);
            _IQ_API_BitSet(handle->IP2API[E_NR3D], E_API20_NR_3D);
            _IQ_API_BitSet(handle->IP2API[E_NR3D], E_API20_AIBNR_EX);
            break;
        case 4:
            _IQ_API_BitSet(handle->IP2API[E_FPN], E_API20_DARKFRAME);
            _IQ_API_BitSet(handle->IP2API[E_FPN], E_API20_FPN);
            _IQ_API_BitSet(handle->IP2API[E_FPN], E_API20_FPN_CTRL);
            break;
        case 5:
            _IQ_API_BitSet(handle->IP2API[E_FPN_P1], E_API20_FPN_P1);
            _IQ_API_BitSet(handle->IP2API[E_FPN_P1], E_API20_FPN_P1_CTRL);
            break;
        case 7:
            _IQ_API_BitSet(handle->IP2API[E_OBC_P1], E_API20_OBC_P1);
            _IQ_API_BitSet(handle->IP2API[E_OBC_P1], E_API20_AIBNR_EX);
            break;
        case 10:
            _IQ_API_BitSet(handle->IP2API[E_LSC], E_API20_LSC_CTRL);
            _IQ_API_BitSet(handle->IP2API[E_LSC], E_API20_LSC);
            break;
        case 12:
            _IQ_API_BitSet(handle->IP2API[E_ALSC], E_API20_ALSC_CTRL);
            _IQ_API_BitSet(handle->IP2API[E_ALSC], E_API20_ALSC);
            _IQ_API_BitSet(handle->IP2API[E_ALSC], E_API20_ALSC_ADJ);
            break;
        case 14:
            _IQ_API_BitSet(handle->IP2API[E_HDR], E_API20_DUMMY_EX);
            _IQ_API_BitSet(handle->IP2API[E_HDR], E_API20_HDR_EX);
            _IQ_API_BitSet(handle->IP2API[E_HDR], E_API20_HDR);
            break;
        case 15:
            _IQ_API_BitSet(handle->IP2API[E_GAMA_16TO12], E_API20_DUMMY);
            break;
        case 16:
            _IQ_API_BitSet(handle->IP2API[E_DPC], E_API20_DPC_CLUSTER);
            _IQ_API_BitSet(handle->IP2API[E_DPC], E_API20_DPC);
            break;
        case 17:
            _IQ_API_BitSet(handle->IP2API[E_GE], E_API20_CR);
            break;
        case 18:
            _IQ_API_BitSet(handle->IP2API[E_ANTICT], E_API20_CR);
            break;
        case 19:
            _IQ_API_BitSet(handle->IP2API[E_RGBIR], E_API20_RGBIR);
            break;
        case 21:
            _IQ_API_BitSet(handle->IP2API[E_WDRLOC], E_API20_WDR_CURVE_FULL);
            _IQ_API_BitSet(handle->IP2API[E_WDRLOC], E_API20_WDR_NR);
            _IQ_API_BitSet(handle->IP2API[E_WDRLOC], E_API20_WDR_LTM);
            _IQ_API_BitSet(handle->IP2API[E_WDRLOC], E_API20_WDR_LOC);
            _IQ_API_BitSet(handle->IP2API[E_WDRLOC], E_API20_DEFOG);
            _IQ_API_BitSet(handle->IP2API[E_WDRLOC], E_API20_PFC);
            _IQ_API_BitSet(handle->IP2API[E_WDRLOC], E_API20_AIWDR_FINE);
            break;
        case 22:
            _IQ_API_BitSet(handle->IP2API[E_SPIKENR], E_API20_NR_DESPIKE);
            break;
        case 24:
            _IQ_API_BitSet(handle->IP2API[E_DM], E_API20_FCOLOR);
            _IQ_API_BitSet(handle->IP2API[E_DM], E_API20_DM);
            break;
        case 25:
            _IQ_API_BitSet(handle->IP2API[E_CCM], E_API20_CCM);
            break;
        case 26:
            _IQ_API_BitSet(handle->IP2API[E_HSV], E_API20_HSV);
            break;
        case 27:
            _IQ_API_BitSet(handle->IP2API[E_GAMA_C2A_ISP], E_API20_GMA);
            break;
        case 28:
            _IQ_API_BitSet(handle->IP2API[E_R2Y], E_API20_R2Y);
            break;
        case 30:
            _IQ_API_BitSet(handle->IP2API[E_XNR], E_API20_SIIR);
            _IQ_API_BitSet(handle->IP2API[E_XNR], E_API20_XNR);
            break;
        case 31:
            _IQ_API_BitSet(handle->IP2API[E_YEE], E_API20_DUMMY_EX);
            _IQ_API_BitSet(handle->IP2API[E_YEE], E_API20_SHP);
            break;
        case 32:
            _IQ_API_BitSet(handle->IP2API[E_SIIR], E_API20_SIIR);
            break;
        case 34:
            _IQ_API_BitSet(handle->IP2API[E_PFC], E_API20_PFC_EX);
            _IQ_API_BitSet(handle->IP2API[E_PFC], E_API20_PFC);
            break;
        case 35:
            _IQ_API_BitSet(handle->IP2API[E_GNR], E_API20_GNR);
            break;
        case 36:
            _IQ_API_BitSet(handle->IP2API[E_UVM], E_API20_SIIR);
            break;
        case 44:
            _IQ_API_BitSet(handle->IP2API[E_ADJUV], E_API20_SAT);
            break;
        case 46:
            _IQ_API_BitSet(handle->IP2API[E_YUVGAMA], E_API20_THERMAL_IR);
            _IQ_API_BitSet(handle->IP2API[E_YUVGAMA], E_API20_CST);
            _IQ_API_BitSet(handle->IP2API[E_YUVGAMA], E_API20_LIG);
            _IQ_API_BitSet(handle->IP2API[E_YUVGAMA], E_API20_BRI);
            _IQ_API_BitSet(handle->IP2API[E_YUVGAMA], E_API20_YUVGMA);
            break;
        case 47:
            _IQ_API_BitSet(handle->IP2API[E_YCUVM10], E_API20_HUE);
            _IQ_API_BitSet(handle->IP2API[E_YCUVM10], E_API20_COLORTRANS_EX);
            _IQ_API_BitSet(handle->IP2API[E_YCUVM10], E_API20_COLORTRANS);
            _IQ_API_BitSet(handle->IP2API[E_YCUVM10], E_API20_CTG);
            _IQ_API_BitSet(handle->IP2API[E_YCUVM10], E_API20_SAT);
            break;
        case 48:
            _IQ_API_BitSet(handle->IP2API[E_COLORTRANS], E_API20_COLORTRANS_EX);
            _IQ_API_BitSet(handle->IP2API[E_COLORTRANS], E_API20_COLORTRANS);
            break;
        case 55:
            _IQ_API_BitSet(handle->IP2API[E_EFFECT], E_API20_EFFECT);
            break;
        case 56:
            _IQ_API_BitSet(handle->IP2API[E_DUMMY], E_API20_DUMMY_EX);
            _IQ_API_BitSet(handle->IP2API[E_DUMMY], E_API20_DUMMY);
            break;
        case 57:
            _IQ_API_BitSet(handle->IP2API[E_YEE1], E_API20_DUMMY_EX);
            _IQ_API_BitSet(handle->IP2API[E_YEE1], E_API20_DUMMY);
            _IQ_API_BitSet(handle->IP2API[E_YEE1], E_API20_SHP_EX);
            break;
        case 58:
            _IQ_API_BitSet(handle->IP2API[E_DARK_SHADING], E_API20_DARKSHADING);
            break;
        case 60:
            _IQ_API_BitSet(handle->IP2API[E_ROI], E_API20_ROI);
            break;
        case 61:
            _IQ_API_BitSet(handle->IP2API[E_DEFOG], E_API20_DEFOG);
            break;
        case 63:
            _IQ_API_BitSet(handle->IP2API[E_LOG], E_API20_DUMMY_EX);
            break;
        case 64:
            _IQ_API_BitSet(handle->IP2API[E_DOBC], E_API20_DUMMY);
            _IQ_API_BitSet(handle->IP2API[E_DOBC], E_API20_DUMMY_EX);
            _IQ_API_BitSet(handle->IP2API[E_DOBC], E_API20_DOBC);
            _IQ_API_BitSet(handle->IP2API[E_DOBC], E_API20_AIBNR_EX);
            break;
        case 65:
            _IQ_API_BitSet(handle->IP2API[E_STITCH_LPF], E_API20_STITCH_LPF);
            break;
        case 66:
            _IQ_API_BitSet(handle->IP2API[E_OGO], E_API20_AIBNR_EX);
            _IQ_API_BitSet(handle->IP2API[E_OGO], E_API20_DOBC);
            break;
        case 67:
            _IQ_API_BitSet(handle->IP2API[E_AIBNR], E_API20_AIBNR);
            _IQ_API_BitSet(handle->IP2API[E_AIBNR], E_API20_AIBNR_EX);
            _IQ_API_BitSet(handle->IP2API[E_AIBNR], E_API20_AIBNR_CTRL);
            break;
        default:
            break;
    }
}

MS_U16 IQ_API_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr)
{
    MS_U8 bEnable;

    switch (omxind)
    {
        case 1:
            bEnable = handle->IQAPI20.FPN.bEnable;
            break;
        case 2:
            bEnable = handle->IQAPI20.CCM.bEnable;
            break;
        case 3:
            bEnable = handle->IQAPI20.SAT.bEnable;
            break;
        case 4:
            bEnable = handle->IQAPI20.OBC.bEnable;
            break;
        case 5:
            bEnable = handle->IQAPI20.OBC_P1.bEnable;
            break;
        case 6:
            bEnable = handle->IQAPI20.FCOLOR.bEnable;
            break;
        case 7:
            bEnable = handle->IQAPI20.CR.bEnable;
            break;
        case 8:
            bEnable = handle->IQAPI20.NRDeSpike.bEnable;
            break;
        case 9:
            bEnable = handle->IQAPI20.SHP.bEnable;
            break;
        case 10:
            bEnable = handle->IQAPI20.NR3D.bEnable;
            break;
        case 11:
            bEnable = handle->IQAPI20.BRI.bEnable;
            break;
        case 12:
            bEnable = handle->IQAPI20.LIG.bEnable;
            break;
        case 13:
            bEnable = handle->IQAPI20.CST.bEnable;
            break;
        case 14:
            bEnable = 1;
            if (!handle->IQAPI20.BRI.bEnable && !handle->IQAPI20.LIG.bEnable && !handle->IQAPI20.CST.bEnable)
            {
                bEnable = handle->IQAPI20.GMA.bEnable;
            }
            break;
        case 15:
            bEnable = handle->IQAPI20.CTG.bEnable;
            break;
        case 17:
            bEnable = handle->IQAPI20.DEFOG.bEnable;
            break;
        case 19:
            bEnable = handle->IQAPI20.DPC.bEnable;
            break;
        case 20:
            bEnable = handle->IQAPI20.HSV.bEnable;
            break;
        case 21:
            bEnable = handle->IQAPI20.WDR.bEnable;
            break;
        case 22:
            bEnable = handle->IQAPI20.RGBIR.bEnable;
            break;
        case 23:
            bEnable = handle->IQAPI20.YUVGMA.bEnable;
            break;
        case 25:
            bEnable = handle->IQAPI20.COLORTRANS.bEnable;
            break;
        case 26:
            bEnable = handle->IQAPI20.HDR.bEnable;
            break;
        case 27:
            bEnable = handle->IQAPI20.EFFECT.bEnable;
            break;
        case 28:
            bEnable = handle->IQAPI20.PFC.bEnable;
            break;
        case 29:
            bEnable = handle->IQAPI20.SIIR.bEnable;
            break;
        case 30:
            bEnable = handle->IQAPI20.DM.bEnable;
            break;
        case 32:
            bEnable = handle->IQAPI20.WDRCurveAdv.bEnable;
            break;
        case 33:
            bEnable = handle->IQAPI20.MXNR.bEnable;
            break;
        case 34:
            bEnable = handle->IQAPI20.R2Y.bEnable;
            break;
        case 35:
            bEnable = handle->IQAPI20.LSC.bEnable;
            break;
        case 36:
            bEnable = handle->IQAPI20.LSC_CTRL.bEnable;
            break;
        case 37:
            bEnable = handle->IQAPI20.ALSC.bEnable;
            break;
        case 38:
            bEnable = handle->IQAPI20.ALSC_CTRL.bEnable;
            break;
        case 39:
            bEnable = handle->IQAPI20.DPC_CLUSTER.bEnable;
            break;
        case 40:
            bEnable = handle->IQAPI20.PFC_EX.bEnable;
            break;
        case 41:
            bEnable = handle->IQAPI20.HDR_EX.bEnable;
            break;
        case 42:
            bEnable = handle->IQAPI20.SHP_EX.bEnable;
            break;
        case 44:
            bEnable = handle->IQAPI20.GNR.bEnable;
            break;
        case 45:
            bEnable = handle->IQAPI20.DUMMY.bEnable;
            break;
        case 46:
            bEnable = handle->IQAPI20.DUMMY_EX.bEnable;
            break;
        case 47:
            bEnable = handle->IQAPI20.WDRCurveFull.bEnable[0] || handle->IQAPI20.WDRCurveFull.bEnable[1] || handle->IQAPI20.WDRCurveFull.bEnable[2];
            break;
        case 48:
            bEnable = handle->IQAPI20.ADAPT_GMA.bEnable;
            break;
        case 49:
            bEnable = handle->IQAPI20.XNR.bEnable;
            break;
        case 50:
            bEnable = handle->IQAPI20.TEMP.bEnable;
            break;
        case 54:
            bEnable = handle->IQAPI20.WDR_NR.bEnable;
            break;
        case 56:
            bEnable = handle->IQAPI20.DARK_SHADING.bEnable;
            break;
        case 57:
            bEnable = handle->IQAPI20.WDR_LTM.bEnable;
            break;
        case 59:
            bEnable = handle->IQAPI20.COLORTRANS_EX.bEnable;
            break;
        case 64:
            bEnable = handle->IQAPI20.DOBC.bEnable;
            break;
        case 65:
            bEnable = handle->IQAPI20.WDRCurveAlignHDRtoLDR.bEnable;
            break;
        case 66:
            bEnable = handle->IQAPI20.WDRCurveAlignLDRtoHDR.bEnable;
            break;
        case 67:
            bEnable = handle->IQAPI20.STITCH.bEnable;
            break;
        case 72:
            bEnable = handle->IQAPI20.HUE.bEnable;
            break;
        case 73:
            bEnable = handle->IQAPI20.AIBNR.bEnable;
            break;
        case 74:
            bEnable = handle->IQAPI20.AIBNR_EX.bEnable;
            break;
        case 75:
            bEnable = handle->IQAPI20.AIWDR_FINE.bEnable;
            break;
        case 77:
            bEnable = handle->IQAPI20.FPN_P1.bEnable;
            break;
        default:
            bEnable = 0;
            break;
    }
    return bEnable;
}

static void _IQ_API_GetAibnrParam(MI_ISP_IQ_AiBnrParam_t *pParam, IQ_AIBNR_CFG *pCfg)
{
    pParam->u8SrcNoiseLevel = pCfg->data[IQ_AIBNR_ANF_SRC_AC_MF_SUB_HF_W];
    CamOsMemcpy(pParam->u8SrcDetailByMot, &pCfg->data[IQ_AIBNR_ANF_SRC_AC_GAIN], sizeof(pParam->u8SrcDetailByMot));
    CamOsMemcpy(pParam->u8SrcDetailByY, &pCfg->data[IQ_AIBNR_ANF_SRC_AC_GAIN_BY_Y], sizeof(pParam->u8SrcDetailByY));
    CamOsMemcpy(pParam->u8SrcDetailByEdge, &pCfg->data[IQ_AIBNR_ANF_SRC_AC_GAIN_BY_EDGE], sizeof(pParam->u8SrcDetailByEdge));
    CamOsMemcpy(pParam->u8SrcFreqByMot, &pCfg->data[IQ_AIBNR_ANF_SRC_AC_FREQ_BY_M], sizeof(pParam->u8SrcFreqByMot));
    CamOsMemcpy(pParam->u8SrcFreqByEdge, &pCfg->data[IQ_AIBNR_ANF_SRC_AC_FREQ_BY_EDGE], sizeof(pParam->u8SrcFreqByEdge));
    CamOsMemcpy(pParam->u8BlendSrcByMot, &pCfg->data[IQ_AIBNR_ANF_DC_W], sizeof(pParam->u8BlendSrcByMot));
    CamOsMemcpy(pParam->u8BlendSrcByY, &pCfg->data[IQ_AIBNR_ANF_DC_W_BY_Y], sizeof(pParam->u8BlendSrcByY));
}

static void _IQ_API_GetAibnrExParam(MI_ISP_IQ_AiBnrExParam_t *pParam, IQ_AIBNR_CFG *pCfg)
{
    pParam->u8AiNoiseLevel = pCfg->data[IQ_AIBNR_ANF_AI_AC_MF_SUB_HF_W];
    CamOsMemcpy(pParam->u8AiDetailByMot, &pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN], sizeof(pParam->u8AiDetailByMot));
    CamOsMemcpy(pParam->u8AiDetailByY, &pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN_BY_Y], sizeof(pParam->u8AiDetailByY));
    CamOsMemcpy(pParam->u8AiDetailByEdge, &pCfg->data[IQ_AIBNR_ANF_AI_AC_GAIN_BY_EDGE], sizeof(pParam->u8AiDetailByEdge));
    CamOsMemcpy(pParam->u8AiFreqByMot, &pCfg->data[IQ_AIBNR_ANF_AI_AC_FREQ_BY_M], sizeof(pParam->u8AiFreqByMot));
    CamOsMemcpy(pParam->u8AiFreqByEdge, &pCfg->data[IQ_AIBNR_ANF_AI_AC_FREQ_BY_EDGE], sizeof(pParam->u8AiFreqByEdge));
}

static void _IQ_API_GetDemosaicParam(MI_ISP_IQ_DemosaicParam_t *pParam, IQ_DM_CFG *pCfg)
{
    pParam->u8GradientTh = pCfg->data[IQ_DM_GRADIENT_THRD];
    pParam->bDetailIntpEn = pCfg->data[IQ_DM_DETAIL_INTP_EN];
    pParam->u8BRatio = pCfg->data[IQ_DM_BRATIO];
    pParam->bSmoEn2 = pCfg->data[IQ_DM_SMOOTH_EN];
    pParam->u8SmoRange = pCfg->data[IQ_DM_SMOOTH_RANGE];
    pParam->u8SmoStrength = pCfg->data[IQ_DM_SMOOTH_STR];
    pParam->bVarThEn = pCfg->data[IQ_DM_VAR_TH_EN];
    CamOsMemcpy(pParam->u8VarThX, &pCfg->data[IQ_DM_VAR_TH_REMAP_X], sizeof(pParam->u8VarThX));
    CamOsMemcpy(pParam->u16VarThY, &pCfg->data[IQ_DM_VAR_TH_REMAP_Y], sizeof(pParam->u16VarThY));
    pParam->bSmoEn1 = pCfg->data[IQ_DM_LPFG_EN];
    pParam->bGrayEn = pCfg->data[IQ_DM_VAR_GRAY_MODE_EN];
}

static void _IQ_API_GetPfcParam(MI_ISP_IQ_PfcParam_t *pParam, IQ_PFC_CFG *pCfg)
{
    pParam->u8MaskSel = pCfg->data[IQ_PFC_KERNEL];
    pParam->u8UStrength = pCfg->data[IQ_PFC_USTR];
    pParam->u8VStrength = pCfg->data[IQ_PFC_VSTR];
    pParam->u8UStrengthLimit = pCfg->data[IQ_PFC_USTR_HCLIP];
    pParam->u8VStrengthLimit = pCfg->data[IQ_PFC_VSTR_HCLIP];
    CamOsMemcpy(pParam->u16PFCByY, &pCfg->data[IQ_PFC_VARL_V], sizeof(pParam->u16PFCByY));
    CamOsMemcpy(pParam->u8PFCByHue, &pCfg->data[IQ_PFC_HUE_STR], sizeof(pParam->u8PFCByHue));
    CamOsMemcpy(pParam->u16PFCByContrast, &pCfg->data[IQ_PFC_DR_V], sizeof(pParam->u16PFCByContrast));
    CamOsMemcpy(pParam->u16BLCCByY, &pCfg->data[IQ_PFC_VARL_V2], sizeof(pParam->u16BLCCByY));
    CamOsMemcpy(pParam->u8BLCCByHue, &pCfg->data[IQ_PFC_HUE_STR2], sizeof(pParam->u8BLCCByHue));
    CamOsMemcpy(pParam->u16BLCCByContrast, &pCfg->data[IQ_PFC_DR_V2], sizeof(pParam->u16BLCCByContrast));
    CamOsMemcpy(pParam->u8ByYSft, &pCfg->data[IQ_PFC_VARL_S], sizeof(pParam->u8ByYSft));
    CamOsMemcpy(pParam->u8ByContrastSft, &pCfg->data[IQ_PFC_DR_S], sizeof(pParam->u8ByContrastSft));
}

static void _IQ_API_InitFpn(MI_ISP_IQ_FpnType_t *pFpn, IQ_FPN_CFG *pCfg)
{
    pFpn->bEnable = E_SS_IQ_FALSE;
    CamOsMemcpy(pFpn->u8Table, &pCfg->data[IQ_FPN_FP_TABLE], sizeof(pFpn->u8Table));
    pFpn->u8FpnFormat = pCfg->data[IQ_FPN_FORMAT];
    pFpn->u8DecompEnable = pCfg->data[IQ_FPN_DECOMP_EN];
    pFpn->u8DecompRange0 = pCfg->data[IQ_FPN_DECOMP_RANGE0];
    pFpn->u8DecompRange1 = pCfg->data[IQ_FPN_DECOMP_RANGE1];
    pFpn->u8DecompRange2 = pCfg->data[IQ_FPN_DECOMP_RANGE2];
    pFpn->u8DecompRange0F0 = pCfg->data[IQ_FPN_DECOMP_R0_F0];
    pFpn->u8DecompRange1F0 = pCfg->data[IQ_FPN_DECOMP_R1_F0];
    pFpn->u8DecompRange2F0 = pCfg->data[IQ_FPN_DECOMP_R2_F0];
    pFpn->u8DecompRange3F0 = pCfg->data[IQ_FPN_DECOMP_R3_F0];
    pFpn->u8DecompRange0F1 = pCfg->data[IQ_FPN_DECOMP_R0_F1];
    pFpn->u8DecompRange1F1 = pCfg->data[IQ_FPN_DECOMP_R1_F1];
    pFpn->u8DecompRange2F1 = pCfg->data[IQ_FPN_DECOMP_R2_F1];
    pFpn->u8DecompRange3F1 = pCfg->data[IQ_FPN_DECOMP_R3_F1];
    pFpn->u16DecompRange0F2 = IQCFG_U16(*pCfg, IQ_FPN_DECOMP_R0_F2);
    pFpn->u16DecompRange1F2 = IQCFG_U16(*pCfg, IQ_FPN_DECOMP_R1_F2);
    pFpn->u16DecompRange2F2 = IQCFG_U16(*pCfg, IQ_FPN_DECOMP_R2_F2);
    pFpn->u16DecompRange3F2 = IQCFG_U16(*pCfg, IQ_FPN_DECOMP_R3_F2);
}

static void _IQ_API_GetNr3dParam(MI_ISP_IQ_Nr3dParam_t *pParam, IQ_NR3D_CFG *pCfg)
{
    int i;

    pParam->u8MdThd = pCfg->data[IQ_NR3D_SW_K1];
    pParam->u8MdSft = pCfg->data[IQ_NR3D_MOTION_SFT];
    pParam->u16MdGain = IQCFG_U16(*pCfg, IQ_NR3D_SW_K2);
    pParam->u16MotEdgeRefineStr = IQ_MAX(IQCFG_U16(*pCfg, IQ_NR3D_SW_K2_X) - pParam->u16MdGain, 0);
    pParam->u8TfStrY = pCfg->data[IQ_NR3D_TNR_STR_Y];
    pParam->u8TfStrC = pCfg->data[IQ_NR3D_TNR_STR_C];
    CamOsMemcpy(pParam->u8MdThdByMot, &pCfg->data[IQ_NR3D_MOTION_TH_BY_PREHIST], sizeof(pParam->u8MdThdByMot));
    CamOsMemcpy(pParam->u8MdThdByNbrMot, &pCfg->data[IQ_NR3D_MOTION_TH_BY_NBM], sizeof(pParam->u8MdThdByNbrMot));
    CamOsMemcpy(pParam->u8MdThdByEdge, &pCfg->data[IQ_NR3D_MOTION_TH_BY_EDGE], sizeof(pParam->u8MdThdByEdge));
    for (i = 0; i < 16; i++)
    {
        pParam->u8MdGainByMot[i] = 48 - pCfg->data[IQ_NR3D_MOTION_GAIN_BY_PREHIST + i];
        pParam->u8MdGainByNbrMot[i] = 48 - pCfg->data[IQ_NR3D_MOTION_GAIN_BY_NBM + i];
    }
    for (i = 0; i < 5; i++)
    {
        pParam->u8MdGainByEdge[i] = 48 - pCfg->data[IQ_NR3D_MOTION_GAIN_BY_EDGE + i];
    }
    for (i = 0; i < 15; i++)
    {
        pParam->u8TfLut[14 - i] = pCfg->data[IQ_NR3D_MOT_LUT + i];
    }
    for (i = 0; i < 12; i++)
    {
        pParam->u8MdThdByY[i] = 64;
        pParam->u8MdGainByY[i] = 64;
    }
    pParam->u8S2MLumaTh = pCfg->data[IQ_NR3D_S2M_LUMA_TH];
    pParam->u8S2MLumaStep = pCfg->data[IQ_NR3D_S2M_LUMA_STEP];
    pParam->u8S2MLumaStr0 = pCfg->data[IQ_NR3D_S2M_LUMA_STR];
    pParam->u8S2MLumaStr1 = pCfg->data[IQ_NR3D_S2M_LUMA_STR + 1];
    pParam->u16S2MMotTh = IQCFG_U16(*pCfg, IQ_NR3D_S2M_MOT_TH);
    pParam->u8S2MMotStep = pCfg->data[IQ_NR3D_S2M_MOT_STEP];
    pParam->u8S2MMotStr0 = pCfg->data[IQ_NR3D_S2M_MOT_STR];
    pParam->u8S2MMotStr1 = pCfg->data[IQ_NR3D_S2M_MOT_STR + 1];
    pParam->u8StillAreaEnhance = pCfg->data[IQ_NR3D_SW_K3];
    CamOsMemcpy(pParam->u16M2SLut, &pCfg->data[IQ_NR3D_HISTW_LUT_M2S], sizeof(pParam->u16M2SLut));
    CamOsMemcpy(pParam->u8M2SHistDelayByDiff, &pCfg->data[IQ_NR3D_HIST_UPDATE_PERIOD_M2S], sizeof(pParam->u8M2SHistDelayByDiff));
    CamOsMemcpy(pParam->u8MotShpBlendLut, &pCfg->data[IQ_NR3D_TNR_EE_BLENDING_W], sizeof(pParam->u8MotShpBlendLut));
    pParam->u8MdSensitivity = 32;
    pParam->u8PreFilterTh = 63 - pCfg->data[IQ_NR3D_DIFFBLUR_ADAP_TH];
    pParam->u8WinBlendTh = pCfg->data[IQ_NR3D_SAD_MERGE_TH];
    pParam->u8WinBlendGain = pCfg->data[IQ_NR3D_SAD_MERGE_GAIN];
}

static void _IQ_API_GetSiirParam(MI_ISP_IQ_NrChromaAdvParam_t *pParam, IQ_SIIR_CFG *pSiir, IQ_XNR_CFG *pXnr)
{
    int i;

    CamOsMemcpy(pParam->u8StrengthByY, &pSiir->data[IQ_SIIR_WEIGHT_Y_Y], sizeof(pParam->u8StrengthByY));
    CamOsMemcpy(pParam->u8StrengthByYEdge, &pSiir->data[IQ_SIIR_KER_DYLIM], sizeof(pParam->u8StrengthByYEdge));
    CamOsMemcpy(pParam->u8StrengthByCEdge, &pSiir->data[IQ_SIIR_WEIGHT_Y_CB], sizeof(pParam->u8StrengthByCEdge));
    pParam->u8MaxStrength = pSiir->data[IQ_SIIR_SIGMAX_X];
    for (i = 0; i < 16; i++)
    {
        pParam->u8StrengthByMot[i] = pSiir->data[IQ_SIIR_KER_MOTLIM + 15 - i];
    }
    pParam->u8MotionClip = pSiir->data[IQ_SIIR_MOTION_CLIP];
    pParam->u8MotionColorRecover = 255;
    pParam->u8MotionColorReduce = (128 - pXnr->data[IQ_XNR_DESAT_BYMOT]) * 255 / 128;
    pParam->u8PreStrength = pXnr->data[IQ_XNR_UVM_STRENGTH];
}

static void _IQ_API_GetXnrParam(MI_ISP_IQ_NrChromaPreParam_t *pParam, IQ_XNR_CFG *pCfg)
{
    pParam->u16Strength = 256 - IQCFG_S16(*pCfg, IQ_XNR_BLEND);
    pParam->u8MotionEnhance[0] = pCfg->data[IQ_XNR_MOT_Y_TH_INC];
    pParam->u8MotionEnhance[1] = pCfg->data[IQ_XNR_MOT_U_TH_INC];
    pParam->u16MaskGenTh = IQCFG_U16(*pCfg, IQ_XNR_DW_TH_U);
    pParam->u16MeanFilterTh[0] = IQCFG_U16(*pCfg, IQ_XNR_MEAN_YTH);
    pParam->u16MeanFilterTh[1] = IQCFG_U16(*pCfg, IQ_XNR_MEAN_UTH);
    pParam->u16MedianFilterTh[0] = IQCFG_U16(*pCfg, IQ_XNR_MED_YTH);
    pParam->u16MedianFilterTh[1] = IQCFG_U16(*pCfg, IQ_XNR_MED_UTH);
    pParam->u16BlendTh = IQCFG_U16(*pCfg, IQ_XNR_DUV_LW);
    pParam->u8BlendGap = pCfg->data[IQ_XNR_DUV_GAP];
}

static void _IQ_API_GetYuvGammaParam(MI_ISP_IQ_YuvGammaParam_t *pParam, IQ_YUVGAMA_CFG *pCfg)
{
    int i;

    for (i = 0; i < 256; i++)
    {
        pParam->u16LutY[i] = IQCFG_U16(*pCfg, IQ_YUVGAMA_LUT_Y + i * 2);
    }
    for (i = 0; i < 128; i++)
    {
        pParam->s16LutU[i] = IQCFG_S16(*pCfg, IQ_YUVGAMA_LUT_U + i * 2) - 512;
        pParam->s16LutV[i] = IQCFG_S16(*pCfg, IQ_YUVGAMA_LUT_V + i * 2) - 512;
    }
}

static void _IQ_API_GetSpikenrParam(MI_ISP_IQ_NrDespikeParam_t *pParam, IQ_SPIKENR_CFG *pCfg)
{
    pParam->u8BlendRatio = pCfg->data[IQ_SPIKENR_NR_COEF];
    pParam->u8NrSlope = pCfg->data[IQ_SPIKENR_NR_STEP];
    pParam->u8NrLowerBound = pCfg->data[IQ_SPIKENR_NR_STR_LB];
    CamOsMemcpy(pParam->u16EdgeThByY, &pCfg->data[IQ_SPIKENR_EDGE_TH], sizeof(pParam->u16EdgeThByY));
    pParam->u16EdgeGain = IQCFG_U16(*pCfg, IQ_SPIKENR_EDGE_GN);
    CamOsMemcpy(pParam->u8StrengthByEdge, &pCfg->data[IQ_SPIKENR_EDGE_STR], sizeof(pParam->u8StrengthByEdge));
    CamOsMemcpy(pParam->u16NrThByY, &pCfg->data[IQ_SPIKENR_NR_TH], sizeof(pParam->u16NrThByY));
    CamOsMemcpy(pParam->u8StrengthByY, &pCfg->data[IQ_SPIKENR_Y_LUT], sizeof(pParam->u8StrengthByY));
}

static void _IQ_API_GetSaturationParam(MI_ISP_IQ_SaturationParam_t *pParam, IQ_ADJUV_CFG *pCfg)
{
    pParam->u8SatCoring = pCfg->data[IQ_ADJUV_CORING_UV_BY_UV];
    CamOsMemcpy(pParam->u8SatByYSFTAdv, &pCfg->data[IQ_ADJUV_UV_BY_Y_SFT_X], sizeof(pParam->u8SatByYSFTAdv));
    CamOsMemcpy(pParam->u8SatByYLUTAdv, &pCfg->data[IQ_ADJUV_U_BY_Y_TBL_Y], sizeof(pParam->u8SatByYLUTAdv));
    CamOsMemcpy(pParam->u8SatBySSFTAdv, &pCfg->data[IQ_ADJUV_UV_BY_UV_SFT_X], sizeof(pParam->u8SatBySSFTAdv));
    CamOsMemcpy(pParam->u8SatBySLUTAdv, &pCfg->data[IQ_ADJUV_U_BY_UV_TBL_Y], sizeof(pParam->u8SatBySLUTAdv));
}

static void _IQ_API_GetDobcParam(MI_ISP_IQ_DobcParam_t *pParam, IQ_DOBC_CFG *pCfg)
{
    int i;

    pParam->u16ValR = IQCFG_U16(*pCfg, IQ_DOBC_R_OFST);
    pParam->u16ValGr = IQCFG_U16(*pCfg, IQ_DOBC_GR_OFST);
    pParam->u16ValGb = IQCFG_U16(*pCfg, IQ_DOBC_GB_OFST);
    pParam->u16ValB = IQCFG_U16(*pCfg, IQ_DOBC_B_OFST);
    pParam->bValByYEn = pCfg->data[IQ_DOBC_BY_LUMA_EN];
    for (i = 0; i < 8; i++)
    {
        pParam->u16ValByYR[i] = IQCFG_U16(*pCfg, IQ_DOBC_LUMA_OFST_R + i * 4);
        pParam->u16ValByYG[i] = IQCFG_U16(*pCfg, IQ_DOBC_LUMA_OFST_G + i * 4);
        pParam->u16ValByYB[i] = IQCFG_U16(*pCfg, IQ_DOBC_LUMA_OFST_B + i * 4);
    }
    CamOsMemcpy(pParam->u8ValByYRSft, &pCfg->data[IQ_DOBC_LUMA_STEP_R], sizeof(pParam->u8ValByYRSft));
    CamOsMemcpy(pParam->u8ValByYGSft, &pCfg->data[IQ_DOBC_LUMA_STEP_G], sizeof(pParam->u8ValByYGSft));
    CamOsMemcpy(pParam->u8ValByYBSft, &pCfg->data[IQ_DOBC_LUMA_STEP_B], sizeof(pParam->u8ValByYBSft));
}

static void _IQ_API_GetObcP1Param(MI_ISP_IQ_ObcParam_t *pParam, IQ_OBC_P1_CFG *pCfg)
{
    pParam->u16ValR = IQCFG_U16(*pCfg, IQ_OBC_P1_R_OFST);
    pParam->u16ValGr = IQCFG_U16(*pCfg, IQ_OBC_P1_GR_OFST);
    pParam->u16ValGb = IQCFG_U16(*pCfg, IQ_OBC_P1_GB_OFST);
    pParam->u16ValB = IQCFG_U16(*pCfg, IQ_OBC_P1_B_OFST);
}

static void _IQ_API_GetFalseColorParam(MI_ISP_IQ_FalseColorParam_t *pParam, IQ_DM_CFG *pCfg)
{
    pParam->u8ColorSpaceSel = pCfg->data[IQ_DM_DEMOIRE_COLOR_SPACE_SEL];
    pParam->u8Preserve = pCfg->data[IQ_DM_DEMOIRE_PRESERVE];
    pParam->u8Strength = pCfg->data[IQ_DM_DEMOIRE_STR];
}

static void _IQ_API_GetCrosstalkParam(MI_ISP_IQ_CrosstalkParam_t *pParam, IQ_ANTICT_CFG *pCfg)
{
    pParam->u8Strength = 31 - pCfg->data[IQ_ANTICT_SFT];
    CamOsMemcpy(pParam->u8StrengthByY, &pCfg->data[IQ_ANTICT_Y_LUT], sizeof(pParam->u8StrengthByY));
    pParam->u8Threshold = pCfg->data[IQ_ANTICT_TH];
    pParam->u16Offset = IQCFG_U16(*pCfg, IQ_ANTICT_TH_OFFSET);
    pParam->u8VarThreshold = pCfg->data[IQ_ANTICT_VAR_TH];
    pParam->u8VarStrength = ~pCfg->data[IQ_ANTICT_VAR_SFT];
    pParam->u16VarOffset = IQCFG_U16(*pCfg, IQ_ANTICT_VAR_TH_OFFSET);
    pParam->u8SmoBase = IQ_MAX(pCfg->data[IQ_ANTICT_SMO_STR_BASE] - 3, 0);
    CamOsMemcpy(pParam->u8SmoStrength, &pCfg->data[IQ_ANTICT_SMO_STR_LUT], sizeof(pParam->u8SmoStrength));
}

static void _IQ_API_GetRgbGammaParam(MI_ISP_IQ_RgbGammaParam_t *pParam, IQ_GAMA_C2A_ISP_CFG *pCfg)
{
    int i;

    for (i = 0; i < 256; i++)
    {
        pParam->u16LutR[i] = IQCFG_U16(*pCfg, IQ_GAMA_C2A_ISP_LUT_R + i * 2);
        pParam->u16LutG[i] = IQCFG_U16(*pCfg, IQ_GAMA_C2A_ISP_LUT_G + i * 2);
        pParam->u16LutB[i] = IQCFG_U16(*pCfg, IQ_GAMA_C2A_ISP_LUT_B + i * 2);
    }
}

static void _IQ_API_GetGnrParam(MI_ISP_IQ_NrLumaAdvParam_t *pParam, IQ_GNR_CFG *pCfg)
{
    int i;

    pParam->u8HotPixCnt = IQ_CLIP(12 - pCfg->data[IQ_GNR_DFT_LCNT], 0, 7);
    pParam->u8DarkPixCnt = pCfg->data[IQ_GNR_DFT_DCNT];
    CamOsMemcpy(pParam->u8HotPix, &pCfg->data[IQ_GNR_DFT_LTH], sizeof(pParam->u8HotPix));
    CamOsMemcpy(pParam->u8DarkPix, &pCfg->data[IQ_GNR_DFT_DTH], sizeof(pParam->u8DarkPix));
    CamOsMemcpy(pParam->u16EdgeThByLuma, &pCfg->data[IQ_GNR_EDGT], sizeof(pParam->u16EdgeThByLuma));
    CamOsMemcpy(pParam->u8LumaSft, &pCfg->data[IQ_GNR_LUMA_DIST], sizeof(pParam->u8LumaSft));
    CamOsMemcpy(pParam->u8EdgeThByMot, &pCfg->data[IQ_GNR_EDGT_BY_MOT_LUT], sizeof(pParam->u8EdgeThByMot));
    CamOsMemcpy(pParam->u8EdgeThByMot1, &pCfg->data[IQ_GNR_EDGT_BY_MOT_LUT1], sizeof(pParam->u8EdgeThByMot1));
    CamOsMemcpy(pParam->u8EdgeThByRadius_Sft, &pCfg->data[IQ_GNR_DIST_SFT_X], sizeof(pParam->u8EdgeThByRadius_Sft));
    CamOsMemcpy(pParam->u8EdgeThByRadius, &pCfg->data[IQ_GNR_DIST_LUT_Y], sizeof(pParam->u8EdgeThByRadius));
    pParam->u16SF1_Str = IQ_CLIP(0x800 - IQCFG_U16(*pCfg, IQ_GNR_SMO_STR), 0, 0x7ff);
    pParam->u8SF1_KerStr = pCfg->data[IQ_GNR_SMOX];
    pParam->u8SF1_KerStrFine = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMOX_NORM], 0, 127);
    CamOsMemcpy(pParam->u8SF1_KerWei, &pCfg->data[IQ_GNR_SMOW], sizeof(pParam->u8SF1_KerWei));
    pParam->u8SF1_flat_str[0] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO_FLAT_STR], 0, 127);
    pParam->u8SF1_flat_str[1] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO_FLAT_STR + 1], 0, 127);
    pParam->u8SF1_Flat_slp = pCfg->data[IQ_GNR_SMO_FLAT_SLP];
    pParam->u8SF1_Flat_th = pCfg->data[IQ_GNR_SMO_FLAT_TH];
    for (i = 0; i < 16; i++)
    {
        pParam->u8SF1_StrByMot[i] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO_STR_BY_MOT_LUT + i], 0, 127);
    }
    for (i = 0; i < 8; i++)
    {
        pParam->u8SF1_StrByLuma[i] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO_STR_BY_LUMA_LUT + i], 0, 127);
    }
    pParam->u16SF2_Str = IQ_CLIP(0x800 - IQCFG_U16(*pCfg, IQ_GNR_SMO_STR + 2), 0, 0x7ff);
    pParam->u8SF2_KerStr = pCfg->data[IQ_GNR_SMO1X];
    pParam->u8SF2_KerStrFine = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1X_NORM], 0, 127);
    CamOsMemcpy(pParam->u8SF2_KerWei, &pCfg->data[IQ_GNR_SMO1W], sizeof(pParam->u8SF2_KerWei));
    pParam->u8SF2_flat_str[0] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1_FLAT_STR], 0, 127);
    pParam->u8SF2_flat_str[1] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1_FLAT_STR + 1], 0, 127);
    pParam->u8SF2_Flat_slp = pCfg->data[IQ_GNR_SMO1_FLAT_SLP];
    pParam->u8SF2_Flat_th = pCfg->data[IQ_GNR_SMO1_FLAT_TH];
    pParam->u8SF2_Grad_str[0] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1_FLAT1_STR], 0, 127);
    pParam->u8SF2_Grad_str[1] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1_FLAT1_STR + 1], 0, 127);
    pParam->u8SF2_Grad_slp = pCfg->data[IQ_GNR_SMO1_FLAT1_SLP];
    pParam->u8SF2_Grad_th = pCfg->data[IQ_GNR_SMO1_FLAT1_TH];
    for (i = 0; i < 16; i++)
    {
        pParam->u8SF2_StrByMot[i] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1_STR_BY_MOT_LUT + i], 0, 127);
    }
    for (i = 0; i < 8; i++)
    {
        pParam->u8SF2_StrByLuma[i] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1_STR_BY_LUMA_LUT + i], 0, 127);
    }
    pParam->u8SF3_Dir_slp = pCfg->data[IQ_GNR_SMO_DIR_SLP];
    pParam->u8SF3_Dir_th = pCfg->data[IQ_GNR_SMO_DIR_TH];
    pParam->u8SF3_StrByDir[0] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO_DIR_STR], 0, 127);
    pParam->u8SF3_StrByDir[1] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO_DIR_STR + 1], 0, 127);
    pParam->u8SF3_Dir_Sns = IQ_CLIP(64 - pCfg->data[IQ_GNR_SMO_DIR_SNS], 1, 63);
    pParam->u8SF3_StrByDir_Sft = pCfg->data[IQ_GNR_SMO_DIR_SFT];
    pParam->u8SF4_Dir_slp = pCfg->data[IQ_GNR_SMO1_DIR_SLP];
    pParam->u8SF4_Dir_th = pCfg->data[IQ_GNR_SMO1_DIR_TH];
    pParam->u8SF4_StrByDir[0] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1_DIR_STR], 0, 127);
    pParam->u8SF4_StrByDir[1] = IQ_CLIP(128 - pCfg->data[IQ_GNR_SMO1_DIR_STR + 1], 0, 127);
    pParam->u8SF5_KerStr = pCfg->data[IQ_GNR_SMO2X];
    CamOsMemcpy(pParam->u8SF5_KerWei, &pCfg->data[IQ_GNR_SMO2W], sizeof(pParam->u8SF5_KerWei));
    pParam->u16SF5_Str = IQ_CLIP(0x800 - IQCFG_U16(*pCfg, IQ_GNR_SMO2_STR), 0, 0x7ff);
    CamOsMemcpy(pParam->u8SF5_StrByMot, &pCfg->data[IQ_GNR_SMO2_STR_BY_MOT_LUT], sizeof(pParam->u8SF5_StrByMot));
    CamOsMemcpy(pParam->u8SF5_StrByLuma, &pCfg->data[IQ_GNR_SMO2_STR_BY_LUMA_LUT], sizeof(pParam->u8SF5_StrByLuma));
    pParam->u8SF6_Dir_slp = pCfg->data[IQ_GNR_SMO3_SLP];
    pParam->u8SF6_Dir_th = pCfg->data[IQ_GNR_SMO3_TH];
    CamOsMemcpy(pParam->u8SF6_StrByDir, &pCfg->data[IQ_GNR_SMO3_STR], sizeof(pParam->u8SF6_StrByDir));
    pParam->bDestripeEn = pCfg->data[IQ_GNR_DESTRIPE_EN];
    for (i = 0; i < 24; i++)
    {
        pParam->u8StrByHue[i] = IQ_SUBCLIP(128, pCfg->data[IQ_GNR_STR_BY_HUE_LUT + i]);
    }
    CamOsMemcpy(pParam->u8StrByHue_SatTh, &pCfg->data[IQ_GNR_STR_BY_SAT_TH], sizeof(pParam->u8StrByHue_SatTh));
    CamOsMemcpy(pParam->u8StrengthByMot, &pCfg->data[IQ_GNR_NRSTR_BY_MOT_LUT], sizeof(pParam->u8StrengthByMot));
    CamOsMemcpy(pParam->u8StrengthByLuma, &pCfg->data[IQ_GNR_NRSTR_BY_LUMA_LUT], sizeof(pParam->u8StrengthByLuma));
    for (i = 0; i < 16; i++)
    {
        pParam->u8StrengthByText[i] = pCfg->data[IQ_GNR_NRSTR_BY_TXT + i] + 64;
    }
    pParam->u8StrengthByText_Th = pCfg->data[IQ_GNR_TXT_TH];
    pParam->u8StrengthByText_Slp = pCfg->data[IQ_GNR_TXT_GAIN];
    CamOsMemcpy(pParam->u16Strength, &pCfg->data[IQ_GNR_NRSTR], sizeof(pParam->u16Strength));
    pParam->u8CombinationRatio = pCfg->data[IQ_GNR_SMO_WEI_E2];
}

static void _IQ_API_GetHsvParam(MI_ISP_IQ_HsvParam_t *pParam, IQ_HSV_CFG *pCfg)
{
    CamOsMemcpy(pParam->s8HueByHueLut, &pCfg->data[IQ_HSV_HUE], sizeof(pParam->s8HueByHueLut));
    CamOsMemcpy(pParam->s8HueByHueLutByIso, &pCfg->data[IQ_HSV_HUE], sizeof(pParam->s8HueByHueLutByIso));
    CamOsMemcpy(pParam->u8SatByHueLut, &pCfg->data[IQ_HSV_SAT], sizeof(pParam->u8SatByHueLut));
    CamOsMemcpy(pParam->u8SatByHueLutByIso, &pCfg->data[IQ_HSV_SAT], sizeof(pParam->u8SatByHueLutByIso));
    CamOsMemcpy(pParam->u8SatBySatLut, &pCfg->data[IQ_HSV_SAT_BY_SAT_TABLE], sizeof(pParam->u8SatBySatLut));
    CamOsMemcpy(pParam->u8SatBySatLutByIso, &pCfg->data[IQ_HSV_SAT_BY_SAT_TABLE], sizeof(pParam->u8SatBySatLutByIso));
    CamOsMemcpy(pParam->u8SatBySVLut, &pCfg->data[IQ_HSV_SAT_BY_SV_TABLE], sizeof(pParam->u8SatBySVLut));
    CamOsMemcpy(pParam->u8SatBySVLutByIso, &pCfg->data[IQ_HSV_SAT_BY_SV_TABLE], sizeof(pParam->u8SatBySVLutByIso));
    CamOsMemcpy(pParam->u16YHighbyHueLut, &pCfg->data[IQ_HSV_YBYH_HIGH], sizeof(pParam->u16YHighbyHueLut));
    CamOsMemcpy(pParam->u16YMedbyHueLut, &pCfg->data[IQ_HSV_YBYH_MED], sizeof(pParam->u16YMedbyHueLut));
    CamOsMemcpy(pParam->u16YLowbyHueLut, &pCfg->data[IQ_HSV_YBYH_LOW], sizeof(pParam->u16YLowbyHueLut));
    CamOsMemcpy(pParam->u16YThbyHue, &pCfg->data[IQ_HSV_YBYH_TH], sizeof(pParam->u16YThbyHue));
    CamOsMemcpy(pParam->u16YHighbyHueLutByIso, &pCfg->data[IQ_HSV_YBYH_HIGH], sizeof(pParam->u16YHighbyHueLutByIso));
    CamOsMemcpy(pParam->u16YMedbyHueLutByIso, &pCfg->data[IQ_HSV_YBYH_MED], sizeof(pParam->u16YMedbyHueLutByIso));
    CamOsMemcpy(pParam->u16YLowbyHueLutByIso, &pCfg->data[IQ_HSV_YBYH_LOW], sizeof(pParam->u16YLowbyHueLutByIso));
    pParam->u8GrayProtectEn_Hue = pCfg->data[IQ_HSV_HUE_GP_EN];
    pParam->u8GrayProtectEn_Sat = pCfg->data[IQ_HSV_SAT_GP_EN];
    pParam->u8GrayProtectEn_Y = pCfg->data[IQ_HSV_LIG_GP_EN];
    pParam->u8YProtectEn_Hue = pCfg->data[IQ_HSV_HUE_LOWYPROTECT_EN];
    pParam->u8YProtectEn_Sat = pCfg->data[IQ_HSV_SAT_LOWYPROTECT_EN];
    pParam->u8YProtectEn_Y = pCfg->data[IQ_HSV_LIG_LOWYPROTECT_EN];
    CamOsMemcpy(pParam->u16GrayProtectTh, &pCfg->data[IQ_HSV_GP_TH], sizeof(pParam->u16GrayProtectTh));
    CamOsMemcpy(pParam->u16YProtectTh, &pCfg->data[IQ_HSV_LOWYPROTECT_TH], sizeof(pParam->u16YProtectTh));
}

static void _IQ_API_GetYeeParam(MI_ISP_IQ_SharpnessParam_t *pParam, IQ_YEE_CFG *pCfg)
{
    MS_U16 u16DerShiftByY[9];
    int i;

    pParam->u8SharpnessUD[0] = pCfg->data[IQ_YEE_H_ALL_GAIN];
    pParam->u8SharpnessUD[1] = pCfg->data[IQ_YEE_M_ALL_GAIN];
    pParam->u8SharpnessUD[2] = pCfg->data[IQ_YEE_ML_ALL_GAIN];
    pParam->u8SharpnessD[0] = pCfg->data[IQ_YEE_H_DIR_GAIN];
    pParam->u8SharpnessD[1] = pCfg->data[IQ_YEE_M_DIR_GAIN];
    pParam->u8SharpnessD[2] = pCfg->data[IQ_YEE_ML_DIR_GAIN];
    pParam->u8StateByGain[0] = pCfg->data[IQ_YEE_DA_STATE_GAIN];
    pParam->u8StateByOffset[0] = pCfg->data[IQ_YEE_DA_STATE_COR];
    pParam->u8StateByGain[1] = pCfg->data[IQ_YEE_FREQ_STATE_GAIN];
    pParam->u8StateByOffset[1] = pCfg->data[IQ_YEE_FREQ_STATE_COR];
    pParam->u16UDWeiByState[0] = IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_ALL_S);
    pParam->u16UDWeiByState[1] = IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_ALL_S + 2);
    pParam->u16UDWeiByState[2] = IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_ALL_M);
    pParam->u16UDWeiByState[3] = IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_ALL_M + 2);
    pParam->u16DWeiByState[0] = IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_DIR_S);
    pParam->u16DWeiByState[1] = IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_DIR_S + 2);
    pParam->u16DWeiByState[2] = IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_DIR_M);
    pParam->u16DWeiByState[3] = IQCFG_U16(*pCfg, IQ_YEE_FREQ_WEI_DIR_M + 2);
    pParam->u16EdgeGain = IQCFG_U16(*pCfg, IQ_YEE_EDGE_GAIN);
    pParam->u8DerRmNRCnt[0] = pCfg->data[IQ_YEE_DERING_YMIN_IDX];
    pParam->u8DerRmNRCnt[1] = pCfg->data[IQ_YEE_DERING_YMAX_IDX];
    pParam->u8BranchStrength = pCfg->data[IQ_YEE_EE_BRANCH_STR];
    CamOsMemcpy(pParam->u8StdvByY, &pCfg->data[IQ_YEE_STDV_Y], sizeof(pParam->u8StdvByY));
    CamOsMemcpy(pParam->u8StdvByMot, &pCfg->data[IQ_YEE_STDV_GAIN_MOT], sizeof(pParam->u8StdvByMot));
    CamOsMemcpy(pParam->u16UDWeiByMot, &pCfg->data[IQ_YEE_FREQ_WEI_MOT_ALL], sizeof(pParam->u16UDWeiByMot));
    CamOsMemcpy(pParam->u16DWeiByMot, &pCfg->data[IQ_YEE_FREQ_WEI_MOT_DIR], sizeof(pParam->u16DWeiByMot));
    CamOsMemcpy(pParam->u8UDGainByStd, &pCfg->data[IQ_YEE_STDV_GAIN_A], sizeof(pParam->u8UDGainByStd));
    CamOsMemcpy(pParam->u8DGainByStd, &pCfg->data[IQ_YEE_STDV_GAIN_D], sizeof(pParam->u8DGainByStd));
    CamOsMemcpy(pParam->u16UDEdgeKillLutUp, &pCfg->data[IQ_YEE_ETC_P_A], sizeof(pParam->u16UDEdgeKillLutUp));
    CamOsMemcpy(pParam->u16DEdgeKillLutUp, &pCfg->data[IQ_YEE_ETC_P_D], sizeof(pParam->u16DEdgeKillLutUp));
    CamOsMemcpy(pParam->u16DRatioByState, &pCfg->data[IQ_YEE_LABELE_WEI_STR], sizeof(pParam->u16DRatioByState));
    for (i = 0; i < 7; i++)
    {
        pParam->u16UDEdgeKillLutDown[i] = -IQCFG_S16(*pCfg, IQ_YEE_ETC_N_A + i * 2);
        pParam->u16DEdgeKillLutDown[i] = -IQCFG_S16(*pCfg, IQ_YEE_ETC_N_D + i * 2);
    }
    CamOsMemcpy(pParam->u8GainByStd, &pCfg->data[IQ_YEE_EE_STDV_GAIN], sizeof(pParam->u8GainByStd));
    CamOsMemcpy(pParam->u8GainByStdSft, &pCfg->data[IQ_YEE_EE_STDV_GAIN_SFT_X], sizeof(pParam->u8GainByStdSft));
    CamOsMemcpy(pParam->u8CorByY, &pCfg->data[IQ_YEE_COR_P], sizeof(pParam->u8CorByY));
    CamOsMemcpy(pParam->u8SclByY, &pCfg->data[IQ_YEE_SCALE_P], sizeof(pParam->u8SclByY));
    CamOsMemcpy(pParam->u8GainByMot, &pCfg->data[IQ_YEE_GAIN_BYMOT], sizeof(pParam->u8GainByMot));
    for (i = 0; i < 9; i++)
    {
        pParam->u8MotGainByY[i] = ~pCfg->data[IQ_YEE_MOT_GAIN_WEI + i];
    }
    CamOsMemcpy(pParam->u8DerOverShootGain, &pCfg->data[IQ_YEE_DERING_PGAIN], sizeof(pParam->u8DerOverShootGain));
    CamOsMemcpy(pParam->u8DerUnderShootGain, &pCfg->data[IQ_YEE_DERING_NGAIN], sizeof(pParam->u8DerUnderShootGain));
    CamOsMemcpy(pParam->u8DerGainByMot, &pCfg->data[IQ_YEE_DERING_MOT], sizeof(pParam->u8DerGainByMot));
    _IQ_API_DeringShift(u16DerShiftByY, &pCfg->data[IQ_YEE_DERING_SFT_X]);
    for (i = 0; i < 9; i++)
    {
        pParam->u16DerOverShootLimitByY[i] = IQ_CLIP(IQCFG_U16(*pCfg, IQ_YEE_DERING_UB + i * 2) - u16DerShiftByY[i], 0, 0x7ff);
        pParam->u16DerUnderShootLimitByY[i] = IQ_CLIP(u16DerShiftByY[i] - IQCFG_U16(*pCfg, IQ_YEE_DERING_LB + i * 2), 0, 0x7ff);
    }
    pParam->u8DerBlendRatio = pCfg->data[IQ_YEE_DERING_BLEND_RATIO];
    CamOsMemcpy(pParam->u8StrengthByHue, &pCfg->data[IQ_YEE_EE_ADJBYHUE], sizeof(pParam->u8StrengthByHue));
    CamOsMemcpy(pParam->u8StrengthBySat, &pCfg->data[IQ_YEE_EE_SAT_TH], sizeof(pParam->u8StrengthBySat));
    CamOsMemcpy(pParam->u8BranchGainByStd, &pCfg->data[IQ_YEE_EE_BRANCH_STDV_GAIN], sizeof(pParam->u8BranchGainByStd));
}

static void _IQ_API_GetYeeExParam(MI_ISP_IQ_SharpnessExParam_t *pParam, IQ_YEE1_CFG *pCfg)
{
    MS_U16 u16DerShiftByY[9];
    int i;

    pParam->u8Sharpness[0] = pCfg->data[IQ_YEE1_H_ALL_GAIN];
    pParam->u8Sharpness[1] = pCfg->data[IQ_YEE1_M_ALL_GAIN];
    pParam->u8StateByGain = pCfg->data[IQ_YEE1_FREQ_STATE_GAIN];
    pParam->u8StateByOffset = pCfg->data[IQ_YEE1_FREQ_STATE_COR];
    pParam->u16WeiByState[0] = IQCFG_U16(*pCfg, IQ_YEE1_FREQ_WEI_ALL_S);
    pParam->u16WeiByState[1] = IQCFG_U16(*pCfg, IQ_YEE1_FREQ_WEI_ALL_S + 2);
    pParam->u16WeiByState[2] = IQCFG_U16(*pCfg, IQ_YEE1_FREQ_WEI_ALL_M);
    pParam->u16WeiByState[3] = IQCFG_U16(*pCfg, IQ_YEE1_FREQ_WEI_ALL_M + 2);
    pParam->u16EdgeGain = IQCFG_U16(*pCfg, IQ_YEE1_EDGE_GAIN);
    CamOsMemcpy(pParam->u8StdvByY, &pCfg->data[IQ_YEE1_STDV_Y], sizeof(pParam->u8StdvByY));
    CamOsMemcpy(pParam->u8StdvByMot, &pCfg->data[IQ_YEE1_STDV_GAIN_MOT], sizeof(pParam->u8StdvByMot));
    CamOsMemcpy(pParam->u16WeiByMot, &pCfg->data[IQ_YEE1_FREQ_WEI_MOT_ALL], sizeof(pParam->u16WeiByMot));
    CamOsMemcpy(pParam->u8GainByStd, &pCfg->data[IQ_YEE1_EE_STDV_GAIN], sizeof(pParam->u8GainByStd));
    CamOsMemcpy(pParam->u8GainByStdSft, &pCfg->data[IQ_YEE1_EE_STDV_GAIN_SFT_X], sizeof(pParam->u8GainByStdSft));
    CamOsMemcpy(pParam->u8CorByY, &pCfg->data[IQ_YEE1_COR_P], sizeof(pParam->u8CorByY));
    CamOsMemcpy(pParam->u8SclByY, &pCfg->data[IQ_YEE1_SCALE_P], sizeof(pParam->u8SclByY));
    CamOsMemcpy(pParam->u8GainByMot, &pCfg->data[IQ_YEE1_GAIN_BYMOT], sizeof(pParam->u8GainByMot));
    CamOsMemcpy(pParam->u8DerOverShootGain, &pCfg->data[IQ_YEE1_DERING_PGAIN], sizeof(pParam->u8DerOverShootGain));
    CamOsMemcpy(pParam->u8DerUnderShootGain, &pCfg->data[IQ_YEE1_DERING_NGAIN], sizeof(pParam->u8DerUnderShootGain));
    CamOsMemcpy(pParam->u8DerGainByMot, &pCfg->data[IQ_YEE1_DERING_MOT], sizeof(pParam->u8DerGainByMot));
    _IQ_API_DeringShift(u16DerShiftByY, &pCfg->data[IQ_YEE1_DERING_SFT_X]);
    for (i = 0; i < 9; i++)
    {
        pParam->u16DerOverShootLimitByY[i] = IQ_CLIP(IQCFG_U16(*pCfg, IQ_YEE1_DERING_UB + i * 2) - u16DerShiftByY[i], 0, 0x7ff);
        pParam->u16DerUnderShootLimitByY[i] = IQ_CLIP(u16DerShiftByY[i] - IQCFG_U16(*pCfg, IQ_YEE1_DERING_LB + i * 2), 0, 0x7ff);
    }
    pParam->u8DerBlendRatio = pCfg->data[IQ_YEE1_DERING_BLEND_RATIO];
    CamOsMemcpy(pParam->u8StrengthByHue, &pCfg->data[IQ_YEE1_EE_ADJBYHUE], sizeof(pParam->u8StrengthByHue));
    CamOsMemcpy(pParam->u8StrengthBySat, &pCfg->data[IQ_YEE1_EE_SAT_TH], sizeof(pParam->u8StrengthBySat));
    CamOsMemcpy(pParam->u8EdgeKillLutSft, &pCfg->data[IQ_YEE1_ETC_SFT_X], sizeof(pParam->u8EdgeKillLutSft));
    CamOsMemcpy(pParam->u16EdgeKillLutUp, &pCfg->data[IQ_YEE1_ETC_P], sizeof(pParam->u16EdgeKillLutUp));
    for (i = 0; i < 7; i++)
    {
        pParam->u16EdgeKillLutDown[i] = -IQCFG_U16(*pCfg, IQ_YEE1_ETC_N + i * 2);
    }
}

static void _IQ_API_GetDpcParam(MI_ISP_IQ_DynamicDpParam_t *pParam, IQ_DPC_CFG *pCfg)
{
    int i;

    pParam->bHotPixEn = pCfg->data[IQ_DPC_LIGHT_EN];
    pParam->bDarkPixEn = pCfg->data[IQ_DPC_DARK_EN];
    pParam->u16HotPixCompSlpoe = IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_LR) >> 4;
    pParam->u16DarkPixCompSlpoe = IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_DR) >> 4;
    CamOsMemcpy(pParam->u8DpcThSft, &pCfg->data[IQ_DPC_TH_X], sizeof(pParam->u8DpcThSft));
    CamOsMemcpy(pParam->u16DpcThLut, &pCfg->data[IQ_DPC_TH_Y], sizeof(pParam->u16DpcThLut));
    pParam->bBlendEn = pCfg->data[IQ_DPC_BLEND_EN];
    for (i = 0; i < 5; i++)
    {
        pParam->u16DiffLut[i] = IQCFG_U16(*pCfg, IQ_DPC_THR_LUT_OUT + i * 2);
        pParam->u16YLut[i] = IQCFG_U16(*pCfg, IQ_DPC_Y_LUT_OUT + i * 2);
    }
    pParam->u16YLut[5] = 200;
    pParam->u16DiffLut[5] = 0x400;
}

static void _IQ_API_GetDpcClusterParam(MI_ISP_IQ_DynamicDpClusterAttr_t *pParam, IQ_DPC_CFG *pCfg)
{
    int i;

    pParam->bSortEn = pCfg->data[IQ_DPC_SORT_EN];
    pParam->bSortRGGBEn[0] = pCfg->data[IQ_DPC_SORT_R_EN];
    pParam->bSortRGGBEn[1] = pCfg->data[IQ_DPC_SORT_GR_EN];
    pParam->bSortRGGBEn[2] = pCfg->data[IQ_DPC_SORT_GB_EN];
    pParam->bSortRGGBEn[3] = pCfg->data[IQ_DPC_SORT_B_EN];
    for (i = 0; i < 6; i++)
    {
        pParam->u16SortLumTblL[i] = IQCFG_U16(*pCfg, IQ_DPC_SORT_LUMTBL_L + i * 2);
        pParam->u16SortLumTblD[i] = IQCFG_U16(*pCfg, IQ_DPC_SORT_LUMTBL_D + i * 2);
    }
}

static void _IQ_API_GetWdrParam(MI_ISP_IQ_WdrParam_t *pParam, IQ_WDRLOC_CFG *pCfg)
{
    int i;

    pParam->u8GlobalDarkToneEnhance = 0;
    pParam->u8Strength = 128;
    pParam->u8DarkLimit = 0;
    pParam->u8BrightLimit = 0;
    pParam->u8DarkLimitSft = pCfg->data[IQ_WDRLOC_AMPBASE_DARK];
    pParam->u8BrightLimitSft = pCfg->data[IQ_WDRLOC_AMPBASE_BRIGHT];
    pParam->u8DeSatYMode = pCfg->data[IQ_WDRLOC_SAT_YMODE];
    pParam->bDeSatCrEn = E_SS_IQ_FALSE;
    pParam->u16WDRStrByYOft = IQCFG_U16(*pCfg, IQ_WDRLOC_ALPHA_I);
    pParam->u8DeSatSrcSel = pCfg->data[IQ_WDRLOC_SAT_SRC];
    for (i = 0; i < 15; i++)
    {
        pParam->u8WDRStrByYSft[i] = pCfg->data[IQ_WDRLOC_ALPHA_S + i];
        pParam->u8DeSatSft[i] = pCfg->data[IQ_WDRLOC_SAT_S + i];
    }
    for (i = 0; i < 16; i++)
    {
        pParam->u16WDRStrByY[i] = IQCFG_U16(*pCfg, IQ_WDRLOC_ALPHA_V + i * 2);
        pParam->u8DeSatCbLut[i] = pCfg->data[IQ_WDRLOC_SAT_CB + i * 2];
        pParam->u8DeSatCrLut[i] = pCfg->data[IQ_WDRLOC_SAT_CR + i * 2];
    }
    pParam->u16DeSatOft = IQCFG_U16(*pCfg, IQ_WDRLOC_SAT_I);
    pParam->u8DeSatBlendV = pCfg->data[IQ_WDRLOC_SAT_BLEND_V];
}

static void _IQ_API_InitWdrLtm(IQAPI20_t *pApi, int level, MI_ISP_IQ_WdrLtmParam_t *pParam, IQ_WDRLOC_CFG *pCfg)
{
    int i;

    pParam->u8LocalStr = 128;
    pParam->u8LevelStr = 128;
    pParam->u8LocalDetailEnhance = 4;
    pParam->u8CoarseFltCoef = 4;
    pParam->u8CoarseToneMapStr = 64;
    pParam->u8FineFltCoef = 3;
    pParam->u8FineToneMapStr = 64;
    for (i = 0; i < 4; i++)
    {
        pApi->u8LevelDefStr[level][i] = pCfg->data[IQ_WDRLOC_SYN_L + i];
        pApi->u8CoaseTMDefStr[level][i] = pCfg->data[IQ_WDRLOC_SYN_C1 + i];
        pApi->u16FineTMDefStr[level][i] = IQCFG_U16(*pCfg, IQ_WDRLOC_SYN_C2 + i * 2);
    }
}

static void _IQ_API_GetWdrNrParam(MI_ISP_IQ_WdrNrParam_t *pParam, IQ_WDRLOC_CFG *pCfg)
{
    pParam->u8Strength = pCfg->data[IQ_WDRLOC_NR_STR];
    CamOsMemcpy(pParam->u8NrStrMot, &pCfg->data[IQ_WDRLOC_NR_STR_MOT], sizeof(pParam->u8NrStrMot));
    pParam->u8NrSlp = pCfg->data[IQ_WDRLOC_NR_SLP];
    CamOsMemcpy(pParam->u8NoiseLevelLut_X, &pCfg->data[IQ_WDRLOC_NOISE_LEVEL_LUT_X], sizeof(pParam->u8NoiseLevelLut_X));
    CamOsMemcpy(pParam->u16NoiseLevelLut_Y, &pCfg->data[IQ_WDRLOC_NOISE_LEVEL_LUT_Y], sizeof(pParam->u16NoiseLevelLut_Y));
    CamOsMemcpy(pParam->u8NoiseLevelMot, &pCfg->data[IQ_WDRLOC_NR_NOS_MOT], sizeof(pParam->u8NoiseLevelMot));
}

static void _IQ_API_GetWdrCurveFullParam(MI_ISP_IQ_WdrCurveFullParam_t *pParam, IQ_WDRLOC_CFG *pCfg, IQMode_e nMode)
{
    MS_BOOL bHdr = nMode == IQ_MODE_HDR || nMode == IQ_MODE_HDR_EMBED;
    int i;

    for (i = 0; i < 63; i++)
    {
        pParam->u8GlobalToneSft[i] = IQ_CLIP(pCfg->data[(bHdr ? IQ_WDRLOC_FB_S_HDR : IQ_WDRLOC_FB_S) + i] - 4, 1, 15);
    }
    for (i = 0; i < 64; i++)
    {
        pParam->u16GlobalToneLut[i] = IQCFG_S16(*pCfg, (bHdr ? IQ_WDRLOC_FB_V_HDR : IQ_WDRLOC_FB_V) + i * 2) << 4;
    }
    for (i = 0; i < 33; i++)
    {
        pParam->u16Curve1[i] = IQCFG_S16(*pCfg, IQ_WDRLOC_NONLINEAR_C + i * 2) << 4;
        pParam->u16Curve2[i] = IQCFG_U32(*pCfg, IQ_WDRLOC_LINEAR_C + i * 4) >> 4;
    }
}

static void _IQ_API_GetDefogParam(MI_ISP_IQ_DefogParam_t *pParam, IQ_DEFOG_CFG *pCfg)
{
    CamOsMemcpy(pParam->u16StrengthByY, &pCfg->data[IQ_DEFOG_DCM_V], sizeof(pParam->u16StrengthByY));
    CamOsMemcpy(pParam->u8StrengthByYSft, &pCfg->data[IQ_DEFOG_DCM_S], sizeof(pParam->u8StrengthByYSft));
    pParam->u16ATMColor[0] = IQCFG_U16(*pCfg, IQ_DEFOG_ATMR);
    pParam->u16ATMColor[1] = IQCFG_U16(*pCfg, IQ_DEFOG_ATMG);
    pParam->u16ATMColor[2] = IQCFG_U16(*pCfg, IQ_DEFOG_ATMB);
}

static void _IQ_API_GetHdrParam(MI_ISP_IQ_HdrParam_t *pParam, IQ_HDR_CFG *pCfg)
{
    pParam->u16YwtTh1 = IQCFG_U16(*pCfg, IQ_HDR_YWT_TH1);
    pParam->u16YwtTh2 = IQCFG_U16(*pCfg, IQ_HDR_YWT_TH2);
    pParam->u8YSrcStr[0] = pCfg->data[IQ_HDR_L_BLEND_V];
    pParam->u8YSrcStr[1] = pCfg->data[IQ_HDR_S_BLEND_V];
    pParam->u8NrStr = pCfg->data[IQ_HDR_BNR_FILTER_STR];
    pParam->u8NrPreStr = pCfg->data[IQ_HDR_BNR_PREFLT_STR];
    pParam->u16NrYTh1 = IQCFG_U16(*pCfg, IQ_HDR_YWT_NR_TH1);
    pParam->u16NrYTh2 = IQCFG_U16(*pCfg, IQ_HDR_YWT_NR_TH2);
    pParam->u8NrKernelStr = pCfg->data[IQ_HDR_BNR_WEI_X];
    CamOsMemcpy(pParam->u16NoiseLevel, &pCfg->data[IQ_HDR_NOISE_LEVEL], sizeof(pParam->u16NoiseLevel));
    CamOsMemcpy(pParam->u8NrYGain, &pCfg->data[IQ_HDR_BNR_LUMA_GAIN_Y], sizeof(pParam->u8NrYGain));
    CamOsMemcpy(pParam->u8NrYSft, &pCfg->data[IQ_HDR_BNR_LUMA_DIST_X], sizeof(pParam->u8NrYSft));
    CamOsMemcpy(pParam->u8NrKernelStrWei, &pCfg->data[IQ_HDR_BNR_WEI_Y], sizeof(pParam->u8NrKernelStrWei));
    CamOsMemcpy(pParam->u8MotAdjSft1, &pCfg->data[IQ_HDR_MOTIONL_ADJ_X], sizeof(pParam->u8MotAdjSft1));
    CamOsMemcpy(pParam->u8MoLuBlendSft, &pCfg->data[IQ_HDR_BLEND_RATIO_X], sizeof(pParam->u8MoLuBlendSft));
    CamOsMemcpy(pParam->u16MotAdj1, &pCfg->data[IQ_HDR_MOTIONL_ADJ_Y], sizeof(pParam->u16MotAdj1));
    CamOsMemcpy(pParam->u16MotAdj2, &pCfg->data[IQ_HDR_MOTIONP_ADJ_Y], sizeof(pParam->u16MotAdj2));
    CamOsMemcpy(pParam->u16MotAdj3, &pCfg->data[IQ_HDR_MOTIONN_ADJ_Y], sizeof(pParam->u16MotAdj3));
    CamOsMemcpy(pParam->u16MoLuBlendY, &pCfg->data[IQ_HDR_BLEND_RATIO_Y], sizeof(pParam->u16MoLuBlendY));
}

static void _IQ_API_GetHdrExParam(MI_ISP_IQ_HdrExParam_t *pParam, IQ_HDR_CFG *pCfg)
{
    pParam->bDbgEn = pCfg->data[IQ_HDR_DBG_MODE];
    pParam->bDynRatioEn = pCfg->data[IQ_HDR_DYN_RATIO_EN];
    pParam->bNrEn = pCfg->data[IQ_HDR_BNR_EN];
    pParam->u8DynRatioSrcSel = pCfg->data[IQ_HDR_C_REF_SEL];
    pParam->u8YSrcSel = pCfg->data[IQ_HDR_Y_SRC_SEL];
    pParam->u8NoiseLevelSrcSel = pCfg->data[IQ_HDR_NOISE_LEVEL_LUMA_SEL];
    pParam->u8MotMaxVal = pCfg->data[IQ_HDR_MOTION_MAXVAL_MODE];
    CamOsMemcpy(pParam->u8MotAdjSft2, &pCfg->data[IQ_HDR_MOTIONP_ADJ_X], sizeof(pParam->u8MotAdjSft2));
    pParam->u8MotScale = pCfg->data[IQ_HDR_Y_SRC_SCALE];
    pParam->u16PostGain = IQCFG_U16(*pCfg, IQ_HDR_AE_GAIN);
}

static void _IQ_API_InitLsc(iq_handle_t *handle, MI_ISP_IQ_LscType_t *pLsc)
{
    IQ_LSC_CFG *pCfg = &handle->iq.IQ_LSC[0];
    int distance;
    int shift = -8;
    int i;
    int j;

    pLsc->bEnable = E_SS_IQ_FALSE;
    if (pCfg->data[IQ_LSC_SHIFT] == 0)
    {
        pLsc->u16CenterX = (int)handle->IqInput->nCropSizeW / 2;
        pLsc->u16CenterY = (int)handle->IqInput->nCropSizeH / 2;
        distance = (int)handle->IqInput->nCropSizeW / 2 * ((int)handle->IqInput->nCropSizeW / 2) + (int)handle->IqInput->nCropSizeH / 2 * ((int)handle->IqInput->nCropSizeH / 2);
        for (; distance > 1; distance >>= 1)
        {
            shift++;
        }
        pLsc->u8Shift = IQ_CLIP(shift, 0, 31);
    }
    else
    {
        pLsc->u16CenterX = IQCFG_U16(*pCfg, IQ_LSC_CENTER_X);
        pLsc->u16CenterY = IQCFG_U16(*pCfg, IQ_LSC_CENTER_Y);
        pLsc->u8Shift = pCfg->data[IQ_LSC_SHIFT];
    }
    pLsc->u16RateX = IQCFG_U16(*pCfg, IQ_LSC_RATE_X);
    pLsc->u16RateY = IQCFG_U16(*pCfg, IQ_LSC_RATE_Y);
    for (i = 0; i < 3; i++)
    {
        pCfg = &handle->iq.IQ_LSC[i];
        for (j = 0; j < 32; j++)
        {
            pLsc->u16RGainTable[i * 32 + j] = IQCFG_U16(*pCfg, IQ_LSC_R_GAIN_TABLE + j * 2);
            pLsc->u16GGainTable[i * 32 + j] = IQCFG_U16(*pCfg, IQ_LSC_G_GAIN_TABLE + j * 2);
            pLsc->u16BGainTable[i * 32 + j] = IQCFG_U16(*pCfg, IQ_LSC_B_GAIN_TABLE + j * 2);
        }
    }
}

static void _IQ_API_InitTemp(MI_ISP_IQ_TempParam_t *pParam)
{
    pParam->u8SharpnessRatio[0] = 50;
    pParam->u8SharpnessRatio[1] = 50;
    pParam->u8SaturationRatio = 50;
    pParam->u8ColorToneRatio[0] = 50;
    pParam->s16ObcOffset = 0;
    pParam->u8DynamicDPRatio = 50;
    pParam->u8CrosstalkRatio = 50;
    pParam->u8NRDeSpikeRatio = 50;
    pParam->u8NR3DRatio[0] = 50;
    pParam->u8NR3DRatio[1] = 50;
    pParam->u8NRLumaRatio = 50;
    pParam->u8ColorToneRatio[1] = 50;
    pParam->u8ColorToneRatio[2] = 50;
}

MS_S32 IQ_API_InitParameters(iq_handle_t *handle, IQAPI20_t *pApi)
{
    static const MI_ISP_IQ_WdrCurveParam_t wdrCurve = {
  .s32Curve1 = {492, 0x1000, 492, 0x1000, 0x400, 0x400, 0x400, 0x9a6, 0x800},
  .s32GlobalTone = {256, 32, 4, 0x400, -6, 0x1432, 0x800},
  .s32Curve2 = {5, 0x6ca, 5, 0x6ca, 490, 0x400, -6, 0xed8, 0x800},
 };
    static const MS_U16 r2y[9] = {66, 129, 25, 986, 950, 112, 112, 930, 1006};
    int i;
    int j;

    for (i = 0; i < E_API20_MAX; i++)
    {
        pApi->APITrigger.APICHK[i] = 0;
        pApi->BYPASS.BypassCHK[i] = 0;
    }
    for (i = 0; i < E_BLKMAX; i++)
    {
        CamOsMemset(handle->IP2API[i], 0, sizeof(handle->IP2API[i]));
        IQ_API_IP2API(handle, i);
    }
    handle->IQGroupHold = 0;
    CamOsMemcpy(handle->iq_api20.IQ_AIBNR, handle->iq.IQ_AIBNR, sizeof(handle->iq_api20.IQ_AIBNR));
    pApi->AIBNR.bEnable = E_SS_IQ_FALSE;
    pApi->AIBNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->AIBNR.u8DbgMode = 0;
    _IQ_API_GetAibnrParam(&pApi->AIBNR.stManual.stParaAPI, &handle->iq_sub.IQ_AIBNR);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetAibnrParam(&pApi->AIBNR.stAuto.stParaAPI[i], &handle->iq.IQ_AIBNR[i]);
    }
    pApi->AIBNR_OBC.bEnable = E_SS_IQ_FALSE;
    pApi->AIBNR_OBC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    CamOsMemset(&pApi->AIBNR_OBC.stManual, 0, sizeof(pApi->AIBNR_OBC.stManual));
    CamOsMemset(&pApi->AIBNR_OBC.stAuto, 0, sizeof(pApi->AIBNR_OBC.stAuto));
    pApi->AIBNR_EX.bEnable = E_SS_IQ_FALSE;
    _IQ_API_GetAibnrExParam(&pApi->AIBNR_EX.stManual.stParaAPI, &handle->iq_sub.IQ_AIBNR);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetAibnrExParam(&pApi->AIBNR_EX.stAuto.stParaAPI[i], &handle->iq.IQ_AIBNR[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
    pApi->DM.bEnable = E_SS_IQ_FALSE;
    pApi->DM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->DM.u8DbgMode = handle->iq_sub.IQ_DM.data[IQ_DM_DBG_MODE];
    _IQ_API_GetDemosaicParam(&pApi->DM.stManual.stParaAPI, &handle->iq_sub.IQ_DM);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetDemosaicParam(&pApi->DM.stAuto.stParaAPI[i], &handle->iq.IQ_DM[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_PFC, handle->iq.IQ_PFC, sizeof(handle->iq_api20.IQ_PFC));
    pApi->PFC.bEnable = E_SS_IQ_FALSE;
    pApi->PFC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->PFC.u8DbgEn = handle->iq_sub.IQ_WDRLOC.data[IQ_WDRLOC_DBG_MODE] != 0 ? handle->iq_sub.IQ_PFC.data[IQ_PFC_DBG_MODE] + 1 : 0;
    _IQ_API_GetPfcParam(&pApi->PFC.stManual.stParaAPI, &handle->iq_sub.IQ_PFC);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetPfcParam(&pApi->PFC.stAuto.stParaAPI[i], &handle->iq.IQ_PFC[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_FPN, handle->iq.IQ_FPN, sizeof(handle->iq_api20.IQ_FPN));
    _IQ_API_InitFpn(&pApi->FPN, &handle->iq_sub.IQ_FPN);
    pApi->AWBALIGN.bEnable = E_SS_IQ_FALSE;
    pApi->AWBALIGN.u16Rgain = 0x400;
    pApi->AWBALIGN.u16Grgain = 0x400;
    pApi->AWBALIGN.u16Gbgain = 0x400;
    pApi->AWBALIGN.u16Bgain = 0x400;
    pApi->AWBALIGN.u32YCompensate = 0x400;
    CamOsMemcpy(handle->iq_api20.IQ_NR3D, handle->iq.IQ_NR3D, sizeof(handle->iq_api20.IQ_NR3D));
    pApi->NR3D.bEnable = E_SS_IQ_FALSE;
    pApi->NR3D.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->NR3D.bDbgEn = handle->iq_sub.IQ_NR3D.data[IQ_NR3D_TNR_DBG];
    _IQ_API_GetNr3dParam(&pApi->NR3D.stManual.stParaAPI, &handle->iq_sub.IQ_NR3D);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetNr3dParam(&pApi->NR3D.stAuto.stParaAPI[i], &handle->iq.IQ_NR3D[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_SIIR, handle->iq.IQ_SIIR, sizeof(handle->iq_api20.IQ_SIIR));
    pApi->SIIR.bEnable = E_SS_IQ_FALSE;
    pApi->SIIR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetSiirParam(&pApi->SIIR.stManual.stParaAPI, &handle->iq_sub.IQ_SIIR, &handle->iq_sub.IQ_XNR);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetSiirParam(&pApi->SIIR.stAuto.stParaAPI[i], &handle->iq.IQ_SIIR[i], &handle->iq.IQ_XNR[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_XNR, handle->iq.IQ_XNR, sizeof(handle->iq_api20.IQ_XNR));
    pApi->XNR.bEnable = E_SS_IQ_FALSE;
    pApi->XNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->XNR.bDbgEn = E_SS_IQ_FALSE;
    _IQ_API_GetXnrParam(&pApi->XNR.stManual.stParaAPI, &handle->iq_sub.IQ_XNR);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetXnrParam(&pApi->XNR.stAuto.stParaAPI[i], &handle->iq.IQ_XNR[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_YUVGAMA, handle->iq.IQ_YUVGAMA, sizeof(handle->iq_api20.IQ_YUVGAMA));
    pApi->YUVGMA.bEnable = E_SS_IQ_FALSE;
    pApi->YUVGMA.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetYuvGammaParam(&pApi->YUVGMA.stManual.stParaAPI, &handle->iq_sub.IQ_YUVGAMA);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetYuvGammaParam(&pApi->YUVGMA.stAuto.stParaAPI[i], &handle->iq.IQ_YUVGAMA[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_SPIKENR, handle->iq.IQ_SPIKENR, sizeof(handle->iq_api20.IQ_SPIKENR));
    pApi->NRDeSpike.bEnable = E_SS_IQ_FALSE;
    pApi->NRDeSpike.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->NRDeSpike.u8DbgMode = handle->iq_sub.IQ_SPIKENR.data[IQ_SPIKENR_DBG_SEL];
    _IQ_API_GetSpikenrParam(&pApi->NRDeSpike.stManual.stParaAPI, &handle->iq_sub.IQ_SPIKENR);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetSpikenrParam(&pApi->NRDeSpike.stAuto.stParaAPI[i], &handle->iq.IQ_SPIKENR[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_CCM, handle->iq.IQ_CCM, sizeof(handle->iq_api20.IQ_CCM));
    pApi->CCM.bEnable = E_SS_IQ_FALSE;
    pApi->CCM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->CCM.stAuto.bISOActEn = E_SS_IQ_FALSE;
    pApi->CCM.stManual.u8CCMSat = 100;
    for (j = 0; j < 9; j++)
    {
        pApi->CCM.stManual.u16CCM[j + j / 3] = IQCFG_U16(handle->iq.IQ_CCM[2], IQ_CCM_COEFF + j * 2);
    }
    for (i = 0; i < 16; i++)
    {
        for (j = 0; j < 9; j++)
        {
            pApi->CCM.stAuto.stParaAPI[i].u16CCM[j + j / 3] = IQCFG_U16(handle->iq.IQ_CCM[i], IQ_CCM_COEFF + j * 2);
        }
        pApi->CCM.stAuto.stParaAPI[i].u16CCTthr = IQCFG_U16(handle->iq.IQ_CCM[0], IQ_CCM_CCT_THR + i * 2);
        pApi->CCM.stAuto.stParaAPI[i].u8CCMSat = 100;
    }
    _IQ_API_CcmSum(&pApi->CCM);
    CamOsMemcpy(handle->iq_api20.IQ_YCUVM10, handle->iq.IQ_YCUVM10, sizeof(handle->iq_api20.IQ_YCUVM10));
    CamOsMemcpy(handle->iq_api20.IQ_ADJUV, handle->iq.IQ_ADJUV, sizeof(handle->iq_api20.IQ_ADJUV));
    pApi->SAT.bEnable = E_SS_IQ_FALSE;
    pApi->SAT.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->SAT.stManual.stParaAPI.u8SatAllStr = handle->iq_sub.IQ_YCUVM10.data[IQ_UVM10_M];
    _IQ_API_GetSaturationParam(&pApi->SAT.stManual.stParaAPI, &handle->iq_sub.IQ_ADJUV);
    for (i = 0; i < 16; i++)
    {
        pApi->SAT.stAuto.stParaAPI[i].u8SatAllStr = handle->iq.IQ_YCUVM10[i].data[IQ_UVM10_M];
        _IQ_API_GetSaturationParam(&pApi->SAT.stAuto.stParaAPI[i], &handle->iq.IQ_ADJUV[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_DOBC, handle->iq.IQ_DOBC, sizeof(handle->iq_api20.IQ_DOBC));
    pApi->DOBC.bEnable = E_SS_IQ_FALSE;
    pApi->DOBC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetDobcParam(&pApi->DOBC.stManual.stParaAPI, &handle->iq_sub.IQ_DOBC);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetDobcParam(&pApi->DOBC.stAuto.stParaAPI[i], &handle->iq.IQ_DOBC[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_OBC_P1, handle->iq.IQ_OBC_P1, sizeof(handle->iq_api20.IQ_OBC_P1));
    pApi->OBC_P1.bEnable = E_SS_IQ_FALSE;
    pApi->OBC_P1.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetObcP1Param(&pApi->OBC_P1.stManual.stParaAPI, &handle->iq_sub.IQ_OBC_P1);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetObcP1Param(&pApi->OBC_P1.stAuto.stParaAPI[i], &handle->iq.IQ_OBC_P1[i]);
    }
    pApi->FCOLOR.bEnable = E_SS_IQ_FALSE;
    pApi->FCOLOR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->FCOLOR.bDbgEn = handle->iq_sub.IQ_DM.data[IQ_DM_DBG_MODE] != E_SS_IQ_FALSE;
    _IQ_API_GetFalseColorParam(&pApi->FCOLOR.stManual.stParaAPI, &handle->iq_sub.IQ_DM);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetFalseColorParam(&pApi->FCOLOR.stAuto.stParaAPI[i], &handle->iq.IQ_DM[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_ANTICT, handle->iq.IQ_ANTICT, sizeof(handle->iq_api20.IQ_ANTICT));
    pApi->CR.bEnable = E_SS_IQ_FALSE;
    pApi->CR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetCrosstalkParam(&pApi->CR.stManual.stParaAPI, &handle->iq_sub.IQ_ANTICT);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetCrosstalkParam(&pApi->CR.stAuto.stParaAPI[i], &handle->iq.IQ_ANTICT[i]);
    }
    pApi->HUE.bEnable = E_SS_IQ_FALSE;
    pApi->HUE.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->HUE.stManual.stParaAPI.u32Lev = 50;
    pApi->BRI.bEnable = E_SS_IQ_FALSE;
    pApi->BRI.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->BRI.stManual.stParaAPI.u32Lev = 50;
    pApi->LIG.bEnable = E_SS_IQ_FALSE;
    pApi->LIG.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->LIG.stManual.stParaAPI.u32Lev = 50;
    pApi->CST.bEnable = E_SS_IQ_FALSE;
    pApi->CST.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->CST.stManual.stParaAPI.u32Lev = 50;
    for (i = 0; i < 16; i++)
    {
        pApi->HUE.stAuto.stParaAPI[i].u32Lev = 50;
        pApi->BRI.stAuto.stParaAPI[i].u32Lev = 50;
        pApi->LIG.stAuto.stParaAPI[i].u32Lev = 50;
        pApi->CST.stAuto.stParaAPI[i].u32Lev = 50;
    }
    CamOsMemcpy(handle->iq_api20.IQ_GAMA_C2A_ISP, handle->iq.IQ_GAMA_C2A_ISP, sizeof(handle->iq_api20.IQ_GAMA_C2A_ISP));
    pApi->GMA.bEnable = E_SS_IQ_FALSE;
    pApi->GMA.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetRgbGammaParam(&pApi->GMA.stManual.stParaAPI, &handle->iq_sub.IQ_GAMA_C2A_ISP);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetRgbGammaParam(&pApi->GMA.stAuto.stParaAPI[i], &handle->iq.IQ_GAMA_C2A_ISP[i]);
    }
    pApi->ADAPT_GMA.bEnable = E_SS_IQ_FALSE;
    for (i = 0; i < 256; i++)
    {
        pApi->ADAPT_GMA.u16BTGamma[i] = IQCFG_U16(handle->iq.IQ_GAMA_C2A_ISP[0], IQ_GAMA_C2A_ISP_LUT_G + i * 2);
        pApi->ADAPT_GMA.u16DTGamma[i] = pApi->ADAPT_GMA.u16BTGamma[i];
    }
    pApi->CTG.bEnable = E_SS_IQ_FALSE;
    pApi->CTG_Flag.uEnable_pre = 0;
    pApi->CTG_Flag.uGrayToColor = 0;
    pApi->CTG_Flag.uColorToGray = 0;
    pApi->CTG_Flag.uKeepColor = 1;
    pApi->CTG_Flag.uKeepGray = 0;
    CamOsMemcpy(handle->iq_api20.IQ_GNR, handle->iq.IQ_GNR, sizeof(handle->iq_api20.IQ_GNR));
    pApi->GNR.bEnable = E_SS_IQ_FALSE;
    pApi->GNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->GNR.u8DbgMode = handle->iq_sub.IQ_GNR.data[IQ_GNR_EDGE_DBG_SEL];
    _IQ_API_GetGnrParam(&pApi->GNR.stManual.stParaAPI, &handle->iq_sub.IQ_GNR);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetGnrParam(&pApi->GNR.stAuto.stParaAPI[i], &handle->iq.IQ_GNR[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_HSV, handle->iq.IQ_HSV, sizeof(handle->iq_api20.IQ_HSV));
    pApi->HSV.bEnable = E_SS_IQ_FALSE;
    pApi->HSV.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->HSV.u8DebugMode = 0;
    _IQ_API_GetHsvParam(&pApi->HSV.stManual.stParaAPI, &handle->iq_sub.IQ_HSV);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetHsvParam(&pApi->HSV.stAuto.stParaAPI[i], &handle->iq.IQ_HSV[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_YEE, handle->iq.IQ_YEE, sizeof(handle->iq_api20.IQ_YEE));
    pApi->SHP.bEnable = E_SS_IQ_FALSE;
    pApi->SHP.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->SHP.bDbgEn = handle->iq_sub.IQ_YEE.data[IQ_YEE_EE_DBG_EN];
    _IQ_API_GetYeeParam(&pApi->SHP.stManual.stParaAPI, &handle->iq_sub.IQ_YEE);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetYeeParam(&pApi->SHP.stAuto.stParaAPI[i], &handle->iq.IQ_YEE[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_YEE1, handle->iq.IQ_YEE1, sizeof(handle->iq_api20.IQ_YEE1));
    pApi->SHP_EX.bEnable = E_SS_IQ_FALSE;
    pApi->SHP_EX.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->SHP_EX.bDbgEn = handle->iq_sub.IQ_YEE1.data[IQ_YEE1_EE_DBG_EN];
    _IQ_API_GetYeeExParam(&pApi->SHP_EX.stManual.stParaAPI, &handle->iq_sub.IQ_YEE1);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetYeeExParam(&pApi->SHP_EX.stAuto.stParaAPI[i], &handle->iq.IQ_YEE1[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_DARK_SHADING, handle->iq.IQ_DARK_SHADING, sizeof(handle->iq_api20.IQ_DARK_SHADING));
    pApi->DARK_SHADING.bEnable = E_SS_IQ_FALSE;
    pApi->DARK_SHADING.stManual.stParaAPI.u16Radius = IQCFG_U16(handle->iq_sub.IQ_DARK_SHADING, IQ_DARK_SHADING_RADIUS);
    pApi->DARK_SHADING.stManual.stParaAPI.u8SmoothBoundary = handle->iq_sub.IQ_DARK_SHADING.data[IQ_DARK_SHADING_BLEND_R];
    CamOsMemcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    pApi->DPC.bEnable = E_SS_IQ_FALSE;
    pApi->DPC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetDpcParam(&pApi->DPC.stManual.stParaAPI, &handle->iq_sub.IQ_DPC);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetDpcParam(&pApi->DPC.stAuto.stParaAPI[i], &handle->iq.IQ_DPC[i]);
    }
    pApi->DPC_CLUSTER.bEnable = E_SS_IQ_FALSE;
    pApi->DPC_CLUSTER.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetDpcClusterParam(&pApi->DPC_CLUSTER.stManual.stParaAPI, &handle->iq_sub.IQ_DPC);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetDpcClusterParam(&pApi->DPC_CLUSTER.stAuto.stParaAPI[i], &handle->iq.IQ_DPC[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
    pApi->WDR.bEnable = E_SS_IQ_FALSE;
    pApi->WDR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetWdrParam(&pApi->WDR.stManual.stParaAPI, &handle->iq_sub.IQ_WDRLOC);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetWdrParam(&pApi->WDR.stAuto.stParaAPI[i], &handle->iq.IQ_WDRLOC[i]);
    }
    pApi->WDR_LTM.bEnable = E_SS_IQ_FALSE;
    pApi->WDR_LTM.bDbgEn = E_SS_IQ_FALSE;
    pApi->WDR_LTM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->WDR_LTM.u8CoarseBoxNum = handle->iq_sub.IQ_WDRLOC.data[IQ_WDRLOC_BG1_BOXNUM];
    pApi->WDR_LTM.u8MediumBoxNum = handle->iq_sub.IQ_WDRLOC.data[IQ_WDRLOC_BG2_LY3_BOXNUM];
    pApi->WDR_LTM.u8FineBoxNum = handle->iq_sub.IQ_WDRLOC.data[IQ_WDRLOC_BG2_BOXNUM];
    _IQ_API_InitWdrLtm(pApi, 16, &pApi->WDR_LTM.stManual.stParaAPI, &handle->iq_sub.IQ_WDRLOC);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_InitWdrLtm(pApi, i, &pApi->WDR_LTM.stAuto.stParaAPI[i], &handle->iq.IQ_WDRLOC[i]);
    }
    pApi->WDR_NR.bEnable = E_SS_IQ_FALSE;
    pApi->WDR_NR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetWdrNrParam(&pApi->WDR_NR.stManual.stParaAPI, &handle->iq_sub.IQ_WDRLOC);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetWdrNrParam(&pApi->WDR_NR.stAuto.stParaAPI[i], &handle->iq.IQ_WDRLOC[i]);
    }
    for (i = 0; i < 3; i++)
    {
        pApi->WDRCurveFull.bEnable[i] = E_SS_IQ_FALSE;
        pApi->WDRCurveFull.enOpType[i] = E_SS_IQ_OP_TYP_AUTO;
    }
    _IQ_API_GetWdrCurveFullParam(&pApi->WDRCurveFull.stManual.stParaAPI, &handle->iq_sub.IQ_WDRLOC, handle->IqInput->nMode);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetWdrCurveFullParam(&pApi->WDRCurveFull.stAuto.stParaAPI[i], &handle->iq.IQ_WDRLOC[i], handle->IqInput->nMode);
    }
    pApi->AIWDR_FINE.bSmoothEnable = E_SS_IQ_TRUE;
    pApi->AIWDR_FINE.bEnable = E_SS_IQ_FALSE;
    pApi->AIWDR_FINE.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->AIWDR_FINE.u8Strength = 4;
    pApi->AIWDR_FINE.u8LargeScopeStr = 7;
    pApi->AIWDR_FINE.u8SmallScopeStr = 2;
    pApi->AIWDR_FINE.stManual.stParaAPI.u16AiBlendRatio = 256;
    for (i = 0; i < 16; i++)
    {
        pApi->AIWDR_FINE.stAuto.stParaAPI[i].u16AiBlendRatio = 256;
    }
    CamOsMemcpy(handle->iq_api20.IQ_R2Y, handle->iq.IQ_R2Y, sizeof(handle->iq_api20.IQ_R2Y));
    pApi->R2Y.bEnable = E_SS_IQ_FALSE;
    pApi->R2Y.stManual.stParaAPI.u8AddY16 = handle->iq.IQ_R2Y[0].data[IQ_R2Y_Y_ADD_16_POST_EN];
    for (i = 0; i < 9; i++)
    {
        pApi->R2Y.stManual.stParaAPI.u16Matrix[i] = IQCFG_U16(handle->iq.IQ_R2Y[0], IQ_R2Y_COEFF + i * 2);
    }
    CamOsMemcpy(handle->iq_api20.IQ_COLORTRANS, handle->iq.IQ_COLORTRANS, sizeof(handle->iq_api20.IQ_COLORTRANS));
    pApi->COLORTRANS.bEnable = E_SS_IQ_FALSE;
    pApi->COLORTRANS.stManual.stParaAPI.u16Y_OFST = handle->iq_sub.IQ_COLORTRANS.data[IQ_COLORTRANS_Y_OFFSET];
    pApi->COLORTRANS.stManual.stParaAPI.u16U_OFST = handle->iq_sub.IQ_COLORTRANS.data[IQ_COLORTRANS_U_OFFSET];
    pApi->COLORTRANS.stManual.stParaAPI.u16V_OFST = handle->iq_sub.IQ_COLORTRANS.data[IQ_COLORTRANS_V_OFFSET];
    for (i = 0; i < 9; i++)
    {
        pApi->COLORTRANS.stManual.stParaAPI.u16Matrix[i] = r2y[i];
    }
    pApi->COLORTRANS_EX.bEnable = E_SS_IQ_FALSE;
    pApi->COLORTRANS_EX.stManual.stParaAPI.u8Type = 0;
    CamOsMemcpy(handle->iq_api20.IQ_DEFOG, handle->iq.IQ_DEFOG, sizeof(handle->iq_api20.IQ_DEFOG));
    pApi->DEFOG.bEnable = E_SS_IQ_FALSE;
    pApi->DEFOG.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetDefogParam(&pApi->DEFOG.stManual.stParaAPI, &handle->iq_sub.IQ_DEFOG);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetDefogParam(&pApi->DEFOG.stAuto.stParaAPI[i], &handle->iq.IQ_DEFOG[i]);
    }
    CamOsMemcpy(handle->iq_api20.IQ_HDR, handle->iq.IQ_HDR, sizeof(handle->iq_api20.IQ_HDR));
    pApi->HDR.bEnable = E_SS_IQ_FALSE;
    pApi->HDR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_GetHdrParam(&pApi->HDR.stManual.stParaAPI, &handle->iq_sub.IQ_HDR);
    for (i = 0; i < 16; i++)
    {
        _IQ_API_GetHdrParam(&pApi->HDR.stAuto.stParaAPI[i], &handle->iq.IQ_HDR[i]);
    }
    pApi->HDR_EX.bEnable = E_SS_IQ_FALSE;
    _IQ_API_GetHdrExParam(&pApi->HDR_EX.stManual.stParaAPI, &handle->iq_sub.IQ_HDR);
    CamOsMemcpy(handle->iq_api20.IQ_LSC, handle->iq.IQ_LSC, sizeof(handle->iq_api20.IQ_LSC));
    _IQ_API_InitLsc(handle, &pApi->LSC);
    pApi->LSC_CTRL.bEnable = E_SS_IQ_FALSE;
    for (i = 0; i < 3; i++)
    {
        pApi->LSC_CTRL.u8RRatioByCct[i] = 128;
        pApi->LSC_CTRL.u8GRatioByCct[i] = 128;
        pApi->LSC_CTRL.u8BRatioByCct[i] = 128;
    }
    pApi->LSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    pApi->LSC_CTRL.RatioByBv.s32X[0] = -150000;
    pApi->LSC_CTRL.RatioByBv.s32X[1] = -130000;
    pApi->LSC_CTRL.RatioByBv.s32Y[0] = 0;
    pApi->LSC_CTRL.RatioByBv.s32Y[1] = 128;
    CamOsMemcpy(handle->iq_api20.IQ_ALSC, handle->iq.IQ_ALSC, sizeof(handle->iq_api20.IQ_ALSC));
    pApi->ALSC.bEnable = E_SS_IQ_FALSE;
    pApi->ALSC.u8GridX = handle->iq.IQ_ALSC[0].data[IQ_ALSC_GTBL_WIDTH_M1] + 1;
    pApi->ALSC.u8GridY = handle->iq.IQ_ALSC[0].data[IQ_ALSC_GTBL_HEIGHT_M1] + 1;
    pApi->ALSC.u8DeltaMode = 0;
    pApi->ALSC.bDeltaModeAdvEn = E_SS_IQ_FALSE;
    CamOsMemcpy(pApi->ALSC.u8DeltaLutX, &handle->iq.IQ_ALSC[0].data[IQ_ALSC_DEL_X_LUT], sizeof(pApi->ALSC.u8DeltaLutX));
    CamOsMemcpy(pApi->ALSC.u8DeltaLutY, &handle->iq.IQ_ALSC[0].data[IQ_ALSC_DEL_Y_LUT], sizeof(pApi->ALSC.u8DeltaLutY));
    for (i = 0; i < 3; i++)
    {
        pApi->ALSC.u16CCTthr[i] = IQCFG_U16(handle->iq.IQ_ALSC[i], IQ_ALSC_CCT_THR);
        CamOsMemcpy(pApi->ALSC.u16TableR[i], &handle->iq.IQ_ALSC[i].data[IQ_ALSC_R_GAIN_TABLE], sizeof(pApi->ALSC.u16TableR[i]));
        CamOsMemcpy(pApi->ALSC.u16TableG[i], &handle->iq.IQ_ALSC[i].data[IQ_ALSC_G_GAIN_TABLE], sizeof(pApi->ALSC.u16TableG[i]));
        CamOsMemcpy(pApi->ALSC.u16TableB[i], &handle->iq.IQ_ALSC[i].data[IQ_ALSC_B_GAIN_TABLE], sizeof(pApi->ALSC.u16TableB[i]));
    }
    pApi->ALSC_CTRL.bEnable = E_SS_IQ_FALSE;
    for (i = 0; i < 3; i++)
    {
        pApi->ALSC_CTRL.u8RRatioByCct[i] = 128;
        pApi->ALSC_CTRL.u8GRatioByCct[i] = 128;
        pApi->ALSC_CTRL.u8BRatioByCct[i] = 128;
    }
    pApi->ALSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    pApi->ALSC_CTRL.RatioByBv.s32X[0] = -150000;
    pApi->ALSC_CTRL.RatioByBv.s32X[1] = -130000;
    pApi->ALSC_CTRL.RatioByBv.s32Y[0] = 0;
    pApi->ALSC_CTRL.RatioByBv.s32Y[1] = 128;
    pApi->ALSC_REL.bEnable = E_SS_IQ_FALSE;
    pApi->ALSC_REL.u8Shift = 12;
    pApi->ALSC_REL.u16CCTthr[0] = 5000;
    pApi->ALSC_REL.u16CCTthr[1] = 3000;
    pApi->ALSC_REL.u16CCTthr[2] = 4000;
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 128; j++)
        {
            pApi->ALSC_REL.u16RGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
            pApi->ALSC_REL.u16GGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
            pApi->ALSC_REL.u16BGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
        }
    }
    pApi->DUMMY.bEnable = E_SS_IQ_FALSE;
    pApi->DUMMY.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pApi->DUMMY.bLogEn = E_SS_IQ_FALSE;
    CamOsMemset(&pApi->DUMMY.stManual, 0xff, sizeof(pApi->DUMMY.stManual));
    CamOsMemset(&pApi->DUMMY.stAuto, 0xff, sizeof(pApi->DUMMY.stAuto));
    pApi->DUMMY_EX.bEnable = E_SS_IQ_FALSE;
    pApi->DUMMY_EX.bLogEn = E_SS_IQ_FALSE;
    CamOsMemset(&pApi->DUMMY_EX.stManual, 0xff, sizeof(pApi->DUMMY_EX.stManual));
    for (i = 0; i < 16; i++)
    {
        pApi->DUMMY_EX.stManual.stParaAPI.s16DummyEx2[i + 6] = handle->D3DPercentLUTInit[i];
    }
    pApi->DUMMY_EX.stManual.stParaAPI.s16DummyEx2[23] = handle->D3DCounterThr;
    pApi->ALSC_ADJ.bEnable = E_SS_IQ_FALSE;
    pApi->ALSC_ADJ.u16ComplexTH = 0;
    pApi->ALSC_ADJ.u16MaxAdjustR = 256;
    pApi->ALSC_ADJ.u8DebugLevel = 0;
    pApi->ALSC_ADJ.u16MinAdjustR = 256;
    pApi->ALSC_ADJ.u16MaxAdjustB = 256;
    pApi->ALSC_ADJ.u16MinAdjustB = 256;
    pApi->ALSC_ADJ.u8CheckRange = 8;
    pApi->ALSC_ADJ.u8UniformLineTH = 8;
    pApi->ALSC_ADJ.GlobalStrengthByBv.u16NumOfPoints = 1;
    pApi->ALSC_ADJ.GlobalStrengthByBv.s32Y[0] = 100;
    pApi->ALSC_ADJ.GlobalStrengthByBv.s32X[0] = 0;
    pApi->TEMP.bEnable = E_SS_IQ_FALSE;
    pApi->TEMP.enOpType = E_SS_IQ_OP_TYP_AUTO;
    _IQ_API_InitTemp(&pApi->TEMP.stManual.stParaAPI);
    for (i = 0; i < 16; i++)
    {
        pApi->TEMP.u8TemperatureLut[i] = i * 10;
        _IQ_API_InitTemp(&pApi->TEMP.stAuto.stParaAPI[i]);
    }
    CamOsMemcpy(&pApi->WDRCurveAlignHDRtoLDR, &g_strHdrWdrCurve, sizeof(MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t));
    CamOsMemcpy(&pApi->WDRCurveAlignLDRtoHDR, &g_strLdrWdrCurve, sizeof(MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t));
    pApi->STITCH.bEnable = E_SS_IQ_FALSE;
    pApi->STITCH.stParam.u16Coeff[0] = 56;
    pApi->STITCH.stParam.u16Coeff[1] = 40;
    pApi->STITCH.stParam.u16Coeff[2] = 40;
    pApi->STITCH.stParam.u16Coeff[3] = 20;
    pApi->STITCH.stParam.u8EnCycleStitch = 0;
    pApi->WDRCurveParam.stManual.stParaAPI = wdrCurve;
    for (i = 0; i < 16; i++)
    {
        pApi->WDRCurveParam.stAuto.stParaAPI[i] = wdrCurve;
    }
    return 0;
}

MS_S32 IQ_API_SetAll(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind)
{
    switch (omx_ind)
    {
        case 1:
            IQ_API_SetFpn(handle, isoind);
            break;
        case 2:
            IQ_API_SetCcm(handle, isoind);
            break;
        case 3:
            IQ_API_SetYcuvm10(handle, isoind);
            IQ_API_SetAdjuv(handle, isoind);
            break;
        case 5:
            IQ_API_SetObcP1(handle, isoind);
            break;
        case 6:
            IQ_API_SetFalseColor(handle, isoind);
            break;
        case 7:
            IQ_API_SetGe(handle, isoind);
            break;
        case 8:
            IQ_API_SetSpikenr(handle, isoind);
            break;
        case 9:
            IQ_API_SetYee(handle, isoind);
            break;
        case 10:
            IQ_API_SetNr3d(handle, isoind);
            break;
        case 11:
        case 12:
        case 13:
        case 23:
            IQ_API_SetYuvgama(handle, isoind);
            break;
        case 14:
        case 48:
            IQ_API_SetGamaC2aIsp(handle, isoind);
            break;
        case 15:
            IQ_API_SetColorToGray(handle, isoind);
            break;
        case 17:
            IQ_API_SetDefog(handle, isoind);
            break;
        case 19:
            IQ_API_SetDpc(handle, isoind);
            break;
        case 20:
            IQ_API_SetHsv(handle, isoind);
            break;
        case 21:
            IQ_API_SetWdrloc(handle, isoind);
            break;
        case 25:
            IQ_API_SetColortrans(handle, isoind);
            break;
        case 26:
            IQ_API_SetHdr(handle, isoind);
            break;
        case 28:
            IQ_API_SetPfc(handle, isoind);
            break;
        case 29:
            IQ_API_SetSiir(handle, isoind);
            break;
        case 30:
            IQ_API_SetDemosaic(handle, isoind);
            break;
        case 34:
            IQ_API_SetR2Y(handle, isoind);
            break;
        case 35:
            IQ_API_SetLsc(handle, isoind);
            break;
        case 37:
            IQ_API_SetAlsc(handle, isoind);
            break;
        case 39:
            IQ_API_SetDpcCluster(handle, isoind);
            break;
        case 41:
            IQ_API_SetHdrEx(handle, isoind);
            break;
        case 42:
            IQ_API_SetYeeEx(handle, isoind);
            break;
        case 44:
            IQ_API_SetGnr(handle, isoind);
            break;
        case 45:
            IQ_API_SetDummy(handle, isoind);
            break;
        case 46:
            IQ_API_SetDummyEx(handle, isoind);
            break;
        case 47:
            IQ_API_SetWdrCurveFull(handle, isoind);
            break;
        case 49:
            IQ_API_SetXnr(handle, isoind);
            break;
        case 50:
            IQ_API_SetTemp(handle, isoind);
            break;
        case 54:
            IQ_API_SetWdrNr(handle, isoind);
            break;
        case 56:
            IQ_API_SetDarkshading(handle, isoind);
            break;
        case 57:
            IQ_API_SetWdrLtm(handle, isoind);
            break;
        case 59:
            IQ_API_SetColortransEx(handle, isoind);
            break;
        case 64:
            IQ_API_SetDobc(handle, isoind);
            break;
        case 67:
            IQ_API_SetStitchLpf(handle);
            break;
        case 72:
            IQ_API_SetYcuvm10(handle, isoind);
            break;
        case 73:
            IQ_API_SetAibnr(handle, isoind);
            break;
        case 74:
            IQ_API_SetAibnrEx(handle, isoind);
            break;
        case 75:
            IQ_API_SetAiWdrFine(handle, isoind);
    }
    return 1;
}
