#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_local.h"

#define MI_SYS_USR_MAP_REC_MAGIC 0x4d524543

#define MI_SYS_ALIGN_CACHELINE(size) \
    (((size) - 1 + CamOsGetCacheLineSize()) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize())

struct mi_sys_user_map_record_s
{
    struct CamOsHListNode_t hentry;
    MI_U32                  u32MagicNumber;
    void *                  key;
    struct file *           file;
    MI_BOOL                 bBoundChk;
    void *                  mapped_addr;
    long unsigned int       mapped_length;
    void *                  user_addr;
    long unsigned int       user_addr_len;
    MI_SYS_USER_MAP_CTX     usr_process_ctx;
    CamOsAtomic_t           ref_cnt;
};
typedef struct mi_sys_user_map_record_s mi_sys_user_map_record_t;

struct MI_SYS_MMAP_PARAM_s
{
    void *            key;
    long unsigned int vm_start;
    long unsigned int vm_end;
    long unsigned int content_map_offset;
    long unsigned int content_map_len;
    unsigned int      skip;
};
typedef struct MI_SYS_MMAP_PARAM_s MI_SYS_MMAP_PARAM_t;

CamOsTsem_t g_miSysUserMapHashSemphore;

static struct CamOsHListHead_t g_mi_sys_user_map_addr_hash[256];

MI_BOOL MI_SYS_Vma_Is_Va_Invalid(void *va, MI_U32 u32Size);
MI_BOOL MI_SYS_Is_KernVa_Invalid(void *va, MI_U32 u32Size);
void *  MI_SYS_Vma_DoGetTrueVa(void *vir_addr);
void *  MI_SYS_Vma_DoMapUser(MI_PHY cpu_bus_addr, MI_U32 total_len, MI_U32 b_cache);
void    MI_SYS_Vma_DoUnmapUser(void *vir_addr, MI_U32 total_len);
void    CamVmUnmapAliases(void);

