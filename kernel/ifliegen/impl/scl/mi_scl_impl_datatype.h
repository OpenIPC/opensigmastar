#ifndef _MI_SCL_IMPL_DATATYPE_H_
#define _MI_SCL_IMPL_DATATYPE_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_SCL_ChannelAttr_s MI_SCL_ChannelAttr_t;
typedef struct MI_SCL_ChnParam_s MI_SCL_ChnParam_t;
typedef struct MI_SCL_DevAttr_s MI_SCL_DevAttr_t;
typedef struct MI_SCL_IMPL_BindLockAttr_s MI_SCL_IMPL_BindLockAttr_t;
typedef struct MI_SCL_IMPL_BlockCfg_s MI_SCL_IMPL_BlockCfg_t;
typedef struct MI_SCL_IMPL_ByteWriteInfo_s MI_SCL_IMPL_ByteWriteInfo_t;
typedef struct MI_SCL_IMPL_CallusermodeCfg_s MI_SCL_IMPL_CallusermodeCfg_t;
typedef struct MI_SCL_IMPL_ChnDbgInfo_s MI_SCL_IMPL_ChnDbgInfo_t;
typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;
typedef struct MI_SCL_IMPL_ClkConfig_s MI_SCL_IMPL_ClkConfig_t;
typedef struct MI_SCL_IMPL_ClkDescript_s MI_SCL_IMPL_ClkDescript_t;
typedef struct MI_SCL_IMPL_CommonBuffInfo_s MI_SCL_IMPL_CommonBuffInfo_t;
typedef struct MI_SCL_IMPL_DbgCbFunc_s MI_SCL_IMPL_DbgCBFunc_t;
typedef struct MI_SCL_IMPL_DebugfsOps_s MI_SCL_IMPL_DebugfsOps_t;
typedef struct MI_SCL_IMPL_DevDbgAttr_s MI_SCL_IMPL_DevDbgAttr_t;
typedef struct MI_SCL_IMPL_DevRes_s MI_SCL_IMPL_DevRes_t;
typedef struct MI_SCL_IMPL_GopDoctorCfg_s MI_SCL_IMPL_GopDoctorCfg_t;
typedef struct MI_SCL_IMPL_HWSclDbgAttr_s MI_SCL_IMPL_HWSclDbgAttr_t;
typedef struct MI_SCL_IMPL_HistogramFifo_s MI_SCL_IMPL_HistogramFifo_t;
typedef struct MI_SCL_IMPL_Histogram_s MI_SCL_IMPL_Histogram_t;
typedef struct MI_SCL_IMPL_InputRes_s MI_SCL_IMPL_InputRes_t;
typedef struct MI_SCL_IMPL_IrqInfo_s MI_SCL_IMPL_IrqInfo_t;
typedef struct MI_SCL_IMPL_IsrAttr_s MI_SCL_IMPL_IsrAttr_t;
typedef struct MI_SCL_IMPL_JpdHandShakeConfig_s MI_SCL_IMPL_JpdHandShakeConfig_t;
typedef struct MI_SCL_IMPL_ModDbgParams_s MI_SCL_IMPL_ModDbgParams_t;
typedef struct MI_SCL_IMPL_ModuleDbgAttr_s MI_SCL_IMPL_ModuleDbglAttr_t;
typedef struct MI_SCL_IMPL_ModuleRes_s MI_SCL_IMPL_ModuleRes_t;
typedef struct MI_SCL_IMPL_MultiRingEntryInfoRes_s MI_SCL_IMPL_MultiRingEntryInfoRes_t;
typedef struct MI_SCL_IMPL_MultiRingInfoRes_s MI_SCL_IMPL_MultiRingInfoRes_t;
typedef struct MI_SCL_IMPL_OutputRes_s MI_SCL_IMPL_OutputRes_t;
typedef struct MI_SCL_IMPL_PatternCfg_s MI_SCL_IMPL_PatternCfg_t;
typedef struct MI_SCL_IMPL_PipeAttr_s MI_SCL_IMPL_PipeAttr_t;
typedef struct MI_SCL_IMPL_PipeRes_s MI_SCL_IMPL_PipeRes_t;
typedef struct MI_SCL_IMPL_PlaneBuffInfo_s MI_SCL_IMPL_PlaneBuffInfo_t;
typedef struct MI_SCL_IMPL_ModulePlatformAttr_s MI_SCL_IMPL_PlatformAttr_t;
typedef struct MI_SCL_IMPL_PortDebugInfo_s MI_SCL_IMPL_PortDebugInfo_t;
typedef struct MI_SCL_IMPL_ProcfsOps_s MI_SCL_IMPL_ProcfsOps_t;
typedef struct MI_SCL_IMPL_PtsFifo_s MI_SCL_IMPL_PtsFifo_t;
typedef struct MI_SCL_IMPL_PtsRegsInfo_s MI_SCL_IMPL_PtsRegsInfo_t;
typedef struct MI_SCL_IMPL_Pts_s MI_SCL_IMPL_Pts_t;
typedef struct MI_SCL_IMPL_SetPtsInfo_s MI_SCL_IMPL_SetPtsInfo_t;
typedef struct MI_SCL_IMPL_StringCfg_s MI_SCL_IMPL_StringCfg_t;
typedef struct MI_SCL_IMPL_TopRes_s MI_SCL_IMPL_TopRes_t;
typedef struct MI_SCL_OutPortParam_s MI_SCL_OutPortParam_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;
typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;
typedef struct mi_sys_BindSetting_s mi_sys_BindSetting_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "hal_scl_platform.h"
#include "hal_scl_utility.h"
#include "mhal_common.h"
#include "mhal_scl.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_scl_internal.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "scl_init.h"

