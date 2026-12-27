#ifndef _MI_SYS_INFERGRAPH_H_
#define _MI_SYS_INFERGRAPH_H_

typedef struct MI_SYS_IMPL_ChnPass_s MI_SYS_IMPL_ChnPass_t;
typedef struct MI_SYS_IMPL_DevPassRTInfo_s MI_SYS_IMPL_DevPassRTInfo_t;
typedef struct MI_SYS_IMPL_DevPass_s MI_SYS_IMPL_DevPass_t;
typedef struct MI_SYS_IMPL_InputPort_s MI_SYS_IMPL_InputPort_t;
typedef struct MI_SYS_IMPL_InternalChnOutputTaskInfo_s MI_SYS_IMPL_InternalChnOutputTaskInfo_t;
typedef struct MI_SYS_IMPL_OutputPort_s MI_SYS_IMPL_OutputPort_t;
typedef struct MI_SYS_INFERGRAPH_ChnInferActionRecord_s MI_SYS_INFERGRAPH_ChnInferActionRecord_t;
typedef struct MI_SYS_INFERGRAPH_ChnInferAction_s MI_SYS_INFERGRAPH_ChnInferAction_t;
typedef struct MI_SYS_INFERGRAPH_ChnPassInfDAGInfo_s MI_SYS_INFERGRAPH_ChnPassInfDAGInfo_t;
typedef struct MI_SYS_INFERGRAPH_ChnPipeLatency_s MI_SYS_INFERGRAPH_ChnPipeLatency_t;
typedef struct MI_SYS_INFERGRAPH_DevPassInferDAGInfo_s MI_SYS_INFERGRAPH_DevPassInferDAGInfo_t;
typedef struct MI_SYS_INFERGRAPH_InputPortInferDAGInfo_s MI_SYS_INFERGRAPH_InputPortInferDAGInfo_t;
typedef struct MI_SYS_INFERGRAPH_StatTimeInfo_s MI_SYS_INFERGRAPH_StatTimeInfo_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_MI_SYS_CHNOPS_BUILD_INPUTTASK = 0,
    E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK = 1,
    E_MI_SYS_CHNOPS_PREPARE_OUTPUTTASKMETAINFO = 2,
    E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK = 3,
    E_MI_SYS_CHNOPS_BARRIER_INPUTTASK = 4,
    E_MI_SYS_CHNOPS_CHECK_INPUTTASK = 5,
    E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK = 6,
    E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK = 7,
    E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK = 8,
    E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK = 9,
    E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK = 10,
    E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK = 11,
    E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH = 12,
    E_MI_SYS_CHNOPS_MAX = 13,
} MI_SYS_INFERGRAPH_ChnPassOpsType_e;

struct MI_SYS_INFERGRAPH_DevPassInferDAGInfo_s
{
    MI_BOOL bFinalRenderRootFlag;
    MI_BOOL bUseDevForceSelfThreadDrive;
    MI_BOOL bFinalDelayInferenceNode;
    CamOsAtomic_t bindCnt;
    struct CamOsListHead_t stTrackListhead;
    MI_BOOL bTmpDelayInferenceNode;
    MI_BOOL bTmpHasHWRingInInput;
    MI_BOOL bTmpRenderRootFlag;
    MI_BOOL bTmpDevPassRoleDetermined;
    MI_BOOL bHasDirectlyAfterHWRingBindShip;
    MI_S32 s32InferencedCnt;
    MI_S32 s32InferenceScore;
    MI_U32 u32InferencePhase;
};

typedef struct MI_SYS_INFERGRAPH_DevPassInferDAGInfo_s MI_SYS_INFERGRAPH_DevPassInferDAGInfo_t;

typedef enum
{
    E_INFER_NONE = 0,
    E_INFER_ASYNC = 1,
    E_INFER_SYNC = 2,
    E_INFER_HWRING = 3,
} MI_SYS_INFERGRAPH_InferType_e;

struct MI_SYS_INFERGRAPH_InputPortInferDAGInfo_s
{
    MI_SYS_INFERGRAPH_InferType_e eInferType;
    MI_U32 u32LastEnqueuedDMABasedBufPulseIndex;
};

typedef struct MI_SYS_INFERGRAPH_InputPortInferDAGInfo_s MI_SYS_INFERGRAPH_InputPortInferDAGInfo_t;

struct MI_SYS_INFERGRAPH_ChnInferAction_s
{
    MI_U32 u32InferSequenceNumber;
    const char *pstrActionName;
    MI_U32 u32InferFrameNumber;
    MI_U32 u32ContentPipeDelayInUS;
};

