#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_cust_heap_impl.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_debug.h"

#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__ 0x43555354

mi_sys_Allocator_t *mi_sys_cust_allocator_create(const char *cust_heap_name, mi_sys_cust_heap_ops_t *pstCustOps, void *private_data);
static inline void mi_sys_cust_allocator_free_allocation(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation);
MI_SYS_BufferAllocation_t *mi_sys_cust_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                        MI_SYS_BufConf_t *pstBufConfigOrg);
int mi_sys_cust_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32 mi_sys_cust_allocator_on_release(mi_sys_Allocator_t *pstAllocator);
void mi_sys_cust_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation);
static inline void *mi_sys_cust_allocator_map_usr(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation);
static inline void mi_sys_cust_allocator_unmap_usr(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation);
void *mi_sys_cust_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation);
void mi_sys_cust_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation);
static inline void *mi_sys_cust_allocator_vmap_kern(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation);
void *mi_sys_cust_allocation_vmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
void mi_sys_cust_allocation_vunmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
MI_S32 mi_sys_cust_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private);
MI_S32 mi_sys_cust_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private);

MI_S32 generic_allocator_on_ref(mi_sys_Allocator_t *pstAllocator);
MI_S32 generic_allocator_on_unref(mi_sys_Allocator_t *pstAllocator);
void generic_allocation_on_ref(MI_SYS_BufferAllocation_t *pstBufAllocation);
void generic_allocation_on_unref(MI_SYS_BufferAllocation_t *pstBufAllocation);

CamOsMemCache_t mi_sys_cust_allocation_cachep;

buf_allocator_ops_t mi_cust_allocator_ops = {
    .OnRef = generic_allocator_on_ref,
    .OnUnref = generic_allocator_on_unref,
    .OnRelease = mi_sys_cust_allocator_on_release,
    .alloc = mi_sys_cust_allocator_alloc,
    .suit_bufconfig = mi_sys_cust_allocator_suit_bufconfig,
};

buf_allocation_ops_t mi_cust_allocation_ops = {
    .OnRef = generic_allocation_on_ref,
    .OnUnref = generic_allocation_on_unref,
    .OnRelease = mi_sys_cust_allocation_on_release,
    .map_user = mi_sys_cust_allocation_map_user,
    .unmap_user = mi_sys_cust_allocation_unmap_user,
    .vmap_kern = mi_sys_cust_allocation_vmap_kern,
    .vunmap_kern = mi_sys_cust_allocation_vunmap_kern,
};

