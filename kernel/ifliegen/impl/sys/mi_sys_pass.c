#include "cam_os_wrapper.h"
#include <linux/string.h>
#include "mi_sys_init.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_impl.h"
#include "mi_sys_internal.h"
#include "mi_sys_pm.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_proc.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_common_param.h"
#include "mi_sys_directbuf_cust_heap.h"
#include "mi_sys_vma.h"
#include "mi_sys_mma.h"

#include "mi_sys_pass.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

#define MI_SYS_MAX_CHN_CNT        72
#define MI_SYS_TASK_NOT_ENQUEUED_JIFFIES 0xf0f
#define MI_SYS_SIDEBAND_MSG_ACKED 0x1000000000000000ULL

#define MI_SYS_SET_BUFFIELD_INFO(v2, chnId, pstModDev)              \
    do                                                           \
    {                                                            \
        MI_SYS_IMPL_BufFieldInfo_t stBufFieldInfo;                    \
        stBufFieldInfo.mMagicNum = __MI_SYS_BUFINFO_MAGIC_NUM__; \
        stBufFieldInfo.mChnId = chnId;                           \
        stBufFieldInfo.bChnBuf = 1;                              \
        stBufFieldInfo.mModDev = (MI_VIRT)(pstModDev);              \
        v2 = *(MI_VIRTx2 *)&stBufFieldInfo;                      \
    } while (0)
#define MI_SYS_ALIGN_CACHELINE(size) \
    (((size) - 1 + CamOsGetCacheLineSize()) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize())

#define MI_SYS_PERF_CALL(line, eOps, pstPerfChnPass, u32LimitNs, call)                                                              \
    ({                                                                                                                              \
        MI_U64 u64BegTickInNs = _mi_sys_GetBootTimeInNs();                                                                          \
        MI_U32 u32DiffNs;                                                                                                           \
        MI_U32 OpsDelayTimeMs;                                                                                                      \
        MI_S32 s32Ret = call;                                                                                                       \
        u32DiffNs = _mi_sys_GetBootTimeInNs() - u64BegTickInNs;                                                                     \
        if (s32Ret == MI_SUCCESS)                                                                                                   \
            _MI_SYS_IMPL_StaticChnPassPerf(pstPerfChnPass, eOps, u32DiffNs);                                                        \
        else if (!_MI_SYS_IMPL_CheckReturnValue(eOps, s32Ret))                                                                      \
        {                                                                                                                           \
            DBG_ERR(line, "%s return value is invalid, ret = %d [M%d:D%d:P%d]\n", _MI_SYS_IMPL_ChnPassActionName(eOps), s32Ret,     \
                    (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u8DevId,           \
                    (pstPerfChnPass)->pstDevPass->u8PassId);                                                                        \
            MI_SYS_BUG(line);                                                                                                       \
        }                                                                                                                           \
        if (u32DiffNs >= 200000000)                                                                                                 \
            DBG_WRN(line, "%s costs %dus[M%d:D%d:P%d]\n", _MI_SYS_IMPL_ChnPassActionName(eOps), u32DiffNs / 1000,                   \
                    (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u8DevId,           \
                    (pstPerfChnPass)->pstDevPass->u8PassId);                                                                        \
        else if (u32DiffNs >= (u32LimitNs))                                                                                         \
            DBG_KMSG(line, "%s costs %dus[M%d:D%d:P%d]\n", _MI_SYS_IMPL_ChnPassActionName(eOps), u32DiffNs / 1000,                  \
                     (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u8DevId,          \
                     (pstPerfChnPass)->pstDevPass->u8PassId);                                                                       \
        OpsDelayTimeMs = MI_SYS_PROC_GetModuleOpsDelay((pstPerfChnPass)->pstDevPass->pstModDev->eModuleId,                          \
                                                       (pstPerfChnPass)->pstDevPass->pstModDev->u8DevId);                           \
        if (OpsDelayTimeMs)                                                                                                         \
            CamOsMsSleep(OpsDelayTimeMs);                                                                                           \
        s32Ret;                                                                                                                     \
    })

#define MI_SYS_INIT_RTINFO(rt)                                                   \
    do                                                                              \
    {                                                                               \
        (rt)->pCmdInf = NULL;                                                    \
        (rt)->pstBarriedDevPass = NULL;                                          \
        CAM_OS_INIT_LIST_HEAD(&(rt)->stListOfLaterBarrierChnpass);             \
        CAM_OS_INIT_LIST_HEAD(&(rt)->stDMABasedLowLatencyOutputTaskPendingList); \
        (rt)->bRenderDelayProcDevPassPhase = FALSE;                              \
        (rt)->pstDelayProcDevPass = NULL;                                        \
        (rt)->u32InferPulseIndex = 0;                                            \
        (rt)->u32AsyncOutputAccumFrameNumber = 0;                                \
        (rt)->u32InferSequenceNumber = 0;                                        \
        (rt)->bMainWorkerThread = FALSE;                                         \
        CamOsMemset((rt)->au8CommName, 0, sizeof((rt)->au8CommName));                  \
    } while (0)
extern CamOsIdr_t gp_miSysDevPassIdr;
extern CamOsRwsem_t gp_miSysDevPassIdrRWLock;
extern void MI_SYS_ShowAllTask(void);
extern MI_BOOL MI_SYS_Pass_IsUnmapVmallocAddr(void *pVirtAddr);
extern CamOsMemCache_t gp_miSysInputtaskinfoCachep;
typedef void (*ALLOCATION_ON_RELEASE_CB)(struct mi_sys_BufferAllocation_s *);
extern CamOsMemCache_t gp_miSysOutputtaskinfoCachep;

struct MI_SYS_PASS_TimerMonitorInfo_s
{
    CamOsThread pTask;
    CamOsTimer_t *pCurTimer;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
};

typedef struct MI_SYS_PASS_TimerMonitorInfo_s MI_SYS_PASS_TimerMonitorInfo_t;

static void _MI_SYS_PASS_SetPollState(MI_SYS_IMPL_OutputPort_t *pstOutputPort);
static MI_U32 _MI_SYS_PASS_DebugDumpInputTaskFence(MI_SYS_IMPL_DevPass_t *pstDevPass);
static MI_U32 _MI_SYS_PASS_DebugDumpOutputTaskFence(MI_SYS_IMPL_DevPass_t *pstDevPass);
static void _MI_SYS_PASS_AddToListTail(MI_SYS_BUF_Ref_t *pstBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
static void _MI_SYS_PASS_AddToListHead(MI_SYS_BUF_Ref_t *pstNewBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
static MI_S32 _MI_SYS_PASS_InputPortFinishBuf(MI_SYS_BUF_Ref_t *pstBufRef, mi_sys_TaskStatus_e eTaskStatus);
static void _MI_SYS_PASS_OuputportWrapperAllocationOnRelease(mi_sys_BufferAllocation_t *pst_allocation);
static MI_S32 _MI_SYS_PASS_OutputPortRewindBuf(MI_SYS_BUF_Ref_t *pstBufRef, MI_BOOL bDirectTask);
static MI_S32 _MI_SYS_PASS_OutputPortFinishBuf(MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask, MI_SYS_BUF_Ref_t *pstBufRef);
static MI_PHY _MI_SYS_PASS_GetDirectBufPhyAddr(mi_sys_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId, MI_BOOL bInputPort);
static MI_BOOL _MI_SYS_PASS_IsInputTaskCMDQDone(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask);
static MI_BOOL _MI_SYS_PASS_IsOutputTaskCMDQDone(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask);
static MI_U32 _MI_SYS_PASS_GetDirectBufSize(mi_sys_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId, MI_BOOL bInputPort);
static void _MI_SYS_PASS_FillDirectBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bInputPort, mi_sys_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId);
static MI_SYS_FrameData_PhySignalType _MI_SYS_PASS_GetFramePhySignalType(MI_SYS_IMPL_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator);
static void _MI_SYS_PASS_InputPortDirectBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData);
static void _MI_SYS_PASS_OutputPortDirectBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData);
static MI_S32 _MI_SYS_PASS_InsertDirectBufinfo(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_SYS_IMPL_DirectBufInfo_t *pstDirectBufInfo);
static MI_SYS_BufInfo_t *_MI_SYS_PASS_GetDircetOutputPortBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_IMPL_DirectBufInfo_t *pstDirectBufInfo);
static MI_BOOL _MI_SYS_PASS_IsNeedAllocOutputPortBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
static MI_SYS_BufInfo_t *_MI_SYS_PASS_GetOutputPortBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl, MI_BOOL bInplaceMode, MI_SYS_BindType_e *peBindType);
static MI_BOOL _MI_SYS_PASS_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf);
static MI_S32 _MI_SYS_PASS_PrepareOutputTaskBuf(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig);
static MI_S32 _MI_SYS_PASS_FinishAndReleaseOutputTask(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask);
static MI_S32 _MI_SYS_PASS_RewindAndReleaseInputTask(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask);
static MI_BOOL _MI_SYS_PASS_IsInputTaskHwringOrRealtimeType(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstCurInputTask);
static MI_BOOL _MI_SYS_PASS_IsOutputTaskHwringOrRealtimeType(MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstCurOutputTask);
static MI_BOOL _MI_SYS_PASS_InputTaskMayHang(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask);
static MI_BOOL _MI_SYS_PASS_OutputTaskMayHang(MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask);
static MI_S64 _MI_SYS_PASS_CalcBufPending(MI_SYS_IMPL_DevPass_t *pstDevPass);
static void _MI_SYS_PASS_UpdateInterval(MI_SYS_IMPL_DevPass_t *pstDevPass);
static MI_BOOL _MI_SYS_PASS_TryDequeueInputTaskNoLock(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bForceCheck);
static void _MI_SYS_PASS_CheckSwitchCmdqNolock(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush);
static void _MI_SYS_PASS_CheckTaskStatus(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo);
static MI_BOOL _MI_SYS_PASS_AddChnPassToLaterBarrierList(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask, MI_U32 u32InferFrameNumber, MI_SYS_INFERGRAPH_ChnPipeLatency_t *pstChnPipeLatency);
static void _MI_SYS_PASS_RemoveChnPassFromLaterBarrierList(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass);
static MI_U16 _MI_SYS_PASS_GetNextSWFence(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo);
static mi_sys_TaskStatus_e _MI_SYS_PASS_KickOffInputTask(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask);
static MI_SYS_IMPL_InternalChnInputTaskInfo_t *_MI_SYS_PASS_BuildChnInputTask(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U16 u16ChannelId, MI_U32 u32InferFrameNumber, MI_BOOL *pbNeedRewindTask);
static MI_BOOL _MI_SYS_PASS_KickOffDevPassInputBufs(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota);
static void _MI_SYS_PASS_RescursivelyKickoffDMABasedSyncInferOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo);
static void _MI_SYS_PASS_ProcessDelayTasksnKickOff(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstAsyncOutputTask);
static void _MI_SYS_PASS_ApplyEnqueueBufToCurWorkingQueue(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier, MI_SYS_BUF_Ref_t *pstTempBufRef);
static MI_BOOL _MI_SYS_PASS_IsChnOuputPortUsed(MI_SYS_IMPL_ChnPass_t *pstChnPass);
static void _MI_SYS_PASS_WorkerThreadTimeoutMonitor(void *data);
static MI_BOOL _MI_SYS_PASS_MainWorkerThreadHasJobs(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL *pbBufTaskPending, MI_U32 lastISRCnt);
static void _MI_SYS_PASS_SetCmdqIntfIfNeeded(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass);
static MI_BOOL _MI_SYS_PASS_IsConcurrentTasksExceedMaxCnt(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass);
static MI_BOOL _MI_SYS_PASS_TryDequeueOutputTaskNoLock(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bForceCheck);
static MI_S32 _MI_SYS_PASS_ForceDropAllBufInQueue(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass);

mi_sys_Allocator_t *gp_miSysPstDirectBufAllocator;
struct CamOsListHead_t g_miSysDirectBufInfoList;
static CamOsMutex_t gp_miSysDirectBufInfoListMute;
static CamOsSpinlock_t gp_miSysWokerThreadSpinLock;
MI_BOOL g_bStrSuspendPreparing;
extern CamOsCondition_t gp_pstFreezeWaitqueue;
#define MI_SYS_PASS_SET_GLOBAL_SEQNUM(pstRef, pstPort)                                                                                           \
    do                                                                                                                                           \
    {                                                                                                                                            \
        (pstRef)->bufinfo.u32SequenceNumber = (pstPort)->pstDevPass->pu32OutputPortsSequenceNumber[(pstPort)->u8PortId];                         \
        (pstPort)->pstDevPass->pu32OutputPortsSequenceNumber[(pstPort)->u8PortId]++;                                                             \
        if ((pstPort)->pstDevPass->pu32OutputPortsSequenceNumber[(pstPort)->u8PortId] == (MI_U32)-1)                                             \
            (pstPort)->pstDevPass->pu32OutputPortsSequenceNumber[(pstPort)->u8PortId] = 0;                                                       \
    } while (0)

#define MI_SYS_PASS_MARK_INPLACE(pstRef)                                                                                                         \
    do                                                                                                                                           \
    {                                                                                                                                            \
        MI_SYS_IMPL_OutputPort_t *pstOutputPortTmp = (pstRef)->pstBufAllocation->private2;                                                       \
                                                                                                                                                 \
        if (pstOutputPortTmp && pstOutputPortTmp->u32MagicNumber == __MI_SYS_OUTPORT_MAGIC_NUM__ && !(pstRef)->pstBufAllocation->bInplaceBuf)     \
        {                                                                                                                                        \
            (pstRef)->pstBufAllocation->bInplaceBuf = TRUE;                                                                                      \
            CamOsAtomicIncReturn(&pstOutputPortTmp->stAtomInplaceCnt);                                                                           \
        }                                                                                                                                        \
    } while (0)

#define MI_SYS_PASS_PRINT_CMDQ(PRINT, line, pstPass, rt)                                                                                       \
    PRINT(line, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%px] pCmdInf[0x%px]\n", __FUNCTION__, line, (pstPass)->pstModDev->eModuleId,           \
          (pstPass)->pstModDev->u8DevId, (pstPass)->u8PassId, (pstPass)->pstLastCmdQ, (rt)->pCmdInf)

#define MI_SYS_PEER_DEV(pstPort) ((pstPort)->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev)

extern CamOsTsem_t g_miSysGlobalSramInfo;


void MI_SYS_PASS_Init(void)
{
    CamOsMutexInit(&gp_miSysDirectBufInfoListMute);
    CamOsSpinInit(&gp_miSysWokerThreadSpinLock);
    CAM_OS_INIT_LIST_HEAD(&g_miSysDirectBufInfoList);
}

void MI_SYS_PASS_Exit(void)
{
    CamOsSpinDeinit(&gp_miSysWokerThreadSpinLock);
    CamOsMutexDestroy(&gp_miSysDirectBufInfoListMute);
}

MI_U32 MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BUF_Ref_t *pstTempBufRef;

    CamOsTsemDown(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->pstDevPass->stCurWorkingInputQueue, stListInPass)
    {
        if (pstBufRef->pCBData == pstInputPort)
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    return u32Count;
}

