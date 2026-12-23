#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sched.h>
#include <linux/wait.h>

#include "../../interface/include/sys/mi_sys_impl.h"
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_cmd.h"
#include "mi_sys_pass.h"
#include "mi_sys_common.h"

typedef MI_S32 (*ProcBindFunc)(MI_SYS_OutputPort_t *, MI_SYS_InputPort_t *, void *, MI_BOOL);

struct MI_SYS_DAG_OutputTask_InferenceInfo_s
{
    mi_sys_DevPassRTInfo_t *            pstRTInfo;
    mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask;
};
typedef struct MI_SYS_DAG_OutputTask_InferenceInfo_s MI_SYS_DAG_OutputTask_InferenceInfo_t;

MI_BOOL _MI_SYS_InferGraph_IsChnPassUsed(MI_SYS_ChnPass_t *pstChnPass);
void    MI_SYS_InferGraph_DeInitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort);
void MI_SYS_InferGraph_DetermineDevRoleForCmdq(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort);

MI_S32 _MI_SYS_InferGraph_PosInList(struct CamOsListHead_t *pos, struct CamOsListHead_t *plist_head)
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

static inline MI_BOOL _MI_SYS_InferGraph_IsInputPortBinded(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(51, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (pstInputPort->pstBindPeerOutputPort)
    {
        return TRUE;
    }
    return FALSE;
}

MI_BOOL _MI_SYS_InferGraph_IsChnPassUsed(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 k;

    MI_SYS_BUG_ON(64, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    if (CamOsAtomicRead(&pstChnPass->atomDoDirectCnt) > 0)
    {
        return TRUE;
    }
    for (k = 0; k < pstChnPass->u32InputPortNum; k++)
    {
        if (_MI_SYS_InferGraph_IsInputPortBinded(&pstChnPass->pstInputPorts[k]))
        {
            return TRUE;
        }
    }
    for (k = 0; k < pstChnPass->u32OutputPortNum; k++)
    {
        if (!CAM_OS_LIST_EMPTY(&pstChnPass->pstOutputPorts[k].stBindPeerInputPortList))
        {
            return TRUE;
        }
        if (pstChnPass->pstOutputPorts[k].u32UsrFifoCount)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static inline MI_S32 _MI_SYS_InferGraph_OutputGraphIterator(MI_SYS_ChnPass_t *pstChnPass, ProcBindFunc procBindFunc,
                                                            void *private_data, MI_BOOL bNOLock)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_U32           i;
    MI_S32           s32ChannelId;
    MI_S32           s32PassId;
    MI_S32           ret;

    MI_SYS_BUG_ON(106, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                           || !pstChnPass->pstDevChn
                           || pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                           || !pstChnPass->pstDevChn->pstModDev
                           || pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstModDev    = pstChnPass->pstDevChn->pstModDev;
    s32ChannelId = pstChnPass->pstDevChn - pstModDev->astDevChn;
    s32PassId    = pstChnPass - pstChnPass->pstDevChn->astChnPass;
    MI_SYS_BUG_ON(115, s32ChannelId != pstChnPass->pstDevChn->u32ChannelId || s32ChannelId < 0
                           || s32ChannelId >= pstModDev->u32DevChnNum || s32PassId < 0
                           || s32PassId >= pstModDev->u32DevPassNum || s32PassId != pstChnPass->s32PassId);

    for (i = 0; i < pstChnPass->u32OutputPortNum; i++)
    {
        MI_SYS_OutputPort_t *   pstCurOutputPort = &pstChnPass->pstOutputPorts[i];
        MI_SYS_InputPort_t *    pstNextInputPort;
        struct CamOsListHead_t *pos;
        struct CamOsListHead_t *n;

        MI_SYS_BUG_ON(124, pstCurOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__
                               || pstCurOutputPort->u32PortId != i || pstCurOutputPort->pstChnPass != pstChnPass);
        if (!bNOLock)
        {
            CamOsTsemDown(&pstCurOutputPort->stBindedInputListSemlock);
        }
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCurOutputPort->stBindPeerInputPortList)
        {
            pstNextInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            if (!pstNextInputPort->pstBindPeerOutputPort)
            {
                DBG_ERR(137, "%px, %px\n", pstNextInputPort->pstBindPeerOutputPort, pstCurOutputPort);
                DBG_ERR(138, "%px, %x, %px\n", pstNextInputPort->pstChnPass,
                        pstNextInputPort->pstChnPass->u32MagicNumber, pstNextInputPort->pstChnPass->pstDevChn);
                DBG_ERR(140, "%d, %d\n", pstNextInputPort->u32PortId,
                        (int)(pstNextInputPort - pstNextInputPort->pstChnPass->pstInputPorts));
                DBG_ERR(142, "output: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                        pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstCurOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstCurOutputPort->pstChnPass->s32PassId,
                        pstCurOutputPort->u32PortId);
                DBG_ERR(147, "input: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                        pstNextInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstNextInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                        pstNextInputPort->pstChnPass->pstDevChn->u32ChannelId, pstNextInputPort->pstChnPass->s32PassId,
                        pstNextInputPort->u32PortId);
                continue;
            }
            MI_SYS_BUG_ON(154, pstNextInputPort->pstBindPeerOutputPort != pstCurOutputPort);
            MI_SYS_BUG_ON(155, pstNextInputPort->pstChnPass == NULL
                                   || pstNextInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                                   || pstNextInputPort->pstChnPass->pstDevChn == NULL);
            MI_SYS_BUG_ON(158, pstNextInputPort->u32PortId
                                   != (pstNextInputPort - pstNextInputPort->pstChnPass->pstInputPorts));
            if (s32PassId == pstModDev->u32DevPassNum - 1)
            {
                MI_SYS_BUG_ON(175, pstNextInputPort->pstChnPass->pstDevChn == pstCurOutputPort->pstChnPass->pstDevChn);
                ret = procBindFunc(pstCurOutputPort, pstNextInputPort, private_data, FALSE);
            }
            else
            {
                ret = procBindFunc(pstCurOutputPort, pstNextInputPort, private_data, TRUE);
            }
        }
        if (!bNOLock)
        {
            CamOsTsemUp(&pstCurOutputPort->stBindedInputListSemlock);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_InferGraph_DequeueChnPassNextInputProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                                 MI_SYS_InputPort_t *psNextInputPort,
                                                                 void *private_data, MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *      pstDevPass;
    mi_sys_DevPassRTInfo_t *pstRTInfo = (mi_sys_DevPassRTInfo_t *)private_data;

    if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_NONE
        || psNextInputPort->stInferDAGInfo.eInferType == E_INFER_ASYNC)
    {
        return MI_SUCCESS;
    }
    pstDevPass = psNextInputPort->pstDevPass;
    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
    {
        return MI_SUCCESS;
    }
    MI_SYS_Pass_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
    MI_SYS_Pass_FinishOutputTasks(pstRTInfo, pstDevPass, -1);
    return MI_SUCCESS;
}

void MI_SYS_InferGraph_ProcessChnPassNextInqueueTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{
    _MI_SYS_InferGraph_OutputGraphIterator(pstChnPass, _MI_SYS_InferGraph_DequeueChnPassNextInputProcFunc, pstRTInfo,
                                           FALSE);
}

static inline MI_S32 _MI_SYS_InferGraph_OutputTaskDispatchFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                               MI_SYS_InputPort_t *pstNextInputPort, void *private_data,
                                                               MI_BOOL bInnerBind)
{
    MI_SYS_Buf_Ref_t *                     pstBufRef;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;
    MI_SYS_BufInfo_t *                     pstBufInfo;

    pstBufInfo =
        pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId];
    if (!pstBufInfo)
    {
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (!pstNextInputPort->bBindValid)
    {
        return MI_SUCCESS;
    }
    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_Buf_Ref_t, bufinfo);
    if (pstBufRef)
    {
        mi_sys_DevPassRTInfo_t *pstRTInfo = pstInferenceInfo->pstRTInfo;

        MI_SYS_BUG_ON(266, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);
        if (pstNextInputPort->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
        {
            MI_SYS_BUG_ON(269, !pstBufRef->pstBufAllocation);
            MI_SYS_BUG_ON(270, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) < 1);
        }
        MI_SYS_Pass_EnqueueBufToInputPort(pstRTInfo, pstBufRef, pstNextInputPort, pstCurOutputPort, FALSE);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_InferGraph_EnsureInputPortFifoEmpty(MI_SYS_DevPass_t *pstDevPass, MI_SYS_InputPort_t *psNextInputPort,
                                                  MI_BOOL bReadLock)
{
    MI_VIRT vStartJiffies = CamOsGetJiffies();

    while (!CAM_OS_LIST_EMPTY(&psNextInputPort->cur_working_input_queue))
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionTimedWait(&pstDevPass->input_buf_monitor_waitqueue,
                                CAM_OS_LIST_EMPTY(&psNextInputPort->cur_working_input_queue), 100);
        if (CAM_OS_LIST_EMPTY(&psNextInputPort->cur_working_input_queue))
        {
            break;
        }
        if (CamOsJiffiesDiff(vStartJiffies, CamOsGetJiffies()) >= CamOsGetHz())
        {
            DBG_ERR(315,
                    "Next input(mod%d, dev%d, pass%d, chn%d, port%d, reject_cmdq%d, fifo_cnt:%d %d %d) no response in "
                    "1000ms!\n",
                    psNextInputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                    psNextInputPort->pstDevPass->pstModDev->u32DevId, psNextInputPort->pstDevPass->s32PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u32ChannelId, psNextInputPort->u32PortId,
                    _MI_SYS_IMPL_RejectCmdq(psNextInputPort->pstDevPass),
                    MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(psNextInputPort),
                    MI_SYS_Pass_GetWorkingInputTaskCnt(psNextInputPort),
                    MI_SYS_Pass_GetLazzyRewindInputTaskCnt(psNextInputPort));
            vStartJiffies = CamOsGetJiffies();
        }
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_InferGraph_RealtimeBindProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                             MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                             MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *                     pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
            .bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u32PortId])
    {
        MI_SYS_BUG_ON(340, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                               .pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[pstCurOutputPort->u32PortId])
    {
        return MI_SUCCESS;
    }

    pstDevPass = psNextInputPort->pstDevPass;
    if (MI_SYS_IMPL_bInternalBusExchgmode(psNextInputPort->eBindType)
        && psNextInputPort->stInferDAGInfo.eInferType != E_INFER_NONE)
    {
        _MI_SYS_InferGraph_OutputTaskDispatchFunc(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);
        if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_SYNC)
        {
            MI_SYS_BUG_ON(365, pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);
            MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                              psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
        }
        else if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_ASYNC)
        {
            MI_SYS_InferGraph_EnsureInputPortFifoEmpty(pstDevPass, psNextInputPort, TRUE);
        }
        else
        {
            MI_SYS_BUG(376);
        }
    }
    return MI_SUCCESS;
}

void MI_SYS_InferGraph_KickoffRealTimeOutputTasks(mi_sys_DevPassRTInfo_t *            pstRTInfo,
                                                  mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;

    stInferenceInfo.pstRTInfo             = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_InferGraph_OutputGraphIterator(pstInternalOutputTask->pstChnPass, _MI_SYS_InferGraph_RealtimeBindProcFunc,
                                           &stInferenceInfo, FALSE);
}

static MI_S32 _MI_SYS_InferGraph_DmaBasedLowLatencyBindProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                                MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                                MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *                     pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
            .bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u32PortId])
    {
        MI_SYS_BUG_ON(402, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                               .pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);
        if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_HWRING)
        {
            pstDevPass = psNextInputPort->pstDevPass;
            MI_SYS_BUG_ON(408, !(MI_SYS_IMPL_bLowLatencyKickOff(psNextInputPort->eBindType)
                                 && !MI_SYS_IMPL_bInternalBusExchgmode(psNextInputPort->eBindType)));
            MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                              psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
        }
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (!psNextInputPort->bBindValid)
    {
        return MI_SUCCESS;
    }
    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[pstCurOutputPort->u32PortId])
    {
        return MI_SUCCESS;
    }
    if (!MI_SYS_IMPL_bLowLatencyKickOff(psNextInputPort->eBindType)
        || MI_SYS_IMPL_bInternalBusExchgmode(psNextInputPort->eBindType))
    {
        return MI_SUCCESS;
    }
    if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_NONE)
    {
        return MI_SUCCESS;
    }

    _MI_SYS_InferGraph_OutputTaskDispatchFunc(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);
    if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_SYNC
        || psNextInputPort->stInferDAGInfo.eInferType == E_INFER_HWRING)
    {
        pstDevPass = psNextInputPort->pstDevPass;
        MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                          psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
    }
    return MI_SUCCESS;
}

