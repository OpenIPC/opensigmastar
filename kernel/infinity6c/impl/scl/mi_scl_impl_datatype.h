#ifndef _IMPL_SCL_MI_SCL_IMPL_DATATYPE_H_
#define _IMPL_SCL_MI_SCL_IMPL_DATATYPE_H_

#include "../../interface/include/scl/mi_scl_internal_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/vpe/mhal_vpe.h"
#include "../../mhal/include/vpe/mhal_vpe_common.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_scl_platform.h"
#include "mi_sys_datatype.h"

struct MI_SCL_IMPL_IsrAttr_s
{
    MI_SCL_DEV devId;
    MI_U32 u32IrqNum;
    MI_U32 u32VsyncCnt;
    MI_U32 u32FrameDoneCnt;
    MI_U32 u32FrameDropCnt;
    MI_U32 u32CrcFailCnt;
    MI_U32 u32DoubleVsyncCnt;
    MI_U64 u64FrameDoneTime;
    MI_U32 u32LowLatencyIsrCnt[4];
    MHalVpeSclIrq_t stMhalIrqCfg;
    MHalVpeIrqStatus_e eSclIrqStatus;
};

typedef struct MI_SCL_IMPL_IsrAttr_s MI_SCL_IMPL_IsrAttr_t;

typedef struct
{
    MI_BOOL bStatus;
    MI_U16 u16DropFence;
} MI_SCL_IMPL_DropFenceInfo_t;

struct MI_SCL_IMPL_DumpTaskList_s
{
    struct CamOsListHead_t stDumpTaskList;
    MI_U8 FileName[128];
    MI_PHY phyBuffAddr;
    MI_U32 u32BufSize;
    MI_SCL_DEV devId;
};

typedef struct MI_SCL_IMPL_DumpTaskList_s MI_SCL_IMPL_DumpTaskList_t;

struct MI_SCL_IMPL_DbgCbFunc_s
{
    MI_U64 u64EnterTime;
    MI_U64 u64LastEnterTime;
    MI_U64 u64MaxIntervalEnterTime[2];
    MI_U64 u64MinIntervalEnterTime[2];
    MI_U64 u64CntJiffiesLast;
    MI_U64 u64DoneTime;
    MI_U64 u64Cnt;
};

typedef struct MI_SCL_IMPL_DbgCbFunc_s MI_SCL_IMPL_DbgCBFunc_t;

struct MI_SCL_IMPL_PlaneBuffInfo_s
{
    MI_PHY phyAddr[3];
    MI_U32 u32Stride[3];
};

typedef struct MI_SCL_IMPL_PlaneBuffInfo_s MI_SCL_IMPL_PlaneBuffInfo_t;

struct MI_SCL_IMPL_CommonBuffInfo_s
{
    MI_SYS_BufDataType_e eBufType;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_WindowRect_t stBufferRect;
    MI_SYS_WindowRect_t stContentCropRect;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_U32 u32BufSize;
    MI_U16 u16RingBufStartLine;
    MI_U16 u16RingBufRealTotalHeight;
    MI_U16 u16RingHeapTotalLines;
    MI_U16 u16RingBufEndLine;
    MI_SYS_WindowSize_t stPixelWHAlign;
    MI_SYS_WindowSize_t stBufferHValign;
    MI_BOOL bCrcCheck;
    MI_SCL_IMPL_PlaneBuffInfo_t stPlaneBuffInfo[8];
    MI_PHY phyFbcTableAddr[2];
    MI_U32 u32FbcTableSize[2];
    MI_SYS_RAM_e eRam;
};

typedef struct MI_SCL_IMPL_CommonBuffInfo_s MI_SCL_IMPL_CommonBuffInfo_t;

struct MI_SCL_IMPL_CallusermodeCfg_s
{
    MI_BOOL bEnable;
    char s8KeyWord[128];
    char s8CmdLine[128];
    char s8DumpInfoPath[128];
};

