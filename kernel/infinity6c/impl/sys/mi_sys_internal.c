#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_sram.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_timer.h"
#include "mi_sys_pass.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_vma.h"
#include "mi_sys_mma.h"
#include "mi_sys_ringpool.h"
#include "mi_sys_dma.h"
#include "mi_sys_proc.h"
#include "mi_sys_common.h"
#include <linux/kernel.h>
#include <linux/string.h>

extern CamOsRwsem_t mi_sysApiCallRwsem;

extern void recode_timestamp(int mark, const char *name);

MI_S32 mi_sys_allocator_proc_create(MI_U8 *allocator_proc_name, mi_sys_AllocatorProcfsOps_t *Ops, void *allocator_private_data)
{
    return MI_SYS_Proc_AllocatorCreate(allocator_proc_name, Ops, allocator_private_data);
}


void mi_sys_allocator_proc_remove_allocator(MI_U8 *entry_name)
{
    MI_SYS_Proc_AllocatorRemove(entry_name);
}


MI_SYS_DRV_HANDLE mi_sys_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, CamProcEntry_t *proc_dir_entry)
{
    MI_SYS_DRV_HANDLE handle;

    CamOsRwsemDownWrite(&mi_sysApiCallRwsem);
    handle = MI_SYS_IMPL_RegisterDev(pstModuleInfo, pUsrData, pstModuleProcfsOps, proc_dir_entry);
    CamOsRwsemUpWrite(&mi_sysApiCallRwsem);

    return handle;
}


MI_SYS_DRV_HANDLE mi_sys_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, CamProcEntry_t *proc_dir_entry)
{
    MI_SYS_DRV_HANDLE handle;

    CamOsRwsemDownWrite(&mi_sysApiCallRwsem);
    handle = MI_SYS_IMPL_RegisterDevRel(pstModuleInfo, pUsrData, pstModuleProcfsOps, proc_dir_entry);
    CamOsRwsemUpWrite(&mi_sysApiCallRwsem);

    return handle;
}


MI_S32 mi_sys_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_S32 s32Ret;

    CamOsRwsemDownWrite(&mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_UnRegisterDev(miSysDrvHandle);
    CamOsRwsemUpWrite(&mi_sysApiCallRwsem);

    return s32Ret;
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
    return MI_SYS_Mma_Alloc(u8MMAHeapName, bufName, u32blkSize, phyAddr);
}


MI_S32 mi_sys_MMA_Free(MI_PHY phyAddr)
{
    return MI_SYS_Mma_Free(phyAddr);
}


void *mi_sys_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    return MI_SYS_Vma_Vmap(u64PhyAddr, u32Size, bCache);
}


void mi_sys_UnVmap(void *pVirtAddr)
{
    MI_SYS_Vma_UnVmap(pVirtAddr);
}


MI_S32 mi_sys_VFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    return MI_SYS_Vma_FlushInvCache(pVirtAddr, u32Size);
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
    return MI_SYS_Pass_EnsureOutportBKRefFifoDepth(miSysDrvHandle, u32ChnId, s32PassId, u32PortId, u32BkRefFifoDepth);
}


MI_S32 mi_sys_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_S32 s32Ret;

    CamOsRwsemDownWrite(&mi_sysApiCallRwsem);
    s32Ret = MI_SYS_IMPL_UnBindChnPort(pstSrcChnPort, pstDstChnPort);
    CamOsRwsemUpWrite(&mi_sysApiCallRwsem);

    return s32Ret;
}


MI_PHY mi_sys_Cpu2Miu_BusAddr(MI_PHY cpu_addr)
{
    return MI_SYS_IMPL_Cpu2MiuBusAddr(cpu_addr);
}


MI_PHY mi_sys_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr)
{
    return MI_SYS_IMPL_Miu2CpuBusAddr(miu_phy_addr);
}


MI_SYS_BufferAllocation_t *mi_sys_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig)
{
    return MI_SYS_Mma_AllocMMALowLevelBufAllocation(miSysDrvHandle, u32ChnId, pstBufConfig);
}


MI_S32 mi_sys_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth)
{
    return MI_SYS_Dma_MemsetPa(pa, u32Val, u32Lenth);
}


