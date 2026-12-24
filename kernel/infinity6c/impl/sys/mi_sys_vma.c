#include <linux/kernel.h>
#include <linux/err.h>
#include <linux/mm.h>
#include <linux/pgtable.h>
#include <linux/sched.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_sg.h"
#include "cam_os_util_hash.h"
#include "mi_sys_common.h"

#define MI_SYS_USR_MAP_REC_MAGIC 0x4d524543

CamOsTsem_t g_miSysUserMapHashSemphore;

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

static struct CamOsHListHead_t g_mi_sys_user_map_addr_hash[256];

inline MI_S32  MI_SYS_Vma_Munmap(void *pVirtualAddress, MI_U32 u32Size);
inline MI_BOOL MI_SYS_Vma_Is_Va_Invalid(void *va);
void *         MI_SYS_Vma_DoGetTrueVa(void *vir_addr);
MI_S32         MI_SYS_Vma_FlushInvCache(void *va, MI_U32 u32Size);
int            MI_SYS_Vma_AddRecord(MI_SYS_MMAP_PARAM_t *pstMmapParam);
void *         MI_SYS_Vma_DoMapUser(MI_PHY cpu_bus_addr, MI_U32 total_len, MI_U32 b_cache);
void           MI_SYS_Vma_DoUnmapUser(void *vir_addr, MI_U32 total_len);

MI_S32 MI_SYS_Vma_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe)
{
    MI_S32             ret;
    unsigned long long cpuBusAddr;

    DBG_ENTER(68, "");
    if (!u32Size || !ppVirtualAddress)
    {
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        DBG_EXIT_ERR(83, "\n");
        return ret;
    }

    if (MI_SYS_Sg_NeedSgTable(phyAddr))
    {
        struct sg_table *sg_table = MI_SYS_Sg_AllocSgTable(phyAddr, u32Size);

        if (!sg_table)
        {
            DBG_EXIT_ERR(94, "alloc sg_table fail! phyAddr:%lld u32Size:%d\n", phyAddr, u32Size);
            return MI_ERR_SYS_FAILED;
        }
        *ppVirtualAddress = MI_SYS_Sg_MapSgTableToUser(NULL, sg_table, bCaChe);
        MI_SYS_Sg_FreeSgTable(sg_table);
    }
    else
    {
        cpuBusAddr = mi_sys_Miu2Cpu_BusAddr(phyAddr);
        if (!strcmp(mi_sys_GetPlatformName(), "M6") && phyAddr >= 0x40000000)
        {
            cpuBusAddr = phyAddr + 0x100000000ULL;
        }

        *ppVirtualAddress = NULL;
        if (!mi_sys_PhyAddrIsInMmaHeapRange(phyAddr, u32Size))
        {
            ret = MI_ERR_SYS_ILLEGAL_PARAM;
            DBG_EXIT_ERR(119, "MI_SYS_VmaCheckAddrRangeMapable failed\n");
            return ret;
        }
        *ppVirtualAddress = MI_SYS_Vma_DoMapUser(cpuBusAddr, u32Size, bCaChe);
        if (!*ppVirtualAddress)
        {
            DBG_EXIT_ERR(126, "mmap fail\n");
            return MI_ERR_SYS_FAILED;
        }
    }
    DBG_EXIT_OK(132, "");
    return MI_SUCCESS;
}

inline MI_S32 MI_SYS_Vma_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    MI_S32 ret;

    DBG_ENTER(140, "");
    if (!pVirtualAddress || !u32Size)
    {
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        DBG_EXIT_ERR(145, "pVirtualAddress=%px , u32Size=%d\n", pVirtualAddress, u32Size);
        return ret;
    }
    MI_SYS_Vma_DoUnmapUser(pVirtualAddress, u32Size);
    DBG_EXIT_OK(154, "");
    return MI_SUCCESS;
}

