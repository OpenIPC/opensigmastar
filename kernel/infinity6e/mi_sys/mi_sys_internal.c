#include <linux/module.h>
#include <linux/proc_fs.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include <linux/uaccess.h>
#include "mi_sys_internal.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_internal_ring_pool_utility.h"
#include "drv_proc_ext.h"
#include "mi_sys_debug.h"

extern void recode_timestamp(int mark, const char *name);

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
EXPORT_SYMBOL(mi_sys_RegisterDev);

MI_S32 mi_sys_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    return MI_SYS_IMPL_UnRegisterDev(miSysDrvHandle);
}
EXPORT_SYMBOL(mi_sys_UnRegisterDev);

MI_S32 mi_sys_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle)
{
    return MI_SYS_IMPL_RegistCommand(u8Cmd, u8MaxPara, fpExecCmd, hHandle);
}
EXPORT_SYMBOL(mi_sys_RegistCommand);

MI_S32 mi_sys_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, struct mi_sys_ChnBufInfo_s *pstChnBufInfo)
{
    return MI_SYS_IMPL_GetChnBufInfo(miSysDrvHandle, u32ChnId, u32PassId, pstChnBufInfo);
}
EXPORT_SYMBOL(mi_sys_GetChnBufInfo);

MI_S32 mi_sys_ChnOutputPortGetBufPa(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags)
{
    return MI_SYS_IMPL_ChnOutputPortGetBuf(pstChnPort, pstBufInfo, BufHandle, 0);
}
EXPORT_SYMBOL(mi_sys_ChnOutputPortGetBufPa);

MI_S32 mi_sys_ChnOutputPortPutBufPa(MI_SYS_BUF_HANDLE BufHandle)
{
    return MI_SYS_IMPL_ChnOutputPortPutBuf(BufHandle);
}
EXPORT_SYMBOL(mi_sys_ChnOutputPortPutBufPa);

MI_S32 mi_sys_MMA_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *bufName, MI_U32 u32blkSize, MI_PHY *phyAddr)
{
    return MI_SYS_IMPL_MmaAlloc(u8MMAHeapName, bufName, u32blkSize, phyAddr);
}
EXPORT_SYMBOL(mi_sys_MMA_Alloc);

MI_S32 mi_sys_MMA_Alloc_Timeout(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_U32 u32TimeMs)
{
    return MI_SYS_IMPL_MmaAlloc_Timeout(u8MMAHeapName, u8BufName, u32blkSize, phyAddr, u32TimeMs);
}
EXPORT_SYMBOL(mi_sys_MMA_Alloc_Timeout);

MI_S32 mi_sys_MMA_Free(MI_PHY phyAddr)
{
    return MI_SYS_IMPL_MmaFree(phyAddr);
}
EXPORT_SYMBOL(mi_sys_MMA_Free);

MI_SYS_BufInfo_t *mi_sys_InnerAllocBufFromVbPool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32blkSize, MI_PHY *phyAddr)
{
    return MI_SYS_IMPL_InnerAllocBufFromVbPool(miSysDrvHandle, u32ChnId, u32blkSize, phyAddr);
}
EXPORT_SYMBOL(mi_sys_InnerAllocBufFromVbPool);

MI_S32 mi_sys_FreeInnerVbPool(MI_SYS_BufInfo_t *pBufAllocation)
{
    return MI_SYS_IMPL_FreeInnerVbPool(pBufAllocation);
}
EXPORT_SYMBOL(mi_sys_FreeInnerVbPool);

MI_S32 mi_sys_ConfDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId, MI_VB_PoolListConf_t stPoolListConf)
{
    return MI_SYS_IMPL_ConfDevPubPools(eModule, u32DevId, stPoolListConf);
}
EXPORT_SYMBOL(mi_sys_ConfDevPubPools);

MI_S32 mi_sys_RelDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId)
{
    return MI_SYS_IMPL_RelDevPubPools(eModule, u32DevId);
}
EXPORT_SYMBOL(mi_sys_RelDevPubPools);

