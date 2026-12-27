#ifndef _MI_VIF_IMPL_DATATYPE_H_
#define _MI_VIF_IMPL_DATATYPE_H_

typedef struct DRV_VIF_FrameInfo_s DRV_VIF_FrameInfo_t;
typedef struct MI_VIF_CallBackParam_s MI_VIF_CallBackParam_t;
typedef struct MI_VIF_DevAttr_s MI_VIF_DevAttr_t;
typedef struct MI_VIF_ForceFrameParams_s MI_VIF_ForceFrameParams_t;
typedef struct MI_VIF_FrameEndInfo_s MI_VIF_FrameEndInfo_t;
typedef struct MI_VIF_GroupAttr_s MI_VIF_GroupAttr_t;
typedef struct MI_VIF_IMPL_BuffInfo_s MI_VIF_IMPL_BuffInfo_t;
typedef struct MI_VIF_IMPL_BufferInfo_s MI_VIF_IMPL_BufferInfo_t;
typedef struct MI_VIF_IMPL_CallBackList_s MI_VIF_IMPL_CallBackList_t;
typedef struct MI_VIF_IMPL_ChnNode_s MI_VIF_IMPL_ChnNode_t;
typedef struct MI_VIF_IMPL_CommonBuffInfo_s MI_VIF_IMPL_CommonBuffInfo_t;
typedef struct MI_VIF_IMPL_DevCtlAttr_s MI_VIF_IMPL_DevCtlAttr_t;
typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;
typedef struct MI_VIF_IMPL_DropFrame_s MI_VIF_IMPL_DropFrame_t;
typedef struct MI_VIF_IMPL_DrvChnCtlAttr_s MI_VIF_IMPL_DrvChnCtlAttr_t;
typedef struct MI_VIF_IMPL_DrvChnRes_s MI_VIF_IMPL_DrvChnRes_t;
typedef struct MI_VIF_IMPL_DrvInputRes_s MI_VIF_IMPL_DrvInputRes_t;
typedef struct MI_VIF_IMPL_DrvOutputRes_s MI_VIF_IMPL_DrvOutputRes_t;
typedef struct MI_VIF_IMPL_DrvRes_s MI_VIF_IMPL_DrvRes_t;
typedef struct MI_VIF_IMPL_FrameInfo_s MI_VIF_IMPL_FrameInfo_t;
typedef struct MI_VIF_IMPL_GroupCtlAttr_s MI_VIF_IMPL_GroupCtlAttr_t;
typedef struct MI_VIF_IMPL_GroupRes_s MI_VIF_IMPL_GroupRes_t;
typedef struct MI_VIF_IMPL_HDRInfo_s MI_VIF_IMPL_HDRInfo_t;
typedef struct MI_VIF_IMPL_IRStatusInfo_s MI_VIF_IMPL_IRStatusInfo_t;
typedef struct MI_VIF_IMPL_InputNode_s MI_VIF_IMPL_InputNode_t;
typedef struct MI_VIF_IMPL_InternalCallBackParam_s MI_VIF_IMPL_InternalCallBackParam_t;
typedef struct MI_VIF_IMPL_ModDbgParams_s MI_VIF_IMPL_ModDbgParams_t;
typedef struct MI_VIF_IMPL_ModRes_s MI_VIF_IMPL_ModRes_t;
typedef struct MI_VIF_IMPL_ModuleCtlAttr_s MI_VIF_IMPL_ModuleCtlAttr_t;
typedef struct MI_VIF_IMPL_MutexInfo_s MI_VIF_IMPL_MutexInfo_t;
typedef struct MI_VIF_IMPL_OutputNode_s MI_VIF_IMPL_OutputNode_t;
typedef struct MI_VIF_IMPL_PorttCtlAttr_s MI_VIF_IMPL_PortCtlAttr_t;
typedef struct MI_VIF_IMPL_PortDbgInfo_s MI_VIF_IMPL_PortDbgInfo_t;
typedef struct MI_VIF_IMPL_PortRes_s MI_VIF_IMPL_PortRes_t;
typedef struct MI_VIF_IMPL_ProcfsOps_s MI_VIF_IMPL_ProcfsOps_t;
typedef struct MI_VIF_IMPL_SensorMonitorInfo_s MI_VIF_IMPL_SensorMonitorInfo_t;
typedef struct MI_VIF_IMPL_SensorMonitorParm_s MI_VIF_IMPL_SensorMonitorParm_t;
typedef struct MI_VIF_OutputPortAttr_s MI_VIF_OutputPortAttr_t;
typedef struct MI_VIF_SleepModeParams_s MI_VIF_SleepModeParams_t;
typedef struct DRV_VIF_ChnCap_s VifChnCap_t;
typedef struct DRV_VIF_ChnCfg_s VifChnCfg_t;
typedef struct DRV_VIF_StsInfo_s VifFrameInfo_t;
typedef struct DRV_VIF_InputCap_s VifInputCap_t;
typedef struct DRV_VIF_InputCfg_s VifInputCfg_t;
typedef struct DRV_VIF_OutputCap_s VifOutputCap_t;
typedef struct DRV_VIF_OutputCfg_s VifOutputCfg_t;
typedef struct DRV_VIF_OutputStat_s VifOutputStat_t;
typedef struct DRV_VIF_PatGenCfg_s VifPatGenCfg_t;
typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;
typedef struct mi_sys_BindSetting_s mi_sys_BindSetting_t;
typedef struct mi_vif_InternalMetaData_s mi_vif_InternalMetaData_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_vif_datatype.h"
#include "mi_vif_internal.h"

