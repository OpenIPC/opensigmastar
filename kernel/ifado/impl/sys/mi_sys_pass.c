#include "cam_os_wrapper.h"
#include "mi_sys_cmdq.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_pm.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_proc.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_common_param.h"
#include "mi_sys_sram.h"
#include "mi_sys_directbuf_cust_heap.h"
#include "mi_sys_vma.h"
#include "mi_sys_mma.h"
#include "mi_sys_local.h"

#include "mi_sys_pass.h"

#define MI_SYS_MAX_CHN_CNT        72
#define MI_SYS_TASK_NOT_ENQUEUED_JIFFIES 0xf0f
#define MI_SYS_SIDEBAND_MSG_ACKED 0x1000000000000000ULL

#define MI_SYS_SET_BUFFIELD_INFO(v2, chnid, moddev)              \
    do                                                           \
    {                                                            \
        MI_SYS_BufFieldInfo_t stBufFieldInfo;                    \
        stBufFieldInfo.mMagicNum = __MI_SYS_BUFINFO_MAGIC_NUM__; \
        stBufFieldInfo.mChnId = chnid;                           \
        stBufFieldInfo.bChnBuf = 1;                              \
        stBufFieldInfo.mModDev = (MI_VIRT)(moddev);              \
        v2 = *(MI_VIRTx2 *)&stBufFieldInfo;                      \
    } while (0)
#define MI_SYS_ALIGN_CACHELINE(size) \
    (((size) - 1 + CamOsGetCacheLineSize()) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize())

#define MI_SYS_PERF_CALL(line, eOps, pstPerfChnPass, u32LimitNs, call)                                                              \
    do                                                                                                                              \
    {                                                                                                                               \
        MI_U64 u64BegTickInNs = mi_sys_get_boot_time_in_ns();                                                                       \
        MI_U32 u32DiffNs;                                                                                                           \
        MI_U32 OpsDelayTimeMs;                                                                                                      \
        call;                                                                                                                       \
        u32DiffNs = mi_sys_get_boot_time_in_ns() - u64BegTickInNs;                                                                  \
        _MI_SYS_IMPL_StaticChnPassPerf(pstPerfChnPass, eOps, u32DiffNs);                                                            \
        if (u32DiffNs >= 200000000)                                                                                                 \
            DBG_WRN(line, "%s costs %dus[M%d:D%d:P%d]\n", _MI_SYS_IMPL_ChnPass_ActionName(eOps), u32DiffNs / 1000,                  \
                    (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u8DevId,           \
                    (pstPerfChnPass)->pstDevPass->u8PassId);                                                                        \
        else if (u32DiffNs >= (u32LimitNs))                                                                                         \
            DBG_KMSG(line, "%s costs %dus[M%d:D%d:P%d]\n", _MI_SYS_IMPL_ChnPass_ActionName(eOps), u32DiffNs / 1000,                 \
                     (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u8DevId,          \
                     (pstPerfChnPass)->pstDevPass->u8PassId);                                                                       \
        OpsDelayTimeMs = MI_SYS_Proc_GetModuleOpsDelay((pstPerfChnPass)->pstDevPass->pstModDev->eModuleId,                          \
                                                       (pstPerfChnPass)->pstDevPass->pstModDev->u8DevId);                          \
        if (OpsDelayTimeMs)                                                                                                         \
            CamOsMsSleep(OpsDelayTimeMs);                                                                                           \
    } while (0)

#define MI_SYS_INIT_RTINFO(pstRT)                                                   \
    do                                                                              \
    {                                                                               \
        (pstRT)->pCmdInf = NULL;                                                    \
        (pstRT)->pstBarriedDevPass = NULL;                                          \
        CAM_OS_INIT_LIST_HEAD(&(pstRT)->list_of_later_barrier_devpass);             \
        CAM_OS_INIT_LIST_HEAD(&(pstRT)->stDMABasedLowLatencyOutputTaskPendingList); \
        (pstRT)->bRenderDelayProcDevPassPhase = FALSE;                              \
        (pstRT)->pstDelayProcDevPass = NULL;                                        \
        (pstRT)->u32InferPulseIndex = 0;                                            \
        (pstRT)->u32AsyncOutputAccumFrameNumber = 0;                                \
        (pstRT)->u32InferSequenceNumber = 0;                                        \
        CamOsMemset((pstRT)->comm_name, 0, sizeof((pstRT)->comm_name));                  \
    } while (0)
extern CamOsIdr_t g_miSysDevPassIdr;
extern CamOsRwsem_t g_miSysDevPassIdrRWLock;
extern void MI_SYS_ShowAllTask(void);
extern MI_BOOL MI_SYS_Pass_IsUnmapVmallocAddr(void *pVirtAddr);
extern CamOsMemCache_t g_miSysInputtaskinfoCachep;
typedef void (*AllocationOnReleaseCB)(struct MI_SYS_BufferAllocation_s *);
extern CamOsMemCache_t g_miSysOutputtaskinfoCachep;

struct MI_SYS_Pass_TimerMonitorInfo_s
{
    CamOsThread pTask;
    CamOsTimer_t *pCurTimer;
    MI_SYS_DevPass_t *pstDevPass;
};

typedef struct MI_SYS_Pass_TimerMonitorInfo_s MI_SYS_Pass_TimerMonitorInfo_t;

static void _MI_SYS_Pass_SetPollState(MI_SYS_OutputPort_t *pstOutputPort);
static MI_BOOL _MI_SYS_Pass_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort);
static MI_BOOL _MI_SYS_Pass_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort);
static MI_U32 _MI_SYS_Pass_DebugDumpInputTaskFence(MI_SYS_DevPass_t *pstDevPass);
static MI_U32 _MI_SYS_Pass_DebugDumpOutputTaskFence(MI_SYS_DevPass_t *pstDevPass);
static void _MI_SYS_Pass_AddToListTail(MI_SYS_Buf_Ref_t *pstBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
static void _MI_SYS_Pass_AddToListHead(MI_SYS_Buf_Ref_t *pstNewBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
static void _MI_SYS_Pass_FlushNReleaseBuf(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlush);
static MI_SYS_OutputPort_t *_MI_SYS_Pass_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);
static MI_SYS_InputPort_t *_MI_SYS_Pass_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);
static MI_S32 _MI_SYS_Pass_InputPortFinishBuf(MI_SYS_Buf_Ref_t *pstBufRef, mi_sys_TaskStatus_e eTaskStatus);
static void _MI_SYS_Pass_OuputportWrapperAllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
static MI_S32 _MI_SYS_Pass_OutputPortRewindBuf(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bDirectTask);
static MI_S32 _MI_SYS_Pass_OutputPortFinishBuf(mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask, MI_SYS_Buf_Ref_t *pstBufRef);
static MI_PHY _MI_SYS_Pass_GetDirectBufPhyAddr(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId, MI_BOOL bInputPort);
static MI_BOOL _MI_SYS_Pass_IsInputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static MI_BOOL _MI_SYS_Pass_IsOutputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static MI_U32 _MI_SYS_Pass_GetDirectBufSize(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId, MI_BOOL bInputPort);
static void _MI_SYS_Pass_FillDirectBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bInputPort, MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId);
static MI_SYS_FrameData_PhySignalType _MI_SYS_Pass_GetFramePhySignalType(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator);
static void _MI_SYS_Pass_InputPortDirectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
static void _MI_SYS_Pass_OutputPortDirectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
static MI_S32 _MI_SYS_Pass_InsertDirectBufinfo(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DirectBufInfo_t *pstDirectBufInfo);
static MI_SYS_BufInfo_t *_MI_SYS_Pass_GetDircetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_DirectBufInfo_t *pstDirectBufInfo);
static MI_BOOL _MI_SYS_Pass_IsNeedAllocOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
static MI_SYS_BufInfo_t *_MI_SYS_Pass_GetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_Buf_ParaInfo_t *pstBufParaInfo);
static MI_BOOL _MI_SYS_Pass_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf);
static MI_S32 _MI_SYS_Pass_PrepareOutputTaskBuf(mi_sys_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig);
static MI_S32 _MI_SYS_Pass_FinishAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask);
static MI_S32 _MI_SYS_Pass_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_TaskStatus_e eTaskStatus);
static MI_S32 _MI_SYS_Pass_RewindAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static MI_BOOL _MI_SYS_Pass_IsInputPortInInputTask(MI_SYS_InputPort_t *pstInputPort, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static MI_BOOL _MI_SYS_Pass_IsOutputPortInOutputTask(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static MI_BOOL _MI_SYS_Pass_IsInputTaskHwringOrRealtimeType(mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask);
static MI_BOOL _MI_SYS_Pass_IsOutputTaskHwringOrRealtimeType(mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask);
static MI_BOOL _MI_SYS_Pass_InputTaskMayHang(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static MI_BOOL _MI_SYS_Pass_OutputTaskMayHang(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static MI_BOOL _MI_SYS_Pass_OutputTaskLostReceiver(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static MI_S64 _MI_SYS_Pass_CalcBufPending(MI_SYS_DevPass_t *pstDevPass);
static void _MI_SYS_UpdateInterval(MI_SYS_DevPass_t *pstDevPass);
static MI_BOOL _MI_SYS_Pass_TryDequeueInputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bForceCheck);
static void _MI_SYS_Pass_CheckSwitchCmdqNolock(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush);
static void _MI_SYS_Pass_CheckTaskStatus(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo);
static MI_BOOL _MI_SYS_Pass_AddDevPassToLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask, MI_U32 u32InferFrameNumber, MI_SYS_ChnPipeLatency_t *pstChnPipeLatency);
static void _MI_SYS_Pass_RemoveDevPassFromLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass);
static MI_U16 _MI_SYS_Pass_GetNextSWFence(mi_sys_DevPassRTInfo_t *pstRTInfo);
static mi_sys_TaskStatus_e _MI_SYS_Pass_KickOffInputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static mi_sys_InternalChnInputTaskInfo_t *_MI_SYS_Pass_BuildChnInputTask(MI_SYS_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U16 u16ChannelId, MI_U32 u32InferFrameNumber, MI_BOOL *pbNeedRewindTask);
static MI_BOOL _MI_SYS_Pass_KickOffDevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota);
static void _MI_SYS_Pass_RescursivelyKickoffDMABasedSyncInferOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo);
static void _MI_SYS_Pass_ProcessDelayTasksnKickOff(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask);
static void _MI_SYS_Pass_ApplyEnqueueBufToCurWorkingQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier, MI_SYS_Buf_Ref_t *pstTempBufRef);
static MI_BOOL _MI_SYS_Pass_IsChnOuputPortUsed(MI_SYS_ChnPass_t *pstChnPass);
static void _MI_SYS_Pass_UpdateDevChnVirtRunCount(MI_SYS_ModDev_t *pstModDev, MI_SYS_DevChn_t *pstDevChn);
static void _MI_SYS_Pass_WorkerThreadTimeoutMonitor(void *data);
static MI_BOOL _MI_SYS_Pass_MainWorkerThreadHasJobs(MI_SYS_DevPass_t *pstDevPass, MI_U32 lastISRCnt, MI_BOOL *pbBufTaskPending);
static MI_BOOL _MI_SYS_Pass_SelfThreadDrive(MI_SYS_DevPass_t *pstDevPass);
static void _MI_SYS_Pass_SetCmdqIntfIfNeeded(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static MI_BOOL _MI_SYS_Pass_IsConcurrentTasksExceedMaxCnt(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static MI_BOOL _MI_SYS_Pass_TryDequeueOutputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bForceCheck);
static MI_S32 _MI_SYS_Pass_ForceDropAllBufInQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);

mi_sys_Allocator_t *gp_miSysPstDirectBufAllocator;
struct CamOsListHead_t g_miSysDirectBufInfoList;
CamOsMutex_t g_miSysDirectBufInfoListMute;
CamOsTsem_t g_miSysGlobalDevLastCmdqLock;
MI_BOOL g_bStrSuspendPreparing;
#define MI_SYS_PASS_SET_GLOBAL_SEQNUM(pstRef, pstPort)                                                                                           \
    do                                                                                                                                           \
    {                                                                                                                                            \
        (pstRef)->bufinfo.u32SequenceNumber = (pstPort)->pstDevPass->pu32OutputPortsSequenceNumber[(pstPort)->u8PortId];                         \
        (pstPort)->pstDevPass->pu32OutputPortsSequenceNumber[(pstPort)->u8PortId]++;                                                             \
        if ((pstPort)->pstDevPass->pu32OutputPortsSequenceNumber[(pstPort)->u8PortId] == (MI_U32)-1)                                             \
            (pstPort)->pstDevPass->pu32OutputPortsSequenceNumber[(pstPort)->u8PortId] = 0;                                                       \
    } while (0)

#define MI_SYS_PASS_MARK_INPLACE(pstRef)                                                                                                        \
    do                                                                                                                                          \
    {                                                                                                                                           \
        if ((pstRef)->pstBufAllocation && (pstRef)->pstBufAllocation->ops.OnRelease == _MI_SYS_Pass_OuputportWrapperAllocationOnRelease)        \
        {                                                                                                                                       \
            MI_SYS_OutputPort_t *pstOutputPortTmp = (pstRef)->pstBufAllocation->private2;                                                       \
                                                                                                                                                \
            if (pstOutputPortTmp && pstOutputPortTmp->u32MagicNumber == __MI_SYS_OUTPORT_MAGIC_NUM__)                                           \
            {                                                                                                                                   \
                (pstRef)->pstBufAllocation->bInplaceBuf = TRUE;                                                                                 \
                CamOsAtomicIncReturn(&pstOutputPortTmp->InplaceCnt);                                                                            \
            }                                                                                                                                   \
        }                                                                                                                                       \
    } while (0)

#define MI_SYS_PASS_PRINT_CMDQ(PRINT, line, pstPass, pstRT)                                                                                       \
    PRINT(line, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%px] pCmdInf[0x%px]\n", __FUNCTION__, line, (pstPass)->pstModDev->eModuleId,           \
          (pstPass)->pstModDev->u8DevId, (pstPass)->u8PassId, (pstPass)->pstLastCmdQ, (pstRT)->pCmdInf)

#define MI_SYS_PEER_DEV(pstPort) ((pstPort)->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev)

extern CamOsTsem_t g_miSysGlobalSramInfo;


MI_U32 MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_Ref_t *pstTempBufRef;

    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->pstDevPass->cur_working_input_queue, list_in_pass)
    {
        if (pstBufRef->pCBData == pstInputPort)
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    return u32Count;
}

MI_U32 MI_SYS_Pass_GetWorkingInputTaskCnt(MI_SYS_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask;

    CamOsTsemDown(&pstInputPort->pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstInputPort->pstDevPass->input_working_tasklist, list_in_work_queue)
    {
        if (_MI_SYS_Pass_IsInputPortInInputTask(pstInputPort, pstInputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_task_semlock);
    return u32Count;
}

MI_U32 MI_SYS_Pass_GetLazzyRewindInputTaskCnt(MI_SYS_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask;

    CamOsTsemDown(&pstInputPort->pstDevPass->lazzy_rewind_inputtask_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstInputPort->pstDevPass->lazzy_rewind_inputtask_list, list_in_work_queue)
    {
        if (_MI_SYS_Pass_IsInputPortInInputTask(pstInputPort, pstInputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->lazzy_rewind_inputtask_semlock);
    return u32Count;
}

MI_U32 MI_SYS_Pass_GetWorkingOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_U32 u32Count = 0;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTempOutputTask;

    CamOsTsemDown(&pstOutputPort->pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstOutputPort->pstDevPass->output_working_tasklist, list_in_work_queue)
    {
        if (_MI_SYS_Pass_IsOutputPortInOutputTask(pstOutputPort, pstOutputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstOutputPort->pstDevPass->output_task_semlock);
    return u32Count;
}

MI_U32 MI_SYS_Pass_GetFinishedOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_U32 u32Count = 0;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTempOutputTask;

    CamOsTsemDown(&pstOutputPort->pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstOutputPort->pstDevPass->output_finished_tasklist, list_in_work_queue)
    {
        if (_MI_SYS_Pass_IsOutputPortInOutputTask(pstOutputPort, pstOutputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstOutputPort->pstDevPass->output_task_semlock);
    return u32Count;
}

void MI_SYS_Pass_InputPortOnUserInjectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(0xe8, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->usrInputPortBufQueueInjectBufCnt);
    MI_SYS_BUG_ON(0xec, val < 0);
    CamOsConditionWakeUpAll(&pstInputPort->inputBufCntWaitqueue);
    if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) + val == 0)
        CamOsConditionWakeUpAll(&pstInputPort->stTcondWaitBufClear);
}

void MI_SYS_Pass_InputPortOnPipeInBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(0xf8, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->usrInputPortBufQueuePipeInBufCnt);
    MI_SYS_BUG_ON(0xfc, val < 0);
    if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) + val == 0)
        CamOsConditionWakeUpAll(&pstInputPort->stTcondWaitBufClear);
}

static void _MI_SYS_Pass_SetPollState(MI_SYS_OutputPort_t *pstOutputPort)
{
    if (pstOutputPort && pstOutputPort->pstPollFile)
    {
        CamOsTsemDown(&pstOutputPort->stReservedSemlock);
        MI_COMMON_WakeUpClient(&pstOutputPort->pstPollFile);
        CamOsTsemUp(&pstOutputPort->stReservedSemlock);
    }
}

static MI_BOOL _MI_SYS_Pass_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUG_ON(0x10f, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    DBG_INFO(0x110, "pstOutputPort:%px, pstChnPass%px, pstDevChn%px bChnEnable[%u] bPortEnable[%u]\n", pstOutputPort, pstOutputPort->pstChnPass,
             pstOutputPort->pstChnPass->pstDevChn, pstOutputPort->pstChnPass->pstDevChn->bChnEnable, pstOutputPort->bPortEnable);
    return pstOutputPort->pstChnPass->pstDevChn->bChnEnable && pstOutputPort->bPortEnable;
}

static MI_BOOL _MI_SYS_Pass_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(0x118, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    DBG_INFO(0x119, "pstInputPort:%px, pstChnPass%px, pstDevChn%px bChnEnable[%u] bPortEnable[%u]\n", pstInputPort, pstInputPort->pstChnPass,
             pstInputPort->pstChnPass->pstDevChn, pstInputPort->pstChnPass->pstDevChn->bChnEnable, pstInputPort->bPortEnable);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

static MI_BOOL _MI_SYS_Pass_IsOutputPortBindEnabled(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_BOOL bPeerEnable = TRUE;
    MI_SYS_InputPort_t *pstPeerInputPort;

    MI_SYS_BUG_ON(0x124, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPeerInputPort, &pstOutputPort->stBindPeerInputPortList, stBindRelationShipList)
    {
        MI_SYS_BUG_ON(0x12b, !pstPeerInputPort || !pstPeerInputPort->pstChnPass || !pstPeerInputPort->pstChnPass->pstDevChn);
        if (pstPeerInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            CamOsTsemDown(&pstPeerInputPort->stPortSateSemlock);
            bPeerEnable = pstPeerInputPort->bPortPrepared & pstPeerInputPort->bBindValid;
            CamOsTsemUp(&pstPeerInputPort->stPortSateSemlock);
            break;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    return pstOutputPort->pstChnPass->pstDevChn->bChnEnable && pstOutputPort->bPortEnable && bPeerEnable;
}

static MI_U32 _MI_SYS_Pass_DebugDumpInputTaskFence(MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;
    MI_U32 index = 0;
    int i;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue)
    {
        MI_SYS_Buf_Ref_t *pstBufRef;

        for (i = 0; i < pstDevPass->u8InputPortNum; i++)
        {
            if (!pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
                continue;

            pstBufRef = CAM_OS_CONTAINER_OF(pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo);
            if (!pstCurInputTask->bFenceDone)
                DBG_WRN(0x14f, "[%d:%px %px] fence%u pulseindex%d\n", index, pstCurInputTask, pstCurInputTask->stInputTaskInfo.pInputTaskDrvPrivData,
                        pstCurInputTask->u16SWKickOffFence, pstBufRef->u32EnqueueInferPulseIndex);
            index++;
        }
    }
    MI_SYS_BUG_ON(0x157, index == 0);
    return index;
}

static MI_U32 _MI_SYS_Pass_DebugDumpOutputTaskFence(MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    MI_U32 index = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
    {
        DBG_WRN(0x162, "[%d:%px %px] fence%u\n", index, pstCurOutputTask, pstCurOutputTask->stOutputTaskInfo.pOutputTaskDrvPrivData, pstCurOutputTask->u16SWKickOffFence);
        index++;
    }
    return index;
}

void MI_SYS_Pass_DupBufrefIntoOutputDrvBkRefQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_Buf_Ref_t *pstNewBufRef;
    MI_BOOL isOutputEnabled;

    MI_SYS_BUG_ON(0x16e, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x16f, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x171, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x173, !pstBufRef);

    isOutputEnabled = _MI_SYS_Pass_IsOutputPortEnabled(pstOutputPort);
    if (isOutputEnabled && pstOutputPort->u8DrvBkRefFifoDepth)
    {
        pstNewBufRef = MI_SYS_Buf_DupBufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (pstNewBufRef)
            MI_SYS_Buf_AddToQueueTail(pstNewBufRef, &pstOutputPort->stDrvBkRefFifoQueue);
    }

    while (!isOutputEnabled || pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count > pstOutputPort->u8DrvBkRefFifoDepth)
    {
        MI_SYS_Buf_Ref_t *pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue);

        if (!pstTmpBufRef)
            break;
        MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
    }
}

void MI_SYS_Pass_DupBufrefIntoInputDrvBkRefQueue(MI_SYS_InputPort_t *pstInputPort, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_Buf_Ref_t *pstNewBufRef;
    MI_BOOL isInputEnabled;

    MI_SYS_BUG_ON(0x194, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x195, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x197, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x199, !pstBufRef);

    isInputEnabled = _MI_SYS_Pass_IsInputPortEnabled(pstInputPort);
    if (isInputEnabled && pstInputPort->u8DrvBkRefFifoDepth)
    {
        pstNewBufRef = MI_SYS_Buf_DupBufref(pstBufRef, NULL, NULL, pstInputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (pstNewBufRef)
            MI_SYS_Buf_AddToQueueTail(pstNewBufRef, &pstInputPort->stDrvBkRefFifoQueue);
    }

    while (!isInputEnabled || pstInputPort->stDrvBkRefFifoQueue.queue_buf_count > pstInputPort->u8DrvBkRefFifoDepth)
    {
        MI_SYS_Buf_Ref_t *pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstInputPort->stDrvBkRefFifoQueue);

        if (!pstTmpBufRef)
            break;
        MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
    }
}

void MI_SYS_Pass_DupBufrefIntoOutputFifoQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_Buf_Ref_t *pstNewBufRef;
    int iValidFifoCnt;

    MI_SYS_BUG_ON(0x1b8, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x1b9, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x1bb, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x1bd, !pstBufRef);

    iValidFifoCnt = pstOutputPort->u8UsrFifoCount - CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
    if (iValidFifoCnt > 0 && _MI_SYS_Pass_IsOutputPortEnabled(pstOutputPort))
    {
        if (pstOutputPort->pstUserPort)
        {
            if (!MI_SYS_Frc_RcAcceptBufDispatch(pstOutputPort->pstUserPort))
                return;
            MI_SYS_Frc_StepRcBufDispatch(pstOutputPort->pstUserPort);
        }

        pstNewBufRef = MI_SYS_Buf_DupBufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(0x1d6, "MI_SYS_Buf_DupBufref_into_output_fifo_queue no mem!\n");
            return;
        }

        MI_SYS_Buf_AddToQueueTail(pstNewBufRef, &pstOutputPort->stUsrGetFifoBufQueue);
        pstOutputPort->u32UsrGetFifoBufQueueAddCnt++;
        while (pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count > iValidFifoCnt)
        {
            MI_SYS_Buf_Ref_t *pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue);

            if (!pstTmpBufRef)
                return;
            MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
            pstOutputPort->u32UsrGetFifoBufQueueDiscardCnt++;
        }

        if (pstOutputPort->pstUserPort)
            MI_SYS_Frc_CalcInputPortFrameRate(pstOutputPort->pstUserPort, E_MI_SYS_FRC_OBTAIN);
        _MI_SYS_Pass_SetPollState(pstOutputPort);
    }
    else
    {
        MI_SYS_Buf_Ref_t *pstTmpBufRef;

        while ((pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
            MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
    }
}

void MI_SYS_Pass_DupBufrefIntoBindInQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_Buf_Ref_t *pstNewBufRef;
    MI_SYS_Buf_Ref_t *pstTmpBufRef;

    MI_SYS_BUG_ON(0x1ff, !pstIntputPort || pstIntputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x200, !pstIntputPort->pstChnPass || pstIntputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x202, !pstIntputPort->pstChnPass->pstDevChn || pstIntputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x204, !pstBufRef);

    if (_MI_SYS_Pass_IsInputPortEnabled(pstIntputPort) && pstIntputPort->bNeedLockBindIn)
    {
        pstNewBufRef = MI_SYS_Buf_DupBufref(pstBufRef, NULL, NULL, pstIntputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(0x20f, "MI_SYS_Buf_DupBufref_into_BindIn_queue no mem!\n");
            return;
        }

        MI_SYS_Buf_AddToQueueTail(pstNewBufRef, &pstIntputPort->stDumpBindInBufQueue);
        while (pstIntputPort->stDumpBindInBufQueue.queue_buf_count > 1)
        {
            pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstIntputPort->stDumpBindInBufQueue);
            MI_SYS_BUG_ON(0x219, !pstTmpBufRef);
            MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
        }
    }
    else
    {
        while (1)
        {
            pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstIntputPort->stDumpBindInBufQueue);
            if (!pstTmpBufRef)
                return;
            MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
        }
    }
}