MI_U32 MI_SYS_PASS_GetWorkingInputTaskCnt(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstTempInputTask;

    CamOsTsemDown(&pstInputPort->pstDevPass->pstInputTaskSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstInputPort->pstDevPass->stInputWorkingTasklist, stListInWorkQueue)
    {
        if (MI_SYS_PASS_IsInputPortInInputTask(pstInputPort, pstInputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->pstInputTaskSemlock);
    return u32Count;
}

MI_U32 MI_SYS_PASS_GetLazzyRewindInputTaskCnt(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstTempInputTask;

    CamOsTsemDown(&pstInputPort->pstDevPass->pstLazzyRewindInputtaskSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstInputPort->pstDevPass->stLazzyRewindInputtaskList, stListInWorkQueue)
    {
        if (MI_SYS_PASS_IsInputPortInInputTask(pstInputPort, pstInputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->pstLazzyRewindInputtaskSemlock);
    return u32Count;
}

MI_U32 MI_SYS_PASS_GetWorkingOutputTaskCnt(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstTempOutputTask;

    CamOsTsemDown(&pstOutputPort->pstDevPass->pstOutputTaskSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstOutputPort->pstDevPass->stOutputWorkingTasklist, stListInWorkQueue)
    {
        if (MI_SYS_PASS_IsOutputPortInOutputTask(pstOutputPort, pstOutputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstOutputPort->pstDevPass->pstOutputTaskSemlock);
    return u32Count;
}

MI_U32 MI_SYS_PASS_GetFinishedOutputTaskCnt(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_U32 u32Count = 0;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstTempOutputTask;

    CamOsTsemDown(&pstOutputPort->pstDevPass->pstOutputTaskSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstOutputPort->pstDevPass->stOutputFinishedTasklist, stListInWorkQueue)
    {
        if (MI_SYS_PASS_IsOutputPortInOutputTask(pstOutputPort, pstOutputTask))
            u32Count++;
    }
    CamOsTsemUp(&pstOutputPort->pstDevPass->pstOutputTaskSemlock);
    return u32Count;
}

void MI_SYS_PASS_InputPortOnUserInjectBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(237, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt);
    MI_SYS_BUG_ON(241, val < 0);
    CamOsConditionWakeUpAll(&pstInputPort->pstInputBufCntWaitqueue);
    if (CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt) + val == 0)
        CamOsConditionWakeUpAll(&pstInputPort->pstCondWaitBufClear);
}

void MI_SYS_PASS_InputPortOnPipeInBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(253, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt);
    MI_SYS_BUG_ON(257, val < 0);
    if (CamOsAtomicRead(&pstInputPort->stAtomUsrInputPortBufQueueInjectBufCnt) + val == 0)
        CamOsConditionWakeUpAll(&pstInputPort->pstCondWaitBufClear);
}

static void _MI_SYS_PASS_SetPollState(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    if (pstOutputPort && pstOutputPort->pstPollFile)
    {
        CamOsTsemDown(&pstOutputPort->pstPollSemlock);
        MI_COMMON_WakeUpClient(&pstOutputPort->pstPollFile);
        CamOsTsemUp(&pstOutputPort->pstPollSemlock);
    }
}

MI_BOOL MI_SYS_PASS_IsOutputPortEnabled(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUG_ON(276, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    DBG_INFO(277, "pstOutputPort:%px, pstChnPass%px, pstDevChn%px bChnEnable[%u] bPortEnable[%u]\n", pstOutputPort, pstOutputPort->pstChnPass,
             pstOutputPort->pstChnPass->pstDevChn, pstOutputPort->pstChnPass->pstDevChn->bChnEnable, pstOutputPort->bPortEnable);
    return pstOutputPort->pstChnPass->pstDevChn->bChnEnable && pstOutputPort->bPortEnable;
}

MI_BOOL MI_SYS_PASS_IsInputPortEnabled(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(284, !pstInputPort);
    if (pstInputPort->bVirtualUserPort)
        return pstInputPort->bPortEnable && pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->pstBindPeerOutputPort->bPortEnable;

    MI_SYS_BUG_ON(292, !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    DBG_INFO(293, "pstInputPort:%px, pstChnPass%px, pstDevChn%px bChnEnable[%u] bPortEnable[%u]\n", pstInputPort, pstInputPort->pstChnPass,
             pstInputPort->pstChnPass->pstDevChn, pstInputPort->pstChnPass->pstDevChn->bChnEnable, pstInputPort->bPortEnable);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

static MI_BOOL _MI_SYS_PASS_IsBindPeerInputPortPreEnabledAndBindValid(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    struct CamOsListHead_t *pos;
    MI_BOOL bBindPeerInputPortPreEnable = FALSE;

    MI_SYS_BUG_ON(303, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstBindPeerInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(310, !pstBindPeerInputPort || !pstBindPeerInputPort->pstChnPass || !pstBindPeerInputPort->pstChnPass->pstDevChn);
        CamOsTsemDown(&pstBindPeerInputPort->pstPortSateSemlock);
        bBindPeerInputPortPreEnable = pstBindPeerInputPort->bPortPreEnable && pstBindPeerInputPort->bBindValid;
        CamOsTsemUp(&pstBindPeerInputPort->pstPortSateSemlock);
        break;
    }
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    return bBindPeerInputPortPreEnable;
}

static MI_U32 _MI_SYS_PASS_DebugDumpInputTaskFence(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstCurInputTask;
    MI_U32 index = 0;
    int i;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurInputTask, &pstDevPass->stInputWorkingTasklist, stListInWorkQueue)
    {
        MI_SYS_BUF_Ref_t *pstBufRef;

        for (i = 0; i < pstDevPass->u8InputPortNum; i++)
        {
            if (!pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
                continue;

            pstBufRef = CAM_OS_CONTAINER_OF(pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BUF_Ref_t, bufinfo);
            if (!pstCurInputTask->bFenceDone)
                DBG_WRN(344, "[%d:%px %px] fence%u pulseindex%d\n", index, pstCurInputTask, pstCurInputTask->stInputTaskInfo.pInputTaskDrvPrivData,
                        pstCurInputTask->u16SWKickOffFence, pstBufRef->u32EnqueueInferPulseIndex);
            index++;
        }
    }
    MI_SYS_BUG_ON(352, index == 0);
    return index;
}

static MI_U32 _MI_SYS_PASS_DebugDumpOutputTaskFence(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    MI_U32 index = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurOutputTask, &pstDevPass->stOutputWorkingTasklist, stListInWorkQueue)
    {
        DBG_WRN(363, "[%d:%px %px] fence%u\n", index, pstCurOutputTask, pstCurOutputTask->stOutputTaskInfo.pOutputTaskDrvPrivData, pstCurOutputTask->u16SWKickOffFence);
        index++;
    }
    return index;
}

void MI_SYS_PASS_DupBufrefIntoOutputDrvBkRefQueue(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_BUF_Ref_t *pstBufRef)
{
    MI_SYS_BUF_Ref_t *pstNewBufRef;
    MI_BOOL isOutputEnabled;

    MI_SYS_BUG_ON(375, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(376, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(378, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(380, !pstBufRef);

    isOutputEnabled = MI_SYS_PASS_IsOutputPortEnabled(pstOutputPort);
    if (isOutputEnabled && pstOutputPort->u8DrvBkRefFifoDepth)
    {
        pstNewBufRef = MI_SYS_BUF_DupBufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (pstNewBufRef)
            MI_SYS_BUF_AddToQueueTail(pstNewBufRef, &pstOutputPort->stDrvBkRefFifoQueue);
    }

    while (!isOutputEnabled || pstOutputPort->stDrvBkRefFifoQueue.s32QueueBufCount > pstOutputPort->u8DrvBkRefFifoDepth)
    {
        MI_SYS_BUF_Ref_t *pstTmpBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue);

        if (!pstTmpBufRef)
            break;
        MI_SYS_BUF_ReleaseBufref(pstTmpBufRef);
    }
}

void MI_SYS_PASS_DupBufrefIntoInputDrvBkRefQueue(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_BUF_Ref_t *pstBufRef)
{
    MI_SYS_BUF_Ref_t *pstNewBufRef;
    MI_BOOL isInputEnabled;

    MI_SYS_BUG_ON(412, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(413, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(415, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(417, !pstBufRef);

    isInputEnabled = MI_SYS_PASS_IsInputPortEnabled(pstInputPort);
    if (isInputEnabled && pstInputPort->u8DrvBkRefFifoDepth)
    {
        pstNewBufRef = MI_SYS_BUF_DupBufref(pstBufRef, NULL, NULL, pstInputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (pstNewBufRef)
            MI_SYS_BUF_AddToQueueTail(pstNewBufRef, &pstInputPort->stDrvBkRefFifoQueue);
    }

    while (!isInputEnabled || pstInputPort->stDrvBkRefFifoQueue.s32QueueBufCount > pstInputPort->u8DrvBkRefFifoDepth)
    {
        MI_SYS_BUF_Ref_t *pstTmpBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstInputPort->stDrvBkRefFifoQueue);

        if (!pstTmpBufRef)
            break;
        MI_SYS_BUF_ReleaseBufref(pstTmpBufRef);
    }
}

void MI_SYS_PASS_DupBufrefIntoOutputFifoQueue(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_BUF_Ref_t *pstBufRef)
{
    MI_SYS_BUF_Ref_t *pstNewBufRef;
    int iValidFifoCnt;

    MI_SYS_BUG_ON(446, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(447, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(449, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(451, !pstBufRef);

    iValidFifoCnt = pstOutputPort->u8UsrFifoCount - CamOsAtomicRead(&pstOutputPort->stAtomUsrLockedBufCnt);
    if (iValidFifoCnt > 0 && MI_SYS_PASS_IsOutputPortEnabled(pstOutputPort))
    {
        if (pstOutputPort->pstUserPort)
        {
            if (!MI_SYS_FRC_RcAcceptBufDispatch(pstOutputPort->pstUserPort))
                return;
            MI_SYS_FRC_StepRcBufDispatch(pstOutputPort->pstUserPort);
        }

        pstNewBufRef = MI_SYS_BUF_DupBufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(476, "MI_SYS_Buf_DupBufref_into_output_fifo_queue no mem!\n");
            return;
        }

        MI_SYS_BUF_AddToQueueTail(pstNewBufRef, &pstOutputPort->stUsrGetFifoBufQueue);
        pstOutputPort->u32UsrGetFifoBufQueueAddCnt++;
        while (pstOutputPort->stUsrGetFifoBufQueue.s32QueueBufCount > iValidFifoCnt)
        {
            MI_SYS_BUF_Ref_t *pstTmpBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue);

            if (!pstTmpBufRef)
                return;
            MI_SYS_BUF_ReleaseBufref(pstTmpBufRef);
            pstOutputPort->u32UsrGetFifoBufQueueDiscardCnt++;
        }

        if (pstOutputPort->pstUserPort)
            MI_SYS_FRC_CalcInputPortFrameRate(pstOutputPort->pstUserPort, E_MI_SYS_FRC_OBTAIN);
        _MI_SYS_PASS_SetPollState(pstOutputPort);
    }
    else
    {
        MI_SYS_BUF_Ref_t *pstTmpBufRef;

        while ((pstTmpBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue)) != NULL)
            MI_SYS_BUF_ReleaseBufref(pstTmpBufRef);
    }
}

void MI_SYS_PASS_DupBufrefIntoBindInQueue(MI_SYS_IMPL_InputPort_t *pstIntputPort, MI_SYS_BUF_Ref_t *pstBufRef)
{
    MI_SYS_BUF_Ref_t *pstNewBufRef;
    MI_SYS_BUF_Ref_t *pstTmpBufRef;

    MI_SYS_BUG_ON(517, !pstIntputPort || pstIntputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(518, !pstIntputPort->pstChnPass || pstIntputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(520, !pstIntputPort->pstChnPass->pstDevChn || pstIntputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(522, !pstBufRef);

    if (MI_SYS_PASS_IsInputPortEnabled(pstIntputPort) && pstIntputPort->bNeedLockBindIn)
    {
        pstNewBufRef = MI_SYS_BUF_DupBufref(pstBufRef, NULL, NULL, pstIntputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(533, "MI_SYS_Buf_DupBufref_into_BindIn_queue no mem!\n");
            return;
        }

        MI_SYS_BUF_AddToQueueTail(pstNewBufRef, &pstIntputPort->stDumpBindInBufQueue);
        while (pstIntputPort->stDumpBindInBufQueue.s32QueueBufCount > 1)
        {
            pstTmpBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstIntputPort->stDumpBindInBufQueue);
            MI_SYS_BUG_ON(543, !pstTmpBufRef);
            MI_SYS_BUF_ReleaseBufref(pstTmpBufRef);
        }
    }
    else
    {
        while (1)
        {
            pstTmpBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstIntputPort->stDumpBindInBufQueue);
            if (!pstTmpBufRef)
                return;
            MI_SYS_BUF_ReleaseBufref(pstTmpBufRef);
        }
    }
}

void MI_SYS_PASS_DupBufrefIntoInjectQueue(MI_SYS_IMPL_InputPort_t *pstIntputPort, MI_SYS_BUF_Ref_t *pstBufRef)
{
    MI_SYS_BUF_Ref_t *pstNewBufRef;
    MI_SYS_BUF_Ref_t *pstTmpBufRef;

    MI_SYS_BUG_ON(566, !pstIntputPort || pstIntputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(567, !pstIntputPort->pstChnPass || pstIntputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(569, !pstIntputPort->pstChnPass->pstDevChn || pstIntputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(571, !pstBufRef);

    if (MI_SYS_PASS_IsInputPortEnabled(pstIntputPort) && pstIntputPort->bNeedLockInject)
    {
        pstNewBufRef = MI_SYS_BUF_DupBufref(pstBufRef, NULL, NULL, pstIntputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(582, "MI_SYS_Buf_DupBufref_into_BindIn_queue no mem!\n");
            return;
        }

        MI_SYS_BUF_AddToQueueTail(pstNewBufRef, &pstIntputPort->stDumpInjectBufQueue);
        while (pstIntputPort->stDumpInjectBufQueue.s32QueueBufCount > 1)
        {
            pstTmpBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstIntputPort->stDumpInjectBufQueue);
            MI_SYS_BUG_ON(592, !pstTmpBufRef);
            MI_SYS_BUF_ReleaseBufref(pstTmpBufRef);
        }
    }
    else
    {
        while (1)
        {
            pstTmpBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstIntputPort->stDumpInjectBufQueue);
            if (!pstTmpBufRef)
                return;
            MI_SYS_BUF_ReleaseBufref(pstTmpBufRef);
        }
    }
}

static void _MI_SYS_PASS_AddToListTail(MI_SYS_BUF_Ref_t *pstBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pNewList;
    struct CamOsListHead_t *pCurList;
    MI_SYS_BUF_Ref_t *pstCurBuf;

    for (pCurList = pListHead->pPrev; pCurList != pListHead; pCurList = pCurList->pPrev)
    {
        pstCurBuf = (MI_SYS_BUF_Ref_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(620, bCheckChnIdCoherence && pstCurBuf->u16ChannelId != pstBufRef->u16ChannelId);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS >= pstCurBuf->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    pNewList = (struct CamOsListHead_t *)((char *)pstBufRef + nlist_mem_offset);
    pCurList->pNext->pPrev = pNewList;
    pNewList->pNext = pCurList->pNext;
    pCurList->pNext = pNewList;
    pNewList->pPrev = pCurList;
}

static void _MI_SYS_PASS_AddToListHead(MI_SYS_BUF_Ref_t *pstNewBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pNewList;
    struct CamOsListHead_t *pCurList;
    MI_SYS_BUF_Ref_t *pstCurBuf;

    CAM_OS_LIST_FOR_EACH(pCurList, pListHead)
    {
        pstCurBuf = (MI_SYS_BUF_Ref_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(643, bCheckChnIdCoherence && pstCurBuf->u16ChannelId != pstNewBufRef->u16ChannelId);
        if (pstCurBuf->uTimeStamp.s64FireTimeStampInNS >= pstNewBufRef->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    pNewList = (struct CamOsListHead_t *)((char *)pstNewBufRef + nlist_mem_offset);
    pCurList->pPrev->pNext = pNewList;
    pNewList->pPrev = pCurList->pPrev;
    pNewList->pNext = pCurList;
    pCurList->pPrev = pNewList;
}

MI_S32 MI_SYS_PASS_InputPortRewindBuf(MI_SYS_BUF_Ref_t *pstBufRef, MI_BOOL bDirectTask)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(662, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(663, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(665, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(667, pstInputPort->pstChnPass->pstDevChn->u16ChannelId != pstBufRef->u16ChannelId);
    DBG_INFO(669, "pstBufRef:%px, pstBufAllocation:%px\n", pstBufRef, pstBufRef->pstBufAllocation);

    if (MI_SYS_PASS_IsInputPortEnabled(pstInputPort))
    {
        CamOsTsemDown(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
        if (bDirectTask)
        {
            _MI_SYS_PASS_AddToListHead(pstBufRef, &pstInputPort->pstDevPass->stDirectInputQueue, offsetof(MI_SYS_BUF_Ref_t, stListInPass), FALSE);
            _MI_SYS_PASS_AddToListHead(pstBufRef, &pstInputPort->stDirectInputQueue, offsetof(MI_SYS_BUF_Ref_t, stListInPort), TRUE);
        }
        else
        {
            _MI_SYS_PASS_AddToListHead(pstBufRef, &pstInputPort->pstDevPass->stCurWorkingInputQueue, offsetof(MI_SYS_BUF_Ref_t, stListInPass), FALSE);
            _MI_SYS_PASS_AddToListHead(pstBufRef, &pstInputPort->stCurWorkingInputQueue, offsetof(MI_SYS_BUF_Ref_t, stListInPort), TRUE);
        }
        CamOsTsemUp(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    }
    else
    {
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    pstInputPort->u32RewindCnt++;
    return MI_SUCCESS;
}

void MI_SYS_PASS_FlushNReleaseBuf(MI_SYS_BUF_Ref_t *pstBufRef, MI_BOOL bFlush)
{
    if (bFlush)
    {
        if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
        {
            if (pstBufRef->bufinfo.stRawData.p64VirAddr && pstBufRef->bufinfo.stRawData.u32ContentSize)
                MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stRawData.p64VirAddr,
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
                    MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0],
                                             MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize));
            }
        }
        else
        {
            if (pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA && pstBufRef->bufinfo.stFrameData.p64VirAddr[0]
                && pstBufRef->bufinfo.stFrameData.u32BufSize)
                MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameData.p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameData.u32BufSize));
        }
    }
    MI_SYS_BUF_ReleaseBufref(pstBufRef);
}

MI_SYS_IMPL_OutputPort_t *MI_SYS_PASS_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(2871, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2872, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(2873, u16ChnId >= pstModDev->u16DevChnNum);
    DBG_INFO(2875, "u16ChnId:%d, u8PassId:%d, u8PortId:%d\n", u16ChnId, u8PassId, u8PortId);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(2878, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2879, pstModDev->u8DevPassNum == 0);
    MI_SYS_BUG_ON(2880, u8PassId >= pstModDev->u8DevPassNum);

    pstChnPass = &pstDevChn->pastChnPass[u8PassId];
    MI_SYS_BUG_ON(2883, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2884, u8PortId >= pstChnPass->u8OutputPortNum);
    pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
    MI_SYS_BUG_ON(2887, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    return pstOutputPort;
}

MI_SYS_IMPL_InputPort_t *MI_SYS_PASS_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(2900, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2901, pstModDev->u16DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(2902, u16ChnId >= pstModDev->u16DevChnNum);
    DBG_INFO(2904, "u16ChnId:%d, u8PassId:%d, u8PortId:%d\n", u16ChnId, u8PassId, u8PortId);
    pstDevChn = &pstModDev->astDevChn[u16ChnId];
    MI_SYS_BUG_ON(2907, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(2908, pstModDev->u8DevPassNum == 0);
    MI_SYS_BUG_ON(2909, u8PassId >= pstModDev->u8DevPassNum);

    pstChnPass = &pstDevChn->pastChnPass[u8PassId];
    MI_SYS_BUG_ON(2912, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2913, u8PortId >= pstChnPass->u8InputPortNum);
    pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
    MI_SYS_BUG_ON(2916, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    return pstInputPort;
}

static MI_S32 _MI_SYS_PASS_InputPortFinishBuf(MI_SYS_BUF_Ref_t *pstBufRef, mi_sys_TaskStatus_e eTaskStatus)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(749, !pstInputPort);
    MI_SYS_BUG_ON(750, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    DBG_INFO(751, "pstBufAllocation:%px\n", pstBufRef->pstBufAllocation);
    CamOsTsemDown(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
    CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
    CamOsTsemUp(&pstInputPort->pstDevPass->pstInputWorkingQueueSemlock);
    if (eTaskStatus == E_MI_SYS_TASK_DONE)
        MI_SYS_PASS_DupBufrefIntoInputDrvBkRefQueue(pstInputPort, pstBufRef);
    MI_SYS_PASS_FlushNReleaseBuf(pstBufRef, !pstInputPort->bEnableUserPicture);
    if (eTaskStatus == E_MI_SYS_TASK_DONE)
        pstInputPort->u32FinishCnt++;
    else
        pstInputPort->u32DropCnt++;
    return MI_SUCCESS;
}

void MI_SYS_PASS_OnAllocationFreeCB(mi_sys_BufferAllocation_t *allocation)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort = (MI_SYS_IMPL_OutputPort_t *)allocation->private2;
    mi_sys_BindChnPort_t stChnPort;
    MI_SYS_BufInfo_t *pstBufInfo = &allocation->stBufInfo;
    MI_S32 s32DevPassIdr = allocation->s32DevPassIdr;
    void *pVirtAddr;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_BOOL bNeedWakeupWorkThread;

    MI_SYS_BUG_ON(788, !pstOutputPort);

    CamOsRwsemDownRead(&gp_miSysDevPassIdrRWLock);
    pstDevPass = CamOsIdrFind(&gp_miSysDevPassIdr, s32DevPassIdr);
    if (!pstDevPass || MI_SYS_Pass_IsUnmapVmallocAddr(pstOutputPort) || pstOutputPort->pstDevPass != pstDevPass)
    {
        CamOsRwsemUpRead(&gp_miSysDevPassIdrRWLock);
        allocation->stOps.OnRelease(allocation);
        return;
    }

    if (pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_ERR(812, "In %s, output magic number[0x%08x] incorrect, maybe you meet race condition between dev unregister & buf release!!!\n", __FUNCTION__,
                pstOutputPort->u32MagicNumber);
        CamOsRwsemUpRead(&gp_miSysDevPassIdrRWLock);
        allocation->stOps.OnRelease(allocation);
        return;
    }

    MI_SYS_BUG_ON(821, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;
    MI_SYS_BUG_ON(825, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstOutputPort->pstChnPass->pstDevChn->pstModDev;
    MI_SYS_BUG_ON(828, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    if (pstDevPass->stPassOpsInfo.OnOutputPortBufRelease)
    {
        stChnPort.eModId = pstModDev->eModuleId;
        stChnPort.u8DevId = pstModDev->u8DevId;
        stChnPort.u16ChnId = pstDevChn->u16ChannelId;
        stChnPort.u8PortId = pstOutputPort->u8PortId;
        stChnPort.u8PassId = pstOutputPort->pstChnPass->u8PassId;
        MI_SYS_BUG_ON(837, stChnPort.u8PortId >= MI_SYS_MAX_OUTPUT_PORT_CNT);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
        {
            pVirtAddr = allocation->stOps.vmap_kern(allocation);
            MI_SYS_BUG_ON(841, !pVirtAddr);
            pstBufInfo->stMetaData.p64VirAddr = (MI_VIRT)pVirtAddr;
        }

        pstDevPass->stPassOpsInfo.OnOutputPortBufRelease(pstModDev, &stChnPort, pstBufInfo);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
        {
            allocation->stOps.vunmap_kern(allocation);
            pstBufInfo->stMetaData.p64VirAddr = 0;
        }
    }

    if (allocation->bInplaceBuf)
        CamOsAtomicDecReturn(&pstOutputPort->stAtomInplaceCnt);
    bNeedWakeupWorkThread = CamOsAtomicRead(&pstOutputPort->stAtomTotalOutputPortInUsedBuf) >= pstOutputPort->u8OutputPortBufCntQuota;
    allocation->stOps.OnRelease(allocation);
    CamOsAtomicDecReturn(&pstOutputPort->stAtomTotalOutputPortInUsedBuf);
    if (bNeedWakeupWorkThread)
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstOutputPort->pstDevPass->pstInputThreadWaitqueue);
        CamOsConditionWakeUpAll(&pstOutputPort->pstDevPass->pstOutputThreadWaitqueue);
    }
    CamOsRwsemUpRead(&gp_miSysDevPassIdrRWLock);
}

static void _MI_SYS_PASS_OuputportWrapperAllocationOnRelease(mi_sys_BufferAllocation_t *pst_allocation)
{
    ALLOCATION_ON_RELEASE_CB func = (ALLOCATION_ON_RELEASE_CB)pst_allocation->private1;

    MI_SYS_BUG_ON(886, pst_allocation->stOps.OnRelease != _MI_SYS_PASS_OuputportWrapperAllocationOnRelease);
    MI_SYS_BUG_ON(887, func == NULL);
    pst_allocation->stOps.OnRelease = func;
    MI_SYS_PASS_OnAllocationFreeCB(pst_allocation);
}

static MI_S32 _MI_SYS_PASS_OutputPortRewindBuf(MI_SYS_BUF_Ref_t *pstBufRef, MI_BOOL bDirectTask)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(897, !pstBufRef);
    pstOutputPort = (MI_SYS_IMPL_OutputPort_t *)pstBufRef->pCBData;
    MI_SYS_BUG_ON(899, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if ((pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META
         || (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME && pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA
          && pstBufRef->bufinfo.stFrameData.ePhylayoutType != AUTOSYNC_FRAME_DATA)
         || (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
             && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType != REALTIME_FRAME_DATA))
        && !bDirectTask)
    {
        MI_SYS_BUG_ON(915, !pstBufRef->pstBufAllocation);
        if (!pstBufRef->bInplaceProcess && pstBufRef->pstBufAllocation->stOps.OnRelease == _MI_SYS_PASS_OuputportWrapperAllocationOnRelease
            && pstBufRef->pstBufAllocation->private1)
        {
            pstBufRef->pstBufAllocation->stOps.OnRelease = (ALLOCATION_ON_RELEASE_CB)pstBufRef->pstBufAllocation->private1;
            pstBufRef->pstBufAllocation->private1 = NULL;
            pstBufRef->pstBufAllocation->private2 = NULL;
            CamOsAtomicDecReturn(&pstOutputPort->stAtomTotalOutputPortInUsedBuf);
        }
    }
    MI_SYS_BUF_ReleaseBufref(pstBufRef);
    pstOutputPort->u32RewindCnt++;
    return MI_SUCCESS;
}

MI_SYS_BUF_Ref_t *MI_SYS_PASS_AllocBufDefaultPolicy(struct MI_SYS_IMPL_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, ON_BUF_REF_REL_FUNC onRelCB, void *pCBData, MI_U8 *buf_name)
{
    mi_sys_BufferAllocation_t *pBufAllocation;
    MI_SYS_BUF_Ref_t *pstBufRef = NULL;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_VIRTx2 v2BufInfo;

    MI_SYS_BUG_ON(945, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(946, !pstBufConfig);
    MI_SYS_BUG_ON(947, !pstBufExtraConf);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(950, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    MI_SYS_SET_BUFFIELD_INFO(v2BufInfo, pstDevChn->u16ChannelId, pstDevChn->pstModDev);

    pBufAllocation = MI_SYS_MMA_AllocFromMmaAllocators(pstDevChn->pu8MMAHeapName, (const char *)buf_name, pstBufConfig, pstBufExtraConf, NULL, v2BufInfo);
    if (!pBufAllocation && pstDevChn->pu8MMAHeapName && !CamOsStrncmp(pstDevChn->pu8MMAHeapName, "MMU_MMA", CamOsStrlen("MMU_MMA")))
        pBufAllocation = MI_SYS_MMA_AllocFromMmaAllocators(NULL, (const char *)buf_name, pstBufConfig, pstBufExtraConf, NULL, v2BufInfo);

    if (!pBufAllocation)
    {
        DBG_WRN(963, "Can't Find Buf Allocation Error\n");
        return NULL;
    }

    pstBufRef = MI_SYS_BUF_CreateBufref(pBufAllocation, pstBufConfig, onRelCB, pCBData, pstDevChn->u16ChannelId);
    if (!pstBufRef)
    {
        pBufAllocation->stOps.OnRelease(pBufAllocation);
        DBG_ERR(971, "Create BufRef Faild\n");
        return NULL;
    }
    pBufAllocation->stBufInfo.eDataSource = pstDevChn->pstModDev->eModuleId;
    MI_SYS_BUG_ON(977, CamOsAtomicRead(&pstBufRef->pstBufAllocation->stRefCnt) != 1);
    return pstBufRef;
}

MI_S32 MI_SYS_PASS_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U8 u8BkRefFifoDepth)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(987, "");
    pstOutputPort = MI_SYS_PASS_GetOutputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);

    if (u8BkRefFifoDepth > pstOutputPort->u8OutputPortBufCntQuota - 1)
    {
        DBG_EXIT_ERR(994, "u8BkRefFifoDepth:%d ,u8OutputPortBufCntQuota:%d\n", u8BkRefFifoDepth, pstOutputPort->u8OutputPortBufCntQuota);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstOutputPort->u8DrvBkRefFifoDepth = u8BkRefFifoDepth;
    while (pstOutputPort->stDrvBkRefFifoQueue.s32QueueBufCount > pstOutputPort->u8DrvBkRefFifoDepth)
    {
        pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue);
        MI_SYS_BUG_ON(1005, !pstBufRef);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    DBG_EXIT_OK(1009, "");
    return ret;
}

MI_S32 MI_SYS_PASS_EnsureInportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U8 u8BkRefFifoDepth)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(1021, "");
    pstInputPort = MI_SYS_PASS_GetInputPortByIdInfo(miSysDrvHandle, u16ChnId, u8PassId, u8PortId);

    pstInputPort->u8DrvBkRefFifoDepth = u8BkRefFifoDepth;
    while (pstInputPort->stDrvBkRefFifoQueue.s32QueueBufCount > pstInputPort->u8DrvBkRefFifoDepth)
    {
        pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstInputPort->stDrvBkRefFifoQueue);
        MI_SYS_BUG_ON(1031, !pstBufRef);
        MI_SYS_BUF_ReleaseBufref(pstBufRef);
    }
    DBG_EXIT_OK(1036, "");
    return ret;
}

static MI_S32 _MI_SYS_PASS_OutputPortFinishBuf(MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask, MI_SYS_BUF_Ref_t *pstBufRef)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort = (MI_SYS_IMPL_OutputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(1050, !pstOutputPort);
    MI_SYS_BUG_ON(1051, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (pstBufRef->pstBufAllocation && pstBufRef->pstBufAllocation->stOps.shrink_content)
        pstBufRef->pstBufAllocation->stOps.shrink_content(pstBufRef->pstBufAllocation);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.p64VirAddr)
            MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stRawData.p64VirAddr, MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stRawData.u32BufSize));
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
                MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0], MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize));
        }
    }
    else
    {
        if (pstBufRef->bufinfo.stFrameData.p64VirAddr[0] && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_VMA_FlushInvCache((void *)(MI_VIRT)pstBufRef->bufinfo.stFrameData.p64VirAddr[0], MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameData.u32BufSize));
    }

    if (!((pstBufRef->bufinfo.u64SidebandMsg >> 59) & 1))
        pstBufRef->bufinfo.u64SidebandMsg = 0;

    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask
        && (!pstOutputPort->bEnableLowLatency || CAM_OS_TEST_BIT(pstOutputPort->u8PortId, pstInternalOutputTask->stOutputTaskInfo.bPartialDone)))
        MI_SYS_PASS_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);
    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask)
        MI_SYS_PASS_DupBufrefIntoOutputDrvBkRefQueue(pstOutputPort, pstBufRef);
    pstOutputPort->u32FinishCnt++;
    return MI_SUCCESS;
}

static MI_PHY _MI_SYS_PASS_GetDirectBufPhyAddr(mi_sys_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId, MI_BOOL bInputPort)
{
    MI_PHY phyCurAddr = 0;
    MI_SYS_BufConf_t *pstBufConf;

    if (bInputPort)
        pstBufConf = &pstDirectBufTask->stInputPortBufConf[u8PortId];
    else
        pstBufConf = &pstDirectBufTask->stOutputPortBufConf[u8PortId];
    if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FRAME)
        phyCurAddr = pstBufConf->stFrameMetaCfg.phyAddr[0];
    else if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FBC)
        phyCurAddr = pstBufConf->stFbcCfg.phyAddr[0];
    return phyCurAddr;
}

static MI_BOOL _MI_SYS_PASS_IsInputTaskCMDQDone(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask)
{
    if (pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf)
    {
        MI_SYS_IMPL_DevPass_t *pstDevPass = pstInputTask->pstDevPass;
        MI_SYS_IMPL_ModDev_t *pstModDev;

        MI_SYS_BUG_ON(1167, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON(1169, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        DBG_ERR(1170, "[thread:%d] pstRTInfo:pCmdInf[0x%px] pstInputTask:pKickoffCmdInf[0x%px] mod[%u] dev[%u] pass[%u]\n", CamOsThreadGetID(), pstRTInfo->pCmdInf,
                pstInputTask->pKickoffCmdInf, pstModDev->eModuleId, pstModDev->u8DevId, pstDevPass->u8PassId);
        CamOsCallStack();
        MI_SYS_BUG_ON(1176, pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf);
    }

    if (!pstInputTask->pKickoffCmdInf)
        return TRUE;
    if (!pstInputTask->bFenceDone)
        pstInputTask->bFenceDone = MI_SYS_CMDQ_IsSWFenceDone(pstInputTask->pKickoffCmdInf, pstInputTask->u16SWKickOffFence);
    return pstInputTask->bFenceDone;
}

static MI_BOOL _MI_SYS_PASS_IsOutputTaskCMDQDone(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    if (pstRTInfo->pCmdInf != pstOutputTask->pKickoffCmdInf)
    {
        MI_SYS_IMPL_DevPass_t *pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_IMPL_ModDev_t *pstModDev;

        MI_SYS_BUG_ON(1198, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON(1200, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        DBG_ERR(1201, "[thread:%d] pstRTInfo:pCmdInf[0x%px] pstOutputTask:pKickoffCmdInf[0x%px] mod[%u] dev[%u] pass[%u]\n", CamOsThreadGetID(), pstRTInfo->pCmdInf,
                pstOutputTask->pKickoffCmdInf, pstModDev->eModuleId, pstModDev->u8DevId, pstDevPass->u8PassId);
        MI_SYS_BUG(1204);
    }

    if (!pstOutputTask->pKickoffCmdInf)
        return TRUE;
    if (!pstOutputTask->bFenceDone)
        pstOutputTask->bFenceDone = MI_SYS_CMDQ_IsSWFenceDone(pstOutputTask->pKickoffCmdInf, pstOutputTask->u16SWKickOffFence);
    return pstOutputTask->bFenceDone;
}

static MI_U32 _MI_SYS_PASS_GetDirectBufSize(mi_sys_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId, MI_BOOL bInputPort)
{
    MI_U32 u32Size = 0;
    MI_SYS_BufConf_t *pstBufConf;

    if (bInputPort)
        pstBufConf = &pstDirectBufTask->stInputPortBufConf[u8PortId];
    else
        pstBufConf = &pstDirectBufTask->stOutputPortBufConf[u8PortId];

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

static void _MI_SYS_PASS_FillDirectBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bInputPort, mi_sys_DirectBufTask_t *pstDirectBufTask, MI_U8 u8PortId)
{
    MI_PHY phyCurAddr = 0;

    MI_SYS_BUG_ON(1248, !pstBufInfo);
    MI_SYS_BUG_ON(1249, !pstDirectBufTask);
    phyCurAddr = _MI_SYS_PASS_GetDirectBufPhyAddr(pstDirectBufTask, u8PortId, bInputPort);
    MI_SYS_BUF_MgrFillBufinfo(pstBufInfo, bInputPort ? &pstDirectBufTask->stInputPortBufConf[u8PortId] : &pstDirectBufTask->stOutputPortBufConf[u8PortId], NULL, &phyCurAddr, 1);
}

static MI_SYS_FrameData_PhySignalType _MI_SYS_PASS_GetFramePhySignalType(MI_SYS_IMPL_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator)
{
    struct CamOsListHead_t *pos;
    MI_SYS_FrameData_PhySignalType ePhySignalType = NORMAL_FRAME_DATA;

    *ppstHWRingBufCusBufAllocator = NULL;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            ePhySignalType = REALTIME_FRAME_DATA;
            break;
        }
        else if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            ePhySignalType = RINGBUF_FRAME_DATA;
            if (pstOutputPort->pstDevPass->pstModDev->pstHWRingBufCusBufAllocator)
                *ppstHWRingBufCusBufAllocator = pstOutputPort->pstDevPass->pstModDev->pstHWRingBufCusBufAllocator;
            else
                DBG_WRN(1287, "Please configure the HW ring private Pool !!!\n");
            break;
        }
    }
    return ePhySignalType;
}

void MI_SYS_PASS_SetBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear)
{
    MI_SYS_BUG_ON(1323, !pstDstConf);
    if (bClear)
        pstDstConf->bClearPadding |= 0x10;
}

MI_SYS_IMPL_DirectBufInfo_t *MI_SYS_PASS_FindDirectBufInfoByAddr(MI_BOOL bInputPortId, MI_U8 u8PortId, MI_SYS_BufInfo_t *pstBufInfo)
{
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *q;
    MI_SYS_IMPL_DirectBufInfo_t *pstDirectBufInfo;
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
            MI_SYS_BUG(1361);
            break;
    }
    u32SeqNum = pstBufInfo->u32SequenceNumber;

    CamOsMutexLock(&gp_miSysDirectBufInfoListMute);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_miSysDirectBufInfoList)
    {
        MI_PHY phyCurAddr;

        pstDirectBufInfo = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_DirectBufInfo_t, stListInDirectInfoQueue);
        MI_SYS_BUG_ON(1370, pstDirectBufInfo->u32MagicNumber != 0x0454534b);
        phyCurAddr = _MI_SYS_PASS_GetDirectBufPhyAddr(&pstDirectBufInfo->stDirectBufTask, u8PortId, bInputPortId);
        if (phyCurAddr == phyAddr && pstDirectBufInfo->u32SequenceNumber == u32SeqNum)
        {
            CamOsMutexUnlock(&gp_miSysDirectBufInfoListMute);
            return pstDirectBufInfo;
        }
    }
    CamOsMutexUnlock(&gp_miSysDirectBufInfoListMute);
    return NULL;
}

static void _MI_SYS_PASS_InputPortDirectBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData)
{
    MI_SYS_IMPL_DirectBufInfo_t *pstDirectBufInfo;
    MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(1387, !pstInputPort);
    MI_SYS_BUG_ON(1388, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    pstDirectBufInfo = MI_SYS_PASS_FindDirectBufInfoByAddr(TRUE, pstInputPort->u8PortId, &pstBufRef->bufinfo);
    if (pstDirectBufInfo)
    {
        MI_SYS_IMPL_DevPass_t *pstDevPass = pstDirectBufInfo->pstDevPass;
        MI_BOOL bBlock = pstDirectBufInfo->bBlock;

        if (CamOsAtomicDecReturn(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt) == 0)
        {
            if (bBlock)
            {
                CamOsConditionWakeUpAll(&pstDevPass->pstDirectbuftaskWaitqueue);
            }
            else
            {
                MI_SYS_BUG_ON(1402, CamOsAtomicDecReturn(&pstInputPort->pstChnPass->stAtomDoDirectCnt) < 0);
                CamOsMutexLock(&gp_miSysDirectBufInfoListMute);
                CAM_OS_LIST_DEL(&pstDirectBufInfo->stListInDirectInfoQueue);
                CamOsMutexUnlock(&gp_miSysDirectBufInfoListMute);
                CamOsMemRelease(pstDirectBufInfo);
            }
        }
    }
    else
    {
        DBG_WRN(1413, "direct buf has been free ?\n");
    }
}

static void _MI_SYS_PASS_OutputPortDirectBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData)
{
    MI_SYS_IMPL_DirectBufInfo_t *pstDirectBufInfo;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort = (MI_SYS_IMPL_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(1421, !pstOutputPort);
    MI_SYS_BUG_ON(1422, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    pstDirectBufInfo = MI_SYS_PASS_FindDirectBufInfoByAddr(FALSE, pstOutputPort->u8PortId, &pstBufRef->bufinfo);
    if (pstDirectBufInfo)
    {
        MI_SYS_IMPL_DevPass_t *pstDevPass = pstDirectBufInfo->pstDevPass;
        MI_BOOL bBlock = pstDirectBufInfo->bBlock;

        if (CamOsAtomicDecReturn(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt) == 0)
        {
            if (bBlock)
            {
                CamOsConditionWakeUpAll(&pstDevPass->pstDirectbuftaskWaitqueue);
            }
            else
            {
                MI_SYS_BUG_ON(1436, CamOsAtomicDecReturn(&pstOutputPort->pstChnPass->stAtomDoDirectCnt) < 0);
                CamOsMutexLock(&gp_miSysDirectBufInfoListMute);
                CAM_OS_LIST_DEL(&pstDirectBufInfo->stListInDirectInfoQueue);
                CamOsMutexUnlock(&gp_miSysDirectBufInfoListMute);
                CamOsMemRelease(pstDirectBufInfo);
            }
        }
    }
    else
    {
        DBG_WRN(1447, "direct buf has been free ?\n");
    }
}

static MI_S32 _MI_SYS_PASS_InsertDirectBufinfo(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_SYS_IMPL_DirectBufInfo_t *pstDirectBufInfo)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass = pstChnPass->pstDevPass;
    mi_sys_BufferAllocation_t *pBufAllocation;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BUF_Ref_t *pastBufRefTemp[3] = {NULL};
    MI_U32 u32InputPortId;
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    CamOsTsemDown(&pstDevPass->pstInputWorkingQueueSemlock);
    for (u32InputPortId = 0; u32InputPortId < pstChnPass->u8InputPortNum; u32InputPortId++)
    {
        if (!_MI_SYS_PASS_GetDirectBufPhyAddr(&pstDirectBufInfo->stDirectBufTask, u32InputPortId, TRUE))
            continue;

        pstInputPort = &pstChnPass->pstInputPorts[u32InputPortId];
        pBufAllocation = gp_miSysPstDirectBufAllocator->pstOps->alloc(gp_miSysPstDirectBufAllocator, "directbuf_in",
                                                                   &pstDirectBufInfo->stDirectBufTask.stInputPortBufConf[u32InputPortId], &pstInputPort->stInputBufExtraConf, NULL);
        if (!pBufAllocation)
            continue;

        pstBufRef = MI_SYS_BUF_CreateBufref(pBufAllocation, &pstDirectBufInfo->stDirectBufTask.stInputPortBufConf[u32InputPortId], _MI_SYS_PASS_InputPortDirectBufRefRelFunc,
                                            pstInputPort, pstChnPass->pstDevChn->u16ChannelId);
        if (!pstBufRef)
        {
            DBG_ERR(1483, "create bufref fail\n");
            pBufAllocation->stOps.OnRelease(pBufAllocation);
            goto alloc_fail;
        }

        pastBufRefTemp[u32InputPortId] = pstBufRef;
        _MI_SYS_PASS_FillDirectBufinfo(&pstBufRef->bufinfo, TRUE, &pstDirectBufInfo->stDirectBufTask, u32InputPortId);
        pstBufRef->bufinfo.u32SequenceNumber = pstDirectBufInfo->u32SequenceNumber;
        pstBufRef->uTimeStamp.s64FireTimeStampInNS = _mi_sys_GetBootTimeInNs();
        pstBufRef->u32EnqueueInferPulseIndex = (MI_U32)-1;
        _MI_SYS_PASS_AddToListHead(pstBufRef, &pstDevPass->stDirectInputQueue, offsetof(MI_SYS_BUF_Ref_t, stListInPass), FALSE);
        _MI_SYS_PASS_AddToListHead(pstBufRef, &pstInputPort->stDirectInputQueue, offsetof(MI_SYS_BUF_Ref_t, stListInPort), TRUE);
        CamOsAtomicIncReturn(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt);
        s32Ret = MI_SUCCESS;
    }
    CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);

    if (s32Ret == MI_SUCCESS)
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);
    }
    return s32Ret;

