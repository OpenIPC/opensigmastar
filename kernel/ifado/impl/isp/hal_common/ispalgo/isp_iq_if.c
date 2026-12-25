#include "../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../iq_utility.h"
#include "../ifado/iq_apiset.h"
#include "../ifado/iq_struct.h"
#include "../../../common/hal_common/mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "../drv_ms_isp_general.h"
#include "../drv_ms_rwcfg.h"
#include "../ifado/ifado_reg_isp0.h"
#include "../ifado/ifado_reg_isp1.h"
#include "../ifado/ifado_reg_isp2.h"
#include "../ifado/ifado_reg_isp_af1.h"
#include "../ifado/ifado_reg_isp_af.h"
#include "../ifado/ifado_reg_isp_alsc.h"
#include "../ifado/ifado_reg_isp_ci.h"
#include "../ifado/ifado_reg_isp_ct_spk.h"
#include "../ifado/ifado_reg_isp_decomp.h"
#include "../ifado/ifado_reg_isp_dnr00.h"
#include "../ifado/ifado_reg_isp_dnr01.h"
#include "../ifado/ifado_reg_isp_dnr02.h"
#include "../ifado/ifado_reg_isp_dnr03.h"
#include "../ifado/ifado_reg_isp_dnr04.h"
#include "../ifado/ifado_reg_isp_dnr05.h"
#include "../ifado/ifado_reg_isp_dnr06.h"
#include "../ifado/ifado_reg_isp_dnr07.h"
#include "../ifado/ifado_reg_isp_dobc.h"
#include "../ifado/ifado_reg_isp_dpc.h"
#include "../ifado/ifado_reg_isp_ee.h"
#include "../ifado/ifado_reg_isp_fbcd.h"
#include "../ifado/ifado_reg_isp_gain1.h"
#include "../ifado/ifado_reg_isp_hdr1.h"
#include "../ifado/ifado_reg_isp_hdr.h"
#include "../ifado/ifado_reg_isp_tnr.h"
#include "../ifado/ifado_reg_isp_log.h"
#include "../ifado/ifado_reg_isp_lsc.h"
#include "../ifado/ifado_reg_isp_mlnr0.h"
#include "../ifado/ifado_reg_isp_mlnr1.h"
#include "../ifado/ifado_reg_isp_mload.h"
#include "../ifado/ifado_reg_isp_patgen.h"
#include "../ifado/ifado_reg_isp_pxl0.h"
#include "../ifado/ifado_reg_isp_pxl1.h"
#include "../ifado/ifado_reg_isp_rgbir.h"
#include "../ifado/ifado_reg_isp_rot.h"
#include "../ifado/ifado_reg_isp_shp0.h"
#include "../ifado/ifado_reg_isp_sta.h"
#include "../ifado/ifado_reg_isp_tnr_log.h"
#include "../ifado/ifado_reg_isp_wdr0.h"
#include "../ifado/ifado_reg_isp_wdr1.h"
#include "../ifado/ifado_reg_isp_wdr2.h"
#include "../ifado/ifado_reg_isp_wdr3.h"
#include "../ifado/ifado_reg_isp_wdr4.h"
#include "../ifado/ifado_reg_isp_wdr5.h"
#include "../ifado/ifado_reg_isp_wdr6.h"
#include "../ifado/ifado_reg_isp_xnr.h"
#include "../ifado/ifado_reg_isp_xvr2.h"
#include "../ifado/ifado_reg_isp_xvr.h"
#include "../ifado/ifado_reg_isp_yee0.h"
#include "../ifado/ifado_reg_isp_yee10.h"
#include "../ifado/ifado_reg_isp_yee11.h"
#include "../ifado/ifado_reg_isp_yee12.h"
#include "../ifado/ifado_reg_isp_yee1.h"
#include "../ifado/ifado_reg_isp_yee2.h"
#include "../ifado/ifado_reg_isp_yuv0.h"
#include "../ifado/hal_isp.h"
#include "../ifado/hal_isp_shadow.h"
#include "../ifado/hal_mload.h"
#include "../drv_isp_shadow.h"
#include "mi_isp_api_id.h"
#include "mi_isp_iq_datatype.h"
#include "../libcamera_iq_struct.h"
#include "../isp_3a_if.h"
#include "../ifado/calibration_api.h"
#include "../ifado/iq_regset.h"

#define SUCCESS 0

#define ISP_ERR_NOT_SUPPORT 0xA0212201
#define ISP_ERR_NULL_HANDLE 0xA0212202
#define ISP_ERR_NULL_PTR 0xA0212206
#define ISP_ERR_SIZE_MISMATCH 0xA0212208
#define ISP_ERR_INVALID_ID 0xA0212209


#define ISP_API_CALL(func, handle, type)     \
    if (nSize != sizeof(type))               \
    {                                        \
        return ISP_ERR_SIZE_MISMATCH;        \
    }                                        \
    ret = func(handle, (type *)pData)

#define IQ_API_SET(name, type, field, id)                                  \
    MS_S32 DrvAlgo_IF_IQ_Set##name(IqCfgHandle hIq, type *pData)           \
    {                                                                      \
        iq_handle_t *pIqHandle = (iq_handle_t *)hIq;                       \
                                                                           \
        if (pIqHandle == NULL)                                             \
        {                                                                  \
            return ISP_ERR_NULL_HANDLE;                                    \
        }                                                                  \
        CamOsMemcpy(&pIqHandle->IQAPI20.field, pData, sizeof(type));       \
        pIqHandle->IQAPI20.APITrigger.APICHK[id] = 1;                      \
        return SUCCESS;                                                    \
    }

#define IQ_API_GET(name, type, field)                                      \
    MS_S32 DrvAlgo_IF_IQ_Get##name(IqCfgHandle hIq, type *pData)           \
    {                                                                      \
        iq_handle_t *pIqHandle = (iq_handle_t *)hIq;                       \
                                                                           \
        if (pIqHandle == NULL)                                             \
        {                                                                  \
            return ISP_ERR_NULL_HANDLE;                                    \
        }                                                                  \
        CamOsMemcpy(pData, &pIqHandle->IQAPI20.field, sizeof(type));       \
        return SUCCESS;                                                    \
    }