MI_S32 MI_SYS_Vma_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe)
{
    MI_PHY cpuBusAddr;

    DBG_ENTER(69, "");
    if (!phyAddr || !u32Size || !ppVirtualAddress)
    {
        DBG_EXIT_ERR(84, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    cpuBusAddr = CamOsMemMiuToPhys(phyAddr);
    if (!CamOsStrncmp(mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")) && phyAddr >= 0x30000000)
    {
        cpuBusAddr = phyAddr + 0x100000000ULL;
    }

    *ppVirtualAddress = NULL;
    if (!g_mi_sys_internal_apis.mi_sys_PhyAddrIsInMmaHeapRange(phyAddr, u32Size))
    {
        DBG_EXIT_ERR(122, "MI_SYS_VmaCheckAddrRangeMapable failed\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    *ppVirtualAddress = MI_SYS_Vma_DoMapUser(cpuBusAddr, u32Size, bCaChe);
    if (!*ppVirtualAddress)
    {
        DBG_EXIT_ERR(129, "mmap fail\n");
        return MI_ERR_SYS_FAILED;
    }
    DBG_EXIT_OK(133, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    DBG_ENTER(154, "");
    if (!pVirtualAddress || !u32Size)
    {
        DBG_EXIT_ERR(159, "pVirtualAddress=%px , u32Size=%d\n", pVirtualAddress, u32Size);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!CamOsMemIsUserSpace(pVirtualAddress) && MI_SYS_Vma_Is_Va_Invalid(pVirtualAddress, u32Size))
    {
        DBG_WRN(170, "va:%px , u32Size :%d\n", pVirtualAddress, u32Size);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_Vma_DoUnmapUser(pVirtualAddress, u32Size);
    DBG_EXIT_OK(189, "");
    return MI_SUCCESS;
}

void *MI_SYS_Vma_DoGetTrueVa(void *vir_addr)
{
    return vir_addr;
}

MI_S32 MI_SYS_Vma_FlushInvCache(void *va, MI_U32 u32Size)
{
    void *vir_addr;

    DBG_ENTER(199, "");
    if (!va || !u32Size)
    {
        DBG_EXIT_ERR(204, "va:%px , u32Size :%d\n", va, u32Size);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    vir_addr = MI_SYS_Vma_DoGetTrueVa(va);
    if (!CamOsMemIsUserSpace(vir_addr))
    {
        if (!MI_SYS_Buf_GetCurUserMapCtx())
        {
            DBG_INFO(218, "va:%px , u32Size :%d\n", vir_addr, u32Size);
            return MI_SUCCESS;
        }
        if (MI_SYS_Vma_Is_Va_Invalid(vir_addr, u32Size))
        {
            DBG_EXIT_ERR(225, "va:%px , u32Size :%d\n", vir_addr, u32Size);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }
    else if (MI_SYS_Is_KernVa_Invalid(vir_addr, u32Size))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMemFlush(vir_addr, u32Size);
    DBG_EXIT_OK(251, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_MmapToUserVirAddr(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache)
{
    void **ppVirAddr;

    if (!pstBufRef || !pstBufRef->pstBufAllocation)
    {
        DBG_ERR(263, "Not allowed call _MI_SYS_MAP_MmapToUserVirAddr in realtime mode!\n");
        return MI_ERR_SYS_FAILED;
    }
    ppVirAddr = pstBufRef->pstBufAllocation->ops.map_user(pstBufRef->pstBufAllocation);
    if (!ppVirAddr)
    {
        DBG_ERR(271, "failed to map va for pid %d\n", MI_SYS_GetPid());
        return MI_ERR_SYS_FAILED;
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (bFlushCache && pstBufRef->bufinfo.stRawData.u32ContentSize)
        {
            MI_SYS_Vma_FlushInvCache(ppVirAddr[0], MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stRawData.u32ContentSize));
        }
        pstBufRef->bufinfo.stRawData.p64VirAddr = (MI_U32)ppVirAddr[0];
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.p64VirAddr = (MI_U32)ppVirAddr[0];
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_S32 i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            if (bFlushCache && pstSubPlane->u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache(ppVirAddr[i], MI_SYS_ALIGN_CACHELINE(pstSubPlane->u32BufSize));
            }
            pstSubPlane->p64VirAddr[0] = (MI_U32)ppVirAddr[i];
            if (ppVirAddr[i] && pstSubPlane->phyAddr[1])
            {
                pstSubPlane->p64VirAddr[1] =
                    (MI_U32)(ppVirAddr[i] + (MI_U32)(pstSubPlane->phyAddr[1] - pstSubPlane->phyAddr[0]));
            }
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        MI_SYS_FbcData_t *pstFbcData = &pstBufRef->bufinfo.stFbcData;

        if (pstFbcData->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            if (bFlushCache && pstFbcData->u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache(ppVirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstFbcData->u32BufSize + pstFbcData->u32FbcTableSize[0]
                                                                + pstFbcData->u32FbcTableSize[1]));
            }
            pstFbcData->p64VirAddr[0] = (MI_U32)ppVirAddr[0];
            if (ppVirAddr[0] && pstFbcData->phyAddr[1])
            {
                pstFbcData->p64VirAddr[1] =
                    (MI_U32)(ppVirAddr[0] + (MI_U32)(pstFbcData->phyAddr[1] - pstFbcData->phyAddr[0]));
            }
        }
    }
    else
    {
        MI_U32 u32Index = 0;

        if (pstBufRef->bInplaceProcess == TRUE)
        {
            u32Index = pstBufRef->u8DupMultiPlaneIndex;
        }
        if (bFlushCache && pstBufRef->bufinfo.stFrameData.u32BufSize)
        {
            MI_SYS_Vma_FlushInvCache(ppVirAddr[u32Index],
                                     MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameData.u32BufSize));
        }
        pstBufRef->bufinfo.stFrameData.p64VirAddr[0] = (MI_U32)ppVirAddr[u32Index];
        if (ppVirAddr[u32Index] && pstBufRef->bufinfo.stFrameData.phyAddr[1])
        {
            pstBufRef->bufinfo.stFrameData.p64VirAddr[1] =
                (MI_U32)(ppVirAddr[u32Index] + (MI_U32)(pstBufRef->bufinfo.stFrameData.phyAddr[1] - pstBufRef->bufinfo.stFrameData.phyAddr[0]));
            if (pstBufRef->bufinfo.stFrameData.phyAddr[2])
            {
                pstBufRef->bufinfo.stFrameData.p64VirAddr[2] =
                    (MI_U32)(ppVirAddr[u32Index] + (MI_U32)(pstBufRef->bufinfo.stFrameData.phyAddr[2] - pstBufRef->bufinfo.stFrameData.phyAddr[0]));
            }
        }
    }

    DBG_EXIT_OK(348, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_UnMmapUserVirAddr(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache)
{
    MI_S32 i;

    DBG_INFO(354, "pstBufRef:%px\n", pstBufRef);
    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (bFlushCache && pstBufRef->bufinfo.stRawData.u32BufSize)
        {
            MI_SYS_Vma_FlushInvCache((void *)(MI_U32)pstBufRef->bufinfo.stRawData.p64VirAddr,
                                     MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stRawData.u32BufSize));
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            if (bFlushCache && pstSubPlane->u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache((void *)(MI_U32)pstSubPlane->p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstSubPlane->u32BufSize));
            }
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        MI_SYS_FbcData_t *pstFbcData = &pstBufRef->bufinfo.stFbcData;

        if (pstFbcData->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            if (bFlushCache && pstFbcData->u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache((void *)(MI_U32)pstFbcData->p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstFbcData->u32BufSize + pstFbcData->u32FbcTableSize[0]
                                                                + pstFbcData->u32FbcTableSize[1]));
            }
        }
    }
    else
    {
        if (bFlushCache && pstBufRef->bufinfo.stFrameData.u32BufSize)
        {
            MI_SYS_Vma_FlushInvCache((void *)(MI_U32)pstBufRef->bufinfo.stFrameData.p64VirAddr[0],
                                     MI_SYS_ALIGN_CACHELINE(pstBufRef->bufinfo.stFrameData.u32BufSize));
        }
    }

    pstBufRef->pstBufAllocation->ops.unmap_user(pstBufRef->pstBufAllocation);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pstBufRef->bufinfo.stRawData.p64VirAddr = 0;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.p64VirAddr = 0;
        pstBufRef->bufinfo.stMetaData.p64VirAddr =
            (MI_U32)pstBufRef->pstBufAllocation->ops.vmap_kern(pstBufRef->pstBufAllocation);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0] = 0;
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[1] = 0;
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstBufRef->bufinfo.stFbcData.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            pstBufRef->bufinfo.stFbcData.p64VirAddr[0] = 0;
            pstBufRef->bufinfo.stFbcData.p64VirAddr[1] = 0;
        }
    }
    else
    {
        pstBufRef->bufinfo.stFrameData.p64VirAddr[0] = 0;
        pstBufRef->bufinfo.stFrameData.p64VirAddr[1] = 0;
        pstBufRef->bufinfo.stFrameData.p64VirAddr[2] = 0;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_MunmapBufToUser(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache)
{
    void * pVirAddr                                 = NULL;
    MI_U32 u32BufSize                               = 0;
    MI_U32 u32MultiBufSize[MI_SYS_MAX_SUB_PLANE_CNT] = {0};
    void * pMultiVirAddr[MI_SYS_MAX_SUB_PLANE_CNT]   = {NULL};
    MI_S32 i;

    DBG_INFO(448, "pstBufRef:%px\n", pstBufRef);
    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pVirAddr   = (void *)(MI_U32)pstBufRef->bufinfo.stRawData.p64VirAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pVirAddr   = (void *)(MI_U32)pstBufRef->bufinfo.stMetaData.p64VirAddr;
        u32BufSize = pstBufRef->bufinfo.stMetaData.u32Size;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            pMultiVirAddr[i] = (void *)(MI_U32)pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0];
            u32MultiBufSize[i] = pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize;
        }
    }
    else
    {
        pVirAddr   = (void *)(MI_U32)pstBufRef->bufinfo.stFrameData.p64VirAddr[0];
        u32BufSize = pstBufRef->bufinfo.stFrameData.u32BufSize;
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (!pMultiVirAddr[i])
            {
                DBG_ERR(483, "pMultiVirAddr[%d] == NULL\n", i);
                return MI_ERR_SYS_FAILED;
            }
            if (bFlushCache)
            {
                MI_SYS_Vma_FlushInvCache(pMultiVirAddr[i], MI_SYS_ALIGN_CACHELINE(u32MultiBufSize[i]));
            }
            MI_SYS_Vma_Munmap(pMultiVirAddr[i], MI_SYS_ALIGN_CACHELINE(u32MultiBufSize[i]));
        }
    }
    else
    {
        if (!pVirAddr)
        {
            DBG_ERR(498, "pVirAddr == NULL\n");
            return MI_ERR_SYS_FAILED;
        }
        if (bFlushCache)
        {
            MI_SYS_Vma_FlushInvCache(pVirAddr, MI_SYS_ALIGN_CACHELINE(u32BufSize));
        }
        MI_SYS_Vma_Munmap(pVirAddr, MI_SYS_ALIGN_CACHELINE(u32BufSize));
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pstBufRef->bufinfo.stRawData.p64VirAddr = 0;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.p64VirAddr = 0;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0] = 0;
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[1] = 0;
        }
    }
    else
    {
        pstBufRef->bufinfo.stFrameData.p64VirAddr[0] = 0;
        pstBufRef->bufinfo.stFrameData.p64VirAddr[1] = 0;
        pstBufRef->bufinfo.stFrameData.p64VirAddr[2] = 0;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_MmapBufToUser(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bCache, MI_BOOL bFlushCache)
{
    void * pVirAddr = NULL;
    MI_PHY phyAddr;
    MI_U32 u32BufSize                               = 0;
    MI_U32 u32MultiBufSize[MI_SYS_MAX_SUB_PLANE_CNT] = {0};
    void * pMultiVirAddr[MI_SYS_MAX_SUB_PLANE_CNT]   = {NULL};
    MI_S32 i;

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        phyAddr    = pstBufRef->bufinfo.stRawData.phyAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
        MI_SYS_Vma_Mmap(phyAddr, MI_SYS_ALIGN_CACHELINE(u32BufSize), &pVirAddr, bCache);
        pstBufRef->bufinfo.stRawData.p64VirAddr = (MI_U32)pVirAddr;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        phyAddr    = pstBufRef->bufinfo.stMetaData.phyAddr;
        u32BufSize = pstBufRef->bufinfo.stMetaData.u32Size;
        MI_SYS_Vma_Mmap(phyAddr, MI_SYS_ALIGN_CACHELINE(u32BufSize), &pVirAddr, bCache);
        pstBufRef->bufinfo.stMetaData.p64VirAddr = (MI_U32)pVirAddr;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            phyAddr            = pstSubPlane->phyAddr[0];
            u32MultiBufSize[i] = pstSubPlane->u32BufSize;
            MI_SYS_Vma_Mmap(phyAddr, MI_SYS_ALIGN_CACHELINE(u32MultiBufSize[i]), &pMultiVirAddr[i], bCache);
            pstSubPlane->p64VirAddr[0] = (MI_U32)pMultiVirAddr[i];
            if (pMultiVirAddr[i] && pstSubPlane->phyAddr[1])
            {
                pstSubPlane->p64VirAddr[1] =
                    (MI_U32)(pMultiVirAddr[i] + (MI_U32)(pstSubPlane->phyAddr[1] - pstSubPlane->phyAddr[0]));
            }
        }
    }
    else
    {
        phyAddr    = pstBufRef->bufinfo.stFrameData.phyAddr[0];
        u32BufSize = pstBufRef->bufinfo.stFrameData.u32BufSize;
        MI_SYS_Vma_Mmap(phyAddr, MI_SYS_ALIGN_CACHELINE(u32BufSize), &pVirAddr, bCache);
        pstBufRef->bufinfo.stFrameData.p64VirAddr[0] = (MI_U32)pVirAddr;
        if (pVirAddr && pstBufRef->bufinfo.stFrameData.phyAddr[1])
        {
            pstBufRef->bufinfo.stFrameData.p64VirAddr[1] =
                (MI_U32)(pVirAddr + (MI_U32)(pstBufRef->bufinfo.stFrameData.phyAddr[1] - pstBufRef->bufinfo.stFrameData.phyAddr[0]));
            if (pstBufRef->bufinfo.stFrameData.phyAddr[2])
            {
                pstBufRef->bufinfo.stFrameData.p64VirAddr[2] =
                    (MI_U32)(pVirAddr + (MI_U32)(pstBufRef->bufinfo.stFrameData.phyAddr[2] - pstBufRef->bufinfo.stFrameData.phyAddr[0]));
            }
        }
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (!pMultiVirAddr[i])
            {
                DBG_ERR(610, "pMultiVirAddr[%d] == NULL\n", i);
                for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
                {
                    if (pMultiVirAddr[i])
                    {
                        MI_SYS_Vma_Munmap(pMultiVirAddr[i], MI_SYS_ALIGN_CACHELINE(u32MultiBufSize[i]));
                    }
                    pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[0] = 0;
                    pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].p64VirAddr[1] = 0;
                }
                return MI_ERR_SYS_FAILED;
            }
            if (bFlushCache)
            {
                MI_SYS_Vma_FlushInvCache(pMultiVirAddr[i], MI_SYS_ALIGN_CACHELINE(u32MultiBufSize[i]));
            }
        }
    }
    else
    {
        if (!pVirAddr)
        {
            DBG_ERR(624, "pVirAddr == NULL\n");
            return MI_ERR_SYS_FAILED;
        }
        if (bFlushCache)
        {
            MI_SYS_Vma_FlushInvCache(pVirAddr, MI_SYS_ALIGN_CACHELINE(u32BufSize));
        }
    }

    DBG_EXIT_OK(634, "");
    return MI_SUCCESS;
}

