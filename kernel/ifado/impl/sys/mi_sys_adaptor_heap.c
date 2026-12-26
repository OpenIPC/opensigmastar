#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "mi_sys_vma.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_local.h"

#define __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__ 0x43555354

MI_SYS_BufferAllocation_t *MI_SYS_Adaptor_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                         MI_SYS_BufConf_t *pstBufConfigOrg,
                                                         MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                         MI_SYS_AllocInfo_t *pstAllocInfo);
int    MI_SYS_Adaptor_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32        MI_SYS_Adaptor_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator);
void   MI_SYS_Adaptor_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
void * MI_SYS_Adaptor_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation);
void   MI_SYS_Adaptor_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation);
void * MI_SYS_Adaptor_AllocationVMapKern(MI_SYS_BufferAllocation_t *pstAllocation);
void   MI_SYS_Adaptor_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation);

CamOsMemCache_t g_miSysCustAllocationCachep;

buf_allocator_ops_t g_miCustAllocatorOps = {
    .OnRef          = generic_allocator_on_ref,
    .OnUnref        = generic_allocator_on_unref,
    .OnRelease      = MI_SYS_Adaptor_AllocatorOnRelease,
    .alloc          = MI_SYS_Adaptor_AllocatorAlloc,
    .suit_bufconfig = MI_SYS_Adaptor_AllocatorSuitBufconfig,
};

buf_allocation_ops_t g_miCustAllocationOps = {
    .OnRef       = generic_allocation_on_ref,
    .OnUnref     = generic_allocation_on_unref,
    .OnRelease   = MI_SYS_Adaptor_AllocationOnRelease,
    .map_user    = MI_SYS_Adaptor_AllocationMapUser,
    .unmap_user  = MI_SYS_Adaptor_AllocationUnmapUser,
    .vmap_kern   = MI_SYS_Adaptor_AllocationVMapKern,
    .vunmap_kern = MI_SYS_Adaptor_AllocationVunmapKern,
};

mi_sys_Allocator_t *MI_SYS_Adaptor_AllocatorCreate(const char *cust_heap_name, MI_SYS_Adaptor_HeapOps_t *pstCustOps,
                                                   void *private_data)
{
    MI_SYS_Adaptor_Allocator_t *pstCustAllocator;

    MI_SYS_BUG_ON(62, !pstCustOps);
    MI_SYS_BUG_ON(63, !pstCustOps->alloc_cust_dma || !pstCustOps->free_cust_dma);

    pstCustAllocator = (MI_SYS_Adaptor_Allocator_t *)CamOsMemAlloc(sizeof(MI_SYS_Adaptor_Allocator_t));
    if (!pstCustAllocator)
    {
        DBG_ERR(68, " fail\n");
        return NULL;
    }

    generic_allocator_init(&pstCustAllocator->stdAllocator, &g_miCustAllocatorOps);
    pstCustAllocator->u32MagicNumber   = __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__;
    CamOsMemcpy(&pstCustAllocator->stCustOps, pstCustOps, sizeof(MI_SYS_Adaptor_HeapOps_t));
    pstCustAllocator->pCustPrivateData = private_data;
    if (!pstCustAllocator->stCustOps.map_user || !pstCustAllocator->stCustOps.unmap_user)
    {
        pstCustAllocator->stCustOps.map_user   = NULL;
        pstCustAllocator->stCustOps.unmap_user = NULL;
    }
    if (!pstCustAllocator->stCustOps.vmap_kern || !pstCustAllocator->stCustOps.vunmap_kern)
    {
        pstCustAllocator->stCustOps.vmap_kern   = NULL;
        pstCustAllocator->stCustOps.vunmap_kern = NULL;
    }
    CamOsTsemInit(&pstCustAllocator->semlock, 1);

    if (cust_heap_name)
    {
        CamOsStrncpy(pstCustAllocator->heap_name, cust_heap_name, sizeof(pstCustAllocator->heap_name));
        pstCustAllocator->heap_name[sizeof(pstCustAllocator->heap_name) - 1] = 0;
    }
    else
    {
        pstCustAllocator->heap_name[0] = 0;
    }

    pstCustAllocator->stdAllocator.ops->OnRef(&pstCustAllocator->stdAllocator);

    if (cust_heap_name && pstCustOps->procfs_dump_attr && pstCustOps->procfs_exec_cmd)
    {
        MI_S32 ret = MI_SYS_Proc_AllocatorCreate((MI_U8 *)pstCustAllocator->heap_name, pstCustAllocator,
                                                 E_ALLOCATOR_PROC_ADAPTOR);
        MI_SYS_BUG_ON(107, ret != MI_SUCCESS);
    }
    else
    {
        DBG_INFO(111, "cust_heap_name is NULL,do nothing about proc fs!\n");
    }
    return &pstCustAllocator->stdAllocator;
}

