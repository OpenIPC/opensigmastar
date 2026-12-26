#include "cam_os_wrapper.h"
#include "mi_sys_internal.h"
#include "mi_sys_impl.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_proc.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_common_param.h"
#include "mi_sys_vma.h"
#include "mi_sys_mma.h"
#include "mi_sys_heap.h"
#include "sys_macros.h"

#define MI_SYS_BUS_ALIGN_MASK 0x3fUL
#define MI_SYS_IMI_ALIGN_SIZE 0x100
#define MI_SYS_MEM_UNSET(x) ((x) == 0xffffffff || (x) == ~0ULL)
#define _MI_SYS_MMA_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MI_SYS_HEAP_NAME_LEN(a, b) (CamOsStrlen(a) >= CamOsStrlen(b) ? CamOsStrlen(a) : CamOsStrlen(b))


extern ss_phys_addr_t lx_mem2_addr;
extern ss_phys_addr_t lx_mem3_addr;

mi_sys_BufferAllocation_t *MI_SYS_MMA_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_AllocInfo_t *pstAllocInfo);
MI_S32                     MI_SYS_MMA_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator);
void                       MI_SYS_MMA_AllocationOnRelease(mi_sys_BufferAllocation_t *pst_allocation);
void *                     MI_SYS_MMA_AllocationMapUser(mi_sys_BufferAllocation_t *pstAllocation);
void                       MI_SYS_MMA_AllocationUnmapUser(mi_sys_BufferAllocation_t *pstAllocation);
void *                     MI_SYS_MMA_AllocationVmapKern(mi_sys_BufferAllocation_t *pstAllocation);
void                       MI_SYS_MMA_AllocationVunmapKern(mi_sys_BufferAllocation_t *pstAllocation);

struct CamOsListHead_t g_mmaHeapList = CAM_OS_LIST_HEAD_INIT(g_mmaHeapList);

CamOsMemCache_t gp_miSysMmaAllocationCachep;

static struct CamOsHListHead_t g_mi_sys_mma_heap_phy_hash[256];
CamOsMutex_t                   gp_miSysMmaHeapPhyHashMutexLock;
MI_SYS_CHUNK_Mgr_t *           gp_miSysPstChunkMgr;

short unsigned int *gp_kernelProtectClientId;

mi_sys_BufAllocatorOps_t g_mmaAllocatorOps = {
    .OnRef          = MI_SYS_BUF_GenericAllocatorOnRef,
    .OnUnref        = MI_SYS_BUF_GenericAllocatorOnUnref,
    .OnRelease      = MI_SYS_MMA_AllocatorOnRelease,
    .alloc          = MI_SYS_MMA_AllocatorAlloc,
};

mi_sys_BufAllocationOps_t g_mmaAllocationOps = {
    .OnRef       = MI_SYS_BUF_GenericAllocationOnRef,
    .OnUnref     = MI_SYS_BUF_GenericAllocationOnUnref,
    .OnRelease   = MI_SYS_MMA_AllocationOnRelease,
    .map_user    = MI_SYS_MMA_AllocationMapUser,
    .unmap_user  = MI_SYS_MMA_AllocationUnmapUser,
    .vmap_kern   = MI_SYS_MMA_AllocationVmapKern,
    .vunmap_kern = MI_SYS_MMA_AllocationVunmapKern,
};

static inline char *_mi_sys_GetPlatformName(void)
{
    char *szChipName = "IFLIEGEN";

    return szChipName;
}

MI_U64 MI_SYS_MMA_MmapTotalSize(void)
{
    MI_U64 u64RetTotalSize;

    u64RetTotalSize = (MI_SYS_MEM_UNSET(lx_mem_size) ? 0 : lx_mem_size);
    u64RetTotalSize += (MI_SYS_MEM_UNSET(lx_mem2_size) ? 0 : lx_mem2_size);
    u64RetTotalSize += (MI_SYS_MEM_UNSET(lx_mem3_size) ? 0 : lx_mem3_size);
    DBG_INFO(104, "u64RetTotalSize = %llx\n", u64RetTotalSize);

    return u64RetTotalSize;
}

static MI_U64 _MI_SYS_MMA_GetRegionEnd(MI_PHY cpuBusAddr, MI_U64 u64Length)
{
    if (!u64Length || MI_SYS_MEM_UNSET(u64Length) || MI_SYS_MEM_UNSET(cpuBusAddr))
    {
        return 0;
    }
    return CamOsMemPhysToMiu(cpuBusAddr) + u64Length;
}

