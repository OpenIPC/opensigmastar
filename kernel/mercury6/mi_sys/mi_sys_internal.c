#include <linux/module.h>
#include <linux/proc_fs.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_hw_timer.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_internal_ring_pool_utility.h"
#include "drv_proc_ext.h"
#include "mi_sys_debug.h"

MI_S32 mi_sys_allocator_proc_create(MI_U8 *allocator_proc_name, mi_sys_AllocatorProcfsOps_t *Ops, void *allocator_private_data)
{
    return _MI_SYS_IMPL_Allocator_PROC_CREATE(allocator_proc_name, Ops, allocator_private_data);
}

void mi_sys_allocator_proc_remove_allocator(MI_U8 *entry_name)
{
    _MI_SYS_IMPL_Proc_Remove_Allocator(entry_name);
}

MI_SYS_DRV_HANDLE mi_sys_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry)
{
    return MI_SYS_IMPL_RegisterDev(pstModuleInfo, pUsrData, pstModuleProcfsOps, proc_dir_entry);
}

MI_S32 mi_sys_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    return MI_SYS_IMPL_UnRegisterDev(miSysDrvHandle);
}

MI_S32 mi_sys_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle)
{
    return MI_SYS_IMPL_RegistCommand(u8Cmd, u8MaxPara, fpExecCmd, hHandle);
}

MI_S32 mi_sys_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, struct mi_sys_ChnBufInfo_s *pstChnBufInfo)
{
    return MI_SYS_IMPL_GetChnBufInfo(miSysDrvHandle, u32ChnId, u32PassId, pstChnBufInfo);
}

MI_S32 mi_sys_ChnOutputPortGetBufPa(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags)
{
    return MI_SYS_IMPL_ChnOutputPortGetBuf(pstChnPort, pstBufInfo, BufHandle, 0);
}

MI_S32 mi_sys_ChnOutputPortPutBufPa(MI_SYS_BUF_HANDLE BufHandle)
{
    return MI_SYS_IMPL_ChnOutputPortPutBuf(BufHandle);
}

MI_S32 mi_sys_MMA_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *bufName, MI_U32 u32blkSize, MI_PHY *phyAddr)
{
    return MI_SYS_IMPL_MmaAlloc(u8MMAHeapName, bufName, u32blkSize, phyAddr);
}

MI_S32 mi_sys_MMA_Free(MI_PHY phyAddr)
{
    return MI_SYS_IMPL_MmaFree(phyAddr);
}

void *mi_sys_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    return MI_SYS_IMPL_Vmap(u64PhyAddr, u32Size, bCache);
}

void mi_sys_UnVmap(void *pVirtAddr)
{
    MI_SYS_IMPL_UnVmap(pVirtAddr);
}

MI_S32 mi_sys_VFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    return MI_SYS_IMPL_FlushInvCache(pVirtAddr, u32Size);
}

MI_S32 mi_sys_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, mi_sys_Allocator_t *pstUserAllocator)
{
    return MI_SYS_IMPL_SetInputPortUsrAllocator(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstUserAllocator);
}

MI_S32 mi_sys_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, mi_sys_Allocator_t *pstUserAllocator)
{
    return MI_SYS_IMPL_SetOutputPortUsrAllocator(miSysDrvHandle, u32ChnId, u32PortId, pstUserAllocator);
}

MI_S32 mi_sys_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, mi_sys_Allocator_t *pstUserAllocator)
{
    return MI_SYS_IMPL_SetPeerOutputPortCusAllocator(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstUserAllocator);
}

MI_S32 mi_sys_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    return MI_SYS_IMPL_DisableChannel(miSysDrvHandle, u32ChnId);
}

MI_S32 mi_sys_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    return MI_SYS_IMPL_EnableChannel(miSysDrvHandle, u32ChnId);
}

MI_S32 mi_sys_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    return MI_SYS_IMPL_EnableOutputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
}

MI_S32 mi_sys_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    return MI_SYS_IMPL_DisableOutputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, FALSE, 0);
}

MI_S32 mi_sys_BlockingDisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_S32 s32TimeOutMs)
{
    return MI_SYS_IMPL_DisableOutputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, TRUE, s32TimeOutMs);
}

MI_S32 mi_sys_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return MI_SYS_IMPL_SetOutputPortBufExtConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstBufExtraConf);
}

MI_S32 mi_sys_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return MI_SYS_IMPL_GetOutputPortBufExtConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstBufExtraConf);
}

MI_S32 mi_sys_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    return MI_SYS_IMPL_SetOutputPortBufClearConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, bClear);
}

