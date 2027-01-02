#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_frc.h"
#include "sys/mi_sys_impl.h"
#include "mi_sys_meta_heap.h"
#include "mi_sys_proc.h"
#include "mi_sys_vma.h"
#include "mi_sys_mma.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_local.h"

#define __MI_SYS_META_ALLOCATOR_MAGIC_NUM__ 0x4d455441
#define MI_SYS_META_DATA_SIZE_MAX           256
#define MI_SYS_META_POOL_SIZE               0x8000

#define MI_SYS_BUF_FAILED ((int)0x80000000)

MI_SYS_BufferAllocation_t *mi_sys_meta_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                       MI_SYS_BufConf_t *pstBufConfig,
                                                       MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                       MI_SYS_AllocInfo_t *pstAllocInfo);
int    MI_SYS_Meta_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32 MI_SYS_Meta_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator);
void   MI_SYS_Meta_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
void * mi_sys_meta_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation);
void   MI_SYS_Meta_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation);
void * mi_sys_meta_allocation_on_map_kern(MI_SYS_BufferAllocation_t *pstAllocation);
void   MI_SYS_Meta_AllocationOnUnmapKern(MI_SYS_BufferAllocation_t *pstAllocation);

CamOsMemCache_t g_miSysMetaAllocationCachep;

static mi_sys_Allocator_t *g_metadata_allocator;

buf_allocator_ops_t meta_allocator_ops = {
    .OnRef          = generic_allocator_on_ref,
    .OnUnref        = generic_allocator_on_unref,
    .OnRelease      = MI_SYS_Meta_AllocatorOnRelease,
    .alloc          = mi_sys_meta_allocator_alloc,
    .suit_bufconfig = MI_SYS_Meta_AllocatorSuitBufconfig,
};

buf_allocation_ops_t meta_allocation_ops = {
    .OnRef       = generic_allocation_on_ref,
    .OnUnref     = generic_allocation_on_unref,
    .OnRelease   = MI_SYS_Meta_AllocationOnRelease,
    .map_user    = mi_sys_meta_allocation_map_user,
    .unmap_user  = MI_SYS_Meta_AllocationUnmapUser,
    .vmap_kern   = mi_sys_meta_allocation_on_map_kern,
    .vunmap_kern = MI_SYS_Meta_AllocationOnUnmapKern,
};