MI_BOOL MI_SYS_MMA_IsDramRange(MI_PHY phyAddr, MI_U64 u64Size)
{
    MI_U64 u64End;
    MI_U64 u64Limit = 1;
    int    i;

    u64End = _MI_SYS_MMA_GetRegionEnd(lx_mem_addr, lx_mem_size);
    u64End = _MI_SYS_MMA_MAX(u64End, _MI_SYS_MMA_GetRegionEnd(lx_mem2_addr, lx_mem2_size));
    u64End = _MI_SYS_MMA_MAX(u64End, _MI_SYS_MMA_GetRegionEnd(lx_mem3_addr, lx_mem3_size));
    for (i = 0; i < sgs_driver_boot_mma_buffer_num; i++)
    {
        u64End = _MI_SYS_MMA_MAX(u64End, _MI_SYS_MMA_GetRegionEnd(mma_config[i].reserved_start, mma_config[i].size));
    }
    while (u64Limit < u64End && u64Limit < 1ULL << 40)
    {
        u64Limit <<= 1;
    }
    return u64Size <= u64Limit && phyAddr <= u64Limit - u64Size;
}

static MI_S32 _MI_SYS_MMA_FindFatherAllocator(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length,
                                              MI_SYS_MMA_Allocator_t **ppstFatherMmaAlloctor)
{
    struct CamOsListHead_t *pos;
    MI_SYS_MMA_Allocator_t *tmpPstMmaAllocator;

    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_MMA_Allocator_t, stList);
        if (tmpPstMmaAllocator->au8HeapName[0] && mma_heap_name)
        {
            if (!CamOsStrncmp(tmpPstMmaAllocator->au8HeapName, mma_heap_name, CamOsStrlen(mma_heap_name))
                && cpu_bus_addr == tmpPstMmaAllocator->phyHeapBaseCpuBusAddr && length == tmpPstMmaAllocator->vLength)
            {
                CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
                DBG_ERR(135, "mma heap already exist! mma_heap_name=%s   cpu_bus_addr=0x%llx   length=0x%lx\n", mma_heap_name, cpu_bus_addr, length);
                return MI_ERR_SYS_FAILED;
            }
            if (CamOsStrstr(mma_heap_name, "priMma") && cpu_bus_addr >= tmpPstMmaAllocator->phyHeapBaseCpuBusAddr
                && cpu_bus_addr + length <= tmpPstMmaAllocator->phyHeapBaseCpuBusAddr + tmpPstMmaAllocator->vLength)
            {
                *ppstFatherMmaAlloctor = tmpPstMmaAllocator;
                break;
            }
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    return MI_SUCCESS;
}

