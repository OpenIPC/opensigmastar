#ifndef _MI_SYS_LOCAL_H_
#define _MI_SYS_LOCAL_H_

#include <linux/kernel.h>
#include "mi_common_datatype.h"
#include "mi_sys_impl.h"
#include "mi_sys_ringpool.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_pm.h"

MI_U32 MI_SYS_BUF_GetFrameBufSize(MI_SYS_BufFrameConfig_t *pstFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_BufFrameSpecial_t *pstFrameDataInfo, MI_BOOL bCrcCheck);
MI_S32 MI_SYS_BUF_GetModParaInfoArray(MI_SYS_BufInfo_t *pstBufInfo, mi_sys_ModParaInfoArray_t *pstArray);
MI_S32 MI_SYS_BUF_PutModParaInfoArray(MI_SYS_BufInfo_t *pstBufInfo, mi_sys_ModParaInfoArray_t *pstArray);
void MI_SYS_CMDQ_ResetIsrNotify(MI_U32 u32CmdqId, void *pData);
void MI_SYS_CMDQ_GetBufMap(MI_U32 *u32Size, MI_PHY *phyAddr);
MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId);
MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs);
MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_S32 s32TimeOutMs);
MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId);
MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);
MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);
MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);
MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);
MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr);
MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);
MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_GetPeerInputPortsBufExtConf(mi_sys_BindChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstRetConf);
MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache);
MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U64 u64SidebandMsg);
MI_S32 MI_SYS_IMPL_SetMaxEnqueueTasks(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_U16 u16ChannelId, MI_U32 u32MaxTasksNum);
MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_BOOL bClear);
MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, mi_sys_Allocator_t *pstUserAllocator);
MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);
MI_BOOL MI_SYS_MMA_PhyAddrIsInMmaHeapRange(MI_PHY phyAddr, MI_U32 u32Size);
void MI_SYS_MPROTECT_CpuBusAddrToMiuOffset(long long unsigned int cpu_bus_addr, unsigned int *miu, long unsigned int *offset);
void MI_SYS_MPROTECT_GetMiuInfo(MI_BOOL *bMiuProtectEnabled, MI_BOOL *bKprotectEnabled, MI_SYS_MPROTECT_Ranges_t **pstKranges);
MI_S32 MI_SYS_MPROTECT_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId, long long unsigned int cpu_bus_start_addr, long long unsigned int cpu_bus_end_addr, int flag);
MI_S32 MI_SYS_MPROTECT_SetMiuProtectMma(MI_U8 *pu8MmaHeapName, MI_U32 *au32ClientId, MI_U32 u32ClientIdNum, int flag);
MI_S32 MI_SYS_Mma_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr);
MI_S32 MI_SYS_PASS_DoDirectBufTask(mi_sys_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs);
MI_S32 MI_SYS_PASS_EnsureInportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U8 u8BkRefFifoDepth);
MI_S32 MI_SYS_PASS_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U8 u8BkRefFifoDepth);
MI_S32 MI_SYS_PASS_NotifySyncDevConfig(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S32 bWaitCmdqDone, MI_S32 s32TimeOutMs);
MI_S32 MI_SYS_PM_StrResume(void);
void *MI_SYS_PROC_DebugGetRefDbgParam(void);
void MI_SYS_PROC_DebugInitMod(MI_ModuleId_e eModuleId, void *pstModuleParam);
MI_S32 MI_SYS_RINGPOOL_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_BOOL bSliceClosed, mi_sys_RingPoolRecord_t *pNextContentRecord);
MI_S32 MI_SYS_RINGPOOL_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecord_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock);
MI_S32 MI_SYS_RINGPOOL_Create(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, mi_sys_RingPoolConfig_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle);
MI_S32 MI_SYS_RINGPOOL_Destory(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_SYS_RINGPOOL_HANDLE handle);
MI_S32 MI_SYS_RINGPOOL_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle);
MI_S32 MI_SYS_RINGPOOL_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecord_t *pNextFreeSpace, mi_sys_RingPoolRecord_t *pPrevFreeSpace, MI_BOOL bPosRest);
MI_S32 MI_SYS_RINGPOOL_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, mi_sys_RingPoolRecord_t *pNextFreeSpace, mi_sys_RingPoolRecord_t *pPrevFreeSpace, MI_BOOL bPosRest);
MI_S32 MI_SYS_RINGPOOL_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag);
MI_S32 MI_SYS_RINGPOOL_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);
MI_S32 MI_SYS_RINGPOOL_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);
MI_S32 MI_SYS_RINGPOOL_GetHeadRecordUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);
MI_S32 MI_SYS_RINGPOOL_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);
MI_S32 MI_SYS_RINGPOOL_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);
MI_S32 MI_SYS_RINGPOOL_GetTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecord_t *pNextFreeSpace);
MI_S32 MI_SYS_RINGPOOL_ModifyStreamStartPa(MI_SYS_RINGPOOL_HANDLE handle, MI_PHY phyStreamStartPa, MI_PHY phyNewPa);
MI_S32 MI_SYS_RINGPOOL_PutHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);
MI_S32 MI_SYS_RINGPOOL_PutHeadRecordWithPATimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_U64 PA, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);
MI_S32 MI_SYS_RINGPOOL_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR);
MI_S32 MI_SYS_RINGPOOL_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR);
MI_S32 MI_SYS_RINGPOOL_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize);
void MI_SYS_VMA_UnVmap(void *pVirtAddr);
void *MI_SYS_VMA_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