void MI_SYS_InferGraph_KickoffDMABasedLowLatencyOutputTasks(mi_sys_DevPassRTInfo_t *            pstRTInfo,
                                                            mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;

    stInferenceInfo.pstRTInfo             = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_InferGraph_OutputGraphIterator(pstInternalOutputTask->pstChnPass,
                                           _MI_SYS_InferGraph_DmaBasedLowLatencyBindProcFunc, &stInferenceInfo, FALSE);
}

static MI_S32 _MI_SYS_InferGraph_SwdmaPinonBindProcFunc(MI_SYS_OutputPort_t *pstCurOutputPort,
                                                        MI_SYS_InputPort_t *psNextInputPort, void *private_data,
                                                        MI_BOOL bInnerBind)
{
    MI_SYS_DevPass_t *                     pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
            .bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u32PortId])
    {
        MI_SYS_BUG_ON(466, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                               .pastOutputPortBufInfo[pstCurOutputPort->u32PortId]);
        if (MI_SYS_Cmd_NeedFRC(psNextInputPort->pstDevPass->pstModDev->eModuleId,
                               psNextInputPort->pstDevPass->pstModDev->u32DevId,
                               psNextInputPort->pstChnPass->pstDevChn->u32ChannelId,
                               psNextInputPort->pstDevPass->s32PassId, psNextInputPort->u32PortId, 0))
        {
            MI_SYS_Cmd_BufInfo(NULL, psNextInputPort, (MI_U8 *)"Prev OutputPort framectrl!");
        }
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (!pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId])
    {
        if (MI_SYS_Cmd_NeedFRC(psNextInputPort->pstDevPass->pstModDev->eModuleId,
                               psNextInputPort->pstDevPass->pstModDev->u32DevId,
                               psNextInputPort->pstChnPass->pstDevChn->u32ChannelId,
                               psNextInputPort->pstDevPass->s32PassId, psNextInputPort->u32PortId, 0))
        {
            MI_SYS_Cmd_BufInfo(NULL, psNextInputPort, (MI_U8 *)"Prev OutputPort no buffer!");
        }
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[pstCurOutputPort->u32PortId])
    {
        return MI_SUCCESS;
    }

    if (!MI_SYS_IMPL_bLowLatencyKickOff(psNextInputPort->eBindType))
    {
        if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_NONE)
        {
            return MI_SUCCESS;
        }
        _MI_SYS_InferGraph_OutputTaskDispatchFunc(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);
        MI_SYS_BUG_ON(511, psNextInputPort->stInferDAGInfo.eInferType == E_INFER_HWRING);
        if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_SYNC)
        {
            pstDevPass = psNextInputPort->pstDevPass;
            MI_SYS_BUG_ON(515, pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);
            MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                              psNextInputPort->pstChnPass->pstDevChn->u32ChannelId);
        }
    }
    else if (psNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        MI_SYS_Buf_Ref_t *  pstBufRef;
        MI_SYS_Buf_Ref_t *  pstBufTmp;
        MI_SYS_InputPort_t *psInputPort;
        MI_SYS_BufInfo_t *  pstOutBufInfo =
            pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u32PortId];
        MI_SYS_Buf_Ref_t *pstOutBufRef = CAM_OS_CONTAINER_OF(pstOutBufInfo, MI_SYS_Buf_Ref_t, bufinfo);

        pstDevPass = psNextInputPort->pstDevPass;
        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &psNextInputPort->cur_working_input_queue, list_in_port)
        {
            if (pstBufRef->pstSrcBufRef == pstOutBufRef)
            {
                psInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;
                psInputPort->u32DropCnt++;
                CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                MI_SYS_Buf_ReleaseBufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
    }
    return MI_SUCCESS;
}

