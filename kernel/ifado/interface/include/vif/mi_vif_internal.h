#ifndef _INTERFACE_INCLUDE_VIF_MI_VIF_INTERNAL_H_
#define _INTERFACE_INCLUDE_VIF_MI_VIF_INTERNAL_H_

#include "../../../impl/vif/drv/pub/drv_vif_internal.h"
#include "../../../impl/vif/drv/pub/drv_wdma_isrcb.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"

struct MI_VIF_INTL_MetaData_s
{
    CamOsMutex_t stMutex;
    MI_BOOL bSnrShutterGainValid;
    MI_U32 u32SnrShutter;
    MI_U32 u32SnrGain;
};

typedef struct MI_VIF_INTL_MetaData_s MI_VIF_INTL_MetaData_t;

struct mi_vif_internal_apis_s
{
    MI_BOOL (*mi_vif_InputMask)(MI_U32, MI_BOOL);
    MI_BOOL (*mi_vif_GetInputMask)(MI_U32, MI_BOOL *);
    MI_BOOL (*mi_vif_InputMaskRealtime)(MI_U8, MI_BOOL);
    void (*mi_vif_FrameEndNotify)(void *);
    void (*mi_vif_KeepUserSensorShutterGain)(MI_U32, MI_VIF_ShutterGainParams_t *);
    MI_BOOL (*mi_vif_GetUserSensorShutterGain)(MI_U32, MI_VIF_INTL_MetaData_t *);
    MI_S32 (*DRV_VIF_SwitchRealtimeVifCh)(MI_U32, void *, MI_U32, MI_U32);
    MI_S32 (*mi_vif_GetRealtimeWorkCh)(MI_U32 *, MI_BOOL);
    ISPSCL_ISRCB_Handle (*ISPSCL_ISRCB_RegisterCallback)(u32, ISPSCL_ISRCB_ID_e, ISPSCL_ISRCB_fp, void *, void *);
    void (*ISPSCL_ISRCB_UnRegisterCallback)(ISPSCL_ISRCB_Handle);
    MI_S32 (*DRV_VIF_Group2DevId)(MI_U8, MI_U8 *);
    MI_S32 (*DRV_VIF_Dev2ChnId)(MI_U8, MI_U8 *);
    MI_U64 (*DRV_VIF_GetSensorFrmCnt64)(MI_U32);
    MI_S32 (*DRV_VIF_GetDevIDByPipeID)(MI_U32, MI_U32 *);
    MI_U32 (*DRV_VIF_COMMON_ChnId2DevId)(MI_U32);
    MI_S32 (*DRV_VIF_COMMON_InputMaskFrameSync)(MI_U32, MI_U32, VIF_InputMaskClient_e);
    MI_U8 (*DRV_VIF_COMMON_TriggerMaskChange)(MI_U32);
    MI_S32 (*DRV_VIF_COMMON_InputMask)(MI_U32, MI_U32, VIF_InputMaskClient_e);
    MI_S32 (*DRV_VIF_COMMON_GetInputMask)(MI_U32);
    MI_S32 (*DRV_VIF_Dev2GroupId)(MI_U32, MI_U32 *);
};

typedef struct mi_vif_internal_apis_s mi_vif_internal_apis_t;

extern mi_vif_internal_apis_t g_mi_vif_internal_apis;

#endif
