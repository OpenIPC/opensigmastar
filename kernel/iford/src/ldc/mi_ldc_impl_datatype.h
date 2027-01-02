#ifndef _IMPL_LDC_MI_LDC_IMPL_DATATYPE_H_
#define _IMPL_LDC_MI_LDC_IMPL_DATATYPE_H_

#include "common/mi_common_rgnsub.h"
#include "include/mi_ldc_share_datatype.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "hal/dis/hal_common/drv_dis_datatype.h"
#include "hal/ldc/hal_common/drv_ldc.h"
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_sys_datatype.h"

struct CamOsListHead_t;
struct MHAL_CMDQ_CmdqInterface_s;
struct MI_LDC_IMPL_DisDevRes_s;

typedef enum
{
    E_MI_LDC_CHANNEL_STATUS_INVALID = 0,
    E_MI_LDC_CHANNEL_STATUS_INITED = 1,
    E_MI_LDC_CHANNEL_STATUS_START = 2,
    E_MI_LDC_CHANNEL_STATUS_STOP = 3,
    E_MI_LDC_CHANNEL_STATUS_DESTROYED = 4,
    E_MI_LDC_CHANNEL_STATUS_NUM = 5,
} MI_LDC_IMPL_ChannelStatus_e;

typedef enum
{
    E_MI_LDC_TASK_DONE = 0,
    E_MI_LDC_TASK_BUSY = 1,
    E_MI_LDC_TASK_DROP = 2,
    E_MI_LDC_TASK_TIMEOUT = 3,
    E_MI_LDC_TASK_STATUS_NUM = 4,
} MI_LDC_IMPL_TaskStatus_e;

