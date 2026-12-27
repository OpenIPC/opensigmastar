#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_common_param.h"
#include "mi_common_internal.h"
#include "sys_macros.h"

CamOsMemCache_t gp_miSysChunkCachep;

void MI_SYS_CHUNK_StatMemoryUsagePrintk(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr)
{
    MI_ModuleId_e eModuleId = E_MI_MODULE_ID_MAX;
    MI_U32 u32Index;
    char prefix_name[16] = "mi_sys";
    MI_BOOL bExist;
    MI_U64 u64ModuleUsdTotalSize, u64TotalSize = 0;
    MI_SYS_CHUNK_Info_t *chunk;

    for (u32Index = 0; u32Index < E_MI_MODULE_ID_MAX; u32Index++)
    {
        struct CamOsListHead_t memSortList;
        MI_SYS_CHUNK_Info_t *pChunkTmp, *pChunkTmp1;

        bExist = FALSE;
        u64ModuleUsdTotalSize = 0;
        MI_COMMON_ModuleIdToPrefixName(u32Index, prefix_name);
        CAM_OS_INIT_LIST_HEAD(&memSortList);

        chunk = pst_chunk_mgr->pstChunks;
        while (chunk)
        {
            if (chunk->s32Used == 1)
            {
                MI_SYS_IMPL_DevChn_t *pstDevChn = NULL;
                MI_SYS_IMPL_ModDev_t *pstModDev = NULL;
                MI_VIRTx2 v2BufInfo = chunk->v2Private;

                if (v2BufInfo)
                {
                    MI_SYS_BUG_ON(65, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
                    if (pstDevChn)
                    {
                        MI_SYS_BUG_ON(69, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                        pstModDev = pstDevChn->pstModDev;
                        eModuleId = pstModDev->eModuleId;
                    }
                    else
                    {
                        pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
                        if (pstModDev)
                            eModuleId = pstModDev->eModuleId;
                    }
                }
                else
                {
                    if (!CamOsStrncmp("mma_heap_codec", chunk->au8BufName, CamOsStrlen("mma_heap_codec")))
                        eModuleId = E_MI_MODULE_ID_VENC;
                    else if (!CamOsStrncmp("mma_heap_ipu", chunk->au8BufName, CamOsStrlen("mma_heap_ipu")))
                        eModuleId = E_MI_MODULE_ID_IPU;
                    else if (CamOsStrncmp("mma_heap_dsp", chunk->au8BufName, CamOsStrlen("mma_heap_dsp")))
                        eModuleId = E_MI_MODULE_ID_SYS;
                    else
                        eModuleId = E_MI_MODULE_ID_DSP;
                }

                if (eModuleId == u32Index)
                {
                    if (!bExist)
                    {
                        CamOsPrintf(KERN_WARNING "%20s\n", prefix_name);
                    }

                    if (CAM_OS_LIST_EMPTY(&memSortList))
                    {
                        _CAM_OS_LIST_ADD(&chunk->stSortList, &memSortList, memSortList.pNext);
                    }
                    else
                    {
                        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &memSortList, stSortList)
                        {
                            if ((CamOsStrlen(pChunkTmp->au8BufName) > CamOsStrlen(chunk->au8BufName))
                                || ((CamOsStrlen(pChunkTmp->au8BufName) == CamOsStrlen(chunk->au8BufName))
                                    && (CamOsStrncmp(pChunkTmp->au8BufName, chunk->au8BufName, CamOsStrlen(chunk->au8BufName)) >= 0)))
                            {
                                _CAM_OS_LIST_ADD(&chunk->stSortList, pChunkTmp->stSortList.pPrev, &pChunkTmp->stSortList);
                                break;
                            }
                            if (pChunkTmp->stSortList.pNext == &memSortList)
                            {
                                _CAM_OS_LIST_ADD(&chunk->stSortList, &pChunkTmp->stSortList, &memSortList);
                            }
                        }
                    }

                    u64ModuleUsdTotalSize += chunk->vLength;
                    bExist = TRUE;
                }
            }
            chunk = chunk->next;
        }

        if (bExist)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &memSortList, stSortList)
            {
                CamOsPrintf(KERN_WARNING "%40s%20lx\n", pChunkTmp->au8BufName, pChunkTmp->vLength);
                CAM_OS_LIST_DEL(&pChunkTmp->stSortList);
            }
            CamOsPrintf(KERN_WARNING "%40s%20llx\n", "TotalSize", u64ModuleUsdTotalSize);
        }
        u64TotalSize += u64ModuleUsdTotalSize;
    }
    CamOsPrintf(KERN_WARNING "%40s%20llx\n", "AllTotalSize", u64TotalSize);
}

