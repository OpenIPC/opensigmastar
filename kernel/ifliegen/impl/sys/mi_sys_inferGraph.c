#include "cam_os_wrapper.h"
#include "mi_sys_impl.h"
#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_proc.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_common_param.h"
#include "mi_sys_pass.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

typedef MI_S32 (*procBindFunc)(MI_SYS_IMPL_OutputPort_t *, MI_SYS_IMPL_InputPort_t *, void *, MI_BOOL);

struct MI_SYS_DAG_OutputTask_InferenceInfo_s
{
    MI_SYS_IMPL_DevPassRTInfo_t *            pstRTInfo;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask;
};
typedef struct MI_SYS_DAG_OutputTask_InferenceInfo_s MI_SYS_DAG_OutputTask_InferenceInfo_t;

void MI_SYS_INFERGRAPH_DetermineDevRoleForCmdq(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort);

MI_S32 MI_SYS_INFERGRAPH_PosInList(struct CamOsListHead_t *pos, struct CamOsListHead_t *plist_head)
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

static MI_S32 _MI_SYS_INFERGRAPH_OutputGraphIterator(MI_SYS_IMPL_ChnPass_t *pstChnPass, procBindFunc procBindFunc,
                                                            void *private_data, MI_BOOL bNOLock, MI_BOOL bSkipSameDevPass)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_U32           i;
    MI_U16           u16ChannelId;
    MI_U8            u8PassId;
    MI_S32           ret;

    MI_SYS_BUG_ON(68, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                           || !pstChnPass->pstDevChn
                           || pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                           || !pstChnPass->pstDevChn->pstModDev
                           || pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstModDev    = pstChnPass->pstDevChn->pstModDev;
    u16ChannelId = pstChnPass->pstDevChn - pstModDev->astDevChn;
    u8PassId    = pstChnPass - pstChnPass->pstDevChn->pastChnPass;
    MI_SYS_BUG_ON(77, u16ChannelId != pstChnPass->pstDevChn->u16ChannelId
                           || u16ChannelId >= pstModDev->u16DevChnNum
                           || u8PassId >= pstModDev->u8DevPassNum || u8PassId != pstChnPass->u8PassId);

    for (i = 0; i < pstChnPass->u8OutputPortNum; i++)
    {
        MI_SYS_IMPL_OutputPort_t *   pstCurOutputPort = &pstChnPass->pstOutputPorts[i];
        MI_SYS_IMPL_InputPort_t *    pstNextInputPort;
        struct CamOsListHead_t *pos;
        struct CamOsListHead_t *n;

        MI_SYS_BUG_ON(86, pstCurOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__
                               || pstCurOutputPort->u8PortId != i || pstCurOutputPort->pstChnPass != pstChnPass);
        if (!bNOLock)
        {
            CamOsTsemDown(&pstCurOutputPort->pstBindedInputListSemlock);
        }
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCurOutputPort->stBindPeerInputPortList)
        {
            pstNextInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
            if (!pstNextInputPort->pstBindPeerOutputPort)
            {
                DBG_ERR(99, "%px, %px\n", pstNextInputPort->pstBindPeerOutputPort, pstCurOutputPort);
                DBG_ERR(100, "%px, %x, %px\n", pstNextInputPort->pstChnPass,
                        pstNextInputPort->pstChnPass->u32MagicNumber, pstNextInputPort->pstChnPass->pstDevChn);
                DBG_ERR(102, "%d, %d\n", pstNextInputPort->u8PortId,
                        (int)(pstNextInputPort - pstNextInputPort->pstChnPass->pstInputPorts));
                DBG_ERR(104, "output: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                        pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                        pstCurOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstCurOutputPort->pstChnPass->u8PassId,
                        pstCurOutputPort->u8PortId);
                DBG_ERR(109, "input: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                        pstNextInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        pstNextInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                        pstNextInputPort->pstChnPass->pstDevChn->u16ChannelId, pstNextInputPort->pstChnPass->u8PassId,
                        pstNextInputPort->u8PortId);
                continue;
            }
            MI_SYS_BUG_ON(116, pstNextInputPort->pstBindPeerOutputPort != pstCurOutputPort);
            MI_SYS_BUG_ON(117, pstNextInputPort->pstChnPass == NULL
                                   || pstNextInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                                   || pstNextInputPort->pstChnPass->pstDevChn == NULL);
            MI_SYS_BUG_ON(120, pstNextInputPort->u8PortId
                                   != (pstNextInputPort - pstNextInputPort->pstChnPass->pstInputPorts));

            if (bSkipSameDevPass == TRUE && pstNextInputPort->pstDevPass == pstCurOutputPort->pstDevPass)
            {
                _MI_SYS_INFERGRAPH_OutputGraphIterator(pstNextInputPort->pstChnPass, procBindFunc, private_data, bNOLock, bSkipSameDevPass);
                continue;
            }

            DBG_INFO(130, "output: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                     pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstCurOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                     pstCurOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstCurOutputPort->pstChnPass->u8PassId, pstCurOutputPort->u8PortId);
            DBG_INFO(135, "input: module id[%u] device id[%u] channel id[%u] pass id[%u] port id[%u]\n",
                     pstNextInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, pstNextInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId,
                     pstNextInputPort->pstChnPass->pstDevChn->u16ChannelId, pstNextInputPort->pstChnPass->u8PassId, pstNextInputPort->u8PortId);
            if (u8PassId == pstModDev->u8DevPassNum - 1)
            {
                MI_SYS_BUG_ON(144, pstNextInputPort->pstChnPass->pstDevChn == pstCurOutputPort->pstChnPass->pstDevChn);
                ret = procBindFunc(pstCurOutputPort, pstNextInputPort, private_data, FALSE);
            }
            else
            {
                ret = procBindFunc(pstCurOutputPort, pstNextInputPort, private_data, TRUE);
            }
            if (ret)
            {
                DBG_INFO(155, "ret[0x%x]\n", ret);
            }
        }
        if (!bNOLock)
        {
            CamOsTsemUp(&pstCurOutputPort->pstBindedInputListSemlock);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_INFERGRAPH_NotifyResetProcFunc(MI_SYS_IMPL_OutputPort_t *pstCurOutputPort, MI_SYS_IMPL_InputPort_t *psNextInputPort, void *private_data, MI_BOOL bInnerBind)
{
    MI_U64 u64StartJiffies = CamOsGetJiffies();

    if (psNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || psNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        MI_SYS_IMPL_DevPass_t *pstDevPass = psNextInputPort->pstDevPass;

        if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_ASYNC || psNextInputPort->stInferDAGInfo.eInferType == E_INFER_HWRING)
        {
            DBG_WRN(195, "(mod%d, dev%d, pass%d, chn%d, port%d) notify (mod%d, dev%d, pass%d, chn%d, port%d) do reset\n",
                    pstCurOutputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                    pstCurOutputPort->pstDevPass->pstModDev->u8DevId,
                    pstCurOutputPort->pstDevPass->u8PassId,
                    pstCurOutputPort->pstChnPass->pstDevChn->u16ChannelId,
                    pstCurOutputPort->u8PortId,
                    psNextInputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                    psNextInputPort->pstDevPass->pstModDev->u8DevId,
                    psNextInputPort->pstDevPass->u8PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u16ChannelId,
                    psNextInputPort->u8PortId);
            pstDevPass->bDelayReset = TRUE;
            pstDevPass->bNewEvent = TRUE;
            if (pstDevPass->pstLastCmdQ && g_stMiSysModRefDbgParam.bEnableCmdqReset)
            {
                pstDevPass->pstLastCmdQ->bDelayReset = TRUE;
            }
            CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
            CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);

            while (pstDevPass->bDelayReset)
            {
                CamOsConditionTimedWait(&pstDevPass->pstDevNotifyResetWaitqueue, !pstDevPass->bDelayReset, 100);
                if (CamOsJiffiesDiff(u64StartJiffies, CamOsGetJiffies()) >= CamOsGetHz())
                {
                    DBG_ERR(218, "Next input(mod%d, dev%d, pass%d, chn%d, port%d) no response in %dms!\n",
                            psNextInputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                            psNextInputPort->pstDevPass->pstModDev->u8DevId,
                            psNextInputPort->pstDevPass->u8PassId,
                            psNextInputPort->pstChnPass->pstDevChn->u16ChannelId,
                            psNextInputPort->u8PortId,
                            CamOsGetHz());
                    u64StartJiffies = CamOsGetJiffies();
                }
            }
        }
        else if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_SYNC)
        {
            DBG_WRN(231, "(mod%d, dev%d, pass%d, chn%d, port%d) infer (mod%d, dev%d, pass%d, chn%d, port%d) do reset\n",
                    pstCurOutputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                    pstCurOutputPort->pstDevPass->pstModDev->u8DevId,
                    pstCurOutputPort->pstDevPass->u8PassId,
                    pstCurOutputPort->pstChnPass->pstDevChn->u16ChannelId,
                    pstCurOutputPort->u8PortId,
                    psNextInputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                    psNextInputPort->pstDevPass->pstModDev->u8DevId,
                    psNextInputPort->pstDevPass->u8PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u16ChannelId,
                    psNextInputPort->u8PortId);
            pstDevPass->u32LastResetSequenceNumber = 0;
            MI_SYS_PASS_RescursivelyResetDropInputOutputTasks((MI_SYS_IMPL_DevPassRTInfo_t *)private_data, psNextInputPort->pstChnPass);
        }
    }

    return MI_SUCCESS;
}

