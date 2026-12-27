#ifndef _MI_ISP_IMPL_DATATYPE_H_
#define _MI_ISP_IMPL_DATATYPE_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_ISP_CallBackParam_s MI_ISP_CallBackParam_t;
typedef struct MI_ISP_ChannelAttr_s MI_ISP_ChannelAttr_t;
typedef struct MI_ISP_ChnParam_s MI_ISP_ChnParam_t;
typedef struct MI_ISP_DevAttr_s MI_ISP_DevAttr_t;
typedef struct MI_ISP_IMPL_AiPassRes_s MI_ISP_IMPL_AiPassRes_t;
typedef struct MI_ISP_IMPL_AiWdrinfo_s MI_ISP_IMPL_AiWdrinfo_t;
typedef struct MI_ISP_IMPL_BuffInfo_s MI_ISP_IMPL_BuffInfo_t;
typedef struct MI_ISP_IMPL_CallBackList_s MI_ISP_IMPL_CallBackList_t;
typedef struct MI_ISP_IMPL_CallusermodeCfg_s MI_ISP_IMPL_CallusermodeCfg_t;
typedef struct MI_ISP_IMPL_ChnMutexInfo_s MI_ISP_IMPL_ChnMutexInfo_t;
typedef struct MI_ISP_IMPL_ChnRes_s MI_ISP_IMPL_ChnRes_t;
typedef struct MI_ISP_IMPL_DbgCBFunc_s MI_ISP_IMPL_DbgCBFunc_t;
typedef struct MI_ISP_IMPL_DevDbgAttr_s MI_ISP_IMPL_DevDbgAttr_t;
typedef struct MI_ISP_IMPL_DevRes_s MI_ISP_IMPL_DevRes_t;
typedef struct MI_ISP_IMPL_DumpTaskList_s MI_ISP_IMPL_DumpTaskList_t;
typedef struct MI_ISP_IMPL_ExtInfo_s MI_ISP_IMPL_ExtInfo_t;
typedef struct MI_ISP_IMPL_HWOutPortDbgAttr_s MI_ISP_IMPL_HWOutPortDbgAttr_t;
typedef struct MI_ISP_IMPL_InternalCallBackParam_s MI_ISP_IMPL_InternalCallBackParam_t;
typedef struct MI_ISP_IMPL_IqApiBuffHashEntry_s MI_ISP_IMPL_IqApiBuffHashEntry_t;
typedef struct MI_ISP_IMPL_IqApiData_s MI_ISP_IMPL_IqApiData_t;
typedef struct MI_ISP_IMPL_IsrAttr_s MI_ISP_IMPL_IsrAttr_t;
typedef struct MI_ISP_IMPL_LdcFuncCB_s MI_ISP_IMPL_LdcFuncCB_t;
typedef struct MI_ISP_IMPL_MhalIspChnRes_s MI_ISP_IMPL_MhalIspChnRes_t;
typedef struct MI_ISP_IMPL_ModuleDbgAttr_s MI_ISP_IMPL_ModuleDbglAttr_t;
typedef struct MI_ISP_IMPL_ModuleRes_s MI_ISP_IMPL_ModuleRes_t;
typedef struct MI_ISP_IMPL_PassRes_s MI_ISP_IMPL_PassCommonRes_t;
typedef struct MI_ISP_IMPL_PassDbgInfo_s MI_ISP_IMPL_PassDbgInfo_t;
typedef struct MI_ISP_IMPL_InputRes_s MI_ISP_IMPL_PassInputRes_t;
typedef struct MI_ISP_IMPL_OutputRes_s MI_ISP_IMPL_PassOutputRes_t;
typedef struct MI_ISP_IMPL_PlaneBuffInfo_s MI_ISP_IMPL_PlaneBuffInfo_t;
typedef struct MI_ISP_IMPL_PlaneRes_s MI_ISP_IMPL_PlaneRes_t;
typedef struct MI_ISP_IMPL_PortDebugInfo_s MI_ISP_IMPL_PortDebugInfo_t;
typedef struct MI_ISP_IMPL_PortRes_s MI_ISP_IMPL_PortRes_t;
typedef struct MI_ISP_IMPL_PostPassRes_s MI_ISP_IMPL_PostPassRes_t;
typedef struct MI_ISP_IMPL_PrePassRes_s MI_ISP_IMPL_PrePassRes_t;
typedef struct MI_ISP_IMPL_SubChnRes_s MI_ISP_IMPL_SubChnRes_t;
typedef struct MI_ISP_IMPL_ZoomInfo_s MI_ISP_IMPL_ZoomInfo_t;
typedef struct MI_ISP_ModDbgParams_s MI_ISP_ModDbgParams_t;
typedef struct MI_ISP_OutPortParam_s MI_ISP_OutPortParam_t;
typedef struct MI_ISP_ProcfsOps_s MI_ISP_ProcfsOps_t;
typedef struct MI_ISP_ZoomAttr_s MI_ISP_ZoomAttr_t;
typedef struct MI_ISP_ZoomEntry_s MI_ISP_ZoomEntry_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;
typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;
typedef struct mi_sys_BindSetting_s mi_sys_BindSetting_t;
struct CamOsHListNode_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "drv_isp_datatype.h"
#include "drv_isp_mload.h"
#include "isp_sys_datatype.h"
#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_internal.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"

