#ifndef _MI_SCL_IMPL_DATATYPE_H_
#define _MI_SCL_IMPL_DATATYPE_H_

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mhal_common.h"
#include "mhal_vpe.h"
#include "mhal_vpe_common.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_scl_internal_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

struct MI_SCL_IMPL_IsrAttr_s
{
    MI_SCL_DEV devId;
    MI_U32 u32IrqNum;
    MI_U32 u32VsyncCnt;
    MI_U32 u32FrameDoneCnt;
    MI_U32 u32FrameDropCnt;
    MI_U64 u64FrameDoneTime;
    MI_U32 u32LowLatencyIsrCnt[6];
    MHalVpeSclIrq_t stMhalIrqCfg;
    MHalVpeIrqStatus_e eSclIrqStatus;
};

typedef struct MI_SCL_IMPL_IsrAttr_s MI_SCL_IMPL_IsrAttr_t;

typedef struct
{
    MI_BOOL bStatus;
    MI_U16 u16DropFence;
} MI_SCL_IMPL_DropFenceInfo_t;

struct MI_SCL_IMPL_ChnMutexInfo_s
{
    const MI_U8 *s8DownFunction;
    MI_U32 u32DownLine;
    MI_U64 u64DownTime;
    const MI_U8 *s8UpFunction;
    MI_U32 u32UpLine;
    MI_U64 u64UpTime;
};

typedef struct MI_SCL_IMPL_ChnMutexInfo_s MI_SCL_IMPL_ChnMutexInfo_t;

struct MI_SCL_IMPL_DumpTaskList_s
{
    struct CamOsListHead_t stDumpTaskList;
    MI_U8 FileName[128];
    MI_PHY phyBuffAddr;
    MI_U32 u32BufSize;
    MI_SCL_DEV devId;
};

typedef struct MI_SCL_IMPL_DumpTaskList_s MI_SCL_IMPL_DumpTaskList_t;

struct MI_SCL_IMPL_DbgCBFunc_s
{
    MI_U64 u64EnterTime;
    MI_U64 u64DoneTime;
    MI_U64 u64Cnt;
};

typedef struct MI_SCL_IMPL_DbgCBFunc_s MI_SCL_IMPL_DbgCBFunc_t;

typedef enum
{
    E_MI_SCL_SRC_FROM_INVALID = 0,
    E_MI_SCL_SRC_FROM_ISP_REALTIME = 0,
    E_MI_SCL_SRC_FROM_RDMA0 = 1,
    E_MI_SCL_SRC_FROM_YUV_REALTIME = 2,
    E_MI_SCL_SRC_FROM_RDMA1 = 3,
    E_MI_SCL_SRC_FROM_RDMA_ROT = 4,
    E_MI_SCL_SRC_FROM_MAX = 6,
} MI_SCL_IMPL_SourceSelect_e;

struct MI_SCL_IMPL_DevDbgAttr_s
{
    MI_U32 u32Dbglev;
    MI_BOOL bUseCmdq;
    MHalSclOutputMode_e eSclLevelMode;
    MI_U32 u32IrqMode;
    MI_BOOL bProtectBuff;
    MI_S8 s8ProtectBuffName[128];
    MI_U32 u32ProtectBuffSize;
    char s8IPClientId[128];
    MI_PHY phyProtectBuff;
};

typedef struct MI_SCL_IMPL_DevDbgAttr_s MI_SCL_IMPL_DevDbgAttr_t;

struct MI_SCL_IMPL_ChnDbgInfo_s
{
    MI_SCL_IMPL_DbgCBFunc_t stPrePareFuncDbg;
    MI_SCL_IMPL_DbgCBFunc_t stEnqueFuncDbg;
    MI_SCL_IMPL_DbgCBFunc_t stBarierFuncDbg;
    MI_SCL_IMPL_DbgCBFunc_t stCheckInCnt;
    MI_SCL_IMPL_DbgCBFunc_t stCheckOutCnt;
    MI_SCL_IMPL_DbgCBFunc_t stDequeFuncDbg;
    MI_U64 u64DropTaskCnt;
    MI_U16 u16DumpTaskFileNum;
    MI_U32 u32Dbglev;
    MI_BOOL bClearBindQ;
    MI_U32 u32Atom0Cnt;
    MI_U32 u32EnqueOutTaskNullCnt;
    MI_U64 u64SclProcessMaxTime;
    MI_BOOL bClearInputBuffer;
    MI_S8 s8DumpFilePath[32];
    MI_BOOL bOnlyDumpResChange;
    MI_S32 bDumpPort;
};

typedef struct MI_SCL_IMPL_ChnDbgInfo_s MI_SCL_IMPL_ChnDbgInfo_t;

