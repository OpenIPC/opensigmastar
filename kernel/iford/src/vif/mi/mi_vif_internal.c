#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"
#include "vif/mi_vif_internal.h"
#include "../drv/pub/drv_vif_api.h"
#include "../drv/pub/drv_vif_internal.h"
#include "../drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

MI_VIF_INTL_MetaData_t *g_pVifInternalMetaDataPtr;

MI_BOOL mi_vif_InputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask)
{
    return TRUE;
}

u64 DRV_VIF_GetSensorFrmCnt64(u32 u32Pipe)
{
    return gp_stVifModRes->stDrvRes.stDrvOutputRes[u32Pipe].u32EventCnt[E_VIF_FRAME_EVENT_WDMA_DONE];
}

MI_BOOL mi_vif_InputMask(MI_U32 u32VifDevId, MI_BOOL bMask)
{
    return DRV_VIF_StreamOnOff(u32VifDevId, !bMask, TRUE) == 0;
}

MI_BOOL mi_vif_GetInputMask(MI_U32 u32VifDevId, MI_BOOL *pbMask)
{
    return DRV_VIF_GetStreamStatus(u32VifDevId, pbMask) != 0;
}

void mi_vif_KeepUserSensorShutterGain(MI_U32 vChn, MI_VIF_ShutterGainParams_t *pParam)
{
    if (!pParam || !g_pVifInternalMetaDataPtr)
    {
        return;
    }

    CamOsPrintf("\001" "6" "%s shutter:%d,gain:%d\n", __FUNCTION__, pParam->u32ShutterTimeUs, pParam->u32AeGain);
    CamOsMutexLock(&g_pVifInternalMetaDataPtr->stMutex);
    g_pVifInternalMetaDataPtr->bSnrShutterGainValid = TRUE;
    g_pVifInternalMetaDataPtr->u32SnrShutter = pParam->u32ShutterTimeUs;
    g_pVifInternalMetaDataPtr->u32SnrGain = pParam->u32AeGain;
    CamOsMutexUnlock(&g_pVifInternalMetaDataPtr->stMutex);
}

MI_BOOL mi_vif_GetUserSensorShutterGain(MI_U32 vChn, MI_VIF_INTL_MetaData_t *pParam)
{
    MI_BOOL bValid;

    if (!pParam || !g_pVifInternalMetaDataPtr)
    {
        return FALSE;
    }

    CamOsMutexLock(&g_pVifInternalMetaDataPtr->stMutex);
    bValid = g_pVifInternalMetaDataPtr->bSnrShutterGainValid;
    if (bValid == TRUE)
    {
        g_pVifInternalMetaDataPtr->bSnrShutterGainValid = FALSE;
        pParam->u32SnrShutter = g_pVifInternalMetaDataPtr->u32SnrShutter;
        pParam->u32SnrGain = g_pVifInternalMetaDataPtr->u32SnrGain;
    }
    CamOsMutexUnlock(&g_pVifInternalMetaDataPtr->stMutex);

    return bValid;
}

MI_S32 mi_vif_GetRealtimeWorkCh(u32 *u32VifCh, MI_BOOL bNext)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;
    MI_U32 u32Mask;
    MI_U32 u32Ch;

    if (pstModRes && CamOsAtomicRead(&pstModRes->u32RealtimeBindCnt) > 1)
    {
        DRV_VIF_GetRealtimeWorkCh(u32VifCh);
        if (bNext)
        {
            u32Mask = pstModRes->u32DevMultiMask & ~(1 << *u32VifCh);
            u32Ch = 0;
            while (u32Mask >>= 1)
            {
                u32Ch++;
            }
            *u32VifCh = u32Ch;
        }
    }

    return MI_SUCCESS;
}

mi_vif_internal_apis_t g_mi_vif_internal_apis = {
    .mi_vif_InputMask = mi_vif_InputMask,
    .mi_vif_GetInputMask = mi_vif_GetInputMask,
    .mi_vif_InputMaskRealtime = mi_vif_InputMaskRealtime,
    .mi_vif_KeepUserSensorShutterGain = mi_vif_KeepUserSensorShutterGain,
    .mi_vif_GetUserSensorShutterGain = mi_vif_GetUserSensorShutterGain,
    .DRV_VIF_SwitchRealtimeVifCh = DRV_VIF_SwitchRealtimeVifCh,
    .mi_vif_GetRealtimeWorkCh = mi_vif_GetRealtimeWorkCh,
    .ISPSCL_ISRCB_RegisterCallback = ISPSCL_ISRCB_RegisterCallback,
    .ISPSCL_ISRCB_UnRegisterCallback = ISPSCL_ISRCB_UnRegisterCallback,
    .DRV_VIF_Group2DevId = DRV_VIF_Group2DevId,
    .DRV_VIF_Dev2ChnId = DRV_VIF_Dev2ChnId,
    .DRV_VIF_GetSensorFrmCnt64 = DRV_VIF_GetSensorFrmCnt64,
    .DRV_VIF_GetDevIDByPipeID = DRV_VIF_GetDevIDByPipeID,
    .DRV_VIF_COMMON_ChnId2DevId = DRV_VIF_COMMON_ChnId2DevId,
    .DRV_VIF_COMMON_InputMaskFrameSync = DRV_VIF_COMMON_InputMaskFrameSync,
    .DRV_VIF_COMMON_TriggerMaskChange = DRV_VIF_COMMON_TriggerMaskChange,
    .DRV_VIF_COMMON_InputMask = DRV_VIF_COMMON_InputMask,
    .DRV_VIF_Dev2GroupId = DRV_VIF_Dev2GroupId,
};