typedef struct MI_SCL_IMPL_CallusermodeCfg_s MI_SCL_IMPL_CallusermodeCfg_t;

struct MI_SCL_IMPL_ChnDbgInfo_s
{
    MI_SCL_IMPL_DbgCBFunc_t stPrePareFuncDbg;
    MI_SCL_IMPL_DbgCBFunc_t stEnqueFuncDbg;
    MI_SCL_IMPL_DbgCBFunc_t stBarierFuncDbg;
    MI_SCL_IMPL_DbgCBFunc_t stCheckInFuncDbg;
    MI_SCL_IMPL_DbgCBFunc_t stCheckOutFuncDbg;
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

typedef enum
{
    E_MI_SCL_PIXEL_STORAGE_INVALID = 0,
    E_MI_SCL_PIXEL_STORAGE_YUV_PACKED = 0,
    E_MI_SCL_PIXEL_STORAGE_YUV_SEMIPLANAR = 1,
    E_MI_SCL_PIXEL_STORAGE_YUV_PLANAR = 2,
    E_MI_SCL_PIXEL_STORAGE_ARGB_8888 = 3,
    E_MI_SCL_PIXEL_STORAGE_MAX = 4,
} MI_SCL_IMPL_PixelStorageType_e;

struct MI_SCL_IMPL_ByteWriteInfo_s
{
    MI_U8 u8Enable;
    MI_U16 u16PixelOffset;
};

typedef struct MI_SCL_IMPL_ByteWriteInfo_s MI_SCL_IMPL_ByteWriteInfo_t;

struct MI_SCL_IMPL_PortDebugInfo_s
{
    MI_U64 u64GetOutputBufferCnt;
    MI_U64 u64GetOutputBuffFailCnt;
    MI_U64 u64FinishOutputBufferCnt;
    MI_U32 u32FrameCntpers;
    MI_U64 u64PerFramePts;
    MI_U64 u64DoneFramePts;
    MI_U16 u16PortFps;
    MI_U16 u16FloatFps;
    MI_U16 u16FpsTh;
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
    MI_BOOL bCrcCheck;
    MI_U64 u64LastPts;
    MI_U64 u64PtsIntervalMaxUs;
    MI_U64 u64PtsIntervalMinUs;
    MI_SCL_IMPL_ByteWriteInfo_t stByteWriteDbgInfo;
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
    MI_SCL_IMPL_CommonBuffInfo_t stOutputBufferInfo;
    MI_SYS_WindowSize_t stHVSPInSize;
    MI_U32 u32QpHistogram;
    MI_U32 u32LastQpHistogram;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_SCL_IMPL_PortDebugInfo_t stPortDebugInfo;
    MS_BOOL bEnableTileMode;
    MI_SYS_WindowSize_t stOutputSizeAlign;
    MI_SCL_IMPL_ByteWriteInfo_t stByteWriteInfo;
    MHalVpeSclFilter_e eMhalFilterType;
};

typedef struct MI_SCL_IMPL_OutputRes_s MI_SCL_IMPL_OutputRes_t;

struct MI_SCL_IMPL_InputRes_s
{
    MI_BOOL bEnable;
    MI_SCL_PORT InputPortId;
    MI_SYS_WindowRect_t stInputRect;
    MI_SYS_WindowRect_t stOrgInputRect;
    MI_BOOL bSetInputCrop;
    MHalVpeSclPortSizeConfig_t stMhalSclInputSizeCfg;
    MHalVpeSclDmaConfig_t stMhalSclInputDmaCfg;
    MHalVpeSclRotationConfig_t stMhalSclRotCfg;
    MHalVpeWDMAType_e eInputdmaType;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_SCL_IMPL_CommonBuffInfo_t stInputBuffInfo;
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
    MI_U32 u32NeedUseHWOutPortMask;
    MI_BOOL bAttach;
    MI_BOOL bUseDMA;
    MI_U32 u32ChnFrameIndex;
    MI_SCL_IMPL_InputRes_t stInputPortRes[1];
    MI_SCL_IMPL_OutputRes_t stOutputPortRes[4];
    CamOsAtomic_t stAtomTask;
    MI_SCL_IMPL_ChnDbgInfo_t stChnDbgInfo;
    MI_SCL_StretchBuffCB_FUNC pfnDirectBuffCB;
    MHalVpeSclOutputBufferConfig_t *pstSclOutBuffConfig;
    MI_SYS_WindowRect_t stChnZoomCropWin;
};

typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;

struct MI_SCL_IMPL_DevRes_s
{
    MI_BOOL bCreate;
    MI_U32 u32CreateChnNum;
    MI_U32 u32CreateRefCnt;
    MI_SCL_DEV devId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_U32 u32SclSrcMask;
    MI_SCL_DevAttr_t stSclDevAttr;
    MI_SCL_IMPL_DropFenceInfo_t stSclDropFence[8];
    MI_U8 u8InitAtomValue;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    MI_SCL_IMPL_ChnRes_t *pstChnRes[34];
    CamOsRwsem_t *pstChnnRwMutex[34];
    MI_SCL_DEV multiDevId;
    MI_SCL_DEV mainDevId;
    MI_U32 u32MultiDevNum;
    MI_U32 au32SubDevId[1];
    MI_S32 s32CmdqId;
    MI_BOOL bNeedSram;
    MI_BOOL bUsePreDevSram;
    MI_U32 u32UsePreDevSramChnNum;
    MI_BOOL bNeedIndividual;
    MI_U32 u32SquenceNumber;
    MI_U32 u32RingSclId;
    MI_U32 u32MaxSclSramSize[4];
    MI_PHY phyLastRingPoolBaseAddr;
};

typedef struct MI_SCL_IMPL_DevRes_s MI_SCL_IMPL_DevRes_t;

struct MI_SCL_IMPL_HWSclDbgAttr_s
{
    MI_BOOL bCrcCheck;
    MI_BOOL bEnableTileMode;
    MHalVpeSclFilter_e eMhalFilterType;
    MI_SCL_IMPL_ByteWriteInfo_t stByteWriteInstall;
};

typedef struct MI_SCL_IMPL_HWSclDbgAttr_s MI_SCL_IMPL_HWSclDbgAttr_t;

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
    MI_U32 u32Resetcnt;
    MI_SCL_IMPL_CallusermodeCfg_t stCmdqTimeoutDbgCfg[1];
    MI_U16 u16CpuMaskAffinity;
    MI_U32 u32threadPriority;
    MI_U32 u32CMDQ_SIZE;
    MI_BOOL bUseHwReset;
    MI_U32 u32ChnDbgLv[2];
};

typedef struct MI_SCL_IMPL_DevDbgAttr_s MI_SCL_IMPL_DevDbgAttr_t;

struct MI_SCL_IMPL_ModuleDbgAttr_s
{
    MI_BOOL bEnableMultiRing;
    MI_SCL_IMPL_DevDbgAttr_t stDevDbgAttr[3];
    MI_SCL_IMPL_HWSclDbgAttr_t stHWSclDbgAttr[4];
};

typedef struct MI_SCL_IMPL_ModuleDbgAttr_s MI_SCL_IMPL_ModuleDbglAttr_t;

struct MI_SCL_IMPL_ModuleRes_s
{
    MI_SCL_IMPL_DevRes_t stDevRes[3];
    MI_SCL_IMPL_IsrAttr_t stSclIsrAttr[9];
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    MI_U32 u32InitCnt;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_U32 u32HaveUsedHWScl;
    MI_U32 u32MaxSclSramW[4];
    MI_U32 u32IFCSclId;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
};

typedef struct MI_SCL_IMPL_ModuleRes_s MI_SCL_IMPL_ModuleRes_t;

#endif