MI_SYS_MMA_Allocator_t *MI_SYS_MMA_AllocatorCreate(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length)
{
    MI_SYS_MMA_Allocator_t *pstMmaAllocator;
    MI_SYS_MMA_Allocator_t *pstFatherMmaAlloctor = NULL;
    int                     ret;
    long unsigned int       realChunkSize = length;

    MI_SYS_BUG_ON(167, cpu_bus_addr & MI_SYS_BUS_ALIGN_MASK);
    MI_SYS_BUG_ON(168, !length);
    if (_MI_SYS_MMA_FindFatherAllocator(mma_heap_name, cpu_bus_addr, length, &pstFatherMmaAlloctor) != MI_SUCCESS)
    {
        return NULL;
    }
    if (!CamOsStrncmp("imi_mma_heap", mma_heap_name, CamOsStrlen(mma_heap_name)))
    {
        MI_SYS_BUG_ON(177, length & (MI_SYS_IMI_ALIGN_SIZE - 1));
    }
    else if (!pstFatherMmaAlloctor)
    {
        MI_SYS_BUG_ON(181, length & 0xfff);
    }

    pstMmaAllocator = CamOsMemAlloc(sizeof(MI_SYS_MMA_Allocator_t));
    if (!pstMmaAllocator)
    {
        DBG_ERR(187, "alloc allocator fail\n");
        return NULL;
    }
    CamOsMemset(pstMmaAllocator, 0, sizeof(MI_SYS_MMA_Allocator_t));
    MI_SYS_BUF_GenericAllocatorInit(&pstMmaAllocator->stdAllocator, &g_mmaAllocatorOps);
    pstMmaAllocator->u32MagicNumber         = __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__;
    pstMmaAllocator->phyHeapBaseCpuBusAddr = cpu_bus_addr;
    pstMmaAllocator->vLength                 = length;
    pstMmaAllocator->pstFatherMmaAllocator  = pstFatherMmaAlloctor;
    CamOsMutexInit(&pstMmaAllocator->pstRtLock);
    CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->stChildrenList);

    if (mma_heap_name)
    {
        CamOsStrncpy(pstMmaAllocator->au8HeapName, mma_heap_name, sizeof(pstMmaAllocator->au8HeapName));
        pstMmaAllocator->au8HeapName[sizeof(pstMmaAllocator->au8HeapName) - 1] = 0;
    }
    else
    {
        pstMmaAllocator->au8HeapName[0] = 0;
    }

    ret = MI_SYS_CHUNK_Init(&pstMmaAllocator->stChunkMgr, realChunkSize);
    if (ret)
    {
        CamOsMutexDestroy(&pstMmaAllocator->pstRtLock);
        DBG_ERR(216, "MI_SYS_CHUNK_Init fail: %d\n", ret);
        goto lab_error;
    }

    if (mma_heap_name && !CamOsStrncmp("imi_mma_heap", mma_heap_name, CamOsStrlen(mma_heap_name)))
        pstMmaAllocator->stChunkMgr.u32BaseAlign = MI_SYS_IMI_ALIGN_SIZE;
    else
        pstMmaAllocator->stChunkMgr.u32BaseAlign = g_stMiSysModParam.u32MemAllocAlignSize;
    pstMmaAllocator->stChunkMgr.phyBaseAddress = CamOsMemPhysToMiu(pstMmaAllocator->phyHeapBaseCpuBusAddr);
    pstMmaAllocator->stdAllocator.pstOps->OnRef(&pstMmaAllocator->stdAllocator);

    if (mma_heap_name && !pstFatherMmaAlloctor)
    {
        ret = MI_SYS_PROC_AllocatorCreate((MI_U8 *)mma_heap_name, (void *)pstMmaAllocator, E_ALLOCATOR_PROC_MMA);
        MI_SYS_BUG_ON(234, ret != MI_SUCCESS);
    }
    else
    {
        DBG_INFO(238, "mma_heap_name is NULL,do nothing about proc fs!\n");
    }

    return pstMmaAllocator;

lab_error:
    CamOsMemRelease(pstMmaAllocator);
    return NULL;
}

MI_S32 MI_SYS_MMA_AllocatorDestory(MI_SYS_MMA_Allocator_t *pst_mma_allocator)
{
    int refCnt;

    MI_SYS_BUG_ON(255, !pst_mma_allocator);
    MI_SYS_BUG_ON(256, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    CAM_OS_LIST_DEL(&pst_mma_allocator->stList);
    CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->stList);

    if (pst_mma_allocator->au8HeapName[0] && !pst_mma_allocator->pstFatherMmaAllocator)
        MI_SYS_PROC_AllocatorDestroy((MI_U8 *)pst_mma_allocator->au8HeapName);

    CamOsMutexLock(&pst_mma_allocator->pstRtLock);
    MI_SYS_CHUNK_DeInit(&pst_mma_allocator->stChunkMgr);
    CamOsMutexUnlock(&pst_mma_allocator->pstRtLock);
    refCnt = CamOsAtomicDecReturn(&pst_mma_allocator->stdAllocator.stRefCnt);
    MI_SYS_BUG_ON(271, refCnt != 0);
    CamOsMutexDestroy(&pst_mma_allocator->pstRtLock);
    CamOsMemRelease(pst_mma_allocator);

    return MI_SUCCESS;
}

static void _MI_SYS_MMA_AllocationFreeChunk(MI_SYS_MMA_Allocator_t *pst_mma_allocator, MI_SYS_MMA_BufAllocation_t *pstMmaAllocation, MI_U8 u8bufcnt)
{
    MI_SYS_CHUNK_Free(&pst_mma_allocator->stChunkMgr, pstMmaAllocation->aOffsetInHeap[u8bufcnt]);
}