typedef enum
{
    E_MI_SCL_IMPL_LAST_TYPE_NONE = 0,
    E_MI_SCL_IMPL_LAST_TYPE_ONE = 1,
    E_MI_SCL_IMPL_LAST_TYPE_ALL = 2,
    E_MI_SCL_IMPL_LAST_TYPE_MAX = 3,
} MI_SCL_IMPL_LastType_e;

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
    MI_U32 u32LowLatencyIsrCnt[3];
    MHalSclIrq_t stMhalIrqCfg;
    MHalSclIrqStatus_e eSclIrqStatus;
};

typedef struct MI_SCL_IMPL_IsrAttr_s MI_SCL_IMPL_IsrAttr_t;

typedef struct
{
    MI_BOOL bStatus;
    MI_U16 u16DropFence;
} MI_SCL_IMPL_DropFenceInfo_t;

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

typedef struct
{
    MI_BOOL bEn;
    MI_U16 u16Val[3];
} HAL_SCL_COMMON_LineOffsetConfig_t;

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
    MI_SYS_WindowSize_t stPixelCropXYAlign;
    MI_BOOL bCrcCheck;
    MI_SCL_IMPL_PlaneBuffInfo_t stPlaneBuffInfo[4];
    MI_PHY phyFbcTableAddr[2];
    MI_U32 u32FbcTableSize[2];
    MI_U32 u32SequenceNumber;
    MI_U16 u16TaskFence;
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
    MI_U64 u64SclProcessCurTime;
    MI_U64 u64SclProcessMaxTime;
    MI_BOOL bClearInputBuffer;
    MI_S32 s32OutbufFailRet;
    MI_S8 s8DumpFilePath[32];
    MI_BOOL bOnlyDumpResChange;
    MI_S32 s32DumpPort;
    MI_BOOL bForce;
    MI_BOOL bAvgMode;
};

typedef struct MI_SCL_IMPL_ChnDbgInfo_s MI_SCL_IMPL_ChnDbgInfo_t;

typedef enum
{
    E_MI_SCL_PIXEL_STORAGE_INVALID = -1,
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
    MHalSclDmaPort_e eMhalDmaPortId;
    MI_BOOL bUserSetOutPortCrop;
    MI_SCL_OutPortParam_t stOutPutParam;
    MI_SCL_OutPortParam_t stOrigOutPutParam;
    MI_SCL_IMPL_CommonBuffInfo_t stOutputBufferInfo;
    MI_SYS_WindowSize_t stHVSPInSize;
    MI_U32 u32QpHistogram;
    MI_U32 u32LastQpHistogram;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_U32 u32BindCnt;
    MI_SCL_IMPL_PortDebugInfo_t stPortDebugInfo;
    MI_BOOL bSideBandMsgNeedTile;
    MI_BOOL bStretchBuffNeedTile;
    MI_BOOL bEnableTileMode;
    MI_SYS_WindowSize_t stOutputSizeAlign;
    MI_SYS_FrameBufExtraConfig_t stOutputSizeBufAlign;
    MI_SCL_IMPL_ByteWriteInfo_t stByteWriteInfo;
    MHalSclFilter_e eMhalFilterType;
};

