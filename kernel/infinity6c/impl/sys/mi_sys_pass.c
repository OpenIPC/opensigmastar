#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_sram.h"
#include "mi_sys_vma.h"
#include "mi_sys_cmd.h"
#include "mi_sys_directbuf_cust_heap.h"

#define DBG_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_ENTER(line, fmt, args...) MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_EXIT_OK(line, fmt, args...) MI_SYS_Proc_Print(3, 9, "", "\033[1;36m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 10, "", "\033[1;31m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)

#define MI_SYS_BUG_ON(line, exp)                      \
    do                                                \
    {                                                 \
        if (exp)                                      \
        {                                             \
            CamOsPrintf("[%d] BUGON!\n", line);       \
            BUG();                                    \
        }                                             \
    } while (0)
#define MI_SYS_BUG(line) MI_SYS_BUG_ON(line, 1)
#define MI_SYS_POISON(line, ptr)                                   \
    do                                                             \
    {                                                              \
        int cur_size = sizeof(*(ptr));                             \
        long unsigned int *local_ptr = (long unsigned int *)(ptr); \
        while (cur_size > 0)                                       \
        {                                                          \
            *local_ptr++ = line;                                   \
            cur_size -= sizeof(long unsigned int);                 \
        }                                                          \
    } while (0)

#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#define __MI_SYS_DEVPASS_MAGIC_NUM__ 0x4d504153
#define __MI_SYS_DEVCHN_MAGIC_NUM__ 0x4d43484e
#define __MI_SYS_CHNPASS_MAGIC_NUM__ 0x4d434153
#define __MI_SYS_INPUTPORT_MAGIC_NUM__ 0x4d5f494e
#define __MI_SYS_OUTPORT_MAGIC_NUM__ 0x4d4f5554
#define __MI_SYS_BUF_REF_MAGIC_NUM__ 0x42554652
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define __MI_SYS_DIRECTBUF_MAGIC_NUM__ 0x0454534b
#define __MI_SYS_BUFFIELD_MAGIC_NUM__ 0x4d4e

#define MI_SYS_MAX_CHN_CNT 72
#define MI_SYS_SIDEBAND_MSG_ACKED 0x1000000000000000ULL

#define MI_SYS_SET_BUFFIELD_INFO(v2, chnid, moddev)              \
    do                                                           \
    {                                                            \
        MI_SYS_BufFieldInfo_t stBufFieldInfo;                    \
        stBufFieldInfo.mMagicNum = __MI_SYS_BUFFIELD_MAGIC_NUM__; \
        stBufFieldInfo.mChnId = chnid;                           \
        stBufFieldInfo.bChnBuf = 1;                              \
        stBufFieldInfo.mModDev = (MI_VIRT)(moddev);              \
        v2 = *(MI_VIRTx2 *)&stBufFieldInfo;                      \
    } while (0)

#define MI_SYS_PERF_CALL(line, eOps, pstPerfChnPass, call)                                                                                  \
    do                                                                                                                                      \
    {                                                                                                                                       \
        MI_U64 u64BeginNs = mi_sys_get_boot_time_in_ns();                                                                                   \
        MI_U32 u32DiffNs;                                                                                                                   \
        call;                                                                                                                               \
        u32DiffNs = mi_sys_get_boot_time_in_ns() - u64BeginNs;                                                                              \
        if (u32DiffNs >= 200000000)                                                                                                         \
            DBG_WRN(line, "%s costs %dus[M%d:D%d:P%d]\n", _MI_SYS_IMPL_ChnPass_ActionName(eOps), u32DiffNs / 1000,                          \
                    (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u32DevId, (pstPerfChnPass)->pstDevPass->s32PassId); \
    } while (0)

#define MI_SYS_INIT_RTINFO(pstRT)                                                   \
    do                                                                              \
    {                                                                               \
        (pstRT)->pCmdInf = NULL;                                                    \
        CAM_OS_INIT_LIST_HEAD(&(pstRT)->list_of_later_barrier_devpass);             \
        CAM_OS_INIT_LIST_HEAD(&(pstRT)->stDMABasedLowLatencyOutputTaskPendingList); \
        (pstRT)->bRenderDelayProcDevPassPhase = FALSE;                              \
        (pstRT)->pstDelayProcDevPass = NULL;                                        \
        (pstRT)->u32InferPulseIndex = 0;                                            \
        memset((pstRT)->comm_name, 0, sizeof((pstRT)->comm_name));                  \
    } while (0)

#define MI_SYS_PEER_DEV(pstPort) ((pstPort)->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev)

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func);
MI_S32 MI_SYS_Proc_DevOnPrintOutVprintk(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...);

extern CamOsMemCache_t g_miSysInputtaskinfoCachep;
extern CamOsMemCache_t g_miSysOutputtaskinfoCachep;
extern CamOsTsem_t g_miSysGlobalSramInfo;
extern MI_BOOL g_bSramChange;
extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsTsem_t g_mmaListSemlock;

struct MI_SYS_Pass_TimerMonitorInfo_s
{
    CamOsThread *pTask;
    CamOsTimer_t *pCurTimer;
    MI_SYS_DevPass_t *pstDevPass;
};

typedef struct MI_SYS_Pass_TimerMonitorInfo_s MI_SYS_Pass_TimerMonitorInfo_t;

typedef void (*AllocationOnReleaseCB)(struct MI_SYS_BufferAllocation_s *);

MI_U32 MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_Pass_GetWorkingInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_Pass_GetLazzyRewindInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);
MI_U32 MI_SYS_Pass_GetWorkingOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);
MI_U32 MI_SYS_Pass_GetFinishedOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);
inline void MI_SYS_Pass_InputPortOnUserInjectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
inline void MI_SYS_Pass_InputPortOnPipeInBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
static inline void _MI_SYS_Pass_SetPollState(MI_SYS_OutputPort_t *pstOutputPort);
static inline MI_BOOL _MI_SYS_Pass_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort);
static inline MI_BOOL _MI_SYS_Pass_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort);
static inline MI_U32 _MI_SYS_Pass_DebugDumpInputTaskFence(MI_SYS_DevPass_t *pstDevPass);
static MI_U32 _MI_SYS_Pass_DebugDumpOutputTaskFence(MI_SYS_DevPass_t *pstDevPass);
void MI_SYS_Pass_DupBufrefIntoDrvBkRefQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_Buf_Ref_t *pstBufRef);
void MI_SYS_Pass_DupBufrefIntoOutputFifoQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_Buf_Ref_t *pstBufRef);
static inline void _MI_SYS_Pass_AddToListTail(MI_SYS_Buf_Ref_t *pstBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
static inline void _MI_SYS_Pass_AddToListHead(MI_SYS_Buf_Ref_t *pstNewBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence);
MI_S32 MI_SYS_Pass_InputPortRewindBuf(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bDirectTask);
static inline void _MI_SYS_Pass_FlushNReleaseBuf(MI_SYS_Buf_Ref_t *pstBufRef);
static inline MI_SYS_OutputPort_t *_MI_SYS_Pass_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
static inline MI_S32 _MI_SYS_Pass_InputPortFinishBuf(MI_SYS_Buf_Ref_t *pstBufRef);
inline MI_BOOL MI_SYS_Pass_IsUnmapVmallocAddr(void *pVirtAddr);
void MI_SYS_Pass_OnAllocationFreeCB(MI_SYS_BufferAllocation_t *allocation, MI_SYS_OutputPort_t **pstNeedWakeOutputPort);
static void _MI_SYS_Pass_OuputportWrapperAllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
static MI_S32 _MI_SYS_Pass_OutputPortRewindBuf(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bDirectTask);
MI_SYS_Buf_Ref_t *MI_SYS_Pass_AllocBufDefaultPolicy(struct MI_SYS_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, OnBufRefRelFunc onRelCB, void *pCBData, MI_U8 *buf_name);
MI_S32 MI_SYS_Pass_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth);
static inline MI_S32 _MI_SYS_Pass_OutputPortFinishBuf(mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask, MI_SYS_Buf_Ref_t *pstBufRef);
static inline MI_PHY _MI_SYS_Pass_GetDirectBufPhyAddr(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId, MI_BOOL bInputPort);
static inline MI_BOOL _MI_SYS_Pass_IsInputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_BOOL _MI_SYS_Pass_IsOutputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static inline MI_U32 _MI_SYS_Pass_GetDirectBufSize(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId, MI_BOOL bInputPort);
static inline void _MI_SYS_Pass_FillDirectBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bInputPort, MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId);
static inline MI_SYS_FrameData_PhySignalType _MI_SYS_Pass_GetFramePhySignalType(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator);
static inline void _MI_SYS_Pass_SetBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear);
MI_SYS_DirectBufInfo_t *MI_SYS_Pass_FindDirectBufInfoByAddr(MI_BOOL bInputPortId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo);
static void _MI_SYS_Pass_InputPortDirectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
static void _MI_SYS_Pass_OutputPortDirectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
static inline MI_S32 _MI_SYS_Pass_InsertDirectBufinfo(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DirectBufInfo_t *pstDirectBufInfo);
static inline MI_SYS_BufInfo_t *_MI_SYS_Pass_GetDircetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_DirectBufInfo_t *pstDirectBufInfo);
MI_S32 MI_SYS_Pass_DoDirectBufTask(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs);
inline void MI_SYS_Pass_OutputPortOnBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData);
static inline MI_SYS_BufInfo_t *_MI_SYS_Pass_GetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl);
MI_S32 MI_SYS_Pass_ExchangeBufInfo(MI_SYS_EXCHANGE_BUFINFO_TYPE_e eBufInfoType, MI_U64 u64Data, MI_VIRTx2 v2Private);
static inline MI_BOOL _MI_SYS_Pass_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf);
static MI_S32 _MI_SYS_Pass_PrepareOutputTaskBuf(mi_sys_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig);
static MI_S32 _MI_SYS_Pass_FinishAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask);
inline MI_S32 MI_SYS_Pass_DropAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static inline MI_S32 _MI_SYS_Pass_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_S32 _MI_SYS_Pass_RewindAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_BOOL _MI_SYS_Pass_IsInputPortInInputTask(MI_SYS_InputPort_t *pstInputPort, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_BOOL _MI_SYS_Pass_IsOutputPortInOutputTask(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
inline void MI_SYS_Pass_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);
static inline MI_BOOL _MI_SYS_Pass_InputTaskMayHang(mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline MI_BOOL _MI_SYS_Pass_OutputTaskMayHang(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask);
static inline MI_BOOL _MI_SYS_Pass_TryDequeueInputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static void _MI_SYS_Pass_CheckSwitchCmdqNolock(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush);
static inline void _MI_SYS_Pass_CheckTaskStatus(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo);
static inline MI_BOOL _MI_SYS_Pass_AddDevPassToLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline void _MI_SYS_Pass_RemoveDevPassFromLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass);
static inline MI_U16 _MI_SYS_Pass_GetNextSWFence(mi_sys_DevPassRTInfo_t *pstRTInfo);
static inline mi_sys_TaskStatus_e _MI_SYS_Pass_KickOffInputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, mi_sys_InternalChnInputTaskInfo_t *pstInputTask);
static inline mi_sys_InternalChnInputTaskInfo_t *_MI_SYS_Pass_BuildChnInputTask(MI_SYS_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U32 u32ChannelId);
static MI_BOOL _MI_SYS_Pass_KickOffDevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota);
inline MI_BOOL MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);
static void _MI_SYS_Pass_RescursivelyKickoffDMABasedSyncInferOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo);
static inline void _MI_SYS_Pass_ProcessDelayTasksnKickOff(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask);
MI_S32 MI_SYS_Pass_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject);
static inline void _MI_SYS_Pass_ApplyEnqueueBufToCurWorkingQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier, MI_SYS_Buf_Ref_t *pstTempBufRef);
static inline MI_BOOL _MI_SYS_Pass_IsChnOuputPortUsed(MI_SYS_ChnPass_t *pstChnPass);
static inline void _MI_SYS_Pass_UpdateDevChnVirtRunCount(MI_SYS_ModDev_t *pstModDev, MI_SYS_DevChn_t *pstDevChn);
MI_BOOL MI_SYS_Pass_TryProcessAsyncOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
static inline void _MI_SYS_Pass_WorkerThreadTimeoutMonitor(void *data);
int MI_SYS_Pass_InternalAsyncOutputWorkerThread(void *pstDevParam);
static inline MI_BOOL _MI_SYS_Pass_MainWorkerThreadHasJobs(MI_SYS_DevPass_t *pstDevPass, MI_U32 lastISRCnt, MI_BOOL *pbBufTaskPending);
static inline MI_BOOL _MI_SYS_Pass_SelfThreadDrive(MI_SYS_DevPass_t *pstDevPass);
MI_S32 MI_SYS_Pass_SyncDevConfig(MI_SYS_DevPass_t *pstDevPass, MI_SYS_Cmdq_Info_t *pstCmdqInfo);
int MI_SYS_Pass_InternalMainWorkerThread(void *pstDevParam);
static inline MI_BOOL _MI_SYS_Pass_TryDequeueOutputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
inline void MI_SYS_Pass_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);
MI_S32 MI_SYS_Pass_NotifySyncDevConfig(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 bWaitCmdqDone, MI_S32 s32TimeOutMs);
void MI_SYS_Pass_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId, MI_BOOL bForceWakeup);
static inline MI_S32 _MI_SYS_Pass_ForceDropAllBufInQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);

struct CamOsListHead_t g_miSysDirectBufInfoList;

CamOsMutex_t g_miSysDirectBufInfoListMute;

CamOsTsem_t g_miSysGlobalDevLastCmdqLock;

MI_BOOL g_bEnablePrintBacktrace;

mi_sys_Allocator_t *gp_miSysPstDirectBufAllocator;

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

inline void MI_SYS_Pass_InputPortOnUserInjectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(260, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->usrInputPortBufQueueInjectBufCnt);
    MI_SYS_BUG_ON(264, val < 0);
    CamOsConditionWakeUpAll(&pstInputPort->inputBufCntWaitqueue);
    if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) + val == 0)
        CamOsConditionWakeUpAll(&pstInputPort->stTcondWaitBufClear);
}

inline void MI_SYS_Pass_InputPortOnPipeInBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    int val;
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pCBData;

    MI_SYS_BUG_ON(276, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    val = CamOsAtomicDecReturn(&pstInputPort->usrInputPortBufQueuePipeInBufCnt);
    MI_SYS_BUG_ON(280, val < 0);
    if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt) + val == 0)
        CamOsConditionWakeUpAll(&pstInputPort->stTcondWaitBufClear);
}

static inline void _MI_SYS_Pass_SetPollState(MI_SYS_OutputPort_t *pstOutputPort)
{
    if (pstOutputPort->pstPollFile)
    {
        CamOsTsemDown(&pstOutputPort->stPollSemlock);
        if (pstOutputPort->pstPollFile)
            MI_COMMON_WakeUpClient(pstOutputPort->pstPollFile);
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
    }
}

static inline MI_BOOL _MI_SYS_Pass_IsOutputPortEnabled(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUG_ON(304, !pstOutputPort || !pstOutputPort->pstChnPass || !pstOutputPort->pstChnPass->pstDevChn);
    return pstOutputPort->pstChnPass->pstDevChn->bChnEnable && pstOutputPort->bPortEnable;
}

