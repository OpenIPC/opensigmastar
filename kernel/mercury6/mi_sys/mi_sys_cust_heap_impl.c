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
MI_SYS_BufferAllocation_t *mi_sys_cust_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfigOrg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
inline int mi_sys_cust_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32 mi_sys_cust_allocator_on_release(mi_sys_Allocator_t *pstAllocator);
void mi_sys_cust_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation);
static inline void *mi_sys_cust_allocator_map_usr(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation);
static inline void mi_sys_cust_allocator_unmap_usr(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation);
void *mi_sys_cust_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation);
void mi_sys_cust_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation);
static inline void *mi_sys_cust_allocator_vmap_kern(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation);
void *mi_sys_cust_allocation_vmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
inline void mi_sys_cust_allocation_vunmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
MI_S32 mi_sys_cust_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private);
MI_S32 mi_sys_cust_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private);

MI_S32 generic_allocator_on_ref(mi_sys_Allocator_t *pstAllocator);
MI_S32 generic_allocator_on_unref(mi_sys_Allocator_t *pstAllocator);
void generic_allocation_on_ref(MI_SYS_BufferAllocation_t *pstBufAllocation);
void generic_allocation_on_unref(MI_SYS_BufferAllocation_t *pstBufAllocation);

CamOsMemCache_t g_miSysCustAllocationCachep;

buf_allocator_ops_t g_miCustAllocatorOps = {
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
    mi_sys_cust_allocator_t *pstCustAllocator;
    int ret;
    mi_sys_AllocatorProcfsOps_t ops;

    MI_SYS_BUG_ON(69, pstCustOps == NULL);
    MI_SYS_BUG_ON(70, pstCustOps->alloc_cust_dma == NULL || pstCustOps->free_cust_dma == NULL);

    pstCustAllocator = (mi_sys_cust_allocator_t *)CamOsMemAlloc(sizeof(mi_sys_cust_allocator_t));
    if (!pstCustAllocator)
    {
        DBG_ERR(75, " fail\n");
        return NULL;
    }

    generic_allocator_init(&pstCustAllocator->stdAllocator, &g_miCustAllocatorOps);
    pstCustAllocator->u32MagicNumber = __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__;

    pstCustAllocator->stCustOps = *pstCustOps;
    pstCustAllocator->pCustPrivateData = private_data;
    if (!pstCustAllocator->stCustOps.map_user || !pstCustAllocator->stCustOps.unmap_user)
    {
        pstCustAllocator->stCustOps.map_user = NULL;
        pstCustAllocator->stCustOps.unmap_user = NULL;
    }
    if (!pstCustAllocator->stCustOps.vmap_kern || !pstCustAllocator->stCustOps.vunmap_kern)
    {
        pstCustAllocator->stCustOps.vmap_kern = NULL;
        pstCustAllocator->stCustOps.vunmap_kern = NULL;
    }

    CamOsTsemInit(&pstCustAllocator->semlock, 1);

    if (cust_heap_name)
    {
        strncpy(pstCustAllocator->heap_name, cust_heap_name, sizeof(pstCustAllocator->heap_name));
        pstCustAllocator->heap_name[sizeof(pstCustAllocator->heap_name) - 1] = 0;
    }
    else
    {
        pstCustAllocator->heap_name[0] = 0;
    }

    pstCustAllocator->stdAllocator.ops->OnRef(&pstCustAllocator->stdAllocator);

    if (cust_heap_name)
    {
        ops.OnDumpAllocatorAttr = mi_sys_cust_allocator_proc_dump_attr;
        ops.OnAllocatorExecCmd = mi_sys_cust_allocator_proc_exec_cmd;
        ret = mi_sys_allocator_proc_create((MI_U8 *)pstCustAllocator->heap_name, &ops, (void *)pstCustAllocator);
        MI_SYS_BUG_ON(117, ret != MI_SUCCESS);
    }
    else
    {
        DBG_INFO(121, "cust_heap_name is NULL,do nothing about proc fs!\n");
    }

    return &pstCustAllocator->stdAllocator;
}

