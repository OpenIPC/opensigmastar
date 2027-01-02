#ifndef _MI_VPE_IMPL_INTERNAL_H_
#define _MI_VPE_IMPL_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mhal_common.h"
#include "mhal_vpe.h"
#include "mhal_vpe_isp.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vpe_datatype.h"

struct CamOsListHead_t;

typedef enum
{
    E_MI_VPE_CHANNEL_STATUS_INITED = 0,
    E_MI_VPE_CHANNEL_STATUS_START = 1,
    E_MI_VPE_CHANNEL_STATUS_STOP = 2,
    E_MI_VPE_CHANNEL_STATUS_DESTROYED = 3,
    E_MI_VPE_CHANNEL_STATUS_NUM = 4,
} mi_vpe_ChannelStatus_e;

typedef enum
{
    E_MI_VPE_ZOOM_STATUS_INVALID = 0,
    E_MI_VPE_ZOOM_STATUS_START = 1,
    E_MI_VPE_ZOOM_STATUS_NEEDCHANGE_SNR = 2,
    E_MI_VPE_ZOOM_STATUS_STOP = 3,
    E_MI_VPE_ZOOM_STATUS_NUM = 4,
} mi_vpe_PortZoomStatus_e;

typedef enum
{
    E_MI_VPE_PORT_ZOOM_NULL = 0,
    E_MI_VPE_PORT_ZOOM_INCREASE_MODE = 1,
    E_MI_VPE_PORT_ZOOM_DECLINE_MODE = 2,
    E_MI_VPE_PORT_ZOOM_DIRECT_MODE = 3,
    E_MI_VPE_PORT_ZOOM_MAX_MODE = 4,
} mi_vpe_PortZoomMode_e;

typedef struct
{
    MI_U8 High_Iir[16][5];
    MI_U8 Low_Iir[16][5];
    MI_U8 Luma[16][4];
    MI_U8 Sobel_V[16][5];
    MI_U8 Sobel_H[16][5];
    MI_U8 Ysat[16][3];
} mi_vpe_AfStatsOneRow_t;

struct mi_vpe_common_InputtaskInfo_s
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_FrameScanMode_e eFrameScanMode;
    MI_SYS_FieldType_e eFieldType;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_SYS_WindowRect_t stContentCropWindow;
};

typedef struct mi_vpe_common_InputtaskInfo_s mi_vpe_common_InputtaskInfo_t;

typedef struct
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MS_U64 u64MetaInfo;
    void *pVirAddr[3];
    MI_PHY phyAddr[3];
    MI_U32 u32Stride[3];
} mi_vpe_InBuffInfo_t;

struct MI_VPE_InternalCallBackParam_s
{
    MI_VPE_CallBackParam_t stCallBackParam;
    struct CamOsListHead_t stCallBackList;
};

typedef struct MI_VPE_InternalCallBackParam_s MI_VPE_InternalCallBackParam_t;

typedef struct
{
    MI_BOOL bStatus;
    MI_U16 u16DropFence;
} mi_vpe_DropFenceInfo_t;

struct mi_vpe_MutexInfo_s
{
    const MI_U8 *s8DownFunction;
    MI_U32 u32DownLine;
    MI_U64 u64DownTime;
    const MI_U8 *s8UpFunction;
    MI_U32 u32UpLine;
    MI_U64 u64UpTime;
};

typedef struct mi_vpe_MutexInfo_s mi_vpe_MutexInfo_t;

struct mi_vpe_DumpTaskList_s
{
    struct CamOsListHead_t stDumpTaskList;
    MI_U8 FileName[128];
    MI_PHY phyBuffAddr;
    MI_U32 u32BufSize;
};

typedef struct mi_vpe_DumpTaskList_s mi_vpe_DumpTaskList_t;

struct mi_vpe_DbgFunc_s
{
    MI_U64 u64EnterTime;
    MI_U64 u64DoneTime;
    MI_U64 u64Cnt;
    MI_U64 u64LastRewindTime;
};