void MI_SYS_InferGraph_Finish_Output_Task(mi_sys_DevPassRTInfo_t *            pstRTInfo,
                                          mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;
    MI_SYS_ModDev_t *                     pstDev = pstInternalOutputTask->pstDevPass->pstModDev;

    MI_SYS_BUG_ON(557, pstInternalOutputTask->pstChnPass->s32PassId >= pstDev->u32DevPassNum);
    MI_SYS_BUG_ON(558, pstInternalOutputTask->stOutputTaskInfo.u32ChnId >= pstDev->u32DevChnNum);

    stInferenceInfo.pstRTInfo             = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_InferGraph_OutputGraphIterator(pstInternalOutputTask->pstChnPass, _MI_SYS_InferGraph_SwdmaPinonBindProcFunc,
                                           &stInferenceInfo, FALSE);
}

void MI_SYS_InferGraph_InitDevPassDAGInfo(MI_SYS_DevPass_t *pstDevPass)
{
    pstDevPass->stInferDAGInfo.bFinalRenderRootFlag     = TRUE;
    pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode = FALSE;
    pstDevPass->stInferDAGInfo.bHasHWRingInInput        = FALSE;
    CamOsAtomicSet(&pstDevPass->stInferDAGInfo.bindCnt, 0);
}

void MI_SYS_InferGraph_DeInitDevPassDAGInfo(MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_BUG_ON(577, CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt) != 0);
}