MS_S32 DrvAlgo_IF_IQ_GetSceneDecision(IqCfgHandle hIq, MI_ISP_IQ_SceneDecisionType_t *pData);
MS_S32 DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block);
MS_S32 DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip);
MS_S32 DrvAlgo_IF_IQ_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo);
MS_S32 DrvAlgo_IF_IQ_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo);
MS_S32 DrvAlgo_IF_IQ_SetGroupHold(IqCfgHandle hIq, MI_ISP_IQ_Bool_e *IQGroupHold);
MS_S32 DrvAlgo_IF_IQ_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_ParamInitInfoType_t *Flag);
MS_S32 DrvAlgo_IF_IQ_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe);
MS_S32 DrvAlgo_IF_IQ_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe);
MS_S32 DrvAlgo_IF_IQ_SetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd);
MS_S32 DrvAlgo_IF_IQ_GetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd);
MS_S32 DrvAlgo_IF_IQ_Getind(IqCfgHandle hIq, MI_ISP_IQ_Index_e *iqind);
MS_S32 DrvAlgo_IF_IQ_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass);
MS_S32 DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass);
MS_S32 DrvAlgo_IF_IQ_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SysMcnrMemoryType_t *sSysMcnrMem);
MS_S32 DrvAlgo_IF_IQ_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SysMcnrMemoryType_t *sSysMcnrMem);
MS_S32 DrvAlgo_IF_IQ_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GammaLutType_t *GamaLutType);
MS_S32 DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_Obc4ChType_t *sOBC);
MS_S32 DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CcmInfoType_t *sCCMInfo);
MS_S32 DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv40_AWB_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_NE_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_FPN_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IQ_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);
MS_S32 DrvAlgo_IQ_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

MS_S32 DrvAlgo_IF_IQ_GetSceneDecision(IqCfgHandle hIq, MI_ISP_IQ_SceneDecisionType_t *pData)
{
    return ISP_ERR_NOT_SUPPORT;
}

MS_S32 DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_IQTrigger(hIq, mode, block);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_SetMirrorFlip(hIq, MirrorFlip->eMirrorFlip);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_GetIQVersion(hIq, &IQVersionInfo->stParaAPI.u32Vendor, &IQVersionInfo->stParaAPI.u32Major, &IQVersionInfo->stParaAPI.u32Minor);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_SetIQVersion(hIq, &IQVersionInfo->stParaAPI.u32Vendor, &IQVersionInfo->stParaAPI.u32Major, &IQVersionInfo->stParaAPI.u32Minor);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetGroupHold(IqCfgHandle hIq, MI_ISP_IQ_Bool_e *IQGroupHold)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }
    pIqHandle->IQGroupHold = *IQGroupHold;
    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_ParamInitInfoType_t *Flag)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFlag = 0;

    if (pIqHandle == NULL)
    {
        ret = ISP_ERR_NULL_HANDLE;
    }
    else
    {
        ret = pIqHandle->pIQ_GetIQParaInitStatus(hIq, &bFlag);
    }

    Flag->stParaAPI.bFlag = bFlag;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFastMdoe;

    if (pIqHandle == NULL)
    {
        ret = ISP_ERR_NULL_HANDLE;
    }

    bFastMdoe = FastMdoe->stParaAPI.bFastMode;

    if (ret == SUCCESS)
    {
        ret = pIqHandle->pIQ_SetFastMode(hIq, &bFastMdoe);
    }

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFastMdoe = 0;

    if (pIqHandle == NULL)
    {
        ret = ISP_ERR_NULL_HANDLE;
    }
    else
    {
        ret = pIqHandle->pIQ_GetFastMode(hIq, &bFastMdoe);
    }

    FastMdoe->stParaAPI.bFastMode = bFastMdoe;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_SetParaMode(hIq, (IQ_PARA_MODE *)ParaModInd);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_GetParaMode(hIq, (IQ_PARA_MODE *)ParaModInd);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_Getind(IqCfgHandle hIq, MI_ISP_IQ_Index_e *iqind)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_GetIsoInd(hIq, (IQ_ISO *)iqind);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_U32 bEnable;
    MI_ISP_IQ_ApiId_e apiID;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    bEnable = sBypass->bEnable;
    apiID = sBypass->eAPIIndex;

    if ((u32)apiID >= E_API20_KERNEL_MAX)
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

    pIqHandle->IQAPI20.BYPASS.BypassCHK[apiID] = bEnable;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    if ((u32)sBypass->eAPIIndex >= E_API20_KERNEL_MAX)
    {
        return -1;
    }

    sBypass->bEnable = pIqHandle->IQAPI20.BYPASS.BypassCHK[sBypass->eAPIIndex];

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SysMcnrMemoryType_t *sSysMcnrMem)
{
    return ISP_ERR_NOT_SUPPORT;
}

MS_S32 DrvAlgo_IF_IQ_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SysMcnrMemoryType_t *sSysMcnrMem)
{
    return ISP_ERR_NOT_SUPPORT;
}

MS_S32 DrvAlgo_IF_IQ_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GammaLutType_t *GamaLutType)
{
    return ISP_ERR_NOT_SUPPORT;
}

MS_S32 DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_Obc4ChType_t *sOBC)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    sOBC->u16OBC4Ch[0] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValR;
    sOBC->u16OBC4Ch[1] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGr;
    sOBC->u16OBC4Ch[2] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGb;
    sOBC->u16OBC4Ch[3] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValB;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CcmInfoType_t *sCCMInfo)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_U16 u16Coef;
    MS_S16 s16Sum = 0;
    MS_U8 i;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    for (i = 0; i < 9; i++)
    {
        sCCMInfo->u16CCM[i + i / 3] = ((MS_U16 *)&pIqHandle->iq_sub.IQ_CCM.data[1])[i];
    }

    for (i = 0; i < 12; i++)
    {
        if ((i & 3) == 3)
        {
            sCCMInfo->u16CCM[i] = s16Sum;
            s16Sum = 0;
        }
        else
        {
            u16Coef = sCCMInfo->u16CCM[i];
            if (u16Coef >= 0x1000)
            {
                s16Sum += (MS_S16)(u16Coef - 0x2000);
            }
            else
            {
                s16Sum += (MS_S16)u16Coef;
            }
        }
    }

    sCCMInfo->u16CCT = pIqHandle->iq_info3a.cct_smo;

    return SUCCESS;
}












































































