void MI_SYS_Pass_DupBufrefIntoInjectQueue(MI_SYS_InputPort_t *pstIntputPort, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_Buf_Ref_t *pstNewBufRef;
    MI_SYS_Buf_Ref_t *pstTmpBufRef;

    MI_SYS_BUG_ON(0x230, !pstIntputPort || pstIntputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x231, !pstIntputPort->pstChnPass || pstIntputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x233, !pstIntputPort->pstChnPass->pstDevChn || pstIntputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x235, !pstBufRef);

    if (_MI_SYS_Pass_IsInputPortEnabled(pstIntputPort) && pstIntputPort->bNeedLockInject)
    {
        pstNewBufRef = MI_SYS_Buf_DupBufref(pstBufRef, NULL, NULL, pstIntputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(0x240, "MI_SYS_Buf_DupBufref_into_BindIn_queue no mem!\n");
            return;
        }

        MI_SYS_Buf_AddToQueueTail(pstNewBufRef, &pstIntputPort->stDumpInjectBufQueue);
        while (pstIntputPort->stDumpInjectBufQueue.queue_buf_count > 1)
        {
            pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstIntputPort->stDumpInjectBufQueue);
            MI_SYS_BUG_ON(0x24a, !pstTmpBufRef);
            MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
        }
    }
    else
    {
        while (1)
        {
            pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstIntputPort->stDumpInjectBufQueue);
            if (!pstTmpBufRef)
                return;
            MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
        }
    }
}

static void _MI_SYS_Pass_AddToListTail(MI_SYS_Buf_Ref_t *pstBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pNewList;
    struct CamOsListHead_t *pCurList;
    MI_SYS_Buf_Ref_t *pstCurBuf;

    for (pCurList = pListHead->pPrev; pCurList != pListHead; pCurList = pCurList->pPrev)
    {
        pstCurBuf = (MI_SYS_Buf_Ref_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(0x266, bCheckChnIdCoherence && pstCurBuf->u16ChannelId != pstBufRef->u16ChannelId);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS >= pstCurBuf->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    pNewList = (struct CamOsListHead_t *)((char *)pstBufRef + nlist_mem_offset);
    pCurList->pNext->pPrev = pNewList;
    pNewList->pNext = pCurList->pNext;
    pCurList->pNext = pNewList;
    pNewList->pPrev = pCurList;
}

static void _MI_SYS_Pass_AddToListHead(MI_SYS_Buf_Ref_t *pstNewBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pNewList;
    struct CamOsListHead_t *pCurList;
    MI_SYS_Buf_Ref_t *pstCurBuf;

    CAM_OS_LIST_FOR_EACH(pCurList, pListHead)
    {
        pstCurBuf = (MI_SYS_Buf_Ref_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(0x27d, bCheckChnIdCoherence && pstCurBuf->u16ChannelId != pstNewBufRef->u16ChannelId);
        if (pstCurBuf->uTimeStamp.s64FireTimeStampInNS >= pstNewBufRef->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    pNewList = (struct CamOsListHead_t *)((char *)pstNewBufRef + nlist_mem_offset);
    pCurList->pPrev->pNext = pNewList;
    pNewList->pPrev = pCurList->pPrev;
    pNewList->pNext = pCurList;
    pCurList->pPrev = pNewList;
}

MI_S32 MI_SYS_Pass_InputPortRewindBuf(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bDirectTask)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(0x290, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x291, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x293, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x295, pstInputPort->pstChnPass->pstDevChn->u16ChannelId != pstBufRef->u16ChannelId);
    DBG_INFO(0x297, "pstBufRef:%px, pstBufAllocation:%px\n", pstBufRef, pstBufRef->pstBufAllocation);

    if (_MI_SYS_Pass_IsInputPortEnabled(pstInputPort))
    {
        CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
        if (bDirectTask)
        {
            _MI_SYS_Pass_AddToListHead(pstBufRef, &pstInputPort->pstDevPass->direct_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_pass), FALSE);
            _MI_SYS_Pass_AddToListHead(pstBufRef, &pstInputPort->direct_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_port), TRUE);
        }
        else
        {
            _MI_SYS_Pass_AddToListHead(pstBufRef, &pstInputPort->pstDevPass->cur_working_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_pass), FALSE);
            _MI_SYS_Pass_AddToListHead(pstBufRef, &pstInputPort->cur_working_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_port), TRUE);
        }
        CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    }
    else
    {
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    pstInputPort->u32RewindCnt++;
    return MI_SUCCESS;
}

static void _MI_SYS_Pass_FlushNReleaseBuf(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlush)
{
    if (bFlush)
    {
        if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
        {
            if (pstBufRef->bufinfo.stRawData.p64VirAddr && pstBufRef->bufinfo.stRawData.u32ContentSize)
                MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stRawData.p64VirAddr,
                                         MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stRawData.u32ContentSize));
        }
        else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
        {
        }
        else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            int i;

            for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
            {
                if (pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].ePhySignalType != REALTIME_FRAME_DATA
                    && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0]
                    && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize)
                    MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0],
                                             MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize));
            }
        }
        else
        {
            if (pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA && pstBufRef->bufinfo.stFrameData.p64VirAddr[0]
                && pstBufRef->bufinfo.stFrameData.u32BufSize)
                MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameData.p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameData.u32BufSize));
        }
    }
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
}

static MI_SYS_OutputPort_t *_MI_SYS_Pass_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(0x2e8, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x2e9, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(0x2ea, u16ChnId >= pstModDev->u16DevChnNum);
    DBG_INFO(0x2ec, "u16ChnId:%d, u8PassId:%d, u8PortId:%d\n", u16ChnId, u8PassId, u8PortId);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(0x2ef, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x2f0, pstModDev->u8DevPassNum == 0);
    MI_SYS_BUG_ON(0x2f8, u8PassId >= pstModDev->u8DevPassNum);

    pstChnPass = &pstDevChn->astChnPass[u8PassId];
    MI_SYS_BUG_ON(0x2fc, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x2fd, u8PortId >= pstChnPass->u8OutputPortNum);
    pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
    MI_SYS_BUG_ON(0x300, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    return pstOutputPort;
}

static MI_SYS_InputPort_t *_MI_SYS_Pass_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(0x30d, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x30e, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(0x30f, u16ChnId >= pstModDev->u16DevChnNum);
    DBG_INFO(0x311, "u16ChnId:%d, u8PassId:%d, u8PortId:%d\n", u16ChnId, u8PassId, u8PortId);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(0x314, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x315, pstModDev->u8DevPassNum == 0);
    MI_SYS_BUG_ON(0x31d, u8PassId >= pstModDev->u8DevPassNum);

    pstChnPass = &pstDevChn->astChnPass[u8PassId];
    MI_SYS_BUG_ON(0x321, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x322, u8PortId >= pstChnPass->u8InputPortNum);
    pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
    MI_SYS_BUG_ON(0x325, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    return pstInputPort;
}

static MI_S32 _MI_SYS_Pass_InputPortFinishBuf(MI_SYS_Buf_Ref_t *pstBufRef, mi_sys_TaskStatus_e eTaskStatus)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(0x32e, !pstInputPort);
    MI_SYS_BUG_ON(0x32f, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    DBG_INFO(0x330, "pstBufAllocation:%px\n", pstBufRef->pstBufAllocation);
    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    if (eTaskStatus == E_MI_SYS_TASK_DONE)
        MI_SYS_Pass_DupBufrefIntoInputDrvBkRefQueue(pstInputPort, pstBufRef);
    _MI_SYS_Pass_FlushNReleaseBuf(pstBufRef, !pstInputPort->bEnableUserPicture);
    if (eTaskStatus == E_MI_SYS_TASK_DONE)
        pstInputPort->u32FinishCnt++;
    else
        pstInputPort->u32DropCnt++;
    return MI_SUCCESS;
}

void MI_SYS_Pass_OnAllocationFreeCB(MI_SYS_BufferAllocation_t *allocation)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)allocation->private2;
    mi_sys_BindChnPort_t stChnPort;
    MI_SYS_BufInfo_t *pstBufInfo = &allocation->stBufInfo;
    MI_S32 s32DevPassIdr = allocation->s32DevPassIdr;
    void *pVirtAddr;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev;
    MI_BOOL bNeedWakeupWorkThread;

    MI_SYS_BUG_ON(0x358, !pstOutputPort);
    MI_SYS_BUG_ON(0x359, !pstBufInfo);

    CamOsRwsemDownRead(&g_miSysDevPassIdrRWLock);
    pstDevPass = CamOsIdrFind(&g_miSysDevPassIdr, s32DevPassIdr);
    if (!pstDevPass)
    {
        CamOsRwsemUpRead(&g_miSysDevPassIdrRWLock);
        return;
    }
    if (MI_SYS_Pass_IsUnmapVmallocAddr(pstOutputPort))
    {
        CamOsRwsemUpRead(&g_miSysDevPassIdrRWLock);
        return;
    }
    if (pstOutputPort->pstDevPass != pstDevPass)
    {
        CamOsRwsemUpRead(&g_miSysDevPassIdrRWLock);
        return;
    }

    if (pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_ERR(0x372, "In %s, output magic number[0x%08x] incorrect, maybe you meet race condition between dev unregister & buf release!!!\n", __FUNCTION__,
                pstOutputPort->u32MagicNumber);
        CamOsRwsemUpRead(&g_miSysDevPassIdrRWLock);
        return;
    }

    MI_SYS_BUG_ON(0x37c, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;
    MI_SYS_BUG_ON(0x380, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstOutputPort->pstChnPass->pstDevChn->pstModDev;
    MI_SYS_BUG_ON(0x383, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    if (pstDevPass->stPassOpsInfo.OnOutputPortBufRelease)
    {
        stChnPort.eModId = pstModDev->eModuleId;
        stChnPort.u8DevId = pstModDev->u8DevId;
        stChnPort.u16ChnId = pstDevChn->u16ChannelId;
        stChnPort.u8PortId = pstOutputPort->u8PortId;
        stChnPort.u8PassId = pstOutputPort->pstChnPass->u8PassId;
        MI_SYS_BUG_ON(0x38c, stChnPort.u8PortId >= MI_SYS_MAX_OUTPUT_PORT_CNT);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
        {
            pVirtAddr = allocation->ops.vmap_kern(allocation);
            MI_SYS_BUG_ON(0x390, !pVirtAddr);
            pstBufInfo->stMetaData.p64VirAddr = (MI_VIRT)pVirtAddr;
        }

        pstDevPass->stPassOpsInfo.OnOutputPortBufRelease(pstModDev, &stChnPort, pstBufInfo);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
        {
            allocation->ops.vunmap_kern(allocation);
            pstBufInfo->stMetaData.p64VirAddr = 0;
        }
    }

    if (allocation->bInplaceBuf)
        CamOsAtomicDecReturn(&pstOutputPort->InplaceCnt);
    bNeedWakeupWorkThread = CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf) >= pstOutputPort->u8OutputPortBufCntQuota;
    CamOsAtomicDecReturn(&pstOutputPort->totalOutputPortInUsedBuf);
    if (bNeedWakeupWorkThread)
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstOutputPort->pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstOutputPort->pstDevPass->output_thread_waitqueue);
    }
    CamOsRwsemUpRead(&g_miSysDevPassIdrRWLock);
}

static void _MI_SYS_Pass_OuputportWrapperAllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    AllocationOnReleaseCB func = (AllocationOnReleaseCB)pst_allocation->private1;

    MI_SYS_BUG_ON(0x3b6, pst_allocation->ops.OnRelease != _MI_SYS_Pass_OuputportWrapperAllocationOnRelease);
    MI_SYS_BUG_ON(0x3b7, func == NULL);
    pst_allocation->ops.OnRelease = func;
    MI_SYS_Pass_OnAllocationFreeCB(pst_allocation);
    pst_allocation->ops.OnRelease(pst_allocation);
}

static MI_S32 _MI_SYS_Pass_OutputPortRewindBuf(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bDirectTask)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(0x3c2, !pstBufRef);
    pstOutputPort = (MI_SYS_OutputPort_t *)pstBufRef->pCBData;
    MI_SYS_BUG_ON(0x3c4, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (((pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME && pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA
          && pstBufRef->bufinfo.stFrameData.ePhylayoutType != AUTOSYNC_FRAME_DATA)
         || (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
             && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType != REALTIME_FRAME_DATA))
        && !bDirectTask)
    {
        MI_SYS_BUG_ON(0x3dd, !pstBufRef->pstBufAllocation);
        if (!pstBufRef->bInplaceProcess && pstBufRef->pstBufAllocation->ops.OnRelease == _MI_SYS_Pass_OuputportWrapperAllocationOnRelease
            && pstBufRef->pstBufAllocation->private1)
        {
            pstBufRef->pstBufAllocation->ops.OnRelease = (AllocationOnReleaseCB)pstBufRef->pstBufAllocation->private1;
            pstBufRef->pstBufAllocation->private1 = NULL;
            pstBufRef->pstBufAllocation->private2 = NULL;
            CamOsAtomicDecReturn(&pstOutputPort->totalOutputPortInUsedBuf);
        }
    }
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
    pstOutputPort->u32RewindCnt++;
    return MI_SUCCESS;
}

MI_SYS_Buf_Ref_t *MI_SYS_Pass_AllocBufDefaultPolicy(struct MI_SYS_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, OnBufRefRelFunc onRelCB, void *pCBData, MI_U8 *buf_name, MI_SYS_Buf_ParaInfo_t *pstBufParaInfo)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;
    MI_SYS_ModDev_t *pstModDev;
    MI_VIRTx2 v2BufInfo;

    MI_SYS_BUG_ON(0x3f9, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x3fa, !pstBufConfig);
    MI_SYS_BUG_ON(0x3fb, !pstBufExtraConf);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(0x3fe, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    MI_SYS_SET_BUFFIELD_INFO(v2BufInfo, pstDevChn->u16ChannelId, pstDevChn->pstModDev);

    pBufAllocation = MI_SYS_Mma_AllocFromMmaAllocators(pstDevChn->pu8MMAHeapName, (const char *)buf_name, pstBufConfig, pstBufExtraConf, NULL, v2BufInfo);
    if (!pBufAllocation && pstDevChn->pu8MMAHeapName && !CamOsStrncmp(pstDevChn->pu8MMAHeapName, "MMU_MMA", CamOsStrlen("MMU_MMA")))
        pBufAllocation = MI_SYS_Mma_AllocFromMmaAllocators(NULL, (const char *)buf_name, pstBufConfig, pstBufExtraConf, NULL, v2BufInfo);

    if (!pBufAllocation)
    {
        DBG_WRN(0x40a, "Can't Find Buf Allocation Error\n");
        return NULL;
    }

    pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, pstBufConfig, onRelCB, pCBData, pstDevChn->u16ChannelId, pstBufParaInfo);
    if (!pstBufRef)
    {
        pBufAllocation->ops.OnRelease(pBufAllocation);
        DBG_ERR(0x412, "Create BufRef Faild\n");
        return NULL;
    }
    pBufAllocation->stBufInfo.eDataSource = pstDevChn->pstModDev->eModuleId;
    MI_SYS_BUG_ON(0x418, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) != 1);
    return pstBufRef;
}

MI_S32 MI_SYS_Pass_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U8 u8BkRefFifoDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(0x422, "");
    pstOutputPort = _MI_SYS_Pass_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);

    if (u8BkRefFifoDepth > pstOutputPort->u8OutputPortBufCntQuota - 1)
    {
        DBG_EXIT_ERR(0x429, "u8BkRefFifoDepth:%d ,u8OutputPortBufCntQuota:%d\n", u8BkRefFifoDepth, pstOutputPort->u8OutputPortBufCntQuota);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort->u8DrvBkRefFifoDepth = u8BkRefFifoDepth;
    while (pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count > pstOutputPort->u8DrvBkRefFifoDepth)
    {
        pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue);
        MI_SYS_BUG_ON(0x434, !pstBufRef);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    DBG_EXIT_OK(0x438, "");
    return ret;
}

MI_S32 MI_SYS_Pass_EnsureInportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U8 u8BkRefFifoDepth)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(0x444, "");
    pstInputPort = _MI_SYS_Pass_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);

    pstInputPort->u8DrvBkRefFifoDepth = u8BkRefFifoDepth;
    while (pstInputPort->stDrvBkRefFifoQueue.queue_buf_count > pstInputPort->u8DrvBkRefFifoDepth)
    {
        pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstInputPort->stDrvBkRefFifoQueue);
        MI_SYS_BUG_ON(0x44e, !pstBufRef);
        MI_SYS_Buf_ReleaseBufref(pstBufRef);
    }
    DBG_EXIT_OK(0x453, "");
    return ret;
}

static MI_S32 _MI_SYS_Pass_OutputPortFinishBuf(mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(0x461, !pstOutputPort);
    MI_SYS_BUG_ON(0x462, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (pstBufRef->pstBufAllocation && pstBufRef->pstBufAllocation->ops.shrink_content)
        pstBufRef->pstBufAllocation->ops.shrink_content(pstBufRef->pstBufAllocation);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.p64VirAddr)
            MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stRawData.p64VirAddr, MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stRawData.u32BufSize));
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0] && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize)
                MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0], MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize));
        }
    }
    else
    {
        if (pstBufRef->bufinfo.stFrameData.p64VirAddr[0] && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_Vma_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameData.p64VirAddr[0], MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameData.u32BufSize));
    }

    if (!((pstBufRef->bufinfo.u64SidebandMsg >> 59) & 1))
        pstBufRef->bufinfo.u64SidebandMsg = 0;

    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask
        && (!pstOutputPort->bEnableLowLatency || CAM_OS_TEST_BIT(pstOutputPort->u8PortId, pstInternalOutputTask->stOutputTaskInfo.bPartialDone)))
        MI_SYS_Pass_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);
    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask)
        MI_SYS_Pass_DupBufrefIntoOutputDrvBkRefQueue(pstOutputPort, pstBufRef);
    pstOutputPort->u32FinishCnt++;
    return MI_SUCCESS;
}

static MI_PHY _MI_SYS_Pass_GetDirectBufPhyAddr(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId, MI_BOOL bInputPort)
{
    MI_PHY phyCurAddr = 0;
    MI_SYS_BufConf_t *pstBufConf;

    if (bInputPort)
        pstBufConf = &pstDirectBufTask->stInputPortBufConf[u8PortId];
    else
        pstBufConf = &pstDirectBufTask->stOutputPortBufConf[u8PortId];
    MI_SYS_BUG_ON(0x4c0, !pstBufConf);

    if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FRAME)
        phyCurAddr = pstBufConf->stFrameMetaCfg.phyAddr[0];
    else if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FBC)
        phyCurAddr = pstBufConf->stFbcCfg.phyAddr[0];
    return phyCurAddr;
}

static MI_BOOL _MI_SYS_Pass_IsInputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    if (pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf)
    {
        MI_SYS_DevPass_t *pstDevPass = pstInputTask->pstDevPass;
        MI_SYS_ModDev_t *pstModDev;

        MI_SYS_BUG_ON(0x4d6, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON(0x4d8, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        DBG_ERR(0x4d9, "[thread:%d] pstRTInfo:pCmdInf[0x%px] pstInputTask:pKickoffCmdInf[0x%px] mod[%u] dev[%u] pass[%u]\n", CamOsThreadGetID(), pstRTInfo->pCmdInf,
                pstInputTask->pKickoffCmdInf, pstModDev->eModuleId, pstModDev->u8DevId, pstDevPass->u8PassId);
        CamOsCallStack();
        MI_SYS_BUG_ON(0x4df, pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf);
    }

    if (!pstInputTask->pKickoffCmdInf)
        return TRUE;
    if (!pstInputTask->bFenceDone)
        pstInputTask->bFenceDone = MI_SYS_Cmdq_IsSWFenceDone(pstInputTask->pKickoffCmdInf, pstInputTask->u16SWKickOffFence);
    return pstInputTask->bFenceDone;
}

static MI_BOOL _MI_SYS_Pass_IsOutputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    if (pstRTInfo->pCmdInf != pstOutputTask->pKickoffCmdInf)
    {
        MI_SYS_DevPass_t *pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_ModDev_t *pstModDev;

        MI_SYS_BUG_ON(0x4f5, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON(0x4f7, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        DBG_ERR(0x4f8, "[thread:%d] pstRTInfo:pCmdInf[0x%px] pstOutputTask:pKickoffCmdInf[0x%px] mod[%u] dev[%u] pass[%u]\n", CamOsThreadGetID(), pstRTInfo->pCmdInf,
                pstOutputTask->pKickoffCmdInf, pstModDev->eModuleId, pstModDev->u8DevId, pstDevPass->u8PassId);
        CamOsCallStack();
        MI_SYS_BUG_ON(0x4fe, pstRTInfo->pCmdInf != pstOutputTask->pKickoffCmdInf);
    }

    if (!pstOutputTask->pKickoffCmdInf)
        return TRUE;
    if (!pstOutputTask->bFenceDone)
        pstOutputTask->bFenceDone = MI_SYS_Cmdq_IsSWFenceDone(pstOutputTask->pKickoffCmdInf, pstOutputTask->u16SWKickOffFence);
    return pstOutputTask->bFenceDone;
}

static MI_U32 _MI_SYS_Pass_GetDirectBufSize(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId, MI_BOOL bInputPort)
{
    MI_U32 u32Size = 0;
    MI_SYS_BufConf_t *pstBufConf;

    if (bInputPort)
        pstBufConf = &pstDirectBufTask->stInputPortBufConf[u8PortId];
    else
        pstBufConf = &pstDirectBufTask->stOutputPortBufConf[u8PortId];
    MI_SYS_BUG_ON(0x51a, !pstBufConf);

    switch (pstBufConf->eBufType)
    {
        case E_MI_SYS_BUFDATA_FRAME:
            u32Size = pstBufConf->stFrameMetaCfg.u32BufSize;
            break;
        case E_MI_SYS_BUFDATA_FBC:
            u32Size = pstBufConf->stFbcCfg.u32BufSize;
            break;
        default:
            break;
    }
    return u32Size;
}

static void _MI_SYS_Pass_FillDirectBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bInputPort, MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId)
{
    MI_PHY phyCurAddr = 0;

    MI_SYS_BUG_ON(0x52b, !pstBufInfo);
    MI_SYS_BUG_ON(0x52c, !pstDirectBufTask);
    phyCurAddr = _MI_SYS_Pass_GetDirectBufPhyAddr(pstDirectBufTask, u8PortId, bInputPort);
    if (bInputPort)
        MI_SYS_Buf_MgrFillBufinfo(pstBufInfo, &pstDirectBufTask->stInputPortBufConf[u8PortId], NULL, &phyCurAddr, 1);
    else
        MI_SYS_Buf_MgrFillBufinfo(pstBufInfo, &pstDirectBufTask->stOutputPortBufConf[u8PortId], NULL, &phyCurAddr, 1);
}

static MI_SYS_FrameData_PhySignalType _MI_SYS_Pass_GetFramePhySignalType(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator)
{
    struct CamOsListHead_t *pos;
    MI_SYS_FrameData_PhySignalType ePhySignalType = NORMAL_FRAME_DATA;

    *ppstHWRingBufCusBufAllocator = NULL;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            ePhySignalType = REALTIME_FRAME_DATA;
            break;
        }
        else if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            ePhySignalType = RINGBUF_FRAME_DATA;
            *ppstHWRingBufCusBufAllocator = pstOutputPort->pstDevPass->pstModDev->pstHWRingBufCusBufAllocator;
            if (!*ppstHWRingBufCusBufAllocator)
                DBG_ERR(0x553, "Please configure the HW ring private Pool !!!\n");
            break;
        }
    }
    return ePhySignalType;
}

void MI_SYS_Pass_SetBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear)
{
    MI_SYS_BUG_ON(0x563, !pstDstConf);
    if (bClear)
        pstDstConf->bClearPadding |= 0x10;
}

MI_SYS_DirectBufInfo_t *MI_SYS_Pass_FindDirectBufInfoByAddr(MI_BOOL bInputPortId, MI_U8 u8PortId, MI_SYS_BufInfo_t *pstBufInfo)
{
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *q;
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_PHY phyAddr = 0;
    MI_U32 u32SeqNum;

    switch (pstBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            phyAddr = pstBufInfo->stRawData.phyAddr;
            break;
        case E_MI_SYS_BUFDATA_FRAME:
            phyAddr = pstBufInfo->stFrameData.phyAddr[0];
            break;
        case E_MI_SYS_BUFDATA_META:
            phyAddr = pstBufInfo->stMetaData.phyAddr;
            break;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            phyAddr = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
            break;
        case E_MI_SYS_BUFDATA_FBC:
            phyAddr = pstBufInfo->stFbcData.phyAddr[0];
            break;
        default:
            MI_SYS_BUG(0x589);
            break;
    }
    u32SeqNum = pstBufInfo->u32SequenceNumber;

    CamOsMutexLock(&g_miSysDirectBufInfoListMute);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_miSysDirectBufInfoList)
    {
        MI_PHY phyCurAddr;

        pstDirectBufInfo = CAM_OS_CONTAINER_OF(pos, MI_SYS_DirectBufInfo_t, list_in_DirectInfoQueue);
        MI_SYS_BUG_ON(0x592, pstDirectBufInfo->u32MagicNumber != 0x0454534b);
        phyCurAddr = _MI_SYS_Pass_GetDirectBufPhyAddr(&pstDirectBufInfo->stDirectBufTask, u8PortId, bInputPortId);
        if (phyCurAddr == phyAddr && pstDirectBufInfo->u32SequenceNumber == u32SeqNum)
        {
            CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
            return pstDirectBufInfo;
        }
    }
    CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
    return NULL;
}