typedef struct MI_SCL_IMPL_OutputRes_s MI_SCL_IMPL_OutputRes_t;

struct MI_SCL_IMPL_InputRes_s
{
    MI_BOOL bEnable;
    MI_SCL_PORT InputPortId;
    MI_SYS_WindowRect_t stInputRect;
    MI_SYS_WindowRect_t stOrgInputRect;
    MI_BOOL bSetInputCrop;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_SCL_IMPL_CommonBuffInfo_t stInputBuffInfo;
};

typedef struct MI_SCL_IMPL_InputRes_s MI_SCL_IMPL_InputRes_t;

struct MI_SCL_IMPL_TopRes_s
{
    void *pvInquireTbl;
    MI_U32 u32TblCnt;
    HAL_SCL_COMMON_InModeType_e eHalInMode;
    MHalSclOutputMode_e eOutMode;
    MI_SYS_Rotate_e eRot;
    MHalSclMapConfig_t stMap;
    MHalSclPatgenConfig_t stPatCfg;
    MI_BOOL bPatChange;
    MI_BOOL bHvsp1Swap;
    MI_BOOL bDipSrcChange;
    MI_BOOL bSCL2DIPWdma;
};

typedef struct MI_SCL_IMPL_TopRes_s MI_SCL_IMPL_TopRes_t;

struct MI_SCL_IMPL_PipeAttr_s
{
    MI_BOOL bCropEn;
    MI_SYS_WindowRect_t stPreCrop;
    MI_SYS_WindowSize_t stSize;
    MI_BOOL bByteWriteEn;
    MI_U16 u16HStart;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
    MHalSclFilter_e eMhalFilterType;
    MI_SYS_PixelFormat_e eFormat;
    MI_SYS_CompressMode_e eCompress;
    MHalSclWDMAType_e eWdmaType;
    MHalSclEncDevice_e eEncDevNum;
    MHalSclCrcMode_e eCrc;
    MI_U16 u16MatchLine;
    MI_BOOL bLdcFirstInit;
    MI_BOOL bLowLatencyDispInit;
};

typedef struct MI_SCL_IMPL_PipeAttr_s MI_SCL_IMPL_PipeAttr_t;

struct MI_SCL_IMPL_JpdHandShakeConfig_s
{
    MI_BOOL bJpdLocked;
    MI_U16 u16lockPath;
};

typedef struct MI_SCL_IMPL_JpdHandShakeConfig_s MI_SCL_IMPL_JpdHandShakeConfig_t;

struct MI_SCL_IMPL_PipeRes_s
{
    MI_U16 u16Plane;
    MI_BOOL bChange;
    MI_SCL_IMPL_PipeAttr_t stAttr;
    MI_BOOL bJpeUnlock;
    MI_BOOL bVencUnlock;
    MHalSclDdaHvspConfig_t stDdaHvspCfg;
    HAL_SCL_COMMON_LineOffsetConfig_t stLineOffset;
    MI_SCL_IMPL_JpdHandShakeConfig_t stJpdHandShakeCfg;
    MHalScl2LVScalingDownConfig_t st2LVCfg;
};

typedef struct MI_SCL_IMPL_PipeRes_s MI_SCL_IMPL_PipeRes_t;

struct MI_SCL_IMPL_PtsRegsInfo_s
{
    MI_U32 u32SrcSelectReg;
    MI_U16 u16SrcSelectMask;
    MI_U16 u16SrcSelectVal;
    MI_U32 u32FrameIdReg;
    MI_U16 u16FrameIdMask;
    MI_U16 u16FrameIdShift;
    MI_U32 u32PopReg;
    MI_U16 u16PopMask;
    MI_U32 u32ClrReg;
    MI_U16 u16ClrMask;
};

typedef struct MI_SCL_IMPL_PtsRegsInfo_s MI_SCL_IMPL_PtsRegsInfo_t;

typedef enum
{
    E_MI_SCL_PTS_SOURCE = 0,
    E_MI_SCL_PTS_VENC0_ENTRY = 1,
    E_MI_SCL_PTS_VENC1_ENTRY = 2,
    E_MI_SCL_PTS_MAX = 3,
} MI_SCL_IMPL_PtsType_e;

struct MI_SCL_IMPL_SetPtsInfo_s
{
    MI_BOOL bEnable;
};