IQ_API_SET(DEMOSAIC, MI_ISP_IQ_DemosaicType_t, DM, E_API20_DM)
IQ_API_GET(DEMOSAIC, MI_ISP_IQ_DemosaicType_t, DM)
IQ_API_SET(ColorToGray, MI_ISP_IQ_ColorToGrayType_t, CTG, E_API20_CTG)
IQ_API_GET(ColorToGray, MI_ISP_IQ_ColorToGrayType_t, CTG)
IQ_API_SET(Lightness, MI_ISP_IQ_LightnessType_t, LIG, E_API20_LIG)
IQ_API_GET(Lightness, MI_ISP_IQ_LightnessType_t, LIG)
IQ_API_SET(Contrast, MI_ISP_IQ_ContrastType_t, CST, E_API20_CST)
IQ_API_GET(Contrast, MI_ISP_IQ_ContrastType_t, CST)
IQ_API_SET(Brightness, MI_ISP_IQ_BrightnessType_t, BRI, E_API20_BRI)
IQ_API_GET(Brightness, MI_ISP_IQ_BrightnessType_t, BRI)
IQ_API_SET(GammaLUT, MI_ISP_IQ_RgbGammaType_t, GMA, E_API20_GMA)
IQ_API_GET(GammaLUT, MI_ISP_IQ_RgbGammaType_t, GMA)
IQ_API_SET(YUVGammaLUT, MI_ISP_IQ_YuvGammaType_t, YUVGMA, E_API20_YUVGMA)
IQ_API_GET(YUVGammaLUT, MI_ISP_IQ_YuvGammaType_t, YUVGMA)
IQ_API_SET(AdaptiveGamma, MI_ISP_IQ_AdaptiveGammaType_t, ADAPT_GMA, E_API20_GMA)
IQ_API_GET(AdaptiveGamma, MI_ISP_IQ_AdaptiveGammaType_t, ADAPT_GMA)
IQ_API_SET(Saturation, MI_ISP_IQ_SaturationType_t, SAT, E_API20_SAT)
IQ_API_GET(Saturation, MI_ISP_IQ_SaturationType_t, SAT)
IQ_API_SET(Hue, MI_ISP_IQ_HueType_t, HUE, E_API20_HUE)
IQ_API_GET(Hue, MI_ISP_IQ_HueType_t, HUE)
IQ_API_SET(Defog, MI_ISP_IQ_DefogType_t, DEFOG, E_API20_DEFOG)
IQ_API_GET(Defog, MI_ISP_IQ_DefogType_t, DEFOG)
IQ_API_SET(RGBmatrix, MI_ISP_IQ_RgbMatrixType_t, CCM, E_API20_CCM)
IQ_API_GET(RGBmatrix, MI_ISP_IQ_RgbMatrixType_t, CCM)
IQ_API_SET(FalseColor, MI_ISP_IQ_FalseColorType_t, FCOLOR, E_API20_FCOLOR)
IQ_API_GET(FalseColor, MI_ISP_IQ_FalseColorType_t, FCOLOR)
IQ_API_SET(NR3D, MI_ISP_IQ_Nr3dType_t, NR3D, E_API20_NR_3D)
IQ_API_GET(NR3D, MI_ISP_IQ_Nr3dType_t, NR3D)
IQ_API_SET(NR3D_P1, MI_ISP_IQ_Nr3dP1Type_t, NR3D_P1, E_API20_NR_3D_P1)
IQ_API_GET(NR3D_P1, MI_ISP_IQ_Nr3dP1Type_t, NR3D_P1)
IQ_API_SET(NRDeSpike, MI_ISP_IQ_NrDespikeType_t, NRDeSpike, E_API20_NR_DESPIKE)
IQ_API_GET(NRDeSpike, MI_ISP_IQ_NrDespikeType_t, NRDeSpike)
IQ_API_SET(NRLuma, MI_ISP_IQ_NrLumaType_t, NRNlm, E_API20_NR_NLM)
IQ_API_GET(NRLuma, MI_ISP_IQ_NrLumaType_t, NRNlm)
IQ_API_SET(NRChroma, IQ_API_NONE, MXNR, E_API20_MXNR)
IQ_API_GET(NRChroma, IQ_API_NONE, MXNR)
IQ_API_SET(Sharpness, MI_ISP_IQ_SharpnessType_t, SHP, E_API20_SHP)
IQ_API_GET(Sharpness, MI_ISP_IQ_SharpnessType_t, SHP)
IQ_API_SET(CrossTalk, MI_ISP_IQ_CrosstalkType_t, CR, E_API20_CR)
IQ_API_GET(CrossTalk, MI_ISP_IQ_CrosstalkType_t, CR)
IQ_API_SET(DOBC, MI_ISP_IQ_DobcType_t, DOBC, E_API20_DOBC)
IQ_API_GET(DOBC, MI_ISP_IQ_DobcType_t, DOBC)
IQ_API_SET(OBC, MI_ISP_IQ_ObcType_t, OBC, E_API20_OBC)
IQ_API_GET(OBC, MI_ISP_IQ_ObcType_t, OBC)
IQ_API_SET(OBC_P1, MI_ISP_IQ_ObcType_t, OBC_P1, E_API20_OBC_P1)
IQ_API_GET(OBC_P1, MI_ISP_IQ_ObcType_t, OBC_P1)
IQ_API_SET(OBC_P2, MI_ISP_IQ_ObcType_t, OBC_P2, E_API20_OBC_P2)
IQ_API_GET(OBC_P2, MI_ISP_IQ_ObcType_t, OBC_P2)
IQ_API_SET(WDR, MI_ISP_IQ_WdrType_t, WDR, E_API20_WDR_LOC)
IQ_API_GET(WDR, MI_ISP_IQ_WdrType_t, WDR)
IQ_API_SET(WDR_LCE, MI_ISP_IQ_WdrLceType_t, WDR_LCE, E_API20_WDR_LCE)
IQ_API_GET(WDR_LCE, MI_ISP_IQ_WdrLceType_t, WDR_LCE)
IQ_API_SET(WDR_LTM, IQ_API_NONE, WDR_LTM, E_API20_WDR_LTM)
IQ_API_GET(WDR_LTM, IQ_API_NONE, WDR_LTM)
IQ_API_SET(WDR_NR, MI_ISP_IQ_WdrNrType_t, WDR_NR, E_API20_WDR_NR)
IQ_API_GET(WDR_NR, MI_ISP_IQ_WdrNrType_t, WDR_NR)
IQ_API_SET(WDRCurveAdv, IQ_API_NONE, WDRCurveAdv, E_API20_WDR_CURVE_ADV)
IQ_API_GET(WDRCurveAdv, IQ_API_NONE, WDRCurveAdv)
IQ_API_SET(WDRCurveFull, MI_ISP_IQ_WdrCurveFullType_t, WDRCurveFull, E_API20_WDR_CURVE_FULL)
IQ_API_GET(WDRCurveFull, MI_ISP_IQ_WdrCurveFullType_t, WDRCurveFull)
IQ_API_SET(DynamicDP, MI_ISP_IQ_DynamicDpType_t, DPC, E_API20_DPC)
IQ_API_GET(DynamicDP, MI_ISP_IQ_DynamicDpType_t, DPC)
IQ_API_SET(DynamicDP_CLUSTER, MI_ISP_IQ_DynamicDpClusterType_t, DPC_CLUSTER, E_API20_DPC_CLUSTER)
IQ_API_GET(DynamicDP_CLUSTER, MI_ISP_IQ_DynamicDpClusterType_t, DPC_CLUSTER)
IQ_API_SET(HSV, MI_ISP_IQ_HsvType_t, HSV, E_API20_HSV)
IQ_API_GET(HSV, MI_ISP_IQ_HsvType_t, HSV)
IQ_API_SET(RGBIR, IQ_API_NONE, RGBIR, E_API20_RGBIR)
IQ_API_GET(RGBIR, IQ_API_NONE, RGBIR)
IQ_API_SET(ThermalIR, MI_ISP_IQ_ThermalIRType_t, ThermalIR, E_API20_THERMAL_IR)
IQ_API_GET(ThermalIR, MI_ISP_IQ_ThermalIRType_t, ThermalIR)
IQ_API_SET(FPN, MI_ISP_IQ_FpnType_t, FPN, E_API20_FPN)
IQ_API_GET(FPN, MI_ISP_IQ_FpnType_t, FPN)
IQ_API_SET(FPN_CTRL, MI_ISP_IQ_FpnCtrlType_t, FPN_CTRL, E_API20_FPN_CTRL)
IQ_API_GET(FPN_CTRL, MI_ISP_IQ_FpnCtrlType_t, FPN_CTRL)
IQ_API_SET(DarkFrame, MI_ISP_IQ_DarkFrameType_t, DARK_FRAME, E_API20_DARKFRAME)
IQ_API_GET(DarkFrame, MI_ISP_IQ_DarkFrameType_t, DARK_FRAME)
IQ_API_SET(PFC, MI_ISP_IQ_PfcType_t, PFC, E_API20_PFC)
IQ_API_GET(PFC, MI_ISP_IQ_PfcType_t, PFC)
IQ_API_SET(COLORTRANS, MI_ISP_IQ_ColorTransType_t, COLORTRANS, E_API20_COLORTRANS)
IQ_API_GET(COLORTRANS, MI_ISP_IQ_ColorTransType_t, COLORTRANS)
IQ_API_SET(COLORTRANS_EX, MI_ISP_IQ_CTExType_t, COLORTRANS_EX, E_API20_COLORTRANS_EX)
IQ_API_GET(COLORTRANS_EX, MI_ISP_IQ_CTExType_t, COLORTRANS_EX)
IQ_API_SET(HDR, IQ_API_NONE, HDR, E_API20_HDR)
IQ_API_GET(HDR, IQ_API_NONE, HDR)
IQ_API_SET(Effect, MI_ISP_IQ_EffectType_t, EFFECT, E_API20_EFFECT)
IQ_API_GET(Effect, MI_ISP_IQ_EffectType_t, EFFECT)
IQ_API_SET(LSC, MI_ISP_IQ_LscType_t, LSC, E_API20_LSC)
IQ_API_GET(LSC, MI_ISP_IQ_LscType_t, LSC)
IQ_API_SET(LSC_CTRL, MI_ISP_IQ_LscCtrlType_t, LSC_CTRL, E_API20_LSC_CTRL)
IQ_API_GET(LSC_CTRL, MI_ISP_IQ_LscCtrlType_t, LSC_CTRL)
IQ_API_SET(ALSC, MI_ISP_IQ_AlscType_t, ALSC, E_API20_ALSC)
IQ_API_GET(ALSC, MI_ISP_IQ_AlscType_t, ALSC)
IQ_API_SET(ALSC_CTRL, MI_ISP_IQ_AlscCtrlType_t, ALSC_CTRL, E_API20_ALSC_CTRL)
IQ_API_GET(ALSC_CTRL, MI_ISP_IQ_AlscCtrlType_t, ALSC_CTRL)
IQ_API_SET(DKSHAD, MI_ISP_IQ_DarkShadingType_t, DARK_SHADING, E_API20_DARKSHADING)
IQ_API_GET(DKSHAD, MI_ISP_IQ_DarkShadingType_t, DARK_SHADING)
IQ_API_SET(R2Y, MI_ISP_IQ_R2YType_t, R2Y, E_API20_R2Y)
IQ_API_GET(R2Y, MI_ISP_IQ_R2YType_t, R2Y)
IQ_API_SET(NRLuma_Adv, MI_ISP_IQ_NrLumaAdvType_t, GNR, E_API20_GNR)
IQ_API_GET(NRLuma_Adv, MI_ISP_IQ_NrLumaAdvType_t, GNR)
IQ_API_SET(AlscRel, MI_ISP_IQ_AlscRelType_t, ALSC_REL, E_API20_ALSC_REL)
IQ_API_GET(AlscRel, MI_ISP_IQ_AlscRelType_t, ALSC_REL)
IQ_API_SET(NRChroma_Adv, MI_ISP_IQ_NrChromaAdvType_t, SIIR, E_API20_SIIR)
IQ_API_GET(NRChroma_Adv, MI_ISP_IQ_NrChromaAdvType_t, SIIR)
IQ_API_SET(NRChroma_Pre, MI_ISP_IQ_NrChromaPreType_t, XNR, E_API20_XNR)
IQ_API_GET(NRChroma_Pre, MI_ISP_IQ_NrChromaPreType_t, XNR)
IQ_API_SET(PFC_EX, IQ_API_NONE, PFC_EX, E_API20_PFC_EX)
IQ_API_GET(PFC_EX, IQ_API_NONE, PFC_EX)
IQ_API_SET(HDR_EX, IQ_API_NONE, HDR_EX, E_API20_HDR_EX)
IQ_API_GET(HDR_EX, IQ_API_NONE, HDR_EX)
IQ_API_SET(SHP_EX, MI_ISP_IQ_SharpnessExType_t, SHP_EX, E_API20_SHP_EX)
IQ_API_GET(SHP_EX, MI_ISP_IQ_SharpnessExType_t, SHP_EX)
IQ_API_SET(NR_3D_EX, MI_ISP_IQ_Nr3dExType_t, NR3D_EX, E_API20_NR_3D_EX)
IQ_API_GET(NR_3D_EX, MI_ISP_IQ_Nr3dExType_t, NR3D_EX)
IQ_API_SET(DUMMY, MI_ISP_IQ_DummyType_t, DUMMY, E_API20_DUMMY)
IQ_API_GET(DUMMY, MI_ISP_IQ_DummyType_t, DUMMY)
IQ_API_SET(DUMMY_EX, MI_ISP_IQ_DummyExType_t, DUMMY_EX, E_API20_DUMMY_EX)
IQ_API_GET(DUMMY_EX, MI_ISP_IQ_DummyExType_t, DUMMY_EX)
IQ_API_SET(ROI, IQ_API_NONE, ROI, E_API20_ROI)
IQ_API_GET(ROI, IQ_API_NONE, ROI)
IQ_API_SET(TEMP, MI_ISP_IQ_TempType_t, TEMP, E_API20_TEMP)
IQ_API_GET(TEMP, MI_ISP_IQ_TempType_t, TEMP)
IQ_API_GET(TEMP_INFO, MI_ISP_IQ_TempInfoType_t, TEMP_INFO)
IQ_API_SET(CSA, MI_ISP_IQ_CsaType_t, CSA, E_API20_CSA)
IQ_API_GET(CSA, MI_ISP_IQ_CsaType_t, CSA)
IQ_API_SET(YCLPF, MI_ISP_IQ_YclpfType_t, YCLPF, E_API20_YCLPF)
IQ_API_GET(YCLPF, MI_ISP_IQ_YclpfType_t, YCLPF)
IQ_API_SET(ALSC_ADJ, MI_ISP_IQ_AlscAdjType_t, ALSC_ADJ, E_API20_ALSC_ADJ)
IQ_API_GET(ALSC_ADJ, MI_ISP_IQ_AlscAdjType_t, ALSC_ADJ)
IQ_API_SET(WDRCURVE_HDR2LDR, IQ_API_NONE, WDRCurveAlignHDRtoLDR, E_API20_WDRCURVE_HDR2LDR)
IQ_API_GET(WDRCURVE_HDR2LDR, IQ_API_NONE, WDRCurveAlignHDRtoLDR)
IQ_API_SET(WDRCURVE_LDR2HDR, IQ_API_NONE, WDRCurveAlignLDRtoHDR, E_API20_WDRCURVE_LDR2HDR)
IQ_API_GET(WDRCURVE_LDR2HDR, IQ_API_NONE, WDRCurveAlignLDRtoHDR)
IQ_API_SET(STITCH_LPF, IQ_API_NONE, STITCH, E_API20_STITCH_LPF)
IQ_API_GET(STITCH_LPF, IQ_API_NONE, STITCH)
MS_S32 DrvAlgo_IF_IQ_SetWDRCURVE_Param(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveParam_TYPE_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_S32       ret       = SUCCESS;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }
    CamOsMemcpy(&pIqHandle->IQAPI20.WDRCurveParam, pData, sizeof(MI_ISP_IQ_WDRCurveParam_TYPE_t));
    return ret;
}
IQ_API_GET(WDRCURVE_Param, MI_ISP_IQ_WDRCurveParam_TYPE_t, WDRCurveParam)
IQ_API_SET(AwbAlign, MI_ISP_IQ_AwbAlign_t, AWBALIGN, E_API20_AWBALIGN)
IQ_API_GET(AwbAlign, MI_ISP_IQ_AwbAlign_t, AWBALIGN)
IQ_API_SET(Decompress, MI_ISP_IQ_DecompressType_t, DECOMPRESS, E_API20_DECOMPRESS)
IQ_API_GET(Decompress, MI_ISP_IQ_DecompressType_t, DECOMPRESS)
IQ_API_SET(HsvByIso, MI_ISP_IQ_HsvByIsoType_t, HSV_BY_ISO, E_API20_HSV_BY_ISO)
IQ_API_GET(HsvByIso, MI_ISP_IQ_HsvByIsoType_t, HSV_BY_ISO)

