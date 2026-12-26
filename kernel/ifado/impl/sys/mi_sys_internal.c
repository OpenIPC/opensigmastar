#include "mi_sys_pm.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_mma.h"
#include "mi_sys_pass.h"
#include "mi_sys_ringpool.h"
#include "mi_sys_timer.h"
#include "mi_sys_vma.h"
#include "mi_sys_dma.h"

extern CamOsRwsem_t mi_sysApiCallRwsem;

static MI_SYS_DRV_HANDLE RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, void *pstModuleParam,
                                     CamProcEntry_t *proc_dir_entry)
{
    return MI_SYS_IMPL_RegisterDev(pstModuleInfo, pUsrData, pstModuleParam, proc_dir_entry);
}

static MI_SYS_DRV_HANDLE RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModuleInfo, void *pUsrData, void *pstModuleParam,
                                        CamProcEntry_t *proc_dir_entry)
{
    return MI_SYS_IMPL_RegisterDevRel(pstModuleInfo, pUsrData, pstModuleParam, proc_dir_entry);
}

static MI_S32 UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_S32 s32Ret;

    CamOsRwsemDownWrite(&mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_UnRegisterDev(miSysDrvHandle);
    CamOsRwsemUpWrite(&mi_sysApiCallRwsem);
    return s32Ret;
}

static MI_S32 RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara,
                            MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *),
                            MI_SYS_DRV_HANDLE hHandle)
{
    return MI_SUCCESS;
}

static MI_S32 GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId,
                                       MI_U64 *pu64SidebandMsg)
{
    return MI_SYS_IMPL_GetOutputPortSidebandMsg(miSysDrvHandle, u16ChnId, u8PassId, u8PortId, pu64SidebandMsg, FALSE);
}

static MI_S32 GetOutputPortSidebandMsgWithClear(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId,
                                                MI_U8 u8PortId, MI_U64 *pu64SidebandMsg)
{
    return MI_SYS_IMPL_GetOutputPortSidebandMsg(miSysDrvHandle, u16ChnId, u8PassId, u8PortId, pu64SidebandMsg, TRUE);
}

static MI_S32 UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_S32 s32Ret;

    CamOsRwsemDownWrite(&mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_UnBindChnPort(pstSrcChnPort, pstDstChnPort);
    CamOsRwsemUpWrite(&mi_sysApiCallRwsem);
    return s32Ret;
}

static void NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId, MI_BOOL bForceWakeup)
{
    MI_SYS_Pass_NotifyWakeupISREvent(miSysDrvHandle, u8PassId, s16ChnId, bForceWakeup);
}

static void NotifyWakeupForceCheck(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId)
{
    MI_SYS_Pass_NotifyWakeupForceCheck(miSysDrvHandle, u8PassId, s16ChnId);
}

static MI_S32 PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName,
                                     MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    MI_SYS_AllocInfo_t stAllocInfo;

    stAllocInfo.bTail    = bTailAlloc;
    stAllocInfo.u32Align = gstMiSysModParam.g_memAllocAlignSize;
    return MI_SYS_Mma_PrivateDevChnHeapAlloc(miSysDrvHandle, s16ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr,
                                             &stAllocInfo);
}

static MI_S32 PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_PHY phyAddr)
{
    return MI_SYS_Mma_PrivateDevChnHeapFree(miSysDrvHandle, phyAddr);
}

static void RecodeTimeStamp(MI_S32 mark, char *pszName)
{
}