typedef struct MI_SCL_IMPL_SetPtsInfo_s MI_SCL_IMPL_SetPtsInfo_t;

typedef struct
{
    MHalSclCropWindowConfig_t stPortCrop;
    MI_U16 u16RdmaWidth;
    MI_U16 u16WdmaWidth;
    MI_U16 u16RdmaHeight;
    MI_U16 u16WdmaHeight;
    MI_U32 u32RdmaStartAddrOffset[3];
    MI_U32 u32WdmaStartAddrOffset[3];
    MI_U16 u16DdaIniFactorHo;
    MI_U16 u16DdaIniFactorVe;
    MI_U16 u16DdaInWidth;
    MI_U16 u16DdaOutWidth;
    MI_U16 u16DdaInHeight;
    MI_U16 u16DdaOutHeight;
    MI_U32 u32HvspIniFactorHo;
    MI_U32 u32HvspIniFactorVe;
    MI_U16 u16HvspInWidth;
    MI_U16 u16HvspOutWidth;
    MI_U16 u16HvspInHeight;
    MI_U16 u16HvspOutHeight;
} MI_SCL_IMPL_BlockInfo_t;

struct MI_SCL_IMPL_BlockCfg_s
{
    MI_SCL_IMPL_BlockInfo_t astBlkInfo[30];
    MI_U16 u32BlockNum;
};

typedef struct MI_SCL_IMPL_BlockCfg_s MI_SCL_IMPL_BlockCfg_t;

struct MI_SCL_IMPL_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_SCL_DEV devId;
    MI_SCL_CHANNEL chnId;
    MI_SCL_ChannelAttr_t stSclChnAttr;
    MI_SCL_ChnParam_t stSclChnParam;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect;
    MI_U32 u32NeedUseHWOutPortMask;
    MI_BOOL bAttach;
    MI_BOOL bUseDMA;
    MI_BOOL bBlockBase;
    MI_BOOL bUseDDA;
    MI_U32 u32ResetDropCnt;
    MI_U32 u32ChnFrameIndex;
    MI_SCL_IMPL_InputRes_t stInputPortRes[1];
    MI_SCL_IMPL_OutputRes_t stOutputPortRes[3];
    CamOsAtomic_t stAtomTask;
    MI_SCL_IMPL_ChnDbgInfo_t stChnDbgInfo;
    MI_SCL_STRETCH_BUFF_CB_FUNC pfnDirectBuffCB;
    MHalSclOutputBufferConfig_t *pstSclOutBuffConfig;
    MI_SYS_WindowRect_t stChnZoomCropWin;
    MI_SCL_IMPL_TopRes_t stHalTopRes;
    MI_SCL_IMPL_PipeRes_t astHalPipeRes[11];
    MI_SCL_IMPL_SetPtsInfo_t stPtsInfo[7];
    MI_SCL_IMPL_BlockCfg_t astBlockCfg[11];
    MI_SCL_IMPL_BlockCfg_t astVBlockCfg[11];
    MI_U16 u16ZoomPortMask;
};

typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;

struct MI_SCL_IMPL_Histogram_s
{
    MI_U32 u32Histogram;
    MI_U8 u8Fenceid;
};

typedef struct MI_SCL_IMPL_Histogram_s MI_SCL_IMPL_Histogram_t;

struct MI_SCL_IMPL_HistogramFifo_s
{
    MI_SCL_IMPL_Histogram_t stHistogram[4];
};

typedef struct MI_SCL_IMPL_HistogramFifo_s MI_SCL_IMPL_HistogramFifo_t;

struct MI_SCL_IMPL_Pts_s
{
    MI_U32 u32Pts;
    MI_U8 u8Fenceid;
};

typedef struct MI_SCL_IMPL_Pts_s MI_SCL_IMPL_Pts_t;

struct MI_SCL_IMPL_PtsFifo_s
{
    MI_SCL_IMPL_Pts_t stPts[4];
};