MS_S32 DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_OBC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_LSC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_ALSC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_SDC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv40_AWB_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_AWB_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_NE_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_NE_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_FPN_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_FPN_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IQ_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret;

    switch (nCtlID)
    {
    case ID_API_ISP_IQ_VERSION_INFO:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetVersionInfo, pIQHandle, MI_ISP_IQ_VersionInfoType_t);
        break;
    case ID_API_ISP_IQ_FAST_MODE:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetFastMdoe, pIQHandle, MI_ISP_IQ_FastModeType_t);
        break;
    case ID_API_ISP_IQ_COLORTOGRAY:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetColorToGray, pIQHandle, MI_ISP_IQ_ColorToGrayType_t);
        break;
    case ID_API_ISP_IQ_CONTRAST:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetContrast, pIQHandle, MI_ISP_IQ_ContrastType_t);
        break;
    case ID_API_ISP_IQ_BRIGHTNESS:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetBrightness, pIQHandle, MI_ISP_IQ_BrightnessType_t);
        break;
    case ID_API_ISP_IQ_LIGHTNESS:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetLightness, pIQHandle, MI_ISP_IQ_LightnessType_t);
        break;
    case ID_API_ISP_IQ_RGBGAMMA:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetGammaLUT, pIQHandle, MI_ISP_IQ_RgbGammaType_t);
        break;
    case ID_API_ISP_IQ_YUVGAMMA:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetYUVGammaLUT, pIQHandle, MI_ISP_IQ_YuvGammaType_t);
        break;
    case ID_API_ISP_IQ_SATURATION:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetSaturation, pIQHandle, MI_ISP_IQ_SaturationType_t);
        break;
    case ID_API_ISP_IQ_DEFOG:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDefog, pIQHandle, MI_ISP_IQ_DefogType_t);
        break;
    case ID_API_ISP_IQ_CCM:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetRGBmatrix, pIQHandle, MI_ISP_IQ_RgbMatrixType_t);
        break;
    case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetFalseColor, pIQHandle, MI_ISP_IQ_FalseColorType_t);
        break;
    case ID_API_ISP_IQ_NR3D:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetNR3D, pIQHandle, MI_ISP_IQ_Nr3dType_t);
        break;
    case ID_API_ISP_IQ_NR2D_DESPIKE:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetNRDeSpike, pIQHandle, MI_ISP_IQ_NrDespikeType_t);
        break;
    case ID_API_ISP_IQ_SHARPNESS:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetSharpness, pIQHandle, MI_ISP_IQ_SharpnessType_t);
        break;
    case ID_API_ISP_IQ_CROSSTALK:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetCrossTalk, pIQHandle, MI_ISP_IQ_CrosstalkType_t);
        break;
    case ID_API_ISP_IQ_WDR:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetWDR, pIQHandle, MI_ISP_IQ_WdrType_t);
        break;
    case ID_API_ISP_IQ_DEFECT_PIXEL:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDynamicDP, pIQHandle, MI_ISP_IQ_DynamicDpType_t);
        break;
    case ID_API_ISP_IQ_HSV:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetHSV, pIQHandle, MI_ISP_IQ_HsvType_t);
        break;
    case ID_API_ISP_IQ_PFC:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetPFC, pIQHandle, MI_ISP_IQ_PfcType_t);
        break;
    case ID_API_ISP_IQ_DM:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDEMOSAIC, pIQHandle, MI_ISP_IQ_DemosaicType_t);
        break;
    case ID_API_ISP_IQ_COLOR_TRANSFORM:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetCOLORTRANS, pIQHandle, MI_ISP_IQ_ColorTransType_t);
        break;
    case ID_API_ISP_IQ_LSC:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetLSC, pIQHandle, MI_ISP_IQ_LscType_t);
        break;
    case ID_API_ISP_IQ_PARAM_MODE:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetMode, pIQHandle, MI_ISP_IQ_ParamMode_e);
        break;
    case ID_API_ISP_IQ_R2Y:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetR2Y, pIQHandle, MI_ISP_IQ_R2YType_t);
        break;
    case ID_API_ISP_IQ_ALSC:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC, pIQHandle, MI_ISP_IQ_AlscType_t);
        break;
    case ID_API_ISP_IQ_LSC_CTRL:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetLSC_CTRL, pIQHandle, MI_ISP_IQ_LscCtrlType_t);
        break;
    case ID_API_ISP_IQ_ALSC_CTRL:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC_CTRL, pIQHandle, MI_ISP_IQ_AlscCtrlType_t);
        break;
    case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER, pIQHandle, MI_ISP_IQ_DynamicDpClusterType_t);
        break;
    case ID_API_ISP_IQ_NR2D_LUMA_ADV:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetNRLuma_Adv, pIQHandle, MI_ISP_IQ_NrLumaAdvType_t);
        break;
    case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetNRChroma_Adv, pIQHandle, MI_ISP_IQ_NrChromaAdvType_t);
        break;
    case ID_API_ISP_IQ_SHP_EX:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetSHP_EX, pIQHandle, MI_ISP_IQ_SharpnessExType_t);
        break;
    case ID_API_ISP_IQ_DUMMY:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDUMMY, pIQHandle, MI_ISP_IQ_DummyType_t);
        break;
    case ID_API_ISP_IQ_DUMMY_EX:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDUMMY_EX, pIQHandle, MI_ISP_IQ_DummyExType_t);
        break;
    case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetWDRCurveFull, pIQHandle, MI_ISP_IQ_WdrCurveFullType_t);
        break;
    case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetAdaptiveGamma, pIQHandle, MI_ISP_IQ_AdaptiveGammaType_t);
        break;
    case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetNRChroma_Pre, pIQHandle, MI_ISP_IQ_NrChromaPreType_t);
        break;
    case ID_API_ISP_IQ_TEMP:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetTEMP, pIQHandle, MI_ISP_IQ_TempType_t);
        break;
    case ID_API_ISP_IQ_WDR_NR:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetWDR_NR, pIQHandle, MI_ISP_IQ_WdrNrType_t);
        break;
    case ID_API_ISP_IQ_DARKSHADING:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDKSHAD, pIQHandle, MI_ISP_IQ_DarkShadingType_t);
        break;
    case ID_API_ISP_IQ_ALSC_ADJ:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC_ADJ, pIQHandle, MI_ISP_IQ_AlscAdjType_t);
        break;
    case ID_API_ISP_IQ_CT_EX:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetCOLORTRANS_EX, pIQHandle, MI_ISP_IQ_CTExType_t);
        break;
    case ID_API_ISP_IQ_DYNAMIC_BLACK_LEVEL:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDOBC, pIQHandle, MI_ISP_IQ_DobcType_t);
        break;
    case ID_API_ISP_IQ_WDR_CURVE_PARAM:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetWDRCURVE_Param, pIQHandle, MI_ISP_IQ_WDRCurveParam_TYPE_t);
        break;
    case ID_API_ISP_IQ_ALSC_REL:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetAlscRel, pIQHandle, MI_ISP_IQ_AlscRelType_t);
        break;
    case ID_API_ISP_IQ_AWBALIGN:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetAwbAlign, pIQHandle, MI_ISP_IQ_AwbAlign_t);
        break;
    case ID_API_ISP_IQ_GROUP_HOLD:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetGroupHold, pIQHandle, MI_ISP_IQ_Bool_e);
        break;
    case ID_API_ISP_IQ_HUE:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetHue, pIQHandle, MI_ISP_IQ_HueType_t);
        break;
    case ID_API_ISP_IQ_DECOMPRESS:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetDecompress, pIQHandle, MI_ISP_IQ_DecompressType_t);
        break;
    case ID_API_ISP_IQ_HSV_BY_ISO:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetHsvByIso, pIQHandle, MI_ISP_IQ_HsvByIsoType_t);
        break;
    case ID_API_CALIBRATION_30_ApplyOBC:
        ret = DrvAlgo_IF_CALIv30_OB_CaliApply(pIQHandle, (void *)pData);
        break;
    case ID_API_CALIBRATION_30_ApplySDC:
        ret = DrvAlgo_IF_CALIv30_SDC_CaliApply(pIQHandle, (void *)pData);
        break;
    case ID_API_CALIBRATION_30_ApplyALSC:
        ret = DrvAlgo_IF_CALIv30_ALSC_CaliApply(pIQHandle, (void *)pData);
        break;
    case ID_API_CALIBRATION_30_ApplyLSC:
        ret = DrvAlgo_IF_CALIv30_LSC_CaliApply(pIQHandle, (void *)pData);
        break;
    case ID_API_CALIBRATION_40_ApplyAWB:
        ret = DrvAlgo_IF_CALIv40_AWB_CaliApply(pIQHandle, (void *)pData);
        break;
    case ID_API_CALIBRATION_30_ApplyNE:
        ret = DrvAlgo_IF_CALIv30_NE_CaliApply(pIQHandle, (void *)pData);
        break;
    case ID_API_CALIBRATION_30_ApplyFPN:
        ret = ISP_ERR_NOT_SUPPORT;
        break;
    case ID_API_ISP_IQ_NR2D_LUMA:
    case ID_API_ISP_IQ_NR2D_CHROMA:
    case ID_API_ISP_IQ_BLACK_LEVEL:
    case ID_API_ISP_IQ_BLACK_LEVEL_P1:
    case ID_API_ISP_IQ_RGBIR:
    case ID_API_ISP_IQ_FPN:
    case ID_API_ISP_IQ_HDR:
    case ID_API_ISP_IQ_EFFECT:
    case ID_API_ISP_IQ_SYS_MCNR_MEMORY:
    case ID_API_ISP_IQ_NR3D_P1:
    case ID_API_ISP_IQ_WDR_FC_CURVE:
    case ID_API_ISP_IQ_PFC_EX:
    case ID_API_ISP_IQ_HDR_EX:
    case ID_API_ISP_IQ_NR_3D_EX:
    case ID_API_ISP_IQ_CSA:
    case ID_API_ISP_IQ_WDR_LCE:
    case ID_API_ISP_IQ_YCLPF:
    case ID_API_ISP_IQ_WDR_LTM:
    case ID_API_ISP_IQ_BLACK_LEVEL_P2:
    case ID_API_ISP_IQ_THERMAL_IR:
    case ID_API_ISP_IQ_DARKFRAME:
    case ID_API_ISP_IQ_WDR_CURVE_ALIGN_LDR_TO_HDR:
    case ID_API_ISP_IQ_WDR_CURVE_ALIGN_HDR_TO_LDR:
    case ID_API_ISP_IQ_STITCH_LPF:
    case ID_API_ISP_IQ_FPN_CTRL:
    case ID_API_ISP_IQ_ROI:
        ret = ISP_ERR_NOT_SUPPORT;
        break;
    case ID_API_MAINTOOL_BYPASS:
        ISP_API_CALL(DrvAlgo_IF_IQ_SetAPIBypassMode, pIQHandle, MI_ISP_IQ_ApiBypassType_t);
        break;
    default:
        ret = ISP_ERR_INVALID_ID;
        break;
    }
    return ret;
}