static inline MI_BOOL _MI_SYS_Pass_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(312, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

static inline MI_U32 _MI_SYS_Pass_DebugDumpInputTaskFence(MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;
    MI_U32 index = 0;
    int i;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue)
    {
        MI_SYS_Buf_Ref_t *pstBufRef;

        for (i = 0; i < pstDevPass->u32InputPortNum; i++)
        {
            if (!pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
                continue;

            pstBufRef = CAM_OS_CONTAINER_OF(pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo);
            if (pstDevPass->pstModDev->eModuleId != E_MI_MODULE_ID_DISP)
                DBG_WRN(345, "[%d:%px %px] fence%u pulseindex%d\n", index, pstCurInputTask, pstCurInputTask->stInputTaskInfo.pInputTaskDrvPrivData,
                        pstCurInputTask->u16SWKickOffFence, pstBufRef->u32EnqueueInferPulseIndex);
            index++;
        }
    }
    MI_SYS_BUG_ON(353, index == 0);
    return index;
}

static MI_U32 _MI_SYS_Pass_DebugDumpOutputTaskFence(MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    MI_U32 index = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
    {
        DBG_WRN(362, "[%d:%px %px] fence%u\n", index, pstCurOutputTask, pstCurOutputTask->stOutputTaskInfo.pOutputTaskDrvPrivData, pstCurOutputTask->u16SWKickOffFence);
        index++;
    }
    return index;
}

void MI_SYS_Pass_DupBufrefIntoDrvBkRefQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_Buf_Ref_t *pstNewBufRef;
    MI_S32 isOutputEnabled;

    MI_SYS_BUG_ON(374, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(375, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(377, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(379, !pstBufRef);

    isOutputEnabled = _MI_SYS_Pass_IsOutputPortEnabled(pstOutputPort);
    if (isOutputEnabled && pstOutputPort->u32DrvBkRefFifoDepth)
    {
        pstNewBufRef = MI_SYS_Buf_DupBufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (pstNewBufRef)
            MI_SYS_Buf_AddToQueueTail(pstNewBufRef, &pstOutputPort->stDrvBkRefFifoQueue);
    }

    while (!isOutputEnabled || pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count > pstOutputPort->u32DrvBkRefFifoDepth)
    {
        MI_SYS_Buf_Ref_t *pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue);

        if (!pstTmpBufRef)
            break;
        MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
    }
}

void MI_SYS_Pass_DupBufrefIntoOutputFifoQueue(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_Buf_Ref_t *pstNewBufRef;
    int iValidFifoCnt;

    MI_SYS_BUG_ON(411, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(412, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(414, !pstOutputPort->pstChnPass->pstDevChn || pstOutputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(416, !pstBufRef);

    iValidFifoCnt = pstOutputPort->u32UsrFifoCount - CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
    if (iValidFifoCnt > 0 && _MI_SYS_Pass_IsOutputPortEnabled(pstOutputPort))
    {
        if (pstOutputPort->pstUserPort)
        {
            if (!MI_SYS_Frc_RcAcceptBufDispatch(pstOutputPort->pstUserPort))
                return;
            MI_SYS_Frc_StepRcBufDispatch(pstOutputPort->pstUserPort);
        }

        pstNewBufRef = MI_SYS_Buf_DupBufref(pstBufRef, NULL, NULL, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstNewBufRef)
        {
            DBG_WRN(441, "MI_SYS_Buf_DupBufref_into_output_fifo_queue no mem!\n");
            return;
        }

        MI_SYS_Buf_AddToQueueTail(pstNewBufRef, &pstOutputPort->stUsrGetFifoBufQueue);
        pstOutputPort->u64UsrGetFifoBufQueueAddCnt++;
        while (pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count > iValidFifoCnt)
        {
            MI_SYS_Buf_Ref_t *pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stUsrGetFifoBufQueue);

            if (!pstTmpBufRef)
                return;
            MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
            pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt++;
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

static inline void _MI_SYS_Pass_AddToListTail(MI_SYS_Buf_Ref_t *pstBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pNewList;
    struct CamOsListHead_t *pCurList;
    MI_SYS_Buf_Ref_t *pstCurBuf;

    for (pCurList = pListHead->pPrev; pCurList != pListHead; pCurList = pCurList->pPrev)
    {
        pstCurBuf = (MI_SYS_Buf_Ref_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(487, bCheckChnIdCoherence && pstCurBuf->u32ChannelId != pstBufRef->u32ChannelId);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS >= pstCurBuf->uTimeStamp.s64FireTimeStampInNS)
            break;
    }
    pNewList = (struct CamOsListHead_t *)((char *)pstBufRef + nlist_mem_offset);
    pCurList->pNext->pPrev = pNewList;
    pNewList->pNext = pCurList->pNext;
    pCurList->pNext = pNewList;
    pNewList->pPrev = pCurList;
}

static inline void _MI_SYS_Pass_AddToListHead(MI_SYS_Buf_Ref_t *pstNewBufRef, struct CamOsListHead_t *pListHead, MI_U32 nlist_mem_offset, MI_BOOL bCheckChnIdCoherence)
{
    struct CamOsListHead_t *pNewList;
    struct CamOsListHead_t *pCurList;
    MI_SYS_Buf_Ref_t *pstCurBuf;

    CAM_OS_LIST_FOR_EACH(pCurList, pListHead)
    {
        pstCurBuf = (MI_SYS_Buf_Ref_t *)((char *)pCurList - nlist_mem_offset);
        MI_SYS_BUG_ON(510, bCheckChnIdCoherence && pstCurBuf->u32ChannelId != pstNewBufRef->u32ChannelId);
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

    MI_SYS_BUG_ON(529, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(530, !pstInputPort->pstChnPass || pstInputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(532, !pstInputPort->pstChnPass->pstDevChn || pstInputPort->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(534, pstInputPort->pstChnPass->pstDevChn->u32ChannelId != pstBufRef->u32ChannelId);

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

static inline void _MI_SYS_Pass_FlushNReleaseBuf(MI_SYS_Buf_Ref_t *pstBufRef)
{
    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.pVirAddr && pstBufRef->bufinfo.stRawData.u32ContentSize)
            MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stRawData.pVirAddr, pstBufRef->bufinfo.stRawData.u32ContentSize);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0] && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize)
                MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0],
                                         pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize);
        }
    }
    else
    {
        if (pstBufRef->bufinfo.stFrameData.ePhylayoutType != REALTIME_FRAME_DATA && pstBufRef->bufinfo.stFrameData.pVirAddr[0]
            && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFrameData.pVirAddr[0], pstBufRef->bufinfo.stFrameData.u32BufSize);
    }
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
}

static inline MI_SYS_OutputPort_t *_MI_SYS_Pass_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(613, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(614, pstModDev->u32DevChnNum > MI_SYS_MAX_CHN_CNT);
    MI_SYS_BUG_ON(615, u32ChnId >= pstModDev->u32DevChnNum);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON(620, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(621, pstModDev->u32DevPassNum == 0);

    if (s32PassId < 0)
        s32PassId = pstModDev->u32DevPassNum - 1;
    else
        MI_SYS_BUG_ON(629, s32PassId >= pstModDev->u32DevPassNum);

    pstChnPass = &pstDevChn->astChnPass[s32PassId];
    MI_SYS_BUG_ON(633, !pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(634, u32PortId >= pstChnPass->u32OutputPortNum);
    pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
    MI_SYS_BUG_ON(637, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    return pstOutputPort;
}

static inline MI_S32 _MI_SYS_Pass_InputPortFinishBuf(MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(646, !pstInputPort);
    MI_SYS_BUG_ON(647, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
    CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    _MI_SYS_Pass_FlushNReleaseBuf(pstBufRef);
    pstInputPort->u32FinishCnt++;
    return MI_SUCCESS;
}

inline MI_BOOL MI_SYS_Pass_IsUnmapVmallocAddr(void *pVirtAddr)
{
    MI_VIRT virtAddr = (MI_VIRT)pVirtAddr;

    if (virtAddr >= VMALLOC_START && virtAddr < VMALLOC_END && !vmalloc_to_page(pVirtAddr))
    {
        DBG_ERR(666, "In %s, output struct pointer unmap, maybe you meet race condition between dev unregister & buf release!!!\n", __FUNCTION__);
        return TRUE;
    }
    return FALSE;
}

void MI_SYS_Pass_OnAllocationFreeCB(MI_SYS_BufferAllocation_t *allocation, MI_SYS_OutputPort_t **pstNeedWakeOutputPort)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)allocation->private2;
    mi_sys_BindChnPort_t stChnPort;
    MI_SYS_BufInfo_t *pstBufInfo = &allocation->stBufInfo;
    void *pVirtAddr;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev;
    MI_BOOL bNeedWakeupWorkThread;

    MI_SYS_BUG_ON(692, !pstOutputPort);
    MI_SYS_BUG_ON(693, !pstBufInfo);

    if (MI_SYS_Pass_IsUnmapVmallocAddr(pstOutputPort))
        return;

    if (pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__)
    {
        DBG_ERR(702, "In %s, output magic number[0x%08x] incorrect, maybe you meet race condition between dev unregister & buf release!!!\n", __FUNCTION__,
                pstOutputPort->u32MagicNumber);
        return;
    }

    MI_SYS_BUG_ON(712, !pstOutputPort->pstChnPass || pstOutputPort->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = pstOutputPort->pstDevPass;
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;
    MI_SYS_BUG_ON(716, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(719, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    if (pstDevPass->stPassOpsInfo.OnOutputPortBufRelease)
    {
        stChnPort.eModId = pstModDev->eModuleId;
        stChnPort.u32DevId = pstModDev->u32DevId;
        stChnPort.u32ChnId = pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstOutputPort->u32PortId;
        stChnPort.u32PassId = pstOutputPort->pstChnPass->s32PassId;
        MI_SYS_BUG_ON(728, stChnPort.u32PortId >= MI_SYS_MAX_OUTPUT_PORT_CNT);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
        {
            pVirtAddr = allocation->ops.vmap_kern(allocation);
            MI_SYS_BUG_ON(733, !pVirtAddr);
            pstBufInfo->stMetaData.pVirAddr = pVirtAddr;
        }

        pstDevPass->stPassOpsInfo.OnOutputPortBufRelease(pstModDev, &stChnPort, pstBufInfo);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_META)
        {
            allocation->ops.vunmap_kern(allocation);
            pstBufInfo->stMetaData.pVirAddr = NULL;
        }
    }

    bNeedWakeupWorkThread = CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf) >= pstOutputPort->u32OutputPortBufCntQuota;
    CamOsAtomicDecReturn(&pstOutputPort->totalOutputPortInUsedBuf);
    if (bNeedWakeupWorkThread)
        *pstNeedWakeOutputPort = pstOutputPort;
}

static void _MI_SYS_Pass_OuputportWrapperAllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    AllocationOnReleaseCB func = (AllocationOnReleaseCB)pst_allocation->private1;
    MI_SYS_OutputPort_t *pstNeedWakeOutputPort = NULL;

    MI_SYS_BUG_ON(773, pst_allocation->ops.OnRelease != _MI_SYS_Pass_OuputportWrapperAllocationOnRelease);
    MI_SYS_BUG_ON(774, func == NULL);
    pst_allocation->ops.OnRelease = func;
    MI_SYS_Pass_OnAllocationFreeCB(pst_allocation, &pstNeedWakeOutputPort);
    pst_allocation->ops.OnRelease(pst_allocation);
    if (pstNeedWakeOutputPort)
    {
        pstNeedWakeOutputPort->pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstNeedWakeOutputPort->pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstNeedWakeOutputPort->pstDevPass->output_thread_waitqueue);
    }
}

static MI_S32 _MI_SYS_Pass_OutputPortRewindBuf(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bDirectTask)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON(791, !pstBufRef);
    pstOutputPort = (MI_SYS_OutputPort_t *)pstBufRef->pCBData;
    MI_SYS_BUG_ON(793, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (!((pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META
           || pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
          && pstBufRef->bufinfo.stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
        && !bDirectTask)
    {
        MI_SYS_BUG_ON(801, !pstBufRef->pstBufAllocation);
        MI_SYS_BUG_ON(802, pstBufRef->pstBufAllocation->ops.OnRelease != _MI_SYS_Pass_OuputportWrapperAllocationOnRelease);
        MI_SYS_BUG_ON(803, !pstBufRef->pstBufAllocation->private1);
        pstBufRef->pstBufAllocation->ops.OnRelease = (AllocationOnReleaseCB)pstBufRef->pstBufAllocation->private1;
        pstBufRef->pstBufAllocation->private1 = NULL;
        pstBufRef->pstBufAllocation->private2 = NULL;
        CamOsAtomicDecReturn(&pstOutputPort->totalOutputPortInUsedBuf);
    }
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
    pstOutputPort->u32RewindCnt++;
    return MI_SUCCESS;
}

MI_SYS_Buf_Ref_t *MI_SYS_Pass_AllocBufDefaultPolicy(struct MI_SYS_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                    OnBufRefRelFunc onRelCB, void *pCBData, MI_U8 *buf_name)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;
    MI_SYS_ModDev_t *pstModDev;
    MI_VIRTx2 v2BufInfo;

    MI_SYS_BUG_ON(825, !pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
    MI_SYS_BUG_ON(826, !pstBufConfig);
    MI_SYS_BUG_ON(827, !pstBufExtraConf);
    pstModDev = pstDevChn->pstModDev;
    MI_SYS_BUG_ON(830, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    MI_SYS_SET_BUFFIELD_INFO(v2BufInfo, pstDevChn->u32ChannelId, pstModDev);

    pBufAllocation = MI_SYS_Mma_AllocFromMmaAllocators(pstDevChn->pu8MMAHeapName, (const char *)buf_name, pstBufConfig, pstBufExtraConf, NULL, v2BufInfo);
    if (!pBufAllocation && pstDevChn->pu8MMAHeapName && !strcmp(pstDevChn->pu8MMAHeapName, "MMU_MMA"))
        pBufAllocation = MI_SYS_Mma_AllocFromMmaAllocators(NULL, (const char *)buf_name, pstBufConfig, pstBufExtraConf, NULL, v2BufInfo);

    if (!pBufAllocation)
    {
        DBG_WRN(842, "Can't Find Buf Allocation Error\n");
        return NULL;
    }

    pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, pstBufConfig, onRelCB, pCBData, pstDevChn->u32ChannelId);
    if (!pstBufRef)
    {
        pBufAllocation->ops.OnRelease(pBufAllocation);
        DBG_ERR(850, "Create BufRef Faild\n");
        return NULL;
    }
    MI_SYS_BUG_ON(854, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) != 1);
    return pstBufRef;
}

MI_S32 MI_SYS_Pass_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_S32 ret = MI_SUCCESS;

    DBG_ENTER(864, "");
    pstOutputPort = _MI_SYS_Pass_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    if (pstOutputPort->u32OutputPortBufCntQuota - 1 < u32BkRefFifoDepth)
    {
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        DBG_EXIT_ERR(871, "u32BkRefFifoDepth:%d ,u32OutputPortBufCntQuota:%d\n", u32BkRefFifoDepth, pstOutputPort->u32OutputPortBufCntQuota);
        return ret;
    }

    pstOutputPort->u32DrvBkRefFifoDepth = u32BkRefFifoDepth;
    while (pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count > pstOutputPort->u32DrvBkRefFifoDepth)
    {
        MI_SYS_Buf_Ref_t *pstTmpBufRef = MI_SYS_Buf_RemoveFromQueueHead(&pstOutputPort->stDrvBkRefFifoQueue);

        MI_SYS_BUG_ON(882, !pstTmpBufRef);
        MI_SYS_Buf_ReleaseBufref(pstTmpBufRef);
    }
    DBG_EXIT_OK(886, "");
    return ret;
}

static inline MI_S32 _MI_SYS_Pass_OutputPortFinishBuf(mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask, MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pstBufRef->pCBData;

    MI_SYS_BUG_ON(900, !pstOutputPort);
    MI_SYS_BUG_ON(901, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    if (pstBufRef->pstBufAllocation && pstBufRef->pstBufAllocation->ops.shrink_content)
        pstBufRef->pstBufAllocation->ops.shrink_content(pstBufRef->pstBufAllocation);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (pstBufRef->bufinfo.stRawData.pVirAddr)
            MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stRawData.pVirAddr, pstBufRef->bufinfo.stRawData.u32BufSize);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0] && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize)
                MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0],
                                         pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize);
        }
    }
    else
    {
        if (pstBufRef->bufinfo.stFrameData.pVirAddr[0] && pstBufRef->bufinfo.stFrameData.u32BufSize)
            MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFrameData.pVirAddr[0], pstBufRef->bufinfo.stFrameData.u32BufSize);
    }

    if (!(pstBufRef->bufinfo.u64SidebandMsg & MI_SYS_SIDEBAND_MSG_ACKED))
        pstBufRef->bufinfo.u64SidebandMsg = 0;

    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask
        && (!pstOutputPort->bEnableLowLatency || CAM_OS_TEST_BIT(pstOutputPort->u32PortId, pstInternalOutputTask->stOutputTaskInfo.bPartialDone)))
        MI_SYS_Pass_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);
    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask)
        MI_SYS_Pass_DupBufrefIntoDrvBkRefQueue(pstOutputPort, pstBufRef);
    pstOutputPort->u32FinishCnt++;
    MI_SYS_Buf_ReleaseBufref(pstBufRef);
    return MI_SUCCESS;
}

static inline MI_PHY _MI_SYS_Pass_GetDirectBufPhyAddr(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId, MI_BOOL bInputPort)
{
    MI_PHY phyCurAddr = 0;
    MI_SYS_BufConf_t *pstBufConf;

    if (bInputPort)
        pstBufConf = &pstDirectBufTask->stInputPortBufConf[u32PortId];
    else
        pstBufConf = &pstDirectBufTask->stOutputPortBufConf[u32PortId];
    MI_SYS_BUG_ON(995, !pstBufConf);

    switch (pstBufConf->eBufType)
    {
        case E_MI_SYS_BUFDATA_FRAME:
            phyCurAddr = pstBufConf->stFrameMetaCfg.phyAddr[0];
            break;
        case E_MI_SYS_BUFDATA_FBC:
            phyCurAddr = pstBufConf->stFbcCfg.phyAddr[0];
            break;
        default:
            break;
    }
    return phyCurAddr;
}

static inline MI_BOOL _MI_SYS_Pass_IsInputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    if (pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf)
    {
        MI_SYS_DevPass_t *pstDevPass = pstInputTask->pstDevPass;
        MI_SYS_ModDev_t *pstModDev;

        MI_SYS_BUG_ON(1017, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON(1019, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        DBG_ERR(1020, "[thread:%d] pstRTInfo:pCmdInf[0x%px] pstInputTask:pKickoffCmdInf[0x%px] mod[%u] dev[%u] pass[%u]\n", CamOsThreadGetID(), pstRTInfo->pCmdInf,
                pstInputTask->pKickoffCmdInf, pstModDev->eModuleId, pstModDev->u32DevId, pstDevPass->s32PassId);
        CamOsCallStack();
        MI_SYS_BUG(1026);
    }

    if (!pstRTInfo->pCmdInf || pstInputTask->bFenceDone)
        return TRUE;
    pstInputTask->bFenceDone = MI_SYS_Cmdq_IsSWFenceDone(pstRTInfo->pCmdInf, pstInputTask->u16SWKickOffFence);
    return pstInputTask->bFenceDone;
}

static inline MI_BOOL _MI_SYS_Pass_IsOutputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    if (pstRTInfo->pCmdInf != pstOutputTask->pKickoffCmdInf)
    {
        MI_SYS_DevPass_t *pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_ModDev_t *pstModDev;

        MI_SYS_BUG_ON(1048, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON(1050, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        DBG_ERR(1051, "[thread:%d] pstRTInfo:pCmdInf[0x%px] pstOutputTask:pKickoffCmdInf[0x%px] mod[%u] dev[%u] pass[%u]\n", CamOsThreadGetID(), pstRTInfo->pCmdInf,
                pstOutputTask->pKickoffCmdInf, pstModDev->eModuleId, pstModDev->u32DevId, pstDevPass->s32PassId);
        CamOsCallStack();
        MI_SYS_BUG(1057);
    }

    if (!pstRTInfo->pCmdInf || pstOutputTask->bFenceDone)
        return TRUE;
    pstOutputTask->bFenceDone = MI_SYS_Cmdq_IsSWFenceDone(pstRTInfo->pCmdInf, pstOutputTask->u16SWKickOffFence);
    return pstOutputTask->bFenceDone;
}

static inline MI_U32 _MI_SYS_Pass_GetDirectBufSize(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId, MI_BOOL bInputPort)
{
    MI_U32 u32Size = 0;
    MI_SYS_BufConf_t *pstBufConf;

    if (bInputPort)
        pstBufConf = &pstDirectBufTask->stInputPortBufConf[u32PortId];
    else
        pstBufConf = &pstDirectBufTask->stOutputPortBufConf[u32PortId];
    MI_SYS_BUG_ON(1085, !pstBufConf);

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

static inline void _MI_SYS_Pass_FillDirectBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bInputPort, MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId)
{
    MI_PHY phyCurAddr = 0;

    MI_SYS_BUG_ON(1102, !pstBufInfo);
    MI_SYS_BUG_ON(1103, !pstDirectBufTask);
    phyCurAddr = _MI_SYS_Pass_GetDirectBufPhyAddr(pstDirectBufTask, u32PortId, bInputPort);
    if (bInputPort)
        MI_SYS_Buf_MgrFillBufinfo(pstBufInfo, &pstDirectBufTask->stInputPortBufConf[u32PortId], NULL, &phyCurAddr, 1);
    else
        MI_SYS_Buf_MgrFillBufinfo(pstBufInfo, &pstDirectBufTask->stOutputPortBufConf[u32PortId], NULL, &phyCurAddr, 1);
}

static inline MI_SYS_FrameData_PhySignalType _MI_SYS_Pass_GetFramePhySignalType(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_Allocator_t **ppstHWRingBufCusBufAllocator)
{
    struct CamOsListHead_t *pos;
    MI_SYS_FrameData_PhySignalType ePhySignalType = NORMAL_FRAME_DATA;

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
                DBG_ERR(1142, "Please configure the HW ring private Pool !!!\n");
            break;
        }
    }
    return ePhySignalType;
}