typedef enum
{
    E_MI_VIF_PORT_WORK_MODE_REALTIME = 0,
    E_MI_VIF_PORT_WORK_MODE_FRAMEMODE = 1,
    E_MI_VIF_PORT_WORK_MODE_MAX = 2,
} MI_VIF_PortWorkMode_e;

struct MI_VIF_IMPL_BufferInfo_s
{
    struct CamOsListHead_t stBufferListNode;
    MI_U32 u32OutputId;
    MI_U32 u32TaskId;
    MI_U64 u64MetaData;
    MI_U64 u64Pts;
    MI_PHY phyAddr;
    MI_BOOL bSkipFrame;
    MI_BOOL bNeedDrop;
    MI_BOOL bFramedone;
    MI_SYS_PixelFormat_e eBuffPixel;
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
    MI_U32 u32WriteCnt;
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
    VifFrameInfo_t stForceDrvFrameInfo;
};

typedef struct MI_VIF_IMPL_PortDbgInfo_s MI_VIF_IMPL_PortDbgInfo_t;

struct MI_VIF_IMPL_CommonBuffInfo_s
{
    MI_U32 u32TaskId;
    MI_SYS_PixelFormat_e eBuffPixel;
    MI_SYS_CompressMode_e eCompressMode;
    VifNewCrcMode_e eCrcMode;
    MI_U16 u16BuffWidth;
    MI_U16 u16BuffHeight;
    MI_U32 u32BufferSize;
    MI_U16 u16BuffStride[3];
    MI_PHY phyAddr[3];
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_U32 u32MetaDataTypeMask;
    MI_PHY PhyMetaDataAddr[6];
    MI_U32 u32MetaDataSize[6];
};

typedef struct MI_VIF_IMPL_CommonBuffInfo_s MI_VIF_IMPL_CommonBuffInfo_t;