typedef struct MI_SCL_IMPL_PtsFifo_s MI_SCL_IMPL_PtsFifo_t;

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
    MI_SCL_IMPL_ChnRes_t *pstChnRes[18];
    CamOsRwsem_t *pstChnnRwMutex[18];
    MI_SCL_DEV multiDevId;
    MI_SCL_DEV mainDevId;
    MI_U32 u32MultiDevNum;
    MI_U32 au32SubDevId[1];
    MI_S32 s32CmdqId;
    MI_BOOL bUsePreDevSram;
    MI_U32 u32UsePreDevSramChnNum;
    MI_BOOL bNeedIndividual;
    MI_U32 u32BindMringH26x;
    MI_U32 u32SquenceNumber;
    MI_U32 u32RingSclId;
    MI_U16 u16LastDequeFenceId;
    MI_BOOL bMVOPEnable;
    MI_BOOL bMVOPNeedEnable;
    MI_BOOL bMVOPReset;
    MI_PHY phyLastRingPoolBaseAddr;
    MI_BOOL bRotInit;
    MI_SCL_IMPL_HistogramFifo_t stHistogramFifo[3];
    MI_SCL_IMPL_PtsFifo_t stPtsFifo;
    MI_PHY aphyRamAddr[3];
    MI_U32 au32RamSize[3];
    MI_U16 au16RingLineCnt[3];
    MI_U16 au16RingMaxWidth[3];
};

typedef struct MI_SCL_IMPL_DevRes_s MI_SCL_IMPL_DevRes_t;

struct MI_SCL_IMPL_HWSclDbgAttr_s
{
    MI_BOOL bCrcCheck;
    MI_BOOL bEnableTileMode;
    MI_U16 u16RingLineCnt;
    MI_U16 u16RingMaxWidth;
    MHalSclFilter_e eMhalFilterType;
    MI_SCL_IMPL_ByteWriteInfo_t stByteWriteInstall;
    MI_BOOL bUp;
    MI_U8 *pu8HVsptablePath[1][2];
    MI_BOOL abTableEn[1];
};

typedef struct MI_SCL_IMPL_HWSclDbgAttr_s MI_SCL_IMPL_HWSclDbgAttr_t;

struct MI_SCL_IMPL_PatternCfg_s
{
    MI_BOOL bEnable;
    MHalSclPatgenType_t eType;
    MI_U16 u16Width;
    MI_U16 u16Height;
};

typedef struct MI_SCL_IMPL_PatternCfg_s MI_SCL_IMPL_PatternCfg_t;

struct MI_SCL_IMPL_GopDoctorCfg_s
{
    MI_U8 u8GopDevId;
    MI_BOOL bClear;
    MHalGopDoctorMode_e eSelectMode;
};

typedef struct MI_SCL_IMPL_GopDoctorCfg_s MI_SCL_IMPL_GopDoctorCfg_t;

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
    MI_U32 u32BaseFrameIdx;
    MI_SCL_IMPL_CallusermodeCfg_t stCmdqTimeoutDbgCfg[1];
    MI_U16 u16CpuMaskAffinity;
    MI_U32 u32threadPriority;
    MI_U32 u32CMDQ_SIZE;
    MI_BOOL bUseHwReset;
    MI_BOOL bDoubleVsyncDrop;
    MI_U64 u64PmTimeoutLatencyNS;
    MI_BOOL bEnable2LVScalingdown;
    MI_U8 u8ChnDbgLv[18][2];
    MI_SCL_IMPL_PatternCfg_t stPatternCfg;
    MI_U8 au8ChnMaxEnqTasks[18];
    HAL_SCL_UTILITY_CmdReg_t astDebugCmd[16];
};

typedef struct MI_SCL_IMPL_DevDbgAttr_s MI_SCL_IMPL_DevDbgAttr_t;

typedef enum
{
    E_MI_SCL_IMPL_IRQ_VSYNC = 0,
    E_MI_SCL_IMPL_IRQ_DONE = 1,
    E_MI_SCL_IMPL_IRQ_CRC_FAIL = 2,
    E_MI_SCL_IMPL_IRQ_DOUBLE_VSYNC = 3,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_0 = 4,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_1 = 5,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_2 = 6,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_3 = 7,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_4 = 8,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_5 = 9,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_6 = 10,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_7 = 11,
    E_MI_SCL_IMPL_IRQ_MATCHLINE_8 = 12,
    E_MI_SCL_IMPL_IRQ_MAX = 13,
} MI_SCL_IMPL_IrqType_e;

typedef enum
{
    E_MI_SCL_IMPL_ENTRY_IDLE = 0,
    E_MI_SCL_IMPL_ENTRY_WRITING = 1,
    E_MI_SCL_IMPL_ENTRY_DONE = 3,
    E_MI_SCL_IMPL_ENTRY_MAX = 4,
} MI_SCL_IMPL_EntryStatus_e;

