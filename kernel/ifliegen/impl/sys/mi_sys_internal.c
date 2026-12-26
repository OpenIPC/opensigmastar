#include "mi_sys_pm.h"
#include "mi_device.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_mma.h"
#include "mi_sys_pass.h"
#include "mi_sys_ringpool.h"
#include "mi_sys_timer.h"
#include "mi_sys_vma.h"
#include "mi_sys_dma.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

extern CamOsRwsem_t mi_sysApiCallRwsem;

static MI_SYS_DRV_HANDLE _mi_sys_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, void *pstModuleParam,
                                     CamProcEntry_t *proc_dir_entry)
{
    return MI_SYS_IMPL_RegisterDev(pstModuleInfo, pUsrData, pstModuleParam, proc_dir_entry);
}

static MI_SYS_DRV_HANDLE _mi_sys_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModuleInfo, void *pUsrData, void *pstModuleParam,
                                        CamProcEntry_t *proc_dir_entry)
{
    return MI_SYS_IMPL_RegisterDevRel(pstModuleInfo, pUsrData, pstModuleParam, proc_dir_entry);
}

static MI_S32 _mi_sys_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_S32 s32Ret;

    CamOsRwsemDownWrite(&mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_UnRegisterDev(miSysDrvHandle);
    CamOsRwsemUpWrite(&mi_sysApiCallRwsem);
    return s32Ret;
}

static MI_S32 _mi_sys_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara,
                            MI_S32 (*fpExecCmd)(mi_sys_DebugHandle_t, MI_U8, MI_U8, MI_U8 **, void *),
                            MI_SYS_DRV_HANDLE hHandle)
{
    return MI_SUCCESS;
}

static MI_S32 _mi_sys_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId,
                                       MI_U64 *pu64SidebandMsg)
{
    return MI_SYS_IMPL_GetOutputPortSidebandMsg(miSysDrvHandle, u16ChnId, u8PassId, u8PortId, pu64SidebandMsg, FALSE);
}

static MI_S32 _mi_sys_GetOutputPortSidebandMsgWithClear(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId,
                                                MI_U8 u8PortId, MI_U64 *pu64SidebandMsg)
{
    return MI_SYS_IMPL_GetOutputPortSidebandMsg(miSysDrvHandle, u16ChnId, u8PassId, u8PortId, pu64SidebandMsg, TRUE);
}

static MI_S32 _mi_sys_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_S32 s32Ret;

    CamOsRwsemDownWrite(&mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_UnBindChnPort(pstSrcChnPort, pstDstChnPort);
    CamOsRwsemUpWrite(&mi_sysApiCallRwsem);
    return s32Ret;
}

static void _mi_sys_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId, MI_BOOL bForceWakeup)
{
    MI_SYS_PASS_NotifyWakeupISREvent(miSysDrvHandle, u8PassId, s16ChnId, bForceWakeup);
}

static void _mi_sys_NotifyWakeupForceCheck(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId)
{
    MI_SYS_PASS_NotifyWakeupForceCheck(miSysDrvHandle, u8PassId, s16ChnId);
}

static MI_S32 _mi_sys_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName,
                                     MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    mi_sys_AllocInfo_t stAllocInfo;

    stAllocInfo.bTail    = bTailAlloc;
    stAllocInfo.u32Align = g_stMiSysModParam.u32MemAllocAlignSize;
    return MI_SYS_MMA_PrivateDevChnHeapAlloc(miSysDrvHandle, s16ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr,
                                             &stAllocInfo);
}

static MI_S32 _mi_sys_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_PHY phyAddr)
{
    return MI_SYS_MMA_PrivateDevChnHeapFree(miSysDrvHandle, phyAddr);
}

static void _mi_sys_RecodeTimeStamp(MI_S32 mark, char *pszName)
{
    MI_COMMON_RecodeTimeStamp(mark, pszName);
}

