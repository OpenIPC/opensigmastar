#ifndef _IMPL_VPE_MI_VPE_IMPL_INTERNAL_H_
#define _IMPL_VPE_MI_VPE_IMPL_INTERNAL_H_

#include "mi_sys_internal.h"
#include "mhal_cmdq.h"
#include "mhal_common.h"
#include "mhal_vpe_isp.h"
#include "mhal_vpe.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vpe_datatype.h"

typedef enum
{
    E_MI_VPE_CHANNEL_STATUS_INITED = 0,
    E_MI_VPE_CHANNEL_STATUS_START = 1,
    E_MI_VPE_CHANNEL_STATUS_STOP = 2,
    E_MI_VPE_CHANNEL_STATUS_DESTROYED = 3,
    E_MI_VPE_CHANNEL_STATUS_NUM = 4,
} mi_vpe_ChannelStatus_e;

typedef struct
{
    MI_U8 High_Iir[16][5];
    MI_U8 Low_Iir[16][5];
    MI_U8 Luma[16][4];
    MI_U8 Sobel_V[16][5];
    MI_U8 Sobel_H[16][5];
    MI_U8 Ysat[16][3];
} mi_vpe_AfStatsOneRow_t;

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
};

typedef struct MI_VPE_PassDebugInfo_s MI_VPE_PassDebugInfo_t;

struct MI_VPE_ISPPortRes_s
{
    MI_U8 u8PortId;
    MI_BOOL bEnable;
    MI_SYS_WindowSize_t stIspOutPortSize;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_BOOL bActEn;
};

typedef struct MI_VPE_ISPPortRes_s MI_VPE_ISPPortRes_t;

struct MI_VPE_IrPortRes_s
{
    MI_U8 u8PortId;
    MI_BOOL bEnable;
    MI_SYS_WindowSize_t stIrPortSize;
    MI_SYS_PixelFormat_e ePixelFormat;
};

typedef struct MI_VPE_IrPortRes_s MI_VPE_IrPortRes_t;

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
    MI_SYS_FrameData_PhySignalType ePhySignalType;
    MI_VPE_PortBackEndType_e ePortBackEndType;
};

typedef struct MI_VPE_SclPortRes_s MI_VPE_SclPortRes_t;

struct MI_VPE_SclRes_s
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    void *pSclCtx;
    MI_BOOL bUsed;
    MI_S32 eSclOutPutMode;
    MHalVpeSclInputSizeConfig_t stSclInputCfg;
    MI_BOOL bUseMDWIN;
    MI_BOOL bUseDMA;
    MI_U64 u64SclProcessMaxTime;
    MI_VPE_SclPortRes_t stSclPortRes[3];
};

typedef struct MI_VPE_SclRes_s MI_VPE_SclRes_t;

struct MI_VPE_SclFramePassRes_s
{
    mi_vpe_InBuffInfo_t stRealSrcWin;
    MI_VPE_SclRes_t stSclRes;
    MI_VPE_PortDebugInfo_t stPortDebugInfo[4];
    MI_VPE_PassDebugInfo_t stPassDebugInfo;
};

typedef struct MI_VPE_SclFramePassRes_s MI_VPE_SclFramePassRes_t;

