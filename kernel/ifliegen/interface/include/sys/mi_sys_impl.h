#ifndef _MI_SYS_IMPL_H_
#define _MI_SYS_IMPL_H_

typedef struct MI_SYS_BUF_Ref_s MI_SYS_BUF_Ref_t;
typedef struct MI_SYS_BufConf_s MI_SYS_BufConf_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_CHUNK_Mgr_s MI_SYS_CHUNK_Mgr_t;
typedef struct MI_SYS_ChnPortFrcAttr_s MI_SYS_ChnPortFrcAttr_t;
typedef struct MI_SYS_ChnPortState_s MI_SYS_ChnPortState_t;
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef struct MI_SYS_FRC_RateClac_s MI_SYS_FRC_RateClac_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_SYS_IMPL_BindParam_s MI_SYS_IMPL_BindParam_t;
typedef struct MI_SYS_IMPL_BufFieldInfo_s MI_SYS_IMPL_BufFieldInfo_t;
typedef struct MI_SYS_IMPL_BufHandleIdrData_s MI_SYS_IMPL_BufHandleIdrData_t;
typedef struct MI_SYS_IMPL_ChnPassStaticInfo_s MI_SYS_IMPL_ChnPassStaticInfo_t;
typedef struct MI_SYS_IMPL_ChnPass_s MI_SYS_IMPL_ChnPass_t;
typedef struct MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_s MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t;
typedef struct MI_SYS_IMPL_DebugModuleOpsDelay_s MI_SYS_IMPL_DebugModuleOpsDelay_t;
typedef struct MI_SYS_IMPL_DevChnPrivateMMAHeap_s MI_SYS_IMPL_DevChnPrivateMMAHeap_t;
typedef struct MI_SYS_IMPL_DevChn_s MI_SYS_IMPL_DevChn_t;
typedef struct MI_SYS_IMPL_DevPassRTInfo_s MI_SYS_IMPL_DevPassRTInfo_t;
typedef struct MI_SYS_IMPL_DevPassStaticInfo_s MI_SYS_IMPL_DevPassStaticInfo_t;
typedef struct MI_SYS_IMPL_DevPass_s MI_SYS_IMPL_DevPass_t;
typedef struct MI_SYS_IMPL_DirectBufInfo_s MI_SYS_IMPL_DirectBufInfo_t;
typedef struct MI_SYS_IMPL_InputPort_s MI_SYS_IMPL_InputPort_t;
typedef struct MI_SYS_IMPL_InternalChnInputTaskInfo_s MI_SYS_IMPL_InternalChnInputTaskInfo_t;
typedef struct MI_SYS_IMPL_InternalChnOutputTaskInfo_s MI_SYS_IMPL_InternalChnOutputTaskInfo_t;
typedef struct MI_SYS_IMPL_ModDev_s MI_SYS_IMPL_ModDev_t;
typedef struct MI_SYS_IMPL_OutputPort_s MI_SYS_IMPL_OutputPort_t;
typedef struct MI_SYS_IMPL_UserPictureWotkThreadInfo_s MI_SYS_IMPL_UserPictureWotkThreadInfo_t;
typedef struct MI_SYS_INFERGRAPH_ChnPassInfDAGInfo_s MI_SYS_INFERGRAPH_ChnPassInfDAGInfo_t;
typedef struct MI_SYS_INFERGRAPH_ChnPipeLatency_s MI_SYS_INFERGRAPH_ChnPipeLatency_t;
typedef struct MI_SYS_INFERGRAPH_DevPassInferDAGInfo_s MI_SYS_INFERGRAPH_DevPassInferDAGInfo_t;
typedef struct MI_SYS_INFERGRAPH_InputPortInferDAGInfo_s MI_SYS_INFERGRAPH_InputPortInferDAGInfo_t;
typedef struct MI_SYS_INFERGRAPH_StatTimeInfo_s MI_SYS_INFERGRAPH_StatTimeInfo_t;
typedef struct MI_SYS_MMA_Allocator_s MI_SYS_MMA_Allocator_t;
typedef struct MI_SYS_SidebandData_s MI_SYS_SidebandData_t;
typedef struct MI_SYS_UserPictureInfo_s MI_SYS_UserPictureInfo_t;
typedef struct MI_SYS_Version_s MI_SYS_Version_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;
typedef struct mi_sys_ChnTaskOutBufConfig_s mi_sys_ChnTaskOutBufConfig_t;
typedef struct mi_sys_DevPassOpsInfo_s mi_sys_DevPassOpsInfo_t;
typedef struct mi_sys_DirectBufTask_s mi_sys_DirectBufTask_t;
typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;
typedef struct mi_sys_ModuleDevInfoRel_s mi_sys_ModuleDevInfoRel_t;
typedef struct mi_sys_ModuleDevInfo_s mi_sys_ModuleDevInfo_t;
typedef struct mi_sys_ModuleDevOps_s mi_sys_ModuleDevOps_t;
typedef struct mi_sys_PollFile_s mi_sys_PollFile_t;
typedef struct mi_sys_PortBindCaps_s mi_sys_PortBindCaps_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_datatype.h"
#include "mi_sys_frc.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"

