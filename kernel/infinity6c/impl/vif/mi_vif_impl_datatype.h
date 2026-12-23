#ifndef _IMPL_VIF_MI_VIF_IMPL_DATATYPE_H_
#define _IMPL_VIF_MI_VIF_IMPL_DATATYPE_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/vif/mhal_vif_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include <linux/types.h>

typedef enum
{
    E_MI_VIF_IMPL_PIPETYPE_MAIN = 0,
    E_MI_VIF_IMPL_PIPETYPE_HDR = 1,
    E_MI_VIF_IMPL_PIPETYPE_MAX = 2,
} MI_VIF_IMPL_PipeType_e;

struct MI_VIF_IMPL_BufferInfo_s
{
    struct CamOsListHead_t stBufferListNode;
    MI_PHY phyAddr[2];
    MI_BOOL bSkipFrame;
    MI_BOOL bFifoFulldrop;
    MI_BOOL bFramedone;
    MI_U64 u64SaveFinishNum;
};

typedef struct MI_VIF_IMPL_BufferInfo_s MI_VIF_IMPL_BufferInfo_t;

struct MI_VIF_IMPL_DropFrame_s
{
    MI_PHY phyAddr;
    MI_BOOL bStatus;
};

typedef struct MI_VIF_IMPL_DropFrame_s MI_VIF_IMPL_DropFrame_t;

struct MI_VIF_IMPL_CallBackList_s
{
    struct CamOsListHead_t stCBListHead;
    CamOsSpinlock_t stCBSpinLock;
};

typedef struct MI_VIF_IMPL_CallBackList_s MI_VIF_IMPL_CallBackList_t;

struct MI_VIF_IMPL_InternalCallBackParam_s
{
    MI_VIF_CallBackParam_t stCallBackParam;
    struct CamOsListHead_t stCallBackList;
};

typedef struct MI_VIF_IMPL_InternalCallBackParam_s MI_VIF_IMPL_InternalCallBackParam_t;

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
    MI_U16 u16PortFps;
    MI_U16 u16FloatFps;
    MI_U32 u32GetFailCount;
    MI_U32 u32FinishCnt;
    MI_U32 u32DumpCnt;
    MI_S8 s8DumpPath[128];
    MI_BOOL bEraseBuffer;
    MI_U16 u16FpsTh;
    MI_U16 u16FpsFloatTh;
    MI_U64 u64LastPts;
    MI_U64 u64PtsIntervalMaxUs;
    MI_U64 u64PtsIntervalMinUs;
    MI_U32 u32EnqFailCount;
    MI_U32 u32ChangeBufCnt;
    MI_BOOL bOnlyDumpDropFrame;
    MHal_VIF_FrameInfo_t stForceMhalFrameInfo;
};

typedef struct MI_VIF_IMPL_PortDbgInfo_s MI_VIF_IMPL_PortDbgInfo_t;

struct MI_VIF_IMPL_CommonBuffInfo_s
{
    MI_SYS_PixelFormat_e eBuffPixel;
    MI_SYS_CompressMode_e eCompressMode;
    MHalCrcMode_e eCrcMode;
    MI_U16 u16BuffWidth;
    MI_U16 u16BuffHeight;
    MI_U32 u32BufferSize;
    MI_U16 u16BuffStride[3];
    MI_PHY phyAddr[3];
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
};

typedef struct MI_VIF_IMPL_CommonBuffInfo_s MI_VIF_IMPL_CommonBuffInfo_t;

struct MI_VIF_IMPL_PortRes_s
{
    MI_U8 u8PortId;
    MI_BOOL bEnable;
    MI_VIF_OutputPortAttr_t stOutputPortAttr;
    MI_VIF_OutputPortAttr_t stOrgOutputPortAttr;
    MHal_VIF_FrameInfo_t stMhalFrameInfoSave;
    MI_VIF_IMPL_CommonBuffInfo_t stOutputBufferInfo;
    MHalPixelFormat_e eMhalPixFormat;
    MHalDataPrecision_e eMhalDataPrec;
    MI_U64 u64MetaInfo;
    CamOsAtomic_t stAtomTask;
    MI_U16 u16InitAtom;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_BOOL bFrc;
    MI_U32 u32OutputExtHeight;
    MI_VIF_IMPL_PortDbgInfo_t stPortDbgInfo;
    MI_U64 u64Addr0Cnt;
    MI_SYS_PixelFormat_e eUserPixel;
    struct CamOsListHead_t stBufferListHead;
    CamOsSpinlock_t stBufferSpinlock;
    MI_VIF_IMPL_DropFrame_t stDropFrameInfo[4];
    MI_U32 u32FenceID;
    MI_U32 u32WdmaFsNum;
    MI_U32 u32WdmaDoneNum;
    MI_U32 u32WdmaDvCnt;
    MI_U32 u32WdmaOsCnt;
    MI_U32 u32WdmaLCNum;
    MI_U64 u64CurFinishNum;
    MI_U8 u8FindBufInListDepth;
    MI_U8 u8LastPhylayoutType;
};