void *mi_sys_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    return MI_SYS_IMPL_Vmap(u64PhyAddr, u32Size, bCache);
}
EXPORT_SYMBOL(mi_sys_Vmap);

void mi_sys_UnVmap(void *pVirtAddr)
{
    MI_SYS_IMPL_UnVmap(pVirtAddr);
}
EXPORT_SYMBOL(mi_sys_UnVmap);

MI_S32 mi_sys_VFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    return MI_SYS_IMPL_FlushInvCache(pVirtAddr, u32Size);
}
EXPORT_SYMBOL(mi_sys_VFlushInvCache);

MI_S32 mi_sys_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, mi_sys_Allocator_t *pstUserAllocator)
{
    return MI_SYS_IMPL_SetInputPortUsrAllocator(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstUserAllocator);
}
EXPORT_SYMBOL(mi_sys_SetInputPortUsrAllocator);

MI_S32 mi_sys_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, mi_sys_Allocator_t *pstUserAllocator)
{
    return MI_SYS_IMPL_SetOutputPortUsrAllocator(miSysDrvHandle, u32ChnId, u32PortId, pstUserAllocator);
}
EXPORT_SYMBOL(mi_sys_SetOutputPortUsrAllocator);

MI_S32 mi_sys_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, mi_sys_Allocator_t *pstUserAllocator)
{
    return MI_SYS_IMPL_SetPeerOutputPortCusAllocator(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstUserAllocator);
}
EXPORT_SYMBOL(mi_sys_SetPeerOutputPortCusAllocator);

MI_S32 mi_sys_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    return MI_SYS_IMPL_DisableChannel(miSysDrvHandle, u32ChnId);
}
EXPORT_SYMBOL(mi_sys_DisableChannel);

mi_sys_Allocator_t *mi_sys_SysmemAllocatorGet(void)
{
    return MI_SYS_IMPL_SysmemAllocatorGet();
}
EXPORT_SYMBOL(mi_sys_SysmemAllocatorGet);

MI_S32 mi_sys_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    return MI_SYS_IMPL_EnableChannel(miSysDrvHandle, u32ChnId);
}
EXPORT_SYMBOL(mi_sys_EnableChannel);

MI_S32 mi_sys_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    return MI_SYS_IMPL_EnableOutputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
}
EXPORT_SYMBOL(mi_sys_EnableOutputPort);

MI_S32 mi_sys_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    return MI_SYS_IMPL_DisableOutputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
}
EXPORT_SYMBOL(mi_sys_DisableOutputPort);

MI_S32 mi_sys_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return MI_SYS_IMPL_SetOutputPortBufExtConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstBufExtraConf);
}
EXPORT_SYMBOL(mi_sys_SetOutputPortBufExtConf);

MI_S32 mi_sys_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return MI_SYS_IMPL_GetOutputPortBufExtConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstBufExtraConf);
}
EXPORT_SYMBOL(mi_sys_GetOutputPortBufExtConf);

MI_S32 mi_sys_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    return MI_SYS_IMPL_SetOutputPortBufClearConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, bClear);
}
EXPORT_SYMBOL(mi_sys_SetOutputPortBufClearConf);

MI_S32 mi_sys_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode)
{
    return MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(miSysDrvHandle, u32ChnId, u32PortId, mode);
}
EXPORT_SYMBOL(mi_sys_SetOutputPortUserFIFOBlockMode);

MI_S32 mi_sys_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return MI_SYS_IMPL_SetInputPortBufExtConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstBufExtraConf);
}
EXPORT_SYMBOL(mi_sys_SetInputPortBufExtConf);

MI_S32 mi_sys_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return MI_SYS_IMPL_GetInputPortBufExtConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pstBufExtraConf);
}
EXPORT_SYMBOL(mi_sys_GetInputPortBufExtConf);

MI_S32 mi_sys_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    return MI_SYS_IMPL_SetInputPortBufClearConf(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, bClear);
}
EXPORT_SYMBOL(mi_sys_SetInputPortBufClearConf);