mi_sys_Allocator_t *mi_sys_cust_allocator_create(const char *cust_heap_name, mi_sys_cust_heap_ops_t *pstCustOps, void *private_data)
{
    mi_sys_cust_allocator_t *pst_cust_allocator;
    int ret;
    mi_sys_AllocatorProcfsOps_t Ops;

    MI_SYS_BUG_ON(91, pstCustOps==NULL);
    MI_SYS_BUG_ON(92, pstCustOps->alloc_cust_dma_sglist==NULL || pstCustOps->free_cust_dma_sglist==NULL);

    pst_cust_allocator = (mi_sys_cust_allocator_t *)CamOsMemAlloc(sizeof(mi_sys_cust_allocator_t));
    if (!pst_cust_allocator)
    {
        DBG_ERR(97, " fail\n");
        return NULL;
    }

    generic_allocator_init(&pst_cust_allocator->stdAllocator, &mi_cust_allocator_ops);
    pst_cust_allocator->u32MagicNumber = __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__;

    memcpy(&pst_cust_allocator->stCustOps, pstCustOps, sizeof(mi_sys_cust_heap_ops_t));
    pst_cust_allocator->pCustPrivateData = private_data;
    if (!pst_cust_allocator->stCustOps.map_user || !pst_cust_allocator->stCustOps.unmap_user)
    {
        pst_cust_allocator->stCustOps.map_user = NULL;
        pst_cust_allocator->stCustOps.unmap_user = NULL;
    }
    if (!pst_cust_allocator->stCustOps.vmap_kern || !pst_cust_allocator->stCustOps.vunmap_kern)
    {
        pst_cust_allocator->stCustOps.vmap_kern = NULL;
        pst_cust_allocator->stCustOps.vunmap_kern = NULL;
    }

    CamOsTsemInit(&pst_cust_allocator->semlock, 1);

    if (cust_heap_name)
    {
        strncpy(pst_cust_allocator->heap_name, cust_heap_name, sizeof(pst_cust_allocator->heap_name));
        pst_cust_allocator->heap_name[sizeof(pst_cust_allocator->heap_name) - 1] = 0;
    }
    else
    {
        pst_cust_allocator->heap_name[0] = 0;
    }

    pst_cust_allocator->stdAllocator.ops->OnRef(&pst_cust_allocator->stdAllocator);

    if (cust_heap_name)
    {
        memset(&Ops, 0, sizeof(Ops));
        Ops.OnDumpAllocatorAttr = mi_sys_cust_allocator_proc_dump_attr;
        Ops.OnAllocatorExecCmd = mi_sys_cust_allocator_proc_exec_cmd;
        ret = mi_sys_allocator_proc_create((MI_U8 *)pst_cust_allocator->heap_name, &Ops, (void *)pst_cust_allocator);
        MI_SYS_BUG_ON(139, ret != MI_SUCCESS);
    }
    else
    {
        DBG_INFO(143, "cust_heap_name is NULL,do nothing about proc fs!\n");
    }

    return &pst_cust_allocator->stdAllocator;
}
EXPORT_SYMBOL(mi_sys_cust_allocator_create);

static inline void mi_sys_cust_allocator_free_allocation(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation)
{
    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(160, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->cust_dmabuf_table, pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        mi_sys_buf_mgr_user_unmap(pst_cust_allocation);
    }

    if (pst_cust_allocation->kern_vmap_ptr)
    {
        if (pst_cust_allocator->stCustOps.vunmap_kern)
        {
            MI_SYS_BUG_ON(170, !pst_cust_allocator->stCustOps.vmap_kern);
            pst_cust_allocator->stCustOps.vunmap_kern(pst_cust_allocation->cust_dmabuf_table, pst_cust_allocator->pCustPrivateData);
        }
        else
        {
            mi_sys_buf_mgr_vunmap_kern(pst_cust_allocation->kern_vmap_ptr);
        }
    }

    if (pst_cust_allocator->stCustOps.on_allocation_PreFree)
        pst_cust_allocator->stCustOps.on_allocation_PreFree(&pst_cust_allocation->stdBufAllocation, pst_cust_allocator->pCustPrivateData);

    CamOsTsemDown(&pst_cust_allocator->semlock);
    pst_cust_allocator->stCustOps.free_cust_dma_sglist(pst_cust_allocation->cust_dmabuf_table, pst_cust_allocator->pCustPrivateData);
    CamOsTsemUp(&pst_cust_allocator->semlock);
    pst_cust_allocator->stdAllocator.ops->OnUnref(&pst_cust_allocator->stdAllocator);
    MI_SYS_FILL_LINE(184, pst_cust_allocation);
    CamOsMemCacheFree(&mi_sys_cust_allocation_cachep, pst_cust_allocation);
}