struct MI_SYS_IMPL_BufFieldInfo_s
{
    MI_VIRT mMagicNum : 16;
    MI_VIRT mChnId : 6;
    MI_VIRT bChnBuf : 1;
    MI_VIRT mModDev;
};

typedef struct MI_SYS_IMPL_BufFieldInfo_s MI_SYS_IMPL_BufFieldInfo_t;

struct MI_SYS_IMPL_BindParam_s
{
    MI_SYS_BindType_e eBindType;
    MI_BOOL bDropIfAllocFail;
    MI_BOOL bCalcTrueFrc;
    MI_BOOL bOnlyCtrlDispatch;
};

typedef struct MI_SYS_IMPL_BindParam_s MI_SYS_IMPL_BindParam_t;

struct MI_SYS_IMPL_InputPort_s
{
    MI_U32 u32MagicNumber;
    MI_BOOL bPortPreEnable;
    MI_BOOL bPortEnable;
    MI_U8 u8PortId;
    MI_U64 u64SidebandMsg;
    MI_U64 u64LastEnqueuePts;
    MI_BOOL bVirtualUserPort;
    mi_sys_FrameRate_t stSrcFrmrate;
    mi_sys_FrameRate_t stDstFrmrate;
    MI_SYS_FRC_RateClac_t stRtFRC[2];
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
    MI_SYS_BUF_Ref_t *pstPatternBufRef;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;
    CamOsAtomic_t stAtomUsrLockedInjectBufCnt;
    CamOsAtomic_t stAtomUsrInputPortBufQueueInjectBufCnt;
    CamOsAtomic_t stAtomUsrInputPortBufQueuePipeInBufCnt;
    MI_BOOL bNeedLockBindIn;
    MI_BOOL bNeedLockInject;
    MI_U32 u32InputPortBufMaxCnt;
    CamOsCondition_t pstInputBufCntWaitqueue;
    struct CamOsListHead_t stBindRelationShipList;
    MI_SYS_BindType_e eBindType;
    MI_BOOL bBindValid;
    MI_BOOL bBindPostValid;
    mi_sys_PortBindCaps_t stBindCapability;
    struct MI_SYS_IMPL_ChnPass_s *pstChnPass;
    struct MI_SYS_IMPL_DevPass_s *pstDevPass;
    CamOsTsem_t pstPortSateSemlock;
    CamOsCondition_t pstCondWaitBufClear;
    struct CamOsListHead_t stCurWorkingInputQueue;
    struct CamOsListHead_t stDirectInputQueue;
    struct MI_SYS_IMPL_OutputPort_s *pstBindPeerOutputPort;
    struct mi_sys_Allocator_s *pstCusBufAllocator;
    struct MI_SYS_IMPL_BindParam_s stBindParam;
    MI_SYS_FrameBufExtraConfig_t stInputBufExtraConf;
    MI_BOOL bClearWholeBuf;
    MI_U8 u8PortBufName[32];
    MI_SYS_INFERGRAPH_InputPortInferDAGInfo_t stInferDAGInfo;
    MI_U8 u8DrvBkRefFifoDepth;
    struct MI_SYS_BUF_Queue_s stDrvBkRefFifoQueue;
    struct MI_SYS_BUF_Queue_s stDumpInjectBufQueue;
    struct MI_SYS_BUF_Queue_s stDumpBindInBufQueue;
};