void MI_SYS_INFERGRAPH_ProcessChnPassNotifyReset(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass)
{
    _MI_SYS_INFERGRAPH_OutputGraphIterator(pstChnPass, _MI_SYS_INFERGRAPH_NotifyResetProcFunc, pstRTInfo, TRUE, TRUE);
}

static MI_S32 _MI_SYS_INFERGRAPH_DequeueChnPassNextInputProcFunc(MI_SYS_IMPL_OutputPort_t *pstCurOutputPort,
                                                                 MI_SYS_IMPL_InputPort_t *psNextInputPort,
                                                                 void *private_data, MI_BOOL bInnerBind)
{
    MI_SYS_IMPL_DevPass_t *      pstDevPass;
    MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo = (MI_SYS_IMPL_DevPassRTInfo_t *)private_data;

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
    MI_SYS_PASS_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
    MI_SYS_PASS_FinishOutputTasks(pstRTInfo, pstDevPass, -1);
    return MI_SUCCESS;
}

void MI_SYS_INFERGRAPH_ProcessChnPassNextInqueueTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass)
{
    _MI_SYS_INFERGRAPH_OutputGraphIterator(pstChnPass, _MI_SYS_INFERGRAPH_DequeueChnPassNextInputProcFunc, pstRTInfo,
                                           FALSE, TRUE);
}