mi_sys_Allocator_t *mi_sys_meta_allocator_create(void)
{
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;
    MI_PHY                       u64MiuAddr = 0;
    MI_U64                       offset_in_pool;
    void *                       pVirAddr;
    MI_S32                       ret;

    DBG_INFO(69, "%s:%d \n", __FUNCTION__, 69);
    pst_meta_allocator = CamOsMemAlloc(sizeof(MI_SYS_Meta_Allocator_t));
    if (!pst_meta_allocator)
    {
        DBG_ERR(73, " fail\n");
        return NULL;
    }

    generic_allocator_init(&pst_meta_allocator->stdAllocator, &meta_allocator_ops);
    pst_meta_allocator->u32MagicNumber = __MI_SYS_META_ALLOCATOR_MAGIC_NUM__;
    CAM_OS_INIT_LIST_HEAD(&pst_meta_allocator->list_of_all_allocations);
    CAM_OS_INIT_LIST_HEAD(&pst_meta_allocator->list_of_free_allocations);
    CamOsTsemInit(&pst_meta_allocator->semlock, 1);

    MI_SYS_Mma_Alloc(NULL, (MI_U8 *)"metaData", MI_SYS_META_POOL_SIZE, &u64MiuAddr);
    if (!u64MiuAddr)
    {
        DBG_ERR(89, "mma alloc fail\n");
        goto failed_n_free;
    }

    pVirAddr = MI_SYS_Vma_Vmap(u64MiuAddr, MI_SYS_META_POOL_SIZE, TRUE);
    if (!pVirAddr)
    {
        DBG_ERR(97, "Vmap fail\n");
        goto failed_n_free;
    }
    MI_SYS_Vma_FlushInvCache(pVirAddr, MI_SYS_META_POOL_SIZE);
    pst_meta_allocator->pKernVaBase = pVirAddr;
    pst_meta_allocator->u64MetaPhy  = u64MiuAddr;

    for (offset_in_pool = 0; offset_in_pool < MI_SYS_META_POOL_SIZE; offset_in_pool += MI_SYS_META_DATA_SIZE_MAX)
    {
        pst_meta_allocation = CamOsMemCacheAlloc(&g_miSysMetaAllocationCachep);
        if (!pst_meta_allocation)
        {
            DBG_ERR(110, " fail\n");
            MI_SYS_Vma_FlushInvCache(pVirAddr, MI_SYS_META_POOL_SIZE);
            MI_SYS_Vma_UnVmap(pVirAddr);
            goto failed_n_free;
        }
        CamOsMemset(pst_meta_allocation, 0, sizeof(MI_SYS_Meta_BufAllocation_t));
        pst_meta_allocation->length           = MI_SYS_META_DATA_SIZE_MAX;
        pst_meta_allocation->cpu_bus_addr     = CamOsMemMiuToPhys(pst_meta_allocator->u64MetaPhy) + offset_in_pool;
        pst_meta_allocation->pstmetaAllocator = pst_meta_allocator;
        pst_meta_allocation->offset_in_pool   = offset_in_pool;
        pst_meta_allocation->va_in_kern       = pVirAddr + offset_in_pool;
        CAM_OS_LIST_ADD_TAIL(&pst_meta_allocation->list_in_all_list, &pst_meta_allocator->list_of_all_allocations);
        CAM_OS_LIST_ADD_TAIL(&pst_meta_allocation->list_in_free_list, &pst_meta_allocator->list_of_free_allocations);
    }

    ret = MI_SYS_Proc_AllocatorCreate((MI_U8 *)"meta", pst_meta_allocator, E_ALLOCATOR_PROC_META);
    MI_SYS_BUG_ON(127, ret != MI_SUCCESS);
    return &pst_meta_allocator->stdAllocator;

failed_n_free:
    if (u64MiuAddr)
    {
        MI_SYS_Mma_Free(u64MiuAddr);
    }
    while (!CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_all_allocations))
    {
        pst_meta_allocation = CAM_OS_CONTAINER_OF(pst_meta_allocator->list_of_all_allocations.pNext,
                                                  MI_SYS_Meta_BufAllocation_t, list_in_all_list);
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_all_list);
        CamOsMemCacheFree(&g_miSysMetaAllocationCachep, pst_meta_allocation);
    }
    CamOsMemRelease(pst_meta_allocator);
    DBG_ERR(154, " fail\n");
    return NULL;
}

static void mi_sys_meta_allocator_free(MI_SYS_Meta_Allocator_t *    pst_meta_allocator,
                                       MI_SYS_Meta_BufAllocation_t *pst_meta_allocation)
{
    MI_SYS_BUG_ON(162, !pst_meta_allocator);
    MI_SYS_BUG_ON(163, !pst_meta_allocation);
    MI_SYS_BUG_ON(164, pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_Vma_UserUnmap(pst_meta_allocation, TRUE);

    CamOsTsemDown(&pst_meta_allocator->semlock);
    CAM_OS_LIST_ADD_TAIL(&pst_meta_allocation->list_in_free_list, &pst_meta_allocator->list_of_free_allocations);
    CamOsTsemUp(&pst_meta_allocator->semlock);

    pst_meta_allocator->stdAllocator.ops->OnUnref(&pst_meta_allocator->stdAllocator);
}

MI_SYS_BufferAllocation_t *mi_sys_meta_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                       MI_SYS_BufConf_t *pstBufConfig,
                                                       MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                       MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation = NULL;
    MI_PHY                       PhyAddr;

    DBG_INFO(185, "%s %d \n", __FUNCTION__, 185);
    MI_SYS_BUG_ON(186, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(187, !pstBufConfig);

    pst_meta_allocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Meta_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(190, pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType != E_MI_SYS_BUFDATA_META)
    {
        DBG_ERR(194, " fail\n");
        return NULL;
    }
    if (pstBufConfig->stMetaCfg.u32Size > MI_SYS_META_DATA_SIZE_MAX)
    {
        DBG_ERR(200, "u32Size=(%u) fail\n", pstBufConfig->stMetaCfg.u32Size);
        return NULL;
    }

    CamOsTsemDown(&pst_meta_allocator->semlock);
    if (!CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_free_allocations))
    {
        pst_meta_allocation = CAM_OS_CONTAINER_OF(pst_meta_allocator->list_of_free_allocations.pNext,
                                                  MI_SYS_Meta_BufAllocation_t, list_in_free_list);
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_free_list);
        CAM_OS_INIT_LIST_HEAD(&pst_meta_allocation->list_in_free_list);
    }
    CamOsTsemUp(&pst_meta_allocator->semlock);

    if (!pst_meta_allocation)
    {
        DBG_ERR(221, " fail\n");
        return NULL;
    }

    DBG_INFO(224, "%s %d will init meta_allocation_ops\n", __FUNCTION__, 224);
    generic_allocation_init(&pst_meta_allocation->stdBufAllocation, &meta_allocation_ops);
    PhyAddr = CamOsMemPhysToMiu(pst_meta_allocation->cpu_bus_addr);
    MI_SYS_Buf_MgrFillBufinfo(&pst_meta_allocation->stdBufAllocation.stBufInfo, pstBufConfig, NULL, &PhyAddr, 1);
    MI_SYS_BUG_ON(230, CamOsAtomicRead(&pst_meta_allocation->stdBufAllocation.ref_cnt) != 0);

    pstAllocator->ops->OnRef(pstAllocator);
    return &pst_meta_allocation->stdBufAllocation;
}