struct MI_SCL_IMPL_PortDebugInfo_s
{
    MI_U64 u64GetOutputBufferCnt;
    MI_U64 u64GetOutputBuffFailCnt;
    MI_U64 u64FinishOutputBufferCnt;
    MI_U32 u32FrameCntpers;
    MI_U64 u64PerFramePts;
    MI_U64 u64DoneFramePts;
    MI_U8 u8PortFps;
    MI_U8 u8FloatFps;
    MI_U8 u8FpsTh;
    MI_U16 u16FpsFloatTh;
    MI_U16 u16DumpLastW;
    MI_U16 u16DumpLastH;
    MI_U32 u32DbgLv;
    MI_BOOL bProtectBuff;
    MI_BOOL bProcSetProtect;
    char sIPClientId[128];
    MI_BOOL bClearDoneBuffer;
    MI_U16 u16PatternW;
    MI_U16 u16PatternH;
    MI_U16 u16PatternStride;
    MI_PHY phyPatternAddr;
    MI_U32 u32PatternSize;
    MI_U64 u64LastPts;
    MI_U64 u64PtsIntervalMaxUs;
    MI_U64 u64PtsIntervalMinUs;
};

typedef struct MI_SCL_IMPL_PortDebugInfo_s MI_SCL_IMPL_PortDebugInfo_t;

struct MI_SCL_IMPL_OutputRes_s
{
    MI_BOOL bEnable;
    MI_SCL_PORT OutputPortId;
    MI_U8 u8SclId;
    MI_SCL_HWSclId_e eHWSclId;
    MHalVpeDmaPort_e eMhalDmaPortId;
    MI_BOOL bUserSetOutPortCrop;
    MI_SCL_OutPortParam_t stOutPutParam;
    MI_SCL_OutPortParam_t stOrigOutPutParam;
    MHalVpeSclPreCropConfig_t stMhalPreCropCfg;
    MHalVpeSclDmaConfig_t stMhalSclDmaConfig;
    MHalVpeSclPortSizeConfig_t stMhalSclPortSizeCfg;
    MHalVpeSclPortMirrorFlipConfig_t stMhalSclPortMirrorFlipCfg;
    MI_U32 u32OutputBuffStride[3];
    MI_SYS_WindowSize_t stHVSPInSize;
    MI_U32 u32QpHistogram;
    MI_U32 u32LastQpHistogram;
    MS_BOOL bEnableTileMode;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_SCL_IMPL_PortDebugInfo_t stPortDebugInfo;
};

typedef struct MI_SCL_IMPL_OutputRes_s MI_SCL_IMPL_OutputRes_t;

struct MI_SCL_IMPL_InputRes_s
{
    MI_BOOL bEnable;
    MI_SCL_PORT InputPortId;
    MI_SYS_WindowRect_t stInputRect;
    MI_SYS_WindowRect_t stOrgInputRect;
    MI_BOOL bSetInputCrop;
    MI_SYS_PixelFormat_e eInputPixel;
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_U32 u32InputBuffStride;
    MHalVpeSclPortSizeConfig_t stMhalSclInputSizeCfg;
    MHalVpeSclDmaConfig_t stMhalSclInputDmaCfg;
    MHalVpeSclRotationConfig_t stMhalSclRotCfg;
    MHalVpeWDMAType_e eInputdmaType;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
};

typedef struct MI_SCL_IMPL_InputRes_s MI_SCL_IMPL_InputRes_t;

struct MI_SCL_IMPL_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_SCL_DEV devId;
    MI_SCL_CHANNEL chnId;
    MI_SCL_ChannelAttr_t stSclChnAttr;
    MI_SCL_ChnParam_t stSclChnParam;
    void *pSclCtx;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect;
    MI_BOOL bAttach;
    MI_BOOL bUseDMA;
    MI_SCL_IMPL_ChnMutexInfo_t stChnMutexInfo[4];
    MI_SCL_IMPL_InputRes_t stInputPortRes[1];
    MI_SCL_IMPL_OutputRes_t stOutputPortRes[6];
    CamOsAtomic_t stAtomTask;
    MI_SCL_IMPL_ChnDbgInfo_t stChnDbgInfo;
    MI_SCL_StretchBuffCB_FUNC pfnDirectBuffCB;
    MHalVpeSclOutputBufferConfig_t *pstSclOutBuffConfig;
    MI_SYS_WindowRect_t stChnZoomCropWin;
};

typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;

struct MI_SCL_IMPL_DevRes_s
{
    MI_SCL_IMPL_DevDbgAttr_t stDevDbgAttr;
    MI_BOOL bCreate;
    MI_U32 u32CreateRefCnt;
    MI_SCL_DEV devId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_U32 u32SclSrcMask;
    MI_SCL_DevAttr_t stSclDevAttr;
    MI_SCL_IMPL_DropFenceInfo_t stSclDropFence[8];
    MI_U8 u8InitAtomValue;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    MI_SCL_IMPL_ChnRes_t *pstChnRes[34];
    MI_BOOL bNeedSram;
    MI_BOOL bUsePreDevSram;
    MI_U32 u32UsePreDevSramChnNum;
    MI_U32 u32SquenceNumber;
    MI_U32 u32RingSclId;
    MI_U32 u32MaxSclSramSize[6];
};

typedef struct MI_SCL_IMPL_DevRes_s MI_SCL_IMPL_DevRes_t;

struct MI_SCL_IMPL_ModuleRes_s
{
    MI_SCL_IMPL_DevRes_t stDevRes[4];
    MI_SCL_IMPL_IsrAttr_t stSclIsrAttr[6];
    MI_U32 u32InitCnt;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_U32 u32HaveUsedHWScl;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
};

typedef struct MI_SCL_IMPL_ModuleRes_s MI_SCL_IMPL_ModuleRes_t;

#endif
