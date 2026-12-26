#ifndef _INTERFACE_INCLUDE_SYS_MI_SYS_IMPL_H_
#define _INTERFACE_INCLUDE_SYS_MI_SYS_IMPL_H_

#include "../../../impl/sys/mi_sys_buf_mgr.h"
#include "../../../impl/sys/mi_sys_chunk.h"
#include "../../../impl/sys/mi_sys_frc.h"
#include "../../../impl/sys/mi_sys_inferGraph.h"
#include "../../../impl/sys/mi_sys_mma_heap.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_proc_fs_internal.h"

struct CamOsListHead_t;
struct MI_SYS_Buf_Queue_s;
struct MI_SYS_ChnPass_s;
struct MI_SYS_Cmdq_Info_s;
struct MI_SYS_DevChn_s;
struct MI_SYS_DevPass_s;
struct MI_SYS_DirectBufInfo_s;
struct MI_SYS_ModDev_s;
struct MI_SYS_OutputPort_s;
struct mi_sys_Allocator_s;

struct MI_SYS_BufFieldInfo_s
{
    MI_VIRT mMagicNum : 16;
    MI_VIRT mChnId : 6;
    MI_VIRT bChnBuf : 1;
    MI_VIRT mModDev;
};

typedef struct MI_SYS_BufFieldInfo_s MI_SYS_BufFieldInfo_t;

struct MI_SYS_BindParam_s
{
    MI_SYS_BindType_e eBindType;
    MI_BOOL bDropIfAllocFail;
    MI_BOOL bCalcTrueFrc;
    MI_BOOL bOnlyCtrlDispatch;
};

typedef struct MI_SYS_BindParam_s MI_SYS_BindParam_t;

struct MI_SYS_InputPort_s
{
    MI_U32 u32MagicNumber;
    MI_BOOL bPortPrepared;
    MI_BOOL bPortEnable;
    MI_U8 u8PortId;
    MI_U64 u64SidebandMsg;
    MI_BOOL bVirtualUserPort;
    mi_sys_FrameRate_t stSrcFrmrate;
    mi_sys_FrameRate_t stDstFrmrate;
    MI_SYS_Frc_RateClac_t stRtFRC[2];
    MI_U32 u32BufRcParamDispatch;
    MI_U32 u32BufRcParamAlloc;
    mi_sys_FrameRate_t stLastPeriodFR;
    MI_U32 u32GetTotalCnt;
    MI_U32 u32GetOkCnt;
    MI_U32 u32FinishCnt;
    MI_U32 u32RewindCnt;
    MI_U32 u32DropCnt;
    MI_U32 u32DropNonSyncCnt;
    MI_BOOL bEnableUserPicture;
    MI_BOOL bEnablePattern;
    MI_BOOL bDisableFrc;
    MI_SYS_Buf_Ref_t *pstPatternBufRef;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;
    CamOsAtomic_t usrLockedInjectBufCnt;
    CamOsAtomic_t usrInputPortBufQueueInjectBufCnt;
    CamOsAtomic_t usrInputPortBufQueuePipeInBufCnt;
    MI_BOOL bNeedLockBindIn;
    MI_BOOL bNeedLockInject;
    CamOsCondition_t inputBufCntWaitqueue;
    struct CamOsListHead_t stBindRelationShipList;
    MI_SYS_BindType_e eBindType;
    MI_BOOL bBindValid;
    mi_sys_PortBindCaps_t stBindCapability;
    struct MI_SYS_ChnPass_s *pstChnPass;
    struct MI_SYS_DevPass_s *pstDevPass;
    CamOsTsem_t stPortSateSemlock;
    CamOsCondition_t stTcondWaitBufClear;
    struct CamOsListHead_t cur_working_input_queue;
    struct CamOsListHead_t direct_input_queue;
    struct MI_SYS_OutputPort_s *pstBindPeerOutputPort;
    struct mi_sys_Allocator_s *pstCusBufAllocator;
    struct MI_SYS_BindParam_s stBindParam;
    MI_SYS_FrameBufExtraConfig_t stInputBufExtraConf;
    MI_BOOL bClearWholeBuf;
    MI_U8 u8PortBufName[16];
    MI_SYS_InputPortInferDAG_Info_t stInferDAGInfo;
    MI_U8 u8DrvBkRefFifoDepth;
    struct MI_SYS_Buf_Queue_s stDrvBkRefFifoQueue;
    struct MI_SYS_Buf_Queue_s stDumpInjectBufQueue;
    struct MI_SYS_Buf_Queue_s stDumpBindInBufQueue;
};

typedef struct MI_SYS_InputPort_s MI_SYS_InputPort_t;