static MI_S32 _MI_SYS_INFERGRAPH_OutputTaskDispatchFunc(MI_SYS_IMPL_OutputPort_t *pstCurOutputPort,
                                                               MI_SYS_IMPL_InputPort_t *pstNextInputPort, void *private_data,
                                                               MI_BOOL bInnerBind)
{
    MI_SYS_BUF_Ref_t *                     pstBufRef;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;
    MI_SYS_BufInfo_t *                     pstBufInfo;

    pstBufInfo =
        pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u8PortId];
    if (!pstBufInfo)
    {
        DBG_INFO(294, "buffer is empty\n");
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (pstNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (!pstNextInputPort->bBindPostValid)
        {
            DBG_INFO(306, "Drop input buffer since the current bind relationship is under disconnecting state.\n");
            return MI_SUCCESS;
        }
    }
    else if (!pstNextInputPort->bBindValid)
    {
        DBG_INFO(314, "Drop input buffer since the current bind relationship is under disconnecting state.\n");
        return MI_SUCCESS;
    }
    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_BUF_Ref_t, bufinfo);
    MI_SYS_BUG_ON(319, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);
    if (pstNextInputPort->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
    {
        MI_SYS_BUG_ON(322, !pstBufRef->pstBufAllocation);
        MI_SYS_BUG_ON(323, CamOsAtomicRead(&pstBufRef->pstBufAllocation->stRefCnt) < 1);
    }
    MI_SYS_PASS_EnqueueBufToInputPort(pstInferenceInfo->pstRTInfo, pstBufRef, pstNextInputPort, pstCurOutputPort, FALSE);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_INFERGRAPH_EnsureInputPortFifoEmpty(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_InputPort_t *psNextInputPort, MI_BOOL bReadLock)
{
    MI_U64 u64StartJiffies = CamOsGetJiffies();

    while (MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(psNextInputPort) || psNextInputPort->pstDevPass->bDuringKickInputBuf == TRUE)
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
        CamOsConditionTimedWait(&pstDevPass->pstInputBufMonitorWaitqueue,
                                MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(psNextInputPort) == 0
                                    && psNextInputPort->pstDevPass->bDuringKickInputBuf != TRUE,
                                100);
        if (MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(psNextInputPort) == 0 && psNextInputPort->pstDevPass->bDuringKickInputBuf != TRUE)
        {
            break;
        }
        if (CamOsJiffiesDiff(u64StartJiffies, CamOsGetJiffies()) >= CamOsGetHz())
        {
            DBG_ERR(373, "Next input(mod%d, dev%d, pass%d, chn%d, port%d, reject_cmdq%d, fifo_cnt:%d %d %d) no response in %dms!\n",
                    psNextInputPort->pstChnPass->pstDevPass->pstModDev->eModuleId,
                    psNextInputPort->pstDevPass->pstModDev->u8DevId,
                    psNextInputPort->pstDevPass->u8PassId,
                    psNextInputPort->pstChnPass->pstDevChn->u16ChannelId,
                    psNextInputPort->u8PortId,
                    _MI_SYS_IMPL_RejectCmdq(psNextInputPort->pstDevPass),
                    MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(psNextInputPort),
                    MI_SYS_PASS_GetWorkingInputTaskCnt(psNextInputPort),
                    MI_SYS_PASS_GetLazzyRewindInputTaskCnt(psNextInputPort),
                    CamOsGetHz());
            u64StartJiffies = CamOsGetJiffies();
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_INFERGRAPH_RealtimeBindProcFunc(MI_SYS_IMPL_OutputPort_t *pstCurOutputPort,
                                                             MI_SYS_IMPL_InputPort_t *psNextInputPort, void *private_data,
                                                             MI_BOOL bInnerBind)
{
    MI_SYS_IMPL_DevPass_t *                     pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
            .bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u8PortId])
    {
        MI_SYS_BUG_ON(458, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                               .pastOutputPortBufInfo[pstCurOutputPort->u8PortId]);
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[pstCurOutputPort->u8PortId])
    {
        return MI_SUCCESS;
    }

    pstDevPass = psNextInputPort->pstDevPass;
    if (MI_SYS_IMPL_IsInternalBusExchgmode(psNextInputPort->eBindType)
        && psNextInputPort->stInferDAGInfo.eInferType != E_INFER_NONE)
    {
        _MI_SYS_INFERGRAPH_OutputTaskDispatchFunc(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);
        if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_SYNC)
        {

            MI_SYS_PASS_KickOffSyncInferencedDevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                              psNextInputPort->pstChnPass->pstDevChn->u16ChannelId);
        }
        else if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_ASYNC)
        {
            MI_SYS_INFERGRAPH_EnsureInputPortFifoEmpty(pstDevPass, psNextInputPort, TRUE);
        }
        else
        {
            MI_SYS_BUG(493);
        }
    }
    return MI_SUCCESS;
}