MI_S32 mi_sys_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    return MI_SYS_IMPL_EnableInputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
}
EXPORT_SYMBOL(mi_sys_EnableInputPort);

MI_S32 mi_sys_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg)
{
    return MI_SYS_IMPL_SetInputPortSidebandMsg(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, u64SidebandMsg);
}
EXPORT_SYMBOL(mi_sys_SetInputPortSidebandMsg);

MI_S32 mi_sys_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 *pu64SidebandMsg)
{
    return MI_SYS_IMPL_GetOutputPortSidebandMsg(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, pu64SidebandMsg);
}
EXPORT_SYMBOL(mi_sys_GetOutputPortSidebandMsg);

MI_S32 mi_sys_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    return MI_SYS_IMPL_DisableInputPort(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
}
EXPORT_SYMBOL(mi_sys_DisableInputPort);

MI_S32 mi_sys_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void
                                        **ppBufHandle, MI_BOOL bCache)
{
    return MI_SYS_IMPL_MmapBufToMultiUserVirAddr(miSysDrvHandle, pstBufInfo, ppBufHandle, bCache);
}
EXPORT_SYMBOL(mi_sys_MmapBufToMultiUserVirAddr);

MI_S32 mi_sys_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache)
{
    return MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(miSysDrvHandle, pBufHandle, ppstBufInfo, bFlushCache);
}
EXPORT_SYMBOL(mi_sys_UnmapBufToMultiUserVirAddr);

MI_S32 mi_sys_EnsureOutportBkRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth)
{
    return MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, u32BkRefFifoDepth);
}
EXPORT_SYMBOL(mi_sys_EnsureOutportBkRefFifoDepth);

MI_PHY mi_sys_Cpu2Miu_BusAddr(MI_PHY cpu_addr)
{
    return MI_SYS_IMPL_Cpu2Miu_BusAddr(cpu_addr);
}
EXPORT_SYMBOL(mi_sys_Cpu2Miu_BusAddr);

MI_PHY mi_sys_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr)
{
    return MI_SYS_IMPL_Miu2Cpu_BusAddr(miu_phy_addr);
}
EXPORT_SYMBOL(mi_sys_Miu2Cpu_BusAddr);

MI_SYS_BufferAllocation_t *mi_sys_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig)
{
    return MI_SYS_IMPL_AllocMMALowLevelBufAllocation(miSysDrvHandle, u32ChnId, pstBufConfig);
}
EXPORT_SYMBOL(mi_sys_AllocMMALowLevelBufAllocation);

MI_U32 mi_sys_Get_Vdec_VBPool_UseStatus(void)
{
    return MI_SYS_IMPL_Get_VDEC_VBPool_Flag();
}
EXPORT_SYMBOL(mi_sys_Get_Vdec_VBPool_UseStatus);

MI_U32 mi_sys_Gfx_Ops_Callback(void *ops)
{
    return MI_SYS_IMPL_Gfx_Ops_Callback(ops);
}
EXPORT_SYMBOL(mi_sys_Gfx_Ops_Callback);

MI_S32 mi_sys_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth)
{
    return MI_SYS_IMPL_MemsetPa(pa, u32Val, u32Lenth);
}
EXPORT_SYMBOL(mi_sys_MemsetPa);

MI_S32 mi_sys_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth)
{
    return MI_SYS_IMPL_MemcpyPa(paDst, paSrc, u32Lenth);
}
EXPORT_SYMBOL(mi_sys_MemcpyPa);

MI_S32 mi_sys_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
    return MI_SYS_IMPL_BufFillPa(pstBuf, u32Val, pstRect);
}
EXPORT_SYMBOL(mi_sys_BufFillPa);

MI_S32 mi_sys_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
    return MI_SYS_IMPL_BufBlitPa(pstDstBuf, pstDstRect, pstSrcBuf, pstSrcRect);
}
EXPORT_SYMBOL(mi_sys_BufBlitPa);

