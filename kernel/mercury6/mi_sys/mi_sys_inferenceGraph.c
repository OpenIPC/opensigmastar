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

inline void MI_SYS_InferGraph_ReadUnlock(void);
inline void MI_SYS_InferGraph_WriteUnlock(void);
static inline MI_BOOL _MI_SYS_IMPL_IsInputPortBinded(MI_SYS_InputPort_t *pstInputPort);
static inline MI_BOOL _MI_SYS_IMPL_IsChnPassUsed(MI_SYS_ChnPass_t *pstChnPass);
static MI_S32 _MI_SYS_IMPL_OutputGraphIterator(MI_SYS_ChnPass_t *pstChnPass, ProcBindFunc procBindFunc, void *private_data, MI_BOOL bNOLock);
static inline void MI_SYS_Dequeue_ChnPassDescentTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass);
static inline void MI_SYS_IMPL_KickoffDescentChnPassDequeuedOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32ChannelId);
void MI_SYS_InferGraph_DeInitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort);
static void _MI_SYS_Determine_InferenceRootPassWorker(void *pstWork);
static inline MI_BOOL _MI_SYS_IMPL_IsDescendantOf_NoBindLock(MI_SYS_InputPort_t *psCurInputPort, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bCoherenceCheck);

CamOsCondition_t g_miSysRwLockWaitqueue;
CamOsSpinlock_t g_miSysRwSpinlock;
CamOsWorkQueue g_miSysWorkQueue;

static MI_S32 g_s32InferGraphRWCount;

void MI_SYS_InferGraph_ReadLock(void)
{
    int loopCnt = 0;

    while (1)
    {
        CamOsSpinLock(&g_miSysRwSpinlock);
        if (g_s32InferGraphRWCount >= 0)
        {
            g_s32InferGraphRWCount++;
            CamOsSpinUnlock(&g_miSysRwSpinlock);
            break;
        }
        CamOsSpinUnlock(&g_miSysRwSpinlock);

        CamOsConditionTimedWait(&g_miSysRwLockWaitqueue, g_s32InferGraphRWCount >= 0, 10);






















        if (++loopCnt > 1000)
        {
            DBG_WRN(__LINE__, "MI_SYS_InferGraph_ReadLock loop more than 1000 times, maybe deadlock occurs...[rwcnt%d]\n",
                    g_s32InferGraphRWCount);
            CamOsCallStack();
            loopCnt = 0;
        }
    }
}
inline void MI_SYS_InferGraph_ReadUnlock(void)
{
    CamOsSpinLock(&g_miSysRwSpinlock);
    MI_SYS_BUG_ON(__LINE__, g_s32InferGraphRWCount <= 0);
    g_s32InferGraphRWCount--;
    if (g_s32InferGraphRWCount == 0)
    {
        CamOsConditionWakeUpAll(&g_miSysRwLockWaitqueue);
    }
    CamOsSpinUnlock(&g_miSysRwSpinlock);
}

void MI_SYS_InferGraph_WriteLock(void)
{
    int loopCnt = 0;

    while (1)
    {
        CamOsSpinLock(&g_miSysRwSpinlock);
        if (g_s32InferGraphRWCount == 0)
        {
            g_s32InferGraphRWCount = -1;
            CamOsSpinUnlock(&g_miSysRwSpinlock);
            break;
        }
        CamOsSpinUnlock(&g_miSysRwSpinlock);

        CamOsConditionTimedWait(&g_miSysRwLockWaitqueue, g_s32InferGraphRWCount == 0, 10);
        if (++loopCnt > 1000)
        {
            DBG_WRN(__LINE__, "MI_SYS_InferGraph_WriteLock loop more than 1000 times, maybe deadlock occurs...[rwcnt%d]\n",
                    g_s32InferGraphRWCount);
            CamOsCallStack();
            loopCnt = 0;
        }
    }
}
inline void MI_SYS_InferGraph_WriteUnlock(void)
{
    CamOsSpinLock(&g_miSysRwSpinlock);
    MI_SYS_BUG_ON(__LINE__, g_s32InferGraphRWCount != -1);
    g_s32InferGraphRWCount = 0;
    CamOsConditionWakeUpAll(&g_miSysRwLockWaitqueue);
    CamOsSpinUnlock(&g_miSysRwSpinlock);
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
    MI_SYS_BUG_ON(__LINE__, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (pstInputPort->pstBindPeerOutputPort)
        return TRUE;

    return FALSE;
}

static inline MI_BOOL _MI_SYS_IMPL_IsChnPassUsed(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 k;


    MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

    if (CamOsAtomicRead(&pstChnPass->atomDoDirectCnt) > 0)
        return TRUE;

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
        MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        if (_MI_SYS_IMPL_IsChnPassUsed(pstChnPass))
            return TRUE;
    }

    return FALSE;
}