int MI_SYS_Meta_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_Meta_Allocator_t *pst_meta_allocator;

    MI_SYS_BUG_ON(241, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(242, !pstBufConfig);

    pst_meta_allocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Meta_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(246, pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META && pstBufConfig->stMetaCfg.u32Size <= MI_SYS_META_DATA_SIZE_MAX)
    {
        return 10000;
    }
    return MI_SYS_BUF_FAILED;
}

MI_S32 MI_SYS_Meta_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(262, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pst_meta_allocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Meta_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(264, !pst_meta_allocator || pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    CamOsTsemDown(&pst_meta_allocator->semlock);
    MI_SYS_BUG_ON(268, CamOsAtomicRead(&pst_meta_allocator->stdAllocator.ref_cnt));

    while (!CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_all_allocations))
    {
        pst_meta_allocation = CAM_OS_CONTAINER_OF(pst_meta_allocator->list_of_all_allocations.pNext,
                                                  MI_SYS_Meta_BufAllocation_t, list_in_all_list);
        MI_SYS_BUG_ON(275, CAM_OS_LIST_EMPTY(&pst_meta_allocation->list_in_free_list));
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_all_list);
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_free_list);
        CamOsMemCacheFree(&g_miSysMetaAllocationCachep, pst_meta_allocation);
    }
    MI_SYS_BUG_ON(281, !CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_free_allocations));

    if (pst_meta_allocator->pKernVaBase)
    {
        MI_SYS_Vma_FlushInvCache(pst_meta_allocator->pKernVaBase, MI_SYS_META_POOL_SIZE);
        MI_SYS_Vma_UnVmap(pst_meta_allocator->pKernVaBase);
    }
    if (pst_meta_allocator->u64MetaPhy)
    {
        MI_SYS_Mma_Free(pst_meta_allocator->u64MetaPhy);
    }
    CamOsTsemUp(&pst_meta_allocator->semlock);

    MI_SYS_Proc_AllocatorRemove((MI_U8 *)"meta");
    CamOsMemRelease(pst_meta_allocator);
    return MI_SUCCESS;
}

void MI_SYS_Meta_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;

    MI_SYS_BUG_ON(307, !pst_allocation);
    MI_SYS_BUG_ON(308, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pst_meta_allocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_Meta_BufAllocation_t, stdBufAllocation);
    pst_meta_allocator  = pst_meta_allocation->pstmetaAllocator;
    MI_SYS_BUG_ON(314, !pst_meta_allocator || pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    mi_sys_meta_allocator_free(pst_meta_allocator, pst_meta_allocation);
}

