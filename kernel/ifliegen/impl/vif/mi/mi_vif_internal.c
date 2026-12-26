#include "mi_vif_impl_datatype.h"
#include "mi_vif_internal.h"
#include "mi_vif_impl.h"
#include "drv_vif_api.h"
#include "drv_vif_internal.h"
#include "vif_macros.h"

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;

MI_BOOL mi_vif_InputMask(MI_U32 u32VifDevId, MI_BOOL bMask)
{
    MI_BOOL bRet = FALSE;

    if (DRV_VIF_VirtStreamOnOff(u32VifDevId, !bMask, TRUE) == 0)
    {
        bRet = TRUE;
    }
    return bRet;
}

MI_BOOL mi_vif_GetInputMask(MI_U32 u32VifDevId, MI_BOOL *pbMask)
{
    MI_BOOL bRet = FALSE;

    if (DRV_VIF_VirtGetStreamStatus(u32VifDevId, pbMask))
    {
        bRet = TRUE;
    }
    return bRet;
}

MI_BOOL mi_vif_InputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask)
{
    MI_BOOL bRet = TRUE;

    return bRet;
}

void mi_vif_KeepUserSensorShutterGain(MI_U32 vChn, MI_VIF_ShutterGainParams_t *pParam)
{
    MI_VIF_IMPL_ModRes_t    *pstModRes = gp_stVifModRes;
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes;

    if (pParam == NULL || pstModRes == NULL || vChn >= MI_VIF_DEV_NUM_MAX)
    {
        return;
    }
    pstDrvChnRes = &pstModRes->stDrvRes.stDrvChnRes[vChn];
    CamOsMutexLock(&pstDrvChnRes->stMetaData.stMutex);
    pstDrvChnRes->stMetaData.bSnrShutterGainValid = TRUE;
    pstDrvChnRes->stMetaData.u32SnrShutter        = pParam->u32ShutterTimeUs;
    pstDrvChnRes->stMetaData.u32SnrGain           = pParam->u32AeGain;
    CamOsMutexUnlock(&pstDrvChnRes->stMetaData.stMutex);
}

MI_BOOL mi_vif_GetUserSensorShutterGain(MI_U32 vChn, mi_vif_InternalMetaData_t *pParam)
{
    MI_BOOL                  valid     = FALSE;
    MI_VIF_IMPL_ModRes_t    *pstModRes = gp_stVifModRes;
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes;

    if (pParam == NULL || pstModRes == NULL || vChn >= MI_VIF_DEV_NUM_MAX)
    {
        return FALSE;
    }
    pstDrvChnRes = &pstModRes->stDrvRes.stDrvChnRes[vChn];
    CamOsMutexLock(&pstDrvChnRes->stMetaData.stMutex);
    valid = pstDrvChnRes->stMetaData.bSnrShutterGainValid;
    if (valid == TRUE)
    {
        pstDrvChnRes->stMetaData.bSnrShutterGainValid = FALSE;
        pParam->u32SnrShutter                         = pstDrvChnRes->stMetaData.u32SnrShutter;
        pParam->u32SnrGain                            = pstDrvChnRes->stMetaData.u32SnrGain;
    }
    CamOsMutexUnlock(&pstDrvChnRes->stMetaData.stMutex);
    return valid;
}

u64 DRV_VIF_GetSensorFrmCnt64(u32 vifChnId)
{
    MI_VIF_IMPL_ModRes_t       *pstModRes = gp_stVifModRes;
    MI_VIF_IMPL_DrvChnRes_t    *pstDrvChnRes;
    MI_VIF_IMPL_DrvOutputRes_t *stDrvOutputRes;

    if (pstModRes == NULL || vifChnId >= MI_VIF_DEV_NUM_MAX)
    {
        return 0;
    }
    pstDrvChnRes   = &pstModRes->stDrvRes.stDrvChnRes[vifChnId];
    stDrvOutputRes = &pstModRes->stDrvRes.stDrvOutputRes[pstDrvChnRes->u32OutputId];
    return stDrvOutputRes->u64EventCnt[E_VIF_FRAME_EVENT_WDMA_FRAME_START];
}

MI_S32 mi_vif_GetRealtimeWorkCh(u32 *u32VifCh, MI_BOOL bNext)
{
    s32 bRet = MI_VIF_FAIL;

    return bRet;
}

MI_S32 mi_vif_IspSetExceptPixelFormat(u8 u8VifDevId, MI_SYS_PixelFormat_e format)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;

    if (gp_stVifModRes == NULL || u8VifDevId >= MI_VIF_DEV_NUM_MAX)
    {
        return MI_VIF_FAIL;
    }
    pstDevRes = MI_VIF_DEV_RES(u8VifDevId);
    if (pstDevRes->eIspExpectFormat != format)
    {
        pstDevRes->eIspExpectFormat      = format;
        pstDevRes->bIspExpectFormatDrity = TRUE;
    }
    return MI_SUCCESS;
}