static void _MI_SYS_Pass_InputPortDirectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(0x5a4, !pstInputPort);
    MI_SYS_BUG_ON(0x5a5, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    pstDirectBufInfo = MI_SYS_Pass_FindDirectBufInfoByAddr(TRUE, pstInputPort->u8PortId, &pstBufRef->bufinfo);
    if (pstDirectBufInfo)
    {
        if (CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0)
        {
            if (pstDirectBufInfo->bBlock)
            {
                CamOsConditionWakeUpAll(&pstDirectBufInfo->pstDevPass->directbuftask_waitqueue);
            }
            else
            {
                MI_SYS_BUG_ON(0x5b3, CamOsAtomicDecReturn(&pstInputPort->pstChnPass->atomDoDirectCnt) < 0);
                CamOsMutexLock(&g_miSysDirectBufInfoListMute);
                CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
                CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
                CamOsMemRelease(pstDirectBufInfo);
            }
        }
    }
    else
    {
        DBG_WRN(0x5be, "direct buf has been free ?\n");
    }
}

static void _MI_SYS_Pass_OutputPortDirectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(0x5c6, !pstOutputPort);
    MI_SYS_BUG_ON(0x5c7, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    pstDirectBufInfo = MI_SYS_Pass_FindDirectBufInfoByAddr(FALSE, pstOutputPort->u8PortId, &pstBufRef->bufinfo);
    if (pstDirectBufInfo)
    {
        if (CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0)
        {
            if (pstDirectBufInfo->bBlock)
            {
                CamOsConditionWakeUpAll(&pstDirectBufInfo->pstDevPass->directbuftask_waitqueue);
            }
            else
            {
                MI_SYS_BUG_ON(0x5d5, CamOsAtomicDecReturn(&pstOutputPort->pstChnPass->atomDoDirectCnt) < 0);
                CamOsMutexLock(&g_miSysDirectBufInfoListMute);
                CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
                CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
                CamOsMemRelease(pstDirectBufInfo);
            }
        }
    }
    else
    {
        DBG_WRN(0x5e0, "direct buf has been free ?\n");
    }
}

static MI_S32 _MI_SYS_Pass_InsertDirectBufinfo(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DirectBufInfo_t *pstDirectBufInfo)
{
    MI_SYS_DevPass_t *pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_Ref_t *apstBufRef[MI_SYS_MAX_INPUT_PORT_CNT] = {NULL};
    MI_U32 u32InputPortId;
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    for (u32InputPortId = 0; u32InputPortId < pstChnPass->u8InputPortNum; u32InputPortId++)
    {
        if (!_MI_SYS_Pass_GetDirectBufPhyAddr(&pstDirectBufInfo->stDirectBufTask, u32InputPortId, TRUE))
            continue;

        pstInputPort = &pstChnPass->pstInputPorts[u32InputPortId];
        pBufAllocation = gp_miSysPstDirectBufAllocator->ops->alloc(gp_miSysPstDirectBufAllocator, "directbuf_in",
                                                                   &pstDirectBufInfo->stDirectBufTask.stInputPortBufConf[u32InputPortId], &pstInputPort->stInputBufExtraConf, NULL);
        if (!pBufAllocation)
            continue;

        pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, &pstDirectBufInfo->stDirectBufTask.stInputPortBufConf[u32InputPortId], _MI_SYS_Pass_InputPortDirectBufRefRelFunc,
                                            pstInputPort, pstChnPass->pstDevChn->u16ChannelId, NULL);
        if (!pstBufRef)
        {
            DBG_ERR(0x602, "create bufref fail\n");
            pBufAllocation->ops.OnRelease(pBufAllocation);
            CamOsAtomicIncReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
            while (u32InputPortId--)
            {
                pstBufRef = apstBufRef[u32InputPortId];
                if (pstBufRef)
                {
                    CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                    CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
                    MI_SYS_Buf_ReleaseBufref(pstBufRef);
                }
            }
            CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            return MI_ERR_SYS_FAILED;
        }

        apstBufRef[u32InputPortId] = pstBufRef;
        _MI_SYS_Pass_FillDirectBufinfo(&pstBufRef->bufinfo, TRUE, &pstDirectBufInfo->stDirectBufTask, u32InputPortId);
        pstBufRef->bufinfo.u32SequenceNumber = pstDirectBufInfo->u32SequenceNumber;
        pstBufRef->uTimeStamp.s64FireTimeStampInNS = mi_sys_get_boot_time_in_ns();
        pstBufRef->u32EnqueueInferPulseIndex = (MI_U32)-1;
        _MI_SYS_Pass_AddToListHead(pstBufRef, &pstDevPass->direct_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_pass), FALSE);
        _MI_SYS_Pass_AddToListHead(pstBufRef, &pstInputPort->direct_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_port), TRUE);
        CamOsAtomicIncReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
        s32Ret = MI_SUCCESS;
    }
    CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);

    if (s32Ret == MI_SUCCESS)
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
    }
    return s32Ret;
}

static MI_SYS_BufInfo_t *_MI_SYS_Pass_GetDircetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_DirectBufInfo_t *pstDirectBufInfo)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;
    MI_U8 u32OutputPortId = pstOutputPort->u8PortId;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    _MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstOutputPort->stUserOutPutBufExtraRequirements);

    if (!pstDirectBufInfo || !_MI_SYS_Pass_GetDirectBufSize(&pstDirectBufInfo->stDirectBufTask, u32OutputPortId, FALSE))
        return NULL;

    pBufAllocation = gp_miSysPstDirectBufAllocator->ops->alloc(gp_miSysPstDirectBufAllocator, "directbuf_out",
                                                               &pstDirectBufInfo->stDirectBufTask.stOutputPortBufConf[u32OutputPortId], &stBufExtraConf, NULL);
    if (!pBufAllocation)
        return NULL;

    pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, &pstDirectBufInfo->stDirectBufTask.stOutputPortBufConf[u32OutputPortId], _MI_SYS_Pass_OutputPortDirectBufRefRelFunc,
                                        pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, NULL);
    if (!pstBufRef)
    {
        pBufAllocation->ops.OnRelease(pBufAllocation);
        return NULL;
    }

    _MI_SYS_Pass_FillDirectBufinfo(&pstBufRef->bufinfo, FALSE, &pstDirectBufInfo->stDirectBufTask, u32OutputPortId);
    pstBufRef->bufinfo.u32SequenceNumber = pstDirectBufInfo->u32SequenceNumber;
    CamOsAtomicIncReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
    return &pstBufRef->bufinfo;
}

MI_S32 MI_SYS_Pass_DoDirectBufTask(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_S32 ret = MI_SUCCESS;
    static MI_U32 u32SeqNum = 0;

    DBG_ENTER(0x65d, "");
    pstModDev = (MI_SYS_ModDev_t *)pstDirectBufTask->miSysDrvHandle;
    MI_SYS_BUG_ON(0x65f, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    pstChnPass = &pstModDev->astDevChn[pstDirectBufTask->u16ChnId].astChnPass[pstDirectBufTask->u8PassId];
    MI_SYS_BUG_ON(0x661, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = &pstModDev->pstDevPasses[pstDirectBufTask->u8PassId];

    pstDirectBufInfo = CamOsMemAlloc(sizeof(MI_SYS_DirectBufInfo_t));
    if (!pstDirectBufInfo)
    {
        DBG_ERR(0x667, "alloc MI_SYS_DirectBufInfo_t fail\n");
        return MI_ERR_SYS_NOMEM;
    }

    pstDirectBufInfo->u32MagicNumber = 0x0454534b;
    pstDirectBufInfo->pstDevPass = pstDevPass;
    memcpy(&pstDirectBufInfo->stDirectBufTask, pstDirectBufTask, sizeof(MI_SYS_DirectBufTask_t));
    if (!pstDirectBufTask->u8InputPortCnt)
        pstDirectBufInfo->eInputTaskStatus = E_MI_SYS_TASK_DONE;
    if (!pstDirectBufTask->u8OutputPortCnt)
        pstDirectBufInfo->eOutputTaskStatus = E_MI_SYS_TASK_DONE;
    CamOsAtomicSet(&pstDirectBufInfo->s32DirectBufInfoRefCnt, 0);

    if (!gp_miSysPstDirectBufAllocator)
        gp_miSysPstDirectBufAllocator = MI_SYS_Directbuf_HeapAllocatorCreate();

    CamOsMutexLock(&g_miSysDirectBufInfoListMute);
    if (++u32SeqNum == (MI_U32)-1)
        u32SeqNum = 0;
    pstDirectBufInfo->u32SequenceNumber = u32SeqNum;
    CAM_OS_LIST_ADD_TAIL(&pstDirectBufInfo->list_in_DirectInfoQueue, &g_miSysDirectBufInfoList);
    CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);

    pstDirectBufInfo->bBlock = s32TimeOutMs != 0;
    CamOsAtomicIncReturn(&pstChnPass->atomDoDirectCnt);
    ret = _MI_SYS_Pass_InsertDirectBufinfo(pstChnPass, pstDirectBufInfo);
    if (ret == MI_SUCCESS && s32TimeOutMs)
    {
        do
        {
            CamOsConditionTimedWait(&pstDevPass->directbuftask_waitqueue, CamOsAtomicRead(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0, 100);
        } while (CamOsAtomicRead(&pstDirectBufInfo->s32DirectBufInfoRefCnt) > 0);

        if (pstDirectBufInfo->eInputTaskStatus != E_MI_SYS_TASK_DONE || pstDirectBufInfo->eOutputTaskStatus != E_MI_SYS_TASK_DONE)
            ret = MI_ERR_SYS_FAILED;
    }

    if (ret != MI_SUCCESS || s32TimeOutMs)
    {
        MI_SYS_BUG_ON(0x6ba, CamOsAtomicDecReturn(&pstChnPass->atomDoDirectCnt) < 0);
        CamOsMutexLock(&g_miSysDirectBufInfoListMute);
        CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
        CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
        CamOsMemRelease(pstDirectBufInfo);
    }
    return ret;
}

void MI_SYS_Pass_OutputPortOnBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;
    MI_S32 s32Cnt;

    MI_SYS_BUG_ON(0x6c8, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        DBG_INFO(0x6cd, "fr:%p", pstBufRef->bufinfo.stMetaData.pVirAddr);
        CamOsMemRelease(pstBufRef->bufinfo.stMetaData.pVirAddr);
    }
    if (pstBufRef->pstBufAllocation)
        pstBufRef->pstBufAllocation->stBufInfo.u64SidebandMsg = pstBufRef->bufinfo.u64SidebandMsg;
    s32Cnt = CamOsAtomicDecReturn(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
    pstBufRef->bInplaceProcess = FALSE;
    MI_SYS_BUG_ON(0x6d9, s32Cnt < 0);
    if (s32Cnt == 0)
        CamOsConditionWakeUpAll(&pstOutputPort->stTcondWaitBufClear);
}

static MI_BOOL _MI_SYS_Pass_IsNeedAllocOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_BOOL bHwRingBind = FALSE;
    MI_BOOL bRealtimeBind = FALSE;
    MI_U32 u32ValidFifoCnt;
    struct CamOsListHead_t *pos;

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(0x6ef, !pstCurInputPort || pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(0x6f0, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            bRealtimeBind = TRUE;
            break;
        }
        else if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            bHwRingBind = TRUE;
            break;
        }
    }
    bHwRingBind |= bRealtimeBind;

    if (CamOsAtomicRead(&pstOutputPort->pstChnPass->atomChnBufQueuePipeBufCnt) >= pstOutputPort->pstChnPass->u8MaxEnqueueTasks && !bHwRingBind)
    {
        DBG_INFO(0x702, "cannot enqueue more than 2 tasks at one time!\n");
        pstOutputPort->u32GetIntoMaxCnt++;
        return FALSE;
    }

    if (!bHwRingBind)
    {
        if (pstOutputPort->u8OutputPortBufCntQuota == 0)
        {
            DBG_WRN(0x70b,
                    "eModuleId:%d, u8DevId:%d, u8PortId:%d, u8OutputPortBufCntQuota %d \n"
                    "Don't use SetChnOutputPortDepth(0,0), and to use SetChnOutputPortDepth(0, 4).\n",
                    pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->u8PortId,
                    pstOutputPort->u8OutputPortBufCntQuota);
        }
        MI_SYS_BUG_ON(0x711, pstOutputPort->u8OutputPortBufCntQuota == 0);

        if (CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf) >= pstOutputPort->u8OutputPortBufCntQuota + CamOsAtomicRead(&pstOutputPort->InplaceCnt)
            || CamOsAtomicRead(&pstOutputPort->InplaceCnt) >= pstOutputPort->u8OutputPortBufCntQuota)
        {
            if (g_stMiSysModRefDbgParam.MI_SYS_Dump_Frc_Outputport)
                g_stMiSysModRefDbgParam.MI_SYS_Dump_Frc_Outputport(pstOutputPort);
            pstOutputPort->u32GetIntoTotalCnt++;
            return FALSE;
        }
    }

    u32ValidFifoCnt = pstOutputPort->u8UsrFifoCount - CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
    if (u32ValidFifoCnt)
    {
        if (pstOutputPort->pstUserPort)
        {
            if (MI_SYS_Frc_RcAcceptBufAlloc(pstOutputPort->pstUserPort))
            {
                MI_SYS_Frc_StepRcBufAlloc(pstOutputPort->pstUserPort);
                bNeedAllocBuf = TRUE;
            }
            else
            {
                MI_SYS_Frc_StepRcBufDispatch(pstOutputPort->pstUserPort);
                MI_SYS_Frc_StepRcBufAlloc(pstOutputPort->pstUserPort);
            }
        }
        else if (u32ValidFifoCnt != pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count || !pstOutputPort->bUserFIFOBlockMode)
        {
            bNeedAllocBuf = TRUE;
        }
    }

    MI_SYS_Frc_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_APPLY);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(0x747, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (MI_SYS_Frc_RcAcceptBufAlloc(pstCurInputPort))
            bNeedAllocBuf = TRUE;
        MI_SYS_Frc_StepRcBufAlloc(pstCurInputPort);
        if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            _MI_SYS_IMPL_MergeBufExtraRequirement(pstBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
            pstOutputPort->bClearWholeBuf |= pstCurInputPort->bClearWholeBuf;
        }
    }

    if (!bNeedAllocBuf)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            MI_SYS_Frc_StepRcBufDispatch(pstCurInputPort);
        }
        pstOutputPort->u32GetIntoFrcCnt++;
    }
    return bNeedAllocBuf;
}

static MI_SYS_BufInfo_t *_MI_SYS_Pass_GetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_Buf_ParaInfo_t *pstBufParaInfo)
{
    MI_SYS_DevChn_t *pstDevChn;
    struct CamOsListHead_t *pos;
    MI_SYS_BufferAllocation_t *pBufAllocation = NULL;
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;
    MI_BOOL bHwAutosyncBind = FALSE;
    MI_BOOL bUseGlobalSequenceNumber = FALSE;
    MI_BOOL bSideBandMsgSetted = FALSE;
    MI_U64 u64SidebandMsg = 0;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SYS_FrameData_PhySignalType ePhySignalType;
    MI_SYS_Buf_FrameSpecial_t stFrameDataInfo[2];
    MI_U8 u8FrameCnt;

    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    _MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstOutputPort->stUserOutPutBufExtraRequirements);
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;
    pstOutputPort->u32GetTotalCnt++;

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    if (!_MI_SYS_Pass_IsNeedAllocOutputPortBuf(pstOutputPort, pstBufConfig, &stBufExtraConf))
    {
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        *pbBlockedByRateCtrl = !CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) || pstOutputPort->pstDevPass->u8InputPortNum;
        return NULL;
    }

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            bUseGlobalSequenceNumber = TRUE;
            bHwAutosyncBind = TRUE;
        }
        else if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            bUseGlobalSequenceNumber = TRUE;
        }
        if (pstCurInputPort->u64SidebandMsg)
        {
            if (!bSideBandMsgSetted)
            {
                u64SidebandMsg = pstCurInputPort->u64SidebandMsg;
                bSideBandMsgSetted = TRUE;
            }
            else if (u64SidebandMsg != pstCurInputPort->u64SidebandMsg)
            {
                u64SidebandMsg = 0;
            }
        }
    }
    *pbBlockedByRateCtrl = FALSE;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        mi_sys_Allocator_t *pstHWRingBufCusBufAllocator;

        ePhySignalType = _MI_SYS_Pass_GetFramePhySignalType(pstOutputPort, &pstHWRingBufCusBufAllocator);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        MI_SYS_Pass_SetBufClearFlag(&stBufExtraConf, pstOutputPort->bClearWholeBuf);
        if (ePhySignalType == REALTIME_FRAME_DATA)
        {
            pstBufRef = MI_SYS_Buf_CreateRealtimeBufref(pstBufConfig, MI_SYS_Pass_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId,
                                                        &stBufExtraConf, pstBufParaInfo);
            if (!pstBufRef)
            {
                DBG_ERR(0x7d9, "Create RealTime Meta Data Buffer Reference Faild\n");
                return NULL;
            }
            goto GOT_BUF;
        }
        else if (ePhySignalType == RINGBUF_FRAME_DATA)
        {
            if (!pstHWRingBufCusBufAllocator)
                return NULL;
            pBufAllocation = pstHWRingBufCusBufAllocator->ops->alloc(pstHWRingBufCusBufAllocator, "HWRingBuf", pstBufConfig, &stBufExtraConf, NULL);
            if (!pBufAllocation)
                return NULL;
            goto CREATE_BUFREF;
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        pstBufRef = MI_SYS_Buf_CreateMetaBufref(pstBufConfig, MI_SYS_Pass_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstBufRef)
        {
            DBG_ERR(0x803, "Get Meta Data Buffer Faild\n");
            return NULL;
        }
        goto GOT_BUF;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        mi_sys_Allocator_t *pstHWRingBufCusBufAllocator;

        ePhySignalType = _MI_SYS_Pass_GetFramePhySignalType(pstOutputPort, &pstHWRingBufCusBufAllocator);
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        MI_SYS_Pass_SetBufClearFlag(&stBufExtraConf, pstOutputPort->bClearWholeBuf);
        if (ePhySignalType == REALTIME_FRAME_DATA)
        {
            pstBufRef = MI_SYS_Buf_CreateRealtimeBufref(pstBufConfig, MI_SYS_Pass_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId,
                                                        &stBufExtraConf, pstBufParaInfo);
            if (!pstBufRef)
            {
                DBG_ERR(0x817, "Create RealTime Meta Data Buffer Reference Faild\n");
                return NULL;
            }
            goto GOT_BUF;
        }
        for (u8FrameCnt = 0; u8FrameCnt < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum; u8FrameCnt++)
            MI_SYS_Buf_MgrGetSize(pstBufConfig, &stBufExtraConf, &stFrameDataInfo[u8FrameCnt], u8FrameCnt);
    }
    else
    {
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    }

    if (pstOutputPort->pstOutputBufAllocator)
    {
        MI_SYS_SET_BUFFIELD_INFO(pstOutputPort->pstOutputBufAllocator->v2Private, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->pstDevPass->pstModDev);
        pBufAllocation = pstOutputPort->pstOutputBufAllocator->ops->alloc(pstOutputPort->pstOutputBufAllocator, (const char *)pstOutputPort->u8PortBufName, pstBufConfig,
                                                                          &stBufExtraConf, NULL);
        if (!pBufAllocation)
        {
            pstOutputPort->u32GetIntoMmaLackCnt++;
            return NULL;
        }
    }

    CamOsTsemDown(&pstOutputPort->stCusBufAllocatorSemlock);
    if (pstOutputPort->pstCusBufAllocator)
    {
        if (pBufAllocation)
            pBufAllocation->ops.OnRelease(pBufAllocation);
        MI_SYS_SET_BUFFIELD_INFO(pstOutputPort->pstCusBufAllocator->v2Private, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->pstDevPass->pstModDev);
        pBufAllocation = pstOutputPort->pstCusBufAllocator->ops->alloc(pstOutputPort->pstCusBufAllocator, (const char *)pstOutputPort->u8PortBufName, pstBufConfig, &stBufExtraConf,
                                                                       NULL);
        if (!pBufAllocation)
        {
            pstOutputPort->u32GetIntoMmaLackCnt++;
            CamOsTsemUp(&pstOutputPort->stCusBufAllocatorSemlock);
            return NULL;
        }
    }
    CamOsTsemUp(&pstOutputPort->stCusBufAllocatorSemlock);

    if (!pBufAllocation)
    {
        pstBufRef = MI_SYS_Pass_AllocBufDefaultPolicy(pstDevChn, pstBufConfig, &stBufExtraConf, MI_SYS_Pass_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->u8PortBufName,
                                                      pstBufParaInfo);
        if (!pstBufRef)
        {
            pstOutputPort->u32GetIntoMmaLackCnt++;
            CamOsPrintf(KERN_WARNING "Get Buffer Faild, modId=%d, devId=%d, chnId=%d, portId=%d\n", pstDevChn->pstModDev->eModuleId, pstDevChn->pstModDev->u8DevId,
                        pstDevChn->u16ChannelId, pstOutputPort->u8PortId);
            return NULL;
        }
        goto GOT_BUF;
    }

CREATE_BUFREF:
    pBufAllocation->stBufInfo.eDataSource = pstOutputPort->pstDevPass->pstModDev->eModuleId;
    pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, pstBufConfig, MI_SYS_Pass_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId,
                                        pstBufParaInfo);
    if (!pstBufRef)
    {
        pBufAllocation->ops.OnRelease(pBufAllocation);
        DBG_ERR(0x872, "Create BufRef Error in %s\n", __FUNCTION__);
        return NULL;
    }

GOT_BUF:
    pstBufRef->bufinfo.eDataSource = pstOutputPort->pstDevPass->pstModDev->eModuleId;
    MI_SYS_Frc_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
    if (pstBufRef->pstBufAllocation)
    {
        pstBufRef->pstBufAllocation->private1 = pstBufRef->pstBufAllocation->ops.OnRelease;
        pstBufRef->pstBufAllocation->private2 = pstOutputPort;
        pstBufRef->pstBufAllocation->s32DevPassIdr = pstOutputPort->pstDevPass->s32DevPassIdr;
        pstBufRef->pstBufAllocation->ops.OnRelease = _MI_SYS_Pass_OuputportWrapperAllocationOnRelease;
        CamOsAtomicIncReturn(&pstOutputPort->totalOutputPortInUsedBuf);
        if (pstBufConfig->u32Flags & MI_SYS_MAP_VA)
            MI_SYS_Vma_MapKernVa(pstBufRef->pstBufAllocation, &pstBufRef->bufinfo, FALSE);
        MI_SYS_BUG_ON(0x897, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) != 1);
    }
    MI_SYS_BUG_ON(0x89a, u64SidebandMsg & (1ULL << 59));
    pstBufRef->bufinfo.u64SidebandMsg = u64SidebandMsg;
    pstBufRef->u32ExtFlag = pstBufConfig->u32Flags;
    pstBufRef->u16ChannelId = pstDevChn->u16ChannelId;
    if (bHwAutosyncBind)
        pstBufRef->bufinfo.stFrameData.ePhylayoutType = AUTOSYNC_FRAME_DATA;
    if (bUseGlobalSequenceNumber)
    {
        MI_SYS_PASS_SET_GLOBAL_SEQNUM(pstBufRef, pstOutputPort);
    }
    else
    {
        pstBufRef->bufinfo.u32SequenceNumber = pstOutputPort->u32SequenceNumber++;
        if (pstOutputPort->u32SequenceNumber == (MI_U32)-1)
            pstOutputPort->u32SequenceNumber = 0;
    }
    return &pstBufRef->bufinfo;
}