static void _MI_SYS_MMA_AllocatorFreeAllocation(MI_SYS_MMA_Allocator_t *pst_mma_allocator, MI_SYS_MMA_BufAllocation_t *pstMmaAllocation)
{
    int           ret;
    MI_U8         u8bufcnt = 0;
    CamOsMutex_t *prtlock;

    MI_SYS_BUG_ON(298, !pst_mma_allocator || !pstMmaAllocation || pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    prtlock = &pst_mma_allocator->pstRtLock;
    do
    {
        if (pstMmaAllocation->aUserMapPtr[u8bufcnt])
        {
            ret = MI_SYS_VMA_UserUnmap((void *)((char *)pstMmaAllocation + u8bufcnt), TRUE);
            if (ret)
                DBG_INFO(309, "%s %d\n", __FUNCTION__, 309);
        }
        if (pstMmaAllocation->aKernVmapPtr[u8bufcnt])
            MI_SYS_VMA_VunmapKern((void *)pstMmaAllocation->aKernVmapPtr[u8bufcnt]);

        CamOsMutexLock(prtlock);
        _MI_SYS_MMA_AllocationFreeChunk(pst_mma_allocator, pstMmaAllocation, u8bufcnt);
        CamOsMutexUnlock(prtlock);
        u8bufcnt++;
    } while (u8bufcnt < pstMmaAllocation->u8BufCnt);

    CamOsMutexLock(&gp_miSysMmaHeapPhyHashMutexLock);
    CAM_OS_HASH_DEL(&pstMmaAllocation->stHentry);
    CamOsMutexUnlock(&gp_miSysMmaHeapPhyHashMutexLock);

    CamOsMemCacheFree(&gp_miSysMmaAllocationCachep, pstMmaAllocation);

    pst_mma_allocator->stdAllocator.pstOps->OnUnref(&pst_mma_allocator->stdAllocator);
}

mi_sys_BufferAllocation_t *MI_SYS_MMA_FindAllocationByPa(MI_PHY phy_addr)
{
    MI_SYS_MMA_BufAllocation_t *pstMmaAllocation;
    long long unsigned int      cpuBusAddr = CamOsMemMiuToPhys(phy_addr);
    MI_U8                       u8bufcnt;

    CamOsMutexLock(&gp_miSysMmaHeapPhyHashMutexLock);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_mma_heap_phy_hash, pstMmaAllocation, stHentry, phy_addr)
    {
        for (u8bufcnt = 0; u8bufcnt < pstMmaAllocation->u8BufCnt; u8bufcnt++)
        {
            if (pstMmaAllocation->pstMMAAllocator->phyHeapBaseCpuBusAddr + pstMmaAllocation->aOffsetInHeap[u8bufcnt] == cpuBusAddr)
            {
                CamOsMutexUnlock(&gp_miSysMmaHeapPhyHashMutexLock);
                return &pstMmaAllocation->stdBufAllocation;
            }
        }
    }
    CamOsMutexUnlock(&gp_miSysMmaHeapPhyHashMutexLock);

    return NULL;
}

MI_SYS_MMA_Allocator_t *MI_SYS_MMA_FindAllocatorByPa(MI_PHY phy_addr)
{
    struct CamOsListHead_t *pos;
    MI_SYS_MMA_Allocator_t *pstAllocator = NULL;
    MI_BOOL                 bFind        = FALSE;
    MI_PHY                  phyStart;
    MI_PHY                  phyEnd;

    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pstAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_MMA_Allocator_t, stList);
        MI_SYS_BUG_ON(382, pstAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        phyStart = CamOsMemPhysToMiu(pstAllocator->phyHeapBaseCpuBusAddr);
        phyEnd   = CamOsMemPhysToMiu(pstAllocator->phyHeapBaseCpuBusAddr + pstAllocator->vLength);
        if (phy_addr >= phyStart && phy_addr < phyEnd)
        {
            bFind = TRUE;
            break;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);

    if (!bFind)
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
        {
            pstAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_MMA_Allocator_t, stList);
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        return NULL;
    }

    return pstAllocator;
}

