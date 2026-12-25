#ifndef _MI_SCL_IMPL_DATATYPE_H_
#define _MI_SCL_IMPL_DATATYPE_H_

#include "../../interface/include/scl/mi_scl_internal_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../linux/init/scl/scl_init.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "hal_common/ifado/hal_scl_platform.h"
#include "hal_common/ifado/hal_scl_utility.h"
#include "hal_common/mhal_vpe.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_datatype.h"

struct CamOsListHead_t;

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

struct MI_SCL_IMPL_StretchBufList_s
{
    struct CamOsListHead_t stListNode;
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;
    MI_PHY phyInputBufferAddr;
    MI_PHY PhyOutputBufferAddr;
    MI_SCL_OutPortParam_t stOutputParam;
    mi_scl_StretchBufParam_t stStretchParam;
    MI_SCL_STRETCH_BUFF_CB_FUNC pfnCBFunction;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect;
    void *pUserData;
};

typedef struct MI_SCL_IMPL_StretchBufList_s MI_SCL_IMPL_StretchBufList_t;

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
    MI_BOOL bCrcCheck;
    MI_SCL_IMPL_PlaneBuffInfo_t stPlaneBuffInfo[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_PHY phyFbcTableAddr[2];
    MI_U32 u32FbcTableSize[2];
    MI_SYS_RAM_e eRam;
    MI_U32 u32SequenceNumber;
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
    MI_S32 bDumpPort;
    MI_BOOL bOnlyDumpResChange;
    MI_BOOL bAvgMode;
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
    MHalVpeSclFilter_e eMhalFilterType;
    MI_U16 u16RingLineCnt;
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
    MHalVpeSclMapConfig_t stMap;
    MHalVpeSclPatgenConfig_t stPatCfg;
    MI_U16 u16PatToggle;
    MI_BOOL bPatChange;
    MI_BOOL bReserved;
    MI_BOOL bOneLevel;
    MI_BOOL bInModeChange;
    MI_BOOL bVdaChange;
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
    MHalVpeSclFilter_e eMhalFilterType;
    MI_SYS_PixelFormat_e eFormat;
    MI_SYS_CompressMode_e eCompress;
    MHalVpeWDMAType_e eWdmaType;
    MHalSclEncDevice_e eEncDevNum;
    MHalVpeSclCrcMode_e eCrc;
    MI_U16 u16MatchLine;
    MI_BOOL bLdcFirstInit;
};

typedef struct MI_SCL_IMPL_PipeAttr_s MI_SCL_IMPL_PipeAttr_t;

struct MI_SCL_IMPL_2LVScalingCfg_s
{
    MI_BOOL bEn;
    MI_U16 u16FirstInW;
    MI_U16 u16FirstInH;
    MI_U16 u16FirstOutW;
    MI_U16 u16FirstOutH;
    MI_BOOL bFirstHEn;
    MI_BOOL bFirstVEn;
    MI_U32 u32FirstHRatio;
    MI_U32 u32FirstVRatio;
    MI_U16 u16SecondInW;
    MI_U16 u16SecondInH;
    MI_U16 u16SecondOutW;
    MI_U16 u16SecondOutH;
    MI_BOOL bSecondHEn;
    MI_BOOL bSecondVEn;
    MI_U32 u32SecondHRatio;
    MI_U32 u32SecondVRatio;
};

typedef struct MI_SCL_IMPL_2LVScalingCfg_s MI_SCL_IMPL_2LVScalingCfg_t;

struct MI_SCL_IMPL_PipeRes_s
{
    MI_U16 u16Plane;
    MI_BOOL bChange;
    MI_SCL_IMPL_PipeAttr_t stAttr;
    MI_BOOL bJpeUnlock;
    MI_BOOL bVencUnlock;
    MHalVpeDdaHvspConfig_t stDdaHvspCfg;
    HAL_SCL_COMMON_LineOffsetConfig_t stLineOffset;
    MI_U32 u32Reserved0;
    MI_SCL_IMPL_2LVScalingCfg_t st2LVCfg;
    MI_BOOL bPortEn;
};

typedef struct MI_SCL_IMPL_PipeRes_s MI_SCL_IMPL_PipeRes_t;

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
    MI_U32 u32ResetDropCnt;
    MI_U32 u32ChnFrameIndex;
    MI_SCL_IMPL_InputRes_t stInputPortRes[1];
    MI_SCL_IMPL_OutputRes_t stOutputPortRes[3];
    CamOsAtomic_t stAtomTask;
    MI_SCL_IMPL_ChnDbgInfo_t stChnDbgInfo;
    MI_SCL_STRETCH_BUFF_CB_FUNC pfnDirectBuffCB;
    MHalVpeSclOutputBufferConfig_t *pstSclOutBuffConfig;
    MI_SYS_WindowRect_t stChnZoomCropWin;
    MI_SCL_IMPL_TopRes_t stHalTopRes;
    MI_SCL_IMPL_PipeRes_t astHalPipeRes[11];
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
    MI_SCL_IMPL_ChnRes_t *pstChnRes[6];
    CamOsRwsem_t *pstChnnRwMutex[6];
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
    MI_U32 u32MaxSclRamSize[3];
    MI_PHY phyLastRingPoolBaseAddr;
};

