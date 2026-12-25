#ifndef _IMPL_ISP_MI_ISP_IMPL_DATATYPE_H_
#define _IMPL_ISP_MI_ISP_IMPL_DATATYPE_H_

#include "mi_common_datatype.h"
#include "../../interface/include/isp/mhal_vpe_isp.h"
#include "mi_isp_datatype.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "hal_common/drv_isp_private.h"
#include "hal_common/drv_mload.h"
#include "hal_common/ifado/hal_interrupt_handler.h"
#include "hal_common/ifado/hal_isp.h"
#include "hal_common/ifado/hal_mload.h"
#include "hal_common/isp_utility.h"
#include "hal_common/libcamera_private.h"
#include "hal_common/mdrv_mload.h"

typedef enum
{
    E_MI_ISP_FUNC_RDMA = 1,
    E_MI_ISP_FUNC_MIRROR = 2,
    E_MI_ISP_FUNC_HDR = 4,
    E_MI_ISP_FUNC_ROT = 8,
    E_MI_ISP_FUNC_FLIP = 16,
    E_MI_ISP_FUNC_3DNR = 32,
    E_MI_ISP_FUNC_RGBIR = 64,
    E_MI_ISP_FUNC_WDR = 128,
    E_MI_ISP_FUNC_RGB2YUV = 256,
    E_MI_ISP_FUNC_DMA420 = 512,
    E_MI_ISP_FUNC_ALL = 4095,
} MI_ISP_IMPL_FuncNode_e;

typedef enum
{
    E_MI_ISP_PRE_PASSID = 0,
    E_MI_ISP_USER_PASSID = 1,
    E_MI_ISP_POST_PASSID = 2,
    E_MI_ISP_PASS_MAXNUM = 3,
} MI_ISP_IMPL_PassId_e;

typedef enum
{
    E_MI_ISP_OUTPUTPORT0_REALSCL = 0,
    E_MI_ISP_OUTPUTPORT1 = 1,
    E_MI_ISP_OUTPUTPORT2_IR = 2,
    E_MI_ISP_OUTPUTPORT3_REALLDC = 3,
    E_MI_ISP_OUTPUTPOR_MAXNUM = 4,
} MI_ISP_IMPL_OutputPortId_e;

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
    MI_U32 phyMetaDataAddr[4];
    MI_U32 u32MetaDataSize[4];
    MI_PHY phyAddr[3];
    MI_U32 u32Stride[3];
    MI_U32 u32BufSize;
    MI_U16 u16RingBufRealTotalHeight;
    MI_U32 u32PlaneXoffset;
    MI_U32 u32IspInYaddrShift;
    MI_U32 u32IspInCaddrShift;
};

typedef struct MI_ISP_IMPL_PlaneBuffInfo_s MI_ISP_IMPL_PlaneBuffInfo_t;

struct MI_ISP_IMPL_PassSeg_s
{
    MHalIspSegPos_e eFrom;
    MHalIspSegPos_e eTo;
};

typedef struct MI_ISP_IMPL_PassSeg_s MI_ISP_IMPL_PassSeg_t;

