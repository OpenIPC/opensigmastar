#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/wait.h>

#include "mi_sys_impl.h"
#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_sys_ringbuf_heap_impl.h"
#include "mi_sys_debug.h"

#define REMOVE_SUBTREE_PHASE_INIT 0
#define REMOVE_SUBTREE_PHASE_MARKING 1
#define HW_RING_SCORE_BASE 10000
#define MI_SYS_INFER_ACTION_RECORD_NUM 16

typedef MI_S32 (*ProcBindFunc)(MI_SYS_OutputPort_t *, MI_SYS_InputPort_t *, void *, MI_BOOL);

struct MI_SYS_DAG_OutputTask_InferenceInfo_s
{
    mi_sys_DevPassRTInfo_t *pstRTInfo;
    mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask;
};

typedef struct MI_SYS_DAG_OutputTask_InferenceInfo_s MI_SYS_DAG_OutputTask_InferenceInfo_t;

struct MI_SYS_DAG_Infer_TrackInfo_s
{
    struct CamOsListHead_t list_of_pending_root_devpass;
    struct CamOsListHead_t list_of_processed_root_devpass;
    struct CamOsListHead_t list_pending_inference_chnpass;
    struct CamOsListHead_t list_new_candidate_chnpass;
    MI_U32 u32InferencePhase;
    MI_SYS_DevPass_t *pstCurRootDevPass;
};

typedef struct MI_SYS_DAG_Infer_TrackInfo_s MI_SYS_DAG_Infer_TrackInfo_t;

typedef void (*_MI_SYS_FillChnInfoCallBK)(struct seq_file *, MI_SYS_ChnPass_t *);

extern struct CamOsListHead_t mi_sys_global_dev_list;
extern CamOsTsem_t mi_sys_global_dev_list_semlock;

void MI_SYS_InferGraph_ReadUnlock(void);
void MI_SYS_InferGraph_WriteUnlock(void);
static inline MI_BOOL _MI_SYS_IMPL_IsInputPortBinded(MI_SYS_InputPort_t *pstInputPort);
MI_BOOL _MI_SYS_IMPL_IsChnPassUsed(MI_SYS_ChnPass_t *pstChnPass);
static MI_S32 _MI_SYS_IMPL_OutputGraphIterator(MI_SYS_ChnPass_t *pstChnPass, ProcBindFunc procBindFunc, void *private_data, MI_BOOL bNOLock);
static void MI_SYS_Dequeue_ChnPassDescentTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass);
static void MI_SYS_IMPL_KickoffDescentChnPassDequeuedOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32ChannelId);
void MI_SYS_InferGraph_DeInitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort);
static void _MI_SYS_Determine_InferenceRootPassWorker(struct work_struct *pstWork);
static MI_BOOL _MI_SYS_IMPL_IsDescendantOf_NoBindLock(MI_SYS_InputPort_t *psCurInputPort, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bCoherenceCheck);

CamOsCondition_t _mi_sys_rw_lock_waitqueue;
CamOsSpinlock_t _mi_sys_rw_spinlock;

static MI_S32 g_s32InferGraphRWCount;

void MI_SYS_InferGraph_ReadLock(void)
{
    int loopCnt = 0;

    while (1)
    {
        CamOsSpinLock(&_mi_sys_rw_spinlock);
        if (g_s32InferGraphRWCount >= 0)
        {
            g_s32InferGraphRWCount++;
            CamOsSpinUnlock(&_mi_sys_rw_spinlock);
            break;
        }
        CamOsSpinUnlock(&_mi_sys_rw_spinlock);

        CamOsConditionTimedWait(&_mi_sys_rw_lock_waitqueue, g_s32InferGraphRWCount >= 0, 10);

        if (++loopCnt > 1000)
        {
            DBG_WRN(89, "MI_SYS_InferGraph_ReadLock loop more than 1000 times, maybe deadlock occurs...[rwcnt%d]\n",
                    g_s32InferGraphRWCount);
            dump_stack();
            loopCnt = 0;
        }
    }
}
void MI_SYS_InferGraph_ReadUnlock(void)
{
    CamOsSpinLock(&_mi_sys_rw_spinlock);
    MI_SYS_BUG_ON(100, g_s32InferGraphRWCount<=0);
    g_s32InferGraphRWCount--;
    if (g_s32InferGraphRWCount == 0)
    {
        CamOsConditionWakeUpAll(&_mi_sys_rw_lock_waitqueue);
    }
    CamOsSpinUnlock(&_mi_sys_rw_spinlock);
}

void MI_SYS_InferGraph_WriteLock(void)
{
    int loopCnt = 0;

    while (1)
    {
        CamOsSpinLock(&_mi_sys_rw_spinlock);
        if (g_s32InferGraphRWCount == 0)
        {
            g_s32InferGraphRWCount = -1;
            CamOsSpinUnlock(&_mi_sys_rw_spinlock);
            break;
        }
        CamOsSpinUnlock(&_mi_sys_rw_spinlock);

        CamOsConditionTimedWait(&_mi_sys_rw_lock_waitqueue, g_s32InferGraphRWCount == 0, 10);
        if (++loopCnt > 1000)
        {
            DBG_WRN(127, "MI_SYS_InferGraph_WriteLock loop more than 1000 times, maybe deadlock occurs...[rwcnt%d]\n",
                    g_s32InferGraphRWCount);
            dump_stack();
            loopCnt = 0;
        }
    }
}
void MI_SYS_InferGraph_WriteUnlock(void)
{
    CamOsSpinLock(&_mi_sys_rw_spinlock);
    MI_SYS_BUG_ON(138, g_s32InferGraphRWCount != -1);
    g_s32InferGraphRWCount = 0;
    CamOsConditionWakeUpAll(&_mi_sys_rw_lock_waitqueue);
    CamOsSpinUnlock(&_mi_sys_rw_spinlock);
}