typedef struct MI_SCL_IMPL_DevRes_s MI_SCL_IMPL_DevRes_t;

struct MI_SCL_IMPL_HWSclDbgAttr_s
{
    MI_BOOL bCrcCheck;
    MI_BOOL bEnableTileMode;
    MI_U16 u16RingLineCnt;
    MHalVpeSclFilter_e eMhalFilterType;
    MI_SCL_IMPL_ByteWriteInfo_t stByteWriteInstall;
    MI_BOOL bHvspUp;
    char *apHvspFilePath[2];
};

typedef struct MI_SCL_IMPL_HWSclDbgAttr_s MI_SCL_IMPL_HWSclDbgAttr_t;

struct MI_SCL_IMPL_PatGenDbgAttr_s
{
    MI_BOOL bPatternEn;
    MI_U32 u32PatternMode;
    MI_SYS_WindowSize_t stPatSize;
};

typedef struct MI_SCL_IMPL_PatGenDbgAttr_s MI_SCL_IMPL_PatGenDbgAttr_t;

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
    MI_U8 u8ChnDbgLv[6][2];
    MI_SCL_IMPL_PatGenDbgAttr_t stPatGenAttr;
    MI_U8 au8ChnMaxEnqTasks[6];
    MI_U32 u32MultiringPatchID;
};

typedef struct MI_SCL_IMPL_DevDbgAttr_s MI_SCL_IMPL_DevDbgAttr_t;

typedef enum
{
    E_MI_SCL_IMPL_IRQ_VSYNC = 0,
    E_MI_SCL_IMPL_IRQ_DONE = 1,
    E_MI_SCL_IMPL_IRQ_CRC_FAIL = 2,
    E_MI_SCL_IMPL_IRQ_MAX = 3,
} MI_SCL_IMPL_IrqType_e;

typedef enum
{
    E_MI_SCL_IMPL_FUNC_RESET = 0,
    E_MI_SCL_IMPL_FUNC_JPE2SC_RDY = 1,
    E_MI_SCL_IMPL_FUNC_VEN2SC_RDY = 2,
    E_MI_SCL_IMPL_FUNC_DDA_EN = 3,
    E_MI_SCL_IMPL_FUNC_DDA_HTH_MULT = 4,
    E_MI_SCL_IMPL_FUNC_DDA_HTH_DIV = 5,
    E_MI_SCL_IMPL_FUNC_DDA_VTH_MULT = 6,
    E_MI_SCL_IMPL_FUNC_DDA_VTH_DIV = 7,
    E_MI_SCL_IMPL_FUNC_MAX = 8,
} MI_SCL_IMPL_FuncType_e;

typedef struct
{
    MI_U16 u16ProcCnt;
    MI_U16 u16IrqCnt[E_MI_SCL_IMPL_IRQ_MAX];
    MI_U64 u64ProcTime;
    MI_U64 u64VsyncTime;
    MI_U64 u64CurProcDiffProcTime;
    MI_U64 u64AccProcDiffProcTime;
    MI_U64 u64CurVsyncDiffDoneTime;
    MI_U64 u64CurVsyncDiffVsyncTime;
    MI_U64 u64CurDoneDiffVsyncTime;
    MI_U64 u64AccVsyncDiffDoneTime;
    MI_U16 u16SwFps100x;
    MI_U16 u16HwFps100x;
} MI_SCL_IMPL_IrqStat_t;

struct MI_SCL_IMPL_ClkConfig_s
{
    MI_U32 au32ClkRateHz[8];
    MI_U32 u32ClkIdx;
    MI_U32 u32MaxClkIdx;
    void *pSclClkHandle;
};

typedef struct MI_SCL_IMPL_ClkConfig_s MI_SCL_IMPL_ClkConfig_t;

struct MI_SCL_IMPL_ModuleDbgAttr_s
{
    MI_BOOL bEnableMultiRing;
    MI_BOOL bDefaultDropFifoBuffer;
    MI_U32 u32MaxChnNum;
    MI_U32 u32CMDQDelayTimeNs;
    MI_SCL_IMPL_DevDbgAttr_t stDevDbgAttr[2];
    MI_SCL_IMPL_HWSclDbgAttr_t stHWSclDbgAttr[3];
    MI_U32 u32DdaOutW;
    MI_U32 u32DdaOutH;
    MI_U8 au8Func[8];
    MI_U8 u8HvspBypassEn;
    MI_BOOL bReqLen;
    MI_BOOL abMringFirst[11];
    MI_U64 u64MringStartAddr;
    MI_U64 u64MringEndAddr;
    MI_U32 u32DbgMsgLv;
    MI_BOOL bLimitRangeEn;
    MI_U32 u32SclClk;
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
    MHalVpeIrqEnableMode_e enIrqMode;
    MI_BOOL bIrqEn;
    MI_U64 u64CheckBit;
};

typedef struct MI_SCL_IMPL_IrqInfo_s MI_SCL_IMPL_IrqInfo_t;