struct MI_VIF_IMPL_PortRes_s
{
    MI_U8 u8PortId;
    MI_BOOL bEnable;
    MI_U8 u8RefCnt;
    MI_VIF_OutputPortAttr_t stOutputPortAttr;
    struct CamOsListHead_t stDrvOutputListHead;
    MI_U32 u32OutputNum;
    MI_VIF_OutputPortAttr_t stOrgOutputPortAttr;
    MI_U64 prePts;
    MI_SYS_PixelFormat_e eMIPixFormat;
    MI_SYS_DataPrecision_e eMIDataPrec;
    MI_SYS_BayerId_e eBayerId;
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
    MI_VIF_IMPL_DropFrame_t stDropFrameInfo[8];
    MI_U32 u32FenceID;
    MI_U64 u64EventCnt[5];
    MI_U64 u64CurFinishNum;
    MI_U8 u8FindBufInListDepth;
    MI_U8 u8LastPhylayoutType;
    MI_BOOL bFristEnable;
};

typedef struct MI_VIF_IMPL_PortRes_s MI_VIF_IMPL_PortRes_t;

struct MI_VIF_IMPL_DrvInputRes_s
{
    MI_U32 u32InputId;
    VifInputStatus_e eStatus;
    VifInputCfg_t stDrvInputCfg;
    VifInputCap_t stDrvInputCap;
};

typedef struct MI_VIF_IMPL_DrvInputRes_s MI_VIF_IMPL_DrvInputRes_t;

struct MI_VIF_IMPL_DrvChnRes_s
{
    MI_U32 u32ChnId;
    VifOutputStatus_e eStatus;
    VifChnCap_t stDrvChnCap;
    VifChnCfg_t stDrvChnCfg;
    MI_U32 u32ChnNeedUseOutputId;
    MI_U32 u32OutputId;
    MI_U32 u32FramestartNum;
    MI_U32 u32FramedoneNum;
    MI_U32 u32NeedNewTaskNum;
    MI_U32 u32NeedDeqTaskNum;
    MI_U64 u64FSTimestamp;
    MI_U32 u32FSInterval;
    MI_U32 u32FrameActive;
    mi_vif_InternalMetaData_t stMetaData;
};

typedef struct MI_VIF_IMPL_DrvChnRes_s MI_VIF_IMPL_DrvChnRes_t;

struct MI_VIF_IMPL_DrvOutputRes_s
{
    MI_U32 u32OutputId;
    MI_U8 bOutputEn;
    MI_U32 u32BindChnId;
    VifOutputStatus_e eStatus;
    VifOutputCap_t stDrvOutputCap;
    VifOutputCfg_t stOuputCfg;
    MI_U64 u64FSTimestamp;
    MI_U32 u32FSInterval;
    MI_VIF_IMPL_CommonBuffInfo_t stOutputBufferInfo;
    DRV_VIF_FrameInfo_t stDrvFrameInfoSave;
    MI_U32 u32OutputExtHeight;
    MI_U64 u64EventCnt[5];
    DRV_VIF_AiPipeMsg_t stPipeMsg;
};

typedef struct MI_VIF_IMPL_DrvOutputRes_s MI_VIF_IMPL_DrvOutputRes_t;

struct MI_VIF_IMPL_InputNode_s
{
    struct CamOsListHead_t stInputListNode;
    MI_VIF_IMPL_DrvInputRes_t *stDrvInputRes;
};

typedef struct MI_VIF_IMPL_InputNode_s MI_VIF_IMPL_InputNode_t;

struct MI_VIF_IMPL_ChnNode_s
{
    struct CamOsListHead_t stChnListNode;
    MI_VIF_IMPL_DrvChnRes_t *stDrvChnRes;
};

typedef struct MI_VIF_IMPL_ChnNode_s MI_VIF_IMPL_ChnNode_t;

struct MI_VIF_IMPL_OutputNode_s
{
    struct CamOsListHead_t stOutputListNode;
    MI_VIF_IMPL_DrvOutputRes_t *stDrvOutputRes;
};

typedef struct MI_VIF_IMPL_OutputNode_s MI_VIF_IMPL_OutputNode_t;

struct MI_VIF_IMPL_HDRInfo_s
{
    MI_U32 u32LEFChnId;
    MI_U32 u32MEFChnId;
    MI_U32 u32SEFChnId;
};