void MI_SYS_INFERGRAPH_KickoffRealTimeOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *            pstRTInfo,
                                                  MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;

    stInferenceInfo.pstRTInfo             = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_INFERGRAPH_OutputGraphIterator(pstInternalOutputTask->pstChnPass, _MI_SYS_INFERGRAPH_RealtimeBindProcFunc,
                                           &stInferenceInfo, FALSE, FALSE);
}

static MI_S32 _MI_SYS_INFERGRAPH_DmaBasedLowLatencyBindProcFunc(MI_SYS_IMPL_OutputPort_t *pstCurOutputPort,
                                                                MI_SYS_IMPL_InputPort_t *psNextInputPort, void *private_data,
                                                                MI_BOOL bInnerBind)
{
    MI_SYS_IMPL_DevPass_t *                     pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
            .bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u8PortId])
    {
        MI_SYS_BUG_ON(519, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                               .pastOutputPortBufInfo[pstCurOutputPort->u8PortId]);
        if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_HWRING)
        {
            pstDevPass = psNextInputPort->pstDevPass;
            MI_SYS_BUG_ON(525, !(MI_SYS_IMPL_IsLowLatencyKickOff(psNextInputPort->eBindType)
                                 && !MI_SYS_IMPL_IsInternalBusExchgmode(psNextInputPort->eBindType)));
            MI_SYS_PASS_KickOffSyncInferencedDevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                              psNextInputPort->pstChnPass->pstDevChn->u16ChannelId);
        }
        return MI_ERR_SYS_BUF_EMPTY;
    }

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[pstCurOutputPort->u8PortId])
    {
        return MI_SUCCESS;
    }
    if (!MI_SYS_IMPL_IsLowLatencyKickOff(psNextInputPort->eBindType)
        || MI_SYS_IMPL_IsInternalBusExchgmode(psNextInputPort->eBindType))
    {
        return MI_SUCCESS;
    }
    if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_NONE)
    {
        return MI_SUCCESS;
    }

    _MI_SYS_INFERGRAPH_OutputTaskDispatchFunc(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);
    if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_SYNC
        || psNextInputPort->stInferDAGInfo.eInferType == E_INFER_HWRING)
    {
        pstDevPass = psNextInputPort->pstDevPass;
        if (!pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
        {
            MI_SYS_PASS_KickOffSyncInferencedDevPassInputBufs(pstInferenceInfo->pstRTInfo, pstDevPass,
                                                              psNextInputPort->pstChnPass->pstDevChn->u16ChannelId);
        }
    }
    return MI_SUCCESS;
}