MI_S32 MI_SYS_Pass_ExchangeBufInfo(MI_SYS_EXCHANGE_BUFINFO_TYPE_e eBufInfoType, MI_U64 u64Data, MI_VIRTx2 v2Private)
{
    MI_SYS_BufferAllocation_t *pstAllocation;
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    MI_SYS_Mma_Allocator_t *pstChildAllocator;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *q;
    struct CamOsListHead_t *childpos;
    struct CamOsListHead_t *childq;

    if (eBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY)
    {
        pstAllocation = MI_SYS_Mma_FindAllocationByPa(u64Data);
        if (pstAllocation)
        {
            MI_SYS_Mma_ExchangeBufInfo(pstAllocation, v2Private);
        }
        else
        {
            DBG_ERR(0x8d0, "find_allocation_by_pa fail phyAddr=0x%llx\n", u64Data);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }
    else if (eBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE)
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
            MI_SYS_BUG_ON(0x8db, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
            MI_SYS_Chunk_ExchangeBufinfo(&pstMmaAllocator->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (void *)(MI_VIRT)u64Data);
            CAM_OS_LIST_FOR_EACH_SAFE(childpos, childq, &pstMmaAllocator->children_list)
            {
                pstChildAllocator = CAM_OS_CONTAINER_OF(childpos, MI_SYS_Mma_Allocator_t, list);
                MI_SYS_BUG_ON(0x8e0, pstChildAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
                MI_SYS_Chunk_ExchangeBufinfo(&pstChildAllocator->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (void *)(MI_VIRT)u64Data);
            }
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_Pass_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf)
{
    MI_BOOL bValid = TRUE;
    MI_U8 i;

    switch (pstBufConf->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            return pstBufConf->stRawCfg.u32Size != 0;
        case E_MI_SYS_BUFDATA_META:
            return pstBufConf->stMetaCfg.u32Size != 0;
        case E_MI_SYS_BUFDATA_FRAME:
            return pstBufConf->stFrameCfg.u16Width != 0 && pstBufConf->stFrameCfg.u16Height != 0
                   && pstBufConf->stFrameCfg.eFrameScanMode < E_MI_SYS_FRAME_SCAN_MODE_MAX && pstBufConf->stFrameCfg.eFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            MI_SYS_BUG_ON(0x900, pstBufConf->stMultiPlaneCfg.u8SubPlaneNum > MI_SYS_MAX_SUB_PLANE_CNT);
            for (i = 0; i < pstBufConf->stMultiPlaneCfg.u8SubPlaneNum; i++)
                bValid &= pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].u16Width != 0 && pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].u16Height != 0
                          && pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].eFrameScanMode < E_MI_SYS_FRAME_SCAN_MODE_MAX
                          && pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].eFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            return bValid;
        case E_MI_SYS_BUFDATA_FBC:
            return pstBufConf->stFbcCfg.u16Width != 0 && pstBufConf->stFbcCfg.u16Height != 0 && pstBufConf->stFbcCfg.ePixelFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        default:
            return FALSE;
    }
}

static MI_S32 _MI_SYS_Pass_PrepareOutputTaskBuf(mi_sys_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_BOOL bBlockedByRateCtrl = FALSE;
    MI_BOOL bAllocOutputBuf = FALSE;
    MI_U8 u8PortId;
    MI_U32 u32DidSomeProcess = 0;
    MI_S32 ret = MI_ERR_SYS_NOMEM;
    MI_SYS_Buf_Ref_t *pstInputBufRef = NULL;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_SYS_FrameDataSubPlane_t *pstSubPlane;
    MI_SYS_Buf_ParaInfo_t *pstBufParaInfo = NULL;

    MI_SYS_BUG_ON(0x92f, !pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    pstChnPass = pstOutputTask->pstChnPass;

    if (pstInputTask)
    {
        pstInputBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0], MI_SYS_Buf_Ref_t, bufinfo);
        pstBufParaInfo = pstInputBufRef->pstBufParaInfo;
    }
    if (!pstBufParaInfo && pstOutputTaskBufConfig->bAllocModParaInfo)
    {
        pstBufParaInfo = CamOsMemAlloc(sizeof(MI_SYS_Buf_ParaInfo_t));
        if (!pstBufParaInfo)
            return MI_ERR_SYS_NOMEM;
        CamOsRwsemInit(&pstBufParaInfo->RwSem);
        CamOsAtomicSet(&pstBufParaInfo->RefCnt, 0);
        pstBufParaInfo->bIsValid = FALSE;
        if (pstInputBufRef)
        {
            CamOsAtomicIncReturn(&pstBufParaInfo->RefCnt);
            pstInputBufRef->pstBufParaInfo = pstBufParaInfo;
        }
    }

    for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
        MI_SYS_BUG_ON(0x94f, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(0x950, pstOutputPort->u8PortId != u8PortId || pstOutputPort->pstChnPass != pstChnPass);

        if (pstInputTask && pstOutputTaskBufConfig->bSupportInplaceProcess[u8PortId])
        {
            if (!pstChnPass->u8InputPortNum || !pstOutputTaskBufConfig->bNeedAllocOutputBuf[u8PortId] || !pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0])
                continue;
            if (u8PortId == 0 && pstOutputTaskBufConfig->u8DupMultiPlaneMask[0])
            {
                MI_U8 u8SubPlanesIndex;

                pstOutputPort->u32GetTotalCnt++;
                pstBufRef = MI_SYS_Buf_DupBufref(pstInputBufRef, MI_SYS_Pass_OutputPortOnBufRefRelFunc, &pstChnPass->pstOutputPorts[u8PortId], pstChnPass->pstDevChn->u16ChannelId);
                MI_SYS_Frc_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_APPLY);
                if (!pstBufRef)
                    goto EXIT;
                pstBufRef->bInplaceProcess = TRUE;
                pstBufInfo = pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0];
                if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_MULTIPLANE)
                {
                    DBG_ERR(0x9ac, "eBufType error when DupMultiPlaneMask, in:%d\n", pstBufInfo->eBufType);
                    ret = MI_ERR_SYS_FAILED;
                    MI_SYS_Buf_ReleaseBufref(pstBufRef);
                    goto EXIT;
                }
                u8SubPlanesIndex = pstOutputTaskBufConfig->u8DupMultiPlaneMask[0] == 1 ? 0 : 1;
                pstSubPlane = &pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8SubPlanesIndex];
                MI_SYS_BUG_ON(0x96f, !pstSubPlane);
                pstBufRef->u8DupMultiPlaneIndex = u8SubPlanesIndex;
                pstBufRef->bufinfo.eBufType = E_MI_SYS_BUFDATA_FRAME;
                pstBufRef->bufinfo.bCrcCheck = pstBufInfo->bCrcCheck;
                pstBufRef->bufinfo.bDrop = pstBufInfo->bDrop;
                pstBufRef->bufinfo.bEndOfStream = pstBufInfo->bEndOfStream;
                MI_SYS_PASS_SET_GLOBAL_SEQNUM(pstBufRef, pstOutputPort);
                pstBufRef->bufinfo.u64Pts = pstBufInfo->u64Pts;
                if (pstBufInfo->u64Pts == 0 || pstBufInfo->u64Pts == (MI_U64)-1)
                    MI_SYS_IMPL_GetCurPts(&pstBufRef->bufinfo.u64Pts);
                pstBufRef->bufinfo.stFrameData.eTileMode = E_MI_SYS_FRAME_TILE_MODE_NONE;
                pstBufRef->bufinfo.stFrameData.ePhylayoutType = NORMAL_FRAME_DATA;
                pstBufRef->bufinfo.stFrameData.ePixelFormat = pstSubPlane->ePixelFormat;
                pstBufRef->bufinfo.stFrameData.eCompressMode = pstSubPlane->eCompressMode;
                pstBufRef->bufinfo.stFrameData.eFrameScanMode = pstOutputTaskBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode;
                pstBufRef->bufinfo.stFrameData.eFieldType = E_MI_SYS_FIELDTYPE_NONE;
                pstBufRef->bufinfo.stFrameData.u16Width = pstSubPlane->u16Width;
                pstBufRef->bufinfo.stFrameData.u16Height = pstSubPlane->u16Height;
                pstBufRef->bufinfo.stFrameData.p64VirAddr[0] = pstSubPlane->p64VirAddr[0];
                pstBufRef->bufinfo.stFrameData.p64VirAddr[1] = pstSubPlane->p64VirAddr[1];
                pstBufRef->bufinfo.stFrameData.p64VirAddr[2] = 0;
                pstBufRef->bufinfo.stFrameData.phyAddr[0] = pstSubPlane->phyAddr[0];
                pstBufRef->bufinfo.stFrameData.phyAddr[1] = pstSubPlane->phyAddr[1];
                pstBufRef->bufinfo.stFrameData.phyAddr[2] = 0;
                pstBufRef->bufinfo.stFrameData.u32Stride[0] = pstSubPlane->u16Stride[0];
                pstBufRef->bufinfo.stFrameData.u32Stride[1] = pstSubPlane->u16Stride[1];
                pstBufRef->bufinfo.stFrameData.u32Stride[2] = 0;
                pstBufRef->bufinfo.stFrameData.u32BufSize = pstSubPlane->u32BufSize;
                pstBufRef->bufinfo.stFrameData.u16RingBufRealTotalHeight = 0;
                pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16X = 0;
                pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Y = 0;
                pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Height = pstOutputTaskBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height;
                pstBufRef->bufinfo.stFrameData.stContentCropWindow.u16Width = pstOutputTaskBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width;
                pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[0] = &pstBufRef->bufinfo;
                MI_SYS_PASS_MARK_INPLACE(pstBufRef);
                MI_SYS_Frc_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
            }
            else
            {
                pstBufRef = MI_SYS_Buf_DupBufref(pstInputBufRef, MI_SYS_Pass_OutputPortOnBufRefRelFunc, &pstChnPass->pstOutputPorts[u8PortId], pstChnPass->pstDevChn->u16ChannelId);
                if (!pstBufRef)
                    goto EXIT;
                MI_SYS_PASS_MARK_INPLACE(pstBufRef);
                pstBufRef->bInplaceProcess = TRUE;
                pstOutputTask->stOutputTaskInfo.bOutputPortBufInplaceProcess[u8PortId] = TRUE;
                pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = &pstBufRef->bufinfo;
                pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = FALSE;
            }
            CamOsAtomicIncReturn(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
            u32DidSomeProcess++;
        }
        else if (pstOutputTaskBufConfig->bNeedAllocOutputBuf[u8PortId] && !pstOutputTaskBufConfig->bSupportInplaceProcess[u8PortId])
        {
            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = FALSE;
            if (!_MI_SYS_Pass_IsOutputPortEnabled(pstOutputPort))
                continue;
            if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) && !pstOutputPort->u8UsrFifoCount && !pstOutputPort->pstDevPass->u8InputPortNum)
            {
                pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = TRUE;
                continue;
            }

            if (!_MI_SYS_Pass_CheckBufConfValid(&pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u8PortId]))
            {
                DBG_ERR(0x9e0, "Invalid bufconfig allocated from module%d, pass %d, channel%d, output port %d!\n", pstChnPass->pstDevChn->pstModDev->eModuleId, pstChnPass->u8PassId,
                        pstOutputTask->stOutputTaskInfo.u16ChnId, u8PortId);
                for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
                {
                    if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId])
                    {
                        _MI_SYS_Pass_OutputPortRewindBuf(CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId], MI_SYS_Buf_Ref_t, bufinfo),
                                                         pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
                        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = NULL;
                    }
                    pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = FALSE;
                }
                ret = MI_ERR_SYS_ILLEGAL_PARAM;
                goto EXIT;
            }

            if (!pstOutputTask->stOutputTaskInfo.bDirectOutputTask)
            {
                pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] =
                    _MI_SYS_Pass_GetOutputPortBuf(pstOutputPort, &pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u8PortId], &bBlockedByRateCtrl, pstBufParaInfo);
                CamOsTsemDown(&pstOutputPort->stPortSateSemlock);
                if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId])
                {
                    CamOsAtomicIncReturn(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
                    if (!_MI_SYS_Pass_IsOutputPortEnabled(pstOutputPort) || !_MI_SYS_Pass_IsOutputPortBindEnabled(pstOutputPort))
                    {
                        _MI_SYS_Pass_OutputPortRewindBuf(CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId], MI_SYS_Buf_Ref_t, bufinfo),
                                                         pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
                        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = NULL;
                    }
                }
                CamOsTsemUp(&pstOutputPort->stPortSateSemlock);
            }
            else
            {
                pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = _MI_SYS_Pass_GetDircetOutputPortBuf(pstOutputPort, pstOutputTask->pstDirecBufInfo);
                bBlockedByRateCtrl = FALSE;
            }

            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = bBlockedByRateCtrl;
            if (pstOutputPort->bEnableLowLatency)
            {
                pstOutputTask->stOutputTaskInfo.au32LowLatenyParam[u8PortId] = pstOutputPort->u32LowLatencyParam;
                CAM_OS_SET_BIT(u8PortId, pstOutputTask->stOutputTaskInfo.bPartialDone);
            }

            MI_SYS_BUG_ON(0xa05, bBlockedByRateCtrl && pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId]);
            if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId])
            {
                pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId], MI_SYS_Buf_Ref_t, bufinfo);
                MI_SYS_BUG_ON(0xa0a, pstBufRef->u16ChannelId != pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
                pstBufRef->u32InferFrameNumber = pstOutputTask->u32InferFrameNumber;
                CamOsMemcpy(&pstBufRef->stChnPipeLatency, &pstOutputTask->stChnPipeLatency, sizeof(MI_SYS_ChnPipeLatency_t));
                if (pstInputTask)
                    pstBufRef->bufinfo.u32IrFlag = pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->u32IrFlag;
                bAllocOutputBuf = TRUE;
            }
            if (bBlockedByRateCtrl || pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId])
                u32DidSomeProcess++;
        }
    }

    if (bAllocOutputBuf)
        CamOsAtomicIncReturn(&pstChnPass->atomChnBufQueuePipeBufCnt);
    if (u32DidSomeProcess)
        ret = MI_SUCCESS;

EXIT:
    if (pstBufParaInfo && pstOutputTaskBufConfig->bAllocModParaInfo && CamOsAtomicRead(&pstBufParaInfo->RefCnt) == 0)
    {
        CamOsRwsemDeinit(&pstBufParaInfo->RwSem);
        CamOsMemRelease(pstBufParaInfo);
    }
    return ret;
}

static MI_S32 _MI_SYS_Pass_FinishAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    int i;

    MI_SYS_BUG_ON(0xa3f, !pstInternalOutputTask->pstDevPass || pstInternalOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask)
        MI_SYS_InferGraph_Finish_Output_Task(pstRTInfo, pstInternalOutputTask);

    for (i = 0; i < pstInternalOutputTask->pstChnPass->u8OutputPortNum; i++)
    {
        if (!pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
            continue;
        pstBufRef = CAM_OS_CONTAINER_OF(pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo);
        if (pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[i])
            _MI_SYS_Pass_OutputPortRewindBuf(pstBufRef, pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask);
        else
        {
            _MI_SYS_Pass_OutputPortFinishBuf(pstInternalOutputTask, pstBufRef);
            MI_SYS_Buf_ReleaseBufref(pstBufRef);
        }
    }

    CamOsAtomicDecReturn(&pstInternalOutputTask->pstChnPass->atomChnBufQueuePipeBufCnt);
    CamOsMemCacheFree(&g_miSysOutputtaskinfoCachep, pstInternalOutputTask);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Pass_DropAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_S32 ret;
    MI_BOOL bHasBuf = FALSE;
    int i;

    MI_SYS_BUG_ON(0xa68, !pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstOutputTask->pstDevPass->u8OutputPortNum; i++)
    {
        if (!pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
            continue;
        pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo);
        ret = _MI_SYS_Pass_OutputPortRewindBuf(pstBufRef, pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
        MI_SYS_BUG_ON(0xa78, ret != MI_SUCCESS);
        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = NULL;
        bHasBuf = TRUE;
    }

    if (bHasBuf)
        CamOsAtomicDecReturn(&pstOutputTask->pstChnPass->atomChnBufQueuePipeBufCnt);
    MI_SYS_InferGraph_Finish_Output_Task(pstRTInfo, pstOutputTask);
    CamOsMemCacheFree(&g_miSysOutputtaskinfoCachep, pstOutputTask);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Pass_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_TaskStatus_e eTaskStatus)
{
    int i;

    MI_SYS_BUG_ON(0xa8f, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstInputTask->pstDevPass->u8InputPortNum; i++)
    {
        MI_S32 ret;

        if (!pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
            continue;
        ret = _MI_SYS_Pass_InputPortFinishBuf(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo), eTaskStatus);
        MI_SYS_BUG_ON(0xa9d, ret != MI_SUCCESS);
    }

    CamOsMemCacheFree(&g_miSysInputtaskinfoCachep, pstInputTask);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Pass_RewindAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 ret;
    int i;

    MI_SYS_BUG_ON(0xaaa, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstInputTask->pstDevPass->u8InputPortNum; i++)
    {
        if (!pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
            continue;
        ret = MI_SYS_Pass_InputPortRewindBuf(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo),
                                             pstInputTask->stInputTaskInfo.bDirectInputTask);
        MI_SYS_BUG_ON(0xab8, ret != MI_SUCCESS);
    }

    CamOsMemCacheFree(&g_miSysInputtaskinfoCachep, pstInputTask);
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_Pass_IsInputPortInInputTask(MI_SYS_InputPort_t *pstInputPort, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(0xac5, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(0xac7, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0xac9, !pstDevPass->pstModDev || pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return pstInputTask->stInputTaskInfo.pastInputPortBufInfo[pstInputPort->u8PortId] && pstInputPort->pstChnPass == pstInputTask->pstChnPass;
}

static MI_BOOL _MI_SYS_Pass_IsOutputPortInOutputTask(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(0xada, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstDevPass = pstOutputPort->pstDevPass;
    MI_SYS_BUG_ON(0xadc, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0xade, !pstDevPass->pstModDev || pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstOutputPort->u8PortId] && pstOutputPort->pstChnPass == pstOutputTask->pstChnPass;
}

static MI_BOOL _MI_SYS_Pass_IsInputTaskHwringOrRealtimeType(mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask)
{
    int i;
    MI_SYS_BufInfo_t *pstBufInfo;

    if (!pstCurInputTask || !pstCurInputTask->pstDevPass)
        return FALSE;

    for (i = 0; i < pstCurInputTask->pstDevPass->u8InputPortNum; i++)
    {
        pstBufInfo = pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i];
        if (pstBufInfo && pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && pstBufInfo->stFrameData.ePhylayoutType <= RINGBUF_FRAME_DATA)
            return TRUE;
    }
    return FALSE;
}

static MI_BOOL _MI_SYS_Pass_IsOutputTaskHwringOrRealtimeType(mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask)
{
    int i;
    MI_SYS_BufInfo_t *pstBufInfo;

    if (!pstCurOutputTask)
        return FALSE;

    for (i = 0; i < pstCurOutputTask->pstDevPass->u8OutputPortNum; i++)
    {
        pstBufInfo = pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];
        if (pstBufInfo && pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && pstBufInfo->stFrameData.ePhylayoutType <= RINGBUF_FRAME_DATA)
            return TRUE;
    }
    return FALSE;
}

void MI_SYS_Pass_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTmpOutputTask;
    MI_SYS_ChnPipeLatency_t stChnPipeLatency;
    MI_U32 u32InferFrameNumber;
    MI_SYS_ChnPass_t *pstChnPass;

    if (pstRTInfo->bMainWorkerThread && pstDevPass->async_output_thread_handle)
        return;
    if (CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
        return;

    CamOsTsemDown(&pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurOutputTask, pstTmpOutputTask, &pstDevPass->output_finished_tasklist, list_in_work_queue)
    {
        pstChnPass = pstCurOutputTask->pstChnPass;
        if (u32TargetChannelId != (MI_U32)-1 && u32TargetChannelId != pstChnPass->pstDevChn->u16ChannelId)
            continue;
        u32InferFrameNumber = pstCurOutputTask->u32InferFrameNumber;
        CAM_OS_LIST_DEL(&pstCurOutputTask->list_in_work_queue);
        CamOsMemcpy(&stChnPipeLatency, &pstCurOutputTask->stChnPipeLatency, sizeof(stChnPipeLatency));
        _MI_SYS_Pass_FinishAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstChnPass, E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH, u32InferFrameNumber, &stChnPipeLatency);
        MI_SYS_InferGraph_ProcessChnPassNextInqueueTasks(pstRTInfo, pstChnPass);
    }
    CamOsTsemUp(&pstDevPass->output_task_semlock);
}

static MI_BOOL _MI_SYS_Pass_InputTaskMayHang(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_U64 u64TimeoutJiffies;

    if (pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS)
        u64TimeoutJiffies = CamOsMsToJiffies(pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS);
    else
        u64TimeoutJiffies = CamOsGetHz() * 2;
    return CamOsJiffiesDiff(pstInputTask->u64EnqueueJiffies, CamOsGetJiffies()) > u64TimeoutJiffies;
}

static MI_BOOL _MI_SYS_Pass_OutputTaskMayHang(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U64 u64TimeoutJiffies;

    if (pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS)
        u64TimeoutJiffies = CamOsMsToJiffies(pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS);
    else
        u64TimeoutJiffies = CamOsGetHz() * 5;
    return CamOsJiffiesDiff(pstOutputTask->u64EnqueueJiffies, CamOsGetJiffies()) > u64TimeoutJiffies;
}

static MI_BOOL _MI_SYS_Pass_OutputTaskLostReceiver(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_BOOL bHasBuf = FALSE;
    MI_U32 i;

    if (pstOutputTask->pstDevPass->u8InputPortNum || CamOsJiffiesDiff(pstOutputTask->u64EnqueueJiffies, CamOsGetJiffies()) < 3 * CamOsGetHz())
        return FALSE;

    for (i = 0; i < pstOutputTask->pstDevPass->u8OutputPortNum; i++)
    {
        pstBufInfo = pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];
        if (!pstBufInfo)
            continue;
        if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME || pstBufInfo->stFrameData.ePhylayoutType != REALTIME_FRAME_DATA
            || !CAM_OS_LIST_EMPTY(&pstOutputTask->pstChnPass->pstOutputPorts[i].stBindPeerInputPortList))
            return FALSE;
        bHasBuf = TRUE;
    }
    return bHasBuf;
}

static MI_S64 _MI_SYS_Pass_CalcBufPending(MI_SYS_DevPass_t *pstDevPass)
{
    struct CamOsListHead_t *pos;
    MI_U32 u32TaskCnt = 0;

    CamOsTsemDown(&pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstDevPass->output_working_tasklist)
    {
        u32TaskCnt++;
    }
    CamOsTsemUp(&pstDevPass->output_task_semlock);
    if (u32TaskCnt == 0)
        u32TaskCnt = 1;
    return pstDevPass->s64EnqueInterval * u32TaskCnt;
}

static void _MI_SYS_UpdateInterval(MI_SYS_DevPass_t *pstDevPass)
{
    MI_S64 s64CurTime = mi_sys_get_boot_time_in_ns();

    if (pstDevPass->s64LastEnqueTime)
    {
        if (pstDevPass->s64EnqueInterval)
            pstDevPass->s64EnqueInterval = s64CurTime - pstDevPass->s64LastEnqueTime;
        else
            pstDevPass->s64EnqueInterval = -1;
    }
    pstDevPass->s64LastEnqueTime = s64CurTime;
}