typedef struct MI_VIF_IMPL_PortRes_s MI_VIF_IMPL_PortRes_t;

struct MI_VIF_IMPL_DevRes_s
{
    MI_VIF_DEV u8DevId;
    MI_BOOL bEnable;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_VIF_DevAttr_t stDevAttr;
    MHal_VIF_DevCfg_t stMhalDevAttr;
    MI_VIF_IMPL_PortRes_t stPortRes[1];
    CamOsRwsem_t stDevMutex;
    CamOsSpinlock_t stSpinlock;
    MI_VIF_IMPL_MutexInfo_t stDevMutexInfo[4];
    MI_U32 u32PipeId;
    MI_U8 u8NeedUsePipeId;
    MI_BOOL bNeedVifUnmask;
    MI_U32 u32PlaneId;
    CamOsTimer_t vif_fake_isr;
    MI_BOOL bUseTimer;
    MI_U32 u32FramestartNum;
    MI_U32 u32FramedoneNum;
    MI_U32 u32EnqRunCnt;
    MI_U32 u32AsyncOutPutTaskCnt;
    MI_U32 u32MetaInfoCnt;
    MI_U32 u32EnqueCnt;
    MI_U32 u32BarrierCnt;
    MI_U32 u32CheckCnt;
    MI_U32 u32DequeCnt;
    MI_U32 u32AsyncLastIsrNum;
    MI_U32 u32MainDevId;
    MI_U32 u32RewindCnt;
    MI_U32 u32DropTaskCnt;
    MI_U8 u8CoreId;
    MI_BOOL bNeedDevReset;
    MI_U32 u32ResetDevCnt[3];
    CamOsMemCache_t stDevCachePool;
    MHal_AFIFO_ID_e eFifoId;
    MHal_VIF_FIFO_Info_t stFifoInfo;
    MI_U32 u32FifoBindDevId;
};

typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;

struct MI_VIF_IMPL_PipeAttr_s
{
    MI_U8 u8VifDevId;
    MI_BOOL bUsed;
    MHal_VIF_PipeCfg_t stPipecfg;
    MI_U32 u32Priority;
    MHal_VIF_PortCfg_t stPipePortCfg[1];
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

struct MI_VIF_IMPL_PipeGroupAttr_s
{
    MI_BOOL bOccupied;
    MI_BOOL bUsed;
};

typedef struct MI_VIF_IMPL_PipeGroupAttr_s MI_VIF_IMPL_PipeGroupAttr_t;

struct MI_VIF_IMPL_PorttCtlAttr_s
{
    MI_U8 u8CompressMode;
    MI_BOOL bCrcEnable;
    MI_U8 u8ChangeBufMode;
};

typedef struct MI_VIF_IMPL_PorttCtlAttr_s MI_VIF_IMPL_PortCtlAttr_t;

struct MI_VIF_IMPL_DevCtlAttr_s
{
    MI_U32 u32DevDebugLevel;
    MI_U8 u8DevNeedUsePipeId;
    MI_VIF_IMPL_PortCtlAttr_t stPortCtlAttr[1];
};

typedef struct MI_VIF_IMPL_DevCtlAttr_s MI_VIF_IMPL_DevCtlAttr_t;

struct MI_VIF_IMPL_GroupCtlAttr_s
{
    MI_VIF_IMPL_DevCtlAttr_t stDevCtlAttr[4];
    MHal_VifPatGenCfg_t stVifPatGen;
    MHal_VifPatGenCfg_t stOrigVifPatGen;
};

typedef struct MI_VIF_IMPL_GroupCtlAttr_s MI_VIF_IMPL_GroupCtlAttr_t;

struct MI_VIF_IMPL_ModuleCtlAttr_s
{
    MI_BOOL bSupportIrq;
    MI_BOOL bUseReset;
    MI_U32 u32threadPriority;
    MI_U32 u32CpuMaskAffinity;
    MI_BOOL bUseCurrentWrite;
    MI_BOOL b5MCaseOccupy;
    MI_VIF_IMPL_GroupCtlAttr_t stGroupCtlAttr[3];
};

typedef struct MI_VIF_IMPL_ModuleCtlAttr_s MI_VIF_IMPL_ModuleCtlAttr_t;

struct MI_VIF_IMPL_ModRes_s
{
    MI_U8 u8InitCnt;
    MI_VIF_IMPL_GroupRes_t stGroupRes[3];
    MI_VIF_IMPL_PipeAttr_t stPipeAttr[4];
    MI_VIF_IMPL_PipeGroupAttr_t stPipeGroupAttr[3];
    CamOsMutex_t stMutex;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_BOOL bAllPipeNeedUnmaskTogether;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr;
};

typedef struct MI_VIF_IMPL_ModRes_s MI_VIF_IMPL_ModRes_t;

extern bool g_bDualSnrRealMode;

extern MI_U8 g_u8DualSnrMap;

#endif