void MI_SYS_INFERGRAPH_KickoffDMABasedLowLatencyOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *            pstRTInfo,
                                                            MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;

    stInferenceInfo.pstRTInfo             = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_INFERGRAPH_OutputGraphIterator(pstInternalOutputTask->pstChnPass,
                                           _MI_SYS_INFERGRAPH_DmaBasedLowLatencyBindProcFunc, &stInferenceInfo, FALSE, FALSE);
}

static MI_S32 _MI_SYS_INFERGRAPH_SwdmaPinonBindProcFunc(MI_SYS_IMPL_OutputPort_t *pstCurOutputPort,
                                                        MI_SYS_IMPL_InputPort_t *psNextInputPort, void *private_data,
                                                        MI_BOOL bInnerBind)
{
    MI_SYS_IMPL_DevPass_t *                     pstDevPass;
    MI_SYS_DAG_OutputTask_InferenceInfo_t *pstInferenceInfo = (MI_SYS_DAG_OutputTask_InferenceInfo_t *)private_data;

    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
            .bOutputPortMaskedByFrmrateCtrl[pstCurOutputPort->u8PortId])
    {
        MI_SYS_BUG_ON(581, pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo
                               .pastOutputPortBufInfo[pstCurOutputPort->u8PortId]);
        if (g_stMiSysModRefDbgParam.MI_SYS_DUMP_FrcInputport)
        {
            g_stMiSysModRefDbgParam.MI_SYS_DUMP_FrcInputport(psNextInputPort);
        }
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (!pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u8PortId])
    {
        if (g_stMiSysModRefDbgParam.MI_SYS_DUMP_FrcInputport)
        {
            g_stMiSysModRefDbgParam.MI_SYS_DUMP_FrcInputport(psNextInputPort);
        }
        return MI_ERR_SYS_BUF_EMPTY;
    }
    if (pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[pstCurOutputPort->u8PortId])
    {
        return MI_SUCCESS;
    }

    if (!MI_SYS_IMPL_IsLowLatencyKickOff(psNextInputPort->eBindType))
    {
        if (psNextInputPort->stInferDAGInfo.eInferType == E_INFER_NONE)
        {
            return MI_SUCCESS;
        }
        _MI_SYS_INFERGRAPH_OutputTaskDispatchFunc(pstCurOutputPort, psNextInputPort, private_data, bInnerBind);

    }
    else if (psNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        MI_SYS_BUF_Ref_t *  pstBufRef;
        MI_SYS_BUF_Ref_t *  pstBufTmp;
        MI_SYS_IMPL_InputPort_t *psInputPort;
        MI_SYS_BufInfo_t *  pstOutBufInfo =
            pstInferenceInfo->pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstCurOutputPort->u8PortId];
        MI_SYS_BUF_Ref_t *pstOutBufRef = CAM_OS_CONTAINER_OF(pstOutBufInfo, MI_SYS_BUF_Ref_t, bufinfo);

        pstDevPass = psNextInputPort->pstDevPass;
        CamOsTsemDown(&pstDevPass->pstInputWorkingQueueSemlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &psNextInputPort->stCurWorkingInputQueue, stListInPort)
        {
            if (pstBufRef->pstSrcBufRef == pstOutBufRef)
            {
                psInputPort = (MI_SYS_IMPL_InputPort_t *)pstBufRef->pCBData;
                psInputPort->u32DropCnt++;
                CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
                CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
                MI_SYS_BUF_ReleaseBufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
    }
    return MI_SUCCESS;
}