typedef enum
{
    E_MI_ISP_PRE_PASSID = 0,
    E_MI_ISP_AI_PASSID = 1,
    E_MI_ISP_POST_PASSID = 2,
    E_MI_ISP_PASS_MAXNUM = 3,
} MI_ISP_IMPL_PassId_e;

typedef enum
{
    E_MI_ISP_ZOOM_STATUS_INVALID = 0,
    E_MI_ISP_ZOOM_STATUS_START = 1,
    E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR = 2,
    E_MI_ISP_ZOOM_STATUS_STOP = 3,
    E_MI_ISP_ZOOM_STATUS_NUM = 4,
} MI_ISP_IMPL_PortZoomStatus_e;

typedef enum
{
    E_MI_ISP_PORT_ZOOM_NULL = 0,
    E_MI_ISP_PORT_ZOOM_INCREASE_MODE = 1,
    E_MI_ISP_PORT_ZOOM_DECLINE_MODE = 2,
    E_MI_ISP_PORT_ZOOM_DIRECT_MODE = 3,
    E_MI_ISP_PORT_ZOOM_MAX_MODE = 4,
} MI_ISP_IMPL_PortZoomMode_e;

typedef enum
{
    E_MI_ISP_BUF_LAYOUT_NORMAL = 0,
    E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT = 1,
    E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM = 2,
    E_MI_ISP_BUF_LAYOUT_MULTIPLANE = 3,
    E_MI_ISP_BUF_LAYOUT_MAX = 4,
} MI_ISP_IMPL_BufLayout_e;

struct MI_ISP_IMPL_PlaneBuffInfo_s
{
    MI_U64 u64MetaInfo;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U32 u32MetaDataTypeMask;
    MI_PHY phyMetaDataAddr[6];
    MI_U32 u32MetaDataSize[6];
    MI_PHY phyAddr[3];
    MI_U32 u32Stride[3];
    MI_U32 u32BufSize;
    MI_U16 u16RingBufRealTotalHeight;
    MI_U32 u32PlaneXoffset;
    MI_U32 u32IspInYaddrShift;
    MI_U32 u32IspInCaddrShift;
};

typedef struct MI_ISP_IMPL_PlaneBuffInfo_s MI_ISP_IMPL_PlaneBuffInfo_t;

struct MI_ISP_IMPL_BuffInfo_s
{
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_WindowRect_t stBufferRect;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_SYS_FrameScanMode_e eFrameScanMode;
    MI_BOOL bCrcCheck;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_ISP_IMPL_PlaneBuffInfo_t stPlaneBuffInfo[4];
    MI_SYS_WindowSize_t stInputWinAlign;
    MI_U16 u16InputStrideAlign;
    MI_U32 u32SequenceNumber;
    MI_U64 u64SidebandMsg;
    MI_U16 u16IrFlag;
    MI_U32 u32GlobalSequenceNumber;
};

typedef struct MI_ISP_IMPL_BuffInfo_s MI_ISP_IMPL_BuffInfo_t;

