#ifndef _IMPL_LDC_MI_LDC_IMPL_DATATYPE_H_
#define _IMPL_LDC_MI_LDC_IMPL_DATATYPE_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../mhal/include/ldc/mhal_ldc.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_sys_datatype.h"

typedef long unsigned int MI_INPTR;

typedef enum
{
    E_MI_LDC_CHANNEL_STATUS_INITED = 0,
    E_MI_LDC_CHANNEL_STATUS_START = 1,
    E_MI_LDC_CHANNEL_STATUS_STOP = 2,
    E_MI_LDC_CHANNEL_STATUS_DESTROYED = 3,
    E_MI_LDC_CHANNEL_STATUS_NUM = 4,
} MI_LDC_IMPL_ChannelStatus_e;

struct MI_LDC_IMPL_MmaBuf_s
{
    MI_PHY phyAddr;
    MI_U32 u32BufSize;
    void *pVirAddr;
    MI_U32 u32Private;
};

typedef struct MI_LDC_IMPL_MmaBuf_s MI_LDC_IMPL_MmaBuf_t;

struct MI_LDC_IMPL_OutPortInfo_s
{
    MI_BOOL bEnable;
    MI_LDC_OutputPortAttr_t stPortMode;
    MI_U64 u64GetOutputBufferCnt;
    MI_U64 u64GetOutputBuffFailCnt;
    MI_U64 u64FinishOutputBufferCnt;
    MI_U32 u32FrameCntpers;
    MI_INPTR ulFrameCntJiffies;
    MI_U8 u8PortFps;
    MI_U64 u64OverTimeCnt;
};

typedef struct MI_LDC_IMPL_OutPortInfo_s MI_LDC_IMPL_OutPortInfo_t;

struct MI_LDC_IMPL_InBuffInfo_s
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U16 u16Width;
    MI_U16 u16Height;
    void *pVirAddr[3];
    MI_PHY phyAddr[3];
    MI_U32 u32Stride[3];
};

typedef struct MI_LDC_IMPL_InBuffInfo_s MI_LDC_IMPL_InBuffInfo_t;

struct MI_LDC_IMPL_ViewInfo_s
{
    MI_LDC_IMPL_MmaBuf_t stLdcViewBinInfo;
};

typedef struct MI_LDC_IMPL_ViewInfo_s MI_LDC_IMPL_ViewInfo_t;

typedef enum
{
    E_MI_LDC_VIEW_RES_SCORE_INV = 0,
    E_MI_LDC_VIEW_RES_SCORE_1 = 1,
    E_MI_LDC_VIEW_RES_SCORE_2 = 2,
    E_MI_LDC_VIEW_RES_SCORE_MAX = 3,
} MI_LDC_IMPL_ViewResScore_e;

typedef enum
{
    E_MI_LDC_MAP_TYPE_MAPXY = 0,
    E_MI_LDC_MAP_TYPE_MAPX = 1,
} MI_LDC_IMPL_MapMode_e;

struct MI_LDC_IMPL_ViewRes_s
{
    MI_LDC_IMPL_ViewResScore_e eScore;
    MI_U64 u64Pts;
    MI_U32 u32Ref;
    MI_S32 s32ViewNum;
    MI_LDC_IMPL_MapMode_e eType;
    MI_LDC_IMPL_ViewInfo_t stLdcViewInfo[16];
    MI_LDC_IMPL_MmaBuf_t stRegionInfo;
};

typedef struct MI_LDC_IMPL_ViewRes_s MI_LDC_IMPL_ViewRes_t;

struct MI_LDC_IMPL_ChnAttr_s
{
    MI_LDC_WorkMode_e eMode;
    MI_BOOL bUseProjection3x3Matrix;
    MI_S32 as32Projection3x3Matrix[9];
    MI_U16 u16UserSliceNum;
    MI_U16 u16FocalLength;
    MI_BOOL bCfgUpdated;
    MI_LDC_IMPL_MmaBuf_t stConfigBuf;
    MI_LDC_MapInfoType_e eInfoType;
    union
    {
        MI_LDC_IMPL_MmaBuf_t stCalibInfo;
        struct
        {
            MI_LDC_IMPL_MmaBuf_t stDispMapInfo_X;
            MI_LDC_IMPL_MmaBuf_t stDispMapInfo_Y;
        };
    };
};

typedef struct MI_LDC_IMPL_ChnAttr_s MI_LDC_IMPL_ChnAttr_t;

struct MI_LDC_IMPL_TimeTrace_s
{
    CamOsTimespec_t stTraceStart;
    CamOsTimespec_t stTraceTemp;
    CamOsTimespec_t stTraceEnd;
};

typedef struct MI_LDC_IMPL_TimeTrace_s MI_LDC_IMPL_TimeTrace_t;

