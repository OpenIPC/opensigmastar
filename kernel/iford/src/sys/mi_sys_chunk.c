#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "sys/mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_common_param.h"
#include "internal/kernel/mi_common_internal.h"
#include "mi_sys_local.h"

CamOsMemCache_t g_miSysChunkCachep;

#define MI_SYS_CHUNK_ASSERT_MAGIC(line, ptr, type)                                                  \
    do                                                                                              \
    {                                                                                               \
        if (!(ptr))                                                                                 \
        {                                                                                           \
            CamOsPrintf("%s %d \n", __FUNCTION__, line);                                            \
            MI_SYS_BUG(line);                                                                       \
        }                                                                                           \
        if ((ptr)->magic != __MI_SYS_CHUNK_MAGIC_NUM__)                                             \
        {                                                                                           \
            CamOsPrintf("Magic '%s' = '0x%08x'\n", #type, __MI_SYS_CHUNK_MAGIC_NUM__);              \
            CamOsPrintf("     current magic is '0x%08x\n", (ptr)->magic);                           \
            MI_SYS_BUG(line);                                                                       \
        }                                                                                           \
    } while (0)

void MI_SYS_Chunk_StatMemoryUsagePrintk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr)
{
    MI_ModuleId_e eModuleId = E_MI_MODULE_ID_MAX;
    MI_U32 u32Index;
    char prefix_name[16] = "mi_sys";
    MI_BOOL bExist;
    MI_U64 u64ModuleUsdTotalSize, u64TotalSize = 0;
    MI_SYS_Chunk_Info_t *chunk;

    for (u32Index = 0; u32Index < E_MI_MODULE_ID_MAX; u32Index++)
    {
        struct CamOsListHead_t mem_sort_list;
        MI_SYS_Chunk_Info_t *pChunkTmp, *pChunkTmp1;

        bExist = FALSE;
        u64ModuleUsdTotalSize = 0;
        MI_COMMON_ModuleIdToPrefixName(u32Index, prefix_name);
        CAM_OS_INIT_LIST_HEAD(&mem_sort_list);

        chunk = pst_chunk_mgr->chunks;
        while (chunk)
        {
            if (chunk->used == 1)
            {
                MI_SYS_DevChn_t *pstDevChn = NULL;
                MI_SYS_ModDev_t *pstModDev = NULL;
                MI_VIRTx2 v2BufInfo = chunk->v2Private;

                if (v2BufInfo)
                {
                    MI_SYS_BUG_ON(68, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
                    if (pstDevChn)
                    {
                        MI_SYS_BUG_ON(72, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                        pstModDev = pstDevChn->pstModDev;
                        eModuleId = pstModDev->eModuleId;
                    }
                    else
                    {
                        MI_SYS_BUG_ON(77, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                        pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
                        if (pstModDev)
                            eModuleId = pstModDev->eModuleId;
                    }
                }
                else
                {
                    if (!CamOsStrncmp("mma_heap_codec", chunk->buf_name, CamOsStrlen("mma_heap_codec")))
                        eModuleId = E_MI_MODULE_ID_VENC;
                    else if (!CamOsStrncmp("mma_heap_ipu", chunk->buf_name, CamOsStrlen("mma_heap_ipu")))
                        eModuleId = E_MI_MODULE_ID_IPU;
                    else if (!CamOsStrncmp("mma_heap_dsp", chunk->buf_name, CamOsStrlen("mma_heap_dsp")))
                        eModuleId = E_MI_MODULE_ID_DSP;
                    else
                        eModuleId = E_MI_MODULE_ID_SYS;
                }

                if (eModuleId == u32Index)
                {
                    if (!bExist)
                    {
                        CamOsPrintf(KERN_WARNING "%20s\n", prefix_name);
                    }

                    if (CAM_OS_LIST_EMPTY(&mem_sort_list))
                    {
                        _CAM_OS_LIST_ADD(&chunk->sort_list, &mem_sort_list, mem_sort_list.pNext);
                    }
                    else
                    {
                        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &mem_sort_list, sort_list)
                        {
                            if ((CamOsStrlen(pChunkTmp->buf_name) > CamOsStrlen(chunk->buf_name))
                                || ((CamOsStrlen(pChunkTmp->buf_name) == CamOsStrlen(chunk->buf_name))
                                    && (CamOsStrncmp(pChunkTmp->buf_name, chunk->buf_name, CamOsStrlen(chunk->buf_name)) >= 0)))
                            {
                                _CAM_OS_LIST_ADD(&chunk->sort_list, pChunkTmp->sort_list.pPrev, &pChunkTmp->sort_list);
                                break;
                            }
                            if (pChunkTmp->sort_list.pNext == &mem_sort_list)
                            {
                                _CAM_OS_LIST_ADD(&chunk->sort_list, &pChunkTmp->sort_list, &mem_sort_list);
                                break;
                            }
                        }
                    }

                    u64ModuleUsdTotalSize += chunk->length;
                    bExist = TRUE;
                }
            }
            chunk = chunk->next;
        }

        if (bExist)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &mem_sort_list, sort_list)
            {
                CamOsPrintf(KERN_WARNING "%40s%20lx\n", pChunkTmp->buf_name, pChunkTmp->length);
                CAM_OS_LIST_DEL(&pChunkTmp->sort_list);
            }
            CamOsPrintf(KERN_WARNING "%40s%20llx\n", "TotalSize", u64ModuleUsdTotalSize);
        }
        u64TotalSize += u64ModuleUsdTotalSize;
    }
    CamOsPrintf(KERN_WARNING "%40s%20llx\n", "AllTotalSize", u64TotalSize);
}