mi_sys_BufferAllocation_t *MI_SYS_MMA_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig,
                                                     MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_MMA_BufAllocation_t *pstMmaAllocation;
    MI_SYS_MMA_Allocator_t *    pstMmaAllocator;
    long unsigned int           sizeToAlloc[MI_SYS_MAX_SUB_PLANE_CNT], size;
    long long unsigned int      phyAddr[MI_SYS_MAX_SUB_PLANE_CNT];
    long unsigned int           offsetInHeap;
    mi_sys_BufFrameSpecial_t   stFrameDataInfo[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_U8                       u8FrameCnt = 0;
    int                         i;
    mi_sys_AllocInfo_t          stAllocInfo;
    CamOsMutex_t *              prtlock;

    MI_SYS_BUG_ON(428, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(429, !pstBufConfig || !pstBufExtraConf);

    CamOsMemset(&stAllocInfo, 0, sizeof(stAllocInfo));
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
        && (!pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum || pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum > MI_SYS_MAX_SUB_PLANE_CNT))
    {
        DBG_ERR(429, "illegal sub plane number %d\n", pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum);
        return NULL;
    }
    if (pstAllocInfo)
        stAllocInfo = *pstAllocInfo;
    if (!stAllocInfo.u32Align)
    {
        stAllocInfo.u32Align = g_stMiSysModParam.u32MemAllocAlignSize;
        stAllocInfo.bTail    = FALSE;
    }

    pstMmaAllocator      = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_MMA_Allocator_t, stdAllocator);
    stAllocInfo.u32Align = MI_SYS_IMPL_Lcm(stAllocInfo.u32Align, pstMmaAllocator->stChunkMgr.u32BaseAlign);

    prtlock = &pstMmaAllocator->pstRtLock;

    CamOsMutexLock(prtlock);
    MI_SYS_BUG_ON(451, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    pstMmaAllocator->stChunkMgr.v2Private = pstAllocator->v2Private == 1 ? 0 : pstAllocator->v2Private;

    pstMmaAllocation = CamOsMemCacheAlloc(&gp_miSysMmaAllocationCachep);
    if (!pstMmaAllocation)
    {
        CamOsMutexUnlock(prtlock);
        DBG_ERR(466, " fail\n");
        return NULL;
    }
    CamOsMemset(pstMmaAllocation, 0, sizeof(MI_SYS_MMA_BufAllocation_t));

    do
    {
        size = MI_SYS_BUF_MgrGetSize(pstBufConfig, pstBufExtraConf, &stFrameDataInfo[u8FrameCnt], u8FrameCnt);
        if (!size || size + stAllocInfo.u32Align < size)
        {
            DBG_ERR(476, " fail\n");
            goto alloc_fail;
        }
        sizeToAlloc[u8FrameCnt] = (size - 1 + stAllocInfo.u32Align) / stAllocInfo.u32Align * stAllocInfo.u32Align;
        pstMmaAllocation->aRealSize[u8FrameCnt] = size;

        DBG_INFO(482, "%s %d   sizeToAlloc[%d]=0x%lx\n", __FUNCTION__, 482, u8FrameCnt, sizeToAlloc[u8FrameCnt]);

        stAllocInfo.bTail = CamOsStrstr(buf_name, "priMma") ? TRUE : FALSE;
        MI_SYS_CHUNK_Alloc(&pstMmaAllocator->stChunkMgr, sizeToAlloc[u8FrameCnt], &offsetInHeap, buf_name, &stAllocInfo);
        if (offsetInHeap >= pstMmaAllocator->stChunkMgr.vLength)
            goto alloc_fail;

        pstMmaAllocation->aOffsetInHeap[u8FrameCnt] = offsetInHeap;
        phyAddr[u8FrameCnt]                          = CamOsMemPhysToMiu(pstMmaAllocator->phyHeapBaseCpuBusAddr + offsetInHeap);
        pstMmaAllocation->aLength[u8FrameCnt]         = sizeToAlloc[u8FrameCnt];
        u8FrameCnt++;
    } while (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE && u8FrameCnt < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum);

    pstMmaAllocation->pstMMAAllocator = pstMmaAllocator;
    pstMmaAllocation->u8BufCnt          = u8FrameCnt;
    MI_SYS_BUF_GenericAllocationInit(&pstMmaAllocation->stdBufAllocation, &g_mmaAllocationOps);
    MI_SYS_BUF_MgrFillBufinfo(&pstMmaAllocation->stdBufAllocation.stBufInfo, pstBufConfig, stFrameDataInfo, phyAddr, u8FrameCnt);
    CamOsMutexUnlock(prtlock);

    CamOsMutexLock(&gp_miSysMmaHeapPhyHashMutexLock);
    CAM_OS_HASH_ADD(g_mi_sys_mma_heap_phy_hash, &pstMmaAllocation->stHentry, phyAddr[0]);
    CamOsMutexUnlock(&gp_miSysMmaHeapPhyHashMutexLock);

    if (pstBufExtraConf->bClearPadding && pstMmaAllocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
        MI_SYS_BUF_ClearFramebufPadingArea(&pstMmaAllocation->stdBufAllocation.stBufInfo.stFrameData, &pstBufConfig->stFrameCfg, pstBufExtraConf);
    if (pstBufExtraConf->bClearPadding && pstMmaAllocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FBC)
        MI_SYS_BUF_ClearFbcbufPadingArea(&pstMmaAllocation->stdBufAllocation.stBufInfo.stFbcData, &pstBufConfig->stFbcCfg, pstBufExtraConf);

    DBG_INFO(535, "%s %d  ,  phyAddr=0x%llx\n", __FUNCTION__, 535, phyAddr[0]);
    pstAllocator->pstOps->OnRef(pstAllocator);

    return &pstMmaAllocation->stdBufAllocation;

alloc_fail:
    for (i = 0; i < u8FrameCnt; i++)
        _MI_SYS_MMA_AllocationFreeChunk(pstMmaAllocator, pstMmaAllocation, i);
    CamOsMemCacheFree(&gp_miSysMmaAllocationCachep, pstMmaAllocation);
    CamOsMutexUnlock(prtlock);

    return NULL;
}

MI_S32 MI_SYS_MMA_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_MMA_Allocator_t *pstMmaAllocator;
    MI_SYS_MMA_Allocator_t *tmpPstMmaAllocator, *tmpPstMmaAllocatorChildren;
    int                     findAllocatorInHeapList = 0;
    struct CamOsListHead_t *pos, *q, *tmpPos, *tmpQ;

    MI_SYS_BUG_ON(559, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pstMmaAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_MMA_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(563, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(564, CamOsAtomicRead(&pstMmaAllocator->stdAllocator.stRefCnt));
    MI_SYS_BUG_ON(565, CAM_OS_LIST_EMPTY(&pstMmaAllocator->stList));

    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_MMA_Allocator_t, stList);
        if (tmpPstMmaAllocator == pstMmaAllocator)
        {
            CAM_OS_LIST_DEL(&tmpPstMmaAllocator->stList);
            CAM_OS_INIT_LIST_HEAD(&tmpPstMmaAllocator->stList);
            findAllocatorInHeapList = 1;
        }
        CAM_OS_LIST_FOR_EACH_SAFE(tmpPos, tmpQ, &tmpPstMmaAllocator->stChildrenList)
        {
            tmpPstMmaAllocatorChildren = CAM_OS_LIST_ENTRY(tmpPos, MI_SYS_MMA_Allocator_t, stList);
            if (tmpPstMmaAllocatorChildren == pstMmaAllocator)
            {
                CAM_OS_LIST_DEL(&pstMmaAllocator->stList);
                CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->stList);
                findAllocatorInHeapList = 1;
                break;
            }
        }
        if (findAllocatorInHeapList)
            break;
    }
    MI_SYS_BUG_ON(594, !findAllocatorInHeapList);
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);

    CamOsMutexLock(&pstMmaAllocator->pstRtLock);
    if (pstMmaAllocator->au8HeapName[0] && !pstMmaAllocator->pstFatherMmaAllocator)
        MI_SYS_PROC_AllocatorDestroy((MI_U8 *)pstMmaAllocator->au8HeapName);
    if (pstMmaAllocator->pstFatherMmaAllocator)
        MI_SYS_Mma_Free(CamOsMemPhysToMiu(pstMmaAllocator->phyHeapBaseCpuBusAddr));
    MI_SYS_CHUNK_DeInit(&pstMmaAllocator->stChunkMgr);
    CamOsMutexUnlock(&pstMmaAllocator->pstRtLock);
    CamOsMutexDestroy(&pstMmaAllocator->pstRtLock);
    CamOsMemRelease(pstMmaAllocator);

    return MI_SUCCESS;
}