struct MI_SYS_OutputPort_s
{
    MI_U32 u32MagicNumber;
    MI_BOOL bPortEnable;
    MI_U8 u8PortId;
    MI_U8 u8UsrFifoCount;
    MI_U8 u8DrvBkRefFifoDepth;
    MI_U8 u8OutputPortBufCntQuota;
    MI_BOOL bUserFIFOBlockMode;
    CamOsAtomic_t usrLockedBufCnt;
    CamOsAtomic_t totalOutputPortInUsedBuf;
    CamOsAtomic_t usrOutputPortBufQueuePipeBufCnt;
    CamOsAtomic_t InplaceCnt;
    MI_SYS_Frc_RateClac_t stRtFRC[2];
    MI_U32 u32GetTotalCnt;
    MI_U32 u32GetOkCnt;
    MI_U32 u32FinishCnt;
    MI_U32 u32RewindCnt;
    MI_U32 u32GetIntoMaxCnt;
    MI_U32 u32GetIntoMmaLackCnt;
    MI_U32 u32GetIntoTotalCnt;
    MI_U32 u32GetIntoFrcCnt;
    struct MI_SYS_InputPort_s *pstUserPort;
    struct MI_SYS_Buf_Queue_s stDrvBkRefFifoQueue;
    struct MI_SYS_Buf_Queue_s stUsrGetFifoBufQueue;
    MI_U32 u32UsrGetFifoBufQueueAddCnt;
    MI_U32 u32UsrGetFifoBufQueueDiscardCnt;
    struct mi_sys_Allocator_s *pstCusBufAllocator;
    CamOsTsem_t stCusBufAllocatorSemlock;
    struct mi_sys_Allocator_s *pstOutputBufAllocator;
    struct MI_SYS_ChnPass_s *pstChnPass;
    struct MI_SYS_DevPass_s *pstDevPass;
    CamOsTsem_t stBindedInputListSemlock;
    struct CamOsListHead_t stBindPeerInputPortList;
    CamOsTsem_t stReservedSemlock;
    CamOsTsem_t stPortSateSemlock;
    CamOsCondition_t stTcondWaitBufClear;
    MI_COMMON_PollFile_t *pstPollFile;
    MI_U32 u32SequenceNumber;
    MI_SYS_ChnPort_t stMTtestChnPort;
    MI_SYS_FrameBufExtraConfig_t stOutputBufExtraRequirements;
    MI_SYS_FrameBufExtraConfig_t stUserOutPutBufExtraRequirements;
    MI_BOOL bClearWholeBuf;
    MI_BOOL bForeAlloc;
    MI_BOOL bEnableLowLatency;
    MI_U32 u32LowLatencyParam;
    MI_U8 u8PortBufName[16];
};

typedef struct MI_SYS_OutputPort_s MI_SYS_OutputPort_t;

struct MI_SYS_ChnPass_StaticInfo_s
{
    MI_U64 u64LastUpdateFPSJiffies[12];
    MI_U32 u32LastUpdatedFPS[12];
    MI_U32 u32LastUpdatedVariance[12];
    MI_U32 u32LastUpdatedAverage[12];
    MI_U32 u32LastUpdatedMaxVal[12];
    MI_U32 u32CurAccumVariance[12];
    MI_U32 u32CurAccumFPS[12];
    MI_U32 u32AccumMaxVal[12];
    MI_U32 u32CurAccumTimeInNS[12];
    MI_SYS_StatTimeInfo_t astContentPipeDelayInUS[12];
};

typedef struct MI_SYS_ChnPass_StaticInfo_s MI_SYS_ChnPass_StaticInfo_t;

struct MI_SYS_ChnPass_s
{
    unsigned int u32MagicNumber;
    MI_U8 u8MaxEnqueueTasks;
    MI_U8 u8PassId;
    MI_U8 u8InputPortNum;
    MI_U8 u8OutputPortNum;
    CamOsAtomic_t atomDoDirectCnt;
    CamOsAtomic_t atomChnBufQueuePipeBufCnt;
    struct MI_SYS_DevChn_s *pstDevChn;
    struct MI_SYS_DevPass_s *pstDevPass;
    MI_SYS_InputPort_t *pstInputPorts;
    MI_SYS_OutputPort_t *pstOutputPorts;
    MI_SYS_ChnPassInfDAG_Info_t stInferDAGInfo;
    MI_U64 u64LastOutputAllocFailedWarningJiffies;
    MI_U64 u64LastSuccessPreProcessInputTaskJiffies;
    MI_SYS_ChnPass_StaticInfo_t stChnPassPerfStatics;
};

typedef struct MI_SYS_ChnPass_s MI_SYS_ChnPass_t;