static int _MI_SYS_Vma_AddRecord(MI_SYS_MMAP_PARAM_t *pstMmapParam)
{
    mi_sys_user_map_record_t *pUsrMapRecord;

    MI_SYS_BUG_ON(642, !pstMmapParam);

    CamOsTsemDown(&g_miSysUserMapHashSemphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)pstMmapParam->key)
    {
        if (pUsrMapRecord->key == pstMmapParam->key
            && pUsrMapRecord->usr_process_ctx == MI_SYS_Buf_GetCurUserMapCtx())
        {
            CamOsTsemUp(&g_miSysUserMapHashSemphore);
            return MI_ERR_SYS_EXIST;
        }
    }

    pUsrMapRecord = CamOsMemAlloc(sizeof(mi_sys_user_map_record_t));
    if (!pUsrMapRecord)
    {
        CamOsTsemUp(&g_miSysUserMapHashSemphore);
        return MI_ERR_SYS_NOMEM;
    }

    pUsrMapRecord->u32MagicNumber = MI_SYS_USR_MAP_REC_MAGIC;
    CamOsAtomicSet(&pUsrMapRecord->ref_cnt, 0);

    MI_SYS_BUG_ON(665, pstMmapParam->content_map_offset & 0x3f);
    MI_SYS_BUG_ON(666, !pstMmapParam->content_map_len || (pstMmapParam->content_map_len & 0x3f));

    pUsrMapRecord->mapped_addr     = (void *)pstMmapParam->vm_start;
    pUsrMapRecord->mapped_length   = pstMmapParam->vm_end - pstMmapParam->vm_start;
    pUsrMapRecord->user_addr       = (void *)(pstMmapParam->vm_start + pstMmapParam->content_map_offset);
    pUsrMapRecord->user_addr_len   = pstMmapParam->content_map_len;
    pUsrMapRecord->usr_process_ctx = MI_SYS_Buf_GetCurUserMapCtx();
    pUsrMapRecord->key             = pstMmapParam->key;

    CAM_OS_HASH_ADD(g_mi_sys_user_map_addr_hash, &pUsrMapRecord->hentry, (u32)pUsrMapRecord->key);
    CamOsTsemUp(&g_miSysUserMapHashSemphore);
    return 0;
}

