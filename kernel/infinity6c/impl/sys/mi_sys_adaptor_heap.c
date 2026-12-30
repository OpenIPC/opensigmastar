#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_vma.h"
#include "mi_sys_common.h"

#define __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__ 0x43555354

MI_SYS_BufferAllocation_t *MI_SYS_Adaptor_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                         MI_SYS_BufConf_t *pstBufConfigOrg,
                                                         MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                         MI_SYS_AllocInfo_t *pstAllocInfo);
inline int    MI_SYS_Adaptor_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32        MI_SYS_Adaptor_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator);
inline void   MI_SYS_Adaptor_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation);
inline void * MI_SYS_Adaptor_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation);
inline void   MI_SYS_Adaptor_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation);
inline void * MI_SYS_Adaptor_AllocationVMapKern(MI_SYS_BufferAllocation_t *pstAllocation);
inline void   MI_SYS_Adaptor_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation);
inline MI_S32 MI_SYS_Adaptor_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private);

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
    int                         ret;
    mi_sys_AllocatorProcfsOps_t ops;

    MI_SYS_BUG_ON(68, !pstCustOps);
    MI_SYS_BUG_ON(69, !pstCustOps->alloc_cust_dma || !pstCustOps->free_cust_dma);

    pstCustAllocator = (MI_SYS_Adaptor_Allocator_t *)CamOsMemAlloc(sizeof(MI_SYS_Adaptor_Allocator_t));
    if (!pstCustAllocator)
    {
        DBG_ERR(74, " fail\n");
        return NULL;
    }

    generic_allocator_init(&pstCustAllocator->stdAllocator, &g_miCustAllocatorOps);
    pstCustAllocator->u32MagicNumber   = __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__;
    pstCustAllocator->stCustOps        = *pstCustOps;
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
        ops.OnDumpAllocatorAttr = MI_SYS_Adaptor_AllocatorProcDumpAttr;
        ret = mi_sys_allocator_proc_create((MI_U8 *)pstCustAllocator->heap_name, &ops, pstCustAllocator);
        MI_SYS_BUG_ON(115, ret != MI_SUCCESS);
    }
    return &pstCustAllocator->stdAllocator;
}