struct MI_VPE_SclRealPassRes_s
{
    mi_vpe_InBuffInfo_t stRealSrcWin;
    MI_VPE_SclRes_t stSclRes;
    MI_VPE_ISPPortRes_t stIspPortRes;
    MI_VPE_IrPortRes_t stIrPortRes;
    MI_U64 u64IspProcessMaxTime;
    MI_VPE_PortDebugInfo_t stPortDebugInfo[5];
    MI_VPE_PassDebugInfo_t stPassDebugInfo;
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

struct MI_VPE_ChnRes_s
{
    MI_VPE_PortRes_t stPortRes[5];
    MI_VPE_SclRealPassRes_t stSclRealPassRes;
    MI_VPE_LdcPassRes_t stLdcPassRes;
    MI_VPE_SclFramePassRes_t stSclFramePassRes;
    MI_BOOL bStart;
    MI_BOOL bCreated;
    mi_vpe_ChannelStatus_e eStatus;
    MI_VPE_CHANNEL VpeCh;
    void *pIqCtx;
    MI_BOOL bSetParam;
    MI_VPE_ChannelAttr_t stChnnAttr;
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
    void *pIspCtx;
    MHalVpeIspInputConfig_t stRealIspInputCfg;
    void *pvirSetIspData;
    void *pvirGetIspData;
    void *pstIspAfInfo;
    MI_U32 u32IspAFInfoSize;
    MI_U32 u32Gardient;
    MI_U32 u32LastGardient;
    MI_U32 u32QpHistogram[5];
    MI_U32 u32LastQpHistogram[5];
    MI_BOOL bNeedVifUnMask;
    MI_U32 u32VifChn;
    mi_vpe_MutexInfo_t stChnMutexInfo[2];
    MI_U32 u32CurVsyncNum;
    MI_U32 u32EndVsyncNum;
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
    MI_U32 u32IrqOffMode;
    MI_BOOL bEnIrq;
    MI_U32 u32VsyncCnt;
    MI_U32 u32FrameDoneCnt;
    MI_U32 u32ChnNum;
    MI_U32 u32FrameDropCnt;
    MI_U64 u64FrameDoneTime;
};

typedef struct MI_VPE_IsrAttr_s MI_VPE_IsrAttr_t;

struct MI_VPE_CallBackList_s
{
    struct CamOsListHead_t stCBListHead;
    CamOsSpinlock_t stCBSpinLock;
};

typedef struct MI_VPE_CallBackList_s MI_VPE_CallBackList_t;

struct MI_VPE_DevRes_s
{
    MI_U32 u32MagicNumber;
    MI_U8 u8InitCnt;
    MI_U8 u8DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_VPE_ChnRes_t astChnRes[2];
    MI_BOOL bSupportIrq;
    MI_VPE_IsrAttr_t stMainSclIsr;
    MI_VPE_IsrAttr_t stIspIsr;
    MI_VPE_IsrAttr_t stSubSclIsr;
    MI_VPE_CallBackList_t stCallBackList[2];
    MHalVpeIrqStatus_e eSCLRealIrqStatus;
    MHalVpeIspIrqStatus_e eIspIrqStatus;
    MI_U64 u64SclDonePts;
    MI_U64 u64IspDonePts;
    MI_U64 u64LdcFrameDoneTime;
    MI_BOOL bHaveCreatRealTimeChn;
    MI_U8 u8CreateChnlNum;
    mi_vpe_DropFenceInfo_t stSclRealDropFence[8];
    mi_vpe_DropFenceInfo_t stIspDropFence[8];
    MHAL_CMDQ_CmdqInterface_t *pstSclRealCmdQInf;
    MI_U32 u32PointLine;
    MI_U8 u8InitAtomValue[3];
    CamOsTsem_t stSetIspDataMutex[2];
    CamOsTsem_t stGetIspDataMutex[2];
    MI_U32 u32Dbglev;
    MI_BOOL bPassUseCmdq[3];
    CamOsTcond_t stIspWaitDone;
    MHalSclOutputMode_e eSclLevelMode;
    MI_SYS_PixelFormat_e eSclRdmaPixel;
    MI_BOOL bDebugSclRdmaPixel;
    MI_SYS_PixelFormat_e eDebugSclRdmaPixel;
    MI_BOOL bProtectBuff;
    MI_S8 s8ProtectBuffName[64];
    MI_U32 u32ProtectBuffSize;
    char s8IPClientId[128];
    MI_PHY phyProtectBuff;
    MI_U16 u16HalSclDbgLevel;
    MI_U16 u16HalIspDbgLevel;
    MI_BOOL bFBCMode;
    CamOsMemCache_t stTaskInfoMemCach;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_PHY phyPreviewBuff;
    MI_U32 u32PanelRegWriteOnce;
    CamOsTimer_t MainScl_fake_isr;
    CamOsTimer_t SubScl_fake_isr;
    CamOsTimer_t Isp_fake_isr;
};

typedef struct MI_VPE_DevRes_s MI_VPE_DevRes_t;

struct MI_VPE_ModRes_s
{
    MI_BOOL bInit;
    MI_VPE_DevRes_t stDevRes;
};

typedef struct MI_VPE_ModRes_s MI_VPE_ModRes_t;

#endif
