#ifndef _MI_VIF_INTERNAL_H_
#define _MI_VIF_INTERNAL_H_

typedef struct MI_VIF_ShutterGainParams_s MI_VIF_ShutterGainParams_t;
typedef struct mi_vif_InternalApis_s mi_vif_InternalApis_t;
typedef struct mi_vif_InternalMetaData_s mi_vif_InternalMetaData_t;

#include "cam_os_wrapper.h"
#include "drv_types.h"
#include "drv_vif_datatype.h"
#include "drv_vif_internal.h"
#include "drv_wdma_isrcb.h"
#include "hal_vif_ai_datatype.h"
#include "hal_vif_sta_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"

struct mi_vif_InternalMetaData_s
{
    CamOsMutex_t stMutex;
    MI_BOOL bSnrShutterGainValid;
    MI_U32 u32SnrShutter;
    MI_U32 u32SnrGain;
};

typedef struct mi_vif_InternalMetaData_s mi_vif_InternalMetaData_t;

typedef void (*VIF_ISP_ISRCB_FP)(void *, void *);

struct mi_vif_InternalApis_s
{
    MI_BOOL (*mi_vif_InputMask)(MI_U32, MI_BOOL);
    MI_BOOL (*mi_vif_GetInputMask)(MI_U32, MI_BOOL *);
    MI_BOOL (*mi_vif_InputMaskRealtime)(MI_U8, MI_BOOL);
    void (*mi_vif_FrameEndNotify)(void *);
    void (*mi_vif_KeepUserSensorShutterGain)(MI_U32, MI_VIF_ShutterGainParams_t *);
    MI_S32 (*mi_vif_IspSetExceptPixelFormat)(u8, MI_SYS_PixelFormat_e);
    MI_BOOL (*mi_vif_GetUserSensorShutterGain)(MI_U32, mi_vif_InternalMetaData_t *);
    MI_S32 (*DRV_VIF_SwitchRealtimeVifCh)(MI_U32, void *, MI_U32, MI_U32, MI_U32);
    MI_S32 (*mi_vif_GetRealtimeWorkCh)(MI_U32 *, MI_BOOL);
    ISPSCL_ISRCB_HND (*ISPSCL_ISRCB_RegisterCallback)(u32, VifIspSclIsrCbId_e, IISPSCL_ISRCB_FP, void *, void *);
    void (*ISPSCL_ISRCB_UnRegisterCallback)(ISPSCL_ISRCB_HND);
    MI_S32 (*DRV_VIF_Group2DevId)(MI_U8, MI_U8 *);
    MI_S32 (*DRV_VIF_Dev2ChnId)(MI_U8, MI_U8 *);
    MI_U64 (*DRV_VIF_GetSensorFrmCnt64)(MI_U32);
    MI_S32 (*DRV_VIF_GetDevIDByPipeID)(MI_U32, MI_U32 *);
    MI_U32 (*DRV_VIF_COMMON_ChnId2DevId)(MI_U32);
    MI_S32 (*DRV_VIF_COMMON_InputMaskFrameSync)(MI_U32, MI_U32, VifInputMaskClient_e);
    MI_U8 (*DRV_VIF_COMMON_TriggerMaskChange)(MI_U32);
    MI_S32 (*DRV_VIF_COMMON_InputMask)(MI_U32, MI_U32, VifInputMaskClient_e);
    MI_S32 (*DRV_VIF_COMMON_GetInputMask)(MI_U32);
    MI_S32 (*DRV_VIF_Dev2GroupId)(MI_U32, MI_U32 *);
    void (*DRV_VIF_LineCntHitNotify)(void *, void *);
    void (*DRV_VIF_ISP_RegisterCallback)(u32, u32, VIF_ISP_ISRCB_FP);
    void (*DRV_VIF_ISP_UnRegisterCallback)(u32, u32);
    MI_S32 (*DRV_VIF_IqParamSet)(MI_U8, VIF_IqCfg_t *);
    MI_S32 (*DRV_VIF_NormalWdmaCfg)(MI_U16, MI_U16, MI_U16, VIF_DATAPRECISION);
    MI_S32 (*DRV_VIF_NormalWdmaQueueBuff)(MI_U16, MI_U64, MI_U16);
    MI_S32 (*DRV_VIF_StaWdmaQueueBuff)(MI_U8, MI_U8, MI_U64, MI_U64, MI_U32, MI_U32);
    MI_S32 (*DRV_VIF_MultiPushSet)(VIF_MultiPush_t);
    MI_S32 (*DRV_VIF_GetAiPathCfg)(DRV_VIF_AiCfgDesc_t, DRV_VIF_AiPathCfg_t *);
    void (*DRV_VIF_SaclerDownSet)(MI_U16, scalercfg_t *);
    void (*DRV_VIF_Log12to8Set)(MI_U16, log12to8cfg_t *);
    void (*DRV_VIF_SetStaRegUpdateMode)(VIF_StaUpdateCfg_t *);
    MI_S32 (*DRV_VIF_StaSetUpdate)(void *);
    MI_S32 (*DRV_VIF_ObcParamSet)(u32, VifAeObcGain_t *, VifAfObcGain_t *);
};

typedef struct mi_vif_InternalApis_s mi_vif_InternalApis_t;

extern mi_vif_InternalApis_t g_miVifInternalApis;

MI_BOOL mi_vif_InputMask(MI_U32 u32VifDevId, MI_BOOL bMask);

MI_BOOL mi_vif_GetInputMask(MI_U32 u32VifDevId, MI_BOOL *pbMask);

MI_BOOL mi_vif_InputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask);

void mi_vif_KeepUserSensorShutterGain(MI_U32 vChn, MI_VIF_ShutterGainParams_t *pParam);

MI_BOOL mi_vif_GetUserSensorShutterGain(MI_U32 vChn, mi_vif_InternalMetaData_t *pParam);

u64 DRV_VIF_GetSensorFrmCnt64(u32 vifChnId);

MI_S32 mi_vif_GetRealtimeWorkCh(u32 *u32VifCh, MI_BOOL bNext);

MI_S32 mi_vif_IspSetExceptPixelFormat(u8 u8VifDevId, MI_SYS_PixelFormat_e format);

void mi_vif_IspRegisterCallback(u32 type, u32 id, VIF_ISP_ISRCB_FP cb);

void mi_vif_IspUnRegisterCallback(u32 type, u32 id);

void mi_vif_IspCallbackProc(u32 VifChId);

#endif