typedef struct MI_SYS_IMPL_InputPort_s MI_SYS_IMPL_InputPort_t;

struct MI_SYS_IMPL_OutputPort_s
{
    MI_U32 u32MagicNumber;
    MI_BOOL bPortEnable;
    MI_U8 u8PortId;
    MI_U8 u8UsrFifoCount;
    MI_U8 u8DrvBkRefFifoDepth;
    MI_U8 u8OutputPortBufCntQuota;
    CamOsAtomic_t stAtomUsrLockedBufCnt;
    CamOsAtomic_t stAtomTotalOutputPortInUsedBuf;
    CamOsAtomic_t stAtomUsrOutputPortBufQueuePipeBufCnt;
    CamOsAtomic_t stAtomInplaceCnt;
    MI_SYS_FRC_RateClac_t stRtFRC[2];
    MI_U32 u32GetTotalCnt;
    MI_U32 u32GetOkCnt;
    MI_U32 u32FinishCnt;
    MI_U32 u32RewindCnt;
    MI_U32 u32GetIntoMaxCnt;
    MI_U32 u32GetIntoMmaLackCnt;
    MI_U32 u32GetIntoTotalCnt;
    MI_U32 u32GetIntoFrcCnt;
    MI_U32 u32GetNonConsumeCnt;
    struct MI_SYS_IMPL_InputPort_s *pstUserPort;
    MI_BOOL bEnableUserFrc;
    struct MI_SYS_BUF_Queue_s stDrvBkRefFifoQueue;
    struct MI_SYS_BUF_Queue_s stUsrGetFifoBufQueue;
    MI_U32 u32UsrGetFifoBufQueueAddCnt;
    MI_U32 u32UsrGetFifoBufQueueDiscardCnt;
    struct mi_sys_Allocator_s *pstCusBufAllocator;
    CamOsTsem_t pstCusBufAllocatorSemlock;
    struct mi_sys_Allocator_s *pstOutputBufAllocator;
    struct MI_SYS_IMPL_ChnPass_s *pstChnPass;
    struct MI_SYS_IMPL_DevPass_s *pstDevPass;
    CamOsTsem_t pstBindedInputListSemlock;
    struct CamOsListHead_t stBindPeerInputPortList;
    CamOsTsem_t pstPollSemlock;
    CamOsTsem_t pstPortSateSemlock;
    CamOsCondition_t pstCondWaitBufClear;
    mi_sys_PollFile_t *pstPollFile;
    MI_U32 u32SequenceNumber;
    MI_SYS_ChnPort_t stMTtestChnPort;
    MI_SYS_FrameBufExtraConfig_t stOutputBufExtraRequirements;
    MI_SYS_FrameBufExtraConfig_t stUserOutPutBufExtraRequirements;
    MI_BOOL bClearWholeBuf;
    MI_BOOL bForeAlloc;
    MI_BOOL bEnableLowLatency;
    MI_U32 u32LowLatencyParam;
    MI_U8 u8PortBufName[32];
};

typedef struct MI_SYS_IMPL_OutputPort_s MI_SYS_IMPL_OutputPort_t;

struct MI_SYS_IMPL_ChnPassStaticInfo_s
{
    MI_U64 u64LastUpdateFPSJiffies[13];
    MI_U32 u32LastUpdatedFPS[13];
    MI_U32 u32LastUpdatedVariance[13];
    MI_U32 u32LastUpdatedAverage[13];
    MI_U32 u32LastUpdatedMaxVal[13];
    MI_U32 u32CurAccumVariance[13];
    MI_U32 u32CurAccumFPS[13];
    MI_U32 u32AccumMaxVal[13];
    MI_U32 u32CurAccumTimeInNS[13];
    MI_SYS_INFERGRAPH_StatTimeInfo_t astContentPipeDelayInUS[13];
};

