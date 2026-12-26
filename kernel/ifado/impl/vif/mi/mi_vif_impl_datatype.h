#ifndef _MI_VIF_IMPL_DATATYPE_H_
#define _MI_VIF_IMPL_DATATYPE_H_

#include "../../../interface/include/sys/mi_sys_internal.h"
#include "../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../drv/pub/drv_vif_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"

#define MI_VIF_GROUP_NUM_MAX     3
#define MI_VIF_DEV_NUM_PER_GROUP 4
#define MI_VIF_DEV_NUM_MAX       (MI_VIF_GROUP_NUM_MAX * MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_PORT_NUM_MAX      12
#define MI_VIF_OUTPUT_NUM_MAX    5

struct CamOsListHead_t;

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
    DRV_VIF_FrameInfo_t stForceDrvFrameInfo;
};

typedef struct MI_VIF_IMPL_PortDbgInfo_s MI_VIF_IMPL_PortDbgInfo_t;

struct MI_VIF_IMPL_CommonBuffInfo_s
{
    MI_U32 u32TaskId;
    MI_SYS_PixelFormat_e eBuffPixel;
    MI_SYS_CompressMode_e eCompressMode;
    DRV_VIF_CrcMode_e eCrcMode;
    MI_U16 u16BuffWidth;
    MI_U16 u16BuffHeight;
    MI_U32 u32BufferSize;
    MI_U16 u16BuffStride[3];
    MI_PHY phyAddr[3];
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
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
    MI_U64 u64MetaInfo;
    MI_SYS_PixelFormat_e eMIPixFormat;
    MI_SYS_DataPrecision_e eMIDataPrec;
    MI_U64 u64SysPtsOffset;
    CamOsAtomic_t stAtomTask;
    MI_U16 u16InitAtom;
    mi_sys_BindChnPort_t stBindModeInfo;
    mi_sys_BindSetting_t stBindSetting;
    MI_BOOL bFrc;
    MI_BOOL bAllocBufferReferIsr;
    MI_U32 u32OutputExtHeight;
    MI_VIF_IMPL_PortDbgInfo_t stPortDbgInfo;
    MI_U64 u64Addr0Cnt;
    MI_SYS_PixelFormat_e eUserPixel;
    struct CamOsListHead_t stBufferListHead;
    CamOsSpinlock_t stBufferSpinlock;
    MI_U32 u32FenceID;
    MI_U32 u32EventCnt[5];
    MI_U64 u64CurFinishNum;
    MI_U8 u8FindBufInListDepth;
    MI_U8 u8LastPhylayoutType;
};

typedef struct MI_VIF_IMPL_PortRes_s MI_VIF_IMPL_PortRes_t;

struct MI_VIF_DrvInputRes_s
{
    MI_U32 u32InputId;
    DRV_VIF_InputStatus_e eStatus;
    DRV_VIF_InputCfg_t stDrvInputCfg;
    DRV_VIF_InputCap_t stDrvInputCap;
};

typedef struct MI_VIF_DrvInputRes_s MI_VIF_DrvInputRes_t;

struct MI_VIF_DrvChnRes_s
{
    MI_U32 u32ChnId;
    DRV_VIF_OutputStatus_e eStatus;
    DRV_VIF_ChnCap_t stDrvChnCap;
    DRV_VIF_ChnCfg_t stDrvChnCfg;
    MI_U32 u32ChnNeedUseOutputId;
    MI_U32 u32OutputId;
    MI_U32 u32FramestartNum;
    MI_U32 u32FramedoneNum;
    MI_U32 u32NeedNewTaskNum;
    MI_U32 u32NeedDeqTaskNum;
    MI_U64 u64FSTimestamp;
    MI_U32 u32FSInterval;
    MI_U32 u32FrameActive;
};

typedef struct MI_VIF_DrvChnRes_s MI_VIF_DrvChnRes_t;