static inline void _MI_SYS_Pass_SetBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear)
{
    if (bClear)
        pstDstConf->bClearPadding |= 0x10;
}

MI_SYS_DirectBufInfo_t *MI_SYS_Pass_FindDirectBufInfoByAddr(MI_BOOL bInputPortId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo)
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
            MI_SYS_BUG(1198);
            break;
    }
    u32SeqNum = pstBufInfo->u32SequenceNumber;

    CamOsMutexLock(&g_miSysDirectBufInfoListMute);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_miSysDirectBufInfoList)
    {
        MI_PHY phyCurAddr;

        pstDirectBufInfo = CAM_OS_CONTAINER_OF(pos, MI_SYS_DirectBufInfo_t, list_in_DirectInfoQueue);
        MI_SYS_BUG_ON(1207, pstDirectBufInfo->u32MagicNumber != __MI_SYS_DIRECTBUF_MAGIC_NUM__);
        phyCurAddr = _MI_SYS_Pass_GetDirectBufPhyAddr(&pstDirectBufInfo->stDirectBufTask, u32PortId, bInputPortId);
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

    MI_SYS_BUG_ON(1225, !pstInputPort);
    MI_SYS_BUG_ON(1226, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    pstDirectBufInfo = MI_SYS_Pass_FindDirectBufInfoByAddr(TRUE, pstInputPort->u32PortId, &pstBufRef->bufinfo);
    if (!pstDirectBufInfo)
    {
        DBG_WRN(1251, "direct buf has been free ?\n");
        return;
    }

    if (CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0)
    {
        if (pstDirectBufInfo->bBlock)
        {
            CamOsConditionWakeUpAll(&pstDirectBufInfo->pstDevPass->directbuftask_waitqueue);
        }
        else
        {
            MI_SYS_BUG_ON(1240, CamOsAtomicDecReturn(&pstInputPort->pstChnPass->atomDoDirectCnt) < 0);
            CamOsMutexLock(&g_miSysDirectBufInfoListMute);
            CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
            CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
            CamOsMemRelease(pstDirectBufInfo);
        }
    }
}

static void _MI_SYS_Pass_OutputPortDirectBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(1259, !pstOutputPort);
    MI_SYS_BUG_ON(1260, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    pstDirectBufInfo = MI_SYS_Pass_FindDirectBufInfoByAddr(FALSE, pstOutputPort->u32PortId, &pstBufRef->bufinfo);
    if (!pstDirectBufInfo)
    {
        DBG_WRN(1285, "direct buf has been free ?\n");
        return;
    }

    if (CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0)
    {
        if (pstDirectBufInfo->bBlock)
        {
            CamOsConditionWakeUpAll(&pstDirectBufInfo->pstDevPass->directbuftask_waitqueue);
        }
        else
        {
            MI_SYS_BUG_ON(1274, CamOsAtomicDecReturn(&pstOutputPort->pstChnPass->atomDoDirectCnt) < 0);
            CamOsMutexLock(&g_miSysDirectBufInfoListMute);
            CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
            CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
            CamOsMemRelease(pstDirectBufInfo);
        }
    }
}

static inline MI_S32 _MI_SYS_Pass_InsertDirectBufinfo(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_DirectBufInfo_t *pstDirectBufInfo)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_Ref_t *pastBufRefTemp[2] = {NULL};
    MI_U32 u32InputPortId;
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    pstDevPass = pstChnPass->pstDevPass;
    CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    for (u32InputPortId = 0; u32InputPortId < pstChnPass->u32InputPortNum; u32InputPortId++)
    {
        if (!_MI_SYS_Pass_GetDirectBufPhyAddr(&pstDirectBufInfo->stDirectBufTask, u32InputPortId, TRUE))
            continue;

        pstInputPort = &pstChnPass->pstInputPorts[u32InputPortId];
        pBufAllocation = gp_miSysPstDirectBufAllocator->ops->alloc(gp_miSysPstDirectBufAllocator, "directbuf_in",
                                                                   &pstDirectBufInfo->stDirectBufTask.stInputPortBufConf[u32InputPortId], &pstInputPort->stInputBufExtraConf, NULL);
        if (!pBufAllocation)
            continue;

        pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, &pstDirectBufInfo->stDirectBufTask.stInputPortBufConf[u32InputPortId], _MI_SYS_Pass_InputPortDirectBufRefRelFunc,
                                            pstInputPort, pstChnPass->pstDevChn->u32ChannelId);
        if (!pstBufRef)
        {
            DBG_ERR(1319, "create bufref fail\n");
            pBufAllocation->ops.OnRelease(pBufAllocation);
            CamOsAtomicIncReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
            while (u32InputPortId--)
            {
                pstBufRef = pastBufRefTemp[u32InputPortId];
                if (pstBufRef)
                {
                    CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                    CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
                    MI_SYS_Buf_ReleaseBufref(pstBufRef);
                    pastBufRefTemp[u32InputPortId] = NULL;
                }
            }
            CamOsAtomicDecReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
            s32Ret = MI_ERR_SYS_FAILED;
            break;
        }

        pastBufRefTemp[u32InputPortId] = pstBufRef;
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

    if (CamOsAtomicRead(&pstDirectBufInfo->s32DirectBufInfoRefCnt) > 0)
    {
        pstDevPass->bNewEvent = TRUE;
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
    }
    return s32Ret;
}

static inline MI_SYS_BufInfo_t *_MI_SYS_Pass_GetDircetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_DirectBufInfo_t *pstDirectBufInfo)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;
    MI_U32 u32OutputPortId = pstOutputPort->u32PortId;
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
                                        pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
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
    MI_BOOL bBlock = s32TimeOutMs != 0;
    static MI_U32 u32SeqNum = 0;

    DBG_ENTER(1410, "");
    pstModDev = (MI_SYS_ModDev_t *)pstDirectBufTask->miSysDrvHandle;
    MI_SYS_BUG_ON(1412, !pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    pstChnPass = &pstModDev->astDevChn[pstDirectBufTask->u32ChnId].astChnPass[pstDirectBufTask->u32PassId];
    MI_SYS_BUG_ON(1414, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    pstDevPass = &pstModDev->pstDevPasses[pstDirectBufTask->u32PassId];

    pstDirectBufInfo = CamOsMemAlloc(sizeof(MI_SYS_DirectBufInfo_t));
    if (!pstDirectBufInfo)
    {
        DBG_ERR(1420, "alloc MI_SYS_DirectBufInfo_t fail\n");
        return MI_ERR_SYS_NOMEM;
    }

    pstDirectBufInfo->u32MagicNumber = __MI_SYS_DIRECTBUF_MAGIC_NUM__;
    pstDirectBufInfo->pstDevPass = pstDevPass;
    memcpy(&pstDirectBufInfo->stDirectBufTask, pstDirectBufTask, sizeof(MI_SYS_DirectBufTask_t));
    if (!pstDirectBufTask->u32InputPortCnt)
        pstDirectBufInfo->eInputTaskStatus = E_MI_SYS_TASK_DONE;
    if (!pstDirectBufTask->u32OutputPortCnt)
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

    pstDirectBufInfo->bBlock = bBlock;
    CamOsAtomicIncReturn(&pstChnPass->atomDoDirectCnt);
    ret = _MI_SYS_Pass_InsertDirectBufinfo(pstChnPass, pstDirectBufInfo);
    if (ret == MI_SUCCESS)
    {
        if (!bBlock)
            return MI_SUCCESS;

        do
        {
            CamOsConditionTimedWait(&pstDevPass->directbuftask_waitqueue, CamOsAtomicRead(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0, 100);
        } while (CamOsAtomicRead(&pstDirectBufInfo->s32DirectBufInfoRefCnt) > 0);

        if (pstDirectBufInfo->eInputTaskStatus != E_MI_SYS_TASK_DONE || pstDirectBufInfo->eOutputTaskStatus != E_MI_SYS_TASK_DONE)
            ret = MI_ERR_SYS_FAILED;
    }

    MI_SYS_BUG_ON(1503, CamOsAtomicDecReturn(&pstChnPass->atomDoDirectCnt) < 0);
    CamOsMutexLock(&g_miSysDirectBufInfoListMute);
    CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
    CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
    CamOsMemRelease(pstDirectBufInfo);
    return ret;
}

inline void MI_SYS_Pass_OutputPortOnBufRefRelFunc(MI_SYS_Buf_Ref_t *pstBufRef, void *pCBData)
{
    MI_U32 u32Val;
    MI_SYS_OutputPort_t *pstOutputPort = (MI_SYS_OutputPort_t *)pCBData;

    MI_SYS_BUG_ON(1517, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    u32Val = CamOsAtomicDecReturn(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
    if (u32Val == 0)
        CamOsConditionWakeUpAll(&pstOutputPort->stTcondWaitBufClear);
}

static inline MI_SYS_BufInfo_t *_MI_SYS_Pass_GetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl)
{
    int iValidFifoCnt;
    MI_SYS_DevChn_t *pstDevChn;
    struct CamOsListHead_t *pos;
    MI_SYS_BufferAllocation_t *pBufAllocation = NULL;
    MI_SYS_Buf_Ref_t *pstBufRef = NULL;
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_BOOL bUseGlobalSequenceNumber = FALSE;
    MI_BOOL bSideBandMsgSetted = FALSE;
    MI_U64 u64SidebandMsg = 0;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SYS_FrameData_PhySignalType ePhySignalType;

    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    _MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstOutputPort->stUserOutPutBufExtraRequirements);
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    pstOutputPort->u32GetTotalCnt++;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(1555, !pstCurInputPort || pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(1556, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            bUseGlobalSequenceNumber = TRUE;
        }
        else if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            bUseGlobalSequenceNumber = TRUE;
            bNeedAllocBuf = TRUE;
            break;
        }
        else if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            bNeedAllocBuf = TRUE;
            break;
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt) >= pstOutputPort->pstChnPass->u8MaxEnqueueTasks && !bNeedAllocBuf)
        return NULL;

    if (!bNeedAllocBuf)
    {
        if (pstOutputPort->u32OutputPortBufCntQuota == 0)
        {
            DBG_WRN(1581,
                    "eModuleId:%d, u32DevId:%d, u32PortId:%d, u32OutputPortBufCntQuota %d \n"
                    "Don't use SetChnOutputPortDepth(0,0), and to use SetChnOutputPortDepth(0, 4).\n",
                    pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u32DevId, pstOutputPort->u32PortId,
                    pstOutputPort->u32OutputPortBufCntQuota);
        }
        MI_SYS_BUG_ON(1587, pstOutputPort->u32OutputPortBufCntQuota == 0);

        if (CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf) >= pstOutputPort->u32OutputPortBufCntQuota)
        {
            if (MI_SYS_Cmd_NeedFRC(pstDevChn->pstModDev->eModuleId, pstDevChn->pstModDev->u32DevId, pstDevChn->u32ChannelId, pstOutputPort->pstDevPass->s32PassId,
                                   pstOutputPort->u32PortId, 1))
                MI_SYS_Cmd_BufInfo(pstOutputPort, NULL, (const MI_U8 *)"Total Used Buffer >= Total Output Port Buffer Quota-->");
            return NULL;
        }
    }

    iValidFifoCnt = pstOutputPort->u32UsrFifoCount - CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
    if (iValidFifoCnt > 0)
    {
        if (pstOutputPort->pstUserPort)
        {
            if (MI_SYS_Frc_RcAcceptBufAlloc(pstOutputPort->pstUserPort))
            {
                MI_SYS_Frc_StepRcBufAlloc(pstOutputPort->pstUserPort);
                bNeedAllocBuf = TRUE;
            }
            else if (!bNeedAllocBuf)
            {
                MI_SYS_Frc_StepRcBufDispatch(pstOutputPort->pstUserPort);
                MI_SYS_Frc_StepRcBufAlloc(pstOutputPort->pstUserPort);
            }
        }
        else if (iValidFifoCnt - pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count > 0 || !pstOutputPort->bUserFIFOBlockMode)
        {
            bNeedAllocBuf = TRUE;
        }
    }

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    MI_SYS_Frc_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_APPLY);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON(1643, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
        if (MI_SYS_Frc_RcAcceptBufAlloc(pstCurInputPort))
        {
            bNeedAllocBuf = TRUE;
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
        if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            _MI_SYS_IMPL_MergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
            pstOutputPort->bClearWholeBuf |= pstCurInputPort->bClearWholeBuf;
        }
    }

    if (!bNeedAllocBuf)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            MI_SYS_Frc_StepRcBufDispatch(pstCurInputPort);
            MI_SYS_Frc_StepRcBufAlloc(pstCurInputPort);
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        *pbBlockedByRateCtrl = !CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) || pstOutputPort->pstDevPass->u32InputPortNum;
        return NULL;
    }

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_Frc_StepRcBufAlloc(pstCurInputPort);
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    *pbBlockedByRateCtrl = FALSE;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        mi_sys_Allocator_t *pstHWRingBufCusBufAllocator = NULL;

        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        ePhySignalType = _MI_SYS_Pass_GetFramePhySignalType(pstOutputPort, &pstHWRingBufCusBufAllocator);
        _MI_SYS_Pass_SetBufClearFlag(&stBufExtraConf, pstOutputPort->bClearWholeBuf);
        if (ePhySignalType == REALTIME_FRAME_DATA)
        {
            pstBufRef = MI_SYS_Buf_CreateRealtimeBufref(pstBufConfig, MI_SYS_Pass_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                                                        &stBufExtraConf);
            if (!pstBufRef)
            {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                DBG_ERR(1729, "Create RealTime Meta Data Buffer Reference Faild\n");
                return NULL;
            }
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            goto GOT_BUF;
        }
        else if (ePhySignalType == RINGBUF_FRAME_DATA)
        {
            if (pstHWRingBufCusBufAllocator)
                pBufAllocation = pstHWRingBufCusBufAllocator->ops->alloc(pstHWRingBufCusBufAllocator, "HWRingBuf", pstBufConfig, &stBufExtraConf, NULL);
            if (!pBufAllocation)
            {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                return NULL;
            }
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            goto CREATE_BUFREF;
        }
        else
        {
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
    {
        mi_sys_Allocator_t *pstMetaAllocator = MI_SYS_Buf_GetGlobalMetaAllocator();

        if (pstMetaAllocator)
            pBufAllocation = pstMetaAllocator->ops->alloc(pstMetaAllocator, "sys-meta", pstBufConfig, &stBufExtraConf, NULL);
        if (!pBufAllocation)
        {
            DBG_ERR(1766, "Get Meta Data Buffer Faild\n");
            return NULL;
        }
    }
    else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        _MI_SYS_Pass_SetBufClearFlag(&stBufExtraConf, pstOutputPort->bClearWholeBuf);
    }

    if (pstOutputPort->pstOutputBufAllocator)
    {
        if (pBufAllocation)
            pBufAllocation->ops.OnRelease(pBufAllocation);
        MI_SYS_SET_BUFFIELD_INFO(pstOutputPort->pstOutputBufAllocator->v2Private, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->pstDevPass->pstModDev);
        pBufAllocation = pstOutputPort->pstOutputBufAllocator->ops->alloc(pstOutputPort->pstOutputBufAllocator, (const char *)pstOutputPort->u8PortBufName, pstBufConfig,
                                                                          &stBufExtraConf, NULL);
        if (!pBufAllocation)
            return NULL;
    }

    if (pstOutputPort->pstCusBufAllocator)
    {
        if (pBufAllocation)
            pBufAllocation->ops.OnRelease(pBufAllocation);
        MI_SYS_SET_BUFFIELD_INFO(pstOutputPort->pstCusBufAllocator->v2Private, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->pstDevPass->pstModDev);
        pBufAllocation = pstOutputPort->pstCusBufAllocator->ops->alloc(pstOutputPort->pstCusBufAllocator, (const char *)pstOutputPort->u8PortBufName, pstBufConfig, &stBufExtraConf,
                                                                       NULL);
        if (!pBufAllocation)
            return NULL;
    }

    if (!pBufAllocation)
    {
        pstBufRef = MI_SYS_Pass_AllocBufDefaultPolicy(pstDevChn, pstBufConfig, &stBufExtraConf, MI_SYS_Pass_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->u8PortBufName);
        if (!pstBufRef)
        {
            CamOsPrintf(KERN_WARNING "Get Buffer Faild, modId=%d, devId=%d, chnId=%d, portId=%d\n", pstDevChn->pstModDev->eModuleId, pstDevChn->pstModDev->u32DevId,
                        pstDevChn->u32ChannelId, pstOutputPort->u32PortId);
            return NULL;
        }
        goto GOT_BUF;
    }