MI_SYS_BufferAllocation_t *mi_sys_cust_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                        MI_SYS_BufConf_t *pstBufConfigOrg)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;
    mi_sys_cust_allocator_t *pst_cust_allocator;
    long unsigned int size_to_alloc;
    MI_SYS_FrameSpecial_t stFrameDataInfo;
    struct sg_table *sg_table;
    struct scatterlist *sg;
    MI_PHY phyAddr;
    MI_SYS_BufConf_t stBufConfModified;
    MI_SYS_BufConf_t *pstBufConfigToUsed = pstBufConfigOrg;

    MI_SYS_BUG_ON(203, !pstAllocator || pstAllocator->u32MagicNumber!=__MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(204, !pstBufConfigOrg);

    pst_cust_allocator = container_of(pstAllocator, mi_sys_cust_allocator_t, stdAllocator);
    MI_SYS_BUG_ON(206, !pst_cust_allocator);
    MI_SYS_BUG_ON(207, pst_cust_allocator->u32MagicNumber!=__MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    if (pst_cust_allocator->stCustOps.on_alloc_PreModifyBufConf)
    {
        pstBufConfigToUsed = &stBufConfModified;
        pst_cust_allocator->stCustOps.on_alloc_PreModifyBufConf(pstBufConfigOrg, &stBufConfModified,
                                                                pst_cust_allocator->pCustPrivateData);
    }

    size_to_alloc = mi_sys_buf_mgr_get_size(pstBufConfigToUsed, &stFrameDataInfo);
    MI_SYS_BUG_ON(215, 0 == size_to_alloc);

    size_to_alloc = PAGE_ALIGN(size_to_alloc);

    CamOsTsemDown(&pst_cust_allocator->semlock);

    sg_table = pst_cust_allocator->stCustOps.alloc_cust_dma_sglist(&size_to_alloc, pst_cust_allocator->pCustPrivateData, buf_name);

    if (!sg_table)
    {
        CamOsTsemUp(&pst_cust_allocator->semlock);
        DBG_ERR(225, " fail\n");
        return NULL;
    }

    sg = sg_table->sgl;
    pst_cust_allocation = CamOsMemCacheAlloc(&mi_sys_cust_allocation_cachep);
    if (!pst_cust_allocation)
    {
        pst_cust_allocator->stCustOps.free_cust_dma_sglist(sg_table, pst_cust_allocator->pCustPrivateData);

        CamOsTsemUp(&pst_cust_allocator->semlock);
        DBG_ERR(236, " fail\n");
        return NULL;
    }

    CamOsTsemUp(&pst_cust_allocator->semlock);

    pst_cust_allocation->cust_dmabuf_table = sg_table;
    pst_cust_allocation->length = size_to_alloc;
    pst_cust_allocation->pstCustAllocator = pst_cust_allocator;
    pst_cust_allocation->kern_vmap_ptr = NULL;
    generic_allocation_init(&pst_cust_allocation->stdBufAllocation, &mi_cust_allocation_ops);

    if (sg_table->nents == 1)
    {
        struct page *page = sg_page(sg);

        phyAddr = mi_sys_Cpu2Miu_BusAddr(page_to_phys(page));
    }
    else
    {
        phyAddr = ~(MI_PHY)0x1000000;
    }

    mi_sys_buf_mgr_fill_bufinfo(&pst_cust_allocation->stdBufAllocation.stBufInfo, pstBufConfigToUsed, &stFrameDataInfo,
                                phyAddr);

    if (pst_cust_allocator->stCustOps.on_alloc_PostFillBufInfo)
        pst_cust_allocator->stCustOps.on_alloc_PostFillBufInfo(pstBufConfigOrg, pstBufConfigToUsed,
                                                               &pst_cust_allocation->stdBufAllocation,
                                                               pst_cust_allocator->pCustPrivateData);

    pstAllocator->ops->OnRef(pstAllocator);
    return &pst_cust_allocation->stdBufAllocation;
}

int mi_sys_cust_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    mi_sys_cust_allocator_t *pst_cust_allocator;

    MI_SYS_BUG_ON(275, !pstAllocator || pstAllocator->u32MagicNumber!=__MI_SYS_ALLOCATOR_MAGIC_NUM__);

    MI_SYS_BUG_ON(277, !pstBufConfig);

    pst_cust_allocator = container_of(pstAllocator, mi_sys_cust_allocator_t, stdAllocator);

    MI_SYS_BUG_ON(281, pst_cust_allocator->u32MagicNumber!=__MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    return 100;
}

MI_S32 mi_sys_cust_allocator_on_release(mi_sys_Allocator_t *pstAllocator)
{
    mi_sys_cust_allocator_t *pst_cust_allocator;

    MI_SYS_BUG_ON(290, !pstAllocator || pstAllocator->u32MagicNumber!=__MI_SYS_ALLOCATOR_MAGIC_NUM__);

    pst_cust_allocator = container_of(pstAllocator, mi_sys_cust_allocator_t, stdAllocator);

    MI_SYS_BUG_ON(294, pst_cust_allocator->u32MagicNumber!=__MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(295, CamOsAtomicRead(&pst_cust_allocator->stdAllocator.ref_cnt));

    CamOsTsemDown(&pst_cust_allocator->semlock);

    if (pst_cust_allocator->heap_name[0])
    {
        mi_sys_allocator_proc_remove_allocator((MI_U8 *)pst_cust_allocator->heap_name);
    }

    if (pst_cust_allocator->stCustOps.on_destroy_cust_heap)
    {
        pst_cust_allocator->stCustOps.on_destroy_cust_heap(pst_cust_allocator->pCustPrivateData);
    }

    CamOsTsemUp(&pst_cust_allocator->semlock);

    CamOsTsemDeinit(&pst_cust_allocator->semlock);
    MI_SYS_FILL_LINE(309, pst_cust_allocator);
    CamOsMemRelease(pst_cust_allocator);

    return MI_SUCCESS;
}

void mi_sys_cust_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;
    mi_sys_cust_allocator_t *pst_cust_allocator;

    MI_SYS_BUG_ON(318, !pst_allocation);
    MI_SYS_BUG_ON(319, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pst_cust_allocation = container_of(pst_allocation, mi_sys_cust_buf_allocation_t, stdBufAllocation);

    pst_cust_allocator = pst_cust_allocation->pstCustAllocator;

    MI_SYS_BUG_ON(325, !pst_cust_allocator || pst_cust_allocator->u32MagicNumber!=__MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    mi_sys_cust_allocator_free_allocation(pst_cust_allocator, pst_cust_allocation);
}

static inline void *mi_sys_cust_allocator_map_usr(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation)
{
    int ret;
    void *user_map_ptr;

    MI_SYS_BUG_ON(335, !pst_cust_allocation);

    if (pst_cust_allocator->stCustOps.map_user)
    {
        MI_SYS_BUG_ON(340, !pst_cust_allocator->stCustOps.unmap_user);
        return pst_cust_allocator->stCustOps.map_user(pst_cust_allocation->cust_dmabuf_table, pst_cust_allocator->pCustPrivateData);
    }

    ret = mi_sys_buf_mgr_user_map(pst_cust_allocation->cust_dmabuf_table, &user_map_ptr, pst_cust_allocation, 3);

    if (ret)
    {
        DBG_WRN(347, "fail,error\n");
        return NULL;
    }
    return user_map_ptr;
}

static inline void mi_sys_cust_allocator_unmap_usr(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation)
{
    MI_SYS_BUG_ON(355, !pst_cust_allocation);

    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(359, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->cust_dmabuf_table, pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        mi_sys_buf_mgr_user_unmap(pst_cust_allocation);
    }
}

void *mi_sys_cust_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;

    MI_SYS_BUG_ON(369, !pstAllocation);
    pst_cust_allocation = container_of(pstAllocation, mi_sys_cust_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(371, !pst_cust_allocation->pstCustAllocator ||pst_cust_allocation->pstCustAllocator->u32MagicNumber !=__MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_cust_allocator_map_usr(pst_cust_allocation->pstCustAllocator, pst_cust_allocation);
}

void mi_sys_cust_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;

    MI_SYS_BUG_ON(377, !pstAllocation);
    pst_cust_allocation = container_of(pstAllocation, mi_sys_cust_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(379, !pst_cust_allocation->pstCustAllocator ||pst_cust_allocation->pstCustAllocator->u32MagicNumber !=__MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    mi_sys_cust_allocator_unmap_usr(pst_cust_allocation->pstCustAllocator, pst_cust_allocation);
}

static inline void *mi_sys_cust_allocator_vmap_kern(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation)
{
    void *kern_vmap_ptr;

    MI_SYS_BUG_ON(388, !pst_cust_allocation);
    if (pst_cust_allocation->kern_vmap_ptr)
        return pst_cust_allocation->kern_vmap_ptr;

    if (pst_cust_allocator->stCustOps.vmap_kern)
    {
        MI_SYS_BUG_ON(393, !pst_cust_allocator->stCustOps.vunmap_kern);
        kern_vmap_ptr = pst_cust_allocator->stCustOps.vmap_kern(pst_cust_allocation->cust_dmabuf_table,
                                                                                     pst_cust_allocator->pCustPrivateData);
        pst_cust_allocation->kern_vmap_ptr = kern_vmap_ptr;
    }
    else
    {
        mi_sys_buf_mgr_vmap_kern(pst_cust_allocation->cust_dmabuf_table, &kern_vmap_ptr, 1);

        pst_cust_allocation->kern_vmap_ptr = kern_vmap_ptr;

        MI_SYS_BUG_ON(402, !kern_vmap_ptr);
    }

    return kern_vmap_ptr;
}

void *mi_sys_cust_allocation_vmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;

    MI_SYS_BUG_ON(410, !pstAllocation);
    pst_cust_allocation = container_of(pstAllocation, mi_sys_cust_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(412, !pst_cust_allocation->pstCustAllocator ||pst_cust_allocation->pstCustAllocator->u32MagicNumber !=__MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_cust_allocator_vmap_kern(pst_cust_allocation->pstCustAllocator, pst_cust_allocation);
}

void mi_sys_cust_allocation_vunmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(417, !pstAllocation);
    MI_SYS_BUG_ON(418, pstAllocation->ops.vunmap_kern != mi_cust_allocation_ops.vunmap_kern);
}

MI_S32 mi_sys_cust_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_S32 s32Ret;
    mi_sys_cust_allocator_t *pst_sysmem_allocator = (mi_sys_cust_allocator_t *)private;

    MI_SYS_BUG_ON(429, !pst_sysmem_allocator);
    MI_SYS_BUG_ON(430, !pst_sysmem_allocator->stCustOps.procfs_dump_attr);
    MI_SYS_BUG_ON(431, !pst_sysmem_allocator->pCustPrivateData);

    CamOsTsemDown(&pst_sysmem_allocator->semlock);

    s32Ret = pst_sysmem_allocator->stCustOps.procfs_dump_attr(handle, pst_sysmem_allocator);
    CamOsTsemUp(&pst_sysmem_allocator->semlock);

    return s32Ret;
}

MI_S32 mi_sys_cust_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    MI_S32 s32Ret;
    mi_sys_cust_allocator_t *pst_sysmem_allocator = (mi_sys_cust_allocator_t *)private;

    MI_SYS_BUG_ON(447, !pst_sysmem_allocator);
    MI_SYS_BUG_ON(448, !pst_sysmem_allocator->stCustOps.procfs_dump_attr);
    MI_SYS_BUG_ON(449, !pst_sysmem_allocator->pCustPrivateData);
    MI_SYS_BUG_ON(450, !cmd_info);

    CamOsTsemDown(&pst_sysmem_allocator->semlock);

    s32Ret = pst_sysmem_allocator->stCustOps.procfs_exec_cmd(handle, cmd_info, pst_sysmem_allocator);
    CamOsTsemUp(&pst_sysmem_allocator->semlock);

    return s32Ret;
}