MS_S32 DrvAlgo_IQ_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret;

    switch (nCtlID)
    {
    case ID_API_ISP_IQ_VERSION_INFO:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetVersionInfo, pIQHandle, MI_ISP_IQ_VersionInfoType_t);
        break;
    case ID_API_ISP_IQ_PARAM_INIT_STATUS:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetParaInitStatus, pIQHandle, MI_ISP_IQ_ParamInitInfoType_t);
        break;
    case ID_API_ISP_IQ_FAST_MODE:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetFastMdoe, pIQHandle, MI_ISP_IQ_FastModeType_t);
        break;
    case ID_API_ISP_IQ_COLORTOGRAY:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetColorToGray, pIQHandle, MI_ISP_IQ_ColorToGrayType_t);
        break;
    case ID_API_ISP_IQ_CONTRAST:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetContrast, pIQHandle, MI_ISP_IQ_ContrastType_t);
        break;
    case ID_API_ISP_IQ_BRIGHTNESS:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetBrightness, pIQHandle, MI_ISP_IQ_BrightnessType_t);
        break;
    case ID_API_ISP_IQ_LIGHTNESS:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetLightness, pIQHandle, MI_ISP_IQ_LightnessType_t);
        break;
    case ID_API_ISP_IQ_RGBGAMMA:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetGammaLUT, pIQHandle, MI_ISP_IQ_RgbGammaType_t);
        break;
    case ID_API_ISP_IQ_YUVGAMMA:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetYUVGammaLUT, pIQHandle, MI_ISP_IQ_YuvGammaType_t);
        break;
    case ID_API_ISP_IQ_SATURATION:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetSaturation, pIQHandle, MI_ISP_IQ_SaturationType_t);
        break;
    case ID_API_ISP_IQ_DEFOG:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDefog, pIQHandle, MI_ISP_IQ_DefogType_t);
        break;
    case ID_API_ISP_IQ_CCM:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetRGBmatrix, pIQHandle, MI_ISP_IQ_RgbMatrixType_t);
        break;
    case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetFalseColor, pIQHandle, MI_ISP_IQ_FalseColorType_t);
        break;
    case ID_API_ISP_IQ_NR3D:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetNR3D, pIQHandle, MI_ISP_IQ_Nr3dType_t);
        break;
    case ID_API_ISP_IQ_NR2D_DESPIKE:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetNRDeSpike, pIQHandle, MI_ISP_IQ_NrDespikeType_t);
        break;
    case ID_API_ISP_IQ_SHARPNESS:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetSharpness, pIQHandle, MI_ISP_IQ_SharpnessType_t);
        break;
    case ID_API_ISP_IQ_CROSSTALK:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetCrossTalk, pIQHandle, MI_ISP_IQ_CrosstalkType_t);
        break;
    case ID_API_ISP_IQ_WDR:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetWDR, pIQHandle, MI_ISP_IQ_WdrType_t);
        break;
    case ID_API_ISP_IQ_DEFECT_PIXEL:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDynamicDP, pIQHandle, MI_ISP_IQ_DynamicDpType_t);
        break;
    case ID_API_ISP_IQ_HSV:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetHSV, pIQHandle, MI_ISP_IQ_HsvType_t);
        break;
    case ID_API_ISP_IQ_PFC:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetPFC, pIQHandle, MI_ISP_IQ_PfcType_t);
        break;
    case ID_API_ISP_IQ_DM:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDEMOSAIC, pIQHandle, MI_ISP_IQ_DemosaicType_t);
        break;
    case ID_API_ISP_IQ_COLOR_TRANSFORM:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetCOLORTRANS, pIQHandle, MI_ISP_IQ_ColorTransType_t);
        break;
    case ID_API_ISP_IQ_LSC:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetLSC, pIQHandle, MI_ISP_IQ_LscType_t);
        break;
    case ID_API_ISP_IQ_PARAM_MODE:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetMode, pIQHandle, MI_ISP_IQ_ParamMode_e);
        break;
    case ID_API_ISP_IQ_LinearityLUT:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetLinearityLUT, pIQHandle, MI_ISP_IQ_GammaLutType_t);
        break;
    case ID_API_ISP_IQ_OBCCALIB:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetOBCCALIB, pIQHandle, MI_ISP_IQ_Obc4ChType_t);
        break;
    case ID_API_ISP_IQ_R2Y:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetR2Y, pIQHandle, MI_ISP_IQ_R2YType_t);
        break;
    case ID_API_ISP_IQ_ALSC:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC, pIQHandle, MI_ISP_IQ_AlscType_t);
        break;
    case ID_API_ISP_IQ_LSC_CTRL:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetLSC_CTRL, pIQHandle, MI_ISP_IQ_LscCtrlType_t);
        break;
    case ID_API_ISP_IQ_ALSC_CTRL:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC_CTRL, pIQHandle, MI_ISP_IQ_AlscCtrlType_t);
        break;
    case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER, pIQHandle, MI_ISP_IQ_DynamicDpClusterType_t);
        break;
    case ID_API_ISP_IQ_QUERY_CCM_INFO:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetCCMInfo, pIQHandle, MI_ISP_IQ_CcmInfoType_t);
        break;
    case ID_API_ISP_IQ_NR2D_LUMA_ADV:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetNRLuma_Adv, pIQHandle, MI_ISP_IQ_NrLumaAdvType_t);
        break;
    case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetNRChroma_Adv, pIQHandle, MI_ISP_IQ_NrChromaAdvType_t);
        break;
    case ID_API_ISP_IQ_SHP_EX:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetSHP_EX, pIQHandle, MI_ISP_IQ_SharpnessExType_t);
        break;
    case ID_API_ISP_IQ_DUMMY:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDUMMY, pIQHandle, MI_ISP_IQ_DummyType_t);
        break;
    case ID_API_ISP_IQ_DUMMY_EX:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDUMMY_EX, pIQHandle, MI_ISP_IQ_DummyExType_t);
        break;
    case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetWDRCurveFull, pIQHandle, MI_ISP_IQ_WdrCurveFullType_t);
        break;
    case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetAdaptiveGamma, pIQHandle, MI_ISP_IQ_AdaptiveGammaType_t);
        break;
    case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetNRChroma_Pre, pIQHandle, MI_ISP_IQ_NrChromaPreType_t);
        break;
    case ID_API_ISP_IQ_TEMP:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetTEMP, pIQHandle, MI_ISP_IQ_TempType_t);
        break;
    case ID_API_ISP_IQ_TEMP_INFO:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetTEMP_INFO, pIQHandle, MI_ISP_IQ_TempInfoType_t);
        break;
    case ID_API_ISP_IQ_WDR_NR:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetWDR_NR, pIQHandle, MI_ISP_IQ_WdrNrType_t);
        break;
    case ID_API_ISP_IQ_DARKSHADING:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDKSHAD, pIQHandle, MI_ISP_IQ_DarkShadingType_t);
        break;
    case ID_API_ISP_IQ_ALSC_ADJ:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC_ADJ, pIQHandle, MI_ISP_IQ_AlscAdjType_t);
        break;
    case ID_API_ISP_IQ_CT_EX:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetCOLORTRANS_EX, pIQHandle, MI_ISP_IQ_CTExType_t);
        break;
    case ID_API_ISP_IQ_DYNAMIC_BLACK_LEVEL:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDOBC, pIQHandle, MI_ISP_IQ_DobcType_t);
        break;
    case ID_API_ISP_IQ_WDR_CURVE_PARAM:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetWDRCURVE_Param, pIQHandle, MI_ISP_IQ_WDRCurveParam_TYPE_t);
        break;
    case ID_API_ISP_IQ_ALSC_REL:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetAlscRel, pIQHandle, MI_ISP_IQ_AlscRelType_t);
        break;
    case ID_API_ISP_IQ_AWBALIGN:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetAwbAlign, pIQHandle, MI_ISP_IQ_AwbAlign_t);
        break;
    case ID_API_ISP_IQ_HUE:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetHue, pIQHandle, MI_ISP_IQ_HueType_t);
        break;
    case ID_API_ISP_IQ_DECOMPRESS:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetDecompress, pIQHandle, MI_ISP_IQ_DecompressType_t);
        break;
    case ID_API_ISP_IQ_HSV_BY_ISO:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetHsvByIso, pIQHandle, MI_ISP_IQ_HsvByIsoType_t);
        break;
    case ID_API_ISP_IQ_NR2D_LUMA:
    case ID_API_ISP_IQ_NR2D_CHROMA:
    case ID_API_ISP_IQ_BLACK_LEVEL:
    case ID_API_ISP_IQ_BLACK_LEVEL_P1:
    case ID_API_ISP_IQ_RGBIR:
    case ID_API_ISP_IQ_FPN:
    case ID_API_ISP_IQ_HDR:
    case ID_API_ISP_IQ_EFFECT:
    case ID_API_ISP_IQ_SYS_MCNR_MEMORY:
    case ID_API_ISP_IQ_NR3D_P1:
    case ID_API_ISP_IQ_WDR_FC_CURVE:
    case ID_API_ISP_IQ_PFC_EX:
    case ID_API_ISP_IQ_HDR_EX:
    case ID_API_ISP_IQ_NR_3D_EX:
    case ID_API_ISP_IQ_CSA:
    case ID_API_ISP_IQ_WDR_LCE:
    case ID_API_ISP_IQ_YCLPF:
    case ID_API_ISP_IQ_WDR_LTM:
    case ID_API_ISP_IQ_BLACK_LEVEL_P2:
    case ID_API_ISP_IQ_THERMAL_IR:
    case ID_API_ISP_IQ_DARKFRAME:
    case ID_API_ISP_IQ_WDR_CURVE_ALIGN_LDR_TO_HDR:
    case ID_API_ISP_IQ_WDR_CURVE_ALIGN_HDR_TO_LDR:
    case ID_API_ISP_IQ_STITCH_LPF:
    case ID_API_ISP_IQ_FPN_CTRL:
    case ID_API_ISP_IQ_ROI:
        ret = ISP_ERR_NOT_SUPPORT;
        break;
    case ID_API_MAINTOOL_IQ_INDEX:
        ISP_API_CALL(DrvAlgo_IF_IQ_Getind, pIQHandle, MI_ISP_IQ_Index_e);
        break;
    case ID_API_MAINTOOL_BYPASS:
        ISP_API_CALL(DrvAlgo_IF_IQ_GetAPIBypassMode, pIQHandle, MI_ISP_IQ_ApiBypassType_t);
        break;
    default:
        ret = ISP_ERR_INVALID_ID;
        break;
    }
    return ret;
}

