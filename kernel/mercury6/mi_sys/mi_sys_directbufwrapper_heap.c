#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_cust_heap_impl.h"
#include "mi_sys_mma_heap_impl.h"
#include "mi_sys_debug.h"

#define __MI_SYS_DIRECTBUFWRAPPER_HEAP_MAGIC__ 0x52415748

typedef struct MI_SYS_IMPL_DirectBufWrapperHeap_s
{
    MI_U32 u32MagicNumber;
    CamOsAtomic_t refcnt;
    MI_SYS_BufferAllocation_t *mi_sys_mma_allocation;
    char current_heap_name[32];
} MI_SYS_IMPL_DirectBufWrapperHeap_t;

extern MI_SYS_DRV_HANDLE g_hSysDrv;

MI_PHY _MI_SYS_DirectBufWrapper_Heap_Alloc(long unsigned int *p_size_to_alloc, void *private_data, const char *name);
static inline void _MI_SYS_DirectBufWrapper_Heap_Free(MI_PHY cpu_bus_addr, void *private_data);
static void _MI_SYS_DirectBufWrapper_Heap_Destory(void *private_data);
inline MI_S32 _MI_SYS_DirectBufWrapper_Heap_ProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private);
MI_S32 _MI_SYS_DirectBufWrapper_Heap_ProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private);
mi_sys_Allocator_t *mi_sys_directbufwrapper_heap_allocator_create(void);

MI_PHY _MI_SYS_DirectBufWrapper_Heap_Alloc(long unsigned int *p_size_to_alloc, void *private_data, const char *name)
{
    MI_PHY phyAddr = 0;
    MI_SYS_IMPL_DirectBufWrapperHeap_t *pstDirectBufWrapperHeap = (MI_SYS_IMPL_DirectBufWrapperHeap_t *)private_data;

    MI_SYS_BUG_ON(39, !pstDirectBufWrapperHeap || pstDirectBufWrapperHeap->u32MagicNumber != __MI_SYS_DIRECTBUFWRAPPER_HEAP_MAGIC__);

    MI_SYS_BUG_ON(41, !*p_size_to_alloc);

    if (!pstDirectBufWrapperHeap->mi_sys_mma_allocation)
    {
        mi_sys_PrivateDevChnHeapAlloc(g_hSysDrv, 0, NULL, (MI_U8 *)"DirectHeapAlloc", 4096, &phyAddr, FALSE);

        pstDirectBufWrapperHeap->mi_sys_mma_allocation = mi_sys_mma_find_allocation_by_pa(phyAddr);
        if (!pstDirectBufWrapperHeap->mi_sys_mma_allocation)
        {
            goto failed;
        }
    }

    CamOsAtomicIncReturn(&pstDirectBufWrapperHeap->refcnt);
    return mi_sys_Miu2Cpu_BusAddr(pstDirectBufWrapperHeap->mi_sys_mma_allocation->stBufInfo.stRawData.phyAddr);

failed:
    DBG_ERR(59, "Failed to alloc buf from %s\n", pstDirectBufWrapperHeap->current_heap_name);
    return 0;
}

static inline void _MI_SYS_DirectBufWrapper_Heap_Free(MI_PHY cpu_bus_addr, void *private_data)
{
    MI_SYS_IMPL_DirectBufWrapperHeap_t *pstDirectBufWrapperHeap = (MI_SYS_IMPL_DirectBufWrapperHeap_t *)private_data;

    MI_SYS_BUG_ON(66, !pstDirectBufWrapperHeap || pstDirectBufWrapperHeap->u32MagicNumber != __MI_SYS_DIRECTBUFWRAPPER_HEAP_MAGIC__);

    if (CamOsAtomicSubReturn(&pstDirectBufWrapperHeap->refcnt, 1) < 0)
    {
        MI_SYS_BUG_ON(72, 1);
    }
}