MI_S32 _MI_SYS_IMPL_POS_IN_LIST(struct CamOsListHead_t *pos, struct CamOsListHead_t *plist_head)
{
    struct CamOsListHead_t *pos1;

    CAM_OS_LIST_FOR_EACH(pos1, plist_head)
    {
        if (pos1 == pos)
        {
            return 1;
        }
    }
    return 0;
}
static inline MI_BOOL _MI_SYS_IMPL_IsInputPortBinded(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(157, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (pstInputPort->pstBindPeerOutputPort)
        return TRUE;

    return FALSE;
}

MI_BOOL _MI_SYS_IMPL_IsChnPassUsed(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 k;

    MI_SYS_BUG_ON(168, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

    for (k = 0; k < pstChnPass->u32InputPortNum; k++)
    {
        if (_MI_SYS_IMPL_IsInputPortBinded(&pstChnPass->pstInputPorts[k]))
            return TRUE;
    }

    for (k = 0; k < pstChnPass->u32OutputPortNum; k++)
    {
        if (!CAM_OS_LIST_EMPTY(&pstChnPass->pstOutputPorts[k].stBindPeerInputPortList))
            return TRUE;

        if (pstChnPass->pstOutputPorts[k].u32UsrFifoCount)
            return TRUE;
    }

    return FALSE;
}

static inline MI_BOOL _MI_SYS_IMPL_IsDevPassUsed(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 i;
    MI_SYS_ChnPass_t *pstChnPass;

    for (i = 0; i < pstDevPass->pstModDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstDevPass->pstModDev->astDevChn[i].astChnPass[pstDevPass->s32PassId];
        MI_SYS_BUG_ON(200, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        if (_MI_SYS_IMPL_IsChnPassUsed(pstChnPass))
            return TRUE;
    }

    return FALSE;
}

static inline MI_BOOL _MI_SYS_IMPL_OutputPortBeCapableOfRescursiveFireNext(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstDevPass = pstOutputPort->pstDevPass;

    if (pstDevPass->stPassOpsInfo.reject_cmdq)
        return FALSE;

    if (pstDevPass->u32InputPortNum && pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig)
        return FALSE;

    return TRUE;
}

static inline MI_BOOL _MI_SYS_IMPL_InputPortBeCapableOfAcceptRescursiveFire(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_DevPass_t *pstDevPass = pstInputPort->pstDevPass;

    if (pstDevPass->u32InputPortNum > 1)
        return FALSE;

    return TRUE;
}

static MI_S32 _MI_SYS_IMPL_OutputGraphIterator(MI_SYS_ChnPass_t *pstChnPass, ProcBindFunc procBindFunc, void *private_data,
                                               MI_BOOL bNOLock)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_U32 i;
    MI_S32 s32ChannelId;
    MI_S32 s32PassId;
    MI_S32 ret;

    MI_SYS_BUG_ON(249, !pstChnPass||pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__ || !pstChnPass->pstDevChn ||pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__ || !pstChnPass->pstDevChn->pstModDev ||pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    pstModDev = pstChnPass->pstDevChn->pstModDev;

    s32ChannelId = pstChnPass->pstDevChn - pstModDev->astDevChn;
    s32PassId = pstChnPass - pstChnPass->pstDevChn->astChnPass;
    MI_SYS_BUG_ON(257, s32ChannelId != pstChnPass->pstDevChn->u32ChannelId || s32ChannelId<0||s32ChannelId>=pstModDev->u32DevChnNum || s32PassId<0 || s32PassId>=pstModDev->u32DevPassNum ||s32PassId!=pstChnPass->s32PassId);

    for (i = 0; i < pstChnPass->u32OutputPortNum; i++)
    {
        MI_SYS_OutputPort_t *pstCurOutputPort = &pstChnPass->pstOutputPorts[i];
        MI_SYS_InputPort_t *pstNextInputPort;
        struct CamOsListHead_t *pos, *n;
        MI_SYS_BUG_ON(267, pstCurOutputPort->u32MagicNumber!=__MI_SYS_OUTPORT_MAGIC_NUM__ || pstCurOutputPort->u32PortId!=i || pstCurOutputPort->pstChnPass!=pstChnPass);

        if (!bNOLock)
        {
            CamOsTsemDown(&pstCurOutputPort->stBindedInputListSemlock);
        }

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCurOutputPort->stBindPeerInputPortList)
        {
            pstNextInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            if (!pstNextInputPort->pstBindPeerOutputPort)
            {
                DBG_ERR(278, "%p, %p\n", pstNextInputPort->pstBindPeerOutputPort, pstCurOutputPort);
                DBG_ERR(279, "%p, %x, %p\n", pstNextInputPort->pstChnPass, pstNextInputPort->pstChnPass->u32MagicNumber,
                        pstNextInputPort->pstChnPass->pstDevChn);
                DBG_ERR(280, "%d, %d\n", pstNextInputPort->u32PortId,
                        (pstNextInputPort - pstNextInputPort->pstChnPass->pstInputPorts));
                DBG_ERR(281, "output: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                        pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstCurOutputPort->pstChnPass->s32PassId,
                        pstCurOutputPort->u32PortId);
                DBG_ERR(285, "input: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                        pstNextInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstNextInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstNextInputPort->pstChnPass->pstDevChn->u32ChannelId, pstNextInputPort->pstChnPass->s32PassId,
                        pstNextInputPort->u32PortId);
                continue;
            }
            MI_SYS_BUG_ON(291, pstNextInputPort->pstBindPeerOutputPort != pstCurOutputPort);
            MI_SYS_BUG_ON(292, pstNextInputPort->pstChnPass==NULL|| pstNextInputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__ || pstNextInputPort->pstChnPass->pstDevChn==NULL);
            MI_SYS_BUG_ON(294, pstNextInputPort->u32PortId !=(pstNextInputPort-pstNextInputPort->pstChnPass->pstInputPorts));

            DBG_INFO(296, "output: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                     pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                     pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                     pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstCurOutputPort->pstChnPass->s32PassId,
                     pstCurOutputPort->u32PortId);
            DBG_INFO(300, "input: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                     pstNextInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                     pstNextInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                     pstNextInputPort->pstChnPass->pstDevChn->u32ChannelId, pstNextInputPort->pstChnPass->s32PassId,
                     pstNextInputPort->u32PortId);

            if (s32PassId == pstModDev->u32DevPassNum - 1)
            {
                MI_SYS_BUG_ON(308, pstNextInputPort->pstChnPass->pstDevChn == pstCurOutputPort->pstChnPass->pstDevChn);
                ret = procBindFunc(pstCurOutputPort, pstNextInputPort, private_data, FALSE);
            }
            else
            {
                ret = procBindFunc(pstCurOutputPort, pstNextInputPort, private_data, TRUE);
            }

            if (ret != MI_SUCCESS)
            {
                DBG_INFO(319, "ret[0x%x]\n", ret);
            }
        }

        if (!bNOLock)
        {
            CamOsTsemUp(&pstCurOutputPort->stBindedInputListSemlock);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_DequeueChnPass_NextInput_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                             MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                             MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass = psNextInputPort->pstDevPass;
    mi_sys_DevPassRTInfo_t *pstRTInfo = (mi_sys_DevPassRTInfo_t *)private_data;

    if (psNextInputPort->stInferDAGInfo.eInferType == INFER_NONE
        || psNextInputPort->stInferDAGInfo.eInferType == INFER_ASYNC)
    {
        return MI_SUCCESS;
    }

    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
    {
        return MI_SUCCESS;
    }

    MI_SYS_BUG_ON(348, !bRecurKickOffNextStage(psNextInputPort->eBindType));
    MI_SYS_Dequeue_ChnPassDescentTasks(pstRTInfo, psNextInputPort->pstChnPass);

    return MI_SUCCESS;
}

static void MI_SYS_Dequeue_ChnPassDescentTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{

    MI_SYS_BUG_ON(356, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_IMPL_DequeueInputOutputTasks(pstRTInfo, pstChnPass->pstDevPass);
    _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_DequeueChnPass_NextInput_ProcFunc, pstRTInfo, FALSE);
}

static MI_S32 _MI_SYS_IMPL_KickoffDescentChnPass_OutputTasks_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                                            MI_SYS_InputPort_t *psNextInputPort,
                                                                            void *private_data, MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass = psNextInputPort->pstDevPass;
    mi_sys_DevPassRTInfo_t *pstRTInfo = (mi_sys_DevPassRTInfo_t *)private_data;

    if (psNextInputPort->stInferDAGInfo.eInferType == INFER_NONE
        || psNextInputPort->stInferDAGInfo.eInferType == INFER_ASYNC)
    {
        return MI_SUCCESS;
    }

    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
    {
        return MI_SUCCESS;
    }

    MI_SYS_BUG_ON(374, !bRecurKickOffNextStage(psNextInputPort->eBindType));
    MI_SYS_IMPL_KickoffDescentChnPassDequeuedOutputTasks(pstRTInfo, psNextInputPort->pstChnPass, psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);

    return MI_SUCCESS;
}

static void MI_SYS_IMPL_KickoffDescentChnPassDequeuedOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                                        MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32ChannelId)
{

    MI_SYS_BUG_ON(382, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_IMPL_FinishOutputTasks(pstRTInfo, pstChnPass->pstDevPass, u32ChannelId);
    _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_KickoffDescentChnPass_OutputTasks_ProcFunc, pstRTInfo, FALSE);
}

void MI_SYS_ProcessChnPassInqueueTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_Dequeue_ChnPassDescentTasks(pstRTInfo, pstChnPass);
    MI_SYS_IMPL_KickoffDescentChnPassDequeuedOutputTasks(pstRTInfo, pstChnPass, pstChnPass->pstDevChn->u32ChannelId);
}

static MI_S32 _MI_SYS_IMPL_OutputTaskDispatch_Func(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                         MI_SYS_InputPort_t *pstNextInputPort, void *private_data,
                                                         MI_BOOL bInnerBind)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;
    MI_SYS_BufInfo_t *pstBufInfo;

    pstBufInfo = pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId];
    if (!pstBufInfo)
    {
        DBG_INFO(404, "buffer is empty\n");
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (!pstNextInputPort->bBindValid)
    {
        DBG_INFO(409, "Drop input buffer since the current bind relationship is under disconnecting state.\n");
        return MI_SUCCESS;
    }

    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_BufRef_t, bufinfo);
    pstBufRef->u32TaskBufContentPendingInUS = pstInferenceInfo->pstInternalOutputTask->u32TaskBufContentPendingInUS;
    if (pstBufRef && MI_SYS_IMPL_RcAcceptBufDispatch(pstNextInputPort))
    {
        mi_sys_DevPassRTInfo_t *pstRTInfo;
        MI_SYS_BUG_ON(418, pstBufRef->u32MagicNumber!=__MI_SYS_BUF_REF_MAGIC_NUM__);
        if (pstNextInputPort->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
        {
            MI_SYS_BUG_ON(421, !pstBufRef->pstBufAllocation);
            MI_SYS_BUG_ON(422, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) < 1);
        }

        pstRTInfo = pstInferenceInfo->pstRTInfo;
        MI_SYS_IMPL_EnqueueBufToInputPort(pstRTInfo, pstBufRef, pstNextInputPort, pstCurOutputPort, FALSE);
        MI_SYS_IMPL_CalcInputPortFrameRate(pstNextInputPort, E_MI_SYS_FRC_OBTAIN);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnsureInputPortFifoEmpty(MI_SYS_DevPass_t *pstDevPass, MI_SYS_InputPort_t *psNextInputPort,
                                        MI_SYS_OutputPort_t *pstOutputPort, MI_BOOL bReadLock)
{
    MI_U32 u32StartJiffies = jiffies;

    while (!CAM_OS_LIST_EMPTY(&pstDevPass->new_pulse_fifo_inputqueue)
           || !CAM_OS_LIST_EMPTY(&pstDevPass->next_todo_pulse_inputqueue)
           || !CAM_OS_LIST_EMPTY(&psNextInputPort->cur_working_input_queue))
    {
        pstDevPass->bNewInputEnqueueEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);

        if (bReadLock)
        {
            MI_SYS_InferGraph_ReadUnlock();
        }

        CamOsConditionTimedWait(&pstDevPass->input_buf_monitor_waitqueue,
                                CAM_OS_LIST_EMPTY(&psNextInputPort->cur_working_input_queue)
                                    && !MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(psNextInputPort)
                                    && !MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(psNextInputPort),
                                100);

        if (bReadLock)
        {
            MI_SYS_InferGraph_ReadLock();
        }

        if (CAM_OS_LIST_EMPTY(&psNextInputPort->cur_working_input_queue)
            && !MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(psNextInputPort)
            && !MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(psNextInputPort))
        {
            break;
        }

        if (_mi_time_diff(u32StartJiffies, jiffies) >= SSTAR_CONFIG_HZ)
        {
            DBG_ERR(472, "Next input(mod%d, dev%d, pass%d, chn%d, port%d, reject_cmdq%d, fifo_cnt:%d %d %d %d %d) no response in 1000ms!\n",
                    psNextInputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                    psNextInputPort->pstDevPass->pstModDev->u32DevId, psNextInputPort->pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    psNextInputPort->pstDevPass->stPassOpsInfo.reject_cmdq,
                    MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(psNextInputPort),
                    MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(psNextInputPort),
                    MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(psNextInputPort),
                    MI_SYS_IMPL_GetWorkingInputTaskCnt(psNextInputPort),
                    MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(psNextInputPort));
            u32StartJiffies = jiffies;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_RealtimeBind_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                       MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                       MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u32PortId])
    {
        MI_SYS_BUG_ON(490, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstDevPass = psNextInputPort->pstDevPass;
    if (bInternalBusExchgmode(psNextInputPort->eBindType)
        && psNextInputPort->stInferDAGInfo.eInferType != INFER_NONE)
    {
        _MI_SYS_IMPL_OutputTaskDispatch_Func(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);

        if (psNextInputPort->stInferDAGInfo.eInferType == INFER_SYNC)
        {
            MI_SYS_BUG_ON(507, pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);
            MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                            psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
        }
        else if (psNextInputPort->stInferDAGInfo.eInferType == INFER_ASYNC)
        {
            MI_SYS_IMPL_EnsureInputPortFifoEmpty(pstDevPass, psNextInputPort, pstCurOutputPort, TRUE);
        }
        else
        {

            MI_SYS_BUG(517);
        }
    }

    return MI_SUCCESS;
}

void MI_SYS_Kickoff_RealTime_OutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                         mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;

    stInferenceInfo.pstRTInfo = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_IMPL_OutputGraphIterator(pstInternalOutputTask->pstChnPass, _MI_SYS_IMPL_RealtimeBind_ProcFunc, &stInferenceInfo,
                                     FALSE);
}

static MI_S32 _MI_SYS_IMPL_DMABasedLowLatencyBind_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                           MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                           MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;
    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u32PortId])
    {
        MI_SYS_BUG_ON(539, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);
        if (psNextInputPort->stInferDAGInfo.eInferType == INFER_HWRING)
        {
            pstDevPass = psNextInputPort->pstDevPass;

            MI_SYS_BUG_ON(544, !(bLowLatencyKickOff(psNextInputPort->eBindType) && !bInternalBusExchgmode(psNextInputPort->eBindType)));
            MI_SYS_BUG_ON(545, !bRecurKickOffNextStage(psNextInputPort->eBindType));
            MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                            psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
        }
        return MI_ERR_SYS_BUF_EMPTY;
    }

    if (!psNextInputPort->bBindValid)
    {
        return MI_SUCCESS;
    }

    if (!bLowLatencyKickOff(psNextInputPort->eBindType) || bInternalBusExchgmode(psNextInputPort->eBindType))
    {
        return MI_SUCCESS;
    }

    if (psNextInputPort->stInferDAGInfo.eInferType == INFER_NONE)
    {
        return MI_SUCCESS;
    }

    _MI_SYS_IMPL_OutputTaskDispatch_Func(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);

    if (psNextInputPort->stInferDAGInfo.eInferType == INFER_SYNC
        || psNextInputPort->stInferDAGInfo.eInferType == INFER_HWRING)
    {
        pstDevPass = psNextInputPort->pstDevPass;
        MI_SYS_BUG_ON(563, !bRecurKickOffNextStage(psNextInputPort->eBindType));
        MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                        psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
    }

    return MI_SUCCESS;
}

void MI_SYS_Kickoff_DMABasedLowLatency_OutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                   mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;

    stInferenceInfo.pstRTInfo = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_IMPL_OutputGraphIterator(pstInternalOutputTask->pstChnPass, _MI_SYS_IMPL_DMABasedLowLatencyBind_ProcFunc,
                                     &stInferenceInfo, FALSE);
}

