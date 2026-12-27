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
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_ringbuf_cust_heap.h"
#include "mi_sys_buf_mgr.h"
#include "sys_macros.h"

#define __MI_SYS_RING_HEAP_MAGIC__ 0x52494e47

#define MI_SYS_RING_ALIGN_UP(x, align) (((x)-1 + (align)) / (align) * (align))

static MI_PHY _MI_SYS_RINGBUF_HeapAlloc(unsigned long *p_size_to_alloc, void *private_data, const char *name)
{
    MI_PHY                 phyAddr     = 0;
    MI_SYS_RINGBUF_Heap_t *pstRingHeap = (MI_SYS_RINGBUF_Heap_t *)private_data;

    MI_SYS_BUG_ON(40, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    if (pstRingHeap->u32HeapSize && !pstRingHeap->phyAddr)
    {
        g_miSysInternalApis.mi_sys_MmaAlloc((MI_U8 *)pstRingHeap->au8HeapName, (MI_U8 *)pstRingHeap->au8CurrentHeapName,
                         pstRingHeap->u32HeapSize, &phyAddr);
        pstRingHeap->phyAddr = phyAddr;
    }
    *p_size_to_alloc = pstRingHeap->u32HeapSize;
    if (!pstRingHeap->phyAddr)
    {
        DBG_ERR(51, "Failed to alloc ring heap in %s.\n", __FUNCTION__);
        return phyAddr;
    }
    CamOsAtomicIncReturn(&pstRingHeap->refcnt);
    return CamOsMemMiuToPhys(pstRingHeap->phyAddr);
}

static void _MI_SYS_RINGBUF_HeapFree(MI_PHY cpu_bus_addr, void *private_data)
{
    int                    refval;
    MI_SYS_RINGBUF_Heap_t *pstRingHeap = (MI_SYS_RINGBUF_Heap_t *)private_data;

    MI_SYS_BUG_ON(62, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    refval = CamOsAtomicDecReturn(&pstRingHeap->refcnt);
    MI_SYS_BUG_ON(66, refval < 0);
}

static void _MI_SYS_RINGBUF_HeapDestroy(void *private_data)
{
    MI_SYS_RINGBUF_Heap_t *pstRingHeap = (MI_SYS_RINGBUF_Heap_t *)private_data;

    MI_SYS_BUG_ON(72, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    MI_SYS_BUG_ON(74, CamOsAtomicRead(&pstRingHeap->refcnt) != 0);
    if (pstRingHeap->u32HeapSize)
    {
        g_miSysInternalApis.mi_sys_MmaFree(pstRingHeap->phyAddr);
        pstRingHeap->phyAddr     = 0;
        pstRingHeap->u32HeapSize = 0;
    }
    CamOsMemRelease(pstRingHeap);
}

static void _MI_SYS_RINGBUF_HeapPreModifyBufConf(MI_SYS_BufConf_t *pstBufConfOrg,
                                                        MI_SYS_BufConf_t *pstBufConfToUse,
                                                        MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                        void *private_data)
{
    MI_SYS_RINGBUF_Heap_t *pstRingHeap = (MI_SYS_RINGBUF_Heap_t *)private_data;
    MI_U16                 u16BufVAlignment;

    MI_SYS_BUG_ON(87, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    MI_SYS_BUG_ON(88, !pstBufExtraConf);
    CamOsMemcpy(pstBufConfToUse, pstBufConfOrg, sizeof(MI_SYS_BufConf_t));
    if (!pstRingHeap->u32HeapSize)
    {
        MI_SYS_BufConf_t stBufConfig;

        CamOsMemcpy(&stBufConfig, pstBufConfOrg, sizeof(MI_SYS_BufConf_t));
        u16BufVAlignment                  = pstBufExtraConf->u16BufVAlignment ? pstBufExtraConf->u16BufVAlignment : 2;
        pstBufExtraConf->u16BufVAlignment = u16BufVAlignment;
        if (pstBufConfOrg->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            stBufConfig.stFrameCfg.u16Height = MI_SYS_RING_ALIGN_UP(pstRingHeap->u16RingLineCount, u16BufVAlignment);
            stBufConfig.stFrameCfg.u16Width  = pstRingHeap->u16MaxWidth;
        }
        else
        {
            stBufConfig.stFbcCfg.u16Width              = pstRingHeap->u16MaxWidth;
            stBufConfig.stFbcCfg.u16Height             = pstRingHeap->u16MaxHeight;
            stBufConfig.stFbcCfg.u16RingHeapTotalLines = pstRingHeap->u16RingLineCount;
        }
        pstRingHeap->u32HeapSize = MI_SYS_BUF_MgrGetSize(&stBufConfig, pstBufExtraConf, &pstRingHeap->stFrameDataInfo, 0);
    }
}

static void _MI_SYS_RINGBUF_HeapPreFree(mi_sys_BufferAllocation_t *pstAllocation, void *private_data)
{
}

void MI_SYS_RINGBUF_HeapPostModifyBufConf(MI_SYS_BufConf_t *pstBufConfOrg, MI_SYS_BufConf_t *pstBufConfModified,
                                           MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                           mi_sys_BufferAllocation_t *pstAllocation, void *private_data)
{
    MI_SYS_RINGBUF_Heap_t *pstRingHeap = (MI_SYS_RINGBUF_Heap_t *)private_data;
    MI_U16                 u16BufVAlignment;

    MI_SYS_BUG_ON(129, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    MI_SYS_BUG_ON(130, !pstBufExtraConf);

    u16BufVAlignment = pstBufExtraConf->u16BufVAlignment ? pstBufExtraConf->u16BufVAlignment : 2;

    pstAllocation->stBufInfo.stFrameData.ePhylayoutType           = RINGBUF_FRAME_DATA;
    pstAllocation->stBufInfo.stFrameData.u16RingBufRealTotalHeight = pstBufConfOrg->stFrameCfg.u16Height;

    MI_SYS_BUG_ON(138, pstRingHeap->u16LastAllocationStartLine >= pstRingHeap->u16RingLineCount);
    pstRingHeap->u16LastAllocationStartLine =
        MI_SYS_RING_ALIGN_UP(pstRingHeap->u16LastAllocationStartLine + pstAllocation->stBufInfo.stFrameData.u16RingBufRealTotalHeight,
                             u16BufVAlignment)
        % pstRingHeap->u16RingLineCount;
}

void _MI_SYS_RINGBUF_HeapFillBufInfo(MI_SYS_BufConf_t *pstBufConfOrg, MI_PHY phyAddr, MI_U32 u32Size,
                                            mi_sys_BufferAllocation_t *pstAllocation, void *private_data,
                                            mi_sys_BufFrameSpecial_t *pstFrameDataInfo)
{
    MI_SYS_RINGBUF_Heap_t *pstRingHeap = (MI_SYS_RINGBUF_Heap_t *)private_data;

    MI_SYS_BUG_ON(152, !pstRingHeap || pstRingHeap->u32MagicNumber != __MI_SYS_RING_HEAP_MAGIC__);
    MI_SYS_BUF_MgrFillHwRingBufinfo(&pstAllocation->stBufInfo, pstBufConfOrg, phyAddr, u32Size,
                                    &pstRingHeap->stFrameDataInfo);
    if (!pstRingHeap->bUseRingHeapStride)
    {
        if (pstBufConfOrg->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            if (pstFrameDataInfo->u32Stride[0])
            {
                pstAllocation->stBufInfo.stFrameData.u32Stride[0] = pstFrameDataInfo->u32Stride[0];
                if (pstFrameDataInfo->u32Stride[1])
                {
                    pstAllocation->stBufInfo.stFrameData.u32Stride[1] = pstFrameDataInfo->u32Stride[1];
                    if (pstFrameDataInfo->u32Stride[2])
                    {
                        pstAllocation->stBufInfo.stFrameData.u32Stride[2] = pstFrameDataInfo->u32Stride[2];
                    }
                }
            }
        }
        else if (pstBufConfOrg->eBufType == E_MI_SYS_BUFDATA_FBC && pstBufConfOrg->stFbcCfg.eCompressMode == 6)
        {
            if (pstFrameDataInfo->u32Stride[0])
            {
                pstAllocation->stBufInfo.stFbcData.u32Stride[0] = pstFrameDataInfo->u32Stride[0];
                if (pstFrameDataInfo->u32Stride[1])
                {
                    pstAllocation->stBufInfo.stFbcData.u32Stride[1] = pstFrameDataInfo->u32Stride[1];
                }
            }
        }
    }
}

static void *_MI_SYS_RINGBUF_HeapMapUser(MI_PHY cpu_bus_addr, void *private_data)
{
    return NULL;
}

static void _MI_SYS_RINGBUF_HeapUnmapUser(MI_PHY cpu_bus_addr, void *private_data)
{
}

mi_sys_Allocator_t *MI_SYS_RINGBUF_RingHeapAllocatorCreate(const char *heap_name, const char *name_of_heap_to_create,
                                                     MI_SYS_RINGBUF_RingConfig_t *pstRingConfig)
{
    MI_SYS_RINGBUF_Heap_t *  pstRingHeap;
    MI_SYS_ADAPTOR_HeapOps_t stOps;
    mi_sys_Allocator_t *     pstAllocator;

    pstRingHeap = CamOsMemAlloc(sizeof(MI_SYS_RINGBUF_Heap_t));
    if (!pstRingHeap)
    {
        DBG_ERR(203, "Run outof memory in %s.\n", __FUNCTION__);
        return NULL;
    }
    CamOsMemset(pstRingHeap, 0, sizeof(MI_SYS_RINGBUF_Heap_t));

    if (name_of_heap_to_create && name_of_heap_to_create[0])
    {
        CamOsStrncpy(pstRingHeap->au8CurrentHeapName, name_of_heap_to_create, sizeof(pstRingHeap->au8CurrentHeapName));
        pstRingHeap->au8CurrentHeapName[sizeof(pstRingHeap->au8CurrentHeapName) - 1] = 0;
    }
    if (heap_name && heap_name[0] && CamOsStrlen(heap_name) < (int)sizeof(pstRingHeap->au8HeapName))
    {
        CamOsStrncpy(pstRingHeap->au8HeapName, heap_name, CamOsStrlen(heap_name) + 1);
        pstRingHeap->au8HeapName[sizeof(pstRingHeap->au8HeapName) - 1] = 0;
    }

    pstRingHeap->u32MagicNumber = __MI_SYS_RING_HEAP_MAGIC__;
    CamOsAtomicSet(&pstRingHeap->refcnt, 0);
    pstRingHeap->u16MaxWidth                = pstRingConfig->u16MaxWidth;
    pstRingHeap->u16MaxHeight               = pstRingConfig->u16MaxHeight;
    pstRingHeap->u16RingLineCount           = pstRingConfig->u16RingLineCnt;
    pstRingHeap->u16OrigRingLineCount       = pstRingConfig->u16RingLineCnt;
    pstRingHeap->u16LastAllocationStartLine = 0;

    CamOsMemset(&stOps, 0, sizeof(stOps));
    stOps.alloc_cust_dma             = _MI_SYS_RINGBUF_HeapAlloc;
    stOps.free_cust_dma              = _MI_SYS_RINGBUF_HeapFree;
    stOps.on_destroy_cust_heap       = _MI_SYS_RINGBUF_HeapDestroy;
    stOps.on_allocation_PreFree      = _MI_SYS_RINGBUF_HeapPreFree;
    stOps.on_alloc_PreModifyBufConf  = _MI_SYS_RINGBUF_HeapPreModifyBufConf;
    stOps.on_alloc_FillBufInfo       = _MI_SYS_RINGBUF_HeapFillBufInfo;
    stOps.unmap_user                 = _MI_SYS_RINGBUF_HeapUnmapUser;
    stOps.map_user                   = _MI_SYS_RINGBUF_HeapMapUser;

    pstAllocator = MI_SYS_ADAPTOR_AllocatorCreate(name_of_heap_to_create, &stOps, pstRingHeap);
    if (!pstAllocator)
    {
        DBG_ERR(241, "Failed to create ring heap %s in %s.\n", name_of_heap_to_create, __FUNCTION__);
        CamOsMemRelease(pstRingHeap);
        return NULL;
    }
    DBG_INFO(246, "Success to create ring heap %s in %s\n", name_of_heap_to_create, __FUNCTION__);
    return pstAllocator;
}