typedef enum
{
    E_MI_SCL_IMPL_CLKTYPE_FCLK1 = 0,
    E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF = 1,
    E_MI_SCL_IMPL_CLKTYPE_FCLK2 = 2,
    E_MI_SCL_IMPL_CLKTYPE_MAX_NUM = 3,
} MI_SCL_IMPL_ClkType_e;

struct MI_SCL_IMPL_ModulePlatformAttr_s
{
    void *pDevNodeHandle;
    MI_U32 au32SclIrqId[4];
    MI_SCL_IMPL_ClkConfig_t astSclClkCfg[E_MI_SCL_IMPL_CLKTYPE_MAX_NUM];
};

typedef struct MI_SCL_IMPL_ModulePlatformAttr_s MI_SCL_IMPL_PlatformAttr_t;

struct MI_SCL_IMPL_ModuleRes_s
{
    MI_SCL_IMPL_DevRes_t stDevRes[2];
    MI_SCL_IMPL_IsrAttr_t stSclIsrAttr[11];
    MI_U32 u32InitCnt;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_U32 u32HaveUsedHWScl;
    MI_U32 u32MaxSclSramW[3];
    MI_U32 u32IFCSclId;
    CamOsTsem_t stStretchBuffer_semLock;
    CamOsTsem_t u32DevCreateCnt_semlock;
    MI_U32 u32DevCreateCnt;
    MI_SCL_IMPL_BindLockAttr_t stJpeEmiLockAttr[3];
    MI_SCL_IMPL_IrqInfo_t astIrqInfo[4];
    struct CamOsListHead_t stretchBufferList;
    CamOsMemCache_t stInternalCachep;
    void *vDirectCmdqBuf;
    MI_U32 u32DirectCmdqBufCnt;
    MI_U32 u32BindHwAutoSyncLdc;
    MI_BOOL abForceUp[11];
    void *apvFilterTbl[14];
    MI_U32 au32FilterTblState[11];
    void *apvSramTblBuffer[11];
    MI_U32 au32SramTblCnt[11];
    CamOsTsem_t stDrvCfgSemaphore;
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr;
};

typedef struct MI_SCL_IMPL_ModuleRes_s MI_SCL_IMPL_ModuleRes_t;

struct MI_SCL_IMPL_MultiRingInfoRes_s
{
    MI_U16 u16LineCnt;
    MI_U32 u32Status;
    MI_U32 u32ChnIdx;
    MI_U32 u32FrmIdx;
    MI_BOOL bValid;
    MI_U32 u32EntryIdx;
    MI_U32 u32YAddr;
    MI_U32 u32CAddr;
    MI_U32 u32YStart;
    MI_U32 u32YSize;
    MI_U32 u32CStart;
    MI_U32 u32CSize;
};

typedef struct MI_SCL_IMPL_MultiRingInfoRes_s MI_SCL_IMPL_MultiRingInfoRes_t;

struct MI_SCL_IMPL_DebugfsOps_s
{
    MI_S32 (*fpPrepareInputTask)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_TaskPrepareRes_e *);
    MI_S32 (*fpPrepareOutTaskMetaInfo)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnOutputTaskInfo_t *, mi_sys_TaskPrepareRes_e *);
    MI_S32 (*fpEnqueOutputTask)(MI_SCL_IMPL_ChnRes_t *, mi_sys_TaskStatus_e);
    MI_S32 (*fpBarrierInputTask)(MI_SCL_IMPL_ChnRes_t *);
    MI_S32 (*fpDequeInputTask)(MI_SCL_IMPL_ChnRes_t *, mi_sys_ChnInputTaskInfo_t *);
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
    MI_U8 (*OnMHalVpeSclReset)(void *);
    MI_BOOL (*OnSCL_DRVCFG_PatgenConfig)(MI_SCL_IMPL_ChnRes_t *, const MHalVpeSclPatgenConfig_t *);
    MS_S32 (*OnMI_SCL_RegisterDbgCb)(MI_SCL_IMPL_DebugfsOps_t *);
    MS_S32 (*OnMI_SCL_UnRegisterDbgCb)(void);
    void (*OnMI_SCL_DRVCFG_TsemUp)(void);
    void (*OnMI_SCL_DRVCFG_TsemDown)(void);
    MI_SCL_IMPL_ClkConfig_t *(*OnMI_SCL_DRVCFG_GetClkCfg)(MI_SCL_IMPL_ClkType_e);
    MI_S32 (*OnMI_SCL_DRVCFG_SetClkGear)(MI_SCL_IMPL_ClkType_e, MI_U32);
    void (*OnHAL_SCL_CHIP_GetProcessCnt)(HAL_SCL_COMMON_InModeType_e, MI_U16 *);
    void (*OnSCL_HAL_GetMultiRingHwInfo)(MI_SCL_IMPL_MultiRingInfoRes_t *);
    MI_U16 (*OnSCL_DRVCFG_ReadFence)(MHAL_CMDQ_CmdqInterface_t *);
    void (*OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath)(MI_U16, MI_BOOL, const char *, const char *);
    MI_S32 (*OnMI_SCL_CHECK_DevChnCreate)(MI_SCL_DEV, MI_SCL_CHANNEL);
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