mi_sys_internal_apis_t g_mi_sys_internal_apis = {
    .mi_sys_EnableChannel = MI_SYS_IMPL_EnableChannel,
    .mi_sys_RegisterDev = RegisterDev,
    .mi_sys_RegisterDevRel = RegisterDevRel,
    .mi_sys_UnRegisterDev = UnRegisterDev,
    .mi_sys_GetChnBufInfo = MI_SYS_IMPL_GetChnBufInfo,
    .mi_sys_MMA_Alloc = MI_SYS_Mma_Alloc,
    .mi_sys_MMA_Free = MI_SYS_Mma_Free,
    .mi_sys_Vmap = MI_SYS_Vma_Vmap,
    .mi_sys_UnVmap = MI_SYS_Vma_UnVmap,
    .mi_sys_VFlushInvCache = MI_SYS_Vma_FlushInvCache,
    .mi_sys_SetInputPortUsrAllocator = MI_SYS_IMPL_SetInputPortUsrAllocator,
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
    .mi_sys_UnBindChnPort = UnBindChnPort,
    .mi_sys_EnsureOutportBkRefFifoDepth = MI_SYS_Pass_EnsureOutportBKRefFifoDepth,
    .mi_sys_EnsureInportBkRefFifoDepth = MI_SYS_Pass_EnsureInportBKRefFifoDepth,
    .mi_sys_SetInputPortSidebandMsg = MI_SYS_IMPL_SetInputPortSidebandMsg,
    .mi_sys_GetOutputPortSidebandMsg = GetOutputPortSidebandMsg,
    .mi_sys_GetOutputPortSidebandMsgWithClear = GetOutputPortSidebandMsgWithClear,
    .mi_sys_NotifySyncDevConfig = MI_SYS_Pass_NotifySyncDevConfig,
    .mi_sys_NotifyWakeupISREvent = NotifyWakeupISREvent,
    .mi_sys_RegistCommand = RegistCommand,
    .mi_sys_MemsetPa = MI_SYS_Dma_MemsetPa,
    .mi_sys_MemcpyPa = MI_SYS_Dma_MemcpyPa,
    .mi_sys_BufFillPa = MI_SYS_Dma_BufFillPa,
    .mi_sys_BufBlitPa = MI_SYS_Dma_BufBlitPa,
    .mi_sys_RingPool_Create = MI_SYS_Ringpool_Create,
    .mi_sys_RingPool_Destroy = MI_SYS_Ringpool_Destory,
    .mi_sys_RingPool_EnsureTailSpaceInISR = MI_SYS_Ringpool_EnsureTailSpaceInISR,
    .mi_sys_RingPool_EnsureTailSpaceTimeout = MI_SYS_Ringpool_EnsureTailSpaceTimeout,
    .mi_sys_Ringpool_GetHeadRecordInISR = MI_SYS_Ringpool_GetHeadRecordInISR,
    .mi_sys_RingPool_GetHeadRecordTimeout = MI_SYS_Ringpool_GetHeadRecordTimeout,
    .mi_sys_RingPool_PutHeadRecordTimeout = MI_SYS_Ringpool_PutHeadRecordTimeout,
    .mi_sys_RingPool_PutHeadRecordWithPATimeout = MI_SYS_Ringpool_PutHeadRecordWithPATimeout,
    .mi_sys_RingPool_GetHeadRecordUnrelease = MI_SYS_Ringpool_GetHeadRecordUnrelease,
    .mi_sys_RingPool_ReleaseHeadRecord = MI_SYS_Ringpool_ReleaseHeadRecord,
    .mi_sys_Ringpool_GetRecordTotalNum = MI_SYS_Ringpool_GetRecordTotalNum,
    .mi_sys_Ringpool_GetRecordUnreadNum = MI_SYS_Ringpool_GetRecordUnreadNum,
    .mi_sys_Ringpool_GetHeadRecordTotalNum = MI_SYS_Ringpool_GetHeadRecordTotalNum,
    .mi_sys_RingPool_AppendTailContentTailRecord = MI_SYS_Ringpool_AppendTailContentTailRecord,
    .mi_sys_RingPool_CancelUnFinishedTailRecord = MI_SYS_Ringpool_CancelUnFinishedTailRecord,
    .mi_sys_RingPool_ReleaseTailRecord = MI_SYS_Ringpool_ReleaseTailRecord,
    .mi_sys_RingPool_GetRingPoolTotalSpace = MI_SYS_Ringpool_GetTotalSpace,
    .mi_sys_RingPool_DumpRecordInfo = MI_SYS_Ringpool_DumpRecordInfo,
    .mi_sys_RingPool_SetRecordMinAllocSize = MI_SYS_Ringpool_SetRecordMinAllocSize,
    .mi_sys_Ringpool_ModifyStreamStartPa = MI_SYS_Ringpool_ModifyStreamStartPa,
    .mi_sys_GetCurPts = MI_SYS_IMPL_GetCurPts,
    .mi_sys_PrivateDevChnHeapAlloc = PrivateDevChnHeapAlloc,
    .mi_sys_PrivateDevChnHeapAlloc2 = MI_SYS_Mma_PrivateDevChnHeapAlloc,
    .mi_sys_PrivateDevChnHeapFree = PrivateDevChnHeapFree,
    .mi_sys_PhyAddrIsInMmaHeapRange = MI_SYS_Mma_PhyAddrIsInMmaHeapRange,
    .mi_sys_Mmap = MI_SYS_Vma_Mmap,
    .mi_sys_Munmap = MI_SYS_Vma_Munmap,
    .mi_sys_SetChnOutputPortDepth = MI_SYS_IMPL_SetChnOutputPortDepth,
    .mi_sys_GetModuleMMaHeapName = MI_SYS_IMPL_GetModuleMMaHeapName,
    .mi_sys_FreeMMAPReservedArea = MI_SYS_IMPL_FreeMMAPReservedArea,
    .mi_sys_RecodeTimeStamp = RecodeTimeStamp,
    .mi_sys_DoDirectBufTask = MI_SYS_Pass_DoDirectBufTask,
    .mi_sys_RegisterHwTimer = MI_SYS_Timer_Register,
    .mi_sys_EnableTimer = MI_SYS_Timer_Enable,
    .mi_sys_DisableTimer = MI_SYS_Timer_Disable,
    .mi_sys_ModTimer = MI_SYS_Timer_Mod,
    .mi_sys_UnRegisterHwTimer = MI_SYS_Timer_UnRegister,
    .mi_sys_GetDeviceBaseAddr = MI_SYS_IMPL_GetDeviceBaseAddr,
    .mi_sys_setMiuProtectMMa = MI_SYS_Mprotect_setMiuProtectMMa,
    .mi_sys_SetMiuProtect = MI_SYS_Mprotect_SetMiuProtect,
    .mi_sys_SetChnOutputPortUserFrc = MI_SYS_IMPL_SetChnOutputPortUserFrc,
    .mi_sys_PmTryWake = MI_SYS_PM_RuntimeTryWake,
    .mi_sys_PmTrySleep = MI_SYS_PM_RuntimeTrySleep,
    .mi_sys_GetFrameBufSize = MI_SYS_GetFrameBufSize,
    .mi_sys_GetPeerInputPortsBufExtConf = MI_SYS_IMPL_GetPeerInputPortsBufExtConf,
    .mi_sys_PutModParaInfoArray = MI_SYS_PutModParaInfoArray,
    .mi_sys_GetModParaInfoArray = MI_SYS_GetModParaInfoArray,
    .mi_sys_Debug_GetRefDbgParam = MI_SYS_Debug_GetRefDbgParam,
    .mi_sys_Debug_InitMod = MI_SYS_Proc_Debug_InitMod,
    .mi_sys_NotifyWakeupForceCheck = NotifyWakeupForceCheck,
};