struct MI_ISP_IMPL_InternalCallBackParam_s
{
    MI_ISP_CallBackParam_t stCallBackParam;
    struct CamOsListHead_t stCallBackList;
};

typedef struct MI_ISP_IMPL_InternalCallBackParam_s MI_ISP_IMPL_InternalCallBackParam_t;

struct MI_ISP_IMPL_CallBackList_s
{
    struct CamOsListHead_t stCBListHead;
    CamOsSpinlock_t stCBSpinLock;
};

typedef struct MI_ISP_IMPL_CallBackList_s MI_ISP_IMPL_CallBackList_t;

struct MI_ISP_IMPL_IsrAttr_s
{
    MI_U32 u32IrqNum;
    MI_U32 u32IrqEnMode;
    MI_BOOL bEnIrq;
    MI_U32 u32VsyncCnt;
    MI_U32 u32CrcFailCnt;
    MI_U32 u32FrameDoneCnt;
    MI_U32 u32FrameDropCnt;
    MI_U32 u32RDMAVFCFailCnt;
    MI_U32 u323DNRVFCFailCnt;
    MI_U32 u32FifoFullCnt;
    MI_U64 u64FrameDoneTime;
    ISP_IrqStatus_e eIspIrqStatus;
};

typedef struct MI_ISP_IMPL_IsrAttr_s MI_ISP_IMPL_IsrAttr_t;

typedef struct
{
    MI_BOOL bStatus;
    MI_U16 u16DropFence;
} MI_ISP_IMPL_DropFenceInfo_t;

struct MI_ISP_IMPL_ChnMutexInfo_s
{
    const MI_U8 *s8DownFunction;
    MI_U32 u32DownLine;
    MI_U64 u64DownTime;
    const MI_U8 *s8UpFunction;
    MI_U32 u32UpLine;
    MI_U64 u64UpTime;
};

typedef struct MI_ISP_IMPL_ChnMutexInfo_s MI_ISP_IMPL_ChnMutexInfo_t;

struct MI_ISP_IMPL_DumpTaskList_s
{
    struct CamOsListHead_t stDumpTaskList;
    MI_U8 FileName[256];
    MI_PHY phyBuffAddr;
    MI_U32 u32BufSize;
    MI_U8 u8DevId;
};

typedef struct MI_ISP_IMPL_DumpTaskList_s MI_ISP_IMPL_DumpTaskList_t;

struct MI_ISP_IMPL_DbgCBFunc_s
{
    MI_U64 u64EnterTime;
    MI_U64 u64LastEnterTime;
    MI_U64 u64MaxIntervalEnterTime[2];
    MI_U64 u64MinIntervalEnterTime[2];
    MI_U64 u64CntJiffiesLast;
    MI_U64 u64DoneTime;
    MI_U64 u64Cnt;
};

typedef struct MI_ISP_IMPL_DbgCBFunc_s MI_ISP_IMPL_DbgCBFunc_t;

struct MI_ISP_IMPL_IqApiBuffHashEntry_s
{
    struct CamOsHListNode_t hentry;
    void *user_ptr;
    void *kern_ptr;
    MI_PHY phyaddr;
    MI_U32 u32size;
};

typedef struct MI_ISP_IMPL_IqApiBuffHashEntry_s MI_ISP_IMPL_IqApiBuffHashEntry_t;

struct MI_ISP_IMPL_IqApiData_s
{
    CamOsTsem_t stIspApiDataMutex;
    void *pvirIQApiData;
};

typedef struct MI_ISP_IMPL_IqApiData_s MI_ISP_IMPL_IqApiData_t;

struct MI_ISP_IMPL_CallusermodeCfg_s
{
    MI_BOOL bEnable;
    char s8KeyWord[128];
    char s8CmdLine[128];
    char s8DumpInfoPath[128];
};

typedef struct MI_ISP_IMPL_CallusermodeCfg_s MI_ISP_IMPL_CallusermodeCfg_t;