void *MI_SYS_Adaptor_AllocatorGetPrivateData(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_Adaptor_Allocator_t *pstCustAllocator;

    MI_SYS_BUG_ON(122, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Adaptor_Allocator_t, stdAllocator);
    if (pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__)
    {
        DBG_ERR(127, "invalid allocator magic num:0x%x !!!\n", pstCustAllocator->u32MagicNumber);
        return NULL;
    }
    return pstCustAllocator->pCustPrivateData;
}

static void _MI_SYS_Adaptor_AllocatorFreeAllocation(MI_SYS_Adaptor_Allocator_t *    pst_cust_allocator,
                                                           MI_SYS_Adaptor_BufAllocation_t *pst_cust_allocation)
{
    MI_SYS_BUG_ON(137, !pst_cust_allocator);
    MI_SYS_BUG_ON(138, !pst_cust_allocator);
    MI_SYS_BUG_ON(139, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(143, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->cpu_bus_addr,
                                                 pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        MI_SYS_Vma_UserUnmap(pst_cust_allocation, FALSE);
    }

    if (pst_cust_allocation->kern_vmap_ptr)
    {
        if (pst_cust_allocator->stCustOps.vunmap_kern)
        {
            MI_SYS_BUG_ON(156, !pst_cust_allocator->stCustOps.vmap_kern);
            pst_cust_allocator->stCustOps.vunmap_kern(pst_cust_allocation->cpu_bus_addr,
                                                      pst_cust_allocator->pCustPrivateData);
        }
        else
        {
            MI_SYS_Vma_VunmapKern(pst_cust_allocation->kern_vmap_ptr);
        }
    }

    CamOsTsemDown(&pst_cust_allocator->semlock);
    if (pst_cust_allocator->stCustOps.on_allocation_PreFree)
    {
        pst_cust_allocator->stCustOps.on_allocation_PreFree(&pst_cust_allocation->stdBufAllocation,
                                                            pst_cust_allocator->pCustPrivateData);
    }
    pst_cust_allocator->stCustOps.free_cust_dma(pst_cust_allocation->cpu_bus_addr,
                                                pst_cust_allocator->pCustPrivateData);
    CamOsTsemUp(&pst_cust_allocator->semlock);
    pst_cust_allocator->stdAllocator.ops->OnUnref(&pst_cust_allocator->stdAllocator);
    CamOsMemCacheFree(&g_miSysCustAllocationCachep, pst_cust_allocation);
}

MI_SYS_BufferAllocation_t *MI_SYS_Adaptor_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                         MI_SYS_BufConf_t *pstBufConfigOrg,
                                                         MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                         MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;
    MI_SYS_Adaptor_Allocator_t *    pstCustAllocator;
    unsigned long                   sizeToAlloc;
    MI_SYS_Buf_FrameSpecial_t       stFrameDataInfo[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_PHY                          cpuBusAddr;
    MI_PHY                          phyAddr;
    MI_SYS_BufConf_t *              pstBufConfigToUsed = pstBufConfigOrg;
    MI_SYS_BufConf_t                stBufConfModified;

    MI_SYS_BUG_ON(194, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(195, !pstBufConfigOrg);
    MI_SYS_BUG_ON(196, !pstBufExtraConf);

    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Adaptor_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(198, !pstCustAllocator);
    MI_SYS_BUG_ON(199, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    CamOsTsemDown(&pstCustAllocator->semlock);
    if (pstCustAllocator->stCustOps.on_alloc_PreModifyBufConf)
    {
        pstBufConfigToUsed = &stBufConfModified;
        pstCustAllocator->stCustOps.on_alloc_PreModifyBufConf(pstBufConfigOrg, &stBufConfModified, pstBufExtraConf,
                                                              pstCustAllocator->pCustPrivateData);
    }

    sizeToAlloc = MI_SYS_Buf_MgrGetSize(pstBufConfigToUsed, pstBufExtraConf, stFrameDataInfo, 0);
    if (!sizeToAlloc)
    {
        CamOsTsemUp(&pstCustAllocator->semlock);
        DBG_ERR(210, " fail\n");
        return NULL;
    }
    sizeToAlloc = CAM_OS_ALIGN_UP(sizeToAlloc, 0x1000);
    cpuBusAddr =
        pstCustAllocator->stCustOps.alloc_cust_dma(&sizeToAlloc, pstCustAllocator->pCustPrivateData, buf_name);
    if (!cpuBusAddr)
    {
        CamOsTsemUp(&pstCustAllocator->semlock);
        DBG_ERR(219, " fail\n");
        return NULL;
    }

    pstCustAllocation = CamOsMemCacheAlloc(&g_miSysCustAllocationCachep);
    if (!pstCustAllocation)
    {
        pstCustAllocator->stCustOps.free_cust_dma(cpuBusAddr, pstCustAllocator->pCustPrivateData);
        CamOsTsemUp(&pstCustAllocator->semlock);
        DBG_ERR(229, " fail\n");
        return NULL;
    }
    CamOsMemset(pstCustAllocation, 0, sizeof(MI_SYS_Adaptor_BufAllocation_t));
    pstCustAllocation->cpu_bus_addr     = cpuBusAddr;
    pstCustAllocation->length           = sizeToAlloc;
    pstCustAllocation->pstCustAllocator = pstCustAllocator;
    pstCustAllocation->kern_vmap_ptr    = NULL;
    generic_allocation_init(&pstCustAllocation->stdBufAllocation, &g_miCustAllocationOps);

    phyAddr = CamOsMemPhysToMiu(cpuBusAddr);
    if (pstCustAllocator->stCustOps.on_alloc_FillBufInfo)
    {
        pstCustAllocator->stCustOps.on_alloc_FillBufInfo(pstBufConfigOrg, phyAddr, sizeToAlloc,
                                                         &pstCustAllocation->stdBufAllocation,
                                                         pstCustAllocator->pCustPrivateData, stFrameDataInfo);
    }
    else
    {
        MI_SYS_Buf_MgrFillBufinfo(&pstCustAllocation->stdBufAllocation.stBufInfo, pstBufConfigToUsed, stFrameDataInfo,
                                  &phyAddr, 1);
    }

    if (pstCustAllocator->stCustOps.on_alloc_PostModifyBufConf)
    {
        pstCustAllocator->stCustOps.on_alloc_PostModifyBufConf(pstBufConfigOrg, pstBufConfigToUsed, pstBufExtraConf,
                                                               &pstCustAllocation->stdBufAllocation,
                                                               pstCustAllocator->pCustPrivateData);
    }

    CamOsTsemUp(&pstCustAllocator->semlock);
    pstAllocator->ops->OnRef(pstAllocator);
    return &pstCustAllocation->stdBufAllocation;
}

int MI_SYS_Adaptor_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_Adaptor_Allocator_t *pstCustAllocator;

    MI_SYS_BUG_ON(271, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(273, !pstBufConfig);

    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Adaptor_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(277, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return 100;
}

MI_S32 MI_SYS_Adaptor_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_Adaptor_Allocator_t *pstCustAllocator;

    MI_SYS_BUG_ON(285, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Adaptor_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(289, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(290, CamOsAtomicRead(&pstCustAllocator->stdAllocator.ref_cnt));

    CamOsTsemDown(&pstCustAllocator->semlock);
    if (pstCustAllocator->heap_name[0])
    {
        MI_SYS_Proc_AllocatorRemove((MI_U8 *)pstCustAllocator->heap_name);
    }
    if (pstCustAllocator->stCustOps.on_destroy_cust_heap)
    {
        pstCustAllocator->stCustOps.on_destroy_cust_heap(pstCustAllocator->pCustPrivateData);
    }
    CamOsTsemUp(&pstCustAllocator->semlock);
    CamOsTsemDeinit(&pstCustAllocator->semlock);
    CamOsMemRelease(pstCustAllocator);
    return MI_SUCCESS;
}

void MI_SYS_Adaptor_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;
    MI_SYS_Adaptor_Allocator_t *    pstCustAllocator;

    MI_SYS_BUG_ON(314, !pst_allocation);
    MI_SYS_BUG_ON(315, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pstCustAllocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_Adaptor_BufAllocation_t, stdBufAllocation);
    pstCustAllocator  = pstCustAllocation->pstCustAllocator;
    MI_SYS_BUG_ON(321,
                  !pstCustAllocator || pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_Adaptor_AllocatorFreeAllocation(pstCustAllocator, pstCustAllocation);
}

static void *_MI_SYS_Adaptor_AllocatorMapUsr(MI_SYS_Adaptor_Allocator_t *    pst_cust_allocator,
                                                    MI_SYS_Adaptor_BufAllocation_t *pst_cust_allocation)
{
    int    ret;
    void * userMapPtr;
    MI_PHY cpuBusAddr;
    int    len;

    MI_SYS_BUG_ON(332, !pst_cust_allocator);
    MI_SYS_BUG_ON(333, !pst_cust_allocation);
    MI_SYS_BUG_ON(334, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    if (pst_cust_allocator->stCustOps.map_user)
    {
        MI_SYS_BUG_ON(338, !pst_cust_allocator->stCustOps.unmap_user);
        return pst_cust_allocator->stCustOps.map_user(pst_cust_allocation->cpu_bus_addr,
                                                      pst_cust_allocator->pCustPrivateData);
    }

    cpuBusAddr = pst_cust_allocation->cpu_bus_addr;
    len        = pst_cust_allocation->length;
    ret        = MI_SYS_Vma_UserMap(cpuBusAddr, len, &userMapPtr, pst_cust_allocation, 3);
    if (ret)
    {
        DBG_WRN(349, "fail,error\n");
        return NULL;
    }
    pst_cust_allocation->user_map_ptr[0] = userMapPtr;
    return pst_cust_allocation->user_map_ptr;
}

static void _MI_SYS_Adaptor_AllocatorUnmapUsr(MI_SYS_Adaptor_Allocator_t *    pst_cust_allocator,
                                                     MI_SYS_Adaptor_BufAllocation_t *pst_cust_allocation)
{
    MI_SYS_BUG_ON(357, !pst_cust_allocator);
    MI_SYS_BUG_ON(358, !pst_cust_allocation);
    MI_SYS_BUG_ON(359, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(362, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->cpu_bus_addr,
                                                 pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        MI_SYS_Vma_UserUnmap(pst_cust_allocation, FALSE);
    }
}

void *MI_SYS_Adaptor_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(373, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Adaptor_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(375, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return _MI_SYS_Adaptor_AllocatorMapUsr(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

void MI_SYS_Adaptor_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(382, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Adaptor_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(384, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    _MI_SYS_Adaptor_AllocatorUnmapUsr(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

static void *_MI_SYS_Adaptor_AllocatorVmapKern(MI_SYS_Adaptor_Allocator_t *    pst_cust_allocator,
                                                      MI_SYS_Adaptor_BufAllocation_t *pst_cust_allocation)
{
    void * kernVmapPtr;
    MI_PHY cpuBusAddr;
    int    len;

    MI_SYS_BUG_ON(396, !pst_cust_allocator);
    MI_SYS_BUG_ON(397, !pst_cust_allocation);
    if (pst_cust_allocation->kern_vmap_ptr)
    {
        return pst_cust_allocation->kern_vmap_ptr;
    }

    if (pst_cust_allocator->stCustOps.vmap_kern)
    {
        MI_SYS_BUG_ON(404, !pst_cust_allocator->stCustOps.vunmap_kern);
        pst_cust_allocation->kern_vmap_ptr = pst_cust_allocator->stCustOps.vmap_kern(
            pst_cust_allocation->cpu_bus_addr, pst_cust_allocator->pCustPrivateData);
        return pst_cust_allocation->kern_vmap_ptr;
    }
    else
    {
        cpuBusAddr = pst_cust_allocation->cpu_bus_addr;
        len        = pst_cust_allocation->length;
        MI_SYS_Vma_VmapKern(cpuBusAddr, len, &kernVmapPtr, 1, 1);
        pst_cust_allocation->kern_vmap_ptr = kernVmapPtr;
        MI_SYS_BUG_ON(416, !kernVmapPtr);
    }
    return kernVmapPtr;
}

void *MI_SYS_Adaptor_AllocationVMapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(424, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Adaptor_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(426, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return _MI_SYS_Adaptor_AllocatorVmapKern(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

void MI_SYS_Adaptor_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(432, !pstAllocation);
    MI_SYS_BUG_ON(433, pstAllocation->ops.vunmap_kern != g_miCustAllocationOps.vunmap_kern);
}