alloc_fail:
    CamOsAtomicIncReturn(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt);
    do
    {
        if (pastBufRefTemp[u32InputPortId])
        {
            CAM_OS_LIST_DEL(&pastBufRefTemp[u32InputPortId]->stListInPass);
            CAM_OS_LIST_DEL(&pastBufRefTemp[u32InputPortId]->stListInPort);
            MI_SYS_BUF_ReleaseBufref(pastBufRefTemp[u32InputPortId]);
            pastBufRefTemp[u32InputPortId] = NULL;
        }
    } while (u32InputPortId--);
    CamOsAtomicDecReturn(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt);
    CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
    return MI_ERR_SYS_FAILED;
}

static MI_SYS_BufInfo_t *_MI_SYS_PASS_GetDircetOutputPortBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_IMPL_DirectBufInfo_t *pstDirectBufInfo)
{
    mi_sys_BufferAllocation_t *pBufAllocation;
    MI_SYS_BUF_Ref_t *pstBufRef = NULL;
    MI_U8 u32OutputPortId = pstOutputPort->u8PortId;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstOutputPort->stUserOutPutBufExtraRequirements);

    if (!pstDirectBufInfo || !_MI_SYS_PASS_GetDirectBufSize(&pstDirectBufInfo->stDirectBufTask, u32OutputPortId, FALSE))
        return NULL;

    pBufAllocation = gp_miSysPstDirectBufAllocator->pstOps->alloc(gp_miSysPstDirectBufAllocator, "directbuf_out",
                                                               &pstDirectBufInfo->stDirectBufTask.stOutputPortBufConf[u32OutputPortId], &stBufExtraConf, NULL);
    if (!pBufAllocation)
        return NULL;

    pstBufRef = MI_SYS_BUF_CreateBufref(pBufAllocation, &pstDirectBufInfo->stDirectBufTask.stOutputPortBufConf[u32OutputPortId], _MI_SYS_PASS_OutputPortDirectBufRefRelFunc,
                                        pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
    if (!pstBufRef)
    {
        pBufAllocation->stOps.OnRelease(pBufAllocation);
        return NULL;
    }

    _MI_SYS_PASS_FillDirectBufinfo(&pstBufRef->bufinfo, FALSE, &pstDirectBufInfo->stDirectBufTask, u32OutputPortId);
    pstBufRef->bufinfo.u32SequenceNumber = pstDirectBufInfo->u32SequenceNumber;
    CamOsAtomicIncReturn(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt);
    return &pstBufRef->bufinfo;
}

MI_S32 MI_SYS_PASS_DoDirectBufTask(mi_sys_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_DirectBufInfo_t *pstDirectBufInfo;
    MI_S32 ret = MI_SUCCESS;
    static MI_U32 s_u32SeqNum = 0;

    DBG_ENTER(1574, "");
    pstModDev = (MI_SYS_IMPL_ModDev_t *)pstDirectBufTask->miSysDrvHandle;
    MI_SYS_BUG_ON(1576, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    pstChnPass = &pstModDev->astDevChn[pstDirectBufTask->u16ChnId].pastChnPass[pstDirectBufTask->u8PassId];
    MI_SYS_BUG_ON(1578, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = &pstModDev->pstDevPasses[pstDirectBufTask->u8PassId];

    pstDirectBufInfo = CamOsMemAlloc(sizeof(MI_SYS_IMPL_DirectBufInfo_t));
    if (!pstDirectBufInfo)
    {
        DBG_ERR(1584, "alloc MI_SYS_IMPL_DirectBufInfo_t fail\n");
        return MI_ERR_SYS_NOMEM;
    }

    pstDirectBufInfo->u32MagicNumber = 0x0454534b;
    pstDirectBufInfo->pstDevPass = pstDevPass;
    memcpy(&pstDirectBufInfo->stDirectBufTask, pstDirectBufTask, sizeof(mi_sys_DirectBufTask_t));
    if (!pstDirectBufTask->u8InputPortCnt)
        pstDirectBufInfo->eInputTaskStatus = E_MI_SYS_TASK_DONE;
    if (!pstDirectBufTask->u8OutputPortCnt)
        pstDirectBufInfo->eOutputTaskStatus = E_MI_SYS_TASK_DONE;
    CamOsAtomicSet(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt, 0);

    if (!gp_miSysPstDirectBufAllocator)
        gp_miSysPstDirectBufAllocator = MI_SYS_DIRECTBUF_HeapAllocatorCreate();

    CamOsMutexLock(&gp_miSysDirectBufInfoListMute);
    s_u32SeqNum++;
    pstDirectBufInfo->u32SequenceNumber = s_u32SeqNum;
    CAM_OS_LIST_ADD_TAIL(&pstDirectBufInfo->stListInDirectInfoQueue, &g_miSysDirectBufInfoList);
    CamOsMutexUnlock(&gp_miSysDirectBufInfoListMute);

    pstDirectBufInfo->bBlock = s32TimeOutMs != 0;
    CamOsAtomicIncReturn(&pstChnPass->stAtomDoDirectCnt);
    ret = _MI_SYS_PASS_InsertDirectBufinfo(pstChnPass, pstDirectBufInfo);
    if (ret == MI_SUCCESS && s32TimeOutMs)
    {
        do
        {
            CamOsConditionTimedWait(&pstDevPass->pstDirectbuftaskWaitqueue, CamOsAtomicRead(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt) == 0, 100);
        } while (CamOsAtomicRead(&pstDirectBufInfo->stAtomDirectBufInfoRefCnt) > 0);

        if (pstDirectBufInfo->eInputTaskStatus != E_MI_SYS_TASK_DONE || pstDirectBufInfo->eOutputTaskStatus != E_MI_SYS_TASK_DONE)
            ret = MI_ERR_SYS_FAILED;
    }

    if (ret != MI_SUCCESS || s32TimeOutMs)
    {
        MI_SYS_BUG_ON(1663, CamOsAtomicDecReturn(&pstChnPass->stAtomDoDirectCnt) < 0);
        CamOsMutexLock(&gp_miSysDirectBufInfoListMute);
        CAM_OS_LIST_DEL(&pstDirectBufInfo->stListInDirectInfoQueue);
        CamOsMutexUnlock(&gp_miSysDirectBufInfoListMute);
        CamOsMemRelease(pstDirectBufInfo);
    }
    return ret;
}

void MI_SYS_PASS_OutputPortOnBufRefRelFunc(MI_SYS_BUF_Ref_t *pstBufRef, void *pCBData)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort = (MI_SYS_IMPL_OutputPort_t *)pCBData;
    MI_S32 s32Cnt;

    MI_SYS_BUG_ON(1677, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    if (pstBufRef->pstBufAllocation && !pstBufRef->bInplaceProcess)
        pstBufRef->pstBufAllocation->stBufInfo.u64SidebandMsg = pstBufRef->bufinfo.u64SidebandMsg;
    s32Cnt = CamOsAtomicDecReturn(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt);
    pstBufRef->bInplaceProcess = FALSE;
    MI_SYS_BUG_ON(1687, s32Cnt < 0);
    if (s32Cnt == 0)
        CamOsConditionWakeUpAll(&pstOutputPort->pstCondWaitBufClear);
}

static MI_BOOL _MI_SYS_PASS_IsNeedBufByFrmrateCtrl(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_U32 u32ValidFifoCnt;
    MI_BOOL bHaveConsumeFlag = FALSE;
    struct CamOsListHead_t *pos;

    u32ValidFifoCnt = pstOutputPort->u8UsrFifoCount - CamOsAtomicRead(&pstOutputPort->stAtomUsrLockedBufCnt);
    if (u32ValidFifoCnt)
    {
        if (!pstOutputPort->pstUserPort)
        {
            bNeedAllocBuf = TRUE;
        }
        else if (MI_SYS_FRC_RcAcceptBufAlloc(pstOutputPort->pstUserPort))
        {
            MI_SYS_FRC_StepRcBufAlloc(pstOutputPort->pstUserPort);
            bNeedAllocBuf = TRUE;
        }
        else
        {
            MI_SYS_FRC_StepRcBufDispatch(pstOutputPort->pstUserPort);
            MI_SYS_FRC_StepRcBufAlloc(pstOutputPort->pstUserPort);
            bHaveConsumeFlag = TRUE;
        }
    }

    MI_SYS_FRC_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_APPLY);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstNextInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(1736, pstNextInputPort->pstBindPeerOutputPort != pstOutputPort);
        bHaveConsumeFlag = TRUE;
        if (MI_SYS_FRC_RcAcceptBufAlloc(pstNextInputPort))
            bNeedAllocBuf = TRUE;
        MI_SYS_FRC_StepRcBufAlloc(pstNextInputPort);
    }

    if (!bNeedAllocBuf)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            MI_SYS_IMPL_InputPort_t *pstNextInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

            MI_SYS_FRC_StepRcBufDispatch(pstNextInputPort);
        }
        if (bHaveConsumeFlag)
            pstOutputPort->u32GetIntoFrcCnt++;
        else
            pstOutputPort->u32GetNonConsumeCnt++;
    }
    return bNeedAllocBuf;
}

static MI_BOOL _MI_SYS_PASS_IsNeedAllocOutputPortBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_BOOL bRealtimeBind = FALSE;
    MI_BOOL bHwRingBind = FALSE;
    struct CamOsListHead_t *pos;

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstNextInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(1785, !pstNextInputPort || pstNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(1786, pstNextInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (pstNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            bRealtimeBind = TRUE;
            break;
        }
        else if (pstNextInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            bHwRingBind = TRUE;
            break;
        }
    }

    if (CamOsAtomicRead(&pstOutputPort->pstChnPass->stAtomChnBufQueuePipeBufCnt) >= pstOutputPort->pstChnPass->u8MaxEnqueueTasks && !bRealtimeBind && !bHwRingBind)
    {
        DBG_INFO(1805, "cannot enqueue more than 2 tasks at one time!\n");
        pstOutputPort->u32GetIntoMaxCnt++;
        goto EXIT;
    }

    if (!bRealtimeBind && !bHwRingBind)
    {
        MI_U32 u32TotalOutputPortInUsedBuf;
        MI_U8 u8OutputPortBufCntQuota = pstOutputPort->u8OutputPortBufCntQuota;

        if (!u8OutputPortBufCntQuota)
        {
            DBG_WRN(1816,
                    "eModuleId:%d, u8DevId:%d, u8PortId:%d, u8OutputPortBufCntQuota %d \n"
                    "Don't use SetChnOutputPortDepth(0,0), and to use SetChnOutputPortDepth(0, 4).\n",
                    pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u8DevId, pstOutputPort->u8PortId, u8OutputPortBufCntQuota);
            MI_SYS_BUG(1821);
        }
        u32TotalOutputPortInUsedBuf = CamOsAtomicRead(&pstOutputPort->stAtomTotalOutputPortInUsedBuf);
        if (u32TotalOutputPortInUsedBuf >= u8OutputPortBufCntQuota)
        {
            if (g_stMiSysModRefDbgParam.MI_SYS_DUMP_FrcOutputport)
                g_stMiSysModRefDbgParam.MI_SYS_DUMP_FrcOutputport(pstOutputPort);
            pstOutputPort->u32GetIntoTotalCnt++;
            goto EXIT;
        }
    }

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstNextInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

        if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_SYS_IMPL_MergeBufExtraRequirement(pstBufExtraConf, &pstNextInputPort->stInputBufExtraConf);
            pstOutputPort->bClearWholeBuf |= pstNextInputPort->bClearWholeBuf;
        }
    }
    bNeedAllocBuf = _MI_SYS_PASS_IsNeedBufByFrmrateCtrl(pstOutputPort);

EXIT:
    return bNeedAllocBuf;
}

static MI_SYS_BufInfo_t *_MI_SYS_PASS_GetOutputPortBuf(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl, MI_BOOL bInplaceMode, MI_SYS_BindType_e *peBindType)
{
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    struct CamOsListHead_t *pos;
    mi_sys_BufferAllocation_t *pBufAllocation = NULL;
    MI_SYS_BUF_Ref_t *pstBufRef = NULL;
    MI_BOOL bHwAutosyncBind = FALSE;
    MI_BOOL bUseGlobalSequenceNumber = FALSE;
    MI_BOOL bSideBandMsgSetted = FALSE;
    MI_U64 u64SidebandMsg = 0;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SYS_FrameData_PhySignalType ePhySignalType;
    mi_sys_BufFrameSpecial_t stFrameDataInfo[4];
    MI_U8 u8FrameCnt;
    MI_U32 u32SizeToAlloc = 0;

    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstOutputPort->stUserOutPutBufExtraRequirements);
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;
    pstOutputPort->u32GetTotalCnt++;

    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    if (!_MI_SYS_PASS_IsNeedAllocOutputPortBuf(pstOutputPort, pstBufConfig, &stBufExtraConf))
    {
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) || pstOutputPort->pstDevPass->u8InputPortNum)
            *pbBlockedByRateCtrl = TRUE;
        else
            *pbBlockedByRateCtrl = FALSE;
        return NULL;
    }

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);

        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            bUseGlobalSequenceNumber = TRUE;
            bHwAutosyncBind = TRUE;
        }
        else if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            bUseGlobalSequenceNumber = TRUE;
        }
        if (peBindType)
            *peBindType = pstCurInputPort->eBindType;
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

    if (bInplaceMode)
    {
        MI_SYS_FRC_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        return NULL;
    }

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        mi_sys_Allocator_t *pstHWRingBufCusBufAllocator;

        ePhySignalType = _MI_SYS_PASS_GetFramePhySignalType(pstOutputPort, &pstHWRingBufCusBufAllocator);
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        MI_SYS_PASS_SetBufClearFlag(&stBufExtraConf, pstOutputPort->bClearWholeBuf);
        if (ePhySignalType == REALTIME_FRAME_DATA)
        {
            pstBufRef = MI_SYS_BUF_CreateRealtimeBufref(pstBufConfig, MI_SYS_PASS_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId,
                                                        &stBufExtraConf);
            if (!pstBufRef)
            {
                DBG_ERR(1973, "Create RealTime Meta Data Buffer Reference Faild\n");
                return NULL;
            }
            goto GOT_BUF_REF;
        }
        else if (ePhySignalType == RINGBUF_FRAME_DATA)
        {
            if (!pstHWRingBufCusBufAllocator)
                return NULL;
            pBufAllocation = pstHWRingBufCusBufAllocator->pstOps->alloc(pstHWRingBufCusBufAllocator, "HWRingBuf", pstBufConfig, &stBufExtraConf, NULL);
            if (!pBufAllocation)
                return NULL;
            goto GOT_BUF_ALLOCATION;
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        return NULL;
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        mi_sys_Allocator_t *pstHWRingBufCusBufAllocator;

        ePhySignalType = _MI_SYS_PASS_GetFramePhySignalType(pstOutputPort, &pstHWRingBufCusBufAllocator);
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        MI_SYS_PASS_SetBufClearFlag(&stBufExtraConf, pstOutputPort->bClearWholeBuf);
        if (ePhySignalType == REALTIME_FRAME_DATA)
        {
            pstBufRef = MI_SYS_BUF_CreateRealtimeBufref(pstBufConfig, MI_SYS_PASS_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId,
                                                        &stBufExtraConf);
            if (!pstBufRef)
            {
                DBG_ERR(2031, "Create RealTime Meta Data Buffer Reference Faild\n");
                return NULL;
            }
            goto GOT_BUF_REF;
        }
        for (u8FrameCnt = 0; u8FrameCnt < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum; u8FrameCnt++)
            u32SizeToAlloc += MI_SYS_BUF_MgrGetSize(pstBufConfig, &stBufExtraConf, &stFrameDataInfo[u8FrameCnt], u8FrameCnt);
    }
    else
    {
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    }

    if (!u32SizeToAlloc)
        u32SizeToAlloc = MI_SYS_BUF_MgrGetSize(pstBufConfig, &stBufExtraConf, &stFrameDataInfo[0], 0);

    if (pstOutputPort->pstOutputBufAllocator)
    {
        MI_SYS_SET_BUFFIELD_INFO(pstOutputPort->pstOutputBufAllocator->v2Private, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->pstDevPass->pstModDev);
        pBufAllocation = pstOutputPort->pstOutputBufAllocator->pstOps->alloc(pstOutputPort->pstOutputBufAllocator, (const char *)pstOutputPort->u8PortBufName, pstBufConfig,
                                                                             &stBufExtraConf, NULL);
        if (!pBufAllocation)
        {
            pstOutputPort->u32GetIntoMmaLackCnt++;
            return NULL;
        }
    }

    CamOsTsemDown(&pstOutputPort->pstCusBufAllocatorSemlock);
    if (pstOutputPort->pstCusBufAllocator)
    {
        if (pBufAllocation)
            pBufAllocation->stOps.OnRelease(pBufAllocation);
        MI_SYS_SET_BUFFIELD_INFO(pstOutputPort->pstCusBufAllocator->v2Private, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId, pstOutputPort->pstDevPass->pstModDev);
        pBufAllocation = pstOutputPort->pstCusBufAllocator->pstOps->alloc(pstOutputPort->pstCusBufAllocator, (const char *)pstOutputPort->u8PortBufName, pstBufConfig,
                                                                          &stBufExtraConf, NULL);
        if (!pBufAllocation)
        {
            pstOutputPort->u32GetIntoMmaLackCnt++;
            CamOsTsemUp(&pstOutputPort->pstCusBufAllocatorSemlock);
            return NULL;
        }
    }
    CamOsTsemUp(&pstOutputPort->pstCusBufAllocatorSemlock);

    if (!pBufAllocation)
    {
        pstBufRef = MI_SYS_PASS_AllocBufDefaultPolicy(pstDevChn, pstBufConfig, &stBufExtraConf, MI_SYS_PASS_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->u8PortBufName);
        if (!pstBufRef)
        {
            pstOutputPort->u32GetIntoMmaLackCnt++;
            CamOsPrintf(KERN_WARNING "Get Buffer Faild, modId=%d, devId=%d, chnId=%d, portId=%d\n", pstDevChn->pstModDev->eModuleId, pstDevChn->pstModDev->u8DevId,
                        pstDevChn->u16ChannelId, pstOutputPort->u8PortId);
            return NULL;
        }
        goto GOT_BUF_REF;
    }

GOT_BUF_ALLOCATION:
    pBufAllocation->stBufInfo.eDataSource = pstOutputPort->pstDevPass->pstModDev->eModuleId;
    pstBufRef = MI_SYS_BUF_CreateBufref(pBufAllocation, pstBufConfig, MI_SYS_PASS_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
    if (!pstBufRef)
    {
        pBufAllocation->stOps.OnRelease(pBufAllocation);
        DBG_ERR(2122, "Create BufRef Error in %s\n", __FUNCTION__);
        return NULL;
    }

GOT_BUF_REF:
    pstBufRef->bufinfo.eDataSource = pstOutputPort->pstDevPass->pstModDev->eModuleId;
    MI_SYS_FRC_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
    if (pstBufRef->pstBufAllocation)
    {
        pstBufRef->pstBufAllocation->private1 = pstBufRef->pstBufAllocation->stOps.OnRelease;
        pstBufRef->pstBufAllocation->private2 = pstOutputPort;
        pstBufRef->pstBufAllocation->s32DevPassIdr = pstOutputPort->pstDevPass->s32DevPassIdr;
        pstBufRef->pstBufAllocation->stOps.OnRelease = _MI_SYS_PASS_OuputportWrapperAllocationOnRelease;
        CamOsAtomicIncReturn(&pstOutputPort->stAtomTotalOutputPortInUsedBuf);
        if (pstBufConfig->u32Flags & MI_SYS_MAP_VA)
            MI_SYS_VMA_MapKernVa(pstBufRef->pstBufAllocation, &pstBufRef->bufinfo, FALSE);
        MI_SYS_BUG_ON(2159, CamOsAtomicRead(&pstBufRef->pstBufAllocation->stRefCnt) != 1);
    }
    MI_SYS_BUG_ON(2162, u64SidebandMsg & (1ULL << 59));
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

static MI_BOOL _MI_SYS_PASS_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf)
{
    MI_BOOL result = TRUE;
    MI_U8 u8FrameCnt;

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
            MI_SYS_BUG_ON(2238, pstBufConf->stMultiPlaneCfg.u8SubPlaneNum > MI_SYS_MAX_SUB_PLANE_CNT);
            for (u8FrameCnt = 0; u8FrameCnt < pstBufConf->stMultiPlaneCfg.u8SubPlaneNum; u8FrameCnt++)
                result &= pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u16Width != 0 && pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u16Height != 0
                          && pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eFrameScanMode < E_MI_SYS_FRAME_SCAN_MODE_MAX
                          && pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            return result;
        case E_MI_SYS_BUFDATA_FBC:
            return pstBufConf->stFbcCfg.u16Width != 0 && pstBufConf->stFbcCfg.u16Height != 0 && pstBufConf->stFbcCfg.ePixelFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        default:
            return FALSE;
    }
}

