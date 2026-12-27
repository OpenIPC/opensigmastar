#ifndef _MI_VENC_DRVCFG_H_
#define _MI_VENC_DRVCFG_H_

typedef struct HAL_JPE_DEFS_EncParams_s HAL_JPE_DEFS_EncParams_t;
typedef struct HAL_VENC_COMMON_IntraRefresh_s HAL_VENC_COMMON_IntraRefresh_t;
typedef struct HAL_VENC_COMMON_RcParam_s HAL_VENC_COMMON_RcParam_t;
typedef struct MI_VENC_IMPL_Scalinglist_s MHAL_VENC_IMPL_Scalinglist_t;
typedef struct MI_VENC_DRVCFG_DevConfig_s MI_VENC_DRVCFG_DevConfig_t;
typedef struct MI_VENC_DRVCFG_HalDevCb_s MI_VENC_DRVCFG_HalDevCb_t;
typedef struct MI_VENC_DRVCFG_SetBindNextInst_s MI_VENC_DRVCFG_SetBindNextInst_t;
typedef struct MI_VENC_DeBreathCfg_s MI_VENC_DeBreathCfg_t;
typedef struct MI_VENC_IMPL_AddOutBuf_s MI_VENC_IMPL_AddOutBuf_t;
typedef struct MI_VENC_IMPL_Buffer_s MI_VENC_IMPL_Buffer_t;
typedef struct MI_VENC_IMPL_CheckStatus_s MI_VENC_IMPL_CheckStatus_t;
typedef struct MI_VENC_IMPL_CustMap_s MI_VENC_IMPL_CustMap_t;
typedef struct MI_VENC_IMPL_DumpBuffer_s MI_VENC_IMPL_DumpBuffer_t;
typedef struct MI_VENC_IMPL_EncResult_s MI_VENC_IMPL_EncResult_t;
typedef struct MI_VENC_IMPL_FrameCfg_s MI_VENC_IMPL_FrameCfg_t;
typedef struct MI_VENC_IMPL_InOutBuf_s MI_VENC_IMPL_InOutBuf_t;
typedef struct MI_VENC_IMPL_InternalBuf_s MI_VENC_IMPL_InternalBuf_t;
typedef struct MI_VENC_IMPL_NextFrameAttr_s MI_VENC_IMPL_NextFrameAttr_t;
typedef struct MI_VENC_IMPL_ParamSplit_s MI_VENC_IMPL_ParamSplit_t;
typedef struct MI_VENC_IMPL_Reset_s MI_VENC_IMPL_Reset_t;
typedef struct MI_VENC_IMPL_ResolutionSpec_s MI_VENC_IMPL_ResolutionSpec_t;
typedef struct MI_VENC_IMPL_Status_s MI_VENC_IMPL_Status_t;
typedef struct MI_VENC_IMPL_UserData_s MI_VENC_IMPL_UserData_t;
typedef struct MI_VENC_ParamRef_s MI_VENC_ParamRef_t;
typedef struct MI_VENC_Rect_s MI_VENC_Rect_t;

#include "hal_vcodec_common.h"
#include "mhal_common.h"
#include "mhve_def.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_internal.h"

struct MI_VENC_DRVCFG_SetBindNextInst_s
{
    MHAL_VENC_INST_HANDLE phNextInst;
    MI_VENC_IMPL_InputMode_e eMiVencImplInputMod;
};

typedef struct MI_VENC_DRVCFG_SetBindNextInst_s MI_VENC_DRVCFG_SetBindNextInst_t;

struct MI_VENC_DRVCFG_DevConfig_s
{
    MS_U32 u32MhalDevId;
    MS_U64 u64BaseAddr;
    void (*IsrCB)(int, MI_VENC_IMPL_Status_t *);
    void *pMmaHandle;
    MS_S32 (*AllocMma)(void *, MS_U32, MS_U8 *, MS_U8 *, MS_U32, MS_PHYADDR *);
    MS_S32 (*FreeMma)(void *, MS_U32, MS_PHYADDR);
    void *(*Map)(MS_PHYADDR, MS_U32, MS_BOOL);
    void (*Unmap)(void *);
    MS_S32 (*Flush)(void *, MS_U32);
    MS_S32 (*GetMMaHeapName)(MS_U8 *, MS_U32, MS_U32);
    MS_S32 (*SetMiuProtectMMa)(MS_U8 *, MS_U32 *, MS_U32, MS_BOOL);
};