struct MI_SYS_DevChn_s
{
    unsigned int u32MagicNumber;
    MI_BOOL bChnEnable;
    MI_U16 u16ChannelId;
    char *pu8MMAHeapName;
    CamOsAtomic_t chnIsrDone;
    struct MI_SYS_ModDev_s *pstModDev;
    MI_SYS_ChnPass_t astChnPass[4];
    MI_S32 s32Pid;
    CamOsAtomic_t s32ChnUsdCurrentBufSize;
    CamOsAtomic_t s32ChnUsdPeakBufSize;
    MI_U32 u32VirtRunCount;
    MI_U32 au32PreTaskCnt[3];
    MI_U32 au32EnqTaskCnt[6];
    MI_U32 au32CheckInputTaskCnt[6];
    MI_U32 au32DeqInputTaskCnt[5];
    MI_U32 au32CheckOutputTaskCnt[6];
    MI_U32 au32DeqOutputTaskCnt[5];
    MI_U32 u32BarrierTaskCnt;
};

typedef struct MI_SYS_DevChn_s MI_SYS_DevChn_t;

typedef enum
{
    E_MI_SYS_PM_SYNC_NONE = 0,
    E_MI_SYS_PM_SYNC_PRESUSPEND = 1,
    E_MI_SYS_PM_SYNC_SUSPEND = 2,
    E_MI_SYS_PM_SYNC_RESUME = 3,
    E_MI_SYS_PM_SYNC_POSTSUSPEND = 4,
} MI_SYS_PmSyncStatus_e;

struct MI_SYS_PmSyncOps_s
{
    MI_S32 (*InferGraphFunc)(struct MI_SYS_DevPass_s *);
};

struct MI_SYS_PmSyncInfo_s
{
    MI_SYS_PmMode_e ePmMode;
    MI_SYS_PmSyncStatus_e ePmSyncStatus;
    struct MI_SYS_DevPass_s *pstPmRootDevPass;
    struct MI_SYS_PmSyncOps_s stPmSyncOps;
    struct CamOsListHead_t list_of_pm_sync_done_devpass;
};

typedef struct MI_SYS_PmSyncInfo_s MI_SYS_PmSyncInfo_t;

struct mi_sys_DevPassRTInfo_s
{
    struct MI_SYS_Cmdq_Info_s *pCmdInf;
    MI_SYS_DEV_PASS_HANDLE pstBarriedDevPass;
    struct CamOsListHead_t list_of_later_barrier_devpass;
    struct CamOsListHead_t stDMABasedLowLatencyOutputTaskPendingList;
    MI_BOOL bRenderDelayProcDevPassPhase;
    struct MI_SYS_DevPass_s *pstDelayProcDevPass;
    MI_U32 u32InferPulseIndex;
    MI_U32 u32AsyncOutputAccumFrameNumber;
    MI_U32 u32InferSequenceNumber;
    MI_BOOL bMainWorkerThread;
    char comm_name[16];
};

typedef struct mi_sys_DevPassRTInfo_s mi_sys_DevPassRTInfo_t;

typedef enum
{
    E_MI_SYS_DEVOPS_ASYNC_PULSE_KICKOFF_DELAY = 0,
    E_MI_SYS_DEVOPS_KICKOFF_INTERVAL = 1,
    E_MI_SYS_DEVOPS_NEXTQUEUE_PENDING_DELAY = 2,
    E_MI_SYS_DEVOPS_MAX = 3,
} MI_SYS_DEVPASS_OPS_TYPE;

typedef enum
{
    E_MI_SYS_THREAD_NONE = 0,
    E_MI_SYS_THREAD_RUNNING = 1,
    E_MI_SYS_THREAD_EXITING = 2,
} MI_SYS_ThreadStatus_e;

typedef enum
{
    E_MI_SYS_SUSPEND = 0,
    E_MI_SYS_ACTIVE = 1,
    E_MI_SYS_ACTIVE_BYIOCTL = 2,
} MI_SYS_PmStatus_e;

struct MI_SYS_DEVPass_StaticInfo_s
{
    MI_U64 u64LastUpdateFPSJiffies[3];
    MI_U32 u32LastUpdatedFPS[3];
    MI_U32 u32LastUpdatedVariance[3];
    MI_U32 u32LastUpdatedAverage[3];
    MI_U32 u32LastUpdatedMaxVal[3];
    MI_U32 u32CurAccumVariance[3];
    MI_U32 u32CurAccumFPS[3];
    MI_U32 u32AccumMaxVal[3];
    MI_U32 u32CurAccumTimeInNS[12];
};

typedef struct MI_SYS_DEVPass_StaticInfo_s MI_SYS_DEVPass_StaticInfo_t;