typedef struct MI_SYS_IMPL_ChnPassStaticInfo_s MI_SYS_IMPL_ChnPassStaticInfo_t;

struct MI_SYS_IMPL_ChnPass_s
{
    unsigned int u32MagicNumber;
    MI_U8 u8MaxEnqueueTasks;
    MI_U8 u8PassId;
    MI_U8 u8InputPortNum;
    MI_U8 u8OutputPortNum;
    CamOsAtomic_t stAtomDoDirectCnt;
    CamOsAtomic_t stAtomChnBufQueuePipeBufCnt;
    struct MI_SYS_IMPL_DevChn_s *pstDevChn;
    struct MI_SYS_IMPL_DevPass_s *pstDevPass;
    MI_SYS_IMPL_InputPort_t *pstInputPorts;
    MI_SYS_IMPL_OutputPort_t *pstOutputPorts;
    MI_SYS_INFERGRAPH_ChnPassInfDAGInfo_t stInferDAGInfo;
    MI_U64 u64LastOutputAllocFailedWarningJiffies;
    MI_U64 u64LastSuccessPreProcessInputTaskJiffies;
    MI_SYS_IMPL_ChnPassStaticInfo_t stChnPassPerfStatics;
    struct CamOsListHead_t stListheadInLaterBarrierList;
    MI_U32 u32LastBarrierInferFrameNumber;
    mi_sys_ChnInputTaskInfo_t *pstLastBarrierInputTaskInfo;
    mi_sys_ChnOutputTaskInfo_t *pstLastBarrierOutputTaskInfo;
    MI_SYS_INFERGRAPH_ChnPipeLatency_t stLastTaskBufLatency;
    MI_U32 au32PreTaskCnt[3];
    MI_U32 au32PrepareTaskMetaInfoCnt[3];
    MI_U32 au32EnqTaskCnt[6];
    MI_U32 au32CheckInputTaskCnt[6];
    MI_U32 au32DeqInputTaskCnt[5];
    MI_U32 au32CheckOutputTaskCnt[6];
    MI_U32 au32DeqOutputTaskCnt[5];
    MI_U32 u32BarrierTaskCnt;
};

typedef struct MI_SYS_IMPL_ChnPass_s MI_SYS_IMPL_ChnPass_t;

struct MI_SYS_IMPL_DevChn_s
{
    unsigned int u32MagicNumber;
    MI_BOOL bChnEnable;
    MI_U16 u16ChannelId;
    char *pu8MMAHeapName;
    CamOsAtomic_t stAtomChnIsrDone;
    struct MI_SYS_IMPL_ModDev_s *pstModDev;
    MI_SYS_IMPL_ChnPass_t *pastChnPass;
    MI_S32 s32Pid;
    CamOsAtomic_t stAtomChnUsdCurrentBufSize;
    CamOsAtomic_t stAtomChnUsdPeakBufSize;
    MI_U32 u32VirtRunCount;
};

typedef struct MI_SYS_IMPL_DevChn_s MI_SYS_IMPL_DevChn_t;

struct MI_SYS_IMPL_DevPassRTInfo_s
{
    struct MI_SYS_CMDQ_Info_s *pCmdInf;
    MI_SYS_DEV_PASS_HANDLE pstBarriedDevPass;
    struct CamOsListHead_t stListOfLaterBarrierChnpass;
    struct CamOsListHead_t stDMABasedLowLatencyOutputTaskPendingList;
    MI_BOOL bRenderDelayProcDevPassPhase;
    struct MI_SYS_IMPL_DevPass_s *pstDelayProcDevPass;
    MI_U32 u32InferPulseIndex;
    MI_U32 u32AsyncOutputAccumFrameNumber;
    MI_U32 u32InferSequenceNumber;
    MI_BOOL bMainWorkerThread;
    char au8CommName[32];
    mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig;
};