inline MI_BOOL MI_SYS_Vma_Is_Va_Invalid(void *va)
{
    pgd_t *             pgd;
    p4d_t *             p4d;
    pud_t *             pud;
    pmd_t *             pmd;
    pte_t *             pte;
    struct task_struct *tsk = current;

    if (!va || !tsk->mm)
    {
        return TRUE;
    }
    pgd = pgd_offset(tsk->mm, (unsigned long)va);
    if (pgd_none(*pgd) || pgd_bad(*pgd))
    {
        return TRUE;
    }
    p4d = p4d_offset(pgd, (unsigned long)va);
    if (p4d_none(*p4d) || p4d_bad(*p4d))
    {
        return TRUE;
    }
    pud = pud_offset(p4d, (unsigned long)va);
    if (pud_none(*pud) || pud_bad(*pud))
    {
        return TRUE;
    }
    pmd = pmd_offset(pud, (unsigned long)va);
    if (pmd_none(*pmd) || pmd_bad(*pmd))
    {
        return TRUE;
    }
    pte = pte_offset_kernel(pmd, (unsigned long)va);
    if (!pte_present(*pte))
    {
        DBG_ERR(212, "pte is NULL!\n");
        return TRUE;
    }
    return FALSE;
}

void *MI_SYS_Vma_DoGetTrueVa(void *vir_addr)
{
    return vir_addr;
}

MI_S32 MI_SYS_Vma_FlushInvCache(void *va, MI_U32 u32Size)
{
    MI_S32 ret = MI_SUCCESS;
    void * vir_addr;

    DBG_ENTER(234, "");
    if (!va || !u32Size)
    {
        ret = MI_ERR_SYS_ILLEGAL_PARAM;
        DBG_EXIT_ERR(239, "va:%px , u32Size :%d\n", va, u32Size);
        return ret;
    }
    if (!CamOsMemIsUserSpace(va) && MI_SYS_Vma_Is_Va_Invalid(va))
    {
        return ret;
    }
    vir_addr = MI_SYS_Vma_DoGetTrueVa(va);
    CamOsMemFlush(vir_addr, u32Size);
    DBG_EXIT_OK(254, "");
    return ret;
}

void *MI_SYS_Vma_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    void *kern_map_ptr = NULL;

    if (MI_SYS_Sg_NeedSgTable(u64PhyAddr))
    {
        struct sg_table *sg_table = MI_SYS_Sg_AllocSgTable(u64PhyAddr, u32Size);

        if (sg_table)
        {
            kern_map_ptr = MI_SYS_Sg_MapSgTableToKernl(sg_table, bCache);
            MI_SYS_Sg_FreeSgTable(sg_table);
        }
    }
    else
    {
        kern_map_ptr = CamOsMemMap(mi_sys_Miu2Cpu_BusAddr(u64PhyAddr), u32Size, bCache);
    }
    return kern_map_ptr;
}

void MI_SYS_Vma_UnVmap(void *pVirtAddr)
{
    CamOsMiuPipeFlush();
    CamOsMemUnmap(pVirtAddr, 0);
}