static MI_S32 _MI_SYS_PASS_InplaceProcess(MI_U8 u8PortId, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig, MI_SYS_BUF_Ref_t *pstInputBufRef, MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_SYS_FrameDataSubPlane_t *pstSubPlane;
    MI_BOOL bBlockedByRateCtrl = FALSE;

    if (u8PortId == 0 && pstOutputTaskBufConfig->u8DupMultiPlaneMask[0])
    {
        MI_U8 u8SubPlanesIndex = 0;

        pstOutputPort->u32GetTotalCnt++;
        pstBufRef = MI_SYS_BUF_DupBufref(pstInputBufRef, MI_SYS_PASS_OutputPortOnBufRefRelFunc, &pstOutputTask->pstChnPass->pstOutputPorts[u8PortId],
                                         pstOutputTask->pstChnPass->pstDevChn->u16ChannelId);
        MI_SYS_FRC_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_APPLY);
        if (!pstBufRef)
            return MI_ERR_SYS_NOMEM;
        pstBufRef->bInplaceProcess = TRUE;
        pstBufInfo = pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0];
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            while (pstOutputTaskBufConfig->u8DupMultiPlaneMask[0] >> u8SubPlanesIndex != 1)
                u8SubPlanesIndex++;
            pstSubPlane = &pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8SubPlanesIndex];
            pstBufRef->u8DupMultiPlaneIndex = u8SubPlanesIndex;
            pstBufRef->bufinfo.eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufRef->bufinfo.bCrcCheck = pstBufInfo->bCrcCheck;
            pstBufRef->bufinfo.bDrop = pstBufInfo->bDrop;
            pstBufRef->bufinfo.bEndOfStream = pstBufInfo->bEndOfStream;
            MI_SYS_PASS_SET_GLOBAL_SEQNUM(pstBufRef, pstOutputPort);
            pstBufRef->bufinfo.u64Pts = pstBufInfo->u64Pts;
            if (pstBufRef->bufinfo.u64Pts == 0 || pstBufRef->bufinfo.u64Pts == (MI_U64)-1)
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
            if (pstBufRef->pstBufAllocation->stOps.OnRelease == _MI_SYS_PASS_OuputportWrapperAllocationOnRelease)
                MI_SYS_PASS_MARK_INPLACE(pstBufRef);
            MI_SYS_FRC_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
        }
        else
        {
            DBG_ERR(2367, "eBufType error when DupMultiPlaneMask, in:%d\n", pstBufInfo->eBufType);
            MI_SYS_BUF_ReleaseBufref(pstBufRef);
            return MI_ERR_SYS_FAILED;
        }
    }
    else
    {
        _MI_SYS_PASS_GetOutputPortBuf(pstOutputPort, &pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u8PortId], &bBlockedByRateCtrl, TRUE, NULL);
        if (!bBlockedByRateCtrl)
        {
            pstBufRef = MI_SYS_BUF_DupBufref(pstInputBufRef, MI_SYS_PASS_OutputPortOnBufRefRelFunc, &pstOutputTask->pstChnPass->pstOutputPorts[u8PortId],
                                             pstOutputTask->pstChnPass->pstDevChn->u16ChannelId);
            if (!pstBufRef)
                return MI_ERR_SYS_NOMEM;
            if (!MI_SYS_BUF_IsBufInfoMeetBufExtraConfigRequire(pstBufRef, &pstOutputPort->stOutputBufExtraRequirements))
            {
                if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
                    DBG_INFO(2394, "bInplaceMode BufExtraConfig not Meet BufInfo %u , %u , %u , %u\n", pstBufRef->bufinfo.stFrameData.u32Stride[0], pstBufRef->bufinfo.stFrameData.u16Height,
                             pstOutputPort->stOutputBufExtraRequirements.u16BufHAlignment, pstOutputPort->stOutputBufExtraRequirements.u16BufVAlignment);
                else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FBC)
                    DBG_INFO(2401, "bInplaceMode BufExtraConfig not Meet BufInfo %u , %u , %u , %u\n", pstBufRef->bufinfo.stFbcData.u32Stride[0], pstBufRef->bufinfo.stFbcData.u16Height,
                             pstOutputPort->stOutputBufExtraRequirements.u16BufHAlignment, pstOutputPort->stOutputBufExtraRequirements.u16BufVAlignment);
                else
                    DBG_WRN(2408, "bInplaceMode eBufType %u not support\n", pstBufRef->bufinfo.eBufType);
            }
            if (pstBufRef->pstBufAllocation && pstBufRef->pstBufAllocation->stOps.OnRelease == _MI_SYS_PASS_OuputportWrapperAllocationOnRelease)
                MI_SYS_PASS_MARK_INPLACE(pstBufRef);
            pstBufRef->bInplaceProcess = TRUE;
            pstOutputTask->stOutputTaskInfo.bOutputPortBufInplaceProcess[u8PortId] = TRUE;
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = &pstBufRef->bufinfo;
            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = FALSE;
        }
        else
        {
            pstOutputTask->stOutputTaskInfo.bOutputPortBufInplaceProcess[u8PortId] = FALSE;
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = NULL;
            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = TRUE;
        }
    }
    CamOsAtomicIncReturn(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PASS_PrepareOutputTaskBuf(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_BOOL bBlockedByRateCtrl = FALSE;
    MI_BOOL bAllocOutputBuf = FALSE;
    MI_U8 u8PortId;
    MI_U32 u32DidSomeProcess = 0;
    MI_S32 ret;
    MI_SYS_BufInfo_t *pstInputBufInfo = NULL;
    MI_SYS_BUF_Ref_t *pstInputBufRef = NULL;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BUF_ParaInfo_t *pstBufParaInfo = NULL;

    MI_SYS_BUG_ON(2457, !pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    pstChnPass = pstOutputTask->pstChnPass;

    if (pstInputTask)
    {
        for (u8PortId = 0; u8PortId < pstInputTask->stInputTaskInfo.u16MaxValidInputPortNum && !pstInputBufInfo; u8PortId++)
            pstInputBufInfo = pstInputTask->stInputTaskInfo.pastInputPortBufInfo[u8PortId];
    }
    if (pstInputBufInfo)
    {
        pstInputBufRef = CAM_OS_CONTAINER_OF(pstInputBufInfo, MI_SYS_BUF_Ref_t, bufinfo);
        pstBufParaInfo = pstInputBufRef->pstBufParaInfo;
    }
    if (!pstBufParaInfo && pstOutputTaskBufConfig->bAllocModParaInfo)
    {
        pstBufParaInfo = CamOsMemAlloc(sizeof(MI_SYS_BUF_ParaInfo_t));
        if (!pstBufParaInfo)
            return MI_ERR_SYS_NOMEM;
        CamOsMemset(pstBufParaInfo, 0, sizeof(MI_SYS_BUF_ParaInfo_t));
        pstBufParaInfo->stParaInfoArray.u64FrameStartPts = -1;
        CamOsRwsemInit(&pstBufParaInfo->pstRwSem);
        CamOsAtomicSet(&pstBufParaInfo->stRefCnt, 0);
        pstBufParaInfo->bIsValid = TRUE;
        if (pstInputBufRef)
        {
            CamOsAtomicIncReturn(&pstBufParaInfo->stRefCnt);
            pstInputBufRef->pstBufParaInfo = pstBufParaInfo;
        }
    }

    for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[u8PortId];
        MI_SYS_BUG_ON(2493, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(2494, pstOutputPort->u8PortId != u8PortId || pstOutputPort->pstChnPass != pstChnPass);

        if (pstInputTask && pstOutputTaskBufConfig->bSupportInplaceProcess[u8PortId] && pstChnPass->u8InputPortNum && pstOutputTaskBufConfig->bNeedAllocOutputBuf[u8PortId]
            && pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0])
        {
            ret = _MI_SYS_PASS_InplaceProcess(u8PortId, pstInputTask, pstOutputTask, pstOutputTaskBufConfig, pstInputBufRef, pstOutputPort);
            if (ret != MI_SUCCESS)
                goto ERR_RETURN;
            u32DidSomeProcess++;
        }
        else if (pstOutputTaskBufConfig->bNeedAllocOutputBuf[u8PortId])
        {
            if (pstOutputTaskBufConfig->bSupportInplaceProcess[u8PortId])
                continue;
            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = FALSE;
            if (!MI_SYS_PASS_IsOutputPortEnabled(pstOutputPort))
                continue;
            if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) && !pstOutputPort->u8UsrFifoCount && !pstOutputPort->pstDevPass->u8InputPortNum)
            {
                pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = TRUE;
                continue;
            }

            if (!_MI_SYS_PASS_CheckBufConfValid(&pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u8PortId]))
            {
                ret = MI_ERR_SYS_ILLEGAL_PARAM;
                DBG_ERR(2527, "Invalid bufconfig allocated from module%d, pass %d, channel%d, output port %d!\n", pstChnPass->pstDevChn->pstModDev->eModuleId, pstChnPass->u8PassId,
                        pstOutputTask->stOutputTaskInfo.u16ChnId, u8PortId);
                goto ERR_RETURN;
            }

            if (!pstOutputTask->stOutputTaskInfo.bDirectOutputTask)
            {
                MI_SYS_BindType_e eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

                pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] =
                    _MI_SYS_PASS_GetOutputPortBuf(pstOutputPort, &pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u8PortId], &bBlockedByRateCtrl, FALSE, &eBindType);
                CamOsTsemDown(&pstOutputPort->pstPortSateSemlock);
                if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId])
                {
                    pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId], MI_SYS_BUF_Ref_t, bufinfo);
                    CamOsAtomicIncReturn(&pstOutputPort->stAtomUsrOutputPortBufQueuePipeBufCnt);
                    if (!MI_SYS_PASS_IsOutputPortEnabled(pstOutputPort)
                        || ((eBindType == E_MI_SYS_BIND_TYPE_REALTIME || eBindType == E_MI_SYS_BIND_TYPE_HW_RING) && !_MI_SYS_PASS_IsBindPeerInputPortPreEnabledAndBindValid(pstOutputPort)))
                    {
                        _MI_SYS_PASS_OutputPortRewindBuf(pstBufRef, pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
                        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = NULL;
                    }
                    else if (pstBufParaInfo)
                    {
                        CamOsAtomicIncReturn(&pstBufParaInfo->stRefCnt);
                        pstBufRef->pstBufParaInfo = pstBufParaInfo;
                    }
                }
                CamOsTsemUp(&pstOutputPort->pstPortSateSemlock);
            }
            else
            {
                pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = _MI_SYS_PASS_GetDircetOutputPortBuf(pstOutputPort, pstOutputTask->pstDirecBufInfo);
                bBlockedByRateCtrl = FALSE;
            }

            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = bBlockedByRateCtrl;
            if (pstOutputPort->bEnableLowLatency)
            {
                pstOutputTask->stOutputTaskInfo.au32LowLatenyParam[u8PortId] = pstOutputPort->u32LowLatencyParam;
                CAM_OS_SET_BIT(u8PortId, pstOutputTask->stOutputTaskInfo.bPartialDone);
            }

            MI_SYS_BUG_ON(2575, bBlockedByRateCtrl && pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId]);
            if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId])
            {
                pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId], MI_SYS_BUF_Ref_t, bufinfo);
                MI_SYS_BUG_ON(2581, pstBufRef->u16ChannelId != pstOutputPort->pstChnPass->pstDevChn->u16ChannelId);
                pstBufRef->u32InferFrameNumber = pstOutputTask->u32InferFrameNumber;
                CamOsMemcpy(&pstBufRef->stChnPipeLatency, &pstOutputTask->stChnPipeLatency, sizeof(MI_SYS_INFERGRAPH_ChnPipeLatency_t));
                if (pstInputBufInfo)
                {
                    pstBufRef->bufinfo.u32IrFlag = pstInputBufInfo->u32IrFlag;
                    pstBufRef->bufinfo.u32GlobalSequenceNumber = pstInputBufInfo->u32GlobalSequenceNumber;
                }
                else
                {
                    pstBufRef->bufinfo.u32GlobalSequenceNumber = -1;
                }
                bAllocOutputBuf = TRUE;
            }
            if (bBlockedByRateCtrl || pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId])
                u32DidSomeProcess++;
        }
        else if (pstOutputPort->bEnableUserFrc)
        {
            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = FALSE;
            if (!MI_SYS_PASS_IsOutputPortEnabled(pstOutputPort))
                continue;
            if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) && !pstOutputPort->u8UsrFifoCount && !pstOutputPort->pstDevPass->u8InputPortNum)
            {
                pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = TRUE;
                continue;
            }
            pstOutputPort->u32GetTotalCnt++;
            CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
            if (!_MI_SYS_PASS_IsNeedBufByFrmrateCtrl(pstOutputPort))
            {
                pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = TRUE;
            }
            else
            {
                pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = FALSE;
                MI_SYS_FRC_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
                pstOutputPort->pstUserPort->u32GetTotalCnt++;
            }
            CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
            u32DidSomeProcess++;
        }
    }

    if (bAllocOutputBuf)
        CamOsAtomicIncReturn(&pstChnPass->stAtomChnBufQueuePipeBufCnt);
    ret = u32DidSomeProcess ? MI_SUCCESS : MI_ERR_SYS_NOMEM;
    goto RETURN;

ERR_RETURN:
    for (u8PortId = 0; u8PortId < pstChnPass->u8OutputPortNum; u8PortId++)
    {
        if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId])
        {
            pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId], MI_SYS_BUF_Ref_t, bufinfo);
            _MI_SYS_PASS_OutputPortRewindBuf(pstBufRef, pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u8PortId] = NULL;
        }
        pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u8PortId] = FALSE;
    }

RETURN:
    if (pstBufParaInfo && pstOutputTaskBufConfig->bAllocModParaInfo && CamOsAtomicRead(&pstBufParaInfo->stRefCnt) == 0)
    {
        CamOsRwsemDeinit(&pstBufParaInfo->pstRwSem);
        CamOsMemRelease(pstBufParaInfo);
    }
    return ret;
}

static MI_S32 _MI_SYS_PASS_FinishAndReleaseOutputTask(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    int i;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_BOOL bHavePortBufInfo = FALSE;
    MI_BOOL bBufTaskPending = TRUE;

    MI_SYS_BUG_ON(2673, !pstInternalOutputTask->pstDevPass || pstInternalOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask)
        MI_SYS_INFERGRAPH_FinishOutputTask(pstRTInfo, pstInternalOutputTask);

    for (i = 0; i < pstInternalOutputTask->pstChnPass->u8OutputPortNum; i++)
    {
        if (!pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
            continue;
        bHavePortBufInfo = TRUE;
        pstBufRef = CAM_OS_CONTAINER_OF(pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_BUF_Ref_t, bufinfo);
        if (pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[i])
        {
            _MI_SYS_PASS_OutputPortRewindBuf(pstBufRef, pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask);
        }
        else
        {
            _MI_SYS_PASS_OutputPortFinishBuf(pstInternalOutputTask, pstBufRef);
            MI_SYS_BUF_ReleaseBufref(pstBufRef);
        }
    }

    if (bHavePortBufInfo)
        CamOsAtomicDecReturn(&pstInternalOutputTask->pstChnPass->stAtomChnBufQueuePipeBufCnt);
    if (!_MI_SYS_PASS_MainWorkerThreadHasJobs(pstInternalOutputTask->pstDevPass, &bBufTaskPending, 0) && !MI_SYS_PASS_SelfThreadDrive(pstInternalOutputTask->pstDevPass)
        && g_bStrSuspendPreparing)
    {
        DBG_INFO(2714, "Wake up Non-self-drive DevPass(M:%d D: %d P:%d)\n", pstInternalOutputTask->pstDevPass->pstModDev->eModuleId,
                 pstInternalOutputTask->pstDevPass->pstModDev->u8DevId, pstInternalOutputTask->pstDevPass->u8PassId);
        pstInternalOutputTask->pstDevPass->u16PmFlags |= 2;
        CamOsConditionWakeUpAll(&pstInternalOutputTask->pstDevPass->pstInputThreadWaitqueue);
        CamOsConditionWakeUpAll(&pstInternalOutputTask->pstDevPass->pstOutputThreadWaitqueue);
    }
    CamOsMemCacheFree(&gp_miSysOutputtaskinfoCachep, pstInternalOutputTask);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PASS_DropAndReleaseOutputTask(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_S32 ret;
    MI_BOOL bHasBuf = FALSE;
    int i;

    MI_SYS_BUG_ON(2734, !pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstOutputTask->pstDevPass->u8OutputPortNum; i++)
    {
        if (!pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
            continue;
        pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_BUF_Ref_t, bufinfo);
        ret = _MI_SYS_PASS_OutputPortRewindBuf(pstBufRef, pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
        MI_SYS_BUG_ON(2750, ret != MI_SUCCESS);
        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = NULL;
        bHasBuf = TRUE;
    }

    if (bHasBuf)
        CamOsAtomicDecReturn(&pstOutputTask->pstChnPass->stAtomChnBufQueuePipeBufCnt);
    MI_SYS_INFERGRAPH_FinishOutputTask(pstRTInfo, pstOutputTask);
    CamOsMemCacheFree(&gp_miSysOutputtaskinfoCachep, pstOutputTask);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_PASS_FinishAndReleaseInputTask(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_TaskStatus_e eTaskStatus)
{
    int i;

    MI_SYS_BUG_ON(2773, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstInputTask->pstDevPass->u8InputPortNum; i++)
    {
        MI_S32 ret;

        if (!pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
            continue;
        ret = _MI_SYS_PASS_InputPortFinishBuf(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BUF_Ref_t, bufinfo), eTaskStatus);
        MI_SYS_BUG_ON(2717, ret != MI_SUCCESS);
    }

    CamOsMemCacheFree(&gp_miSysInputtaskinfoCachep, pstInputTask);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_PASS_RewindAndReleaseInputTask(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 ret;
    int i;

    MI_SYS_BUG_ON(2800, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstInputTask->pstDevPass->u8InputPortNum; i++)
    {
        if (!pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
            continue;
        ret = MI_SYS_PASS_InputPortRewindBuf(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BUF_Ref_t, bufinfo),
                                             pstInputTask->stInputTaskInfo.bDirectInputTask);
        MI_SYS_BUG_ON(2814, ret != MI_SUCCESS);
    }

    CamOsMemCacheFree(&gp_miSysInputtaskinfoCachep, pstInputTask);
    return MI_SUCCESS;
}

MI_BOOL MI_SYS_PASS_IsInputPortInInputTask(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(2827, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON(2829, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2831, !pstDevPass->pstModDev || pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return pstInputTask->stInputTaskInfo.pastInputPortBufInfo[pstInputPort->u8PortId] && pstInputPort->pstChnPass == pstInputTask->pstChnPass;
}

MI_BOOL MI_SYS_PASS_IsOutputPortInOutputTask(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(2848, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    pstDevPass = pstOutputPort->pstDevPass;
    MI_SYS_BUG_ON(2850, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2852, !pstDevPass->pstModDev || pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstOutputPort->u8PortId] && pstOutputPort->pstChnPass == pstOutputTask->pstChnPass;
}

static MI_SYS_FrameData_PhySignalType _MI_SYS_PASS_GetBufType(MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_SYS_FrameData_PhySignalType ePhylayoutType = NORMAL_FRAME_DATA;

    if (pstBufInfo)
    {
        switch (pstBufInfo->eBufType)
        {
            case E_MI_SYS_BUFDATA_FRAME:
                ePhylayoutType = pstBufInfo->stFrameData.ePhylayoutType;
                break;
            case E_MI_SYS_BUFDATA_MULTIPLANE:
                ePhylayoutType = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType;
                break;
            case E_MI_SYS_BUFDATA_FBC:
                ePhylayoutType = pstBufInfo->stFbcData.ePhylayoutType;
                break;
            default:
                break;
        }
    }
    return ePhylayoutType;
}

static MI_BOOL _MI_SYS_PASS_IsInputTaskNormalFrameType(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstCurInputTask)
{
    int i;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_BUF_Ref_t *pstInputBufRef;

    if (!pstCurInputTask || !pstCurInputTask->pstDevPass)
        return FALSE;

    pstDevPass = pstCurInputTask->pstDevPass;
    for (i = 0; i < pstDevPass->u8InputPortNum; i++)
    {
        MI_SYS_FrameData_PhySignalType ePhylayoutType = _MI_SYS_PASS_GetBufType(pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i]);

        pstInputBufRef = CAM_OS_CONTAINER_OF(pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BUF_Ref_t, bufinfo);
        if (pstInputBufRef->bInplaceProcess)
            return FALSE;
        if (ePhylayoutType == NORMAL_FRAME_DATA)
            return TRUE;
    }
    return FALSE;
}

static MI_BOOL _MI_SYS_PASS_IsInputTaskHwringOrRealtimeType(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstCurInputTask)
{
    int i;
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    if (!pstCurInputTask || !pstCurInputTask->pstDevPass)
        return FALSE;

    pstDevPass = pstCurInputTask->pstDevPass;
    for (i = 0; i < pstDevPass->u8InputPortNum; i++)
    {
        MI_SYS_FrameData_PhySignalType ePhylayoutType = _MI_SYS_PASS_GetBufType(pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i]);

        if (ePhylayoutType == REALTIME_FRAME_DATA || ePhylayoutType == RINGBUF_FRAME_DATA)
            return TRUE;
    }
    return FALSE;
}

static MI_BOOL _MI_SYS_PASS_IsOutputTaskHwringOrRealtimeType(MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstCurOutputTask)
{
    int i;
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    if (!pstCurOutputTask)
        return FALSE;

    pstDevPass = pstCurOutputTask->pstDevPass;
    for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
    {
        MI_SYS_FrameData_PhySignalType ePhylayoutType = _MI_SYS_PASS_GetBufType(pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]);

        if (ePhylayoutType == REALTIME_FRAME_DATA || ePhylayoutType == RINGBUF_FRAME_DATA)
            return TRUE;
    }
    return FALSE;
}

void MI_SYS_PASS_FinishOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstTmpOutputTask;
    MI_SYS_INFERGRAPH_ChnPipeLatency_t stChnPipeLatency;
    MI_U32 u32InferFrameNumber;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;

    if (pstRTInfo->bMainWorkerThread && pstDevPass->pstAsyncOutputThreadHandle)
        return;
    if (CAM_OS_LIST_EMPTY(&pstDevPass->stOutputFinishedTasklist))
        return;

    CamOsTsemDown(&pstDevPass->pstOutputTaskSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurOutputTask, pstTmpOutputTask, &pstDevPass->stOutputFinishedTasklist, stListInWorkQueue)
    {
        pstChnPass = pstCurOutputTask->pstChnPass;
        if (u32TargetChannelId != (MI_U32)-1 && u32TargetChannelId != pstChnPass->pstDevChn->u16ChannelId)
            continue;
        u32InferFrameNumber = pstCurOutputTask->u32InferFrameNumber;
        CAM_OS_LIST_DEL(&pstCurOutputTask->stListInWorkQueue);
        CamOsMemcpy(&stChnPipeLatency, &pstCurOutputTask->stChnPipeLatency, sizeof(stChnPipeLatency));
        _MI_SYS_PASS_FinishAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
        MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstChnPass, E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH, u32InferFrameNumber, &stChnPipeLatency);
        MI_SYS_INFERGRAPH_ProcessChnPassNextInqueueTasks(pstRTInfo, pstChnPass);
    }
    CamOsTsemUp(&pstDevPass->pstOutputTaskSemlock);
}

static MI_BOOL _MI_SYS_PASS_InputTaskMayHang(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_U64 u64TimeoutJiffies;

    if (pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS)
        u64TimeoutJiffies = CamOsMsToJiffies(pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS);
    else
        u64TimeoutJiffies = CamOsGetHz() * 2;
    return CamOsJiffiesDiff(pstInputTask->u64EnqueueJiffies, CamOsGetJiffies()) > u64TimeoutJiffies;
}

static MI_BOOL _MI_SYS_PASS_OutputTaskMayHang(MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U64 u64TimeoutJiffies;

    if (pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS)
        u64TimeoutJiffies = CamOsMsToJiffies(pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS);
    else
        u64TimeoutJiffies = CamOsGetHz() * 5;
    return CamOsJiffiesDiff(pstOutputTask->u64EnqueueJiffies, CamOsGetJiffies()) > u64TimeoutJiffies;
}

static MI_BOOL _MI_SYS_PASS_OutputTaskLostReceiver(MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_BOOL bHasBuf = FALSE;
    MI_BOOL bReceiver = FALSE;
    MI_U32 i;

    if (pstOutputTask->pstDevPass->u8InputPortNum || CamOsJiffiesDiff(pstOutputTask->u64EnqueueJiffies, CamOsGetJiffies()) < 3 * CamOsGetHz())
        return FALSE;

    for (i = 0; i < pstOutputTask->pstDevPass->u8OutputPortNum && !bReceiver; i++)
    {
        pstBufInfo = pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];
        if (!pstBufInfo)
            continue;
        if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME || pstBufInfo->stFrameData.ePhylayoutType != REALTIME_FRAME_DATA)
            return FALSE;
        pstOutputPort = &pstOutputTask->pstChnPass->pstOutputPorts[i];
        if (CamOsTsemTryDown(&pstOutputPort->pstBindedInputListSemlock) != CAM_OS_OK)
            return FALSE;
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInputPort, &pstOutputPort->stBindPeerInputPortList, stBindRelationShipList)
        {
            if (pstInputPort->bBindValid)
                bReceiver = TRUE;
        }
        CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
        bHasBuf = TRUE;
    }
    return bHasBuf && !bReceiver;
}