static inline MI_BOOL _MI_SYS_IMPL_OutputPortBeCapableOfRescursiveFireNext(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstDevPass = pstOutputPort->pstDevPass;

    if (_MI_SYS_IMPL_RejectCmdq(pstDevPass))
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











    MI_SYS_BUG_ON(__LINE__, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                  || !pstChnPass->pstDevChn || pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                  || !pstChnPass->pstDevChn->pstModDev
                  || pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstModDev = pstChnPass->pstDevChn->pstModDev;

    s32ChannelId = pstChnPass->pstDevChn - pstModDev->astDevChn;
    s32PassId = pstChnPass - pstChnPass->pstDevChn->astChnPass;
    MI_SYS_BUG_ON(__LINE__, s32ChannelId != pstChnPass->pstDevChn->u32ChannelId || s32ChannelId < 0
                  || s32ChannelId >= pstModDev->u32DevChnNum || s32PassId < 0
                  || s32PassId >= pstModDev->u32DevPassNum || s32PassId != pstChnPass->s32PassId);

    for (i = 0; i < pstChnPass->u32OutputPortNum; i++)
    {
        MI_SYS_OutputPort_t *pstCurOutputPort = &pstChnPass->pstOutputPorts[i];
        MI_SYS_InputPort_t *pstNextInputPort;
        struct CamOsListHead_t *pos, *n;
        MI_SYS_BUG_ON(__LINE__, pstCurOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__ || pstCurOutputPort->u32PortId != i
                      || pstCurOutputPort->pstChnPass != pstChnPass);

        if (!bNOLock)
        {
            CamOsTsemDown(&pstCurOutputPort->stBindedInputListSemlock);
        }

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCurOutputPort->stBindPeerInputPortList)
        {
            pstNextInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            if (!pstNextInputPort->pstBindPeerOutputPort)
            {
                DBG_ERR(__LINE__, "%p, %p\n", pstNextInputPort->pstBindPeerOutputPort, pstCurOutputPort);
                DBG_ERR(__LINE__, "%p, %x, %p\n", pstNextInputPort->pstChnPass, pstNextInputPort->pstChnPass->u32MagicNumber,
                        pstNextInputPort->pstChnPass->pstDevChn);
                DBG_ERR(__LINE__, "%d, %d\n", pstNextInputPort->u32PortId,
                        (pstNextInputPort - pstNextInputPort->pstChnPass->pstInputPorts));
                DBG_ERR(__LINE__, "output: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                        pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstCurOutputPort->pstChnPass->s32PassId,
                        pstCurOutputPort->u32PortId);
                DBG_ERR(__LINE__, "input: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                        pstNextInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstNextInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstNextInputPort->pstChnPass->pstDevChn->u32ChannelId, pstNextInputPort->pstChnPass->s32PassId,
                        pstNextInputPort->u32PortId);
                continue;
            }
            MI_SYS_BUG_ON(__LINE__, pstNextInputPort->pstBindPeerOutputPort != pstCurOutputPort);
            MI_SYS_BUG_ON(__LINE__, pstNextInputPort->pstChnPass == NULL
                          || pstNextInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                          || pstNextInputPort->pstChnPass->pstDevChn == NULL);
            MI_SYS_BUG_ON(__LINE__, pstNextInputPort->u32PortId != (pstNextInputPort - pstNextInputPort->pstChnPass->pstInputPorts));


            DBG_INFO(__LINE__, "output: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                     pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                     pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                     pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstCurOutputPort->pstChnPass->s32PassId,
                     pstCurOutputPort->u32PortId);
            DBG_INFO(__LINE__, "input: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                     pstNextInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                     pstNextInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                     pstNextInputPort->pstChnPass->pstDevChn->u32ChannelId, pstNextInputPort->pstChnPass->s32PassId,
                     pstNextInputPort->u32PortId);


            if (s32PassId == pstModDev->u32DevPassNum - 1)
            {
                MI_SYS_BUG_ON(__LINE__, pstNextInputPort->pstChnPass->pstDevChn == pstCurOutputPort->pstChnPass->pstDevChn);
                ret = procBindFunc(pstCurOutputPort, pstNextInputPort, private_data, FALSE);
            }
            else
            {
                ret = procBindFunc(pstCurOutputPort, pstNextInputPort, private_data, TRUE);
            }


            if (ret != MI_SUCCESS)
            {
                DBG_INFO(__LINE__, "ret[0x%x]\n", ret);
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

    MI_SYS_Dequeue_ChnPassDescentTasks(pstRTInfo, psNextInputPort->pstChnPass);

    return MI_SUCCESS;
}

static inline void MI_SYS_Dequeue_ChnPassDescentTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{










    MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_IMPL_DequeueInputOutputTasks(pstRTInfo, pstChnPass->pstDevPass);
    _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_DequeueChnPass_NextInput_ProcFunc, pstRTInfo, FALSE);
}

static inline MI_S32 _MI_SYS_IMPL_KickoffDescentChnPass_OutputTasks_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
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

    MI_SYS_IMPL_KickoffDescentChnPassDequeuedOutputTasks(pstRTInfo, psNextInputPort->pstChnPass, -1);

    return MI_SUCCESS;
}

static inline void MI_SYS_IMPL_KickoffDescentChnPassDequeuedOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                                        MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32ChannelId)
{







    MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_IMPL_FinishOutputTasks(pstRTInfo, pstChnPass->pstDevPass, u32ChannelId);
    _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_KickoffDescentChnPass_OutputTasks_ProcFunc, pstRTInfo, FALSE);
}

void MI_SYS_ProcessChnPassInqueueTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_Dequeue_ChnPassDescentTasks(pstRTInfo, pstChnPass);
    MI_SYS_IMPL_KickoffDescentChnPassDequeuedOutputTasks(pstRTInfo, pstChnPass, -1);
}