int MI_SYS_Chunk_Init(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int size)
{
    MI_SYS_Chunk_Info_t *chunk;

    CamOsTsemInit(&pst_chunk_mgr->semlock, 1);
    CamOsTsemDown(&pst_chunk_mgr->semlock);

    chunk = CamOsMemCacheAlloc(&g_miSysChunkCachep);
    if (!chunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        DBG_ERR(152, " fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    CAM_OS_INIT_LIST_HEAD(&pst_chunk_mgr->children_list);
    pst_chunk_mgr->chunks = chunk;
    pst_chunk_mgr->offset = 0;
    pst_chunk_mgr->length = size;
    pst_chunk_mgr->avail = size;
    pst_chunk_mgr->v2Private = 0;
    pst_chunk_mgr->phyBaseAddress = 0;
    pst_chunk_mgr->u32BaseAlign = gstMiSysModParam.g_memAllocAlignSize;
    CamOsAtomicSet(&pst_chunk_mgr->atomHighPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomLowPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomUserPrintLowPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomUserPrintHighPeakSize, 0);

    pst_chunk_mgr->magic = __MI_SYS_CHUNK_MAGIC_NUM__;

    chunk->offset = pst_chunk_mgr->offset;
    chunk->length = pst_chunk_mgr->avail;
    chunk->v2Private = 0;
    chunk->used = 0;

    chunk->magic = __MI_SYS_CHUNK_MAGIC_NUM__;

    chunk->prev = NULL;
    chunk->next = NULL;

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void MI_SYS_Chunk_DeInit(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr)
{
    MI_SYS_Chunk_Info_t *chunk;
    void *next;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    if (pst_chunk_mgr->avail != pst_chunk_mgr->length - pst_chunk_mgr->offset || !pst_chunk_mgr->chunks || pst_chunk_mgr->chunks->used || pst_chunk_mgr->chunks->next
        || pst_chunk_mgr->chunks->offset != pst_chunk_mgr->offset || pst_chunk_mgr->chunks->length != pst_chunk_mgr->avail)
    {
        if (g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk)
            g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk(pst_chunk_mgr);
        MI_SYS_BUG(201);
    }

    MI_SYS_CHUNK_ASSERT_MAGIC(204, pst_chunk_mgr, MI_SYS_Chunk_Mgr_t);

    chunk = pst_chunk_mgr->chunks;
    while (chunk)
    {
        next = chunk->next;
        chunk->magic = 0;
        CamOsMemCacheFree(&g_miSysChunkCachep, chunk);
        chunk = next;
    }

    pst_chunk_mgr->magic = 0;

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    CamOsTsemDeinit(&pst_chunk_mgr->semlock);
}

static MI_SYS_Chunk_Info_t *_MI_SYS_Chunk_SplitChunk(MI_SYS_Chunk_Mgr_t *manager, MI_SYS_Chunk_Info_t *chunk, int length, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_Chunk_Info_t *newchunk, *newchunk_tmp = NULL;
    MI_U64 u64Mod = 0;

    MI_SYS_CHECK_MAGIC(229, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_BUG_ON(230, chunk->used);

    if (chunk->length == length)
        goto EXIT;

    CamOsMathDivU64(manager->phyBaseAddress + chunk->offset, pstAllocInfo->u32Align, &u64Mod);
    if (u64Mod)
    {
        newchunk_tmp = CamOsMemCacheAlloc(&g_miSysChunkCachep);
        if (!newchunk_tmp)
        {
            DBG_ERR(243, " fail\n");
            return NULL;
        }
        CamOsMemset(newchunk_tmp, 0, sizeof(MI_SYS_Chunk_Info_t));
        newchunk_tmp->length = pstAllocInfo->u32Align - u64Mod;
        newchunk_tmp->magic = __MI_SYS_CHUNK_MAGIC_NUM__;
        newchunk_tmp->next = chunk;
        newchunk_tmp->prev = chunk->prev;
        if (chunk->prev)
            chunk->prev->next = newchunk_tmp;
        else
            manager->chunks = newchunk_tmp;
        chunk->prev = newchunk_tmp;
        newchunk_tmp->offset = chunk->offset;
        chunk->offset += newchunk_tmp->length;
        chunk->length -= newchunk_tmp->length;
    }

    if (chunk->length == length)
        goto EXIT;

    MI_SYS_ASSERT(268, chunk->length > length);
    newchunk = CamOsMemCacheAlloc(&g_miSysChunkCachep);
    if (!newchunk)
    {
        if (newchunk_tmp)
        {
            if (!newchunk_tmp->prev)
            {
                DBG_ERR(277, "newchunk_tmp->prev is NULL\n");
                return NULL;
            }
            chunk->prev = newchunk_tmp->prev;
            newchunk_tmp->prev->next = chunk;
            chunk->offset -= newchunk_tmp->length;
            chunk->length += newchunk_tmp->length;
            if (!newchunk_tmp->prev)
            {
                manager->chunks = chunk;
            }
            newchunk_tmp->magic = 0;
            CamOsMemCacheFree(&g_miSysChunkCachep, newchunk_tmp);
        }
        DBG_ERR(298, " fail\n");
        return NULL;
    }

    CamOsMemset(newchunk, 0, sizeof(MI_SYS_Chunk_Info_t));

    if (pstAllocInfo->bTail)
    {
        newchunk->offset = chunk->offset + chunk->length - length;
        newchunk->length = length;
        newchunk->used   = 0;

        chunk->length -= length;
    }
    else
    {
        newchunk->offset = chunk->offset + length;
        newchunk->length = chunk->length - length;
        newchunk->used   = 0;

        chunk->length = length;
    }

    newchunk->prev = chunk;
    newchunk->next = chunk->next;
    if (chunk->next)
    {
        chunk->next->prev = newchunk;
    }
    chunk->next = newchunk;

    newchunk->magic = __MI_SYS_CHUNK_MAGIC_NUM__;
    if (pstAllocInfo->bTail)
        return newchunk;

EXIT:
    return chunk;
}

static MI_SYS_Chunk_Info_t *_MI_SYS_Chunk_OccupyChunk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, MI_SYS_Chunk_Info_t *chunk, int length, const char *name, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_CHECK_MAGIC(346, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_CHECK_MAGIC(347, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(348, chunk->used == 0);

    chunk = _MI_SYS_Chunk_SplitChunk(pst_chunk_mgr, chunk, length, pstAllocInfo);
    if (!chunk)
        return NULL;

    MI_SYS_BUG_ON(356, chunk->used);
    chunk->used = 1;

    CamOsThreadGetName(0, chunk->task_comm, sizeof(chunk->task_comm));
    if (name)
    {
        CamOsMemset(chunk->buf_name, 0, sizeof(chunk->buf_name));
        CamOsSnprintf(chunk->buf_name, sizeof(chunk->buf_name), "%s", name);
    }

    pst_chunk_mgr->avail -= length;

    return chunk;
}

int MI_SYS_Chunk_Alloc(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_Chunk_Info_t *chunk;
    MI_SYS_Chunk_Info_t *retChunk = NULL;
    MI_SYS_Chunk_Info_t *bestFree = NULL;
    MI_BOOL bprint = TRUE;

    MI_SYS_BUG_ON(384, !pstAllocInfo);
    MI_SYS_BUG_ON(385, !pstAllocInfo->u32Align);
    MI_SYS_BUG_ON(386, pstAllocInfo->u32Align & (pstAllocInfo->u32Align - 1));

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(390, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (pst_chunk_mgr->avail < size_to_alloc)
    {
        if (g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk)
        {
            g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk(pst_chunk_mgr);
        }
        DBG_INFO(400, "fail,error avail=0x%lx  size_to_alloc=0x%lx alloc_owner:%s\n", pst_chunk_mgr->avail,
                 size_to_alloc, name);
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    if (size_to_alloc == 0)
    {
        DBG_WRN(410, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx\n", __FUNCTION__, 410, pst_chunk_mgr->avail,
                size_to_alloc);
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    chunk = pst_chunk_mgr->chunks;
    MI_SYS_CHECK_MAGIC(418, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (pstAllocInfo->bTail)
    {
        while (chunk->next)
        {
            MI_SYS_ASSERT(425, chunk->offset + chunk->length == chunk->next->offset);
            chunk = chunk->next;
            MI_SYS_CHECK_MAGIC(427, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);
        }
    }

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(433, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (!chunk->used)
        {
            MI_U64 u64Mod = 0;
            int real_size = 0;

            CamOsMathDivU64(pst_chunk_mgr->phyBaseAddress + chunk->offset, pstAllocInfo->u32Align, &u64Mod);
            if (u64Mod)
                real_size = pstAllocInfo->u32Align - u64Mod;
            real_size += size_to_alloc;

            if (chunk->length >= real_size)
            {
                if (!bestFree || chunk->length < bestFree->length)
                {
                    bestFree = chunk;
                    if (pstAllocInfo->bTail)
                        break;
                }

                if (chunk->length == real_size)
                    break;
            }
        }

        chunk = pstAllocInfo->bTail ? chunk->prev : chunk->next;
    }

    if (bestFree)
    {
        retChunk = _MI_SYS_Chunk_OccupyChunk(pst_chunk_mgr, bestFree, size_to_alloc, name, pstAllocInfo);
    }

    if (!retChunk)
    {
        if (g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk)
        {
            g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk(pst_chunk_mgr);
        }
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    *offset_in_heap = retChunk->offset;

    retChunk->v2Private = pst_chunk_mgr->v2Private;
    if (retChunk->v2Private)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_VIRTx2 v2BufInfo = pst_chunk_mgr->v2Private;

        MI_SYS_BUG_ON(496, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(500, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            if (CamOsAtomicRead(&pstDevChn->s32ChnUsdPeakBufSize)
                < CamOsAtomicAddReturn(&pstDevChn->s32ChnUsdCurrentBufSize, size_to_alloc))
            {
                CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, CamOsAtomicRead(&pstDevChn->s32ChnUsdCurrentBufSize));
            }
            bprint = (g_stMiSysModRefDbgParam.g_u64ModulePrintLog >> pstDevChn->pstModDev->eModuleId) & 1;
        }
        else
        {
            MI_SYS_ModDev_t *pstModDev = NULL;

            MI_SYS_BUG_ON(515, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(518, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                if (CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize)
                    < CamOsAtomicAddReturn(&pstModDev->s32DevUsdCurrentBufSize, size_to_alloc))
                {
                    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
                }
                bprint = (g_stMiSysModRefDbgParam.g_u64ModulePrintLog >> pstModDev->eModuleId) & 1;
            }
        }
    }

    if (pst_chunk_mgr->length - pst_chunk_mgr->avail > CamOsAtomicRead(&pst_chunk_mgr->atomHighPeakSize))
    {
        CamOsAtomicSet(&pst_chunk_mgr->atomHighPeakSize, pst_chunk_mgr->length - pst_chunk_mgr->avail);
        if (pst_chunk_mgr->bPrintHighPeakInfo
            && CamOsAtomicRead(&pst_chunk_mgr->atomHighPeakSize) > CamOsAtomicRead(&pst_chunk_mgr->atomUserPrintHighPeakSize))
        {
            MI_SYS_Chunk_StatMemoryUsagePrintk(pst_chunk_mgr);
            pst_chunk_mgr->bPrintHighPeakInfo = FALSE;
        }
    }

    if ((CamOsAtomicRead(&g_stMiSysModRefDbgParam.g_atomMmuPrintLog) & 2) && bprint)
    {
        CamOsPrintf(KERN_WARNING "al:%lx sz:%lx ed:%lx na:%s\n", *offset_in_heap, size_to_alloc, *offset_in_heap + size_to_alloc, name);
    }
    else
    {
        DBG_KMSG(544, "al:%lx sz:%lx ed:%lx na:%s\n", *offset_in_heap, size_to_alloc, *offset_in_heap + size_to_alloc, name);
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void MI_SYS_Chunk_Free(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap)
{
    MI_SYS_Chunk_Info_t *chunk;
    MI_BOOL bprint = TRUE;

    CamOsTsemDown(&pst_chunk_mgr->semlock);
    MI_SYS_CHECK_MAGIC(562, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(567, " fail\n");
        MI_SYS_BUG_ON(568, 1);
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(575, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(585, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            MI_SYS_BUG(587);
            CamOsTsemUp(&pst_chunk_mgr->semlock);
            return;
        }

        if (!chunk->used)
        {
            DBG_ERR(593, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap,
                    chunk->offset, chunk->length);
            MI_SYS_BUG(595);
            CamOsTsemUp(&pst_chunk_mgr->semlock);
            return;
        }
        break;
    }

    if (!chunk)
    {
        MI_SYS_BUG(604);
        return;
    }

    if (chunk->v2Private)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_VIRTx2 v2BufInfo = chunk->v2Private;

        MI_SYS_BUG_ON(614, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(618, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            CamOsAtomicSubReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length);
            bprint = (g_stMiSysModRefDbgParam.g_u64ModulePrintLog >> pstDevChn->pstModDev->eModuleId) & 1;
        }
        else
        {
            MI_SYS_ModDev_t *pstModDev = NULL;

            MI_SYS_BUG_ON(628, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(631, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                CamOsAtomicSubReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length);
                bprint = (g_stMiSysModRefDbgParam.g_u64ModulePrintLog >> pstModDev->eModuleId) & 1;
            }
        }
    }

    if ((CamOsAtomicRead(&g_stMiSysModRefDbgParam.g_atomMmuPrintLog) & 4) && bprint)
    {
        CamOsPrintf(KERN_WARNING "fr:%lx sz:%lx ed:%lx  na:%s\n", offset_in_heap, chunk->length, offset_in_heap + chunk->length, chunk->buf_name);
    }
    else
    {
        DBG_KMSG(641, "fr:%lx sz:%lx ed:%lx  na:%s\n", offset_in_heap, chunk->length, offset_in_heap + chunk->length, chunk->buf_name);
    }

    pst_chunk_mgr->avail += chunk->length;
    chunk->used = 0;

    if (chunk->prev && !chunk->prev->used)
    {
        MI_SYS_Chunk_Info_t *prev = chunk->prev;

        MI_SYS_BUG_ON(650, prev->offset + prev->length != chunk->offset);

        prev->length += chunk->length;

        prev->next = chunk->next;
        if (chunk->next)
        {
            chunk->next->prev = prev;
        }

        chunk->magic = 0;
        CamOsMemCacheFree(&g_miSysChunkCachep, chunk);
        chunk = prev;
    }

    if (chunk->next && !chunk->next->used)
    {
        MI_SYS_Chunk_Info_t *next = chunk->next;

        MI_SYS_BUG_ON(671, chunk->offset + chunk->length != next->offset);

        chunk->length += next->length;

        chunk->next = next->next;
        if (next->next)
        {
            next->next->prev = chunk;
        }

        next->magic = 0;

        CamOsMemCacheFree(&g_miSysChunkCachep, next);
    }

    if (pst_chunk_mgr->length - pst_chunk_mgr->avail < CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize)
        || !CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize))
    {
        CamOsAtomicSet(&pst_chunk_mgr->atomLowPeakSize, pst_chunk_mgr->length - pst_chunk_mgr->avail);
        if (pst_chunk_mgr->bPrintLowPeakInfo
            && CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize) < CamOsAtomicRead(&pst_chunk_mgr->atomUserPrintLowPeakSize))
        {
            MI_SYS_Chunk_StatMemoryUsagePrintk(pst_chunk_mgr);
            pst_chunk_mgr->bPrintLowPeakInfo = FALSE;
        }
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void MI_SYS_Chunk_ExchangeBufinfo(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, MI_SYS_EXCHANGE_BUFINFO_TYPE_e eExchangeBufInfoType, void *pUsrData)
{
    MI_SYS_Chunk_Info_t *chunk;
    long unsigned int offset_in_heap;

    CamOsTsemDown(&pst_chunk_mgr->semlock);
    MI_SYS_CHECK_MAGIC(708, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk = pst_chunk_mgr->chunks;

    if (eExchangeBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY)
    {
        offset_in_heap = (long unsigned int)pUsrData;
        if (offset_in_heap < pst_chunk_mgr->offset
            || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
        {
            DBG_ERR(718, " fail\n");
            MI_SYS_BUG_ON(719, 1);
        }

        while (chunk)
        {
            MI_SYS_CHECK_MAGIC(723, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

            if (chunk->offset + chunk->length <= offset_in_heap)
            {
                chunk = chunk->next;
                continue;
            }
            if (chunk->offset != offset_in_heap)
            {
                DBG_ERR(731, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                        chunk->offset, chunk->length, chunk->used);
                MI_SYS_BUG(733);
                CamOsTsemUp(&pst_chunk_mgr->semlock);
                return;
            }

            if (!chunk->used)
            {
                DBG_ERR(739, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap,
                        chunk->offset, chunk->length);
                MI_SYS_BUG(741);
                CamOsTsemUp(&pst_chunk_mgr->semlock);
                return;
            }
            break;
        }

        if (!chunk)
        {
            MI_SYS_BUG(778);
            return;
        }

        if (chunk->v2Private)
        {
            MI_SYS_DevChn_t *pstDevChn = NULL;
            MI_VIRTx2 v2BufInfo = chunk->v2Private;

            MI_SYS_BUG_ON(755, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(759, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                CamOsAtomicSubReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length);
            }
            else
            {
                MI_SYS_ModDev_t *pstModDev = NULL;

                MI_SYS_BUG_ON(765, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
                if (pstModDev)
                {
                    MI_SYS_BUG_ON(768, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                    CamOsAtomicSubReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length);
                }
            }
        }

        if (pst_chunk_mgr->v2Private)
        {
            MI_SYS_DevChn_t *pstDevChn = NULL;
            MI_VIRTx2 v2BufInfo = pst_chunk_mgr->v2Private;

            MI_SYS_BUG_ON(788, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(792, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                if (CamOsAtomicRead(&pstDevChn->s32ChnUsdPeakBufSize)
                    < CamOsAtomicAddReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length))
                {
                    CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, CamOsAtomicRead(&pstDevChn->s32ChnUsdCurrentBufSize));
                }
            }
            else
            {
                MI_SYS_ModDev_t *pstModDev = NULL;

                MI_SYS_BUG_ON(803, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
                if (pstModDev)
                {
                    MI_SYS_BUG_ON(806, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                    if (CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize)
                        < CamOsAtomicAddReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length))
                    {
                        CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
                    }
                }
            }
            chunk->v2Private = pst_chunk_mgr->v2Private;
        }
    }
    else if (eExchangeBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE)
    {
        while (chunk)
        {
            MI_SYS_CHUNK_ASSERT_MAGIC(823, chunk, MI_SYS_Chunk_Info_t);
            if (chunk->v2Private)
            {
                MI_SYS_DevChn_t *pstDevChn = NULL;

                pstDevChn = MI_SYS_IMPL_GetDevChnInfo(chunk->v2Private);
                if (pstDevChn)
                {
                    if (pstDevChn->pstModDev == pUsrData)
                        chunk->v2Private = 0;
                }
                else
                {
                    MI_SYS_ModDev_t *pstModDev = NULL;

                    MI_SYS_BUG_ON(838, MI_SYS_BUFINFO_MAGIC(chunk->v2Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstModDev = MI_SYS_BUFINFO_MODDEV(chunk->v2Private);
                    if (pstModDev && pstModDev == pUsrData)
                        chunk->v2Private = 0;
                }
            }
            chunk = chunk->next;
        }
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}
