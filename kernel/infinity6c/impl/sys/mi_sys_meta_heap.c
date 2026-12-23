#include <linux/kernel.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_meta_heap.h"
#include "mi_sys_vma.h"
#include "mi_sys_mma.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_common.h"

#define __MI_SYS_META_ALLOCATOR_MAGIC_NUM__ 0x4d455441
#define MI_SYS_META_DATA_SIZE_MAX           64
#define MI_SYS_META_POOL_SIZE               2048

MI_S32        MI_SYS_Meta_AllocatorOnRelease(struct mi_sys_Allocator_s *pstAllocator);
inline int    MI_SYS_Meta_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
inline void   MI_SYS_Meta_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
inline void * mi_sys_meta_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation);
inline void   MI_SYS_Meta_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation);
inline void * mi_sys_meta_allocation_on_map_kern(MI_SYS_BufferAllocation_t *pstAllocation);
inline void   MI_SYS_Meta_AllocationOnUnmapKern(MI_SYS_BufferAllocation_t *pstAllocation);
inline mi_sys_Allocator_t *MI_SYS_Buf_GetGlobalMetaAllocator(void);
MI_SYS_BufferAllocation_t *mi_sys_meta_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                       MI_SYS_BufConf_t *pstBufConfig,
                                                       MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                       MI_SYS_AllocInfo_t *pstAllocInfo);

CamOsMemCache_t g_miSysMetaAllocationCachep;

static mi_sys_Allocator_t *g_metadata_allocator = NULL;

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

MI_S32 MI_SYS_Meta_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;
    mi_sys_Allocator_t *         pstAllocator;
    struct CamOsListHead_t *     pos;
    struct CamOsListHead_t *     pos_2;
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;
    unsigned int                 total_free_allocation = 0;

    handle.OnPrintOut(handle, "===================  start meta_info  ================================\n");

    pstAllocator       = MI_SYS_Buf_GetGlobalMetaAllocator();
    pst_meta_allocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Meta_Allocator_t, stdAllocator);

    CamOsTsemDown(&pst_meta_allocator->semlock);
    CAM_OS_LIST_FOR_EACH(pos_2, &pst_meta_allocator->list_of_free_allocations)
    {
        pst_meta_allocation = CAM_OS_CONTAINER_OF(pos_2, MI_SYS_Meta_BufAllocation_t, list_in_free_list);
        MI_SYS_BUG_ON(71, !pst_meta_allocation);
        total_free_allocation++;
    }
    handle.OnPrintOut(handle, "basic info:\n");
    handle.OnPrintOut(handle,
                      "each meta data size:%d    total_count_with_metadatasize  %d    "
                      "total_free_count_with_metadatasize:%u\n",
                      MI_SYS_META_DATA_SIZE_MAX, MI_SYS_META_POOL_SIZE / MI_SYS_META_DATA_SIZE_MAX,
                      total_free_allocation);
    CamOsTsemUp(&pst_meta_allocator->semlock);

    handle.OnPrintOut(handle, "meta info :\n");
    handle.OnPrintOut(handle, "ref_cnt=%d  \n", CamOsAtomicRead(&pstAllocator->ref_cnt));

    CamOsTsemDown(&pst_meta_allocator->semlock);
    handle.OnPrintOut(handle, "each allocation info:\n");
    handle.OnPrintOut(handle, "offset_in_pool   length    phy_addr       va_in_kern        real_used_flag\n");
    CAM_OS_LIST_FOR_EACH(pos, &pst_meta_allocator->list_of_all_allocations)
    {
        pst_meta_allocation = CAM_OS_CONTAINER_OF(pos, MI_SYS_Meta_BufAllocation_t, list_in_all_list);
        handle.OnPrintOut(handle, "0x%lx        0x%lx         0x%llx      %px             ",
                          pst_meta_allocation->offset_in_pool, pst_meta_allocation->length,
                          pst_meta_allocation->cpu_bus_addr, pst_meta_allocation->va_in_kern);
        if (CAM_OS_LIST_EMPTY(&pst_meta_allocation->list_in_free_list))
        {
            handle.OnPrintOut(handle, "1\n");
        }
        else
        {
            handle.OnPrintOut(handle, "0\n");
        }
    }
    CamOsTsemUp(&pst_meta_allocator->semlock);

    handle.OnPrintOut(handle, "===================  end meta_info  ================================\n");
    return MI_SUCCESS;
}