struct MI_SYS_DevPass_s
{
    MI_U32 u32MagicNumber;
    struct MI_SYS_ModDev_s *pstModDev;
    MI_U8 u8PassId;
    mi_sys_DevPassOpsInfo_t stPassOpsInfo;
    MI_U8 u8InputPortNum;
    MI_U8 u8OutputPortNum;
    CamOsThread main_worker_thread_handle;
    CamOsThread async_output_thread_handle;
    CamOsCondition_t directbuftask_waitqueue;
    CamOsCondition_t input_thread_waitqueue;
    CamOsCondition_t output_thread_waitqueue;
    CamOsCondition_t input_buf_monitor_waitqueue;
    CamOsCondition_t dev_config_sync_waitqueue;
    CamOsCondition_t dev_reset_waitqueue;
    CamOsTsem_t input_task_semlock;
    struct CamOsListHead_t input_working_tasklist;
    CamOsTsem_t lazzy_rewind_inputtask_semlock;
    struct CamOsListHead_t lazzy_rewind_inputtask_list;
    CamOsTsem_t output_task_semlock;
    struct CamOsListHead_t output_working_tasklist;
    struct CamOsListHead_t output_finished_tasklist;
    CamOsTsem_t input_workingqueue_semlock;
    struct CamOsListHead_t cur_working_input_queue;
    struct CamOsListHead_t direct_input_queue;
    MI_U32 u32CurWorkingSequenceNumber;
    struct CamOsListHead_t listhead_in_later_barrier_list;
    struct CamOsListHead_t list_in_pm_sync;
    struct CamOsListHead_t list_in_suspended;
    CamOsTsem_t PmStatusSemlock;
    long long unsigned int last_inputbuf_process_tick;
    MI_S64 last_async_wakeup_event_NS;
    struct MI_SYS_Cmdq_Info_s *pstLastCmdQ;
    MI_SYS_DevPassInferDAG_Info_t stInferDAGInfo;
    MI_SYS_ChnPass_t *pstLastNeedToBarrierChnPass;
    CamOsTsem_t stLastBarrierSemlock;
    struct mi_sys_DevPassRTInfo_s *pstLoggedRT;
    MI_U32 u32LastBarrierInferFrameNumber;
    MI_U32 *pu32OutputPortsSequenceNumber;
    MI_U32 u32ISRCnt;
    MI_BOOL bForceCheck;
    MI_BOOL bNewEvent;
    MI_BOOL bInternalInputDequeueEvent;
    MI_SYS_ThreadStatus_e eThreadStatus;
    MI_BOOL bThreadExist;
    MI_BOOL bNeedSyncDevConfig;
    MI_BOOL bWaitCmdqDone;
    CamOsTsem_t stSyncDevSemlock;
    MI_U16 u16CmdqIntLastKickoffFence;
    MI_U64 u64WorkerThreadStartJiffies;
    MI_S64 s64LastKickoffTimeStamp;
    MI_S64 s64LastNextToDoQueueApplyTimeStamp;
    MI_U32 u32CMDQISRCnt;
    MI_U32 u32DevISRCnt;
    MI_BOOL bPmSuspendNotified;
    CamOsAtomic_t stPmIoctlWakeCnt;
    MI_U16 u16PmFlags;
    MI_U32 u32PDId;
    MI_SYS_PmStatus_e ePmStatus;
    mi_sys_ChnInputTaskInfo_t *pstLastBarrierInputTaskInfo;
    mi_sys_ChnOutputTaskInfo_t *pstLastBarrierOutputTaskInfo;
    MI_SYS_DEVPass_StaticInfo_t stDevPassPerfStatics;
    CamOsTimer_t stPmMonitorTimer;
    CamOsWorkQueue pstPmWorkQueue;
    MI_S32 s32DevPassIdr;
    MI_U64 u64DevPassTS;
    MI_U32 u32LastResetSequenceNumber;
    MI_U16 u16ResetCount;
    MI_BOOL bNeedReset;
    MI_SYS_ChnPipeLatency_t stLastTaskBufLatency;
    MI_S64 s64LastEnqueTime;
    MI_S64 s64EnqueInterval;
    MI_BOOL bAsyncOutRealtime;
    MI_U16 u16DelayCmdqResetMs;
};

typedef struct MI_SYS_DevPass_s MI_SYS_DevPass_t;

struct MI_SYS_UsePreDevRamInfo_s
{
    MI_SYS_RamStatus_e eRamStatus;
    MI_SYS_RAM_e eRam;
    MI_PHY phyRamAddr;
    MI_U32 u32RamSize;
};

typedef struct MI_SYS_UsePreDevRamInfo_s MI_SYS_UsePreDevRamInfo_t;

struct MI_SYS_DevRamInfo_s
{
    CamOsTsem_t stDevRamSemlock;
    MI_SYS_RamStatus_e eRamStatus;
    MI_BOOL bIsAllocDev;
    MI_SYS_RAM_e eRam;
    MI_PHY phyRamAddr;
    MI_U32 u32RamSize;
    MI_SYS_UsePreDevRamInfo_t stUsePreDevRaminfo;
    struct MI_SYS_ModDev_s *pstShareRamDev;
};