typedef struct
{
    MI_U16 u16ProcCnt;
    MI_U16 u16IrqCnt[13];
    MI_U64 u64ProcTime;
    MI_U64 u64VsyncTime;
    MI_U64 u64CurProcDiffProcTime;
    MI_U64 u64AccProcDiffProcTime;
    MI_U64 u64CurVsyncDiffDoneTime;
    MI_U64 u64AccVsyncDiffDoneTime;
    MI_U16 u16SwFps100x;
    MI_U16 u16HwFps100x;
} MI_SCL_IMPL_IrqStat_t;

struct MI_SCL_IMPL_ClkConfig_s
{
    MI_BOOL bProcfsSetClk;
    MI_U32 u32CurClkRateHz;
};

typedef struct MI_SCL_IMPL_ClkConfig_s MI_SCL_IMPL_ClkConfig_t;

struct MI_SCL_IMPL_ModuleDbgAttr_s
{
    MI_BOOL bEnableMultiRing;
    MI_BOOL bDefaultDropFifoBuffer;
    MI_U32 u32MaxChnNum;
    MI_U32 u32CMDQDelayTimeNs;
    MI_BOOL bMultiCheck;
    MI_SCL_IMPL_DevDbgAttr_t stDevDbgAttr[3];
    MI_SCL_IMPL_HWSclDbgAttr_t stHWSclDbgAttr[3];
    MI_U32 u32DdaOutW;
    MI_U32 u32DdaOutH;
    MI_U8 au8Func[9];
    MI_BOOL bReqLen;
    MI_BOOL abMringFirst[11];
    MI_U64 u64MringLastPhyAddr;
    MI_U64 u64MringLastEndPhyAddr;
    MI_U32 u32DbgMsgLv;
    MI_BOOL bLimitRangeEn;
    MI_SCL_IMPL_ClkConfig_t stFclk1Cfg;
    MI_U64 au64PhyRingStartAddr[2];
    MI_U32 au32RingBufSize[2];
    MI_U32 au32FrameSize[2];
    MI_U8 u8MultiringRunPort;
};

typedef struct MI_SCL_IMPL_ModuleDbgAttr_s MI_SCL_IMPL_ModuleDbglAttr_t;

struct MI_SCL_IMPL_BindLockAttr_s
{
    MI_U32 u32BindRefCnt;
    MI_SYS_PixelFormat_e eLockPixel;
};

typedef struct MI_SCL_IMPL_BindLockAttr_s MI_SCL_IMPL_BindLockAttr_t;

struct MI_SCL_IMPL_IrqInfo_s
{
    MI_SCL_IMPL_IrqStat_t stIrqSt;
    MHalSclIrqEnableMode_e enIrqMode;
    MI_BOOL bIrqEn;
    MI_U64 u64CheckBit;
};

typedef struct MI_SCL_IMPL_IrqInfo_s MI_SCL_IMPL_IrqInfo_t;

struct MI_SCL_IMPL_ClkDescript_s
{
    MI_BOOL bEn;
    MI_U32 au32ClkRateHz[8];
    MI_U32 u32MaxClkIdx;
    void *pSclClkHandle;
    MI_U8 u8ExtClkNumerator;
    MI_U8 u8ExtClkDenominator;
    MI_U32 u32CurClkSourceRateHz;
    MI_SCL_IMPL_ClkConfig_t stSclClkCfg;
};

typedef struct MI_SCL_IMPL_ClkDescript_s MI_SCL_IMPL_ClkDescript_t;

struct MI_SCL_IMPL_ModulePlatformAttr_s
{
    void *pDevNodeHandle;
    MI_U32 au32SclIrqId[7];
    MI_SCL_IMPL_ClkDescript_t stSclClkDescript[3];
};

typedef struct MI_SCL_IMPL_ModulePlatformAttr_s MI_SCL_IMPL_PlatformAttr_t;