mi_sys_Allocator_t *mi_sys_meta_allocator_create(void)
{
    int                          ret;
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;
    unsigned long                offset_in_pool;
    MI_PHY                       u64MiuAddr = 0;
    void *                       pVirAddr;
    mi_sys_AllocatorProcfsOps_t  Ops;

    pst_meta_allocator = (MI_SYS_Meta_Allocator_t *)CamOsMemAlloc(sizeof(MI_SYS_Meta_Allocator_t));
    if (!pst_meta_allocator)
    {
        DBG_ERR(125, " fail\n");
        return NULL;
    }

    generic_allocator_init(&pst_meta_allocator->stdAllocator, &meta_allocator_ops);
    pst_meta_allocator->u32MagicNumber = __MI_SYS_META_ALLOCATOR_MAGIC_NUM__;
    CAM_OS_INIT_LIST_HEAD(&pst_meta_allocator->list_of_free_allocations);
    CAM_OS_INIT_LIST_HEAD(&pst_meta_allocator->list_of_all_allocations);
    CamOsTsemInit(&pst_meta_allocator->semlock, 1);

    MI_SYS_Mma_Alloc(NULL, (MI_U8 *)"metaData", MI_SYS_META_POOL_SIZE, &u64MiuAddr);
    if (!u64MiuAddr)
    {
        DBG_ERR(141, "mma alloc fail\n");
        goto failed_n_free;
    }

    pVirAddr = MI_SYS_Vma_Vmap(u64MiuAddr, MI_SYS_META_POOL_SIZE, TRUE);
    if (!pVirAddr)
    {
        DBG_ERR(149, "Vmap fail\n");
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
            DBG_ERR(162, " fail\n");
            MI_SYS_Vma_FlushInvCache(pVirAddr, MI_SYS_META_POOL_SIZE);
            MI_SYS_Vma_UnVmap(pVirAddr);
            goto failed_n_free;
        }
        pst_meta_allocation->length       = MI_SYS_META_DATA_SIZE_MAX;
        pst_meta_allocation->cpu_bus_addr = MI_SYS_IMPL_Miu2CpuBusAddr(pst_meta_allocator->u64MetaPhy) + offset_in_pool;
        pst_meta_allocation->pstmetaAllocator = pst_meta_allocator;
        pst_meta_allocation->offset_in_pool   = offset_in_pool;
        pst_meta_allocation->va_in_kern       = pVirAddr + offset_in_pool;
        CAM_OS_LIST_ADD_TAIL(&pst_meta_allocation->list_in_all_list, &pst_meta_allocator->list_of_all_allocations);
        CAM_OS_LIST_ADD_TAIL(&pst_meta_allocation->list_in_free_list, &pst_meta_allocator->list_of_free_allocations);
    }

    Ops.OnDumpAllocatorAttr = MI_SYS_Meta_AllocatorProcDumpAttr;
    ret                     = mi_sys_allocator_proc_create((MI_U8 *)"meta", &Ops, pst_meta_allocator);
    MI_SYS_BUG_ON(180, ret != MI_SUCCESS);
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
    DBG_ERR(207, " fail\n");
    return NULL;
}