CREATE_BUFREF:
    pstBufRef = MI_SYS_Buf_CreateBufref(pBufAllocation, pstBufConfig, MI_SYS_Pass_OutputPortOnBufRefRelFunc, pstOutputPort, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
    if (!pstBufRef)
    {
        pBufAllocation->ops.OnRelease(pBufAllocation);
        DBG_ERR(1833, "Create BufRef Error in %s\n", __FUNCTION__);
        return NULL;
    }

GOT_BUF:
    MI_SYS_Frc_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
    if (pstBufRef->pstBufAllocation)
    {
        pstBufRef->pstBufAllocation->private1 = pstBufRef->pstBufAllocation->ops.OnRelease;
        pstBufRef->pstBufAllocation->private2 = pstOutputPort;
        pstBufRef->pstBufAllocation->ops.OnRelease = _MI_SYS_Pass_OuputportWrapperAllocationOnRelease;
        CamOsAtomicIncReturn(&pstOutputPort->totalOutputPortInUsedBuf);
        if (pstBufConfig->u32Flags & 0x80000000)
            MI_SYS_Vma_MapKernVa(pstBufRef->pstBufAllocation, &pstBufRef->bufinfo, FALSE);
        MI_SYS_BUG_ON(1865, CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) != 1);
    }
    MI_SYS_BUG_ON(1868, u64SidebandMsg & MI_SYS_SIDEBAND_MSG_ACKED);
    pstBufRef->bufinfo.u64SidebandMsg = u64SidebandMsg;
    pstBufRef->u32ExtFlag = pstBufConfig->u32Flags;
    pstBufRef->u32ChannelId = pstDevChn->u32ChannelId;
    if (bUseGlobalSequenceNumber)
    {
        pstBufRef->bufinfo.u32SequenceNumber = pstOutputPort->pstDevPass->pu32OutputPortsSequenceNumber[pstOutputPort->u32PortId];
        pstOutputPort->pstDevPass->pu32OutputPortsSequenceNumber[pstOutputPort->u32PortId]++;
        if (pstOutputPort->pstDevPass->pu32OutputPortsSequenceNumber[pstOutputPort->u32PortId] == (MI_U32)-1)
            pstOutputPort->pstDevPass->pu32OutputPortsSequenceNumber[pstOutputPort->u32PortId] = 0;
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
        if (!pstAllocation)
        {
            DBG_ERR(1918, "find_allocation_by_pa fail phyAddr=0x%llx\n", u64Data);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        MI_SYS_Mma_ExchangeBufInfo(pstAllocation, v2Private);
    }
    else if (eBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE)
    {
        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
            MI_SYS_BUG_ON(1929, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
            MI_SYS_Chunk_ExchangeBufinfo(&pstMmaAllocator->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (void *)(MI_VIRT)u64Data);
            CAM_OS_LIST_FOR_EACH_SAFE(childpos, childq, &pstMmaAllocator->children_list)
            {
                pstChildAllocator = CAM_OS_CONTAINER_OF(childpos, MI_SYS_Mma_Allocator_t, list);
                MI_SYS_BUG_ON(1934, pstChildAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
                MI_SYS_Chunk_ExchangeBufinfo(&pstChildAllocator->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE, (void *)(MI_VIRT)u64Data);
            }
        }
        CamOsTsemUp(&g_mmaListSemlock);
    }
    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SYS_Pass_CheckBufConfValid(MI_SYS_BufConf_t *pstBufConf)
{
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
            return pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Width != 0 && pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Height != 0
                   && pstBufConf->stMultiPlaneCfg.stFrameCfg.eFrameScanMode < E_MI_SYS_FRAME_SCAN_MODE_MAX
                   && pstBufConf->stMultiPlaneCfg.stFrameCfg.eFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        case E_MI_SYS_BUFDATA_FBC:
            return pstBufConf->stFbcCfg.u16Width != 0 && pstBufConf->stFbcCfg.u16Height != 0 && pstBufConf->stFbcCfg.ePixelFormat < E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        default:
            return FALSE;
    }
}

static MI_S32 _MI_SYS_Pass_PrepareOutputTaskBuf(mi_sys_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig)
{
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_BufConf_t *pstBufConf;
    MI_BOOL bBlockedByRateCtrl = FALSE;
    MI_U32 u32ValidCount = 0;
    MI_U32 i;

    MI_SYS_BUG_ON(2005, !pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    pstChnPass = pstOutputTask->pstChnPass;

    if (pstInputTask && pstChnPass->u32OutputPortNum == 1 && pstOutputTaskBufConfig->bSupportInplaceProcess[0] && pstChnPass->u32InputPortNum == 1
        && pstOutputTaskBufConfig->bNeedAllocOutputBuf[0] && pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0])
    {
        pstBufRef = MI_SYS_Buf_DupBufref(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0], MI_SYS_Buf_Ref_t, bufinfo), MI_SYS_Pass_OutputPortOnBufRefRelFunc,
                                         pstChnPass->pstOutputPorts, pstChnPass->pstDevChn->u32ChannelId);
        if (!pstBufRef)
            return MI_ERR_SYS_NOMEM;
        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[0] = &pstBufRef->bufinfo;
        return MI_SUCCESS;
    }

    for (i = 0; i < pstChnPass->u32OutputPortNum; i++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[i];
        pstBufConf = &pstOutputTaskBufConfig->astOutputPortPerfBufConfig[i];
        MI_SYS_BUG_ON(2030, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        MI_SYS_BUG_ON(2031, pstOutputPort->u32PortId != i || pstOutputPort->pstChnPass != pstChnPass);
        pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[i] = FALSE;
        if (!pstOutputTaskBufConfig->bNeedAllocOutputBuf[i] || !_MI_SYS_Pass_IsOutputPortEnabled(pstOutputPort))
            continue;

        if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) && !pstOutputPort->u32UsrFifoCount && !pstOutputPort->pstDevPass->u32InputPortNum)
        {
            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[i] = TRUE;
            continue;
        }

        if (!_MI_SYS_Pass_CheckBufConfValid(pstBufConf))
        {
            DBG_ERR(2051, "Invalid bufconfig allocated from module%d, pass %d, channel%d, output port %d!\n", pstChnPass->pstDevChn->pstModDev->eModuleId, pstChnPass->s32PassId,
                    pstOutputTask->stOutputTaskInfo.u32ChnId, i);
            for (i = 0; i < pstChnPass->u32OutputPortNum; i++)
            {
                if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
                {
                    _MI_SYS_Pass_OutputPortRewindBuf(CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo),
                                                     pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
                    pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = NULL;
                }
                pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[i] = FALSE;
            }
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }

        if (!pstOutputTask->stOutputTaskInfo.bDirectOutputTask)
        {
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = _MI_SYS_Pass_GetOutputPortBuf(pstOutputPort, pstBufConf, &bBlockedByRateCtrl);
            CamOsTsemDown(&pstOutputPort->stPortSateSemlock);
            if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
            {
                CamOsAtomicIncReturn(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
                if (!_MI_SYS_Pass_IsOutputPortEnabled(pstOutputPort))
                {
                    _MI_SYS_Pass_OutputPortRewindBuf(CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo),
                                                     pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
                    pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = NULL;
                }
            }
            CamOsTsemUp(&pstOutputPort->stPortSateSemlock);
        }
        else
        {
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = _MI_SYS_Pass_GetDircetOutputPortBuf(pstOutputPort, pstOutputTask->pstDirecBufInfo);
            bBlockedByRateCtrl = FALSE;
        }

        pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[i] = bBlockedByRateCtrl;
        if (pstOutputPort->bEnableLowLatency)
        {
            pstOutputTask->stOutputTaskInfo.au32LowLatenyParam[i] = pstOutputPort->u32LowLatencyParam;
            CAM_OS_SET_BIT(i, pstOutputTask->stOutputTaskInfo.bPartialDone);
        }

        if (bBlockedByRateCtrl)
        {
            MI_SYS_BUG_ON(2088, pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]);
        }
        else
        {
            if (!pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
                continue;
            pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo);
            MI_SYS_BUG_ON(2094, pstBufRef->u32ChannelId != pstChnPass->pstDevChn->u32ChannelId);
        }
        u32ValidCount++;
    }

    return u32ValidCount ? MI_SUCCESS : MI_ERR_SYS_NOMEM;
}

static MI_S32 _MI_SYS_Pass_FinishAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U32 i;

    MI_SYS_BUG_ON(2128, !pstInternalOutputTask->pstDevPass || pstInternalOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask)
        MI_SYS_InferGraph_Finish_Output_Task(pstRTInfo, pstInternalOutputTask);

    for (i = 0; i < pstInternalOutputTask->pstChnPass->u32OutputPortNum; i++)
    {
        if (!pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
            continue;
        pstBufRef = CAM_OS_CONTAINER_OF(pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo);
        if (pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[i])
            _MI_SYS_Pass_OutputPortRewindBuf(pstBufRef, pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask);
        else
            _MI_SYS_Pass_OutputPortFinishBuf(pstInternalOutputTask, pstBufRef);
    }

    MI_SYS_POISON(2157, pstInternalOutputTask);
    CamOsMemCacheFree(&g_miSysOutputtaskinfoCachep, pstInternalOutputTask);
    return MI_SUCCESS;
}