static MI_S64 _MI_SYS_PASS_CalcBufPending(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_U32 i;

    CamOsTsemDown(&pstDevPass->pstOutputTaskSemlock);
    i = pstDevPass->u8OutputWorkingTaskCnt;
    CamOsTsemUp(&pstDevPass->pstOutputTaskSemlock);
    if (i == 0)
        i = 1;
    return pstDevPass->s64EnqueInterval * i;
}

static void _MI_SYS_PASS_UpdateInterval(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_S64 s64CurTime = _mi_sys_GetBootTimeInNs();

    if (pstDevPass->s64LastEnqueTime)
    {
        if (pstDevPass->s64EnqueInterval)
            pstDevPass->s64EnqueInterval = s64CurTime - pstDevPass->s64LastEnqueTime;
        else
            pstDevPass->s64EnqueInterval = -1;
    }
    pstDevPass->s64LastEnqueTime = s64CurTime;
}

static MI_BOOL _MI_SYS_PASS_TryDequeueInputTaskNoLock(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bForceCheck)
{
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstCurInputTask;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstTmpInputTask;
    MI_SYS_CMDQ_Info_t *pstCmdqInfo = pstRTInfo->pCmdInf;
    mi_sys_TaskStatus_e eTaskStatus;
    mi_sys_TaskStatus_e eTmpStatus;
    MI_U16 u16LastFence = 0xffff;
    MI_BOOL bDidWork = FALSE;

    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
    CamOsTsemDown(&pstDevPass->pstInputTaskSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurInputTask, pstTmpInputTask, &pstDevPass->stInputWorkingTasklist, stListInWorkQueue)
    {
        if (u16LastFence != 0xffff && !pstCurInputTask->bFenceDone && !_MI_SYS_CMDQ_IsFenceGe(pstCurInputTask->u16SWKickOffFence, u16LastFence))
        {
            DBG_WRN(3148, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n", pstRTInfo->au8CommName,
                    pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u8DevId, pstCurInputTask->pstDevPass->u8PassId,
                    pstCurInputTask->pstChnPass->pstDevChn->u16ChannelId, u16LastFence, pstCurInputTask->u16SWKickOffFence);
        }
        u16LastFence = pstCurInputTask->u16SWKickOffFence;

        if (pstCurInputTask->u64EnqueueJiffies == MI_SYS_TASK_NOT_ENQUEUED_JIFFIES || pstCurInputTask->u64LastWarningJiffies == MI_SYS_TASK_NOT_ENQUEUED_JIFFIES)
        {
            if (pstRTInfo->pCmdInf)
                break;
            continue;
        }

        if (!_MI_SYS_PASS_IsInputTaskCMDQDone(pstRTInfo, pstCurInputTask))
        {
            MI_BOOL bNeedCheckInputTaskHang;

            if (CamOsJiffiesDiff(pstCurInputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                DBG_WRN(3176, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask's fence is not finished more than %lldms\n", pstRTInfo->au8CommName,
                        pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u8DevId, pstCurInputTask->pstDevPass->u8PassId,
                        pstCurInputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_PASS_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
            bNeedCheckInputTaskHang = _MI_SYS_PASS_InputTaskMayHang(pstCurInputTask);
            if (!bNeedCheckInputTaskHang && !bForceCheck)
            {
                if (pstRTInfo->pCmdInf)
                    break;
                continue;
            }
            if (CamOsJiffiesDiff(pstCurInputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                DBG_KMSG(3209, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask is not finished more than %lldms\n force check inputtask status!!!!\n", pstRTInfo->au8CommName,
                         pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u8DevId, pstCurInputTask->pstDevPass->u8PassId,
                         pstCurInputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_PASS_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
        }

        eTaskStatus = MI_SYS_PERF_CALL(3222, E_MI_SYS_CHNOPS_CHECK_INPUTTASK, pstCurInputTask->pstChnPass, 2000000,
                         pstDevPass->stPassOpsInfo.CheckInputTaskStatus(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurInputTask->stInputTaskInfo,
                                                                                      CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u64EnqueueJiffies, CamOsGetJiffies())),
                                                                                      pstDevPass->pstModDev->pUsrData));
        MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstCurInputTask->pstChnPass, E_MI_SYS_CHNOPS_CHECK_INPUTTASK, pstCurInputTask->u32InferFrameNumber, &pstCurInputTask->stChnPipeLatency);
        pstCurInputTask->pstChnPass->au32CheckInputTaskCnt[eTaskStatus % 5]++;

        if (eTaskStatus == E_MI_SYS_TASK_RUNING)
        {
            if (CamOsJiffiesDiff(pstCurInputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                if (!pstCurInputTask->bFenceDone)
                {
                    DBG_WRN(3240, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask CheckInputTaskStatus failed more than %llums\n", pstRTInfo->au8CommName,
                            pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u8DevId, pstCurInputTask->pstDevPass->u8PassId,
                            pstCurInputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                }
                if (pstCurInputTask->pKickoffCmdInf && !pstCurInputTask->bFenceDone)
                    _MI_SYS_PASS_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
            if (pstRTInfo->pCmdInf && pstDevPass->u8OutputPortNum)
                break;
            continue;
        }

        if (eTaskStatus == E_MI_SYS_TASK_DROP && _MI_SYS_PASS_IsInputTaskHwringOrRealtimeType(pstCurInputTask))
            pstCurInputTask->pstChnPass->au32CheckInputTaskCnt[5]++;
        if (!pstDevPass->u8OutputPortNum && pstCurInputTask->pKickoffCmdInf && pstCurInputTask->pKickoffCmdInf->bEnableCmdqPts)
            MI_SYS_CMDQ_CalculatePts(pstCurInputTask->pKickoffCmdInf, pstCurInputTask->u16SWKickOffFence, &pstCurInputTask->stInputTaskInfo.u64FencePts, pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);

        CAM_OS_LIST_DEL(&pstCurInputTask->stListInWorkQueue);
        eTmpStatus = MI_SYS_PERF_CALL(3277, E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK, pstCurInputTask->pstChnPass, 2000000,
                         pstDevPass->stPassOpsInfo.DequeueInputTask(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurInputTask->stInputTaskInfo,
                                                                                 pstDevPass->pstModDev->pUsrData));
        if (eTmpStatus != E_MI_SYS_TASK_DONE)
            eTaskStatus = eTmpStatus;
        MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstCurInputTask->pstChnPass, E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK, pstCurInputTask->u32InferFrameNumber, &pstCurInputTask->stChnPipeLatency);
        pstCurInputTask->pstChnPass->au32DeqInputTaskCnt[eTmpStatus]++;
        if (pstCurInputTask->pstDirecBufInfo)
            pstCurInputTask->pstDirecBufInfo->eInputTaskStatus = eTaskStatus;
        if (pstCurInputTask->pstPeerOutputTask)
            pstCurInputTask->pstPeerOutputTask->bPeerInputTaskDone = TRUE;
        if (eTaskStatus == E_MI_SYS_TASK_DONE || eTaskStatus == E_MI_SYS_TASK_DROP)
        {
            MI_SYS_PASS_FinishAndReleaseInputTask(pstCurInputTask, eTaskStatus);
        }
        else
        {
            DBG_INFO(3306, "task is not done\n");
            _MI_SYS_PASS_RewindAndReleaseInputTask(pstCurInputTask);
        }
        bDidWork = TRUE;
    }
    CamOsTsemUp(&pstDevPass->pstInputTaskSemlock);
    pstRTInfo->pCmdInf = pstCmdqInfo;
    return bDidWork;
}

static void _MI_SYS_PASS_CheckSwitchCmdqNolock(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush)
{
    MI_SYS_CMDQ_Info_t *pstCmdqInfo;
    MI_U64 u64BeginJiffies;
    MI_BOOL bFlushInputTask;
    MI_BOOL bFlushOutputTask;

    if (pstDevPass->pstLastCmdQ == pstRTInfo->pCmdInf && !bForceFlush)
        return;

    u64BeginJiffies = CamOsGetJiffies();
    bFlushInputTask = pstRTInfo->bMainWorkerThread;
    bFlushOutputTask = !pstRTInfo->bMainWorkerThread || !pstDevPass->pstAsyncOutputThreadHandle;
    pstCmdqInfo = pstRTInfo->pCmdInf;
    DBG_KMSG(3329, " [thread:%d]  switch CMDQ from %px to %px for dev pass module id[%u] dev id[%u] pass id[%u] bForceFlush[%u]\n", CamOsThreadGetID(), pstDevPass->pstLastCmdQ,
             pstRTInfo->pCmdInf, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId, bForceFlush);
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
    while ((bFlushInputTask == TRUE && !CAM_OS_LIST_EMPTY(&pstDevPass->stInputWorkingTasklist))
           || (bFlushOutputTask && (!CAM_OS_LIST_EMPTY(&pstDevPass->stOutputWorkingTasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->stOutputFinishedTasklist))))
    {
        MI_SYS_PASS_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
        MI_SYS_PASS_FinishOutputTasks(pstRTInfo, pstDevPass, -1);
        CamOsMsSleep(1);
        if (CamOsGetJiffies() - u64BeginJiffies >= CamOsGetHz())
        {
            DBG_ERR(3347, "abnormal (dev pass module id[%u] dev id[%u] pass id[%u]) flush input/output task queue more than 1 second!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            u64BeginJiffies = CamOsGetJiffies();
        }
    }
    pstRTInfo->pCmdInf = pstCmdqInfo;
    MI_SYS_CMDQ_PutCMDQ(pstDevPass->pstLastCmdQ);
    pstDevPass->pstLastCmdQ = MI_SYS_CMDQ_DupCMDQ(pstCmdqInfo);
}

static void _MI_SYS_PASS_CheckTaskStatus(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo)
{
    MI_SYS_CMDQ_Info_t *pstCmdqInfo;

    if (!pstDevPass->pstLastCmdQ)
        return;

    pstCmdqInfo = pstRTInfo->pCmdInf;
    DBG_KMSG(3368, " [thread:%d]  switch CMDQ from %px to %px for dev pass module id[%u] dev id[%u] pass id[%u] \n", CamOsThreadGetID(), pstDevPass->pstLastCmdQ,
             pstRTInfo->pCmdInf, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->stInputWorkingTasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->stOutputWorkingTasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->stOutputFinishedTasklist))
    {
        MI_SYS_PASS_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
        MI_SYS_PASS_FinishOutputTasks(pstRTInfo, pstDevPass, -1);
    }
    pstRTInfo->pCmdInf = pstCmdqInfo;
}

static MI_BOOL _MI_SYS_PASS_AddChnPassToLaterBarrierList(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask, MI_U32 u32InferFrameNumber, MI_SYS_INFERGRAPH_ChnPipeLatency_t *pstChnPipeLatency)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass = pstInputTask->pstChnPass->pstDevPass;
    MI_SYS_IMPL_ChnPass_t *pstChnPass = pstInputTask->pstChnPass;

    if (CAM_OS_LIST_EMPTY(&pstChnPass->stListheadInLaterBarrierList))
    {
        CAM_OS_LIST_ADD_TAIL(&pstChnPass->stListheadInLaterBarrierList, &pstRTInfo->stListOfLaterBarrierChnpass);
    }
    else
    {
        if (!MI_SYS_INFERGRAPH_PosInList(&pstChnPass->stListheadInLaterBarrierList, &pstRTInfo->stListOfLaterBarrierChnpass))
        {
            DBG_ERR(3398, "current RT%px(%s)\n", pstRTInfo, pstRTInfo->au8CommName);
            MI_SYS_BUG(3399);
        }
        MI_SYS_PERF_CALL(3401, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstInputTask->pstChnPass, 2000000,
                         pstDevPass->stPassOpsInfo.BarrierInputTask(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstChnPass->pstLastBarrierInputTaskInfo,
                                                                    pstChnPass->pstLastBarrierOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstChnPass, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstChnPass->u32LastBarrierInferFrameNumber, &pstChnPass->stLastTaskBufLatency);
    }
    pstChnPass->u32LastBarrierInferFrameNumber = u32InferFrameNumber;
    pstChnPass->pstLastBarrierInputTaskInfo = &pstInputTask->stInputTaskInfo;
    pstChnPass->pstLastBarrierOutputTaskInfo = NULL;
    CamOsMemcpy(&pstChnPass->stLastTaskBufLatency, pstChnPipeLatency, sizeof(MI_SYS_INFERGRAPH_ChnPipeLatency_t));
    return TRUE;
}

static void _MI_SYS_PASS_RemoveChnPassFromLaterBarrierList(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass)
{
    if (!MI_SYS_INFERGRAPH_PosInList(&pstChnPass->stListheadInLaterBarrierList, &pstRTInfo->stListOfLaterBarrierChnpass))
    {
        DBG_ERR(3430, "current RT%px(%s)\n", pstRTInfo, pstRTInfo->au8CommName);
        MI_SYS_BUG(3431);
    }
    CAM_OS_LIST_DEL_INIT(&pstChnPass->stListheadInLaterBarrierList);
}

static MI_U16 _MI_SYS_PASS_GetNextSWFence(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo)
{
    if (!pstRTInfo->pCmdInf)
        return 0xffff;
    return _MI_SYS_CMDQ_GetNextSwFence(pstRTInfo->pCmdInf);
}

static mi_sys_TaskStatus_e _MI_SYS_PASS_KickOffInputTask(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 ret, i;
    MI_BOOL bNeedOutputTask = FALSE;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask = NULL;
    mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig;
    MI_U16 u16MaxValidOutputPortNum = 0;
    mi_sys_TaskStatus_e eTaskStatus;
    mi_sys_TaskPrepareRes_e eTaskPrepareRes;

    if (pstDevPass->pstLastCmdQ != pstRTInfo->pCmdInf)
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
        _MI_SYS_PASS_CheckSwitchCmdqNolock(pstDevPass, pstRTInfo, FALSE);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    }

    if (!pstInputTask->pstChnPass->pstDevChn->bChnEnable)
    {
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    pstOutputTaskBufConfig = pstRTInfo->pstOutputTaskBufConfig;
    CamOsMemset(pstOutputTaskBufConfig, 0, sizeof(mi_sys_ChnTaskOutBufConfig_t));
    eTaskPrepareRes = MI_SYS_PERF_CALL(3472, E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK, pstInputTask->pstChnPass, 4000000,
                                       pstDevPass->stPassOpsInfo.OnPreProcessInputTask(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo,
                                                                                       pstOutputTaskBufConfig, pstDevPass->pstModDev->pUsrData));
    MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstInputTask->pstChnPass, E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK, pstInputTask->u32InferFrameNumber, &pstInputTask->stChnPipeLatency);

    if (eTaskPrepareRes == E_MI_SYS_TASK_PREPARE_SUCCESS)
    {
        pstInputTask->pstChnPass->u64LastSuccessPreProcessInputTaskJiffies = CamOsGetJiffies();
    }
    else if (CamOsJiffiesDiff(pstInputTask->pstChnPass->u64LastSuccessPreProcessInputTaskJiffies, CamOsGetJiffies()) >= CamOsGetHz())
    {
        DBG_KMSG(3483, " [thread:%s]  module id[%u] dev id[%u] pass id[%u] [chn%d] failed to preprocessInputTask for more than 1 second!!!!\n", pstRTInfo->au8CommName,
                 pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstInputTask->pstDevPass->u8PassId, pstInputTask->pstChnPass->pstDevChn->u16ChannelId);
        pstInputTask->pstChnPass->u64LastSuccessPreProcessInputTaskJiffies = CamOsGetJiffies();
    }
    pstInputTask->pstChnPass->au32PreTaskCnt[eTaskPrepareRes % 3]++;

    if (eTaskPrepareRes == E_MI_SYS_TASK_PREPARE_BUSY)
    {
        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }
    else if (eTaskPrepareRes == E_MI_SYS_TASK_PREPARE_DROP)
    {
        eTaskStatus = E_MI_SYS_TASK_DROP;
        pstDevPass->u64LastInputbufProcessTick = CamOsGetJiffies();
        CamOsConditionWakeUpAll(&pstDevPass->pstInputBufMonitorWaitqueue);
        goto EXIT;
    }
    else if (eTaskPrepareRes != E_MI_SYS_TASK_PREPARE_SUCCESS)
    {
        MI_SYS_BUG(3511);
    }

    for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
    {
        if (pstOutputTaskBufConfig->bNeedAllocOutputBuf[i] || pstInputTask->pstChnPass->pstOutputPorts[i].bEnableUserFrc)
        {
            bNeedOutputTask = TRUE;
            u16MaxValidOutputPortNum = i + 1;
        }
    }

    if (!bNeedOutputTask)
        goto process_input_task;

    pstOutputTask = CamOsMemCacheAlloc(&gp_miSysOutputtaskinfoCachep);
    if (!pstOutputTask)
    {
        DBG_ERR(3530, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
        goto process_input_task;
    }

    CamOsMemset(pstOutputTask, 0, sizeof(MI_SYS_IMPL_InternalChnOutputTaskInfo_t));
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
    CamOsMemcpy(&pstOutputTask->stChnPipeLatency, &pstInputTask->stChnPipeLatency, sizeof(MI_SYS_INFERGRAPH_ChnPipeLatency_t));
    CamOsMemset(pstOutputTask->stOutputTaskInfo.bPartialDone, 0, sizeof(pstOutputTask->stOutputTaskInfo.bPartialDone));
    MI_SYS_BUG_ON(3551, pstOutputTask->stOutputTaskInfo.u16MaxValidOutputPortNum > pstOutputTask->pstChnPass->u8OutputPortNum);
    CAM_OS_INIT_LIST_HEAD(&pstOutputTask->stListInWorkQueue);

    ret = _MI_SYS_PASS_PrepareOutputTaskBuf(pstInputTask, pstOutputTask, pstOutputTaskBufConfig);
    if (ret != MI_SUCCESS)
    {
        if (CamOsJiffiesDiff(pstOutputTask->pstChnPass->u64LastOutputAllocFailedWarningJiffies, CamOsGetJiffies()) >= CamOsGetHz())
        {
            DBG_INFO(3562, " [thread:%s]  module id[%u] dev id[%u] pass id[%u] [chn%d] outbuf allocation failed more than one second!!!!\n", pstRTInfo->au8CommName,
                     pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstOutputTask->pstDevPass->u8PassId, pstOutputTask->pstChnPass->pstDevChn->u16ChannelId);
            pstOutputTask->pstChnPass->u64LastOutputAllocFailedWarningJiffies = CamOsGetJiffies();
        }
        MI_SYS_PASS_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
        pstOutputTask = NULL;
    }
    pstInputTask->pstChnPass->pstLastBarrierOutputTaskInfo = pstOutputTask ? &pstOutputTask->stOutputTaskInfo : NULL;
    if (!pstOutputTask)
        goto process_input_task;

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
            if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] && pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                CamOsMemcpy(&pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->stFrameData.stFrameIspInfo,
                            &pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->stFrameData.stFrameIspInfo, sizeof(MI_SYS_FrameIspInfo_t));
            }
        }
    }

    if (pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo)
    {
        eTaskPrepareRes = MI_SYS_PERF_CALL(3609, E_MI_SYS_CHNOPS_PREPARE_OUTPUTTASKMETAINFO, pstInputTask->pstChnPass, 4000000,
                                           pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo,
                                                                                                 &pstOutputTask->stOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        pstInputTask->pstChnPass->au32PrepareTaskMetaInfoCnt[eTaskPrepareRes % 3]++;
        if (eTaskPrepareRes != E_MI_SYS_TASK_PREPARE_SUCCESS)
        {
            eTaskStatus = eTaskPrepareRes == E_MI_SYS_TASK_PREPARE_BUSY ? E_MI_SYS_TASK_RETRY_LATER : E_MI_SYS_TASK_DROP;
            DBG_INFO(3626, "OnPrepareOutputTaskMetaInfo() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n, eTaskPrepareRes %d", pstRTInfo->au8CommName,
                     pstInputTask->pstChnPass->pstDevChn->pstModDev->eModuleId, pstInputTask->pstDevPass->pstModDev->u8DevId, pstInputTask->pstDevPass->u8PassId,
                     pstInputTask->pstChnPass->pstDevChn->u16ChannelId, eTaskPrepareRes);
            CamOsConditionWakeUpAll(&pstDevPass->pstInputBufMonitorWaitqueue);
            goto EXIT_DROP_AND_RELEASE_OUTPUT_TASK;
        }
    }
    MI_SYS_INFERGRAPH_KickoffRealTimeOutputTasks(pstRTInfo, pstOutputTask);

process_input_task:
    eTaskStatus = MI_SYS_PERF_CALL(3650, E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, pstInputTask->pstChnPass, 4000000,
                                   pstDevPass->stPassOpsInfo.EnqueueInputTask(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo,
                                                                              pstOutputTask ? &pstOutputTask->stOutputTaskInfo : NULL, pstDevPass->pstModDev->pUsrData));
    pstInputTask->pstChnPass->au32EnqTaskCnt[eTaskStatus % 5]++;
    pstDevPass->u64LastInputbufProcessTick = CamOsGetJiffies();
    if (pstOutputTask && pstOutputTask->pstDirecBufInfo)
        pstOutputTask->pstDirecBufInfo->eOutputTaskStatus = eTaskStatus;

    switch (eTaskStatus)
    {
        case E_MI_SYS_TASK_RETRY_LATER:
        case E_MI_SYS_TASK_DROP:
            DBG_INFO(3669, "EnqueueInputTask() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n", pstRTInfo->au8CommName, pstInputTask->pstChnPass->pstDevChn->pstModDev->eModuleId,
                     pstInputTask->pstDevPass->pstModDev->u8DevId, pstInputTask->pstDevPass->u8PassId, pstInputTask->pstChnPass->pstDevChn->u16ChannelId);
            if (_MI_SYS_PASS_IsOutputTaskHwringOrRealtimeType(pstOutputTask))
                pstInputTask->pstChnPass->au32EnqTaskCnt[5]++;
            if (pstOutputTask)
                goto EXIT_DROP_AND_RELEASE_OUTPUT_TASK;
            goto EXIT;
        case E_MI_SYS_TASK_DONE:
            MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstInputTask->pstChnPass, E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, pstInputTask->u32InferFrameNumber, &pstInputTask->stChnPipeLatency);
            if (pstOutputTask)
            {
                MI_SYS_IMPL_ChnPass_t *pstChnPass = pstOutputTask->pstChnPass;
                MI_U32 u32InferFrameNumber = pstOutputTask->u32InferFrameNumber;
                MI_SYS_INFERGRAPH_ChnPipeLatency_t stChnPipeLatency;

                MI_SYS_INFERGRAPH_KickoffDMABasedLowLatencyOutputTasks(pstRTInfo, pstOutputTask);
                CamOsMemcpy(&stChnPipeLatency, &pstOutputTask->stChnPipeLatency, sizeof(MI_SYS_INFERGRAPH_ChnPipeLatency_t));
                _MI_SYS_PASS_FinishAndReleaseOutputTask(pstRTInfo, pstOutputTask);
                MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstChnPass, E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH, u32InferFrameNumber, &stChnPipeLatency);
            }
            goto EXIT;
        case E_MI_SYS_TASK_RUNING:
            MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstInputTask->pstChnPass, E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, pstInputTask->u32InferFrameNumber, &pstInputTask->stChnPipeLatency);
            break;
        default:
            MI_SYS_BUG(3706);
            break;
    }

    if (pstOutputTask)
    {
        pstOutputTask->pstDevPass = pstDevPass;
        CAM_OS_LIST_ADD_TAIL(&pstOutputTask->stListInWorkQueue, &pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList);
    }

EXIT:
    return eTaskStatus;

EXIT_DROP_AND_RELEASE_OUTPUT_TASK:
    MI_SYS_PASS_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
    goto EXIT;
}

static MI_SYS_IMPL_InternalChnInputTaskInfo_t *_MI_SYS_PASS_BuildChnInputTask(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U16 u16ChannelId, MI_U32 u32InferFrameNumber, MI_BOOL *pbNeedRewindTask)
{
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_U32 index;
    MI_U32 u32DequeueBufCnt = 0;
    MI_U8 u8InputPortNum;
    MI_SYS_IMPL_ModDev_t *pstDev;
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_U64 u64MinPTS = (MI_U64)-1;
    MI_BOOL bPtsDifferent = FALSE;
    struct CamOsListHead_t *pdoInputQueue;

    pstDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON(3745, !pstDev);
    MI_SYS_BUG_ON(3746, pstDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstInputTask = CamOsMemCacheAlloc(&gp_miSysInputtaskinfoCachep);
    if (!pstInputTask)
    {
        DBG_ERR(3751, "%s, run out of memory\n", __FUNCTION__);
        return NULL;
    }
    CamOsMemset(pstInputTask, 0, sizeof(MI_SYS_IMPL_InternalChnInputTaskInfo_t));

    if (pstDevPass->stPassOpsInfo.OnGetPassInputPortNum)
        u8InputPortNum = pstDevPass->stPassOpsInfo.OnGetPassInputPortNum();
    else
        u8InputPortNum = pstDevPass->u8PassId == 0 ? pstDev->u8DevInputPortNum : 1;

    MI_SYS_BUG_ON(3769, u16ChannelId >= pstDev->u16DevChnNum);
    MI_SYS_BUG_ON(3771, pstDevPass->u8PassId >= pstDev->u8DevPassNum);
    pstDevChn = &pstDev->astDevChn[u16ChannelId];
    pstChnPass = &pstDevChn->pastChnPass[pstDevPass->u8PassId];

    pstInputTask->stInputTaskInfo.u16ChnId = u16ChannelId;
    CAM_OS_INIT_LIST_HEAD(&pstInputTask->stListInWorkQueue);
    pstInputTask->u64InputTaskPTS = (MI_U64)-1;
    pstInputTask->pstDevPass = pstDevPass;
    pstInputTask->pstChnPass = pstChnPass;
    pstInputTask->stInputTaskInfo.u8PassId = pstDevPass->u8PassId;
    pstInputTask->stInputTaskInfo.u16ChnId = pstChnPass->pstDevChn->u16ChannelId;
    pstInputTask->bFenceDone = FALSE;
    pstInputTask->u32InferFrameNumber = u32InferFrameNumber;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->stDirectInputQueue))
        pstInputTask->stInputTaskInfo.bDirectInputTask = TRUE;

    for (index = 0; index < u8InputPortNum; index++)
    {
        MI_SYS_IMPL_InputPort_t *pstInputPort = &pstChnPass->pstInputPorts[index];

        if (pstInputTask->stInputTaskInfo.bDirectInputTask)
            pdoInputQueue = &pstInputPort->stDirectInputQueue;
        else
            pdoInputQueue = &pstInputPort->stCurWorkingInputQueue;
        if (CAM_OS_LIST_EMPTY(pdoInputQueue))
            continue;
        pstBufRef = CAM_OS_LIST_ENTRY(pdoInputQueue->pNext, MI_SYS_BUF_Ref_t, stListInPort);
        if (pstBufRef->bufinfo.u32GlobalSequenceNumber == (MI_U32)-1)
        {
            pstBufRef->bufinfo.u32GlobalSequenceNumber = pstDevPass->u32GlobalSequenceNumber;
            pstDevPass->u32GlobalSequenceNumber = (pstDevPass->u32GlobalSequenceNumber + 1) & 0x7fffffff;
        }
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS > s64LEKickoffTimeInNS)
            continue;

        CAM_OS_LIST_DEL_INIT(&pstBufRef->stListInPort);
        CAM_OS_LIST_DEL_INIT(&pstBufRef->stListInPass);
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
        CamOsMemcpy(&pstInputTask->stChnPipeLatency, &pstBufRef->stChnPipeLatency, sizeof(MI_SYS_INFERGRAPH_ChnPipeLatency_t));
        pstInputTask->stInputTaskInfo.s64TaskBufContentTimeStampInNS = pstInputTask->stChnPipeLatency.s64TaskBufContentTimeStampInNS;
        if (pstInputTask->stInputTaskInfo.bDirectInputTask && !pstInputTask->pstDirecBufInfo)
            pstInputTask->pstDirecBufInfo = MI_SYS_PASS_FindDirectBufInfoByAddr(TRUE, index, &pstBufRef->bufinfo);
    }

    if (bPtsDifferent)
    {
        for (index = 0; index < u8InputPortNum; index++)
        {
            MI_SYS_IMPL_InputPort_t *pstInputPort;

            if (!pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index] || pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index]->u64Pts != u64MinPTS)
                continue;
            pstInputPort = &pstChnPass->pstInputPorts[index];
            pstBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index], MI_SYS_BUF_Ref_t, bufinfo);
            pstInputPort->u32DropNonSyncCnt++;
            *pbNeedRewindTask = TRUE;
            DBG_INFO(3874, "ModId %d, DevId %d, PortIndex %d, BufPts: %lld, BufSeqNum %d, BufGlobalSeqNum %d\n", pstDev->eModuleId, pstDev->u8DevId, index, pstBufRef->bufinfo.u64Pts, pstBufRef->bufinfo.u32SequenceNumber,
                     pstBufRef->bufinfo.u32GlobalSequenceNumber);
            MI_SYS_BUF_ReleaseBufref(pstBufRef);
            pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index] = NULL;
        }
    }
    MI_SYS_BUG_ON(3883, u32DequeueBufCnt == 0);
    return pstInputTask;
}