static MI_BOOL _MI_SYS_Pass_TryDequeueInputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bForceCheck)
{
    mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTmpInputTask;
    MI_SYS_Cmdq_Info_t *pstCmdqInfo = pstRTInfo->pCmdInf;
    mi_sys_TaskStatus_e eTaskStatus;
    mi_sys_TaskStatus_e eTmpStatus;
    MI_U16 u16LastFence = 0xffff;
    MI_BOOL bDidWork = FALSE;

    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
    CamOsTsemDown(&pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurInputTask, pstTmpInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue)
    {
        if (u16LastFence != 0xffff && !pstCurInputTask->bFenceDone && !_MI_SYS_Cmdq_IsFenceGe(pstCurInputTask->u16SWKickOffFence, u16LastFence))
        {
            DBG_WRN(0xba5, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n", pstRTInfo->comm_name,
                    pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u8DevId, pstCurInputTask->pstDevPass->u8PassId,
                    pstCurInputTask->pstChnPass->pstDevChn->u16ChannelId, u16LastFence, pstCurInputTask->u16SWKickOffFence);
        }
        u16LastFence = pstCurInputTask->u16SWKickOffFence;

        if (pstCurInputTask->u64EnqueueJiffies == MI_SYS_TASK_NOT_ENQUEUED_JIFFIES || pstCurInputTask->u64LastWarningJiffies == MI_SYS_TASK_NOT_ENQUEUED_JIFFIES)
            continue;

        if (!_MI_SYS_Pass_IsInputTaskCMDQDone(pstRTInfo, pstCurInputTask))
        {
            if (CamOsJiffiesDiff(pstCurInputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                DBG_WRN(0xbbd, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask's fence is not finished more than %lldms\n", pstRTInfo->comm_name,
                        pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u8DevId, pstCurInputTask->pstDevPass->u8PassId,
                        pstCurInputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
            if (!(_MI_SYS_Pass_InputTaskMayHang(pstCurInputTask) | bForceCheck))
                continue;
            if (CamOsJiffiesDiff(pstCurInputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                DBG_KMSG(0xbd9, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask is not finished more than %lldms\n force check inputtask status!!!!\n", pstRTInfo->comm_name,
                         pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u8DevId, pstCurInputTask->pstDevPass->u8PassId,
                         pstCurInputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
        }

        MI_SYS_PERF_CALL(0xbe6, E_MI_SYS_CHNOPS_CHECK_INPUTTASK, pstCurInputTask->pstChnPass, 2000000,
                         eTaskStatus = pstDevPass->stPassOpsInfo.CheckInputTaskStatus(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurInputTask->stInputTaskInfo,
                                                                                      CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u64EnqueueJiffies, CamOsGetJiffies())),
                                                                                      pstDevPass->pstModDev->pUsrData));
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstCurInputTask->pstChnPass, E_MI_SYS_CHNOPS_CHECK_INPUTTASK, pstCurInputTask->u32InferFrameNumber, &pstCurInputTask->stChnPipeLatency);
        pstCurInputTask->pstChnPass->pstDevChn->au32CheckInputTaskCnt[eTaskStatus % 5]++;

        if (eTaskStatus == E_MI_SYS_TASK_RUNING)
        {
            if (CamOsJiffiesDiff(pstCurInputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                if (!pstCurInputTask->bFenceDone)
                {
                    DBG_WRN(0xbf8, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask CheckInputTaskStatus failed more than %llums\n", pstRTInfo->comm_name,
                            pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u8DevId, pstCurInputTask->pstDevPass->u8PassId,
                            pstCurInputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                }
                if (pstCurInputTask->pKickoffCmdInf)
                    _MI_SYS_Pass_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
            continue;
        }

        if (eTaskStatus == E_MI_SYS_TASK_DROP && _MI_SYS_Pass_IsInputTaskHwringOrRealtimeType(pstCurInputTask))
            pstCurInputTask->pstChnPass->pstDevChn->au32CheckInputTaskCnt[5]++;
        if (!pstDevPass->u8OutputPortNum && pstCurInputTask->pKickoffCmdInf)
            MI_SYS_Cmdq_CalculatePts(pstCurInputTask->pKickoffCmdInf, pstCurInputTask->u16SWKickOffFence, &pstCurInputTask->stInputTaskInfo.u64FencePts, pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);

        CAM_OS_LIST_DEL(&pstCurInputTask->list_in_work_queue);
        MI_SYS_PERF_CALL(0xc15, E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK, pstCurInputTask->pstChnPass, 2000000,
                         eTmpStatus = pstDevPass->stPassOpsInfo.DequeueInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurInputTask->stInputTaskInfo,
                                                                                 pstDevPass->pstModDev->pUsrData));
        if (eTmpStatus != E_MI_SYS_TASK_DONE)
            eTaskStatus = eTmpStatus;
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstCurInputTask->pstChnPass, E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK, pstCurInputTask->u32InferFrameNumber, &pstCurInputTask->stChnPipeLatency);
        pstCurInputTask->pstChnPass->pstDevChn->au32DeqInputTaskCnt[eTmpStatus]++;
        if (pstCurInputTask->pstDirecBufInfo)
            pstCurInputTask->pstDirecBufInfo->eInputTaskStatus = eTaskStatus;
        if (pstCurInputTask->pstPeerOutputTask)
            pstCurInputTask->pstPeerOutputTask->bPeerInputTaskDone = TRUE;
        if (eTaskStatus == E_MI_SYS_TASK_DONE || eTaskStatus == E_MI_SYS_TASK_DROP)
        {
            _MI_SYS_Pass_FinishAndReleaseInputTask(pstCurInputTask, eTaskStatus);
        }
        else
        {
            DBG_INFO(0xc32, "task is not done\n");
            _MI_SYS_Pass_RewindAndReleaseInputTask(pstCurInputTask);
        }
        bDidWork = TRUE;
    }
    CamOsTsemUp(&pstDevPass->input_task_semlock);
    pstRTInfo->pCmdInf = pstCmdqInfo;
    return bDidWork;
}

static void _MI_SYS_Pass_CheckSwitchCmdqNolock(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush)
{
    MI_SYS_Cmdq_Info_t *pstCmdqInfo;
    MI_U64 u64BeginJiffies;
    MI_BOOL bFlushInputTask;
    MI_BOOL bFlushOutputTask;

    if (pstDevPass->pstLastCmdQ == pstRTInfo->pCmdInf && !bForceFlush)
        return;

    u64BeginJiffies = CamOsGetJiffies();
    bFlushInputTask = pstRTInfo->bMainWorkerThread;
    bFlushOutputTask = !pstRTInfo->bMainWorkerThread || !pstDevPass->async_output_thread_handle;
    pstCmdqInfo = pstRTInfo->pCmdInf;
    DBG_KMSG(0xc49, " [thread:%d]  switch CMDQ from %px to %px for dev pass module id[%u] dev id[%u] pass id[%u] bForceFlush[%u]\n", CamOsThreadGetID(), pstDevPass->pstLastCmdQ,
             pstRTInfo->pCmdInf, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId, bForceFlush);
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
    while ((bFlushInputTask == TRUE && !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist))
           || (bFlushOutputTask && (!CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))))
    {
        MI_SYS_Pass_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
        MI_SYS_Pass_FinishOutputTasks(pstRTInfo, pstDevPass, -1);
        CamOsMsSleep(1);
        if (CamOsGetJiffies() - u64BeginJiffies >= CamOsGetHz())
        {
            DBG_ERR(0xc5b, "abnormal (dev pass module id[%u] dev id[%u] pass id[%u]) flush input/output task queue more than 1 second!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            u64BeginJiffies = CamOsGetJiffies();
        }
    }
    pstRTInfo->pCmdInf = pstCmdqInfo;
    MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
    pstDevPass->pstLastCmdQ = MI_SYS_Cmdq_DupCMDQ(pstCmdqInfo);
}

static void _MI_SYS_Pass_CheckTaskStatus(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    MI_SYS_Cmdq_Info_t *pstCmdqInfo;

    if (!pstDevPass->pstLastCmdQ)
        return;

    pstCmdqInfo = pstRTInfo->pCmdInf;
    DBG_KMSG(0xc6f, " [thread:%d]  switch CMDQ from %px to %px for dev pass module id[%u] dev id[%u] pass id[%u] \n", CamOsThreadGetID(), pstDevPass->pstLastCmdQ,
             pstRTInfo->pCmdInf, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
    {
        MI_SYS_Pass_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
        MI_SYS_Pass_FinishOutputTasks(pstRTInfo, pstDevPass, -1);
    }
    pstRTInfo->pCmdInf = pstCmdqInfo;
}

static MI_BOOL _MI_SYS_Pass_AddDevPassToLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask, MI_U32 u32InferFrameNumber, MI_SYS_ChnPipeLatency_t *pstChnPipeLatency)
{
    MI_SYS_DevPass_t *pstDevPass = pstInputTask->pstChnPass->pstDevPass;

    if (CAM_OS_LIST_EMPTY(&pstDevPass->listhead_in_later_barrier_list))
    {
        CAM_OS_LIST_ADD_TAIL(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass);
        pstDevPass->pstLastNeedToBarrierChnPass = pstInputTask->pstChnPass;
        CamOsTsemDown(&pstDevPass->stLastBarrierSemlock);
        pstDevPass->pstLoggedRT = pstRTInfo;
        CamOsTsemUp(&pstDevPass->stLastBarrierSemlock);
    }
    else
    {
        if (!_MI_SYS_InferGraph_PosInList(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass))
        {
            DBG_ERR(0xc8c, "Last logged in RT%px(%s), current RT%px(%s)\n", pstDevPass->pstLoggedRT, pstDevPass->pstLoggedRT ? pstDevPass->pstLoggedRT->comm_name : "", pstRTInfo, pstRTInfo->comm_name);
            if (pstDevPass->pstLoggedRT)
                DBG_ERR(0xc90, "  Tracked by  RT%px %d\n", pstDevPass->pstLoggedRT,
                        _MI_SYS_InferGraph_PosInList(&pstDevPass->listhead_in_later_barrier_list, &pstDevPass->pstLoggedRT->list_of_later_barrier_devpass));
            MI_SYS_BUG(0xc94);
        }
        MI_SYS_BUG_ON(0xc96, !pstDevPass->pstLastNeedToBarrierChnPass);
        MI_SYS_PERF_CALL(0xc97, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstInputTask->pstChnPass, 2000000,
                         pstDevPass->stPassOpsInfo.BarrierInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->pstLastBarrierInputTaskInfo,
                                                                    pstDevPass->pstLastBarrierOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_BUG_ON(0xc9c, !pstDevPass->pstLastNeedToBarrierChnPass || pstDevPass->pstLastNeedToBarrierChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstDevPass->pstLastNeedToBarrierChnPass, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstDevPass->u32LastBarrierInferFrameNumber, &pstDevPass->stLastTaskBufLatency);
        pstDevPass->pstLastNeedToBarrierChnPass = pstInputTask->pstChnPass;
    }
    pstDevPass->u32LastBarrierInferFrameNumber = u32InferFrameNumber;
    pstDevPass->pstLastBarrierInputTaskInfo = &pstInputTask->stInputTaskInfo;
    pstDevPass->pstLastBarrierOutputTaskInfo = NULL;
    CamOsMemcpy(&pstDevPass->stLastTaskBufLatency, pstChnPipeLatency, sizeof(MI_SYS_ChnPipeLatency_t));
    return TRUE;
}

static void _MI_SYS_Pass_RemoveDevPassFromLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_DevPass_t *pstDevPass = pstChnPass->pstDevPass;

    if (!_MI_SYS_InferGraph_PosInList(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass))
    {
        DBG_ERR(0xcbd, "Last logged in RT%px(%s), current RT%px(%s)\n", pstDevPass->pstLoggedRT, pstDevPass->pstLoggedRT ? pstDevPass->pstLoggedRT->comm_name : "", pstRTInfo, pstRTInfo->comm_name);
        if (pstDevPass->pstLoggedRT)
            DBG_ERR(0xcc1, "  Tracked by  RT%px %d\n", pstDevPass->pstLoggedRT,
                    _MI_SYS_InferGraph_PosInList(&pstDevPass->listhead_in_later_barrier_list, &pstDevPass->pstLoggedRT->list_of_later_barrier_devpass));
        MI_SYS_BUG(0xcc5);
    }
    MI_SYS_BUG_ON(0xcc7, pstDevPass->pstLoggedRT != pstRTInfo || pstDevPass->pstLastNeedToBarrierChnPass != pstChnPass);
    CAM_OS_LIST_DEL_INIT(&pstDevPass->listhead_in_later_barrier_list);
    CamOsTsemDown(&pstDevPass->stLastBarrierSemlock);
    pstDevPass->pstLoggedRT = NULL;
    CamOsTsemUp(&pstDevPass->stLastBarrierSemlock);
    pstDevPass->pstLastNeedToBarrierChnPass = NULL;
}

static MI_U16 _MI_SYS_Pass_GetNextSWFence(mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    if (!pstRTInfo->pCmdInf)
        return 0xffff;
    return _MI_SYS_Cmdq_GetNextSwFence(pstRTInfo->pCmdInf);
}

static mi_sys_TaskStatus_e _MI_SYS_Pass_KickOffInputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 ret;
    MI_S32 i;
    MI_BOOL bNeedOutputBuf = FALSE;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask = NULL;
    mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig;
    MI_U16 u16MaxValidOutputPortNum = 0;
    mi_sys_TaskStatus_e eTaskStatus;
    mi_sys_TaskPrepareRes_e eTaskPrepareRes;
    MI_SYS_BufInfo_t *pstBufInfo;

    if (pstDevPass->pstLastCmdQ != pstRTInfo->pCmdInf)
    {
        CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
        _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, pstRTInfo, FALSE);
        CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
    }

    if (!pstInputTask->pstChnPass->pstDevChn->bChnEnable)
        return E_MI_SYS_TASK_DROP;

    pstOutputTaskBufConfig = CamOsMemAlloc(sizeof(mi_sys_ChnTaskOutBufConfig_t));
    if (!pstOutputTaskBufConfig)
    {
        DBG_ERR(0xcf3, "fail to alloc mem\n");
        return E_MI_SYS_TASK_DROP;
    }
    CamOsMemset(pstOutputTaskBufConfig, 0, sizeof(mi_sys_ChnTaskOutBufConfig_t));

    MI_SYS_PERF_CALL(0xcf8, E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK, pstInputTask->pstChnPass, 4000000,
                     eTaskPrepareRes = pstDevPass->stPassOpsInfo.OnPreProcessInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo,
                                                                                       pstOutputTaskBufConfig, pstDevPass->pstModDev->pUsrData));
    MI_SYS_InferGraph_RecAction(pstRTInfo, pstInputTask->pstChnPass, E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK, pstInputTask->u32InferFrameNumber, &pstInputTask->stChnPipeLatency);
    if (eTaskPrepareRes == E_MI_SYS_TASK_PREPARE_SUCCESS
        || CamOsJiffiesDiff(pstInputTask->pstChnPass->u64LastSuccessPreProcessInputTaskJiffies, CamOsGetJiffies()) >= CamOsGetHz())
    {
        if (eTaskPrepareRes != E_MI_SYS_TASK_PREPARE_SUCCESS)
            DBG_KMSG(0xd05, " [thread:%s]  module id[%u] dev id[%u] pass id[%u] [chn%d] failed to preprocessInputTask for more than 1 second!!!!\n", pstRTInfo->comm_name,
                     pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstInputTask->pstDevPass->u8PassId, pstInputTask->pstChnPass->pstDevChn->u16ChannelId);
        pstInputTask->pstChnPass->u64LastSuccessPreProcessInputTaskJiffies = CamOsGetJiffies();
    }
    pstInputTask->pstChnPass->pstDevChn->au32PreTaskCnt[eTaskPrepareRes % 3]++;

    if (eTaskPrepareRes == E_MI_SYS_TASK_PREPARE_BUSY)
    {
        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto exit;
    }
    else if (eTaskPrepareRes == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
        CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto exit;
    }
    else if (eTaskPrepareRes != E_MI_SYS_TASK_PREPARE_SUCCESS)
    {
        CamOsMemRelease(pstOutputTaskBufConfig);
        MI_SYS_BUG(0xd22);
    }

    for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
    {
        if (pstOutputTaskBufConfig->bNeedAllocOutputBuf[i])
        {
            bNeedOutputBuf = TRUE;
            u16MaxValidOutputPortNum = i + 1;
        }
    }

    if (pstDevPass->pstModDev->astModuleDevOps.onConfigRamBuf)
    {
        mi_sys_RamBufConf_t stRamBufCfg = {0};

        pstDevPass->pstModDev->astModuleDevOps.onConfigRamBuf(pstDevPass->pstModDev, pstDevPass->pstModDev->u8DevId, &stRamBufCfg);
        if (stRamBufCfg.eRamTypeCfg == E_MI_SYS_NEND_SRAM || stRamBufCfg.eRamTypeCfg == E_MI_SYS_NEND_DRAM)
        {
            if (MI_SYS_Sram_PreAllocBuf(pstDevPass->pstModDev, stRamBufCfg.u32RamSize, stRamBufCfg.eRamTypeCfg) != MI_SUCCESS)
            {
                eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                goto exit;
            }
            if (!bNeedOutputBuf)
            {
                pstInputTask->stInputTaskInfo.eRam = pstDevPass->pstModDev->stDevRamInfo.eRam;
                pstInputTask->stInputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevRamInfo.phyRamAddr;
                pstInputTask->stInputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevRamInfo.u32RamSize;
            }
        }
        else if (pstDevPass->pstModDev->stDevRamInfo.bIsAllocDev)
        {
            MI_SYS_Sram_FreeBuf(pstDevPass->pstModDev, TRUE);
        }

        if (stRamBufCfg.eRamTypeCfg == E_MI_SYS_NEND_PREDEVBUF)
        {
            MI_SYS_InputPort_t *pstInputPort;
            MI_SYS_ChnPass_t *pstChnPass = pstInputTask->pstChnPass;
            MI_U32 u8PortId;

            for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
            {
                pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
                MI_SYS_BUG_ON(0xd57, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                MI_SYS_BUG_ON(0xd58, pstInputPort->u8PortId != u8PortId || pstInputPort->pstChnPass != pstChnPass);
                if ((pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING) && pstInputPort->pstBindPeerOutputPort)
                {
                    if (MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.eRamStatus == E_MI_SYS_RAM_CHANGE_BUF_SIZE)
                    {
                        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                        goto exit;
                    }
                    if (pstInputPort->pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.eRam != MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.eRam
                        || pstInputPort->pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.phyRamAddr != MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.phyRamAddr
                        || pstInputPort->pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.u32RamSize != MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.u32RamSize)
                    {
                        CamOsTsemDown(&g_miSysGlobalSramInfo);
                        MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.pstShareRamDev = pstInputPort->pstDevPass->pstModDev;
                        pstInputPort->pstDevPass->pstModDev->stDevRamInfo.pstShareRamDev = MI_SYS_PEER_DEV(pstInputPort);
                        pstInputPort->pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.eRam = MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.eRam;
                        pstInputPort->pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.phyRamAddr = MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.phyRamAddr;
                        pstInputPort->pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.u32RamSize = MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.u32RamSize;
                        CamOsTsemUp(&g_miSysGlobalSramInfo);
                    }
                    pstInputTask->stInputTaskInfo.eRam = MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.eRam;
                    pstInputTask->stInputTaskInfo.phyRamAddr = MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.phyRamAddr;
                    pstInputTask->stInputTaskInfo.u32RamSize = MI_SYS_PEER_DEV(pstInputPort)->stDevRamInfo.u32RamSize;
                    break;
                }
            }
        }
        else if (pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.phyRamAddr != (MI_PHY)-1 && pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.u32RamSize != 0)
        {
            CamOsTsemDown(&g_miSysGlobalSramInfo);
            pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.eRam = E_MI_SYS_NONE;
            pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.phyRamAddr = (MI_PHY)-1;
            pstDevPass->pstModDev->stDevRamInfo.stUsePreDevRaminfo.u32RamSize = 0;
            CamOsTsemUp(&g_miSysGlobalSramInfo);
        }
    }

    if (bNeedOutputBuf)
    {
        pstOutputTask = CamOsMemCacheAlloc(&g_miSysOutputtaskinfoCachep);
        if (!pstOutputTask)
        {
            DBG_ERR(0xd9d, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
        }
        else
        {
            CamOsMemset(pstOutputTask, 0, sizeof(mi_sys_InternalChnOutputTaskInfo_t));
            pstOutputTask->pstDevPass = pstDevPass;
            pstOutputTask->stOutputTaskInfo.bDirectOutputTask = pstInputTask->stInputTaskInfo.bDirectInputTask;
            pstOutputTask->pstChnPass = pstInputTask->pstChnPass;
            pstOutputTask->stOutputTaskInfo.u16ChnId = pstInputTask->stInputTaskInfo.u16ChnId;
            pstOutputTask->stOutputTaskInfo.u8PassId = pstInputTask->stInputTaskInfo.u8PassId;
            pstOutputTask->stOutputTaskInfo.u16MaxValidOutputPortNum = u16MaxValidOutputPortNum;
            pstOutputTask->u32InferFrameNumber = pstInputTask->u32InferFrameNumber;
            pstOutputTask->pstDirecBufInfo = pstInputTask->pstDirecBufInfo;
            pstOutputTask->u64EnqueueJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
            pstOutputTask->u64LastWarningJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
            CamOsMemcpy(&pstOutputTask->stChnPipeLatency, &pstInputTask->stChnPipeLatency, sizeof(MI_SYS_ChnPipeLatency_t));
            if (pstDevPass->pstModDev->stDevRamInfo.bIsAllocDev && pstDevPass->pstModDev->stDevRamInfo.phyRamAddr != (MI_PHY)-1)
            {
                pstOutputTask->stOutputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevRamInfo.phyRamAddr;
                pstOutputTask->stOutputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevRamInfo.u32RamSize;
                pstOutputTask->stOutputTaskInfo.eRam = pstDevPass->pstModDev->stDevRamInfo.eRam;
            }
            else
            {
                pstOutputTask->stOutputTaskInfo.eRam = E_MI_SYS_NONE;
                pstOutputTask->stOutputTaskInfo.phyRamAddr = (MI_PHY)-1;
            }
            CamOsMemset(pstOutputTask->stOutputTaskInfo.bPartialDone, 0, sizeof(pstOutputTask->stOutputTaskInfo.bPartialDone));
            MI_SYS_BUG_ON(0xdbd, pstOutputTask->stOutputTaskInfo.u16MaxValidOutputPortNum > pstOutputTask->pstChnPass->u8OutputPortNum);
            CAM_OS_INIT_LIST_HEAD(&pstOutputTask->list_in_work_queue);

            ret = _MI_SYS_Pass_PrepareOutputTaskBuf(pstInputTask, pstOutputTask, pstOutputTaskBufConfig);
            if (ret != MI_SUCCESS)
            {
                if (CamOsJiffiesDiff(pstOutputTask->pstChnPass->u64LastOutputAllocFailedWarningJiffies, CamOsGetJiffies()) >= CamOsGetHz())
                {
                    DBG_INFO(0xdc8, " [thread:%s]  module id[%u] dev id[%u] pass id[%u] [chn%d] outbuf allocation failed more than one second!!!!\n", pstRTInfo->comm_name,
                             pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstOutputTask->pstDevPass->u8PassId, pstOutputTask->pstChnPass->pstDevChn->u16ChannelId);
                    pstOutputTask->pstChnPass->u64LastOutputAllocFailedWarningJiffies = CamOsGetJiffies();
                }
                MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
                pstOutputTask = NULL;
                pstDevPass->pstLastBarrierOutputTaskInfo = NULL;
            }
            else
            {
                pstDevPass->pstLastBarrierOutputTaskInfo = &pstOutputTask->stOutputTaskInfo;
                pstOutputTask->u16SWKickOffFence = pstInputTask->u16SWKickOffFence;
                pstOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
                pstOutputTask->stOutputTaskInfo.u16TaskFence = pstInputTask->u16SWKickOffFence;
                pstOutputTask->bFenceDone = FALSE;
                pstOutputTask->bPeerInputTaskDone = FALSE;
                pstInputTask->pstPeerOutputTask = pstOutputTask;

                if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0] && pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
                    {
                        pstBufInfo = pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];
                        if (pstBufInfo && pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
                            CamOsMemcpy(&pstBufInfo->stFrameData.stFrameIspInfo, &pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->stFrameData.stFrameIspInfo, sizeof(MI_SYS_FrameIspInfo_t));
                    }
                }

                if (pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo
                    && pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo, &pstOutputTask->stOutputTaskInfo,
                                                                             pstDevPass->pstModDev->pUsrData)
                           == E_MI_SYS_TASK_PREPARE_DROP)
                {
                    DBG_INFO(0xdfb, "OnPrepareOutputTaskMetaInfo() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n", pstRTInfo->comm_name,
                             pstInputTask->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputTask->pstDevPass->pstModDev->u8DevId, pstInputTask->pstDevPass->u8PassId,
                             pstInputTask->pstChnPass->pstDevChn->u16ChannelId);
                    MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
                    CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto exit;
                }
                MI_SYS_InferGraph_KickoffRealTimeOutputTasks(pstRTInfo, pstOutputTask);
            }
        }
    }

    CamOsTsemDown(&pstDevPass->PmStatusSemlock);
    if ((pstDevPass->u16PmFlags & 1) || MI_SYS_PM_RuntimeResumeDevPass(pstDevPass) != MI_SUCCESS)
    {
        CamOsTsemUp(&pstDevPass->PmStatusSemlock);
        DBG_WRN(0xe0e, "pm drop task for eModuleId%d, DevId%d, PassId%d, ChnId%d\n", pstInputTask->pstChnPass->pstDevChn->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId,
                pstDevPass->u8PassId, pstInputTask->pstChnPass->pstDevChn->u16ChannelId);
        if (pstOutputTask)
            MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto exit;
    }
    MI_SYS_PERF_CALL(0xe16, E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, pstInputTask->pstChnPass, 4000000,
                     eTaskStatus = pstDevPass->stPassOpsInfo.EnqueueInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo,
                                                                              pstOutputTask ? &pstOutputTask->stOutputTaskInfo : NULL, pstDevPass->pstModDev->pUsrData));
    CamOsTsemUp(&pstDevPass->PmStatusSemlock);
    pstInputTask->pstChnPass->pstDevChn->au32EnqTaskCnt[eTaskStatus % 5]++;
    pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
    if (eTaskStatus != E_MI_SYS_TASK_RETRY_LATER)
        CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);

    if (pstOutputTask && pstOutputTask->pstDirecBufInfo)
        pstOutputTask->pstDirecBufInfo->eOutputTaskStatus = eTaskStatus;

    switch (eTaskStatus)
    {
        case E_MI_SYS_TASK_DONE:
            MI_SYS_InferGraph_RecAction(pstRTInfo, pstInputTask->pstChnPass, E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, pstInputTask->u32InferFrameNumber, &pstInputTask->stChnPipeLatency);
            if (pstOutputTask)
            {
                MI_SYS_ChnPass_t *pstChnPass = pstOutputTask->pstChnPass;
                MI_U32 u32InferFrameNumber = pstOutputTask->u32InferFrameNumber;
                MI_SYS_ChnPipeLatency_t stChnPipeLatency;

                MI_SYS_InferGraph_KickoffDMABasedLowLatencyOutputTasks(pstRTInfo, pstOutputTask);
                CamOsMemcpy(&stChnPipeLatency, &pstOutputTask->stChnPipeLatency, sizeof(MI_SYS_ChnPipeLatency_t));
                _MI_SYS_Pass_FinishAndReleaseOutputTask(pstRTInfo, pstOutputTask);
                MI_SYS_InferGraph_RecAction(pstRTInfo, pstChnPass, E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH, u32InferFrameNumber, &stChnPipeLatency);
            }
            goto exit;
        case E_MI_SYS_TASK_RETRY_LATER:
        case E_MI_SYS_TASK_DROP:
            DBG_INFO(0xe30, "EnqueueInputTask() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n", pstRTInfo->comm_name, pstInputTask->pstChnPass->pstDevChn->pstModDev->eModuleId,
                     pstInputTask->pstDevPass->pstModDev->u8DevId, pstInputTask->pstDevPass->u8PassId, pstInputTask->pstChnPass->pstDevChn->u16ChannelId);
            if (_MI_SYS_Pass_IsOutputTaskHwringOrRealtimeType(pstOutputTask))
                pstInputTask->pstChnPass->pstDevChn->au32EnqTaskCnt[5]++;
            if (pstOutputTask)
                MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
            goto exit;
        case E_MI_SYS_TASK_RUNING:
            MI_SYS_InferGraph_RecAction(pstRTInfo, pstInputTask->pstChnPass, E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, pstInputTask->u32InferFrameNumber, &pstInputTask->stChnPipeLatency);
            break;
        default:
            CamOsMemRelease(pstOutputTaskBufConfig);
            MI_SYS_BUG(0xe5a);
            break;
    }

    if (pstOutputTask)
    {
        pstOutputTask->pstDevPass = pstDevPass;
        CAM_OS_LIST_ADD_TAIL(&pstOutputTask->list_in_work_queue, &pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList);
    }

