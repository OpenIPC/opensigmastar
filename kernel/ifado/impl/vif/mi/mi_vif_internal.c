#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../interface/include/vif/mi_vif_internal.h"
#include "../drv/pub/drv_vif_api.h"
#include "../drv/pub/drv_vif_internal.h"
#include "../drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

MI_BOOL mi_vif_InputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask)
{
    return TRUE;
}

MI_U64 DRV_VIF_GetSensorFrmCnt64(MI_U32 u32Pipe)
{
    return gp_stVifModRes->stDrvRes.stDrvOutputRes[u32Pipe].u32EventCnt[E_VIF_FRAME_EVENT_WDMA_DONE];
}

MI_BOOL mi_vif_InputMask(MI_U32 u32VifDevId, MI_BOOL bMask)
{
    return DRV_VIF_VirtStreamOnOff(u32VifDevId, !bMask, TRUE) == 0;
}

MI_BOOL mi_vif_GetInputMask(MI_U32 u32VifDevId, MI_BOOL *pbMask)
{
    return DRV_VIF_VirtGetStreamStatus(u32VifDevId, pbMask) != 0;
}

MI_BOOL mi_vif_GetUserSensorShutterGain(MI_U32 vChn, MI_VIF_INTL_MetaData_t *pParam)
{
    MI_VIF_IMPL_UserSnrShutterGain_t *pstShutterGain;
    MI_BOOL bValid;

    if (!pParam || !gp_stVifModRes)
    {
        return FALSE;
    }

    pstShutterGain = &gp_stVifModRes->stUserSnrShutterGain;
    CamOsMutexLock(&pstShutterGain->stMutex);
    bValid = pstShutterGain->bValid;
    if (bValid == TRUE)
    {
        pstShutterGain->bValid = FALSE;
        pParam->u32SnrShutter = pstShutterGain->stShutterGain.u32ShutterTimeUs;
        pParam->u32SnrGain = pstShutterGain->stShutterGain.u32AeGain;
    }
    CamOsMutexUnlock(&pstShutterGain->stMutex);

    return bValid;
}

mi_vif_internal_apis_t g_mi_vif_internal_apis = {
    .mi_vif_InputMask = mi_vif_InputMask,
    .mi_vif_GetInputMask = mi_vif_GetInputMask,
    .mi_vif_InputMaskRealtime = mi_vif_InputMaskRealtime,
    .mi_vif_GetUserSensorShutterGain = mi_vif_GetUserSensorShutterGain,
    .DRV_VIF_SwitchRealtimeVifCh = DRV_VIF_SwitchRealtimeVifCh,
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
