#include "../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../iq_utility.h"
#include "../iford/iq_apiset.h"
#include "../iford/iq_struct.h"
#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "../drv_ms_isp_general.h"
#include "../drv_ms_rwcfg.h"
#include "../iford/iford_reg_isp0.h"
#include "../iford/iford_reg_isp1.h"
#include "../iford/iford_reg_isp2.h"
#include "../iford/iford_reg_isp_af1.h"
#include "../iford/iford_reg_isp_af.h"
#include "../iford/iford_reg_isp_alsc.h"
#include "../iford/iford_reg_isp_ci.h"
#include "../iford/iford_reg_isp_ct_spk.h"
#include "../iford/iford_reg_isp_decomp.h"
#include "../iford/iford_reg_isp_dnr00.h"
#include "../iford/iford_reg_isp_dnr01.h"
#include "../iford/iford_reg_isp_dnr02.h"
#include "../iford/iford_reg_isp_dnr03.h"
#include "../iford/iford_reg_isp_dnr04.h"
#include "../iford/iford_reg_isp_dnr05.h"
#include "../iford/iford_reg_isp_dnr06.h"
#include "../iford/iford_reg_isp_dnr07.h"
#include "../iford/iford_reg_isp_dobc.h"
#include "../iford/iford_reg_isp_dpc.h"
#include "../iford/iford_reg_isp_ee.h"
#include "../iford/iford_reg_isp_fbcd.h"
#include "../iford/iford_reg_isp_gain1.h"
#include "../iford/iford_reg_isp_hdr1.h"
#include "../iford/iford_reg_isp_hdr.h"
#include "../iford/iford_reg_isp_tnr.h"
#include "../iford/iford_reg_isp_log.h"
#include "../iford/iford_reg_isp_lsc.h"
#include "../iford/iford_reg_isp_mlnr0.h"
#include "../iford/iford_reg_isp_mlnr1.h"
#include "../iford/iford_reg_isp_mload.h"
#include "../iford/iford_reg_isp_patgen.h"
#include "../iford/iford_reg_isp_pxl0.h"
#include "../iford/iford_reg_isp_pxl1.h"
#include "../iford/iford_reg_isp_rgbir.h"
#include "../iford/iford_reg_isp_rot.h"
#include "../iford/iford_reg_isp_shp0.h"
#include "../iford/iford_reg_isp_sta.h"
#include "../iford/iford_reg_isp_tnr_log.h"
#include "../iford/iford_reg_isp_wdr0.h"
#include "../iford/iford_reg_isp_wdr1.h"
#include "../iford/iford_reg_isp_wdr2.h"
#include "../iford/iford_reg_isp_wdr3.h"
#include "../iford/iford_reg_isp_wdr4.h"
#include "../iford/iford_reg_isp_wdr5.h"
#include "../iford/iford_reg_isp_wdr6.h"
#include "../iford/iford_reg_isp_xnr.h"
#include "../iford/iford_reg_isp_xvr2.h"
#include "../iford/iford_reg_isp_xvr.h"
#include "../iford/iford_reg_isp_yee0.h"
#include "../iford/iford_reg_isp_yee10.h"
#include "../iford/iford_reg_isp_yee11.h"
#include "../iford/iford_reg_isp_yee12.h"
#include "../iford/iford_reg_isp_yee1.h"
#include "../iford/iford_reg_isp_yee2.h"
#include "../iford/iford_reg_isp_yuv0.h"
#include "../iford/hal_isp.h"
#include "../iford/hal_isp_shadow.h"
#include "../iford/hal_mload.h"
#include "../drv_isp_shadow.h"
#include "mi_isp_api_id.h"
#include "mi_isp_iq_datatype.h"
#include "../libcamera_iq_struct.h"
#include "../isp_3a_if.h"
#include "../iford/calibration_api.h"
#include "../iford/iq_regset.h"