typedef struct MI_SYS_IMPL_DevPassRTInfo_s MI_SYS_IMPL_DevPassRTInfo_t;

typedef enum
{
    E_MI_SYS_DEVOPS_ASYNC_PULSE_KICKOFF_DELAY = 0,
    E_MI_SYS_DEVOPS_KICKOFF_INTERVAL = 1,
    E_MI_SYS_DEVOPS_NEXTQUEUE_PENDING_DELAY = 2,
    E_MI_SYS_DEVOPS_MAX = 3,
} MI_SYS_IMPL_DevPassOpsType_e;

typedef enum
{
    E_MI_SYS_THREAD_NONE = 0,
    E_MI_SYS_THREAD_RUNNING = 1,
    E_MI_SYS_THREAD_EXITING = 2,
} MI_SYS_IMPL_ThreadStatus_e;

typedef enum
{
    E_MI_SYS_SUSPEND = 0,
    E_MI_SYS_ACTIVE = 1,
    E_MI_SYS_ACTIVE_BYIOCTL = 2,
} MI_SYS_IMPL_PmStatus_e;

struct MI_SYS_IMPL_DevPassStaticInfo_s
{
    MI_U64 u64LastUpdateFPSJiffies[3];
    MI_U32 u32LastUpdatedFPS[3];
    MI_U32 u32LastUpdatedVariance[3];
    MI_U32 u32LastUpdatedAverage[3];
    MI_U32 u32LastUpdatedMaxVal[3];
    MI_U32 u32CurAccumVariance[3];
    MI_U32 u32CurAccumFPS[3];
    MI_U32 u32AccumMaxVal[3];
    MI_U32 u32CurAccumTimeInNS[13];
};

typedef struct MI_SYS_IMPL_DevPassStaticInfo_s MI_SYS_IMPL_DevPassStaticInfo_t;