inline MI_S32 MI_SYS_Pass_DropAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_S32 ret;
    MI_U32 i;

    MI_SYS_BUG_ON(2168, !pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstOutputTask->pstDevPass->u32OutputPortNum; i++)
    {
        if (!pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i])
            continue;
        pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo);
        ret = _MI_SYS_Pass_OutputPortRewindBuf(pstBufRef, pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
        MI_SYS_BUG_ON(2183, ret != MI_SUCCESS);
        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = NULL;
    }

    MI_SYS_InferGraph_Finish_Output_Task(pstRTInfo, pstOutputTask);
    MI_SYS_POISON(2190, pstOutputTask);
    CamOsMemCacheFree(&g_miSysOutputtaskinfoCachep, pstOutputTask);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_Pass_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_U32 i;

    MI_SYS_BUG_ON(2201, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstInputTask->pstDevPass->u32InputPortNum; i++)
    {
        if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
            _MI_SYS_Pass_InputPortFinishBuf(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo));
    }

    MI_SYS_POISON(2218, pstInputTask);
    CamOsMemCacheFree(&g_miSysInputtaskinfoCachep, pstInputTask);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_Pass_RewindAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 ret;
    MI_U32 i;

    MI_SYS_BUG_ON(2229, !pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    for (i = 0; i < pstInputTask->pstDevPass->u32InputPortNum; i++)
    {
        if (!pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i])
            continue;
        ret = MI_SYS_Pass_InputPortRewindBuf(CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_Buf_Ref_t, bufinfo),
                                             pstInputTask->stInputTaskInfo.bDirectInputTask);
        MI_SYS_BUG_ON(2243, ret != MI_SUCCESS);
    }

    MI_SYS_POISON(2246, pstInputTask);
    CamOsMemCacheFree(&g_miSysInputtaskinfoCachep, pstInputTask);
    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SYS_Pass_IsInputPortInInputTask(MI_SYS_InputPort_t *pstInputPort, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_SYS_BUG_ON(2257, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2259, !pstInputPort->pstDevPass || pstInputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2261, !pstInputPort->pstDevPass->pstModDev || pstInputPort->pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return pstInputTask->stInputTaskInfo.pastInputPortBufInfo[pstInputPort->u32PortId] && pstInputTask->pstChnPass == pstInputPort->pstChnPass;
}

static inline MI_BOOL _MI_SYS_Pass_IsOutputPortInOutputTask(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BUG_ON(2278, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(2280, !pstOutputPort->pstDevPass || pstOutputPort->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    MI_SYS_BUG_ON(2282, !pstOutputPort->pstDevPass->pstModDev || pstOutputPort->pstDevPass->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstOutputPort->u32PortId] && pstOutputTask->pstChnPass == pstOutputPort->pstChnPass;
}

inline void MI_SYS_Pass_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTmpOutputTask;
    MI_SYS_ChnPass_t *pstChnPass;

    if (pstRTInfo->bMainWorkerThread && pstDevPass->async_output_thread_handle)
        return;
    if (CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
        return;

    CamOsTsemDown(&pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurOutputTask, pstTmpOutputTask, &pstDevPass->output_finished_tasklist, list_in_work_queue)
    {
        if (u32TargetChannelId != (MI_U32)-1 && u32TargetChannelId != pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId)
            continue;
        pstChnPass = pstCurOutputTask->pstChnPass;
        CAM_OS_LIST_DEL(&pstCurOutputTask->list_in_work_queue);
        _MI_SYS_Pass_FinishAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
        MI_SYS_InferGraph_ProcessChnPassNextInqueueTasks(pstRTInfo, pstChnPass);
    }
    CamOsTsemUp(&pstDevPass->output_task_semlock);
}

static inline MI_BOOL _MI_SYS_Pass_InputTaskMayHang(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_U32 u32Timeout;

    if (pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS)
        u32Timeout = CamOsMsToJiffies(pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS);
    else
        u32Timeout = 2 * CamOsGetHz();
    return CamOsJiffiesDiff(pstInputTask->vEnqueueJiffies, CamOsGetJiffies()) > u32Timeout;
}

static inline MI_BOOL _MI_SYS_Pass_OutputTaskMayHang(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32Timeout;

    if (pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS)
        u32Timeout = CamOsMsToJiffies(pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS);
    else
        u32Timeout = 5 * CamOsGetHz();
    return CamOsJiffiesDiff(pstOutputTask->vEnqueueJiffies, CamOsGetJiffies()) > u32Timeout;
}

static inline MI_BOOL _MI_SYS_Pass_TryDequeueInputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTmpInputTask;
    MI_SYS_Cmdq_Info_t *pstCmdqInfo = pstRTInfo->pCmdInf;
    mi_sys_TaskStatus_e eTaskStatus;
    mi_sys_TaskStatus_e eTmpStatus;
    MI_U16 u16LastFence = 0xffff;
    MI_BOOL bHaveResetDev = FALSE;
    MI_BOOL bDidWork = FALSE;

    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
    CamOsTsemDown(&pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurInputTask, pstTmpInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue)
    {
        if (pstRTInfo->pCmdInf && pstRTInfo->pCmdInf->u16CmdqResetCount != pstCurInputTask->u16CmdqResetCount && pstRTInfo->pCmdInf == pstCurInputTask->pKickoffCmdInf && !bHaveResetDev)
        {
            if (pstDevPass->stPassOpsInfo.OnResetDevPass)
                pstDevPass->stPassOpsInfo.OnResetDevPass(pstDevPass->pstModDev, _MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->pstModDev->pUsrData);
            _MI_SYS_Pass_ForceDropAllBufInQueue(pstRTInfo, pstDevPass);
            bHaveResetDev = TRUE;
        }

        if (u16LastFence != 0xffff && !pstCurInputTask->bFenceDone && !_MI_SYS_Cmdq_IsFenceGe(pstCurInputTask->u16SWKickOffFence, u16LastFence))
        {
            DBG_WRN(2384, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n", pstRTInfo->comm_name,
                    pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                    pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId, u16LastFence, pstCurInputTask->u16SWKickOffFence);
        }
        u16LastFence = pstCurInputTask->u16SWKickOffFence;

        if (!_MI_SYS_Pass_IsInputTaskCMDQDone(pstRTInfo, pstCurInputTask))
        {
            if (CamOsJiffiesDiff(pstCurInputTask->vLastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                DBG_WRN(2402, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask's fence is not finished more than %dms\n", pstRTInfo->comm_name,
                        pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                        pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->vEnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->vLastWarningJiffies = CamOsGetJiffies();
            }
            if (!_MI_SYS_Pass_InputTaskMayHang(pstCurInputTask))
                continue;
            if (CamOsJiffiesDiff(pstCurInputTask->vLastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                _MI_SYS_Pass_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->vLastWarningJiffies = CamOsGetJiffies();
            }
        }

        MI_SYS_PERF_CALL(2440, E_MI_SYS_CHNOPS_CHECK_INPUTTASK, pstCurInputTask->pstChnPass,
                         eTaskStatus = pstDevPass->stPassOpsInfo.CheckInputTaskStatus(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurInputTask->stInputTaskInfo,
                                                                                      CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->vEnqueueJiffies, CamOsGetJiffies())),
                                                                                      pstDevPass->pstModDev->pUsrData));
        pstCurInputTask->pstChnPass->pstDevChn->au32CheckInputTaskCnt[eTaskStatus % 5]++;

        if (eTaskStatus == E_MI_SYS_TASK_RUNING)
        {
            if (CamOsJiffiesDiff(pstCurInputTask->vLastWarningJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                if (pstDevPass->pstModDev->eModuleId != E_MI_MODULE_ID_DISP)
                {
                    DBG_WRN(2466, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask CheckInputTaskStatus failed more than %dms,total pending task%d\n", pstRTInfo->comm_name,
                            pstCurInputTask->pstDevPass->pstModDev->eModuleId, pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                            pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->vEnqueueJiffies, CamOsGetJiffies())));
                }
                if (pstCurInputTask->pKickoffCmdInf)
                    _MI_SYS_Pass_DebugDumpInputTaskFence(pstDevPass);
                pstCurInputTask->vLastWarningJiffies = CamOsGetJiffies();
            }
            continue;
        }

        CAM_OS_LIST_DEL(&pstCurInputTask->list_in_work_queue);
        MI_SYS_PERF_CALL(2485, E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK, pstCurInputTask->pstChnPass,
                         eTmpStatus = pstDevPass->stPassOpsInfo.DequeueInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurInputTask->stInputTaskInfo,
                                                                                 pstDevPass->pstModDev->pUsrData));
        if (eTmpStatus != E_MI_SYS_TASK_DONE)
            eTaskStatus = eTmpStatus;
        pstCurInputTask->pstChnPass->pstDevChn->au32DeqInputTaskCnt[eTmpStatus]++;
        if (pstCurInputTask->pstDirecBufInfo)
            pstCurInputTask->pstDirecBufInfo->eInputTaskStatus = eTaskStatus;
        if (eTaskStatus == E_MI_SYS_TASK_DONE || eTaskStatus == E_MI_SYS_TASK_DROP)
            _MI_SYS_Pass_FinishAndReleaseInputTask(pstCurInputTask);
        else
            _MI_SYS_Pass_RewindAndReleaseInputTask(pstCurInputTask);
        bDidWork = TRUE;
    }
    CamOsTsemUp(&pstDevPass->input_task_semlock);
    pstRTInfo->pCmdInf = pstCmdqInfo;
    return bDidWork;
}

static void _MI_SYS_Pass_CheckSwitchCmdqNolock(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush)
{
    MI_SYS_Cmdq_Info_t *pstCmdqInfo;
    MI_VIRT vBeginJiffies;

    if (pstDevPass->pstLastCmdQ == pstRTInfo->pCmdInf && !bForceFlush)
        return;

    vBeginJiffies = CamOsGetJiffies();
    pstCmdqInfo = pstRTInfo->pCmdInf;
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
    while (!CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
    {
        MI_SYS_Pass_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
        MI_SYS_Pass_FinishOutputTasks(pstRTInfo, pstDevPass, -1);
        CamOsMsSleep(1);
        if (CamOsGetJiffies() - vBeginJiffies >= CamOsGetHz())
        {
            DBG_ERR(2547, "abnormal (dev pass module id[%u] dev id[%u] pass id[%u]) flush input/output task queue more than 1 second!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);
            vBeginJiffies = CamOsGetJiffies();
        }
    }
    pstRTInfo->pCmdInf = pstCmdqInfo;
    MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
    pstDevPass->pstLastCmdQ = MI_SYS_Cmdq_DupCMDQ(pstRTInfo->pCmdInf);
}

static inline void _MI_SYS_Pass_CheckTaskStatus(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    if (pstDevPass->pstLastCmdQ == pstRTInfo->pCmdInf)
        return;
    CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
    _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, pstRTInfo, FALSE);
    CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
}

static inline MI_BOOL _MI_SYS_Pass_AddDevPassToLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_SYS_DevPass_t *pstDevPass = pstInputTask->pstChnPass->pstDevPass;

    if (CAM_OS_LIST_EMPTY(&pstDevPass->listhead_in_later_barrier_list))
    {
        CAM_OS_LIST_ADD_TAIL(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass);
        pstDevPass->pstLastNeedToBarrierChnPass = pstInputTask->pstChnPass;
        pstDevPass->pstLoggedRT = pstRTInfo;
    }
    else
    {
        if (!_MI_SYS_InferGraph_PosInList(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass))
        {
            DBG_ERR(2596, "Last logged in RT%px(%s), current RT%px(%s)\n", pstDevPass->pstLoggedRT, pstDevPass->pstLoggedRT ? pstDevPass->pstLoggedRT->comm_name : "", pstRTInfo, pstRTInfo->comm_name);
            if (pstDevPass->pstLoggedRT)
                DBG_ERR(2600, "  Tracked by  RT%px %d\n", pstDevPass->pstLoggedRT,
                        _MI_SYS_InferGraph_PosInList(&pstDevPass->listhead_in_later_barrier_list, &pstDevPass->pstLoggedRT->list_of_later_barrier_devpass));
            MI_SYS_BUG(2604);
        }
        MI_SYS_BUG_ON(2606, !pstDevPass->pstLastNeedToBarrierChnPass);
        MI_SYS_PERF_CALL(2607, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstInputTask->pstChnPass,
                         pstDevPass->stPassOpsInfo.BarrierInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->pstLastBarrierInputTaskInfo,
                                                                    pstDevPass->pstLastBarrierOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_BUG_ON(2612, !pstDevPass->pstLastNeedToBarrierChnPass || pstDevPass->pstLastNeedToBarrierChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        pstDevPass->pstLastNeedToBarrierChnPass = pstInputTask->pstChnPass;
    }
    pstDevPass->pstLastBarrierInputTaskInfo = &pstInputTask->stInputTaskInfo;
    pstDevPass->pstLastBarrierOutputTaskInfo = NULL;
    return TRUE;
}

static inline void _MI_SYS_Pass_RemoveDevPassFromLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_DevPass_t *pstDevPass = pstChnPass->pstDevPass;

    if (!_MI_SYS_InferGraph_PosInList(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass))
    {
        DBG_ERR(2636, "Last logged in RT%px(%s), current RT%px(%s)\n", pstDevPass->pstLoggedRT, pstDevPass->pstLoggedRT ? pstDevPass->pstLoggedRT->comm_name : "", pstRTInfo, pstRTInfo->comm_name);
        if (pstDevPass->pstLoggedRT)
            DBG_ERR(2640, "  Tracked by  RT%px %d\n", pstDevPass->pstLoggedRT,
                    _MI_SYS_InferGraph_PosInList(&pstDevPass->listhead_in_later_barrier_list, &pstDevPass->pstLoggedRT->list_of_later_barrier_devpass));
        MI_SYS_BUG(2644);
    }
    MI_SYS_BUG_ON(2646, pstDevPass->pstLoggedRT != pstRTInfo || pstDevPass->pstLastNeedToBarrierChnPass != pstChnPass);
    CAM_OS_LIST_DEL_INIT(&pstDevPass->listhead_in_later_barrier_list);
    pstDevPass->pstLastNeedToBarrierChnPass = NULL;
    pstDevPass->pstLoggedRT = NULL;
}

static inline MI_U16 _MI_SYS_Pass_GetNextSWFence(mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    if (!pstRTInfo->pCmdInf)
        return 0xffff;
    return _MI_SYS_Cmdq_GetNextSwFence(pstRTInfo->pCmdInf);
}

static inline mi_sys_TaskStatus_e _MI_SYS_Pass_KickOffInputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask = NULL;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_BufInfo_t *pstBufInfo;
    mi_sys_TaskPrepareRes_e ePrepareRes;
    mi_sys_TaskStatus_e eStatus;
    MI_BOOL bNeedOutputBuf = FALSE;
    MI_U32 u32MaxValidPortNum = 0;
    MI_BOOL bNeedSram;
    MI_BOOL bUsePreDevBuf;
    MI_U32 u32SramSize;
    MI_S32 ret;
    MI_U32 i;

    _MI_SYS_Pass_CheckTaskStatus(pstDevPass, pstRTInfo);
    if (!pstInputTask->pstChnPass->pstDevChn->bChnEnable)
        return E_MI_SYS_TASK_DROP;

    pstOutputTaskBufConfig = CamOsMemAlloc(sizeof(mi_sys_ChnTaskOutBufConfig_t));
    if (!pstOutputTaskBufConfig)
    {
        DBG_ERR(2688, "fail to alloc mem\n");
        return E_MI_SYS_TASK_DROP;
    }
    memset(pstOutputTaskBufConfig, 0, sizeof(mi_sys_ChnTaskOutBufConfig_t));

    MI_SYS_PERF_CALL(2693, E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK, pstInputTask->pstChnPass,
                     ePrepareRes = pstDevPass->stPassOpsInfo.OnPreProcessInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo, pstOutputTaskBufConfig,
                                                                                   pstDevPass->pstModDev->pUsrData));
    if (ePrepareRes == E_MI_SYS_TASK_PREPARE_SUCCESS || CamOsJiffiesDiff(pstInputTask->pstChnPass->vLastSuccessPreProcessInputTaskJiffies, CamOsGetJiffies()) >= CamOsGetHz())
        pstInputTask->pstChnPass->vLastSuccessPreProcessInputTaskJiffies = CamOsGetJiffies();
    pstInputTask->pstChnPass->pstDevChn->au32PreTaskCnt[ePrepareRes & 3]++;

    if (ePrepareRes == E_MI_SYS_TASK_PREPARE_BUSY)
    {
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto exit;
    }
    if (ePrepareRes == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
        eStatus = E_MI_SYS_TASK_DROP;
        goto exit;
    }
    if (ePrepareRes != E_MI_SYS_TASK_PREPARE_SUCCESS)
    {
        CamOsMemRelease(pstOutputTaskBufConfig);
        MI_SYS_BUG(2732);
    }

    for (i = 0; i < pstDevPass->u32OutputPortNum; i++)
    {
        if (pstOutputTaskBufConfig->bNeedAllocOutputBuf[i])
        {
            bNeedOutputBuf = TRUE;
            u32MaxValidPortNum = i + 1;
        }
    }

    if (pstDevPass->pstModDev->astModuleDevOps.onConfigSramBuf && mi_sys_IsSupportDynamicSram())
    {
        bNeedSram = FALSE;
        bUsePreDevBuf = FALSE;
        u32SramSize = 0;
        pstDevPass->pstModDev->astModuleDevOps.onConfigSramBuf(pstDevPass->pstModDev, pstDevPass->pstModDev->u32DevId, &bNeedSram, &u32SramSize, &bUsePreDevBuf);
        if (bNeedSram)
        {
            if (MI_SYS_Sram_PreAllocBuf(pstDevPass->pstModDev, u32SramSize, FALSE) != MI_SUCCESS)
            {
                eStatus = E_MI_SYS_TASK_RETRY_LATER;
                goto exit;
            }
            if (!bNeedOutputBuf)
            {
                pstInputTask->stInputTaskInfo.eRam = pstDevPass->pstModDev->stDevSramInfo.eSram;
                pstInputTask->stInputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevSramInfo.phySramAddr;
                pstInputTask->stInputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevSramInfo.u32SramSize;
            }
        }
        else if (pstDevPass->pstModDev->stDevSramInfo.bIsAllocDev)
        {
            MI_SYS_Sram_FreeBuf(pstDevPass->pstModDev, TRUE);
        }

        if (bUsePreDevBuf)
        {
            for (i = 0; i < pstInputTask->pstChnPass->u32InputPortNum; i++)
            {
                pstInputPort = &pstInputTask->pstChnPass->pstInputPorts[i];
                MI_SYS_BUG_ON(2785, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
                MI_SYS_BUG_ON(2786, pstInputPort->u32PortId != i || pstInputPort->pstChnPass != pstInputTask->pstChnPass);
                if ((pstInputPort->eBindType != E_MI_SYS_BIND_TYPE_REALTIME && pstInputPort->eBindType != E_MI_SYS_BIND_TYPE_HW_RING) || !pstInputPort->pstBindPeerOutputPort)
                    continue;

                if (MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_CHANGE_BUF_SIZE)
                {
                    eStatus = E_MI_SYS_TASK_RETRY_LATER;
                    goto exit;
                }
                if (pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSram != MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.eSram
                    || pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr != MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.phySramAddr
                    || pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize != MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.u32SramSize)
                {
                    CamOsTsemDown(&g_miSysGlobalSramInfo);
                    MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.pstShareSramDev = pstInputPort->pstDevPass->pstModDev;
                    pstInputPort->pstDevPass->pstModDev->stDevSramInfo.pstShareSramDev = MI_SYS_PEER_DEV(pstInputPort);
                    pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSram = MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.eSram;
                    pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr = MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.phySramAddr;
                    pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize = MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.u32SramSize;
                    CamOsTsemUp(&g_miSysGlobalSramInfo);
                }
                pstInputTask->stInputTaskInfo.eRam = MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.eSram;
                pstInputTask->stInputTaskInfo.phyRamAddr = MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.phySramAddr;
                pstInputTask->stInputTaskInfo.u32RamSize = MI_SYS_PEER_DEV(pstInputPort)->stDevSramInfo.u32SramSize;
                break;
            }
        }
        else if (pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr != (MI_PHY)-1 && pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize != 0)
        {
            CamOsTsemDown(&g_miSysGlobalSramInfo);
            pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSram = E_MI_SYS_NONE;
            pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr = (MI_PHY)-1;
            pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize = 0;
            CamOsTsemUp(&g_miSysGlobalSramInfo);
        }
    }

    if (bNeedOutputBuf)
    {
        pstOutputTask = CamOsMemCacheAlloc(&g_miSysOutputtaskinfoCachep);
        if (!pstOutputTask)
        {
            DBG_ERR(2855, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
        }
        else
        {
            memset(pstOutputTask, 0, sizeof(mi_sys_InternalChnOutputTaskInfo_t));
            pstOutputTask->pstDevPass = pstDevPass;
            pstOutputTask->stOutputTaskInfo.bDirectOutputTask = pstInputTask->stInputTaskInfo.bDirectInputTask;
            pstOutputTask->pstChnPass = pstInputTask->pstChnPass;
            pstOutputTask->stOutputTaskInfo.u32ChnId = pstInputTask->stInputTaskInfo.u32ChnId;
            pstOutputTask->stOutputTaskInfo.s32PassId = pstInputTask->stInputTaskInfo.s32PassId;
            pstOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum = u32MaxValidPortNum;
            pstOutputTask->pstDirecBufInfo = pstInputTask->pstDirecBufInfo;
            if (pstDevPass->pstModDev->stDevSramInfo.bIsAllocDev && pstDevPass->pstModDev->stDevSramInfo.phySramAddr != (MI_PHY)-1)
            {
                pstOutputTask->stOutputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevSramInfo.phySramAddr;
                pstOutputTask->stOutputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevSramInfo.u32SramSize;
                pstOutputTask->stOutputTaskInfo.eRam = pstDevPass->pstModDev->stDevSramInfo.eSram;
            }
            else
            {
                pstOutputTask->stOutputTaskInfo.eRam = E_MI_SYS_NONE;
                pstOutputTask->stOutputTaskInfo.phyRamAddr = (MI_PHY)-1;
            }
            pstOutputTask->stOutputTaskInfo.bPartialDone[0] = 0;
            MI_SYS_BUG_ON(2882, pstOutputTask->pstChnPass->u32OutputPortNum < u32MaxValidPortNum);
            CAM_OS_INIT_LIST_HEAD(&pstOutputTask->list_in_work_queue);

            ret = _MI_SYS_Pass_PrepareOutputTaskBuf(pstInputTask, pstOutputTask, pstOutputTaskBufConfig);
            if (ret == MI_SUCCESS)
            {
                pstDevPass->pstLastBarrierOutputTaskInfo = &pstOutputTask->stOutputTaskInfo;
                pstOutputTask->u16SWKickOffFence = pstInputTask->u16SWKickOffFence;
                pstOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
                pstOutputTask->stOutputTaskInfo.u16TaskFence = pstInputTask->u16SWKickOffFence;
                pstOutputTask->bFenceDone = FALSE;
                pstOutputTask->u16CmdqResetCount = pstInputTask->u16CmdqResetCount;

                if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0] && pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    for (i = 0; i < pstDevPass->u32OutputPortNum; i++)
                    {
                        pstBufInfo = pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];
                        if (pstBufInfo && pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
                            pstBufInfo->stFrameData.stFrameIspInfo = pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->stFrameData.stFrameIspInfo;
                    }
                }

                if (pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo
                    && pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo, &pstOutputTask->stOutputTaskInfo,
                                                                             pstDevPass->pstModDev->pUsrData)
                           == E_MI_SYS_TASK_PREPARE_DROP)
                {
                    MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
                    eStatus = E_MI_SYS_TASK_DROP;
                    goto exit;
                }
                MI_SYS_InferGraph_KickoffRealTimeOutputTasks(pstRTInfo, pstOutputTask);
            }
            else
            {
                if (CamOsJiffiesDiff(pstOutputTask->pstChnPass->vLastOutputAllocFailedWarningJiffies, CamOsGetJiffies()) >= CamOsGetHz())
                    pstOutputTask->pstChnPass->vLastOutputAllocFailedWarningJiffies = CamOsGetJiffies();
                MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
                pstOutputTask = NULL;
                pstDevPass->pstLastBarrierOutputTaskInfo = NULL;
            }
        }
    }

    MI_SYS_PERF_CALL(2955, E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, pstInputTask->pstChnPass,
                     eStatus = pstDevPass->stPassOpsInfo.EnqueueInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstInputTask->stInputTaskInfo,
                                                                          pstOutputTask ? &pstOutputTask->stOutputTaskInfo : NULL, pstDevPass->pstModDev->pUsrData));
    pstInputTask->pstChnPass->pstDevChn->au32EnqTaskCnt[eStatus % 5]++;
    pstInputTask->vEnqueueJiffies = CamOsGetJiffies();
    pstInputTask->vLastWarningJiffies = CamOsGetJiffies();
    if (pstOutputTask)
    {
        pstOutputTask->vEnqueueJiffies = CamOsGetJiffies();
        pstOutputTask->vLastWarningJiffies = CamOsGetJiffies();
    }
    pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
    if (eStatus != E_MI_SYS_TASK_RETRY_LATER)
        CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);

    if (pstOutputTask && pstOutputTask->pstDirecBufInfo)
        pstOutputTask->pstDirecBufInfo->eOutputTaskStatus = eStatus;

    switch (eStatus)
    {
        case E_MI_SYS_TASK_DONE:
            if (pstOutputTask)
            {
                MI_SYS_InferGraph_KickoffDMABasedLowLatencyOutputTasks(pstRTInfo, pstOutputTask);
                _MI_SYS_Pass_FinishAndReleaseOutputTask(pstRTInfo, pstOutputTask);
            }
            break;
        case E_MI_SYS_TASK_RUNING:
            if (pstOutputTask)
            {
                pstOutputTask->pstDevPass = pstDevPass;
                CAM_OS_LIST_ADD_TAIL(&pstOutputTask->list_in_work_queue, &pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList);
            }
            break;
        case E_MI_SYS_TASK_RETRY_LATER:
        case E_MI_SYS_TASK_DROP:
            if (pstOutputTask)
                MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
            break;
        default:
            CamOsMemRelease(pstOutputTaskBufConfig);
            MI_SYS_BUG(3012);
            break;
    }