MI_S32 MI_SYS_Vma_MmapToUserVirAddr(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache)
{
    MI_U64 u64Offset;
    void * pVirAddr;

    if (!pstBufRef->pstBufAllocation)
    {
        DBG_ERR(298, "Not allowed call _MI_SYS_MAP_MmapToUserVirAddr in realtime mode!\n");
    }
    MI_SYS_BUG_ON(299, !pstBufRef->pstBufAllocation);

    pVirAddr = pstBufRef->pstBufAllocation->ops.map_user(pstBufRef->pstBufAllocation);
    if (!pVirAddr)
    {
        DBG_ERR(306, "failed to map va for pid %d\n", current->tgid);
        return MI_ERR_SYS_FAILED;
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (bFlushCache && pstBufRef->bufinfo.stRawData.u32ContentSize)
        {
            MI_SYS_Vma_FlushInvCache(pVirAddr, pstBufRef->bufinfo.stRawData.u32ContentSize);
        }
        pstBufRef->bufinfo.stRawData.pVirAddr = pVirAddr;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.pVirAddr = pVirAddr;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int            i;
        unsigned long *pUsrVirAddr = (unsigned long *)pVirAddr;

        for (i = 0; i < min_t(int, pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum, 8); i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            if (bFlushCache && pstSubPlane->u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache((void *)pUsrVirAddr[i], pstSubPlane->u32BufSize);
            }
            pstSubPlane->pVirAddr[0] = (void *)pUsrVirAddr[i];
            if (pUsrVirAddr[i] && pstSubPlane->phyAddr[1])
            {
                u64Offset                = pstSubPlane->phyAddr[1] - pstSubPlane->phyAddr[0];
                pstSubPlane->pVirAddr[1] = (void *)(pUsrVirAddr[i] + (unsigned long)u64Offset);
            }
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstBufRef->bufinfo.stFbcData.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            if (bFlushCache && pstBufRef->bufinfo.stFbcData.u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache(pVirAddr, pstBufRef->bufinfo.stFbcData.u32BufSize);
            }
            pstBufRef->bufinfo.stFbcData.pVirAddr[0] = pVirAddr;
            if (pstBufRef->bufinfo.stFbcData.phyAddr[1])
            {
                u64Offset = pstBufRef->bufinfo.stFbcData.phyAddr[1] - pstBufRef->bufinfo.stFbcData.phyAddr[0];
                pstBufRef->bufinfo.stFbcData.pVirAddr[1] = pVirAddr + (unsigned long)u64Offset;
            }
        }
    }
    else
    {
        if (bFlushCache && pstBufRef->bufinfo.stFrameData.u32BufSize)
        {
            MI_SYS_Vma_FlushInvCache(pVirAddr, pstBufRef->bufinfo.stFrameData.u32BufSize);
        }
        pstBufRef->bufinfo.stFrameData.pVirAddr[0] = pVirAddr;
        if (pstBufRef->bufinfo.stFrameData.phyAddr[1])
        {
            u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[1] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
            pstBufRef->bufinfo.stFrameData.pVirAddr[1] = pVirAddr + (unsigned long)u64Offset;
            if (pstBufRef->bufinfo.stFrameData.phyAddr[2])
            {
                u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[2] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
                pstBufRef->bufinfo.stFrameData.pVirAddr[2] = pVirAddr + (unsigned long)u64Offset;
            }
        }
    }

    DBG_EXIT_OK(383, "");
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_UnMmapUserVirAddr(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache)
{
    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        if (bFlushCache && pstBufRef->bufinfo.stRawData.u32BufSize)
        {
            MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stRawData.pVirAddr, pstBufRef->bufinfo.stRawData.u32BufSize);
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (bFlushCache && pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0],
                                         pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize);
            }
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstBufRef->bufinfo.stFbcData.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            if (bFlushCache && pstBufRef->bufinfo.stFbcData.u32BufSize)
            {
                MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFbcData.pVirAddr[0],
                                         pstBufRef->bufinfo.stFbcData.u32BufSize);
            }
        }
    }
    else
    {
        if (bFlushCache && pstBufRef->bufinfo.stFrameData.u32BufSize)
        {
            MI_SYS_Vma_FlushInvCache(pstBufRef->bufinfo.stFrameData.pVirAddr[0],
                                     pstBufRef->bufinfo.stFrameData.u32BufSize);
        }
    }

    pstBufRef->pstBufAllocation->ops.unmap_user(pstBufRef->pstBufAllocation);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pstBufRef->bufinfo.stRawData.pVirAddr = NULL;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.pVirAddr = NULL;
        pstBufRef->bufinfo.stMetaData.pVirAddr =
            pstBufRef->pstBufAllocation->ops.vmap_kern(pstBufRef->pstBufAllocation);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0] = NULL;
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[1] = NULL;
        }
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        if (pstBufRef->bufinfo.stFbcData.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            pstBufRef->bufinfo.stFbcData.pVirAddr[0] = NULL;
            pstBufRef->bufinfo.stFbcData.pVirAddr[1] = NULL;
        }
    }
    else
    {
        pstBufRef->bufinfo.stFrameData.pVirAddr[0] = NULL;
        pstBufRef->bufinfo.stFrameData.pVirAddr[1] = NULL;
        pstBufRef->bufinfo.stFrameData.pVirAddr[2] = NULL;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_MunmapBufToUser(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache)
{
    void * pVirAddr          = NULL;
    MI_U32 u32BufSize        = 0;
    MI_U32 u32MultiBufSize[8] = {0};
    void * pMultiVirAddr[8]   = {NULL};

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pVirAddr   = pstBufRef->bufinfo.stRawData.pVirAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pVirAddr   = pstBufRef->bufinfo.stMetaData.pVirAddr;
        u32BufSize = pstBufRef->bufinfo.stMetaData.u32Size;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            pMultiVirAddr[i]   = pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0];
            u32MultiBufSize[i] = pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].u32BufSize;
        }
    }
    else
    {
        pVirAddr   = pstBufRef->bufinfo.stFrameData.pVirAddr[0];
        u32BufSize = pstBufRef->bufinfo.stFrameData.u32BufSize;
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (!pMultiVirAddr[i])
            {
                DBG_ERR(526, "pMultiVirAddr[%d] == NULL\n", i);
                return MI_ERR_SYS_FAILED;
            }
            if (bFlushCache)
            {
                MI_SYS_Vma_FlushInvCache(pMultiVirAddr[i], u32MultiBufSize[i]);
            }
            MI_SYS_Vma_Munmap(pMultiVirAddr[i], u32MultiBufSize[i]);
        }
    }
    else
    {
        if (!pVirAddr)
        {
            DBG_ERR(541, "pVirAddr == NULL\n");
            return MI_ERR_SYS_FAILED;
        }
        if (bFlushCache)
        {
            MI_SYS_Vma_FlushInvCache(pVirAddr, u32BufSize);
        }
        MI_SYS_Vma_Munmap(pVirAddr, u32BufSize);
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        pstBufRef->bufinfo.stRawData.pVirAddr = NULL;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        pstBufRef->bufinfo.stMetaData.pVirAddr = NULL;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0] = NULL;
            pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[1] = NULL;
        }
    }
    else
    {
        pstBufRef->bufinfo.stFrameData.pVirAddr[0] = NULL;
        pstBufRef->bufinfo.stFrameData.pVirAddr[1] = NULL;
        pstBufRef->bufinfo.stFrameData.pVirAddr[2] = NULL;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_MmapBufToUser(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bCache, MI_BOOL bFlushCache)
{
    MI_U64 u64Offset;
    void * pVirAddr = NULL;
    MI_PHY phyAddr;
    MI_U32 u32BufSize         = 0;
    MI_U32 u32MultiBufSize[8] = {0};
    void * pMultiVirAddr[8]   = {NULL};

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        phyAddr    = pstBufRef->bufinfo.stRawData.phyAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
        MI_SYS_Vma_Mmap(phyAddr, u32BufSize, &pVirAddr, bCache);
        pstBufRef->bufinfo.stRawData.pVirAddr = pVirAddr;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_META)
    {
        phyAddr    = pstBufRef->bufinfo.stMetaData.phyAddr;
        u32BufSize = pstBufRef->bufinfo.stMetaData.u32Size;
        MI_SYS_Vma_Mmap(phyAddr, u32BufSize, &pVirAddr, bCache);
        pstBufRef->bufinfo.stMetaData.pVirAddr = pVirAddr;
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        if (pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum > 8)
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i];

            phyAddr            = pstSubPlane->phyAddr[0];
            u32MultiBufSize[i] = pstSubPlane->u32BufSize;
            MI_SYS_Vma_Mmap(phyAddr, u32MultiBufSize[i], &pMultiVirAddr[i], bCache);
            pstSubPlane->pVirAddr[0] = pMultiVirAddr[i];
            if (pMultiVirAddr[i] && pstSubPlane->phyAddr[1])
            {
                u64Offset                = pstSubPlane->phyAddr[1] - pstSubPlane->phyAddr[0];
                pstSubPlane->pVirAddr[1] = pMultiVirAddr[i] + (unsigned long)u64Offset;
            }
        }
    }
    else
    {
        phyAddr    = pstBufRef->bufinfo.stFrameData.phyAddr[0];
        u32BufSize = pstBufRef->bufinfo.stFrameData.u32BufSize;
        MI_SYS_Vma_Mmap(phyAddr, u32BufSize, &pVirAddr, bCache);
        pstBufRef->bufinfo.stFrameData.pVirAddr[0] = pVirAddr;
        if (pVirAddr && pstBufRef->bufinfo.stFrameData.phyAddr[1])
        {
            u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[1] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
            pstBufRef->bufinfo.stFrameData.pVirAddr[1] = pVirAddr + (unsigned long)u64Offset;
            if (pstBufRef->bufinfo.stFrameData.phyAddr[2])
            {
                u64Offset = pstBufRef->bufinfo.stFrameData.phyAddr[2] - pstBufRef->bufinfo.stFrameData.phyAddr[0];
                pstBufRef->bufinfo.stFrameData.pVirAddr[2] = pVirAddr + (unsigned long)u64Offset;
            }
        }
    }

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        int i;

        for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
        {
            if (!pMultiVirAddr[i])
            {
                DBG_ERR(657, "pMultiVirAddr[%d] == NULL\n", i);
                for (i = 0; i < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; i++)
                {
                    if (pMultiVirAddr[i])
                    {
                        MI_SYS_Vma_Munmap(pMultiVirAddr[i], u32MultiBufSize[i]);
                    }
                    pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[0] = NULL;
                    pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[i].pVirAddr[1] = NULL;
                }
                return MI_ERR_SYS_FAILED;
            }
            if (bFlushCache)
            {
                MI_SYS_Vma_FlushInvCache(pMultiVirAddr[i], u32MultiBufSize[i]);
            }
        }
    }
    else
    {
        if (!pVirAddr)
        {
            DBG_ERR(671, "pVirAddr == NULL\n");
            return MI_ERR_SYS_FAILED;
        }
        if (bFlushCache)
        {
            MI_SYS_Vma_FlushInvCache(pVirAddr, u32BufSize);
        }
    }

    DBG_EXIT_OK(681, "");
    return MI_SUCCESS;
}