void *MI_SYS_Vma_DoMapUser(MI_PHY cpu_bus_addr, MI_U32 total_len, MI_U32 b_cache)
{
    return CamOsMemFromUserModeMap(cpu_bus_addr, total_len, b_cache);
}

void MI_SYS_Vma_DoUnmapUser(void *vir_addr, MI_U32 total_len)
{
    CamOsMiuPipeFlush();
    CamOsMemFromUserModeUnmap(vir_addr, total_len);
}

static int _MI_SYS_Vma_TryGetUsrMapAddr(void *key, void **pp_user_map_ptr, long unsigned int *pLen)
{
    mi_sys_user_map_record_t *pUsrMapRecord;

    CamOsTsemDown(&g_miSysUserMapHashSemphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)key)
    {
        MI_SYS_BUG_ON(705, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);
        if (pUsrMapRecord->key == key && pUsrMapRecord->usr_process_ctx == MI_SYS_Buf_GetCurUserMapCtx())
        {
            *pp_user_map_ptr = pUsrMapRecord->user_addr;
            *pLen            = pUsrMapRecord->user_addr_len;
            CamOsAtomicIncReturn(&pUsrMapRecord->ref_cnt);
            CamOsTsemUp(&g_miSysUserMapHashSemphore);
            return MI_SUCCESS;
        }
    }
    *pp_user_map_ptr = NULL;
    CamOsTsemUp(&g_miSysUserMapHashSemphore);
    return MI_ERR_SYS_UNEXIST;
}