MI_S32 mi_sys_Read_Uuid(MI_U64 *u64Uuid)
{
    return MI_SYS_IMPL_Read_Uuid(u64Uuid);
}
EXPORT_SYMBOL(mi_sys_Read_Uuid);

void mi_sys_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId)
{
    MI_SYS_IMPL_NotifyWakeupISREvent(miSysDrvHandle, s32PassId, -1);
}
EXPORT_SYMBOL(mi_sys_NotifyWakeupISREvent);

void mi_sys_NotifyWakeupISREventByChn(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId)
{
    MI_SYS_IMPL_NotifyWakeupISREvent(miSysDrvHandle, s32PassId, s32ChnId);
}
EXPORT_SYMBOL(mi_sys_NotifyWakeupISREventByChn);

MI_S32 mi_sys_IsMmuMma(MI_BOOL *pbMmuMma)
{
    return MI_SYS_IMPL_IsMmuMma(pbMmuMma);
}
EXPORT_SYMBOL(mi_sys_IsMmuMma);

MI_S32 mi_sys_RingPool_Create(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8
                              *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE
                              *pHandle)
{
    return mi_sys_create_ringpool(eModule, u32Devid, s32ChnId, strMMAHeapName, strRingPoolName, pstRingPoolConfig, pHandle);
}
EXPORT_SYMBOL(mi_sys_RingPool_Create);

MI_S32 mi_sys_RingPool_Destroy(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle)
{
    return mi_sys_destroy_ringpool(eModule, u32Devid, s32ChnId, handle);
}
EXPORT_SYMBOL(mi_sys_RingPool_Destroy);

MI_S32 mi_sys_RingPool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return mi_sys_ringpool_EnsureTailSpaceInISR(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest);
}
EXPORT_SYMBOL(mi_sys_RingPool_EnsureTailSpaceInISR);

MI_S32 mi_sys_RingPool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return mi_sys_ringpool_EnsureTailSpaceTimeout(handle, u32MaxMsToWait, pNextFreeSpace, pPrevFreeSpace, bPosRest);
}
EXPORT_SYMBOL(mi_sys_RingPool_EnsureTailSpaceTimeout);

MI_S32 mi_sys_Ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextContentRecord,
                                        MI_BOOL bReadFlag)
{
    return mi_sys_ringpool_GetHeadRecordInISR(handle, pNextContentRecord, bReadFlag);
}
EXPORT_SYMBOL(mi_sys_Ringpool_GetHeadRecordInISR);

MI_S32 mi_sys_RingPool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextContentRecord,
                                        MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    return mi_sys_ringpool_GetHeadRecordTimeout(handle, pNextContentRecord, bReadFlag, u32MaxMsToWait);
}
EXPORT_SYMBOL(mi_sys_RingPool_GetHeadRecordTimeout);

MI_S32 mi_sys_RingPool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    return mi_sys_ringpool_ReleaseHeadRecord(handle, bFromISR);
}
EXPORT_SYMBOL(mi_sys_RingPool_ReleaseHeadRecord);

MI_S32 mi_sys_RingPool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_BOOL
                                        bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    return mi_sys_ringpool_AppendTailContentTailRecord(handle, bFromISR, bContentClosed, pNextContentRecord);
}
EXPORT_SYMBOL(mi_sys_RingPool_AppendTailContentTailRecord);

MI_S32 mi_sys_Ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return mi_sys_ringpool_GetRecordTotalNum(handle, bFromISR, pu32Num);
}
EXPORT_SYMBOL(mi_sys_Ringpool_GetRecordTotalNum);

MI_S32 mi_sys_Ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return mi_sys_ringpool_GetRecordUnreadNum(handle, bFromISR, pu32Num);
}
EXPORT_SYMBOL(mi_sys_Ringpool_GetRecordUnreadNum);

MI_S32 mi_sys_Ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return mi_sys_ringpool_GetHeadRecordTotalNum(handle, bFromISR, pu32Num);
}
EXPORT_SYMBOL(mi_sys_Ringpool_GetHeadRecordTotalNum);