struct MI_ISP_IMPL_PassDbgInfo_s
{
    MI_ISP_IMPL_DbgCBFunc_t stPrePareFuncDbg;
    MI_ISP_IMPL_DbgCBFunc_t stEnqueFuncDbg;
    MI_ISP_IMPL_DbgCBFunc_t stBarierFuncDbg;
    MI_ISP_IMPL_DbgCBFunc_t stCheckInFuncDbg;
    MI_ISP_IMPL_DbgCBFunc_t stCheckOutFuncDbg;
    MI_ISP_IMPL_DbgCBFunc_t stDequeFuncDbg;
    MI_U64 u64DropTaskCnt;
    MI_U64 u64FinishTaskCnt;
    MI_U64 u64HalInputCfgCnt;
    MI_U16 u16DumpInTaskFileNum;
    MI_U16 u16DumpOutTaskFileNum;
    MI_U32 u32Dbglev;
    MI_BOOL bClearBindQ;
    MI_U64 u64LastTaskDoneTime;
    MI_U32 u32Atom0Cnt;
    MI_U32 u32EnqueOutTaskNullCnt;
    MI_BOOL bClearInputBuffer;
    MI_BOOL bClearDoneBuffer;
    MI_U64 u64IspProcessCurTime;
    MI_U64 u64IspProcessMaxTime;
    MI_S8 s8DumpFilePath[32];
    MI_BOOL bOnlyDumpResChange;
    MI_S32 bDumpPort;
    MI_BOOL bSendOneFrame;
    MI_BOOL bExtInfoEN;
};

typedef struct MI_ISP_IMPL_PassDbgInfo_s MI_ISP_IMPL_PassDbgInfo_t;

struct MI_ISP_IMPL_PortDebugInfo_s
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
    MI_BOOL bCrcCheck;
    MI_U32 u32BaseFrameIdx;
    MI_U32 u32MetaDataTypeMask;
    MI_BOOL bProtectBuff;
    MI_BOOL bProcSetProtect;
    char sIPClientId[128];
    MI_U16 u16DumpLastW;
    MI_U16 u16DumpLastH;
    MI_U64 u64LastPts;
    MI_U64 u64PtsIntervalMaxUs;
    MI_U64 u64PtsIntervalMinUs;
};

typedef struct MI_ISP_IMPL_PortDebugInfo_s MI_ISP_IMPL_PortDebugInfo_t;

struct MI_ISP_IMPL_OutputRes_s
{
    MI_BOOL bEnable;
    MI_ISP_PORT OutputPortId;
    MI_BOOL bUserSet;
    MI_ISP_OutPortParam_t stOutPutParam;
    MI_ISP_OutPortParam_t stOrgOutPutParam;
    MI_ISP_IMPL_BuffInfo_t stOutputBuffInfo;
    MI_ISP_IMPL_BufLayout_e eIspBufLayout;
    MI_ISP_IMPL_BufLayout_e eOrgIspBufLayout;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_U32 u32BindCnt;
    MI_ISP_IMPL_PortDebugInfo_t stPortDebugInfo;
};

typedef struct MI_ISP_IMPL_OutputRes_s MI_ISP_IMPL_PassOutputRes_t;

struct MI_ISP_IMPL_InputRes_s
{
    MI_BOOL bEnable;
    MI_ISP_PORT InputPortId;
    MI_SYS_WindowRect_t stInputRect;
    MI_SYS_WindowRect_t stOrgInputRect;
    MI_BOOL bUserSetInputCrop;
    MI_ISP_IMPL_BuffInfo_t stInputBuffInfo;
    MI_SYS_PixelFormat_e eInputPixel;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
};

typedef struct MI_ISP_IMPL_InputRes_s MI_ISP_IMPL_PassInputRes_t;

struct MI_ISP_IMPL_PassRes_s
{
    MI_ISP_DEV devId;
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_PassId_e ePassId;
    MI_ISP_IMPL_PassInputRes_t stInputPortRes[1];
    MI_ISP_IMPL_PassOutputRes_t stOutputPortRes[4];
    ISP_WaitDoneNode_e eWaitNode;
    MI_U8 u8InitAtomValue;
    CamOsAtomic_t stAtomTask;
    MI_U32 u32NeedDropFrameCnt;
    MI_ISP_IMPL_PassDbgInfo_t stPassDbgInfo;
    MI_BOOL bPassUseCmdq;
};

typedef struct MI_ISP_IMPL_PassRes_s MI_ISP_IMPL_PassCommonRes_t;

