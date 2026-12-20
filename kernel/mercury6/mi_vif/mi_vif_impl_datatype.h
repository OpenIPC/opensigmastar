#ifndef _MI_VIF_IMPL_DATATYPE_H_
#define _MI_VIF_IMPL_DATATYPE_H_

#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_vif_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vif_datatype.h"
#include "mi_vif_impl.h"

struct MI_VIF_IMPL_MutexInfo_s
{
    const MI_U8 *s8DownFunction;
    MI_U32 u32DownLine;
    MI_U64 u64DownTime;
    const MI_U8 *s8UpFunction;
    MI_U32 u32UpLine;
    MI_U64 u64UpTime;
};

typedef struct MI_VIF_IMPL_MutexInfo_s MI_VIF_IMPL_MutexInfo_t;

struct MI_VIF_IMPL_PortDbgInfo_s
{
    MI_U32 u32FrameCntpers;
    MI_U64 u64PerFramePts;
    MI_U64 u64DoneFramePts;
    MI_U8 u8PortFps;
    MI_U8 u8FloatFps;
    MI_U32 u32GetFailCount;
    MI_U32 u32FinishCnt;
    MI_U32 u32DumpCnt;
    MI_S8 s8DumpPath[128];
    MI_BOOL bEraseBuffer;
    MI_U8 u8FpsTh;
    MI_U8 u8FpsFloatTh;
    MI_U64 u64LastPts;
    MI_U64 u64PtsIntervalMaxUs;
    MI_U64 u64PtsIntervalMinUs;
};

typedef struct MI_VIF_IMPL_PortDbgInfo_s MI_VIF_IMPL_PortDbgInfo_t;

struct MI_VIF_IMPL_PortRes_s
{
    MI_U8 u8PortId;
    MI_BOOL bEnable;
    MI_VIF_OutputPortAttr_t stOutputPortAttr;
    MI_VIF_OutputPortAttr_t stOrgOutputPortAttr;
    MHal_VIF_PortCfg_t stMhalPortCfg;
    MHalPixelFormat_e eMhalPixFormat;
    MHalDataPrecision_e eMhalDataPrec;
    MI_U64 u64MetaInfo;
    CamOsAtomic_t stAtomTask;
    MI_U16 u16InitAtom;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_U32 u32QueryFrameNum;
    MI_BOOL bFrc;
    MI_U32 u32OutputExtHeight;
    MI_VIF_IMPL_PortDbgInfo_t stPortDbgInfo;
    MI_U64 u64Addr0Cnt;
    MI_SYS_PixelFormat_e eUserPixel;
};

typedef struct MI_VIF_IMPL_PortRes_s MI_VIF_IMPL_PortRes_t;

struct MI_VIF_IMPL_DevRes_s
{
    MI_VIF_IMPL_CallBackList_t stCallBackList[3];
    MI_VIF_DEV u8DevId;
    MI_BOOL bEnable;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_VIF_DevAttr_t stDevAttr;
    MHal_VIF_DevCfg_t stMhalDevAttr;
    MI_VIF_IMPL_PortRes_t stPortRes[2];
    CamOsRwsem_t stDevMutex;
    MI_VIF_IMPL_MutexInfo_t stDevMutexInfo[4];
    MI_U32 u32PipeId;
    MI_U8 u8NeedUsePipeId;
    MI_BOOL bNeedVifUnmask;
    MI_U32 u32PlaneId;
    CamOsTimer_t vif_fake_isr;
    MI_BOOL bUseTimer;
    MI_U32 u32ISRNum;
    MI_U32 u32EnqRunCnt;
    MI_U32 u32AsyncOutPutTaskCnt;
    MI_U32 u32EnqueCnt;
    MI_U32 u32BarrierCnt;
    MI_U32 u32CheckCnt;
    MI_U32 u32DequeCnt;
    MI_U32 u32AsyncLastIsrNum;
    MI_U32 u32MainDevId;
    MI_U32 u32RewindCnt;
    MI_U32 u32DropTaskCnt;
    MI_U8 u8CoreId;
};

typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;

struct MI_VIF_IMPL_PipeAttr_s
{
    MI_U8 u8VifDevId;
    MI_BOOL bUsed;
    MHal_VIF_PipeCfg_t stPipecfg;
    MI_U32 u32Priority;
    MHal_VIF_PortCfg_t stPipePortCfg[2];
    MI_U8 u8CoreId;
};

typedef struct MI_VIF_IMPL_PipeAttr_s MI_VIF_IMPL_PipeAttr_t;

struct MI_VIF_IMPL_GroupRes_s
{
    MI_U8 u8GroupId;
    MI_BOOL bCreate;
    MI_BOOL bEnable;
    MI_VIF_IMPL_DevRes_t stDevRes[4];
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_VIF_SNRPad_e eBindSnrPadId;
    MI_U32 u32GroupMapCnt;
};

typedef struct MI_VIF_IMPL_GroupRes_s MI_VIF_IMPL_GroupRes_t;

struct MI_VIF_IMPL_ModRes_s
{
    MI_U8 u8InitCnt;
    MI_VIF_IMPL_GroupRes_t stGroupRes[4];
    MI_VIF_IMPL_PipeAttr_t stPipeAttr[8];
    CamOsMutex_t stMutex;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_BOOL bAllPipeNeedUnmaskTogether;
    MI_U16 u16NeedVifResetCnt;
    MI_U32 u32RestVifDev;
};

typedef struct MI_VIF_IMPL_ModRes_s MI_VIF_IMPL_ModRes_t;

#endif