MI_S32 MI_SYS_IMPL_SetDevPassDoCmdqReset(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId);
MI_S32 MI_SYS_RINGPOOL_ModifyAllUnreadRecordStatus(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecordStatus_e eRecordStatus, MI_BOOL bFromISR);
MI_BOOL MI_SYS_PASS_SelfThreadDrive(MI_SYS_IMPL_DevPass_t *pstDevPass);
MI_BOOL MI_SYS_PASS_IsInputPortInInputTask(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask);
MI_BOOL MI_SYS_PASS_IsOutputPortInOutputTask(MI_SYS_IMPL_OutputPort_t *pstOutputPort, MI_SYS_IMPL_InternalChnOutputTaskInfo_t *pstOutputTask);

extern MI_BOOL g_bStrSuspendPreparing;

static __maybe_unused MI_S64 _mi_sys_GetBootTimeInNs(void)
{
    CamOsTimespec_t ts;
    MI_U64          u64CurrentBootNs;

    CamOsGetMonotonicTime(&ts);
    u64CurrentBootNs = (MI_S64)ts.nSec * 1000000000 + ts.nNanoSec;
    return u64CurrentBootNs;
}

static __maybe_unused MHAL_CMDQ_CmdqInterface_t *_MI_SYS_CMDQ_GetPhaseMhalcmdq(MI_SYS_CMDQ_Info_t *pstCMDQ)
{
    if (!pstCMDQ)
        return NULL;
    return pstCMDQ->pstInterfaceData;
}

static __maybe_unused MI_U16 _MI_SYS_CMDQ_GetNextSwFence(MI_SYS_CMDQ_Info_t *pstCMDQ)
{
    return pstCMDQ->u16LastKickOffFence + 1;
}

static __maybe_unused MI_BOOL _MI_SYS_CMDQ_IsFenceGe(MI_U16 u16FirstFence, MI_U16 u16SecondFence)
{
    return ((u16FirstFence >= u16SecondFence) ? (u16FirstFence - u16SecondFence) : (u16FirstFence + 0x10000 - u16SecondFence)) <= 0x7FFFU;
}

static __maybe_unused void MI_SYS_PM_RuntimeTryWake(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId)
{
}

static __maybe_unused void MI_SYS_PM_RuntimeTrySleep(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId)
{
}

static __maybe_unused MI_BOOL MI_SYS_PM_RuntimeSuspendCheck(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    return FALSE;
}

static __maybe_unused MI_S32 MI_SYS_PM_RuntimeSuspendDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    return MI_SUCCESS;
}