typedef struct MI_SYS_DevRamInfo_s MI_SYS_DevRamInfo_t;

struct MI_SYS_DebugModuleOpsDelay_s
{
    MI_U16 u16DelayMsMin;
    MI_U16 u16DelayMsMax;
};

typedef struct MI_SYS_DebugModuleOpsDelay_s MI_SYS_DebugModuleOpsDelay_t;

struct MI_SYS_ModDev_s
{
    MI_U32 u32MagicNumber;
    MI_ModuleId_e eModuleId;
    MI_U8 u8DevId;
    MI_U8 u8DevPassNum;
    MI_U16 u16DevChnNum;
    MI_U8 u8DevInputPortNum;
    MI_U8 u8DevOutputPortNum;
    MI_BOOL bEnableChnIsrCheck;
    MI_BOOL bCountDelayTask;
    MI_BOOL bSchedFifo;
    MI_BOOL bUseRingHeapStride;
    MI_U32 u32SchedRuntime;
    MI_U32 u32SchedDeadline;
    MI_U8 u8ThreadPriority;
    MI_U16 u16CpuMaskAffinity;
    MI_U64 u64DevAddrRange;
    MI_PHY phyDevBaseAddr;
    struct CamOsListHead_t listModDev;
    void *pUsrData;
    mi_sys_ModuleDevOps_t astModuleDevOps;
    MI_SYS_DevPass_t *pstDevPasses;
    CamOsAtomic_t s32DevUsdCurrentBufSize;
    CamOsAtomic_t s32DevUsdPeakBufSize;
    MI_SYS_DevRamInfo_t stDevRamInfo;
    struct mi_sys_Allocator_s *pstHWRingBufCusBufAllocator;
    MI_SYS_DebugModuleOpsDelay_t stModuleOpsDelay;
    struct MI_SYS_DevChn_s astDevChn[0];
};

typedef struct MI_SYS_ModDev_s MI_SYS_ModDev_t;

struct mi_sys_InternalChnOutputTaskInfo_s
{
    struct CamOsListHead_t list_in_work_queue;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U64 u64EnqueueJiffies;
    MI_U64 u64LastWarningJiffies;
    MI_U32 u32InferFrameNumber;
    MI_U16 u16SWKickOffFence;
    MI_U8 bFenceDone : 1;
    MI_U8 bPeerInputTaskDone : 1;
    struct MI_SYS_Cmdq_Info_s *pKickoffCmdInf;
    mi_sys_ChnOutputTaskInfo_t stOutputTaskInfo;
    struct MI_SYS_DirectBufInfo_s *pstDirecBufInfo;
    MI_SYS_ChnPipeLatency_t stChnPipeLatency;
};

typedef struct mi_sys_InternalChnOutputTaskInfo_s mi_sys_InternalChnOutputTaskInfo_t;

struct mi_sys_InternalChnInputTaskInfo_s
{
    struct CamOsListHead_t list_in_work_queue;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U64 u64InputTaskPTS;
    MI_U64 u64EnqueueJiffies;
    MI_U64 u64LastWarningJiffies;
    MI_U32 u32InferFrameNumber;
    MI_U16 u16SWKickOffFence;
    MI_BOOL bFenceDone;
    struct MI_SYS_Cmdq_Info_s *pKickoffCmdInf;
    mi_sys_ChnInputTaskInfo_t stInputTaskInfo;
    struct MI_SYS_DirectBufInfo_s *pstDirecBufInfo;
    MI_SYS_ChnPipeLatency_t stChnPipeLatency;
    mi_sys_InternalChnOutputTaskInfo_t *pstPeerOutputTask;
};

typedef struct mi_sys_InternalChnInputTaskInfo_s mi_sys_InternalChnInputTaskInfo_t;

typedef enum
{
    E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT = 0,
    E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT = 1,
    E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE = 2,
    E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC = 3,
    E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC = 4,
} MI_SYS_IDR_BUF_TYPE_e;

struct MI_SYS_UserPictureWotkThreadInfo_s
{
    CamOsThread user_picture_thread_handle;
    MI_SYS_UserPictureInfo_t stUserPictureInfo;
    CamOsCondition_t user_picture_thread_waitqueue;
    CamOsAtomic_t bWakeUp;
    CamOsAtomic_t bEnable;
    void *pHwTimerHandle;
};

typedef struct MI_SYS_UserPictureWotkThreadInfo_s MI_SYS_UserPictureWotkThreadInfo_t;