MI_S32 mi_sys_RingPool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock)
{
    return mi_sys_ringpool_CancelUnFinishedTailRecord(handle, pNextFreeSpace, bFromISR, bLock);
}
EXPORT_SYMBOL(mi_sys_RingPool_CancelUnFinishedTailRecord);

MI_S32 mi_sys_RingPool_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    return mi_sys_ringpool_ReleaseTailRecord(handle, bFromISR);
}
EXPORT_SYMBOL(mi_sys_RingPool_ReleaseTailRecord);

MI_S32 mi_sys_RingPool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace)
{
    return mi_sys_ringpool_GetRingPoolTotalSpace(handle, pNextFreeSpace);
}
EXPORT_SYMBOL(mi_sys_RingPool_GetRingPoolTotalSpace);

MI_S32 mi_sys_RingPool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle)
{
    return mi_sys_ringpool_DumpRecordInfo(handle);
}
EXPORT_SYMBOL(mi_sys_RingPool_DumpRecordInfo);

MI_S32 mi_sys_RingPool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize)
{
    return mi_sys_ringpool_SetRecordMinAllocSize(handle, u32MinAllocSize);
}
EXPORT_SYMBOL(mi_sys_RingPool_SetRecordMinAllocSize);

MI_S32 mi_sys_RingPool_GetRingPoolConfig(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Config_t *pstRingPoolConfig)
{
    return mi_sys_ringpool_GetRingPoolConfig(handle, pstRingPoolConfig);
}
EXPORT_SYMBOL(mi_sys_RingPool_GetRingPoolConfig);

MI_S32 mi_sys_GetCurPts(MI_U64 *pu64Pts)
{
    return MI_SYS_IMPL_GetCurPts(pu64Pts);
}
EXPORT_SYMBOL(mi_sys_GetCurPts);

MI_S32 mi_sys_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *pu8MMAHeapName, MI_U32 u32Length)
{
    return MI_SYS_IMPL_GetChnMMAConf(eModId, u32DevId, u32ChnId, pu8MMAHeapName, u32Length);
}
EXPORT_SYMBOL(mi_sys_GetChnMMAConf);

MI_S32 mi_sys_PrivateDevChnHeapAlloc(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8BufName, MI_U32
                                     u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    return MI_SYS_IMPL_PrivateDevChnHeapAlloc(eModule, u32Devid, s32ChnId, u8BufName, u32blkSize, phyAddr, bTailAlloc);
}
EXPORT_SYMBOL(mi_sys_PrivateDevChnHeapAlloc);

MI_S32 mi_sys_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    return MI_SYS_IMPL_PrivateDevChnHeapAlloc2(eModule, u32Devid, s32ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr, bTailAlloc);
}
EXPORT_SYMBOL(mi_sys_PrivateDevChnHeapAlloc2);

MI_S32 mi_sys_PrivateDevChnHeapFree(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr)
{
    return MI_SYS_IMPL_PrivateDevChnHeapFree(eModule, u32Devid, s32ChnId, phyAddr);
}
EXPORT_SYMBOL(mi_sys_PrivateDevChnHeapFree);

MI_S32 mi_sys_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe)
{
    return MI_SYS_IMPL_Mmap(phyAddr, u32Size, ppVirtualAddress, bCaChe);
}
EXPORT_SYMBOL(mi_sys_Mmap);

MI_S32 mi_sys_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    return MI_SYS_IMPL_Munmap(pVirtualAddress, u32Size);
}
EXPORT_SYMBOL(mi_sys_Munmap);

MI_S32 mi_sys_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth)
{
    return MI_SYS_IMPL_SetChnOutputPortDepth(pstChnPort, u32UserFrameDepth, u32BufQueueDepth);
}
EXPORT_SYMBOL(mi_sys_SetChnOutputPortDepth);