static __maybe_unused MI_S32 MI_SYS_PM_RuntimeResumeDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    return MI_SUCCESS;
}

static __maybe_unused void _MI_SYS_IMPL_StaticChnPassPerf(MI_SYS_IMPL_ChnPass_t *pstChnPass, MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps, MI_U32 u32TimeCostInNs)
{
    MI_SYS_IMPL_ChnPassStaticInfo_t *pstStatics;

    if (!pstChnPass || pstChnPass->u32MagicNumber != 0x4d434153)
    {
        MI_SYS_PROC_BugOn(1743);
    }

    pstStatics = &pstChnPass->stChnPassPerfStatics;
    pstStatics->u32CurAccumFPS[eOps]++;
    pstStatics->u32CurAccumVariance[eOps] += abs((MI_S32)(u32TimeCostInNs - pstStatics->u32LastUpdatedAverage[eOps]));
    pstStatics->u32AccumMaxVal[eOps] = pstStatics->u32AccumMaxVal[eOps] >= u32TimeCostInNs ? pstStatics->u32AccumMaxVal[eOps] : u32TimeCostInNs;
    pstStatics->u32CurAccumTimeInNS[eOps] += u32TimeCostInNs;

    if (CamOsJiffiesDiff(pstStatics->u64LastUpdateFPSJiffies[eOps], CamOsGetJiffies()) >= CamOsGetHz())
    {
        pstStatics->u32LastUpdatedFPS[eOps] = pstStatics->u32CurAccumFPS[eOps];
        if (pstStatics->u32LastUpdatedFPS[eOps])
        {
            pstStatics->u32LastUpdatedVariance[eOps] = pstStatics->u32CurAccumVariance[eOps] / pstStatics->u32LastUpdatedFPS[eOps];
            pstStatics->u32LastUpdatedAverage[eOps]  = pstStatics->u32CurAccumTimeInNS[eOps] / pstStatics->u32LastUpdatedFPS[eOps];
        }
        else
        {
            pstStatics->u32LastUpdatedVariance[eOps] = 0;
            pstStatics->u32LastUpdatedAverage[eOps]  = 0;
        }
        pstStatics->u32LastUpdatedMaxVal[eOps]    = pstStatics->u32AccumMaxVal[eOps];
        pstStatics->u32AccumMaxVal[eOps]          = 0;
        pstStatics->u32CurAccumVariance[eOps]     = 0;
        pstStatics->u32CurAccumFPS[eOps]          = 0;
        pstStatics->u32CurAccumTimeInNS[eOps]     = 0;
        pstStatics->u64LastUpdateFPSJiffies[eOps] = CamOsGetJiffies();
    }
}

static __maybe_unused void _MI_SYS_IMPL_DevChnPassPerf(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_SYS_IMPL_DevPassOpsType_e eOps, MI_U32 u32TimeCostInNs)
{
    MI_SYS_IMPL_DevPassStaticInfo_t *pstStatics;

    if (!pstDevPass || pstDevPass->u32MagicNumber != 0x4d504153)
    {
        MI_SYS_PROC_BugOn(1783);
    }

    pstStatics = &pstDevPass->stDevPassPerfStatics;
    pstStatics->u32CurAccumFPS[eOps]++;
    pstStatics->u32CurAccumVariance[eOps] += abs((MI_S32)(u32TimeCostInNs - pstStatics->u32LastUpdatedAverage[eOps]));
    pstStatics->u32AccumMaxVal[eOps] = pstStatics->u32AccumMaxVal[eOps] >= u32TimeCostInNs ? pstStatics->u32AccumMaxVal[eOps] : u32TimeCostInNs;
    pstStatics->u32CurAccumTimeInNS[eOps] += u32TimeCostInNs;

    if (CamOsJiffiesDiff(pstStatics->u64LastUpdateFPSJiffies[eOps], CamOsGetJiffies()) >= CamOsGetHz())
    {
        pstStatics->u32LastUpdatedFPS[eOps] = pstStatics->u32CurAccumFPS[eOps];
        if (pstStatics->u32LastUpdatedFPS[eOps])
        {
            pstStatics->u32LastUpdatedVariance[eOps] = pstStatics->u32CurAccumVariance[eOps] / pstStatics->u32LastUpdatedFPS[eOps];
            pstStatics->u32LastUpdatedAverage[eOps]  = pstStatics->u32CurAccumTimeInNS[eOps] / pstStatics->u32LastUpdatedFPS[eOps];
        }
        else
        {
            pstStatics->u32LastUpdatedVariance[eOps] = 0;
            pstStatics->u32LastUpdatedAverage[eOps]  = 0;
        }
        pstStatics->u32LastUpdatedMaxVal[eOps]    = pstStatics->u32AccumMaxVal[eOps];
        pstStatics->u32AccumMaxVal[eOps]          = 0;
        pstStatics->u32CurAccumVariance[eOps]     = 0;
        pstStatics->u32CurAccumFPS[eOps]          = 0;
        pstStatics->u32CurAccumTimeInNS[eOps]     = 0;
        pstStatics->u64LastUpdateFPSJiffies[eOps] = CamOsGetJiffies();
    }
}