struct MI_SYS_BufHandleIdrData_s
{
    struct CamOsListHead_t list;
    MI_SYS_IDR_BUF_TYPE_e eBufType;
    MI_SYS_Buf_Ref_t *pstBufRef;
    union
    {
        MI_SYS_ChnPort_t stChnPort;
        MI_SYS_DRV_HANDLE miSysDrvHandle;
    };
    MI_U8 u8ExtraFlags;
    MI_S32 s32Pid;
    MI_U32 u32Size;
    MI_PHY phyAddr;
    MI_VIRTx2 v2BufInfo;
    MI_SYS_BUF_HANDLE BufHandle;
    MI_SYS_UserPictureWotkThreadInfo_t *pstUserPictureWorkThreadInfo;
};

typedef struct MI_SYS_BufHandleIdrData_s MI_SYS_BufHandleIdrData_t;

struct MI_SYS_DevChnPrivateMMAHeap_s
{
    MI_U8 u8DevId;
    MI_S16 s16ChnId;
    MI_S32 s32Pid;
    MI_SYS_InsidePrivatePoolType_e ePrivatePoolType;
    struct mi_sys_Allocator_s *pstCustAlloc;
    MI_SYS_Chunk_Mgr_t privheap_chunk_mgr;
    MI_PHY u64DevPrivHeapBasePA;
    struct CamOsListHead_t list_dev_chn_heap;
    MI_U8 au8MmaName[32];
    struct CamOsListHead_t list_of_alloc_buffinfo;
};

typedef struct MI_SYS_DevChnPrivateMMAHeap_s MI_SYS_DevChnPrivateMMAHeap_t;

struct MI_SYS_ChnPortOutputPrivateMMAHeap_s
{
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_U8 u8Port;
    MI_S32 s32Pid;
    MI_SYS_Mma_Allocator_t *pstChnPortBufBufMmaAllocator;
    struct CamOsListHead_t list_dev_chn_port_buf_heap;
};

typedef struct MI_SYS_ChnPortOutputPrivateMMAHeap_s MI_SYS_ChnPortOutputPrivateMMAHeap_t;

typedef MI_S32 (*FreeMemFunc)(MI_U8 **, MI_U32 *);

struct MI_SYS_DirectBufInfo_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32SequenceNumber;
    MI_SYS_DevPass_t *pstDevPass;
    CamOsAtomic_t s32DirectBufInfoRefCnt;
    MI_SYS_DirectBufTask_t stDirectBufTask;
    struct CamOsListHead_t list_in_DirectInfoQueue;
    mi_sys_TaskStatus_e eInputTaskStatus;
    mi_sys_TaskStatus_e eOutputTaskStatus;
    MI_BOOL bBlock;
};

typedef struct MI_SYS_DirectBufInfo_s MI_SYS_DirectBufInfo_t;

MI_S32 MI_SYS_IMPL_Init(void);

MI_S32 MI_SYS_IMPL_Exit(void);

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindType_e eBindType);

MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_QueryDevChnPortState(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bIsInputPort, MI_SYS_ChnPortState_t *pstState);

MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort, MI_SYS_BindType_e *peBindType);

MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion);

MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts);

MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase);

MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts);

MI_S32 MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr);

MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask);

MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value);

MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 *pu8MMAHeapName);

MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U16 u16ChnId, void *data, MI_U32 u32Length);

MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U8 u8ExtraFlags);

MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf);

MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U8 u8ExtraFlags);

MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle);

MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort);

MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U8 u8UserFrameDepth, MI_U8 u8BufQueueDepth);

MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U8 *pu8UserFrameDepth, MI_U8 *pu8BufQueueDepth);

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry);

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModDevInfo, void *pUsrData, void *pstModuleParam, CamProcEntry_t *proc_dir_entry);

MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);

MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U8 u8DevId);

MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 *pu64SidebandMsg, MI_BOOL bClearSidebandMsg);

MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid);

MI_BOOL MI_SYS_IMPL_bInternalBusExchgmode(MI_SYS_BindType_e eBindType);

MI_BOOL MI_SYS_IMPL_bLowLatencyKickOff(MI_SYS_BindType_e eBindType);

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate, MI_S32 s32Fd);

MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param);

MI_S32 MI_SYS_IMPL_ChnGetBufHandleType(MI_SYS_BUF_HANDLE BufHandle, MI_S32 s32Pid, MI_SYS_IDR_BUF_TYPE_e *pBufType);

MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle);

MI_S32 MI_SYS_IMPL_ChnInputPortSetUserPicture(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_UserPictureInfo_t *pstUserPictureInfo);

MI_S32 MI_SYS_IMPL_DisableUserPicture(MI_SYS_BUF_HANDLE BufHandle);

MI_S32 MI_SYS_IMPL_EnableUserPicture(MI_SYS_BUF_HANDLE BufHandle);

MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId);

MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);

MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8InputportId, mi_sys_Allocator_t *pstUserAllocator);

MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8InputportId, mi_sys_Allocator_t *pstUserAllocator);

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache);

MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);

MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId);

MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);

MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs);