void MI_SYS_INFERGRAPH_FinishOutputTask(MI_SYS_IMPL_DevPassRTInfo_t *            pstRTInfo,
                                          MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_DAG_OutputTask_InferenceInfo_t stInferenceInfo;
    MI_SYS_IMPL_ModDev_t *                     pstDev = pstInternalOutputTask->pstDevPass->pstModDev;

    MI_SYS_BUG_ON(654, pstInternalOutputTask->pstChnPass->u8PassId >= pstDev->u8DevPassNum);
    MI_SYS_BUG_ON(655, pstInternalOutputTask->stOutputTaskInfo.u16ChnId >= pstDev->u16DevChnNum);

    stInferenceInfo.pstRTInfo             = pstRTInfo;
    stInferenceInfo.pstInternalOutputTask = pstInternalOutputTask;
    _MI_SYS_INFERGRAPH_OutputGraphIterator(pstInternalOutputTask->pstChnPass, _MI_SYS_INFERGRAPH_SwdmaPinonBindProcFunc,
                                           &stInferenceInfo, FALSE, FALSE);
}

void MI_SYS_INFERGRAPH_InitDevPassDAGInfo(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    pstDevPass->stInferDAGInfo.bFinalRenderRootFlag     = TRUE;
    pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode = FALSE;

    CamOsAtomicSet(&pstDevPass->stInferDAGInfo.bindCnt, 0);
    CAM_OS_INIT_LIST_HEAD(&pstDevPass->stInferDAGInfo.stTrackListhead);
}

void MI_SYS_INFERGRAPH_DeInitDevPassDAGInfo(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_SYS_BUG_ON(680, CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt) != 0);
}

void MI_SYS_INFERGRAPH_InitStaticInfo(struct MI_SYS_IMPL_ChnPass_s *pstChnPass)
{
    MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps;

    CamOsMemset(&pstChnPass->stChnPassPerfStatics, 0, sizeof(pstChnPass->stChnPassPerfStatics));
    for (eOps = 0; eOps < E_MI_SYS_CHNOPS_MAX; eOps++)
    {
        pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps].u64MinTimeInUS = -1;
    }
}

void MI_SYS_INFERGRAPH_InitChnPassDAGInfo(struct MI_SYS_IMPL_ChnPass_s *pstChnPass)
{
    CAM_OS_INIT_LIST_HEAD(&pstChnPass->stInferDAGInfo.stTrackListhead);
    pstChnPass->stInferDAGInfo.u32Phase = 0;
    pstChnPass->stInferDAGInfo.u32RootChnIdx = -1;
    pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32CurInferRecordNum = 0;
    pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32InferPulseIndex = 0;
    pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32CurInferRecordNum = 0;
    pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32InferPulseIndex = 0;
    MI_SYS_INFERGRAPH_InitStaticInfo(pstChnPass);
}

void MI_SYS_INFERGRAPH_DeInitChnPassDAGInfo(struct MI_SYS_IMPL_ChnPass_s *pstChnPass)
{
}

void MI_SYS_INFERGRAPH_InitInputPortDAGInfo(struct MI_SYS_IMPL_InputPort_s *pstInputPort)
{
    pstInputPort->stInferDAGInfo.eInferType                          = E_INFER_NONE;
    pstInputPort->stInferDAGInfo.u32LastEnqueuedDMABasedBufPulseIndex = -1;
}