typedef struct MI_VENC_DRVCFG_DevConfig_s MI_VENC_DRVCFG_DevConfig_t;

struct MI_VENC_DRVCFG_HalDevCb_s
{
    MS_S32 (*CreateDevice)(MS_U32, MHAL_VENC_DEV_HANDLE *);
    MS_S32 (*DestroyDevice)(MHAL_VENC_DEV_HANDLE);
    MS_S32 (*Suspend)(MHAL_VENC_DEV_HANDLE);
    MS_S32 (*Resume)(MHAL_VENC_DEV_HANDLE);
    MS_S32 (*CreateInstance)(MHAL_VENC_DEV_HANDLE, MHAL_VENC_INST_HANDLE *, MI_VENC_IMPL_Dev_e, MI_U32);
    MS_S32 (*DestroyInstance)(MHAL_VENC_INST_HANDLE);
    MS_S32 (*EncodeOneFrame)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InOutBuf_t *);
    MS_S32 (*EncodeDone)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_EncResult_t *);
    MS_S32 (*EncodeCancel)(MHAL_VENC_INST_HANDLE);
    MS_S32 (*EncodeAddOutBuff)(MHAL_VENC_DEV_HANDLE, MI_VENC_IMPL_AddOutBuf_t *);
    MS_S32 (*CheckInstanceStatus)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_CheckStatus_t *);
    MS_S32 (*BarrierOneFrame)(MHAL_VENC_INST_HANDLE);
    MS_S32 (*ReleaseFrame)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_Buffer_t *);
    MS_S32 (*ResumeBspWritePtr)(MHAL_VENC_INST_HANDLE, MI_U64);
    MS_S32 (*QueryBufSize)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InternalBuf_t *);
    MS_S32 (*SetDevMmaCb)(MS_U32, MI_VENC_DRVCFG_DevConfig_t *);
    MS_S32 (*SetRgnSize)(MS_U32, MS_U32);
    MS_S32 (*SetDevIsrCb)(MHAL_VENC_DEV_HANDLE, void *);
    MS_S32 (*SetDevClk)(MS_U32, MS_U32, MS_U32);
    MS_S32 (*ForcePower)(MHAL_VENC_DEV_HANDLE, MI_U8);
    MS_S32 (*GetDevHwResSpec)(MI_VENC_IMPL_ResolutionSpec_t *);
    MS_S32 (*GetDevCmdqBufLen)(MS_U32 *);
    MS_S32 (*StreamOn)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InternalBuf_t *);
    MS_S32 (*StreamOff)(MHAL_VENC_INST_HANDLE);
    MS_S32 (*GetEncTask)(MHAL_VENC_INST_HANDLE, void *);
    MS_S32 (*GetRgnBufAddr)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_Buffer_t *);
    MS_S32 (*SetResolution)(MHAL_VENC_INST_HANDLE, MI_U32, MI_U32, MI_SYS_PixelFormat_e);
    MS_S32 (*SetProfile)(MHAL_VENC_INST_HANDLE, MS_U32);
    MS_S32 (*SetCrop)(MHAL_VENC_INST_HANDLE, MI_VENC_Rect_t *);
    MS_S32 (*SetTrans)(MHAL_VENC_INST_HANDLE, MS_S32, MS_S32);
    MS_S32 (*SetDblk)(MHAL_VENC_INST_HANDLE, void *);
    MS_S32 (*SetVui)(MHAL_VENC_INST_HANDLE, void *);
    MS_S32 (*SetParamRef)(MHAL_VENC_INST_HANDLE, MI_VENC_ParamRef_t *);
    MS_S32 (*SetSplitCtl)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_ParamSplit_t *);
    MI_S32 (*SetVencParamRc)(MHAL_VENC_INST_HANDLE, HAL_VENC_COMMON_RcParam_t *);
    MI_S32 (*SetParamRcAdvance)(MHAL_VENC_INST_HANDLE, HAL_VENC_COMMON_RcParam_t *);
    MS_S32 (*SetInputMode)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InputMode_e);
    MS_S32 (*SetRealTimeFps)(MHAL_VENC_INST_HANDLE, MI_U32);
    MI_S32 (*SetRecRefRing)(MHAL_VENC_INST_HANDLE, MI_BOOL);
    MS_S32 (*SetIntraRefresh)(MHAL_VENC_INST_HANDLE, HAL_VENC_COMMON_IntraRefresh_t *);
    MS_S32 (*SetFrameConfig)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_FrameCfg_t *);
    MS_S32 (*SetRoiCfg)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_RoiMode_e, void *);
    MS_S32 (*SetCustomerMapBuffer)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_CustMap_t);
    MS_S32 (*SetInputCompressMode)(MHAL_VENC_INST_HANDLE, MI_SYS_CompressMode_e);
    MI_S32 (*SetUserData)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_UserData_t *);
    MI_S32 (*SetBindNextInst)(MHAL_VENC_INST_HANDLE, MS_BOOL, MHAL_VENC_INST_HANDLE);
    MI_S32 (*SetBindNextInst2)(MHAL_VENC_INST_HANDLE, MS_BOOL, MI_VENC_DRVCFG_SetBindNextInst_t *);
    MS_S32 (*SetParamDeflicker)(MHAL_VENC_INST_HANDLE, MI_VENC_DeBreathCfg_t *);
    MS_S32 (*GetResolution)(MHAL_VENC_INST_HANDLE, MI_U32 *, MI_U32 *);
    MS_S32 (*GetNextFrameAttr)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_NextFrameAttr_t *);
    MS_S32 (*SetDevMaxRes)(MS_U32, MI_VENC_IMPL_Dev_e, MS_U32, MS_U32);
    MS_S32 (*DevPreReset)(MHAL_VENC_DEV_HANDLE, MI_VENC_IMPL_PreResetResult_e *);
    MS_S32 (*DevReset)(MHAL_VENC_DEV_HANDLE, MI_VENC_IMPL_Reset_t *);
    MS_S32 (*SetParamDumpBuffer)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_DumpBuffer_t *);
    MS_S32 (*SetParamScalinglist)(MHAL_VENC_INST_HANDLE, MHAL_VENC_IMPL_Scalinglist_t *);
    MS_S32 (*SetHskMode)(MS_U32, uint8);
    MS_S32 (*SetCompRatio)(MHAL_VENC_INST_HANDLE, MI_U32, MI_U32);
    MI_S32 (*SetIfbc)(MHAL_VENC_INST_HANDLE, MS_U8, MS_U32);
    MS_S32 (*GetHalDefaultParams)(MHAL_VENC_INST_HANDLE, void *, E_VENC_HalDefaultParamType_e);
    MI_S32 (*SetJpeParamRc)(MHAL_VENC_INST_HANDLE, HAL_JPE_DEFS_EncParams_t *);
    MI_S32 (*SetRestartInterval)(MHAL_VENC_INST_HANDLE, HAL_JPE_DEFS_EncParams_t *);
    MI_S32 (*GetDevMaxSramSize)(MS_U32, MI_U32 *);
};

typedef struct MI_VENC_DRVCFG_HalDevCb_s MI_VENC_DRVCFG_HalDevCb_t;

MI_S32 MI_VENC_DRVCFG_MhalVencEncDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncRet);

MI_S32 MI_VENC_DRVCFG_MhalVencEncodeAddOutBuff(MI_VENC_DEV VeDev, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf);

MI_S32 MI_VENC_DRVCFG_MhalVencEncodeCancel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void *MI_VENC_DRVCFG_GetMiDeviceConfigHandle(mi_venc_DevId_e eDevId);

void *MI_VENC_DRVCFG_GetHalDevCb(mi_venc_DevId_e eDevId);

MS_S32 MI_VENC_DRVCFG_DriverProbe(void);

MS_S32 MI_VENC_DRVCFG_DriverRemove(void);

MS_S32 MI_VENC_DRVCFG_JpeDriverProbe(void);

MS_S32 MI_VENC_DRVCFG_JpeDriverRemove(void);

MS_S32 MI_VENC_DRVCFG_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size);

void MI_VENC_DRVCFG_ModParamInit(void);

#endif