struct MI_ISP_IMPL_PostPassRes_s
{
    MI_ISP_IMPL_PassCommonRes_t stPassCommonRes;
};

typedef struct MI_ISP_IMPL_PostPassRes_s MI_ISP_IMPL_PostPassRes_t;

struct MI_ISP_IMPL_PrePassRes_s
{
    MI_ISP_IMPL_PassCommonRes_t stPassCommonRes;
};

typedef struct MI_ISP_IMPL_PrePassRes_s MI_ISP_IMPL_PrePassRes_t;

struct MI_ISP_IMPL_AiPassRes_s
{
    MI_ISP_IMPL_PassCommonRes_t stPassCommonRes;
};

typedef struct MI_ISP_IMPL_AiPassRes_s MI_ISP_IMPL_AiPassRes_t;

struct MI_ISP_IMPL_PortRes_s
{
    MI_BOOL bEnable;
    MI_ISP_IMPL_PassId_e ePassId;
    MI_U8 u8PassPortId;
};

typedef struct MI_ISP_IMPL_PortRes_s MI_ISP_IMPL_PortRes_t;

struct MI_ISP_IMPL_ZoomInfo_s
{
    MI_PHY phyZoomTableAddr;
    MI_U32 u32EntryNum;
    MI_U32 u32CurZoomIndex;
    MI_U32 u32NextZoomIndex;
    MI_U16 u16ZoomChangeSnrTaskFence;
    MI_BOOL bStartFirst;
    MI_ISP_ZoomEntry_t *pVirZoomTable;
    MI_ISP_IMPL_PortZoomStatus_e eZoomStatus;
    MI_ISP_ZoomAttr_t stZoomAttr;
    MI_ISP_IMPL_PortZoomMode_e eZoomMode;
    MI_SYS_WindowRect_t stZoomCropWin;
    MI_U16 u16SCLOutputPortMask;
};

typedef struct MI_ISP_IMPL_ZoomInfo_s MI_ISP_IMPL_ZoomInfo_t;

struct MI_ISP_IMPL_SubChnRes_s
{
    MI_U32 u32SubChnId;
    MI_U32 u32MhalDevId;
    MI_U32 u32MhalChnId;
    MI_U32 eSensorBindId;
    MI_ISP_ChnParam_t stIspChnParam;
    MI_ISP_ChnParam_t stOrgIspChnParam;
    MI_BOOL bNeedIspInputCfg;
    MI_BOOL bDropNumUpdate;
    MI_BOOL bNeedIspAckTieCfg;
    MI_BOOL bDiEnable;
    MI_BOOL bLdcEnable;
    MI_U16 u16RdmaStartX;
    MI_U8 u8MhalAcktieMask;
    MI_U32 u32OverlapOffset;
    MI_U32 u32PlaneIndex;
    MI_U32 u32PlaneIndexShift;
    MI_BOOL bHwReset;
    MI_BOOL bAovLastFrame;
    ISP_ChnConfig_t ispCfg;
};

typedef struct MI_ISP_IMPL_SubChnRes_s MI_ISP_IMPL_SubChnRes_t;

struct MI_ISP_IMPL_PlaneRes_s
{
    MI_U32 u32SubDevId;
    MI_U32 u32SubDevChnId;
    MI_U32 u32SubChnId;
    MI_BOOL bNeedWaitDone;
};

typedef struct MI_ISP_IMPL_PlaneRes_s MI_ISP_IMPL_PlaneRes_t;

struct MI_ISP_IMPL_AiWdrinfo_s
{
    MI_U32 u32IpuChnId;
    MI_BOOL bIsLoadModel;
};

typedef struct MI_ISP_IMPL_AiWdrinfo_s MI_ISP_IMPL_AiWdrinfo_t;