typedef struct mi_vpe_DbgFunc_s mi_vpe_DbgFunc_t;

struct mi_vpe_TaskDebugInfo_s
{
    MI_U32 u32TaskIsrCnt;
    MI_U64 u64TaskEnquTime;
    MI_BOOL bSclUsed;
};

typedef struct mi_vpe_TaskDebugInfo_s mi_vpe_TaskDebugInfo_t;

struct MI_VPE_PortDebugInfo_s
{
    CamOsAtomic_t stAtomTask;
    MI_U32 u32OutbufStride;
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
    MI_U16 u16LastWidth;
    MI_U16 u16LastHeight;
    MI_U32 u32DbgLv;
    MI_BOOL bProtectBuff;
    MI_BOOL bProcSetProtect;
    char sIPClientId[128];
    MI_BOOL bPreviewByPanel;
};

typedef struct MI_VPE_PortDebugInfo_s MI_VPE_PortDebugInfo_t;

struct MI_VPE_PassDebugInfo_s
{
    mi_vpe_DbgFunc_t stPrePareFuncDbg;
    mi_vpe_DbgFunc_t stEnqueFuncDbg;
    mi_vpe_DbgFunc_t stBarierFuncDbg;
    mi_vpe_DbgFunc_t stCheckInCnt;
    mi_vpe_DbgFunc_t stCheckOutCnt;
    mi_vpe_DbgFunc_t stDequeFuncDbg;
    MI_U32 last_jiffies;
    CamOsAtomic_t stAtomTask;
    MI_U64 u64DropTaskCnt;
    MI_U16 u16DumpTaskFileNum;
    MI_U32 u32Dbglev;
    MI_BOOL bClearBindQ;
    MI_U64 u64LastTaskDoneTime;
    MI_U32 u32Atom0Cnt;
    MI_U32 u32EnqueOutTaskNullCnt;
    MI_BOOL bDebugInputAlign;
    MI_SYS_FrameBufExtraConfig_t stInputAlign;
    MI_BOOL bClearInputBuffer;
    MI_BOOL bClearDoneBuffer;
};

typedef struct MI_VPE_PassDebugInfo_s MI_VPE_PassDebugInfo_t;

struct MI_VPE_PortInfo_s
{
    MI_BOOL bEnable;
    MI_SYS_WindowSize_t stPortSize;
    MI_SYS_PixelFormat_e ePixelFormat;
};

typedef struct MI_VPE_PortInfo_s MI_VPE_PortInfo_t;

typedef enum
{
    E_MI_VPE_PORT_VENC_JPEG = 1,
    E_MI_VPE_PORT_VENC_ES = 2,
    E_MI_VPE_PORT_BACKEND_MAX = 255,
} MI_VPE_PortBackEndType_e;

struct MI_VPE_SclPortRes_s
{
    MI_BOOL bEnable;
    MI_U8 u8PortId;
    MI_VPE_PortMode_t stPortMode;
    MI_VPE_PortMode_t stMutexPortMode;
    MI_VPE_PortMode_t stRealPortMode;
    MI_SYS_WindowRect_t stPortCrop;
    MI_SYS_WindowRect_t stMutexPortCrop;
    MI_SYS_WindowRect_t stRealPortCrop;
    MI_BOOL bSetPortCrop;
    MI_SYS_WindowRect_t stShowPosition;
    MI_SYS_WindowRect_t stMutexShowPosition;
    MI_SYS_WindowSize_t stHVSPInSize;
    MHalVpeWDMAType_e eWdmaType;
    MI_VPE_PortBackEndType_e ePortBackEndType;
    MI_U16 u16RealMatchLine;
    MI_PHY phyZoomTableAddr;
    MI_VPE_ZoomEntry_t *pVirZoomTable;
    MI_U32 u32EntryNum;
    MI_U32 u32CurZoomIndex;
    MI_U32 u32NextZoomIndex;
    mi_vpe_PortZoomStatus_e eZoomStatus;
    MI_VPE_ZoomAttr_t stZoomAttr;
    MI_U16 u16ZoomChangeSnrTaskFence;
    mi_vpe_PortZoomMode_e eZoomMode;
    MI_BOOL bStartFirst;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_BOOL bPortCropEnable;
};