MI_S32 mi_sys_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    return MI_SYS_IMPL_ChnOutputPortPutBuf(BufHandle);
}
EXPORT_SYMBOL(mi_sys_ChnOutputPortPutBuf);

MI_S32 mi_sys_GetModuleMMaHeapName(MI_ModuleId_e eModuleId, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize)
{
    return MI_SYS_IMPL_GetModuleMMaHeapName(eModuleId, pu8MmaHeapName, u32MmaHeapNameSize);
}
EXPORT_SYMBOL(mi_sys_GetModuleMMaHeapName);

MI_SYS_USER_MAP_CTX mi_sys_GetCur_UserMapCtx(void)
{
    return mi_sys_buf_get_cur_user_map_ctx();
}
EXPORT_SYMBOL(mi_sys_GetCur_UserMapCtx);

void mi_sys_ProductHashGuard(void)
{
}
EXPORT_SYMBOL(mi_sys_ProductHashGuard);

void mi_sys_Init(void)
{
    MI_SYS_IMPL_Init();
}
EXPORT_SYMBOL(mi_sys_Init);

void mi_sys_Exit(void)
{
    MI_SYS_IMPL_Exit();
}
EXPORT_SYMBOL(mi_sys_Exit);

void mi_sys_RecodeTimeStamp(MI_S32 mark, char *pszName)
{
    recode_timestamp(mark, pszName);
}
EXPORT_SYMBOL(mi_sys_RecodeTimeStamp);

FILE_HANDLE open_yuv_file(const char *pathname, int open_for_write)
{
    FILE_HANDLE fp;

    fp = filp_open(pathname, open_for_write ? O_CREAT | O_WRONLY | O_TRUNC : O_RDONLY, 0644);
    if (IS_ERR(fp))
    {
        DBG_ERR(521, "Open File Faild   PTR_ERR_fp=%d\n", (int)PTR_ERR(fp));
        return NULL;
    }
    fp->f_op->llseek(fp, 0, SEEK_SET);
    return fp;
}
EXPORT_SYMBOL(open_yuv_file);

int read_yuv_file(FILE_HANDLE filehandle, MI_SYS_FrameData_t framedata)
{
    int width, height;
    char *dst_buf;
    int i;
    mm_segment_t fs;

    if (IS_ERR(filehandle))
    {
        printk("%s:%d filehandle is NULL PTR_ERR_fp=%ld\n", __FUNCTION__, 542, PTR_ERR(filehandle));
        return -1;
    }
    if (framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        && framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        printk("%s:%d ePixelFormat %d not support!\n", __FUNCTION__, 547, framedata.ePixelFormat);
        return -1;
    }
    width = framedata.u16Width;
    height = framedata.u16Height;
    fs = get_fs();
    set_fs(KERNEL_DS);

    switch (framedata.ePixelFormat)
    {
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        dst_buf = framedata.pVirAddr[0];
        for (i = 0; i < height; i++)
        {
            filehandle->f_op->llseek(filehandle, 0, SEEK_CUR);
            if (filehandle->f_op->read(filehandle, dst_buf, width * 2, &filehandle->f_pos) != width * 2)
                goto fail;
            dst_buf += framedata.u32Stride[0];
        }
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        dst_buf = framedata.pVirAddr[0];
        for (i = 0; i < height; i++)
        {
            if (vfs_read(filehandle, dst_buf, width, &filehandle->f_pos) != width)
                goto fail;
            dst_buf += framedata.u32Stride[0];
        }
        dst_buf = framedata.pVirAddr[1];
        for (i = 0; i < height; i++)
        {
            if (vfs_read(filehandle, dst_buf, width, &filehandle->f_pos) != width)
                goto fail;
            dst_buf += framedata.u32Stride[1];
        }
        break;
    default:
        printk("%s:%d   not support framedata.ePixelFormat=%d\n", __FUNCTION__, 589, framedata.ePixelFormat);
        return -1;
    }
    set_fs(fs);
    return 0;

fail:
    set_fs(fs);
    printk("%s:%d fail\n", __FUNCTION__, 595);
    return -1;
}
EXPORT_SYMBOL(read_yuv_file);