struct MI_LDC_IMPL_OutPortInfo_s
{
    MI_BOOL bEnable;
    union
    {
        MI_LDC_OutputPortAttr_t stPortMode;
        MI_LDC_OutputPortAttr_t stPortPlaneMode[8];
    };
    MI_U32 u32PlaneNum;
    MI_U64 u64GetOutputBufferCnt;
    MI_U64 u64GetOutputBuffFailCnt;
    MI_U64 u64FinishOutputBufferCnt;
    MI_U32 u32FrameCntpers;
    MI_U64 u64FrameCntJiffies;
    MI_U16 u16PortFps;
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

struct MI_LDC_IMPL_TimeTrace_s
{
    CamOsTimespec_t stTraceStart;
    CamOsTimespec_t stTraceTemp;
    CamOsTimespec_t stTraceEnd;
};

typedef struct MI_LDC_IMPL_TimeTrace_s MI_LDC_IMPL_TimeTrace_t;

typedef struct
{
    MI_S32 s32DumpInStrmCnt[3];
    MI_S8 s8DumpInStrmPath[128];
    MI_S32 s32DumpOutStrmCnt[3];
    MI_S8 s8DumpOutStrmPath[128];
    MI_BOOL bForceSetCmdqTimeOut[3];
    MI_LDC_IMPL_TimeTrace_t stPrepareDoneTime[3];
    MI_LDC_IMPL_TimeTrace_t stFrameDoneTime[3];
    MI_LDC_IMPL_TimeTrace_t stProcessTime[3];
    MI_LDC_IMPL_TimeTrace_t stLdcClearPadding[3];
    MI_LDC_IMPL_TimeTrace_t stViewTime[12];
} MI_LDC_ChnDebug_t;

typedef struct MI_LDC_IMPL_DisDevRes_s MI_LDC_IMPL_DisDevRes_t;

struct MI_LDC_IMPL_MmaNode_s
{
    void *pVirAddr;
    MI_PHY phyAddr;
    MI_U32 u32BufSize;
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_IMPL_MmaNode_s MI_LDC_IMPL_MmaNode_t;

struct MI_LDC_IMPL_MmaMgntDbg_s
{
    MI_U32 u32ListSize;
    MI_LDC_IMPL_TimeTrace_t stTraversalTime;
    MI_S64 s64PeakTime;
};

typedef struct MI_LDC_IMPL_MmaMgntDbg_s MI_LDC_IMPL_MmaMgntDbg_t;

struct MI_LDC_IMPL_ChnInfo_s
{
    MI_BOOL bCreated;
    MI_U16 u16ChnId;
    MI_U32 u32MagicNumber;
    MI_BOOL bAttached;
    MI_SYS_ChnPort_t stAttachedChnPort;
    MI_LDC_IMPL_ChannelStatus_e eStatus;
    MI_LDC_IMPL_InBuffInfo_t stSrcWin;
    MI_LDC_IMPL_OutPortInfo_t stOutPortInfo[1];
    CamOsAtomic_t stAtomTask;
    MI_U64 u64GetInputBufferCnt;
    MI_U64 u64GetInputBufferTodoCnt;
    MI_U64 u32CurFrameDoneCnt;
    DRV_LDC_INST_HANDLE hLdcInst;
    struct
    {
        MI_BOOL bCreated;
        MI_U32 u32InstId;
        MI_LDC_IMPL_DisDevRes_t *pstDisDevRes;
    } stDisInfo;
    struct
    {
        MI_BOOL bDisDumpFile;
        MI_U8 u8OnPreProcessRetry;
        MI_S8 s8DisDumpPath[128];
        mi_ldc_MMaBuf_t stBufChnParam;
        mi_ldc_ChnParam_t *pstInternalChnParam;
        mi_ldc_MMaBuf_t stBufDisPool;
        mi_ldc_DisEventPool_t *pstDisPool;
    };
    mi_ldc_BinCfg_t *pstInternalBinCfg;
    struct
    {
        CamOsTsem_t stResMutex;
        struct CamOsListHead_t stResHead;
    } stViewRes;
    struct
    {
        CamOsTsem_t stListMutex;
        struct CamOsListHead_t stListHead;
        MI_LDC_IMPL_MmaMgntDbg_t stMmaDbg;
    } stMmaBufferMgmt;
    struct
    {
        CamOsTsem_t stResMutex;
        struct CamOsListHead_t stResHead;
    } stPrivateRes;
    struct
    {
        mi_sys_BindChnPort_t stBindInModeInfo;
        CamOsAtomic_t stDisAtomHw;
        CamOsAtomic_t stDisAtomAlgo;
        MI_SYS_BufInfo_t astInputPortBufInfo[3];
        MI_BOOL bDisDone;
        MI_BOOL bDisTrigger;
        MI_S32 s32CurDisSeqNum;
        CamOsCondition_t stWaitDisCallBack;
    };
    struct
    {
        mi_sys_ChnInputTaskInfo_t stChnInputTask;
        mi_sys_ChnOutputTaskInfo_t stChnOutputTask;
        MI_SYS_BufInfo_t stOutputPortBufInfo;
        MI_BOOL bDirectTrigger;
    };
    struct
    {
    };
    MI_U64 hBinGen;
    MI_U64 u64Last_jiffies;
    MI_BOOL bNeedDropTask;
    MI_LDC_ChnDebug_t stDebug;
    void *private_data;
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_IMPL_ChnInfo_s MI_LDC_IMPL_ChnInfo_t;

typedef struct
{
    MI_BOOL bSupportHardEIS;
} MI_LDC_IMPL_Cap_t;

struct MI_LDC_IMPL_DevInfo_s
{
    MI_U8 u8InitCnt;
    MI_U8 u8DevId;
    MI_U32 u32MagicNumber;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U32 u32ChannelCreatedNum;
    MI_LDC_IMPL_Cap_t stDevCap;
    MI_BOOL bEnbaleIrq;
    MI_U32 u32LdcIrqNum;
    DRV_LDC_DEV_HANDLE hLdcHandle;
    MHAL_CMDQ_CmdqInterface_t *pstLdcCmdQInf;
    struct
    {
        MHAL_CMDQ_CmdqInterface_t *pstBlendCmdQInf;
    };
    MI_U32 u32LdcTotalBlkNum;
    MI_U32 u32IsrCnt;
    MI_U32 u32BlockDoneCnt;
    MI_U32 u32FrameDoneCnt;
    MI_BOOL bIsrTrigger;
    CamOsCondition_t stCompletion;
    CamOsTimespec_t stIsrDoneTime;
    struct
    {
        MI_S32 s32WLockCnt;
        CamOsRwsem_t stChnRwLock;
    } stChnLock[16];
    struct CamOsListHead_t listChnHead;
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_IMPL_DevInfo_s MI_LDC_IMPL_DevInfo_t;

struct MI_LDC_IMPL_DisParam_s
{
    mi_ldc_DisEventData_t *pstDisData;
    void *pPrivateData;
};

typedef struct MI_LDC_IMPL_DisParam_s MI_LDC_IMPL_DisParam_t;

struct MI_LDC_IMPL_DisGyroInfo_s
{
    MI_S32 s32SensorPadId;
    MI_U32 Shutter;
    MI_U32 CurFPS;
};

typedef struct MI_LDC_IMPL_DisGyroInfo_s MI_LDC_IMPL_DisGyroInfo_t;

struct MI_LDC_IMPL_DisDevOps_s
{
    MI_S32 (*initHwRes)(MI_LDC_IMPL_DisDevRes_t *);
    MI_S32 (*deInitHwRes)(MI_LDC_IMPL_DisDevRes_t *);
    MI_S32 (*initInstRes)(MI_LDC_IMPL_ChnInfo_t *);
    MI_S32 (*deInitInstRes)(MI_LDC_IMPL_ChnInfo_t *);
    MI_LDC_IMPL_TaskStatus_e (*checkHwDone)(MI_LDC_IMPL_DisDevRes_t *, MI_LDC_IMPL_ChnInfo_t *, struct MHAL_CMDQ_CmdqInterface_s *, MI_U16, MI_U16);
    MI_LDC_IMPL_TaskStatus_e (*checkAlgoDone)(MI_LDC_IMPL_DisDevRes_t *, MI_LDC_IMPL_ChnInfo_t *, struct MHAL_CMDQ_CmdqInterface_s *, MI_U16, MI_U16, MI_S8);
    MI_S32 (*setHwProcessParam)(MI_LDC_IMPL_DisDevRes_t *, MI_LDC_IMPL_ChnInfo_t *, mi_ldc_DisEventData_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, MI_LDC_IMPL_DisParam_t *);
    MI_S32 (*triggerHw)(MI_LDC_IMPL_DisDevRes_t *, MI_LDC_IMPL_ChnInfo_t *, MI_LDC_IMPL_DisParam_t *);
    MI_S32 (*resetHw)(MI_LDC_IMPL_DisDevRes_t *);
    MI_S32 (*dumpFile)(MI_LDC_IMPL_ChnInfo_t *, mi_ldc_DisEventData_t *, mi_sys_ChnInputTaskInfo_t *, MI_S8 *);
    MI_S32 (*setAlgoInitParam)(MI_LDC_IMPL_DisDevRes_t *, MI_LDC_IMPL_ChnInfo_t *);
    void (*getHwExpInfo)(MI_LDC_IMPL_DisDevRes_t *);
};

typedef struct MI_LDC_IMPL_DisDevOps_s MI_LDC_IMPL_DisDevOps_t;

struct MI_LDC_IMPL_DisDevRes_s
{
    MI_LDC_DISMode_e eDisMode;
    MI_U32 u32MagicNumber;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    DRV_DIS_DEV_HANDLE hDisDev;
    DRV_DIS_INST_HANDLE hInst[4];
    CamOsRwsem_t stRwLock;
    MI_BOOL bHwWorking;
    MI_U8 u8BMCheckChnStart;
    MI_U32 u32FrameDoneCnt;
    MHAL_CMDQ_CmdqInterface_t *pstDisCmdQInf;
    MI_LDC_IMPL_DisDevOps_t stDevOps;
    void *pPrivateData;
};

struct MI_LDC_IMPL_HwBlendRes_s
{
};

typedef struct MI_LDC_IMPL_HwBlendRes_s MI_LDC_IMPL_HwBlendRes_t;

struct MI_LDC_IMPL_TaskInfo_s
{
    MI_U32 u32FrameDoneCnt;
    void *pLdcViewRes;
    CamOsAtomic_t stRefCnt;
};

typedef struct MI_LDC_IMPL_TaskInfo_s MI_LDC_IMPL_TaskInfo_t;

struct MI_LDC_IMPL_ModRes_s
{
    MI_U8 u8InitCnt;
    MI_U32 u32MagicNumber;
    struct CamOsListHead_t listDevHead;
    CamOsTsem_t stDevLock[1];
    MI_COMMON_RgnsubHandle_t stRgnsubHandle;
    MI_LDC_IMPL_DisDevRes_t stDisDevRes[1];
    MI_LDC_IMPL_ChannelStatus_e eDisChnStatus[4];
    CamOsMemCache_t stTaskCache;
    MI_LDC_IMPL_HwBlendRes_t stBlendRes[0];
};

typedef struct MI_LDC_IMPL_ModRes_s MI_LDC_IMPL_ModRes_t;

extern MI_LDC_IMPL_ModRes_t g_stLdcModRes;

struct MI_LDC_IMPL_StiDbgOps_s
{
};

typedef struct MI_LDC_IMPL_StiDbgOps_s MI_LDC_IMPL_StiDbgOps_t;

struct MI_LDC_IMPL_DisDbgOps_s
{
};

typedef struct MI_LDC_IMPL_DisDbgOps_s MI_LDC_IMPL_DisDbgOps_t;

struct MI_LDC_IMPL_DbgOps_s
{
    MI_LDC_IMPL_ModRes_t *(*MI_LDC_COMMON_GetLdcModRes)(void);
    MI_LDC_IMPL_DevInfo_t *(*MI_LDC_COMMON_GetLdcDevInfo)(MI_U8, MI_LDC_IMPL_ChnInfo_t *);
    MI_LDC_IMPL_ChnInfo_t *(*MI_LDC_COMMON_GetLdcChnInfo)(MI_U8, MI_U16);
    MI_S32 (*MI_LDC_COMMON_ChannelLockOperate)(void *, MI_U8, MI_U16, MI_U8);
    MI_S64 (*MI_LDC_COMMON_TimeDiff)(MI_LDC_IMPL_TimeTrace_t *);
    MI_S32 (*MI_LDC_COMMON_WriteFile)(char *, void *, MI_U32, MI_U32);
    MI_S32 (*MI_LDC_RES_CopySuitableViewRes)(MI_LDC_IMPL_ChnInfo_t *, void **, MI_U64);
    MI_S32 (*MI_LDC_RES_ReleaseViewRes)(MI_LDC_IMPL_ChnInfo_t *, void *);
    MI_S32 (*DRV_LDC_GetDevConfig)(DRV_LDC_DEV_HANDLE, MI_U32, void *);
    MI_LDC_IMPL_StiDbgOps_t stStiOps;
    MI_LDC_IMPL_DisDbgOps_t stDisOps;
};

typedef struct MI_LDC_IMPL_DbgOps_s MI_LDC_IMPL_DbgOps_t;

struct MI_LDC_IMPL_DbgRes_s
{
    MI_LDC_IMPL_ModRes_t *pstLdcModRes;
    MI_LDC_IMPL_DbgOps_t *pstLdcDbgOps;
    void *pModParam;
};

typedef struct MI_LDC_IMPL_DbgRes_s MI_LDC_IMPL_DbgRes_t;

typedef enum
{
    E_MI_LDC_HW_WORKMODE_LDC = 0,
    E_MI_LDC_HW_WORKMODE_EIS = 1,
    E_MI_LDC_HW_WORKMODE_LUT = 2,
} MI_LDC_IMPL_HwWorkMode_e;

struct MI_LDC_IMPL_BlkTask_s
{
    void *pstBin;
    void *pstBinHead;
    void *pstBlkCfg;
    MI_U32 u32NumRuns;
    MI_U32 u32BlockIndex;
    MI_U32 u32ViewIdx;
    MI_BOOL bHwPadding;
    MI_LDC_IMPL_HwWorkMode_e eTaskMode;
    union
    {
        struct
        {
            void *pVirTableX;
            void *pVirTableY;
            void *pVirTableWeight;
        } LutTask;
        struct
        {
            struct
            {
                MI_PHY phyTBlBaseAddr;
            } OtTask;
            struct
            {
                MI_S32 *ps32Matrix;
            } EisTask;
        };
    };
    MHAL_CMDQ_CmdqInterface_t *pCmdqIntf;
    MI_SYS_FrameData_t *pstInputFrame;
    MI_SYS_FrameData_t *pstOutputFrame;
    MI_U16 u16StitchGain;
    MI_U16 u16StitchGainShift;
    MI_PHY phyTILEBaseAddr;
    MI_SYS_FrameData_t *pstOverlapFrame;
};

typedef struct MI_LDC_IMPL_BlkTask_s MI_LDC_IMPL_BlkTask_t;

#endif