static MI_S32 _MI_SYS_IMPL_SWDMAPinonBind_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort, MI_SYS_InputPort_t *psNextInputPort,
                                                   void *private_data, MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;
    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u32PortId])
    {
        MI_SYS_BUG_ON(589, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);

        if (MI_SYS_IMPL_NeedDebugFRC(psNextInputPort->pstDevPass->pstModDev->eModuleId,
                                     psNextInputPort->pstDevPass->pstModDev->u32DevId,
                                     psNextInputPort->pstChnPass->pstDevChn->u32ChannelId,
                                     psNextInputPort->pstDevPass->s32PassId, psNextInputPort->u32PortId, 0))
        {
            MI_SYS_IMPL_DebugBufInfo(NULL, psNextInputPort, (const MI_U8 *)"Prev OutputPort framectrl!");
        }

        return MI_ERR_SYS_BUF_EMPTY;
    }

    if (!pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId])
    {
        if (MI_SYS_IMPL_NeedDebugFRC(psNextInputPort->pstDevPass->pstModDev->eModuleId,
                                     psNextInputPort->pstDevPass->pstModDev->u32DevId,
                                     psNextInputPort->pstChnPass->pstDevChn->u32ChannelId,
                                     psNextInputPort->pstDevPass->s32PassId, psNextInputPort->u32PortId, 0))
        {
            MI_SYS_IMPL_DebugBufInfo(NULL, psNextInputPort, (const MI_U8 *)"Prev OutputPort no buffer!");
        }

        return MI_ERR_SYS_BUF_EMPTY;
    }

    if (!bLowLatencyKickOff(psNextInputPort->eBindType))
    {
        if (psNextInputPort->stInferDAGInfo.eInferType == INFER_NONE)
        {
            return MI_SUCCESS;
        }

        _MI_SYS_IMPL_OutputTaskDispatch_Func(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);

        pstDevPass = psNextInputPort->pstDevPass;

        MI_SYS_BUG_ON(617, psNextInputPort->stInferDAGInfo.eInferType == INFER_HWRING);
        if (psNextInputPort->stInferDAGInfo.eInferType == INFER_SYNC)
        {

            MI_SYS_BUG_ON(621, pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);
            MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                            psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
        }
    }
    else if (psNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING
             || psNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        MI_SYS_BufRef_t *pstBufRef, *pstBufTmp;
        MI_SYS_InputPort_t *psInputPort;
        MI_SYS_BufInfo_t *pstOutBufInfo =
            pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId];
        MI_SYS_BufRef_t *pstOutBufRef = CAM_OS_CONTAINER_OF(pstOutBufInfo, MI_SYS_BufRef_t, bufinfo);

        pstDevPass = psNextInputPort->pstDevPass;
        CamOsTsemDown(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstDevPass->new_pulse_fifo_inputqueue, list_in_pass)
        {
            if (pstBufRef->pstSrcBufRef == pstOutBufRef)
            {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstDevPass->new_pulse_fifo_inputqueque_semlock);

        CamOsTsemDown(&pstDevPass->next_todo_pulse_inputqueque_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstDevPass->next_todo_pulse_inputqueue, list_in_pass)
        {
            if (pstBufRef->pstSrcBufRef == pstOutBufRef)
            {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstDevPass->next_todo_pulse_inputqueque_semlock);

        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &psNextInputPort->cur_working_input_queue, list_in_port)
        {
            if (pstBufRef->pstSrcBufRef == pstOutBufRef)
            {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
    }

    MI_SYS_IMPL_CalcInputPortFrameRate(psNextInputPort, E_MI_SYS_FRC_APPLY);
    MI_SYS_IMPL_StepRcBufDispatch(psNextInputPort);
    return MI_SUCCESS;
}

void MI_SYS_InferGraph_Finish_Output_Task(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                          mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;
    MI_SYS_ModDev_t *pstDev = pstInternalOutputTask->pstDevPass->pstModDev;

    MI_SYS_BUG_ON(700, pstInternalOutputTask->pstChnPass->s32PassId >= pstDev->u32DevPassNum);
    MI_SYS_BUG_ON(701, pstInternalOutputTask->stOutputTaskInfo.u32ChnId >= pstDev->u32DevChnNum);

    stInferenceInfo.pstRTInfo = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_IMPL_OutputGraphIterator(pstInternalOutputTask->pstChnPass, _MI_SYS_IMPL_SWDMAPinonBind_ProcFunc, &stInferenceInfo,
                                     FALSE);
}

void MI_SYS_InferGraph_InitDevPassDAGInfo(MI_SYS_DevPass_t *pstDevPass)
{
    pstDevPass->stInferDAGInfo.bFinalRenderRootFlag = FALSE;
    pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode = FALSE;
    pstDevPass->stInferDAGInfo.bHasHWRingInInput = FALSE;
    CamOsAtomicSet(&pstDevPass->stInferDAGInfo.bindCnt, 0);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stInferDAGInfo.track_listhead);
}

void MI_SYS_InferGraph_DeInitDevPassDAGInfo(MI_SYS_DevPass_t *pstDevPass)
{

    MI_SYS_BUG_ON(721, CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt));
}

void MI_SYS_InferGraph_InitStaticInfo(struct MI_SYS_ChnPass_s *pstChnPass)
{
    MI_SYS_CHNPASS_OPS_TYPE eOps;

    memset(&pstChnPass->stChnPassPerfStatics, 0, sizeof(pstChnPass->stChnPassPerfStatics));
    for (eOps = MI_SYS_CHNOPS_PREPROCESS_INPUTTASK; eOps < MI_SYS_CHNOPS_MAX; eOps++)
    {
        pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps].u64MinTimeInUS = (MI_U64)-1;
    }
}

void MI_SYS_InferGraph_InitChnPassDAGInfo(struct MI_SYS_ChnPass_s *pstChnPass)
{
    CAM_OS_INIT_LIST_HEAD(&pstChnPass->stInferDAGInfo.track_listhead);
    pstChnPass->stInferDAGInfo.u32Phase = 0;
    pstChnPass->stInferDAGInfo.u32RootChnIdx = -1;
    pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32CurInferRecordNum = 0;
    pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32InferPulseIndex = 0;
    pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32CurInferRecordNum = 0;
    pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32InferPulseIndex = 0;
    MI_SYS_InferGraph_InitStaticInfo(pstChnPass);
}

void MI_SYS_InferGraph_DeInitChnPassDAGInfo(struct MI_SYS_ChnPass_s *pstChnPass)
{
}

void MI_SYS_InferGraph_InitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort)
{
    pstInputPort->stInferDAGInfo.eInferType = INFER_NONE;
    pstInputPort->stInferDAGInfo.u32LastEnqueuedDMABasedBufPulseIndex = -1;
}

void MI_SYS_InferGraph_DeInitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort)
{
    pstInputPort->stInferDAGInfo.eInferType = INFER_NONE;
}
static void MI_SYS_InferGraph_UpdateStatTimeInfo(MI_SYS_StatTimeInfo_t *pstStatTimeInfo, MI_U32 u32PipelinelatencyInUS)
{
    pstStatTimeInfo->u64DiffTimeInUS = u32PipelinelatencyInUS;
    pstStatTimeInfo->u64MinTimeInUS = min(pstStatTimeInfo->u64MinTimeInUS, pstStatTimeInfo->u64DiffTimeInUS);
    pstStatTimeInfo->u64MaxTimeInUS = max(pstStatTimeInfo->u64MaxTimeInUS, pstStatTimeInfo->u64DiffTimeInUS);
    pstStatTimeInfo->u64SumTimeInUS += pstStatTimeInfo->u64DiffTimeInUS;
    pstStatTimeInfo->u64StatCnt++;
    pstStatTimeInfo->u64AvgTimeInUS = pstStatTimeInfo->u64SumTimeInUS / pstStatTimeInfo->u64StatCnt;
}

void MI_SYS_InferGraph_RecAction(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass,
                                 MI_SYS_CHNPASS_OPS_TYPE eOps, MI_U32 u32InferFrameNumber, MI_U32
                                 u32PipelinelatencyInUS)
{
    const char *pstrActionName = _MI_SYS_IMPL_ChnPass_ActionName(eOps);
    MI_SYS_ChnInferAction_Record_t *pstInferActionRec;
    if (pstRTInfo->bMainWorkerThread)
    {
        pstInferActionRec = &pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec;
    }
    else
    {
        pstInferActionRec = &pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec;
    }
    if (pstInferActionRec->u32InferPulseIndex != pstRTInfo->u32InferPulseIndex)
    {
        pstInferActionRec->u32InferPulseIndex = pstRTInfo->u32InferPulseIndex;
        pstInferActionRec->u32ISRCnt = pstChnPass->pstDevPass->u32ISRCnt;
        pstInferActionRec->u32TotalWorkingMs =
            jiffies_to_msecs(jiffies - pstChnPass->pstDevPass->u32WorkerThreadStartJiffies);
    }
    MI_SYS_BUG_ON(788, !pstrActionName);
    if (pstInferActionRec->u32CurInferRecordNum >= MI_SYS_INFER_ACTION_RECORD_NUM)
    {
        DBG_ERR(791, " [%s]u32CurInferRecordNum %d is larger than maximum count%d for  chn%d pass%d\n", pstRTInfo->comm_name,
                pstInferActionRec->u32CurInferRecordNum, MI_SYS_INFER_ACTION_RECORD_NUM,
                pstChnPass->pstDevChn->u32ChannelId, pstChnPass->s32PassId);
        return;
    }

    pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32InferSequenceNumber =
        pstRTInfo->u32InferSequenceNumber;
    pstRTInfo->u32InferSequenceNumber++;
    pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].pstrActionName = pstrActionName;
    pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32InferFrameNumber = u32InferFrameNumber;
    pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32ContentPipeDelayInUS =
        u32PipelinelatencyInUS;

    DBG_INFO(804, "[%s],u32InferPulseIndex[%u] u32CurInferRecordNum[%u] u32InferSequenceNumber[%u] pstrActionName[%s]\n",
             pstRTInfo->comm_name, pstInferActionRec->u32InferPulseIndex, pstInferActionRec->u32CurInferRecordNum,
             pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32InferSequenceNumber,
             pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].pstrActionName);

    pstInferActionRec->u32CurInferRecordNum =
        (pstInferActionRec->u32CurInferRecordNum + 1) % MI_SYS_INFER_ACTION_RECORD_NUM;

    MI_SYS_InferGraph_UpdateStatTimeInfo(&pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps], u32PipelinelatencyInUS);
}

static MI_BOOL bNeedReInferenceDAG;
DECLARE_DELAYED_WORK(determine_inferRootWork, _MI_SYS_Determine_InferenceRootPassWorker);

void MI_SYS_InferGraph_OnBind(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(835, !pstInputPort||pstInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__ || !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__ ||!pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__ ||!pstInputPort->pstChnPass->pstDevChn->pstModDev || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    pstDevPass = pstInputPort->pstDevPass;
    if (CamOsAtomicIncReturn(&pstDevPass->stInferDAGInfo.bindCnt) == 1)
    {
        pstDevPass->last_inputbuf_process_tick = jiffies;
    }

    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        MI_SYS_BUG_ON(846, pstDevPass->u32InputPortNum > 1);
    }
    pstInputPort->stInferDAGInfo.eInferType = INFER_NONE;

    pstInputPort->pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32CurInferRecordNum = 0;
    pstInputPort->pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32CurInferRecordNum = 0;
    pstOutputPort->pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32CurInferRecordNum = 0;
    pstOutputPort->pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32CurInferRecordNum = 0;

    bNeedReInferenceDAG = TRUE;

    schedule_delayed_work(&determine_inferRootWork, 0);
}