static inline void mi_sys_cust_allocator_free_allocation(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation)
{
    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(137, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->cpu_bus_addr, pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        mi_sys_buf_mgr_user_unmap(pst_cust_allocation, FALSE);
    }

    if (pst_cust_allocation->kern_vmap_ptr)
    {
        if (pst_cust_allocator->stCustOps.vunmap_kern)
        {
            MI_SYS_BUG_ON(150, !pst_cust_allocator->stCustOps.vmap_kern);
            pst_cust_allocator->stCustOps.vunmap_kern(pst_cust_allocation->cpu_bus_addr, pst_cust_allocator->pCustPrivateData);
        }
        else
        {
            mi_sys_buf_mgr_vunmap_kern(pst_cust_allocation->kern_vmap_ptr);
        }
    }

    if (pst_cust_allocator->stCustOps.on_allocation_PreFree)
        pst_cust_allocator->stCustOps.on_allocation_PreFree(&pst_cust_allocation->stdBufAllocation, pst_cust_allocator->pCustPrivateData);

    CamOsTsemDown(&pst_cust_allocator->semlock);
    pst_cust_allocator->stCustOps.free_cust_dma(pst_cust_allocation->cpu_bus_addr, pst_cust_allocator->pCustPrivateData);
    CamOsTsemUp(&pst_cust_allocator->semlock);
    pst_cust_allocator->stdAllocator.ops->OnUnref(&pst_cust_allocator->stdAllocator);
    MI_SYS_POISON(169, pst_cust_allocation);
    CamOsMemCacheFree(&g_miSysCustAllocationCachep, pst_cust_allocation);
}