void MI_SYS_INFERGRAPH_DeInitInputPortDAGInfo(struct MI_SYS_IMPL_InputPort_s *pstInputPort)
{
    pstInputPort->stInferDAGInfo.eInferType = E_INFER_NONE;
}

void MI_SYS_INFERGRAPH_UpdateStatTimeInfo(MI_SYS_INFERGRAPH_StatTimeInfo_t *pstStatTimeInfo, MI_U32 u32PipelinelatencyInUS)
{
    pstStatTimeInfo->u64DiffTimeInUS = u32PipelinelatencyInUS;
    pstStatTimeInfo->u64MinTimeInUS = pstStatTimeInfo->u64DiffTimeInUS < pstStatTimeInfo->u64MinTimeInUS ? pstStatTimeInfo->u64DiffTimeInUS : pstStatTimeInfo->u64MinTimeInUS;
    pstStatTimeInfo->u64MaxTimeInUS = pstStatTimeInfo->u64DiffTimeInUS > pstStatTimeInfo->u64MaxTimeInUS ? pstStatTimeInfo->u64DiffTimeInUS : pstStatTimeInfo->u64MaxTimeInUS;
    pstStatTimeInfo->u64SumTimeInUS += pstStatTimeInfo->u64DiffTimeInUS;
    pstStatTimeInfo->u64StatCnt++;
    pstStatTimeInfo->u64AvgTimeInUS = pstStatTimeInfo->u64SumTimeInUS / pstStatTimeInfo->u64StatCnt;
}

void MI_SYS_INFERGRAPH_RecAction(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps, MI_U32 u32InferFrameNumber, MI_SYS_INFERGRAPH_ChnPipeLatency_t *pstChnPipeLatency)
{
    const char *pstrActionName;
    MI_SYS_INFERGRAPH_ChnInferActionRecord_t *pstInferActionRec;
    MI_U32 u32PipelinelatencyInUS;
    MI_S64 s64CurTime;

    pstrActionName = _MI_SYS_IMPL_ChnPassActionName(eOps);
    s64CurTime = _mi_sys_GetBootTimeInNs();
    if (pstChnPipeLatency->s64TaskBufContentTimeStampInNS < s64CurTime)
    {
        u32PipelinelatencyInUS = (s64CurTime - pstChnPipeLatency->s64TaskBufContentTimeStampInNS) / 1000;
    }
    else
    {
        u32PipelinelatencyInUS = 0;
    }

    if (pstRTInfo->bMainWorkerThread)
    {
        pstInferActionRec = &pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec;
    }
    else
    {
        pstInferActionRec = &pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec;
    }

    if (pstRTInfo->u32InferPulseIndex != pstInferActionRec->u32InferPulseIndex)
    {
        pstInferActionRec->u32InferPulseIndex = pstRTInfo->u32InferPulseIndex;
        pstInferActionRec->u32ISRCnt = pstChnPass->pstDevPass->u32ISRCnt;
        pstInferActionRec->u64TotalWorkingMs = CamOsJiffiesToMs(CamOsGetJiffies() - pstChnPass->pstDevPass->u64WorkerThreadStartJiffies);
    }

    MI_SYS_BUG_ON(769, !pstrActionName);
    if (pstInferActionRec->u32CurInferRecordNum >= 16)
    {
        DBG_ERR(772, " [%s]u32CurInferRecordNum %d is larger than maximum count%d for  chn%d pass%d\n", pstRTInfo->au8CommName, pstInferActionRec->u32CurInferRecordNum, 16, pstChnPass->pstDevChn->u16ChannelId, pstChnPass->u8PassId);
        return;
    }

    pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32InferSequenceNumber = pstRTInfo->u32InferSequenceNumber++;
    pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].pstrActionName = pstrActionName;
    pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32InferFrameNumber = u32InferFrameNumber;
    pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32ContentPipeDelayInUS = u32PipelinelatencyInUS;
    DBG_INFO(787, "[%s],u32InferPulseIndex[%u] u32CurInferRecordNum[%u] u32InferSequenceNumber[%u] pstrActionName[%s]\n",
             pstRTInfo->au8CommName, pstInferActionRec->u32InferPulseIndex, pstInferActionRec->u32CurInferRecordNum,
             pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].u32InferSequenceNumber,
             pstInferActionRec->stActionRecords[pstInferActionRec->u32CurInferRecordNum].pstrActionName);
    pstInferActionRec->u32CurInferRecordNum = (pstInferActionRec->u32CurInferRecordNum + 1) % 16;

    if (pstChnPipeLatency->bStartRecording)
    {
        MI_SYS_INFERGRAPH_UpdateStatTimeInfo(&pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps], u32PipelinelatencyInUS);
    }
}