MI_S32 mi_sys_SetOutputPortBufForceAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bForceAlloc)
{
    return MI_SYS_IMPL_SetOutputPortBufForceAlloc(miSysDrvHandle, u32ChnId, u32PortId, bForceAlloc);
}

MI_S32 mi_sys_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode)
{
    return MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(miSysDrvHandle, u32ChnId, u32PortId, mode);
}

MI_S32 mi_sys_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return MI_SYS_IMPL_SetInputPortBufExtConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstBufExtraConf);
}

MI_S32 mi_sys_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return MI_SYS_IMPL_GetInputPortBufExtConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstBufExtraConf);
}

MI_S32 mi_sys_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    return MI_SYS_IMPL_SetInputPortBufClearConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, bClear);
}

MI_S32 mi_sys_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    return MI_SYS_IMPL_EnableInputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
}

MI_S32 mi_sys_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg)
{
    return MI_SYS_IMPL_SetInputPortSidebandMsg(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, u64SidebandMsg);
}

MI_S32 mi_sys_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 *pu64SidebandMsg)
{
    return MI_SYS_IMPL_GetOutputPortSidebandMsg(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pu64SidebandMsg);
}

MI_S32 mi_sys_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    return MI_SYS_IMPL_DisableInputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, FALSE, 0);
}

MI_S32 mi_sys_BlockingDisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_S32 s32TimeOutMs)
{
    return MI_SYS_IMPL_DisableInputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, TRUE, s32TimeOutMs);
}

MI_S32 mi_sys_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache)
{
    return MI_SYS_IMPL_MmapBufToMultiUserVirAddr(miSysDrvHandle, pstBufInfo, ppBufHandle, bCache, bFlushCache);
}

MI_S32 mi_sys_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache)
{
    return MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(miSysDrvHandle, pBufHandle, ppstBufInfo, bFlushCache);
}

MI_S32 mi_sys_EnsureOutportBkRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth)
{
    return MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, u32BkRefFifoDepth);
}

MI_S32 mi_sys_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    return MI_SYS_IMPL_UnBindChnPort(pstSrcChnPort, pstDstChnPort);
}

MI_PHY mi_sys_Cpu2Miu_BusAddr(MI_PHY cpu_addr)
{
    return MI_SYS_IMPL_Cpu2Miu_BusAddr(cpu_addr);
}

MI_PHY mi_sys_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr)
{
    return MI_SYS_IMPL_Miu2Cpu_BusAddr(miu_phy_addr);
}

MI_SYS_BufferAllocation_t *mi_sys_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig)
{
    return MI_SYS_IMPL_AllocMMALowLevelBufAllocation(miSysDrvHandle, u32ChnId, pstBufConfig);
}

MI_U32 mi_sys_Gfx_Ops_Callback(void *ops)
{
    return MI_SYS_IMPL_Gfx_Ops_Callback(ops);
}

MI_S32 mi_sys_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth)
{
    return MI_SYS_IMPL_MemsetPa(pa, u32Val, u32Lenth);
}

MI_S32 mi_sys_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth)
{
    return MI_SYS_IMPL_MemcpyPa(paDst, paSrc, u32Lenth);
}

MI_S32 mi_sys_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
    return MI_SYS_IMPL_BufFillPa(pstBuf, u32Val, pstRect);
}

MI_S32 mi_sys_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
    return MI_SYS_IMPL_BufBlitPa(pstDstBuf, pstDstRect, pstSrcBuf, pstSrcRect);
}

MI_S32 mi_sys_Read_Uuid(MI_U64 *u64Uuid)
{
    return MI_SYS_IMPL_Read_Uuid(u64Uuid);
}

void mi_sys_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId)
{
    MI_SYS_IMPL_NotifyWakeupISREvent(miSysDrvHandle, s32PassId, -1);
}

void mi_sys_NotifyWakeupISREventByChn(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId)
{
    MI_SYS_IMPL_NotifyWakeupISREvent(miSysDrvHandle, s32PassId, s32ChnId);
}

MI_S32 mi_sys_IsMmuMma(MI_BOOL *pbMmuMma)
{
    return MI_SYS_IMPL_IsMmuMma(pbMmuMma);
}

MI_S32 mi_sys_RingPool_Create(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle)
{
    return mi_sys_create_ringpool(miSysDrvHandle, s32ChnId, strMMAHeapName, strRingPoolName, pstRingPoolConfig, pHandle);
}

MI_S32 mi_sys_RingPool_Destroy(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle)
{
    return mi_sys_destroy_ringpool(miSysDrvHandle, s32ChnId, handle);
}