static void *mi_sys_meta_allocator_map_usr(MI_SYS_Meta_Allocator_t *    pst_meta_allocator,
                                           MI_SYS_Meta_BufAllocation_t *pst_meta_allocation)
{
    int    ret;
    void * user_map_ptr;
    MI_PHY cpu_bus_addr;
    MI_PHY miu_bus_addr;

    MI_SYS_BUG_ON(327, !pst_meta_allocator);
    MI_SYS_BUG_ON(328, !pst_meta_allocation);
    CamOsTsemDown(&pst_meta_allocator->semlock);
    cpu_bus_addr = pst_meta_allocation->cpu_bus_addr;
    ret = MI_SYS_Vma_UserMap(cpu_bus_addr, pst_meta_allocation->length, &user_map_ptr, pst_meta_allocation, 3);
    CamOsTsemUp(&pst_meta_allocator->semlock);
    if (ret)
    {
        DBG_ERR(339, " fail\n");
        return NULL;
    }
    MI_SYS_IMPL_Va2Pa(user_map_ptr, &miu_bus_addr);
    MI_SYS_BUG_ON(344, CamOsMemPhysToMiu(cpu_bus_addr) != miu_bus_addr);
    pst_meta_allocation->user_map_ptr = (unsigned long)user_map_ptr;
    return &pst_meta_allocation->user_map_ptr;
}

static void mi_sys_meta_allocator_unmap_usr(MI_SYS_Meta_Allocator_t *    pst_meta_allocator,
                                            MI_SYS_Meta_BufAllocation_t *pst_meta_allocation)
{
    MI_SYS_BUG_ON(351, !pst_meta_allocator);
    MI_SYS_BUG_ON(352, !pst_meta_allocation);
    MI_SYS_BUG_ON(353, pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
}

void *mi_sys_meta_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(359, !pstAllocation);
    pst_meta_allocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Meta_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(361, !pst_meta_allocation->pstmetaAllocator
                           || pst_meta_allocation->pstmetaAllocator->u32MagicNumber
                                  != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    return mi_sys_meta_allocator_map_usr(pst_meta_allocation->pstmetaAllocator, pst_meta_allocation);
}

void MI_SYS_Meta_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(368, !pstAllocation);
    pst_meta_allocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Meta_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(370, !pst_meta_allocation->pstmetaAllocator
                           || pst_meta_allocation->pstmetaAllocator->u32MagicNumber
                                  != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    mi_sys_meta_allocator_unmap_usr(pst_meta_allocation->pstmetaAllocator, pst_meta_allocation);
}

void *mi_sys_meta_allocation_on_map_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(378, !pstAllocation);
    pst_meta_allocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Meta_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(380, !pst_meta_allocation->pstmetaAllocator
                           || pst_meta_allocation->pstmetaAllocator->u32MagicNumber
                                  != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    return pst_meta_allocation->va_in_kern;
}

void MI_SYS_Meta_AllocationOnUnmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(387, !pstAllocation);
}

mi_sys_Allocator_t *MI_SYS_Buf_GetGlobalMetaAllocator(void)
{
    DBG_INFO(395, "%s:%d \n", __FUNCTION__, 395);
    if (g_metadata_allocator)
    {
        DBG_INFO(399, "%s:%d \n", __FUNCTION__, 399);
        return g_metadata_allocator;
    }
    g_metadata_allocator = mi_sys_meta_allocator_create();
    if (g_metadata_allocator)
    {
        g_metadata_allocator->ops->OnRef(g_metadata_allocator);
    }
    else
    {
        DBG_INFO(410, "%s:%d \n", __FUNCTION__, 410);
        MI_SYS_BUG(411);
    }
    DBG_INFO(414, "%s:%d \n", __FUNCTION__, 414);
    return g_metadata_allocator;
}

void MI_SYS_Buf_DestroyGlobalMetaAllocator(void)
{
    DBG_INFO(420, "%s:%d \n", __FUNCTION__, 420);
    if (!g_metadata_allocator)
    {
        DBG_INFO(424, "g_metadata_allocator is NULL!");
        return;
    }
    g_metadata_allocator->ops->OnUnref(g_metadata_allocator);
    g_metadata_allocator = NULL;
}