struct MI_SYS_IMPL_DevPass_s
{
    MI_U32 u32MagicNumber;
    struct MI_SYS_IMPL_ModDev_s *pstModDev;
    MI_U8 u8PassId;
    mi_sys_DevPassOpsInfo_t stPassOpsInfo;
    MI_U8 u8InputPortNum;
    MI_U8 u8OutputPortNum;
    CamOsThread pstMainWorkerThreadHandle;
    CamOsThread pstAsyncOutputThreadHandle;
    CamOsCondition_t pstDirectbuftaskWaitqueue;
    CamOsCondition_t pstInputThreadWaitqueue;
    CamOsCondition_t pstOutputThreadWaitqueue;
    CamOsCondition_t pstInputBufMonitorWaitqueue;
    CamOsCondition_t pstDevConfigSyncWaitqueue;
    CamOsCondition_t pstDevNotifyResetWaitqueue;
    CamOsTsem_t pstInputTaskSemlock;
    struct CamOsListHead_t stInputWorkingTasklist;
    CamOsTsem_t pstLazzyRewindInputtaskSemlock;
    struct CamOsListHead_t stLazzyRewindInputtaskList;
    CamOsTsem_t pstOutputTaskSemlock;
    struct CamOsListHead_t stOutputWorkingTasklist;
    struct CamOsListHead_t stOutputFinishedTasklist;
    CamOsTsem_t pstInputWorkingQueueSemlock;
    struct CamOsListHead_t stCurWorkingInputQueue;
    struct CamOsListHead_t stDirectInputQueue;
    MI_U32 u32CurWorkingSequenceNumber;
    struct CamOsListHead_t stListMainWorkerNotAllowFreeze;
    struct CamOsListHead_t stListAsyncOutputNotAllowFreeze;
    struct CamOsListHead_t stListInSuspended;
    CamOsTsem_t pstPmStatusSemlock;
    MI_U64 u64LastInputbufProcessTick;
    MI_S64 s64lastAsyncWakeupEventNs;
    struct MI_SYS_CMDQ_Info_s *pstLastCmdQ;
    MI_SYS_INFERGRAPH_DevPassInferDAGInfo_t stInferDAGInfo;
    MI_U32 *pu32OutputPortsSequenceNumber;
    MI_U32 u32GlobalSequenceNumber;
    MI_U32 u32ISRCnt;
    MI_BOOL bForceCheck;
    MI_BOOL bNewEvent;
    MI_BOOL bDuringKickInputBuf;
    MI_BOOL bInternalInputDequeueEvent;
    MI_SYS_IMPL_ThreadStatus_e eThreadStatus;
    MI_BOOL bThreadExist;
    MI_BOOL bNeedSyncDevConfig;
    MI_BOOL bWaitCmdqDone;
    CamOsTsem_t pstSyncDevSemlock;
    MI_U16 u16CmdqIntLastKickoffFence;
    MI_U64 u64WorkerThreadStartJiffies;
    MI_S64 s64LastKickoffTimeStamp;
    MI_S64 s64LastNextToDoQueueApplyTimeStamp;
    MI_U32 u32CMDQISRCnt;
    MI_U32 u32DevISRCnt;
    MI_BOOL bPmSuspendNotified;
    MI_BOOL bDelayReset;
    CamOsAtomic_t stAtomPmIoctlWakeCnt;
    MI_U16 u16PmFlags;
    MI_U32 u32PDId;
    MI_SYS_IMPL_PmStatus_e ePmStatus;
    MI_SYS_IMPL_DevPassStaticInfo_t stDevPassPerfStatics;
    CamOsTimer_t pstPmMonitorTimer;
    CamOsWorkQueue pstPmWorkQueue;
    MI_S32 s32DevPassIdr;
    MI_U64 u64DevPassTS;
    MI_U32 u32LastResetSequenceNumber;
    MI_U16 u16DevPassResetCount;
    MI_S64 s64LastEnqueTime;
    MI_S64 s64EnqueInterval;
    MI_BOOL bAsyncOutRealtime;
    MI_U16 u16DelayCmdqResetMs;
    MI_U8 u8NextPollingChnId;
    MI_U8 u8OutputWorkingTaskCnt;
    MI_U64 u64LoopCnt;
};

typedef struct MI_SYS_IMPL_DevPass_s MI_SYS_IMPL_DevPass_t;

struct MI_SYS_IMPL_DebugModuleOpsDelay_s
{
    MI_U16 u16DelayMsMin;
    MI_U16 u16DelayMsMax;
};

typedef struct MI_SYS_IMPL_DebugModuleOpsDelay_s MI_SYS_IMPL_DebugModuleOpsDelay_t;

struct MI_SYS_IMPL_ModDev_s
{
    MI_U32 u32MagicNumber;
    MI_ModuleId_e eModuleId;
    MI_U8 u8DevId;
    MI_U8 u8DevPassNum;
    MI_U16 u16DevChnNum;
    MI_U8 u8DevInputPortNum;
    MI_U8 u8DevOutputPortNum;
    MI_BOOL bEnableChnIsrCheck;
    MI_BOOL bDisableQueueTaskWhenRetry;
    MI_BOOL bEnableSchedFifo;
    MI_BOOL bUseRingHeapStride;
    MI_U8 u8ThreadPriority;
    MI_U16 u16CpuMaskAffinity;
    MI_U64 u64DevAddrRange;
    MI_PHY phyDevBaseAddr;
    struct CamOsListHead_t stListModDev;
    void *pUsrData;
    mi_sys_ModuleDevOps_t astModuleDevOps;
    MI_SYS_IMPL_DevPass_t *pstDevPasses;
    CamOsAtomic_t stAtomDevUsdCurrentBufSize;
    CamOsAtomic_t stAtomDevUsdPeakBufSize;
    struct mi_sys_Allocator_s *pstHWRingBufCusBufAllocator;
    MI_SYS_IMPL_DebugModuleOpsDelay_t stModuleOpsDelay;
    struct MI_SYS_IMPL_DevChn_s astDevChn[0];
};