MI_S32 mi_sys_RingPool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return mi_sys_ringpool_EnsureTailSpaceInISR(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest);
}

MI_S32 mi_sys_RingPool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return mi_sys_ringpool_EnsureTailSpaceTimeout(handle, u32MaxMsToWait, pNextFreeSpace, pPrevFreeSpace, bPosRest);
}

MI_S32 mi_sys_Ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag)
{
    return mi_sys_ringpool_GetHeadRecordInISR(handle, s32ChnId, pNextContentRecord, bReadFlag);
}

MI_S32 mi_sys_RingPool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    return mi_sys_ringpool_GetHeadRecordTimeout(handle, s32ChnId, pNextContentRecord, bReadFlag, u32MaxMsToWait);
}

MI_S32 mi_sys_RingPool_GetHeadRecordUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    return mi_sys_ringpool_GetHeadRecordUnrelease(handle, s32ChnId, pNextContentRecord, bReadFlag, u32MaxMsToWait);
}

MI_S32 mi_sys_RingPool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR)
{
    return mi_sys_ringpool_ReleaseHeadRecord(handle, s32ChnId, bFromISR);
}

MI_S32 mi_sys_RingPool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    return mi_sys_ringpool_AppendTailContentTailRecord(handle, s32ChnId, bFromISR, bContentClosed, pNextContentRecord);
}

MI_S32 mi_sys_Ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return mi_sys_ringpool_GetRecordTotalNum(handle, s32ChnId, bFromISR, pu32Num);
}

MI_S32 mi_sys_Ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return mi_sys_ringpool_GetRecordUnreadNum(handle, s32ChnId, bFromISR, pu32Num);
}

MI_S32 mi_sys_Ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return mi_sys_ringpool_GetHeadRecordTotalNum(handle, s32ChnId, bFromISR, pu32Num);
}

MI_S32 mi_sys_RingPool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock)
{
    return mi_sys_ringpool_CancelUnFinishedTailRecord(handle, pNextFreeSpace, bFromISR, bLock);
}

MI_S32 mi_sys_RingPool_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    return mi_sys_ringpool_ReleaseTailRecord(handle, bFromISR);
}

MI_S32 mi_sys_RingPool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace)
{
    return mi_sys_ringpool_GetRingPoolTotalSpace(handle, pNextFreeSpace);
}

MI_S32 mi_sys_RingPool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle)
{
    return mi_sys_ringpool_DumpRecordInfo(handle);
}

MI_S32 mi_sys_RingPool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize)
{
    return mi_sys_ringpool_SetRecordMinAllocSize(handle, u32MinAllocSize);
}

MI_S32 mi_sys_RingPool_GetRingPoolConfig(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Config_t *pstRingPoolConfig)
{
    return mi_sys_ringpool_GetRingPoolConfig(handle, pstRingPoolConfig);
}

MI_S32 mi_sys_GetCurPts(MI_U64 *pu64Pts)
{
    return MI_SYS_IMPL_GetCurPts(pu64Pts);
}

MI_S32 mi_sys_MiPts2BootTimePts(MI_U64 u64MiPts, MI_U64 *pu64BootPts)
{
    return MI_SYS_IMPL_MiPts2BootTimePts(u64MiPts, pu64BootPts);
}

MI_S32 mi_sys_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *pu8MMAHeapName, MI_U32 u32Length)
{
    return MI_SYS_IMPL_GetChnMMAConf(eModId, u32DevId, u32ChnId, pu8MMAHeapName, u32Length);
}

MI_S32 mi_sys_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    return MI_SYS_IMPL_PrivateDevChnHeapAlloc(miSysDrvHandle, s32ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr, bTailAlloc);
}

MI_S32 mi_sys_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_PHY phyAddr)
{
    return MI_SYS_IMPL_PrivateDevChnHeapFree(miSysDrvHandle, phyAddr);
}

MI_S32 mi_sys_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe)
{
    return MI_SYS_IMPL_Mmap(phyAddr, u32Size, ppVirtualAddress, bCaChe);
}

MI_S32 mi_sys_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    return MI_SYS_IMPL_Munmap(pVirtualAddress, u32Size);
}

MI_S32 mi_sys_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth)
{
    return MI_SYS_IMPL_SetChnOutputPortDepth(pstChnPort, u32UserFrameDepth, u32BufQueueDepth);
}

inline MI_S32 mi_sys_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    return MI_SYS_IMPL_ChnOutputPortPutBuf(BufHandle);
}