exit:
    if (pstRTInfo->bMainWorkerThread && eStatus == E_MI_SYS_TASK_DROP)
        CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);
    CamOsMemRelease(pstOutputTaskBufConfig);
    return eStatus;
}

static inline mi_sys_InternalChnInputTaskInfo_t *_MI_SYS_Pass_BuildChnInputTask(MI_SYS_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U32 u32ChannelId)
{
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U32 u32InputPortNum;
    MI_U32 index;
    MI_U32 u32DequeueBufCnt = 0;
    MI_SYS_ModDev_t *pstDev;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    struct CamOsListHead_t *pdoInputQueue;

    pstDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON(3043, !pstDev);
    MI_SYS_BUG_ON(3044, pstDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

    pstInputTask = CamOsMemCacheAlloc(&g_miSysInputtaskinfoCachep);
    if (!pstInputTask)
    {
        DBG_ERR(3049, "%s, run out of memory\n", __FUNCTION__);
        return NULL;
    }
    memset(pstInputTask, 0, sizeof(mi_sys_InternalChnInputTaskInfo_t));

    if (pstDevPass->stPassOpsInfo.OnGetPassInputPortNum)
        u32InputPortNum = pstDevPass->stPassOpsInfo.OnGetPassInputPortNum();
    else
        u32InputPortNum = pstDevPass->s32PassId == 0 ? pstDev->u32DevInputPortNum : 1;

    MI_SYS_BUG_ON(3067, u32ChannelId >= pstDev->u32DevChnNum);
    MI_SYS_BUG_ON(3069, pstDevPass->s32PassId >= pstDev->u32DevPassNum);
    pstDevChn = &pstDev->astDevChn[u32ChannelId];
    pstChnPass = &pstDevChn->astChnPass[pstDevPass->s32PassId];

    pstInputTask->stInputTaskInfo.u32ChnId = u32ChannelId;
    CAM_OS_INIT_LIST_HEAD(&pstInputTask->list_in_work_queue);
    pstInputTask->u64InputTaskPTS = (MI_U64)-1;
    pstInputTask->pstDevPass = pstDevPass;
    pstInputTask->pstChnPass = pstChnPass;
    pstInputTask->stInputTaskInfo.s32PassId = pstDevPass->s32PassId;
    pstInputTask->stInputTaskInfo.u32ChnId = pstChnPass->pstDevChn->u32ChannelId;
    pstInputTask->stInputTaskInfo.phyRamAddr = (MI_PHY)-1;
    pstInputTask->bFenceDone = FALSE;
    pstInputTask->stInputTaskInfo.eRam = E_MI_SYS_NONE;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
        pstInputTask->stInputTaskInfo.bDirectInputTask = TRUE;

    for (index = 0; index < u32InputPortNum; index++)
    {
        MI_SYS_InputPort_t *pstInputPort = &pstChnPass->pstInputPorts[index];

        pdoInputQueue = pstInputTask->stInputTaskInfo.bDirectInputTask ? &pstInputPort->direct_input_queue : &pstInputPort->cur_working_input_queue;
        if (CAM_OS_LIST_EMPTY(pdoInputQueue))
            continue;
        pstBufRef = CAM_OS_LIST_ENTRY(pdoInputQueue->pNext, MI_SYS_Buf_Ref_t, list_in_port);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS > s64LEKickoffTimeInNS)
            continue;

        CAM_OS_LIST_DEL_INIT(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL_INIT(&pstBufRef->list_in_pass);
        u32DequeueBufCnt++;
        pstInputTask->stInputTaskInfo.u32MaxValidInputPortNum = index + 1;
        pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index] = &pstBufRef->bufinfo;
        if (pstInputTask->u64InputTaskPTS > pstBufRef->bufinfo.u64Pts)
            pstInputTask->u64InputTaskPTS = pstBufRef->bufinfo.u64Pts;
        if (pstInputTask->stInputTaskInfo.bDirectInputTask && !pstInputTask->pstDirecBufInfo)
            pstInputTask->pstDirecBufInfo = MI_SYS_Pass_FindDirectBufInfoByAddr(TRUE, index, &pstBufRef->bufinfo);
    }
    MI_SYS_BUG_ON(3127, u32DequeueBufCnt == 0);
    return pstInputTask;
}

static MI_BOOL _MI_SYS_Pass_KickOffDevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota)
{
    MI_BOOL bSuccessfulFlushTask = FALSE;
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

    pstDevPass->s64LastKickoffTimeStamp = mi_sys_get_boot_time_in_ns();
    if (u32TargetChannelId == (MI_U32)-1)
    {
        memset(skipedChnMask, 0, sizeof(skipedChnMask));
    }
    else
    {
        MI_SYS_BUG_ON(3164, u32TargetChannelId >= MI_SYS_MAX_CHN_CNT || u32TargetChannelId >= pstDevPass->pstModDev->u32DevChnNum);
        memset(skipedChnMask, 0xff, sizeof(skipedChnMask));
        CAM_OS_CLEAR_BIT(u32TargetChannelId, skipedChnMask);
    }

    if (CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue) && CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
        goto rewind;

    s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
    CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    do
    {
        mi_sys_TaskStatus_e eTaskStatus;

        pdoInputQueue = CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue) ? &pstDevPass->cur_working_input_queue : &pstDevPass->direct_input_queue;
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, pdoInputQueue, list_in_pass)
        {
            if (!CAM_OS_TEST_BIT(pstFirstBufRef->u32ChannelId, skipedChnMask))
                break;
            MI_SYS_BUG_ON(3198, pstFirstBufRef->u32ChannelId >= pstDevPass->pstModDev->u32DevChnNum);
        }
        if (&pstFirstBufRef->list_in_pass == pdoInputQueue)
            break;
        if (pstFirstBufRef->uTimeStamp.s64FireTimeStampInNS > s64CurBootTimeInNS)
            break;

        pstInputTask = _MI_SYS_Pass_BuildChnInputTask(pstDevPass, s64CurBootTimeInNS, pstFirstBufRef->u32ChannelId);
        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
        if (!pstInputTask)
            goto rewind;

        if (bNeedUpdateKickoffFence)
        {
            u16SWKickoffFence = _MI_SYS_Pass_GetNextSWFence(pstRTInfo);
            _MI_SYS_Pass_AddDevPassToLaterBarrierList(pstRTInfo, pstInputTask);
        }
        if (pstDevPass->pstLastCmdQ)
            pstInputTask->u16CmdqResetCount = pstDevPass->pstLastCmdQ->u16CmdqResetCount;
        u16TaskCnt++;
        pstInputTask->u16SWKickOffFence = u16SWKickoffFence;
        pstInputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
        pstInputTask->stInputTaskInfo.u16TaskFence = u16SWKickoffFence;
        if (pstDevPass->stPassOpsInfo.BarrierByPass
            && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->s32PassId, pstDevPass->pstModDev->pUsrData))
            bNeedUpdateKickoffFence = FALSE;

        eTaskStatus = _MI_SYS_Pass_KickOffInputTask(pstRTInfo, pstDevPass, pstInputTask);
        if (pstInputTask->pstDirecBufInfo)
            pstInputTask->pstDirecBufInfo->eInputTaskStatus = eTaskStatus;

        if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER)
        {
            if (u16TaskCnt == 1 || bNeedUpdateKickoffFence)
            {
                _MI_SYS_Pass_RemoveDevPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
                bNeedUpdateKickoffFence = TRUE;
            }
            u16TaskCnt--;
            CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u32ChnId, skipedChnMask);
            CamOsTsemDown(&pstDevPass->lazzy_rewind_inputtask_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstInputTask->list_in_work_queue, &pstDevPass->lazzy_rewind_inputtask_list);
            CamOsTsemUp(&pstDevPass->lazzy_rewind_inputtask_semlock);
        }
        else if (eTaskStatus == E_MI_SYS_TASK_RUNING)
        {
            u32PendingInputTaskQuota--;
            CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u32ChnId, skipedChnMask);
            CamOsTsemDown(&pstDevPass->input_task_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstInputTask->list_in_work_queue, &pstDevPass->input_working_tasklist);
            CamOsTsemUp(&pstDevPass->input_task_semlock);
            bSuccessfulFlushTask = TRUE;
        }
        else
        {
            if (u16TaskCnt == 1 || bNeedUpdateKickoffFence)
            {
                _MI_SYS_Pass_RemoveDevPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
                bNeedUpdateKickoffFence = TRUE;
            }
            u16TaskCnt--;
            _MI_SYS_Pass_FinishAndReleaseInputTask(pstInputTask);
            bSuccessfulFlushTask = TRUE;
        }
        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    } while (u32PendingInputTaskQuota != 0);
    CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);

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

inline MI_BOOL MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    if (pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode)
    {
        if (pstRTInfo->bRenderDelayProcDevPassPhase != TRUE)
        {
            MI_SYS_BUG_ON(3302, pstRTInfo->pstDelayProcDevPass && pstRTInfo->pstDelayProcDevPass != pstDevPass);
            pstRTInfo->pstDelayProcDevPass = pstDevPass;
            return TRUE;
        }
        MI_SYS_BUG_ON(3308, pstRTInfo->pstDelayProcDevPass != pstDevPass);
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

static inline void _MI_SYS_Pass_ProcessDelayTasksnKickOff(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask)
{
    MI_SYS_DevPass_t *pstDevPass;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *q;
    MI_U32 u32BarrierCnt = 0;

    MI_SYS_BUG_ON(3344, pstRTInfo->bRenderDelayProcDevPassPhase);
    _MI_SYS_Pass_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);
    if (pstRTInfo->pstDelayProcDevPass)
    {
        pstRTInfo->bRenderDelayProcDevPassPhase = TRUE;
        MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(pstRTInfo, pstRTInfo->pstDelayProcDevPass, -1);
        pstRTInfo->pstDelayProcDevPass = NULL;
        pstRTInfo->bRenderDelayProcDevPassPhase = FALSE;
    }
    _MI_SYS_Pass_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);

    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &pstRTInfo->list_of_later_barrier_devpass)
    {
        pstDevPass = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevPass_t, listhead_in_later_barrier_list);
        MI_SYS_PERF_CALL(3362, E_MI_SYS_CHNOPS_BARRIER_INPUTTASK, pstDevPass->pstLastNeedToBarrierChnPass,
                         pstDevPass->stPassOpsInfo.BarrierInputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->pstLastBarrierInputTaskInfo,
                                                                    pstDevPass->pstLastBarrierOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        u32BarrierCnt++;
        pstDevPass->pstModDev->astDevChn[pstDevPass->pstLastBarrierInputTaskInfo->u32ChnId].u32BarrierTaskCnt++;
        MI_SYS_BUG_ON(3369, !pstDevPass->pstLastNeedToBarrierChnPass || pstDevPass->pstLastNeedToBarrierChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
        pstDevPass->pstLastNeedToBarrierChnPass = NULL;
        CAM_OS_LIST_DEL_INIT(&pstDevPass->listhead_in_later_barrier_list);
    }

    if (pstAsyncOutputTask)
    {
        MI_SYS_BUG_ON(3378, pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__ || !pstAsyncOutputTask->pstChnPass->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask);
        MI_SYS_PERF_CALL(3381, E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK, pstAsyncOutputTask->pstChnPass,
                         pstAsyncOutputTask->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                              pstAsyncOutputTask->pstDevPass->pstModDev->pUsrData));
        u32BarrierCnt++;
        pstAsyncOutputTask->pstChnPass->pstDevChn->u32BarrierTaskCnt++;
    }

    if (pstRTInfo->pCmdInf && u32BarrierCnt)
        MI_SYS_Cmdq_KickOffCMDQ(pstRTInfo->pCmdInf);
}

MI_S32 MI_SYS_Pass_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort,
                                         MI_BOOL bFromUsrInject)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_Buf_Ref_t *pstTempBufRef;

    MI_SYS_BUG_ON(3404, !pstCurInputPort);
    CamOsTsemDown(&pstCurInputPort->stPortSateSemlock);
    if (!_MI_SYS_Pass_IsInputPortEnabled(pstCurInputPort))
        goto drop;

    if (MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(pstCurInputPort) >= 20)
    {
        DBG_WRN(3416, "Much more input task enqueue.\n");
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
                MI_SYS_Buf_DupBufref(pstBufRef, MI_SYS_Pass_InputPortOnPipeInBufRefRelFunc, pstCurInputPort, pstCurInputPort->pstChnPass->pstDevChn->u32ChannelId);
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

    if (g_bSramChange && pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE
        && CamOsAtomicRead(&pstCurInputPort->usrInputPortBufQueuePipeInBufCnt) + 1 >= CamOsAtomicRead(&pstPearOutputPort->totalOutputPortInUsedBuf))
    {
        DBG_WRN(3461, "Sram doning change, drop enqueue buf\n");
        goto drop;
    }

    pstDevPass = pstCurInputPort->pstDevPass;
    pstTempBufRef = MI_SYS_Buf_DupBufref(pstBufRef, bFromUsrInject ? MI_SYS_Pass_InputPortOnUserInjectBufRefRelFunc : MI_SYS_Pass_InputPortOnPipeInBufRefRelFunc, pstCurInputPort,
                                         pstCurInputPort->pstChnPass->pstDevChn->u32ChannelId);
    if (!pstTempBufRef)
    {
        CamOsTsemUp(&pstCurInputPort->stPortSateSemlock);
        return MI_ERR_SYS_NOMEM;
    }
    MI_SYS_Frc_CalcInputPortFrameRate(pstCurInputPort, E_MI_SYS_FRC_OBTAIN);
    MI_SYS_Frc_StepRcBufDispatch(pstCurInputPort);

    if (bFromUsrInject)
    {
        MI_SYS_BUG_ON(3481, pstPearOutputPort || pstRTInfo);
        pstTempBufRef->u32EnqueueInferPulseIndex = -1;
        CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueueInjectBufCnt);
    }
    else
    {
        MI_SYS_BUG_ON(3487, !pstPearOutputPort || !pstRTInfo);
        pstTempBufRef->u32EnqueueInferPulseIndex = pstDevPass->stInferDAGInfo.bFinalRenderRootFlag ? -1 : pstRTInfo->u32InferPulseIndex;
        CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueuePipeInBufCnt);
    }
    CamOsTsemUp(&pstCurInputPort->stPortSateSemlock);

    MI_SYS_BUG_ON(3503, pstPearOutputPort && pstCurInputPort->pstBindPeerOutputPort != pstPearOutputPort);
    _MI_SYS_Pass_ApplyEnqueueBufToCurWorkingQueue(pstRTInfo, pstDevPass, TRUE, pstTempBufRef);
    return MI_SUCCESS;

drop:
    CamOsTsemUp(&pstCurInputPort->stPortSateSemlock);
    return MI_SUCCESS;
}

static inline void _MI_SYS_Pass_ApplyEnqueueBufToCurWorkingQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier, MI_SYS_Buf_Ref_t *pstTempBufRef)
{
    MI_SYS_InputPort_t *pstInputPort = (MI_SYS_InputPort_t *)pstTempBufRef->pCBData;

    pstDevPass->u32CurWorkingSequenceNumber++;
    MI_SYS_BUG_ON(3531, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
    pstTempBufRef->uTimeStamp.s64FireTimeStampInNS = mi_sys_get_boot_time_in_ns();
    if (pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING
        && pstInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->eModuleId == pstInputPort->pstDevPass->pstModDev->eModuleId
        && pstInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->u32DevId == pstInputPort->pstDevPass->pstModDev->u32DevId)
    {
        CAM_OS_LIST_ADD(&pstTempBufRef->list_in_pass, &pstDevPass->cur_working_input_queue);
        CAM_OS_LIST_ADD(&pstTempBufRef->list_in_port, &pstInputPort->cur_working_input_queue);
        pstDevPass->bNewEvent = TRUE;
    }
    else
    {
        _MI_SYS_Pass_AddToListTail(pstTempBufRef, &pstDevPass->cur_working_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_pass), FALSE);
        _MI_SYS_Pass_AddToListTail(pstTempBufRef, &pstInputPort->cur_working_input_queue, offsetof(MI_SYS_Buf_Ref_t, list_in_port), TRUE);
    }
    CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);

    if (pstDevPass->stPassOpsInfo.WakeUpBySelf && pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->s32PassId, pstDevPass->pstModDev->pUsrData))
        return;
    pstDevPass->bNewEvent = TRUE;
    CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
}

