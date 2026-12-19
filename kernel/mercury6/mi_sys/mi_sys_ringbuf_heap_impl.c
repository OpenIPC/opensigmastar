#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_sys_cust_heap_impl.h"
#include "mi_sys_mma_heap_impl.h"
#include "mi_sys_debug.h"

#define __MI_SYS_RING_HEAP_MAGIC__ 0x52494e47

#define ALIGN_UP(x, align) (((x) + ((align) - 1)) / (align) * (align))

typedef struct MI_SYS_IMPL_RingHeap_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32RingLineCount;
    MI_U32 u32OrigRingLineCount;
    MI_U32 u32LastAllocationStartLine;
    MI_SYS_BufferAllocation_t *last_mma_allocation;
    unsigned long last_mma_allocation_size;
    CamOsAtomic_t refcnt;
    char backend_mma_heap_name[32];
    char current_heap_name[32];
} MI_SYS_IMPL_RingHeap_t;

MI_PHY _MI_SYS_Ring_Heap_Alloc(long unsigned int *p_size_to_alloc, void *private_data, const char *name)
{
    MI_SYS_IMPL_RingHeap_t *pstRingHeap = (MI_SYS_IMPL_RingHeap_t *)private_data;

    MI_SYS_BUG_ON(51, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);

    MI_SYS_BUG_ON(53, pstRingHeap->last_mma_allocation_size && !pstRingHeap->last_mma_allocation);
    MI_SYS_BUG_ON(54, !pstRingHeap->last_mma_allocation_size && pstRingHeap->last_mma_allocation);
    MI_SYS_BUG_ON(55, !pstRingHeap->u32RingLineCount || pstRingHeap->u32LastAllocationStartLine >= pstRingHeap->u32RingLineCount);

    MI_SYS_BUG_ON(57, !*p_size_to_alloc);

    if (pstRingHeap->last_mma_allocation_size != *p_size_to_alloc)
    {
        MI_SYS_BufConf_t bufConfig;
        MI_PHY phyAddr;

        if (pstRingHeap->last_mma_allocation_size)
        {
            MI_SYS_BUG_ON(60, pstRingHeap->last_mma_allocation == NULL);
            mi_sys_PrivateDevChnHeapFree(g_hSysDrv, 0, pstRingHeap->last_mma_allocation->stBufInfo.stRawData.phyAddr);
            pstRingHeap->last_mma_allocation = NULL;
            pstRingHeap->last_mma_allocation_size = 0;
        }

        memset(&bufConfig, 0, sizeof(bufConfig));
        bufConfig.stRawCfg.u32Size = *p_size_to_alloc;

        MI_SYS_BUG_ON(75, pstRingHeap->last_mma_allocation);
        mi_sys_PrivateDevChnHeapAlloc(g_hSysDrv, 0, NULL, (MI_U8 *)"RingHeapAlloc", *p_size_to_alloc, &phyAddr, FALSE);
        pstRingHeap->last_mma_allocation = mi_sys_mma_find_allocation_by_pa(phyAddr);
        if (!pstRingHeap->last_mma_allocation)
            goto alloc_failed;

        pstRingHeap->u32LastAllocationStartLine = 0;
        pstRingHeap->last_mma_allocation_size = *p_size_to_alloc;
    }

    CamOsAtomicIncReturn(&pstRingHeap->refcnt);
    return mi_sys_Miu2Cpu_BusAddr(pstRingHeap->last_mma_allocation->stBufInfo.stRawData.phyAddr);

alloc_failed:
    DBG_ERR(91, "Failed to alloc HW Ring buf from %s\n", pstRingHeap->current_heap_name);
    return 0;
}

static inline void _MI_SYS_Ring_Heap_Free(MI_PHY cpu_bus_addr, void *private_data)
{
    MI_SYS_IMPL_RingHeap_t *pstRingHeap = (MI_SYS_IMPL_RingHeap_t *)private_data;
    int refval;

    MI_SYS_BUG_ON(99, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);

    refval = CamOsAtomicDecReturn(&pstRingHeap->refcnt);

    MI_SYS_BUG_ON(103, refval < 0);
}

static void _MI_SYS_Ring_Heap_Destroy(void *private_data)
{
    MI_SYS_IMPL_RingHeap_t *pstRingHeap = (MI_SYS_IMPL_RingHeap_t *)private_data;

    MI_SYS_BUG_ON(109, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);

    MI_SYS_BUG_ON(111, CamOsAtomicRead(&pstRingHeap->refcnt) != 0);
    if (pstRingHeap->last_mma_allocation_size)
    {
        MI_SYS_BUG_ON(114, pstRingHeap->last_mma_allocation == NULL);
        mi_sys_PrivateDevChnHeapFree(g_hSysDrv, 0, pstRingHeap->last_mma_allocation->stBufInfo.stRawData.phyAddr);
        pstRingHeap->last_mma_allocation = NULL;
        pstRingHeap->last_mma_allocation_size = 0;
    }

    MI_SYS_POISON_MEM(120, pstRingHeap);
    CamOsMemRelease(pstRingHeap);
}