static MI_BOOL _MI_SYS_PASS_KickOffDevPassInputBufs(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota)
{
    MI_BOOL bSuccessfulFlushTask = FALSE;
    MI_BOOL bNeedRewindTask = FALSE;
    unsigned long skipedChnMask[CAM_OS_BITS_TO_LONGS(MI_SYS_MAX_CHN_CNT)];
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTmpTask;
    MI_SYS_BUF_Ref_t *pstFirstBufRef;
    MI_SYS_BUF_Ref_t *pstTempBufRef;
    MI_S64 s64CurBootTimeInNS;
    MI_U16 u16SWKickoffFence = 0;
    MI_BOOL bNeedUpdateKickoffFence = TRUE;
    MI_U16 u16TaskCnt = 0;
    struct CamOsListHead_t *pdoInputQueue;
    mi_sys_TaskStatus_e eTaskStatus;

    s64CurBootTimeInNS = _mi_sys_GetBootTimeInNs();
    _MI_SYS_IMPL_DevChnPassPerf(pstDevPass, E_MI_SYS_DEVOPS_KICKOFF_INTERVAL, s64CurBootTimeInNS - pstDevPass->s64LastKickoffTimeStamp);
    pstDevPass->s64LastKickoffTimeStamp = s64CurBootTimeInNS;
    if (u32TargetChannelId == (MI_U32)-1)
    {
        CamOsMemset(skipedChnMask, 0, sizeof(skipedChnMask));
    }
    else
    {
        MI_SYS_BUG_ON(3924, u32TargetChannelId >= MI_SYS_MAX_CHN_CNT || u32TargetChannelId >= pstDevPass->pstModDev->u16DevChnNum);
        CamOsMemset(skipedChnMask, 0xff, sizeof(skipedChnMask));
        CAM_OS_CLEAR_BIT(u32TargetChannelId, skipedChnMask);
    }

    if (CAM_OS_LIST_EMPTY(&pstDevPass->stCurWorkingInputQueue) && CAM_OS_LIST_EMPTY(&pstDevPass->stDirectInputQueue))
        goto OUT;

    CamOsTsemDown(&pstDevPass->pstInputWorkingQueueSemlock);
    while (1)
    {
        s64CurBootTimeInNS = _mi_sys_GetBootTimeInNs();
        if (u32PendingInputTaskQuota == 0)
        {
            CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
            break;
        }

        pdoInputQueue = CAM_OS_LIST_EMPTY(&pstDevPass->stDirectInputQueue) ? &pstDevPass->stCurWorkingInputQueue : &pstDevPass->stDirectInputQueue;
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, pdoInputQueue, stListInPass)
        {
            if (!CAM_OS_TEST_BIT(pstFirstBufRef->u16ChannelId, skipedChnMask))
                break;
            MI_SYS_BUG_ON(3956, pstFirstBufRef->u16ChannelId >= pstDevPass->pstModDev->u16DevChnNum);
        }
        if (&pstFirstBufRef->stListInPass == pdoInputQueue)
        {
            CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
            break;
        }

        pstInputTask = _MI_SYS_PASS_BuildChnInputTask(pstDevPass, s64CurBootTimeInNS, pstFirstBufRef->u16ChannelId, pstFirstBufRef->u32InferFrameNumber, &bNeedRewindTask);
        CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
        if (!pstInputTask)
            break;
        if (bNeedRewindTask == TRUE)
        {
            _MI_SYS_PASS_RewindAndReleaseInputTask(pstInputTask);
            bSuccessfulFlushTask = TRUE;
            break;
        }

        MI_SYS_INFERGRAPH_UpdateStatTimeInfo(&pstInputTask->pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[0],
                                             (s64CurBootTimeInNS - pstFirstBufRef->uTimeStamp.s64FireTimeStampInNS) / 1000);
        if (bNeedUpdateKickoffFence)
        {
            u16SWKickoffFence = _MI_SYS_PASS_GetNextSWFence(pstRTInfo);
            _MI_SYS_PASS_AddChnPassToLaterBarrierList(pstRTInfo, pstInputTask, pstInputTask->u32InferFrameNumber, &pstInputTask->stChnPipeLatency);
        }
        u16TaskCnt++;
        pstInputTask->u16SWKickOffFence = u16SWKickoffFence;
        pstInputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
        pstInputTask->stInputTaskInfo.u16TaskFence = u16SWKickoffFence;
        pstInputTask->u64EnqueueJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
        pstInputTask->u64LastWarningJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
        if (pstDevPass->stPassOpsInfo.BarrierByPass
            && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
            bNeedUpdateKickoffFence = FALSE;

        if (g_bStrSuspendPreparing && _MI_SYS_PASS_IsInputTaskNormalFrameType(pstInputTask))
        {
            u32PendingInputTaskQuota--;
            eTaskStatus = E_MI_SYS_TASK_DROP;
        }
        else
        {
            eTaskStatus = _MI_SYS_PASS_KickOffInputTask(pstRTInfo, pstDevPass, pstInputTask);
        }
        if (pstInputTask->pstDirecBufInfo)
            pstInputTask->pstDirecBufInfo->eInputTaskStatus = eTaskStatus;

        switch (eTaskStatus)
        {
            case E_MI_SYS_TASK_DONE:
            case E_MI_SYS_TASK_DROP:
                if (u16TaskCnt == 1 || bNeedUpdateKickoffFence)
                {
                    _MI_SYS_PASS_RemoveChnPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
                    bNeedUpdateKickoffFence = TRUE;
                }
                u16TaskCnt--;
                MI_SYS_PASS_FinishAndReleaseInputTask(pstInputTask, eTaskStatus);
                bSuccessfulFlushTask = TRUE;
                break;
            case E_MI_SYS_TASK_RETRY_LATER:
                if (u16TaskCnt == 1 || bNeedUpdateKickoffFence)
                {
                    _MI_SYS_PASS_RemoveChnPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
                    bNeedUpdateKickoffFence = TRUE;
                }
                u16TaskCnt--;
                if (pstDevPass->pstModDev->bDisableQueueTaskWhenRetry)
                    u32PendingInputTaskQuota--;
                CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u16ChnId, skipedChnMask);
                CamOsTsemDown(&pstDevPass->pstLazzyRewindInputtaskSemlock);
                CAM_OS_LIST_ADD_TAIL(&pstInputTask->stListInWorkQueue, &pstDevPass->stLazzyRewindInputtaskList);
                CamOsTsemUp(&pstDevPass->pstLazzyRewindInputtaskSemlock);
                break;
            case E_MI_SYS_TASK_RUNING:
                u32PendingInputTaskQuota--;
                CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u16ChnId, skipedChnMask);
                CamOsTsemDown(&pstDevPass->pstInputTaskSemlock);
                CAM_OS_LIST_ADD_TAIL(&pstInputTask->stListInWorkQueue, &pstDevPass->stInputWorkingTasklist);
                CamOsTsemUp(&pstDevPass->pstInputTaskSemlock);
                bSuccessfulFlushTask = TRUE;
                break;
            default:
                MI_SYS_BUG(4058);
                break;
        }
        CamOsTsemDown(&pstDevPass->pstInputWorkingQueueSemlock);
    }

OUT:
    CamOsTsemDown(&pstDevPass->pstLazzyRewindInputtaskSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstInputTmpTask, &pstDevPass->stLazzyRewindInputtaskList, stListInWorkQueue)
    {
        CAM_OS_LIST_DEL(&pstInputTask->stListInWorkQueue);
        _MI_SYS_PASS_RewindAndReleaseInputTask(pstInputTask);
    }
    CamOsTsemUp(&pstDevPass->pstLazzyRewindInputtaskSemlock);
    return bSuccessfulFlushTask;
}

MI_BOOL MI_SYS_PASS_KickOffSyncInferencedDevPassInputBufs(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    if (pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode)
    {
        if (pstRTInfo->bRenderDelayProcDevPassPhase != TRUE)
        {
            MI_SYS_BUG_ON(4090, pstRTInfo->pstDelayProcDevPass && pstRTInfo->pstDelayProcDevPass != pstDevPass);
            pstRTInfo->pstDelayProcDevPass = pstDevPass;
            return TRUE;
        }
        MI_SYS_BUG_ON(4096, pstRTInfo->pstDelayProcDevPass != pstDevPass);
    }
    return _MI_SYS_PASS_KickOffDevPassInputBufs(pstRTInfo, pstDevPass, u32TargetChannelId, -1);
}

static void _MI_SYS_PASS_RescursivelyKickoffDMABasedSyncInferOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo)
{
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask;
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    while (!CAM_OS_LIST_EMPTY(&pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList))
    {
        pstOutputTask = CAM_OS_LIST_ENTRY(pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList.pNext, MI_SYS_IMPL_InternalChnOutputTaskInfo_t, stListInWorkQueue);
        CAM_OS_LIST_DEL(&pstOutputTask->stListInWorkQueue);
        pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_INFERGRAPH_KickoffDMABasedLowLatencyOutputTasks(pstRTInfo, pstOutputTask);
        CamOsTsemDown(&pstDevPass->pstOutputTaskSemlock);
        CAM_OS_LIST_ADD_TAIL(&pstOutputTask->stListInWorkQueue, &pstDevPass->stOutputWorkingTasklist);
        CamOsTsemUp(&pstDevPass->pstOutputTaskSemlock);
    }
}

static void _MI_SYS_PASS_ProcessDelayTasksnKickOff(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstAsyncOutputTask)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_IMPL_DevPass_t *pstBarrierByPassDevPass = NULL;
    MI_U32 u32BarrierTaskCnt = 0;
    MI_U64 u64CMQEnqueueJiffies;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstBarrierInputTask = NULL;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstCurInputTask;
    MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstTmpInputTask;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_SYS_IMPL_ChnPass_t *pstChnPassTmp;

    MI_SYS_BUG_ON(4133, pstRTInfo->bRenderDelayProcDevPassPhase);
    _MI_SYS_PASS_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);
    if (pstRTInfo->pstDelayProcDevPass)
    {
        pstRTInfo->bRenderDelayProcDevPassPhase = TRUE;
        MI_SYS_PASS_KickOffSyncInferencedDevPassInputBufs(pstRTInfo, pstRTInfo->pstDelayProcDevPass, -1);
        pstRTInfo->pstDelayProcDevPass = NULL;
        pstRTInfo->bRenderDelayProcDevPassPhase = FALSE;
    }
    _MI_SYS_PASS_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnPass, pstChnPassTmp, &pstRTInfo->stListOfLaterBarrierChnpass, stListheadInLaterBarrierList)
    {
        pstDevPass = pstChnPass->pstDevPass;
        MI_SYS_PERF_CALL(4152, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstChnPass, 4000000,
                         pstDevPass->stPassOpsInfo.BarrierInputTask(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstChnPass->pstLastBarrierInputTaskInfo,
                                                                    pstChnPass->pstLastBarrierOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        u32BarrierTaskCnt++;
        pstChnPass->u32BarrierTaskCnt++;
        MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstChnPass, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstChnPass->u32LastBarrierInferFrameNumber,
                                    &pstChnPass->stLastTaskBufLatency);
    }

    if (pstAsyncOutputTask)
    {
        MI_SYS_BUG_ON(4165, pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__ || !pstAsyncOutputTask->pstChnPass->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask);
        MI_SYS_PERF_CALL(4168, E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK, pstAsyncOutputTask->pstChnPass, 4000000,
                         pstAsyncOutputTask->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                              pstAsyncOutputTask->pstDevPass->pstModDev->pUsrData));
        u32BarrierTaskCnt++;
        pstAsyncOutputTask->pstChnPass->u32BarrierTaskCnt++;
        MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstAsyncOutputTask->pstChnPass, E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK, pstAsyncOutputTask->u32InferFrameNumber,
                                    &pstAsyncOutputTask->stChnPipeLatency);
    }

    if (pstRTInfo->pCmdInf && u32BarrierTaskCnt)
        MI_SYS_CMDQ_KickOffCMDQ(pstRTInfo->pCmdInf, pstRTInfo->pCmdInf->bEnableCmdqPts);

    u64CMQEnqueueJiffies = CamOsGetJiffies();
    if (u64CMQEnqueueJiffies == MI_SYS_TASK_NOT_ENQUEUED_JIFFIES)
        u64CMQEnqueueJiffies--;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnPass, pstChnPassTmp, &pstRTInfo->stListOfLaterBarrierChnpass, stListheadInLaterBarrierList)
    {
        pstDevPass = pstChnPass->pstDevPass;
        if (pstChnPass->pstLastBarrierInputTaskInfo)
        {
            MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask = CAM_OS_CONTAINER_OF(pstChnPass->pstLastBarrierInputTaskInfo, MI_SYS_IMPL_InternalChnInputTaskInfo_t, stInputTaskInfo);

            pstInputTask->u64EnqueueJiffies = u64CMQEnqueueJiffies;
            pstInputTask->u64LastWarningJiffies = u64CMQEnqueueJiffies;
            if (pstDevPass->stPassOpsInfo.BarrierByPass
                && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
            {
                pstBarrierInputTask = pstInputTask;
                pstBarrierByPassDevPass = pstDevPass;
            }
        }
        if (pstChnPass->pstLastBarrierOutputTaskInfo)
        {
            MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask = CAM_OS_CONTAINER_OF(pstChnPass->pstLastBarrierOutputTaskInfo, MI_SYS_IMPL_InternalChnOutputTaskInfo_t, stOutputTaskInfo);

            pstOutputTask->u64EnqueueJiffies = u64CMQEnqueueJiffies;
            pstOutputTask->u64LastWarningJiffies = u64CMQEnqueueJiffies;
        }
        CAM_OS_LIST_DEL_INIT(&pstChnPass->stListheadInLaterBarrierList);
    }

    if (pstRTInfo->pCmdInf && pstBarrierInputTask)
    {
        CamOsTsemDown(&pstBarrierByPassDevPass->pstInputTaskSemlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurInputTask, pstTmpInputTask, &pstBarrierByPassDevPass->stInputWorkingTasklist, stListInWorkQueue)
        {
            if (pstCurInputTask->u16SWKickOffFence == pstBarrierInputTask->u16SWKickOffFence)
            {
                pstCurInputTask->u64EnqueueJiffies = u64CMQEnqueueJiffies;
                pstCurInputTask->u64LastWarningJiffies = u64CMQEnqueueJiffies;
            }
        }
        CamOsTsemUp(&pstBarrierByPassDevPass->pstInputTaskSemlock);
    }

    if (pstAsyncOutputTask)
    {
        pstAsyncOutputTask->u64EnqueueJiffies = u64CMQEnqueueJiffies;
        pstAsyncOutputTask->u64LastWarningJiffies = u64CMQEnqueueJiffies;
    }
}

MI_S32 MI_SYS_PASS_EnqueueBufToInputPort(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_BUF_Ref_t *pstBufRef, MI_SYS_IMPL_InputPort_t *pstCurInputPort, MI_SYS_IMPL_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject)
{
    MI_S32 s32NewBufNum, i;
    MI_SYS_BUF_Ref_t *pstNewBufRef[20] = {NULL};
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr = {0};
    MI_U32 u32FrameIntervalUs;
    MI_U64 u64NewPts;

    MI_SYS_BUG_ON(4257, !pstCurInputPort);
    MI_SYS_BUG_ON(4258, pstPearOutputPort && pstCurInputPort->pstBindPeerOutputPort != pstPearOutputPort);
    if (bFromUsrInject)
        MI_SYS_BUG_ON(4262, pstPearOutputPort || pstRTInfo);
    else
        MI_SYS_BUG_ON(4266, !pstPearOutputPort || !pstRTInfo);

    CamOsTsemDown(&pstCurInputPort->pstPortSateSemlock);
    if (!MI_SYS_PASS_IsInputPortEnabled(pstCurInputPort))
    {
        CamOsTsemUp(&pstCurInputPort->pstPortSateSemlock);
        return MI_SUCCESS;
    }
    if (pstCurInputPort->bEnableUserPicture && pstCurInputPort->pstBindPeerOutputPort && !bFromUsrInject)
    {
        CamOsTsemUp(&pstCurInputPort->pstPortSateSemlock);
        return MI_SUCCESS;
    }

    if (MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(pstCurInputPort) >= 20)
    {
        DBG_WRN(4285, "[mod:%d,dev:%d,chn:%d]Much more working input task[%d], MaxTaskNum:%d.\n", pstCurInputPort->pstDevPass->pstModDev->eModuleId,
                pstCurInputPort->pstDevPass->pstModDev->u8DevId, pstCurInputPort->pstChnPass->pstDevChn->u16ChannelId, MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(pstCurInputPort), 20);
        CamOsTsemUp(&pstCurInputPort->pstPortSateSemlock);
        return MI_SUCCESS;
    }

    MI_SYS_FRC_CalcInputPortFrameRate(pstCurInputPort, E_MI_SYS_FRC_APPLY);
    s32NewBufNum = MI_SYS_FRC_RcAcceptBufDispatch(pstCurInputPort);
    if (s32NewBufNum == 0)
    {
        MI_SYS_FRC_StepRcBufDispatch(pstCurInputPort);
        CamOsTsemUp(&pstCurInputPort->pstPortSateSemlock);
        return MI_SUCCESS;
    }
    if (s32NewBufNum > 20)
    {
        DBG_WRN(4308, "s32NewBufNum(%d) is larger than maxNum(%d)\n", s32NewBufNum, 20);
        s32NewBufNum = 20;
    }

    if (pstCurInputPort->bEnablePattern)
    {
        if (!pstCurInputPort->pstPatternBufRef)
        {
            pstCurInputPort->pstPatternBufRef =
                MI_SYS_BUF_DupBufref(pstBufRef, MI_SYS_PASS_InputPortOnPipeInBufRefRelFunc, pstCurInputPort, pstCurInputPort->pstChnPass->pstDevChn->u16ChannelId);
            if (pstCurInputPort->pstPatternBufRef)
                CamOsAtomicIncReturn(&pstCurInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt);
        }
        else
        {
            pstBufRef = pstCurInputPort->pstPatternBufRef;
        }
    }
    else if (pstCurInputPort->pstPatternBufRef)
    {
        MI_SYS_BUF_ReleaseBufref(pstCurInputPort->pstPatternBufRef);
        pstCurInputPort->pstPatternBufRef = NULL;
    }

    pstDevPass = pstCurInputPort->pstDevPass;
    CamOsMemcpy(&stFrcAttr, &pstCurInputPort->stFrcAttr, sizeof(MI_SYS_ChnPortFrcAttr_t));
    u32FrameIntervalUs = stFrcAttr.u32DstFrameRate ? 1000000 / stFrcAttr.u32DstFrameRate : 0;
    for (i = 0; i < s32NewBufNum; i++)
    {
        u64NewPts = pstBufRef->bufinfo.u64Pts + i * u32FrameIntervalUs;
        if (u64NewPts <= pstCurInputPort->u64LastEnqueuePts && stFrcAttr.eStrategy == E_MI_SYS_FRC_STRATEGY_BY_DUP)
            continue;

        pstNewBufRef[i] = MI_SYS_BUF_DupBufref(pstBufRef, bFromUsrInject ? MI_SYS_PASS_InputPortOnUserInjectBufRefRelFunc : MI_SYS_PASS_InputPortOnPipeInBufRefRelFunc,
                                               pstCurInputPort, pstCurInputPort->pstChnPass->pstDevChn->u16ChannelId);
        if (!pstNewBufRef[i])
            break;

        if (pstCurInputPort->u64LastEnqueuePts == 0)
        {
            pstCurInputPort->u64LastEnqueuePts = pstNewBufRef[i]->bufinfo.u64Pts;
        }
        else if (stFrcAttr.eStrategy == E_MI_SYS_FRC_STRATEGY_BY_DUP)
        {
            pstNewBufRef[i]->bufinfo.u64Pts = pstCurInputPort->u64LastEnqueuePts + u32FrameIntervalUs;
            pstCurInputPort->u64LastEnqueuePts = pstNewBufRef[i]->bufinfo.u64Pts;
        }
        MI_SYS_FRC_CalcInputPortFrameRate(pstCurInputPort, E_MI_SYS_FRC_OBTAIN);
        if (bFromUsrInject)
        {
            pstNewBufRef[i]->u32EnqueueInferPulseIndex = -1;
            CamOsAtomicIncReturn(&pstCurInputPort->stAtomUsrInputPortBufQueueInjectBufCnt);
        }
        else
        {
            pstNewBufRef[i]->u32EnqueueInferPulseIndex = pstDevPass->stInferDAGInfo.bFinalRenderRootFlag ? -1 : pstRTInfo->u32InferPulseIndex;
            CamOsAtomicIncReturn(&pstCurInputPort->stAtomUsrInputPortBufQueuePipeInBufCnt);
        }
    }
    MI_SYS_FRC_StepRcBufDispatch(pstCurInputPort);
    CamOsTsemUp(&pstCurInputPort->pstPortSateSemlock);

    for (i = 0; i < s32NewBufNum; i++)
    {
        if (pstNewBufRef[i])
            _MI_SYS_PASS_ApplyEnqueueBufToCurWorkingQueue(pstRTInfo, pstDevPass, TRUE, pstNewBufRef[i]);
    }

    if (!pstDevPass->stPassOpsInfo.WakeUpBySelf || !pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData)
        || pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
        CamOsConditionWakeUpAll(&gp_pstFreezeWaitqueue);
    }
    return MI_SUCCESS;
}

static void _MI_SYS_PASS_ApplyEnqueueBufToCurWorkingQueue(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier, MI_SYS_BUF_Ref_t *pstTempBufRef)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort = (MI_SYS_IMPL_InputPort_t *)pstTempBufRef->pCBData;

    MI_SYS_BUG_ON(4425, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstDevPass->pstInputWorkingQueueSemlock);
    pstTempBufRef->uTimeStamp.s64FireTimeStampInNS = _mi_sys_GetBootTimeInNs();
    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING
        && pstInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->eModuleId == pstInputPort->pstDevPass->pstModDev->eModuleId
        && pstInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->u8DevId == pstInputPort->pstDevPass->pstModDev->u8DevId
        && !CAM_OS_LIST_EMPTY(&pstDevPass->stCurWorkingInputQueue))
    {
        pstTempBufRef->uTimeStamp.s64FireTimeStampInNS =
            CAM_OS_LIST_ENTRY(pstDevPass->stCurWorkingInputQueue.pNext, MI_SYS_BUF_Ref_t, stListInPass)->uTimeStamp.s64FireTimeStampInNS - 1;
        CAM_OS_LIST_ADD(&pstTempBufRef->stListInPass, &pstDevPass->stCurWorkingInputQueue);
        CAM_OS_LIST_ADD(&pstTempBufRef->stListInPort, &pstInputPort->stCurWorkingInputQueue);
        pstDevPass->bNewEvent = TRUE;
    }
    else
    {
        _MI_SYS_PASS_AddToListTail(pstTempBufRef, &pstDevPass->stCurWorkingInputQueue, offsetof(MI_SYS_BUF_Ref_t, stListInPass), FALSE);
        _MI_SYS_PASS_AddToListTail(pstTempBufRef, &pstInputPort->stCurWorkingInputQueue, offsetof(MI_SYS_BUF_Ref_t, stListInPort), TRUE);
    }
    if (pstTempBufRef->onRelCB == MI_SYS_PASS_InputPortOnPipeInBufRefRelFunc)
        MI_SYS_PASS_DupBufrefIntoBindInQueue(pstInputPort, pstTempBufRef);
    else if (pstTempBufRef->onRelCB == MI_SYS_PASS_InputPortOnUserInjectBufRefRelFunc)
        MI_SYS_PASS_DupBufrefIntoInjectQueue(pstInputPort, pstTempBufRef);
    CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
    pstDevPass->u32CurWorkingSequenceNumber++;
    _MI_SYS_IMPL_DevChnPassPerf(pstDevPass, E_MI_SYS_DEVOPS_NEXTQUEUE_PENDING_DELAY, _mi_sys_GetBootTimeInNs() - pstDevPass->s64LastKickoffTimeStamp);
}