MI_S32 MI_SYS_IMPL_SetMaxEnqueueTasks(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_U16 u16ChannelId, MI_U32 u32MaxTasksNum);

MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear);

MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);

MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs);

MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear);

MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 u64SidebandMsg);

MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);

MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);

MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr);

MI_S32 MI_SYS_IMPL_GetPeerInputPortsBufExtConf(mi_sys_BindChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstRetConf);

MI_SYS_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo);

MI_BOOL MI_SYS_Mprotect_IsEnableMiuProtect(void);

static inline void _MI_SYS_IMPL_StaticChnPassPerf(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_CHNPASS_OPS_TYPE eOps, MI_U32 u32TimeCostInNs)
{
    MI_SYS_ChnPass_StaticInfo_t *pstStatics;

    if (!pstChnPass || pstChnPass->u32MagicNumber != 0x4d434153)
    {
        MI_SYS_Proc_BugOn(919);
    }

    pstStatics = &pstChnPass->stChnPassPerfStatics;
    pstStatics->u32CurAccumFPS[eOps]++;
    pstStatics->u32CurAccumVariance[eOps] += abs((MI_S32)(u32TimeCostInNs - pstStatics->u32LastUpdatedAverage[eOps]));
    if (pstStatics->u32AccumMaxVal[eOps] < u32TimeCostInNs)
    {
        pstStatics->u32AccumMaxVal[eOps] = u32TimeCostInNs;
    }
    pstStatics->u32CurAccumTimeInNS[eOps] += u32TimeCostInNs;

    if (CamOsJiffiesDiff(pstStatics->u64LastUpdateFPSJiffies[eOps], CamOsGetJiffies()) >= CamOsGetHz())
    {
        pstStatics->u32LastUpdatedFPS[eOps] = pstStatics->u32CurAccumFPS[eOps];
        if (pstStatics->u32LastUpdatedFPS[eOps])
        {
            pstStatics->u32LastUpdatedVariance[eOps] = pstStatics->u32CurAccumVariance[eOps] / pstStatics->u32LastUpdatedFPS[eOps];
            pstStatics->u32LastUpdatedAverage[eOps]  = pstStatics->u32CurAccumTimeInNS[eOps] / pstStatics->u32LastUpdatedFPS[eOps];
        }
        else
        {
            pstStatics->u32LastUpdatedVariance[eOps] = 0;
            pstStatics->u32LastUpdatedAverage[eOps]  = 0;
        }
        pstStatics->u32LastUpdatedMaxVal[eOps]    = pstStatics->u32AccumMaxVal[eOps];
        pstStatics->u32AccumMaxVal[eOps]          = 0;
        pstStatics->u32CurAccumVariance[eOps]     = 0;
        pstStatics->u32CurAccumFPS[eOps]          = 0;
        pstStatics->u32CurAccumTimeInNS[eOps]     = 0;
        pstStatics->u64LastUpdateFPSJiffies[eOps] = CamOsGetJiffies();
    }
}

static inline void _MI_SYS_IMPL_DevChnPassPerf(MI_SYS_DevPass_t *pstDevPass, MI_SYS_DEVPASS_OPS_TYPE eOps, MI_U32 u32TimeCostInNs)
{
    MI_SYS_DEVPass_StaticInfo_t *pstStatics;

    if (!pstDevPass || pstDevPass->u32MagicNumber != 0x4d504153)
    {
        MI_SYS_Proc_BugOn(959);
    }

    pstStatics = &pstDevPass->stDevPassPerfStatics;
    pstStatics->u32CurAccumFPS[eOps]++;
    pstStatics->u32CurAccumVariance[eOps] += abs((MI_S32)(u32TimeCostInNs - pstStatics->u32LastUpdatedAverage[eOps]));
    if (pstStatics->u32AccumMaxVal[eOps] < u32TimeCostInNs)
    {
        pstStatics->u32AccumMaxVal[eOps] = u32TimeCostInNs;
    }
    pstStatics->u32CurAccumTimeInNS[eOps] += u32TimeCostInNs;

    if (CamOsJiffiesDiff(pstStatics->u64LastUpdateFPSJiffies[eOps], CamOsGetJiffies()) >= CamOsGetHz())
    {
        pstStatics->u32LastUpdatedFPS[eOps] = pstStatics->u32CurAccumFPS[eOps];
        if (pstStatics->u32LastUpdatedFPS[eOps])
        {
            pstStatics->u32LastUpdatedVariance[eOps] = pstStatics->u32CurAccumVariance[eOps] / pstStatics->u32LastUpdatedFPS[eOps];
            pstStatics->u32LastUpdatedAverage[eOps]  = pstStatics->u32CurAccumTimeInNS[eOps] / pstStatics->u32LastUpdatedFPS[eOps];
        }
        else
        {
            pstStatics->u32LastUpdatedVariance[eOps] = 0;
            pstStatics->u32LastUpdatedAverage[eOps]  = 0;
        }
        pstStatics->u32LastUpdatedMaxVal[eOps]    = pstStatics->u32AccumMaxVal[eOps];
        pstStatics->u32AccumMaxVal[eOps]          = 0;
        pstStatics->u32CurAccumVariance[eOps]     = 0;
        pstStatics->u32CurAccumFPS[eOps]          = 0;
        pstStatics->u32CurAccumTimeInNS[eOps]     = 0;
        pstStatics->u64LastUpdateFPSJiffies[eOps] = CamOsGetJiffies();
    }
}