void MI_SYS_InferGraph_OnUnBind(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32 s32BindCnt;

    MI_SYS_BUG_ON(871, !pstInputPort||pstInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__ || !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__ ||!pstInputPort->pstChnPass->pstDevChn ||pstInputPort->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__ ||!pstInputPort->pstChnPass->pstDevChn->pstModDev || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    pstDevPass = pstInputPort->pstDevPass;
    s32BindCnt = CamOsAtomicDecReturn(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(879, s32BindCnt<0);

    bNeedReInferenceDAG = TRUE;

    schedule_delayed_work(&determine_inferRootWork, 0);
}

void MI_SYS_InferGraph_OnUsrFifoDepthChanged(MI_SYS_OutputPort_t *pstOutputPort)
{
    bNeedReInferenceDAG = TRUE;

    schedule_delayed_work(&determine_inferRootWork, 0);
}

static inline void _MI_SYS_AppendList(struct CamOsListHead_t *plist_src, struct CamOsListHead_t *plist_dst)
{
    struct CamOsListHead_t *pos;

    while (!CAM_OS_LIST_EMPTY(plist_src))
    {
        pos = plist_src->pNext;
        CAM_OS_LIST_DEL(pos);
        CAM_OS_LIST_ADD_TAIL(pos, plist_dst);
    }
}

static void _MI_SYS_IMPL_RemoveAllSubTreeOf_NoBindLock(MI_SYS_DevPass_t *pstDevPassToRemove,
                                                       MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
{
    MI_BOOL bDidSomeProgress = FALSE;
    MI_SYS_InputPort_t *pstCurInputPort;
    MI_SYS_OutputPort_t *pstParentOutputPort;
    MI_SYS_ChnPass_t *pstChnPass, *pstTmpChnPass;

    MI_SYS_BUG_ON(940, pstDevPassToRemove == pstTrackInfo->pstCurRootDevPass);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        MI_SYS_BUG_ON(950, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__ || !pstChnPass->pstDevPass||pstChnPass->pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__ ||pstChnPass->pstDevPass->s32PassId!=pstChnPass->s32PassId || pstChnPass->pstDevChn->pstModDev!=pstChnPass->pstDevPass->pstModDev);

        pstChnPass->stInferDAGInfo.u32Phase = REMOVE_SUBTREE_PHASE_INIT;
        if (pstChnPass->pstDevPass == pstDevPassToRemove)
        {
            pstChnPass->stInferDAGInfo.u32Phase = REMOVE_SUBTREE_PHASE_MARKING;
            bDidSomeProgress = TRUE;
        }
    }

    while (bDidSomeProgress)
    {
        bDidSomeProgress = FALSE;
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
        {
            if (pstChnPass->pstDevPass == pstTrackInfo->pstCurRootDevPass)
                continue;

            MI_SYS_BUG_ON(975, pstChnPass->stInferDAGInfo.u32Phase !=REMOVE_SUBTREE_PHASE_INIT && pstChnPass->stInferDAGInfo.u32Phase !=REMOVE_SUBTREE_PHASE_MARKING);

            if (pstChnPass->stInferDAGInfo.u32Phase == REMOVE_SUBTREE_PHASE_MARKING)
                continue;

            MI_SYS_BUG_ON(983, pstChnPass->u32InputPortNum != 1);

            pstCurInputPort = &pstChnPass->pstInputPorts[0];
            MI_SYS_BUG_ON(986, pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

            pstParentOutputPort = pstCurInputPort->pstBindPeerOutputPort;

            MI_SYS_BUG_ON(990, !pstParentOutputPort || pstParentOutputPort->u32MagicNumber!=__MI_SYS_OUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(991, pstParentOutputPort->pstChnPass->stInferDAGInfo.u32Phase !=REMOVE_SUBTREE_PHASE_INIT && pstParentOutputPort->pstChnPass->stInferDAGInfo.u32Phase !=REMOVE_SUBTREE_PHASE_MARKING);

            MI_SYS_BUG_ON(994, pstCurInputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx
                          != pstParentOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

            if (pstParentOutputPort->pstChnPass->stInferDAGInfo.u32Phase == REMOVE_SUBTREE_PHASE_MARKING)
            {
                pstChnPass->stInferDAGInfo.u32Phase = REMOVE_SUBTREE_PHASE_MARKING;
                bDidSomeProgress = TRUE;
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnPass, pstTmpChnPass, &pstTrackInfo->list_pending_inference_chnpass,
                                    stInferDAGInfo.track_listhead)
    {
        if (pstChnPass->pstDevPass == pstTrackInfo->pstCurRootDevPass)
        {
            MI_SYS_BUG_ON(1014, pstChnPass->stInferDAGInfo.u32Phase != REMOVE_SUBTREE_PHASE_INIT);
        }
        else
        {
            MI_SYS_BUG_ON(1018, pstChnPass->u32InputPortNum != 1);
            MI_SYS_BUG_ON(1019, pstChnPass->stInferDAGInfo.u32RootChnIdx
                          != pstChnPass->pstInputPorts[0].pstBindPeerOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

            if (pstChnPass->stInferDAGInfo.u32Phase == REMOVE_SUBTREE_PHASE_MARKING)
                CAM_OS_LIST_DEL(&pstChnPass->stInferDAGInfo.track_listhead);
        }
    }
}

static inline MI_BOOL _MI_SYS_IMPL_CapableOfBeRootDev(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 i, j;

    MI_SYS_BUG_ON(1035, !pstDevPass || pstDevPass->u32MagicNumber!=__MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1036, pstDevPass->stInferDAGInfo.bTmpRenderRootFlag);

    for (i = 0; i < pstDevPass->pstModDev->u32DevChnNum; i++)
    {
        MI_SYS_ChnPass_t *pstChnPass = &pstDevPass->pstModDev->astDevChn[i].astChnPass[pstDevPass->s32PassId];

        for (j = 0; j < pstChnPass->u32InputPortNum; j++)
        {
            if (_MI_SYS_IMPL_IsInputPortBinded(&pstChnPass->pstInputPorts[j])
                && pstChnPass->pstInputPorts[j].eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                DBG_INFO(1046, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                         pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, pstChnPass->pstInputPorts[j].eBindType);
            }
        }
    }

    return TRUE;
}

static inline void _MI_SYS_IMPL_AppendToPendingRootDevPassList(MI_SYS_DevPass_t *pstDevPass,
                                                               MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
{
    MI_U32 i, j;

    MI_SYS_BUG_ON(1057, pstDevPass->stInferDAGInfo.bTmpRenderRootFlag);
    MI_SYS_BUG_ON(1058, _MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_of_pending_root_devpass) ||_MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_of_processed_root_devpass));

    if (!_MI_SYS_IMPL_CapableOfBeRootDev(pstDevPass))
        return;

    CAM_OS_LIST_ADD_TAIL(&pstDevPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_of_pending_root_devpass);
    pstDevPass->stInferDAGInfo.bTmpRenderRootFlag = TRUE;

    for (i = 0; i < pstDevPass->pstModDev->u32DevChnNum; i++)
    {
        MI_SYS_ChnPass_t *pstChnPass = &pstDevPass->pstModDev->astDevChn[i].astChnPass[pstDevPass->s32PassId];

        for (j = 0; j < pstChnPass->u32InputPortNum; j++)
        {
            if (_MI_SYS_IMPL_IsInputPortBinded(&pstChnPass->pstInputPorts[j])
                && pstChnPass->pstInputPorts[j].bBindValid)
            {
                DBG_INFO(1074, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                         pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, pstChnPass->pstInputPorts[j].eBindType);
            }
        }
    }
}

static MI_BOOL _MI_SYS_IMPL_IsDescendantOf_NoBindLock(MI_SYS_InputPort_t *psCurInputPort, MI_SYS_DevPass_t *pstDevPass,
                                                            MI_BOOL bCoherenceCheck)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ChnPass_t *pstAncestorChnPass;
    MI_SYS_DevPass_t *pstAncestorDevPass;
    MI_U32 searchDepth = 0;

    MI_SYS_BUG_ON(1093, psCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    while (_MI_SYS_IMPL_IsInputPortBinded(psCurInputPort))
    {
        pstOutputPort = psCurInputPort->pstBindPeerOutputPort;
        MI_SYS_BUG_ON(1098, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        pstAncestorDevPass = pstOutputPort->pstDevPass;

        MI_SYS_BUG_ON(1101, bCoherenceCheck
                      && psCurInputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx
                             != pstOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

        if (pstAncestorDevPass == pstDevPass)
        {
            return TRUE;
        }

        if (pstAncestorDevPass->stInferDAGInfo.bTmpRenderRootFlag)
        {
            return FALSE;
        }

        MI_SYS_BUG_ON(1119, pstAncestorDevPass->u32InputPortNum != 1);

        pstAncestorChnPass = pstOutputPort->pstChnPass;
        psCurInputPort = &pstAncestorChnPass->pstInputPorts[0];
        MI_SYS_BUG_ON(1123, psCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

        if (++searchDepth > 100)
        {
            DBG_ERR(1127, "  Dead Loop find in render Graph(currently searched more than 100 steps)!!!!\n");
            MI_SYS_BUG(1128);
        }
    }

    if (bCoherenceCheck)
    {
        MI_SYS_BUG(1135);
    }

    return FALSE;
}

static MI_S32 _MI_SYS_IMPL_InferOneBindDevPass_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                        MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                        MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass, *pstPreOutputDevPass;
    MI_S32 s32BindCnt;
    MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo = (MI_SYS_DAG_Infer_TrackInfo_t *)private_data;

    MI_SYS_BUG_ON(1146, !psNextInputPort||psNextInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__ || !psNextInputPort->pstChnPass || psNextInputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__ ||!psNextInputPort->pstChnPass->pstDevChn ||psNextInputPort->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__ ||!psNextInputPort->pstChnPass->pstDevChn->pstModDev || psNextInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    pstDevPass = psNextInputPort->pstDevPass;

    s32BindCnt = CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(1154, s32BindCnt < 1);

    if (!pstDevPass->bThreadExist || pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
    {
        DBG_INFO(1160, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, psNextInputPort->eBindType);
        return MI_SUCCESS;
    }

    pstPreOutputDevPass = pstCurOutputPort->pstDevPass;

    if (!pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
    {
        if (!_MI_SYS_IMPL_OutputPortBeCapableOfRescursiveFireNext(pstCurOutputPort)
            || !_MI_SYS_IMPL_InputPortBeCapableOfAcceptRescursiveFire(psNextInputPort))
        {
            DBG_ERR(1172, "    Pre output port(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstPreOutputDevPass->pstModDev->eModuleId, pstPreOutputDevPass->pstModDev->u32DevId,
                    pstPreOutputDevPass->s32PassId, pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                    pstCurOutputPort->u32PortId, pstPreOutputDevPass->stPassOpsInfo.reject_cmdq);
            DBG_ERR(1176, "        Next input port(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    pstDevPass->stPassOpsInfo.reject_cmdq);

            MI_SYS_BUG(1181);
        }
    }

    if (pstDevPass->stPassOpsInfo.self_inernal_barrier)
    {
        return MI_SUCCESS;
    }

    psNextInputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx =
        pstCurOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx;

    if (_MI_SYS_IMPL_IsDescendantOf_NoBindLock(psNextInputPort, pstDevPass, TRUE))
    {
        MI_SYS_BUG(1196);
    }

    CAM_OS_LIST_ADD_TAIL(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                         &pstTrackInfo->list_new_candidate_chnpass);

    return MI_SUCCESS;
}

static void _MI_SYS_Deliate_Infer_OneBind_Descendants(MI_SYS_DevPass_t *pstRootDevPass, MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
{
    MI_BOOL bDidSomeProgress;
    MI_SYS_ModDev_t *pstRootDev = pstRootDevPass->pstModDev;
    MI_U32 i;
    MI_SYS_ChnPass_t *pstChnPass;
    struct CamOsListHead_t processedList;

    MI_SYS_BUG_ON(1224, pstRootDevPass->stInferDAGInfo.bTmpRenderRootFlag != TRUE);
    MI_SYS_BUG_ON(2348, !CAM_OS_LIST_EMPTY(&pstTrackInfo->list_pending_inference_chnpass));
    MI_SYS_BUG_ON(2349, !CAM_OS_LIST_EMPTY(&pstTrackInfo->list_new_candidate_chnpass));
    CAM_OS_INIT_LIST_HEAD(&processedList);

    for (i = 0; i < pstRootDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstRootDev->astDevChn[i].astChnPass[pstRootDevPass->s32PassId];

        MI_SYS_BUG_ON(1238, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        pstChnPass->stInferDAGInfo.u32RootChnIdx = i;

        if (!_MI_SYS_IMPL_IsChnPassUsed(pstChnPass))
            continue;

        CAM_OS_LIST_ADD_TAIL(&pstChnPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_pending_inference_chnpass);
    }

    while (1)
    {
        CAM_OS_INIT_LIST_HEAD(&pstTrackInfo->list_new_candidate_chnpass);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
        {
            _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_InferOneBindDevPass_ProcFunc, pstTrackInfo, TRUE);
        }

        _MI_SYS_AppendList(&pstTrackInfo->list_pending_inference_chnpass, &processedList);
        if (CAM_OS_LIST_EMPTY(&pstTrackInfo->list_new_candidate_chnpass))
            break;

        _MI_SYS_AppendList(&pstTrackInfo->list_new_candidate_chnpass, &pstTrackInfo->list_pending_inference_chnpass);
    }

    _MI_SYS_AppendList(&processedList, &pstTrackInfo->list_pending_inference_chnpass);

    for (i = 0; i < pstRootDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstRootDev->astDevChn[i].astChnPass[pstRootDevPass->s32PassId];
        if (_MI_SYS_IMPL_IsChnPassUsed(pstChnPass))
        {
            MI_SYS_BUG_ON(1277, !_MI_SYS_IMPL_POS_IN_LIST(&pstChnPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_pending_inference_chnpass));
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt = 0;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt++;
    }

    do
    {
        bDidSomeProgress = FALSE;
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
        {
            if (pstChnPass->pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
            {
                MI_SYS_BUG_ON(1299, pstChnPass->pstDevPass != pstRootDevPass);
                continue;
            }
            MI_SYS_BUG_ON(1302, pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt > CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt));

            if (pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt
                == CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt))
                continue;

            MI_SYS_BUG_ON(1307, pstChnPass->pstDevPass->u32InputPortNum!=1 || !pstChnPass->pstInputPorts[0].pstBindPeerOutputPort);

            {
                MI_SYS_DevPass_t *pstPreoutputDevPass = pstChnPass->pstInputPorts[0].pstBindPeerOutputPort->pstDevPass;

                if (pstRootDevPass == pstPreoutputDevPass
                    || pstPreoutputDevPass->stInferDAGInfo.s32InferencedCnt
                           == CamOsAtomicRead(&pstPreoutputDevPass->stInferDAGInfo.bindCnt))
                {
                    _MI_SYS_IMPL_RemoveAllSubTreeOf_NoBindLock(pstChnPass->pstDevPass, pstTrackInfo);
                    if (_MI_SYS_IMPL_CapableOfBeRootDev(pstChnPass->pstDevPass))
                    {
                        _MI_SYS_IMPL_AppendToPendingRootDevPassList(pstChnPass->pstDevPass, pstTrackInfo);
                    }
                    bDidSomeProgress = TRUE;
                    break;
                }
            }
        }
    } while (bDidSomeProgress);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        if (pstChnPass->pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
        {
            MI_SYS_BUG_ON(1341, pstChnPass->pstDevPass != pstRootDevPass);
            continue;
        }

        if (pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt
            != CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt))
        {
            DBG_ERR(1348, "        pstChnPass(mod%d, dev%d, pass%d,reject_cmdq%d , channelId%d) bindcnt%d, infercnt%d Should Already Been removed before!!!\n",
                    pstChnPass->pstDevPass->pstModDev->eModuleId, pstChnPass->pstDevPass->pstModDev->u32DevId,
                    pstChnPass->pstDevPass->s32PassId, pstChnPass->pstDevPass->stPassOpsInfo.reject_cmdq,
                    pstChnPass->pstDevChn->u32ChannelId, CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt),
                    pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt);

            MI_SYS_BUG(1353);
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase = 0;
    }

TRY_AGAIN:
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        if (pstChnPass->pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
        {

            MI_SYS_BUG_ON(1374, pstChnPass->pstDevPass != pstRootDevPass);
            continue;
        }

        MI_SYS_BUG_ON(1378, pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt != CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt));
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        if (pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase == 0)
        {
            MI_SYS_ModDev_t *pstCurDev = pstChnPass->pstDevPass->pstModDev;

            pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase = 1;

            if (pstChnPass->pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
            {
                MI_SYS_BUG_ON(1391, pstChnPass->pstDevPass != pstRootDevPass);
                continue;
            }
            MI_SYS_BUG_ON(1394, pstChnPass->u32InputPortNum != 1);

            for (i = 1; i < pstChnPass->pstDevPass->pstModDev->u32DevChnNum; i++)
            {
                MI_U32 j;
                MI_SYS_ChnPass_t *pstPassI = &pstCurDev->astDevChn[i].astChnPass[pstChnPass->s32PassId];

                if (!_MI_SYS_IMPL_IsInputPortBinded(&pstPassI->pstInputPorts[0]))
                    continue;

                MI_SYS_BUG_ON(1410, pstPassI->pstInputPorts[0].pstBindPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

                MI_SYS_BUG_ON(1411, pstPassI->stInferDAGInfo.u32RootChnIdx >=pstRootDev->u32DevChnNum);
                MI_SYS_BUG_ON(1412, pstPassI->stInferDAGInfo.u32RootChnIdx != pstPassI->pstInputPorts[0].pstBindPeerOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

                for (j = 0; j < i; j++)
                {
                    MI_SYS_ChnPass_t *pstPassJ = &pstCurDev->astDevChn[j].astChnPass[pstChnPass->s32PassId];

                    if (!_MI_SYS_IMPL_IsInputPortBinded(&pstPassJ->pstInputPorts[0]))
                        continue;

                    MI_SYS_BUG_ON(1418, pstPassJ->pstInputPorts[0].pstBindPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

                    MI_SYS_BUG_ON(1419, pstPassJ->stInferDAGInfo.u32RootChnIdx >=pstRootDev->u32DevChnNum);
                    MI_SYS_BUG_ON(1420, pstPassJ->stInferDAGInfo.u32RootChnIdx != pstPassJ->pstInputPorts[0].pstBindPeerOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

                    if (pstPassI->stInferDAGInfo.u32RootChnIdx == pstPassJ->stInferDAGInfo.u32RootChnIdx)
                    {
                        _MI_SYS_IMPL_RemoveAllSubTreeOf_NoBindLock(pstChnPass->pstDevPass, pstTrackInfo);
                        goto TRY_AGAIN;
                    }
                }
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        if (pstChnPass->pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
        {
            MI_SYS_BUG_ON(1449, pstChnPass->pstDevPass != pstRootDevPass);
            continue;
        }

        MI_SYS_BUG_ON(1453, !_MI_SYS_IMPL_IsDescendantOf_NoBindLock(&pstChnPass->pstInputPorts[0], pstRootDevPass, TRUE));
    }

    for (i = 0; i < pstRootDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstRootDev->astDevChn[i].astChnPass[pstRootDevPass->s32PassId];
        if (_MI_SYS_IMPL_IsChnPassUsed(pstChnPass))
        {
            MI_SYS_BUG_ON(1461, !_MI_SYS_IMPL_POS_IN_LIST(&pstChnPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_pending_inference_chnpass));
        }
    }
}

static MI_S32 _MI_SYS_IMPL_InferSelfBarrier_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort, MI_SYS_InputPort_t *psNextInputPort,
                                                     void *private_data, MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass, *pstPreOutputDevPass;
    MI_S32 s32BindCnt;
    MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo = (MI_SYS_DAG_Infer_TrackInfo_t *)private_data;

    MI_SYS_BUG_ON(1475, !psNextInputPort||psNextInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__ || !psNextInputPort->pstChnPass || psNextInputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__ ||!psNextInputPort->pstChnPass->pstDevChn ||psNextInputPort->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__ ||!psNextInputPort->pstChnPass->pstDevChn->pstModDev || psNextInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    pstDevPass = psNextInputPort->pstDevPass;
    pstPreOutputDevPass = pstCurOutputPort->pstDevPass;

    s32BindCnt = CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(1484, s32BindCnt < 1);

    if (!pstDevPass->bThreadExist || pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
    {
        DBG_INFO(1490, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, psNextInputPort->eBindType);
        return MI_SUCCESS;
    }

    if (_MI_SYS_IMPL_POS_IN_LIST(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                                 &pstTrackInfo->list_pending_inference_chnpass))
    {
        return MI_SUCCESS;
    }
    if (!pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
    {
        if (!_MI_SYS_IMPL_OutputPortBeCapableOfRescursiveFireNext(pstCurOutputPort)
            || !_MI_SYS_IMPL_InputPortBeCapableOfAcceptRescursiveFire(psNextInputPort))
        {
            DBG_ERR(1504, "    Pre output port(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstPreOutputDevPass->pstModDev->eModuleId, pstPreOutputDevPass->pstModDev->u32DevId,
                    pstPreOutputDevPass->s32PassId, pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                    pstCurOutputPort->u32PortId, pstPreOutputDevPass->stPassOpsInfo.reject_cmdq);
            DBG_ERR(1508, "        Next input port(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    pstDevPass->stPassOpsInfo.reject_cmdq);

            MI_SYS_BUG(1513);
        }
    }

    psNextInputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx =
        pstCurOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx;

    if (_MI_SYS_IMPL_IsDescendantOf_NoBindLock(psNextInputPort, pstDevPass, TRUE))
    {
        MI_SYS_BUG(1524);
    }

    CAM_OS_LIST_ADD_TAIL(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                         &pstTrackInfo->list_new_candidate_chnpass);

    return MI_SUCCESS;
}

static void _MI_SYS_Deliate_InferenceTree_Select_One_SelfBarrierPass(MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
{
    MI_SYS_DevPass_t *pstDevPass, *pstScoreMostDevPass = NULL;
    MI_SYS_ChnPass_t *pstChnPass, *pstChnPassTmp;
    MI_SYS_ModDev_t *pstDev;

    CAM_OS_INIT_LIST_HEAD(&pstTrackInfo->list_new_candidate_chnpass);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_InferSelfBarrier_ProcFunc, pstTrackInfo, TRUE);
    }

    if (CAM_OS_LIST_EMPTY(&pstTrackInfo->list_new_candidate_chnpass))
        return;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_new_candidate_chnpass, stInferDAGInfo.track_listhead)
    {
        pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt = 0;
        pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase = 0;
        pstChnPass->pstDevPass->stInferDAGInfo.s32InferenceScore = 0;
        MI_SYS_BUG_ON(1575, pstChnPass->stInferDAGInfo.u32RootChnIdx != pstChnPass->pstInputPorts[0].pstBindPeerOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_new_candidate_chnpass, stInferDAGInfo.track_listhead)
    {
        pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt++;
        switch (pstChnPass->pstInputPorts[0].eBindType)
        {
            case E_MI_SYS_BIND_TYPE_FRAME_BASE:
                pstChnPass->pstDevPass->stInferDAGInfo.s32InferenceScore += 1;
                break;
            case E_MI_SYS_BIND_TYPE_HW_RING:
                pstChnPass->pstDevPass->stInferDAGInfo.s32InferenceScore += HW_RING_SCORE_BASE;
                MI_SYS_BUG_ON(1588, !pstChnPass->pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput);
                break;
            case E_MI_SYS_BIND_TYPE_REALTIME:

                DBG_ERR(1592, "Is fatal error to find E_MI_SYS_BIND_TYPE_REALTIME bind here.\n Since E_MI_SYS_BIND_TYPE_REALTIME should alreay been added by MI_SYS_Deliate_Infer_OneBind_Descendants().");
                MI_SYS_BUG(1595);
                break;
            default:

                MI_SYS_BUG(1598);
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_new_candidate_chnpass, stInferDAGInfo.track_listhead)
    {
        MI_BOOL bMultiPass;
        MI_U32 i, j;

        pstDevPass = pstChnPass->pstDevPass;
        if (pstDevPass->stInferDAGInfo.u32InferencePhase != 0)
            continue;

        pstDevPass->stInferDAGInfo.u32InferencePhase = 1;

        bMultiPass = FALSE;
        pstDev = pstDevPass->pstModDev;
        for (i = 1; i < pstDev->u32DevChnNum; i++)
        {
            for (j = 0; j < i; i++)
            {
                if (pstDev->astDevChn[i].astChnPass[pstChnPass->s32PassId].stInferDAGInfo.u32RootChnIdx
                    == pstDev->astDevChn[j].astChnPass[pstChnPass->s32PassId].stInferDAGInfo.u32RootChnIdx)
                {
                    bMultiPass = TRUE;
                    break;
                }
            }
        }

        if (!bMultiPass && !pstDevPass->stPassOpsInfo.self_inernal_barrier)
        {
            DBG_ERR(1640, "MutiRender not found for non-self_barrier Node, which should already be added to list_pending_inference_chnpass in _MI_SYS_IMPL_InferOneBindDevPass_ProcFunc\n");

            MI_SYS_BUG(1641);
        }

        if (pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput
            && pstDevPass->stInferDAGInfo.s32InferenceScore < HW_RING_SCORE_BASE)
            continue;

        if (pstDevPass->stInferDAGInfo.bHasDirectlyAfterHWRingBindShip)
            continue;

        if (!pstScoreMostDevPass
            || pstScoreMostDevPass->stInferDAGInfo.s32InferenceScore < pstDevPass->stInferDAGInfo.s32InferenceScore)
        {
            pstScoreMostDevPass = pstDevPass;
        }
    }

    if (pstScoreMostDevPass && pstScoreMostDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
    {
        MI_U32 i;

        MI_SYS_BUG_ON(1666, pstScoreMostDevPass->stInferDAGInfo.s32InferenceScore<HW_RING_SCORE_BASE);
        for (i = 0; i < pstScoreMostDevPass->pstModDev->u32DevChnNum; i++)
        {
            pstChnPassTmp = &pstScoreMostDevPass->pstModDev->astDevChn[i].astChnPass[pstScoreMostDevPass->s32PassId];
            if (_MI_SYS_IMPL_POS_IN_LIST(&pstChnPassTmp->stInferDAGInfo.track_listhead, &pstTrackInfo->list_new_candidate_chnpass))
                continue;

            if (_MI_SYS_IMPL_IsChnPassUsed(pstChnPassTmp))
            {
                CAM_OS_LIST_ADD_TAIL(&pstChnPassTmp->stInferDAGInfo.track_listhead, &pstTrackInfo->list_new_candidate_chnpass);
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnPass, pstChnPassTmp, &pstTrackInfo->list_new_candidate_chnpass,
                                    stInferDAGInfo.track_listhead)
    {
        pstDevPass = pstChnPass->pstDevPass;
        MI_SYS_BUG_ON(1686, pstDevPass->stInferDAGInfo.u32InferencePhase!=1 && pstDevPass->stInferDAGInfo.u32InferencePhase!=2);

        if (pstDevPass == pstScoreMostDevPass)
        {
            CAM_OS_LIST_DEL(&pstChnPass->stInferDAGInfo.track_listhead);
            pstDevPass->stInferDAGInfo.bTmpDelayInferenceNode = TRUE;
            CAM_OS_LIST_ADD_TAIL(&pstChnPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_pending_inference_chnpass);
        }
        else if (pstDevPass->stInferDAGInfo.u32InferencePhase != 2)
        {
            pstDevPass->stInferDAGInfo.u32InferencePhase = 2;
            if (!pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
            {
                _MI_SYS_IMPL_AppendToPendingRootDevPassList(pstDevPass, pstTrackInfo);
            }
        }
    }
}

static MI_BOOL _MI_SYS_IsDescentOfDelayInferNode(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_InputPort_t *pstInputport;

    MI_SYS_BUG_ON(1724, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(1725, pstChnPass->u32InputPortNum != 1);
    pstInputport = &pstChnPass->pstInputPorts[0];

    while (_MI_SYS_IMPL_IsInputPortBinded(pstInputport))
    {
        MI_SYS_DevPass_t *pstPreOutputDevPass;
        MI_SYS_OutputPort_t *pstOutputPort = pstInputport->pstBindPeerOutputPort;

        MI_SYS_BUG_ON(1734, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        pstPreOutputDevPass = pstOutputPort->pstDevPass;
        if (pstPreOutputDevPass->stInferDAGInfo.bTmpDelayInferenceNode)
        {
            return TRUE;
        }
        if (pstPreOutputDevPass->stInferDAGInfo.bTmpRenderRootFlag)
        {
            DBG_INFO(1740, "NO Delay InferenceNode Ancestor Found\n");
            return FALSE;
        }

        MI_SYS_BUG_ON(1746, pstPreOutputDevPass->u32InputPortNum != 1);

        MI_SYS_BUG_ON(1748, pstInputport->pstChnPass->stInferDAGInfo.u32RootChnIdx != pstOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

        pstInputport = &pstOutputPort->pstChnPass->pstInputPorts[0];

        MI_SYS_BUG_ON(1753, pstInputport->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(1754, pstInputport->eBindType != E_MI_SYS_BIND_TYPE_REALTIME);
    }

    return FALSE;
}

static MI_S32 _MI_SYS_IMPL_ScanFor_RealTime_DevPass_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                             MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                             MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass, *pstPreOutputDevPass;
    MI_S32 s32BindCnt;
    MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo = (MI_SYS_DAG_Infer_TrackInfo_t *)private_data;

    MI_SYS_BUG_ON(1764, !psNextInputPort||psNextInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__ || !psNextInputPort->pstChnPass || psNextInputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__ ||!psNextInputPort->pstChnPass->pstDevChn ||psNextInputPort->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__ ||!psNextInputPort->pstChnPass->pstDevChn->pstModDev || psNextInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    pstDevPass = psNextInputPort->pstDevPass;

    s32BindCnt = CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(1772, s32BindCnt < 1);

    if (_MI_SYS_IMPL_POS_IN_LIST(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                                 &pstTrackInfo->list_pending_inference_chnpass))
    {
        return MI_SUCCESS;
    }

    if (!pstDevPass->bThreadExist || pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
    {
        DBG_INFO(1784, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, psNextInputPort->eBindType);
        return MI_SUCCESS;
    }
    pstPreOutputDevPass = pstCurOutputPort->pstDevPass;
    if (psNextInputPort->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
    {
        return MI_SUCCESS;
    }
    MI_SYS_BUG_ON(1794, pstDevPass->u32InputPortNum != 1);
    CAM_OS_LIST_ADD_TAIL(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                         &pstTrackInfo->list_new_candidate_chnpass);

    psNextInputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx =
        pstCurOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx;

    MI_SYS_BUG_ON(1808, pstPreOutputDevPass->stInferDAGInfo.bTmpDelayInferenceNode || !_MI_SYS_IsDescentOfDelayInferNode(pstCurOutputPort->pstChnPass));

    return MI_SUCCESS;
}

static void _MI_SYS_Deliate_InferenceTree_ForceAddRealtimeBinds(MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
{
    MI_SYS_ChnPass_t *pstChnPass;

    while (1)
    {
        CAM_OS_INIT_LIST_HEAD(&pstTrackInfo->list_new_candidate_chnpass);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
        {
            _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_ScanFor_RealTime_DevPass_ProcFunc, pstTrackInfo, TRUE);
        }

        if (CAM_OS_LIST_EMPTY(&pstTrackInfo->list_new_candidate_chnpass))
            break;

        _MI_SYS_AppendList(&pstTrackInfo->list_new_candidate_chnpass, &pstTrackInfo->list_pending_inference_chnpass);
    }
}

static MI_S32 _MI_SYS_IMPL_Mark_ExternalNodeAsRoot_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                            MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                            MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32 s32BindCnt;
    MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo = (MI_SYS_DAG_Infer_TrackInfo_t *)private_data;

    MI_SYS_BUG_ON(1848, !psNextInputPort||psNextInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__ || !psNextInputPort->pstChnPass || psNextInputPort->pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__ ||!psNextInputPort->pstChnPass->pstDevChn ||psNextInputPort->pstChnPass->pstDevChn->u32MagicNumber!=__MI_SYS_DEVCHN_MAGIC_NUM__ ||!psNextInputPort->pstChnPass->pstDevChn->pstModDev || psNextInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber!=__MI_SYS_MAGIC_NUM__);

    pstDevPass = psNextInputPort->pstDevPass;

    s32BindCnt = CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt);
    if (s32BindCnt < 1)
    {
        DBG_ERR(1858, "      Abnormal Bind Cnt(%d) from(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n           to(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                s32BindCnt, pstCurOutputPort->pstDevPass->pstModDev->eModuleId,
                pstCurOutputPort->pstDevPass->pstModDev->u32DevId, pstCurOutputPort->pstDevPass->s32PassId,
                pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstCurOutputPort->u32PortId,
                pstCurOutputPort->pstDevPass->stPassOpsInfo.reject_cmdq, pstDevPass->pstModDev->eModuleId,
                pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, psNextInputPort->pstChnPass->pstDevChn->u32ChannelId,
                psNextInputPort->u32PortId, pstDevPass->stPassOpsInfo.reject_cmdq);

        MI_SYS_BUG(1867);
    }

    if (_MI_SYS_IMPL_POS_IN_LIST(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                                 &pstTrackInfo->list_pending_inference_chnpass))
    {
        return MI_SUCCESS;
    }

    if (!pstDevPass->bThreadExist)
    {
        return MI_SUCCESS;
    }

    if (pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
    {
        if (!_MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_of_pending_root_devpass)
            && !_MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->stInferDAGInfo.track_listhead,
                                         &pstTrackInfo->list_of_processed_root_devpass))
        {
            DBG_ERR(1889, "      Abnormal rootdev from(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n           to(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstCurOutputPort->pstDevPass->pstModDev->eModuleId, pstCurOutputPort->pstDevPass->pstModDev->u32DevId,
                    pstCurOutputPort->pstDevPass->s32PassId, pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                    pstCurOutputPort->u32PortId, pstCurOutputPort->pstDevPass->stPassOpsInfo.reject_cmdq,
                    pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    pstDevPass->stPassOpsInfo.reject_cmdq);

            MI_SYS_BUG(1898);
        }

        DBG_INFO(1904, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, psNextInputPort->eBindType);
        return MI_SUCCESS;
    }

    if (pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
    {
        return MI_SUCCESS;
    }

    _MI_SYS_IMPL_AppendToPendingRootDevPassList(pstDevPass, pstTrackInfo);

    return MI_SUCCESS;
}

static void _MI_SYS_MarkAll_DAG_DirectExternalNode_AsRootNode(MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
{
    MI_SYS_ChnPass_t *pstChnPass;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_Mark_ExternalNodeAsRoot_ProcFunc, pstTrackInfo, TRUE);
    }
}

static void _MI_SYS_FinishGraphTree_Determination(MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo, MI_BOOL bRootDevUsed)
{
    MI_SYS_ChnPass_t *pstChnPass;

    if (!bRootDevUsed)
    {
        MI_SYS_BUG_ON(1955, !CAM_OS_LIST_EMPTY(&pstTrackInfo->list_pending_inference_chnpass));
        MI_SYS_BUG_ON(1956, pstTrackInfo->pstCurRootDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined);
        pstTrackInfo->pstCurRootDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined = TRUE;
        return;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase = 0;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        if (pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase == 0)
        {
            pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase = 1;
            MI_SYS_BUG_ON(1972, pstChnPass->pstDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined);
            pstChnPass->pstDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined = TRUE;
        }
    }
}

void MI_SYS_IMPL_InferGraphLockBindGraph(void)
{
    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
}

void MI_SYS_IMPL_InferGraphUnlockBindGraph(void)
{
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);
}

static void _MI_SYS_Determine_InferenceRootPassWorker(struct work_struct *pstWork)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_U32 i, j, k;
    MI_SYS_DAG_Infer_TrackInfo_t stTrackInfo;
    struct CamOsListHead_t *pos;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S64 s64BegTimeInNs __maybe_unused = mi_sys_get_boot_time_in_ns();

    if (!bNeedReInferenceDAG)
        return;

    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_of_pending_root_devpass);
    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_pending_inference_chnpass);
    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_of_processed_root_devpass);
    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_new_candidate_chnpass);
    stTrackInfo.u32InferencePhase = 0;

    MI_SYS_InferGraph_WriteLock();
    MI_SYS_IMPL_InferGraphLockBindGraph();

    if (!bNeedReInferenceDAG)
        goto exit;

    bNeedReInferenceDAG = FALSE;

    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_of_pending_root_devpass);

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2033, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(2037, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            pstDevPass->stInferDAGInfo.bHasDirectlyAfterHWRingBindShip = FALSE;
        }
    }

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2045, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            MI_SYS_ChnPass_t *pstChnPass;
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(2051, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            pstDevPass->stInferDAGInfo.bTmpDelayInferenceNode = FALSE;
            pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput = FALSE;
            pstDevPass->stInferDAGInfo.bTmpRenderRootFlag = FALSE;
            pstDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined = FALSE;

            if (pstDevPass->stPassOpsInfo.NeedIndividualWorkThread)
            {
                pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive = pstDevPass->stPassOpsInfo.NeedIndividualWorkThread(
                    pstModDev, &pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr, pstModDev->pUsrData);
            }

            if (i == 0)
            {
                MI_SYS_BUG_ON(2065, pstDevPass->u32InputPortNum > pstModDev->u32DevInputPortNum);
            }

            for (j = 0; j < pstModDev->u32DevChnNum; j++)
            {
                pstChnPass = &pstModDev->astDevChn[j].astChnPass[i];
                MI_SYS_BUG_ON(2071, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
                MI_SYS_BUG_ON(2072, pstChnPass->u32InputPortNum != pstDevPass->u32InputPortNum);
                for (k = 0; k < pstChnPass->u32InputPortNum; k++)
                {

                    MI_SYS_BUG_ON(2076, pstChnPass->pstInputPorts[k].u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                    if (!_MI_SYS_IMPL_IsInputPortBinded(&pstChnPass->pstInputPorts[k]))
                        continue;

                    MI_SYS_BUG_ON(2079, pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
                    if (pstChnPass->pstInputPorts[k].eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                    {
                        pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput = TRUE;

                        MI_SYS_BUG_ON(2083, pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
                        pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->pstDevPass->stInferDAGInfo.bHasDirectlyAfterHWRingBindShip = TRUE;
                    }
                }
            }
        }
    }

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2098, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(2102, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
                continue;

            if (!CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt)
                || pstDevPass->u32InputPortNum != 1 || pstDevPass->stPassOpsInfo.reject_cmdq
                || (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive
                    && !pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput))
            {
                _MI_SYS_IMPL_AppendToPendingRootDevPassList(pstDevPass, &stTrackInfo);
                if (!pstDevPass->stPassOpsInfo.reject_cmdq || !pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
                {
                    pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive = FALSE;
                }
            }
            else if (!pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
            {
                MI_U32 k;

                for (k = 0; k < pstDevPass->pstModDev->u32DevChnNum; k++)
                {
                    MI_SYS_InputPort_t *pstCurInputPort;

                    MI_SYS_BUG_ON(2128, pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                    MI_SYS_BUG_ON(2129, pstDevPass->pstModDev->astDevChn[k].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                    MI_SYS_BUG_ON(2130, pstDevPass->pstModDev->astDevChn[k].astChnPass[i].u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

                    pstCurInputPort = &pstDevPass->pstModDev->astDevChn[k].astChnPass[i].pstInputPorts[0];
                    MI_SYS_BUG_ON(2132, pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

                    if (_MI_SYS_IMPL_IsInputPortBinded(pstCurInputPort)
                        && (!_MI_SYS_IMPL_OutputPortBeCapableOfRescursiveFireNext(pstCurInputPort->pstBindPeerOutputPort)
                            || !_MI_SYS_IMPL_InputPortBeCapableOfAcceptRescursiveFire(pstCurInputPort)))
                    {
                        _MI_SYS_IMPL_AppendToPendingRootDevPassList(pstDevPass, &stTrackInfo);
                        break;
                    }
                }
            }
        }
    }

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        MI_U32 k;

        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2158, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(2162, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
                continue;

            for (k = 0; k < pstDevPass->pstModDev->u32DevChnNum; k++)
            {
                MI_SYS_InputPort_t *pstCurInputPort;

                MI_SYS_BUG_ON(2171, pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                MI_SYS_BUG_ON(2172, pstDevPass->pstModDev->astDevChn[k].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                MI_SYS_BUG_ON(2173, pstDevPass->pstModDev->astDevChn[k].astChnPass[i].u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

                pstCurInputPort = &pstDevPass->pstModDev->astDevChn[k].astChnPass[i].pstInputPorts[0];
                MI_SYS_BUG_ON(2175, pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

                if (_MI_SYS_IMPL_IsInputPortBinded(pstCurInputPort)
                    && _MI_SYS_IMPL_IsDescendantOf_NoBindLock(pstCurInputPort, pstDevPass, FALSE))
                {
                    _MI_SYS_IMPL_AppendToPendingRootDevPassList(pstDevPass, &stTrackInfo);
                    break;
                }
            }
        }
    }

    while (!CAM_OS_LIST_EMPTY(&stTrackInfo.list_of_pending_root_devpass))
    {
        pstDevPass = CAM_OS_LIST_FIRST_ENTRY(&stTrackInfo.list_of_pending_root_devpass, MI_SYS_DevPass_t,
                                             stInferDAGInfo.track_listhead);
        MI_SYS_BUG_ON(2197, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        CAM_OS_LIST_DEL(&pstDevPass->stInferDAGInfo.track_listhead);

        CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_pending_inference_chnpass);
        CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_new_candidate_chnpass);
        stTrackInfo.u32InferencePhase = 0;

        MI_SYS_BUG_ON(2204, pstDevPass->stInferDAGInfo.bTmpRenderRootFlag != TRUE);

        stTrackInfo.pstCurRootDevPass = pstDevPass;

        _MI_SYS_Deliate_Infer_OneBind_Descendants(pstDevPass, &stTrackInfo);
        if (!CAM_OS_LIST_EMPTY(&stTrackInfo.list_pending_inference_chnpass))
        {
            _MI_SYS_Deliate_InferenceTree_Select_One_SelfBarrierPass(&stTrackInfo);

            _MI_SYS_Deliate_InferenceTree_ForceAddRealtimeBinds(&stTrackInfo);
            _MI_SYS_MarkAll_DAG_DirectExternalNode_AsRootNode(&stTrackInfo);
            _MI_SYS_FinishGraphTree_Determination(&stTrackInfo, TRUE);
        }
        else
        {
            MI_SYS_BUG_ON(2224, _MI_SYS_IMPL_IsDevPassUsed(pstDevPass));
            _MI_SYS_FinishGraphTree_Determination(&stTrackInfo, FALSE);
        }

        CAM_OS_LIST_ADD_TAIL(&pstDevPass->stInferDAGInfo.track_listhead, &stTrackInfo.list_of_processed_root_devpass);
    }

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2242, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(2246, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (!pstDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined)
            {

                MI_SYS_BUG(2252);
            }
        }
    }

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2264, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(2268, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            pstDevPass->stInferDAGInfo.bFinalRenderRootFlag = pstDevPass->stInferDAGInfo.bTmpRenderRootFlag;
            pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode = pstDevPass->stInferDAGInfo.bTmpDelayInferenceNode;
            pstDevPass->stInferDAGInfo.bHasHWRingInInput = pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput;

            pstDevPass->stInferDAGInfo.bTmpDelayInferenceNode = FALSE;
            pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput = FALSE;
            pstDevPass->stInferDAGInfo.bTmpRenderRootFlag = FALSE;
            pstDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined = FALSE;

            for (j = 0; j < pstModDev->u32DevChnNum; j++)
            {
                MI_SYS_ChnPass_t *pstChnPass = &pstModDev->astDevChn[j].astChnPass[i];

                MI_SYS_BUG_ON(2282, pstModDev->astDevChn[j].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);

                MI_SYS_BUG_ON(2284, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
                for (k = 0; k < pstChnPass->u32InputPortNum; k++)
                {
                    MI_SYS_InputPort_t *pstInputPort = &pstChnPass->pstInputPorts[k];

                    MI_SYS_BUG_ON(2289, !pstInputPort || pstInputPort->u32MagicNumber!=__MI_SYS_INPUTPORT_MAGIC_NUM__);
                    pstInputPort->stInferDAGInfo.eInferType = INFER_NONE;
                    if (!_MI_SYS_IMPL_IsInputPortBinded(pstInputPort))
                        continue;

                    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                    {
                        MI_SYS_BUG_ON(2297, !pstDevPass->stInferDAGInfo.bHasHWRingInInput);
                        if (!pstInputPort->pstHWRingBufCusBufAllocator)
                        {
                            MI_U8 heapname[20] = {0};
                            static MI_U16 u16SequenceNumber;

                            CamOsSnprintf((char *)heapname, sizeof(heapname), "%s%04x_%d", "HWRING", u16SequenceNumber++,
                                          pstChnPass->pstInputPorts[k].stBindParam.u32BindParam);

                            heapname[sizeof(heapname) - 1] = 0;

                            pstInputPort->pstHWRingBufCusBufAllocator = mi_sys_ringheap_allocator_create(
                                (const char *)heapname, pstInputPort->pstChnPass->pstDevChn->pu8MMAHeapName,
                                pstChnPass->pstInputPorts[k].stBindParam.u32BindParam);
                        }

                        pstInputPort->stInferDAGInfo.eInferType = INFER_HWRING;
                    }
                    else if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag
                             || pstDevPass->stInferDAGInfo.bHasHWRingInInput)
                    {
                        if (pstInputPort->pstHWRingBufCusBufAllocator)
                        {
                            pstInputPort->pstHWRingBufCusBufAllocator->ops->OnUnref(pstInputPort->pstHWRingBufCusBufAllocator);
                        }
                        pstInputPort->pstHWRingBufCusBufAllocator = NULL;

                        pstInputPort->stInferDAGInfo.eInferType = INFER_ASYNC;
                    }
                    else
                    {
                        if (pstInputPort->pstHWRingBufCusBufAllocator)
                        {
                            pstInputPort->pstHWRingBufCusBufAllocator->ops->OnUnref(pstInputPort->pstHWRingBufCusBufAllocator);
                        }
                        pstInputPort->pstHWRingBufCusBufAllocator = NULL;

                        pstInputPort->stInferDAGInfo.eInferType = INFER_SYNC;
                    }
                }
            }
        }
    }

exit:
    MI_SYS_IMPL_InferGraphUnlockBindGraph();
    MI_SYS_InferGraph_WriteUnlock();
}

static char *_MI_SYS_DEBUG_GetChnPassName(MI_SYS_ChnPass_t *pstChnPass)
{
    static char strChnPassName[64];
    char strDevPrefixName[16];

    _MI_SYS_IMPL_ModuleIdToPrefixName(pstChnPass->pstDevPass->pstModDev->eModuleId, strDevPrefixName);
    sprintf(strChnPassName, "%s%d_Pass%d_Chn%d", strDevPrefixName, pstChnPass->pstDevPass->pstModDev->u32DevId,
            pstChnPass->s32PassId, pstChnPass->pstDevChn->u32ChannelId);

    return strChnPassName;
}

static const char *_MI_SYS_DEBUG_GetChnPassStyle(MI_SYS_ChnPass_t *pstChnPass)
{
    if (pstChnPass->pstDevPass->stInferDAGInfo.bFinalRenderRootFlag)
        return "'doublecircle'";
    if (pstChnPass->pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
        return "'octagon'";
    if (pstChnPass->pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode)
        return "'oval'";
    return "'record'";
}

static const char *_MI_SYS_DEBUG_GetBindLabel(MI_U32 u32OutputPort, MI_U32 u32InputPort, MI_SYS_BindType_e eBindType,
                                                    INFER_TYPE eInferType)
{
    static char strBindLabel[64];
    const char *pstr_bindtype;
    const char *pstr_infertype;

    switch (eBindType)
    {
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            pstr_bindtype = "SW_FRAME_BASE";
            break;
        case E_MI_SYS_BIND_TYPE_REALTIME:
            pstr_bindtype = "REALTIME";
            break;
        case E_MI_SYS_BIND_TYPE_HW_RING:
            pstr_bindtype = "HW_RING";
            break;
        default:
            MI_SYS_BUG(2381);
    }
    switch (eInferType)
    {
        case INFER_NONE:
            pstr_infertype = "INFER_NOT_DECIDED";
            break;
        case INFER_ASYNC:
            pstr_infertype = "INFER_ASYNC";
            break;
        case INFER_SYNC:
            pstr_infertype = "INFER_SYNC";
            break;
        case INFER_HWRING:
            pstr_infertype = "INFER_HW_RING";
            break;
        default:
            MI_SYS_BUG(2398);
    }

    sprintf(strBindLabel, "Out%d_to_Input%d(%s#%s)", u32OutputPort, u32InputPort, pstr_bindtype, pstr_infertype);

    return strBindLabel;
}

static const char *_MI_SYS_DEBUG_GetChnPassFillColor(MI_SYS_ChnPass_t *pstChnPass)
{
    struct MI_SYS_DevPass_s *pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_ModDev_t *pstModDev;
    MI_U32 i, k;
    MI_U8 r, g, b;
    MI_U32 u32Color;
    static char strFillColor[16];
    MI_U32 u32RootPassId = pstChnPass->s32PassId;

TRY_AGAIN:
    pstModDev = pstDevPass->pstModDev;
    if (!pstDevPass->stInferDAGInfo.bFinalRenderRootFlag)
    {
        for (i = 0; i < pstModDev->u32DevChnNum; i++)
        {
            MI_SYS_ChnPass_t *pstChnPass = &pstModDev->astDevChn[i].astChnPass[u32RootPassId];

            for (k = 0; k < pstChnPass->u32InputPortNum; k++)
            {
                if (_MI_SYS_IMPL_IsInputPortBinded(&pstChnPass->pstInputPorts[k]))
                {
                    pstDevPass = pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->pstChnPass->pstDevPass;
                    u32RootPassId = pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->pstChnPass->s32PassId;
                    goto TRY_AGAIN;
                }
            }
        }

        {
            static char prefix_name[32];

            _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, prefix_name);
            DBG_ERR(2446, "%s_pass%d is not marked as render root but doesn't have pre bind dev.\n", prefix_name,
                    pstDevPass->s32PassId);
        }
    }

    u32Color = pstDevPass->pstModDev->eModuleId + 1;
    r = (u32Color % 3) << 6;
    g = ((u32Color / 3) % 3) << 6;
    b = ((u32Color / 9) % 3) << 6;

    sprintf(strFillColor, "#%02x%02x%02x", r + ((u32RootPassId % 3) == 0 ? 0 : 0x40),
            b + ((u32RootPassId % 3) == 1 ? 0 : 0x40), b + 0x40);

    return strFillColor;
}

static const char *_MI_SYS_DEBUG_GetBindColor(MI_SYS_BindType_e eBindType, INFER_TYPE eInferType)
{
    switch (eBindType)
    {
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            if (eInferType == INFER_ASYNC)
                return "#008000";
            return "#0000FF";
        case E_MI_SYS_BIND_TYPE_REALTIME:
            return "#800080";
        case E_MI_SYS_BIND_TYPE_HW_RING:
            return "#FF0000";
        default:
            MI_SYS_BUG(2473);
    }
    return NULL;
}
static void _MI_SYS_DEBUG_Dump_InferActions(struct seq_file *m, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 i;
    MI_SYS_ChnInferAction_Record_t *pstInferActionRec;
    MI_SYS_BUG_ON(2482, !pstChnPass);
    MI_SYS_BUG_ON(2483, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

    pstInferActionRec = &pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec;
    if (pstInferActionRec->u32CurInferRecordNum)
    {
        seq_printf(m, "\\n{main infer pulse index%d, ISRCnt%d[In%dms]}", pstInferActionRec->u32InferPulseIndex,
                   pstInferActionRec->u32ISRCnt, pstInferActionRec->u32TotalWorkingMs);

        for (i = 0; i < MI_SYS_INFER_ACTION_RECORD_NUM; i++)
        {
            seq_printf(m, "\\n[main](%d)%s[FN%04d]{%06dus}", pstInferActionRec->stActionRecords[i].u32InferSequenceNumber,
                       pstInferActionRec->stActionRecords[i].pstrActionName,
                       pstInferActionRec->stActionRecords[i].u32InferFrameNumber,
                       pstInferActionRec->stActionRecords[i].u32ContentPipeDelayInUS);
        }
    }

    pstInferActionRec = &pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec;
    if (pstInferActionRec->u32CurInferRecordNum)
    {
        seq_printf(m, "\\n{async infer pulse index%d}", pstInferActionRec->u32InferPulseIndex);

        for (i = 0; i < MI_SYS_INFER_ACTION_RECORD_NUM; i++)
        {
            seq_printf(m, "\\n[async](%d)%s[FN%04d]{%06dus}", pstInferActionRec->stActionRecords[i].u32InferSequenceNumber,
                       pstInferActionRec->stActionRecords[i].pstrActionName,
                       pstInferActionRec->stActionRecords[i].u32InferFrameNumber,
                       pstInferActionRec->stActionRecords[i].u32ContentPipeDelayInUS);
        }
    }
}

static void _MI_SYS_DEBUG_Dump_ChnPassPerfStatic(struct seq_file *m, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 i;

    MI_SYS_BUG_ON(2518, !pstChnPass);
    MI_SYS_BUG_ON(2519, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

    seq_printf(m, "\\nCrossCMDQ SyncReg0x%08x", pstChnPass->pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr);

    for (i = 0; i < MI_SYS_DEVOPS_MAX; i++)
    {
        if (pstChnPass->pstDevPass->stDevPassPerfStatics.u32LastUpdatedFPS[i])
        {
            seq_printf(m, "\\n[DEV]%s[AVG%dus,VAR%dus,MAX%dus,FPS%d]", _MI_SYS_IMPL_DEVPass_ActionName(i),
                       pstChnPass->pstDevPass->stDevPassPerfStatics.u32LastUpdatedAverage[i] / 1000,
                       pstChnPass->pstDevPass->stDevPassPerfStatics.u32LastUpdatedVariance[i] / 1000,
                       pstChnPass->pstDevPass->stDevPassPerfStatics.u32LastUpdatedMaxVal[i] / 1000,
                       pstChnPass->pstDevPass->stDevPassPerfStatics.u32LastUpdatedFPS[i]);
        }
    }

    for (i = MI_SYS_CHNOPS_PREPROCESS_INPUTTASK; i < MI_SYS_CHNOPS_MAX; i++)
    {
        if (pstChnPass->stChnPassPerfStatics.u32LastUpdatedFPS[i])
        {
            seq_printf(m, "\\n[CHN]%s[AVG%dus,VAR%dus,MAX%dus,FPS%d]", _MI_SYS_IMPL_ChnPass_ActionName(i),
                       pstChnPass->stChnPassPerfStatics.u32LastUpdatedAverage[i] / 1000,
                       pstChnPass->stChnPassPerfStatics.u32LastUpdatedVariance[i] / 1000,
                       pstChnPass->stChnPassPerfStatics.u32LastUpdatedMaxVal[i] / 1000,
                       pstChnPass->stChnPassPerfStatics.u32LastUpdatedFPS[i]);
        }
    }
}

static void _MI_SYS_IMPL_GeneralGraphPythonScript(struct seq_file *m, const char *outputfilename,
                                                  _MI_SYS_FillChnInfoCallBK callbkFunc)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_U32 i, j, k;
    struct CamOsListHead_t *pos;

    seq_printf(m, "\tfile_name = __file__\n");
    seq_printf(m, "\tbase_name = file_name[0:file_name.find('.')]\n");
    seq_printf(m, "\toutput_filename = base_name+\"_\"+\"%s\"\n", outputfilename);
    seq_printf(m, "\tpydot_graph = pydot.Dot(\"infer_graph\", graph_type='digraph', rankdir='LR')\n");
    seq_printf(m, "\tpydot_nodes = {}\n");

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2560, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            for (j = 0; j < pstModDev->u32DevChnNum; j++)
            {
                MI_SYS_ChnPass_t *pstChnPass = &pstModDev->astDevChn[j].astChnPass[i];
                const char *chnpass_name;

                if (!_MI_SYS_IMPL_IsChnPassUsed(pstChnPass))
                    continue;

                chnpass_name = _MI_SYS_DEBUG_GetChnPassName(pstChnPass);
                seq_printf(m, "\tpydot_nodes[\"%s\"] = pydot.Node(\"%s", chnpass_name, chnpass_name);
                callbkFunc(m, pstChnPass);
                seq_printf(m, "\", shape=%s, fillcolor='%s', style = 'filled')\n", _MI_SYS_DEBUG_GetChnPassStyle(pstChnPass),
                           _MI_SYS_DEBUG_GetChnPassFillColor(pstChnPass));
            }
        }
    }

    seq_printf(m, "\tfor node in pydot_nodes.values():\n");
    seq_printf(m, "\t\tpydot_graph.add_node(node)\n");

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(2591, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            for (j = 0; j < pstModDev->u32DevChnNum; j++)
            {
                MI_SYS_ChnPass_t *pstChnPass = &pstModDev->astDevChn[j].astChnPass[i];

                for (k = 0; k < pstChnPass->u32InputPortNum; k++)
                {
                    if (!_MI_SYS_IMPL_IsInputPortBinded(&pstChnPass->pstInputPorts[k]))
                        continue;

                    seq_printf(m, "\tpydot_graph.add_edge(pydot.Edge(pydot_nodes[\"%s\"],",
                               _MI_SYS_DEBUG_GetChnPassName(pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->pstChnPass));

                    seq_printf(m, " pydot_nodes[\"%s\"],label='%s RC-Src=%d/%d RC-Dst=%d/%d',color='%s'))\n",
                               _MI_SYS_DEBUG_GetChnPassName(pstChnPass),
                               _MI_SYS_DEBUG_GetBindLabel(pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->u32PortId, k,
                                                          pstChnPass->pstInputPorts[k].eBindType,
                                                          pstChnPass->pstInputPorts[k].stInferDAGInfo.eInferType),
                               pstChnPass->pstInputPorts[k].stSrcFrmrate.u32Num, pstChnPass->pstInputPorts[k].stSrcFrmrate.u32Den,
                               pstChnPass->pstInputPorts[k].stDstFrmrate.u32Num, pstChnPass->pstInputPorts[k].stDstFrmrate.u32Den,
                               _MI_SYS_DEBUG_GetBindColor(pstChnPass->pstInputPorts[k].eBindType,
                                                          pstChnPass->pstInputPorts[k].stInferDAGInfo.eInferType));
                }
            }
        }
    }

    seq_printf(m, "\n\n\text = output_filename[output_filename.rfind('.')+1:]\n");
    seq_printf(m, "\n\n\twith open(output_filename, 'wb') as fid:\n");
    seq_printf(m, "\t\tfid.write(pydot_graph.create(format=ext))\n\n");
}

int MI_SYS_IMPL_InitInferGraphProcShow(struct seq_file *m, void *v)
{
    seq_printf(m, "\"\"\"\n");
    seq_printf(m, "    Sigmastar mi_sys infergraph debug utility.\n");
    seq_printf(m, "    please run it on linux with python installed.\n");
    seq_printf(m, "    Please run 'sudo apt-get install python-pydot' to make sure python-pydot been installed at first.\n");

    seq_printf(m, "\"\"\"\n\n");
    seq_printf(m, "try:\n");
    seq_printf(m, "\t# Try to load pydotplus\n");
    seq_printf(m, "\timport pydotplus as pydot\n");
    seq_printf(m, "except ImportError:\n");
    seq_printf(m, "\timport pydot\n\n");
    seq_printf(m, "def main():\n");

    MI_SYS_InferGraph_WriteLock();
    MI_SYS_IMPL_InferGraphLockBindGraph();

    _MI_SYS_IMPL_GeneralGraphPythonScript(m, "mi_sys_infer_DAG.png", _MI_SYS_DEBUG_Dump_InferActions);
    _MI_SYS_IMPL_GeneralGraphPythonScript(m, "mi_sys_perf_static.png", _MI_SYS_DEBUG_Dump_ChnPassPerfStatic);

    seq_printf(m, "\nif __name__ == '__main__':\n");
    seq_printf(m, "\tmain()\n");

    MI_SYS_IMPL_InferGraphUnlockBindGraph();
    MI_SYS_InferGraph_WriteUnlock();

    return 0;
}