struct MI_ISP_IMPL_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_ISP_CHANNEL chnId;
    MI_ISP_DEV devId;
    MI_ISP_ChannelAttr_t stIspChnAttr;
    MI_ISP_IMPL_SubChnRes_t stSubChnRes[8];
    MI_ISP_Overlap_e eOverlap;
    MI_ISP_IMPL_ChnMutexInfo_t stChnMutexInfo[4];
    MI_ISP_IMPL_PortRes_t stInPortRes[1];
    MI_ISP_IMPL_PortRes_t stOutPortRes[4];
    MI_ISP_IMPL_PrePassRes_t stIspPrePassRes;
    MI_ISP_IMPL_AiPassRes_t stIspAiPassRes;
    MI_ISP_IMPL_PostPassRes_t stIspPostPassRes;
    MI_U32 u32TotalMultiChnNum;
    MI_U32 u32SnrFlag;
    MI_ISP_IMPL_ZoomInfo_t stZoomInfo;
    MI_ISP_IMPL_AiWdrinfo_t stAiWdrInfo;
    MI_U32 u32SkipPass;
    MI_ISP_IMPL_PassId_e eFirstPass;
    MI_ISP_IMPL_PassId_e eLastPass;
    MI_ISP_IMPL_PlaneRes_t stPlaneRes[4];
    MI_U32 u32MultidevTotalPlanenum;
    MI_U8 u8SensorPadMap[8];
    MI_U32 u32CurModelId;
    MI_U32 u32ModelParam[3];
    MI_BOOL bIsNeedKeepSysBuffer;
    MI_U8 u8RertyFirstFrame;
    MI_BOOL bWaitFirstAwbDone;
    MI_S32 switchMode;
};

typedef struct MI_ISP_IMPL_ChnRes_s MI_ISP_IMPL_ChnRes_t;

struct MI_ISP_IMPL_MhalIspChnRes_s
{
    MI_BOOL bUsed;
    MI_U32 eMhalSnrBindId;
    MI_ISP_CHANNEL MainChnId;
};

typedef struct MI_ISP_IMPL_MhalIspChnRes_s MI_ISP_IMPL_MhalIspChnRes_t;

struct MI_ISP_IMPL_LdcFuncCB_s
{
    MI_ISP_LDC_RESET pfnLdcRest;
    MI_ISP_LDC_PREPARE pfnLdcPrepare;
    MI_ISP_LDC_PROCESS pfnLdcProcess;
    MI_ISP_LDC_BARRIER pfnLdcBarrier;
    MI_ISP_LDC_NOTIFY_FRAME_DONE pfnLdcNotifyFD;
    MI_ISP_LDC_BARRIER pfnLdcStitchBarrier;
};

typedef struct MI_ISP_IMPL_LdcFuncCB_s MI_ISP_IMPL_LdcFuncCB_t;

struct MI_ISP_IMPL_DevRes_s
{
    MI_ISP_IMPL_CallBackList_t stCallBackListHead[2];
    MI_ISP_IMPL_IqApiData_t stSetIqApiData[8];
    MI_ISP_IMPL_IqApiData_t stGetIqApiData[8];
    MI_BOOL bCreate;
    MI_ISP_DEV devId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_BOOL bInputHaveRealtimeBind;
    MI_U8 u8CreateChnlNum;
    MI_U32 u32MultiDevNum;
    MI_U32 u32CreateRefCnt;
    MI_ISP_DevAttr_t stIspDevAttr;
    MI_ISP_IMPL_IsrAttr_t stIspIsrAttr;
    MI_ISP_IMPL_DropFenceInfo_t stIspDropFence[8];
    CamOsCondition_t stIspNoCmdqWaitDone;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    MI_U16 u16TaskFence;
    MI_U32 eCurUseIspChGroup;
    MI_BOOL bEnableRTPMSTR;
    MI_ISP_DEV mainDevId;
    MI_U32 au32SubDevId[1];
    MI_ISP_IMPL_ChnRes_t *pstChnRes[4];
    CamOsRwsem_t *pstIspChnnRwMutex[4];
    MI_ISP_IMPL_MhalIspChnRes_t stMhalIspChnRes[8];
    CamOsAtomic_t stDevTaskAtom;
    MI_U8 u8DevInitAtom;
    CamOsAtomic_t stDevPassTaskAtom[3];
    MI_U8 u8DevPassInitAtom[3];
    MI_U16 u16AiStatus[2];
};

typedef struct MI_ISP_IMPL_DevRes_s MI_ISP_IMPL_DevRes_t;