void mi_vif_IspRegisterCallback(u32 type, u32 id, VIF_ISP_ISRCB_FP cb)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;

    if (pstModRes == NULL)
    {
        return;
    }
    CamOsMutexLock(&pstModRes->stIspCallBack.stIspCbMutex);
    pstModRes->stIspCallBack.pIspCbfp = cb;
    CamOsMutexUnlock(&pstModRes->stIspCallBack.stIspCbMutex);
}

void mi_vif_IspUnRegisterCallback(u32 type, u32 id)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;

    if (pstModRes == NULL)
    {
        return;
    }
    CamOsMutexLock(&pstModRes->stIspCallBack.stIspCbMutex);
    pstModRes->stIspCallBack.pIspCbfp = NULL;
    CamOsMutexUnlock(&pstModRes->stIspCallBack.stIspCbMutex);
}

void mi_vif_IspCallbackProc(u32 VifChId)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;
    VIF_ISP_ISRCB_FP      fp        = NULL;

    if (pstModRes == NULL)
    {
        return;
    }
    CamOsMutexLock(&pstModRes->stIspCallBack.stIspCbMutex);
    fp = pstModRes->stIspCallBack.pIspCbfp;
    if (fp)
    {
        fp(&VifChId, NULL);
    }
    CamOsMutexUnlock(&pstModRes->stIspCallBack.stIspCbMutex);
}

mi_vif_InternalApis_t g_miVifInternalApis = {
    .mi_vif_InputMask                  = mi_vif_InputMask,
    .mi_vif_GetInputMask               = mi_vif_GetInputMask,
    .mi_vif_InputMaskRealtime          = mi_vif_InputMaskRealtime,
    .mi_vif_KeepUserSensorShutterGain  = mi_vif_KeepUserSensorShutterGain,
    .mi_vif_IspSetExceptPixelFormat    = mi_vif_IspSetExceptPixelFormat,
    .mi_vif_GetUserSensorShutterGain   = mi_vif_GetUserSensorShutterGain,
    .DRV_VIF_SwitchRealtimeVifCh       = DRV_VIF_SwitchRealtimeVifCh,
    .mi_vif_GetRealtimeWorkCh          = mi_vif_GetRealtimeWorkCh,
    .DRV_VIF_Group2DevId               = DRV_VIF_Group2DevId,
    .DRV_VIF_Dev2ChnId                 = DRV_VIF_Dev2ChnId,
    .DRV_VIF_GetSensorFrmCnt64         = DRV_VIF_GetSensorFrmCnt64,
    .DRV_VIF_GetDevIDByPipeID          = DRV_VIF_GetDevIDByPipeID,
    .DRV_VIF_COMMON_ChnId2DevId        = DRV_VIF_CommonChnId2DevId,
    .DRV_VIF_COMMON_InputMaskFrameSync = DRV_VIF_CommonInputMaskFrameSync,
    .DRV_VIF_COMMON_TriggerMaskChange  = DRV_VIF_CommonTriggerMaskChange,
    .DRV_VIF_COMMON_InputMask          = DRV_VIF_CommonInputMask,
    .DRV_VIF_Dev2GroupId               = DRV_VIF_Dev2GroupId,
    .DRV_VIF_ISP_RegisterCallback      = mi_vif_IspRegisterCallback,
    .DRV_VIF_ISP_UnRegisterCallback    = mi_vif_IspUnRegisterCallback,
    .DRV_VIF_IqParamSet                = DRV_VIF_IqParamSet,
    .DRV_VIF_NormalWdmaCfg             = DRV_VIF_NormalWdmaCfg,
    .DRV_VIF_NormalWdmaQueueBuff       = DRV_VIF_NormalWdmaQueueBuff,
    .DRV_VIF_StaWdmaQueueBuff          = DRV_VIF_StaWdmaQueueBuff,
    .DRV_VIF_MultiPushSet              = DRV_VIF_MultiPushSet,
    .DRV_VIF_GetAiPathCfg              = DRV_VIF_GetAiPathCfg,
    .DRV_VIF_SaclerDownSet             = DRV_VIF_SaclerDownSet,
    .DRV_VIF_Log12to8Set               = DRV_VIF_Log12to8Set,
    .DRV_VIF_SetStaRegUpdateMode       = DRV_VIF_SetStaRegUpdateMode,
    .DRV_VIF_StaSetUpdate              = DRV_VIF_StaSetUpdate,
    .DRV_VIF_ObcParamSet               = DRV_VIF_ObcParamSet,
};