static inline MI_BOOL _MI_SYS_Pass_IsChnOuputPortUsed(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 i;

    MI_SYS_BUG_ON(3578, pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
    if (CamOsAtomicRead(&pstChnPass->atomDoDirectCnt) > 0)
        return TRUE;
    for (i = 0; i < pstChnPass->u32OutputPortNum; i++)
    {
        if (!CAM_OS_LIST_EMPTY(&pstChnPass->pstOutputPorts[i].stBindPeerInputPortList) || pstChnPass->pstOutputPorts[i].u32UsrFifoCount)
            return TRUE;
    }
    return FALSE;
}

static inline void _MI_SYS_Pass_UpdateDevChnVirtRunCount(MI_SYS_ModDev_t *pstModDev, MI_SYS_DevChn_t *pstDevChn)
{
    MI_U32 i;

    MI_SYS_BUG_ON(3600, !pstModDev);
    MI_SYS_BUG_ON(3601, !pstDevChn);
    pstDevChn->u32VirtRunCount = (pstDevChn->u32VirtRunCount + 1) % 2;
    if (!pstDevChn->u32VirtRunCount)
        return;
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
    {
        if (pstModDev->astDevChn[i].bChnEnable && pstModDev->astDevChn[i].u32VirtRunCount != 1)
            return;
    }
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
    {
        if (pstModDev->astDevChn[i].bChnEnable)
            pstModDev->astDevChn[i].u32VirtRunCount = 0;
    }
}

MI_BOOL MI_SYS_Pass_TryProcessAsyncOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_ModDev_t *pstModDev = pstDevPass->pstModDev;
    MI_S32 s32PassId = pstDevPass->s32PassId;
    mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig;
    mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask = NULL;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTempOutputTask;
    MI_SYS_ChnPass_t *pstChnPass;
    unsigned long pickedChnBitMap[CAM_OS_BITS_TO_LONGS(MI_SYS_MAX_CHN_CNT)];
    mi_sys_TaskStatus_e eStatus;
    MI_BOOL bDidWork = FALSE;
    MI_S32 s32WorkingTaskCnt = 0;
    MI_U32 u32PickedChn = 0;
    MI_U32 u32MinRunCount;
    MI_U32 u32MaxValidPortNum;
    MI_BOOL bNeedSram;
    MI_BOOL bUsePreDevBuf;
    MI_U32 u32SramSize;
    MI_S32 ret;
    MI_U32 i;
    MI_U32 j;

    MI_SYS_BUG_ON(3654, !pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig);
    MI_SYS_BUG_ON(3655, s32PassId >= pstModDev->u32DevPassNum);
    MI_SYS_Pass_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
        MI_SYS_Pass_FinishOutputTasks(pstRTInfo, pstDevPass, -1);

    if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0)
    {
        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
        {
            s32WorkingTaskCnt++;
        }
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count == s32WorkingTaskCnt)
            return FALSE;
    }

    memset(pickedChnBitMap, 0, sizeof(pickedChnBitMap));
    for (i = 0; i < pstModDev->u32DevChnNum; i++)
    {
        if (!pstModDev->astDevChn[i].bChnEnable)
            continue;

        u32MinRunCount = 2;
        for (j = 0; j < pstModDev->u32DevChnNum; j++)
        {
            if (pstModDev->astDevChn[j].bChnEnable && pstModDev->astDevChn[j].u32VirtRunCount < u32MinRunCount && !CAM_OS_TEST_BIT(j, pickedChnBitMap))
            {
                u32MinRunCount = pstModDev->astDevChn[j].u32VirtRunCount;
                u32PickedChn = j;
            }
        }
        if (u32MinRunCount == 2)
            return bDidWork;
        MI_SYS_BUG_ON(3712, u32PickedChn >= pstModDev->u32DevChnNum);
        CAM_OS_SET_BIT(u32PickedChn, pickedChnBitMap);
        _MI_SYS_Pass_UpdateDevChnVirtRunCount(pstModDev, &pstModDev->astDevChn[u32PickedChn]);

        pstOutputTaskBufConfig = CamOsMemAlloc(sizeof(mi_sys_ChnTaskOutBufConfig_t));
        if (!pstOutputTaskBufConfig)
        {
            DBG_ERR(3721, "fail to alloc mem\n");
            return FALSE;
        }
        memset(pstOutputTaskBufConfig, 0, sizeof(mi_sys_ChnTaskOutBufConfig_t));
        pstOutputTaskBufConfig->u32ChnId = u32PickedChn;
        MI_SYS_PERF_CALL(3729, E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK, (&pstModDev->astDevChn[pstOutputTaskBufConfig->u32ChnId].astChnPass[s32PassId]),
                         ret = pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstOutputTaskBufConfig, 1, pstDevPass->pstModDev->pUsrData));
        if (ret == MI_SUCCESS)
        {
            pstDevPass->pstModDev->astDevChn[u32PickedChn].au32PreTaskCnt[0]++;
            u32MaxValidPortNum = 0;
            for (j = 0; j < pstDevPass->u32OutputPortNum; j++)
            {
                if (pstOutputTaskBufConfig->bNeedAllocOutputBuf[j])
                {
                    pstOutputTaskBufConfig->astOutputPortPerfBufConfig[j].u64TargetPts = (MI_U64)-1;
                    u32MaxValidPortNum = j + 1;
                }
            }
            MI_SYS_BUG_ON(3748, u32MaxValidPortNum == 0);
            MI_SYS_BUG_ON(3750, pstOutputTaskBufConfig->u32ChnId >= pstModDev->u32DevChnNum);
            pstChnPass = &pstModDev->astDevChn[pstOutputTaskBufConfig->u32ChnId].astChnPass[s32PassId];
            if (!_MI_SYS_Pass_IsChnOuputPortUsed(pstChnPass))
            {
                eStatus = E_MI_SYS_TASK_RETRY_LATER;
                goto kickoff;
            }

            pstAsyncOutputTask = CamOsMemCacheAlloc(&g_miSysOutputtaskinfoCachep);
            if (!pstAsyncOutputTask)
            {
                DBG_ERR(3759, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
                eStatus = E_MI_SYS_TASK_RETRY_LATER;
                goto kickoff;
            }
            memset(pstAsyncOutputTask, 0, sizeof(mi_sys_InternalChnOutputTaskInfo_t));
            pstAsyncOutputTask->pstDevPass = pstDevPass;
            pstAsyncOutputTask->pstChnPass = pstChnPass;
            pstAsyncOutputTask->stOutputTaskInfo.s32PassId = pstDevPass->s32PassId;
            pstAsyncOutputTask->stOutputTaskInfo.u32ChnId = pstOutputTaskBufConfig->u32ChnId;
            pstAsyncOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum = u32MaxValidPortNum;
            pstAsyncOutputTask->stOutputTaskInfo.eRam = E_MI_SYS_NONE;
            pstAsyncOutputTask->stOutputTaskInfo.phyRamAddr = (MI_PHY)-1;
            MI_SYS_BUG_ON(3771, pstChnPass->u32OutputPortNum < u32MaxValidPortNum);
            CAM_OS_INIT_LIST_HEAD(&pstAsyncOutputTask->list_in_work_queue);

            if (pstDevPass->pstModDev->astModuleDevOps.onConfigSramBuf && mi_sys_IsSupportDynamicSram())
            {
                bNeedSram = FALSE;
                bUsePreDevBuf = FALSE;
                u32SramSize = 0;
                pstDevPass->pstModDev->astModuleDevOps.onConfigSramBuf(pstDevPass->pstModDev, pstDevPass->pstModDev->u32DevId, &bNeedSram, &u32SramSize, &bUsePreDevBuf);
                if (bNeedSram)
                {
                    if (MI_SYS_Sram_PreAllocBuf(pstDevPass->pstModDev, u32SramSize, FALSE) != MI_SUCCESS)
                    {
                        MI_SYS_POISON(3795, pstAsyncOutputTask);
                        CamOsMemCacheFree(&g_miSysOutputtaskinfoCachep, pstAsyncOutputTask);
                        pstAsyncOutputTask = NULL;
                        eStatus = E_MI_SYS_TASK_RETRY_LATER;
                        goto kickoff;
                    }
                    pstAsyncOutputTask->stOutputTaskInfo.eRam = pstDevPass->pstModDev->stDevSramInfo.eSram;
                    pstAsyncOutputTask->stOutputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevSramInfo.phySramAddr;
                    pstAsyncOutputTask->stOutputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevSramInfo.u32SramSize;
                }
                else if (pstDevPass->pstModDev->stDevSramInfo.bIsAllocDev)
                {
                    MI_SYS_Sram_FreeBuf(pstDevPass->pstModDev, TRUE);
                }
            }

            MI_SYS_BUG_ON(3808, !pstAsyncOutputTask->pstChnPass || pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__);
            MI_SYS_BUG_ON(3810, !pstAsyncOutputTask->pstChnPass->pstDevChn || pstAsyncOutputTask->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            MI_SYS_BUG_ON(3812, !pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev || pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);

            ret = _MI_SYS_Pass_PrepareOutputTaskBuf(NULL, pstAsyncOutputTask, pstOutputTaskBufConfig);
            if (ret == MI_SUCCESS)
            {
                pstRTInfo->u32InferPulseIndex += 2;
                if (pstRTInfo->u32InferPulseIndex == 0)
                    pstRTInfo->u32InferPulseIndex = -1;

                if (pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo
                    && pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                  pstDevPass->pstModDev->pUsrData)
                           == E_MI_SYS_TASK_PREPARE_DROP)
                {
                    MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                    CamOsMemRelease(pstOutputTaskBufConfig);
                    pstAsyncOutputTask = NULL;
                    continue;
                }
                MI_SYS_InferGraph_KickoffRealTimeOutputTasks(pstRTInfo, pstAsyncOutputTask);
                pstAsyncOutputTask->u16SWKickOffFence = _MI_SYS_Pass_GetNextSWFence(pstRTInfo);
                pstAsyncOutputTask->stOutputTaskInfo.u16TaskFence = pstAsyncOutputTask->u16SWKickOffFence;
                pstAsyncOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
                MI_SYS_PERF_CALL(3849, E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK, pstAsyncOutputTask->pstChnPass,
                                 eStatus = pstDevPass->stPassOpsInfo.EnqueueAsyncOutputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                            pstDevPass->pstModDev->pUsrData));
                pstAsyncOutputTask->pstChnPass->pstDevChn->au32EnqTaskCnt[eStatus]++;
                pstAsyncOutputTask->vEnqueueJiffies = CamOsGetJiffies();
                pstAsyncOutputTask->vLastWarningJiffies = CamOsGetJiffies();
                if (eStatus == E_MI_SYS_TASK_RETRY_LATER || eStatus == E_MI_SYS_TASK_DROP)
                {
                    MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                    pstAsyncOutputTask = NULL;
                }
                else
                {
                    MI_SYS_InferGraph_KickoffDMABasedLowLatencyOutputTasks(pstRTInfo, pstAsyncOutputTask);
                    if (eStatus == E_MI_SYS_TASK_DONE)
                    {
                        _MI_SYS_Pass_FinishAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                        pstAsyncOutputTask = NULL;
                    }
                }
            }
            else
            {
                MI_SYS_POISON(3878, pstAsyncOutputTask);
                CamOsMemCacheFree(&g_miSysOutputtaskinfoCachep, pstAsyncOutputTask);
                pstAsyncOutputTask = NULL;
                eStatus = E_MI_SYS_TASK_RETRY_LATER;
            }
        }
        else
        {
            pstDevPass->pstModDev->astDevChn[u32PickedChn].au32PreTaskCnt[1]++;
            eStatus = E_MI_SYS_TASK_RETRY_LATER;
        }

    kickoff:
        if (pstAsyncOutputTask)
            _MI_SYS_Pass_ProcessDelayTasksnKickOff(pstRTInfo, pstAsyncOutputTask);
        CamOsMemRelease(pstOutputTaskBufConfig);
        if (eStatus == E_MI_SYS_TASK_RUNING)
        {
            MI_SYS_BUG_ON(3900, !pstAsyncOutputTask);
            CamOsTsemDown(&pstDevPass->output_task_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstAsyncOutputTask->list_in_work_queue, &pstDevPass->output_working_tasklist);
            CamOsTsemUp(&pstDevPass->output_task_semlock);
            if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0 && ++s32WorkingTaskCnt == pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count)
                return FALSE;
            bDidWork = TRUE;
        }
    }
    return bDidWork;
}

static inline void _MI_SYS_Pass_WorkerThreadTimeoutMonitor(void *data)
{
    MI_SYS_Pass_TimerMonitorInfo_t *pstTimerInfo = (MI_SYS_Pass_TimerMonitorInfo_t *)data;
    MI_SYS_DEBUG_HANDLE_t handle;

    DBG_WRN(3925, "mod%u dev%u pass%u infer timeout for 10 seconds\n", pstTimerInfo->pstDevPass->pstModDev->eModuleId, pstTimerInfo->pstDevPass->pstModDev->u32DevId,
            pstTimerInfo->pstDevPass->s32PassId);
    if (g_bEnablePrintBacktrace)
    {
        handle.OnPrintOut = MI_SYS_Proc_DevOnPrintOutVprintk;
        MI_SYS_Cmd_ProcShowThreads(handle, 0, 1, NULL, NULL);
        CamOsTimerModify(pstTimerInfo->pCurTimer, 12000);
    }
    else
    {
        CamOsTimerModify(pstTimerInfo->pCurTimer, 2000);
    }
}

int MI_SYS_Pass_InternalAsyncOutputWorkerThread(void *pstDevParam)
{
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pstDevParam;
    mi_sys_DevPassRTInfo_t stRTInfo;
    MI_SYS_Pass_TimerMonitorInfo_t timerInfo;
    CamOsTimer_t monitorTimer;
    MI_VIRT vLastJiffies;
    MI_U32 u32ISRCnt;

    vLastJiffies = CamOsGetJiffies();
    MI_SYS_BUG_ON(3958, pstDevPass - pstDevPass->pstModDev->pstDevPasses >= pstDevPass->pstModDev->u32DevPassNum);
    MI_SYS_INIT_RTINFO(&stRTInfo);
    CamOsThreadGetName(NULL, stRTInfo.comm_name, sizeof(stRTInfo.comm_name) - 1);
    CamOsTimerInit(&monitorTimer);
    timerInfo.pTask = NULL;
    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pstDevPass = pstDevPass;
    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, _MI_SYS_Pass_WorkerThreadTimeoutMonitor);

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        u32ISRCnt = pstDevPass->u32ISRCnt;
        CamOsTimerModify(&monitorTimer, 10000);
        MI_SYS_BUG_ON(3980, !pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig || !pstDevPass->u32InputPortNum);
        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.pstDelayProcDevPass = NULL;
        stRTInfo.bMainWorkerThread = FALSE;
        if (MI_SYS_Pass_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass))
            continue;
        CamOsConditionTimedWait(&pstDevPass->output_thread_waitqueue, pstDevPass->bInternalInputDequeueEvent || pstDevPass->u32ISRCnt != u32ISRCnt,
                                pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
        pstDevPass->bInternalInputDequeueEvent = FALSE;
        if (CamOsJiffiesDiff(vLastJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
        {
            vLastJiffies = CamOsGetJiffies();
            mi_sys_get_boot_time_in_ns();
        }
    }

    stRTInfo.pCmdInf = NULL;
    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex += 2;
    if (stRTInfo.u32InferPulseIndex == 0)
        stRTInfo.u32InferPulseIndex = -1;
    stRTInfo.bMainWorkerThread = FALSE;
    CamOsTimerDeleteSync(&monitorTimer);
    CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
    _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
    CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
    return 0;
}

static inline MI_BOOL _MI_SYS_Pass_MainWorkerThreadHasJobs(MI_SYS_DevPass_t *pstDevPass, MI_U32 lastISRCnt, MI_BOOL *pbBufTaskPending)
{
    *pbBufTaskPending = TRUE;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue) || !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue) || pstDevPass->bNeedSyncDevConfig || pstDevPass->bWaitCmdqDone)
        return TRUE;
    *pbBufTaskPending = FALSE;
    return FALSE;
}

static inline MI_BOOL _MI_SYS_Pass_SelfThreadDrive(MI_SYS_DevPass_t *pstDevPass)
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

