#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_proc.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_common_param.h"
#include "mi_sys_vma.h"
#include "mi_sys_mma.h"
#include "mi_sys_local.h"

#define MI_SYS_BUS_ALIGN_MASK 0x3fUL
#define MI_SYS_IMI_ALIGN_SIZE 0x100
#define MI_SYS_HEAP_NAME_LEN(a, b) (CamOsStrlen(a) >= CamOsStrlen(b) ? CamOsStrlen(a) : CamOsStrlen(b))


extern struct MMA_BootArgs_Config mma_config[];
extern int                        mstar_driver_boot_mma_buffer_num;

extern phys_addr_t lx_mem2_addr;
extern phys_addr_t lx_mem3_addr;
extern phys_addr_t lx_mem2_size;
extern phys_addr_t lx_mem3_size;

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo);
int                        MI_SYS_Mma_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32                     MI_SYS_Mma_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator);
void                       MI_SYS_Mma_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
void *                     MI_SYS_Mma_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation);
void                       MI_SYS_Mma_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation);
void *                     MI_SYS_Mma_AllocationVmapKern(MI_SYS_BufferAllocation_t *pstAllocation);
void                       MI_SYS_Mma_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation);

struct CamOsListHead_t g_mmaHeapList = CAM_OS_LIST_HEAD_INIT(g_mmaHeapList);

CamOsMemCache_t g_miSysMmaAllocationCachep;

static struct CamOsHListHead_t g_mi_sys_mma_heap_phy_hash[256];
CamOsMutex_t                   g_miSysMmaHeapPhyHashMutexlock;

short unsigned int *gp_kernelProtectClientId;

buf_allocator_ops_t g_mmaAllocatorOps = {
    .OnRef          = generic_allocator_on_ref,
    .OnUnref        = generic_allocator_on_unref,
    .OnRelease      = MI_SYS_Mma_AllocatorOnRelease,
    .alloc          = MI_SYS_Mma_AllocatorAlloc,
    .suit_bufconfig = MI_SYS_Mma_AllocatorSuitBufconfig,
};

buf_allocation_ops_t g_mmaAllocationOps = {
    .OnRef       = generic_allocation_on_ref,
    .OnUnref     = generic_allocation_on_unref,
    .OnRelease   = MI_SYS_Mma_AllocationOnRelease,
    .map_user    = MI_SYS_Mma_AllocationMapUser,
    .unmap_user  = MI_SYS_Mma_AllocationUnmapUser,
    .vmap_kern   = MI_SYS_Mma_AllocationVmapKern,
    .vunmap_kern = MI_SYS_Mma_AllocationVunmapKern,
};

MI_U64 MI_SYS_Mma_MmapTotalSize(void)
{
    MI_U64 u64RetTotalSize;

    u64RetTotalSize = (lx_mem_size == 0xffffffff ? 0 : lx_mem_size);
    u64RetTotalSize += (lx_mem2_size == 0xffffffff ? 0 : lx_mem2_size);
    u64RetTotalSize += (lx_mem3_size == 0xffffffff ? 0 : lx_mem3_size);
    DBG_INFO(113, "u64RetTotalSize = %llx\n", u64RetTotalSize);

    return u64RetTotalSize;
}

static MI_U64 _MI_SYS_Mma_SkipRegion(MI_U64 u64Pos, MI_PHY cpuBusAddr, MI_U64 u64Length)
{
    MI_U64 u64Start;

    if (!u64Length || u64Length == 0xffffffff || cpuBusAddr == 0xffffffff)
    {
        return u64Pos;
    }
    u64Start = CamOsMemPhysToMiu(cpuBusAddr);
    return u64Pos >= u64Start && u64Pos - u64Start < u64Length ? u64Start + u64Length : u64Pos;
}