typedef struct MI_VPE_SclPortRes_s MI_VPE_SclPortRes_t;

struct MI_VPE_SclRes_s
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    void *pSclCtx;
    MI_BOOL bUsed;
    MI_U32 u32SclOutPutMode;
    MHalVpeSclInputSizeConfig_t stSclInputCfg;
    MI_BOOL bUseMDWIN;
    MI_BOOL bUseDMA;
    MI_U64 u64SclProcessMaxTime;
    MHalVpeWDMAType_e eM2MScldmaType;
    MI_SYS_FrameData_PhySignalType eSclInputPhySignalType;
    MI_VPE_SclPortRes_t stSclPortRes[3];
};

typedef struct MI_VPE_SclRes_s MI_VPE_SclRes_t;

struct MI_VPE_SclPassRes_s
{
    mi_vpe_InBuffInfo_t stRealSrcWin;
    MI_VPE_SclRes_t stSclRes;
    MI_U32 u32VifChn;
    MI_VPE_PortDebugInfo_t stPortDebugInfo[3];
    MI_VPE_PassDebugInfo_t stPassDebugInfo;
    MI_BOOL bEnInput[3];
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
};

typedef struct MI_VPE_SclPassRes_s MI_VPE_SclPassRes_t;

struct MI_VPE_SclRealPassRes_s
{
    mi_vpe_InBuffInfo_t stRealSrcWin;
    mi_vpe_common_InputtaskInfo_t stInputTaskInfo;
    MI_U32 u32VifChn;
    MI_VPE_SclRes_t stSclRes;
    MI_BOOL bActEn;
    MI_VPE_PortInfo_t stIspPortRes;
    MI_VPE_PortInfo_t stIrPortRes;
    MI_VPE_PortInfo_t stVirPortRes;
    MI_U64 u64IspProcessMaxTime;
    MI_VPE_PortDebugInfo_t stPortDebugInfo[8];
    MI_VPE_PassDebugInfo_t stPassDebugInfo;
    MI_BOOL bEnInput[3];
};

typedef struct MI_VPE_SclRealPassRes_s MI_VPE_SclRealPassRes_t;

struct MI_VPE_LdcPassRes_s
{
    MI_BOOL bPortEn;
    MI_BOOL bLdcCreat;
    mi_sys_PassSkipMode_e eLdcSkipMode;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    MI_VPE_PassDebugInfo_t stPassDebugInfo;
    MI_VPE_PortDebugInfo_t stPortDebugInfo;
    MI_BOOL bEnInput[3];
};

typedef struct MI_VPE_LdcPassRes_s MI_VPE_LdcPassRes_t;

struct MI_VPE_PortRes_s
{
    MI_BOOL bEnable;
    MI_U8 u8PassId;
    MI_U8 u8PassPortId;
    MI_U8 u8MhalSclId;
};

typedef struct MI_VPE_PortRes_s MI_VPE_PortRes_t;

struct MI_VPE_MhalSclPort_s
{
    MI_BOOL bEnable;
    MI_U8 u8PassId;
    MI_U8 u8PassPortId;
    MI_U8 u8ModulePortId;
};

typedef struct MI_VPE_MhalSclPort_s MI_VPE_MhalSclPort_t;

struct MI_VPE_SubChnInfo_s
{
    MI_BOOL bUsed;
    MI_U32 u32SensorBindMask;
    MI_VPE_CHANNEL MainChnId;
};

typedef struct MI_VPE_SubChnInfo_s MI_VPE_SubChnInfo_t;

