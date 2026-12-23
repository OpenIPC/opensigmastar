#ifndef _IMPL_SYS_MI_SYS_INFERGRAPH_H_
#define _IMPL_SYS_MI_SYS_INFERGRAPH_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct MI_SYS_ChnPass_s;
struct MI_SYS_DevPass_s;
struct MI_SYS_InputPort_s;
struct MI_SYS_OutputPort_s;
struct mi_sys_DevPassRTInfo_s;
struct mi_sys_InternalChnOutputTaskInfo_s;

typedef enum
{
    E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK = 0,
    E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK = 1,
    E_MI_SYS_CHNOPS_BARRIER_INPUTTASK = 2,
    E_MI_SYS_CHNOPS_CHECK_INPUTTASK = 3,
    E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK = 4,
    E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK = 5,
    E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK = 6,
    E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK = 7,
    E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK = 8,
    E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK = 9,
    E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH = 10,
    E_MI_SYS_CHNOPS_MAX = 11,
} MI_SYS_CHNPASS_OPS_TYPE;

struct MI_SYS_DevPassInferDAG_Info_s
{
    MI_BOOL bFinalRenderRootFlag;
    MI_BOOL bUseDevForceSelfThreadDrive;
    MI_BOOL bFinalDelayInferenceNode;
    MI_BOOL bHasHWRingInInput;
    CamOsAtomic_t bindCnt;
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

void MI_SYS_InferGraph_KickoffRealTimeOutputTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_InferGraph_KickoffDMABasedLowLatencyOutputTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_InferGraph_Finish_Output_Task(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct mi_sys_InternalChnOutputTaskInfo_s *pstInternalOutputTask);

void MI_SYS_InferGraph_ProcessChnPassNextInqueueTasks(struct mi_sys_DevPassRTInfo_s *pstRTInfo, struct MI_SYS_ChnPass_s *pstChnPass);

void MI_SYS_InferGraph_InitDevPassDAGInfo(struct MI_SYS_DevPass_s *pstDevPass);

void MI_SYS_InferGraph_DeInitDevPassDAGInfo(struct MI_SYS_DevPass_s *pstDevPass);

void MI_SYS_InferGraph_InitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_InferGraph_OnBind(struct MI_SYS_InputPort_s *pstInputPort, struct MI_SYS_OutputPort_s *pstOutputPort);

void MI_SYS_InferGraph_OnUnBind(struct MI_SYS_InputPort_s *pstInputPort, struct MI_SYS_OutputPort_s *pstOutputPort);

MI_S32 MI_SYS_InferGraph_EnsureInputPortFifoEmpty(struct MI_SYS_DevPass_s *pstDevPass, struct MI_SYS_InputPort_s *psNextInputPort, MI_BOOL bReadLock);

MI_S32 _MI_SYS_InferGraph_PosInList(struct CamOsListHead_t *pos, struct CamOsListHead_t *plist_head);

#endif