typedef struct MI_VIF_IMPL_HDRInfo_s MI_VIF_IMPL_HDRInfo_t;

struct MI_VIF_IMPL_FrameInfo_s
{
    MI_U64 u64FrameStartPts;
    MI_U64 u64OutputTaskDonePts;
};

typedef struct MI_VIF_IMPL_FrameInfo_s MI_VIF_IMPL_FrameInfo_t;

struct MI_VIF_IMPL_DevRes_s
{
    MI_VIF_DEV u8DevId;
    MI_BOOL bEnable;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_VIF_DevAttr_t stDevAttr;
    struct CamOsListHead_t stDrvChnListHead;
    MI_U32 u32ChnNum;
    MI_VIF_IMPL_HDRInfo_t stHDRInfo;
    MI_U32 u32MainChnId;
    MI_VIF_IMPL_PortRes_t stPortRes[12];
    CamOsRwsem_t stDevMutex;
    CamOsSpinlock_t stSpinlock;
    MI_VIF_IMPL_MutexInfo_t stDevMutexInfo[4];
    MI_BOOL bNeedVifUnmask;
    CamOsTimer_t vif_fake_isr;
    MI_BOOL bUseTimer;
    MI_BOOL bDrvException;
    MI_BOOL bIspExpectFormatDrity;
    MI_SYS_PixelFormat_e eIspExpectFormat;
    MI_U32 u32SkipCnt;
    MI_U32 u32EnqRunCnt;
    MI_U32 u32AsyncOutPutTaskCnt;
    MI_U32 u32MetaInfoCnt;
    MI_U32 u32EnqueCnt;
    MI_U32 u32BarrierCnt;
    MI_U32 u32CheckCnt;
    MI_U32 u32DequeCnt;
    MI_U32 u32RewindCnt;
    MI_U32 u32DropTaskCnt;
    MI_U32 u32AsyncLastIsrNum;
    MI_U32 u32BufReleaseCnt;
    MI_U32 u32SleepModeEnqCnt;
    MI_U32 u32SleepModeDeqCnt;
    MI_U8 u8CoreId;
    MI_U8 u8IrInfo;
    CamOsMemCache_t stDevCachePool;
    MI_BOOL bStrSuspend;
    MI_BOOL bSensorSuspend;
    MI_BOOL bFastAERun;
    void *pstHwTimer;
    MI_BOOL bSleepModeParamUpdate;
    MI_VIF_ForceFrameParams_t stForceFrameParam;
    MI_VIF_SleepModeParams_t stSleepModeParams;
    MI_VIF_SleepModeParams_t stSleepModeParamsBackup;
    MI_VIF_FrameEndInfo_t stFrameEndInfo;
    MI_VIF_IMPL_FrameInfo_t stFrameInfo;
    MI_BOOL bSuspendInQueue;
    MI_BOOL bDisableSnrResumeOnce;
    MI_U32 u32DualSnrStatus;
};

typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;

struct MI_VIF_IMPL_DrvRes_s
{
    MI_VIF_IMPL_DrvInputRes_t stDrvInputRes[3];
    MI_VIF_IMPL_DrvChnRes_t stDrvChnRes[12];
    MI_VIF_IMPL_DrvOutputRes_t stDrvOutputRes[8];
};

typedef struct MI_VIF_IMPL_DrvRes_s MI_VIF_IMPL_DrvRes_t;

struct MI_VIF_IMPL_IRStatusInfo_s
{
    MI_U64 u64FrameCnt;
    MI_U8 u8CurrentIRStatus;
    MI_U8 u8LastIRStatus;
};

typedef struct MI_VIF_IMPL_IRStatusInfo_s MI_VIF_IMPL_IRStatusInfo_t;