static inline void _MI_SYS_Adaptor_AllocatorFreeAllocation(MI_SYS_Adaptor_Allocator_t *    pst_cust_allocator,
                                                           MI_SYS_Adaptor_BufAllocation_t *pst_cust_allocation)
{
    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(135, !pst_cust_allocator->stCustOps.map_user);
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
            MI_SYS_BUG_ON(148, !pst_cust_allocator->stCustOps.vmap_kern);
            pst_cust_allocator->stCustOps.vunmap_kern(pst_cust_allocation->cpu_bus_addr,
                                                      pst_cust_allocator->pCustPrivateData);
        }
        else
        {
            MI_SYS_Vma_VunmapKern(pst_cust_allocation->kern_vmap_ptr);
        }
    }

    if (pst_cust_allocator->stCustOps.on_allocation_PreFree)
    {
        pst_cust_allocator->stCustOps.on_allocation_PreFree(&pst_cust_allocation->stdBufAllocation,
                                                            pst_cust_allocator->pCustPrivateData);
    }

    CamOsTsemDown(&pst_cust_allocator->semlock);
    pst_cust_allocator->stCustOps.free_cust_dma(pst_cust_allocation->cpu_bus_addr,
                                                pst_cust_allocator->pCustPrivateData);
    CamOsTsemUp(&pst_cust_allocator->semlock);
    pst_cust_allocator->stdAllocator.ops->OnUnref(&pst_cust_allocator->stdAllocator);
    MI_SYS_FILL_LINE_NUM(169, pst_cust_allocation, sizeof(MI_SYS_Adaptor_BufAllocation_t));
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
    MI_SYS_Buf_FrameSpecial_t       stFrameDataInfo;
    MI_PHY                          cpuBusAddr;
    MI_PHY                          phyAddr;
    MI_SYS_BufConf_t *              pstBufConfigToUsed = pstBufConfigOrg;
    MI_SYS_BufConf_t                stBufConfModified;

    MI_SYS_BUG_ON(187, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(188, !pstBufConfigOrg);
    MI_SYS_BUG_ON(189, !pstBufExtraConf);

    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Adaptor_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(191, !pstCustAllocator);
    MI_SYS_BUG_ON(192, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    if (pstCustAllocator->stCustOps.on_alloc_PreModifyBufConf)
    {
        pstBufConfigToUsed = &stBufConfModified;
        pstCustAllocator->stCustOps.on_alloc_PreModifyBufConf(pstBufConfigOrg, &stBufConfModified, pstBufExtraConf,
                                                              pstCustAllocator->pCustPrivateData);
    }

    sizeToAlloc = MI_SYS_Buf_MgrGetSize(pstBufConfigToUsed, pstBufExtraConf, &stFrameDataInfo);
    sizeToAlloc = PAGE_ALIGN(sizeToAlloc);
    if (!sizeToAlloc)
    {
        return NULL;
    }

    CamOsTsemDown(&pstCustAllocator->semlock);
    cpuBusAddr =
        pstCustAllocator->stCustOps.alloc_cust_dma(&sizeToAlloc, pstCustAllocator->pCustPrivateData, buf_name);
    if (!cpuBusAddr)
    {
        CamOsTsemUp(&pstCustAllocator->semlock);
        DBG_ERR(211, " fail\n");
        return NULL;
    }

    pstCustAllocation = CamOsMemCacheAlloc(&g_miSysCustAllocationCachep);
    if (!pstCustAllocation)
    {
        pstCustAllocator->stCustOps.free_cust_dma(cpuBusAddr, pstCustAllocator->pCustPrivateData);
        CamOsTsemUp(&pstCustAllocator->semlock);
        DBG_ERR(221, " fail\n");
        return NULL;
    }
    CamOsTsemUp(&pstCustAllocator->semlock);

    memset(pstCustAllocation, 0, sizeof(MI_SYS_Adaptor_BufAllocation_t));
    pstCustAllocation->cpu_bus_addr     = cpuBusAddr;
    pstCustAllocation->length           = sizeToAlloc;
    pstCustAllocation->pstCustAllocator = pstCustAllocator;
    pstCustAllocation->kern_vmap_ptr    = NULL;
    generic_allocation_init(&pstCustAllocation->stdBufAllocation, &g_miCustAllocationOps);

    phyAddr = mi_sys_Cpu2Miu_BusAddr(cpuBusAddr);
    if (pstCustAllocator->stCustOps.on_alloc_FillBufInfo)
    {
        pstCustAllocator->stCustOps.on_alloc_FillBufInfo(pstBufConfigOrg, phyAddr, sizeToAlloc,
                                                         &pstCustAllocation->stdBufAllocation,
                                                         pstCustAllocator->pCustPrivateData, &stFrameDataInfo);
    }
    else
    {
        MI_SYS_Buf_MgrFillBufinfo(&pstCustAllocation->stdBufAllocation.stBufInfo, pstBufConfigToUsed, &stFrameDataInfo,
                                  &phyAddr, 1);
    }

    if (pstCustAllocator->stCustOps.on_alloc_PostModifyBufConf)
    {
        pstCustAllocator->stCustOps.on_alloc_PostModifyBufConf(pstBufConfigOrg, pstBufConfigToUsed, pstBufExtraConf,
                                                               &pstCustAllocation->stdBufAllocation,
                                                               pstCustAllocator->pCustPrivateData);
    }

    pstAllocator->ops->OnRef(pstAllocator);
    return &pstCustAllocation->stdBufAllocation;
}

inline int MI_SYS_Adaptor_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_Adaptor_Allocator_t *pstCustAllocator;

    MI_SYS_BUG_ON(263, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(265, !pstBufConfig);

    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Adaptor_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(269, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return 100;
}

MI_S32 MI_SYS_Adaptor_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_Adaptor_Allocator_t *pstCustAllocator;

    MI_SYS_BUG_ON(277, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_Adaptor_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(281, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(282, CamOsAtomicRead(&pstCustAllocator->stdAllocator.ref_cnt));

    CamOsTsemDown(&pstCustAllocator->semlock);
    if (pstCustAllocator->heap_name[0])
    {
        mi_sys_allocator_proc_remove_allocator((MI_U8 *)pstCustAllocator->heap_name);
    }
    if (pstCustAllocator->stCustOps.on_destroy_cust_heap)
    {
        pstCustAllocator->stCustOps.on_destroy_cust_heap(pstCustAllocator->pCustPrivateData);
    }
    CamOsTsemUp(&pstCustAllocator->semlock);
    CamOsTsemDeinit(&pstCustAllocator->semlock);
    MI_SYS_FILL_LINE_NUM(299, pstCustAllocator, sizeof(MI_SYS_Adaptor_Allocator_t));
    CamOsMemRelease(pstCustAllocator);
    return MI_SUCCESS;
}

inline void MI_SYS_Adaptor_AllocationOnRelease(MI_SYS_BufferAllocation_t *pst_allocation)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;
    MI_SYS_Adaptor_Allocator_t *    pstCustAllocator;

    MI_SYS_BUG_ON(308, !pst_allocation);
    MI_SYS_BUG_ON(309, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pstCustAllocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_Adaptor_BufAllocation_t, stdBufAllocation);
    pstCustAllocator  = pstCustAllocation->pstCustAllocator;
    MI_SYS_BUG_ON(315,
                  !pstCustAllocator || pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_Adaptor_AllocatorFreeAllocation(pstCustAllocator, pstCustAllocation);
}

static inline void *_MI_SYS_Adaptor_AllocatorMapUsr(MI_SYS_Adaptor_Allocator_t *    pst_cust_allocator,
                                                    MI_SYS_Adaptor_BufAllocation_t *pst_cust_allocation)
{
    int    ret;
    void * userMapPtr;
    MI_PHY cpuBusAddr;
    int    len;

    MI_SYS_BUG_ON(328, !pst_cust_allocation);
    if (pst_cust_allocator->stCustOps.map_user)
    {
        MI_SYS_BUG_ON(333, !pst_cust_allocator->stCustOps.unmap_user);
        return pst_cust_allocator->stCustOps.map_user(pst_cust_allocation->cpu_bus_addr,
                                                      pst_cust_allocator->pCustPrivateData);
    }

    cpuBusAddr = pst_cust_allocation->cpu_bus_addr;
    len        = pst_cust_allocation->length;
    ret        = MI_SYS_Vma_UserMap(cpuBusAddr, len, &userMapPtr, pst_cust_allocation, 3);
    if (ret)
    {
        DBG_WRN(344, "fail,error\n");
        return NULL;
    }
    pst_cust_allocation->user_map_ptr[0] = (long unsigned int)userMapPtr;
    if (pst_cust_allocation->stdBufAllocation.stBufInfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        return pst_cust_allocation->user_map_ptr;
    }
    return userMapPtr;
}

static inline void _MI_SYS_Adaptor_AllocatorUnmapUsr(MI_SYS_Adaptor_Allocator_t *    pst_cust_allocator,
                                                     MI_SYS_Adaptor_BufAllocation_t *pst_cust_allocation)
{
    MI_SYS_BUG_ON(353, !pst_cust_allocation);
    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(357, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->cpu_bus_addr,
                                                 pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        MI_SYS_Vma_UserUnmap(pst_cust_allocation, FALSE);
    }
}

inline void *MI_SYS_Adaptor_AllocationMapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(368, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Adaptor_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(370, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return _MI_SYS_Adaptor_AllocatorMapUsr(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

inline void MI_SYS_Adaptor_AllocationUnmapUser(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(377, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Adaptor_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(379, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    _MI_SYS_Adaptor_AllocatorUnmapUsr(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

static inline void *_MI_SYS_Adaptor_AllocatorVmapKern(MI_SYS_Adaptor_Allocator_t *    pst_cust_allocator,
                                                      MI_SYS_Adaptor_BufAllocation_t *pst_cust_allocation)
{
    void * kernVmapPtr;
    MI_PHY cpuBusAddr;
    int    len;

    MI_SYS_BUG_ON(392, !pst_cust_allocation);
    if (pst_cust_allocation->kern_vmap_ptr)
    {
        return pst_cust_allocation->kern_vmap_ptr;
    }

    if (pst_cust_allocator->stCustOps.vmap_kern)
    {
        MI_SYS_BUG_ON(399, !pst_cust_allocator->stCustOps.vunmap_kern);
        pst_cust_allocation->kern_vmap_ptr = pst_cust_allocator->stCustOps.vmap_kern(
            pst_cust_allocation->cpu_bus_addr, pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        cpuBusAddr = pst_cust_allocation->cpu_bus_addr;
        len        = pst_cust_allocation->length;
        MI_SYS_Vma_MapVmapKern(cpuBusAddr, len, &kernVmapPtr, 1);
        pst_cust_allocation->kern_vmap_ptr = kernVmapPtr;
        MI_SYS_BUG_ON(411, !kernVmapPtr);
    }
    return pst_cust_allocation->kern_vmap_ptr;
}

inline void *MI_SYS_Adaptor_AllocationVMapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_Adaptor_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(419, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_Adaptor_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(421, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return _MI_SYS_Adaptor_AllocatorVmapKern(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

inline void MI_SYS_Adaptor_AllocationVunmapKern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(427, !pstAllocation);
    MI_SYS_BUG_ON(428, pstAllocation->ops.vunmap_kern != g_miCustAllocationOps.vunmap_kern);
}

inline MI_S32 MI_SYS_Adaptor_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_S32                      s32Ret;
    MI_SYS_Adaptor_Allocator_t *pstSysmemAllocator = (MI_SYS_Adaptor_Allocator_t *)private;

    MI_SYS_BUG_ON(439, !pstSysmemAllocator);
    MI_SYS_BUG_ON(440, !pstSysmemAllocator->stCustOps.procfs_dump_attr);
    MI_SYS_BUG_ON(441, !pstSysmemAllocator->pCustPrivateData);

    CamOsTsemDown(&pstSysmemAllocator->semlock);
    s32Ret = pstSysmemAllocator->stCustOps.procfs_dump_attr(handle, pstSysmemAllocator);
    CamOsTsemUp(&pstSysmemAllocator->semlock);
    return s32Ret;
}