MI_S32 mi_sys_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize)
{
    return MI_SYS_IMPL_GetModuleMMaHeapName(miSysDrvHandle, pu8MmaHeapName, u32MmaHeapNameSize, u32MmaSize);
}

MI_SYS_USER_MAP_CTX mi_sys_GetCur_UserMapCtx(void)
{
    return mi_sys_buf_get_cur_user_map_ctx();
}

void mi_sys_ProductHashGuard(void)
{
}

void mi_sys_Init(void)
{
    MI_SYS_IMPL_Init();
}

void mi_sys_Exit(void)
{
    MI_SYS_IMPL_Exit();
}

MI_S32 mi_sys_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName)
{
    return MI_SYS_IMPL_FreeMMAPReservedArea(pMMAPReserverAreaName);
}

MI_S32 mi_sys_DoDirectBufTask(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs)
{
    return MI_SYS_IMPL_DoDirectBufTask(pstDirectBufTask, s32TimeOutMs);
}

void mi_sys_RecodeTimeStamp(MI_S32 mark, char *pszName)
{
}

MI_S32 mi_sys_RegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData, MI_U32 u32TimeMs, void **pHwTimerHandle)
{
    return MI_SYS_IMPL_RegisterHwTimer(miSysDrvHandle, hw_timer, pUsrData, u32TimeMs, pHwTimerHandle);
}

MI_S32 mi_sys_EnableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    return MI_SYS_IMPL_EnableTimer(miSysDrvHandle, pHwTimerHandle);
}

MI_S32 mi_sys_DisableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    return MI_SYS_IMPL_DisableTimer(miSysDrvHandle, pHwTimerHandle);
}

MI_S32 mi_sys_ModTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs)
{
    return MI_SYS_IMPL_ModTimer(miSysDrvHandle, pHwTimerHandle, u32TimeMs);
}

MI_S32 mi_sys_UnRegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    return MI_SYS_IMPL_UnRegisterHwTimer(miSysDrvHandle, pHwTimerHandle);
}