typedef struct MI_SYS_INFERGRAPH_ChnInferAction_s MI_SYS_INFERGRAPH_ChnInferAction_t;

struct MI_SYS_INFERGRAPH_ChnInferActionRecord_s
{
    MI_U32 u32InferPulseIndex;
    MI_U64 u64TotalWorkingMs;
    MI_U32 u32ISRCnt;
    MI_U32 u32CurInferRecordNum;
    MI_SYS_INFERGRAPH_ChnInferAction_t stActionRecords[16];
};

typedef struct MI_SYS_INFERGRAPH_ChnInferActionRecord_s MI_SYS_INFERGRAPH_ChnInferActionRecord_t;

struct MI_SYS_INFERGRAPH_ChnPassInfDAGInfo_s
{
    struct CamOsListHead_t stTrackListhead;
    MI_U32 u32Phase;
    MI_U32 u32RootChnIdx;
    MI_SYS_INFERGRAPH_ChnInferActionRecord_t stDynamicInferMainWorkerActionRec;
    MI_SYS_INFERGRAPH_ChnInferActionRecord_t stDynamicInferAnsyncWorkerActionRec;
};

typedef struct MI_SYS_INFERGRAPH_ChnPassInfDAGInfo_s MI_SYS_INFERGRAPH_ChnPassInfDAGInfo_t;

struct MI_SYS_INFERGRAPH_ChnPipeLatency_s
{
    MI_S64 s64TaskBufContentTimeStampInNS;
    MI_BOOL bStartRecording;
};

typedef struct MI_SYS_INFERGRAPH_ChnPipeLatency_s MI_SYS_INFERGRAPH_ChnPipeLatency_t;

struct MI_SYS_INFERGRAPH_StatTimeInfo_s
{
    MI_U64 u64StatCnt;
    MI_U64 u64PreTimeInUS;
    MI_U64 u64CurTimeInUS;
    MI_U64 u64DiffTimeInUS;
    MI_U64 u64MinTimeInUS;
    MI_U64 u64MaxTimeInUS;
    MI_U64 u64SumTimeInUS;
    MI_U64 u64AvgTimeInUS;
};

typedef struct MI_SYS_INFERGRAPH_StatTimeInfo_s MI_SYS_INFERGRAPH_StatTimeInfo_t;

void MI_SYS_INFERGRAPH_KickoffRealTimeOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask);

void MI_SYS_INFERGRAPH_KickoffDMABasedLowLatencyOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask);

void MI_SYS_INFERGRAPH_FinishOutputTask(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask);

void MI_SYS_INFERGRAPH_ProcessChnPassNextInqueueTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass);

void MI_SYS_INFERGRAPH_ProcessChnPassNotifyReset(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass);

void MI_SYS_INFERGRAPH_InitDevPassDAGInfo(MI_SYS_IMPL_DevPass_t *pstDevPass);

void MI_SYS_INFERGRAPH_DeInitDevPassDAGInfo(MI_SYS_IMPL_DevPass_t *pstDevPass);

void MI_SYS_INFERGRAPH_InitChnPassDAGInfo(struct MI_SYS_IMPL_ChnPass_s *pstChnPass);

void MI_SYS_INFERGRAPH_DeInitChnPassDAGInfo(struct MI_SYS_IMPL_ChnPass_s *pstChnPass);

void MI_SYS_INFERGRAPH_InitInputPortDAGInfo(struct MI_SYS_IMPL_InputPort_s *pstInputPort);

void MI_SYS_INFERGRAPH_OnBind(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort);

void MI_SYS_INFERGRAPH_OnUnBind(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort);

MI_S32 MI_SYS_INFERGRAPH_EnsureInputPortFifoEmpty(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_InputPort_t *psNextInputPort, MI_BOOL bReadLock);

MI_S32 MI_SYS_INFERGRAPH_PosInList(struct CamOsListHead_t *pos, struct CamOsListHead_t *plist_head);

void MI_SYS_INFERGRAPH_RecAction(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps, MI_U32 u32InferFrameNumber, MI_SYS_INFERGRAPH_ChnPipeLatency_t *pstChnPipeLatency);

void MI_SYS_INFERGRAPH_UpdateStatTimeInfo(MI_SYS_INFERGRAPH_StatTimeInfo_t *pstStatTimeInfo, MI_U32 u32PipelinelatencyInUS);

#endif