int MI_SYS_Vma_AddRecord(MI_SYS_MMAP_PARAM_t *pstMmapParam)
{
    mi_sys_user_map_record_t *pUsrMapRecord;

    MI_SYS_BUG_ON(689, !pstMmapParam);

    CamOsTsemDown(&g_miSysUserMapHashSemphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)pstMmapParam->key)
    {
        if (pUsrMapRecord->key == pstMmapParam->key
            && pUsrMapRecord->usr_process_ctx == MI_SYS_Buf_GetCurUserMapCtx())
        {
            MI_SYS_BUG(697);
        }
    }

    pUsrMapRecord = CamOsMemAlloc(sizeof(mi_sys_user_map_record_t));
    if (!pUsrMapRecord)
    {
        CamOsTsemUp(&g_miSysUserMapHashSemphore);
        MI_SYS_BUG_ON(705, !pUsrMapRecord);
    }

    pUsrMapRecord->u32MagicNumber = MI_SYS_USR_MAP_REC_MAGIC;
    CamOsAtomicSet(&pUsrMapRecord->ref_cnt, 0);

    MI_SYS_BUG_ON(711, pstMmapParam->content_map_offset & 0x3f);
    MI_SYS_BUG_ON(712, !pstMmapParam->content_map_len || (pstMmapParam->content_map_len & 0x3f));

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