typedef struct MI_SYS_IMPL_ModDev_s MI_SYS_IMPL_ModDev_t;

struct MI_SYS_IMPL_InternalChnOutputTaskInfo_s
{
    struct CamOsListHead_t stListInWorkQueue;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_U64 u64EnqueueJiffies;
    MI_U64 u64LastWarningJiffies;
    MI_U32 u32InferFrameNumber;
    MI_U16 u16SWKickOffFence;
    MI_U8 bFenceDone : 1;
    MI_U8 bPeerInputTaskDone : 1;
    struct MI_SYS_CMDQ_Info_s *pKickoffCmdInf;
    mi_sys_ChnOutputTaskInfo_t stOutputTaskInfo;
    struct MI_SYS_IMPL_DirectBufInfo_s *pstDirecBufInfo;
    MI_SYS_INFERGRAPH_ChnPipeLatency_t stChnPipeLatency;
};

typedef struct MI_SYS_IMPL_InternalChnOutputTaskInfo_s MI_SYS_IMPL_InternalChnOutputTaskInfo_t;

struct MI_SYS_IMPL_InternalChnInputTaskInfo_s
{
    struct CamOsListHead_t stListInWorkQueue;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_U64 u64InputTaskPTS;
    MI_U64 u64EnqueueJiffies;
    MI_U64 u64LastWarningJiffies;
    MI_U32 u32InferFrameNumber;
    MI_U16 u16SWKickOffFence;
    MI_BOOL bFenceDone;
    struct MI_SYS_CMDQ_Info_s *pKickoffCmdInf;
    mi_sys_ChnInputTaskInfo_t stInputTaskInfo;
    struct MI_SYS_IMPL_DirectBufInfo_s *pstDirecBufInfo;
    MI_SYS_INFERGRAPH_ChnPipeLatency_t stChnPipeLatency;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstPeerOutputTask;
};

typedef struct MI_SYS_IMPL_InternalChnInputTaskInfo_s MI_SYS_IMPL_InternalChnInputTaskInfo_t;

typedef enum
{
    E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT = 0,
    E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT = 1,
    E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE = 2,
    E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC = 3,
    E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC = 4,
} MI_SYS_IMPL_IdrBufType_e;

struct MI_SYS_IMPL_UserPictureWotkThreadInfo_s
{
    CamOsThread pstUserPictureThreadHandle;
    MI_SYS_UserPictureInfo_t stUserPictureInfo;
    CamOsCondition_t pstUserPictureThreadWaitqueue;
    CamOsAtomic_t stAtomWakeUp;
    CamOsAtomic_t stAtomEnable;
    void *pHwTimerHandle;
};

typedef struct MI_SYS_IMPL_UserPictureWotkThreadInfo_s MI_SYS_IMPL_UserPictureWotkThreadInfo_t;

struct MI_SYS_IMPL_BufHandleIdrData_s
{
    struct CamOsListHead_t stList;
    MI_SYS_IMPL_IdrBufType_e eBufType;
    MI_SYS_BUF_Ref_t *pstBufRef;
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
    MI_SYS_BUF_HANDLE bufHandle;
    MI_SYS_IMPL_UserPictureWotkThreadInfo_t *pstUserPictureWorkThreadInfo;
};

typedef struct MI_SYS_IMPL_BufHandleIdrData_s MI_SYS_IMPL_BufHandleIdrData_t;

struct MI_SYS_IMPL_DevChnPrivateMMAHeap_s
{
    MI_U8 u8DevId;
    MI_S16 s16ChnId;
    MI_S32 s32Pid;
    MI_SYS_InsidePrivatePoolType_e ePrivatePoolType;
    struct mi_sys_Allocator_s *pstCustAlloc;
    MI_SYS_CHUNK_Mgr_t stPrivHeapChunkMgr;
    MI_PHY u64DevPrivHeapBasePA;
    struct CamOsListHead_t stListDevChnHeap;
    MI_U8 au8MmaName[32];
    struct CamOsListHead_t stListOfAllocBuffinfo;
};