static int _MI_SYS_Vma_TryUnmapUsrMap(void *key, MI_BOOL bForceUnmapAllValue)
{
    mi_sys_user_map_record_t *pUsrMapRecord;
    struct CamOsHListNode_t * n;
    MI_BOOL                   bMapRecFind = FALSE;

    CamOsTsemDown(&g_miSysUserMapHashSemphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, n, hentry, (u32)key)
    {
        MI_SYS_BUG_ON(731, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);
        if (pUsrMapRecord->key == key)
        {
            if (bForceUnmapAllValue)
            {
                CamOsAtomicSet(&pUsrMapRecord->ref_cnt, 0);
                CAM_OS_HASH_DEL(&pUsrMapRecord->hentry);
                MI_SYS_Vma_DoUnmapUser(pUsrMapRecord->mapped_addr, pUsrMapRecord->mapped_length);
                CamOsMemRelease(pUsrMapRecord);
                bMapRecFind = TRUE;
            }
            else if (pUsrMapRecord->usr_process_ctx == MI_SYS_Buf_GetCurUserMapCtx())
            {
                if (CamOsAtomicDecReturn(&pUsrMapRecord->ref_cnt) <= 0)
                {
                    MI_SYS_BUG_ON(763, CamOsAtomicRead(&pUsrMapRecord->ref_cnt) != 0);
                    CAM_OS_HASH_DEL(&pUsrMapRecord->hentry);
                    MI_SYS_Vma_DoUnmapUser(pUsrMapRecord->mapped_addr, pUsrMapRecord->mapped_length);
                    CamOsMemRelease(pUsrMapRecord);
                }
                goto RET_SUCCESS;
            }
        }
    }

    if (bMapRecFind)
    {
        goto RET_SUCCESS;
    }
    CamOsTsemUp(&g_miSysUserMapHashSemphore);
    return MI_ERR_SYS_UNEXIST;

RET_SUCCESS:
    CamOsTsemUp(&g_miSysUserMapHashSemphore);
    return MI_SUCCESS;
}