static inline MI_S32 _MI_SYS_IMPL_OutputTaskDispatch_Func(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                         MI_SYS_InputPort_t *pstNextInputPort, void *private_data,
                                                         MI_BOOL bInnerBind)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;
    MI_SYS_BufInfo_t *pstBufInfo;




    pstBufInfo = pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId];
    if (!pstBufInfo)
    {
        DBG_INFO(__LINE__, "buffer is empty\n");
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (!pstNextInputPort->bBindValid)
    {
        DBG_INFO(__LINE__, "Drop input buffer since the current bind relationship is under disconnecting state.\n");
        return MI_SUCCESS;
    }

    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_BufRef_t, bufinfo);
    if (pstBufRef && MI_SYS_IMPL_RcAcceptBufDispatch(pstNextInputPort))
    {
        mi_sys_DevPassRTInfo_t *pstRTInfo = pstInferenceInfo->pstRTInfo;
        MI_SYS_BUG_ON(__LINE__, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);
        if (pstNextInputPort->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
        {
            MI_SYS_BUG_ON(__LINE__, !pstBufRef->pstBufAllocation);
            MI_SYS_BUG_ON(__LINE__, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) < 1);
        }

        MI_SYS_IMPL_EnqueueBufToInputPort(pstRTInfo, pstBufRef, pstNextInputPort, pstCurOutputPort, FALSE);
        MI_SYS_IMPL_CalcInputPortFrameRate(pstNextInputPort, E_MI_SYS_FRC_OBTAIN);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnsureInputPortFifoEmpty(MI_SYS_DevPass_t *pstDevPass, MI_SYS_InputPort_t *psNextInputPort,
                                            MI_BOOL bReadLock)
{
    MI_U32 u32StartJiffies = CamOsGetJiffies();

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

















        if (CamOsJiffiesDiff(u32StartJiffies, CamOsGetJiffies()) >= CamOsGetHz())
        {
            DBG_ERR(__LINE__, "Next input(mod%d, dev%d, pass%d, chn%d, port%d, reject_cmdq%d, fifo_cnt:%d %d %d %d %d) no response in 1000ms!\n",
                    psNextInputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                    psNextInputPort->pstDevPass->pstModDev->u32DevId, psNextInputPort->pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    _MI_SYS_IMPL_RejectCmdq(psNextInputPort->pstDevPass),
                    MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(psNextInputPort),
                    MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(psNextInputPort),
                    MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(psNextInputPort),
                    MI_SYS_IMPL_GetWorkingInputTaskCnt(psNextInputPort),
                    MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(psNextInputPort));
            u32StartJiffies = CamOsGetJiffies();
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_RealtimeBind_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                       MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                       MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;


    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u32PortId])
    {
        MI_SYS_BUG_ON(__LINE__, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                          .pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstDevPass = psNextInputPort->pstDevPass;
    if (bInternalBusExchgmode(psNextInputPort->eBindType)
        && psNextInputPort->stInferDAGInfo.eInferType != INFER_NONE)
    {
        _MI_SYS_IMPL_OutputTaskDispatch_Func(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);








        if (psNextInputPort->stInferDAGInfo.eInferType == INFER_SYNC)
        {
            MI_SYS_BUG_ON(__LINE__, pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);
            MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                            psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
        }
        else if (psNextInputPort->stInferDAGInfo.eInferType == INFER_ASYNC)
        {
            MI_SYS_IMPL_EnsureInputPortFifoEmpty(pstDevPass, psNextInputPort, TRUE);
        }
        else
        {

            MI_SYS_BUG(__LINE__);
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
        MI_SYS_BUG_ON(__LINE__, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                          .pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);
        if (psNextInputPort->stInferDAGInfo.eInferType == INFER_HWRING)
        {
            pstDevPass = psNextInputPort->pstDevPass;

            MI_SYS_BUG_ON(__LINE__, !(bLowLatencyKickOff(psNextInputPort->eBindType) && !bInternalBusExchgmode(psNextInputPort->eBindType)));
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
        MI_SYS_BUG_ON(__LINE__, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                          .pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);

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

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[pstCurOutputPort->u32PortId])
    {
        return MI_SUCCESS;
    }

    if (!bLowLatencyKickOff(psNextInputPort->eBindType))
    {
        if (psNextInputPort->stInferDAGInfo.eInferType == INFER_NONE)
        {
            return MI_SUCCESS;
        }

        _MI_SYS_IMPL_OutputTaskDispatch_Func(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);

        pstDevPass = psNextInputPort->pstDevPass;



        MI_SYS_BUG_ON(__LINE__, psNextInputPort->stInferDAGInfo.eInferType == INFER_HWRING);
        if (psNextInputPort->stInferDAGInfo.eInferType == INFER_SYNC)
        {

            MI_SYS_BUG_ON(__LINE__, pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);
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
                psInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;
                psInputPort->u32DropCnt++;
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
                psInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;
                psInputPort->u32DropCnt++;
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
                psInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;
                psInputPort->u32DropCnt++;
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
























    MI_SYS_BUG_ON(__LINE__, pstInternalOutputTask->pstChnPass->s32PassId >= pstDev->u32DevPassNum);
    MI_SYS_BUG_ON(__LINE__, pstInternalOutputTask->stOutputTaskInfo.u32ChnId >= pstDev->u32DevChnNum);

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

    MI_SYS_BUG_ON(__LINE__, CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt));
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
void MI_SYS_InferGraph_RecAction(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass, const char *pstrActionName,
                                 MI_U32 u32InferFrameNumber, MI_U32 u32PipelinelatencyInUS)
{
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
            CamOsJiffiesToMs(CamOsGetJiffies() - pstChnPass->pstDevPass->u32WorkerThreadStartJiffies);
    }
    MI_SYS_BUG_ON(__LINE__, !pstrActionName);
    if (pstInferActionRec->u32CurInferRecordNum >= MI_SYS_INFER_ACTION_RECORD_NUM)
    {
        DBG_ERR(__LINE__, " [%s]u32CurInferRecordNum %d is larger than maximum count%d for  chn%d pass%d\n", pstRTInfo->comm_name,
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


    DBG_INFO(__LINE__, "[%s],u32InferPulseIndex[%u] u32CurInferRecordNum[%u] u32InferSequenceNumber[%u] pstrActionName[%s]\n",
             pstRTInfo->comm_name, pstInferActionRec->u32InferPulseIndex, pstInferActionRec->u32CurInferRecordNum,
             pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32InferSequenceNumber,
             pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].pstrActionName);

    pstInferActionRec->u32CurInferRecordNum =
        (pstInferActionRec->u32CurInferRecordNum + 1) % MI_SYS_INFER_ACTION_RECORD_NUM;
}

static MI_BOOL g_bNeedReInferenceDag;

void MI_SYS_InferGraph_OnBind(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstDevPass;





    MI_SYS_BUG_ON(__LINE__, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                  || !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                  || !pstInputPort->pstChnPass->pstDevChn
                  || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                  || !pstInputPort->pstChnPass->pstDevChn->pstModDev
                  || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = pstInputPort->pstDevPass;
    if (CamOsAtomicIncReturn(&pstDevPass->stInferDAGInfo.bindCnt) == 1)
    {
        pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
    }

    pstInputPort->stInferDAGInfo.eInferType = INFER_NONE;

    pstInputPort->pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32CurInferRecordNum = 0;
    pstInputPort->pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32CurInferRecordNum = 0;
    pstOutputPort->pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32CurInferRecordNum = 0;
    pstOutputPort->pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32CurInferRecordNum = 0;

    g_bNeedReInferenceDag = TRUE;

    CamOsWorkQueueAdd(g_miSysWorkQueue, _MI_SYS_Determine_InferenceRootPassWorker, NULL, 0);
}

void MI_SYS_InferGraph_OnUnBind(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32 s32BindCnt;


    MI_SYS_BUG_ON(__LINE__, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                  || !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                  || !pstInputPort->pstChnPass->pstDevChn
                  || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                  || !pstInputPort->pstChnPass->pstDevChn->pstModDev
                  || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);



    pstDevPass = pstInputPort->pstDevPass;
    s32BindCnt = CamOsAtomicDecReturn(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(__LINE__, s32BindCnt < 0);

    g_bNeedReInferenceDag = TRUE;

    CamOsWorkQueueAdd(g_miSysWorkQueue, _MI_SYS_Determine_InferenceRootPassWorker, NULL, 0);
}

void MI_SYS_InferGraph_OnUsrFifoDepthChanged(MI_SYS_OutputPort_t *pstOutputPort)
{
    g_bNeedReInferenceDag = TRUE;

    CamOsWorkQueueAdd(g_miSysWorkQueue, _MI_SYS_Determine_InferenceRootPassWorker, NULL, 0);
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



















    MI_SYS_BUG_ON(__LINE__, pstDevPassToRemove == pstTrackInfo->pstCurRootDevPass);






    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__ || !pstChnPass->pstDevPass
                      || pstChnPass->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__
                      || pstChnPass->pstDevPass->s32PassId != pstChnPass->s32PassId
                      || pstChnPass->pstDevChn->pstModDev != pstChnPass->pstDevPass->pstModDev);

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








            MI_SYS_BUG_ON(__LINE__, pstChnPass->stInferDAGInfo.u32Phase != REMOVE_SUBTREE_PHASE_INIT
                          && pstChnPass->stInferDAGInfo.u32Phase != REMOVE_SUBTREE_PHASE_MARKING);

            if (pstChnPass->stInferDAGInfo.u32Phase == REMOVE_SUBTREE_PHASE_MARKING)
                continue;




            MI_SYS_BUG_ON(__LINE__, pstChnPass->u32InputPortNum != 1);

            pstCurInputPort = &pstChnPass->pstInputPorts[0];
            MI_SYS_BUG_ON(__LINE__, pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

            pstParentOutputPort = pstCurInputPort->pstBindPeerOutputPort;

            MI_SYS_BUG_ON(__LINE__, !pstParentOutputPort || pstParentOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(__LINE__, pstParentOutputPort->pstChnPass->stInferDAGInfo.u32Phase != REMOVE_SUBTREE_PHASE_INIT
                          && pstParentOutputPort->pstChnPass->stInferDAGInfo.u32Phase != REMOVE_SUBTREE_PHASE_MARKING);

            MI_SYS_BUG_ON(__LINE__, pstCurInputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx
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
            MI_SYS_BUG_ON(__LINE__, pstChnPass->stInferDAGInfo.u32Phase != REMOVE_SUBTREE_PHASE_INIT);
        }
        else
        {
            MI_SYS_BUG_ON(__LINE__, pstChnPass->u32InputPortNum != 1);
            MI_SYS_BUG_ON(__LINE__, pstChnPass->stInferDAGInfo.u32RootChnIdx
                          != pstChnPass->pstInputPorts[0].pstBindPeerOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

            if (pstChnPass->stInferDAGInfo.u32Phase == REMOVE_SUBTREE_PHASE_MARKING)
                CAM_OS_LIST_DEL(&pstChnPass->stInferDAGInfo.track_listhead);
        }
    }
}

static inline MI_BOOL _MI_SYS_IMPL_CapableOfBeRootDev(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 i, j;





    MI_SYS_BUG_ON(__LINE__, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(__LINE__, pstDevPass->stInferDAGInfo.bTmpRenderRootFlag);

    for (i = 0; i < pstDevPass->pstModDev->u32DevChnNum; i++)
    {
        MI_SYS_ChnPass_t *pstChnPass = &pstDevPass->pstModDev->astDevChn[i].astChnPass[pstDevPass->s32PassId];

        for (j = 0; j < pstChnPass->u32InputPortNum; j++)
        {
            if (_MI_SYS_IMPL_IsInputPortBinded(&pstChnPass->pstInputPorts[j])
                && pstChnPass->pstInputPorts[j].eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                DBG_INFO(__LINE__, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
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

    MI_SYS_BUG_ON(__LINE__, pstDevPass->stInferDAGInfo.bTmpRenderRootFlag);
    MI_SYS_BUG_ON(__LINE__, _MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_of_pending_root_devpass)
                  || _MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_of_processed_root_devpass));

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
                DBG_INFO(__LINE__, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                         pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, pstChnPass->pstInputPorts[j].eBindType);
            }
        }
    }
}

static inline MI_BOOL _MI_SYS_IMPL_IsDescendantOf_NoBindLock(MI_SYS_InputPort_t *psCurInputPort, MI_SYS_DevPass_t *pstDevPass,
                                                            MI_BOOL bCoherenceCheck)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ChnPass_t *pstAncestorChnPass;
    MI_SYS_DevPass_t *pstAncestorDevPass;
    MI_U32 searchDepth = 0;







    MI_SYS_BUG_ON(__LINE__, psCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    while (_MI_SYS_IMPL_IsInputPortBinded(psCurInputPort))
    {
        pstOutputPort = psCurInputPort->pstBindPeerOutputPort;
        MI_SYS_BUG_ON(__LINE__, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        pstAncestorDevPass = pstOutputPort->pstDevPass;

        MI_SYS_BUG_ON(__LINE__, bCoherenceCheck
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












        MI_SYS_BUG_ON(__LINE__, pstAncestorDevPass->u32InputPortNum != 1);

        pstAncestorChnPass = pstOutputPort->pstChnPass;
        psCurInputPort = &pstAncestorChnPass->pstInputPorts[0];
        MI_SYS_BUG_ON(__LINE__, psCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

        if (++searchDepth > 100)
        {
            DBG_ERR(__LINE__, "  Dead Loop find in render Graph(currently searched more than 100 steps)!!!!\n");
            MI_SYS_BUG(__LINE__);
        }
    }


    if (bCoherenceCheck)
    {
        MI_SYS_BUG(__LINE__);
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

    MI_SYS_BUG_ON(__LINE__, !psNextInputPort || psNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass || psNextInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass->pstDevChn
                  || psNextInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass->pstDevChn->pstModDev
                  || psNextInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = psNextInputPort->pstDevPass;


    s32BindCnt = CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(__LINE__, s32BindCnt < 1);



    if (!pstDevPass->bThreadExist || pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
    {
        DBG_INFO(__LINE__, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, psNextInputPort->eBindType);
        return MI_SUCCESS;
    }

    pstPreOutputDevPass = pstCurOutputPort->pstDevPass;

    if (!pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
    {
        if (!_MI_SYS_IMPL_OutputPortBeCapableOfRescursiveFireNext(pstCurOutputPort)
            || !_MI_SYS_IMPL_InputPortBeCapableOfAcceptRescursiveFire(psNextInputPort))
        {
            DBG_ERR(__LINE__, "    Pre output port(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstPreOutputDevPass->pstModDev->eModuleId, pstPreOutputDevPass->pstModDev->u32DevId,
                    pstPreOutputDevPass->s32PassId, pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                    pstCurOutputPort->u32PortId, _MI_SYS_IMPL_RejectCmdq(pstPreOutputDevPass));
            DBG_ERR(__LINE__, "        Next input port(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    _MI_SYS_IMPL_RejectCmdq(pstDevPass));

            MI_SYS_BUG(__LINE__);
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
        MI_SYS_BUG(__LINE__);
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













    MI_SYS_BUG_ON(__LINE__, pstRootDevPass->stInferDAGInfo.bTmpRenderRootFlag != TRUE);
    MI_SYS_BUG_ON(__LINE__, !CAM_OS_LIST_EMPTY(&pstTrackInfo->list_pending_inference_chnpass));
    MI_SYS_BUG_ON(__LINE__, !CAM_OS_LIST_EMPTY(&pstTrackInfo->list_new_candidate_chnpass));
    CAM_OS_INIT_LIST_HEAD(&processedList);

    for (i = 0; i < pstRootDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstRootDev->astDevChn[i].astChnPass[pstRootDevPass->s32PassId];





        MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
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
            MI_SYS_BUG_ON(__LINE__, !_MI_SYS_IMPL_POS_IN_LIST(&pstChnPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_pending_inference_chnpass));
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
                MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass != pstRootDevPass);
                continue;
            }
            MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt > CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt));

            if (pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt
                == CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt))
                continue;


            MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass->u32InputPortNum != 1 || !pstChnPass->pstInputPorts[0].pstBindPeerOutputPort);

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
            MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass != pstRootDevPass);
            continue;
        }


        if (pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt
            != CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt))
        {
            DBG_ERR(__LINE__, "        pstChnPass(mod%d, dev%d, pass%d,reject_cmdq%d , channelId%d) bindcnt%d, infercnt%d Should Already Been removed before!!!\n",
                    pstChnPass->pstDevPass->pstModDev->eModuleId, pstChnPass->pstDevPass->pstModDev->u32DevId,
                    pstChnPass->pstDevPass->s32PassId, _MI_SYS_IMPL_RejectCmdq(pstChnPass->pstDevPass),
                    pstChnPass->pstDevChn->u32ChannelId, CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt),
                    pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt);



            MI_SYS_BUG(__LINE__);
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







            MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass != pstRootDevPass);
            continue;
        }

        MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt != CamOsAtomicRead(&pstChnPass->pstDevPass->stInferDAGInfo.bindCnt));
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        if (pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase == 0)
        {
            MI_SYS_ModDev_t *pstCurDev = pstChnPass->pstDevPass->pstModDev;

            pstChnPass->pstDevPass->stInferDAGInfo.u32InferencePhase = 1;

            if (pstChnPass->pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
            {
                MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass != pstRootDevPass);
                continue;
            }
            MI_SYS_BUG_ON(__LINE__, pstChnPass->u32InputPortNum != 1);

            for (i = 1; i < pstCurDev->u32DevChnNum; i++)
            {
                MI_U32 j;
                MI_SYS_ChnPass_t *pstPassI = &pstCurDev->astDevChn[i].astChnPass[pstChnPass->s32PassId];

                if (!_MI_SYS_IMPL_IsInputPortBinded(&pstPassI->pstInputPorts[0]))
                    continue;









                MI_SYS_BUG_ON(__LINE__, pstPassI->pstInputPorts[0].pstBindPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

                MI_SYS_BUG_ON(__LINE__, pstPassI->stInferDAGInfo.u32RootChnIdx >= pstRootDev->u32DevChnNum);
                MI_SYS_BUG_ON(__LINE__, pstPassI->stInferDAGInfo.u32RootChnIdx != pstPassI->pstInputPorts[0].pstBindPeerOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

                for (j = 0; j < i; j++)
                {
                    MI_SYS_ChnPass_t *pstPassJ = &pstCurDev->astDevChn[j].astChnPass[pstChnPass->s32PassId];

                    if (!_MI_SYS_IMPL_IsInputPortBinded(&pstPassJ->pstInputPorts[0]))
                        continue;


                    MI_SYS_BUG_ON(__LINE__, pstPassJ->pstInputPorts[0].pstBindPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

                    MI_SYS_BUG_ON(__LINE__, pstPassJ->stInferDAGInfo.u32RootChnIdx >= pstRootDev->u32DevChnNum);
                    MI_SYS_BUG_ON(__LINE__, pstPassJ->stInferDAGInfo.u32RootChnIdx != pstPassJ->pstInputPorts[0].pstBindPeerOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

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
            MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass != pstRootDevPass);
            continue;
        }

        MI_SYS_BUG_ON(__LINE__, !_MI_SYS_IMPL_IsDescendantOf_NoBindLock(&pstChnPass->pstInputPorts[0], pstRootDevPass, TRUE));
    }



    for (i = 0; i < pstRootDev->u32DevChnNum; i++)
    {
        pstChnPass = &pstRootDev->astDevChn[i].astChnPass[pstRootDevPass->s32PassId];
        if (_MI_SYS_IMPL_IsChnPassUsed(pstChnPass))
        {
            MI_SYS_BUG_ON(__LINE__, !_MI_SYS_IMPL_POS_IN_LIST(&pstChnPass->stInferDAGInfo.track_listhead, &pstTrackInfo->list_pending_inference_chnpass));
        }
    }
}

static MI_S32 _MI_SYS_IMPL_InferSelfBarrier_ProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort, MI_SYS_InputPort_t *psNextInputPort,
                                                     void *private_data, MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *pstDevPass, *pstPreOutputDevPass;
    MI_S32 s32BindCnt;
    MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo = (MI_SYS_DAG_Infer_TrackInfo_t *)private_data;






    MI_SYS_BUG_ON(__LINE__, !psNextInputPort || psNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass || psNextInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass->pstDevChn
                  || psNextInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass->pstDevChn->pstModDev
                  || psNextInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = psNextInputPort->pstDevPass;
    pstPreOutputDevPass = pstCurOutputPort->pstDevPass;


    s32BindCnt = CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(__LINE__, s32BindCnt < 1);



    if (!pstDevPass->bThreadExist || pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
    {
        DBG_INFO(__LINE__, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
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
            DBG_ERR(__LINE__, "    Pre output port(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstPreOutputDevPass->pstModDev->eModuleId, pstPreOutputDevPass->pstModDev->u32DevId,
                    pstPreOutputDevPass->s32PassId, pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                    pstCurOutputPort->u32PortId, _MI_SYS_IMPL_RejectCmdq(pstPreOutputDevPass));
            DBG_ERR(__LINE__, "        Next input port(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    _MI_SYS_IMPL_RejectCmdq(pstDevPass));

            MI_SYS_BUG(__LINE__);
        }
    }

    psNextInputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx =
        pstCurOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx;




    if (_MI_SYS_IMPL_IsDescendantOf_NoBindLock(psNextInputPort, pstDevPass, TRUE))
    {
        MI_SYS_BUG(__LINE__);
    }

    CAM_OS_LIST_ADD_TAIL(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                         &pstTrackInfo->list_new_candidate_chnpass);

    return MI_SUCCESS;
}

static inline void _MI_SYS_Deliate_InferenceTree_Select_One_SelfBarrierPass(MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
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
        MI_SYS_BUG_ON(__LINE__, pstChnPass->stInferDAGInfo.u32RootChnIdx != pstChnPass->pstInputPorts[0].pstBindPeerOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_new_candidate_chnpass, stInferDAGInfo.track_listhead)
    {
        pstChnPass->pstDevPass->stInferDAGInfo.s32InferencedCnt++;
        switch (pstChnPass->pstInputPorts[0].eBindType)
        {
            case E_MI_SYS_BIND_TYPE_FRAME_BASE:
                pstChnPass->pstDevPass->stInferDAGInfo.s32InferenceScore += 1;
                break;
            case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
                pstChnPass->pstDevPass->stInferDAGInfo.s32InferenceScore += 2; break;
            case E_MI_SYS_BIND_TYPE_HW_RING:
                pstChnPass->pstDevPass->stInferDAGInfo.s32InferenceScore += HW_RING_SCORE_BASE;
                MI_SYS_BUG_ON(__LINE__, !pstChnPass->pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput);
                break;
            case E_MI_SYS_BIND_TYPE_REALTIME:

                DBG_INFO(__LINE__, "Is fatal error to find E_MI_SYS_BIND_TYPE_REALTIME bind here.\n Since E_MI_SYS_BIND_TYPE_REALTIME should alreay been added by MI_SYS_Deliate_Infer_OneBind_Descendants().");
                pstChnPass->pstDevPass->stInferDAGInfo.s32InferenceScore += 1000;
                break;
            default:




                MI_SYS_BUG(__LINE__);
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
            for (j = 0; j < i; j++)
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
            DBG_ERR(__LINE__, "MutiRender not found for non-self_barrier Node, which should already be added to list_pending_inference_chnpass in _MI_SYS_IMPL_InferOneBindDevPass_ProcFunc\n");


            MI_SYS_BUG(__LINE__);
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








        MI_SYS_BUG_ON(__LINE__, pstScoreMostDevPass->stInferDAGInfo.s32InferenceScore < HW_RING_SCORE_BASE);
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
        MI_SYS_BUG_ON(__LINE__, pstDevPass->stInferDAGInfo.u32InferencePhase != 1 && pstDevPass->stInferDAGInfo.u32InferencePhase != 2);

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

static inline MI_BOOL _MI_SYS_IsDescentOfDelayInferNode(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_InputPort_t *pstInputport;




















    MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(__LINE__, pstChnPass->u32InputPortNum != 1);
    pstInputport = &pstChnPass->pstInputPorts[0];

    while (_MI_SYS_IMPL_IsInputPortBinded(pstInputport))
    {
        MI_SYS_DevPass_t *pstPreOutputDevPass;
        MI_SYS_OutputPort_t *pstOutputPort = pstInputport->pstBindPeerOutputPort;


        MI_SYS_BUG_ON(__LINE__, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        pstPreOutputDevPass = pstOutputPort->pstDevPass;
        if (pstPreOutputDevPass->stInferDAGInfo.bTmpDelayInferenceNode)
        {
            return TRUE;
        }
        if (pstPreOutputDevPass->stInferDAGInfo.bTmpRenderRootFlag)
        {
            DBG_INFO(__LINE__, "NO Delay InferenceNode Ancestor Found\n");
            return FALSE;
        }



        MI_SYS_BUG_ON(__LINE__, pstPreOutputDevPass->u32InputPortNum != 1);

        MI_SYS_BUG_ON(__LINE__, pstInputport->pstChnPass->stInferDAGInfo.u32RootChnIdx != pstOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx);

        pstInputport = &pstOutputPort->pstChnPass->pstInputPorts[0];


        MI_SYS_BUG_ON(__LINE__, pstInputport->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(__LINE__, pstInputport->eBindType != E_MI_SYS_BIND_TYPE_REALTIME);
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

    MI_SYS_BUG_ON(__LINE__, !psNextInputPort || psNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass || psNextInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass->pstDevChn
                  || psNextInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass->pstDevChn->pstModDev
                  || psNextInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = psNextInputPort->pstDevPass;


    s32BindCnt = CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(__LINE__, s32BindCnt < 1);

    if (_MI_SYS_IMPL_POS_IN_LIST(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                                 &pstTrackInfo->list_pending_inference_chnpass))
    {
        return MI_SUCCESS;
    }




    if (!pstDevPass->bThreadExist || pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
    {
        DBG_INFO(__LINE__, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
                 pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, psNextInputPort->eBindType);
        return MI_SUCCESS;
    }
    pstPreOutputDevPass = pstCurOutputPort->pstDevPass;
    if (psNextInputPort->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
    {
        return MI_SUCCESS;
    }
    MI_SYS_BUG_ON(__LINE__, pstDevPass->u32InputPortNum != 1);
    CAM_OS_LIST_ADD_TAIL(&psNextInputPort->pstChnPass->stInferDAGInfo.track_listhead,
                         &pstTrackInfo->list_new_candidate_chnpass);

    psNextInputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx =
        pstCurOutputPort->pstChnPass->stInferDAGInfo.u32RootChnIdx;











    MI_SYS_BUG_ON(__LINE__, pstPreOutputDevPass->stInferDAGInfo.bTmpDelayInferenceNode || !_MI_SYS_IsDescentOfDelayInferNode(pstCurOutputPort->pstChnPass));

    return MI_SUCCESS;
}

static inline void _MI_SYS_Deliate_InferenceTree_ForceAddRealtimeBinds(MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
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
















    MI_SYS_BUG_ON(__LINE__, !psNextInputPort || psNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass || psNextInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass->pstDevChn
                  || psNextInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                  || !psNextInputPort->pstChnPass->pstDevChn->pstModDev
                  || psNextInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = psNextInputPort->pstDevPass;


    s32BindCnt = CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt);
    if (s32BindCnt < 1)
    {
        DBG_ERR(__LINE__, "      Abnormal Bind Cnt(%d) from(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n           to(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                s32BindCnt, pstCurOutputPort->pstDevPass->pstModDev->eModuleId,
                pstCurOutputPort->pstDevPass->pstModDev->u32DevId, pstCurOutputPort->pstDevPass->s32PassId,
                pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstCurOutputPort->u32PortId,
                _MI_SYS_IMPL_RejectCmdq(pstCurOutputPort->pstDevPass), pstDevPass->pstModDev->eModuleId,
                pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, psNextInputPort->pstChnPass->pstDevChn->u32ChannelId,
                psNextInputPort->u32PortId, _MI_SYS_IMPL_RejectCmdq(pstDevPass));



        MI_SYS_BUG(__LINE__);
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
            DBG_ERR(__LINE__, "      Abnormal rootdev from(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n           to(mod%d, dev%d, pass%d, chn%d,outputport%d, reject_cmdq%d)\n",
                    pstCurOutputPort->pstDevPass->pstModDev->eModuleId, pstCurOutputPort->pstDevPass->pstModDev->u32DevId,
                    pstCurOutputPort->pstDevPass->s32PassId, pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                    pstCurOutputPort->u32PortId, _MI_SYS_IMPL_RejectCmdq(pstCurOutputPort->pstDevPass),
                    pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    _MI_SYS_IMPL_RejectCmdq(pstDevPass));



            MI_SYS_BUG(__LINE__);
        }



        DBG_INFO(__LINE__, "mod[%d] dev[%u] pass[%u] eBindType[%u]\n", pstDevPass->pstModDev->eModuleId,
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

static inline void _MI_SYS_MarkAll_DAG_DirectExternalNode_AsRootNode(MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo)
{
    MI_SYS_ChnPass_t *pstChnPass;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPass, &pstTrackInfo->list_pending_inference_chnpass, stInferDAGInfo.track_listhead)
    {
        _MI_SYS_IMPL_OutputGraphIterator(pstChnPass, _MI_SYS_IMPL_Mark_ExternalNodeAsRoot_ProcFunc, pstTrackInfo, TRUE);
    }
}

static inline void _MI_SYS_FinishGraphTree_Determination(MI_SYS_DAG_Infer_TrackInfo_t *pstTrackInfo, MI_BOOL bRootDevUsed)
{
    MI_SYS_ChnPass_t *pstChnPass;




















    if (!bRootDevUsed)
    {
        MI_SYS_BUG_ON(__LINE__, !CAM_OS_LIST_EMPTY(&pstTrackInfo->list_pending_inference_chnpass));
        MI_SYS_BUG_ON(__LINE__, pstTrackInfo->pstCurRootDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined);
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
            MI_SYS_BUG_ON(__LINE__, pstChnPass->pstDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined);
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

static void _MI_SYS_Determine_InferenceRootPassWorker(void *pstWork)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_U32 i, j, k;
    MI_SYS_DAG_Infer_TrackInfo_t stTrackInfo;
    struct CamOsListHead_t *pos;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S64 s64BegTimeInNs __maybe_unused = mi_sys_get_boot_time_in_ns();

    if (!g_bNeedReInferenceDag)
        return;

    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_of_pending_root_devpass);
    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_of_processed_root_devpass);
    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_pending_inference_chnpass);
    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_new_candidate_chnpass);
    stTrackInfo.u32InferencePhase = 0;

    MI_SYS_InferGraph_WriteLock();
    MI_SYS_IMPL_InferGraphLockBindGraph();

    if (!g_bNeedReInferenceDag)
        goto exit;

    g_bNeedReInferenceDag = FALSE;

    CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_of_pending_root_devpass);












    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(__LINE__, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(__LINE__, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            pstDevPass->stInferDAGInfo.bHasDirectlyAfterHWRingBindShip = FALSE;
        }
    }

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(__LINE__, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            MI_SYS_ChnPass_t *pstChnPass;
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(__LINE__, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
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
                MI_SYS_BUG_ON(__LINE__, pstDevPass->u32InputPortNum > pstModDev->u32DevInputPortNum);
            }



            for (j = 0; j < pstModDev->u32DevChnNum; j++)
            {
                pstChnPass = &pstModDev->astDevChn[j].astChnPass[i];
                MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
                MI_SYS_BUG_ON(__LINE__, pstChnPass->u32InputPortNum != pstDevPass->u32InputPortNum);
                for (k = 0; k < pstChnPass->u32InputPortNum; k++)
                {

                    MI_SYS_BUG_ON(__LINE__, pstChnPass->pstInputPorts[k].u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                    if (!_MI_SYS_IMPL_IsInputPortBinded(&pstChnPass->pstInputPorts[k]))
                        continue;


                    MI_SYS_BUG_ON(__LINE__, pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
                    if (pstChnPass->pstInputPorts[k].eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                    {
                        pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput = TRUE;

                        MI_SYS_BUG_ON(__LINE__, pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
                        pstChnPass->pstInputPorts[k].pstBindPeerOutputPort->pstDevPass->stInferDAGInfo.bHasDirectlyAfterHWRingBindShip = TRUE;
                    }
                }
            }
        }
    }






    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(__LINE__, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(__LINE__, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
                continue;

            if (!CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt)
                || pstDevPass->u32InputPortNum != 1 || _MI_SYS_IMPL_RejectCmdq(pstDevPass)
                || (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive
                    && !pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput))
            {
                _MI_SYS_IMPL_AppendToPendingRootDevPassList(pstDevPass, &stTrackInfo);
                if (!_MI_SYS_IMPL_RejectCmdq(pstDevPass) || !pstDevPass->stInferDAGInfo.bTmpHasHWRingInInput)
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













                    MI_SYS_BUG_ON(__LINE__, pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                    MI_SYS_BUG_ON(__LINE__, pstDevPass->pstModDev->astDevChn[k].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                    MI_SYS_BUG_ON(__LINE__, pstDevPass->pstModDev->astDevChn[k].astChnPass[i].u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

                    pstCurInputPort = &pstDevPass->pstModDev->astDevChn[k].astChnPass[i].pstInputPorts[0];
                    MI_SYS_BUG_ON(__LINE__, pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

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
        MI_SYS_BUG_ON(__LINE__, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(__LINE__, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (pstDevPass->stInferDAGInfo.bTmpRenderRootFlag)
                continue;

            for (k = 0; k < pstDevPass->pstModDev->u32DevChnNum; k++)
            {
                MI_SYS_InputPort_t *pstCurInputPort;





                MI_SYS_BUG_ON(__LINE__, pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                MI_SYS_BUG_ON(__LINE__, pstDevPass->pstModDev->astDevChn[k].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                MI_SYS_BUG_ON(__LINE__, pstDevPass->pstModDev->astDevChn[k].astChnPass[i].u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

                pstCurInputPort = &pstDevPass->pstModDev->astDevChn[k].astChnPass[i].pstInputPorts[0];
                MI_SYS_BUG_ON(__LINE__, pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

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
        MI_SYS_BUG_ON(__LINE__, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        CAM_OS_LIST_DEL(&pstDevPass->stInferDAGInfo.track_listhead);

        CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_pending_inference_chnpass);
        CAM_OS_INIT_LIST_HEAD(&stTrackInfo.list_new_candidate_chnpass);
        stTrackInfo.u32InferencePhase = 0;

        MI_SYS_BUG_ON(__LINE__, pstDevPass->stInferDAGInfo.bTmpRenderRootFlag != TRUE);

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
            MI_SYS_BUG_ON(__LINE__, _MI_SYS_IMPL_IsDevPassUsed(pstDevPass));
            _MI_SYS_FinishGraphTree_Determination(&stTrackInfo, FALSE);
        }

        CAM_OS_LIST_ADD_TAIL(&pstDevPass->stInferDAGInfo.track_listhead, &stTrackInfo.list_of_processed_root_devpass);
    }








    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(__LINE__, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = pstModDev->astDevPass;
            MI_SYS_BUG_ON(__LINE__, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
            if (!pstDevPass->stInferDAGInfo.bTmpDevPassRoleDetermined)
            {




                MI_SYS_BUG(__LINE__);
            }
        }
    }





    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(__LINE__, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            pstDevPass = &pstModDev->astDevPass[i];
            MI_SYS_BUG_ON(__LINE__, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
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

                MI_SYS_BUG_ON(__LINE__, pstModDev->astDevChn[j].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);

                MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
                for (k = 0; k < pstChnPass->u32InputPortNum; k++)
                {
                    MI_SYS_InputPort_t *pstInputPort = &pstChnPass->pstInputPorts[k];

                    MI_SYS_BUG_ON(__LINE__, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                    pstInputPort->stInferDAGInfo.eInferType = INFER_NONE;
                    if (!_MI_SYS_IMPL_IsInputPortBinded(pstInputPort))
                        continue;




                    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                    {
                        MI_SYS_BUG_ON(__LINE__, !pstDevPass->stInferDAGInfo.bHasHWRingInInput);
                        if (!pstInputPort->pstHWRingBufCusBufAllocator)
                        {
                            MI_U8 heapname[20] = {0};
                            static MI_U16 s_u16SequenceNumber;

                            CamOsSnprintf((char *)heapname, sizeof(heapname), "%s%04x_%d", "HWRING", s_u16SequenceNumber++,
                                          pstInputPort->stBindParam.u32HWRingLineCnt);

                            heapname[sizeof(heapname) - 1] = 0;

                            pstInputPort->pstHWRingBufCusBufAllocator = mi_sys_ringheap_allocator_create(
                                (const char *)heapname, pstInputPort->pstChnPass->pstDevChn->pu8MMAHeapName,
                                pstInputPort->stBindParam.u32HWRingLineCnt);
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

static inline const char *_MI_SYS_DEBUG_GetChnPassStyle(MI_SYS_ChnPass_t *pstChnPass)
{
    if (pstChnPass->pstDevPass->stInferDAGInfo.bFinalRenderRootFlag)
        return "'doublecircle'";
    if (pstChnPass->pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
        return "'octagon'";
    if (pstChnPass->pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode)
        return "'oval'";
    return "'record'";
}

static inline const char *_MI_SYS_DEBUG_GetBindLabel(MI_U32 u32OutputPort, MI_U32 u32InputPort, MI_SYS_BindType_e eBindType,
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
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            pstr_bindtype = "HW_AUTO_SYNC";
            break;
        default:
            MI_SYS_BUG(__LINE__);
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
            MI_SYS_BUG(__LINE__);
    }

    sprintf(strBindLabel, "Out%d_to_Input%d(%s#%s)", u32OutputPort, u32InputPort, pstr_bindtype, pstr_infertype);

    return strBindLabel;
}

static inline const char *_MI_SYS_DEBUG_GetChnPassFillColor(MI_SYS_ChnPass_t *pstChnPass)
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
            DBG_ERR(__LINE__, "%s_pass%d is not marked as render root but doesn't have pre bind dev.\n", prefix_name,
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

static inline const char *_MI_SYS_DEBUG_GetBindColor(MI_SYS_BindType_e eBindType, INFER_TYPE eInferType)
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
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            return "#00FF00";
        default:
            MI_SYS_BUG(__LINE__);
    }
    return NULL;
}
static void _MI_SYS_DEBUG_Dump_InferActions(struct seq_file *m, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 i;
    MI_SYS_ChnInferAction_Record_t *pstInferActionRec;
    MI_SYS_BUG_ON(__LINE__, !pstChnPass);
    MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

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

static inline void _MI_SYS_DEBUG_Dump_ChnPassPerfStatic(struct seq_file *m, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 i;



    MI_SYS_BUG_ON(__LINE__, !pstChnPass);
    MI_SYS_BUG_ON(__LINE__, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);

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

    for (i = 0; i < MI_SYS_CHNOPS_MAX; i++)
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
        MI_SYS_BUG_ON(__LINE__, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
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
        MI_SYS_BUG_ON(__LINE__, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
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