struct MI_SCL_IMPL_ModuleRes_s
{
    MI_SCL_IMPL_DevRes_t stDevRes[3];
    MI_SCL_IMPL_IsrAttr_t stSclIsrAttr[12];
    MI_U32 u32InitCnt;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_U32 u32HaveUsedHWScl;
    MI_U32 u32MultiRingIdleNum;
    MI_U32 u32MultiRingDisContinuos;
    MI_SCL_IMPL_EntryStatus_e aeEntryLastStatus[4];
    MI_U32 u32MaxSclSramW[3];
    MI_U32 u32IFCSclId;
    CamOsTsem_t stStretchBuffer_semLock;
    CamOsTsem_t u32DevCreateCnt_semlock;
    MI_U32 u32DevCreateCnt;
    MI_SCL_IMPL_BindLockAttr_t stJpeEmiLockAttr[3];
    MI_SCL_IMPL_IrqInfo_t astIrqInfo[7];
    struct CamOsListHead_t stretchBufferList;
    CamOsMemCache_t stInternalCachep;
    void *vDirectCmdqBuf;
    MI_U32 u32DirectCmdqBufCnt;
    MI_U32 u32BindHwAutoSyncLdc;
    MI_U8 u8UpdateTableId;
    MI_BOOL abForceUp[11];
    void *apvFilterTbl[18];
    MI_U32 au32FilterTblState[11];
    void *apvSramTblBuffer[11];
    MI_U32 au32SramTblCnt[11];
    CamOsTsem_t stDrvCfgSemaphore;
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr;
};

typedef struct MI_SCL_IMPL_ModuleRes_s MI_SCL_IMPL_ModuleRes_t;

struct MI_SCL_IMPL_MultiRingEntryInfoRes_s
{
    MI_U32 u32EntryFrameIdx;
    MI_U32 u32EntryChnIdx;
    MI_U32 u32EntryIdx;
    MI_U64 au64EntryStart[2];
    MI_U32 au32EntrySize[2];
    MI_U64 au64EntryAddr[2];
    MI_SCL_IMPL_EntryStatus_e eEntryStatus;
};

typedef struct MI_SCL_IMPL_MultiRingEntryInfoRes_s MI_SCL_IMPL_MultiRingEntryInfoRes_t;

struct MI_SCL_IMPL_MultiRingInfoRes_s
{
    MI_U16 u16LineCnt;
    MI_U16 u16FrameIdx;
    MI_U16 u16MultiRingFrameIdx;
    MI_U16 u16MultiRingChnIdx;
    MI_BOOL bMultiRingOn;
    MI_U32 u32PlaneNum;
    MI_SCL_IMPL_MultiRingEntryInfoRes_t stCurEntry;
    MI_SCL_IMPL_MultiRingEntryInfoRes_t astEntry[4];
};

typedef struct MI_SCL_IMPL_MultiRingInfoRes_s MI_SCL_IMPL_MultiRingInfoRes_t;

struct MI_SCL_IMPL_StringCfg_s
{
    MI_U32 argc;
    MI_U8 **argv;
};

typedef struct MI_SCL_IMPL_StringCfg_s MI_SCL_IMPL_StringCfg_t;

struct MI_SCL_IMPL_DebugfsOps_s
{
    MI_S32 (*fpPrepareInputTask)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_TaskPrepareRes_e *);
    MI_S32 (*fpPrepareOutTaskMetaInfo)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnOutputTaskInfo_t *, mi_sys_TaskPrepareRes_e *);
    MI_S32 (*fpEnqueOutputTask)(MI_SCL_IMPL_ChnRes_t *, mi_sys_TaskStatus_e);
    MI_S32 (*fpBarrierInputTask)(MI_SCL_IMPL_ChnRes_t *);
    MI_S32 (*fpCheckInputTask)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_TaskStatus_e *);
    MI_S32 (*fpCheckOutputTask)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnOutputTaskInfo_t *, mi_sys_TaskStatus_e);
    MI_S32 (*fpDequeOutputTask)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnOutputTaskInfo_t *);
    MI_S32 (*fpDumpCmdqTimeOutInfo)(MI_SCL_IMPL_DevRes_t *);
    MI_S32 (*fpCallBackEnterFuncDbg)(MI_SCL_IMPL_DbgCBFunc_t *);
};

typedef struct MI_SCL_IMPL_DebugfsOps_s MI_SCL_IMPL_DebugfsOps_t;