mi_sys_InternalApis_t g_miSysInternalApis = {
    .mi_sys_EnableChannel = MI_SYS_IMPL_EnableChannel,
    .mi_sys_RegisterDev = _mi_sys_RegisterDev,
    .mi_sys_RegisterDevRel = _mi_sys_RegisterDevRel,
    .mi_sys_UnRegisterDev = _mi_sys_UnRegisterDev,
    .mi_sys_GetChnBufInfo = MI_SYS_IMPL_GetChnBufInfo,
    .mi_sys_MmaAlloc = MI_SYS_Mma_Alloc,
    .mi_sys_MmaFree = MI_SYS_Mma_Free,
    .mi_sys_Vmap = MI_SYS_VMA_Vmap,
    .mi_sys_UnVmap = MI_SYS_VMA_UnVmap,
    .mi_sys_VFlushInvCache = MI_SYS_VMA_FlushInvCache,
    .mi_sys_SetPeerOutputPortCusAllocator = MI_SYS_IMPL_SetPeerOutputPortCusAllocator,
    .mi_sys_MmapBufToMultiUserVirAddr = MI_SYS_IMPL_MmapBufToMultiUserVirAddr,
    .mi_sys_UnmapBufToMultiUserVirAddr = MI_SYS_IMPL_UnmapBufToMultiUserVirAddr,
    .mi_sys_DisableChannel = MI_SYS_IMPL_DisableChannel,
    .mi_sys_EnableOutputPort = MI_SYS_IMPL_EnableOutputPort,
    .mi_sys_DisableOutputPort = MI_SYS_IMPL_DisableOutputPort,
    .mi_sys_SetMaxEnqueueTasks = MI_SYS_IMPL_SetMaxEnqueueTasks,
    .mi_sys_SetOutputPortBufExtConf = MI_SYS_IMPL_SetOutputPortBufExtConf,
    .mi_sys_GetOutputPortBufExtConf = MI_SYS_IMPL_GetOutputPortBufExtConf,
    .mi_sys_SetOutputPortBufClearConf = MI_SYS_IMPL_SetOutputPortBufClearConf,
    .mi_sys_EnableInputPort = MI_SYS_IMPL_EnableInputPort,
    .mi_sys_DisableInputPort = MI_SYS_IMPL_DisableInputPort,
    .mi_sys_SetInputPortBufExtConf = MI_SYS_IMPL_SetInputPortBufExtConf,
    .mi_sys_GetInputPortBufExtConf = MI_SYS_IMPL_GetInputPortBufExtConf,
    .mi_sys_SetInputPortBufClearConf = MI_SYS_IMPL_SetInputPortBufClearConf,
    .mi_sys_UnBindChnPort = _mi_sys_UnBindChnPort,
    .mi_sys_EnsureOutportBkRefFifoDepth = MI_SYS_PASS_EnsureOutportBKRefFifoDepth,
    .mi_sys_EnsureInportBkRefFifoDepth = MI_SYS_PASS_EnsureInportBKRefFifoDepth,
    .mi_sys_SetInputPortSidebandMsg = MI_SYS_IMPL_SetInputPortSidebandMsg,
    .mi_sys_GetOutputPortSidebandMsg = _mi_sys_GetOutputPortSidebandMsg,
    .mi_sys_GetOutputPortSidebandMsgWithClear = _mi_sys_GetOutputPortSidebandMsgWithClear,
    .mi_sys_NotifySyncDevConfig = MI_SYS_PASS_NotifySyncDevConfig,
    .mi_sys_NotifyWakeupIsrEvent = _mi_sys_NotifyWakeupISREvent,
    .mi_sys_RegistCommand = _mi_sys_RegistCommand,
    .mi_sys_MemsetPa = MI_SYS_DMA_MemsetPa,
    .mi_sys_MemcpyPa = MI_SYS_DMA_MemcpyPa,
    .mi_sys_BufFillPa = MI_SYS_DMA_BufFillPa,
    .mi_sys_BufBlitPa = MI_SYS_DMA_BufBlitPa,
    .mi_sys_RingPoolCreate = MI_SYS_RINGPOOL_Create,
    .mi_sys_RingPoolDestroy = MI_SYS_RINGPOOL_Destory,
    .mi_sys_RingPoolEnsureTailSpaceInIsr = MI_SYS_RINGPOOL_EnsureTailSpaceInISR,
    .mi_sys_RingPoolEnsureTailSpaceTimeout = MI_SYS_RINGPOOL_EnsureTailSpaceTimeout,
    .mi_sys_RingpoolGetHeadRecordInIsr = MI_SYS_RINGPOOL_GetHeadRecordInISR,
    .mi_sys_RingPoolGetHeadRecordTimeout = MI_SYS_RINGPOOL_GetHeadRecordTimeout,
    .mi_sys_RingPoolPutHeadRecordTimeout = MI_SYS_RINGPOOL_PutHeadRecordTimeout,
    .mi_sys_RingPoolPutHeadRecordWithPaTimeout = MI_SYS_RINGPOOL_PutHeadRecordWithPATimeout,
    .mi_sys_RingPoolGetHeadRecordUnrelease = MI_SYS_RINGPOOL_GetHeadRecordUnrelease,
    .mi_sys_RingPoolReleaseHeadRecord = MI_SYS_RINGPOOL_ReleaseHeadRecord,
    .mi_sys_RingpoolGetRecordTotalNum = MI_SYS_RINGPOOL_GetRecordTotalNum,
    .mi_sys_RingpoolGetRecordUnreadNum = MI_SYS_RINGPOOL_GetRecordUnreadNum,
    .mi_sys_RingpoolGetHeadRecordTotalNum = MI_SYS_RINGPOOL_GetHeadRecordTotalNum,
    .mi_sys_RingPoolAppendTailContentTailRecord = MI_SYS_RINGPOOL_AppendTailContentTailRecord,
    .mi_sys_RingPoolCancelUnFinishedTailRecord = MI_SYS_RINGPOOL_CancelUnFinishedTailRecord,
    .mi_sys_RingPoolReleaseTailRecord = MI_SYS_RINGPOOL_ReleaseTailRecord,
    .mi_sys_RingPoolGetRingPoolTotalSpace = MI_SYS_RINGPOOL_GetTotalSpace,
    .mi_sys_RingPoolDumpRecordInfo = MI_SYS_RINGPOOL_DumpRecordInfo,
    .mi_sys_RingPoolSetRecordMinAllocSize = MI_SYS_RINGPOOL_SetRecordMinAllocSize,
    .mi_sys_RingpoolModifyStreamStartPa = MI_SYS_RINGPOOL_ModifyStreamStartPa,
    .mi_sys_RingPoolModifyAllUnreadRecordStatus = MI_SYS_RINGPOOL_ModifyAllUnreadRecordStatus,
    .mi_sys_GetCurPts = MI_SYS_IMPL_GetCurPts,
    .mi_sys_PrivateDevChnHeapAlloc = _mi_sys_PrivateDevChnHeapAlloc,
    .mi_sys_PrivateDevChnHeapAlloc2 = MI_SYS_MMA_PrivateDevChnHeapAlloc,
    .mi_sys_PrivateDevChnHeapFree = _mi_sys_PrivateDevChnHeapFree,
    .mi_sys_PhyAddrIsInMmaHeapRange = MI_SYS_MMA_PhyAddrIsInMmaHeapRange,
    .mi_sys_Mmap = MI_SYS_VMA_Mmap,
    .mi_sys_Munmap = MI_SYS_VMA_Munmap,
    .mi_sys_SetChnOutputPortDepth = MI_SYS_IMPL_SetChnOutputPortDepth,
    .mi_sys_GetModuleMMaHeapName = MI_SYS_IMPL_GetModuleMMaHeapName,
    .mi_sys_FreeMmapReservedArea = MI_SYS_IMPL_FreeMMAPReservedArea,
    .mi_sys_RecodeTimeStamp = _mi_sys_RecodeTimeStamp,
    .mi_sys_DoDirectBufTask = MI_SYS_PASS_DoDirectBufTask,
    .mi_sys_RegisterHwTimer = MI_SYS_TIMER_Register,
    .mi_sys_EnableTimer = MI_SYS_TIMER_Enable,
    .mi_sys_DisableTimer = MI_SYS_TIMER_Disable,
    .mi_sys_ModTimer = MI_SYS_TIMER_Mod,
    .mi_sys_UnRegisterHwTimer = MI_SYS_TIMER_UnRegister,
    .mi_sys_GetDeviceBaseAddr = MI_SYS_IMPL_GetDeviceBaseAddr,
    .mi_sys_SetMiuProtectMma = MI_SYS_MPROTECT_SetMiuProtectMma,
    .mi_sys_SetMiuProtect = MI_SYS_MPROTECT_SetMiuProtect,
    .mi_sys_SetChnOutputPortUserFrc = MI_SYS_IMPL_SetChnOutputPortUserFrc,
    .mi_sys_PmTryWake = MI_SYS_PM_RuntimeTryWake,
    .mi_sys_PmTrySleep = MI_SYS_PM_RuntimeTrySleep,
    .mi_sys_GetFrameBufSize = MI_SYS_BUF_GetFrameBufSize,
    .mi_sys_GetPeerInputPortsBufExtConf = MI_SYS_IMPL_GetPeerInputPortsBufExtConf,
    .mi_sys_PutModParaInfoArray = MI_SYS_BUF_PutModParaInfoArray,
    .mi_sys_GetModParaInfoArray = MI_SYS_BUF_GetModParaInfoArray,
    .mi_sys_DebugGetRefDbgParam = MI_SYS_PROC_DebugGetRefDbgParam,
    .mi_sys_DebugInitMod = MI_SYS_PROC_DebugInitMod,
    .mi_sys_NotifyWakeupForceCheck = _mi_sys_NotifyWakeupForceCheck,
    .mi_sys_SetDevPassDoCmdqReset = MI_SYS_IMPL_SetDevPassDoCmdqReset,
};