MI_S32 mi_sys_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth)
{
    return MI_SYS_Dma_MemcpyPa(paDst, paSrc, u32Lenth);
}


MI_S32 mi_sys_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
    return MI_SYS_Dma_BufFillPa(pstBuf, u32Val, pstRect);
}


MI_S32 mi_sys_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
    return MI_SYS_Dma_BufBlitPa(pstDstBuf, pstDstRect, pstSrcBuf, pstSrcRect);
}


MI_S32 mi_sys_Read_Uuid(MI_U64 *u64Uuid)
{
    return MI_SYS_IMPL_ReadUuid(u64Uuid);
}


void mi_sys_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId)
{
    MI_SYS_Pass_NotifyWakeupISREvent(miSysDrvHandle, s32PassId, -1, FALSE);
}


void mi_sys_NotifyWakeupISREventByChn(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId)
{
    MI_SYS_Pass_NotifyWakeupISREvent(miSysDrvHandle, s32PassId, s32ChnId, FALSE);
}


void mi_sys_NotifyWakeupISREventByForce(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId)
{
    MI_SYS_Pass_NotifyWakeupISREvent(miSysDrvHandle, s32PassId, -1, TRUE);
}


MI_S32 mi_sys_IsMmuMma(MI_BOOL *pbMmuMma)
{
    return MI_SYS_IMPL_IsMmuMma(pbMmuMma);
}


MI_S32 mi_sys_RingPool_Create(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle)
{
    return MI_SYS_Ringpool_Create(miSysDrvHandle, s32ChnId, strMMAHeapName, strRingPoolName, pstRingPoolConfig, pHandle);
}


MI_S32 mi_sys_RingPool_Destroy(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle)
{
    return MI_SYS_Ringpool_Destory(miSysDrvHandle, s32ChnId, handle);
}


MI_S32 mi_sys_RingPool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return MI_SYS_Ringpool_EnsureTailSpaceInISR(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest);
}


MI_S32 mi_sys_RingPool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return MI_SYS_Ringpool_EnsureTailSpaceTimeout(handle, u32MaxMsToWait, pNextFreeSpace, pPrevFreeSpace, bPosRest);
}


MI_S32 mi_sys_Ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag)
{
    return MI_SYS_Ringpool_GetHeadRecordInISR(handle, s32ChnId, pNextContentRecord, bReadFlag);
}


MI_S32 mi_sys_RingPool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    return MI_SYS_Ringpool_GetHeadRecordTimeout(handle, s32ChnId, pNextContentRecord, bReadFlag, u32MaxMsToWait);
}


MI_S32 mi_sys_RingPool_PutHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    return MI_SYS_Ringpool_PutHeadRecordTimeout(handle, s32ChnId, pNextContentRecord, bReadFlag, u32MaxMsToWait);
}


MI_S32 mi_sys_RingPool_GetHeadRecordUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    return MI_SYS_Ringpool_GetHeadRecordUnrelease(handle, s32ChnId, pNextContentRecord, bReadFlag, u32MaxMsToWait);
}


MI_S32 mi_sys_RingPool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR)
{
    return MI_SYS_Ringpool_ReleaseHeadRecord(handle, s32ChnId, bFromISR);
}


MI_S32 mi_sys_RingPool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    return MI_SYS_Ringpool_AppendTailContentTailRecord(handle, s32ChnId, bFromISR, bContentClosed, pNextContentRecord);
}


MI_S32 mi_sys_Ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return MI_SYS_Ringpool_GetRecordTotalNum(handle, s32ChnId, bFromISR, pu32Num);
}


MI_S32 mi_sys_Ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return MI_SYS_Ringpool_GetRecordUnreadNum(handle, s32ChnId, bFromISR, pu32Num);
}


MI_S32 mi_sys_Ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    return MI_SYS_Ringpool_GetHeadRecordTotalNum(handle, s32ChnId, bFromISR, pu32Num);
}


MI_S32 mi_sys_RingPool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock)
{
    return MI_SYS_Ringpool_CancelUnFinishedTailRecord(handle, pNextFreeSpace, bFromISR, bLock);
}


