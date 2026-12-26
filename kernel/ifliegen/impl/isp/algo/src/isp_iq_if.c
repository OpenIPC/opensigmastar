#include "isp_macros.h"

MS_S32 ISP_IQ_IF_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block)
{
    MS_S32 ret;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    ret = pIqHandle->pIQ_IQTrigger(pIqHandle, (MS_U8)mode, (MS_U8)block);
    return ret;
}

MS_S32 ISP_IQ_IF_SetMirrorFlip(IqCfgHandle hIq, ISP_RotType_e MirrorFlip)
{
    MS_S32 ret;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    ret = pIqHandle->pIQ_SetMirrorFlip(pIqHandle, (s8)MirrorFlip);
    return ret;
}

MS_S32 ISP_IQ_IF_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo)
{
    MS_S32 ret;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    ret = pIqHandle->pIQ_GetIQVersion(pIqHandle, (MS_U32 *)IQVersionInfo, &IQVersionInfo->stParaAPI.u32Major, &IQVersionInfo->stParaAPI.u32Minor);
    return ret;
}

MS_S32 ISP_IQ_IF_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo)
{
    MS_S32 ret;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    ret = (*pIqHandle->pIQ_SetIQVersion)(pIqHandle, (MS_U32 *)IQVersionInfo, &IQVersionInfo->stParaAPI.u32Major, &IQVersionInfo->stParaAPI.u32Minor);
    return ret;
}

MS_S32 ISP_IQ_IF_SetGroupHold(IqCfgHandle hIq, MI_ISP_IQ_Bool_e *IQGroupHold)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    pIqHandle->IQGroupHold = *IQGroupHold;
    return 0;
}

MS_S32 ISP_IQ_IF_SetFastSwitchMode(IqCfgHandle hIq, MI_ISP_IQ_FastSwitchModeParam_t *Param)
{
    return MI_ISP_IQ_ERR_NOT_SUPPORT;
}

MS_S32 ISP_IQ_IF_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_ParamInitInfoType_t *Flag)
{
    MS_S32 ret;
    MS_BOOL bFlag = 0;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        ret = MI_ISP_IQ_ERR_NULL_POINTER;
    }
    else
    {
        ret = pIqHandle->pIQ_GetIQParaInitStatus(pIqHandle, &bFlag);
    }
    Flag->stParaAPI.bFlag = bFlag;
    return ret;
}

MS_S32 ISP_IQ_IF_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe)
{
    iq_handle_t *pIqHandle = hIq;
    MS_S32 ret = 0;
    u8 fastMode = *(u32 *)FastMdoe;

    if (pIqHandle == NULL)
    {
        ret = MI_ISP_IQ_ERR_NULL_POINTER;
    }
    if (ret == 0)
    {
        ret = pIqHandle->pIQ_SetFastMode(pIqHandle, &fastMode);
    }
    return ret;
}

MS_S32 ISP_IQ_IF_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe)
{
    MS_S32 ret;
    MS_BOOL bFastMode = 0;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        ret = MI_ISP_IQ_ERR_NULL_POINTER;
    }
    else
    {
        ret = pIqHandle->pIQ_GetFastMode(pIqHandle, &bFastMode);
    }
    FastMdoe->stParaAPI.bFastMode = bFastMode;
    return ret;
}

MS_S32 ISP_IQ_IF_SetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd)
{
    MS_S32 ret;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    ret = pIqHandle->pIQ_SetParaMode(pIqHandle, (IQ_PARA_MODE *)ParaModInd);
    return ret;
}

MS_S32 ISP_IQ_IF_GetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd)
{
    MS_S32 ret;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    ret = pIqHandle->pIQ_GetParaMode(pIqHandle, (IQ_PARA_MODE *)ParaModInd);
    return ret;
}

MS_S32 ISP_IQ_IF_Getind(IqCfgHandle hIq, MI_ISP_IQ_Index_e *iqind)
{
    MS_S32 ret;
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    ret = pIqHandle->pIQ_GetIsoInd(pIqHandle, (IQ_ISO *)iqind);
    return ret;
}

MS_S32 ISP_IQ_IF_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass)
{
    iq_handle_t *pIqHandle = hIq;
    MI_ISP_IQ_ApiId_e apiID;
    MI_ISP_IQ_BypassMode_e bMode;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    bMode = sBypass->bEnable;
    apiID = sBypass->eAPIIndex;
    if (apiID >= E_API20_MAX)
    {
        return -1;
    }
    pIqHandle->IQAPI20.APITrigger.APICHK[apiID] = 1;
    if (apiID == E_API20_WDR_LOC)
    {
        pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LCE] = 1;
        pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_NR] = 1;
        pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_CURVE_FULL] = 1;
        pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LTM] = 1;
    }
    pIqHandle->IQAPI20.BYPASS.BypassCHK[apiID] = bMode;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    if (sBypass->eAPIIndex >= E_API20_MAX)
    {
        return -1;
    }
    sBypass->bEnable = pIqHandle->IQAPI20.BYPASS.BypassCHK[sBypass->eAPIIndex];
    return 0;
}

MS_S32 ISP_IQ_IF_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SysMcnrMemoryType_t *sSysMcnrMem)
{
    return MI_ISP_IQ_ERR_NOT_SUPPORT;
}

MS_S32 ISP_IQ_IF_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SysMcnrMemoryType_t *sSysMcnrMem)
{
    return MI_ISP_IQ_ERR_NOT_SUPPORT;
}

MS_S32 ISP_IQ_IF_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GammaLutType_t *GamaLutType)
{
    return MI_ISP_IQ_ERR_NOT_SUPPORT;
}

MS_S32 ISP_IQ_IF_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_Obc4ChType_t *sOBC)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    sOBC->u16OBC4Ch[0] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValR;
    sOBC->u16OBC4Ch[1] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGr;
    sOBC->u16OBC4Ch[2] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGb;
    sOBC->u16OBC4Ch[3] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValB;
    return 0;
}

MS_S32 ISP_IQ_IF_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CcmInfoType_t *sCCMInfo)
{
    u32 i;
    iq_handle_t *pIqHandle = hIq;
    MI_U16 ccm;
    MI_U16 rowSum;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    for (i = 0; i < 9; i++)
    {
        sCCMInfo->u16CCM[i / 3 + i] = IQCFG_U16(pIqHandle->iq_sub.IQ_CCM, IQ_CCM_COEFF + i * 2);
    }
    rowSum = 0;
    for (i = 0; i < 12; i++)
    {
        if ((i & 3) == 3)
        {
            sCCMInfo->u16CCM[i] = rowSum;
            rowSum = 0;
        }
        else
        {
            ccm = sCCMInfo->u16CCM[i];
            if (ccm > 0xfff)
            {
                ccm += 0xe000;
            }
            rowSum += ccm;
        }
    }
    sCCMInfo->u16CCT = pIqHandle->iq_info3a.cct_smo;
    return 0;
}