MI_BOOL MI_SYS_Mma_IsDramRange(MI_PHY pa, MI_U64 u64Size)
{
    MI_U64 u64Pos = pa;
    MI_U64 u64End = pa + u64Size;
    MI_U64 u64Last;
    int    i;

    if (u64End < pa)
    {
        return FALSE;
    }
    do
    {
        u64Last = u64Pos;
        u64Pos  = _MI_SYS_Mma_SkipRegion(u64Pos, lx_mem_addr, lx_mem_size);
        u64Pos  = _MI_SYS_Mma_SkipRegion(u64Pos, lx_mem2_addr, lx_mem2_size);
        u64Pos  = _MI_SYS_Mma_SkipRegion(u64Pos, lx_mem3_addr, lx_mem3_size);
        for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
        {
            u64Pos = _MI_SYS_Mma_SkipRegion(u64Pos, mma_config[i].reserved_start, mma_config[i].size);
        }
    } while (u64Pos < u64End && u64Pos != u64Last);
    return u64Pos >= u64End;
}

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_AllocatorCreate(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    MI_SYS_Mma_Allocator_t *tmpPstMmaAllocator;
    MI_SYS_Mma_Allocator_t *pstFatherMmaAlloctor = NULL;
    int                     ret;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(138, cpu_bus_addr & MI_SYS_BUS_ALIGN_MASK);
    MI_SYS_BUG_ON(139, !length);
    if (!CamOsStrncmp("imi_mma_heap", mma_heap_name, CamOsStrlen(mma_heap_name)))
    {
        MI_SYS_BUG_ON(143, length & (MI_SYS_IMI_ALIGN_SIZE - 1));
    }
    else
    {
        MI_SYS_BUG_ON(147, length & 0xfff);
    }

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if (tmpPstMmaAllocator->heap_name[0] && mma_heap_name)
        {
            if (!CamOsStrncmp(tmpPstMmaAllocator->heap_name, mma_heap_name, CamOsStrlen(mma_heap_name))
                && cpu_bus_addr == tmpPstMmaAllocator->heap_base_cpu_bus_addr && length == tmpPstMmaAllocator->length)
            {
                DBG_ERR(160, "mma heap already exist! mma_heap_name=%s   cpu_bus_addr=0x%llx   length=0x%lx\n", mma_heap_name, cpu_bus_addr, length);
                CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
                return NULL;
            }
            if (CamOsStrstr(mma_heap_name, "priMma") && cpu_bus_addr >= tmpPstMmaAllocator->heap_base_cpu_bus_addr
                && cpu_bus_addr + length <= tmpPstMmaAllocator->heap_base_cpu_bus_addr + tmpPstMmaAllocator->length)
            {
                pstFatherMmaAlloctor = tmpPstMmaAllocator;
                break;
            }
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    pstMmaAllocator = CamOsMemAlloc(sizeof(MI_SYS_Mma_Allocator_t));
    if (!pstMmaAllocator)
    {
        DBG_ERR(182, " fail\n");
        return NULL;
    }
    CamOsMemset(pstMmaAllocator, 0, sizeof(MI_SYS_Mma_Allocator_t));
    generic_allocator_init(&pstMmaAllocator->stdAllocator, &g_mmaAllocatorOps);
    pstMmaAllocator->u32MagicNumber         = __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__;
    pstMmaAllocator->heap_base_cpu_bus_addr = cpu_bus_addr;
    pstMmaAllocator->length                 = length;
    pstMmaAllocator->pstFatherMmaAllocator  = pstFatherMmaAlloctor;
    CamOsMutexInit(&pstMmaAllocator->semlock);
    CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->children_list);

    if (mma_heap_name)
    {
        CamOsStrncpy(pstMmaAllocator->heap_name, mma_heap_name, sizeof(pstMmaAllocator->heap_name));
        pstMmaAllocator->heap_name[sizeof(pstMmaAllocator->heap_name) - 1] = 0;
    }
    else
    {
        pstMmaAllocator->heap_name[0] = 0;
    }

    ret = MI_SYS_Chunk_Init(&pstMmaAllocator->chunk_mgr, length);
    if (ret)
    {
        CamOsMemRelease(pstMmaAllocator);
        DBG_ERR(212, "MI_SYS_Chunk_Init fail\n");
        return NULL;
    }

    if (mma_heap_name && !CamOsStrncmp("imi_mma_heap", mma_heap_name, CamOsStrlen(mma_heap_name)))
        pstMmaAllocator->chunk_mgr.u32BaseAlign = MI_SYS_IMI_ALIGN_SIZE;
    else
        pstMmaAllocator->chunk_mgr.u32BaseAlign = gstMiSysModParam.g_memAllocAlignSize;
    pstMmaAllocator->chunk_mgr.phyBaseAddress = CamOsMemPhysToMiu(pstMmaAllocator->heap_base_cpu_bus_addr);
    pstMmaAllocator->stdAllocator.ops->OnRef(&pstMmaAllocator->stdAllocator);

    if (mma_heap_name && !pstFatherMmaAlloctor)
    {
        ret = MI_SYS_Proc_AllocatorCreate((MI_U8 *)mma_heap_name, (void *)pstMmaAllocator, E_ALLOCATOR_PROC_MMA);
        MI_SYS_BUG_ON(231, ret != MI_SUCCESS);
    }
    else
    {
        DBG_INFO(235, "mma_heap_name is NULL,do nothing about proc fs!\n");
    }

    return pstMmaAllocator;
}