MI_S32 mi_sys_RingPool_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    return MI_SYS_Ringpool_ReleaseTailRecord(handle, bFromISR);
}


MI_S32 mi_sys_RingPool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace)
{
    return MI_SYS_Ringpool_GetTotalSpace(handle, pNextFreeSpace);
}


MI_S32 mi_sys_RingPool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle)
{
    return MI_SYS_Ringpool_DumpRecordInfo(handle);
}


MI_S32 mi_sys_RingPool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize)
{
    return MI_SYS_Ringpool_SetRecordMinAllocSize(handle, u32MinAllocSize);
}


MI_S32 mi_sys_RingPool_GetRingPoolConfig(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Config_t *pstRingPoolConfig)
{
    return MI_SYS_Ringpool_GetConfig(handle, pstRingPoolConfig);
}


MI_S32 mi_sys_MiPts2BootTimePts(MI_U64 u64MiPts, MI_U64 *pu64BootPts)
{
    return MI_SYS_IMPL_MiPts2BootTimePts(u64MiPts, pu64BootPts);
}


MI_S32 mi_sys_GetCurPts(MI_U64 *pu64Pts)
{
    return MI_SYS_IMPL_GetCurPts(pu64Pts);
}


MI_S32 mi_sys_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *pu8MMAHeapName, MI_U32 u32Length)
{
    return MI_SYS_IMPL_GetChnMMAConf(eModId, u32DevId, u32ChnId, pu8MMAHeapName, u32Length);
}


MI_S32 mi_sys_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc)
{
    MI_SYS_AllocInfo_t stAllocInfo;

    stAllocInfo.bTail    = bTailAlloc;
    stAllocInfo.u32Align = gstMiSysModParam.g_memAllocAlignSize;

    return MI_SYS_Mma_PrivateDevChnHeapAlloc(miSysDrvHandle, s32ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr, &stAllocInfo);
}


MI_S32 mi_sys_PrivateDevChnHeapAlloc2(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    return MI_SYS_Mma_PrivateDevChnHeapAlloc(miSysDrvHandle, s32ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr, pstAllocInfo);
}


MI_S32 mi_sys_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_PHY phyAddr)
{
    return MI_SYS_Mma_PrivateDevChnHeapFree(miSysDrvHandle, phyAddr);
}


MI_BOOL mi_sys_PhyAddrIsInMmaHeapRange(MI_PHY phy_addr, MI_U32 u32Size)
{
    return MI_SYS_Mma_PhyAddrIsInMmaHeapRange(phy_addr, u32Size);
}


MI_S32 mi_sys_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe)
{
    return MI_SYS_Vma_Mmap(phyAddr, u32Size, ppVirtualAddress, bCaChe);
}


MI_S32 mi_sys_RemapRange(MI_SYS_VMA_HANDLE handle, MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    return MI_SYS_Vma_RemapRange(handle, u64PhyAddr, u32Size, bCache);
}


MI_S32 mi_sys_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    return MI_SYS_Vma_Munmap(pVirtualAddress, u32Size);
}


MI_S32 mi_sys_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth)
{
    return MI_SYS_IMPL_SetChnOutputPortDepth(pstChnPort, u32UserFrameDepth, u32BufQueueDepth);
}


MI_S32 mi_sys_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle)
{
    return MI_SYS_IMPL_ChnOutputPortPutBuf(BufHandle);
}


MI_S32 mi_sys_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize)
{
    return MI_SYS_IMPL_GetModuleMMaHeapName(miSysDrvHandle, pu8MmaHeapName, u32MmaHeapNameSize, u32MmaSize);
}


MI_S32 mi_sys_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr)
{
    return MI_SYS_IMPL_GetDeviceBaseAddr(miSysDrvHandle, pphyAddr);
}


MI_SYS_USER_MAP_CTX mi_sys_GetCur_UserMapCtx(void)
{
    return MI_SYS_Buf_GetCurUserMapCtx();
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
    return MI_SYS_Pass_DoDirectBufTask(pstDirectBufTask, s32TimeOutMs);
}


void mi_sys_RecodeTimeStamp(MI_S32 mark, char *pszName)
{
    recode_timestamp(mark, pszName);
}