struct MI_ISP_IMPL_BuffInfo_s
{
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_WindowRect_t stBufferRect;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_SYS_FrameScanMode_e eFrameScanMode;
    MI_BOOL bCrcCheck;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_ISP_IMPL_PlaneBuffInfo_t stPlaneBuffInfo[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_SYS_WindowSize_t stInputWinAlign;
    MI_U16 u16InputStrideAlign;
    MI_U32 u32SequenceNumber;
    MI_U64 u64SidebandMsg;
    MI_U16 u16IrFlag;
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
    MHalVpeIspIrqStatus_e eIspIrqStatus;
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
    MI_U8 FileName[128];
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
    MI_U16 u16DumpTaskFileNum;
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
    MI_ISP_IMPL_PassOutputRes_t stOutputPortRes[2];
    MI_ISP_IMPL_PassSeg_t stPassSeg;
    MHalIspWaitDoneNode_e eWaitNode;
    MI_U32 u32PassSegFuncMask;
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

struct MI_ISP_IMPL_UserPassRes_s
{
    MI_ISP_IMPL_PassCommonRes_t stPassCommonRes;
    MI_U32 u32UsrIrqNum;
    MI_U32 u32UsrEnqIrqNum;
    struct CamOsListHead_t stBufWaitHead;
    struct CamOsListHead_t stBufUsrUsingHead;
    struct CamOsListHead_t stBufDoneHead;
};

typedef struct MI_ISP_IMPL_UserPassRes_s MI_ISP_IMPL_UserPassRes_t;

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
};

typedef struct MI_ISP_IMPL_ZoomInfo_s MI_ISP_IMPL_ZoomInfo_t;

struct MI_ISP_IMPL_SubChnRes_s
{
    MI_U32 u32SubChnId;
    MI_U32 u32MhalDevId;
    MI_U32 u32MhalChnId;
    MHalVpeSensorID_e eSensorBindId;
    MI_ISP_ChnParam_t stIspChnParam;
    MI_ISP_ChnParam_t stOrgIspChnParam;
    MI_BOOL bNeedIspInputCfg;
    MI_BOOL bNeedIspSTACfg;
    MI_BOOL bNeedIspPDAFCfg;
    MI_BOOL bNeedIspAckTieCfg;
    MI_BOOL bDiEnable;
    MI_BOOL bLdcEnable;
    MI_ISP_LdcAttr_t stLdcAttr;
    MI_U16 u16RdmaStartX;
    MHalVpeBindWdmaID_e eWdmaId;
    MI_SYS_CompressMode_e eCompressMode;
    MI_U32 u32MaxFps;
    MHalVpeIspInputFormat_e eMhalInputType;
    MI_U8 u8MhalAcktieMask;
    MHalVpeIspInputConfig_t stMhalIspInputCfg;
    MHalVpeIspRotationConfig_t stMhalIspRotCfg;
    MHalVpeIspSTAConfig_t stMhalIspSTACfg;
    MHalVpeIspPdafConfig_t stMhalIspPDAFCfg;
    MHalVpeIspHdrConfig_t stMhalIspHdrCfg;
    MI_U32 u32OverlapOffset;
    MI_U32 u32PlaneIndex;
    MI_U32 u32PlaneIndexShift;
    MI_BOOL bHwReset;
    MHalIspAllocPhyMem_t stMhalIspAlloc;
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

struct MI_ISP_IMPL_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_ISP_CHANNEL chnId;
    MI_ISP_DEV devId;
    MI_ISP_ChannelAttr_t stIspChnAttr;
    MI_ISP_IMPL_SubChnRes_t stSubChnRes[8];
    MHalVpeIspChGroup_e eIspChGroup;
    MI_ISP_Overlap_e eOverlap;
    MI_ISP_IMPL_ChnMutexInfo_t stChnMutexInfo[4];
    MI_ISP_IMPL_PortRes_t stInPortRes[1];
    MI_ISP_IMPL_PortRes_t stOutPortRes[2];
    MI_ISP_IMPL_PrePassRes_t stIspPrePassRes;
    MI_ISP_IMPL_UserPassRes_t stIspUserPassRes;
    MI_ISP_IMPL_PostPassRes_t stIspPostPassRes;
    MI_U32 u32TotalMultiChnNum;
    MI_U32 u32SnrFlag;
    MI_ISP_IMPL_ZoomInfo_t stZoomInfo;
    MI_ISP_CustSegAttr_t stCustSegAttr;
    MI_U32 u32SkipPass;
    MI_ISP_IMPL_PassId_e eFirstPass;
    MI_ISP_IMPL_PassId_e eLastPass;
    MI_ISP_IMPL_PassId_e eFirstConfigPass;
    MI_ISP_IMPL_PassId_e eLastConfigPass;
    MI_ISP_IMPL_PlaneRes_t stPlaneRes[2];
    MI_U32 u32MultidevTotalPlanenum;
    MI_U8 u8SensorPadMap[8];
};

typedef struct MI_ISP_IMPL_ChnRes_s MI_ISP_IMPL_ChnRes_t;

struct MI_ISP_IMPL_MhalIspChnRes_s
{
    MI_BOOL bUsed;
    MHalVpeSensorID_e eMhalSnrBindId;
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
    MI_ISP_IMPL_IqApiData_t stSetIqApiData[7];
    MI_ISP_IMPL_IqApiData_t stGetIqApiData[7];
    MI_BOOL bCreate;
    MI_ISP_DEV devId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_BOOL bInputHaveRealtimeBind;
    MI_U8 u8CreateChnlNum;
    MI_U32 u32MultiDevNum;
    MI_U32 u32CreateRefCnt;
    MI_ISP_DevAttr_t stIspDevAttr;
    MI_U32 u32Reserved0;
    CamOsAtomic_t stDevAtomRealtimeBind;
    CamOsAtomic_t stDevStartAtom;
    CamOsAtomic_t stDevEnqAtom[3];
    MI_BOOL bMultiSnrDrop;
    MI_ISP_IMPL_IsrAttr_t stIspIsrAttr;
    MI_ISP_IMPL_DropFenceInfo_t stIspDropFence[8];
    CamOsCondition_t stIspNoCmdqWaitDone;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    MI_U16 u16TaskFence;
    MHalVpeIspChGroup_e eCurUseIspChGroup;
    MI_BOOL bEnableRTPMSTR;
    MI_ISP_DEV mainDevId;
    MI_U32 au32SubDevId[1];
    MI_ISP_IMPL_ChnRes_t *pstChnRes[3];
    CamOsRwsem_t *pstIspChnnRwMutex[3];
    MI_ISP_IMPL_MhalIspChnRes_t stMhalIspChnRes[7];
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
    MI_BOOL bPassUseCmdq[1];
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
    MI_U8 au8SensorPadMap[3][8];
    MI_U32 u32ChnDbgLv[3][3];
    MI_U8 au8ChnMaxEnqTasks[3];
};

typedef struct MI_ISP_IMPL_DevDbgAttr_s MI_ISP_IMPL_DevDbgAttr_t;

struct MI_ISP_IMPL_ModuleDbgAttr_s
{
    MI_BOOL bSeg1Hdrout;
    MI_U32 u32DefaultDropNum;
    MI_S32 s32ForceOverlap;
    MI_S32 s32RotExtraBuf;
    MI_S32 s32BufLayout;
    MI_BOOL bDefaultDropFifoBuffer;
    MI_BOOL bFlushBuffer;
    MI_S32 s32ModuleTotalPlanenum;
    MI_BOOL bEnableSuspendWaitDone;
    MI_BOOL bEnableIspPerframeMask;
    MI_ISP_IMPL_DevDbgAttr_t stDevDbgAttr[1];
    MI_ISP_IMPL_HWOutPortDbgAttr_t stHWOutPortDbgAttr[2];
};

typedef struct MI_ISP_IMPL_ModuleDbgAttr_s MI_ISP_IMPL_ModuleDbglAttr_t;

struct MI_ISP_IMPL_ModuleRes_s
{
    MI_ISP_IMPL_DevRes_t stDevRes[1];
    MI_BOOL bUseIspChCroup[5];
    MI_U32 u32Sync3aType[5];
    MI_U8 u8UseIspChGroupCnt[5];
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
    MI_S32 (*OnISP_TRANS_FuncToPassId)(MI_ISP_IMPL_FuncNode_e, MI_ISP_IMPL_ChnRes_t *, MI_ISP_IMPL_PassId_e *);
    MI_S32 (*OnISP_IMPL_LockChn)(MI_ISP_IMPL_ChnRes_t *);
    MI_S32 (*OnISP_IMPL_UnLockChn)(MI_ISP_IMPL_ChnRes_t *);
    MS_BOOL (*OnCOMMON_ISP_Close)(MI_ISP_DEV, MI_ISP_CHANNEL);
    MS_BOOL (*OnCOMMON_ISP_PROC_ConfigDataGen)(MI_ISP_DEV, MI_ISP_CHANNEL, MS_BOOL);
    MI_U32 (*DRV_ISP_CLK_GetClkRate)(MI_U32);
    void (*DRV_ISP_CLK_SetClkRate)(MI_U32, MI_U32);
    MI_S32 (*DRV_ISP_PROXY_IpReset)(MI_U32, MI_U32);
    MI_U32 (*LIBCAMERA_IspMidGetHdrRingDivider)(MI_U32);
    void (*LIBCAMERA_IspMidSetHdrRingDivider)(MI_U32, MI_U32);
    const MI_U16 *(*IspMLoadTableGet)(MLOAD_HANDLE, int);
    MI_U32 (*BufPoolGetMaxUsed)(BufPoolHandle);
    void (*IspLogSetEn)(int, int);
    void (*CameraDebugSetControlFlag)(u32, int, u32, unsigned char);
    void (*HalIspMaskIntAll)(HAL_ISP_HANDLE);
    int (*DrvIspMloadRead)(u32, int, int, int, ISP_MLOAD_OUTPUT *);
    int (*IspHalDbgRegtoStr)(IspHalDbgRegBank_t *, char *);
    int (*IspHalDbgRegDump)(HAL_ISP_HANDLE, u32);
    void (*IspHalDbgRegRelease)(IspHalDbgRegInfo_t *);
};

typedef struct MI_ISP_ProcfsOps_s MI_ISP_ProcfsOps_t;

struct MI_ISP_ModDbgParams_s
{
    MI_ISP_IMPL_ModuleRes_t *pstIspModRes;
    MI_ISP_ProcfsOps_t *pstIspProcfsOps;
    DrvIspHandle_t (*pstDrvIspHnd)[1];
    ChipInfo_t *pstChipInfo;
    char *pIspRoot;
    MI_U32 *pu32IspHalLogFlag;
    MLOAD_HANDLE (*ptBakMloadHandle)[MLOAD_MAX_HANDLE];
    MI_U32 *pnIspDbgSkipFuncFlag;
    CommonIspDev_t *pstCommonIspDev;
    IspIsrStatis_t *pstIspInts;
    IspFrameIntervalInfo_t (*pstIspFrameIntervalInfo)[1][ISP_INT_GROUP_MAX][16];
    IspIrqTimeStamp_t (*pstIspIrqTS)[1][ISP_INT_GROUP_MAX];
    MI_U32 (*pu32IspIrqLineCnt)[1][ISP_INT_GROUP_MAX][16];
    MI_U32 (*pu32IspIrqLineCntStats)[1][ISP_INT_GROUP_MAX][16][16];
    MI_U16 *pu16IspFrameModeEn;
    MI_U16 *pu16IspChMap;
    MI_U32 (*pu32IspFrameDoneIntCnt)[1][ISP_INT_FRAME_CH_MAX];
    MI_U32 (*pu32IspFrameDonePeriod)[1][ISP_INT_FRAME_CH_MAX];
    IspHalDbgRegInfo_t *pstIspDbgRegInfo;
};

typedef struct MI_ISP_ModDbgParams_s MI_ISP_ModDbgParams_t;

#endif
