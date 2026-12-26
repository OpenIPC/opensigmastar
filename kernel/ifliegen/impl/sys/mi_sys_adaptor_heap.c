#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "mi_sys_vma.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_heap.h"
#include "sys_macros.h"

#define __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__ 0x43555354

mi_sys_BufferAllocation_t *MI_SYS_ADAPTOR_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                         MI_SYS_BufConf_t *pstBufConfigOrg,
                                                         MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                         mi_sys_AllocInfo_t *pstAllocInfo);
MI_S32        MI_SYS_ADAPTOR_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator);
void   MI_SYS_ADAPTOR_AllocationOnRelease(mi_sys_BufferAllocation_t *pst_allocation);
void * MI_SYS_ADAPTOR_AllocationMapUser(mi_sys_BufferAllocation_t *pstAllocation);
void   MI_SYS_ADAPTOR_AllocationUnmapUser(mi_sys_BufferAllocation_t *pstAllocation);
void * MI_SYS_ADAPTOR_AllocationVMapKern(mi_sys_BufferAllocation_t *pstAllocation);
void   MI_SYS_ADAPTOR_AllocationVunmapKern(mi_sys_BufferAllocation_t *pstAllocation);

CamOsMemCache_t gp_miSysCustAllocationCachep;

mi_sys_BufAllocatorOps_t g_miCustAllocatorOps = {
    .OnRef          = MI_SYS_BUF_GenericAllocatorOnRef,
    .OnUnref        = MI_SYS_BUF_GenericAllocatorOnUnref,
    .OnRelease      = MI_SYS_ADAPTOR_AllocatorOnRelease,
    .alloc          = MI_SYS_ADAPTOR_AllocatorAlloc,
};

mi_sys_BufAllocationOps_t g_miCustAllocationOps = {
    .OnRef       = MI_SYS_BUF_GenericAllocationOnRef,
    .OnUnref     = MI_SYS_BUF_GenericAllocationOnUnref,
    .OnRelease   = MI_SYS_ADAPTOR_AllocationOnRelease,
    .map_user    = MI_SYS_ADAPTOR_AllocationMapUser,
    .unmap_user  = MI_SYS_ADAPTOR_AllocationUnmapUser,
    .vmap_kern   = MI_SYS_ADAPTOR_AllocationVMapKern,
    .vunmap_kern = MI_SYS_ADAPTOR_AllocationVunmapKern,
};

mi_sys_Allocator_t *MI_SYS_ADAPTOR_AllocatorCreate(const char *cust_heap_name, MI_SYS_ADAPTOR_HeapOps_t *pstCustOps,
                                                   void *private_data)
{
    MI_SYS_ADAPTOR_Allocator_t *pstCustAllocator;
    int                         ret;

    MI_SYS_BUG_ON(60, !pstCustOps);
    MI_SYS_BUG_ON(61, !pstCustOps->alloc_cust_dma || !pstCustOps->free_cust_dma);

    pstCustAllocator = (MI_SYS_ADAPTOR_Allocator_t *)CamOsMemAlloc(sizeof(MI_SYS_ADAPTOR_Allocator_t));
    if (!pstCustAllocator)
    {
        DBG_ERR(66, " fail\n");
        return NULL;
    }

    MI_SYS_BUF_GenericAllocatorInit(&pstCustAllocator->stdAllocator, &g_miCustAllocatorOps);
    pstCustAllocator->u32MagicNumber   = __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__;
    CamOsMemcpy(&pstCustAllocator->stCustOps, pstCustOps, sizeof(MI_SYS_ADAPTOR_HeapOps_t));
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
    CamOsTsemInit(&pstCustAllocator->pstSemLock, 1);

    if (cust_heap_name)
    {
        CamOsStrncpy(pstCustAllocator->au8HeapName, cust_heap_name, sizeof(pstCustAllocator->au8HeapName));
        pstCustAllocator->au8HeapName[sizeof(pstCustAllocator->au8HeapName) - 1] = 0;
    }
    else
    {
        pstCustAllocator->au8HeapName[0] = 0;
    }

    pstCustAllocator->stdAllocator.pstOps->OnRef(&pstCustAllocator->stdAllocator);

    if (cust_heap_name && pstCustOps->procfs_dump_attr && pstCustOps->procfs_exec_cmd)
    {
        ret = MI_SYS_PROC_AllocatorCreate((MI_U8 *)pstCustAllocator->au8HeapName, pstCustAllocator,
                                          E_ALLOCATOR_PROC_ADAPTOR);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(108, "create adaptor allocator proc failed, %s\n", pstCustAllocator->au8HeapName);
        }
    }
    else
    {
        DBG_INFO(113, "cust_heap_name is NULL,do nothing about proc fs!\n");
    }
    return &pstCustAllocator->stdAllocator;
}

