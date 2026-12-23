#include <linux/kernel.h>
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
#include "mi_sys_ringbuf_cust_heap.h"
#include "mi_sys_common.h"

#define __MI_SYS_RING_HEAP_MAGIC__ 0x52494e47

#define MI_SYS_RING_ALIGN_UP(x, align) (((x) + ((align)-1)) / (align) * (align))

struct MI_SYS_Ringbuf_Heap_s
{
    MI_U32                    u32MagicNumber;
    MI_U32                    u32HeapSize;
    MI_PHY                    phyAddr;
    MI_U32                    u16RingLineCount;
    MI_U32                    u16OrigRingLineCount;
    MI_U32                    u16LastAllocationStartLine;
    MI_U16                    u16MaxWidth;
    MI_U16                    u16MaxHeight;
    MI_SYS_Buf_FrameSpecial_t stFrameDataInfo;
    char                      current_heap_name[32];
    char                      heap_name[32];
    CamOsAtomic_t             refcnt;
};

typedef struct MI_SYS_Ringbuf_Heap_s MI_SYS_Ringbuf_Heap_t;

inline void _MI_SYS_Ringbuf_HeapFillBufInfo(MI_SYS_BufConf_t *pstBufConfOrg, MI_PHY phyAddr, MI_U32 u32Size,
                                            MI_SYS_BufferAllocation_t *pstAllocation, void *private_data,
                                            MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);