static void _MI_SYS_Ring_Heap_PreModifyBufConf(MI_SYS_BufConf_t *pstBufConfOrg, MI_SYS_BufConf_t *pstBufConfToUse, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, void *private_data)
{
    MI_SYS_IMPL_RingHeap_t *pstRingHeap = (MI_SYS_IMPL_RingHeap_t *)private_data;
    MI_U16 u16BufVAlignment;

    MI_SYS_BUG_ON(128, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);

    MI_SYS_BUG_ON(130, pstBufConfOrg->eBufType != E_MI_SYS_BUFDATA_FRAME);
    MI_SYS_BUG_ON(131, !pstBufExtraConf);

    memcpy(pstBufConfToUse, pstBufConfOrg, sizeof(MI_SYS_BufConf_t));

    u16BufVAlignment = pstBufExtraConf->u16BufVAlignment;
    if (u16BufVAlignment == 0)
        u16BufVAlignment = 2;

    if (pstBufConfToUse->stFrameCfg.u16Height > pstRingHeap->u32OrigRingLineCount)
    {
        MI_U32 u32Ratio = pstBufConfToUse->stFrameCfg.u16Height / pstRingHeap->u32OrigRingLineCount;

        pstRingHeap->u32RingLineCount = ALIGN_UP(pstBufConfToUse->stFrameCfg.u16Height, u16BufVAlignment) / u32Ratio;
        if (pstBufConfToUse->stFrameCfg.u16Height % pstRingHeap->u32RingLineCount)
        {
            DBG_ERR(146, "Height[%u] RingLineCount[%u] will cause start line become non zero value, please check\n",
                    pstBufConfToUse->stFrameCfg.u16Height, pstRingHeap->u32OrigRingLineCount);
        }
    }
    else if (pstBufConfToUse->stFrameCfg.u16Height == pstRingHeap->u32OrigRingLineCount)
    {
        pstRingHeap->u32RingLineCount = ALIGN_UP(pstBufConfToUse->stFrameCfg.u16Height, u16BufVAlignment);
    }
    else
    {
        DBG_ERR(156, "frame height[%u] is smaller than ring line count[%u]\n",
                pstBufConfToUse->stFrameCfg.u16Height, pstRingHeap->u32OrigRingLineCount);
    }

    pstBufConfToUse->stFrameCfg.u16Height = pstRingHeap->u32RingLineCount;
}

static void _MI_SYS_Ring_Heap_PostModifyBufConf(MI_SYS_BufConf_t *pstBufConfOrg, MI_SYS_BufConf_t *pstBufConfModified, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_BufferAllocation_t *pstAllocation, void *private_data)
{
    MI_SYS_IMPL_RingHeap_t *pstRingHeap = (MI_SYS_IMPL_RingHeap_t *)private_data;
    MI_U16 u16BufVAlignment;

    MI_SYS_BUG_ON(168, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    MI_SYS_BUG_ON(169, !pstBufExtraConf);

    u16BufVAlignment = pstBufExtraConf->u16BufVAlignment;
    if (u16BufVAlignment == 0)
        u16BufVAlignment = 2;

    pstAllocation->stBufInfo.stFrameData.ePhylayoutType = RINGBUF_FRAME_DATA;
    pstAllocation->stBufInfo.stFrameData.u16RingBufRealTotalHeight = pstBufConfOrg->stFrameCfg.u16Height;
    pstAllocation->stBufInfo.stFrameData.u16RingBufStartLine = pstRingHeap->u32LastAllocationStartLine;

    MI_SYS_BUG_ON(178, pstRingHeap->u32LastAllocationStartLine >= pstRingHeap->u32RingLineCount);
    pstRingHeap->u32LastAllocationStartLine =
        ALIGN_UP(pstRingHeap->u32LastAllocationStartLine + pstBufConfOrg->stFrameCfg.u16Height, u16BufVAlignment)
        % pstRingHeap->u32RingLineCount;
}

static void _MI_SYS_Ring_Heap_PreFree(MI_SYS_BufferAllocation_t *pstAllocation, void *private_data)
{
}

MI_S32 _MI_SYS_Ring_Heap_ProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    mi_sys_cust_allocator_t *pst_sysmem_allocator = (mi_sys_cust_allocator_t *)private;
    MI_SYS_IMPL_RingHeap_t *heap;

    MI_SYS_BUG_ON(196, !pst_sysmem_allocator);
    heap = (MI_SYS_IMPL_RingHeap_t *)pst_sysmem_allocator->pCustPrivateData;

    handle.OnPrintOut(handle, "%30s%30s%30s\n", "current_heap_name", "backend_mma_heap_name", "last_mma_allocation");
    handle.OnPrintOut(handle, "%30s%30s%30p\n", heap->current_heap_name, heap->backend_mma_heap_name, heap->last_mma_allocation);
    handle.OnPrintOut(handle, "%30s%30s%30s%30s\n", "MagicNumber", "RingLineCount", "last_mma_allocation_size", "LastAllocationStartLine");
    handle.OnPrintOut(handle, "%30x%30d%30d%30d\n", heap->u32MagicNumber, heap->u32RingLineCount,
                      heap->last_mma_allocation_size, heap->u32LastAllocationStartLine);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_Ring_HeapProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    return MI_ERR_SYS_FAILED;
}