MI_S32 mi_sys_RegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData, MI_U32 u32TimeMs, void **pHwTimerHandle)
{
    return MI_SYS_Timer_Register(miSysDrvHandle, hw_timer, pUsrData, u32TimeMs, pHwTimerHandle);
}


MI_S32 mi_sys_EnableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    return MI_SYS_Timer_Enable(miSysDrvHandle, pHwTimerHandle);
}


MI_S32 mi_sys_DisableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    return MI_SYS_Timer_Disable(miSysDrvHandle, pHwTimerHandle);
}


MI_S32 mi_sys_ModTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs, MI_S32 s32TimerCnt)
{
    return MI_SYS_Timer_Mod(miSysDrvHandle, pHwTimerHandle, u32TimeMs, s32TimerCnt);
}


MI_S32 mi_sys_UnRegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle)
{
    return MI_SYS_Timer_UnRegister(miSysDrvHandle, pHwTimerHandle);
}


MI_S32 mi_sys_NotifySyncDevConfig(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 bWaitCmdqDone, MI_S32 s32TimeOutMs)
{
    return MI_SYS_Pass_NotifySyncDevConfig(miSysDrvHandle, s32PassId, bWaitCmdqDone, s32TimeOutMs);
}


MI_S32 mi_sys_setMiuProtectMMa(MI_U8 *pu8MmaHeapName, MI_U32 *au32ClientId, MI_U32 u32ClientIdNum, int flag)
{
    return MI_SYS_Mprotect_setMiuProtectMMa(pu8MmaHeapName, au32ClientId, u32ClientIdNum, flag);
}


MI_S32 mi_sys_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId, long long unsigned int start, long long unsigned int end, int flag)
{
    return MI_SYS_Mprotect_SetMiuProtect(miu_number, miu_block_id, pu8ProtectId, start, end, flag);
}


MI_S32 mi_sys_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    return MI_SYS_IMPL_SetChnOutputPortUserFrc(pstChnPort, pstFrcAttr);
}


mi_sys_ChipIdx_e mi_sys_GetPlatFormIdx(void)
{
    char *            szChipName = NULL;
    MI_S32            u32Max     = 0;
    mi_sys_ChipIdx_e  eIdx       = E_MI_SYS_CHIP_IDX_I5;
    mi_sys_ChipInfo_t astChipInfo[E_MI_SYS_CHIP_IDX_MAX] = {
        {E_MI_SYS_CHIP_IDX_I5, "I5"},
        {E_MI_SYS_CHIP_IDX_I6, "I6"},
        {E_MI_SYS_CHIP_IDX_I2M, "I2M"},
        {E_MI_SYS_CHIP_IDX_I6E, "I6E"},
        {E_MI_SYS_CHIP_IDX_I6B0, "I6b0"},
        {E_MI_SYS_CHIP_IDX_M6, "M6"},
        {E_MI_SYS_CHIP_IDX_P3, "P3"},
        {E_MI_SYS_CHIP_IDX_I7, "I7"},
        {E_MI_SYS_CHIP_IDX_M6P, "M6P"},
        {E_MI_SYS_CHIP_IDX_I6C, "I6C"},
    };

    szChipName = mi_sys_GetPlatformName();
    for (eIdx = E_MI_SYS_CHIP_IDX_I5; eIdx < E_MI_SYS_CHIP_IDX_MAX; eIdx++)
    {
        u32Max = max(strlen(astChipInfo[eIdx].szChipName), strlen(szChipName));
        if (!strncasecmp(astChipInfo[eIdx].szChipName, szChipName, u32Max))
            return eIdx;
    }

    DBG_ERR(668, "can't find valid platform id\n");
    return eIdx;
}


MI_S32 mi_sys_SramAllocBufByMod(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32RamSize, MI_PHY *phyAddr)
{
    return MI_SYS_Sram_AllocBufByMod(miSysDrvHandle, u32RamSize, phyAddr);
}


MI_S32 mi_sys_SramFreeBufByMod(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    return MI_SYS_Sram_FreeBufByMod(miSysDrvHandle);
}