struct MI_VPE_Internal_ChnAttr_s
{
    MI_U16 u16MaxW;
    MI_U16 u16MaxH;
    MI_SYS_PixelFormat_e ePixFmt;
    MI_VPE_HDRType_e eHDRType;
    MI_BOOL bNrEn;
    MI_BOOL bEdgeEn;
    MI_BOOL bEsEn;
    MI_BOOL bContrastEn;
    MI_BOOL bUvInvert;
    MI_BOOL bRotation;
    MI_VPE_RunningMode_e eRunningMode;
    MI_VPE_IspInitPara_t tIspInitPara;
    MI_VPE_LdcAttr_t stLdcAttr;
    MI_BOOL bEnLdc;
    MI_U32 u32ChnPortMode;
    MI_U32 u32ChannelNum;
    MI_U32 u32SensorBindMask;
    MI_U32 u32Sync3AType;
    MI_BOOL bForceOutputBufBeforeLDC;
};

typedef struct MI_VPE_Internal_ChnAttr_s MI_VPE_Internal_ChnAttr_t;

struct MI_VPE_ChnRes_s
{
    MI_VPE_PortRes_t stPortRes[8];
    MI_VPE_MhalSclPort_t stMhalSclPortInfo[3];
    MI_VPE_SclRealPassRes_t stSclRealPassRes;
    MI_VPE_LdcPassRes_t stLdcPassRes;
    MI_VPE_SclPassRes_t stSclFramePassRes;
    MI_VPE_SclPassRes_t stSclYuvRealRes;
    MI_BOOL bStart;
    MI_BOOL bCreated;
    mi_vpe_ChannelStatus_e eStatus;
    MI_VPE_CHANNEL VpeCh;
    void *pIqCtx;
    MI_BOOL bSetParam;
    MI_BOOL bSetShowPosition;
    MI_VPE_Internal_ChnAttr_t stChnnAttr;
    MI_VPE_ChannelPara_t stChnnPara;
    MI_VPE_ChannelPara_t stMutexChnnPara;
    MI_PHY u64PhyAddrOffset[3];
    MI_SYS_WindowRect_t stCropWin;
    MI_SYS_WindowRect_t stMutexCropWin;
    MI_SYS_WindowRect_t stRealHWCrop;
    MI_SYS_Rotate_e eRotationType;
    MI_SYS_Rotate_e eMutexRotationType;
    MI_SYS_Rotate_e eRealRotationType;
    MI_BOOL bRealIspMirror;
    MI_BOOL bRealIspFlip;
    void *pIspCtx[3];
    void *pIspPipe2Ctx;
    MHalVpeIspInputConfig_t stRealIspInputCfg;
    void *pvirSetIspData;
    void *pvirGetIspData;
    void *pstIspAfInfo;
    MI_U32 u32IspAFInfoSize;
    MI_U32 u32Gardient;
    MI_U32 u32LastGardient;
    MI_U32 u32QpHistogram[8];
    MI_U32 u32LastQpHistogram[8];
    mi_vpe_MutexInfo_t stChnMutexInfo[2];
    MI_U32 u32CurVsyncNum;
    MI_U32 u32EndVsyncNum;
    MI_U32 u64ChnFrameCnt;
    MI_U32 u32DropEndCnt;
    MI_S8 s8FilePath[32];
    MI_BOOL bOnlyDumpResChange;
    MI_S32 bDumpPort;
    MI_U32 u32VirtualPortNum;
    MI_U32 u32VirPort[1];
    MI_S32 s32VirSrcPort[1];
};

typedef struct MI_VPE_ChnRes_s MI_VPE_ChnRes_t;

struct MI_VPE_IsrAttr_s
{
    MI_U32 u32IrqNum;
    MI_U32 u32IrqEnMode;
    MI_BOOL bEnIrq;
    MI_U32 u32VsyncCnt;
    MI_U32 u32FrameDoneCnt;
    MI_U32 u32ChnNum;
    MI_U32 u32FrameDropCnt;
    MI_U64 u64FrameDoneTime;
    MI_U32 u32LowLatencyIsrCnt[3];
};