int MI_SYS_CHUNK_Init(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, long unsigned int size)
{
    MI_SYS_CHUNK_Info_t *chunk;

    CamOsTsemInit(&pst_chunk_mgr->pstSemLock, 1);
    CamOsTsemDown(&pst_chunk_mgr->pstSemLock);

    chunk = CamOsMemCacheAlloc(&gp_miSysChunkCachep);
    if (!chunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
        DBG_ERR(168, " fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    CAM_OS_INIT_LIST_HEAD(&pst_chunk_mgr->stChildrenList);
    pst_chunk_mgr->pstChunks = chunk;
    pst_chunk_mgr->vOffset = 0;
    pst_chunk_mgr->vLength = size;
    pst_chunk_mgr->vAvail = size;
    pst_chunk_mgr->v2Private = 0;
    pst_chunk_mgr->phyBaseAddress = 0;
    pst_chunk_mgr->u32BaseAlign = g_stMiSysModParam.u32MemAllocAlignSize;
    CamOsAtomicSet(&pst_chunk_mgr->stAtomHighPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->stAtomLowPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->stAtomUserPrintLowPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->stAtomUserPrintHighPeakSize, 0);

    pst_chunk_mgr->s32Magic = __MI_SYS_CHUNK_MAGIC_NUM__;

    chunk->vOffset = pst_chunk_mgr->vOffset;
    chunk->vLength = pst_chunk_mgr->vAvail;
    chunk->v2Private = 0;
    chunk->s32Used = 0;

    chunk->s32Magic = __MI_SYS_CHUNK_MAGIC_NUM__;

    chunk->prev = NULL;
    chunk->next = NULL;

    CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
    return MI_SUCCESS;
}

void MI_SYS_CHUNK_DeInit(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr)
{
    MI_SYS_CHUNK_Info_t *chunk;
    void *next;

    CamOsTsemDown(&pst_chunk_mgr->pstSemLock);

    if (pst_chunk_mgr->vAvail != pst_chunk_mgr->vLength - pst_chunk_mgr->vOffset || !pst_chunk_mgr->pstChunks
        || pst_chunk_mgr->pstChunks->s32Used || pst_chunk_mgr->pstChunks->next
        || pst_chunk_mgr->pstChunks->vOffset != pst_chunk_mgr->vOffset
        || pst_chunk_mgr->pstChunks->vLength != pst_chunk_mgr->vAvail)
    {
        if (g_stMiSysModRefDbgParam.MI_SYS_DUMP_ChunkMgrPrintk)
        {
            CamOsAtomicSet(&g_stMiSysModRefDbgParam.stAtomMmuPrintLog, 1);
            g_stMiSysModRefDbgParam.MI_SYS_DUMP_ChunkMgrPrintk(pst_chunk_mgr);
        }
        MI_SYS_BUG(218);
    }

    MI_SYS_CHECK_MAGIC(220, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk = pst_chunk_mgr->pstChunks;
    while (chunk)
    {
        next = chunk->next;
        chunk->s32Magic = 0;
        CamOsMemCacheFree(&gp_miSysChunkCachep, chunk);
        chunk = next;
    }

    pst_chunk_mgr->s32Magic = 0;

    CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
    CamOsTsemDeinit(&pst_chunk_mgr->pstSemLock);
}

static MI_SYS_CHUNK_Info_t *_MI_SYS_CHUNK_SplitChunk(MI_SYS_CHUNK_Mgr_t *manager, MI_SYS_CHUNK_Info_t *chunk, unsigned long length, mi_sys_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_CHUNK_Info_t *newchunk, *newchunkTmp = NULL;
    MI_U64 u64Mod = 0;

    MI_SYS_CHECK_MAGIC(246, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_BUG_ON(247, chunk->s32Used);

    if (chunk->vLength == length)
        goto EXIT;

    CamOsMathDivU64(manager->phyBaseAddress + chunk->vOffset, pstAllocInfo->u32Align, &u64Mod);
    if (u64Mod)
    {
        newchunkTmp = CamOsMemCacheAlloc(&gp_miSysChunkCachep);
        if (!newchunkTmp)
        {
            DBG_ERR(260, " fail\n");
            return NULL;
        }
        CamOsMemset(newchunkTmp, 0, sizeof(MI_SYS_CHUNK_Info_t));
        newchunkTmp->vLength = pstAllocInfo->u32Align - u64Mod;
        newchunkTmp->s32Magic = __MI_SYS_CHUNK_MAGIC_NUM__;
        newchunkTmp->next = chunk;
        newchunkTmp->prev = chunk->prev;
        if (chunk->prev)
            chunk->prev->next = newchunkTmp;
        else
            manager->pstChunks = newchunkTmp;
        chunk->prev = newchunkTmp;
        newchunkTmp->vOffset = chunk->vOffset;
        chunk->vOffset += newchunkTmp->vLength;
        chunk->vLength -= newchunkTmp->vLength;
    }

    if (chunk->vLength == length)
        goto EXIT;

    MI_SYS_ASSERT(287, chunk->vLength > length);
    newchunk = CamOsMemCacheAlloc(&gp_miSysChunkCachep);
    if (!newchunk)
    {
        if (newchunkTmp)
        {
            chunk->prev = newchunkTmp->prev;
            if (!newchunkTmp->prev)
                manager->pstChunks = chunk;
            else
                newchunkTmp->prev->next = chunk;
            chunk->vOffset -= newchunkTmp->vLength;
            chunk->vLength += newchunkTmp->vLength;
            if (!newchunkTmp->prev)
            {
                manager->pstChunks = chunk;
            }
            newchunkTmp->s32Magic = 0;
            CamOsMemCacheFree(&gp_miSysChunkCachep, newchunkTmp);
        }
        DBG_ERR(312, " fail\n");
        return NULL;
    }

    CamOsMemset(newchunk, 0, sizeof(MI_SYS_CHUNK_Info_t));

    if (pstAllocInfo->bTail)
    {
        newchunk->vOffset = chunk->vOffset + chunk->vLength - length;
        newchunk->vLength = length;
        newchunk->s32Used   = 0;

        chunk->vLength -= length;
    }
    else
    {
        newchunk->vOffset = chunk->vOffset + length;
        newchunk->vLength = chunk->vLength - length;
        newchunk->s32Used   = 0;

        chunk->vLength = length;
    }

    newchunk->prev = chunk;
    newchunk->next = chunk->next;
    if (chunk->next)
    {
        chunk->next->prev = newchunk;
    }
    chunk->next = newchunk;

    newchunk->s32Magic = __MI_SYS_CHUNK_MAGIC_NUM__;
    if (pstAllocInfo->bTail)
        return newchunk;

EXIT:
    return chunk;
}

static MI_SYS_CHUNK_Info_t *_MI_SYS_CHUNK_OccupyChunk(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, MI_SYS_CHUNK_Info_t *chunk, unsigned long length, const char *name, mi_sys_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_CHECK_MAGIC(361, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_CHECK_MAGIC(362, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(363, chunk->s32Used == 0);

    chunk = _MI_SYS_CHUNK_SplitChunk(pst_chunk_mgr, chunk, length, pstAllocInfo);
    if (!chunk)
        return NULL;

    MI_SYS_BUG_ON(371, chunk->s32Used);
    chunk->s32Used = 1;

    CamOsThreadGetName(0, chunk->au8TaskComm, 16);
    if (name)
    {
        CamOsMemset(chunk->au8BufName, 0, sizeof(chunk->au8BufName));
        CamOsSnprintf(chunk->au8BufName, sizeof(chunk->au8BufName), "%s", name);
    }

    pst_chunk_mgr->vAvail -= length;

    return chunk;
}

int MI_SYS_CHUNK_Alloc(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, mi_sys_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_CHUNK_Info_t *chunk;
    MI_SYS_CHUNK_Info_t *retChunk = NULL;
    MI_SYS_CHUNK_Info_t *bestFree = NULL;
    MI_BOOL bprint = TRUE;

    MI_SYS_BUG_ON(399, !pstAllocInfo);
    MI_SYS_BUG_ON(400, !pstAllocInfo->u32Align);
    MI_SYS_BUG_ON(401, pstAllocInfo->u32Align & (pstAllocInfo->u32Align - 1));

    CamOsTsemDown(&pst_chunk_mgr->pstSemLock);

    MI_SYS_CHECK_MAGIC(405, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (pst_chunk_mgr->vAvail < size_to_alloc)
    {
        if (g_stMiSysModRefDbgParam.MI_SYS_DUMP_ChunkMgrPrintk)
        {
            g_stMiSysModRefDbgParam.MI_SYS_DUMP_ChunkMgrPrintk(pst_chunk_mgr);
        }
        DBG_WRN(415, "fail,error avail=0x%lx  size_to_alloc=0x%lx alloc_owner:%s\n", pst_chunk_mgr->vAvail,
                 size_to_alloc, name);
        CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    if (size_to_alloc == 0)
    {
        DBG_WRN(425, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx\n", __FUNCTION__, 425, pst_chunk_mgr->vAvail,
                size_to_alloc);
        CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    chunk = pst_chunk_mgr->pstChunks;
    MI_SYS_CHECK_MAGIC(433, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (pstAllocInfo->bTail)
    {
        while (chunk->next)
        {
            MI_SYS_ASSERT(440, chunk->vOffset + chunk->vLength == chunk->next->vOffset);
            chunk = chunk->next;
            MI_SYS_CHECK_MAGIC(442, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);
        }
    }

    while (chunk)
    {
        if (!chunk->s32Used)
        {
            MI_U64 u64Mod = 0;
            unsigned long realSize = 0;

            CamOsMathDivU64(pst_chunk_mgr->phyBaseAddress + chunk->vOffset, pstAllocInfo->u32Align, &u64Mod);
            if (u64Mod)
                realSize = pstAllocInfo->u32Align - u64Mod;
            realSize += size_to_alloc;

            if (chunk->vLength >= realSize)
            {
                if (!bestFree || chunk->vLength < bestFree->vLength)
                {
                    bestFree = chunk;
                    if (pstAllocInfo->bTail)
                        break;
                }

                if (chunk->vLength == realSize)
                    break;
            }
        }

        chunk = pstAllocInfo->bTail ? chunk->prev : chunk->next;
    }

    if (bestFree)
    {
        retChunk = _MI_SYS_CHUNK_OccupyChunk(pst_chunk_mgr, bestFree, size_to_alloc, name, pstAllocInfo);
    }

    if (!retChunk)
    {
        if (g_stMiSysModRefDbgParam.MI_SYS_DUMP_ChunkMgrPrintk)
        {
            g_stMiSysModRefDbgParam.MI_SYS_DUMP_ChunkMgrPrintk(pst_chunk_mgr);
        }
        CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    *offset_in_heap = retChunk->vOffset;

    retChunk->v2Private = pst_chunk_mgr->v2Private;
    if (retChunk->v2Private)
    {
        MI_SYS_IMPL_DevChn_t *pstDevChn = NULL;
        MI_VIRTx2 v2BufInfo = pst_chunk_mgr->v2Private;

        MI_SYS_BUG_ON(508, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(512, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            if (CamOsAtomicRead(&pstDevChn->stAtomChnUsdPeakBufSize)
                < CamOsAtomicAddReturn(&pstDevChn->stAtomChnUsdCurrentBufSize, size_to_alloc))
            {
                CamOsAtomicSet(&pstDevChn->stAtomChnUsdPeakBufSize, CamOsAtomicRead(&pstDevChn->stAtomChnUsdCurrentBufSize));
            }
            bprint = (g_stMiSysModRefDbgParam.u64ModulePrintLog >> pstDevChn->pstModDev->eModuleId) & 1;
        }
        else
        {
            MI_SYS_IMPL_ModDev_t *pstModDev = NULL;

            pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(530, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                if (CamOsAtomicRead(&pstModDev->stAtomDevUsdPeakBufSize)
                    < CamOsAtomicAddReturn(&pstModDev->stAtomDevUsdCurrentBufSize, size_to_alloc))
                {
                    CamOsAtomicSet(&pstModDev->stAtomDevUsdPeakBufSize, CamOsAtomicRead(&pstModDev->stAtomDevUsdCurrentBufSize));
                }
                bprint = (g_stMiSysModRefDbgParam.u64ModulePrintLog >> pstModDev->eModuleId) & 1;
            }
        }
    }

    if (pst_chunk_mgr->vLength - pst_chunk_mgr->vAvail > CamOsAtomicRead(&pst_chunk_mgr->stAtomHighPeakSize))
    {
        CamOsAtomicSet(&pst_chunk_mgr->stAtomHighPeakSize, pst_chunk_mgr->vLength - pst_chunk_mgr->vAvail);
        if (pst_chunk_mgr->bPrintHighPeakInfo
            && CamOsAtomicRead(&pst_chunk_mgr->stAtomHighPeakSize) > CamOsAtomicRead(&pst_chunk_mgr->stAtomUserPrintHighPeakSize))
        {
            MI_SYS_CHUNK_StatMemoryUsagePrintk(pst_chunk_mgr);
            pst_chunk_mgr->bPrintHighPeakInfo = FALSE;
        }
    }

    if ((CamOsAtomicRead(&g_stMiSysModRefDbgParam.stAtomMmuPrintLog) & 2) && bprint)
    {
        CamOsPrintf(KERN_WARNING "al:%lx sz:%lx ed:%lx na:%s\n", *offset_in_heap, size_to_alloc, *offset_in_heap + size_to_alloc, name);
    }
    else
    {
        DBG_KMSG(555, "al:%lx sz:%lx ed:%lx na:%s\n", *offset_in_heap, size_to_alloc, *offset_in_heap + size_to_alloc, name);
    }

    CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
    return MI_SUCCESS;
}

void MI_SYS_CHUNK_Free(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap)
{
    MI_SYS_CHUNK_Info_t *chunk;
    MI_BOOL bprint = TRUE;

    CamOsTsemDown(&pst_chunk_mgr->pstSemLock);
    MI_SYS_CHECK_MAGIC(574, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->vOffset
        || offset_in_heap > pst_chunk_mgr->vOffset + pst_chunk_mgr->vLength - 1)
    {
        DBG_ERR(578, " fail\n");
        MI_SYS_BUG_ON(579, 1);
    }

    chunk = pst_chunk_mgr->pstChunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(586, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->vOffset + chunk->vLength <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->vOffset != offset_in_heap)
        {
            DBG_ERR(596, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->vOffset, chunk->vLength, chunk->s32Used);
            CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
            return;
        }

        if (!chunk->s32Used)
        {
            DBG_ERR(603, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap,
                    chunk->vOffset, chunk->vLength);
            CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
            return;
        }
        break;
    }

    if (!chunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
        return;
    }

    if (chunk->v2Private)
    {
        MI_SYS_IMPL_DevChn_t *pstDevChn = NULL;
        MI_VIRTx2 v2BufInfo = chunk->v2Private;

        MI_SYS_BUG_ON(622, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(626, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            CamOsAtomicSubReturn(&pstDevChn->stAtomChnUsdCurrentBufSize, chunk->vLength);
            bprint = (g_stMiSysModRefDbgParam.u64ModulePrintLog >> pstDevChn->pstModDev->eModuleId) & 1;
        }
        else
        {
            MI_SYS_IMPL_ModDev_t *pstModDev = NULL;

            pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(639, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                CamOsAtomicSubReturn(&pstModDev->stAtomDevUsdCurrentBufSize, chunk->vLength);
                bprint = (g_stMiSysModRefDbgParam.u64ModulePrintLog >> pstModDev->eModuleId) & 1;
            }
        }
    }

    if ((CamOsAtomicRead(&g_stMiSysModRefDbgParam.stAtomMmuPrintLog) & 4) && bprint)
    {
        CamOsPrintf(KERN_WARNING "fr:%lx sz:%lx ed:%lx  na:%s\n", offset_in_heap, chunk->vLength, offset_in_heap + chunk->vLength, chunk->au8BufName);
    }
    else
    {
        DBG_KMSG(648, "fr:%lx sz:%lx ed:%lx  na:%s\n", offset_in_heap, chunk->vLength, offset_in_heap + chunk->vLength, chunk->au8BufName);
    }

    pst_chunk_mgr->vAvail += chunk->vLength;
    chunk->s32Used = 0;

    if (chunk->prev && !chunk->prev->s32Used)
    {
        MI_SYS_CHUNK_Info_t *prev = chunk->prev;

        MI_SYS_BUG_ON(658, prev->vOffset + prev->vLength != chunk->vOffset);

        prev->vLength += chunk->vLength;

        prev->next = chunk->next;
        if (chunk->next)
        {
            chunk->next->prev = prev;
        }

        chunk->s32Magic = 0;
        CamOsMemCacheFree(&gp_miSysChunkCachep, chunk);
        chunk = prev;
    }

    if (chunk->next && !chunk->next->s32Used)
    {
        MI_SYS_CHUNK_Info_t *next = chunk->next;

        MI_SYS_BUG_ON(678, chunk->vOffset + chunk->vLength != next->vOffset);

        chunk->vLength += next->vLength;

        chunk->next = next->next;
        if (next->next)
        {
            next->next->prev = chunk;
        }

        next->s32Magic = 0;

        CamOsMemCacheFree(&gp_miSysChunkCachep, next);
    }

    if (pst_chunk_mgr->vLength - pst_chunk_mgr->vAvail < CamOsAtomicRead(&pst_chunk_mgr->stAtomLowPeakSize)
        || !CamOsAtomicRead(&pst_chunk_mgr->stAtomLowPeakSize))
    {
        CamOsAtomicSet(&pst_chunk_mgr->stAtomLowPeakSize, pst_chunk_mgr->vLength - pst_chunk_mgr->vAvail);
        if (pst_chunk_mgr->bPrintLowPeakInfo
            && CamOsAtomicRead(&pst_chunk_mgr->stAtomLowPeakSize) < CamOsAtomicRead(&pst_chunk_mgr->stAtomUserPrintLowPeakSize))
        {
            MI_SYS_CHUNK_StatMemoryUsagePrintk(pst_chunk_mgr);
            pst_chunk_mgr->bPrintLowPeakInfo = FALSE;
        }
    }

    CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
}

void MI_SYS_CHUNK_ExchangeBufinfo(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, void *pUsrData)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = (MI_SYS_IMPL_ModDev_t *)pUsrData;
    MI_SYS_CHUNK_Info_t *chunk;
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ModDev_t *pstModDevTmp;

    CamOsTsemDown(&pst_chunk_mgr->pstSemLock);
    MI_SYS_CHECK_MAGIC(716, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk = pst_chunk_mgr->pstChunks;
    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(721, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);
        if (chunk->v2Private)
        {
            pstDevChn = MI_SYS_IMPL_GetDevChnInfo(chunk->v2Private);
            if (pstDevChn)
            {
                if (pstDevChn->pstModDev == pstModDev)
                {
                    chunk->v2Private = 0;
                }
            }
            else
            {
                pstModDevTmp = MI_SYS_BUFINFO_MODDEV(chunk->v2Private);
                if (pstModDevTmp && pstModDev == pstModDevTmp)
                {
                    chunk->v2Private = 0;
                }
            }
        }
        chunk = chunk->next;
    }

    CamOsTsemUp(&pst_chunk_mgr->pstSemLock);
}