MI_S32 MI_SYS_Mma_AllocatorDestory(MI_SYS_Mma_Allocator_t *pst_mma_allocator)
{
    int refCnt;

    MI_SYS_BUG_ON(246, !pst_mma_allocator);
    MI_SYS_BUG_ON(247, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    CAM_OS_LIST_DEL(&pst_mma_allocator->list);
    CAM_OS_INIT_LIST_HEAD(&pst_mma_allocator->list);

    if (pst_mma_allocator->heap_name[0] && !pst_mma_allocator->pstFatherMmaAllocator)
        MI_SYS_Proc_AllocatorRemove((MI_U8 *)pst_mma_allocator->heap_name);

    CamOsMutexLock(&pst_mma_allocator->semlock);
    MI_SYS_Chunk_DeInit(&pst_mma_allocator->chunk_mgr);
    CamOsMutexUnlock(&pst_mma_allocator->semlock);
    refCnt = CamOsAtomicDecReturn(&pst_mma_allocator->stdAllocator.ref_cnt);
    MI_SYS_BUG_ON(260, refCnt != 0);
    CamOsMutexDestroy(&pst_mma_allocator->semlock);
    CamOsMemRelease(pst_mma_allocator);

    return MI_SUCCESS;
}

void MI_SYS_Mma_AllocatorAssignEarlyInitOps(MI_SYS_Mma_Allocator_t *pstMmaAllocator)
{
}

static void _MI_SYS_Mma_AllocationFreeChunk(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation, MI_U8 u8bufcnt)
{
    MI_SYS_Chunk_Free(&pst_mma_allocator->chunk_mgr, pstMmaAllocation->offset_in_heap[u8bufcnt]);
}

static void _MI_SYS_Mma_AllocatorFreeAllocation(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int   ret;
    MI_U8 u8bufcnt = 0;

    MI_SYS_BUG_ON(286, !pst_mma_allocator);
    MI_SYS_BUG_ON(287, !pstMmaAllocation);
    MI_SYS_BUG_ON(288, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    do
    {
        if (pstMmaAllocation->user_map_ptr[u8bufcnt])
        {
            ret = MI_SYS_Vma_UserUnmap((void *)((char *)pstMmaAllocation + u8bufcnt), TRUE);
            if (ret)
                DBG_INFO(297, "%s %d\n", __FUNCTION__, 297);
        }
        if (pstMmaAllocation->kern_vmap_ptr[u8bufcnt])
            MI_SYS_Vma_VunmapKern((void *)pstMmaAllocation->kern_vmap_ptr[u8bufcnt]);

        CamOsMutexLock(&pst_mma_allocator->semlock);
        _MI_SYS_Mma_AllocationFreeChunk(pst_mma_allocator, pstMmaAllocation, u8bufcnt);
        CamOsMutexUnlock(&pst_mma_allocator->semlock);
        u8bufcnt++;
    } while (u8bufcnt < pstMmaAllocation->bufCnt);

    CamOsMutexLock(&g_miSysMmaHeapPhyHashMutexlock);
    CAM_OS_HASH_DEL(&pstMmaAllocation->hentry);
    CamOsMutexUnlock(&g_miSysMmaHeapPhyHashMutexlock);

    CamOsMemCacheFree(&g_miSysMmaAllocationCachep, pstMmaAllocation);

    pst_mma_allocator->stdAllocator.ops->OnUnref(&pst_mma_allocator->stdAllocator);
}

MI_SYS_BufferAllocation_t *MI_SYS_Mma_FindAllocationByPa(MI_PHY phy_addr)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    long long unsigned int      cpuBusAddr = CamOsMemMiuToPhys(phy_addr);
    MI_U8                       u8bufcnt;

    CamOsMutexLock(&g_miSysMmaHeapPhyHashMutexlock);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_mma_heap_phy_hash, pstMmaAllocation, hentry, phy_addr)
    {
        for (u8bufcnt = 0; u8bufcnt < pstMmaAllocation->bufCnt; u8bufcnt++)
        {
            if (pstMmaAllocation->pstMMAAllocator->heap_base_cpu_bus_addr + pstMmaAllocation->offset_in_heap[u8bufcnt] == cpuBusAddr)
            {
                CamOsMutexUnlock(&g_miSysMmaHeapPhyHashMutexlock);
                return &pstMmaAllocation->stdBufAllocation;
            }
        }
    }
    CamOsMutexUnlock(&g_miSysMmaHeapPhyHashMutexlock);

    return NULL;
}

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_FindAllocatorByPa(MI_PHY phy_addr)
{
    struct CamOsListHead_t *pos;
    MI_SYS_Mma_Allocator_t *pstAllocator = NULL;
    MI_BOOL                 bFind        = FALSE;
    MI_PHY                  phyStart;
    MI_PHY                  phyEnd;

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pstAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(373, pstAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        phyStart = CamOsMemPhysToMiu(pstAllocator->heap_base_cpu_bus_addr);
        phyEnd   = CamOsMemPhysToMiu(pstAllocator->heap_base_cpu_bus_addr + pstAllocator->length);
        if (phy_addr >= phyStart && phy_addr < phyEnd)
        {
            bFind = TRUE;
            break;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    if (!bFind)
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
        {
            pstAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
            MI_SYS_BUG_ON(398, pstAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        return NULL;
    }

    return pstAllocator;
}

MI_S32 MI_SYS_Mma_ExchangeBufInfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_VIRTx2 v2Private)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;
    MI_U8                       u8bufcnt = 0;

    MI_SYS_BUG_ON(411, !pstBufferAllocation);
    MI_SYS_BUG_ON(412, CamOsAtomicRead(&pstBufferAllocation->ref_cnt));

    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstBufferAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    pstMmaAllocator  = pstMmaAllocation->pstMMAAllocator;

    CamOsMutexLock(&pstMmaAllocator->semlock);
    do
    {
        pstMmaAllocator->chunk_mgr.v2Private = v2Private;
        MI_SYS_Chunk_ExchangeBufinfo(&pstMmaAllocator->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY,
                                     (void *)pstMmaAllocation->offset_in_heap[u8bufcnt]);
        u8bufcnt++;
    } while (u8bufcnt < pstMmaAllocation->bufCnt);
    CamOsMutexUnlock(&pstMmaAllocator->semlock);

    return MI_SUCCESS;
}

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig,
                                                     MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;
    long unsigned int           sizeToAlloc, size;
    long long unsigned int      phyAddr[MI_SYS_MAX_SUB_PLANE_CNT];
    long unsigned int           offsetInHeap;
    MI_SYS_Buf_FrameSpecial_t   stFrameDataInfo[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_U8                       u8FrameCnt = 0;
    int                         i;
    MI_SYS_AllocInfo_t          stAllocInfo;

    MI_SYS_BUG_ON(445, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(447, !pstBufConfig);
    MI_SYS_BUG_ON(449, !pstBufExtraConf);

    CamOsMemset(&stAllocInfo, 0, sizeof(stAllocInfo));
    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
        && (!pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum || pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum > MI_SYS_MAX_SUB_PLANE_CNT))
    {
        DBG_ERR(449, "illegal sub plane number %d\n", pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum);
        return NULL;
    }
    if (pstAllocInfo)
        stAllocInfo = *pstAllocInfo;
    if (!stAllocInfo.u32Align)
    {
        stAllocInfo.bTail    = FALSE;
        stAllocInfo.u32Align = gstMiSysModParam.g_memAllocAlignSize;
    }

    pstMmaAllocator      = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);
    stAllocInfo.u32Align = _MI_SYS_IMPL_Lcm(stAllocInfo.u32Align, pstMmaAllocator->chunk_mgr.u32BaseAlign);

    CamOsMutexLock(&pstMmaAllocator->semlock);
    MI_SYS_BUG_ON(470, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    pstMmaAllocator->chunk_mgr.v2Private = pstAllocator->v2Private == 1 ? 0 : pstAllocator->v2Private;

    pstMmaAllocation = CamOsMemCacheAlloc(&g_miSysMmaAllocationCachep);
    if (!pstMmaAllocation)
    {
        CamOsMutexUnlock(&pstMmaAllocator->semlock);
        DBG_ERR(485, " fail\n");
        return NULL;
    }
    CamOsMemset(pstMmaAllocation, 0, sizeof(MI_SYS_Mma_BufAllocation_t));

    while (1)
    {
        size = MI_SYS_Buf_MgrGetSize(pstBufConfig, pstBufExtraConf, &stFrameDataInfo[u8FrameCnt], u8FrameCnt);
        if (!size)
        {
            DBG_ERR(496, " fail\n");
            goto failed;
        }
        pstMmaAllocation->real_size[u8FrameCnt] = size;

        sizeToAlloc = (size - 1 + stAllocInfo.u32Align) / stAllocInfo.u32Align * stAllocInfo.u32Align;
        DBG_INFO(502, "%s %d   sizeToAlloc[%d]=0x%lx\n", __FUNCTION__, 502, u8FrameCnt, sizeToAlloc);

        if (CamOsStrstr(buf_name, "priMma"))
            stAllocInfo.bTail = TRUE;
        else
            stAllocInfo.bTail = FALSE;
        MI_SYS_Chunk_Alloc(&pstMmaAllocator->chunk_mgr, sizeToAlloc, &offsetInHeap, buf_name, &stAllocInfo);
        if (offsetInHeap >= pstMmaAllocator->chunk_mgr.length)
            goto failed;

        pstMmaAllocation->offset_in_heap[u8FrameCnt] = offsetInHeap;
        phyAddr[u8FrameCnt]                          = CamOsMemPhysToMiu(pstMmaAllocator->heap_base_cpu_bus_addr + offsetInHeap);
        pstMmaAllocation->length[u8FrameCnt]         = sizeToAlloc;
        u8FrameCnt++;
        if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE && u8FrameCnt < pstBufConfig->stMultiPlaneCfg.u8SubPlaneNum)
            continue;
        break;
    }

    pstMmaAllocation->pstMMAAllocator = pstMmaAllocator;
    pstMmaAllocation->bufCnt          = u8FrameCnt;
    generic_allocation_init(&pstMmaAllocation->stdBufAllocation, &g_mmaAllocationOps);
    MI_SYS_Buf_MgrFillBufinfo(&pstMmaAllocation->stdBufAllocation.stBufInfo, pstBufConfig, stFrameDataInfo, phyAddr, u8FrameCnt);
    CamOsMutexUnlock(&pstMmaAllocator->semlock);

    CamOsMutexLock(&g_miSysMmaHeapPhyHashMutexlock);
    CAM_OS_HASH_ADD(g_mi_sys_mma_heap_phy_hash, &pstMmaAllocation->hentry, phyAddr[0]);
    CamOsMutexUnlock(&g_miSysMmaHeapPhyHashMutexlock);

    if (pstBufExtraConf->bClearPadding && pstMmaAllocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
        MI_SYS_Buf_ClearFramebufPadingArea(&pstMmaAllocation->stdBufAllocation.stBufInfo.stFrameData, &pstBufConfig->stFrameCfg, pstBufExtraConf);
    if (pstBufExtraConf->bClearPadding && pstMmaAllocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_FBC)
        MI_SYS_Buf_ClearFbcbufPadingArea(&pstMmaAllocation->stdBufAllocation.stBufInfo.stFbcData, &pstBufConfig->stFbcCfg, pstBufExtraConf);

    DBG_INFO(559, "%s %d  ,  phy_addr=0x%llx\n", __FUNCTION__, 559, phyAddr[0]);
    pstAllocator->ops->OnRef(pstAllocator);

    return &pstMmaAllocation->stdBufAllocation;

failed:
    for (i = 0; i < u8FrameCnt; i++)
        _MI_SYS_Mma_AllocationFreeChunk(pstMmaAllocator, pstMmaAllocation, i);
    CamOsMemCacheFree(&g_miSysMmaAllocationCachep, pstMmaAllocation);
    CamOsMutexUnlock(&pstMmaAllocator->semlock);

    return NULL;
}

int MI_SYS_Mma_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;

    MI_SYS_BUG_ON(580, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(582, !pstBufConfig);
    pstMmaAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(586, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META)
        return (int)0x80000000;

    return 100;
}

MI_S32 MI_SYS_Mma_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    MI_SYS_Mma_Allocator_t *tmpPstMmaAllocator, *tmpPstMmaAllocatorChildren;
    int                     findAllocatorInHeapList = 0;
    struct CamOsListHead_t *pos, *q, *tmpPos, *tmpQ;

    MI_SYS_BUG_ON(603, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pstMmaAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Mma_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(607, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(608, CamOsAtomicRead(&pstMmaAllocator->stdAllocator.ref_cnt));
    MI_SYS_BUG_ON(609, CAM_OS_LIST_EMPTY(&pstMmaAllocator->list));

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if (tmpPstMmaAllocator == pstMmaAllocator)
        {
            CAM_OS_LIST_DEL(&tmpPstMmaAllocator->list);
            CAM_OS_INIT_LIST_HEAD(&tmpPstMmaAllocator->list);
            findAllocatorInHeapList = 1;
        }
        CAM_OS_LIST_FOR_EACH_SAFE(tmpPos, tmpQ, &tmpPstMmaAllocator->children_list)
        {
            tmpPstMmaAllocatorChildren = CAM_OS_LIST_ENTRY(tmpPos, MI_SYS_Mma_Allocator_t, list);
            if (tmpPstMmaAllocatorChildren == pstMmaAllocator)
            {
                CAM_OS_LIST_DEL(&pstMmaAllocator->list);
                CAM_OS_INIT_LIST_HEAD(&pstMmaAllocator->list);
                findAllocatorInHeapList = 1;
                break;
            }
        }
        if (findAllocatorInHeapList)
            break;
    }
    MI_SYS_BUG_ON(638, !findAllocatorInHeapList);
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    CamOsMutexLock(&pstMmaAllocator->semlock);
    if (pstMmaAllocator->heap_name[0] && !pstMmaAllocator->pstFatherMmaAllocator)
        MI_SYS_Proc_AllocatorRemove((MI_U8 *)pstMmaAllocator->heap_name);
    if (pstMmaAllocator->pstFatherMmaAllocator)
        MI_SYS_Mma_Free(CamOsMemPhysToMiu(pstMmaAllocator->heap_base_cpu_bus_addr));
    MI_SYS_Chunk_DeInit(&pstMmaAllocator->chunk_mgr);
    CamOsMutexUnlock(&pstMmaAllocator->semlock);
    CamOsMutexDestroy(&pstMmaAllocator->semlock);
    CamOsMemRelease(pstMmaAllocator);

    return MI_SUCCESS;
}

void MI_SYS_Mma_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;
    MI_SYS_Mma_Allocator_t *    pstMmaAllocator;

    MI_SYS_BUG_ON(664, !pst_allocation);
    MI_SYS_BUG_ON(665, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pstMmaAllocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    pstMmaAllocator  = pstMmaAllocation->pstMMAAllocator;
    MI_SYS_BUG_ON(671, !pstMmaAllocator || pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_Mma_AllocatorFreeAllocation(pstMmaAllocator, pstMmaAllocation);
}

static void *_MI_SYS_Mma_AllocatorMapUsr(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int                    ret;
    long long unsigned int cpuBusAddr;
    long unsigned int      length;
    void *                 userMapPtr = NULL;
    MI_U8                  u8FrameCnt = 0;
    int                    i;

    MI_SYS_BUG_ON(685, !pst_mma_allocator);
    MI_SYS_BUG_ON(686, !pstMmaAllocation);

    do
    {
        if (pst_mma_allocator->mmu_start_addr)
            cpuBusAddr = CamOsMemMiuToPhys(pst_mma_allocator->mmu_start_addr) + pstMmaAllocation->offset_in_heap[u8FrameCnt];
        else
            cpuBusAddr = pst_mma_allocator->heap_base_cpu_bus_addr + pstMmaAllocation->offset_in_heap[u8FrameCnt];

        if (!CamOsStrncmp(mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")) && CamOsMemPhysToMiu(cpuBusAddr) >= 0x30000000)
            cpuBusAddr = CamOsMemPhysToMiu(cpuBusAddr) + 0x100000000ULL;

        length = pstMmaAllocation->length[u8FrameCnt];
        MI_SYS_BUG_ON(708, cpuBusAddr & MI_SYS_BUS_ALIGN_MASK || length & MI_SYS_BUS_ALIGN_MASK);

        ret = MI_SYS_Vma_UserMap(cpuBusAddr, length, &userMapPtr, (void *)((char *)pstMmaAllocation + u8FrameCnt), 0);
        if (ret)
        {
            DBG_WRN(713, "fail,error\n");
            for (i = 0; i < u8FrameCnt; i++)
            {
                MI_SYS_Vma_UserUnmap((void *)((char *)pstMmaAllocation + i), FALSE);
                pstMmaAllocation->user_map_ptr[i] = 0;
            }
            return NULL;
        }
        pstMmaAllocation->user_map_ptr[u8FrameCnt] = (long unsigned int)userMapPtr;
        u8FrameCnt++;
    } while (u8FrameCnt < pstMmaAllocation->bufCnt);

    return (void *)pstMmaAllocation->user_map_ptr;
}

static void _MI_SYS_Mma_AllocatorUnmapUsr(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int i;

    MI_SYS_BUG_ON(735, !pst_mma_allocator);
    MI_SYS_BUG_ON(736, !pstMmaAllocation);
    MI_SYS_BUG_ON(737, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
    for (i = 0; i < pstMmaAllocation->bufCnt; i++)
        MI_SYS_Vma_UserUnmap((void *)((char *)pstMmaAllocation + i), FALSE);
}

void *MI_SYS_Mma_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(747, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(749, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return _MI_SYS_Mma_AllocatorMapUsr(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

void MI_SYS_Mma_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(756, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(758, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_Mma_AllocatorUnmapUsr(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocFromMmaAllocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig,
                                                             MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo,
                                                             MI_VIRTx2 v2Private)
{
    MI_SYS_BufferAllocation_t *pstMmaAllocation = NULL;
    MI_SYS_Mma_Allocator_t *   pstMmaAllocator;
    struct CamOsListHead_t *   pos, *q;
    MI_BOOL                    checkExist = FALSE;

    MI_SYS_BUG_ON(777, !pstBufConfig);
    MI_SYS_BUG_ON(778, !pstBufExtraConf);

    if (mma_heap_name && mma_heap_name[0])
    {
        CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
            if (!CamOsStrncmp(pstMmaAllocator->heap_name, mma_heap_name, MI_SYS_HEAP_NAME_LEN(mma_heap_name, pstMmaAllocator->heap_name)))
            {
                checkExist = TRUE;
                break;
            }
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        if (!checkExist)
        {
            DBG_ERR(798, "Invalid mma_heap_name %s ,  please input real mma heap name or NULL !!!!\n", mma_heap_name);
            DBG_ERR(799, "You can get real mma heap name from cat /proc/cmdline .\n");
            return NULL;
        }
    }

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    if (checkExist)
    {
        pstMmaAllocator->stdAllocator.v2Private = v2Private;
        pstMmaAllocation = MI_SYS_Mma_AllocatorAlloc(&pstMmaAllocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocInfo);
        if (!pstMmaAllocation)
            DBG_ERR(812, "Alloc buf:%s in mma fail!", buf_name);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        return pstMmaAllocation;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if ((!mma_heap_name || !mma_heap_name[0]) && CamOsStrncmp("MMU_MMA", pstMmaAllocator->heap_name, CamOsStrlen("MMU_MMA"))
            && CamOsStrncmp("mma_heap_codec", pstMmaAllocator->heap_name, CamOsStrlen("mma_heap_codec"))
            && CamOsStrncmp("mma_heap_ipu", pstMmaAllocator->heap_name, CamOsStrlen("mma_heap_ipu"))
            && CamOsStrncmp("mma_heap_dsp", pstMmaAllocator->heap_name, CamOsStrlen("mma_heap_dsp"))
            && CamOsStrncmp("imi_mma_heap", pstMmaAllocator->heap_name, CamOsStrlen("imi_mma_heap")))
        {
            pstMmaAllocator->stdAllocator.v2Private = v2Private;
            pstMmaAllocation = MI_SYS_Mma_AllocatorAlloc(&pstMmaAllocator->stdAllocator, buf_name, pstBufConfig, pstBufExtraConf, pstAllocInfo);
            if (pstMmaAllocation)
            {
                CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
                return pstMmaAllocation;
            }
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    return NULL;
}

static void *_MI_SYS_Mma_AllocatorVmapKern(MI_SYS_Mma_Allocator_t *pst_mma_allocator, MI_SYS_Mma_BufAllocation_t *pstMmaAllocation)
{
    int                    ret;
    long long unsigned int startAddr;
    long unsigned int      length;
    void *                 kernVmapPtr;
    MI_U8                  u8FrameCnt = 0;
    int                    i;

    MI_SYS_BUG_ON(861, !pst_mma_allocator);
    MI_SYS_BUG_ON(862, !pstMmaAllocation);
    if (pstMmaAllocation->kern_vmap_ptr[0])
        return pstMmaAllocation->bufCnt == 1 ? (void *)pstMmaAllocation->kern_vmap_ptr[0] : (void *)pstMmaAllocation->kern_vmap_ptr;

    do
    {
        if (pst_mma_allocator->mmu_start_addr)
            startAddr = CamOsMemMiuToPhys(pst_mma_allocator->mmu_start_addr) + pstMmaAllocation->offset_in_heap[u8FrameCnt];
        else
            startAddr = pst_mma_allocator->heap_base_cpu_bus_addr + pstMmaAllocation->offset_in_heap[u8FrameCnt];

        if (!CamOsStrncmp(mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")) && CamOsMemPhysToMiu(startAddr) >= 0x30000000)
            startAddr = CamOsMemPhysToMiu(startAddr) + 0x100000000ULL;

        length = pstMmaAllocation->length[u8FrameCnt];
        MI_SYS_BUG_ON(899, startAddr & MI_SYS_BUS_ALIGN_MASK || length & MI_SYS_BUS_ALIGN_MASK);

        ret = MI_SYS_Vma_VmapKern(startAddr, length, &kernVmapPtr, 0, TRUE);
        if (ret)
        {
            DBG_ERR(904, " fail\n");
            goto failed;
        }
        pstMmaAllocation->kern_vmap_ptr[u8FrameCnt] = (long unsigned int)kernVmapPtr;
        MI_SYS_BUG_ON(909, !kernVmapPtr);
        u8FrameCnt++;
    } while (u8FrameCnt < pstMmaAllocation->bufCnt);

    if (u8FrameCnt == 1)
        return (void *)pstMmaAllocation->kern_vmap_ptr[0];

    return (void *)pstMmaAllocation->kern_vmap_ptr;

failed:
    for (i = 0; i < u8FrameCnt; i++)
    {
        MI_SYS_Vma_VunmapKern((void *)pstMmaAllocation->kern_vmap_ptr[i]);
        pstMmaAllocation->kern_vmap_ptr[i] = 0;
    }
    DBG_ERR(878, " fail\n");
    return NULL;
}

void *MI_SYS_Mma_AllocationVmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Mma_BufAllocation_t *pstMmaAllocation;

    MI_SYS_BUG_ON(922, !pstAllocation);
    pstMmaAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Mma_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(924, !pstMmaAllocation->pstMMAAllocator || pstMmaAllocation->pstMMAAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);

    return _MI_SYS_Mma_AllocatorVmapKern(pstMmaAllocation->pstMMAAllocator, pstMmaAllocation);
}

void MI_SYS_Mma_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(931, !pstAllocation);
    MI_SYS_BUG_ON(932, pstAllocation->ops.vunmap_kern != g_mmaAllocationOps.vunmap_kern);
}