void *MI_SYS_ADAPTOR_AllocatorGetPrivateData(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_ADAPTOR_Allocator_t *pstCustAllocator;

    MI_SYS_BUG_ON(124, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_ADAPTOR_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(127, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return pstCustAllocator->pCustPrivateData;
}

static void _MI_SYS_ADAPTOR_AllocatorFreeAllocation(MI_SYS_ADAPTOR_Allocator_t *    pst_cust_allocator,
                                                           MI_SYS_ADAPTOR_BufAllocation_t *pst_cust_allocation)
{
    MI_SYS_BUG_ON(135, !pst_cust_allocator);
    MI_SYS_BUG_ON(136, !pst_cust_allocation);
    MI_SYS_BUG_ON(137, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(141, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->phyCpuBusAddr,
                                                 pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        MI_SYS_VMA_UserUnmap(pst_cust_allocation, FALSE);
    }

    if (pst_cust_allocation->pKernVmapPtr)
    {
        if (pst_cust_allocator->stCustOps.vunmap_kern)
        {
            MI_SYS_BUG_ON(154, !pst_cust_allocator->stCustOps.vmap_kern);
            pst_cust_allocator->stCustOps.vunmap_kern(pst_cust_allocation->phyCpuBusAddr,
                                                      pst_cust_allocator->pCustPrivateData);
        }
        else
        {
            MI_SYS_VMA_VunmapKern(pst_cust_allocation->pKernVmapPtr);
        }
    }

    CamOsTsemDown(&pst_cust_allocator->pstSemLock);
    if (pst_cust_allocator->stCustOps.on_allocation_PreFree)
    {
        pst_cust_allocator->stCustOps.on_allocation_PreFree(&pst_cust_allocation->stdBufAllocation,
                                                            pst_cust_allocator->pCustPrivateData);
    }
    pst_cust_allocator->stCustOps.free_cust_dma(pst_cust_allocation->phyCpuBusAddr,
                                                pst_cust_allocator->pCustPrivateData);
    CamOsTsemUp(&pst_cust_allocator->pstSemLock);
    pst_cust_allocator->stdAllocator.pstOps->OnUnref(&pst_cust_allocator->stdAllocator);
    CamOsMemCacheFree(&gp_miSysCustAllocationCachep, pst_cust_allocation);
}

mi_sys_BufferAllocation_t *MI_SYS_ADAPTOR_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                         MI_SYS_BufConf_t *pstBufConfigOrg,
                                                         MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                         mi_sys_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_ADAPTOR_BufAllocation_t *pstCustAllocation;
    MI_SYS_ADAPTOR_Allocator_t *    pstCustAllocator;
    unsigned long                   sizeToAlloc;
    mi_sys_BufFrameSpecial_t       stFrameDataInfo[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_PHY                          cpuBusAddr;
    MI_PHY                          phyAddr;
    MI_SYS_BufConf_t *              pstBufConfigToUsed = pstBufConfigOrg;
    MI_SYS_BufConf_t                stBufConfModified;

    MI_SYS_BUG_ON(192, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(193, !pstBufConfigOrg);
    MI_SYS_BUG_ON(194, !pstBufExtraConf);

    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_ADAPTOR_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(196, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    CamOsMemset(stFrameDataInfo, 0, sizeof(stFrameDataInfo));

    CamOsTsemDown(&pstCustAllocator->pstSemLock);
    if (pstCustAllocator->stCustOps.on_alloc_PreModifyBufConf)
    {
        pstBufConfigToUsed = &stBufConfModified;
        pstCustAllocator->stCustOps.on_alloc_PreModifyBufConf(pstBufConfigOrg, &stBufConfModified, pstBufExtraConf,
                                                              pstCustAllocator->pCustPrivateData);
    }

    sizeToAlloc = MI_SYS_BUF_MgrGetSize(pstBufConfigToUsed, pstBufExtraConf, stFrameDataInfo, 0);
    if (!sizeToAlloc)
    {
        CamOsTsemUp(&pstCustAllocator->pstSemLock);
        DBG_ERR(208, " fail\n");
        return NULL;
    }
    sizeToAlloc = CAM_OS_ALIGN_UP(sizeToAlloc, 0x1000);
    cpuBusAddr =
        pstCustAllocator->stCustOps.alloc_cust_dma(&sizeToAlloc, pstCustAllocator->pCustPrivateData, buf_name);
    if (!cpuBusAddr)
    {
        CamOsTsemUp(&pstCustAllocator->pstSemLock);
        DBG_ERR(217, " fail\n");
        return NULL;
    }

    pstCustAllocation = CamOsMemCacheAlloc(&gp_miSysCustAllocationCachep);
    if (!pstCustAllocation)
    {
        pstCustAllocator->stCustOps.free_cust_dma(cpuBusAddr, pstCustAllocator->pCustPrivateData);
        CamOsTsemUp(&pstCustAllocator->pstSemLock);
        DBG_ERR(227, " fail\n");
        return NULL;
    }
    CamOsMemset(pstCustAllocation, 0, sizeof(MI_SYS_ADAPTOR_BufAllocation_t));
    pstCustAllocation->phyCpuBusAddr     = cpuBusAddr;
    pstCustAllocation->vLength           = sizeToAlloc;
    pstCustAllocation->pstCustAllocator = pstCustAllocator;
    pstCustAllocation->pKernVmapPtr    = NULL;
    MI_SYS_BUF_GenericAllocationInit(&pstCustAllocation->stdBufAllocation, &g_miCustAllocationOps);

    phyAddr = CamOsMemPhysToMiu(cpuBusAddr);
    if (pstCustAllocator->stCustOps.on_alloc_FillBufInfo)
    {
        pstCustAllocator->stCustOps.on_alloc_FillBufInfo(pstBufConfigOrg, phyAddr, sizeToAlloc,
                                                         &pstCustAllocation->stdBufAllocation,
                                                         pstCustAllocator->pCustPrivateData, stFrameDataInfo);
    }
    else
    {
        MI_SYS_BUF_MgrFillBufinfo(&pstCustAllocation->stdBufAllocation.stBufInfo, pstBufConfigToUsed, stFrameDataInfo,
                                  &phyAddr, 1);
    }

    if (pstCustAllocator->stCustOps.on_alloc_PostModifyBufConf)
    {
        pstCustAllocator->stCustOps.on_alloc_PostModifyBufConf(pstBufConfigOrg, pstBufConfigToUsed, pstBufExtraConf,
                                                               &pstCustAllocation->stdBufAllocation,
                                                               pstCustAllocator->pCustPrivateData);
    }

    CamOsTsemUp(&pstCustAllocator->pstSemLock);
    pstAllocator->pstOps->OnRef(pstAllocator);
    return &pstCustAllocation->stdBufAllocation;
}

MI_S32 MI_SYS_ADAPTOR_AllocatorOnRelease(mi_sys_Allocator_t *pstAllocator)
{
    MI_SYS_ADAPTOR_Allocator_t *pstCustAllocator;

    MI_SYS_BUG_ON(267, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);

    pstCustAllocator = CAM_OS_CONTAINER_OF(pstAllocator, MI_SYS_ADAPTOR_Allocator_t, stdAllocator);
    MI_SYS_BUG_ON(271, pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(272, CamOsAtomicRead(&pstCustAllocator->stdAllocator.stRefCnt));

    CamOsTsemDown(&pstCustAllocator->pstSemLock);
    if (pstCustAllocator->au8HeapName[0])
    {
        MI_SYS_PROC_AllocatorDestroy((MI_U8 *)pstCustAllocator->au8HeapName);
    }
    if (pstCustAllocator->stCustOps.on_destroy_cust_heap)
    {
        pstCustAllocator->stCustOps.on_destroy_cust_heap(pstCustAllocator->pCustPrivateData);
    }
    CamOsTsemUp(&pstCustAllocator->pstSemLock);
    CamOsTsemDeinit(&pstCustAllocator->pstSemLock);
    CamOsMemRelease(pstCustAllocator);
    return MI_SUCCESS;
}

void MI_SYS_ADAPTOR_AllocationOnRelease(mi_sys_BufferAllocation_t *pst_allocation)
{
    MI_SYS_ADAPTOR_BufAllocation_t *pstCustAllocation;
    MI_SYS_ADAPTOR_Allocator_t *    pstCustAllocator;

    MI_SYS_BUG_ON(296, !pst_allocation);
    MI_SYS_BUG_ON(297, CamOsAtomicRead(&pst_allocation->stRefCnt));

    pstCustAllocation = CAM_OS_CONTAINER_OF(pst_allocation, MI_SYS_ADAPTOR_BufAllocation_t, stdBufAllocation);
    pstCustAllocator  = pstCustAllocation->pstCustAllocator;
    MI_SYS_BUG_ON(302,
                  !pstCustAllocator || pstCustAllocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);

    _MI_SYS_ADAPTOR_AllocatorFreeAllocation(pstCustAllocator, pstCustAllocation);
}

static void *_MI_SYS_ADAPTOR_AllocatorMapUsr(MI_SYS_ADAPTOR_Allocator_t *    pst_cust_allocator,
                                                    MI_SYS_ADAPTOR_BufAllocation_t *pst_cust_allocation)
{
    int    ret;
    void * userMapPtr;
    MI_PHY cpuBusAddr;
    int    len;

    MI_SYS_BUG_ON(313, !pst_cust_allocator);
    MI_SYS_BUG_ON(314, !pst_cust_allocation);
    MI_SYS_BUG_ON(315, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    if (pst_cust_allocator->stCustOps.map_user)
    {
        MI_SYS_BUG_ON(319, !pst_cust_allocator->stCustOps.unmap_user);
        return pst_cust_allocator->stCustOps.map_user(pst_cust_allocation->phyCpuBusAddr,
                                                      pst_cust_allocator->pCustPrivateData);
    }

    cpuBusAddr = pst_cust_allocation->phyCpuBusAddr;
    len        = pst_cust_allocation->vLength;
    ret        = MI_SYS_VMA_UserMap(cpuBusAddr, len, &userMapPtr, pst_cust_allocation, 3);
    if (ret)
    {
        DBG_WRN(330, "fail,error\n");
        return NULL;
    }
    pst_cust_allocation->pUserMapPtr[0] = userMapPtr;
    return pst_cust_allocation->pUserMapPtr;
}

static void _MI_SYS_ADAPTOR_AllocatorUnmapUsr(MI_SYS_ADAPTOR_Allocator_t *    pst_cust_allocator,
                                                     MI_SYS_ADAPTOR_BufAllocation_t *pst_cust_allocation)
{
    MI_SYS_BUG_ON(338, !pst_cust_allocator);
    MI_SYS_BUG_ON(339, !pst_cust_allocation);
    MI_SYS_BUG_ON(340, pst_cust_allocator->u32MagicNumber != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    if (pst_cust_allocator->stCustOps.unmap_user)
    {
        MI_SYS_BUG_ON(343, !pst_cust_allocator->stCustOps.map_user);
        pst_cust_allocator->stCustOps.unmap_user(pst_cust_allocation->phyCpuBusAddr,
                                                 pst_cust_allocator->pCustPrivateData);
    }
    else
    {
        MI_SYS_VMA_UserUnmap(pst_cust_allocation, FALSE);
    }
}

void *MI_SYS_ADAPTOR_AllocationMapUser(mi_sys_BufferAllocation_t *pstAllocation)
{
    MI_SYS_ADAPTOR_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(354, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_ADAPTOR_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(356, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return _MI_SYS_ADAPTOR_AllocatorMapUsr(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

void MI_SYS_ADAPTOR_AllocationUnmapUser(mi_sys_BufferAllocation_t *pstAllocation)
{
    MI_SYS_ADAPTOR_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(363, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_ADAPTOR_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(365, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    _MI_SYS_ADAPTOR_AllocatorUnmapUsr(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

static void *_MI_SYS_ADAPTOR_AllocatorVmapKern(MI_SYS_ADAPTOR_Allocator_t *    pst_cust_allocator,
                                                      MI_SYS_ADAPTOR_BufAllocation_t *pst_cust_allocation)
{
    void * kernVmapPtr;
    MI_PHY cpuBusAddr;
    int    len;

    MI_SYS_BUG_ON(377, !pst_cust_allocator);
    MI_SYS_BUG_ON(378, !pst_cust_allocation);
    if (pst_cust_allocation->pKernVmapPtr)
    {
        return pst_cust_allocation->pKernVmapPtr;
    }

    if (pst_cust_allocator->stCustOps.vmap_kern)
    {
        MI_SYS_BUG_ON(385, !pst_cust_allocator->stCustOps.vunmap_kern);
        pst_cust_allocation->pKernVmapPtr = pst_cust_allocator->stCustOps.vmap_kern(
            pst_cust_allocation->phyCpuBusAddr, pst_cust_allocator->pCustPrivateData);
        return pst_cust_allocation->pKernVmapPtr;
    }
    else
    {
        cpuBusAddr = pst_cust_allocation->phyCpuBusAddr;
        len        = pst_cust_allocation->vLength;
        MI_SYS_VMA_VmapKern(cpuBusAddr, len, &kernVmapPtr, 1, 1);
        pst_cust_allocation->pKernVmapPtr = kernVmapPtr;
        MI_SYS_BUG_ON(397, !kernVmapPtr);
    }
    return kernVmapPtr;
}

void *MI_SYS_ADAPTOR_AllocationVMapKern(mi_sys_BufferAllocation_t *pstAllocation)
{
    MI_SYS_ADAPTOR_BufAllocation_t *pstCustAllocation;

    MI_SYS_BUG_ON(405, !pstAllocation);
    pstCustAllocation = CAM_OS_CONTAINER_OF(pstAllocation, MI_SYS_ADAPTOR_BufAllocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(407, !pstCustAllocation->pstCustAllocator
                           || pstCustAllocation->pstCustAllocator->u32MagicNumber
                                  != __MI_SYS_CUST_ALLOCATOR_MAGIC_NUM__);
    return _MI_SYS_ADAPTOR_AllocatorVmapKern(pstCustAllocation->pstCustAllocator, pstCustAllocation);
}

void MI_SYS_ADAPTOR_AllocationVunmapKern(mi_sys_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(414, !pstAllocation);
    MI_SYS_BUG_ON(415, pstAllocation->stOps.vunmap_kern != g_miCustAllocationOps.vunmap_kern);
}