static __maybe_unused MI_BOOL _MI_SYS_IMPL_RejectCmdq(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_U32 u32CmdqBufSize = 0;

    if (pstDevPass && pstDevPass->stPassOpsInfo.RejectCmdq)
    {
        return pstDevPass->stPassOpsInfo.RejectCmdq(pstDevPass->pstModDev, pstDevPass->u8PassId, &u32CmdqBufSize, pstDevPass->pstModDev->pUsrData) != FALSE;
    }

    return TRUE;
}

static __maybe_unused MI_U32 _MI_SYS_IMPL_DevPassCmdqBufSize(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_U32 u32CmdqBufSize = 0;

    if (pstDevPass && pstDevPass->stPassOpsInfo.RejectCmdq)
    {
        pstDevPass->stPassOpsInfo.RejectCmdq(pstDevPass->pstModDev, pstDevPass->u8PassId, &u32CmdqBufSize, pstDevPass->pstModDev->pUsrData);
    }

    return u32CmdqBufSize;
}

static __maybe_unused const char *_MI_SYS_IMPL_ChnPassActionName(MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps)
{
    switch (eOps)
    {
        case E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK:
            return "OnPreProcessInputTask";
        case E_MI_SYS_CHNOPS_PREPARE_OUTPUTTASKMETAINFO:
            return "OnPrepareOutputTaskMetaInfo";
        case E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK:
            return "EnqueueInputTask";
        case E_MI_SYS_CHNOPS_BARRIER_INPUTTASK:
            return "BarrierInputTask";
        case E_MI_SYS_CHNOPS_CHECK_INPUTTASK:
            return "CheckInputTaskStatus";
        case E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK:
            return "DequeueInputTask";
        case E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK:
            return "OnPollingAsyncOutputTaskConfig";
        case E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK:
            return "EnqueueAsyncOutputTask";
        case E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK:
            return "BarrierAsyncOutputTask";
        case E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK:
            return "CheckOutputTaskStatus";
        case E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK:
            return "DequeueOutputTask";
        case E_MI_SYS_CHNOPS_FINISH_DMA_DISPATCH:
            return "FinDMADispatch";
        default:
            MI_SYS_PROC_BugOn(1848);
            return "INVALID_CHNPASS_OPS";
    }
}

static __maybe_unused MI_BOOL _MI_SYS_IMPL_CheckReturnValue(MI_SYS_INFERGRAPH_ChnPassOpsType_e eOps, MI_S32 s32RetValue)
{
    switch (eOps)
    {
        case E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK:
        case E_MI_SYS_CHNOPS_PREPARE_OUTPUTTASKMETAINFO:
            return s32RetValue <= E_MI_SYS_TASK_PREPARE_DROP;
        case E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK:
        case E_MI_SYS_CHNOPS_CHECK_INPUTTASK:
        case E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK:
        case E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK:
        case E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK:
        case E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK:
            return s32RetValue <= E_MI_SYS_TASK_PARTIAL_DONE;
        default:
            return TRUE;
    }
}

#endif