typedef struct MI_SYS_IMPL_DevChnPrivateMMAHeap_s MI_SYS_IMPL_DevChnPrivateMMAHeap_t;

struct MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_s
{
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_U8 u8Port;
    MI_S32 s32Pid;
    MI_SYS_MMA_Allocator_t *pstChnPortBufBufMmaAllocator;
    struct CamOsListHead_t stListDevChnPortBufHeap;
};

typedef struct MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_s MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t;

typedef MI_S32 (*FREE_MEM_FUNC)(MI_U8 **, MI_U32 *);

struct MI_SYS_IMPL_DirectBufInfo_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32SequenceNumber;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    CamOsAtomic_t stAtomDirectBufInfoRefCnt;
    mi_sys_DirectBufTask_t stDirectBufTask;
    struct CamOsListHead_t stListInDirectInfoQueue;
    mi_sys_TaskStatus_e eInputTaskStatus;
    mi_sys_TaskStatus_e eOutputTaskStatus;
    MI_BOOL bBlock;
};

typedef struct MI_SYS_IMPL_DirectBufInfo_s MI_SYS_IMPL_DirectBufInfo_t;

MI_S32 MI_SYS_IMPL_Init(void);

MI_S32 MI_SYS_IMPL_Exit(void);

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam);

MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_QueryDevChnPortState(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bIsInputPort, MI_SYS_ChnPortState_t *pstState);

MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_BindType_e *peBindType);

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

MI_SYS_IMPL_ModDev_t *MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U8 u8DevId);

void MI_SYS_IMPL_ResetChn(struct MI_SYS_IMPL_ChnPass_s *pstChnPass);

MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 *pu64SidebandMsg, MI_BOOL bClearSidebandMsg);

MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid);

MI_BOOL MI_SYS_IMPL_IsInternalBusExchgmode(MI_SYS_BindType_e eBindType);

MI_BOOL MI_SYS_IMPL_IsLowLatencyKickOff(MI_SYS_BindType_e eBindType);

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate, MI_S32 s32Fd);

MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param);

MI_S32 MI_SYS_IMPL_ChnGetBufHandleType(MI_SYS_BUF_HANDLE BufHandle, MI_S32 s32Pid, MI_SYS_IMPL_IdrBufType_e *pBufType);

MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle);

MI_S32 MI_SYS_IMPL_ChnInputPortSetUserPicture(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_UserPictureInfo_t *pstUserPictureInfo);

MI_S32 MI_SYS_IMPL_DisableUserPicture(MI_SYS_BUF_HANDLE BufHandle);

MI_S32 MI_SYS_IMPL_EnableUserPicture(MI_SYS_BUF_HANDLE BufHandle);

MI_SYS_IMPL_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo);

MI_S32 MI_SYS_IMPL_GetSidebandData(MI_SYS_BUF_HANDLE handle, MI_U32 u32DataType, MI_SYS_SidebandData_t *pstSidebandData);

MI_U16 MI_SYS_IMPL_Lcm(MI_U16 value1, MI_U16 value2);

void MI_SYS_IMPL_MergeBufExtraRequirement(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_SYS_FrameBufExtraConfig_t *pstSrcConf);

static MI_BOOL _MI_SYS_IMPL_RejectCmdq(MI_SYS_IMPL_DevPass_t *pstDevPass);

static MI_U32 _MI_SYS_IMPL_DevPassCmdqBufSize(MI_SYS_IMPL_DevPass_t *pstDevPass);

static void _MI_SYS_IMPL_StaticChnPassPerf(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps, MI_U32 u32TimeCostInNs);

static void _MI_SYS_IMPL_DevChnPassPerf(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_DevPassOpsType_e eOps, MI_U32 u32TimeCostInNs);

static const char *_MI_SYS_IMPL_ChnPassActionName(MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps);

static MI_BOOL _MI_SYS_IMPL_IsSpecificHeap(const char *szHeapName);

static MI_BOOL _MI_SYS_IMPL_CheckReturnValue(MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps, MI_S32 s32RetValue);

#endif