static int _MI_SYS_Vma_MapPhyAddr(MI_PHY cpu_bus_addr, MI_U32 total_len, void **pp_virt_addr, unsigned int ops_flag,
                                  void *key)
{
    MI_SYS_MMAP_PARAM_t *stMapParam;
    MI_PHY               phy_addr;
    int                  ret;

    phy_addr   = CamOsMemPhysToMiu(cpu_bus_addr);
    stMapParam = CamOsMemAlloc(sizeof(MI_SYS_MMAP_PARAM_t));
    if (!stMapParam)
    {
        *pp_virt_addr = NULL;
        DBG_ERR(795, "CamOsMemAlloc fail\n");
        return MI_ERR_SYS_FAILED;
    }

    if (!(ops_flag & 0x1) && !g_mi_sys_internal_apis.mi_sys_PhyAddrIsInMmaHeapRange(phy_addr, total_len))
    {
        DBG_ERR(801, "mi_sys_check_page_range_mapable failed\n");
        CamOsMemRelease(stMapParam);
        MI_SYS_BUG(803);
        return MI_ERR_SYS_NOT_PERM;
    }

    *pp_virt_addr = MI_SYS_Vma_DoMapUser(cpu_bus_addr, total_len, TRUE);
    if (!*pp_virt_addr)
    {
        CamOsMemRelease(stMapParam);
        return MI_ERR_SYS_BUSY;
    }

    MI_SYS_BUG_ON(832, !total_len);
    if (ops_flag & 0x2)
    {
        stMapParam->skip = 0x2;
    }
    else
    {
        stMapParam->skip = 0;
    }
    stMapParam->key                = key;
    stMapParam->vm_start           = (unsigned long)*pp_virt_addr;
    stMapParam->vm_end             = (unsigned long)*pp_virt_addr + total_len;
    stMapParam->content_map_offset = 0;
    stMapParam->content_map_len    = total_len;
    ret = _MI_SYS_Vma_AddRecord(stMapParam);
    CamOsMemRelease(stMapParam);
    if (ret != MI_SUCCESS)
    {
        MI_SYS_Vma_DoUnmapUser(*pp_virt_addr, total_len);
        *pp_virt_addr = NULL;
    }
    return ret;
}