static inline int _MI_SYS_Vma_TryGetUsrMapAddr(void *key, void **pp_user_map_ptr, long unsigned int *pLen)
{
    mi_sys_user_map_record_t *pUsrMapRecord;

    CamOsTsemDown(&g_miSysUserMapHashSemphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, hentry, (u32)key)
    {
        MI_SYS_BUG_ON(751, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);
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

static inline int _MI_SYS_Vma_TryUnmapUsrMap(void *key, MI_BOOL bForceUnmapAllValue)
{
    mi_sys_user_map_record_t *pUsrMapRecord;
    struct CamOsHListNode_t * n;
    MI_BOOL                   bMapRecFind = FALSE;

    CamOsTsemDown(&g_miSysUserMapHashSemphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(g_mi_sys_user_map_addr_hash, pUsrMapRecord, n, hentry, (u32)key)
    {
        MI_SYS_BUG_ON(777, pUsrMapRecord->u32MagicNumber != MI_SYS_USR_MAP_REC_MAGIC);
        if (pUsrMapRecord->key == key)
        {
            if (bForceUnmapAllValue)
            {
                CamOsAtomicSet(&pUsrMapRecord->ref_cnt, 0);
                CAM_OS_HASH_DEL(&pUsrMapRecord->hentry);
                MI_SYS_Vma_DoUnmapUser(pUsrMapRecord->mapped_addr, pUsrMapRecord->mapped_length);
                MI_SYS_FILL_LINE_NUM(788, pUsrMapRecord, sizeof(mi_sys_user_map_record_t));
                CamOsMemRelease(pUsrMapRecord);
                bMapRecFind = TRUE;
            }
            else if (pUsrMapRecord->usr_process_ctx == MI_SYS_Buf_GetCurUserMapCtx())
            {
                if (CamOsAtomicDecReturn(&pUsrMapRecord->ref_cnt) <= 0)
                {
                    MI_SYS_BUG_ON(810, CamOsAtomicRead(&pUsrMapRecord->ref_cnt) != 0);
                    CAM_OS_HASH_DEL(&pUsrMapRecord->hentry);
                    MI_SYS_Vma_DoUnmapUser(pUsrMapRecord->mapped_addr, pUsrMapRecord->mapped_length);
                    MI_SYS_FILL_LINE_NUM(813, pUsrMapRecord, sizeof(mi_sys_user_map_record_t));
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

static inline int _MI_SYS_Vma_MapPhyAddr(MI_PHY cpu_bus_addr, MI_U32 total_len, void **pp_virt_addr,
                                         unsigned int ops_flag, void *key)
{
    MI_SYS_MMAP_PARAM_t *stMapParam;
    MI_PHY               phy_addr;

    phy_addr   = mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr);
    stMapParam = CamOsMemAlloc(sizeof(MI_SYS_MMAP_PARAM_t));
    if (!stMapParam)
    {
        *pp_virt_addr = NULL;
        DBG_ERR(843, "CamOsMemAlloc fail\n");
        return MI_ERR_SYS_FAILED;
    }

    if (!(ops_flag & 0x1) && !mi_sys_PhyAddrIsInMmaHeapRange(phy_addr, total_len))
    {
        DBG_ERR(849, "mi_sys_check_page_range_mapable failed\n");
        CamOsMemRelease(stMapParam);
        MI_SYS_BUG(851);
    }

    if (MI_SYS_Sg_NeedSgTable(phy_addr))
    {
        struct sg_table *sg_table = MI_SYS_Sg_AllocSgTable(phy_addr, total_len);

        if (!sg_table)
        {
            goto RET_BUSY;
        }
        *pp_virt_addr = MI_SYS_Sg_MapSgTableToUser(NULL, sg_table, TRUE);
        MI_SYS_Sg_FreeSgTable(sg_table);
    }
    else
    {
        *pp_virt_addr = MI_SYS_Vma_DoMapUser(cpu_bus_addr, total_len, TRUE);
    }

    if (!*pp_virt_addr)
    {
        goto RET_BUSY;
    }

    MI_SYS_BUG_ON(878, !total_len);
    stMapParam->key                = key;
    stMapParam->vm_start           = (unsigned long)*pp_virt_addr;
    stMapParam->vm_end             = (unsigned long)*pp_virt_addr + total_len;
    stMapParam->content_map_offset = 0;
    stMapParam->content_map_len    = total_len;
    if (ops_flag & 0x2)
    {
        stMapParam->skip = 0x2;
    }
    else
    {
        stMapParam->skip = 0;
    }
    MI_SYS_Vma_AddRecord(stMapParam);
    CamOsMemRelease(stMapParam);
    return MI_SUCCESS;

RET_BUSY:
    CamOsMemRelease(stMapParam);
    return MI_ERR_SYS_BUSY;
}

MI_S32 MI_SYS_Vma_RemapRange(MI_SYS_VMA_HANDLE handle, MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    void *virt_addr;

    if (!mi_sys_PhyAddrIsInMmaHeapRange(u64PhyAddr, u32Size))
    {
        DBG_ERR(905, "mi_sys_check_page_range_mapable failed\n");
        MI_SYS_BUG(906);
    }

    if (MI_SYS_Sg_NeedSgTable(u64PhyAddr))
    {
        struct sg_table *sg_table = MI_SYS_Sg_AllocSgTable(u64PhyAddr, u32Size);

        if (!sg_table)
        {
            return MI_ERR_SYS_BUSY;
        }
        virt_addr = MI_SYS_Sg_MapSgTableToUser(handle, sg_table, bCache);
        MI_SYS_Sg_FreeSgTable(sg_table);
    }
    else
    {
        virt_addr = MI_SYS_Sg_RemapVmaOnly(handle, u64PhyAddr, u32Size, bCache);
    }

    if (IS_ERR_OR_NULL(virt_addr))
    {
        return MI_ERR_SYS_BUSY;
    }
    return MI_SUCCESS;
}

int MI_SYS_Vma_UserMap(MI_PHY cpu_bus_addr, MI_U32 total_len, void **pp_user_map_ptr, void *key,
                       unsigned int ops_flag)
{
    int               ret;
    long unsigned int len;

    total_len = (total_len + gstMiSysModParam.g_memAllocAlignSize - 1) / gstMiSysModParam.g_memAllocAlignSize
                * gstMiSysModParam.g_memAllocAlignSize;

    ret = _MI_SYS_Vma_TryGetUsrMapAddr(key, pp_user_map_ptr, &len);
    if (ret != MI_SUCCESS)
    {
        ret = _MI_SYS_Vma_MapPhyAddr(cpu_bus_addr, total_len, pp_user_map_ptr, ops_flag, key);
        if (ret != MI_SUCCESS)
        {
            return ret;
        }
        MI_SYS_BUG_ON(953, _MI_SYS_Vma_TryGetUsrMapAddr(key, pp_user_map_ptr, &len) != MI_SUCCESS);
    }
    MI_SYS_BUG_ON(955, len != total_len);
    return MI_SUCCESS;
}

int MI_SYS_Vma_UserUnmap(void *key, MI_BOOL bForceUnmapAllValue)
{
    return _MI_SYS_Vma_TryUnmapUsrMap(key, bForceUnmapAllValue);
}

int MI_SYS_Vma_MapVmapKern(MI_PHY cpu_bus_addr, unsigned int size, void **pp_kern_map_ptr, unsigned int ops_flag)
{
    MI_PHY phyAddr = mi_sys_Cpu2Miu_BusAddr(cpu_bus_addr);

    MI_SYS_BUG_ON(970, !pp_kern_map_ptr);
    *pp_kern_map_ptr = NULL;

    if (!(ops_flag & 0x1) && !mi_sys_PhyAddrIsInMmaHeapRange(phyAddr, size))
    {
        DBG_ERR(979, "MI_SYS_VmaCheckAddrRangeMapable failed \n");
        MI_SYS_BUG(980);
    }

    if (MI_SYS_Sg_NeedSgTable(phyAddr))
    {
        struct sg_table *sg_table = MI_SYS_Sg_AllocSgTable(phyAddr, size);

        if (!sg_table)
        {
            goto RET_FAIL;
        }
        *pp_kern_map_ptr = MI_SYS_Sg_MapSgTableToKernl(sg_table, TRUE);
        MI_SYS_Sg_FreeSgTable(sg_table);
    }
    else
    {
        *pp_kern_map_ptr = CamOsMemMap(cpu_bus_addr, size, TRUE);
    }

    if (*pp_kern_map_ptr)
    {
        return MI_SUCCESS;
    }

RET_FAIL:
    DBG_ERR(1009, "CamOsMemMap fail\n");
    return MI_ERR_SYS_FAILED;
}

int MI_SYS_Vma_VunmapKern(void *va_in_kern)
{
    MI_SYS_BUG_ON(1015, !va_in_kern);
    CamOsMiuPipeFlush();
    CamOsMemUnmap(va_in_kern, 0);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Vma_MapKernVa(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo,
                            MI_BOOL bFlushCache)
{
    MI_SYS_BUG_ON(1031, !pstBufAllocation);
    MI_SYS_BUG_ON(1032, !pstBufInfo);

    switch (pstBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            if (pstBufInfo->stRawData.pVirAddr)
            {
                MI_SYS_BUG_ON(1043, !CamOsMemIsUserSpace(pstBufInfo->stRawData.pVirAddr));
            }
            else
            {
                pstBufInfo->stRawData.pVirAddr = pstBufAllocation->ops.vmap_kern(pstBufAllocation);
                if (bFlushCache && pstBufInfo->stRawData.u32ContentSize)
                {
                    MI_SYS_Vma_FlushInvCache(pstBufInfo->stRawData.pVirAddr, pstBufInfo->stRawData.u32ContentSize);
                }
                if (!pstBufInfo->stRawData.pVirAddr)
                {
                    return MI_ERR_SYS_FAILED;
                }
            }
            break;
        case E_MI_SYS_BUFDATA_FRAME:
            DBG_ERR(1064, "doen't support map frame at this time because mapping frame will waste too much kernel va space\n");
            MI_SYS_BUG(1066);
            break;
        case E_MI_SYS_BUFDATA_META:
            if (pstBufInfo->stMetaData.pVirAddr)
            {
                MI_SYS_BUG_ON(1103, !CamOsMemIsUserSpace(pstBufInfo->stMetaData.pVirAddr));
            }
            else
            {
                pstBufInfo->stMetaData.pVirAddr = pstBufAllocation->ops.vmap_kern(pstBufAllocation);
                MI_SYS_BUG_ON(1112, !pstBufInfo->stMetaData.pVirAddr);
            }
            break;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            DBG_ERR(1118, "doen't support map frame at this time because mapping frame will waste too much kernel va space\n");
            MI_SYS_BUG(1119);
            break;
        default:
            MI_SYS_BUG(1156);
            break;
    }
    return MI_SUCCESS;
}