static MI_BOOL _MI_SYS_PASS_IsChnOuputPortUsed(MI_SYS_IMPL_ChnPass_t *pstChnPass)
{
    int i;

    MI_SYS_BUG_ON(4494, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    if (CamOsAtomicRead(&pstChnPass->stAtomDoDirectCnt) > 0)
        return TRUE;

    for (i = 0; i < pstChnPass->u8OutputPortNum; i++)
    {
        MI_SYS_IMPL_OutputPort_t *pstOutputPort = &pstChnPass->pstOutputPorts[i];

        if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) || pstOutputPort->u8UsrFifoCount)
            return TRUE;
    }
    return FALSE;
}

MI_BOOL MI_SYS_PASS_TryProcessAsyncOutputTask(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_S32 ret, i;
    MI_SYS_IMPL_ModDev_t *pstModDev = pstDevPass->pstModDev;
    MI_U8 u8PassId = pstDevPass->u8PassId;
    MI_U16 u16MaxValidOutputPortNum;
    mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstAsyncOutputTask = NULL;
    mi_sys_TaskStatus_e eTaskStatus;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    mi_sys_TaskPrepareRes_e eTaskPrepareRes;
    MI_BOOL bDidSomeProgress = FALSE;
    MI_BOOL bQueueFull = FALSE;
    MI_BOOL bPollingSuccess = TRUE;
    MI_U32 u32TargetChn = 0;
    MI_U8 u8LoopCnt;
    MI_S64 s64TaskBufContentPendingInNS;
    MI_U8 u8NextChnId = pstDevPass->u8NextPollingChnId;

    MI_SYS_BUG_ON(4569, !pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig);
    MI_SYS_BUG_ON(4570, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_PASS_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->stOutputFinishedTasklist))
        MI_SYS_PASS_FinishOutputTasks(pstRTInfo, pstDevPass, -1);

    if (g_bStrSuspendPreparing == TRUE)
    {
        bDidSomeProgress = MI_SYS_PM_StrTryToFreeze(pstRTInfo, pstDevPass);
        goto EXIT;
    }

    if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0 && pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count == pstDevPass->u8OutputWorkingTaskCnt)
        return FALSE;

    pstOutputTaskBufConfig = pstRTInfo->pstOutputTaskBufConfig;
    for (u8LoopCnt = 0, u32TargetChn = u8NextChnId; u8LoopCnt < pstModDev->u16DevChnNum; u8LoopCnt++, u32TargetChn = (u32TargetChn + 1) % pstModDev->u16DevChnNum)
    {
        if (!pstModDev->astDevChn[u32TargetChn].bChnEnable)
            continue;

        if (bPollingSuccess)
            CamOsMemset(pstOutputTaskBufConfig, 0, sizeof(mi_sys_ChnTaskOutBufConfig_t));
        pstOutputTaskBufConfig->u16ChnId = u32TargetChn;
        ret = MI_SYS_PERF_CALL(4623, E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK, (&pstModDev->astDevChn[pstOutputTaskBufConfig->u16ChnId].pastChnPass[u8PassId]), 2000000,
                               pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstOutputTaskBufConfig, 1,
                                                                                        pstDevPass->pstModDev->pUsrData));
        if (ret != MI_SUCCESS)
        {
            pstModDev->astDevChn[pstOutputTaskBufConfig->u16ChnId].pastChnPass[u8PassId].au32PreTaskCnt[1]++;
            bPollingSuccess = FALSE;
            eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto UNLOCK_INFER_GRAPH_RET;
        }

        pstModDev->astDevChn[pstOutputTaskBufConfig->u16ChnId].pastChnPass[u8PassId].au32PreTaskCnt[0]++;
        bPollingSuccess = TRUE;
        u16MaxValidOutputPortNum = 0;
        pstChnPass = &pstModDev->astDevChn[pstOutputTaskBufConfig->u16ChnId].pastChnPass[u8PassId];
        for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
        {
            if (pstOutputTaskBufConfig->bNeedAllocOutputBuf[i] || pstChnPass->pstOutputPorts[i].bEnableUserFrc)
            {
                pstOutputTaskBufConfig->astOutputPortPerfBufConfig[i].u64TargetPts = (MI_U64)-1;
                u16MaxValidOutputPortNum = i + 1;
            }
        }
        MI_SYS_BUG_ON(4644, u16MaxValidOutputPortNum == 0);
        MI_SYS_BUG_ON(4646, pstOutputTaskBufConfig->u16ChnId >= pstModDev->u16DevChnNum);
        if (!_MI_SYS_PASS_IsChnOuputPortUsed(pstChnPass))
        {
            eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto UNLOCK_INFER_GRAPH_RET;
        }

        pstAsyncOutputTask = CamOsMemCacheAlloc(&gp_miSysOutputtaskinfoCachep);
        if (!pstAsyncOutputTask)
        {
            DBG_ERR(4655, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
            eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto UNLOCK_INFER_GRAPH_RET;
        }
        CamOsMemset(pstAsyncOutputTask, 0, sizeof(MI_SYS_IMPL_InternalChnOutputTaskInfo_t));
        pstAsyncOutputTask->pstDevPass = pstDevPass;
        pstAsyncOutputTask->pstChnPass = pstChnPass;
        pstAsyncOutputTask->stOutputTaskInfo.u8PassId = pstDevPass->u8PassId;
        pstAsyncOutputTask->stOutputTaskInfo.u16ChnId = pstOutputTaskBufConfig->u16ChnId;
        pstAsyncOutputTask->stOutputTaskInfo.u16MaxValidOutputPortNum = u16MaxValidOutputPortNum;
        pstAsyncOutputTask->u32InferFrameNumber = pstRTInfo->u32AsyncOutputAccumFrameNumber;
        s64TaskBufContentPendingInNS = _MI_SYS_PASS_CalcBufPending(pstDevPass);
        pstAsyncOutputTask->stChnPipeLatency.s64TaskBufContentTimeStampInNS = _mi_sys_GetBootTimeInNs() + s64TaskBufContentPendingInNS;
        pstAsyncOutputTask->stChnPipeLatency.bStartRecording = s64TaskBufContentPendingInNS > 0;
        MI_SYS_BUG_ON(4671, pstAsyncOutputTask->stOutputTaskInfo.u16MaxValidOutputPortNum > pstAsyncOutputTask->pstChnPass->u8OutputPortNum);
        CAM_OS_INIT_LIST_HEAD(&pstAsyncOutputTask->stListInWorkQueue);
        MI_SYS_BUG_ON(4676, !pstAsyncOutputTask->pstChnPass || pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        MI_SYS_BUG_ON(4678, !pstAsyncOutputTask->pstChnPass->pstDevChn || pstAsyncOutputTask->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
        MI_SYS_BUG_ON(4680, !pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev || pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

        ret = _MI_SYS_PASS_PrepareOutputTaskBuf(NULL, pstAsyncOutputTask, pstOutputTaskBufConfig);
        if (ret == MI_SUCCESS)
        {
            MI_U16 u16SWKickoffFence;

            pstRTInfo->u32InferPulseIndex += 2;
            if (pstRTInfo->u32InferPulseIndex == 0)
                pstRTInfo->u32InferPulseIndex = -1;
            pstRTInfo->u32InferSequenceNumber = 0;
            u16SWKickoffFence = _MI_SYS_PASS_GetNextSWFence(pstRTInfo);
            pstAsyncOutputTask->stOutputTaskInfo.u16TaskFence = u16SWKickoffFence;

            if (pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo)
            {
                eTaskPrepareRes = pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                             pstDevPass->pstModDev->pUsrData);
                if (eTaskPrepareRes == E_MI_SYS_TASK_PREPARE_DROP)
                {
                    DBG_INFO(4700, "OnPrepareAsyncOutputTaskMetaInfo() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n", pstRTInfo->au8CommName,
                             pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->eModuleId, pstAsyncOutputTask->pstDevPass->pstModDev->u8DevId, pstAsyncOutputTask->pstDevPass->u8PassId,
                             pstAsyncOutputTask->pstChnPass->pstDevChn->u16ChannelId);
                    MI_SYS_PASS_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                    pstAsyncOutputTask = NULL;
                    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                    goto UNLOCK_INFER_GRAPH_RET;
                }
            }
            MI_SYS_INFERGRAPH_KickoffRealTimeOutputTasks(pstRTInfo, pstAsyncOutputTask);
            pstAsyncOutputTask->u16SWKickOffFence = u16SWKickoffFence;
            pstAsyncOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
            pstAsyncOutputTask->u64EnqueueJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
            pstAsyncOutputTask->u64LastWarningJiffies = MI_SYS_TASK_NOT_ENQUEUED_JIFFIES;
            if (pstDevPass->bAsyncOutRealtime)
                pstAsyncOutputTask->stChnPipeLatency.s64TaskBufContentTimeStampInNS -= pstDevPass->s64EnqueInterval;

            eTaskStatus = MI_SYS_PERF_CALL(4735, E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK, pstAsyncOutputTask->pstChnPass, 4000000,
                                           pstDevPass->stPassOpsInfo.EnqueueAsyncOutputTask(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                            pstDevPass->pstModDev->pUsrData));
            pstAsyncOutputTask->pstChnPass->au32EnqTaskCnt[eTaskStatus]++;
            MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstAsyncOutputTask->pstChnPass, E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK, pstAsyncOutputTask->u32InferFrameNumber,
                                        &pstAsyncOutputTask->stChnPipeLatency);

            if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER || eTaskStatus == E_MI_SYS_TASK_DROP)
            {
                for (i = 0; i < pstChnPass->u8OutputPortNum; i++)
                {
                    if (pstAsyncOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[i])
                    {
                        _MI_SYS_PASS_UpdateInterval(pstDevPass);
                        break;
                    }
                }
                if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER)
                {
                    for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
                    {
                        if (pstAsyncOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
                            MI_SYS_FRC_RevertOutputPortFrameRate(&pstAsyncOutputTask->pstChnPass->pstOutputPorts[i], E_MI_SYS_FRC_OBTAIN);
                    }
                }
                DBG_INFO(4769, "EnqueueAsyncOutputTask() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n", pstRTInfo->au8CommName,
                         pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->eModuleId, pstAsyncOutputTask->pstDevPass->pstModDev->u8DevId, pstAsyncOutputTask->pstDevPass->u8PassId,
                         pstAsyncOutputTask->pstChnPass->pstDevChn->u16ChannelId);
                MI_SYS_PASS_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                pstAsyncOutputTask = NULL;
            }
            else
            {
                MI_SYS_INFERGRAPH_KickoffDMABasedLowLatencyOutputTasks(pstRTInfo, pstAsyncOutputTask);
                pstRTInfo->u32AsyncOutputAccumFrameNumber++;
                if (eTaskStatus == E_MI_SYS_TASK_DONE)
                {
                    MI_SYS_IMPL_ChnPass_t *pstTaskChnPass = pstAsyncOutputTask->pstChnPass;
                    MI_U32 u32InferFrameNumber = pstAsyncOutputTask->u32InferFrameNumber;
                    MI_SYS_INFERGRAPH_ChnPipeLatency_t stChnPipeLatency;

                    CamOsMemcpy(&stChnPipeLatency, &pstAsyncOutputTask->stChnPipeLatency, sizeof(MI_SYS_INFERGRAPH_ChnPipeLatency_t));
                    _MI_SYS_PASS_FinishAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                    MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstTaskChnPass, E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH, u32InferFrameNumber, &stChnPipeLatency);
                    pstAsyncOutputTask = NULL;
                }
                else if (eTaskStatus == E_MI_SYS_TASK_RUNING)
                {
                    _MI_SYS_PASS_UpdateInterval(pstDevPass);
                }
            }
        }
        else
        {
            CamOsMemCacheFree(&gp_miSysOutputtaskinfoCachep, pstAsyncOutputTask);
            DBG_INFO(4800, "_MI_SYS_PASS_PrepareOutputTaskBuf() Faild in[%d]\n", CamOsThreadGetID());
            pstAsyncOutputTask = NULL;
            eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        }

    UNLOCK_INFER_GRAPH_RET:
        if (pstAsyncOutputTask)
        {
            _MI_SYS_PASS_ProcessDelayTasksnKickOff(pstRTInfo, pstAsyncOutputTask);
            if (eTaskStatus == E_MI_SYS_TASK_RUNING)
            {
                CamOsTsemDown(&pstDevPass->pstOutputTaskSemlock);
                pstDevPass->u8OutputWorkingTaskCnt++;
                CAM_OS_LIST_ADD_TAIL(&pstAsyncOutputTask->stListInWorkQueue, &pstDevPass->stOutputWorkingTasklist);
                CamOsTsemUp(&pstDevPass->pstOutputTaskSemlock);
                pstAsyncOutputTask = NULL;
                bDidSomeProgress = TRUE;
                if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0
                    && pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count == pstDevPass->u8OutputWorkingTaskCnt)
                {
                    bQueueFull = TRUE;
                    goto EXIT;
                }
            }
        }
    }

EXIT:
    if (!bDidSomeProgress)
        return FALSE;
    pstDevPass->u8NextPollingChnId = (u32TargetChn + 1) % pstModDev->u16DevChnNum;
    return !bQueueFull;
}

static void _MI_SYS_PASS_WorkerThreadTimeoutMonitor(void *data)
{
    MI_SYS_PASS_TimerMonitorInfo_t *pstTimerInfo = (MI_SYS_PASS_TimerMonitorInfo_t *)data;

    DBG_WRN(4845, "mod%u dev%u pass%u infer timeout for 10 seconds\n", pstTimerInfo->pstDevPass->pstModDev->eModuleId, pstTimerInfo->pstDevPass->pstModDev->u8DevId,
            pstTimerInfo->pstDevPass->u8PassId);
    if (g_stMiSysModRefDbgParam.bEnablePrintBacktrace)
    {
        CamOsSpinLock(&gp_miSysWokerThreadSpinLock);
        MI_SYS_ShowAllTask();
        CamOsSpinUnlock(&gp_miSysWokerThreadSpinLock);
        CamOsTimerModify(pstTimerInfo->pCurTimer, 12000);
    }
    else
    {
        CamOsTimerModify(pstTimerInfo->pCurTimer, 2000);
    }
}

void *MI_SYS_PASS_InternalAsyncOutputWorkerThread(void *pstDevParam)
{
    MI_SYS_IMPL_DevPassRTInfo_t stRTInfo;
    MI_SYS_IMPL_DevPass_t *pstDevPass = (MI_SYS_IMPL_DevPass_t *)pstDevParam;
    MI_SYS_IMPL_ModDev_t *pstModDev = pstDevPass->pstModDev;
    MI_U8 u8PassId;
    MI_S64 s64CurTimeInNS;
    MI_U64 u64LastWRNJiffiess;
    CamOsTimer_t monitorTimer;
    MI_SYS_PASS_TimerMonitorInfo_t timerInfo;

    u64LastWRNJiffiess = CamOsGetJiffies();
    u8PassId = pstDevPass - pstModDev->pstDevPasses;
    MI_SYS_BUG_ON(4878, u8PassId >= pstModDev->u8DevPassNum);
    MI_SYS_INIT_RTINFO(&stRTInfo);
    CamOsThreadGetName(NULL, stRTInfo.au8CommName, sizeof(stRTInfo.au8CommName) - 1);
    stRTInfo.pstOutputTaskBufConfig = CamOsMemAlloc(sizeof(mi_sys_ChnTaskOutBufConfig_t));
    if (!stRTInfo.pstOutputTaskBufConfig)
    {
        DBG_ERR(4885, "[thread:%s] mod[%u] dev[%u] pass[%u] alloc OutputTaskBufConfig failed !!!\n", stRTInfo.au8CommName, pstModDev->eModuleId, pstModDev->u8DevId, u8PassId);
        return NULL;
    }
    CamOsMemset(stRTInfo.pstOutputTaskBufConfig, 0, sizeof(mi_sys_ChnTaskOutBufConfig_t));
    pstDevPass->eThreadStatus = E_MI_SYS_THREAD_RUNNING;
    CamOsTimerInit(&monitorTimer);
    timerInfo.pTask = NULL;
    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pstDevPass = pstDevPass;
    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, _MI_SYS_PASS_WorkerThreadTimeoutMonitor);

    while (pstDevPass->eThreadStatus != E_MI_SYS_THREAD_EXITING)
    {
        MI_U32 u32ISRCnt = pstDevPass->u32ISRCnt;

        CamOsTimerModify(&monitorTimer, 10000);
        pstDevPass->bNewEvent = FALSE;
        MI_SYS_BUG_ON(4912, !pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig || !pstDevPass->u8InputPortNum);
        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.pstDelayProcDevPass = NULL;
        stRTInfo.bMainWorkerThread = FALSE;
        if (MI_SYS_PASS_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass))
            continue;
        CamOsConditionTimedWait(&pstDevPass->pstOutputThreadWaitqueue,
                                pstDevPass->bInternalInputDequeueEvent || pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewEvent == TRUE,
                                pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
        pstDevPass->bInternalInputDequeueEvent = FALSE;
        if (CamOsJiffiesDiff(u64LastWRNJiffiess, CamOsGetJiffies()) >= 5 * CamOsGetHz())
        {
            u64LastWRNJiffiess = CamOsGetJiffies();
            s64CurTimeInNS = _mi_sys_GetBootTimeInNs();
            if (s64CurTimeInNS - pstDevPass->s64lastAsyncWakeupEventNs >= 5000000000LL)
                DBG_INFO(4938, "[%s]ROOT module%d pass %d no wakeup event for more than 5 seconds!\n", stRTInfo.au8CommName, pstDevPass->pstModDev->eModuleId, u8PassId);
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
    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    _MI_SYS_PASS_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    CamOsMemRelease(stRTInfo.pstOutputTaskBufConfig);
    return NULL;
}

static MI_BOOL _MI_SYS_PASS_MainWorkerThreadHasJobs(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL *pbBufTaskPending, MI_U32 lastISRCnt)
{
    *pbBufTaskPending = TRUE;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->stCurWorkingInputQueue) || !CAM_OS_LIST_EMPTY(&pstDevPass->stInputWorkingTasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->stOutputWorkingTasklist)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->stOutputFinishedTasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->stDirectInputQueue) || pstDevPass->bNeedSyncDevConfig || pstDevPass->bWaitCmdqDone
        || pstDevPass->bDelayReset)
        return TRUE;
    *pbBufTaskPending = FALSE;
    return FALSE;
}

MI_BOOL MI_SYS_PASS_SelfThreadDrive(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    return pstDevPass->stInferDAGInfo.bFinalRenderRootFlag || pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive;
}

MI_S32 MI_SYS_PASS_SyncDevConfig(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_CMDQ_Info_t *pstCmdqInfo)
{
    MI_BOOL bNeedKickCmdq;

    CamOsTsemDown(&pstDevPass->pstSyncDevSemlock);
    if (pstDevPass->bNeedSyncDevConfig && pstDevPass->stPassOpsInfo.OnSyncDevConfig)
    {
        bNeedKickCmdq = FALSE;
        if (pstDevPass->stPassOpsInfo.OnSyncDevConfig(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstCmdqInfo), &bNeedKickCmdq, pstDevPass->pstModDev->pUsrData) == MI_SUCCESS && pstCmdqInfo && bNeedKickCmdq)
        {
            MI_SYS_CMDQ_KickOffCMDQ(pstCmdqInfo, FALSE);
            pstDevPass->u16CmdqIntLastKickoffFence = pstCmdqInfo->u16LastKickOffFence;
        }
        pstDevPass->bNeedSyncDevConfig = FALSE;
    }
    if (pstDevPass->bWaitCmdqDone && (!pstCmdqInfo || MI_SYS_CMDQ_IsSWFenceDone(pstCmdqInfo, pstDevPass->u16CmdqIntLastKickoffFence)))
    {
        pstDevPass->bWaitCmdqDone = FALSE;
        CamOsTsemUp(&pstDevPass->pstSyncDevSemlock);
        CamOsConditionWakeUpAll(&pstDevPass->pstDevConfigSyncWaitqueue);
        return MI_SUCCESS;
    }
    CamOsTsemUp(&pstDevPass->pstSyncDevSemlock);
    return MI_SUCCESS;
}

static void _MI_SYS_PASS_SetCmdqIntfIfNeeded(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    if (!pstRTInfo->pCmdInf && !_MI_SYS_IMPL_RejectCmdq(pstDevPass))
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
        pstRTInfo->pCmdInf = MI_SYS_CMDQ_GetCMDQ(pstDevPass);
        if (pstRTInfo->pCmdInf)
        {
            if (pstDevPass->stPassOpsInfo.BarrierByPass
                && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
                pstRTInfo->pCmdInf->bEnableCmdqPts = FALSE;
            else
                pstRTInfo->pCmdInf->bEnableCmdqPts = TRUE;
            MI_SYS_PASS_PRINT_CMDQ(DBG_KMSG, 5026, pstDevPass, pstRTInfo);
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    }
    if (pstDevPass->pstLastCmdQ != pstRTInfo->pCmdInf)
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
        _MI_SYS_PASS_CheckSwitchCmdqNolock(pstDevPass, pstRTInfo, TRUE);
        MI_SYS_CMDQ_PutCMDQ(pstDevPass->pstLastCmdQ);
        pstDevPass->pstLastCmdQ = MI_SYS_CMDQ_DupCMDQ(pstRTInfo->pCmdInf);
        MI_SYS_PASS_PRINT_CMDQ(DBG_KMSG, 5039, pstDevPass, pstRTInfo);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    }
}

void MI_SYS_PASS_NotifyWakeupForceCheck(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;
    MI_SYS_IMPL_DevPass_t *pstDevPass = &pstModDev->pstDevPasses[u8PassId];

    MI_SYS_BUG_ON(5853, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5854, u8PassId >= pstModDev->u8DevPassNum);
    pstDevPass->bForceCheck = TRUE;
    MI_SYS_PASS_NotifyWakeupISREvent(miSysDrvHandle, u8PassId, s16ChnId, TRUE);
}