int MI_SYS_Vma_UserMap(MI_PHY cpu_bus_addr, MI_U32 total_len, void **pp_user_map_ptr, void *key, unsigned int ops_flag)
{
    int               ret;
    long unsigned int len;

    if (!(ops_flag & 0x4))
    {
        if (total_len % gstMiSysModParam.g_memAllocAlignSize)
        {
            DBG_WRN(863, "buf len not align with %d", gstMiSysModParam.g_memAllocAlignSize);
        }
        if ((int)cpu_bus_addr % (int)gstMiSysModParam.g_memAllocAlignSize)
        {
            DBG_WRN(867, "address not align with %d", gstMiSysModParam.g_memAllocAlignSize);
        }
    }

    ret = _MI_SYS_Vma_TryGetUsrMapAddr(key, pp_user_map_ptr, &len);
    if (ret != MI_SUCCESS)
    {
        ret = _MI_SYS_Vma_MapPhyAddr(cpu_bus_addr, total_len, pp_user_map_ptr, ops_flag, key);
        if (ret != MI_SUCCESS && ret != MI_ERR_SYS_EXIST)
        {
            return ret;
        }
        ret = _MI_SYS_Vma_TryGetUsrMapAddr(key, pp_user_map_ptr, &len);
        MI_SYS_BUG_ON(880, ret != MI_SUCCESS);
    }
    MI_SYS_BUG_ON(882, len != total_len);
    return ret;
}

int MI_SYS_Vma_UserUnmap(void *key, MI_BOOL bForceUnmapAllValue)
{
    return _MI_SYS_Vma_TryUnmapUsrMap(key, bForceUnmapAllValue);
}