exit:
    CamOsMemRelease(pstOutputTaskBufConfig);
    return eTaskStatus;
}

static mi_sys_InternalChnInputTaskInfo_t *_MI_SYS_Pass_BuildChnInputTask(MI_SYS_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U16 u16ChannelId, MI_U32 u32InferFrameNumber, MI_BOOL *pbNeedRewindTask)
{
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U32 index;
    MI_U32 u32DequeueBufCnt = 0;
    MI_U8 u8InputPortNum;
    MI_SYS_ModDev_t *pstDev;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U64 u64MinPTS = (MI_U64)-1;
    MI_BOOL bPtsDifferent = FALSE;
    struct CamOsListHead_t *pdoInputQueue;

    pstDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON(0xe7d, !pstDev);
    MI_SYS_BUG_ON(0xe7e, pstDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstInputTask = CamOsMemCacheAlloc(&g_miSysInputtaskinfoCachep);
    if (!pstInputTask)
    {
        DBG_ERR(0xe83, "%s, run out of memory\n", __FUNCTION__);
        return NULL;
    }
    CamOsMemset(pstInputTask, 0, sizeof(mi_sys_InternalChnInputTaskInfo_t));

    if (pstDevPass->stPassOpsInfo.OnGetPassInputPortNum)
        u8InputPortNum = pstDevPass->stPassOpsInfo.OnGetPassInputPortNum();
    else
        u8InputPortNum = pstDevPass->u8PassId == 0 ? pstDev->u8DevInputPortNum : 1;

    MI_SYS_BUG_ON(0xe95, u16ChannelId >= pstDev->u16DevChnNum);
    MI_SYS_BUG_ON(0xe97, pstDevPass->u8PassId >= pstDev->u8DevPassNum);
    pstDevChn = &pstDev->astDevChn[u16ChannelId];
    pstChnPass = &pstDevChn->astChnPass[pstDevPass->u8PassId];

    pstInputTask->stInputTaskInfo.u16ChnId = u16ChannelId;
    CAM_OS_INIT_LIST_HEAD(&pstInputTask->list_in_work_queue);
    pstInputTask->u64InputTaskPTS = (MI_U64)-1;
    pstInputTask->pstDevPass = pstDevPass;
    pstInputTask->pstChnPass = pstChnPass;
    pstInputTask->stInputTaskInfo.u8PassId = pstDevPass->u8PassId;
    pstInputTask->stInputTaskInfo.u16ChnId = pstChnPass->pstDevChn->u16ChannelId;
    pstInputTask->stInputTaskInfo.phyRamAddr = (MI_PHY)-1;
    pstInputTask->bFenceDone = FALSE;
    pstInputTask->u32InferFrameNumber = u32InferFrameNumber;
    pstInputTask->stInputTaskInfo.eRam = E_MI_SYS_NONE;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
        pstInputTask->stInputTaskInfo.bDirectInputTask = TRUE;

    for (index = 0; index < u8InputPortNum; index++)
    {
        MI_SYS_InputPort_t *pstInputPort = &pstChnPass->pstInputPorts[index];

        if (pstInputTask->stInputTaskInfo.bDirectInputTask)
            pdoInputQueue = &pstInputPort->direct_input_queue;
        else
            pdoInputQueue = &pstInputPort->cur_working_input_queue;
        if (CAM_OS_LIST_EMPTY(pdoInputQueue))
            continue;
        pstBufRef = CAM_OS_LIST_ENTRY(pdoInputQueue->pNext, MI_SYS_Buf_Ref_t, list_in_port);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS > s64LEKickoffTimeInNS)
            continue;

        CAM_OS_LIST_DEL_INIT(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL_INIT(&pstBufRef->list_in_pass);
        u32DequeueBufCnt++;
        pstInputTask->stInputTaskInfo.u16MaxValidInputPortNum = index + 1;
        pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index] = &pstBufRef->bufinfo;
        if (pstBufRef->bufinfo.u64Pts < pstInputTask->u64InputTaskPTS)
            pstInputTask->u64InputTaskPTS = pstBufRef->bufinfo.u64Pts;
        if (u64MinPTS == (MI_U64)-1)
        {
            u64MinPTS = pstBufRef->bufinfo.u64Pts;
        }
        else if (pstBufRef->bufinfo.u64Pts < u64MinPTS)
        {
            u64MinPTS = pstBufRef->bufinfo.u64Pts;
            bPtsDifferent = TRUE;
        }
        else if (pstBufRef->bufinfo.u64Pts > u64MinPTS)
        {
            bPtsDifferent = TRUE;
        }
        pstInputTask->u32InferFrameNumber = u32InferFrameNumber;
        CamOsMemcpy(&pstInputTask->stChnPipeLatency, &pstBufRef->stChnPipeLatency, sizeof(MI_SYS_ChnPipeLatency_t));
        pstInputTask->stInputTaskInfo.s64TaskBufContentTimeStampInNS = pstInputTask->stChnPipeLatency.s64TaskBufContentTimeStampInNS;
        if (pstInputTask->stInputTaskInfo.bDirectInputTask && !pstInputTask->pstDirecBufInfo)
            pstInputTask->pstDirecBufInfo = MI_SYS_Pass_FindDirectBufInfoByAddr(TRUE, index, &pstBufRef->bufinfo);
    }

    if (bPtsDifferent)
    {
        for (index = 0; index < u8InputPortNum; index++)
        {
            MI_SYS_InputPort_t *pstInputPort;

            if (!pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index] || pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index]->u64Pts != u64MinPTS)
                continue;
            pstInputPort = &pstChnPass->pstInputPorts[index];
            pstBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index], MI_SYS_Buf_Ref_t, bufinfo);
            pstInputPort->u32DropNonSyncCnt++;
            *pbNeedRewindTask = TRUE;
            DBG_INFO(0xef3, "ModId %d, DevId %d, PortIndex %d, BufPts: %lld, BufSeqNum %d\n", pstDev->eModuleId, pstDev->u8DevId, index, pstBufRef->bufinfo.u64Pts, pstBufRef->bufinfo.u32SequenceNumber);
            MI_SYS_Buf_ReleaseBufref(pstBufRef);
            pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index] = NULL;
        }
    }
    MI_SYS_BUG_ON(0xefa, u32DequeueBufCnt == 0);
    return pstInputTask;
}

static MI_BOOL _MI_SYS_Pass_KickOffDevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota)
{
    MI_BOOL bSuccessfulFlushTask = FALSE;
    MI_BOOL bNeedRewindTask = FALSE;
    unsigned long skipedChnMask[CAM_OS_BITS_TO_LONGS(MI_SYS_MAX_CHN_CNT)];
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTmpTask;
    MI_SYS_Buf_Ref_t *pstFirstBufRef;
    MI_SYS_Buf_Ref_t *pstTempBufRef;
    MI_S64 s64CurBootTimeInNS;
    MI_U16 u16SWKickoffFence = 0;
    MI_BOOL bNeedUpdateKickoffFence = TRUE;
    MI_U16 u16TaskCnt = 0;
    struct CamOsListHead_t *pdoInputQueue;

    s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
    _MI_SYS_IMPL_DevChnPassPerf(pstDevPass, E_MI_SYS_DEVOPS_KICKOFF_INTERVAL, s64CurBootTimeInNS - pstDevPass->s64LastKickoffTimeStamp);
    pstDevPass->s64LastKickoffTimeStamp = s64CurBootTimeInNS;
    if (u32TargetChannelId == (MI_U32)-1)
    {
        CamOsMemset(skipedChnMask, 0, sizeof(skipedChnMask));
    }
    else
    {
        MI_SYS_BUG_ON(0xf22, u32TargetChannelId >= MI_SYS_MAX_CHN_CNT || u32TargetChannelId >= pstDevPass->pstModDev->u16DevChnNum);
        CamOsMemset(skipedChnMask, 0xff, sizeof(skipedChnMask));
        CAM_OS_CLEAR_BIT(u32TargetChannelId, skipedChnMask);
    }

    if (CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue) && CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
        goto rewind;

    CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    while (1)
    {
        mi_sys_TaskStatus_e eTaskStatus;

        s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
        if (u32PendingInputTaskQuota == 0)
        {
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            break;
        }

        pdoInputQueue = CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue) ? &pstDevPass->cur_working_input_queue : &pstDevPass->direct_input_queue;
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, pdoInputQueue, list_in_pass)
        {
            if (!CAM_OS_TEST_BIT(pstFirstBufRef->u16ChannelId, skipedChnMask))
                break;
            MI_SYS_BUG_ON(0xf44, pstFirstBufRef->u16ChannelId >= pstDevPass->pstModDev->u16DevChnNum);
        }
        if (&pstFirstBufRef->list_in_pass == pdoInputQueue)
        {
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            break;
        }

        pstInputTask = _MI_SYS_Pass_BuildChnInputTask(pstDevPass, s64CurBootTimeInNS, pstFirstBufRef->u16ChannelId, pstFirstBufRef->u32InferFrameNumber, &bNeedRewindTask);
        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
        if (!pstInputTask)
            break;
        if (bNeedRewindTask == TRUE)
        {
            _MI_SYS_Pass_RewindAndReleaseInputTask(pstInputTask);
            bSuccessfulFlushTask = TRUE;
            break;
        }

        MI_SYS_InferGraph_UpdateStatTimeInfo(&pstInputTask->pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[0],
                                             (s64CurBootTimeInNS - pstFirstBufRef->uTimeStamp.s64FireTimeStampInNS) / 1000);
        if (bNeedUpdateKickoffFence)
        {
            u16SWKickoffFence = _MI_SYS_Pass_GetNextSWFence(pstRTInfo);
            _MI_SYS_Pass_AddDevPassToLaterBarrierList(pstRTInfo, pstInputTask, pstInputTask->u32InferFrameNumber, &pstInputTask->stChnPipeLatency);
        }
        u16TaskCnt++;
        pstInputTask->u16SWKickOffFence = u16SWKickoffFence;
        pstInputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
        pstInputTask->stInputTaskInfo.u16TaskFence = u16SWKickoffFence;
        pstInputTask->u64EnqueueJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
        pstInputTask->u64LastWarningJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
        if (pstDevPass->stPassOpsInfo.BarrierByPass
            && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
            bNeedUpdateKickoffFence = FALSE;

        if (g_bStrSuspendPreparing || (pstDevPass->u16PmFlags & 1))
        {
            u32PendingInputTaskQuota--;
            eTaskStatus = E_MI_SYS_TASK_DROP;
        }
        else
        {
            eTaskStatus = _MI_SYS_Pass_KickOffInputTask(pstRTInfo, pstDevPass, pstInputTask);
        }
        if (pstInputTask->pstDirecBufInfo)
            pstInputTask->pstDirecBufInfo->eInputTaskStatus = eTaskStatus;

        switch (eTaskStatus)
        {
            case E_MI_SYS_TASK_DONE:
            case E_MI_SYS_TASK_DROP:
                if (u16TaskCnt == 1 || bNeedUpdateKickoffFence)
                {
                    _MI_SYS_Pass_RemoveDevPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
                    bNeedUpdateKickoffFence = TRUE;
                }
                u16TaskCnt--;
                _MI_SYS_Pass_FinishAndReleaseInputTask(pstInputTask, eTaskStatus);
                bSuccessfulFlushTask = TRUE;
                break;
            case E_MI_SYS_TASK_RETRY_LATER:
                if (u16TaskCnt == 1 || bNeedUpdateKickoffFence)
                {
                    _MI_SYS_Pass_RemoveDevPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
                    bNeedUpdateKickoffFence = TRUE;
                }
                u16TaskCnt--;
                if (pstDevPass->pstModDev->bCountDelayTask)
                    u32PendingInputTaskQuota--;
                CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u16ChnId, skipedChnMask);
                CamOsTsemDown(&pstDevPass->lazzy_rewind_inputtask_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstInputTask->list_in_work_queue, &pstDevPass->lazzy_rewind_inputtask_list);
                CamOsTsemUp(&pstDevPass->lazzy_rewind_inputtask_semlock);
                break;
            case E_MI_SYS_TASK_RUNING:
                u32PendingInputTaskQuota--;
                CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u16ChnId, skipedChnMask);
                CamOsTsemDown(&pstDevPass->input_task_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstInputTask->list_in_work_queue, &pstDevPass->input_working_tasklist);
                CamOsTsemUp(&pstDevPass->input_task_semlock);
                bSuccessfulFlushTask = TRUE;
                break;
            default:
                MI_SYS_BUG(0xfa0);
                break;
        }
        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    }

rewind:
    CamOsTsemDown(&pstDevPass->lazzy_rewind_inputtask_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstInputTmpTask, &pstDevPass->lazzy_rewind_inputtask_list, list_in_work_queue)
    {
        CAM_OS_LIST_DEL(&pstInputTask->list_in_work_queue);
        _MI_SYS_Pass_RewindAndReleaseInputTask(pstInputTask);
    }
    CamOsTsemUp(&pstDevPass->lazzy_rewind_inputtask_semlock);
    return bSuccessfulFlushTask;
}

MI_BOOL MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    if (pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode)
    {
        if (pstRTInfo->bRenderDelayProcDevPassPhase != TRUE)
        {
            MI_SYS_BUG_ON(0xfbe, pstRTInfo->pstDelayProcDevPass && pstRTInfo->pstDelayProcDevPass != pstDevPass);
            pstRTInfo->pstDelayProcDevPass = pstDevPass;
            return TRUE;
        }
        MI_SYS_BUG_ON(0xfc4, pstRTInfo->pstDelayProcDevPass != pstDevPass);
    }
    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive)
        return TRUE;
    return _MI_SYS_Pass_KickOffDevPassInputBufs(pstRTInfo, pstDevPass, u32TargetChannelId, -1);
}

static void _MI_SYS_Pass_RescursivelyKickoffDMABasedSyncInferOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
    MI_SYS_DevPass_t *pstDevPass;

    while (!CAM_OS_LIST_EMPTY(&pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList))
    {
        pstOutputTask = CAM_OS_LIST_ENTRY(pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList.pNext, mi_sys_InternalChnOutputTaskInfo_t, list_in_work_queue);
        CAM_OS_LIST_DEL(&pstOutputTask->list_in_work_queue);
        pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_InferGraph_KickoffDMABasedLowLatencyOutputTasks(pstRTInfo, pstOutputTask);
        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_ADD_TAIL(&pstOutputTask->list_in_work_queue, &pstDevPass->output_working_tasklist);
        CamOsTsemUp(&pstDevPass->output_task_semlock);
    }
}

static void _MI_SYS_Pass_ProcessDelayTasksnKickOff(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DevPass_t *pstTmpDevPass;
    MI_SYS_DevPass_t *pstByPassDevPass = NULL;
    mi_sys_InternalChnInputTaskInfo_t *pstByPassInputTask = NULL;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTmpInputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
    MI_U32 u32BarrierCnt = 0;
    MI_U64 u64Jiffies;

    MI_SYS_BUG_ON(0xfeb, pstRTInfo->bRenderDelayProcDevPassPhase);
    _MI_SYS_Pass_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);
    if (pstRTInfo->pstDelayProcDevPass)
    {
        pstRTInfo->bRenderDelayProcDevPassPhase = TRUE;
        MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(pstRTInfo, pstRTInfo->pstDelayProcDevPass, -1);
        pstRTInfo->pstDelayProcDevPass = NULL;
        pstRTInfo->bRenderDelayProcDevPassPhase = FALSE;
    }
    _MI_SYS_Pass_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstTmpDevPass, &pstRTInfo->list_of_later_barrier_devpass, listhead_in_later_barrier_list)
    {
        MI_SYS_PERF_CALL(0xffd, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstDevPass->pstLastNeedToBarrierChnPass, 4000000,
                         pstDevPass->stPassOpsInfo.BarrierInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->pstLastBarrierInputTaskInfo,
                                                                    pstDevPass->pstLastBarrierOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        u32BarrierCnt++;
        pstDevPass->pstModDev->astDevChn[pstDevPass->pstLastBarrierInputTaskInfo->u16ChnId].u32BarrierTaskCnt++;
        MI_SYS_BUG_ON(0x1004, !pstDevPass->pstLastNeedToBarrierChnPass || pstDevPass->pstLastNeedToBarrierChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstDevPass->pstLastNeedToBarrierChnPass, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstDevPass->u32LastBarrierInferFrameNumber,
                                    &pstDevPass->stLastTaskBufLatency);
    }

    if (pstAsyncOutputTask)
    {
        MI_SYS_BUG_ON(0x100e, pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__ || !pstAsyncOutputTask->pstChnPass->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask);
        MI_SYS_PERF_CALL(0x1011, E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK, pstAsyncOutputTask->pstChnPass, 4000000,
                         pstAsyncOutputTask->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                              pstAsyncOutputTask->pstDevPass->pstModDev->pUsrData));
        u32BarrierCnt++;
        pstAsyncOutputTask->pstChnPass->pstDevChn->u32BarrierTaskCnt++;
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstAsyncOutputTask->pstChnPass, E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK, pstAsyncOutputTask->u32InferFrameNumber,
                                    &pstAsyncOutputTask->stChnPipeLatency);
    }

    if (pstRTInfo->pCmdInf && u32BarrierCnt)
        MI_SYS_Cmdq_KickOffCMDQ(pstRTInfo->pCmdInf);

    u64Jiffies = CamOsGetJiffies();
    if (u64Jiffies == MI_SYS_TASK_NOT_ENQUEUED_JIFFIES)
        u64Jiffies--;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstTmpDevPass, &pstRTInfo->list_of_later_barrier_devpass, listhead_in_later_barrier_list)
    {
        if (pstDevPass->pstLastBarrierInputTaskInfo)
        {
            pstInputTask = CAM_OS_CONTAINER_OF(pstDevPass->pstLastBarrierInputTaskInfo, mi_sys_InternalChnInputTaskInfo_t, stInputTaskInfo);
            pstInputTask->u64EnqueueJiffies = u64Jiffies;
            pstInputTask->u64LastWarningJiffies = u64Jiffies;
            if (pstDevPass->stPassOpsInfo.BarrierByPass
                && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
            {
                pstByPassInputTask = pstInputTask;
                pstByPassDevPass = pstDevPass;
            }
        }
        if (pstDevPass->pstLastBarrierOutputTaskInfo)
        {
            pstOutputTask = CAM_OS_CONTAINER_OF(pstDevPass->pstLastBarrierOutputTaskInfo, mi_sys_InternalChnOutputTaskInfo_t, stOutputTaskInfo);
            pstOutputTask->u64EnqueueJiffies = u64Jiffies;
            pstOutputTask->u64LastWarningJiffies = u64Jiffies;
        }
        pstDevPass->pstLastNeedToBarrierChnPass = NULL;
        CAM_OS_LIST_DEL_INIT(&pstDevPass->listhead_in_later_barrier_list);
    }

    if (pstRTInfo->pCmdInf && pstByPassInputTask)
    {
        CamOsTsemDown(&pstByPassDevPass->input_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTmpInputTask, &pstByPassDevPass->input_working_tasklist, list_in_work_queue)
        {
            if (pstInputTask->u16SWKickOffFence == pstByPassInputTask->u16SWKickOffFence)
            {
                pstInputTask->u64EnqueueJiffies = u64Jiffies;
                pstInputTask->u64LastWarningJiffies = u64Jiffies;
            }
        }
        CamOsTsemUp(&pstByPassDevPass->input_task_semlock);
    }

    if (pstAsyncOutputTask)
    {
        pstAsyncOutputTask->u64EnqueueJiffies = u64Jiffies;
        pstAsyncOutputTask->u64LastWarningJiffies = u64Jiffies;
    }
}

MI_S32 MI_SYS_Pass_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_Buf_Ref_t *pstTempBufRef;

    MI_SYS_BUG_ON(0x105f, !pstCurInputPort);
    pstDevPass = pstCurInputPort->pstDevPass;
    CamOsTsemDown(&pstCurInputPort->stPortSateSemlock);
    if (!_MI_SYS_Pass_IsInputPortEnabled(pstCurInputPort))
        goto drop;
    if (pstCurInputPort->bEnableUserPicture && pstCurInputPort->pstBindPeerOutputPort && !bFromUsrInject)
        goto drop;

    if (MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(pstCurInputPort) >= 20)
    {
        DBG_WRN(0x1073, "mod%u dev%u pass%u Much more input task enqueue.\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
        goto drop;
    }

    MI_SYS_Frc_CalcInputPortFrameRate(pstCurInputPort, E_MI_SYS_FRC_APPLY);
    if (!MI_SYS_Frc_RcAcceptBufDispatch(pstCurInputPort))
    {
        MI_SYS_Frc_StepRcBufDispatch(pstCurInputPort);
        goto drop;
    }

    if (pstCurInputPort->bEnablePattern)
    {
        if (!pstCurInputPort->pstPatternBufRef)
        {
            pstCurInputPort->pstPatternBufRef =
                MI_SYS_Buf_DupBufref(pstBufRef, MI_SYS_Pass_InputPortOnPipeInBufRefRelFunc, pstCurInputPort, pstCurInputPort->pstChnPass->pstDevChn->u16ChannelId);
            CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueuePipeInBufCnt);
        }
        else
        {
            pstBufRef = pstCurInputPort->pstPatternBufRef;
        }
    }
    else if (pstCurInputPort->pstPatternBufRef)
    {
        MI_SYS_Buf_ReleaseBufref(pstCurInputPort->pstPatternBufRef);
        pstCurInputPort->pstPatternBufRef = NULL;
    }

    pstTempBufRef = MI_SYS_Buf_DupBufref(pstBufRef, bFromUsrInject ? MI_SYS_Pass_InputPortOnUserInjectBufRefRelFunc : MI_SYS_Pass_InputPortOnPipeInBufRefRelFunc, pstCurInputPort,
                                         pstCurInputPort->pstChnPass->pstDevChn->u16ChannelId);
    if (!pstTempBufRef)
    {
        CamOsTsemUp(&pstCurInputPort->stPortSateSemlock);
        return MI_ERR_SYS_NOMEM;
    }
    MI_SYS_Frc_CalcInputPortFrameRate(pstCurInputPort, E_MI_SYS_FRC_OBTAIN);
    MI_SYS_Frc_StepRcBufDispatch(pstCurInputPort);

    if (bFromUsrInject)
    {
        MI_SYS_BUG_ON(0x10aa, pstPearOutputPort || pstRTInfo);
        pstTempBufRef->u32EnqueueInferPulseIndex = -1;
        CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueueInjectBufCnt);
    }
    else
    {
        MI_SYS_BUG_ON(0x10b0, !pstPearOutputPort || !pstRTInfo);
        pstTempBufRef->u32EnqueueInferPulseIndex = pstDevPass->stInferDAGInfo.bFinalRenderRootFlag ? -1 : pstRTInfo->u32InferPulseIndex;
        CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueuePipeInBufCnt);
    }
    CamOsTsemUp(&pstCurInputPort->stPortSateSemlock);

    MI_SYS_BUG_ON(0x10bf, pstPearOutputPort && pstCurInputPort->pstBindPeerOutputPort != pstPearOutputPort);
    _MI_SYS_Pass_ApplyEnqueueBufToCurWorkingQueue(pstRTInfo, pstDevPass, TRUE, pstTempBufRef);
    if (!pstDevPass->stPassOpsInfo.WakeUpBySelf || !pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
    }
    return MI_SUCCESS;

drop:
    CamOsTsemUp(&pstCurInputPort->stPortSateSemlock);
    return MI_SUCCESS;
}

static void _MI_SYS_Pass_ApplyEnqueueBufToCurWorkingQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier, MI_SYS_Buf_Ref_t *pstTempBufRef)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstTempBufRef->pCBData;

    pstDevPass->u32CurWorkingSequenceNumber++;
    MI_SYS_BUG_ON(0x10db, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    pstTempBufRef->uTimeStamp.s64FireTimeStampInNS = mi_sys_get_boot_time_in_ns();
    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING
        && pstInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->eModuleId == pstInputPort->pstDevPass->pstModDev->eModuleId
        && pstInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->u8DevId == pstInputPort->pstDevPass->pstModDev->u8DevId
        && !CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue))
    {
        pstTempBufRef->uTimeStamp.s64FireTimeStampInNS =
            CAM_OS_LIST_ENTRY(pstDevPass->cur_working_input_queue.pNext, MI_SYS_Buf_Ref_t, list_in_pass)->uTimeStamp.s64FireTimeStampInNS - 1;
        CAM_OS_LIST_ADD(&pstTempBufRef->list_in_pass, &pstDevPass->cur_working_input_queue);
        CAM_OS_LIST_ADD(&pstTempBufRef->list_in_port, &pstInputPort->cur_working_input_queue);
        pstDevPass->bNewEvent = TRUE;
    }
    else
    {
        _MI_SYS_Pass_AddToListTail(pstTempBufRef, &pstDevPass->cur_working_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_pass), FALSE);
        _MI_SYS_Pass_AddToListTail(pstTempBufRef, &pstInputPort->cur_working_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_port), TRUE);
    }
    if (pstTempBufRef->onRelCB == MI_SYS_Pass_InputPortOnPipeInBufRefRelFunc)
        MI_SYS_Pass_DupBufrefIntoBindInQueue(pstInputPort, pstTempBufRef);
    else if (pstTempBufRef->onRelCB == MI_SYS_Pass_InputPortOnUserInjectBufRefRelFunc)
        MI_SYS_Pass_DupBufrefIntoInjectQueue(pstInputPort, pstTempBufRef);
    CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
    _MI_SYS_IMPL_DevChnPassPerf(pstDevPass, E_MI_SYS_DEVOPS_NEXTQUEUE_PENDING_DELAY, mi_sys_get_boot_time_in_ns() - pstDevPass->s64LastKickoffTimeStamp);
}