static inline void mi_sys_meta_allocator_free(MI_SYS_Meta_Allocator_t *    pst_meta_allocator,
                                              MI_SYS_Meta_BufAllocation_t *pst_meta_allocation)
{
    MI_SYS_BUG_ON(216, !pst_meta_allocation);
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
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation = NULL;
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;
    MI_PHY                       PhyAddr;

    MI_SYS_BUG_ON(240, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(241, !pstBufConfig);

    pst_meta_allocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Meta_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(244, pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType != E_MI_SYS_BUFDATA_META)
    {
        DBG_ERR(248, " fail\n");
        return NULL;
    }
    if (pstBufConfig->stMetaCfg.u32Size > MI_SYS_META_DATA_SIZE_MAX)
    {
        DBG_ERR(254, "u32Size=(%u) fail\n", pstBufConfig->stMetaCfg.u32Size);
        return NULL;
    }

    CamOsTsemDown(&pst_meta_allocator->semlock);
    if (!CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_free_allocations))
    {
        pst_meta_allocation = CAM_OS_CONTAINER_OF(pst_meta_allocator->list_of_free_allocations.pNext,
                                                  MI_SYS_Meta_BufAllocation_t, list_in_free_list);
        CAM_OS_LIST_DEL_INIT(&pst_meta_allocation->list_in_free_list);
    }
    CamOsTsemUp(&pst_meta_allocator->semlock);

    if (!pst_meta_allocation)
    {
        DBG_ERR(275, " fail\n");
        return NULL;
    }

    generic_allocation_init(&pst_meta_allocation->stdBufAllocation, &meta_allocation_ops);
    PhyAddr = mi_sys_Cpu2Miu_BusAddr(pst_meta_allocation->cpu_bus_addr);
    MI_SYS_Buf_MgrFillBufinfo(&pst_meta_allocation->stdBufAllocation.stBufInfo, pstBufConfig, NULL, &PhyAddr, 1);
    MI_SYS_BUG_ON(284, CamOsAtomicRead(&pst_meta_allocation->stdBufAllocation.ref_cnt) != 0);

    pstAllocator->ops->OnRef(pstAllocator);
    return &pst_meta_allocation->stdBufAllocation;
}

inline int MI_SYS_Meta_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_Meta_Allocator_t *pst_meta_allocator;

    MI_SYS_BUG_ON(295, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(296, !pstBufConfig);

    pst_meta_allocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Meta_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(300, pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META && pstBufConfig->stMetaCfg.u32Size <= MI_SYS_META_DATA_SIZE_MAX)
    {
        return 10000;
    }
    return INT_MIN;
}

MI_S32 MI_SYS_Meta_AllocatorOnRelease(struct mi_sys_Allocator_s *pstAllocator)
{
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(316, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pst_meta_allocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Meta_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(318, !pst_meta_allocator || pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    CamOsTsemDown(&pst_meta_allocator->semlock);
    MI_SYS_BUG_ON(322, CamOsAtomicRead(&pst_meta_allocator->stdAllocator.ref_cnt));

    while (!CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_all_allocations))
    {
        pst_meta_allocation = CAM_OS_CONTAINER_OF(pst_meta_allocator->list_of_all_allocations.pNext,
                                                  MI_SYS_Meta_BufAllocation_t, list_in_all_list);
        MI_SYS_BUG_ON(329, CAM_OS_LIST_EMPTY(&pst_meta_allocation->list_in_free_list));
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_all_list);
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_free_list);
        MI_SYS_FILL_LINE_NUM(334, pst_meta_allocation, sizeof(MI_SYS_Meta_BufAllocation_t));
        CamOsMemCacheFree(&g_miSysMetaAllocationCachep, pst_meta_allocation);
    }
    MI_SYS_BUG_ON(337, !CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_free_allocations));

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

    MI_SYS_FILL_LINE_NUM(351, pst_meta_allocator, sizeof(MI_SYS_Meta_Allocator_t));
    mi_sys_allocator_proc_remove_allocator((MI_U8 *)"meta");
    CamOsMemRelease(pst_meta_allocator);
    return MI_SUCCESS;
}