typedef struct MI_VPE_IsrAttr_s MI_VPE_IsrAttr_t;

struct MI_VPE_DevDbgAttr_s
{
    MI_U32 u32Dbglev;
    MI_BOOL bPassUseCmdq[4];
    MHalSclOutputMode_e eSclLevelMode;
    MI_SYS_PixelFormat_e eSclRdmaPixel;
    MI_BOOL bProtectBuff;
    MI_S8 s8ProtectBuffName[64];
    MI_U32 u32ProtectBuffSize;
    char s8IPClientId[128];
    MI_PHY phyProtectBuff;
    MI_U16 u16HalSclDbgLevel;
    MI_U16 u16HalIspDbgLevel;
    MI_U16 u16PassIrqMode[4];
};

typedef struct MI_VPE_DevDbgAttr_s MI_VPE_DevDbgAttr_t;

struct MI_VPE_CallBackList_s
{
    struct CamOsListHead_t stCBListHead;
    CamOsSpinlock_t stCBSpinLock;
};

typedef struct MI_VPE_CallBackList_s MI_VPE_CallBackList_t;

struct MI_VPE_DevRes_s
{
    MI_VPE_DevDbgAttr_t stDevDbgAttr;
    MI_VPE_CallBackList_t stCallBackList[2];
    MI_U32 u32MagicNumber;
    MI_U8 u8InitCnt;
    MI_U8 u8DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_VPE_ChnRes_t astChnRes[3];
    MI_VPE_SubChnInfo_t astSubChnInfo[3];
    MI_BOOL bSupportIrq;
    MI_VPE_IsrAttr_t stSclRealIsr;
    MI_VPE_IsrAttr_t stIspIsr;
    MI_VPE_IsrAttr_t stSclRdmaIsr;
    MI_VPE_IsrAttr_t stSclYuvRealIsr;
    MHalVpeSclIrq_t stSclRealIrqMode;
    MHalVpeSclIrq_t stSclYuvRealIrqMode;
    MHalVpeSclIrq_t stSclRdmaIrqMode;
    MHalVpeIrqStatus_e eSCLRealIrqStatus;
    MHalVpeIspIrqStatus_e eIspIrqStatus;
    MI_U64 u64SclDonePts;
    MI_U64 u64SclLowLatencyDoneTime;
    MI_U64 u64IspDonePts;
    MI_U64 u64LdcFrameDoneTime;
    MI_BOOL bHaveCreatRealTimeChn;
    MI_U8 u8CreateChnlNum;
    mi_vpe_DropFenceInfo_t stSclRealDropFence[8];
    mi_vpe_DropFenceInfo_t stIspDropFence[8];
    MHAL_CMDQ_CmdqInterface_t *pstSclRealCmdQInf;
    MI_U32 u32PointLine;
    MI_U8 u8InitAtomValue[4];
    CamOsTsem_t stSetIspDataMutex[3];
    CamOsTsem_t stGetIspDataMutex[3];
    CamOsTcond_t stIspWaitDone;
    CamOsMemCache_t stTaskInfoMemCach;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_PHY phyPreviewBuff;
    MI_U32 u32PanelRegWriteOnce;
    CamOsTimer_t MainScl_fake_isr;
    CamOsTimer_t SubScl_fake_isr;
    CamOsTimer_t Isp_fake_isr;
    MI_U32 u32AllocSramSize;
    MI_BOOL bNeedSram;
    MI_U32 u32UseSramChnNum;
    MI_BOOL bUsePreDevSram;
    MI_U32 u32UsePreDevSramChnNum;
    MI_U32 u32SquenceNumber;
    MI_U32 u32RingSclId;
};

typedef struct MI_VPE_DevRes_s MI_VPE_DevRes_t;

struct MI_VPE_ModRes_s
{
    MI_BOOL bInit;
    MI_VPE_DevRes_t stDevRes;
};

typedef struct MI_VPE_ModRes_s MI_VPE_ModRes_t;

#endif