MS_S32 DrvAlgo_IF_IQ_GetWDRCURVE_Param(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveParam_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetAwbAlign(IqCfgHandle hIq, MI_ISP_IQ_AwbAlign_t *pData);

MS_S32 DrvAlgo_IF_IQ_SetWDRCURVE_Param(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveParam_TYPE_t *pData);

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
    int iVar1;
    iq_handle_t *pIqHandle = (void *)hIq;

    if (pIqHandle != NULL)
    {
        iVar1 = (*pIqHandle->pIQ_GetSceneDecision)(pIqHandle,pData);
        return iVar1;
    }
    return -0x5fdeddfe;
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
    MS_S32 MVar1;
    MI_ISP_IQ_BypassMode_e MVar2;
    MI_ISP_IQ_ApiId_e MVar3;
    iq_handle_t *pIqHandle = (void *)hIq;

    if (pIqHandle == NULL)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        MVar2 = sBypass->bEnable;
        MVar3 = sBypass->eAPIIndex;
        if (MVar3 < E_API20_MAX)
        {
            pIqHandle->IQAPI20.APITrigger.APICHK[MVar3] = 1;
            if (MVar3 == E_API20_WDR_LOC)
            {
                pIqHandle->IQAPI20.APITrigger.APICHK[0x35] = 1;
                pIqHandle->IQAPI20.APITrigger.APICHK[0x36] = 1;
                pIqHandle->IQAPI20.APITrigger.APICHK[0x2f] = 1;
                pIqHandle->IQAPI20.APITrigger.APICHK[0x39] = 1;
            }
            MVar1 = 0;
            pIqHandle->IQAPI20.BYPASS.BypassCHK[MVar3] = MVar2;
        }
        else
            MVar1 = -1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass)
{
    if (hIq == (IqCfgHandle)0x0)
        return -0x5fdeddfe;
    if (sBypass->eAPIIndex < E_API20_MAX)
    {
        sBypass->bEnable = *(MI_ISP_IQ_BypassMode_e *)((int)hIq + (sBypass->eAPIIndex + 0x19d1e) * 4 + 4);
        return 0;
    }
    return -1;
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

MS_S32 DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DemosaicType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x43cf4),pData,0x270);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673d0) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DemosaicType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x43cf4),0x270);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_ColorToGrayType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x54048),pData,4);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67394) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_ColorToGrayType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x54048),4);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LightnessType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x4919c),pData,0x4c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67388) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LightnessType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x4919c),0x4c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_ContrastType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x491e8),pData,0x4c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6738c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_ContrastType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x491e8),0x4c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BrightnessType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x49150),pData,0x4c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67384) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BrightnessType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x49150),0x4c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RgbGammaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x49234),pData,0x6608);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67390) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RgbGammaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x49234),0x6608);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YuvGammaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x4f83c),pData,0x4408);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673b4) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YuvGammaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x4f83c),0x4408);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_AdaptiveGammaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x53c44),pData,0x404);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67390) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_AdaptiveGammaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x53c44),0x404);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SaturationType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x45ca8),pData,0x1a0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67364) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SaturationType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x45ca8),0x1a0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetHue(IqCfgHandle hIq, MI_ISP_IQ_HueType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x45e48),pData,0x4c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67478) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetHue(IqCfgHandle hIq, MI_ISP_IQ_HueType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x45e48),0x4c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DefogType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5b558),pData,0x1c4);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6739c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DefogType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5b558),0x1c4);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RgbMatrixType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x45ac0),pData,0x1e8);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67360) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RgbMatrixType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x45ac0),0x1e8);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FalseColorType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x465e0),pData,0x40);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67370) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FalseColorType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x465e0),0x40);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_Nr3dType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x45124),pData,0x99c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67380) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_Nr3dType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x45124),0x99c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_Nr3dP1Type_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x45ac0),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673d4) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_Nr3dP1Type_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x45ac0),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NrDespikeType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x43f64),pData,0x24c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67378) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NrDespikeType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x43f64),0x24c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NrLumaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x441b0),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67398) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NrLumaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x441b0),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NrChromaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5b71c),pData,0x118);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673dc) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NrChromaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5b71c),0x118);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SharpnessType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x4677c),pData,0x187c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6737c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SharpnessType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x4677c),0x187c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CrosstalkType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x46620),pData,0x15c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67374) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CrosstalkType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x46620),0x15c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetDOBC(IqCfgHandle hIq, MI_ISP_IQ_DobcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x45e94),pData,0x59c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67458) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDOBC(IqCfgHandle hIq, MI_ISP_IQ_DobcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x45e94),0x59c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x46430),pData,0x90);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67368) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x46430),0x90);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x464c0),pData,0x90);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6736c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x464c0),0x90);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetOBC_P2(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x46550),pData,0x90);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6744c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetOBC_P2(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x46550),0x90);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WdrType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x575cc),pData,0x7bc);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673ac) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WdrType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x575cc),0x7bc);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDR_LCE(IqCfgHandle hIq, MI_ISP_IQ_WdrLceType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x664e5),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6742c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetWDR_LCE(IqCfgHandle hIq, MI_ISP_IQ_WdrLceType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x664e5),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDR_LTM(IqCfgHandle hIq, MI_ISP_IQ_WdrLtmType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x57d88),pData,0x88);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6743c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetWDR_LTM(IqCfgHandle hIq, MI_ISP_IQ_WdrLtmType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x57d88),0x88);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDR_NR(IqCfgHandle hIq, MI_ISP_IQ_WdrNrType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x57e10),pData,0x888);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67430) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetWDR_NR(IqCfgHandle hIq, MI_ISP_IQ_WdrNrType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x57e10),0x888);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveAdvType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x58698),pData,4);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673d8) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveAdvType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x58698),4);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveFullType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5869c),pData,0xf3c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67414) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveFullType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5869c),0xf3c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5404c),pData,0x2f4);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673a4) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5404c),0x2f4);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpClusterType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x54340),pData,0x48c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673f4) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpClusterType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x54340),0x48c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HsvType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x547cc),pData,0x2e00);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673a8) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HsvType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x547cc),0x2e00);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RgbirType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5a5d8),pData,0x2f4);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673b0) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RgbirType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5a5d8),0x2f4);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetThermalIR(IqCfgHandle hIq, MI_ISP_IQ_ThermalIRType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x669f0),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67450) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetThermalIR(IqCfgHandle hIq, MI_ISP_IQ_ThermalIRType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x669f0),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5a8cc),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6735c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5a8cc),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetFPN_CTRL(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5a8cc),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67470) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetFPN_CTRL(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5a8cc),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetDarkFrame(IqCfgHandle hIq, MI_ISP_IQ_DarkFrameType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5a8cc),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67454) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDarkFrame(IqCfgHandle hIq, MI_ISP_IQ_DarkFrameType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5a8cc),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PfcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5a8cc),pData,0xc88);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673c8) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PfcType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5a8cc),0xc88);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_ColorTransType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5bc94),pData,0x1c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673bc) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_ColorTransType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5bc94),0x1c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS_EX(IqCfgHandle hIq, MI_ISP_IQ_CTExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x664e8),pData,8);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67444) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS_EX(IqCfgHandle hIq, MI_ISP_IQ_CTExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x664e8),8);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HdrType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5bcb0),pData,0xa88);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673c0) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HdrType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5bcb0),0xa88);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EffectType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5f768),pData,0xc);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673c4) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EffectType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5f768),0xc);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LscType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5c754),pData,0x250);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673e4) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LscType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5c754),0x250);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LscCtrlType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5c9a4),pData,0x94);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673e8) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LscCtrlType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5c9a4),0x94);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_AlscType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5ca38),pData,0x2090);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673ec) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_AlscType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5ca38),0x2090);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_AlscCtrlType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5eac8),pData,0x94);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673f0) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_AlscCtrlType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5eac8),0x94);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetDKSHAD(IqCfgHandle hIq, MI_ISP_IQ_DarkShadingType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x49148),pData,8);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67438) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDKSHAD(IqCfgHandle hIq, MI_ISP_IQ_DarkShadingType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x49148),8);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2YType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5bc7c),pData,0x18);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673e0) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2YType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5bc7c),0x18);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrLumaAdvType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x441b0),pData,0xf74);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67408) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrLumaAdvType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x441b0),0xf74);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetAlscRel(IqCfgHandle hIq, MI_ISP_IQ_AlscRelType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5eb5c),pData,0xc0c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6746c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetAlscRel(IqCfgHandle hIq, MI_ISP_IQ_AlscRelType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5eb5c),0xc0c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrChromaAdvType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5b834),pData,0x308);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673cc) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrChromaAdvType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5b834),0x308);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NrChromaPreType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5bb3c),pData,0x140);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6741c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NrChromaPreType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5bb3c),0x140);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PfcExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5b554),pData,4);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673f8) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PfcExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5b554),4);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HdrExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5c738),pData,0x1c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x673fc) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HdrExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5c738),0x1c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SharpnessExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x47ff8),pData,0x1150);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67400) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SharpnessExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x47ff8),0x1150);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_Nr3dExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x45ac0),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67404) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_Nr3dExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x45ac0),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DummyType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x5f780),pData,0x6650);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6740c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DummyType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x5f780),0x6650);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DummyExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x65dd0),pData,0x60c);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67410) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DummyExType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x65dd0),0x60c);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetROI(IqCfgHandle hIq, MI_ISP_IQ_ROIType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x664f0),pData,0x468);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67448) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetROI(IqCfgHandle hIq, MI_ISP_IQ_ROIType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x664f0),0x468);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TempType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x663dc),pData,0x108);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67420) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TempType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x663dc),0x108);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TempInfoType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x664e4),1);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetCSA(IqCfgHandle hIq, MI_ISP_IQ_CsaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x664e5),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67428) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetCSA(IqCfgHandle hIq, MI_ISP_IQ_CsaType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x664e5),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetYCLPF(IqCfgHandle hIq, MI_ISP_IQ_YclpfType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x664e5),pData,0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67434) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetYCLPF(IqCfgHandle hIq, MI_ISP_IQ_YclpfType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x664e5),0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_AlscAdjType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x66958),pData,0x98);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67440) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_AlscAdjType_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x66958),0x98);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDRCURVE_HDR2LDR(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x669f0),pData,0x1b4);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x6745c) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetWDRCURVE_HDR2LDR(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x669f0),0x1b4);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDRCURVE_LDR2HDR(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x66ba4),pData,0xf0);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67460) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetWDRCURVE_LDR2HDR(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x66ba4),0xf0);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetSTITCH_LPF(IqCfgHandle hIq, MI_ISP_IQ_STITCH_LPF_TYPE_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy((void *)((int)hIq + 0x66c94),pData,0x10);
        MVar1 = 0;
        *(u32 *)((int)hIq + 0x67464) = 1;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_GetSTITCH_LPF(IqCfgHandle hIq, MI_ISP_IQ_STITCH_LPF_TYPE_t *pData)
{
    MS_S32 MVar1;

    if (hIq == (IqCfgHandle)0x0)
    {
        MVar1 = -0x5fdeddfe;
    }
    else
    {
        CamOsMemcpy(pData,(void *)((int)hIq + 0x66c94),0x10);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetWDRCURVE_Param(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveParam_TYPE_t *pData)
{
    MS_S32 MVar1;

    MVar1 = -0x5fdeddfe;
    if (hIq != (IqCfgHandle)0x0)
        MVar1 = 0;
    CamOsMemcpy((void *)((int)hIq + 0x66ca4),pData,0x6a4);
    return MVar1;
}

MS_S32 DrvAlgo_IF_IQ_SetSceneDecision(IqCfgHandle hIq, MI_ISP_IQ_SceneDecisionType_t *pData)
{
    int iVar1;
    iq_handle_t *pIqHandle = (void *)hIq;

    if (pIqHandle != NULL)
    {
        iVar1 = (*pIqHandle->pIQ_SetSceneDecision)(pIqHandle,pData);
        return iVar1;
    }
    return -0x5fdeddfe;
}

MS_S32 DrvAlgo_IF_IQ_SetSceneIndex(IqCfgHandle hIq, MI_ISP_IQ_SceneIndType_t *pData)
{
    int iVar1;
    iq_handle_t *pIqHandle = (void *)hIq;

    if (pIqHandle != NULL)
    {
        iVar1 = (*pIqHandle->pIQ_SetSceneInd)(pIqHandle,pData);
        return iVar1;
    }
    return -0x5fdeddfe;
}

MS_S32 DrvAlgo_IF_IQ_GetSceneIndex(IqCfgHandle hIq, MI_ISP_IQ_SceneIndType_t *pData)
{
    int iVar1;
    iq_handle_t *pIqHandle = (void *)hIq;

    if (pIqHandle != NULL)
    {
        iVar1 = (*pIqHandle->pIQ_GetSceneInd)(pIqHandle,pData);
        return iVar1;
    }
    return -0x5fdeddfe;
}

MS_S32 DrvAlgo_IF_IQ_SetSceneAdj(IqCfgHandle hIq, MI_ISP_IQ_SceneAdjType_t *pData)
{
    int iVar1;
    iq_handle_t *pIqHandle = (void *)hIq;

    if (pIqHandle != NULL)
    {
        iVar1 = (*pIqHandle->pIQ_SetSceneAdj)(pIqHandle,pData);
        return iVar1;
    }
    return -0x5fdeddfe;
}

MS_S32 DrvAlgo_IF_IQ_GetSceneAdj(IqCfgHandle hIq, MI_ISP_IQ_SceneAdjType_t *pData)
{
    int iVar1;
    iq_handle_t *pIqHandle = (void *)hIq;

    if (pIqHandle != NULL)
    {
        iVar1 = (*pIqHandle->pIQ_GetSceneAdj)(pIqHandle,pData);
        return iVar1;
    }
    return -0x5fdeddfe;
}

MS_S32 DrvAlgo_IF_IQ_GetSceneCurLevelInfo(IqCfgHandle hIq, MI_ISP_IQ_SceneCurLevelType_t *pData)
{
    int iVar1;
    iq_handle_t *pIqHandle = (void *)hIq;

    if (pIqHandle != NULL)
    {
        iVar1 = (*pIqHandle->pIQ_GetSceneCurLevel)(pIqHandle,pData->u16Level);
        return iVar1;
    }
    return -0x5fdeddfe;
}

IQ_API_GET(WDRCURVE_Param, MI_ISP_IQ_WDRCurveParam_TYPE_t, WDRCurveParam)
IQ_API_SET(AwbAlign, MI_ISP_IQ_AwbAlign_t, AWBALIGN, E_API20_AWBALIGN)
IQ_API_GET(AwbAlign, MI_ISP_IQ_AwbAlign_t, AWBALIGN)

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
    MS_S32 MVar1;

    if (nCtlID < 0x1068)
    {
        if (0x1000 < nCtlID)
        {
            switch (nCtlID)
            {
                case 0x1001:
                    if (nSize == 0xc)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetVersionInfo(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                default:
                    goto LAB_6003f218;
                case 0x1003:
                    if (nSize == 4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetFastMdoe(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1004:
                    if (nSize == 4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetColorToGray(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1005:
                    if (nSize == 0x4c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetContrast(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1006:
                    if (nSize == 0x4c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetBrightness(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1007:
                    if (nSize == 0x4c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetLightness(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1008:
                    if (nSize == 0x6608)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetGammaLUT(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1009:
                    if (nSize == 0x4408)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetYUVGammaLUT(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x100a:
                    if (nSize == 0x1a0)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetSaturation(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x100b:
                    if (nSize == 0x1c4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetDefog(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x100c:
                    if (nSize == 0x1e8)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetRGBmatrix(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x100d:
                    if (nSize == 0x40)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetFalseColor(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x100e:
                    if (nSize == 0x99c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetNR3D(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x100f:
                    if (nSize == 0x24c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetNRDeSpike(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1010:
                case 0x1011:
                case 0x1014:
                case 0x101a:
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
                case 0x104d:
                LAB_6003f218:
                    return -0x5fdeddff;
                case 0x1012:
                    if (nSize == 0x187c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetSharpness(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1013:
                    if (nSize == 0x15c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetCrossTalk(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1015:
                    if (nSize == 0x90)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetOBC_P1(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1016:
                    if (nSize == 0x7bc)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetWDR(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1017:
                    if (nSize == 0x2f4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetDynamicDP(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1018:
                    if (nSize == 0x2e00)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetHSV(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1019:
                    if (nSize == 0x2f4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetRGBIR(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x101b:
                    if (nSize == 0xc88)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetPFC(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x101c:
                    if (nSize == 0x270)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetDEMOSAIC(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x101d:
                    if (nSize == 0x1c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetCOLORTRANS(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x101e:
                    if (nSize == 0xa88)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetHDR(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1021:
                    if (nSize == 0x250)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetLSC(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1022:
                    if (nSize == 4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetMode(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1027:
                    if (nSize == 0x18)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetR2Y(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1028:
                    if (nSize == 0x2090)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetALSC(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1029:
                    if (nSize == 0x94)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetLSC_CTRL(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x102a:
                    if (nSize == 0x94)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetALSC_CTRL(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x102b:
                    if (nSize == 0x48c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x102d:
                    if (nSize == 0xf74)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetNRLuma_Adv(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x102e:
                    if (nSize == 0x308)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetNRChroma_Adv(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1030:
                    if (nSize == 0x1c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetHDR_EX(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1031:
                    if (nSize == 0x1150)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetSHP_EX(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1033:
                    if (nSize == 0x6650)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetDUMMY(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1034:
                    if (nSize == 0x60c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetDUMMY_EX(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1035:
                    if (nSize == 0xf3c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetWDRCurveFull(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1036:
                    if (nSize == 0x404)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetAdaptiveGamma(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1037:
                    if (nSize == 0x140)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetNRChroma_Pre(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1038:
                    if (nSize == 0x108)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetTEMP(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x103e:
                    if (nSize == 0x888)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetWDR_NR(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1040:
                    if (nSize == 8)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetDKSHAD(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1041:
                    if (nSize == 0x88)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetWDR_LTM(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1042:
                    if (nSize == 0x98)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetALSC_ADJ(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1043:
                    if (nSize == 8)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetCOLORTRANS_EX(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1047:
                    if (nSize == 0x59c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetDOBC(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1048:
                    if (nSize == 0xf0)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetWDRCURVE_LDR2HDR(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1049:
                    if (nSize == 0x1b4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetWDRCURVE_HDR2LDR(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x104a:
                    if (nSize == 0x10)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetSTITCH_LPF(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x104b:
                    if (nSize == 0x6a4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetWDRCURVE_Param(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x104c:
                    if (nSize == 0xc0c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetAlscRel(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x104e:
                    if (nSize == 0x10)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetAwbAlign(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x104f:
                    if (nSize == 4)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetGroupHold(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1050:
                    if (nSize == 0x4c)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetHue(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1063:
                    if (nSize == 0x468)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetROI(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1064:
                    if (nSize == 0x28)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetSceneDecision(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1066:
                    if (nSize == 0x20)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetSceneIndex(pIQHandle,(void *)pData);
                        return MVar1;
                    }
                    break;
                case 0x1067:
                    if (nSize == 0x208)
                    {
                        MVar1 = DrvAlgo_IF_IQ_SetSceneAdj(pIQHandle,(void *)pData);
                        return MVar1;
                    }
            }
            return -0x5fdeddf8;
        }
    }
    else if (nCtlID < 0x241a)
    {
        if (0x240f < nCtlID)
        {
            switch (nCtlID)
            {
                case 0x2410:
                    MVar1 = DrvAlgo_IF_CALIv30_OB_CaliApply(pIQHandle,(void *)pData);
                    return MVar1;
                case 0x2414:
                    MVar1 = DrvAlgo_IF_CALIv30_SDC_CaliApply(pIQHandle,(void *)pData);
                    return MVar1;
                case 0x2415:
                    MVar1 = DrvAlgo_IF_CALIv30_ALSC_CaliApply(pIQHandle,(void *)pData);
                    return MVar1;
                case 0x2416:
                    return -0x5fdeddff;
                case 0x2417:
                    MVar1 = DrvAlgo_IF_CALIv30_LSC_CaliApply(pIQHandle,(void *)pData);
                    return MVar1;
                case 0x2418:
                    MVar1 = DrvAlgo_IF_CALIv40_AWB_CaliApply(pIQHandle,(void *)pData);
                    return MVar1;
                case 0x2419:
                    MVar1 = DrvAlgo_IF_CALIv30_NE_CaliApply(pIQHandle,(void *)pData);
                    return MVar1;
            }
        }
    }
    else if (nCtlID == 0x2803)
    {
        if (nSize != 8)
            return -0x5fdeddf8;
        MVar1 = DrvAlgo_IF_IQ_SetAPIBypassMode(pIQHandle,(void *)pData);
        return MVar1;
    }
    return -0x5fdeddf7;
}

MS_S32 DrvAlgo_IQ_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 MVar1;

    if (0x1068 < nCtlID)
    {
        if (nCtlID == 0x2802)
        {
            if (nSize == 4)
            {
                MVar1 = DrvAlgo_IF_IQ_Getind(pIQHandle,(void *)pData);
                return MVar1;
            }
        }
        else
        {
            if (nCtlID != 0x2803)
                goto LAB_6003f672;
            if (nSize == 8)
            {
                MVar1 = DrvAlgo_IF_IQ_GetAPIBypassMode(pIQHandle,(void *)pData);
                return MVar1;
            }
        }
        goto LAB_6003f9e2;
    }
    if (nCtlID < 0x1001)
    {
    LAB_6003f672:
        MVar1 = -0x5fdeddf7;
    }
    else
    {
        switch (nCtlID)
        {
            case 0x1001:
                if (nSize == 0xc)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetVersionInfo(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1002:
                if (nSize == 4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetParaInitStatus(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1003:
                if (nSize == 4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetFastMdoe(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1004:
                if (nSize == 4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetColorToGray(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1005:
                if (nSize == 0x4c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetContrast(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1006:
                if (nSize == 0x4c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetBrightness(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1007:
                if (nSize == 0x4c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetLightness(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1008:
                if (nSize == 0x6608)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetGammaLUT(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1009:
                if (nSize == 0x4408)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetYUVGammaLUT(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x100a:
                if (nSize == 0x1a0)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetSaturation(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x100b:
                if (nSize == 0x1c4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetDefog(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x100c:
                if (nSize == 0x1e8)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetRGBmatrix(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x100d:
                if (nSize == 0x40)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetFalseColor(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x100e:
                if (nSize == 0x99c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetNR3D(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x100f:
                if (nSize == 0x24c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetNRDeSpike(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1010:
            case 0x1011:
            case 0x1014:
            case 0x101a:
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
            case 0x104d:
                return -0x5fdeddff;
            case 0x1012:
                if (nSize == 0x187c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetSharpness(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1013:
                if (nSize == 0x15c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetCrossTalk(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1015:
                if (nSize == 0x90)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetOBC_P1(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1016:
                if (nSize == 0x7bc)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetWDR(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1017:
                if (nSize == 0x2f4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetDynamicDP(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1018:
                if (nSize == 0x2e00)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetHSV(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1019:
                if (nSize == 0x2f4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetRGBIR(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x101b:
                if (nSize == 0xc88)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetPFC(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x101c:
                if (nSize == 0x270)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetDEMOSAIC(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x101d:
                if (nSize == 0x1c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetCOLORTRANS(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x101e:
                if (nSize == 0xa88)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetHDR(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1021:
                if (nSize == 0x250)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetLSC(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1022:
                if (nSize == 4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetMode(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1023:
                if (nSize == 0x600)
                {
                    MVar1 = DrvAlgo_IF_IQ_SetEnSysMcnrMemory(0, 0);
                    return MVar1;
                }
                break;
            case 0x1024:
                if (nSize == 8)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetOBCCALIB(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1027:
                if (nSize == 0x18)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetR2Y(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1028:
                if (nSize == 0x2090)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetALSC(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1029:
                if (nSize == 0x94)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetLSC_CTRL(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x102a:
                if (nSize == 0x94)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetALSC_CTRL(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x102b:
                if (nSize == 0x48c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x102c:
                if (nSize == 0x1a)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetCCMInfo(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x102d:
                if (nSize == 0xf74)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetNRLuma_Adv(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x102e:
                if (nSize == 0x308)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetNRChroma_Adv(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1030:
                if (nSize == 0x1c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetHDR_EX(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1031:
                if (nSize == 0x1150)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetSHP_EX(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1033:
                if (nSize == 0x6650)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetDUMMY(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1034:
                if (nSize == 0x60c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetDUMMY_EX(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1035:
                if (nSize == 0xf3c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetWDRCurveFull(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1036:
                if (nSize == 0x404)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetAdaptiveGamma(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1037:
                if (nSize == 0x140)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetNRChroma_Pre(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1038:
                if (nSize == 0x108)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetTEMP(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1039:
                if (nSize == 1)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetTEMP_INFO(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            default:
                goto LAB_6003f672;
            case 0x103e:
                if (nSize == 0x888)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetWDR_NR(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1040:
                if (nSize == 8)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetDKSHAD(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1041:
                if (nSize == 0x88)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetWDR_LTM(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1042:
                if (nSize == 0x98)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetALSC_ADJ(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1043:
                if (nSize == 8)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetCOLORTRANS_EX(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1047:
                if (nSize == 0x59c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetDOBC(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1048:
                if (nSize == 0xf0)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetWDRCURVE_LDR2HDR(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1049:
                if (nSize == 0x1b4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetWDRCURVE_HDR2LDR(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x104a:
                if (nSize == 0x10)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetSTITCH_LPF(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x104b:
                if (nSize == 0x6a4)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetWDRCURVE_Param(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x104c:
                if (nSize == 0xc0c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetAlscRel(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x104e:
                if (nSize == 0x10)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetAwbAlign(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1050:
                if (nSize == 0x4c)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetHue(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1063:
                if (nSize == 0x468)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetROI(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1064:
                if (nSize == 0x28)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetSceneDecision(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1066:
                if (nSize == 0x20)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetSceneIndex(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1067:
                if (nSize == 0x208)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetSceneAdj(pIQHandle,(void *)pData);
                    return MVar1;
                }
                break;
            case 0x1068:
                if (nSize == 0x20)
                {
                    MVar1 = DrvAlgo_IF_IQ_GetSceneCurLevelInfo(pIQHandle,(void *)pData);
                    return MVar1;
                }
        }
    LAB_6003f9e2:
        MVar1 = -0x5fdeddf8;
    }
    return MVar1;
}