int MI_SYS_Vma_VmapKern(MI_PHY cpu_bus_addr, unsigned int size, void **pp_kern_map_ptr, unsigned int ops_flag,
                        MI_BOOL bCache)
{
    MI_PHY phyAddr = CamOsMemPhysToMiu(cpu_bus_addr);

    MI_SYS_BUG_ON(897, !pp_kern_map_ptr);
    if (!(ops_flag & 0x4))
    {
        if (size % gstMiSysModParam.g_memAllocAlignSize)
        {
            DBG_WRN(903, "buf len not align with %d", gstMiSysModParam.g_memAllocAlignSize);
        }
        if ((int)cpu_bus_addr % (int)gstMiSysModParam.g_memAllocAlignSize)
        {
            DBG_WRN(907, "address not align with %d", gstMiSysModParam.g_memAllocAlignSize);
        }
    }

    *pp_kern_map_ptr = NULL;
    if (!(ops_flag & 0x1) && !g_mi_sys_internal_apis.mi_sys_PhyAddrIsInMmaHeapRange(phyAddr, size))
    {
        DBG_ERR(918, "MI_SYS_VmaCheckAddrRangeMapable failed \n");
        MI_SYS_BUG(919);
        return MI_ERR_SYS_FAILED;
    }

    *pp_kern_map_ptr = CamOsMemMap(cpu_bus_addr, size, bCache);
    if (!*pp_kern_map_ptr)
    {
        DBG_ERR(949, "CamOsMemMap fail\n");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

int MI_SYS_Vma_VunmapKern(void *va_in_kern)
{
    MI_SYS_BUG_ON(955, !va_in_kern);
    CamOsMiuPipeFlush();
    CamOsMemUnmap(va_in_kern, 0);
    CamVmUnmapAliases();
    return MI_SUCCESS;
}

void *MI_SYS_Vma_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    void *kern_map_ptr;

    if (MI_SYS_Vma_VmapKern(CamOsMemMiuToPhys(u64PhyAddr), u32Size, &kern_map_ptr, 0x5, bCache))
    {
        return NULL;
    }
    return kern_map_ptr;
}

void MI_SYS_Vma_UnVmap(void *pVirtAddr)
{
    MI_SYS_Vma_VunmapKern(pVirtAddr);
}

MI_S32 MI_SYS_Vma_MapKernVa(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo,
                            MI_BOOL bFlushCache)
{
    MI_S32 ret = MI_SUCCESS;

    MI_SYS_BUG_ON(992, !pstBufAllocation);
    MI_SYS_BUG_ON(993, !pstBufInfo);

    switch (pstBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            if (pstBufInfo->stRawData.p64VirAddr)
            {
                MI_SYS_BUG_ON(1000, !CamOsMemIsUserSpace((void *)(MI_U32)pstBufInfo->stRawData.p64VirAddr));
                break;
            }
            if (!pstBufAllocation->ops.vmap_kern)
            {
                DBG_ERR(1006, "   %s:%d  pstBufAllocation->ops.vmap_kern is NULL\n", __FUNCTION__, 1006);
                ret = MI_ERR_SYS_FAILED;
                break;
            }
            pstBufInfo->stRawData.p64VirAddr = (MI_U32)pstBufAllocation->ops.vmap_kern(pstBufAllocation);
            if (bFlushCache && pstBufInfo->stRawData.u32ContentSize)
            {
                MI_SYS_Vma_FlushInvCache((void *)(MI_U32)pstBufInfo->stRawData.p64VirAddr,
                                         MI_SYS_ALIGN_CACHELINE(pstBufInfo->stRawData.u32ContentSize));
            }
            if (!pstBufInfo->stRawData.p64VirAddr)
            {
                ret = MI_ERR_SYS_FAILED;
            }
            break;
        case E_MI_SYS_BUFDATA_FRAME:
            DBG_ERR(1019, "doen't support map frame at this time because mapping frame will waste too much kernel va space\n");
            MI_SYS_BUG(1021);
            if (pstBufInfo->stFrameData.p64VirAddr[0])
            {
                MI_SYS_BUG_ON(1025, !CamOsMemIsUserSpace((void *)(MI_U32)pstBufInfo->stFrameData.p64VirAddr[0]));
                break;
            }
            pstBufInfo->stFrameData.p64VirAddr[0] = (MI_U32)pstBufAllocation->ops.vmap_kern(pstBufAllocation);
            if (bFlushCache && pstBufInfo->stFrameData.u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache((void *)(MI_U32)pstBufInfo->stFrameData.p64VirAddr[0],
                                         MI_SYS_ALIGN_CACHELINE(pstBufInfo->stFrameData.u32BufSize));
            }
            if (pstBufInfo->stFrameData.p64VirAddr[0])
            {
                if (pstBufInfo->stFrameData.phyAddr[1])
                {
                    pstBufInfo->stFrameData.p64VirAddr[1] = (MI_U32)pstBufInfo->stFrameData.p64VirAddr[0]
                                                            - pstBufInfo->stFrameData.phyAddr[0]
                                                            + pstBufInfo->stFrameData.phyAddr[1];
                }
                if (pstBufInfo->stFrameData.phyAddr[2])
                {
                    pstBufInfo->stFrameData.p64VirAddr[2] = (MI_U32)pstBufInfo->stFrameData.p64VirAddr[0]
                                                            - pstBufInfo->stFrameData.phyAddr[0]
                                                            + pstBufInfo->stFrameData.phyAddr[2];
                }
            }
            break;
        case E_MI_SYS_BUFDATA_META:
            if (pstBufInfo->stMetaData.p64VirAddr)
            {
                MI_SYS_BUG_ON(1057, !CamOsMemIsUserSpace((void *)(MI_U32)pstBufInfo->stMetaData.p64VirAddr));
                break;
            }
            pstBufInfo->stMetaData.p64VirAddr = (MI_U32)pstBufAllocation->ops.vmap_kern(pstBufAllocation);
            MI_SYS_BUG_ON(1066, !pstBufInfo->stMetaData.p64VirAddr);
            if (!pstBufInfo->stMetaData.p64VirAddr)
            {
                ret = MI_ERR_SYS_FAILED;
            }
            break;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
        {
            void **ppVirAddr;
            MI_U8  i;

            DBG_ERR(1069, "doen't support map frame at this time because mapping frame will waste too much kernel va space\n");
            MI_SYS_BUG(1070);
            if (pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].p64VirAddr[0])
            {
                MI_SYS_BUG_ON(1074,
                              !CamOsMemIsUserSpace(
                                  (void *)(MI_U32)pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].p64VirAddr[0]));
                break;
            }
            ppVirAddr = pstBufAllocation->ops.vmap_kern(pstBufAllocation);
            for (i = 0; i < pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum; i++)
            {
                if (!ppVirAddr || !ppVirAddr[i])
                {
                    ret = MI_ERR_SYS_FAILED;
                    goto EXIT;
                }
            }
            for (i = 0; i < pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum; i++)
            {
                MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i];

                pstSubPlane->p64VirAddr[0] = (MI_U32)ppVirAddr[i];
                if (bFlushCache && pstSubPlane->u32BufSize)
                {
                    MI_SYS_Vma_FlushInvCache((void *)(MI_U32)pstSubPlane->p64VirAddr[0],
                                             MI_SYS_ALIGN_CACHELINE(pstSubPlane->u32BufSize));
                }
                if (pstSubPlane->phyAddr[1])
                {
                    pstSubPlane->p64VirAddr[1] =
                        (MI_U32)pstSubPlane->p64VirAddr[0] - pstSubPlane->phyAddr[0] + pstSubPlane->phyAddr[1];
                }
            }
            break;
        }
        default:
            MI_SYS_BUG(1107);
            DBG_ERR(1109, "eBufType error\n");
            ret = MI_ERR_SYS_FAILED;
            break;
    }
EXIT:
    return ret;
}
