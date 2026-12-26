#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_local.h"

#define __MI_SYS_DIRECTBUF_HEAP_MAGIC__ 0x52415748

struct MI_SYS_Directbuf_Heap_s
{
    MI_U32                     u32MagicNumber;
    CamOsAtomic_t              refcnt;
    MI_SYS_BufferAllocation_t *mi_sys_mma_allocation;
    char                       current_heap_name[32];
};

typedef struct MI_SYS_Directbuf_Heap_s MI_SYS_Directbuf_Heap_t;

MI_PHY MI_SYS_Directbuf_HeapAlloc(unsigned long *p_size_to_alloc, void *private_data, const char *name)
{
    MI_PHY                   phyAddr                 = 0;
    MI_SYS_Directbuf_Heap_t *pstDirectBufWrapperHeap = (MI_SYS_Directbuf_Heap_t *)private_data;

    MI_SYS_BUG_ON(39, !pstDirectBufWrapperHeap
                          || pstDirectBufWrapperHeap->u32MagicNumber != __MI_SYS_DIRECTBUF_HEAP_MAGIC__);

    if (pstDirectBufWrapperHeap->mi_sys_mma_allocation != NULL)
    {
        g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(gp_hSysDrv, 0, NULL, (MI_U8 *)"DirectHeapAlloc", 4096, &phyAddr, FALSE);
        pstDirectBufWrapperHeap->mi_sys_mma_allocation = MI_SYS_Mma_FindAllocationByPa(phyAddr);
        if (!pstDirectBufWrapperHeap->mi_sys_mma_allocation)
        {
            goto failed;
        }
    }

    CamOsAtomicIncReturn(&pstDirectBufWrapperHeap->refcnt);
    return CamOsMemMiuToPhys(phyAddr);

failed:
    DBG_ERR(59, "Failed to alloc buf from %s\n", pstDirectBufWrapperHeap->current_heap_name);
    return 0;
}

static void _MI_SYS_Directbuf_HeapFree(MI_PHY cpu_bus_addr, void *private_data)
{
    MI_SYS_Directbuf_Heap_t *pstDirectBufWrapperHeap = (MI_SYS_Directbuf_Heap_t *)private_data;

    MI_SYS_BUG_ON(66, !pstDirectBufWrapperHeap
                          || pstDirectBufWrapperHeap->u32MagicNumber != __MI_SYS_DIRECTBUF_HEAP_MAGIC__);

    if (CamOsAtomicSubReturn(&pstDirectBufWrapperHeap->refcnt, 1) < 0)
    {
        MI_SYS_BUG(72);
    }
}

static void _MI_SYS_Directbuf_HeapDestory(void *private_data)
{
    MI_SYS_Directbuf_Heap_t *pstDirectBufWrapperHeap = (MI_SYS_Directbuf_Heap_t *)private_data;

    MI_SYS_BUG_ON(79, !pstDirectBufWrapperHeap
                          || pstDirectBufWrapperHeap->u32MagicNumber != __MI_SYS_DIRECTBUF_HEAP_MAGIC__);
    MI_SYS_BUG_ON(82, CamOsAtomicRead(&pstDirectBufWrapperHeap->refcnt) != 0);

    if (pstDirectBufWrapperHeap->mi_sys_mma_allocation)
    {
        g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(gp_hSysDrv, 0,
                                     pstDirectBufWrapperHeap->mi_sys_mma_allocation->stBufInfo.stRawData.phyAddr);
        pstDirectBufWrapperHeap->mi_sys_mma_allocation = NULL;
    }

    CamOsMemRelease(pstDirectBufWrapperHeap);
}

static void *_MI_SYS_Directbuf_HeapMapUser(MI_PHY cpu_bus_addr, void *private_data)
{
    return NULL;
}

static void _MI_SYS_Directbuf_HeapUnmapUser(MI_PHY cpu_bus_addr, void *private_data)
{
}

MI_S32 MI_SYS_Directbuf_HeapProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_SYS_Directbuf_Heap_t *pstDirectBufWrapperHeap = (MI_SYS_Directbuf_Heap_t *)private;

    MI_SYS_BUG_ON(97, !pstDirectBufWrapperHeap
                           || pstDirectBufWrapperHeap->u32MagicNumber != __MI_SYS_DIRECTBUF_HEAP_MAGIC__);

    if (pstDirectBufWrapperHeap)
    {
        handle.OnPrintOut(handle, "%30s%30s\n", "current_heap_name", "AllocationCount");
        handle.OnPrintOut(handle, "%30s%30d\n", "mi_sys_directbufwrapper_heap",
                          CamOsAtomicRead(&pstDirectBufWrapperHeap->refcnt));
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Directbuf_HeapProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info,
                                        void *private)
{
    return MI_ERR_SYS_FAILED;
}

mi_sys_Allocator_t *MI_SYS_Directbuf_HeapAllocatorCreate(void)
{
    MI_SYS_Directbuf_Heap_t *pstDirectBufWrapperHeap;
    MI_SYS_Adaptor_HeapOps_t stOps;
    mi_sys_Allocator_t *     pstAllocator;

    pstDirectBufWrapperHeap = CamOsMemAlloc(sizeof(MI_SYS_Directbuf_Heap_t));
    if (!pstDirectBufWrapperHeap)
    {
        DBG_ERR(131, "Run outof memory in %s.\n", __FUNCTION__);
        return NULL;
    }

    CamOsMemset(pstDirectBufWrapperHeap, 0, sizeof(MI_SYS_Directbuf_Heap_t));
    pstDirectBufWrapperHeap->u32MagicNumber = __MI_SYS_DIRECTBUF_HEAP_MAGIC__;
    CamOsAtomicSet(&pstDirectBufWrapperHeap->refcnt, 0);
    CamOsStrncpy(pstDirectBufWrapperHeap->current_heap_name, "mi_sys_directbufwrapper_heap",
                 CamOsStrlen("mi_sys_directbufwrapper_heap"));

    CamOsMemset(&stOps, 0, sizeof(stOps));
    stOps.alloc_cust_dma       = MI_SYS_Directbuf_HeapAlloc;
    stOps.free_cust_dma        = _MI_SYS_Directbuf_HeapFree;
    stOps.on_destroy_cust_heap = _MI_SYS_Directbuf_HeapDestory;
    stOps.map_user             = _MI_SYS_Directbuf_HeapMapUser;
    stOps.unmap_user           = _MI_SYS_Directbuf_HeapUnmapUser;
    stOps.procfs_dump_attr     = MI_SYS_Directbuf_HeapProcDumpAttr;
    stOps.procfs_exec_cmd      = MI_SYS_Directbuf_HeapProcExecCmd;

    pstAllocator = MI_SYS_Adaptor_AllocatorCreate("mi_sys_directbufwrapper_heap", &stOps, pstDirectBufWrapperHeap);
    if (!pstAllocator)
    {
        DBG_ERR(151, "Failed to create mi_sys_directbufwrapper_heap in %s.\n", __FUNCTION__);
        CamOsMemRelease(pstDirectBufWrapperHeap);
        return NULL;
    }
    DBG_INFO(156, "Success to create mi_sys_directbufwrapper_heap in %s\n", __FUNCTION__);
    return pstAllocator;
}