int MI_SYS_Pass_InternalMainWorkerThread(void *pstDevParam)
{
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pstDevParam;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    mi_sys_DevPassRTInfo_t stRTInfo;
    MI_SYS_Pass_TimerMonitorInfo_t timerInfo;
    CamOsTimer_t monitorTimer;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_BOOL bBufTaskPending;
    MI_VIRT vLastJiffies;
    MI_U32 u32ISRCnt;
    MI_U32 u32WorkingTaskCnt;
    MI_U32 u32MaxTaskCnt;
    MI_S64 s64TimeToSleepInNS;
    MI_S64 s64CurTimeInNS;

    vLastJiffies = CamOsGetJiffies();
    pstModDev = pstDevPass->pstModDev;
    s32PassId = pstDevPass->s32PassId;
    MI_SYS_BUG_ON(4105, s32PassId >= pstModDev->u32DevPassNum);
    pstDevPass->vWorkerThreadStartJiffies = CamOsGetJiffies();
    pstDevPass->bInternalInputDequeueEvent = FALSE;
    MI_SYS_INIT_RTINFO(&stRTInfo);
    CamOsThreadGetName(NULL, stRTInfo.comm_name, sizeof(stRTInfo.comm_name) - 1);
    CamOsTimerInit(&monitorTimer);
    timerInfo.pTask = NULL;
    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pstDevPass = pstDevPass;
    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, _MI_SYS_Pass_WorkerThreadTimeoutMonitor);

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        u32ISRCnt = pstDevPass->u32ISRCnt;
        CamOsTimerModify(&monitorTimer, 10000);
        pstDevPass->bNewEvent = FALSE;

        if (!_MI_SYS_Pass_SelfThreadDrive(pstDevPass))
        {
            if (stRTInfo.pCmdInf)
            {
                CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
                if (pstDevPass->pstLastCmdQ == stRTInfo.pCmdInf)
                {
                    _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
                    MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
                    pstDevPass->pstLastCmdQ = NULL;
                }
                MI_SYS_Cmdq_PutCMDQ(stRTInfo.pCmdInf);
                stRTInfo.pCmdInf = NULL;
                CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
            }
            else if (pstDevPass->pstLastCmdQ)
            {
                stRTInfo.pCmdInf = pstDevPass->pstLastCmdQ;
                if (!CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist) || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
                {
                    MI_SYS_Pass_DequeueInputOutputTasks(&stRTInfo, pstDevPass);
                    MI_SYS_Pass_FinishOutputTasks(&stRTInfo, pstDevPass, -1);
                }
                stRTInfo.pCmdInf = NULL;
            }

            if (!_MI_SYS_Pass_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending))
            {
                MI_SYS_Sram_TryFree(pstDevPass->pstModDev);
            }
            else if (bBufTaskPending && CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt) && CamOsJiffiesDiff(pstDevPass->last_inputbuf_process_tick, CamOsGetJiffies()) >= 2 * CamOsGetHz())
            {
                DBG_WRN(4162, "[%s] NON-SelfDrive module mod%d pass%d input buffer has not been processed for more than 2 seconds!\n", stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId);
                pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
            }
            CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue, pstDevPass->u32ISRCnt != u32ISRCnt || _MI_SYS_Pass_SelfThreadDrive(pstDevPass),
                                    pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

        stRTInfo.bMainWorkerThread = TRUE;
        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.pstDelayProcDevPass = NULL;
        if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag && pstDevPass->pstLastCmdQ && pstDevPass->pstLastCmdQ->bDelayReset)
        {
            MI_SYS_Cmdq_Reset(pstDevPass->pstLastCmdQ);
            pstDevPass->pstLastCmdQ->bDelayReset = FALSE;
            pstDevPass->pstLastCmdQ->u16CmdqResetCount++;
            MI_SYS_Cmdq_KickOffCMDQ(stRTInfo.pCmdInf);
            pstDevPass->u16CmdqIntLastKickoffFence = stRTInfo.pCmdInf->u16LastKickOffFence;
        }

        if (pstDevPass->u32InputPortNum == 0)
        {
            if (!stRTInfo.pCmdInf)
            {
                CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
                stRTInfo.pCmdInf = MI_SYS_Cmdq_GetCMDQ(pstDevPass);
                CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
            }
            if (pstDevPass->pstLastCmdQ != stRTInfo.pCmdInf)
            {
                CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
                _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
                MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
                pstDevPass->pstLastCmdQ = MI_SYS_Cmdq_DupCMDQ(stRTInfo.pCmdInf);
                CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
            }
            if (!MI_SYS_Pass_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass))
                CamOsConditionTimedWait(&pstDevPass->output_thread_waitqueue, pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewEvent == TRUE,
                                        pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

        if (!_MI_SYS_Pass_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending))
        {
            MI_SYS_Sram_TryFree(pstDevPass->pstModDev);
            CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue, _MI_SYS_Pass_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending) || pstDevPass->u32ISRCnt != u32ISRCnt,
                                    pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : 100);
            continue;
        }

        if (!stRTInfo.pCmdInf && !_MI_SYS_IMPL_RejectCmdq(pstDevPass))
        {
            CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
            stRTInfo.pCmdInf = MI_SYS_Cmdq_GetCMDQ(pstDevPass);
            CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
        }
        MI_SYS_Pass_SyncDevConfig(pstDevPass, stRTInfo.pCmdInf);
        if (pstDevPass->pstLastCmdQ != stRTInfo.pCmdInf)
        {
            CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
            _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
            MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
            pstDevPass->pstLastCmdQ = MI_SYS_Cmdq_DupCMDQ(stRTInfo.pCmdInf);
            CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
        }

        MI_SYS_Pass_DequeueInputOutputTasks(&stRTInfo, pstDevPass);
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
            MI_SYS_Pass_FinishOutputTasks(&stRTInfo, pstDevPass, -1);

        u32WorkingTaskCnt = 0;
        CamOsTsemDown(&pstDevPass->input_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue)
        {
            u32WorkingTaskCnt++;
        }
        CamOsTsemUp(&pstDevPass->input_task_semlock);

        if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0)
        {
            u32MaxTaskCnt = pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count;
            if (u32MaxTaskCnt > 4 * pstModDev->u32DevChnNum)
            {
                DBG_WRN(4287, "[%s] module mod%d pass%d has only %d devchns but required %d concurrent tasks, force it to be %d!\n", stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId,
                        s32PassId, pstModDev->u32DevChnNum, u32MaxTaskCnt, 4 * pstModDev->u32DevChnNum);
                u32MaxTaskCnt = 4 * pstModDev->u32DevChnNum;
            }
        }
        else
        {
            u32MaxTaskCnt = stRTInfo.pCmdInf ? 2 : 1;
        }

        s64TimeToSleepInNS = 100000000;
        if (u32WorkingTaskCnt < u32MaxTaskCnt)
        {
            CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
            if (pstDevPass->u32InputPortNum && CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue) && CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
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
                    if (pstDevPass->stPassOpsInfo.BarrierByPass
                        && pstDevPass->stPassOpsInfo.BarrierByPass(_MI_SYS_Cmdq_GetPhaseMhalcmdq(stRTInfo.pCmdInf), pstDevPass->s32PassId, pstDevPass->pstModDev->pUsrData))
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
                    DBG_WRN(4360, "the buf fire Time stamp abnormal s64TimeToSleepInNS= %lld  s64CurTimeInNS = %lld\n", s64TimeToSleepInNS, s64CurTimeInNS);
                    pstBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurTimeInNS;
                }
            }
        }

        _MI_SYS_Pass_ProcessDelayTasksnKickOff(&stRTInfo, NULL);
        CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue, pstDevPass->u32ISRCnt != u32ISRCnt || (pstDevPass->bNewEvent && u32WorkingTaskCnt < u32MaxTaskCnt),
                                pstDevPass->eThreadStatus == E_MI_SYS_THREAD_EXITING ? 1 : s64TimeToSleepInNS / 1000000);
        if (CamOsJiffiesDiff(vLastJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
        {
            vLastJiffies = CamOsGetJiffies();
            s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
            if (s64CurTimeInNS - pstDevPass->last_async_wakeup_event_NS >= 5000000000LL)
                DBG_WRN(4378, "[%s]ROOT mod%d pass%d s64CurTimeInNS[%lld] s64TimeToSleepInNS[%lld] no wakeup event for more than 5 seconds!\n", stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId,
                        s32PassId, s64CurTimeInNS, s64TimeToSleepInNS);
        }
    }

    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex += 2;
    if (stRTInfo.u32InferPulseIndex == 0)
        stRTInfo.u32InferPulseIndex = -1;
    stRTInfo.bMainWorkerThread = TRUE;
    CamOsTimerDeleteSync(&monitorTimer);
    CamOsTsemDown(&g_miSysGlobalDevLastCmdqLock);
    _MI_SYS_Pass_CheckSwitchCmdqNolock(pstDevPass, &stRTInfo, TRUE);
    MI_SYS_Cmdq_PutCMDQ(pstDevPass->pstLastCmdQ);
    pstDevPass->pstLastCmdQ = NULL;
    CamOsTsemUp(&g_miSysGlobalDevLastCmdqLock);
    if (pstDevPass->bWaitCmdqDone)
    {
        pstDevPass->bWaitCmdqDone = FALSE;
        CamOsConditionWakeUpAll(&pstDevPass->dev_config_sync_waitqueue);
    }
    MI_SYS_Cmdq_PutCMDQ(stRTInfo.pCmdInf);
    return 0;
}

static inline MI_BOOL _MI_SYS_Pass_TryDequeueOutputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    mi_sys_InternalChnOutputTaskInfo_t *pstTmpOutputTask;
    MI_SYS_Cmdq_Info_t *pstCmdqInfo;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_SYS_Buf_Ref_t *pstBufRef;
    mi_sys_TaskStatus_e eTaskStatus;
    MI_U16 u16LastFence = 0xffff;
    MI_BOOL bHaveResetDev = FALSE;
    MI_BOOL bSupportReorder;
    MI_BOOL bDidWork = FALSE;
    MI_U32 i;

    bSupportReorder = pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder && pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder();
    pstCmdqInfo = pstRTInfo->pCmdInf;
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;

restart:
    CamOsTsemDown(&pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurOutputTask, pstTmpOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
    {
        if (pstRTInfo->pCmdInf && pstRTInfo->pCmdInf->u16CmdqResetCount != pstCurOutputTask->u16CmdqResetCount && pstRTInfo->pCmdInf == pstCurOutputTask->pKickoffCmdInf
            && !pstDevPass->u32InputPortNum && !bHaveResetDev)
        {
            if (pstDevPass->stPassOpsInfo.OnResetDevPass)
                pstDevPass->stPassOpsInfo.OnResetDevPass(pstDevPass->pstModDev, _MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), pstDevPass->pstModDev->pUsrData);
            _MI_SYS_Pass_ForceDropAllBufInQueue(pstRTInfo, pstDevPass);
            bHaveResetDev = TRUE;
        }

        if (u16LastFence != 0xffff && !pstCurOutputTask->bFenceDone && !_MI_SYS_Cmdq_IsFenceGe(pstCurOutputTask->u16SWKickOffFence, u16LastFence))
        {
            DBG_WRN(4465, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n", pstRTInfo->comm_name,
                    pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                    pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId, u16LastFence, pstCurOutputTask->u16SWKickOffFence);
        }
        u16LastFence = pstCurOutputTask->u16SWKickOffFence;

        if (!_MI_SYS_Pass_IsOutputTaskCMDQDone(pstRTInfo, pstCurOutputTask))
        {
            for (i = 0; i < pstDevPass->u32OutputPortNum; i++)
            {
                if (pstCurOutputTask->pstChnPass->pstOutputPorts[i].bEnableLowLatency && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                    && CAM_OS_TEST_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone))
                    goto check_status;
            }
            if (CamOsJiffiesDiff(pstCurOutputTask->vLastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(4492, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask's fence is not finished more than %dms\n", pstRTInfo->comm_name,
                        pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                        pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->vEnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->vLastWarningJiffies = CamOsGetJiffies();
            }
            if (!_MI_SYS_Pass_OutputTaskMayHang(pstCurOutputTask))
            {
                if (bSupportReorder)
                    continue;
                break;
            }
            if (CamOsJiffiesDiff(pstCurOutputTask->vLastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(4522, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask is not finished more than %dms\n force check output task status!!!!\n", pstRTInfo->comm_name,
                        pstCurOutputTask->pstDevPass->pstModDev->eModuleId, pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                        pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId, CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->vEnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->vLastWarningJiffies = CamOsGetJiffies();
            }
        }

    check_status:
        MI_SYS_PERF_CALL(4535, E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK, pstCurOutputTask->pstChnPass,
                         eTaskStatus = pstDevPass->stPassOpsInfo.CheckOutputTaskStatus(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurOutputTask->stOutputTaskInfo,
                                                                                       CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->vEnqueueJiffies, CamOsGetJiffies())),
                                                                                       pstDevPass->pstModDev->pUsrData));
        pstCurOutputTask->pstChnPass->pstDevChn->au32CheckOutputTaskCnt[eTaskStatus % 5]++;

        if (eTaskStatus == E_MI_SYS_TASK_RUNING)
        {
            if (CamOsJiffiesDiff(pstCurOutputTask->vLastWarningJiffies, CamOsGetJiffies()) >= 5 * CamOsGetHz())
            {
                DBG_WRN(4550, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] output not finished more than %dms\n", pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                        pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId, pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId,
                        CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->vEnqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Pass_DebugDumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->vLastWarningJiffies = CamOsGetJiffies();
            }
            if (bSupportReorder)
                continue;
            break;
        }
        if (eTaskStatus == E_MI_SYS_TASK_PARTIAL_DONE)
        {
            for (i = 0; i < pstDevPass->u32OutputPortNum; i++)
            {
                if (!CAM_OS_TEST_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone))
                    continue;
                pstOutputPort = &pstCurOutputTask->pstChnPass->pstOutputPorts[i];
                pstBufInfo = pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];
                if (pstOutputPort->bEnableLowLatency && pstBufInfo && pstCurOutputTask->stOutputTaskInfo.bOutputPortBufPartialDone[i])
                {
                    pstBufRef = CAM_OS_CONTAINER_OF(pstBufInfo, MI_SYS_Buf_Ref_t, bufinfo);
                    BUG_ON(pstBufRef->u32MagicNumber != __MI_SYS_BUF_REF_MAGIC_NUM__);
                    CAM_OS_CLEAR_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone);
                    MI_SYS_Pass_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);
                }
            }
            if (bSupportReorder)
                continue;
            break;
        }

        CAM_OS_LIST_DEL(&pstCurOutputTask->list_in_work_queue);
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        bDidWork = TRUE;
        MI_SYS_PERF_CALL(4595, E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK, pstCurOutputTask->pstChnPass,
                         pstDevPass->stPassOpsInfo.DequeueOutputTask(_MI_SYS_Cmdq_GetPhaseMhalcmdq(pstRTInfo->pCmdInf), &pstCurOutputTask->stOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        pstCurOutputTask->pstChnPass->pstDevChn->au32DeqOutputTaskCnt[eTaskStatus % 5]++;
        if (pstCurOutputTask->pstDirecBufInfo)
            pstCurOutputTask->pstDirecBufInfo->eOutputTaskStatus = eTaskStatus;
        if (eTaskStatus == E_MI_SYS_TASK_DONE)
        {
            for (i = 0; i < pstDevPass->u32OutputPortNum; i++)
            {
                pstBufInfo = pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];
                if (pstBufInfo && pstBufInfo->u64Pts == (MI_U64)-1)
                    pstBufInfo->u64Pts = pstDevPass->last_async_wakeup_event_NS / 1000;
            }
            CamOsTsemDown(&pstDevPass->output_task_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstCurOutputTask->list_in_work_queue, &pstDevPass->output_finished_tasklist);
            CamOsTsemUp(&pstDevPass->output_task_semlock);
        }
        else
        {
            MI_SYS_InferGraph_ProcessChnPassNextInqueueTasks(pstRTInfo, pstCurOutputTask->pstChnPass);
            MI_SYS_Pass_DropAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
        }
        goto restart;
    }
    CamOsTsemUp(&pstDevPass->output_task_semlock);
    pstRTInfo->pCmdInf = pstCmdqInfo;
    return bDidWork;
}

inline void MI_SYS_Pass_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_BOOL bDequeueInput = pstRTInfo->bMainWorkerThread;
    MI_BOOL bDequeueOutput = !pstRTInfo->bMainWorkerThread || !pstDevPass->async_output_thread_handle;

    if (bDequeueInput && !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist))
    {
        if (_MI_SYS_Pass_TryDequeueInputTaskNoLock(pstRTInfo, pstDevPass) && !bDequeueOutput)
        {
            pstDevPass->bInternalInputDequeueEvent = TRUE;
            CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
        }
    }
    if (bDequeueOutput && !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist))
        _MI_SYS_Pass_TryDequeueOutputTaskNoLock(pstRTInfo, pstDevPass);
}

MI_S32 MI_SYS_Pass_NotifySyncDevConfig(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 bWaitCmdqDone, MI_S32 s32TimeOutMs)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevPass_t *pstDevPass;
    MI_VIRT vEnterJiffies;
    MI_S32 s32WaitMs;
    MI_U32 u32CostMs;

    vEnterJiffies = CamOsGetJiffies();
    MI_SYS_BUG_ON(4672, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(4673, s32PassId < 0 || s32PassId >= pstModDev->u32DevPassNum);
    pstDevPass = &pstModDev->pstDevPasses[s32PassId];

    CamOsTsemDown(&pstDevPass->stSyncDevSemlock);
    if (pstDevPass->bNeedSyncDevConfig || pstDevPass->bWaitCmdqDone)
    {
        DBG_WRN(4679, "NotifySyncDevConfig is wait, due to double call");
        CamOsTsemUp(&pstDevPass->stSyncDevSemlock);
        return MI_ERR_SYS_FAILED;
    }
    pstDevPass->bWaitCmdqDone = bWaitCmdqDone;
    pstDevPass->bNeedSyncDevConfig = TRUE;
    CamOsTsemUp(&pstDevPass->stSyncDevSemlock);

    s32WaitMs = s32TimeOutMs < 0 ? 100 : s32TimeOutMs;
    do
    {
        CamOsConditionTimedWait(&pstDevPass->dev_config_sync_waitqueue, !pstDevPass->bWaitCmdqDone, s32WaitMs);
    } while (pstDevPass->bWaitCmdqDone == TRUE && s32TimeOutMs < 0);

    if (s32TimeOutMs > 0)
    {
        u32CostMs = CamOsJiffiesToMs(CamOsJiffiesDiff(vEnterJiffies, CamOsGetJiffies()));
        if (u32CostMs > s32WaitMs)
            DBG_WRN(4704, "NotifySync mod%u dev%u pass%u timeout for %dms\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, u32CostMs);
        if (pstDevPass->bWaitCmdqDone)
            return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

void MI_SYS_Pass_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId, MI_BOOL bForceWakeup)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON(4715, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(4716, s32PassId < 0 || s32PassId >= pstModDev->u32DevPassNum);
    pstDevPass = &pstModDev->pstDevPasses[s32PassId];

    if (_MI_SYS_IMPL_RejectCmdq(pstDevPass)
        || (pstDevPass->stPassOpsInfo.WakeUpBySelf && pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->s32PassId, pstDevPass->pstModDev->pUsrData)) || bForceWakeup)
    {
        if (pstDevPass->pstModDev->bEnableChnIsrCheck)
        {
            BUG_ON(s32ChnId < 0 || s32ChnId >= pstDevPass->pstModDev->u32DevChnNum);
            CamOsAtomicIncReturn(&pstDevPass->pstModDev->astDevChn[s32ChnId].chnIsrDone);
        }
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

static inline MI_S32 _MI_SYS_Pass_ForceDropAllBufInQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_SYS_Buf_Ref_t *pstTempBufRef;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;

    MI_SYS_BUG_ON(4744, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);
    pstModDev = pstDevPass->pstModDev;
    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        pstChnPass = &pstModDev->astDevChn[u32ChnId].astChnPass[pstDevPass->s32PassId];
        for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++)
        {
            pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
            MI_SYS_BUG_ON(4753, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(4754, pstInputPort->pstChnPass != pstChnPass);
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
        }
    }
    return MI_SUCCESS;
}