static MI_BOOL _MI_SYS_Pass_IsChnOuputPortUsed(MI_SYS_ChnPass_t *pstChnPass)
{
    int i;

    MI_SYS_BUG_ON(0x111e, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    if (CamOsAtomicRead(&pstChnPass->atomDoDirectCnt) > 0)
        return TRUE;

    for (i = 0; i < pstChnPass->u8OutputPortNum; i++)
    {
        MI_SYS_OutputPort_t *pstOutputPort = &pstChnPass->pstOutputPorts[i];

        if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) || pstOutputPort->u8UsrFifoCount)
            return TRUE;
    }
    return FALSE;
}

static void _MI_SYS_Pass_UpdateDevChnVirtRunCount(MI_SYS_ModDev_t *pstModDev, MI_SYS_DevChn_t *pstDevChn)
{
    int i;

    MI_SYS_BUG_ON(0x1134, !pstModDev);
    MI_SYS_BUG_ON(0x1135, !pstDevChn);
    pstDevChn->u32VirtRunCount = (pstDevChn->u32VirtRunCount + 1) % 2;
    if (!pstDevChn->u32VirtRunCount)
        return;
    for (i = 0; i < pstModDev->u16DevChnNum; i++)
    {
        if (pstModDev->astDevChn[i].bChnEnable && pstModDev->astDevChn[i].u32VirtRunCount != 1)
            return;
    }
    for (i = 0; i < pstModDev->u16DevChnNum; i++)
    {
        if (pstModDev->astDevChn[i].bChnEnable)
            pstModDev->astDevChn[i].u32VirtRunCount = 0;
    }
}

MI_BOOL MI_SYS_Pass_TryProcessAsyncOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_S32 ret;
    MI_S32 i;
    MI_SYS_ModDev_t *pstModDev = pstDevPass->pstModDev;
    MI_U8 u8PassId = pstDevPass->u8PassId;
    MI_U16 u16MaxValidOutputPortNum;
    mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig;
    mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask = NULL;
    mi_sys_TaskStatus_e eTaskStatus;
    MI_SYS_ChnPass_t *pstChnPass;
    mi_sys_TaskPrepareRes_e eTaskPrepareRes;
    unsigned long pickedChnBitMap[CAM_OS_BITS_TO_LONGS(MI_SYS_MAX_CHN_CNT)];
    MI_BOOL bDidSomeProgress = FALSE;
    MI_U32 u32CurLoopCnt;
    MI_U32 u32CurChnIdx;
    MI_U32 u32TargetChn = 0;
    MI_U32 u32MinVirtRunCount;
    MI_U32 u32TaskCount = 0;
    MI_S64 s64TaskBufContentPendingInNS;
    MI_U16 u16SWKickoffFence;

    MI_SYS_BUG_ON(0x116b, !pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig);
    MI_SYS_BUG_ON(0x116c, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_Pass_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
        MI_SYS_Pass_FinishOutputTasks(pstRTInfo, pstDevPass, -1);

    if (MI_SYS_PM_RuntimeSuspendDevPass(pstDevPass))
        return TRUE;
    if (g_bStrSuspendPreparing == TRUE || (pstDevPass->u16PmFlags & 1))
        return FALSE;

    if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0)
    {
        mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
        mi_sys_InternalChnOutputTaskInfo_t *pstTempOutputTask;

        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
        {
            u32TaskCount++;
        }
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count == u32TaskCount)
            return FALSE;
    }

    CamOsMemset(pickedChnBitMap, 0, sizeof(pickedChnBitMap));
    for (u32CurLoopCnt = 0; u32CurLoopCnt < pstModDev->u16DevChnNum; u32CurLoopCnt++)
    {
        if (!pstModDev->astDevChn[u32CurLoopCnt].bChnEnable)
            continue;

        pstAsyncOutputTask = NULL;
        u32MinVirtRunCount = 2;
        for (u32CurChnIdx = 0; u32CurChnIdx < pstModDev->u16DevChnNum; u32CurChnIdx++)
        {
            if (pstModDev->astDevChn[u32CurChnIdx].bChnEnable && pstModDev->astDevChn[u32CurChnIdx].u32VirtRunCount < u32MinVirtRunCount
                && !CAM_OS_TEST_BIT(u32CurChnIdx, pickedChnBitMap))
            {
                u32MinVirtRunCount = pstModDev->astDevChn[u32CurChnIdx].u32VirtRunCount;
                u32TargetChn = u32CurChnIdx;
            }
        }
        if (u32MinVirtRunCount == 2)
            break;
        MI_SYS_BUG_ON(0x11ba, u32TargetChn >= pstModDev->u16DevChnNum);
        CAM_OS_SET_BIT(u32TargetChn, pickedChnBitMap);
        _MI_SYS_Pass_UpdateDevChnVirtRunCount(pstModDev, &pstModDev->astDevChn[u32TargetChn]);

        pstOutputTaskBufConfig = CamOsMemAlloc(sizeof(mi_sys_ChnTaskOutBufConfig_t));
        if (!pstOutputTaskBufConfig)
        {
            DBG_ERR(0x11c3, "fail to alloc mem\n");
            return FALSE;
        }
        CamOsMemset(pstOutputTaskBufConfig, 0, sizeof(mi_sys_ChnTaskOutBufConfig_t));
        pstOutputTaskBufConfig->u16ChnId = u32TargetChn;
        MI_SYS_PERF_CALL(0x11cb, E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK, (&pstModDev->astDevChn[pstOutputTaskBufConfig->u16ChnId].astChnPass[u8PassId]), 2000000,
                         eTaskPrepareRes = pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstOutputTaskBufConfig, 1,
                                                                                                    pstDevPass->pstModDev->pUsrData));
        if (eTaskPrepareRes != E_MI_SYS_TASK_PREPARE_SUCCESS)
        {
            pstDevPass->pstModDev->astDevChn[u32TargetChn].au32PreTaskCnt[1]++;
            eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto kickoff;
        }

        pstDevPass->pstModDev->astDevChn[u32TargetChn].au32PreTaskCnt[0]++;
        u16MaxValidOutputPortNum = 0;
        for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
        {
            if (pstOutputTaskBufConfig->bNeedAllocOutputBuf[i])
            {
                pstOutputTaskBufConfig->astOutputPortPerfBufConfig[i].u64TargetPts = (MI_U64)-1;
                u16MaxValidOutputPortNum = i + 1;
            }
        }
        MI_SYS_BUG_ON(0x11de, u16MaxValidOutputPortNum == 0);
        MI_SYS_BUG_ON(0x11e0, pstOutputTaskBufConfig->u16ChnId >= pstModDev->u16DevChnNum);
        pstChnPass = &pstModDev->astDevChn[pstOutputTaskBufConfig->u16ChnId].astChnPass[u8PassId];
        if (!_MI_SYS_Pass_IsChnOuputPortUsed(pstChnPass))
        {
            eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto kickoff;
        }

        pstAsyncOutputTask = CamOsMemCacheAlloc(&g_miSysOutputtaskinfoCachep);
        if (!pstAsyncOutputTask)
        {
            DBG_ERR(0x11e9, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
            eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto kickoff;
        }
        CamOsMemset(pstAsyncOutputTask, 0, sizeof(mi_sys_InternalChnOutputTaskInfo_t));
        pstAsyncOutputTask->pstDevPass = pstDevPass;
        pstAsyncOutputTask->pstChnPass = pstChnPass;
        pstAsyncOutputTask->stOutputTaskInfo.u8PassId = pstDevPass->u8PassId;
        pstAsyncOutputTask->stOutputTaskInfo.u16ChnId = pstOutputTaskBufConfig->u16ChnId;
        pstAsyncOutputTask->stOutputTaskInfo.u16MaxValidOutputPortNum = u16MaxValidOutputPortNum;
        pstAsyncOutputTask->u32InferFrameNumber = pstRTInfo->u32AsyncOutputAccumFrameNumber;
        pstAsyncOutputTask->stOutputTaskInfo.eRam = E_MI_SYS_NONE;
        pstAsyncOutputTask->stOutputTaskInfo.phyRamAddr = (MI_PHY)-1;
        s64TaskBufContentPendingInNS = _MI_SYS_Pass_CalcBufPending(pstDevPass);
        pstAsyncOutputTask->stChnPipeLatency.s64TaskBufContentTimeStampInNS = mi_sys_get_boot_time_in_ns() + s64TaskBufContentPendingInNS;
        pstAsyncOutputTask->stChnPipeLatency.bStartRecording = s64TaskBufContentPendingInNS > 0;
        MI_SYS_BUG_ON(0x11fa, pstAsyncOutputTask->stOutputTaskInfo.u16MaxValidOutputPortNum > pstAsyncOutputTask->pstChnPass->u8OutputPortNum);
        CAM_OS_INIT_LIST_HEAD(&pstAsyncOutputTask->list_in_work_queue);

        if (pstDevPass->pstModDev->astModuleDevOps.onConfigRamBuf)
        {
            mi_sys_RamBufConf_t stRamBufCfg = {0};

            pstDevPass->pstModDev->astModuleDevOps.onConfigRamBuf(pstDevPass->pstModDev, pstDevPass->pstModDev->u8DevId, &stRamBufCfg);
            if (stRamBufCfg.eRamTypeCfg == E_MI_SYS_NEND_SRAM || stRamBufCfg.eRamTypeCfg == E_MI_SYS_NEND_DRAM)
            {
                if (MI_SYS_Sram_PreAllocBuf(pstDevPass->pstModDev, stRamBufCfg.u32RamSize, stRamBufCfg.eRamTypeCfg) != MI_SUCCESS)
                {
                    CamOsMemCacheFree(&g_miSysOutputtaskinfoCachep, pstAsyncOutputTask);
                    DBG_INFO(0x1213, "_MI_SYS_Pass_PrepareOutputTaskBuf() Faild in[%d]\n", CamOsThreadGetID());
                    pstAsyncOutputTask = NULL;
                    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                    goto kickoff;
                }
                pstAsyncOutputTask->stOutputTaskInfo.eRam = pstDevPass->pstModDev->stDevRamInfo.eRam;
                pstAsyncOutputTask->stOutputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevRamInfo.phyRamAddr;
                pstAsyncOutputTask->stOutputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevRamInfo.u32RamSize;
            }
            else if (pstDevPass->pstModDev->stDevRamInfo.bIsAllocDev)
            {
                MI_SYS_Sram_FreeBuf(pstDevPass->pstModDev, TRUE);
            }
        }

        MI_SYS_BUG_ON(0x121e, !pstAsyncOutputTask->pstChnPass || pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_BUG_ON(0x1220, !pstAsyncOutputTask->pstChnPass->pstDevChn || pstAsyncOutputTask->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
        MI_SYS_BUG_ON(0x1222, !pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev || pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

        ret = _MI_SYS_Pass_PrepareOutputTaskBuf(NULL, pstAsyncOutputTask, pstOutputTaskBufConfig);
        if (ret == MI_SUCCESS)
        {
            pstRTInfo->u32InferSequenceNumber = 0;
            pstRTInfo->u32InferPulseIndex += 2;
            if (pstRTInfo->u32InferPulseIndex == 0)
                pstRTInfo->u32InferPulseIndex = -1;
            u16SWKickoffFence = _MI_SYS_Pass_GetNextSWFence(pstRTInfo);
            pstAsyncOutputTask->stOutputTaskInfo.u16TaskFence = u16SWKickoffFence;

            if (pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo
                && pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                              pstDevPass->pstModDev->pUsrData)
                       == E_MI_SYS_TASK_PREPARE_DROP)
            {
                DBG_INFO(0x1236, "OnPrepareAsyncOutputTaskMetaInfo() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n", pstRTInfo->comm_name,
                         pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->eModuleId, pstAsyncOutputTask->pstDevPass->pstModDev->u8DevId, pstAsyncOutputTask->pstDevPass->u8PassId,
                         pstAsyncOutputTask->pstChnPass->pstDevChn->u16ChannelId);
                MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                CamOsMemRelease(pstOutputTaskBufConfig);
                pstAsyncOutputTask = NULL;
                continue;
            }
            MI_SYS_InferGraph_KickoffRealTimeOutputTasks(pstRTInfo, pstAsyncOutputTask);
            pstAsyncOutputTask->u16SWKickOffFence = u16SWKickoffFence;
            pstAsyncOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
            pstAsyncOutputTask->u64EnqueueJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
            pstAsyncOutputTask->u64LastWarningJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
            if (pstDevPass->bAsyncOutRealtime)
                pstAsyncOutputTask->stChnPipeLatency.s64TaskBufContentTimeStampInNS -= pstDevPass->s64EnqueInterval;

            CamOsTsemDown(&pstDevPass->PmStatusSemlock);
            if ((pstDevPass->u16PmFlags & 1) || MI_SYS_PM_RuntimeResumeDevPass(pstDevPass) != MI_SUCCESS)
            {
                MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                CamOsTsemUp(&pstDevPass->PmStatusSemlock);
                pstAsyncOutputTask = NULL;
                eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                goto kickoff;
            }
            MI_SYS_PERF_CALL(0x125c, E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK, pstAsyncOutputTask->pstChnPass, 4000000,
                             eTaskStatus = pstDevPass->stPassOpsInfo.EnqueueAsyncOutputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                            pstDevPass->pstModDev->pUsrData));
            CamOsTsemUp(&pstDevPass->PmStatusSemlock);
            pstAsyncOutputTask->pstChnPass->pstDevChn->au32EnqTaskCnt[eTaskStatus]++;
            MI_SYS_InferGraph_RecAction(pstRTInfo, pstAsyncOutputTask->pstChnPass, E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK, pstAsyncOutputTask->u32InferFrameNumber,
                                        &pstAsyncOutputTask->stChnPipeLatency);

            if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER || eTaskStatus == E_MI_SYS_TASK_DROP)
            {
                for (i = 0; i < pstChnPass->u8OutputPortNum; i++)
                {
                    if (pstAsyncOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[i])
                    {
                        _MI_SYS_UpdateInterval(pstDevPass);
                        break;
                    }
                }
                DBG_INFO(0x1275, "EnqueueAsyncOutputTask() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n", pstRTInfo->comm_name,
                         pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->eModuleId, pstAsyncOutputTask->pstDevPass->pstModDev->u8DevId, pstAsyncOutputTask->pstDevPass->u8PassId,
                         pstAsyncOutputTask->pstChnPass->pstDevChn->u16ChannelId);
                MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                pstAsyncOutputTask = NULL;
            }
            else
            {
                MI_SYS_InferGraph_KickoffDMABasedLowLatencyOutputTasks(pstRTInfo, pstAsyncOutputTask);
                pstRTInfo->u32AsyncOutputAccumFrameNumber++;
                if (eTaskStatus == E_MI_SYS_TASK_DONE)
                {
                    MI_SYS_ChnPass_t *pstTaskChnPass = pstAsyncOutputTask->pstChnPass;
                    MI_U32 u32InferFrameNumber = pstAsyncOutputTask->u32InferFrameNumber;
                    MI_SYS_ChnPipeLatency_t stChnPipeLatency;

                    CamOsMemcpy(&stChnPipeLatency, &pstAsyncOutputTask->stChnPipeLatency, sizeof(MI_SYS_ChnPipeLatency_t));
                    _MI_SYS_Pass_FinishAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                    MI_SYS_InferGraph_RecAction(pstRTInfo, pstTaskChnPass, E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH, u32InferFrameNumber, &stChnPipeLatency);
                    pstAsyncOutputTask = NULL;
                }
                else if (eTaskStatus == E_MI_SYS_TASK_RUNING)
                {
                    _MI_SYS_UpdateInterval(pstDevPass);
                }
            }
        }
        else
        {
            CamOsMemCacheFree(&g_miSysOutputtaskinfoCachep, pstAsyncOutputTask);
            DBG_INFO(0x1294, "_MI_SYS_Pass_PrepareOutputTaskBuf() Faild in[%d]\n", CamOsThreadGetID());
            pstAsyncOutputTask = NULL;
            eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        }

    kickoff:
        if (pstAsyncOutputTask)
            _MI_SYS_Pass_ProcessDelayTasksnKickOff(pstRTInfo, pstAsyncOutputTask);
        CamOsMemRelease(pstOutputTaskBufConfig);
        if (eTaskStatus == E_MI_SYS_TASK_RUNING)
        {
            MI_SYS_BUG_ON(0x12a8, !pstAsyncOutputTask);
            CamOsTsemDown(&pstDevPass->output_task_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstAsyncOutputTask->list_in_work_queue, &pstDevPass->output_working_tasklist);
            CamOsTsemUp(&pstDevPass->output_task_semlock);
            if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0 && ++u32TaskCount == pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count)
                return FALSE;
            bDidSomeProgress = TRUE;
        }
    }
    return bDidSomeProgress;
}

static void _MI_SYS_Pass_WorkerThreadTimeoutMonitor(void *data)
{
    MI_SYS_Pass_TimerMonitorInfo_t *pstTimerInfo = (MI_SYS_Pass_TimerMonitorInfo_t *)data;

    DBG_WRN(0x12c1, "mod%u dev%u pass%u infer timeout for 10 seconds\n", pstTimerInfo->pstDevPass->pstModDev->eModuleId, pstTimerInfo->pstDevPass->pstModDev->u8DevId,
            pstTimerInfo->pstDevPass->u8PassId);
    if (g_stMiSysModRefDbgParam.g_bEnablePrintBacktrace)
    {
        MI_SYS_ShowAllTask();
        CamOsTimerModify(pstTimerInfo->pCurTimer, 12000);
    }
    else
    {
        CamOsTimerModify(pstTimerInfo->pCurTimer, 2000);
    }
}

void *MI_SYS_Pass_InternalAsyncOutputWorkerThread(void *pstDevParam)
{
    mi_sys_DevPassRTInfo_t stRTInfo;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pstDevParam;
    MI_U8 u8PassId;
    MI_S64 s64CurTimeInNS;
    MI_U64 u64LastWRNJiffiess;
    CamOsTimer_t monitorTimer;
    MI_SYS_Pass_TimerMonitorInfo_t timerInfo;
    MI_U32 u32ISRCnt;

    u64LastWRNJiffiess = CamOsGetJiffies();
    u8PassId = pstDevPass - pstDevPass->pstModDev->pstDevPasses;
    MI_SYS_BUG_ON(0x12e5, u8PassId >= pstDevPass->pstModDev->u8DevPassNum);
    MI_SYS_INIT_RTINFO(&stRTInfo);
    CamOsThreadGetName(NULL, stRTInfo.comm_name, sizeof(stRTInfo.comm_name) - 1);
    CamOsTimerInit(&monitorTimer);
    timerInfo.pTask = NULL;
    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pstDevPass = pstDevPass;
    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, _MI_SYS_Pass_WorkerThreadTimeoutMonitor);

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING)
        {
            CamOsMsSleepInterruptible(10);
            continue;
        }
        u32ISRCnt = pstDevPass->u32ISRCnt;
        CamOsTimerModify(&monitorTimer, 10000);
        pstDevPass->bNewEvent = FALSE;
        MI_SYS_BUG_ON(0x1304, !pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig || !pstDevPass->u8InputPortNum);
        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.pstDelayProcDevPass = NULL;
        stRTInfo.bMainWorkerThread = FALSE;
        if (MI_SYS_Pass_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass))
            continue;
        CamOsConditionTimedWait(&pstDevPass->output_thread_waitqueue,
                                pstDevPass->bInternalInputDequeueEvent || pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewEvent == TRUE,
                                pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
        pstDevPass->bInternalInputDequeueEvent = FALSE;
        if (CamOsJiffiesDiff(u64LastWRNJiffiess, CamOsGetJiffies()) >= 5 * CamOsGetHz())
        {
            u64LastWRNJiffiess = CamOsGetJiffies();
            s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
            if (s64CurTimeInNS - pstDevPass->last_async_wakeup_event_NS >= 5000000000LL)
                DBG_INFO(0x131d, "[%s]ROOT module%d pass %d no wakeup event for more than 5 seconds!\n", stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, u8PassId);
        }
    }

    stRTInfo.pCmdInf = NULL;
    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex += 2;
    if (stRTInfo.u32InferPulseIndex == 0)
        stRTInfo.u32InferPulseIndex = -1;
    stRTInfo.u32InferSequenceNumber = 0;
    stRTInfo.bMainWorkerThread = FALSE;
    CamOsTimerDeleteSync(&monitorTimer);
    CamOsTimerDeinit(&monitorTimer);
    CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
    _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
    CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
    return 0;
}

static MI_BOOL _MI_SYS_Pass_MainWorkerThreadHasJobs(MI_SYS_DevPass_t *pstDevPass, MI_U32 lastISRCnt, MI_BOOL *pbBufTaskPending)
{
    *pbBufTaskPending = TRUE;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue) || !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue) || pstDevPass->bNeedSyncDevConfig || pstDevPass->bWaitCmdqDone
        || pstDevPass->bNeedReset)
        return TRUE;
    *pbBufTaskPending = FALSE;
    return FALSE;
}

static MI_BOOL _MI_SYS_Pass_SelfThreadDrive(MI_SYS_DevPass_t *pstDevPass)
{
    return pstDevPass->stInferDAGInfo.bFinalRenderRootFlag || pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive;
}

MI_S32 MI_SYS_Pass_SyncDevConfig(MI_SYS_DevPass_t *pstDevPass, MI_SYS_Cmdq_Info_t *pstCmdqInfo)
{
    MI_BOOL bNeedKickCmdq;

    CamOsTsemDown(&pstDevPass->stSyncDevSemlock);
    if (pstDevPass->bNeedSyncDevConfig && pstDevPass->stPassOpsInfo.OnSyncDevConfig)
    {
        bNeedKickCmdq = FALSE;
        if (pstDevPass->stPassOpsInfo.OnSyncDevConfig(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstCmdqInfo), &bNeedKickCmdq, pstDevPass->pstModDev->pUsrData) == MI_SUCCESS && pstCmdqInfo && bNeedKickCmdq)
        {
            MI_SYS_Cmdq_KickOffCMDQ(pstCmdqInfo);
            pstDevPass->u16CmdqIntLastKickoffFence = pstCmdqInfo->u16LastKickOffFence;
        }
        pstDevPass->bNeedSyncDevConfig = FALSE;
    }
    if (pstDevPass->bWaitCmdqDone && (!pstCmdqInfo || MI_SYS_Cmdq_IsSWFenceDone(pstCmdqInfo, pstDevPass->u16CmdqIntLastKickoffFence)))
    {
        pstDevPass->bWaitCmdqDone = FALSE;
        CamOsTsemUp(&pstDevPass->stSyncDevSemlock);
        CamOsConditionWakeUpAll(&pstDevPass->dev_config_sync_waitqueue);
        return MI_SUCCESS;
    }
    CamOsTsemUp(&pstDevPass->stSyncDevSemlock);
    return MI_SUCCESS;
}

static void _MI_SYS_Pass_SetCmdqIntfIfNeeded(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    if (!pstRTInfo->pCmdInf && !_MI_SYS_IMPL_RejectCmdq(pstDevPass))
    {
        CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
        pstRTInfo->pCmdInf = MI_SYS_Cmdq_GetCMDQ(pstDevPass);
        if (pstRTInfo->pCmdInf)
            MI_SYS_PASS_PRINT_CMDQ(DBG_KMSG, 0x137b, pstDevPass, pstRTInfo);
        CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
    }
    if (pstDevPass->pstLastCmdQ != pstRTInfo->pCmdInf)
    {
        CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
        _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, pstRTInfo, TRUE);
        MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
        pstDevPass->pstLastCmdQ = MI_SYS_Cmdq_DupCMDQ(pstRTInfo->pCmdInf);
        MI_SYS_PASS_PRINT_CMDQ(DBG_KMSG, 0x1388, pstDevPass, pstRTInfo);
        CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
    }
}

void MI_SYS_Pass_NotifyWakeupForceCheck(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevPass_t *pstDevPass = &pstModDev->pstDevPasses[u8PassId];

    MI_SYS_BUG_ON(0x1686, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x1687, u8PassId >= pstModDev->u8DevPassNum);
    pstDevPass->bForceCheck = TRUE;
    MI_SYS_Pass_NotifyWakeupISREvent(miSysDrvHandle, u8PassId, s16ChnId, TRUE);
}