struct MI_ISP_IMPL_HWOutPortDbgAttr_s
{
    MI_BOOL bCrcCheck;
    MI_U32 u32BaseFrameIdx;
};

typedef struct MI_ISP_IMPL_HWOutPortDbgAttr_s MI_ISP_IMPL_HWOutPortDbgAttr_t;

struct MI_ISP_IMPL_DevDbgAttr_s
{
    MI_U32 u32Dbglev;
    MI_BOOL bPassUseCmdq[3];
    MI_BOOL bProtectBuff;
    MI_S8 s8ProtectBuffName[128];
    MI_U32 u32ProtectBuffSize;
    char s8IPClientId[128];
    MI_PHY phyProtectBuff;
    MI_U32 u32DevResetCnt;
    MI_BOOL bUseHwReset;
    MI_BOOL bCmdqTimeOutDbg;
    MI_U16 u16CpuMaskAffinity;
    MI_U32 u32threadPriority;
    MI_U32 u32ChnMaxNumber;
    MI_ISP_IMPL_CallusermodeCfg_t stCmdqTimeoutDbgCfg[1];
    MI_U64 u64PmTimeoutLatencyNS;
    MI_U8 au8SensorPadMap[4][8];
    MI_U8 au8MultiChNum[4];
    MI_U32 u32ChnDbgLv[4][3];
    MI_U8 au8ChnMaxEnqTasks[4];
    MI_U8 au8RetryFirstFrame[4];
    MI_U8 au8ChnMetaDataTypeMask[4];
};

typedef struct MI_ISP_IMPL_DevDbgAttr_s MI_ISP_IMPL_DevDbgAttr_t;

struct MI_ISP_IMPL_ModuleDbgAttr_s
{
    MI_BOOL bSeg1Hdrout;
    MI_U32 u32DefaultDropNum;
    MI_BOOL bFixedDropNum;
    MI_S32 s32ForceOverlap;
    MI_S32 s32RotExtraBuf;
    MI_S32 s32BufLayout;
    MI_BOOL bDefaultDropFifoBuffer;
    MI_BOOL bFlushBuffer;
    MI_S32 s32ModuleTotalPlanenum;
    MI_BOOL bEnableSuspendWaitDone;
    MI_BOOL bUseVifSta;
    MI_S32 s32AibnrExtraBuf[2];
    MI_S32 s32UserChnCount;
    MI_BOOL bEnableAiBnr[4];
    MI_S32 s32Resolution[4][3];
    MI_S32 s32HdrRingBufRatio;
    MI_S32 u32DnrBnRatio;
    MI_ISP_IMPL_DevDbgAttr_t stDevDbgAttr[1];
    MI_ISP_IMPL_HWOutPortDbgAttr_t stHWOutPortDbgAttr[2];
};

typedef struct MI_ISP_IMPL_ModuleDbgAttr_s MI_ISP_IMPL_ModuleDbglAttr_t;

struct MI_ISP_IMPL_ModuleRes_s
{
    MI_ISP_IMPL_DevRes_t stDevRes[1];
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    MI_U32 u32InitCnt;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
    CamOsTsem_t stIqApiData_hash_semphore;
    MI_ISP_IMPL_LdcFuncCB_t stLdcFuncCB[1];
};

typedef struct MI_ISP_IMPL_ModuleRes_s MI_ISP_IMPL_ModuleRes_t;