static inline MI_U16 _MI_SYS_IMPL_Lcm(MI_U16 value1, MI_U16 value2)
{
    MI_U32 num1;
    MI_U32 num2;
    MI_U32 r;

    if (value1 == value2 || value1 == 0)
        return value2;
    if (value2 == 0)
        return value1;
    if (value1 < value2)
    {
        num1 = value2;
        num2 = value1;
    }
    else
    {
        num1 = value1;
        num2 = value2;
    }
    do
    {
        r    = num1 % num2;
        num1 = num2;
        num2 = r;
    } while (num2 != 0);
    return CamOsMathDivU64((MI_U64)value1 * value2, num1, NULL);
}

static inline void _MI_SYS_IMPL_MergeBufExtraRequirement(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_SYS_FrameBufExtraConfig_t *pstSrcConf)
{
    if (!pstDstConf || !pstSrcConf)
        MI_SYS_Proc_BugOn(1082);
    pstDstConf->u16BufHAlignment        = _MI_SYS_IMPL_Lcm(pstDstConf->u16BufHAlignment, pstSrcConf->u16BufHAlignment);
    pstDstConf->u16BufVAlignment        = _MI_SYS_IMPL_Lcm(pstDstConf->u16BufVAlignment, pstSrcConf->u16BufVAlignment);
    pstDstConf->u16BufChromaAlignment   = _MI_SYS_IMPL_Lcm(pstDstConf->u16BufChromaAlignment, pstSrcConf->u16BufChromaAlignment);
    pstDstConf->u16BufCompressAlignment = _MI_SYS_IMPL_Lcm(pstDstConf->u16BufCompressAlignment, pstSrcConf->u16BufCompressAlignment);
    pstDstConf->u16BufExtraSize         = pstDstConf->u16BufExtraSize > pstSrcConf->u16BufExtraSize ? pstDstConf->u16BufExtraSize : pstSrcConf->u16BufExtraSize;
    if (pstSrcConf->bClearPadding)
        pstDstConf->bClearPadding |= 1;
}

MI_SYS_OutputPort_t *MI_SYS_Mma_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint);

static inline MI_BOOL _MI_SYS_IMPL_RejectCmdq(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 u32CmdqBufSize = 0;

    if (pstDevPass && pstDevPass->stPassOpsInfo.RejectCmdq)
    {
        return pstDevPass->stPassOpsInfo.RejectCmdq(pstDevPass->pstModDev, pstDevPass->u8PassId, &u32CmdqBufSize, pstDevPass->pstModDev->pUsrData) != FALSE;
    }

    return TRUE;
}

static inline MI_U32 _MI_SYS_IMPL_DevPassCmdqBufSize(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 u32CmdqBufSize = 0;

    if (pstDevPass && pstDevPass->stPassOpsInfo.RejectCmdq)
    {
        pstDevPass->stPassOpsInfo.RejectCmdq(pstDevPass->pstModDev, pstDevPass->u8PassId, &u32CmdqBufSize, pstDevPass->pstModDev->pUsrData);
    }

    return u32CmdqBufSize;
}

static inline const char *_MI_SYS_IMPL_ChnPass_ActionName(MI_SYS_CHNPASS_OPS_TYPE eOps)
{
    switch (eOps)
    {
        case E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK:
            return "OnPreProcessInputTask";
        case E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK:
            return "EnqueueInputTask";
        case E_MI_SYS_CHNOPS_BARRIER_INPUTTASK:
            return "BarrierInputTask";
        case E_MI_SYS_CHNOPS_CHECK_INPUTTASK:
            return "CheckInputTaskStatus";
        case E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK:
            return "DequeueInputTask";
        case E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK:
            return "OnPollingAsyncOutputTaskConfig";
        case E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK:
            return "EnqueueAsyncOutputTask";
        case E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK:
            return "BarrierAsyncOutputTask";
        case E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK:
            return "CheckOutputTaskStatus";
        case E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK:
            return "DequeueOutputTask";
        case E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH:
            return "FinDMADispatch";
        default:
            MI_SYS_Proc_BugOn(1022);
            return "INVALID_CHNPASS_OPS";
    }
}

#endif