static MI_BOOL _MI_SYS_Pass_IsConcurrentTasksExceedMaxCnt(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_ModDev_t *pstModDev = pstDevPass->pstModDev;
    MI_U8 u8PassId = pstDevPass->u8PassId;
    struct CamOsListHead_t *pos;
    MI_U32 u32PendingInputTaskCnt = 0;
    MI_U32 u32MaxConcurrentInputTaskCnt;

    CamOsTsemDown(&pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstDevPass->input_working_tasklist)
    {
        u32PendingInputTaskCnt++;
    }
    CamOsTsemUp(&pstDevPass->input_task_semlock);

    if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0)
    {
        u32MaxConcurrentInputTaskCnt = pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count;
        if (u32MaxConcurrentInputTaskCnt > pstModDev->u16DevChnNum * 4)
        {
            DBG_WRN(0x13a6, "module mod%d pass%d has only %d devchns but required %d concurrent tasks, force it to be %d!\n", pstDevPass->pstModDev->eModuleId, u8PassId,
                    pstModDev->u16DevChnNum, pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count, pstModDev->u16DevChnNum * 4);
            u32MaxConcurrentInputTaskCnt = pstModDev->u16DevChnNum * 4;
        }
    }
    else
    {
        u32MaxConcurrentInputTaskCnt = pstRTInfo->pCmdInf ? 2 : 1;
    }
    return u32PendingInputTaskCnt >= u32MaxConcurrentInputTaskCnt;
}

void *MI_SYS_Pass_InternalMainWorkerThread(void *pstDevParam)
{
    MI_S64 s64CurTimeInNS;
    MI_S64 s64TimeToSleepInNS;
    MI_SYS_Buf_Ref_t *pstBufRef;
    mi_sys_DevPassRTInfo_t stRTInfo;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pstDevParam;
    MI_U8 u8PassId;
    MI_U64 u64LastWRNJiffiess;
    CamOsTimer_t monitorTimer;
    MI_SYS_Pass_TimerMonitorInfo_t timerInfo;
    MI_BOOL bBufTaskPending;
    MI_U32 u32ISRCnt;

    u64LastWRNJiffiess = CamOsGetJiffies();
    u8PassId = pstDevPass->u8PassId;
    MI_SYS_BUG_ON(0x13d2, u8PassId >= pstDevPass->pstModDev->u8DevPassNum);
    pstDevPass->u64WorkerThreadStartJiffies = CamOsGetJiffies();
    pstDevPass->bInternalInputDequeueEvent = FALSE;
    MI_SYS_INIT_RTINFO(&stRTInfo);
    CamOsThreadGetName(NULL, stRTInfo.comm_name, sizeof(stRTInfo.comm_name) - 1);
    stRTInfo.bMainWorkerThread = TRUE;
    CamOsTimerInit(&monitorTimer);
    timerInfo.pTask = NULL;
    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pstDevPass = pstDevPass;
    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, _MI_SYS_Pass_WorkerThreadTimeoutMonitor);

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING)
        {
            CamOsMsSleepInterruptible(10);
            continue;
        }
        u32ISRCnt = pstDevPass->u32ISRCnt;
        CamOsTimerModify(&monitorTimer, 10000);
        pstDevPass->bNewEvent = FALSE;
        CamOsTsemDown(&pstDevPass->PmStatusSemlock);
        pstDevPass->u16PmFlags &= ~2;
        CamOsTsemUp(&pstDevPass->PmStatusSemlock);

        if (!_MI_SYS_Pass_SelfThreadDrive(pstDevPass))
        {
            if (stRTInfo.pCmdInf)
            {
                CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
                if (pstDevPass->pstLastCmdQ == stRTInfo.pCmdInf)
                {
                    _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
                    MI_SYS_PASS_PRINT_CMDQ(DBG_KMSG, 0x1403, pstDevPass, &stRTInfo);
                    MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
                    pstDevPass->pstLastCmdQ = NULL;
                }
                MI_SYS_Cmdq_PutCMDQ(stRTInfo.pCmdInf);
                stRTInfo.pCmdInf = NULL;
                CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
            }
            else if (pstDevPass->pstLastCmdQ)
            {
                _MI_SYS_Pass_CheckTaskStatus(pstDevPass, &stRTInfo);
            }

            if (_MI_SYS_Pass_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending) && bBufTaskPending && CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt)
                && CamOsJiffiesDiff(pstDevPass->last_inputbuf_process_tick, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                DBG_WRN(0x1417, "[%s] NON-SelfDrive module mod%d pass%d input buffer has not been processed for more than 2 seconds!\n", stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId,
                        u8PassId);
                pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
            }
            if (MI_SYS_PM_RuntimeSuspendDevPass(pstDevPass))
                continue;
            CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue,
                                    pstDevPass->u32ISRCnt != u32ISRCnt || _MI_SYS_Pass_SelfThreadDrive(pstDevPass) || (pstDevPass->u16PmFlags & 2) || pstDevPass->bNewEvent == TRUE,
                                    pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

    reset:
        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.bMainWorkerThread = TRUE;
        stRTInfo.pstDelayProcDevPass = NULL;
        if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag && pstDevPass->pstLastCmdQ && pstDevPass->pstLastCmdQ->bDelayReset)
        {
            MI_S64 s64EndResetTimeInNS;

            MI_SYS_Cmdq_Reset(pstDevPass->pstLastCmdQ);
            pstDevPass->pstLastCmdQ->bDelayReset = FALSE;
            pstDevPass->pstLastCmdQ->u16CmdqResetCount++;
            pstDevPass->bNeedReset = TRUE;
            MI_SYS_Cmdq_KickOffCMDQ(stRTInfo.pCmdInf);
            pstDevPass->u16CmdqIntLastKickoffFence = stRTInfo.pCmdInf->u16LastKickOffFence;
            s64EndResetTimeInNS = mi_sys_get_boot_time_in_ns();
            DBG_KMSG(0x143e, "[%s]ROOT mod%d pass%d s64StartResetTimeInNS[%lld] s64EndResetTimeInNS[%lld] start~end[%lld]!\n", stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, u8PassId,
                     pstDevPass->pstLastCmdQ->s64StartResetTimeInNS, s64EndResetTimeInNS, s64EndResetTimeInNS - pstDevPass->pstLastCmdQ->s64StartResetTimeInNS);
        }

        if (pstDevPass->u8InputPortNum == 0)
        {
            _MI_SYS_Pass_SetCmdqIntfIfNeeded(&stRTInfo, pstDevPass);
            if (MI_SYS_Pass_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass))
                continue;
            CamOsConditionTimedWait(&pstDevPass->output_thread_waitqueue, pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewEvent == TRUE || (pstDevPass->u16PmFlags & 2),
                                    pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

        if (!_MI_SYS_Pass_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending))
        {
            if (MI_SYS_PM_RuntimeSuspendDevPass(pstDevPass))
                continue;
            CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue,
                                    _MI_SYS_Pass_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending) || (pstDevPass->u16PmFlags & 2) || pstDevPass->bNewEvent == TRUE,
                                    pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

        _MI_SYS_Pass_SetCmdqIntfIfNeeded(&stRTInfo, pstDevPass);
        MI_SYS_Pass_SyncDevConfig(pstDevPass, stRTInfo.pCmdInf);
        MI_SYS_Pass_DequeueInputOutputTasks(&stRTInfo, pstDevPass);
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
            MI_SYS_Pass_FinishOutputTasks(&stRTInfo, pstDevPass, -1);
        if (MI_SYS_PM_RuntimeSuspendDevPass(pstDevPass))
            continue;

        s64TimeToSleepInNS = 100000000;
        if (!_MI_SYS_Pass_IsConcurrentTasksExceedMaxCnt(&stRTInfo, pstDevPass))
        {
            CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
            if (pstDevPass->u8InputPortNum && CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue) && CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
            {
                CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            }
            else
            {
                s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
                if (!CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
                    pstBufRef = CAM_OS_LIST_ENTRY(pstDevPass->direct_input_queue.pNext, MI_SYS_Buf_Ref_t, list_in_pass);
                else
                    pstBufRef = CAM_OS_LIST_ENTRY(pstDevPass->cur_working_input_queue.pNext, MI_SYS_Buf_Ref_t, list_in_pass);
                s64TimeToSleepInNS = pstBufRef->uTimeStamp.s64FireTimeStampInNS - s64CurTimeInNS;
                CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
                if (s64TimeToSleepInNS <= 0)
                {
                    stRTInfo.u32InferPulseIndex += 2;
                    if (stRTInfo.u32InferPulseIndex == 0)
                        stRTInfo.u32InferPulseIndex = -1;
                    stRTInfo.u32InferSequenceNumber = 0;
                    if (pstDevPass->stPassOpsInfo.BarrierByPass
                        && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_Cmdq_GetPhaseMhalcmdq(stRTInfo.pCmdInf), pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
                    {
                        _MI_SYS_Pass_KickOffDevPassInputBufs(&stRTInfo, pstDevPass, -1, -1);
                    }
                    else if (_MI_SYS_Pass_KickOffDevPassInputBufs(&stRTInfo, pstDevPass, -1, 1))
                    {
                        _MI_SYS_Pass_ProcessDelayTasksnKickOff(&stRTInfo, NULL);
                        continue;
                    }
                    else
                    {
                        s64TimeToSleepInNS = 100000000;
                    }
                }
                else if (s64TimeToSleepInNS >= 2000000000LL)
                {
                    DBG_WRN(0x14b0, "the buf fire Time stamp abnormal s64TimeToSleepInNS= %lld  s64CurTimeInNS = %lld\n", s64TimeToSleepInNS, s64CurTimeInNS);
                    pstBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurTimeInNS;
                }
            }
        }

        _MI_SYS_Pass_ProcessDelayTasksnKickOff(&stRTInfo, NULL);
        if (pstDevPass->u16DelayCmdqResetMs != 0xffff && pstDevPass->pstLastCmdQ)
        {
            pstDevPass->pstLastCmdQ->s64StartResetTimeInNS = mi_sys_get_boot_time_in_ns();
            CamOsMsDelay(pstDevPass->u16DelayCmdqResetMs);
            pstDevPass->pstLastCmdQ->bDelayReset = TRUE;
            goto reset;
        }
        CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue, pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewEvent || (pstDevPass->u16PmFlags & 2),
                                pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : s64TimeToSleepInNS / 1000000);
        if (CamOsJiffiesDiff(u64LastWRNJiffiess, CamOsGetJiffies()) >= 5 * CamOsGetHz())
        {
            u64LastWRNJiffiess = CamOsGetJiffies();
            s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
            if (s64CurTimeInNS - pstDevPass->last_async_wakeup_event_NS >= 5000000000LL)
                DBG_WRN(0x14cb, "[%s]ROOT mod%d pass%d s64CurTimeInNS[%lld] s64TimeToSleepInNS[%lld] no wakeup event for more than 5 seconds!\n", stRTInfo.comm_name,
                        pstDevPass->pstModDev->eModuleId, u8PassId, s64CurTimeInNS, s64TimeToSleepInNS);
        }
    }

    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex += 2;
    if (stRTInfo.u32InferPulseIndex == 0)
        stRTInfo.u32InferPulseIndex = -1;
    stRTInfo.u32InferSequenceNumber = 0;
    stRTInfo.bMainWorkerThread = TRUE;
    CamOsTimerDeleteSync(&monitorTimer);
    CamOsTimerDeinit(&monitorTimer);
    CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
    _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
    MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
    pstDevPass->pstLastCmdQ = NULL;
    MI_SYS_PASS_PRINT_CMDQ(DBG_INFO, 0x14e1, pstDevPass, &stRTInfo);
    CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
    if (pstDevPass->bWaitCmdqDone)
    {
        pstDevPass->bWaitCmdqDone = FALSE;
        CamOsConditionWakeUpAll(&pstDevPass->dev_config_sync_waitqueue);
    }
    MI_SYS_Cmdq_PutCMDQ(stRTInfo.pCmdInf);
    return 0;
}

static MI_BOOL _MI_SYS_Pass_TryDequeueOutputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bForceCheck)
{
    MI_BOOL bDidSomeProcess = FALSE;
    MI_U32 i;
    MI_SYS_Cmdq_Info_t *pCmdInf;
    MI_U16 u16LastTskFence = 0xffff;
    MI_BOOL bSupportOutTaskReorder;
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTmpOutputTask;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_OutputPort_t *pstOutputPort;
    mi_sys_TaskStatus_e eTaskStatus;

    if (CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist))
        return FALSE;
    bSupportOutTaskReorder = pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder && pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder();
    pCmdInf = pstRTInfo->pCmdInf;
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;

restart:
    CamOsTsemDown(&pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurOutputTask, pstTmpOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
    {
        if (u16LastTskFence != 0xffff && !pstCurOutputTask->bFenceDone && !_MI_SYS_Cmdq_IsFenceGe(pstCurOutputTask->u16SWKickOffFence, u16LastTskFence))
        {
            DBG_WRN(0x1516, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n", pstRTInfo->comm_name,
                    pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                    pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, u16LastTskFence, pstCurOutputTask->u16SWKickOffFence);
        }
        u16LastTskFence = pstCurOutputTask->u16SWKickOffFence;

        if (pstCurOutputTask->u64EnqueueJiffies == MI_SYS_TASK_NOT_ENQUEUED_JIFFIES)
            continue;
        if (pstDevPass->u8InputPortNum && !pstDevPass->async_output_thread_handle && !pstCurOutputTask->bPeerInputTaskDone)
            continue;

        if (!_MI_SYS_Pass_IsOutputTaskCMDQDone(pstRTInfo, pstCurOutputTask))
        {
            for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
            {
                if (pstCurOutputTask->pstChnPass->pstOutputPorts[i].bEnableLowLatency && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                    && CAM_OS_TEST_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone))
                    goto check_status;
            }
            if (CamOsJiffiesDiff(pstCurOutputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(0x1538, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask's fence is not finished more than %lldms\n", pstRTInfo->comm_name,
                        pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                        pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
            if (!_MI_SYS_Pass_OutputTaskMayHang(pstCurOutputTask))
            {
                if (!bSupportOutTaskReorder || bForceCheck)
                    break;
                continue;
            }
            if (CamOsJiffiesDiff(pstCurOutputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(0x1559, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask is not finished more than %lldms\n force check output task status!!!!\n", pstRTInfo->comm_name,
                        pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                        pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
        }

    check_status:
        MI_SYS_PERF_CALL(0x1566, E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK, pstCurOutputTask->pstChnPass, 2000000,
                         eTaskStatus = pstDevPass->stPassOpsInfo.CheckOutputTaskStatus(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurOutputTask->stOutputTaskInfo,
                                                                                       CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())),
                                                                                       pstDevPass->pstModDev->pUsrData));
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstCurOutputTask->pstChnPass, E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK, pstCurOutputTask->u32InferFrameNumber, &pstCurOutputTask->stChnPipeLatency);
        if (eTaskStatus == E_MI_SYS_TASK_RUNING && _MI_SYS_Pass_OutputTaskLostReceiver(pstCurOutputTask))
        {
            DBG_WRN(0x1569, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] no frame for %lldms and nothing bound, drop output\n", pstRTInfo->comm_name,
                    pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                    pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())));
            eTaskStatus = E_MI_SYS_TASK_DROP;
        }
        pstCurOutputTask->pstChnPass->pstDevChn->au32CheckOutputTaskCnt[eTaskStatus % 5]++;

        if (eTaskStatus == E_MI_SYS_TASK_RUNING)
        {
            if (CamOsJiffiesDiff(pstCurOutputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(0x1577, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] output not finished more than %lldms\n", pstRTInfo->comm_name,
                        pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                        pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
            if (bSupportOutTaskReorder)
                continue;
            break;
        }
        else if (eTaskStatus == E_MI_SYS_TASK_PARTIAL_DONE)
        {
            for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
            {
                if (!CAM_OS_TEST_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone))
                    continue;
                pstOutputPort = &pstCurOutputTask->pstChnPass->pstOutputPorts[i];
                if (pstOutputPort->bEnableLowLatency && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] && pstCurOutputTask->stOutputTaskInfo.bOutputPortBufPartialDone[i])
                {
                    pstBufRef = CAM_OS_CONTAINER_OF(pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo);
                    MI_SYS_BUG_ON(0x1594, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);
                    CAM_OS_CLEAR_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone);
                    MI_SYS_Pass_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);
                }
            }
            if (bSupportOutTaskReorder)
                continue;
            break;
        }

        if (eTaskStatus == E_MI_SYS_TASK_DROP && _MI_SYS_Pass_IsOutputTaskHwringOrRealtimeType(pstCurOutputTask))
            pstCurOutputTask->pstChnPass->pstDevChn->au32CheckOutputTaskCnt[5]++;
        if (pstCurOutputTask->pKickoffCmdInf)
            MI_SYS_Cmdq_CalculatePts(pstCurOutputTask->pKickoffCmdInf, pstCurOutputTask->u16SWKickOffFence, &pstCurOutputTask->stOutputTaskInfo.u64FencePts,
                                     pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);

        CAM_OS_LIST_DEL(&pstCurOutputTask->list_in_work_queue);
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        MI_SYS_PERF_CALL(0x15ae, E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK, pstCurOutputTask->pstChnPass, 2000000,
                         pstDevPass->stPassOpsInfo.DequeueOutputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurOutputTask->stOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstCurOutputTask->pstChnPass, E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK, pstCurOutputTask->u32InferFrameNumber, &pstCurOutputTask->stChnPipeLatency);
        pstCurOutputTask->pstChnPass->pstDevChn->au32DeqOutputTaskCnt[eTaskStatus % 5]++;
        if (pstCurOutputTask->pstDirecBufInfo)
            pstCurOutputTask->pstDirecBufInfo->eOutputTaskStatus = eTaskStatus;

        if (eTaskStatus == E_MI_SYS_TASK_DONE)
        {
            for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
            {
                if (pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->u64Pts == (MI_U64)-1)
                    pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->u64Pts = pstDevPass->last_async_wakeup_event_NS / 1000;
                if (pstCurOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[i] && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                    && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    MI_SYS_FrameData_PhySignalType ePhylayoutType = pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->stFrameData.ePhylayoutType;

                    if (ePhylayoutType == REALTIME_FRAME_DATA || ePhylayoutType == RINGBUF_FRAME_DATA)
                        pstCurOutputTask->pstChnPass->pstDevChn->au32CheckOutputTaskCnt[5]++;
                }
            }
            CamOsTsemDown(&pstDevPass->output_task_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstCurOutputTask->list_in_work_queue, &pstDevPass->output_finished_tasklist);
            CamOsTsemUp(&pstDevPass->output_task_semlock);
        }
        else
        {
            if (eTaskStatus == E_MI_SYS_TASK_DROP)
            {
                for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
                {
                    if (pstCurOutputTask->pstChnPass->pstOutputPorts[i].pstUserPort)
                        MI_SYS_Frc_StepRcBufDispatch(pstCurOutputTask->pstChnPass->pstOutputPorts[i].pstUserPort);
                }
            }
            MI_SYS_InferGraph_ProcessChnPassNextInqueueTasks(pstRTInfo, pstCurOutputTask->pstChnPass);
            MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
        }
        bDidSomeProcess = TRUE;
        goto restart;
    }
    CamOsTsemUp(&pstDevPass->output_task_semlock);
    pstRTInfo->pCmdInf = pCmdInf;
    return bDidSomeProcess;
}

void MI_SYS_Pass_RescursivelyResetDropInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_DevPass_t *pstDevPass = pstChnPass->pstDevPass;

    MI_SYS_InferGraph_ProcessChnPassNotifyReset(pstRTInfo, pstChnPass);
    if (pstDevPass->u32LastResetSequenceNumber < pstDevPass->u32CurWorkingSequenceNumber)
    {
        DBG_WRN(0x1600, "Module %d Dev %d Reset", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId);
        if (pstDevPass->stPassOpsInfo.OnResetDevPass)
            pstDevPass->stPassOpsInfo.OnResetDevPass(pstDevPass->pstModDev, _MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->pstModDev->pUsrData);
        pstDevPass->u16ResetCount++;
    }
    _MI_SYS_Pass_ForceDropAllBufInQueue(pstRTInfo, pstDevPass);
    pstDevPass->bNeedReset = FALSE;
    pstDevPass->u32LastResetSequenceNumber = pstDevPass->u32CurWorkingSequenceNumber;
    CamOsConditionWakeUpAll(&pstDevPass->dev_reset_waitqueue);
}

void MI_SYS_Pass_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_BOOL bDequeueInput = pstRTInfo->bMainWorkerThread;
    MI_BOOL bDequeueOutput = !pstRTInfo->bMainWorkerThread || !pstDevPass->async_output_thread_handle;
    MI_BOOL bForceCheck = pstDevPass->bForceCheck;
    MI_U16 u16ChnId;

    if (pstDevPass->bNeedReset)
    {
        for (u16ChnId = 0; u16ChnId < pstDevPass->pstModDev->u16DevChnNum; u16ChnId++)
            MI_SYS_Pass_RescursivelyResetDropInputOutputTasks(pstRTInfo, &pstDevPass->pstModDev->astDevChn[u16ChnId].astChnPass[pstDevPass->u8PassId]);
    }

    if (bDequeueInput && !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist))
    {
        if (_MI_SYS_Pass_TryDequeueInputTaskNoLock(pstRTInfo, pstDevPass, bForceCheck) && !bDequeueOutput)
        {
            pstDevPass->bInternalInputDequeueEvent = TRUE;
            CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
        }
    }
    if (bDequeueOutput && !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist))
        _MI_SYS_Pass_TryDequeueOutputTaskNoLock(pstRTInfo, pstDevPass, bForceCheck);
    if (bForceCheck)
        pstDevPass->bForceCheck = FALSE;
}

MI_S32 MI_SYS_Pass_NotifySyncDevConfig(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S32 bWaitCmdqDone, MI_S32 s32TimeOutMs)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32 s32TmpTimeOutMs;
    MI_U64 enterJiffies;
    MI_U64 exitJiffies;

    enterJiffies = CamOsGetJiffies();
    MI_SYS_BUG_ON(0x1642, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x1643, u8PassId >= pstModDev->u8DevPassNum);
    pstDevPass = &pstModDev->pstDevPasses[u8PassId];

    CamOsTsemDown(&pstDevPass->stSyncDevSemlock);
    if (pstDevPass->bNeedSyncDevConfig || pstDevPass->bWaitCmdqDone)
    {
        DBG_WRN(0x1649, "NotifySyncDevConfig is wait, due to double call");
        CamOsTsemUp(&pstDevPass->stSyncDevSemlock);
        return MI_ERR_SYS_FAILED;
    }
    pstDevPass->bWaitCmdqDone = bWaitCmdqDone;
    pstDevPass->bNeedSyncDevConfig = TRUE;
    CamOsTsemUp(&pstDevPass->stSyncDevSemlock);

    s32TmpTimeOutMs = s32TimeOutMs < 0 ? 100 : s32TimeOutMs;
    do
    {
        CamOsConditionTimedWait(&pstDevPass->dev_config_sync_waitqueue, !pstDevPass->bWaitCmdqDone, s32TmpTimeOutMs);
    } while (pstDevPass->bWaitCmdqDone == TRUE && s32TimeOutMs < 0);

    if (s32TimeOutMs > 0)
    {
        exitJiffies = CamOsJiffiesToMs(CamOsJiffiesDiff(enterJiffies, CamOsGetJiffies()));
        if (exitJiffies > s32TmpTimeOutMs)
            DBG_WRN(0x1662, "NotifySync mod%u dev%u pass%d timeout for %llums\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId, exitJiffies);
        if (pstDevPass->bWaitCmdqDone)
            return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

void MI_SYS_Pass_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId, MI_BOOL bForceWakeup)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(0x166d, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(0x166e, u8PassId >= pstModDev->u8DevPassNum);
    pstDevPass = &pstModDev->pstDevPasses[u8PassId];

    if (!pstDevPass->pstLastCmdQ
        || (pstDevPass->stPassOpsInfo.WakeUpBySelf && pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData)) || bForceWakeup)
    {
        if (pstDevPass->pstModDev->bEnableChnIsrCheck && s16ChnId >= 0 && s16ChnId < pstModDev->u16DevChnNum)
            CamOsAtomicIncReturn(&pstDevPass->pstModDev->astDevChn[s16ChnId].chnIsrDone);
        pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
        pstDevPass->u32ISRCnt++;
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
    }
    else
    {
        pstDevPass->u32DevISRCnt++;
    }
}

static MI_S32 _MI_SYS_Pass_ForceDropAllBufInQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_Ref_t *pstTempBufRef;
    MI_U16 u16ChnId;
    MI_U8 u8PortId;

    MI_SYS_BUG_ON(0x1695, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (u16ChnId = 0; u16ChnId < pstDevPass->pstModDev->u16DevChnNum; u16ChnId++)
    {
        pstModDev = pstDevPass->pstModDev;
        pstChnPass = &pstModDev->astDevChn[u16ChnId].astChnPass[pstDevPass->u8PassId];
        for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
        {
            pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
            MI_SYS_BUG_ON(0x169e, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(0x169f, pstChnPass != pstInputPort->pstChnPass);
            CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->cur_working_input_queue, list_in_port)
            {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                MI_SYS_Buf_ReleaseBufref(pstBufRef);
            }
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->direct_input_queue, list_in_port)
            {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                MI_SYS_Buf_ReleaseBufref(pstBufRef);
            }
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstInputPort->stDumpBindInBufQueue)) != NULL)
                MI_SYS_Buf_ReleaseBufref(pstBufRef);
            while ((pstBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstInputPort->stDumpInjectBufQueue)) != NULL)
                MI_SYS_Buf_ReleaseBufref(pstBufRef);
            CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);
        }
    }
    return MI_SUCCESS;
}