int write_yuv_file(FILE_HANDLE filehandle, MI_SYS_FrameData_t framedata)
{
    int width, height;
    char *dst_buf;
    int i;
    mm_segment_t fs;

    fs = get_fs();
    if (IS_ERR(filehandle))
    {
        printk("%s:%d filehandle is NULL PTR_ERR_fp=%ld\n", __FUNCTION__, 613, PTR_ERR(filehandle));
        return -1;
    }
    if (framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        && framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        printk("%s:%d ePixelFormat %d not support!\n", __FUNCTION__, 618, framedata.ePixelFormat);
        return -1;
    }
    width = framedata.u16Width;
    height = framedata.u16Height;
    set_fs(KERNEL_DS);

    switch (framedata.ePixelFormat)
    {
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        dst_buf = framedata.pVirAddr[0];
        for (i = 0; i < height; i++)
        {
            if (vfs_write(filehandle, dst_buf, width * 2, &filehandle->f_pos) != width * 2)
                goto fail;
            dst_buf += framedata.u32Stride[0];
        }
        return 0;
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        dst_buf = framedata.pVirAddr[0];
        for (i = 0; i < height; i++)
        {
            if (vfs_write(filehandle, dst_buf, width, &filehandle->f_pos) != width)
                goto fail;
            dst_buf += framedata.u32Stride[0];
        }
        dst_buf = framedata.pVirAddr[1];
        for (i = 0; i < height / 2; i++)
        {
            if (vfs_write(filehandle, dst_buf, width, &filehandle->f_pos) != width)
                goto fail;
            dst_buf += framedata.u32Stride[1];
        }
        break;
    default:
        printk("%s:%d   not support framedata.ePixelFormat=%d\n", __FUNCTION__, 653, framedata.ePixelFormat);
        return -1;
    }
    set_fs(fs);
    return 0;

fail:
    set_fs(fs);
    printk("%s:%d fail\n", __FUNCTION__, 658);
    return -1;
}
EXPORT_SYMBOL(write_yuv_file);

void close_yuv_file(FILE_HANDLE filehandle)
{
    if (IS_ERR(filehandle))
    {
        printk("%s:%d filehandle is NULL PTR_ERR_fp=%ld\n", __FUNCTION__, 667, PTR_ERR(filehandle));
        return;
    }
    filp_close(filehandle, NULL);
}
EXPORT_SYMBOL(close_yuv_file);

int reset_yuv_file(FILE_HANDLE filehandle)
{
    off_t retval;
    loff_t res;

    if (IS_ERR(filehandle))
    {
        printk("%s:%d filehandle is NULL PTR_ERR_fp=%ld\n", __FUNCTION__, 687, PTR_ERR(filehandle));
        return -1;
    }
    res = vfs_llseek(filehandle, 0, SEEK_SET);
    retval = res;
    if (res != (loff_t)retval)
        retval = -EOVERFLOW;
    return retval;
}
EXPORT_SYMBOL(reset_yuv_file);

int is_in_yuv_file_end(FILE_HANDLE filehandle)
{
    off_t retval;
    loff_t res_cur;
    loff_t res_end;

    if (IS_ERR(filehandle))
    {
        printk("%s:%d filehandle is NULL PTR_ERR_fp=%ld\n", __FUNCTION__, 712, PTR_ERR(filehandle));
        return 0;
    }
    res_cur = vfs_llseek(filehandle, 0, SEEK_CUR);
    retval = res_cur;
    if (res_cur != (loff_t)retval)
        return 0;
    res_end = vfs_llseek(filehandle, 0, SEEK_END);
    vfs_llseek(filehandle, res_cur, SEEK_SET);
    retval = res_end;
    if (res_end != (loff_t)retval)
        return 0;
    if (res_cur == res_end)
        return 1;
    return 0;
}
EXPORT_SYMBOL(is_in_yuv_file_end);