static void _MI_SYS_DirectBufWrapper_Heap_Destory(void *private_data)
{
    MI_SYS_IMPL_DirectBufWrapperHeap_t *pstDirectBufWrapperHeap = (MI_SYS_IMPL_DirectBufWrapperHeap_t *)private_data;

    MI_SYS_BUG_ON(79, !pstDirectBufWrapperHeap || pstDirectBufWrapperHeap->u32MagicNumber != __MI_SYS_DIRECTBUFWRAPPER_HEAP_MAGIC__);

    MI_SYS_BUG_ON(82, CamOsAtomicRead(&pstDirectBufWrapperHeap->refcnt) != 0);

    if (pstDirectBufWrapperHeap->mi_sys_mma_allocation)
    {
        mi_sys_PrivateDevChnHeapFree(g_hSysDrv, 0,
                                     pstDirectBufWrapperHeap->mi_sys_mma_allocation->stBufInfo.stRawData.phyAddr);
        pstDirectBufWrapperHeap->mi_sys_mma_allocation = NULL;
    }

    MI_SYS_POISON(91, pstDirectBufWrapperHeap);
    CamOsMemRelease(pstDirectBufWrapperHeap);
}

inline MI_S32 _MI_SYS_DirectBufWrapper_Heap_ProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    mi_sys_cust_allocator_t *pstCustAllocator = (mi_sys_cust_allocator_t *)private;
    MI_SYS_IMPL_DirectBufWrapperHeap_t *pstDirectBufWrapperHeap = (MI_SYS_IMPL_DirectBufWrapperHeap_t *)pstCustAllocator->pCustPrivateData;

    MI_SYS_BUG_ON(101, !pstDirectBufWrapperHeap || pstDirectBufWrapperHeap->u32MagicNumber != __MI_SYS_DIRECTBUFWRAPPER_HEAP_MAGIC__);

    handle.OnPrintOut(handle, "%30s%30s\n", "current_heap_name", "AllocationCount");
    handle.OnPrintOut(handle, "%30s%30d\n", "mi_sys_directbufwrapper_heap", CamOsAtomicRead(&pstDirectBufWrapperHeap->refcnt));

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_DirectBufWrapper_Heap_ProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    return MI_ERR_SYS_FAILED;
}

mi_sys_Allocator_t *mi_sys_directbufwrapper_heap_allocator_create(void)
{
    MI_SYS_IMPL_DirectBufWrapperHeap_t *pstDirectBufWrapperHeap;
    mi_sys_Allocator_t *pstAllocator;
    mi_sys_cust_heap_ops_t stOps;

    pstDirectBufWrapperHeap = CamOsMemAlloc(sizeof(*pstDirectBufWrapperHeap));
    if (!pstDirectBufWrapperHeap)
    {
        DBG_ERR(135, "Run outof memory in %s.\n", __FUNCTION__);
        return NULL;
    }

    memset(pstDirectBufWrapperHeap, 0, sizeof(*pstDirectBufWrapperHeap));
    pstDirectBufWrapperHeap->u32MagicNumber = __MI_SYS_DIRECTBUFWRAPPER_HEAP_MAGIC__;
    CamOsAtomicSet(&pstDirectBufWrapperHeap->refcnt, 0);

    strcpy(pstDirectBufWrapperHeap->current_heap_name, "mi_sys_directbufwrapper_heap");

    memset(&stOps, 0, sizeof(stOps));
    stOps.alloc_cust_dma = _MI_SYS_DirectBufWrapper_Heap_Alloc;
    stOps.free_cust_dma = _MI_SYS_DirectBufWrapper_Heap_Free;
    stOps.on_destroy_cust_heap = _MI_SYS_DirectBufWrapper_Heap_Destory;

    stOps.procfs_dump_attr = _MI_SYS_DirectBufWrapper_Heap_ProcDumpAttr;
    stOps.procfs_exec_cmd = _MI_SYS_DirectBufWrapper_Heap_ProcExecCmd;

    pstAllocator = mi_sys_cust_allocator_create("mi_sys_directbufwrapper_heap", &stOps, pstDirectBufWrapperHeap);
    if (!pstAllocator)
    {
        DBG_ERR(154, "Failed to create mi_sys_directbufwrapper_heap in %s.\n", __FUNCTION__);
        CamOsMemRelease(pstDirectBufWrapperHeap);
        return NULL;
    }

    DBG_INFO(159, "Success to create mi_sys_directbufwrapper_heap in %s\n", __FUNCTION__);

    return pstAllocator;
}