MS_S32 ISP_IQ_IF_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DemosaicType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20, pData, sizeof(MI_ISP_IQ_DemosaicType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DM] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DemosaicType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20, sizeof(MI_ISP_IQ_DemosaicType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_ColorToGrayType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.CTG, pData, sizeof(MI_ISP_IQ_ColorToGrayType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CTG] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_ColorToGrayType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.CTG, sizeof(MI_ISP_IQ_ColorToGrayType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LightnessType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.LIG, pData, sizeof(MI_ISP_IQ_LightnessType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_LIG] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LightnessType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.LIG, sizeof(MI_ISP_IQ_LightnessType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_ContrastType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.CST, pData, sizeof(MI_ISP_IQ_ContrastType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CST] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_ContrastType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.CST, sizeof(MI_ISP_IQ_ContrastType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BrightnessType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.BRI, pData, sizeof(MI_ISP_IQ_BrightnessType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_BRI] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BrightnessType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.BRI, sizeof(MI_ISP_IQ_BrightnessType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RgbGammaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.GMA, pData, sizeof(MI_ISP_IQ_RgbGammaType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_GMA] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RgbGammaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.GMA, sizeof(MI_ISP_IQ_RgbGammaType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YuvGammaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.YUVGMA, pData, sizeof(MI_ISP_IQ_YuvGammaType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_YUVGMA] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YuvGammaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.YUVGMA, sizeof(MI_ISP_IQ_YuvGammaType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_AdaptiveGammaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.ADAPT_GMA, pData, sizeof(MI_ISP_IQ_AdaptiveGammaType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_GMA] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_AdaptiveGammaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.ADAPT_GMA, sizeof(MI_ISP_IQ_AdaptiveGammaType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SaturationType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.SAT, pData, sizeof(MI_ISP_IQ_SaturationType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_SAT] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SaturationType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.SAT, sizeof(MI_ISP_IQ_SaturationType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetHue(IqCfgHandle hIq, MI_ISP_IQ_HueType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.HUE, pData, sizeof(MI_ISP_IQ_HueType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_HUE] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetHue(IqCfgHandle hIq, MI_ISP_IQ_HueType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.HUE, sizeof(MI_ISP_IQ_HueType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DefogType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.DEFOG, pData, sizeof(MI_ISP_IQ_DefogType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DEFOG] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DefogType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.DEFOG, sizeof(MI_ISP_IQ_DefogType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RgbMatrixType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.CCM, pData, sizeof(MI_ISP_IQ_RgbMatrixType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CCM] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RgbMatrixType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.CCM, sizeof(MI_ISP_IQ_RgbMatrixType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FalseColorType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.FCOLOR, pData, sizeof(MI_ISP_IQ_FalseColorType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_FCOLOR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FalseColorType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.FCOLOR, sizeof(MI_ISP_IQ_FalseColorType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_Nr3dType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.NR3D, pData, sizeof(MI_ISP_IQ_Nr3dType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_NR_3D] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_Nr3dType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.NR3D, sizeof(MI_ISP_IQ_Nr3dType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNr3dP1(IqCfgHandle hIq, MI_ISP_IQ_Nr3dP1Type_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.CCM, pData, sizeof(MI_ISP_IQ_Nr3dP1Type_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_NR_3D_P1] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNr3dP1(IqCfgHandle hIq, MI_ISP_IQ_Nr3dP1Type_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.CCM, sizeof(MI_ISP_IQ_Nr3dP1Type_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NrDespikeType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.NRDeSpike, pData, sizeof(MI_ISP_IQ_NrDespikeType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_NR_DESPIKE] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NrDespikeType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.NRDeSpike, sizeof(MI_ISP_IQ_NrDespikeType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NrLumaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.GNR, pData, sizeof(MI_ISP_IQ_NrLumaType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_NR_NLM] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NrLumaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.GNR, sizeof(MI_ISP_IQ_NrLumaType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NrChromaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.MXNR, pData, sizeof(MI_ISP_IQ_NrChromaType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_MXNR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NrChromaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.MXNR, sizeof(MI_ISP_IQ_NrChromaType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SharpnessType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.SHP, pData, sizeof(MI_ISP_IQ_SharpnessType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_SHP] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SharpnessType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.SHP, sizeof(MI_ISP_IQ_SharpnessType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CrosstalkType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.CR, pData, sizeof(MI_ISP_IQ_CrosstalkType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CrosstalkType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.CR, sizeof(MI_ISP_IQ_CrosstalkType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetDOBC(IqCfgHandle hIq, MI_ISP_IQ_DobcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.DOBC, pData, sizeof(MI_ISP_IQ_DobcType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DOBC] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDOBC(IqCfgHandle hIq, MI_ISP_IQ_DobcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.DOBC, sizeof(MI_ISP_IQ_DobcType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.OBC, pData, sizeof(MI_ISP_IQ_ObcType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_OBC] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.OBC, sizeof(MI_ISP_IQ_ObcType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetObcP1(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.OBC_P1, pData, sizeof(MI_ISP_IQ_ObcType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_OBC_P1] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetObcP1(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.OBC_P1, sizeof(MI_ISP_IQ_ObcType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetObcP2(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.OBC_P2, pData, sizeof(MI_ISP_IQ_ObcType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_OBC_P2] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetObcP2(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.OBC_P2, sizeof(MI_ISP_IQ_ObcType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WdrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDR, pData, sizeof(MI_ISP_IQ_WdrType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LOC] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WdrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDR, sizeof(MI_ISP_IQ_WdrType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWdrLce(IqCfgHandle hIq, MI_ISP_IQ_WdrLceType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDR_LCE, pData, sizeof(MI_ISP_IQ_WdrLceType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LCE] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetWdrLce(IqCfgHandle hIq, MI_ISP_IQ_WdrLceType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDR_LCE, sizeof(MI_ISP_IQ_WdrLceType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWdrLtm(IqCfgHandle hIq, MI_ISP_IQ_WdrLtmType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDR_LTM, pData, sizeof(MI_ISP_IQ_WdrLtmType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LTM] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetWdrLtm(IqCfgHandle hIq, MI_ISP_IQ_WdrLtmType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDR_LTM, sizeof(MI_ISP_IQ_WdrLtmType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWdrNr(IqCfgHandle hIq, MI_ISP_IQ_WdrNrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDR_NR, pData, sizeof(MI_ISP_IQ_WdrNrType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_NR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetWdrNr(IqCfgHandle hIq, MI_ISP_IQ_WdrNrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDR_NR, sizeof(MI_ISP_IQ_WdrNrType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveAdvType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDRCurveAdv, pData, sizeof(MI_ISP_IQ_WdrCurveAdvType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_CURVE_ADV] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveAdvType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDRCurveAdv, sizeof(MI_ISP_IQ_WdrCurveAdvType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveFullType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDRCurveFull, pData, sizeof(MI_ISP_IQ_WdrCurveFullType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_CURVE_FULL] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveFullType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDRCurveFull, sizeof(MI_ISP_IQ_WdrCurveFullType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.DPC, pData, sizeof(MI_ISP_IQ_DynamicDpType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DPC] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.DPC, sizeof(MI_ISP_IQ_DynamicDpType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetDpcCluster(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpClusterType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.DPC_CLUSTER, pData, sizeof(MI_ISP_IQ_DynamicDpClusterType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DPC_CLUSTER] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDpcCluster(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpClusterType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.DPC_CLUSTER, sizeof(MI_ISP_IQ_DynamicDpClusterType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HsvType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.HSV, pData, sizeof(MI_ISP_IQ_HsvType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_HSV] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HsvType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.HSV, sizeof(MI_ISP_IQ_HsvType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RgbirType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.RGBIR, pData, sizeof(MI_ISP_IQ_RgbirType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_RGBIR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RgbirType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.RGBIR, sizeof(MI_ISP_IQ_RgbirType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetThermalIR(IqCfgHandle hIq, MI_ISP_IQ_ThermalIRType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDRCurveAlignHDRtoLDR, pData, sizeof(MI_ISP_IQ_ThermalIRType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_THERMAL_IR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetThermalIR(IqCfgHandle hIq, MI_ISP_IQ_ThermalIRType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDRCurveAlignHDRtoLDR, sizeof(MI_ISP_IQ_ThermalIRType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.FPN, pData, sizeof(MI_ISP_IQ_FpnType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_FPN] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.FPN, sizeof(MI_ISP_IQ_FpnType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetFpnP1(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.FPN_P1, pData, sizeof(MI_ISP_IQ_FpnType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_FPN_P1] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetFpnP1(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.FPN_P1, sizeof(MI_ISP_IQ_FpnType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetFpnCtrl(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.FPN_CTRL, pData, sizeof(MI_ISP_IQ_FpnCtrlType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_FPN_CTRL] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetFpnCtrl(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.FPN_CTRL, sizeof(MI_ISP_IQ_FpnCtrlType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetFpnP1Ctrl(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.FPN_P1_CTRL, pData, sizeof(MI_ISP_IQ_FpnCtrlType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_FPN_P1_CTRL] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetFpnP1Ctrl(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.FPN_P1_CTRL, sizeof(MI_ISP_IQ_FpnCtrlType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetDarkFrame(IqCfgHandle hIq, MI_ISP_IQ_DarkFrameType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.PFC, pData, sizeof(MI_ISP_IQ_DarkFrameType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DARKFRAME] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDarkFrame(IqCfgHandle hIq, MI_ISP_IQ_DarkFrameType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.PFC, sizeof(MI_ISP_IQ_DarkFrameType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PfcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.PFC, pData, sizeof(MI_ISP_IQ_PfcType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_PFC] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PfcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.PFC, sizeof(MI_ISP_IQ_PfcType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_ColorTransType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.COLORTRANS, pData, sizeof(MI_ISP_IQ_ColorTransType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_COLORTRANS] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_ColorTransType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.COLORTRANS, sizeof(MI_ISP_IQ_ColorTransType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetColortransEx(IqCfgHandle hIq, MI_ISP_IQ_CTExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.COLORTRANS_EX, pData, sizeof(MI_ISP_IQ_CTExType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_COLORTRANS_EX] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetColortransEx(IqCfgHandle hIq, MI_ISP_IQ_CTExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.COLORTRANS_EX, sizeof(MI_ISP_IQ_CTExType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HdrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.HDR, pData, sizeof(MI_ISP_IQ_HdrType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_HDR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HdrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.HDR, sizeof(MI_ISP_IQ_HdrType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EffectType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.EFFECT, pData, sizeof(MI_ISP_IQ_EffectType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_EFFECT] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EffectType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.EFFECT, sizeof(MI_ISP_IQ_EffectType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LscType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.LSC, pData, sizeof(MI_ISP_IQ_LscType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_LSC] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LscType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.LSC, sizeof(MI_ISP_IQ_LscType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetLscCtrl(IqCfgHandle hIq, MI_ISP_IQ_LscCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.LSC_CTRL, pData, sizeof(MI_ISP_IQ_LscCtrlType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_LSC_CTRL] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetLscCtrl(IqCfgHandle hIq, MI_ISP_IQ_LscCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.LSC_CTRL, sizeof(MI_ISP_IQ_LscCtrlType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_AlscType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.ALSC, pData, sizeof(MI_ISP_IQ_AlscType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ALSC] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_AlscType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.ALSC, sizeof(MI_ISP_IQ_AlscType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAlscCtrl(IqCfgHandle hIq, MI_ISP_IQ_AlscCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.ALSC_CTRL, pData, sizeof(MI_ISP_IQ_AlscCtrlType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ALSC_CTRL] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAlscCtrl(IqCfgHandle hIq, MI_ISP_IQ_AlscCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.ALSC_CTRL, sizeof(MI_ISP_IQ_AlscCtrlType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetDKSHAD(IqCfgHandle hIq, MI_ISP_IQ_DarkShadingType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.DARK_SHADING, pData, sizeof(MI_ISP_IQ_DarkShadingType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DARKSHADING] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDKSHAD(IqCfgHandle hIq, MI_ISP_IQ_DarkShadingType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.DARK_SHADING, sizeof(MI_ISP_IQ_DarkShadingType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2YType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.R2Y, pData, sizeof(MI_ISP_IQ_R2YType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_R2Y] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2YType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.R2Y, sizeof(MI_ISP_IQ_R2YType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNRLumaAdv(IqCfgHandle hIq, MI_ISP_IQ_NrLumaAdvType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.GNR, pData, sizeof(MI_ISP_IQ_NrLumaAdvType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_GNR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNRLumaAdv(IqCfgHandle hIq, MI_ISP_IQ_NrLumaAdvType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.GNR, sizeof(MI_ISP_IQ_NrLumaAdvType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAlscRel(IqCfgHandle hIq, MI_ISP_IQ_AlscRelType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.ALSC_REL, pData, sizeof(MI_ISP_IQ_AlscRelType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ALSC_REL] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAlscRel(IqCfgHandle hIq, MI_ISP_IQ_AlscRelType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.ALSC_REL, sizeof(MI_ISP_IQ_AlscRelType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNRChromaAdv(IqCfgHandle hIq, MI_ISP_IQ_NrChromaAdvType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.SIIR, pData, sizeof(MI_ISP_IQ_NrChromaAdvType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_SIIR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNRChromaAdv(IqCfgHandle hIq, MI_ISP_IQ_NrChromaAdvType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.SIIR, sizeof(MI_ISP_IQ_NrChromaAdvType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNRChromaPre(IqCfgHandle hIq, MI_ISP_IQ_NrChromaPreType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.XNR, pData, sizeof(MI_ISP_IQ_NrChromaPreType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_XNR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNRChromaPre(IqCfgHandle hIq, MI_ISP_IQ_NrChromaPreType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.XNR, sizeof(MI_ISP_IQ_NrChromaPreType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetPfcEx(IqCfgHandle hIq, MI_ISP_IQ_PfcExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.PFC_EX, pData, sizeof(MI_ISP_IQ_PfcExType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_PFC_EX] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetPfcEx(IqCfgHandle hIq, MI_ISP_IQ_PfcExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.PFC_EX, sizeof(MI_ISP_IQ_PfcExType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetHdrEx(IqCfgHandle hIq, MI_ISP_IQ_HdrExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.HDR_EX, pData, sizeof(MI_ISP_IQ_HdrExType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_HDR_EX] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetHdrEx(IqCfgHandle hIq, MI_ISP_IQ_HdrExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.HDR_EX, sizeof(MI_ISP_IQ_HdrExType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetShpEx(IqCfgHandle hIq, MI_ISP_IQ_SharpnessExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.SHP_EX, pData, sizeof(MI_ISP_IQ_SharpnessExType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_SHP_EX] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetShpEx(IqCfgHandle hIq, MI_ISP_IQ_SharpnessExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.SHP_EX, sizeof(MI_ISP_IQ_SharpnessExType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetNr3dEx(IqCfgHandle hIq, MI_ISP_IQ_Nr3dExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.CCM, pData, sizeof(MI_ISP_IQ_Nr3dExType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_NR_3D_EX] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetNr3dEx(IqCfgHandle hIq, MI_ISP_IQ_Nr3dExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.CCM, sizeof(MI_ISP_IQ_Nr3dExType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DummyType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.DUMMY, pData, sizeof(MI_ISP_IQ_DummyType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DUMMY] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DummyType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.DUMMY, sizeof(MI_ISP_IQ_DummyType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetDummyEx(IqCfgHandle hIq, MI_ISP_IQ_DummyExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.DUMMY_EX, pData, sizeof(MI_ISP_IQ_DummyExType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DUMMY_EX] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetDummyEx(IqCfgHandle hIq, MI_ISP_IQ_DummyExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.DUMMY_EX, sizeof(MI_ISP_IQ_DummyExType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetROI(IqCfgHandle hIq, MI_ISP_IQ_ROIType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.ALSC_ADJ, pData, sizeof(MI_ISP_IQ_ROIType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ROI] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetROI(IqCfgHandle hIq, MI_ISP_IQ_ROIType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.ALSC_ADJ, sizeof(MI_ISP_IQ_ROIType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TempType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.TEMP, pData, sizeof(MI_ISP_IQ_TempType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_TEMP] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TempType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.TEMP, sizeof(MI_ISP_IQ_TempType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_GetTempInfo(IqCfgHandle hIq, MI_ISP_IQ_TempInfoType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.TEMP_INFO, sizeof(MI_ISP_IQ_TempInfoType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetCSA(IqCfgHandle hIq, MI_ISP_IQ_CsaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.CSA, pData, sizeof(MI_ISP_IQ_CsaType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CSA] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetCSA(IqCfgHandle hIq, MI_ISP_IQ_CsaType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.CSA, sizeof(MI_ISP_IQ_CsaType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetYCLPF(IqCfgHandle hIq, MI_ISP_IQ_YclpfType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.YCLPF, pData, sizeof(MI_ISP_IQ_YclpfType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_YCLPF] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetYCLPF(IqCfgHandle hIq, MI_ISP_IQ_YclpfType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.YCLPF, sizeof(MI_ISP_IQ_YclpfType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAlscAdj(IqCfgHandle hIq, MI_ISP_IQ_AlscAdjType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.ALSC_ADJ, pData, sizeof(MI_ISP_IQ_AlscAdjType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ALSC_ADJ] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAlscAdj(IqCfgHandle hIq, MI_ISP_IQ_AlscAdjType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.ALSC_ADJ, sizeof(MI_ISP_IQ_AlscAdjType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWdrCurveHDR2LDR(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDRCurveAlignHDRtoLDR, pData, sizeof(MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDRCURVE_HDR2LDR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetWdrCurveHDR2LDR(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDRCurveAlignHDRtoLDR, sizeof(MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWdrCurveLDR2HDR(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDRCurveAlignLDRtoHDR, pData, sizeof(MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDRCURVE_LDR2HDR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetWdrCurveLDR2HDR(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDRCurveAlignLDRtoHDR, sizeof(MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetStitchLpf(IqCfgHandle hIq, MI_ISP_IQ_STITCH_LPF_TYPE_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.STITCH, pData, sizeof(MI_ISP_IQ_STITCH_LPF_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_STITCH_LPF] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetStitchLpf(IqCfgHandle hIq, MI_ISP_IQ_STITCH_LPF_TYPE_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.STITCH, sizeof(MI_ISP_IQ_STITCH_LPF_TYPE_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetWdrCurveParam(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveParam_TYPE_t *pData)
{
    MS_S32 ret;
    iq_handle_t *pIqHandle = hIq;

    ret = 0;
    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDRCurveParam, pData, sizeof(MI_ISP_IQ_WDRCurveParam_TYPE_t));
    return ret;
}

MS_S32 ISP_IQ_IF_GetWdrCurveParam(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveParam_TYPE_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.WDRCurveParam, sizeof(MI_ISP_IQ_WDRCurveParam_TYPE_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAwbAlign(IqCfgHandle hIq, MI_ISP_IQ_AwbAlign_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.AWBALIGN, pData, sizeof(MI_ISP_IQ_AwbAlign_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_AWBALIGN] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAwbAlign(IqCfgHandle hIq, MI_ISP_IQ_AwbAlign_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AWBALIGN, sizeof(MI_ISP_IQ_AwbAlign_t));
    return 0;
}

MS_S32 ISP_IQ_IF_GetDefogInfo(IqCfgHandle hIq, MI_ISP_IQ_DefogInfoType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.DEFOG_INFO, sizeof(MI_ISP_IQ_DefogInfoType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAiBnr(IqCfgHandle hIq, MI_ISP_IQ_AiBnrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.AIBNR, pData, sizeof(MI_ISP_IQ_AiBnrType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_AIBNR] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAiBnr(IqCfgHandle hIq, MI_ISP_IQ_AiBnrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIBNR, sizeof(MI_ISP_IQ_AiBnrType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAiBnrEX(IqCfgHandle hIq, MI_ISP_IQ_AiBnrExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.AIBNR_EX, pData, sizeof(MI_ISP_IQ_AiBnrExType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_AIBNR_EX] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAibnrEx(IqCfgHandle hIq, MI_ISP_IQ_AiBnrExType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIBNR_EX, sizeof(MI_ISP_IQ_AiBnrExType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAiBnrCtrl(IqCfgHandle hIq, MI_ISP_IQ_AiBnrCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.AIBNR_CTRL, pData, sizeof(MI_ISP_IQ_AiBnrCtrlType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_AIBNR_CTRL] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAiBnrCtrl(IqCfgHandle hIq, MI_ISP_IQ_AiBnrCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIBNR_CTRL, sizeof(MI_ISP_IQ_AiBnrCtrlType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAiBnrObc(IqCfgHandle hIq, MI_ISP_IQ_AiBnrObcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.AIBNR_OBC, pData, sizeof(MI_ISP_IQ_AiBnrObcType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_AIBNR_OBC] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAiBnrObc(IqCfgHandle hIq, MI_ISP_IQ_AiBnrObcType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIBNR_OBC, sizeof(MI_ISP_IQ_AiBnrObcType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAiBnrCustomParam(IqCfgHandle hIq, MI_ISP_IQ_CustomAiBnrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.AIBNR_CUST_PARAM, pData, sizeof(MI_ISP_IQ_CustomAiBnrType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_AIBNR_CUS_PARAM] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAiBnrCustomParam(IqCfgHandle hIq, MI_ISP_IQ_CustomAiBnrType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIBNR_CUST_PARAM, sizeof(MI_ISP_IQ_CustomAiBnrType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAiWdrFine(IqCfgHandle hIq, MI_ISP_IQ_AiWdrFineType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.AIWDR_FINE, pData, sizeof(MI_ISP_IQ_AiWdrFineType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_AIWDR_FINE] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAiWdrFine(IqCfgHandle hIq, MI_ISP_IQ_AiWdrFineType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIWDR_FINE, sizeof(MI_ISP_IQ_AiWdrFineType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_SetAiWdrCoarse(IqCfgHandle hIq, MI_ISP_IQ_AiWdrCoarseType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.AIWDR_COARSE, pData, sizeof(MI_ISP_IQ_AiWdrCoarseType_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_AIWDR_COARSE] = 1;
    return 0;
}

MS_S32 ISP_IQ_IF_GetAiWdrCoarse(IqCfgHandle hIq, MI_ISP_IQ_AiWdrCoarseType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIWDR_COARSE, sizeof(MI_ISP_IQ_AiWdrCoarseType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_GetAiBnrInfo(IqCfgHandle hIq, MI_ISP_IQ_AiBnrInfoType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIBNR_INFO, sizeof(MI_ISP_IQ_AiBnrInfoType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_GetAiWdrFineInfo(IqCfgHandle hIq, MI_ISP_IQ_AiWdrFineInfoType_t *pData)
{
    iq_handle_t *pIqHandle = hIq;

    if (pIqHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }
    CamOsMemcpy(pData, &pIqHandle->IQAPI20.AIWDR_FINE_INFO, sizeof(MI_ISP_IQ_AiWdrFineInfoType_t));
    return 0;
}

MS_S32 ISP_IQ_IF_ObcCaliApplyV30(IqCfgHandle hIq, void *pData, MS_U32 nSize)
{
    iq_handle_t *pIqHandle = hIq;
    ISP_CALI_HEADER *pHeader = pData;
    MS_S32 ret;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }
    ret = pIqHandle->pIQ_API_Cali_OBC_Apply(pIqHandle, pHeader, nSize);
    return ret;
}

MS_S32 ISP_IQ_IF_LscCaliApplyV30(IqCfgHandle hIq, void *pData, MS_U32 nSize)
{
    iq_handle_t *pIqHandle = hIq;
    ISP_CALI_HEADER *pHeader = pData;
    MS_S32 ret;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }
    ret = pIqHandle->pIQ_API_Cali_LSC_Apply(pIqHandle, pHeader, nSize);
    return ret;
}

MS_S32 ISP_IQ_IF_AlscCaliApplyV30(IqCfgHandle hIq, void *pData, MS_U32 nSize)
{
    iq_handle_t *pIqHandle = hIq;
    ISP_CALI_HEADER *pHeader = pData;
    MS_S32 ret;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }
    ret = pIqHandle->pIQ_API_Cali_ALSC_Apply(pIqHandle, pHeader, nSize);
    return ret;
}

MS_S32 ISP_IQ_IF_SdcCaliApplyV30(IqCfgHandle hIq, void *pData, MS_U32 nSize)
{
    iq_handle_t *pIqHandle = hIq;
    ISP_CALI_HEADER *pHeader = pData;
    MS_S32 ret;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }
    ret = pIqHandle->pIQ_API_Cali_SDC_Apply(pIqHandle, pHeader, nSize);
    return ret;
}

MS_S32 ISP_IQ_IF_AwbCaliApplyV40(IqCfgHandle hIq, void *pData, MS_U32 nSize)
{
    iq_handle_t *pIqHandle = hIq;
    ISP_CALI_HEADER *pHeader = pData;
    MS_S32 ret;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }
    ret = pIqHandle->pIQ_API_Cali_AWB_Apply(pIqHandle, pHeader, nSize);
    return ret;
}

MS_S32 ISP_IQ_IF_NeCaliApplyV30(IqCfgHandle hIq, void *pData, MS_U32 nSize)
{
    iq_handle_t *pIqHandle = hIq;
    ISP_CALI_HEADER *pHeader = pData;
    MS_S32 ret;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }
    ret = pIqHandle->pIQ_API_Cali_NE_Apply(pIqHandle, pHeader, nSize);
    return ret;
}

MS_S32 ISP_IQ_IF_AibnrCaliApplyV30(IqCfgHandle hIq, void *pData, MS_U32 nSize)
{
    iq_handle_t *pIqHandle = hIq;
    ISP_CALI_HEADER *pHeader = pData;
    MS_S32 ret;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }
    ret = pIqHandle->pIQ_API_Cali_AIBNR_Apply(pIqHandle, pHeader, nSize);
    return ret;
}

MS_S32 ISP_IQ_IF_FpnCaliApplyV30(IqCfgHandle hIq, void *pData, MS_U32 nSize)
{
    iq_handle_t *pIqHandle = hIq;
    ISP_CALI_HEADER *pHeader = pData;
    MS_S32 ret;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }
    ret = pIqHandle->pIQ_API_Cali_FPN_Apply(pIqHandle, pHeader, nSize);
    return ret;
}

MS_S32 ISP_IQ_IF_ApiSet(MS_U32 nCtlID, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret;

    if (nCtlID >= 0x1070)
    {
        if (nCtlID >= 0x241b)
        {
            if (nCtlID != 0x2803)
            {
                return MI_ISP_IQ_ERR_API_NOT_FOUND;
            }
            if (nSize == 8)
            {
                ret = ISP_IQ_IF_SetAPIBypassMode(pIQHandle, (void *)pData);
                return ret;
            }
            return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
        }
        if (nCtlID < 0x2410)
        {
            return MI_ISP_IQ_ERR_API_NOT_FOUND;
        }
        if (nSize < sizeof(ISP_CALI_HEADER))
        {
            return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
        }
        switch (nCtlID)
        {
            case 0x2410:
                ret = ISP_IQ_IF_ObcCaliApplyV30(pIQHandle, (void *)pData, nSize);
                break;
            default:
                ret = MI_ISP_IQ_ERR_API_NOT_FOUND;
                break;
            case 0x2414:
                ret = ISP_IQ_IF_SdcCaliApplyV30(pIQHandle, (void *)pData, nSize);
                break;
            case 0x2415:
                ret = ISP_IQ_IF_AlscCaliApplyV30(pIQHandle, (void *)pData, nSize);
                break;
            case 0x2416:
                ret = MI_ISP_IQ_ERR_NOT_SUPPORT;
                break;
            case 0x2417:
                ret = ISP_IQ_IF_LscCaliApplyV30(pIQHandle, (void *)pData, nSize);
                break;
            case 0x2418:
                ret = ISP_IQ_IF_AwbCaliApplyV40(pIQHandle, (void *)pData, nSize);
                break;
            case 0x2419:
                ret = ISP_IQ_IF_NeCaliApplyV30(pIQHandle, (void *)pData, nSize);
                break;
            case 0x241a:
                ret = ISP_IQ_IF_AibnrCaliApplyV30(pIQHandle, (void *)pData, nSize);
        }
        return ret;
    }
    if (nCtlID < 0x1001)
    {
        return MI_ISP_IQ_ERR_API_NOT_FOUND;
    }
    switch (nCtlID)
    {
        case 0x1001:
            if (nSize == 12)
            {
                ret = ISP_IQ_IF_SetVersionInfo(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        default:
            ret = MI_ISP_IQ_ERR_API_NOT_FOUND;
            break;
        case 0x1003:
            if (nSize == 4)
            {
                ret = ISP_IQ_IF_SetFastMdoe(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1004:
            if (nSize == 4)
            {
                ret = ISP_IQ_IF_SetColorToGray(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1005:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_SetContrast(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1006:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_SetBrightness(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1007:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_SetLightness(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1008:
            if (nSize == 0x6608)
            {
                ret = ISP_IQ_IF_SetGammaLUT(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1009:
            if (nSize == 0x4408)
            {
                ret = ISP_IQ_IF_SetYUVGammaLUT(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100a:
            if (nSize == 416)
            {
                ret = ISP_IQ_IF_SetSaturation(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100b:
            if (nSize == 452)
            {
                ret = ISP_IQ_IF_SetDefog(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100c:
            if (nSize == 488)
            {
                ret = ISP_IQ_IF_SetRGBmatrix(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100d:
            if (nSize == 64)
            {
                ret = ISP_IQ_IF_SetFalseColor(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100e:
            if (nSize == 0xd54)
            {
                ret = ISP_IQ_IF_SetNR3D(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100f:
            if (nSize == 0x5c4)
            {
                ret = ISP_IQ_IF_SetNRDeSpike(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1010:
        case 0x1011:
        case 0x1014:
        case 0x1019:
        case 0x101f:
        case 0x1020:
        case 0x1025:
        case 0x1026:
        case 0x102f:
        case 0x1032:
        case 0x103c:
        case 0x103d:
        case 0x103f:
        case 0x1044:
        case 0x1045:
        case 0x1046:
        case 0x1054:
        case 0x1055:
        case 0x1056:
        case 0x1063:
            ret = MI_ISP_IQ_ERR_NOT_SUPPORT;
            break;
        case 0x1012:
            if (nSize == 0x185c)
            {
                ret = ISP_IQ_IF_SetSharpness(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1013:
            if (nSize == 688)
            {
                ret = ISP_IQ_IF_SetCrossTalk(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1015:
            if (nSize == 144)
            {
                ret = ISP_IQ_IF_SetObcP1(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1016:
            if (nSize == 0x7bc)
            {
                ret = ISP_IQ_IF_SetWDR(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1017:
            if (nSize == 0x48c)
            {
                ret = ISP_IQ_IF_SetDynamicDP(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1018:
            if (nSize == 0x2a48)
            {
                ret = ISP_IQ_IF_SetHSV(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101a:
            if (nSize == 0xf1c)
            {
                ret = ISP_IQ_IF_SetFPN(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101b:
            if (nSize == 0xc44)
            {
                ret = ISP_IQ_IF_SetPFC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101c:
            if (nSize == 964)
            {
                ret = ISP_IQ_IF_SetDEMOSAIC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101d:
            if (nSize == 28)
            {
                ret = ISP_IQ_IF_SetCOLORTRANS(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101e:
            if (nSize == 0xa88)
            {
                ret = ISP_IQ_IF_SetHDR(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1021:
            if (nSize == 592)
            {
                ret = ISP_IQ_IF_SetLSC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1022:
            if (nSize == 4)
            {
                ret = ISP_IQ_IF_SetMode(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1027:
            if (nSize == 24)
            {
                ret = ISP_IQ_IF_SetR2Y(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1028:
            if (nSize == 0x2090)
            {
                ret = ISP_IQ_IF_SetALSC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1029:
            if (nSize == 148)
            {
                ret = ISP_IQ_IF_SetLscCtrl(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102a:
            if (nSize == 148)
            {
                ret = ISP_IQ_IF_SetAlscCtrl(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102b:
            if (nSize == 756)
            {
                ret = ISP_IQ_IF_SetDpcCluster(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102d:
            if (nSize == 0x1508)
            {
                ret = ISP_IQ_IF_SetNRLumaAdv(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102e:
            if (nSize == 776)
            {
                ret = ISP_IQ_IF_SetNRChromaAdv(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1030:
            if (nSize == 32)
            {
                ret = ISP_IQ_IF_SetHdrEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1031:
            if (nSize == 0x1084)
            {
                ret = ISP_IQ_IF_SetShpEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1033:
            if (nSize == 0x6650)
            {
                ret = ISP_IQ_IF_SetDUMMY(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1034:
            if (nSize == 0x60c)
            {
                ret = ISP_IQ_IF_SetDummyEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1035:
            if (nSize == 0x159c)
            {
                ret = ISP_IQ_IF_SetWDRCurveFull(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1036:
            if (nSize == 0x404)
            {
                ret = ISP_IQ_IF_SetAdaptiveGamma(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1037:
            if (nSize == 320)
            {
                ret = ISP_IQ_IF_SetNRChromaPre(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1038:
            if (nSize == 264)
            {
                ret = ISP_IQ_IF_SetTEMP(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x103e:
            if (nSize == 0x448)
            {
                ret = ISP_IQ_IF_SetWdrNr(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1040:
            if (nSize == 8)
            {
                ret = ISP_IQ_IF_SetDKSHAD(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1041:
            if (nSize == 136)
            {
                ret = ISP_IQ_IF_SetWdrLtm(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1042:
            if (nSize == 152)
            {
                ret = ISP_IQ_IF_SetAlscAdj(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1043:
            if (nSize == 8)
            {
                ret = ISP_IQ_IF_SetColortransEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1047:
            if (nSize == 0x59c)
            {
                ret = ISP_IQ_IF_SetDOBC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1048:
            if (nSize == 656)
            {
                ret = ISP_IQ_IF_SetWdrCurveLDR2HDR(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1049:
            if (nSize == 660)
            {
                ret = ISP_IQ_IF_SetWdrCurveHDR2LDR(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104a:
            if (nSize == 16)
            {
                ret = ISP_IQ_IF_SetStitchLpf(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104b:
            if (nSize == 0x6a4)
            {
                ret = ISP_IQ_IF_SetWdrCurveParam(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104c:
            if (nSize == 0xc0c)
            {
                ret = ISP_IQ_IF_SetAlscRel(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104d:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_SetFpnCtrl(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104e:
            if (nSize == 16)
            {
                ret = ISP_IQ_IF_SetAwbAlign(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104f:
            if (nSize == 4)
            {
                if (pIQHandle == NULL)
                {
                    ret = MI_ISP_IQ_ERR_NULL_POINTER;
                }
                else
                {
                    ((iq_handle_t *)pIQHandle)->IQGroupHold = *(u32 *)pData;
                    ret = 0;
                }
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1050:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_SetHue(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1051:
            if (nSize == 0x570)
            {
                ret = ISP_IQ_IF_SetAiBnr(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1052:
            if (nSize == 980)
            {
                ret = ISP_IQ_IF_SetAiBnrEX(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1053:
            if (nSize == 52)
            {
                ret = ISP_IQ_IF_SetAiWdrFine(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1064:
            if (nSize == 144)
            {
                ret = ISP_IQ_IF_SetAiBnrObc(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106b:
            if (nSize == 44)
            {
                ret = ISP_IQ_IF_SetAiBnrCtrl(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106c:
            if (nSize == 1)
            {
                ret = ISP_IQ_IF_GetDefogInfo(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106e:
            if (nSize == 130)
            {
                ret = ISP_IQ_IF_SetAiBnrCustomParam(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106f:
            ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            if (nSize == 2)
            {
                ret = MI_ISP_IQ_ERR_NOT_SUPPORT;
            }
    }
    return ret;
}

MS_S32 ISP_IQ_IF_ApiGet(MS_U32 nCtlID, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret;

    if (nCtlID >= 0x106f)
    {
        if (nCtlID == 0x2802)
        {
            if (nSize == 4)
            {
                ret = ISP_IQ_IF_Getind(pIQHandle, (void *)pData);
                return ret;
            }
            return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
        }
        if (nCtlID != 0x2803)
        {
            return MI_ISP_IQ_ERR_API_NOT_FOUND;
        }
        if (nSize == 8)
        {
            ret = ISP_IQ_IF_GetAPIBypassMode(pIQHandle, (void *)pData);
            return ret;
        }
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
    }
    if (nCtlID < 0x1001)
    {
        return MI_ISP_IQ_ERR_API_NOT_FOUND;
    }
    switch (nCtlID)
    {
        case 0x1001:
            if (nSize == 12)
            {
                ret = ISP_IQ_IF_GetVersionInfo(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1002:
            if (nSize == 4)
            {
                ret = ISP_IQ_IF_GetParaInitStatus(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1003:
            if (nSize == 4)
            {
                ret = ISP_IQ_IF_GetFastMdoe(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1004:
            if (nSize == 4)
            {
                ret = ISP_IQ_IF_GetColorToGray(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1005:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_GetContrast(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1006:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_GetBrightness(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1007:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_GetLightness(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1008:
            if (nSize == 0x6608)
            {
                ret = ISP_IQ_IF_GetGammaLUT(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1009:
            if (nSize == 0x4408)
            {
                ret = ISP_IQ_IF_GetYUVGammaLUT(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100a:
            if (nSize == 416)
            {
                ret = ISP_IQ_IF_GetSaturation(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100b:
            if (nSize == 452)
            {
                ret = ISP_IQ_IF_GetDefog(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100c:
            if (nSize == 488)
            {
                ret = ISP_IQ_IF_GetRGBmatrix(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100d:
            if (nSize == 64)
            {
                ret = ISP_IQ_IF_GetFalseColor(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100e:
            if (nSize == 0xd54)
            {
                ret = ISP_IQ_IF_GetNR3D(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x100f:
            if (nSize == 0x5c4)
            {
                ret = ISP_IQ_IF_GetNRDeSpike(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1010:
        case 0x1011:
        case 0x1014:
        case 0x1019:
        case 0x101f:
        case 0x1020:
        case 0x1025:
        case 0x1026:
        case 0x102f:
        case 0x1032:
        case 0x103c:
        case 0x103d:
        case 0x103f:
        case 0x1044:
        case 0x1045:
        case 0x1046:
        case 0x1054:
        case 0x1055:
        case 0x1056:
        case 0x1063:
            ret = MI_ISP_IQ_ERR_NOT_SUPPORT;
            break;
        case 0x1012:
            if (nSize == 0x185c)
            {
                ret = ISP_IQ_IF_GetSharpness(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1013:
            if (nSize == 688)
            {
                ret = ISP_IQ_IF_GetCrossTalk(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1015:
            if (nSize == 144)
            {
                ret = ISP_IQ_IF_GetObcP1(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1016:
            if (nSize == 0x7bc)
            {
                ret = ISP_IQ_IF_GetWDR(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1017:
            if (nSize == 0x48c)
            {
                ret = ISP_IQ_IF_GetDynamicDP(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1018:
            if (nSize == 0x2a48)
            {
                ret = ISP_IQ_IF_GetHSV(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101a:
            if (nSize == 0xf1c)
            {
                ret = ISP_IQ_IF_GetFPN(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101b:
            if (nSize == 0xc44)
            {
                ret = ISP_IQ_IF_GetPFC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101c:
            if (nSize == 964)
            {
                ret = ISP_IQ_IF_GetDEMOSAIC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101d:
            if (nSize == 28)
            {
                ret = ISP_IQ_IF_GetCOLORTRANS(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x101e:
            if (nSize == 0xa88)
            {
                ret = ISP_IQ_IF_GetHDR(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1021:
            if (nSize == 592)
            {
                ret = ISP_IQ_IF_GetLSC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1022:
            if (nSize == 4)
            {
                ret = ISP_IQ_IF_GetMode(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1023:
            ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            if (nSize == 0x600)
            {
                ret = MI_ISP_IQ_ERR_NOT_SUPPORT;
            }
            break;
        case 0x1024:
            if (nSize == 8)
            {
                ret = ISP_IQ_IF_GetOBCCALIB(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1027:
            if (nSize == 24)
            {
                ret = ISP_IQ_IF_GetR2Y(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1028:
            if (nSize == 0x2090)
            {
                ret = ISP_IQ_IF_GetALSC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1029:
            if (nSize == 148)
            {
                ret = ISP_IQ_IF_GetLscCtrl(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102a:
            if (nSize == 148)
            {
                ret = ISP_IQ_IF_GetAlscCtrl(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102b:
            if (nSize == 756)
            {
                ret = ISP_IQ_IF_GetDpcCluster(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102c:
            if (nSize == 26)
            {
                ret = ISP_IQ_IF_GetCCMInfo(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102d:
            if (nSize == 0x1508)
            {
                ret = ISP_IQ_IF_GetNRLumaAdv(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x102e:
            if (nSize == 776)
            {
                ret = ISP_IQ_IF_GetNRChromaAdv(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1030:
            if (nSize == 32)
            {
                ret = ISP_IQ_IF_GetHdrEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1031:
            if (nSize == 0x1084)
            {
                ret = ISP_IQ_IF_GetShpEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1033:
            if (nSize == 0x6650)
            {
                ret = ISP_IQ_IF_GetDUMMY(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1034:
            if (nSize == 0x60c)
            {
                ret = ISP_IQ_IF_GetDummyEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1035:
            if (nSize == 0x159c)
            {
                ret = ISP_IQ_IF_GetWDRCurveFull(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1036:
            if (nSize == 0x404)
            {
                ret = ISP_IQ_IF_GetAdaptiveGamma(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1037:
            if (nSize == 320)
            {
                ret = ISP_IQ_IF_GetNRChromaPre(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1038:
            if (nSize == 264)
            {
                ret = ISP_IQ_IF_GetTEMP(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1039:
            if (nSize == 1)
            {
                ret = ISP_IQ_IF_GetTempInfo(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        default:
            ret = MI_ISP_IQ_ERR_API_NOT_FOUND;
            break;
        case 0x103e:
            if (nSize == 0x448)
            {
                ret = ISP_IQ_IF_GetWdrNr(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1040:
            if (nSize == 8)
            {
                ret = ISP_IQ_IF_GetDKSHAD(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1041:
            if (nSize == 136)
            {
                ret = ISP_IQ_IF_GetWdrLtm(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1042:
            if (nSize == 152)
            {
                ret = ISP_IQ_IF_GetAlscAdj(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1043:
            if (nSize == 8)
            {
                ret = ISP_IQ_IF_GetColortransEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1047:
            if (nSize == 0x59c)
            {
                ret = ISP_IQ_IF_GetDOBC(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1048:
            if (nSize == 656)
            {
                ret = ISP_IQ_IF_GetWdrCurveLDR2HDR(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1049:
            if (nSize == 660)
            {
                ret = ISP_IQ_IF_GetWdrCurveHDR2LDR(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104a:
            if (nSize == 16)
            {
                ret = ISP_IQ_IF_GetStitchLpf(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104b:
            if (nSize == 0x6a4)
            {
                ret = ISP_IQ_IF_GetWdrCurveParam(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104c:
            if (nSize == 0xc0c)
            {
                ret = ISP_IQ_IF_GetAlscRel(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104d:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_GetFpnCtrl(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x104e:
            if (nSize == 16)
            {
                ret = ISP_IQ_IF_GetAwbAlign(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1050:
            if (nSize == 76)
            {
                ret = ISP_IQ_IF_GetHue(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1051:
            if (nSize == 0x570)
            {
                ret = ISP_IQ_IF_GetAiBnr(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1052:
            if (nSize == 980)
            {
                ret = ISP_IQ_IF_GetAibnrEx(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1053:
            if (nSize == 52)
            {
                ret = ISP_IQ_IF_GetAiWdrFine(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x1064:
            if (nSize == 144)
            {
                ret = ISP_IQ_IF_GetAiBnrObc(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106a:
            if (nSize == 308)
            {
                ret = ISP_IQ_IF_GetAiBnrInfo(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106b:
            if (nSize == 44)
            {
                ret = ISP_IQ_IF_GetAiBnrCtrl(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106c:
            if (nSize == 1)
            {
                ret = ISP_IQ_IF_GetDefogInfo(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106d:
            if (nSize == 10)
            {
                ret = ISP_IQ_IF_GetAiWdrFineInfo(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
            break;
        case 0x106e:
            if (nSize == 130)
            {
                ret = ISP_IQ_IF_GetAiBnrCustomParam(pIQHandle, (void *)pData);
            }
            else
            {
                ret = MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;
            }
    }
    return ret;
}