static MI_PHY _MI_SYS_Ringbuf_HeapAlloc(unsigned long *p_size_to_alloc, void *private_data, const char *name)
{
    MI_PHY                 phyAddr     = 0;
    MI_SYS_Ringbuf_Heap_t *pstRingHeap = (MI_SYS_Ringbuf_Heap_t *)private_data;

    MI_SYS_BUG_ON(56, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    if (pstRingHeap->u32HeapSize && !pstRingHeap->phyAddr)
    {
        mi_sys_MMA_Alloc((MI_U8 *)pstRingHeap->heap_name, (MI_U8 *)pstRingHeap->current_heap_name,
                         pstRingHeap->u32HeapSize, &phyAddr);
        pstRingHeap->phyAddr = phyAddr;
    }
    *p_size_to_alloc = pstRingHeap->u32HeapSize;
    if (!pstRingHeap->phyAddr)
    {
        return 0;
    }
    CamOsAtomicIncReturn(&pstRingHeap->refcnt);
    return mi_sys_Miu2Cpu_BusAddr(pstRingHeap->phyAddr);
}

static inline void _MI_SYS_Ringbuf_HeapFree(MI_PHY cpu_bus_addr, void *private_data)
{
    int                    refval;
    MI_SYS_Ringbuf_Heap_t *pstRingHeap = (MI_SYS_Ringbuf_Heap_t *)private_data;

    MI_SYS_BUG_ON(73, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    refval = CamOsAtomicDecReturn(&pstRingHeap->refcnt);
    MI_SYS_BUG_ON(77, refval < 0);
}

static inline void _MI_SYS_Ringbuf_HeapDestroy(void *private_data)
{
    MI_SYS_Ringbuf_Heap_t *pstRingHeap = (MI_SYS_Ringbuf_Heap_t *)private_data;

    MI_SYS_BUG_ON(83, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    MI_SYS_BUG_ON(85, CamOsAtomicRead(&pstRingHeap->refcnt) != 0);
    if (pstRingHeap->u32HeapSize)
    {
        mi_sys_MMA_Free(pstRingHeap->phyAddr);
        pstRingHeap->u32HeapSize = 0;
        pstRingHeap->phyAddr     = 0;
    }
    MI_SYS_FILL_LINE_NUM(92, pstRingHeap, sizeof(MI_SYS_Ringbuf_Heap_t));
    CamOsMemRelease(pstRingHeap);
}

static inline void _MI_SYS_Ringbuf_HeapPreModifyBufConf(MI_SYS_BufConf_t *pstBufConfOrg,
                                                        MI_SYS_BufConf_t *pstBufConfToUse,
                                                        MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                        void *private_data)
{
    MI_SYS_Ringbuf_Heap_t *pstRingHeap = (MI_SYS_Ringbuf_Heap_t *)private_data;
    MI_U16                 u16BufVAlignment;

    MI_SYS_BUG_ON(100, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    memcpy(pstBufConfToUse, pstBufConfOrg, sizeof(MI_SYS_BufConf_t));
    if (!pstRingHeap->u32HeapSize)
    {
        MI_SYS_BufConf_t stBufConfig;

        memcpy(&stBufConfig, pstBufConfOrg, sizeof(MI_SYS_BufConf_t));
        u16BufVAlignment = pstBufExtraConf->u16BufVAlignment;
        if (!u16BufVAlignment)
        {
            u16BufVAlignment = 2;
        }
        if (pstBufConfOrg->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            stBufConfig.stFrameCfg.u16Width  = pstRingHeap->u16MaxWidth;
            stBufConfig.stFrameCfg.u16Height = MI_SYS_RING_ALIGN_UP(pstRingHeap->u16RingLineCount, u16BufVAlignment);
        }
        else
        {
            stBufConfig.stFbcCfg.u16Width              = pstRingHeap->u16MaxWidth;
            stBufConfig.stFbcCfg.u16Height             = pstRingHeap->u16MaxHeight;
            stBufConfig.stFbcCfg.u16RingHeapTotalLines = pstRingHeap->u16RingLineCount;
        }
        pstRingHeap->u32HeapSize = MI_SYS_Buf_MgrGetSize(&stBufConfig, pstBufExtraConf, &pstRingHeap->stFrameDataInfo);
    }
}

static void _MI_SYS_Ringbuf_HeapPreFree(MI_SYS_BufferAllocation_t *pstAllocation, void *private_data)
{
}

void _MI_SYS_Ringbuf_HeapPostModifyBufConf(MI_SYS_BufConf_t *pstBufConfOrg, MI_SYS_BufConf_t *pstBufConfModified,
                                           MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                           MI_SYS_BufferAllocation_t *pstAllocation, void *private_data)
{
    MI_SYS_Ringbuf_Heap_t *pstRingHeap = (MI_SYS_Ringbuf_Heap_t *)private_data;
    MI_U16                 u16BufVAlignment;

    MI_SYS_BUG_ON(140, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    MI_SYS_BUG_ON(141, !pstBufExtraConf);

    u16BufVAlignment = pstBufExtraConf->u16BufVAlignment;
    if (!u16BufVAlignment)
    {
        u16BufVAlignment = 2;
    }

    pstAllocation->stBufInfo.stFrameData.ePhylayoutType           = RINGBUF_FRAME_DATA;
    pstAllocation->stBufInfo.stFrameData.u16RingBufRealTotalHeight = pstBufConfOrg->stFrameCfg.u16Height;
    pstAllocation->stBufInfo.stFrameData.u16RingBufStartLine      = pstRingHeap->u16LastAllocationStartLine;

    MI_SYS_BUG_ON(150, pstRingHeap->u16LastAllocationStartLine >= pstRingHeap->u16RingLineCount);
    pstRingHeap->u16LastAllocationStartLine =
        MI_SYS_RING_ALIGN_UP(pstRingHeap->u16LastAllocationStartLine + pstBufConfOrg->stFrameCfg.u16Height,
                             u16BufVAlignment)
        % pstRingHeap->u16RingLineCount;
}

inline void _MI_SYS_Ringbuf_HeapFillBufInfo(MI_SYS_BufConf_t *pstBufConfOrg, MI_PHY phyAddr, MI_U32 u32Size,
                                            MI_SYS_BufferAllocation_t *pstAllocation, void *private_data,
                                            MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo)
{
    MI_SYS_Ringbuf_Heap_t *pstRingHeap = (MI_SYS_Ringbuf_Heap_t *)private_data;

    MI_SYS_BUG_ON(163, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    MI_SYS_Buf_MgrFillHwRingBufinfo(&pstAllocation->stBufInfo, pstBufConfOrg, phyAddr, u32Size,
                                    &pstRingHeap->stFrameDataInfo);
}

static void *_MI_SYS_Ringbuf_HeapMapUser(MI_PHY cpu_bus_addr, void *private_data)
{
    return NULL;
}

static void _MI_SYS_Ringbuf_HeapunMapUser(MI_PHY cpu_bus_addr, void *private_data)
{
}

static inline MI_S32 _MI_SYS_RingBuf_HeapProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    MI_SYS_Adaptor_Allocator_t *pstSysmemAllocator    = (MI_SYS_Adaptor_Allocator_t *)private;
    MI_SYS_Ringbuf_Heap_t *     pstRingBufWrapperHeap = (MI_SYS_Ringbuf_Heap_t *)pstSysmemAllocator->pCustPrivateData;

    MI_SYS_BUG_ON(189,
                  !pstRingBufWrapperHeap || pstRingBufWrapperHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);

    handle.OnPrintOut(handle, "%30s%30s%30s\n", "current_heap_name", "HeapSize", "AllocationCount");
    handle.OnPrintOut(handle, "%30s%30x%30d\n", pstRingBufWrapperHeap->current_heap_name,
                      pstRingBufWrapperHeap->u32HeapSize, CamOsAtomicRead(&pstRingBufWrapperHeap->refcnt));
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_RingBuf_HeapProcExecCmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info,
                                              void *private)
{
    return MI_ERR_SYS_FAILED;
}

mi_sys_Allocator_t *mi_sys_ringheap_allocator_create(const char *heap_name, const char *name_of_heap_to_create,
                                                     MI_SYS_RingConfig_t *pstRingConfig)
{
    MI_SYS_Ringbuf_Heap_t *  pstRingHeap;
    MI_SYS_Adaptor_HeapOps_t stOps;
    mi_sys_Allocator_t *     pstAllocator;

    pstRingHeap = CamOsMemAlloc(sizeof(MI_SYS_Ringbuf_Heap_t));
    if (!pstRingHeap)
    {
        DBG_ERR(221, "Run outof memory in %s.\n", __FUNCTION__);
        return NULL;
    }
    memset(pstRingHeap, 0, sizeof(MI_SYS_Ringbuf_Heap_t));

    if (name_of_heap_to_create && name_of_heap_to_create[0])
    {
        strncpy(pstRingHeap->current_heap_name, name_of_heap_to_create, sizeof(pstRingHeap->current_heap_name));
        pstRingHeap->current_heap_name[sizeof(pstRingHeap->current_heap_name) - 1] = 0;
    }
    if (heap_name && heap_name[0])
    {
        strcpy(pstRingHeap->heap_name, heap_name);
        pstRingHeap->heap_name[sizeof(pstRingHeap->heap_name) - 1] = 0;
    }

    pstRingHeap->u32MagicNumber = __MI_SYS_RING_HEAP_MAGIC__;
    CamOsAtomicSet(&pstRingHeap->refcnt, 0);
    pstRingHeap->u16MaxWidth                = pstRingConfig->u16MaxWidth;
    pstRingHeap->u16MaxHeight               = pstRingConfig->u16MaxHeight;
    pstRingHeap->u16RingLineCount           = pstRingConfig->u16RingLineCnt;
    pstRingHeap->u16OrigRingLineCount       = pstRingConfig->u16RingLineCnt;
    pstRingHeap->u16LastAllocationStartLine = 0;

    memset(&stOps, 0, sizeof(stOps));
    stOps.alloc_cust_dma             = _MI_SYS_Ringbuf_HeapAlloc;
    stOps.free_cust_dma              = _MI_SYS_Ringbuf_HeapFree;
    stOps.on_destroy_cust_heap       = _MI_SYS_Ringbuf_HeapDestroy;
    stOps.on_allocation_PreFree      = _MI_SYS_Ringbuf_HeapPreFree;
    stOps.on_alloc_PreModifyBufConf  = _MI_SYS_Ringbuf_HeapPreModifyBufConf;
    stOps.on_alloc_FillBufInfo       = _MI_SYS_Ringbuf_HeapFillBufInfo;
    stOps.map_user                   = _MI_SYS_Ringbuf_HeapMapUser;
    stOps.unmap_user                 = _MI_SYS_Ringbuf_HeapunMapUser;
    stOps.procfs_dump_attr           = _MI_SYS_RingBuf_HeapProcDumpAttr;
    stOps.procfs_exec_cmd            = _MI_SYS_RingBuf_HeapProcExecCmd;

    pstAllocator = MI_SYS_Adaptor_AllocatorCreate(name_of_heap_to_create, &stOps, pstRingHeap);
    if (!pstAllocator)
    {
        DBG_ERR(264, "Failed to create ring heap %s in %s.\n", name_of_heap_to_create, __FUNCTION__);
        CamOsMemRelease(pstRingHeap);
        return NULL;
    }
    return pstAllocator;
}