typedef struct
{
    MI_U32 s32DumpOutStrmCnt;
    MI_S8 s8DumpOutStrmPath[128];
    MI_BOOL bUseHardEIS;
    MI_S32 s32LoopBufCnt;
    MI_S32 s32LoopCurCnt;
    MI_LDC_IMPL_MmaBuf_t stBufInfo;
    MI_PHY phyAddr[3];
    void *pVirAddr[3];
    MI_SYS_BufInfo_t *pstInBufInfo;
    mi_sys_ChnInputTaskInfo_t *pstInputTask;
    CamOsAtomic_t stAtomicLockCnt;
    MI_S32 s32WLockCnt;
    MI_S32 s32VLockCnt;
    MI_U32 u32TraceLevel;
    MI_U64 u64IgnView;
    MI_U64 u64IgnBlk;
    MI_LDC_IMPL_TimeTrace_t stEptzInit;
    MI_LDC_IMPL_TimeTrace_t stOneBincalcSize;
    MI_LDC_IMPL_TimeTrace_t stOneBinGenTime;
    MI_LDC_IMPL_TimeTrace_t stBinGenTotalTime;
    MI_LDC_IMPL_TimeTrace_t stPrepareDoneTime;
    MI_LDC_IMPL_TimeTrace_t stFrameDoneTime;
    MI_LDC_IMPL_TimeTrace_t stLdcDoneTime;
    MI_LDC_IMPL_TimeTrace_t stBlendingTime;
    MI_LDC_IMPL_TimeTrace_t stTrigToDoneTime[16][1];
    MI_LDC_IMPL_TimeTrace_t stViewTime[16];
} MI_LDC_ChnDebug_t;

struct MI_LDC_IMPL_ChnInfo_s
{
    MI_BOOL bCreated;
    MI_BOOL bAttached;
    MI_U32 u32ChnId;
    MI_U32 u32MagicNumber;
    MI_LDC_IMPL_ChannelStatus_e eStatus;
    MI_SYS_ChnPort_t stAttachedChnPort;
    MI_LDC_IMPL_InBuffInfo_t stSrcWin;
    MI_LDC_IMPL_OutPortInfo_t stOutPortInfo[1];
    CamOsRwsem_t stChnRwLock;
    CamOsAtomic_t stAtomTask;
    MI_U64 u64GetInputBufferCnt;
    MI_U64 u64GetInputBufferTodoCnt;
    MI_U64 u32CurFrameDoneCnt;
    MI_U8 u8HoldBufferCnt;
    MI_S32 as32TaskFence[3];
    MI_U8 u8TaskFenceIdx;
    MHAL_LDC_INST_HANDLE hLdcInst;
    CamOsTsem_t stViewResMutex;
    MI_LDC_IMPL_ChnAttr_t stInternalChnAttr;
    struct CamOsListHead_t stLdcReadyViewHead;
    struct CamOsListHead_t stLdcWorkViewHead;
    MI_LDC_IMPL_ViewRes_t stLdcViewRes[2];
    MI_LDC_IMPL_MmaBuf_t stRegionInfo;
    CamOsTsem_t stStResMutex;
    struct CamOsListHead_t stStResHead;
    MI_HANDLE hBlend;
    MI_HANDLE hBinGen;
    MI_U8 u8LdcChnViewNum;
    MI_INPTR ulLast_jiffies;
    MI_BOOL bNeedDropTask;
    MI_BOOL bBypassChn;
    CamOsTimespec_t stReTrigTime;
    MI_LDC_ChnDebug_t stDebug;
    void *private_data;
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_IMPL_ChnInfo_s MI_LDC_IMPL_ChnInfo_t;

struct MI_LDC_IMPL_DevInfo_s
{
    MI_U32 u32InitCnt;
    MI_U32 u32DevId;
    MI_U32 u32MagicNumber;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U32 u32ChannelCreatedNum;
    MI_BOOL bEnbaleIrq;
    MI_U32 u32LdcIrqNum;
    MHAL_LDC_DEV_HANDLE hLdcHandle;
    MHAL_CMDQ_CmdqInterface_t *pstLdcCmdQInf;
    MI_U32 u32LdcTotalBlkNum;
    MI_U32 u32IsrCnt;
    MI_U32 u32BlockDoneCnt;
    MI_U32 u32FrameDoneCnt;
    MI_BOOL bIsrTrigger;
    CamOsCondition_t stCompletion;
    CamOsMemCache_t stTaskInfoMemCach;
    CamOsTimespec_t stIsrDoneTime;
    CamOsTsem_t stDevLock;
    struct CamOsListHead_t listChnHead;
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_IMPL_DevInfo_s MI_LDC_IMPL_DevInfo_t;

struct MI_LDC_IMPL_ModParam_s
{
    MI_BOOL bByPassMode[2];
    MI_BOOL bPatternGenEn;
};

typedef struct MI_LDC_IMPL_ModParam_s MI_LDC_IMPL_ModParam_t;

struct MI_LDC_IMPL_ModRes_s
{
    MI_U32 u32InitCnt;
    MI_U32 u32MagicNumber;
    MI_S32 u32CvPeakMalloc;
    MI_S32 u32CvCurMalloc;
    struct CamOsListHead_t listDevHead;
    MI_LDC_IMPL_ModParam_t *pstModParam;
    CamOsTsem_t stModLock;
    CamOsTsem_t stDevOpLock; /* create and destroy of a device; taken before stModLock */
};

typedef struct MI_LDC_IMPL_ModRes_s MI_LDC_IMPL_ModRes_t;

#endif