MI_SYS_BufferAllocation_t *mi_sys_cust_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfigOrg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;
    mi_sys_cust_allocator_t *pst_cust_allocator;
    long unsigned int sizeToAlloc;
    MI_PHY cpuBusAddr;
    MI_PHY phyAddr;
    MI_SYS_FrameSpecial_t stFrameDataInfo;
    MI_SYS_BufConf_t stBufConfModified;
    MI_SYS_BufConf_t *pstBufConfigToUsed = pstBufConfigOrg;

    MI_SYS_BUG_ON(186, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(187, !pstBufConfigOrg);
    MI_SYS_BUG_ON(188, !pstBufExtraConf);

    pst_cust_allocator = container_of(pstAllocator, mi_sys_cust_allocator_t, stdAllocator);
    MI_SYS_BUG_ON(190, !pst_cust_allocator);
    MI_SYS_BUG_ON(191, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    if (pst_cust_allocator->stCustOps.on_alloc_PreModifyBufConf)
    {
        pstBufConfigToUsed = &stBufConfModified;
        pst_cust_allocator->stCustOps.on_alloc_PreModifyBufConf(pstBufConfigOrg, &stBufConfModified, pstBufExtraConf,
                                                                pst_cust_allocator->pCustPrivateData);
    }

    sizeToAlloc = mi_sys_buf_mgr_get_size(pstBufConfigToUsed, pstBufExtraConf, &stFrameDataInfo);
    MI_SYS_BUG_ON(200, 0 == sizeToAlloc);

    sizeToAlloc = PAGE_ALIGN(sizeToAlloc);

    CamOsTsemDown(&pst_cust_allocator->semlock);

    cpuBusAddr = pst_cust_allocator->stCustOps.alloc_cust_dma(&sizeToAlloc, pst_cust_allocator->pCustPrivateData, buf_name);

    if (cpuBusAddr == 0)
    {
        CamOsTsemUp(&pst_cust_allocator->semlock);
        DBG_ERR(211, " fail\n");
        return NULL;
    }

    pst_cust_allocation = CamOsMemCacheAlloc(&g_miSysCustAllocationCachep);
    if (!pst_cust_allocation)
    {
        pst_cust_allocator->stCustOps.free_cust_dma(cpuBusAddr, pst_cust_allocator->pCustPrivateData);

        CamOsTsemUp(&pst_cust_allocator->semlock);
        DBG_ERR(221, " fail\n");
        return NULL;
    }

    CamOsTsemUp(&pst_cust_allocator->semlock);

    pst_cust_allocation->cpu_bus_addr = cpuBusAddr;
    pst_cust_allocation->length = sizeToAlloc;
    pst_cust_allocation->pstCustAllocator = pst_cust_allocator;
    pst_cust_allocation->kern_vmap_ptr = NULL;
    generic_allocation_init(&pst_cust_allocation->stdBufAllocation, &mi_cust_allocation_ops);

    phyAddr = mi_sys_Cpu2Miu_BusAddr(cpuBusAddr);
    mi_sys_buf_mgr_fill_bufinfo(&pst_cust_allocation->stdBufAllocation.stBufInfo, pstBufConfigToUsed, &stFrameDataInfo,
                                &phyAddr, 1);

    if (pst_cust_allocator->stCustOps.on_alloc_PostFillBufInfo)
        pst_cust_allocator->stCustOps.on_alloc_PostFillBufInfo(pstBufConfigOrg, pstBufConfigToUsed, pstBufExtraConf,
                                                               &pst_cust_allocation->stdBufAllocation,
                                                               pst_cust_allocator->pCustPrivateData);

    pstAllocator->ops->OnRef(pstAllocator);
    return &pst_cust_allocation->stdBufAllocation;
}

inline int mi_sys_cust_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    mi_sys_cust_allocator_t *pst_cust_allocator;

    MI_SYS_BUG_ON(251, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

    MI_SYS_BUG_ON(253, !pstBufConfig);

    pst_cust_allocator = container_of(pstAllocator, mi_sys_cust_allocator_t, stdAllocator);

    MI_SYS_BUG_ON(257, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    return 100;
}

MI_S32 mi_sys_cust_allocator_on_release(mi_sys_Allocator_t *pstAllocator)
{
    mi_sys_cust_allocator_t *pst_cust_allocator;

    MI_SYS_BUG_ON(265, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

    pst_cust_allocator = container_of(pstAllocator, mi_sys_cust_allocator_t, stdAllocator);

    MI_SYS_BUG_ON(269, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(270, CamOsAtomicRead(&pst_cust_allocator->stdAllocator.ref_cnt));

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
    MI_SYS_POISON(287, pst_cust_allocator);
    CamOsMemRelease(pst_cust_allocator);

    return MI_SUCCESS;
}

void mi_sys_cust_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation)
{
    mi_sys_cust_buf_allocation_t *pstCustAllocation;
    mi_sys_cust_allocator_t *pst_cust_allocator;

    MI_SYS_BUG_ON(296, !pst_allocation);
    MI_SYS_BUG_ON(297, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pstCustAllocation = container_of(pst_allocation, mi_sys_cust_buf_allocation_t, stdBufAllocation);

    pst_cust_allocator = pstCustAllocation->pstCustAllocator;

    MI_SYS_BUG_ON(303, !pst_cust_allocator || pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    mi_sys_cust_allocator_free_allocation(pst_cust_allocator, pstCustAllocation);
}

static inline void *mi_sys_cust_allocator_map_usr(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation)
{
    int ret;
    void *userMapPtr;
    MI_PHY cpuBusAddr;
    int len;

    MI_SYS_BUG_ON(316, !pst_cust_allocation);

    if (pst_cust_allocator->stCustOps.map_user)
    {
        MI_SYS_BUG_ON(321, !pst_cust_allocator->stCustOps.unmap_user);
        return pst_cust_allocator->stCustOps.map_user(pst_cust_allocation->cpu_bus_addr, pst_cust_allocator->pCustPrivateData);
    }

    cpuBusAddr = pst_cust_allocation->cpu_bus_addr;
    len = pst_cust_allocation->length;

    ret = mi_sys_buf_mgr_user_map(cpuBusAddr, len, &userMapPtr, pst_cust_allocation, 3);

    if (ret)
    {
        DBG_WRN(332, "fail,error\n");
        return NULL;
    }
    return userMapPtr;
}

static inline void mi_sys_cust_allocator_unmap_usr(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation)
{
    MI_SYS_BUG_ON(341, !pst_cust_allocation);

    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(345, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->cpu_bus_addr, pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        mi_sys_buf_mgr_user_unmap(pst_cust_allocation, FALSE);
    }
}

void *mi_sys_cust_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;

    MI_SYS_BUG_ON(356, !pstAllocation);
    pst_cust_allocation = container_of(pstAllocation, mi_sys_cust_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(358, !pst_cust_allocation->pstCustAllocator || pst_cust_allocation->pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_cust_allocator_map_usr(pst_cust_allocation->pstCustAllocator, pst_cust_allocation);
}

void mi_sys_cust_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;

    MI_SYS_BUG_ON(365, !pstAllocation);
    pst_cust_allocation = container_of(pstAllocation, mi_sys_cust_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(367, !pst_cust_allocation->pstCustAllocator || pst_cust_allocation->pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    mi_sys_cust_allocator_unmap_usr(pst_cust_allocation->pstCustAllocator, pst_cust_allocation);
}

static inline void *mi_sys_cust_allocator_vmap_kern(mi_sys_cust_allocator_t *pst_cust_allocator, mi_sys_cust_buf_allocation_t *pst_cust_allocation)
{
    void *kern_vmap_ptr;
    MI_PHY cpuBusAddr;
    int len;

    MI_SYS_BUG_ON(380, !pst_cust_allocation);
    if (pst_cust_allocation->kern_vmap_ptr)
        return pst_cust_allocation->kern_vmap_ptr;

    if (pst_cust_allocator->stCustOps.vmap_kern)
    {
        MI_SYS_BUG_ON(387, !pst_cust_allocator->stCustOps.vunmap_kern);
        pst_cust_allocation->kern_vmap_ptr = pst_cust_allocator->stCustOps.vmap_kern(pst_cust_allocation->cpu_bus_addr,
                                                                                     pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        cpuBusAddr = pst_cust_allocation->cpu_bus_addr;
        len = pst_cust_allocation->length;

        mi_sys_buf_mgr_vmap_kern(cpuBusAddr, len, &kern_vmap_ptr, 1);

        pst_cust_allocation->kern_vmap_ptr = kern_vmap_ptr;

        MI_SYS_BUG_ON(399, !kern_vmap_ptr);
    }

    return pst_cust_allocation->kern_vmap_ptr;
}

void *mi_sys_cust_allocation_vmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_cust_buf_allocation_t *pst_cust_allocation;

    MI_SYS_BUG_ON(407, !pstAllocation);
    pst_cust_allocation = container_of(pstAllocation, mi_sys_cust_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(409, !pst_cust_allocation->pstCustAllocator || pst_cust_allocation->pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_cust_allocator_vmap_kern(pst_cust_allocation->pstCustAllocator, pst_cust_allocation);
}

inline void mi_sys_cust_allocation_vunmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(415, !pstAllocation);
    MI_SYS_BUG_ON(416, pstAllocation->ops.vunmap_kern != mi_cust_allocation_ops.vunmap_kern);
}

MI_S32 mi_sys_cust_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_S32 s32Ret;
    mi_sys_cust_allocator_t *pst_sysmem_allocator = (mi_sys_cust_allocator_t *)private;

    MI_SYS_BUG_ON(427, !pst_sysmem_allocator);
    MI_SYS_BUG_ON(428, !pst_sysmem_allocator->stCustOps.procfs_dump_attr);
    MI_SYS_BUG_ON(429, !pst_sysmem_allocator->pCustPrivateData);

    CamOsTsemDown(&pst_sysmem_allocator->semlock);

    s32Ret = pst_sysmem_allocator->stCustOps.procfs_dump_attr(handle, pst_sysmem_allocator);
    CamOsTsemUp(&pst_sysmem_allocator->semlock);

    return s32Ret;
}

MI_S32 mi_sys_cust_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    MI_S32 s32Ret;
    mi_sys_cust_allocator_t *pst_sysmem_allocator = (mi_sys_cust_allocator_t *)private;

    MI_SYS_BUG_ON(446, !pst_sysmem_allocator);
    MI_SYS_BUG_ON(447, !pst_sysmem_allocator->stCustOps.procfs_dump_attr);
    MI_SYS_BUG_ON(448, !pst_sysmem_allocator->pCustPrivateData);
    MI_SYS_BUG_ON(449, !cmd_info);

    CamOsTsemDown(&pst_sysmem_allocator->semlock);

    s32Ret = pst_sysmem_allocator->stCustOps.procfs_exec_cmd(handle, cmd_info, pst_sysmem_allocator);
    CamOsTsemUp(&pst_sysmem_allocator->semlock);

    return s32Ret;
}
EXPORT_SYMBOL(mi_sys_cust_allocator_create);
