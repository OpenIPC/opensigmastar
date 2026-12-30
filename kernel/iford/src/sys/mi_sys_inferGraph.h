#ifndef _MI_SYS_INFERGRAPH_H_
#define _MI_SYS_INFERGRAPH_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct MI_SYS_PmSyncInfo_s;

struct CamOsListHead_t;

struct MI_SYS_ChnPass_s;
struct MI_SYS_DevPass_s;
struct MI_SYS_InputPort_s;
struct MI_SYS_OutputPort_s;
struct mi_sys_DevPassRTInfo_s;
struct mi_sys_InternalChnOutputTaskInfo_s;

typedef enum
{
    E_MI_SYS_CHNOPS_BUILD_INPUTTASK = 0,
    E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK = 1,
    E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK = 2,
    E_MI_SYS_CHNOPS_BARRIER_INPUTTASK = 3,
    E_MI_SYS_CHNOPS_CHECK_INPUTTASK = 4,
    E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK = 5,
    E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK = 6,
    E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK = 7,
    E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK = 8,
    E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK = 9,
    E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK = 10,
    E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH = 11,
    E_MI_SYS_CHNOPS_MAX = 12,
} MI_SYS_CHNPASS_OPS_TYPE;

struct MI_SYS_DevPassInferDAG_Info_s
{
    MI_BOOL bFinalRenderRootFlag;
    MI_BOOL bUseDevForceSelfThreadDrive;
    MI_BOOL bFinalDelayInferenceNode;
    MI_BOOL bHasHWRingInInput;
    CamOsAtomic_t bindCnt;
    struct CamOsListHead_t track_listhead;
    MI_BOOL bTmpDelayInferenceNode;
    MI_BOOL bTmpHasHWRingInInput;
    MI_BOOL bTmpRenderRootFlag;
    MI_BOOL bTmpDevPassRoleDetermined;
    MI_BOOL bHasDirectlyAfterHWRingBindShip;
    MI_S32 s32InferencedCnt;
    MI_S32 s32InferenceScore;
    MI_U32 u32InferencePhase;
};

typedef struct MI_SYS_DevPassInferDAG_Info_s MI_SYS_DevPassInferDAG_Info_t;

typedef enum
{
    E_INFER_NONE = 0,
    E_INFER_ASYNC = 1,
    E_INFER_SYNC = 2,
    E_INFER_HWRING = 3,
} INFER_TYPE;

struct MI_SYS_InputPortInferDAG_Info_s
{
    INFER_TYPE eInferType;
    MI_U32 u32LastEnqueuedDMABasedBufPulseIndex;
};

typedef struct MI_SYS_InputPortInferDAG_Info_s MI_SYS_InputPortInferDAG_Info_t;

struct MI_SYS_ChnInferAction_s
{
    MI_U32 u32InferSequenceNumber;
    const char *pstrActionName;
    MI_U32 u32InferFrameNumber;
    MI_U32 u32ContentPipeDelayInUS;
};

typedef struct MI_SYS_ChnInferAction_s MI_SYS_ChnInferAction_t;

struct MI_SYS_ChnInferAction_Record_s
{
    MI_U32 u32InferPulseIndex;
    MI_U64 u64TotalWorkingMs;
    MI_U32 u32ISRCnt;
    MI_U32 u32CurInferRecordNum;
    MI_SYS_ChnInferAction_t stActionRecords[16];
};

typedef struct MI_SYS_ChnInferAction_Record_s MI_SYS_ChnInferAction_Record_t;

struct MI_SYS_ChnPassInfDAG_Info_s
{
    struct CamOsListHead_t track_listhead;
    MI_U32 u32Phase;
    MI_U32 u32RootChnIdx;
    MI_SYS_ChnInferAction_Record_t stDynamicInferMainWorkerActionRec;
    MI_SYS_ChnInferAction_Record_t stDynamicInferAnsyncWorkerActionRec;
};

typedef struct MI_SYS_ChnPassInfDAG_Info_s MI_SYS_ChnPassInfDAG_Info_t;

struct MI_SYS_ChnPipeLatency_s
{
    MI_S64 s64TaskBufContentTimeStampInNS;
    MI_BOOL bStartRecording;
};

typedef struct MI_SYS_ChnPipeLatency_s MI_SYS_ChnPipeLatency_t;

struct MI_SYS_StatTimeInfo_s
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

typedef struct MI_SYS_StatTimeInfo_s MI_SYS_StatTimeInfo_t;

void MI_SYS_InferGraph_KickoffRealTimeOutputTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_InferGraph_KickoffDMABasedLowLatencyOutputTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_InferGraph_Finish_Output_Task(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_InferGraph_ProcessChnPassNextInqueueTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct MI_SYS_ChnPass_s *pstChnPass);

void MI_SYS_InferGraph_InitDevPassDAGInfo(struct MI_SYS_DevPass_s *pstDevPass);

void MI_SYS_InferGraph_DeInitDevPassDAGInfo(struct MI_SYS_DevPass_s *pstDevPass);

void MI_SYS_InferGraph_InitChnPassDAGInfo(struct MI_SYS_ChnPass_s *pstChnPass);

void MI_SYS_InferGraph_DeInitChnPassDAGInfo(struct MI_SYS_ChnPass_s *pstChnPass);

void MI_SYS_InferGraph_InitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_InferGraph_DeInitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_InferGraph_OnBind(struct MI_SYS_InputPort_s *pstInputPort, struct MI_SYS_OutputPort_s *pstOutputPort);

void MI_SYS_InferGraph_OnUnBind(struct MI_SYS_InputPort_s *pstInputPort, struct MI_SYS_OutputPort_s *pstOutputPort);

MI_S32 MI_SYS_InferGraph_EnsureInputPortFifoEmpty(struct MI_SYS_DevPass_s *pstDevPass, struct MI_SYS_InputPort_s *psNextInputPort, MI_BOOL bReadLock);

void MI_SYS_InferGraph_InitStaticInfo(struct MI_SYS_ChnPass_s *pstChnPass);

MI_S32 _MI_SYS_InferGraph_PosInList(struct CamOsListHead_t *pos, struct CamOsListHead_t *plist_head);

void MI_SYS_InferGraph_RecAction(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct MI_SYS_ChnPass_s *pstChnPass, MI_SYS_CHNPASS_OPS_TYPE eOps, MI_U32 u32InferFrameNumber, MI_SYS_ChnPipeLatency_t *pstChnPipeLatency);

void MI_SYS_InferGraph_UpdateStatTimeInfo(MI_SYS_StatTimeInfo_t *pstStatTimeInfo, MI_U32 u32PipelinelatencyInUS);

void MI_SYS_InferGraph_PmSyncChnPassDescent(struct MI_SYS_PmSyncInfo_s *pstPmSyncInfo, struct MI_SYS_ChnPass_s *pstChnPass);

#endif