struct MI_VIF_IMPL_GroupRes_s
{
    MI_U8 u8GroupId;
    MI_BOOL bCreate;
    MI_BOOL bEnable;
    MI_VIF_IMPL_DevRes_t stDevRes[4];
    MI_U32 u32InputNum;
    struct CamOsListHead_t stDrvInputListHead;
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_VIF_SNRPad_e eBindSnrPadId;
    MI_U32 u32GroupMapCnt;
    MI_VIF_IMPL_IRStatusInfo_t stIRStatusInfo;
};

typedef struct MI_VIF_IMPL_GroupRes_s MI_VIF_IMPL_GroupRes_t;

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
    MI_U8 u8DevFixedOutput;
    MI_BOOL bDevEnableFrameStartPts;
    MI_VIF_IMPL_PortCtlAttr_t stPortCtlAttr[1];
};

typedef struct MI_VIF_IMPL_DevCtlAttr_s MI_VIF_IMPL_DevCtlAttr_t;

struct MI_VIF_IMPL_DrvChnCtlAttr_s
{
    MI_U32 u32ChnNeedUseOutputId;
};

typedef struct MI_VIF_IMPL_DrvChnCtlAttr_s MI_VIF_IMPL_DrvChnCtlAttr_t;

struct MI_VIF_IMPL_GroupCtlAttr_s
{
    MI_VIF_IMPL_DevCtlAttr_t stDevCtlAttr[4];
    VifPatGenCfg_t stVifPatGen;
    VifPatGenCfg_t stOrigVifPatGen;
};

typedef struct MI_VIF_IMPL_GroupCtlAttr_s MI_VIF_IMPL_GroupCtlAttr_t;

struct MI_VIF_IMPL_ModuleCtlAttr_s
{
    MI_BOOL bSupportIrq;
    MI_BOOL bUseReset;
    MI_BOOL bUseFixedOutput;
    MI_BOOL bUseHWTimer;
    MI_U32 u32TimeoutMs;
    MI_U32 u32threadPriority;
    MI_U32 u32CpuMaskAffinity;
    MI_U32 u32VifClkRate;
    MI_U32 u32SensorMonitorTimer;
    MI_BOOL bSensorMonitor;
    MI_U8 u32MulSnrRtValidCnt;
    MI_U8 u8VifGpio[3];
    MI_VIF_IMPL_GroupCtlAttr_t stGroupCtlAttr[3];
    MI_VIF_IMPL_DrvChnCtlAttr_t stDrvChnCtlAttr[12];
};

typedef struct MI_VIF_IMPL_ModuleCtlAttr_s MI_VIF_IMPL_ModuleCtlAttr_t;

typedef struct
{
    void *pIspCbfp;
    CamOsMutex_t stIspCbMutex;
} MI_VIF_IMPL_IspCallBack_t;

struct MI_VIF_IMPL_SensorMonitorInfo_s
{
    MI_U32 nSensorMap;
    MI_U32 nPrePixCnt[3];
    MI_U32 nPreLineCnt[3];
    MI_BOOL bFirstFlag[3];
    MI_BOOL bErrflag[3];
    CamOsTimer_t tMonitorTimer;
};

typedef struct MI_VIF_IMPL_SensorMonitorInfo_s MI_VIF_IMPL_SensorMonitorInfo_t;

struct MI_VIF_IMPL_SensorMonitorParm_s
{
    MI_U8 u8SnrPad;
};

typedef struct MI_VIF_IMPL_SensorMonitorParm_s MI_VIF_IMPL_SensorMonitorParm_t;

struct MI_VIF_IMPL_ModRes_s
{
    MI_U8 u8InitCnt;
    MI_VIF_IMPL_GroupRes_t stGroupRes[3];
    CamOsMutex_t stMutex;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_VIF_IMPL_DrvRes_t stDrvRes;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr;
    CamOsAtomic_t u32RealtimeBindCnt;
    MI_U32 u32DevMultiMask;
    MI_VIF_IMPL_IspCallBack_t stIspCallBack;
    MI_VIF_IMPL_SensorMonitorInfo_t stMonitorHandle;
    CamOsAtomic_t u32RealtimeTaskCnt;
    MI_S32 s32NewRealtimeCh;
};