struct MI_SCL_IMPL_ProcfsOps_s
{
    MI_S32 (*OnSCL_IMPL_StopChannel)(MI_SCL_DEV, MI_SCL_CHANNEL);
    MI_S32 (*OnSCL_IMPL_StartChannel)(MI_SCL_DEV, MI_SCL_CHANNEL);
    MI_S32 (*OnSCL_IMPL_EnableOutputPort)(MI_SCL_DEV, MI_SCL_CHANNEL, MI_SCL_PORT);
    MI_S32 (*OnSCL_IMPL_DisableOutputPort)(MI_SCL_DEV, MI_SCL_CHANNEL, MI_SCL_PORT);
    MI_S32 (*OnSCL_IMPL_GetOutputPortParam)(MI_SCL_DEV, MI_SCL_CHANNEL, MI_SCL_PORT, MI_SCL_OutPortParam_t *);
    MI_S32 (*OnSCL_IMPL_SetOutputPortParam)(MI_SCL_DEV, MI_SCL_CHANNEL, MI_SCL_PORT, MI_SCL_OutPortParam_t *);
    MI_S32 (*OnSCL_IMPL_LockChn)(MI_SCL_IMPL_ChnRes_t *);
    MI_S32 (*OnSCL_IMPL_UnLockChn)(MI_SCL_IMPL_ChnRes_t *);
    MI_S32 (*OnSCL_TRANS_SysOutputTaskToCommonBufferInfo)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnOutputTaskInfo_t *, MI_SCL_IMPL_OutputRes_t *);
    MI_S32 (*OnSCL_TRANS_PixelToString)(MI_SYS_PixelFormat_e, char *);
    MI_S32 (*OnSCL_TRANS_BindTypeToString)(MI_SYS_BindType_e, char *);
    MI_U8 (*OnMHalSclReset)(void *);
    MI_BOOL (*OnSCL_DRVCFG_PatgenConfig)(MI_SCL_IMPL_ChnRes_t *, const MHalSclPatgenConfig_t *);
    MS_S32 (*OnMI_SCL_RegisterDbgCb)(MI_SCL_IMPL_DebugfsOps_t *);
    MS_S32 (*OnMI_SCL_UnRegisterDbgCb)(void);
    void (*OnMI_SCL_DRVCFG_TsemUp)(void);
    void (*OnMI_SCL_DRVCFG_TsemDown)(void);
    MI_U8 (*OnMI_SCL_DRVCFG_GetClkDescript)(MI_SCL_IMPL_ClkType_e, MI_SCL_IMPL_ClkDescript_t **);
    MI_U32 (*OnMI_SCL_DRVCFG_SetClkCfg)(MI_SCL_IMPL_ClkType_e, MI_SCL_IMPL_ClkConfig_t *);
    void (*OnHAL_SCL_CHIP_GetProcessCnt)(HAL_SCL_COMMON_InModeType_e, MI_U16 *);
    void (*OnSCL_HAL_GetMultiRingHwInfo)(MI_SCL_DEV);
    MI_U16 (*OnSCL_DRVCFG_ReadFence)(MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*OnMI_SCL_CHECK_DevChnCreate)(MI_SCL_DEV, MI_SCL_CHANNEL);
    void (*OnHAL_SCL_MODULE_SetPipeDbg)(MI_SCL_IMPL_ChnRes_t *, MHalSclDmaPort_e, MI_BOOL);
    MI_BOOL (*OnHAL_SCL_MODULE_GetPipeDbg)(MI_SCL_IMPL_ChnRes_t *, MHalSclDmaPort_e);
    MI_S32 (*OnSCL_DRVCFG_SetPtsEnable)(MI_SCL_IMPL_ChnRes_t *, MI_BOOL);
    void (*OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath)(MI_U32, MI_BOOL, MI_U8 *, MI_U8 *, MI_U8);
    void (*OnMI_SCL_DRVCFG_SplitString)(MI_U8 *, MI_SCL_IMPL_StringCfg_t *, MI_U32);
    MI_BOOL (*OnSCL_DRVCFG_GopDoctorConfig)(MI_SCL_IMPL_GopDoctorCfg_t *);
    HAL_SCL_CHIP_RamType_e (*OnHAL_SCL_PlATFORM_SupportEmiImi)(void);
};

typedef struct MI_SCL_IMPL_ProcfsOps_s MI_SCL_IMPL_ProcfsOps_t;

struct MI_SCL_IMPL_ModDbgParams_s
{
    MI_SCL_IMPL_ModuleRes_t *pstSclModRes;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    MI_SCL_IMPL_ProcfsOps_t *pstSclProcfsOps;
    MI_SCL_IMPL_DebugfsOps_t *pstSclDebugfsOps;
};

typedef struct MI_SCL_IMPL_ModDbgParams_s MI_SCL_IMPL_ModDbgParams_t;

extern MI_SCL_IMPL_ModuleRes_t g_stSclModRes;

extern MI_SCL_IMPL_ModDbgParams_t *gp_stSclModDbgParams;

#endif