mi_sys_Allocator_t *mi_sys_ringheap_allocator_create(const char *name_of_heap_to_create, const char *backend_mma_heap_name, MI_U32 u32RingLineCount)
{
    MI_SYS_IMPL_RingHeap_t *pstRingHeap;
    mi_sys_cust_heap_ops_t stOps;
    mi_sys_Allocator_t *pstAllocator;

    if (!name_of_heap_to_create || strlen(name_of_heap_to_create) >= sizeof(pstRingHeap->current_heap_name)
        || (backend_mma_heap_name && strlen(backend_mma_heap_name) >= sizeof(pstRingHeap->backend_mma_heap_name)))
    {
        DBG_ERR(233, "invalid input heap name in %s.\n", __FUNCTION__);
        return NULL;
    }

    if (u32RingLineCount == 0 || u32RingLineCount >= 4096)
    {
        DBG_ERR(238, "invalid ring count %u in %s.\n", u32RingLineCount, __FUNCTION__);
        return NULL;
    }

    pstRingHeap = CamOsMemAlloc(sizeof(MI_SYS_IMPL_RingHeap_t));
    if (!pstRingHeap)
    {
        DBG_ERR(244, "Run outof memory in %s.\n", __FUNCTION__);
        return NULL;
    }

    strcpy(pstRingHeap->current_heap_name, name_of_heap_to_create);
    if (backend_mma_heap_name)
        strcpy(pstRingHeap->backend_mma_heap_name, backend_mma_heap_name);
    else
        pstRingHeap->backend_mma_heap_name[0] = 0;

    pstRingHeap->u32MagicNumber = __MI_SYS_RING_HEAP_MAGIC__;
    pstRingHeap->u32RingLineCount = u32RingLineCount;
    pstRingHeap->u32OrigRingLineCount = u32RingLineCount;
    pstRingHeap->u32LastAllocationStartLine = 0;
    pstRingHeap->last_mma_allocation = NULL;
    pstRingHeap->last_mma_allocation_size = 0;
    CamOsAtomicSet(&pstRingHeap->refcnt, 0);

    memset(&stOps, 0, sizeof(stOps));
    stOps.alloc_cust_dma = _MI_SYS_Ring_Heap_Alloc;
    stOps.free_cust_dma = _MI_SYS_Ring_Heap_Free;
    stOps.on_destroy_cust_heap = _MI_SYS_Ring_Heap_Destroy;
    stOps.on_alloc_PreModifyBufConf = _MI_SYS_Ring_Heap_PreModifyBufConf;
    stOps.on_alloc_PostFillBufInfo = _MI_SYS_Ring_Heap_PostModifyBufConf;
    stOps.on_allocation_PreFree = _MI_SYS_Ring_Heap_PreFree;
    stOps.procfs_dump_attr = _MI_SYS_Ring_Heap_ProcDumpAttr;
    stOps.procfs_exec_cmd = _MI_SYS_Ring_HeapProcExecCmd;

    pstAllocator = mi_sys_cust_allocator_create(name_of_heap_to_create, &stOps, pstRingHeap);
    if (!pstAllocator)
    {
        DBG_ERR(278, "Failed to create ring heap %s in %s.\n", name_of_heap_to_create, __FUNCTION__);
        CamOsMemRelease(pstRingHeap);
        return NULL;
    }

    DBG_INFO(283, "Success to create ring heap %s in %s\n\t  ringcount%u.\n", name_of_heap_to_create, __FUNCTION__, u32RingLineCount);
    return pstAllocator;
}