struct MI_ISP_ProcfsOps_s
{
    MI_BOOL (*OnISP_PASS_IsSkip)(MI_ISP_IMPL_ChnRes_t *, MI_ISP_IMPL_PassId_e);
    MI_ISP_IMPL_PassCommonRes_t *(*OnISP_PASS_GetPassCommonRes)(MI_ISP_IMPL_ChnRes_t *, MI_ISP_IMPL_PassId_e);
    MI_S32 (*OnISP_IMPL_StopChannel)(MI_ISP_DEV, MI_ISP_CHANNEL);
    MI_S32 (*OnISP_IMPL_StartChannel)(MI_ISP_DEV, MI_ISP_CHANNEL);
    MI_S32 (*OnISP_IMPL_EnableOutputPort)(MI_ISP_DEV, MI_ISP_CHANNEL, MI_ISP_PORT);
    MI_S32 (*OnISP_IMPL_DisableOutputPort)(MI_ISP_DEV, MI_ISP_CHANNEL, MI_ISP_PORT);
    MI_S32 (*OnISP_IMPL_GetChnParam)(MI_ISP_DEV, MI_ISP_CHANNEL, MI_ISP_ChnParam_t *);
    MI_S32 (*OnISP_IMPL_SkipFrame)(MI_ISP_DEV, MI_ISP_CHANNEL, MI_U32);
    MI_S32 (*OnISP_IMPL_SetChnParam)(MI_ISP_DEV, MI_ISP_CHANNEL, MI_ISP_ChnParam_t *);
    MI_S32 (*OnISP_IMPL_GetOutputPortParam)(MI_ISP_DEV, MI_ISP_CHANNEL, MI_ISP_PORT, MI_ISP_OutPortParam_t *);
    MI_S32 (*OnISP_IMPL_SetOutputPortParam)(MI_ISP_DEV, MI_ISP_CHANNEL, MI_ISP_PORT, MI_ISP_OutPortParam_t *);
    MI_S32 (*OnISP_TRANS_FuncToPassId)(MI_U32, MI_ISP_IMPL_ChnRes_t *, MI_ISP_IMPL_PassId_e *);
    MI_S32 (*OnISP_IMPL_LockChn)(MI_ISP_IMPL_ChnRes_t *);
    MI_S32 (*OnISP_IMPL_UnLockChn)(MI_ISP_IMPL_ChnRes_t *);
    int (*OnDRV_ISP_IrqShowInts)(u32, char *, u32);
    int (*OnDRV_ISP_AllocLocalBuffer)(u32, ISP_MemAllocator_t *, char *, ISP_LocalBufInfo_t *);
    int (*OnDRV_ISP_FreeLocalBuffer)(u32, ISP_MemAllocator_t *, ISP_LocalBufInfo_t *);
    MI_U32 (*OnDRV_ISP_ClkGetClkRate)(MI_U32, void *);
    void (*OnDRV_ISP_ClkSetClkRate)(MI_U32, MI_U32);
    int (*OnDRV_ISP_DbgStore)(char *);
    int (*OnDRV_ISP_DbgRead)(int, void *);
    int (*OnDRV_ISP_ResetChannel)(u32, u32);
    int (*OnDRV_ISP_ConfigDataGen)(u32, u32, u32);
    u32 (*OnHAL_ISP_MloadMemLayoutSize)(void *);
    int (*OnHAL_ISP_MloadGetShadIdMax)(void);
    const ISP_MloadTableItemInfo_t *(*OnHAL_ISP_MloadGetTableItemInfo)(int);
    int (*OnHAL_ISP_MloadApply)(void *, ISP_MloadMemCfg_t *, int, int, int);
    int (*OnHAL_ISP_MloadRead)(void *, u8, u32, u16 *);
    int (*OnHAL_ISP_MloadReadFromDram)(ISP_ChnData_t *, u8, u32, u16 *);
};

typedef struct MI_ISP_ProcfsOps_s MI_ISP_ProcfsOps_t;

struct MI_ISP_ModDbgParams_s
{
    MI_ISP_IMPL_ModuleRes_t *pstIspModRes;
    MI_ISP_ProcfsOps_t *pstIspProcfsOps;
    ISP_Device_t **pIspDev;
};

typedef struct MI_ISP_ModDbgParams_s MI_ISP_ModDbgParams_t;

typedef struct
{
    MI_ISP_ModDbgParams_t stParams;
    MI_ISP_ProcfsOps_t stOps;
} MI_ISP_ModDbgBuf_t;

struct MI_ISP_IMPL_ExtInfo_s
{
    MI_U32 Shutter;
    MI_U32 SensorGain;
    MI_U32 IspGain;
    MI_U32 CurRGain;
    MI_U32 CurGGain;
    MI_U32 CurBGain;
    MI_U16 u16ValR;
    MI_U16 u16ValGr;
    MI_U16 u16ValGb;
    MI_U16 u16ValB;
    char sBayerId[128];
    char sDataPre[128];
};

typedef struct MI_ISP_IMPL_ExtInfo_s MI_ISP_IMPL_ExtInfo_t;

#endif
