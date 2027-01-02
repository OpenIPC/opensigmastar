#ifndef _MI_SYS_INFERENCEGRAPH_H_
#define _MI_SYS_INFERENCEGRAPH_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct MI_SYS_ChnPass_s;
struct MI_SYS_DevPass_s;
struct MI_SYS_InputPort_s;
struct MI_SYS_OutputPort_s;
struct mi_sys_DevPassRTInfo_s;
struct mi_sys_InternalChnOutputTaskInfo_s;

struct CamOsListHead_t;
struct MI_SYS_ChnPass_s;
struct MI_SYS_InputPort_s;

typedef enum
{
    MI_SYS_CHNOPS_PREPROCESS_INPUTTASK = 0,
    MI_SYS_CHNOPS_ENQUEUE_INPUTTASK = 1,
    MI_SYS_CHNOPS_BARRIER_INPUTTASK = 2,
    MI_SYS_CHNOPS_CHECK_INPUTTASK = 3,
    MI_SYS_CHNOPS_DEQUEUE_INPUTTASK = 4,
    MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK = 5,
    MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK = 6,
    MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK = 7,
    MI_SYS_CHNOPS_CHECK_OUTPUTTASK = 8,
    MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK = 9,
    MI_SYS_CHNOPS_FINISH_DMA_DISPATCH = 10,
    MI_SYS_CHNOPS_MAX = 11,
} MI_SYS_CHNPASS_OPS_TYPE;

struct MI_SYS_DevPassInferDAG_Info_s
{
    MI_BOOL bFinalRenderRootFlag;
    MI_BOOL bUseDevForceSelfThreadDrive;
    MI_U32 u32CrossCMDQSyncDummyRegAddr;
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
    INFER_NONE = 0,
    INFER_ASYNC = 1,
    INFER_SYNC = 2,
    INFER_HWRING = 3,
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
    MI_U32 u32TotalWorkingMs;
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

void MI_SYS_Kickoff_RealTime_OutputTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_Kickoff_DMABasedLowLatency_OutputTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_InferGraph_Finish_Output_Task(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_ProcessChnPassInqueueTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct MI_SYS_ChnPass_s *pstChnPass);

void MI_SYS_InferGraph_InitDevPassDAGInfo(struct MI_SYS_DevPass_s *pstDevPass);

void MI_SYS_InferGraph_DeInitDevPassDAGInfo(struct MI_SYS_DevPass_s *pstDevPass);

void MI_SYS_InferGraph_InitChnPassDAGInfo(struct MI_SYS_ChnPass_s *pstChnPass);

void MI_SYS_InferGraph_DeInitChnPassDAGInfo(struct MI_SYS_ChnPass_s *pstChnPass);

void MI_SYS_InferGraph_InitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_InferGraph_OnBind(struct MI_SYS_InputPort_s *pstInputPort, struct MI_SYS_OutputPort_s *pstOutputPort);

void MI_SYS_InferGraph_OnUnBind(struct MI_SYS_InputPort_s *pstInputPort, struct MI_SYS_OutputPort_s *pstOutputPort);

void MI_SYS_InferGraph_OnUsrFifoDepthChanged(struct MI_SYS_OutputPort_s *pstOutputPort);

void MI_SYS_InferGraph_ReadLock(void);

void MI_SYS_InferGraph_ReadUnlock(void);

void MI_SYS_IMPL_InferGraphLockBindGraph(void);

void MI_SYS_IMPL_InferGraphUnlockBindGraph(void);

MI_S32 MI_SYS_IMPL_EnsureInputPortFifoEmpty(struct MI_SYS_DevPass_s *pstDevPass, struct MI_SYS_InputPort_s *psNextInputPort, struct MI_SYS_OutputPort_s *pstOutputPort, MI_BOOL bReadLock);

MI_S32 _MI_SYS_IMPL_POS_IN_LIST(struct CamOsListHead_t *pos, struct CamOsListHead_t *plist_head);

void MI_SYS_InferGraph_RecAction(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct MI_SYS_ChnPass_s *pstChnPass, MI_SYS_CHNPASS_OPS_TYPE eOps, MI_U32 u32InferFrameNumber, MI_U32 u32PipelinelatencyInUS);

MI_BOOL _MI_SYS_IMPL_IsChnPassUsed(struct MI_SYS_ChnPass_s *pstChnPass);

#endif