static MI_BOOL _MI_SYS_PASS_IsConcurrentTasksExceedMaxCnt(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = pstDevPass->pstModDev;
    MI_U8 u8PassId = pstDevPass->u8PassId;
    struct CamOsListHead_t *pos;
    MI_U32 u32PendingInputTaskCnt = 0;
    MI_U32 u32MaxConcurrentInputTaskCnt;

    CamOsTsemDown(&pstDevPass->pstInputTaskSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstDevPass->stInputWorkingTasklist)
    {
        u32PendingInputTaskCnt++;
    }
    CamOsTsemUp(&pstDevPass->pstInputTaskSemlock);

    if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0)
    {
        u32MaxConcurrentInputTaskCnt = pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count;
        if (u32MaxConcurrentInputTaskCnt > pstModDev->u16DevChnNum * 4)
        {
            DBG_WRN(5069, "module mod%d pass%d has only %d devchns but required %d concurrent tasks, force it to be %d!\n", pstDevPass->pstModDev->eModuleId, u8PassId,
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

void *MI_SYS_PASS_InternalMainWorkerThread(void *pstDevParam)
{
    MI_S64 s64CurTimeInNS;
    MI_S64 s64TimeToSleepInNS;
    MI_S64 s64FireTimeStampInNS;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_IMPL_DevPassRTInfo_t stRTInfo;
    MI_SYS_IMPL_DevPass_t *pstDevPass = (MI_SYS_IMPL_DevPass_t *)pstDevParam;
    MI_SYS_IMPL_ModDev_t *pstModDev = pstDevPass->pstModDev;
    MI_U8 u8PassId;
    MI_U64 u64LastWRNJiffiess;
    CamOsTimer_t monitorTimer;
    MI_SYS_PASS_TimerMonitorInfo_t timerInfo;
    MI_BOOL bBufTaskPending;

    u64LastWRNJiffiess = CamOsGetJiffies();
    u8PassId = pstDevPass->u8PassId;
    MI_SYS_BUG_ON(5110, u8PassId >= pstModDev->u8DevPassNum);
    pstDevPass->u64WorkerThreadStartJiffies = CamOsGetJiffies();
    pstDevPass->bInternalInputDequeueEvent = FALSE;
    MI_SYS_INIT_RTINFO(&stRTInfo);
    CamOsThreadGetName(NULL, stRTInfo.au8CommName, sizeof(stRTInfo.au8CommName) - 1);
    stRTInfo.bMainWorkerThread = TRUE;
    stRTInfo.pstOutputTaskBufConfig = CamOsMemAlloc(sizeof(mi_sys_ChnTaskOutBufConfig_t));
    if (!stRTInfo.pstOutputTaskBufConfig)
    {
        DBG_ERR(5120, "[thread:%s] mod[%u] dev[%u] pass[%u] alloc OutputTaskBufConfig failed !!!\n", stRTInfo.au8CommName, pstModDev->eModuleId, pstModDev->u8DevId, u8PassId);
        return NULL;
    }
    CamOsMemset(stRTInfo.pstOutputTaskBufConfig, 0, sizeof(mi_sys_ChnTaskOutBufConfig_t));
    pstDevPass->eThreadStatus = E_MI_SYS_THREAD_RUNNING;
    MI_SYS_SetFreezable();
    CamOsTimerInit(&monitorTimer);
    timerInfo.pTask = NULL;
    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pstDevPass = pstDevPass;
    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, _MI_SYS_PASS_WorkerThreadTimeoutMonitor);

    while (pstDevPass->eThreadStatus != E_MI_SYS_THREAD_EXITING)
    {
        MI_U32 u32ISRCnt = pstDevPass->u32ISRCnt;

        CamOsTimerModify(&monitorTimer, 10000);
        pstDevPass->bNewEvent = FALSE;
        CamOsTsemDown(&pstDevPass->pstPmStatusSemlock);
        pstDevPass->u16PmFlags &= ~2;
        CamOsTsemUp(&pstDevPass->pstPmStatusSemlock);
        pstDevPass->u64LoopCnt++;

        if (!MI_SYS_PASS_SelfThreadDrive(pstDevPass))
        {
            if (stRTInfo.pCmdInf)
            {
                CamOsTsemDown(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
                if (pstDevPass->pstLastCmdQ == stRTInfo.pCmdInf)
                {
                    _MI_SYS_PASS_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
                    MI_SYS_PASS_PRINT_CMDQ(DBG_KMSG, 5164, pstDevPass, &stRTInfo);
                    MI_SYS_CMDQ_PutCMDQ(pstDevPass->pstLastCmdQ);
                    pstDevPass->pstLastCmdQ = NULL;
                }
                MI_SYS_CMDQ_PutCMDQ(stRTInfo.pCmdInf);
                stRTInfo.pCmdInf = NULL;
                CamOsTsemUp(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
            }
            else if (pstDevPass->pstLastCmdQ)
            {
                _MI_SYS_PASS_CheckTaskStatus(pstDevPass, &stRTInfo);
            }

            if (_MI_SYS_PASS_MainWorkerThreadHasJobs(pstDevPass, &bBufTaskPending, u32ISRCnt) && bBufTaskPending && CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt)
                && CamOsJiffiesDiff(pstDevPass->u64LastInputbufProcessTick, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                DBG_WRN(5184, "[%s] NON-SelfDrive module mod%d pass%d input buffer has not been processed for more than 2 seconds!\n", stRTInfo.au8CommName, pstDevPass->pstModDev->eModuleId,
                        u8PassId);
                pstDevPass->u64LastInputbufProcessTick = CamOsGetJiffies();
            }
            if (MI_SYS_PM_StrTryToFreeze(&stRTInfo, pstDevPass))
                continue;
            CamOsConditionTimedWait(&pstDevPass->pstInputThreadWaitqueue,
                                    pstDevPass->u32ISRCnt != u32ISRCnt || MI_SYS_PASS_SelfThreadDrive(pstDevPass) || (pstDevPass->u16PmFlags & 2) || pstDevPass->bNewEvent == TRUE,
                                    pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

    CMDQ_RESET:
        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.bMainWorkerThread = TRUE;
        stRTInfo.pstDelayProcDevPass = NULL;
        if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag && pstDevPass->pstLastCmdQ && pstDevPass->pstLastCmdQ->bDelayReset && g_stMiSysModRefDbgParam.bEnableCmdqReset
            && stRTInfo.pCmdInf)
        {
            MI_S64 s64EndResetTimeInNS;

            MI_SYS_CMDQ_Reset(pstDevPass->pstLastCmdQ);
            pstDevPass->pstLastCmdQ->bDelayReset = FALSE;
            pstDevPass->pstLastCmdQ->u16CmdqResetCount++;
            pstDevPass->bDelayReset = TRUE;
            MI_SYS_CMDQ_KickOffCMDQ(stRTInfo.pCmdInf, FALSE);
            pstDevPass->u16CmdqIntLastKickoffFence = stRTInfo.pCmdInf->u16LastKickOffFence;
            s64EndResetTimeInNS = _mi_sys_GetBootTimeInNs();
            DBG_KMSG(5223, "[%s]ROOT mod%d pass%d s64StartResetTimeInNS[%lld] s64EndResetTimeInNS[%lld] start~end[%lld]!\n", stRTInfo.au8CommName, pstDevPass->pstModDev->eModuleId, u8PassId,
                     pstDevPass->pstLastCmdQ->s64StartResetTimeInNS, s64EndResetTimeInNS, s64EndResetTimeInNS - pstDevPass->pstLastCmdQ->s64StartResetTimeInNS);
        }

        if (pstDevPass->u8InputPortNum == 0)
        {
            _MI_SYS_PASS_SetCmdqIntfIfNeeded(&stRTInfo, pstDevPass);
            if (MI_SYS_PASS_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass))
                continue;
            if (pstDevPass->u16DelayCmdqResetMs != 0xffff && pstDevPass->pstLastCmdQ)
            {
                pstDevPass->pstLastCmdQ->s64StartResetTimeInNS = _mi_sys_GetBootTimeInNs();
                CamOsMsDelay(pstDevPass->u16DelayCmdqResetMs);
                pstDevPass->pstLastCmdQ->bDelayReset = TRUE;
                goto CMDQ_RESET;
            }
            CamOsConditionTimedWait(&pstDevPass->pstOutputThreadWaitqueue, pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewEvent == TRUE || (pstDevPass->u16PmFlags & 2),
                                    pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

        if (!_MI_SYS_PASS_MainWorkerThreadHasJobs(pstDevPass, &bBufTaskPending, u32ISRCnt))
        {
            if (MI_SYS_PM_StrTryToFreeze(&stRTInfo, pstDevPass))
                continue;
            CamOsConditionTimedWait(&pstDevPass->pstInputThreadWaitqueue,
                                    _MI_SYS_PASS_MainWorkerThreadHasJobs(pstDevPass, &bBufTaskPending, u32ISRCnt) || (pstDevPass->u16PmFlags & 2) || pstDevPass->bNewEvent == TRUE,
                                    pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

        _MI_SYS_PASS_SetCmdqIntfIfNeeded(&stRTInfo, pstDevPass);
        MI_SYS_PASS_SyncDevConfig(pstDevPass, stRTInfo.pCmdInf);
        MI_SYS_PASS_DequeueInputOutputTasks(&stRTInfo, pstDevPass);
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->stOutputFinishedTasklist))
            MI_SYS_PASS_FinishOutputTasks(&stRTInfo, pstDevPass, -1);
        if (MI_SYS_PM_StrTryToFreeze(&stRTInfo, pstDevPass))
            continue;

        s64TimeToSleepInNS = 100000000;
        if (!_MI_SYS_PASS_IsConcurrentTasksExceedMaxCnt(&stRTInfo, pstDevPass))
        {
            CamOsTsemDown(&pstDevPass->pstInputWorkingQueueSemlock);
            if (pstDevPass->u8InputPortNum && CAM_OS_LIST_EMPTY(&pstDevPass->stCurWorkingInputQueue) && CAM_OS_LIST_EMPTY(&pstDevPass->stDirectInputQueue))
            {
                CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
            }
            else
            {
                s64CurTimeInNS = _mi_sys_GetBootTimeInNs();
                if (!CAM_OS_LIST_EMPTY(&pstDevPass->stDirectInputQueue))
                    pstBufRef = CAM_OS_LIST_ENTRY(pstDevPass->stDirectInputQueue.pNext, MI_SYS_BUF_Ref_t, stListInPass);
                else
                    pstBufRef = CAM_OS_LIST_ENTRY(pstDevPass->stCurWorkingInputQueue.pNext, MI_SYS_BUF_Ref_t, stListInPass);
                s64FireTimeStampInNS = pstBufRef->uTimeStamp.s64FireTimeStampInNS;
                CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
                s64TimeToSleepInNS = s64FireTimeStampInNS - s64CurTimeInNS;
                if (s64TimeToSleepInNS <= 0)
                {
                    MI_BOOL bSuccessfulFlushTask = FALSE;

                    stRTInfo.u32InferPulseIndex += 2;
                    if (stRTInfo.u32InferPulseIndex == 0)
                        stRTInfo.u32InferPulseIndex = -1;
                    stRTInfo.u32InferSequenceNumber = 0;
                    pstDevPass->bDuringKickInputBuf = TRUE;
                    if (pstDevPass->stPassOpsInfo.BarrierByPass
                        && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_CMDQ_GetPhaseMhalcmdq(stRTInfo.pCmdInf), pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
                    {
                        _MI_SYS_PASS_KickOffDevPassInputBufs(&stRTInfo, pstDevPass, -1, -1);
                    }
                    else if (_MI_SYS_PASS_KickOffDevPassInputBufs(&stRTInfo, pstDevPass, -1, 1))
                    {
                        _MI_SYS_PASS_ProcessDelayTasksnKickOff(&stRTInfo, NULL);
                        bSuccessfulFlushTask = TRUE;
                    }
                    pstDevPass->bDuringKickInputBuf = FALSE;
                    CamOsConditionWakeUpAll(&pstDevPass->pstInputBufMonitorWaitqueue);
                    if (bSuccessfulFlushTask)
                    {
                        if (pstDevPass->u16DelayCmdqResetMs != 0xffff && !CAM_OS_LIST_EMPTY(&pstDevPass->stInputWorkingTasklist) && pstDevPass->pstLastCmdQ)
                        {
                            pstDevPass->pstLastCmdQ->s64StartResetTimeInNS = _mi_sys_GetBootTimeInNs();
                            CamOsMsDelay(pstDevPass->u16DelayCmdqResetMs);
                            pstDevPass->pstLastCmdQ->bDelayReset = TRUE;
                        }
                        continue;
                    }
                    s64TimeToSleepInNS = 100000000;
                }
                else if (s64TimeToSleepInNS >= 2000000000LL)
                {
                    DBG_WRN(5296, "the buf fire Time stamp abnormal s64TimeToSleepInNS= %lld  s64CurTimeInNS = %lld\n", s64TimeToSleepInNS, s64CurTimeInNS);
                    pstBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurTimeInNS;
                }
            }
        }

        _MI_SYS_PASS_ProcessDelayTasksnKickOff(&stRTInfo, NULL);
        CamOsConditionTimedWait(&pstDevPass->pstInputThreadWaitqueue, pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewEvent || (pstDevPass->u16PmFlags & 2),
                                pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : s64TimeToSleepInNS / 1000000);
        if (CamOsJiffiesDiff(u64LastWRNJiffiess, CamOsGetJiffies()) >= 5 * CamOsGetHz())
        {
            u64LastWRNJiffiess = CamOsGetJiffies();
            s64CurTimeInNS = _mi_sys_GetBootTimeInNs();
            if (s64CurTimeInNS - pstDevPass->s64lastAsyncWakeupEventNs >= 5000000000LL)
                DBG_WRN(5383, "[%s]ROOT mod%d pass%d s64CurTimeInNS[%lld] s64TimeToSleepInNS[%lld] no wakeup event for more than 5 seconds!\n", stRTInfo.au8CommName,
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
    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    _MI_SYS_PASS_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
    MI_SYS_CMDQ_PutCMDQ(pstDevPass->pstLastCmdQ);
    pstDevPass->pstLastCmdQ = NULL;
    MI_SYS_PASS_PRINT_CMDQ(DBG_INFO, 5405, pstDevPass, &stRTInfo);
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstLastCmdqSemLock);
    if (pstDevPass->bWaitCmdqDone)
    {
        pstDevPass->bWaitCmdqDone = FALSE;
        CamOsConditionWakeUpAll(&pstDevPass->pstDevConfigSyncWaitqueue);
    }
    MI_SYS_CMDQ_PutCMDQ(stRTInfo.pCmdInf);
    stRTInfo.pCmdInf = NULL;
    CamOsMemRelease(stRTInfo.pstOutputTaskBufConfig);
    return NULL;
}

static MI_BOOL _MI_SYS_PASS_TryDequeueOutputTaskNoLock(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bForceCheck)
{
    MI_BOOL bDidSomeProcess = FALSE;
    MI_U32 i;
    MI_SYS_CMDQ_Info_t *pCmdInf;
    MI_U16 u16LastTskFence = 0xffff;
    MI_BOOL bSupportOutTaskReorder;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstTmpOutputTask;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;
    mi_sys_TaskStatus_e eTaskStatus;

    bSupportOutTaskReorder = pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder && pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder();
    pCmdInf = pstRTInfo->pCmdInf;
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;

AGAIN:
    CamOsTsemDown(&pstDevPass->pstOutputTaskSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurOutputTask, pstTmpOutputTask, &pstDevPass->stOutputWorkingTasklist, stListInWorkQueue)
    {
        if (pstRTInfo->pCmdInf && u16LastTskFence != 0xffff && !pstCurOutputTask->bFenceDone && !_MI_SYS_CMDQ_IsFenceGe(pstCurOutputTask->u16SWKickOffFence, u16LastTskFence))
        {
            DBG_WRN(5463, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n", pstRTInfo->au8CommName,
                    pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                    pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, u16LastTskFence, pstCurOutputTask->u16SWKickOffFence);
        }
        u16LastTskFence = pstCurOutputTask->u16SWKickOffFence;

        if (pstCurOutputTask->u64EnqueueJiffies == MI_SYS_TASK_NOT_ENQUEUED_JIFFIES
            || (pstDevPass->u8InputPortNum && !pstDevPass->pstAsyncOutputThreadHandle && !pstCurOutputTask->bPeerInputTaskDone))
        {
            if (!pstRTInfo->pCmdInf)
            {
                if (bSupportOutTaskReorder)
                    continue;
                break;
            }
            for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
            {
                if (pstCurOutputTask->pstChnPass->pstOutputPorts[i].bEnableLowLatency && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                    && CAM_OS_TEST_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone))
                    goto CHECK_OUT_TASK;
            }
            break;
        }

        if (pstRTInfo->pCmdInf && !_MI_SYS_PASS_IsOutputTaskCMDQDone(pstRTInfo, pstCurOutputTask))
        {
            MI_BOOL bNeedCheckOutputTaskHang;

            if (CamOsJiffiesDiff(pstCurOutputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(5498, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask's fence is not finished more than %lldms\n", pstRTInfo->au8CommName,
                        pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                        pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_PASS_DebugDumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
            bNeedCheckOutputTaskHang = _MI_SYS_PASS_OutputTaskMayHang(pstCurOutputTask);
            if (!bNeedCheckOutputTaskHang)
            {
                if (!bSupportOutTaskReorder || bForceCheck)
                    break;
                continue;
            }
            if (CamOsJiffiesDiff(pstCurOutputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(5531, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask is not finished more than %lldms\n force check output task status!!!!\n", pstRTInfo->au8CommName,
                        pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                        pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_PASS_DebugDumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u64LastWarningJiffies = CamOsGetJiffies();
            }
        }

    CHECK_OUT_TASK:
        eTaskStatus = MI_SYS_PERF_CALL(5559, E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK, pstCurOutputTask->pstChnPass, 2000000,
                         pstDevPass->stPassOpsInfo.CheckOutputTaskStatus(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurOutputTask->stOutputTaskInfo,
                                                                                       CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())),
                                                                                       pstDevPass->pstModDev->pUsrData));
        MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstCurOutputTask->pstChnPass, E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK, pstCurOutputTask->u32InferFrameNumber, &pstCurOutputTask->stChnPipeLatency);
        if (eTaskStatus == E_MI_SYS_TASK_RUNING && _MI_SYS_PASS_OutputTaskLostReceiver(pstCurOutputTask))
        {
            DBG_WRN(5567, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] no frame for %lldms and nothing bound, drop output\n", pstRTInfo->au8CommName,
                    pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                    pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())));
            eTaskStatus = E_MI_SYS_TASK_DROP;
        }
        pstCurOutputTask->pstChnPass->au32CheckOutputTaskCnt[eTaskStatus % 5]++;

        if (eTaskStatus == E_MI_SYS_TASK_RUNING)
        {
            if (CamOsJiffiesDiff(pstCurOutputTask->u64LastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(5575, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] output not finished more than %lldms\n", pstRTInfo->au8CommName,
                        pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u8DevId, pstCurOutputTask->pstDevPass->u8PassId,
                        pstCurOutputTask->pstChnPass->pstDevChn->u16ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u64EnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_PASS_DebugDumpOutputTaskFence(pstDevPass);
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
                    pstBufRef = CAM_OS_CONTAINER_OF(pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_BUF_Ref_t, bufinfo);
                    MI_SYS_BUG_ON(5604, pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);
                    CAM_OS_CLEAR_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone);
                    MI_SYS_PASS_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);
                }
            }
            if (bSupportOutTaskReorder)
                continue;
            break;
        }

        if (eTaskStatus == E_MI_SYS_TASK_DROP && _MI_SYS_PASS_IsOutputTaskHwringOrRealtimeType(pstCurOutputTask))
            pstCurOutputTask->pstChnPass->au32CheckOutputTaskCnt[5]++;
        if (pstCurOutputTask->pKickoffCmdInf && pstCurOutputTask->pKickoffCmdInf->bEnableCmdqPts)
            MI_SYS_CMDQ_CalculatePts(pstCurOutputTask->pKickoffCmdInf, pstCurOutputTask->u16SWKickOffFence, &pstCurOutputTask->stOutputTaskInfo.u64FencePts,
                                     pstDevPass->stInferDAGInfo.bFinalRenderRootFlag);

        pstDevPass->u8OutputWorkingTaskCnt--;
        CAM_OS_LIST_DEL(&pstCurOutputTask->stListInWorkQueue);
        CamOsTsemUp(&pstDevPass->pstOutputTaskSemlock);
        MI_SYS_PERF_CALL(5633, E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK, pstCurOutputTask->pstChnPass, 2000000,
                         pstDevPass->stPassOpsInfo.DequeueOutputTask(_MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurOutputTask->stOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_INFERGRAPH_RecAction(pstRTInfo, pstCurOutputTask->pstChnPass, E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK, pstCurOutputTask->u32InferFrameNumber, &pstCurOutputTask->stChnPipeLatency);
        pstCurOutputTask->pstChnPass->au32DeqOutputTaskCnt[eTaskStatus % 5]++;
        if (pstCurOutputTask->pstDirecBufInfo)
            pstCurOutputTask->pstDirecBufInfo->eOutputTaskStatus = eTaskStatus;

        if (eTaskStatus == E_MI_SYS_TASK_DONE)
        {
            for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
            {
                if (pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->u64Pts == (MI_U64)-1)
                    pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->u64Pts = pstDevPass->s64lastAsyncWakeupEventNs / 1000;
                if (pstCurOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[i] && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                    && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    MI_SYS_FrameData_PhySignalType ePhylayoutType = pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->stFrameData.ePhylayoutType;

                    if (ePhylayoutType == REALTIME_FRAME_DATA || ePhylayoutType == RINGBUF_FRAME_DATA)
                        pstCurOutputTask->pstChnPass->au32CheckOutputTaskCnt[5]++;
                }
            }
            CamOsTsemDown(&pstDevPass->pstOutputTaskSemlock);
            CAM_OS_LIST_ADD_TAIL(&pstCurOutputTask->stListInWorkQueue, &pstDevPass->stOutputFinishedTasklist);
            CamOsTsemUp(&pstDevPass->pstOutputTaskSemlock);
        }
        else
        {
            if (eTaskStatus == E_MI_SYS_TASK_DROP)
            {
                for (i = 0; i < pstDevPass->u8OutputPortNum; i++)
                {
                    if (pstCurOutputTask->pstChnPass->pstOutputPorts[i].pstUserPort)
                        MI_SYS_FRC_StepRcBufDispatch(pstCurOutputTask->pstChnPass->pstOutputPorts[i].pstUserPort);
                }
            }
            MI_SYS_INFERGRAPH_ProcessChnPassNextInqueueTasks(pstRTInfo, pstCurOutputTask->pstChnPass);
            MI_SYS_PASS_DropAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
        }
        bDidSomeProcess = TRUE;
        goto AGAIN;
    }
    CamOsTsemUp(&pstDevPass->pstOutputTaskSemlock);
    pstRTInfo->pCmdInf = pCmdInf;
    return bDidSomeProcess;
}

void MI_SYS_PASS_RescursivelyResetDropInputOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass)
{
    MI_SYS_IMPL_DevPass_t *pstDevPass = pstChnPass->pstDevPass;

    MI_SYS_INFERGRAPH_ProcessChnPassNotifyReset(pstRTInfo, pstChnPass);
    if (pstDevPass->u32LastResetSequenceNumber < pstDevPass->u32CurWorkingSequenceNumber)
    {
        DBG_WRN(5714, "Module %d Dev %d Reset\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId);
        if (pstDevPass->stPassOpsInfo.OnResetDevPass)
            pstDevPass->stPassOpsInfo.OnResetDevPass(pstDevPass->pstModDev, _MI_SYS_CMDQ_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->pstModDev->pUsrData);
        pstDevPass->u16DevPassResetCount++;
        pstDevPass->u32LastResetSequenceNumber = pstDevPass->u32CurWorkingSequenceNumber;
    }
    _MI_SYS_PASS_ForceDropAllBufInQueue(pstRTInfo, pstDevPass);
    pstDevPass->bDelayReset = FALSE;
    CamOsConditionWakeUpAll(&pstDevPass->pstDevNotifyResetWaitqueue);
}

void MI_SYS_PASS_DequeueInputOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_BOOL bProcessInputTask = pstRTInfo->bMainWorkerThread;
    MI_BOOL bProcessOutputTask = !pstRTInfo->bMainWorkerThread || !pstDevPass->pstAsyncOutputThreadHandle;
    MI_BOOL bForceCheck = pstDevPass->bForceCheck;

    if (pstDevPass->bDelayReset)
    {
        MI_SYS_IMPL_ChnPass_t *pstChnPass;
        MI_U16 u16ChnId;

        for (u16ChnId = 0; u16ChnId < pstDevPass->pstModDev->u16DevChnNum; u16ChnId++)
        {
            pstChnPass = &pstDevPass->pstModDev->astDevChn[u16ChnId].pastChnPass[pstDevPass->u8PassId];
            MI_SYS_PASS_RescursivelyResetDropInputOutputTasks(pstRTInfo, pstChnPass);
        }
    }

    if (bProcessInputTask && !CAM_OS_LIST_EMPTY(&pstDevPass->stInputWorkingTasklist))
    {
        MI_BOOL bDidSomeProcess = _MI_SYS_PASS_TryDequeueInputTaskNoLock(pstRTInfo, pstDevPass, bForceCheck);

        if (bDidSomeProcess && !bProcessOutputTask)
        {
            pstDevPass->bInternalInputDequeueEvent = TRUE;
            CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);
        }
    }
    if (bProcessOutputTask && !CAM_OS_LIST_EMPTY(&pstDevPass->stOutputWorkingTasklist))
        _MI_SYS_PASS_TryDequeueOutputTaskNoLock(pstRTInfo, pstDevPass, bForceCheck);
    if (bForceCheck)
        pstDevPass->bForceCheck = FALSE;
}

MI_S32 MI_SYS_PASS_NotifySyncDevConfig(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S32 bWaitCmdqDone, MI_S32 s32TimeOutMs)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_S32 s32TmpTimeOutMs;
    MI_U64 enterJiffies;
    MI_U64 exitJiffies;

    enterJiffies = CamOsGetJiffies();
    MI_SYS_BUG_ON(5780, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5781, u8PassId >= pstModDev->u8DevPassNum);
    pstDevPass = &pstModDev->pstDevPasses[u8PassId];

    CamOsTsemDown(&pstDevPass->pstSyncDevSemlock);
    if (pstDevPass->bNeedSyncDevConfig || pstDevPass->bWaitCmdqDone)
    {
        DBG_WRN(5787, "NotifySyncDevConfig is wait, due to double call");
        CamOsTsemUp(&pstDevPass->pstSyncDevSemlock);
        return MI_ERR_SYS_FAILED;
    }
    pstDevPass->bWaitCmdqDone = bWaitCmdqDone;
    pstDevPass->bNeedSyncDevConfig = TRUE;
    CamOsTsemUp(&pstDevPass->pstSyncDevSemlock);

    s32TmpTimeOutMs = s32TimeOutMs < 0 ? 100 : s32TimeOutMs;
    do
    {
        CamOsConditionTimedWait(&pstDevPass->pstDevConfigSyncWaitqueue, !pstDevPass->bWaitCmdqDone, s32TmpTimeOutMs);
    } while (pstDevPass->bWaitCmdqDone == TRUE && s32TimeOutMs < 0);

    if (s32TimeOutMs > 0)
    {
        exitJiffies = CamOsJiffiesToMs(CamOsJiffiesDiff(enterJiffies, CamOsGetJiffies()));
        if (exitJiffies > s32TmpTimeOutMs)
            DBG_WRN(5812, "NotifySync mod%u dev%u pass%d timeout for %llums\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId, exitJiffies);
        if (pstDevPass->bWaitCmdqDone)
            return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

void MI_SYS_PASS_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId, MI_BOOL bForceWakeup)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;
    MI_SYS_IMPL_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(5824, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(5825, u8PassId >= pstModDev->u8DevPassNum);
    pstDevPass = &pstModDev->pstDevPasses[u8PassId];

    if (!pstDevPass->pstLastCmdQ
        || (pstDevPass->stPassOpsInfo.WakeUpBySelf && pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData)) || bForceWakeup)
    {
        if (pstDevPass->pstModDev->bEnableChnIsrCheck)
        {
            MI_SYS_BUG_ON(5839, s16ChnId < 0 || s16ChnId >= pstDevPass->pstModDev->u16DevChnNum);
            CamOsAtomicIncReturn(&pstDevPass->pstModDev->astDevChn[s16ChnId].stAtomChnIsrDone);
        }
        pstDevPass->s64lastAsyncWakeupEventNs = _mi_sys_GetBootTimeInNs();
        pstDevPass->u32ISRCnt++;
        CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);
    }
    else
    {
        pstDevPass->u32DevISRCnt++;
    }
}

static MI_S32 _MI_SYS_PASS_ForceDropAllBufInQueue(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_SYS_IMPL_InputPort_t *pstInputPort;
    MI_SYS_BUF_Ref_t *pstBufRef;
    MI_SYS_BUF_Ref_t *pstTempBufRef;
    MI_U16 u16ChnId;
    MI_U8 u8PortId;

    MI_SYS_BUG_ON(5869, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (u16ChnId = 0; u16ChnId < pstDevPass->pstModDev->u16DevChnNum; u16ChnId++)
    {
        pstModDev = pstDevPass->pstModDev;
        pstChnPass = &pstModDev->astDevChn[u16ChnId].pastChnPass[pstDevPass->u8PassId];
        for (u8PortId = 0; u8PortId < pstChnPass->u8InputPortNum; u8PortId++)
        {
            pstInputPort = &pstChnPass->pstInputPorts[u8PortId];
            MI_SYS_BUG_ON(5878, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(5879, pstChnPass != pstInputPort->pstChnPass);
            CamOsTsemDown(&pstDevPass->pstInputWorkingQueueSemlock);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->stCurWorkingInputQueue, stListInPort)
            {
                CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
                CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
                MI_SYS_BUF_ReleaseBufref(pstBufRef);
            }
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstTempBufRef, &pstInputPort->stDirectInputQueue, stListInPort)
            {
                CAM_OS_LIST_DEL(&pstBufRef->stListInPort);
                CAM_OS_LIST_DEL(&pstBufRef->stListInPass);
                MI_SYS_BUF_ReleaseBufref(pstBufRef);
            }
            CamOsTsemUp(&pstDevPass->pstInputWorkingQueueSemlock);
            while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstInputPort->stDumpBindInBufQueue)) != NULL)
                MI_SYS_BUF_ReleaseBufref(pstBufRef);
            while ((pstBufRef = MI_SYS_BUF_RemoveFromQueueHead(&pstInputPort->stDumpInjectBufQueue)) != NULL)
                MI_SYS_BUF_ReleaseBufref(pstBufRef);
            CamOsConditionWakeUpAll(&pstDevPass->pstInputBufMonitorWaitqueue);
        }
    }
    return MI_SUCCESS;
}