inline void MI_SYS_Meta_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;
    MI_SYS_Meta_Allocator_t *    pst_meta_allocator;

    MI_SYS_BUG_ON(365, !pst_allocation);
    MI_SYS_BUG_ON(366, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pst_meta_allocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_Meta_BufAllocation_t, stdBufAllocation);
    pst_meta_allocator  = pst_meta_allocation->pstmetaAllocator;
    MI_SYS_BUG_ON(372, !pst_meta_allocator || pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    mi_sys_meta_allocator_free(pst_meta_allocator, pst_meta_allocation);
}

static inline void *mi_sys_meta_allocator_map_usr(MI_SYS_Meta_Allocator_t *    pst_meta_allocator,
                                                  MI_SYS_Meta_BufAllocation_t *pst_meta_allocation)
{
    int    ret;
    void * user_map_ptr;
    MI_PHY cpu_bus_addr;
    MI_PHY miu_bus_addr;
    int    len;

    MI_SYS_BUG_ON(386, !pst_meta_allocation);
    CamOsTsemDown(&pst_meta_allocator->semlock);
    cpu_bus_addr = pst_meta_allocation->cpu_bus_addr;
    len          = pst_meta_allocation->length;
    ret          = MI_SYS_Vma_UserMap(cpu_bus_addr, len, &user_map_ptr, pst_meta_allocation, 3);
    CamOsTsemUp(&pst_meta_allocator->semlock);
    if (ret)
    {
        DBG_ERR(397, " fail\n");
        return NULL;
    }
    MI_SYS_IMPL_Va2Pa(user_map_ptr, &miu_bus_addr);
    MI_SYS_BUG_ON(402, mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr) != miu_bus_addr);
    return user_map_ptr;
}

static inline void mi_sys_meta_allocator_unmap_usr(MI_SYS_Meta_Allocator_t *    pst_meta_allocator,
                                                   MI_SYS_Meta_BufAllocation_t *pst_meta_allocation)
{
    MI_SYS_BUG_ON(409, !pst_meta_allocation);
}

inline void *mi_sys_meta_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(416, !pstAllocation);
    pst_meta_allocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Meta_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(418, !pst_meta_allocation->pstmetaAllocator
                           || pst_meta_allocation->pstmetaAllocator->u32MagicNumber
                                  != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    return mi_sys_meta_allocator_map_usr(pst_meta_allocation->pstmetaAllocator, pst_meta_allocation);
}

inline void MI_SYS_Meta_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(425, !pstAllocation);
    pst_meta_allocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Meta_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(427, !pst_meta_allocation->pstmetaAllocator
                           || pst_meta_allocation->pstmetaAllocator->u32MagicNumber
                                  != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    mi_sys_meta_allocator_unmap_usr(pst_meta_allocation->pstmetaAllocator, pst_meta_allocation);
}

inline void *mi_sys_meta_allocation_on_map_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Meta_BufAllocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(435, !pstAllocation);
    pst_meta_allocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Meta_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(437, !pst_meta_allocation->pstmetaAllocator
                           || pst_meta_allocation->pstmetaAllocator->u32MagicNumber
                                  != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);
    return pst_meta_allocation->va_in_kern;
}

inline void MI_SYS_Meta_AllocationOnUnmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(444, !pstAllocation);
}

inline mi_sys_Allocator_t *MI_SYS_Buf_GetGlobalMetaAllocator(void)
{
    if (g_metadata_allocator)
    {
        return g_metadata_allocator;
    }
    g_metadata_allocator = mi_sys_meta_allocator_create();
    if (!g_metadata_allocator)
    {
        MI_SYS_BUG(468);
    }
    g_metadata_allocator->ops->OnRef(g_metadata_allocator);
    return g_metadata_allocator;
}

void MI_SYS_Buf_DestroyGlobalMetaAllocator(void)
{
    if (!g_metadata_allocator)
    {
        DBG_ERR(481, "g_metadata_allocator is NULL!");
        return;
    }
    g_metadata_allocator->ops->OnUnref(g_metadata_allocator);
    g_metadata_allocator = NULL;
}