typedef struct MI_VIF_IMPL_ModRes_s MI_VIF_IMPL_ModRes_t;

struct MI_VIF_IMPL_BuffInfo_s
{
    VifBufStatus_e nStatus;
    MI_SYS_FieldType_e eFieldType;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_DataPrecision_e eDataPrec;
    VifNewCrcMode_e eCrcMode;
    u64 u64PhyAddr[2];
    u64 u64PhyAddr_hdr[2];
    u64 nPTS;
    u64 nMiPriv;
    u64 u64MetaInfo;
    u32 u32Stride[2];
    u16 nCropX;
    u16 nCropY;
    u16 nCropW;
    u16 nCropH;
    u8 u8SkipFrame;
    u8 u8DropFrame;
    u8 u8CusFrameId;
};

typedef struct MI_VIF_IMPL_BuffInfo_s MI_VIF_IMPL_BuffInfo_t;

struct MI_VIF_IMPL_ProcfsOps_s
{
    MI_S32 (*OnVIF_DRVCFG_Datagen)(MI_U32, MI_BOOL);
    MI_S32 (*OnVIF_DRVCFG_QueryFrameInfo)(MI_VIF_DEV, MI_U32, DRV_VIF_FrameInfo_t *);
    MI_S32 (*OnVIF_DRVCFG_PatGen)(MI_U32);
    MI_S32 (*OnVIF_DRVCFG_PortStatQuery)(MI_U32, MI_VIF_PORT, VifOutputStat_t *);
    MI_S32 (*OnVIF_DEBUG_HWReset)(MI_U32);
    MI_S32 (*OnVIF_TRANS_PixelToString)(MI_SYS_PixelFormat_e, char *);
    MI_S32 (*OnVIF_IMPL_SetOutputPortAttr)(MI_VIF_DEV, MI_VIF_PORT, MI_VIF_OutputPortAttr_t *);
    MI_S32 (*OnVIF_IMPL_LockDev)(MI_VIF_IMPL_DevRes_t *);
    MI_S32 (*OnVIF_IMPL_UnLockDev)(MI_VIF_IMPL_DevRes_t *);
    MI_S32 (*OnVIF_IMPL_EnableOutputPort)(MI_VIF_DEV, MI_VIF_PORT);
    MI_S32 (*OnVIF_IMPL_DisableOutputPort)(MI_VIF_DEV, MI_VIF_PORT);
    MI_S32 (*OnVIF_DRVCFG_InputStream)(MI_VIF_DEV, MI_BOOL, MI_BOOL);
    MI_S32 (*OnVIF_DEBUG_SetClk)(MI_U32, MI_U32);
    MI_S32 (*OnVIF_DEBUG_GetClk)(MI_U32, MI_U32 *);
    MI_U32 (*OnVIF_DEBUG_GetClkRateByIdx)(MI_U32, MI_U32);
    MI_U32 (*OnVIF_DEBUG_GetClkDfs)(MI_U32, MI_U8 *, MI_U8 *);
    MI_S32 (*OnVIF_DEBUG_GetInts)(void *, MI_U8);
    MI_S32 (*OnVIF_DEBUG_GetInfo)(void *, MI_U8);
    MI_S32 (*OnVIF_DEBUG_GetWdmaInt)(void *, MI_U8);
    MI_S32 (*OnVIF_DEBUG_GetHwTimer)(void *, MI_U8);
};

typedef struct MI_VIF_IMPL_ProcfsOps_s MI_VIF_IMPL_ProcfsOps_t;

struct MI_VIF_IMPL_ModDbgParams_s
{
    MI_VIF_IMPL_ModRes_t *pstVifModRes;
    MI_VIF_IMPL_ProcfsOps_t *pstVifProcfsOps;
    CamOsMutex_t tLock;
};

typedef struct MI_VIF_IMPL_ModDbgParams_s MI_VIF_IMPL_ModDbgParams_t;

#endif