struct MI_VIF_DrvOutputRes_s
{
    MI_U32 u32OutputId;
    MI_U8 bOutputEn;
    MI_U32 u32BindChnId;
    DRV_VIF_OutputStatus_e eStatus;
    DRV_VIF_OutputCap_t stDrvOutputCap;
    DRV_VIF_OutputCfg_t stOuputCfg;
    MI_U64 u64FSTimestamp;
    MI_U32 u32FSInterval;
    MI_VIF_IMPL_CommonBuffInfo_t stOutputBufferInfo;
    MI_U32 u32OutputExtHeight;
    MI_U32 u32EventCnt[5];
};

typedef struct MI_VIF_DrvOutputRes_s MI_VIF_DrvOutputRes_t;

struct MI_VIF_IMPL_InputNode_s
{
    struct CamOsListHead_t stInputListNode;
    MI_VIF_DrvInputRes_t *stDrvInputRes;
};

typedef struct MI_VIF_IMPL_InputNode_s MI_VIF_IMPL_InputNode_t;

struct MI_VIF_IMPL_ChnNode_s
{
    struct CamOsListHead_t stChnListNode;
    MI_VIF_DrvChnRes_t *stDrvChnRes;
};

typedef struct MI_VIF_IMPL_ChnNode_s MI_VIF_IMPL_ChnNode_t;

struct MI_VIF_IMPL_OutputNode_s
{
    struct CamOsListHead_t stOutputListNode;
    MI_VIF_DrvOutputRes_t *stDrvOutputRes;
};

typedef struct MI_VIF_IMPL_OutputNode_s MI_VIF_IMPL_OutputNode_t;

struct MI_VIF_HDRInfo_s
{
    MI_U32 u32LEFChnId;
    MI_U32 u32MEFChnId;
    MI_U32 u32SEFChnId;
};

typedef struct MI_VIF_HDRInfo_s MI_VIF_IMPL_HDRInfo_t;

struct MI_VIF_ForceFrameParams_s
{
    MI_U32 u32ForceFrameCnt;
    MI_U32 u32DropCnt;
};

typedef struct MI_VIF_ForceFrameParams_s MI_VIF_ForceFrameParams_t;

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
    MI_VIF_IMPL_PortRes_t stPortRes[MI_VIF_PORT_NUM_MAX];
    CamOsRwsem_t stDevMutex;
    CamOsSpinlock_t stSpinlock;
    MI_VIF_IMPL_MutexInfo_t stDevMutexInfo[4];
    MI_BOOL bNeedVifUnmask;
    CamOsTimer_t vif_fake_isr;
    MI_BOOL bUseTimer;
    MI_BOOL bDrvException;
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
    MI_U8 u8CoreId;
    MI_U8 u8IrInfo;
    CamOsMemCache_t stDevCachePool;
    MI_BOOL bAovLastFrame;
    MI_BOOL bStrSuspend;
    MI_VIF_ForceFrameParams_t stForceFrameParams;
    MI_VIF_SleepModeParams_t stSleepModeParams;
    MI_VIF_SleepModeParams_t stSleepModeParamsBackup;
    MI_VIF_FrameEndInfo_t stFrameEndInfo;
    mi_sys_BindChnPort_t stChnInputPort;
    MI_BOOL bSensorSuspending;
};

typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;

struct MI_VIF_IMPL_DrvRes_s
{
    MI_VIF_DrvInputRes_t stDrvInputRes[MI_VIF_GROUP_NUM_MAX];
    MI_VIF_DrvChnRes_t stDrvChnRes[MI_VIF_DEV_NUM_MAX];
    MI_VIF_DrvOutputRes_t stDrvOutputRes[MI_VIF_OUTPUT_NUM_MAX];
};

typedef struct MI_VIF_IMPL_DrvRes_s MI_VIF_IMPL_DrvRes_t;