void MI_SYS_INFERGRAPH_OnBind(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(808, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                           || !pstInputPort->pstChnPass
                           || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                           || !pstInputPort->pstChnPass->pstDevChn
                           || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                           || !pstInputPort->pstChnPass->pstDevChn->pstModDev
                           || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = pstInputPort->pstDevPass;
    if (CamOsAtomicIncReturn(&pstDevPass->stInferDAGInfo.bindCnt) == 1)
    {
        pstDevPass->u64LastInputbufProcessTick = CamOsGetJiffies();
    }
    pstInputPort->stInferDAGInfo.eInferType = E_INFER_NONE;
    pstInputPort->pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32CurInferRecordNum = 0;
    pstInputPort->pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32CurInferRecordNum = 0;
    pstOutputPort->pstChnPass->stInferDAGInfo.stDynamicInferMainWorkerActionRec.u32CurInferRecordNum = 0;
    pstOutputPort->pstChnPass->stInferDAGInfo.stDynamicInferAnsyncWorkerActionRec.u32CurInferRecordNum = 0;
    MI_SYS_INFERGRAPH_DetermineDevRoleForCmdq(pstInputPort, pstOutputPort);
}

void MI_SYS_INFERGRAPH_OnUnBind(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_S32            s32BindCnt;

    MI_SYS_BUG_ON(838, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__
                           || !pstInputPort->pstChnPass
                           || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__
                           || !pstInputPort->pstChnPass->pstDevChn
                           || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__
                           || !pstInputPort->pstChnPass->pstDevChn->pstModDev
                           || pstInputPort->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstDevPass = pstInputPort->pstDevPass;
    s32BindCnt = CamOsAtomicDecReturn(&pstDevPass->stInferDAGInfo.bindCnt);
    MI_SYS_BUG_ON(849, s32BindCnt < 0);
    MI_SYS_INFERGRAPH_DetermineDevRoleForCmdq(pstInputPort, pstOutputPort);
}

void MI_SYS_INFERGRAPH_DetermineDevRoleForCmdq(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_SYS_IMPL_DevPass_t *pstPrevDevPass;
    MI_SYS_IMPL_DevPass_t *pstCurDevPass;
    MI_SYS_IMPL_ModDev_t * pstCurModeDev;

    pstCurDevPass  = pstInputPort->pstDevPass;
    pstPrevDevPass = pstOutputPort->pstDevPass;
    pstCurModeDev  = pstCurDevPass->pstModDev;

    if (pstCurDevPass->stPassOpsInfo.NeedIndividualWorkThread)
    {
        pstCurDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive =
            pstCurDevPass->stPassOpsInfo.NeedIndividualWorkThread(pstCurModeDev, NULL, pstCurModeDev->pUsrData);
    }

    if (CamOsAtomicRead(&pstCurDevPass->stInferDAGInfo.bindCnt) == 0
        || pstCurDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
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

        if (!_MI_SYS_IMPL_RejectCmdq(pstCurDevPass))
        {
            pstCurDevPass->stInferDAGInfo.bFinalRenderRootFlag = FALSE;
        }
    }

    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        pstInputPort->stInferDAGInfo.eInferType = E_INFER_HWRING;
    }
    else if (!pstCurDevPass->stInferDAGInfo.bFinalRenderRootFlag
             || (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME && pstPrevDevPass == pstCurDevPass))
    {
        pstInputPort->stInferDAGInfo.eInferType = E_INFER_SYNC;
    }
    else
    {
        pstInputPort->stInferDAGInfo.eInferType = E_INFER_ASYNC;
    }
}