void MI_SYS_MMA_AllocationOnRelease(mi_sys_BufferAllocation_t *pst_allocation)
{
    MI_SYS_MMA_BufAllocation_t *pstMmaAllocation;
    MI_SYS_MMA_Allocator_t *    pstMmaAllocator;

    MI_SYS_BUG_ON(620, !pst_allocation);
    MI_SYS_BUG_ON(621, CamOsAtomicRead(&pst_allocation->stRefCnt));

    pstMmaAllocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_MMA_BufAllocation_t, stdBufAllocation);
    pstMmaAllocator  = pstMmaAllocation->pstMMAAllocator;
    MI_SYS_BUG_ON(627, !pstMmaAllocator || pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_MMA_AllocatorFreeAllocation(pstMmaAllocator, pstMmaAllocation);
}

static void *_MI_SYS_MMA_AllocatorMapUsr(MI_SYS_MMA_Allocator_t *pst_mma_allocator, MI_SYS_MMA_BufAllocation_t *pstMmaAllocation)
{
    int                    ret;
    long long unsigned int cpuBusAddr;
    long unsigned int      length;
    void *                 userMapPtr = NULL;
    MI_U8                  u8FrameCnt = 0;
    int                    i;

    MI_SYS_BUG_ON(641, !pst_mma_allocator);
    MI_SYS_BUG_ON(642, !pstMmaAllocation);

    do
    {
        if (pst_mma_allocator->phyMmuStartAddr)
            cpuBusAddr = CamOsMemMiuToPhys(pst_mma_allocator->phyMmuStartAddr) + pstMmaAllocation->aOffsetInHeap[u8FrameCnt];
        else
            cpuBusAddr = pst_mma_allocator->phyHeapBaseCpuBusAddr + pstMmaAllocation->aOffsetInHeap[u8FrameCnt];

        if (!CamOsStrncmp(_mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")) && CamOsMemPhysToMiu(cpuBusAddr) >= 0x30000000)
            cpuBusAddr = CamOsMemPhysToMiu(cpuBusAddr) + 0x100000000ULL;

        length = pstMmaAllocation->aLength[u8FrameCnt];
        MI_SYS_BUG_ON(665, cpuBusAddr & MI_SYS_BUS_ALIGN_MASK || length & MI_SYS_BUS_ALIGN_MASK);

        ret = MI_SYS_VMA_UserMap(cpuBusAddr, length, &userMapPtr, (void *)((char *)pstMmaAllocation + u8FrameCnt), 0);
        if (ret)
        {
            DBG_WRN(670, "fail,error\n");
            goto mmap_fail;
        }
        pstMmaAllocation->aUserMapPtr[u8FrameCnt] = (long unsigned int)userMapPtr;
        u8FrameCnt++;
    } while (u8FrameCnt < pstMmaAllocation->u8BufCnt);

    return (void *)pstMmaAllocation->aUserMapPtr;

mmap_fail:
    for (i = 0; i < u8FrameCnt; i++)
    {
        MI_SYS_VMA_UserUnmap((void *)((char *)pstMmaAllocation + i), FALSE);
        pstMmaAllocation->aUserMapPtr[i] = 0;
    }
    return NULL;
}

static void _MI_SYS_MMA_AllocatorUnmapUsr(MI_SYS_MMA_Allocator_t *pst_mma_allocator, MI_SYS_MMA_BufAllocation_t *pstMmaAllocation)
{
    int i;

    MI_SYS_BUG_ON(692, !pst_mma_allocator);
    MI_SYS_BUG_ON(693, !pstMmaAllocation);
    MI_SYS_BUG_ON(694, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    for (i = 0; i < pstMmaAllocation->u8BufCnt; i++)
        MI_SYS_VMA_UserUnmap((void *)((char *)pstMmaAllocation + i), FALSE);
}

void *MI_SYS_MMA_AllocationMapUser(mi_sys_BufferAllocation_t *pstAllocation)
{
    MI_SYS_MMA_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(704, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_MMA_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(706, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return _MI_SYS_MMA_AllocatorMapUsr(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

void MI_SYS_MMA_AllocationUnmapUser(mi_sys_BufferAllocation_t *pstAllocation)
{
    MI_SYS_MMA_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(713, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_MMA_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(715, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_MMA_AllocatorUnmapUsr(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

mi_sys_BufferAllocation_t *MI_SYS_MMA_AllocFromMmaAllocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig,
                                                             MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_AllocInfo_t *pstAllocInfo,
                                                             MI_VIRTx2 v2Private)
{
    mi_sys_BufferAllocation_t *pstMmaAllocation = NULL;
    MI_SYS_MMA_Allocator_t *   pstMmaAllocator;
    struct CamOsListHead_t *   pos, *q;
    MI_BOOL                    checkExist = FALSE;

    MI_SYS_BUG_ON(733, !pstBufConfig);
    MI_SYS_BUG_ON(734, !pstBufExtraConf);

    if (mma_heap_name && mma_heap_name[0])
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_MMA_Allocator_t, stList);
            if (!CamOsStrncmp(pstMmaAllocator->au8HeapName, mma_heap_name, MI_SYS_HEAP_NAME_LEN(mma_heap_name, pstMmaAllocator->au8HeapName)))
            {
                checkExist = TRUE;
                break;
            }
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        if (!checkExist)
        {
            DBG_ERR(755, "Invalid mma_heap_name %s ,  please input real mma heap name or NULL !!!!\n", mma_heap_name);
            DBG_ERR(756, "You can get real mma heap name from cat /proc/cmdline .\n");
            return NULL;
        }
    }

    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    if (checkExist)
    {
        pstMmaAllocator->stdAllocator.v2Private = v2Private;
        pstMmaAllocation = MI_SYS_MMA_AllocatorAlloc(&pstMmaAllocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocInfo);
        if (!pstMmaAllocation)
        {
            DBG_ERR(769, "Alloc buf:%s in mma fail!", buf_name);
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        return pstMmaAllocation;
    }


    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_MMA_Allocator_t, stList);
        if (CamOsStrncmp("MMU_MMA", pstMmaAllocator->au8HeapName, CamOsStrlen("MMU_MMA"))
            && CamOsStrncmp("mma_heap_codec", pstMmaAllocator->au8HeapName, CamOsStrlen("mma_heap_codec"))
            && CamOsStrncmp("mma_heap_ipu", pstMmaAllocator->au8HeapName, CamOsStrlen("mma_heap_ipu"))
            && CamOsStrncmp("mma_heap_dsp", pstMmaAllocator->au8HeapName, CamOsStrlen("mma_heap_dsp"))
            && CamOsStrncmp("imi_mma_heap", pstMmaAllocator->au8HeapName, CamOsStrlen("imi_mma_heap")))
        {
            pstMmaAllocator->stdAllocator.v2Private = v2Private;
            pstMmaAllocation = MI_SYS_MMA_AllocatorAlloc(&pstMmaAllocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocInfo);
            if (pstMmaAllocation)
            {
                CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
                return pstMmaAllocation;
            }
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);

    return NULL;
}

static void *_MI_SYS_MMA_AllocatorVmapKern(MI_SYS_MMA_Allocator_t *pst_mma_allocator, MI_SYS_MMA_BufAllocation_t *pstMmaAllocation)
{
    int                    ret;
    long long unsigned int startAddr;
    long unsigned int      length;
    void *                 kernVmapPtr;
    MI_U8                  u8FrameCnt = 0;
    int                    i;

    MI_SYS_BUG_ON(820, !pst_mma_allocator);
    MI_SYS_BUG_ON(821, !pstMmaAllocation);
    if (pstMmaAllocation->aKernVmapPtr[0])
        return pstMmaAllocation->u8BufCnt == 1 ? (void *)pstMmaAllocation->aKernVmapPtr[0] : (void *)pstMmaAllocation->aKernVmapPtr;

    do
    {
        if (pst_mma_allocator->phyMmuStartAddr)
            startAddr = CamOsMemMiuToPhys(pst_mma_allocator->phyMmuStartAddr) + pstMmaAllocation->aOffsetInHeap[u8FrameCnt];
        else
            startAddr = pst_mma_allocator->phyHeapBaseCpuBusAddr + pstMmaAllocation->aOffsetInHeap[u8FrameCnt];

        if (!CamOsStrncmp(_mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")) && CamOsMemPhysToMiu(startAddr) >= 0x30000000)
            startAddr = CamOsMemPhysToMiu(startAddr) + 0x100000000ULL;

        length = pstMmaAllocation->aLength[u8FrameCnt];
        MI_SYS_BUG_ON(848, startAddr & MI_SYS_BUS_ALIGN_MASK || length & MI_SYS_BUS_ALIGN_MASK);

        ret = MI_SYS_VMA_VmapKern(startAddr, length, &kernVmapPtr, 0, TRUE);
        if (ret)
        {
            DBG_ERR(853, " fail\n");
            goto failed;
        }
        pstMmaAllocation->aKernVmapPtr[u8FrameCnt] = (long unsigned int)kernVmapPtr;
        u8FrameCnt++;
    } while (u8FrameCnt < pstMmaAllocation->u8BufCnt);

    if (u8FrameCnt == 1)
        return (void *)pstMmaAllocation->aKernVmapPtr[0];

    return (void *)pstMmaAllocation->aKernVmapPtr;

failed:
    for (i = 0; i < u8FrameCnt; i++)
    {
        MI_SYS_VMA_VunmapKern((void *)pstMmaAllocation->aKernVmapPtr[i]);
        pstMmaAllocation->aKernVmapPtr[i] = 0;
    }
    DBG_ERR(871, " fail\n");
    return NULL;
}

void *MI_SYS_MMA_AllocationVmapKern(mi_sys_BufferAllocation_t *pstAllocation)
{
    MI_SYS_MMA_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(878, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_MMA_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(880, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return _MI_SYS_MMA_AllocatorVmapKern(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

void MI_SYS_MMA_AllocationVunmapKern(mi_sys_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(887, !pstAllocation);
    MI_SYS_BUG_ON(888, pstAllocation->stOps.vunmap_kern != g_mmaAllocationOps.vunmap_kern);
}