struct MI_VIF_IMPL_GroupRes_s
{
    MI_U8 u8GroupId;
    MI_BOOL bCreate;
    MI_BOOL bEnable;
    MI_VIF_IMPL_DevRes_t stDevRes[MI_VIF_DEV_NUM_PER_GROUP];
    MI_U32 u32InputNum;
    struct CamOsListHead_t stDrvInputListHead;
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_VIF_SNRPad_e eBindSnrPadId;
    MI_U32 u32GroupMapCnt;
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
    MI_VIF_IMPL_DevCtlAttr_t stDevCtlAttr[MI_VIF_DEV_NUM_PER_GROUP];
    DRV_VIF_PatGenCfg_t stVifPatGen;
    DRV_VIF_PatGenCfg_t stOrigVifPatGen;
};

typedef struct MI_VIF_IMPL_GroupCtlAttr_s MI_VIF_IMPL_GroupCtlAttr_t;

struct MI_VIF_IMPL_ModuleCtlAttr_s
{
    MI_BOOL bSupportIrq;
    MI_BOOL bUseReset;
    MI_BOOL bUseFixedOutput;
    MI_U32 u32threadPriority;
    MI_U32 u32CpuMaskAffinity;
    MI_U32 u32VifClkRate;
    MI_VIF_IMPL_GroupCtlAttr_t stGroupCtlAttr[MI_VIF_GROUP_NUM_MAX];
    MI_VIF_IMPL_DrvChnCtlAttr_t stDrvChnCtlAttr[MI_VIF_DEV_NUM_MAX];
};

typedef struct MI_VIF_IMPL_ModuleCtlAttr_s MI_VIF_IMPL_ModuleCtlAttr_t;

struct MI_VIF_IMPL_UserSnrShutterGain_s
{
    CamOsMutex_t stMutex;
    MI_BOOL bValid;
    MI_VIF_ShutterGainParams_t stShutterGain;
};

typedef struct MI_VIF_IMPL_UserSnrShutterGain_s MI_VIF_IMPL_UserSnrShutterGain_t;

struct MI_VIF_IMPL_ModRes_s
{
    MI_U8 u8InitCnt;
    MI_VIF_IMPL_GroupRes_t stGroupRes[MI_VIF_GROUP_NUM_MAX];
    CamOsMutex_t stMutex;
    mi_sys_ChipIdx_e eCurrChipIdx;
    MI_U32 u32ChipRevision;
    MI_VIF_IMPL_DrvRes_t stDrvRes;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr;
    CamOsAtomic_t u32RealtimeBindCnt;
    MI_U32 u32DevMultiMask;
    MI_VIF_IMPL_UserSnrShutterGain_t stUserSnrShutterGain;
};

typedef struct MI_VIF_IMPL_ModRes_s MI_VIF_IMPL_ModRes_t;

struct MI_VIF_BuffInfo_s
{
    DRV_VIF_BufStatus_e nStatus;
    MI_SYS_FieldType_e eFieldType;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_DataPrecision_e eDataPrec;
    DRV_VIF_CrcMode_e eCrcMode;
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

typedef struct MI_VIF_BuffInfo_s MI_VIF_BuffInfo_t;

struct MI_VIF_IMPL_ProcfsOps_s
{
    MI_S32 (*OnVIF_DRVCFG_Datagen)(MI_U32, MI_BOOL);
    MI_S32 (*OnVIF_DRVCFG_QueryFrameInfo)(MI_VIF_DEV, MI_U32, DRV_VIF_FrameInfo_t *);
    MI_S32 (*OnVIF_DRVCFG_PatGen)(MI_U32);
    MI_S32 (*OnVIF_DRVCFG_PortStatQuery)(MI_U32, MI_VIF_PORT, DRV_VIF_OutputStat_t *);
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
    MI_S32 (*OnVIF_DEBUG_HWReset)(MI_U32);
};

typedef struct MI_VIF_IMPL_ProcfsOps_s MI_VIF_IMPL_ProcfsOps_t;

struct MI_VIF_IMPL_ModDbgParams_s
{
    MI_VIF_IMPL_ModRes_t *pstVifModRes;
    MI_VIF_IMPL_ProcfsOps_t *pstVifProcfsOps;
};

typedef struct MI_VIF_IMPL_ModDbgParams_s MI_VIF_IMPL_ModDbgParams_t;

#endif