void MI_SYS_InferGraph_InitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort)
{
    pstInputPort->stInferDAGInfo.eInferType                          = E_INFER_NONE;
    pstInputPort->stInferDAGInfo.u32LastEnqueuedDMABasedBufPulseIndex = -1;
}

void MI_SYS_InferGraph_DeInitInputPortDAGInfo(struct MI_SYS_InputPort_s *pstInputPort)
{
    pstInputPort->stInferDAGInfo.eInferType = E_INFER_NONE;
}

void MI_SYS_InferGraph_OnBind(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(594, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                           || !pstInputPort->pstChnPass
                           || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                           || !pstInputPort->pstChnPass->pstDevChn
                           || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                           || !pstInputPort->pstChnPass->pstDevChn->pstModDev
                           || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = pstInputPort->pstDevPass;
    if (CamOsAtomicIncReturn(&pstDevPass->stInferDAGInfo.bindCnt) == 1)
    {
        pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
    }
    pstInputPort->stInferDAGInfo.eInferType = E_INFER_NONE;
    MI_SYS_InferGraph_DetermineDevRoleForCmdq(pstInputPort, pstOutputPort);
}

void MI_SYS_InferGraph_OnUnBind(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32            s32BindCnt;

    MI_SYS_BUG_ON(619, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                           || !pstInputPort->pstChnPass
                           || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                           || !pstInputPort->pstChnPass->pstDevChn
                           || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                           || !pstInputPort->pstChnPass->pstDevChn->pstModDev
                           || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = pstInputPort->pstDevPass;
    s32BindCnt = CamOsAtomicDecReturn(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(630, s32BindCnt < 0);
    MI_SYS_InferGraph_DetermineDevRoleForCmdq(pstInputPort, pstOutputPort);
}

void MI_SYS_InferGraph_DetermineDevRoleForCmdq(MI_SYS_InputPort_t *pstInputPort, MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DevPass_t *pstPrevDevPass;
    MI_SYS_DevPass_t *pstCurDevPass;
    MI_SYS_ModDev_t * pstCurModeDev;
    MI_S64            s64BegTimeInNs;

    pstCurDevPass  = pstInputPort->pstDevPass;
    pstPrevDevPass = pstOutputPort->pstDevPass;
    pstCurModeDev  = pstCurDevPass->pstModDev;
    s64BegTimeInNs = mi_sys_get_boot_time_in_ns();

    if (pstCurDevPass->stPassOpsInfo.NeedIndividualWorkThread)
    {
        pstCurDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive =
            pstCurDevPass->stPassOpsInfo.NeedIndividualWorkThread(pstCurModeDev, NULL, pstCurModeDev->pUsrData);
    }

    if (CamOsAtomicRead(&pstCurDevPass->stInferDAGInfo.bindCnt) == 0)
    {
        pstCurDevPass->stInferDAGInfo.bFinalRenderRootFlag = TRUE;
    }
    else if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstCurDevPass->stInferDAGInfo.bFinalRenderRootFlag = FALSE;
        if (_MI_SYS_IMPL_RejectCmdq(pstPrevDevPass))
        {
            pstCurDevPass->stInferDAGInfo.bFinalRenderRootFlag = TRUE;
        }
    }
    else if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        pstCurDevPass->stInferDAGInfo.bFinalRenderRootFlag = TRUE;
        pstCurDevPass->stInferDAGInfo.bHasHWRingInInput    = TRUE;
        if (!_MI_SYS_IMPL_RejectCmdq(pstCurDevPass))
        {
            pstCurDevPass->stInferDAGInfo.bFinalRenderRootFlag = FALSE;
        }
    }

    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        pstInputPort->stInferDAGInfo.eInferType = E_INFER_HWRING;
    }
    else if (pstCurDevPass->stInferDAGInfo.bFinalRenderRootFlag)
    {
        pstInputPort->stInferDAGInfo.eInferType = E_INFER_ASYNC;
    }
    else
    {
        pstInputPort->stInferDAGInfo.eInferType = E_INFER_SYNC;
    }
}