EXPORT_SYMBOL(mi_sys_RegisterDev);
EXPORT_SYMBOL(mi_sys_UnRegisterDev);
EXPORT_SYMBOL(mi_sys_GetChnBufInfo);
EXPORT_SYMBOL(mi_sys_MMA_Alloc);
EXPORT_SYMBOL(mi_sys_MMA_Free);
EXPORT_SYMBOL(mi_sys_Vmap);
EXPORT_SYMBOL(mi_sys_UnVmap);
EXPORT_SYMBOL(mi_sys_VFlushInvCache);
EXPORT_SYMBOL(mi_sys_SetInputPortUsrAllocator);
EXPORT_SYMBOL(mi_sys_SetOutputPortUsrAllocator);
EXPORT_SYMBOL(mi_sys_SetPeerOutputPortCusAllocator);
EXPORT_SYMBOL(mi_sys_MmapBufToMultiUserVirAddr);
EXPORT_SYMBOL(mi_sys_UnmapBufToMultiUserVirAddr);
EXPORT_SYMBOL(mi_sys_DisableChannel);
EXPORT_SYMBOL(mi_sys_EnableChannel);
EXPORT_SYMBOL(mi_sys_EnableOutputPort);
EXPORT_SYMBOL(mi_sys_DisableOutputPort);
EXPORT_SYMBOL(mi_sys_BlockingDisableOutputPort);
EXPORT_SYMBOL(mi_sys_SetOutputPortBufExtConf);
EXPORT_SYMBOL(mi_sys_GetOutputPortBufExtConf);
EXPORT_SYMBOL(mi_sys_SetOutputPortBufClearConf);
EXPORT_SYMBOL(mi_sys_EnableInputPort);
EXPORT_SYMBOL(mi_sys_DisableInputPort);
EXPORT_SYMBOL(mi_sys_BlockingDisableInputPort);
EXPORT_SYMBOL(mi_sys_SetInputPortBufExtConf);
EXPORT_SYMBOL(mi_sys_GetInputPortBufExtConf);
EXPORT_SYMBOL(mi_sys_SetInputPortBufClearConf);
EXPORT_SYMBOL(mi_sys_UnBindChnPort);
EXPORT_SYMBOL(mi_sys_EnsureOutportBkRefFifoDepth);
EXPORT_SYMBOL(mi_sys_Cpu2Miu_BusAddr);
EXPORT_SYMBOL(mi_sys_Miu2Cpu_BusAddr);
EXPORT_SYMBOL(mi_sys_SetInputPortSidebandMsg);
EXPORT_SYMBOL(mi_sys_GetOutputPortSidebandMsg);
EXPORT_SYMBOL(mi_sys_AllocMMALowLevelBufAllocation);
EXPORT_SYMBOL(mi_sys_SetOutputPortUserFIFOBlockMode);
EXPORT_SYMBOL(mi_sys_Gfx_Ops_Callback);
EXPORT_SYMBOL(mi_sys_NotifyWakeupISREvent);
EXPORT_SYMBOL(mi_sys_ChnOutputPortGetBufPa);
EXPORT_SYMBOL(mi_sys_ChnOutputPortPutBufPa);
EXPORT_SYMBOL(mi_sys_ProductHashGuard);
EXPORT_SYMBOL(mi_sys_RegistCommand);
EXPORT_SYMBOL(mi_sys_MemsetPa);
EXPORT_SYMBOL(mi_sys_MemcpyPa);
EXPORT_SYMBOL(mi_sys_BufFillPa);
EXPORT_SYMBOL(mi_sys_BufBlitPa);
EXPORT_SYMBOL(mi_sys_Read_Uuid);
EXPORT_SYMBOL(mi_sys_RingPool_Create);
EXPORT_SYMBOL(mi_sys_RingPool_Destroy);
EXPORT_SYMBOL(mi_sys_RingPool_EnsureTailSpaceInISR);
EXPORT_SYMBOL(mi_sys_RingPool_EnsureTailSpaceTimeout);
EXPORT_SYMBOL(mi_sys_Ringpool_GetHeadRecordInISR);
EXPORT_SYMBOL(mi_sys_RingPool_GetHeadRecordTimeout);
EXPORT_SYMBOL(mi_sys_RingPool_GetHeadRecordUnrelease);
EXPORT_SYMBOL(mi_sys_RingPool_ReleaseHeadRecord);
EXPORT_SYMBOL(mi_sys_Ringpool_GetRecordTotalNum);
EXPORT_SYMBOL(mi_sys_Ringpool_GetRecordUnreadNum);
EXPORT_SYMBOL(mi_sys_Ringpool_GetHeadRecordTotalNum);
EXPORT_SYMBOL(mi_sys_RingPool_AppendTailContentTailRecord);
EXPORT_SYMBOL(mi_sys_RingPool_CancelUnFinishedTailRecord);
EXPORT_SYMBOL(mi_sys_RingPool_ReleaseTailRecord);
EXPORT_SYMBOL(mi_sys_RingPool_GetRingPoolTotalSpace);
EXPORT_SYMBOL(mi_sys_RingPool_DumpRecordInfo);
EXPORT_SYMBOL(mi_sys_RingPool_SetRecordMinAllocSize);
EXPORT_SYMBOL(mi_sys_RingPool_GetRingPoolConfig);
EXPORT_SYMBOL(mi_sys_GetCurPts);
EXPORT_SYMBOL(mi_sys_MiPts2BootTimePts);
EXPORT_SYMBOL(mi_sys_GetChnMMAConf);
EXPORT_SYMBOL(mi_sys_PrivateDevChnHeapAlloc);
EXPORT_SYMBOL(mi_sys_PrivateDevChnHeapFree);
EXPORT_SYMBOL(mi_sys_IsMmuMma);
EXPORT_SYMBOL(mi_sys_Mmap);
EXPORT_SYMBOL(mi_sys_Munmap);
EXPORT_SYMBOL(mi_sys_SetChnOutputPortDepth);
EXPORT_SYMBOL(mi_sys_ChnOutputPortPutBuf);
EXPORT_SYMBOL(mi_sys_GetCur_UserMapCtx);
EXPORT_SYMBOL(mi_sys_NotifyWakeupISREventByChn);
EXPORT_SYMBOL(mi_sys_GetModuleMMaHeapName);
EXPORT_SYMBOL(mi_sys_Init);
EXPORT_SYMBOL(mi_sys_Exit);
EXPORT_SYMBOL(mi_sys_FreeMMAPReservedArea);
EXPORT_SYMBOL(mi_sys_RecodeTimeStamp);
EXPORT_SYMBOL(mi_sys_SetOutputPortBufForceAlloc);
EXPORT_SYMBOL(mi_sys_DoDirectBufTask);
EXPORT_SYMBOL(mi_sys_RegisterHwTimer);
EXPORT_SYMBOL(mi_sys_EnableTimer);
EXPORT_SYMBOL(mi_sys_DisableTimer);
EXPORT_SYMBOL(mi_sys_ModTimer);
EXPORT_SYMBOL(mi_sys_UnRegisterHwTimer);
