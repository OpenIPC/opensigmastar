#ifndef _MI_ISP_IMPL_DATATYPE_H_
#define _MI_ISP_IMPL_DATATYPE_H_

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mhal_vpe_isp.h"
#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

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

struct MI_ISP_IMPL_InBuffInfo_s
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_WindowRect_t stBufferRect;
    MI_U64 u64MetaInfo;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_PHY phyAddr[3];
    MI_U32 u32Stride[3];
};

typedef struct MI_ISP_IMPL_InBuffInfo_s MI_ISP_IMPL_InBuffInfo_t;

struct MI_ISP_IMPL_CallBackParam_s
{
    MI_ISP_CallBackParam_t stCallBackParam;
    struct CamOsListHead_t stCallBackList;
};

typedef struct MI_ISP_IMPL_CallBackParam_s MI_ISP_IMPL_CallBackParam_t;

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
    MI_U32 u32FrameDoneCnt;
    MI_U32 u32FrameDropCnt;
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
    MI_U32 u32DevId;
};

typedef struct MI_ISP_IMPL_DumpTaskList_s MI_ISP_IMPL_DumpTaskList_t;

struct MI_ISP_IMPL_DbgCBFunc_s
{
    MI_U64 u64EnterTime;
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
    MI_SYS_BufferAllocation_t *pst_buf_alloc;
    MI_SYS_USER_MAP_CTX usr_process_ctx;
};

typedef struct MI_ISP_IMPL_IqApiBuffHashEntry_s MI_ISP_IMPL_IqApiBuffHashEntry_t;

struct MI_ISP_IMPL_IqApiData_s
{
    CamOsTsem_t stIspApiDataMutex;
    void *pvirIQApiData;
};

typedef struct MI_ISP_IMPL_IqApiData_s MI_ISP_IMPL_IqApiData_t;

struct MI_ISP_IMPL_DevDbgAttr_s
{
    MI_U32 u32Dbglev;
    MI_BOOL bUseCmdq;
    MI_BOOL bProtectBuff;
    MI_S8 s8ProtectBuffName[128];
    MI_U32 u32ProtectBuffSize;
    char s8IPClientId[128];
    MI_PHY phyProtectBuff;
};

typedef struct MI_ISP_IMPL_DevDbgAttr_s MI_ISP_IMPL_DevDbgAttr_t;

struct MI_ISP_IMPL_ChnDbgInfo_s
{
    MI_ISP_IMPL_DbgCBFunc_t stPrePareFuncDbg;
    MI_ISP_IMPL_DbgCBFunc_t stEnqueFuncDbg;
    MI_ISP_IMPL_DbgCBFunc_t stBarierFuncDbg;
    MI_ISP_IMPL_DbgCBFunc_t stCheckInCnt;
    MI_ISP_IMPL_DbgCBFunc_t stCheckOutCnt;
    MI_ISP_IMPL_DbgCBFunc_t stDequeFuncDbg;
    MI_U64 u64DropTaskCnt;
    MI_U64 u64ChnFrameCnt;
    MI_U16 u16DumpTaskFileNum;
    MI_U32 u32Dbglev;
    MI_BOOL bClearBindQ;
    MI_U64 u64LastTaskDoneTime;
    MI_U32 u32Atom0Cnt;
    MI_U32 u32EnqueOutTaskNullCnt;
    MI_BOOL bClearInputBuffer;
    MI_BOOL bClearDoneBuffer;
    MI_U64 u64IspProcessMaxTime;
    MI_S8 s8DumpFilePath[32];
    MI_BOOL bOnlyDumpResChange;
    MI_S32 bDumpPort;
    MI_BOOL bSendOneFrame;
};

typedef struct MI_ISP_IMPL_ChnDbgInfo_s MI_ISP_IMPL_ChnDbgInfo_t;

struct MI_ISP_IMPL_PortDebugInfo_s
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
    MI_U32 u32OutputBuffStride;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_ISP_IMPL_PortDebugInfo_t stPortDebugInfo;
};

typedef struct MI_ISP_IMPL_OutputRes_s MI_ISP_IMPL_OutputRes_t;

struct MI_ISP_IMPL_InputRes_s
{
    MI_BOOL bEnable;
    MI_ISP_PORT InputPortId;
    MI_SYS_WindowRect_t stInputRect;
    MI_SYS_WindowRect_t stOrgInputRect;
    MI_BOOL bUserSetInputCrop;
    MI_SYS_PixelFormat_e eInputPixel;
    MI_U32 u32InputBuffStride;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
};

typedef struct MI_ISP_IMPL_InputRes_s MI_ISP_IMPL_InputRes_t;

#define MI_ISP_SPLIT_SUB_CHN_NUM 2

struct MI_ISP_IMPL_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_ISP_CHANNEL chnId;
    MI_ISP_DEV devId;
    MI_ISP_ChannelAttr_t stIspChnAttr;
    MI_ISP_ChnParam_t stIspChnParam;
    MI_ISP_ChnParam_t stOrgIspChnParam;
    void *pIspCtx[32];
    MHalVpeIspInputConfig_t stMhalIspInputCfg;
    MHalVpeIspRotationConfig_t stMhalIspRotCfg;
    MHalVpeIspChGroup_e eIspChGroup;
    MI_ISP_IMPL_ChnMutexInfo_t stChnMutexInfo[4];
    MI_U32 u32DropFrameCnt;
    MI_ISP_IMPL_InputRes_t stInputPortRes[1];
    MI_ISP_IMPL_OutputRes_t stOutputPortRes[3];
    CamOsAtomic_t stAtomTask;
    MI_ISP_IMPL_ChnDbgInfo_t stChnDbgInfo;
    MI_U32 u32TotalMultiChnNum;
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
    MI_BOOL bNeedIspInputCfg;
    MI_BOOL bSplit;
    MI_ISP_Overlap_e eOverlap;
    MI_U32 u32SubOutputX;
};

typedef struct MI_ISP_IMPL_ChnRes_s MI_ISP_IMPL_ChnRes_t;

struct MI_ISP_IMPL_DevRes_s
{
    MI_ISP_IMPL_DevDbgAttr_t stDevDbgAttr;
    MI_ISP_IMPL_CallBackList_t stCallBackListHead[2];
    MI_BOOL bCreate;
    MI_ISP_DEV devId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_BOOL bInputHaveRealtimeBind;
    MI_U8 u8CreateChnlNum;
    MI_U8 u8MultiDevNum;
    MI_ISP_DevAttr_t stIspDevAttr;
    MI_ISP_IMPL_IsrAttr_t stIspIsrAttr;
    MI_ISP_IMPL_DropFenceInfo_t stIspDropFence[8];
    MI_U8 u8InitAtomValue;
    CamOsCondition_t stIspNoCmdqWaitDone;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    MHalVpeIspChGroup_e eCurUseIspChGroup;
    MI_ISP_IMPL_ChnRes_t *pstChnRes[32];
    MI_ISP_IMPL_IqApiData_t stSetIqApiData[32];
    MI_ISP_IMPL_IqApiData_t stGetIqApiData[32];
};

typedef struct MI_ISP_IMPL_DevRes_s MI_ISP_IMPL_DevRes_t;

struct MI_ISP_IMPL_ModuleRes_s
{
    MI_ISP_IMPL_DevRes_t stDevRes[1];
    MI_U32 u32InitCnt;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
    CamOsTsem_t stIqApiData_hash_semphore;
};

typedef struct MI_ISP_IMPL_ModuleRes_s MI_ISP_IMPL_ModuleRes_t;

#endif
