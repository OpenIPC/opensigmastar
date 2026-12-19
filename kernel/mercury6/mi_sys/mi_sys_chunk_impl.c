#include <linux/seq_file.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_chunk_impl.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_mma_heap_impl.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_debug.h"

#define __MI_SYS_CHUNK_MAGIC_NUM__ 0x48454150

#ifndef __MI_SYS_BUFINFO_MAGIC_NUM__
#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e000000000000ULL
#define MI_SYS_MAGIC_NUM(x) ((x) & 0xffff000000000000ULL)
#endif
#ifndef __MI_SYS_DEVCHN_MAGIC_NUM__
#define __MI_SYS_DEVCHN_MAGIC_NUM__ 0x4d43484e
#endif
#ifndef __MI_SYS_MAGIC_NUM__
#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#endif

MI_SYS_DevChn_t *_MI_SYS_IMPL_GetDevChnInfo(MI_U64 u64BufInfo);

extern CamOsTsem_t g_mmaListSemlock;
extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsAtomic_t g_atomMmuPrintLog;

void dump_chunk_mgr(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_chunk_mgr_t *pst_chunk_mgr);
void dump_chunk_mgr_printk(mi_sys_chunk_mgr_t *pst_chunk_mgr);
MI_S32 MI_SYS_ReCountMemPeak(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void stat_memory_usage_printk(mi_sys_chunk_mgr_t *pst_chunk_mgr);
int stat_memory_usage(struct seq_file *handle, void *pArg);
int mi_sys_init_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size);
void mi_sys_deinit_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr);
static inline mi_sys_chunk_t *split_chunk(mi_sys_chunk_t *chunk, int length, MI_BOOL bTailAlloc);
static inline void shrink_used_chunk(mi_sys_chunk_t *chunk, int target_length);
static inline mi_sys_chunk_t *occupy_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, mi_sys_chunk_t *chunk, int length, const char *name, MI_BOOL bTailAlloc);
int mi_sys_alloc_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, MI_BOOL bTailAlloc);
void mi_sys_shrink_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap, long unsigned int target_length);
void mi_sys_free_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap);
void mi_sys_exchange_bufinfo_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, MI_SYS_EXCHANGE_BUFINFO_TYPE_e eExchangeBufInfoType, void *pUsrData);
int mi_sys_merge_sram_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, MI_U64 *pu64Private, long unsigned int *old_offset_in_heap, long unsigned int *new_offset_in_heap);

void dump_chunk_mgr(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_chunk_mgr_t *pst_chunk_mgr)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);
    handle.OnPrintOut(handle, "chunk_mgr info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "avail", "used", "HighPeak", "LowPeak");
    handle.OnPrintOut(handle, "%20lx%20lx%20lx%20lx%20lx%20lx\n", pst_chunk_mgr->offset, pst_chunk_mgr->length,
                      pst_chunk_mgr->avail, pst_chunk_mgr->length - pst_chunk_mgr->avail,
                      CamOsAtomicRead(&pst_chunk_mgr->atomHighPeakSize),
                      CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize));

    chunk = pst_chunk_mgr->chunks;
    handle.OnPrintOut(handle, "\neach chunk info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name", "pid", "Module");

    while (chunk)
    {
        int pid = -1;
        char prefix_name[16] = "mi_sys";
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_SYS_ModDev_t *pstModDev = NULL;
        MI_ModuleId_e eModId = E_MI_MODULE_ID_SYS;

        if (chunk->used == 1 && chunk->u64Private)
        {
            MI_U64 u64BufInfo = chunk->u64Private;

            MI_SYS_BUG_ON(66, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(70, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                pid = pstDevChn->s32Pid;
                eModId = pstDevChn->pstModDev->eModuleId;
            }
            else
            {
                pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64BufInfo >> 16);
                if (pstModDev)
                    eModId = pstModDev->eModuleId;
            }
        }

        _MI_SYS_IMPL_ModuleIdToPrefixName(eModId, prefix_name);

        if (!strlen(chunk->buf_name))
            handle.OnPrintOut(handle, "%20lx%20lx%20x%20s%20d%20s\n", chunk->offset, chunk->length, chunk->used,
                              chunk->used == 1 ? chunk->task_comm : "NA", pid, prefix_name);
        else
            handle.OnPrintOut(handle, "%20lx%20lx%20x%20s%20d%20s\n", chunk->offset, chunk->length, chunk->used,
                              chunk->used == 1 ? chunk->buf_name : "NA", pid, prefix_name);

        chunk = chunk->next;
    }
    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void dump_chunk_mgr_printk(mi_sys_chunk_mgr_t *pst_chunk_mgr)
{
    mi_sys_chunk_t *chunk;
    MI_BOOL bEnableLog = CamOsAtomicRead(&g_atomMmuPrintLog);

    if (!bEnableLog)
    {
        CamOsTsemDown(&pst_chunk_mgr->semlock);
    }
    MI_SYS_PRINTK_OR_KMSG(bEnableLog, 113, "chunk_mgr info:\n");
    MI_SYS_PRINTK_OR_KMSG(bEnableLog, 114, "%20s%20s%20s\n", "offset", "length", "avail");
    MI_SYS_PRINTK_OR_KMSG(bEnableLog, 115, "%20lx%20lx%20lx\n", pst_chunk_mgr->offset, pst_chunk_mgr->length,
                          pst_chunk_mgr->avail);

    chunk = pst_chunk_mgr->chunks;
    MI_SYS_PRINTK_OR_KMSG(bEnableLog, 118, "\neach chunk info:\n");
    MI_SYS_PRINTK_OR_KMSG(bEnableLog, 119, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name",
                          "pid", "Module");

    while (chunk)
    {
        int pid = -1;
        char prefix_name[16] = "mi_sys";
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_SYS_ModDev_t *pstModDev = NULL;
        MI_ModuleId_e eModId = E_MI_MODULE_ID_SYS;

        if (chunk->used == 1 && chunk->u64Private)
        {
            MI_U64 u64BufInfo = chunk->u64Private;

            MI_SYS_BUG_ON(134, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(138, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                pid = pstDevChn->s32Pid;
                eModId = pstDevChn->pstModDev->eModuleId;
            }
            else
            {
                pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64BufInfo >> 16);
                if (pstModDev)
                    eModId = pstModDev->eModuleId;
            }
        }

        _MI_SYS_IMPL_ModuleIdToPrefixName(eModId, prefix_name);

        if (!strlen(chunk->buf_name))
            MI_SYS_PRINTK_OR_KMSG(bEnableLog, 158, "%20lx%20lx%20x%20s%20x%20s\n", chunk->offset, chunk->length,
                                  chunk->used, chunk->used == 1 ? chunk->task_comm : "NA", pid, prefix_name);
        else
            MI_SYS_PRINTK_OR_KMSG(bEnableLog, 163, "%20lx%20lx%20x%20s%20x%20s\n", chunk->offset, chunk->length,
                                  chunk->used, chunk->used == 1 ? chunk->buf_name : "NA", pid, prefix_name);

        chunk = chunk->next;
    }
    if (!bEnableLog)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
    }
}

MI_S32 MI_SYS_ReCountMemPeak(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_sys_mma_allocator_t *pstMmaAllocator;
    struct CamOsListHead_t *pos, *q;
    MI_U32 u32LowPeakSize, u32HighPeakSize;

    u32LowPeakSize = CamOsStrtoul((char *)argv[2], NULL, 0);
    u32HighPeakSize = CamOsStrtoul((char *)argv[3], NULL, 0);

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        if (strcmp(pstMmaAllocator->heap_name, (char *)argv[1]))
        {
            CamOsTsemDown(&pstMmaAllocator->chunk_mgr.semlock);
            CamOsAtomicSet(&pstMmaAllocator->chunk_mgr.atomHighPeakSize, 0);
            CamOsAtomicSet(&pstMmaAllocator->chunk_mgr.atomLowPeakSize, 0);
            if (u32LowPeakSize)
            {
                CamOsAtomicSet(&pstMmaAllocator->chunk_mgr.atomUserPrintLowPeakSize, u32LowPeakSize);
                pstMmaAllocator->chunk_mgr.bPrintLowPeakInfo = TRUE;
            }
            if (u32HighPeakSize)
            {
                CamOsAtomicSet(&pstMmaAllocator->chunk_mgr.atomUserPrintHighPeakSize, u32HighPeakSize);
                pstMmaAllocator->chunk_mgr.bPrintHighPeakInfo = TRUE;
            }
            CamOsTsemUp(&pstMmaAllocator->chunk_mgr.semlock);
        }
    }

    CamOsTsemUp(&g_mmaListSemlock);

    return MI_SUCCESS;
}

void stat_memory_usage_printk(mi_sys_chunk_mgr_t *pst_chunk_mgr)
{
    MI_ModuleId_e eModuleId = E_MI_MODULE_ID_MAX;
    MI_U32 u32Index;
    char prefix_name[16] = "mi_sys";
    MI_BOOL bExist;
    MI_U64 u64ModuleUsdTotalSize, u64TotalSize = 0;
    mi_sys_chunk_t *chunk;

    for (u32Index = 0; u32Index < E_MI_MODULE_ID_MAX; u32Index++)
    {
        struct CamOsListHead_t mem_sort_list;
        mi_sys_chunk_t *pChunkTmp, *pChunkTmp1;

        bExist = FALSE;
        u64ModuleUsdTotalSize = 0;
        _MI_SYS_IMPL_ModuleIdToPrefixName(u32Index, prefix_name);
        CAM_OS_INIT_LIST_HEAD(&mem_sort_list);

        chunk = pst_chunk_mgr->chunks;
        while (chunk)
        {
            if (chunk->used == 1)
            {
                MI_SYS_DevChn_t *pstDevChn = NULL;
                MI_SYS_ModDev_t *pstModDev = NULL;
                MI_U64 u64BufInfo = chunk->u64Private;

                if (u64BufInfo)
                {
                    MI_SYS_BUG_ON(245, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
                    if (pstDevChn)
                    {
                        MI_SYS_BUG_ON(249, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                        pstModDev = pstDevChn->pstModDev;
                        eModuleId = pstModDev->eModuleId;
                    }
                    else
                    {
                        pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64BufInfo >> 16);
                        if (pstModDev)
                            eModuleId = pstModDev->eModuleId;
                    }
                }
                else
                {
                    if (!strncmp("mma_heap_codec", chunk->buf_name, strlen("mma_heap_codec")))
                        eModuleId = E_MI_MODULE_ID_VENC;
                    else if (!strncmp("mma_heap_ipu", chunk->buf_name, strlen("mma_heap_ipu")))
                        eModuleId = E_MI_MODULE_ID_IPU;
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
                            if ((strlen(pChunkTmp->buf_name) > strlen(chunk->buf_name))
                                || ((strlen(pChunkTmp->buf_name) == strlen(chunk->buf_name))
                                    && (strcmp(pChunkTmp->buf_name, chunk->buf_name) >= 0)))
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

int stat_memory_usage(struct seq_file *handle, void *pArg)
{
    MI_ModuleId_e eModuleId = E_MI_MODULE_ID_MAX;
    MI_U32 u32Index;
    char prefix_name[16] = "mi_sys";
    MI_BOOL bExist;
    MI_U64 u64ModuleUsdTotalSize, u64TotalSize = 0;
    mi_sys_chunk_t *chunk;

    for (u32Index = 0; u32Index < E_MI_MODULE_ID_MAX; u32Index++)
    {
        mi_sys_mma_allocator_t *pst_mma_allocator;
        struct CamOsListHead_t *pos;
        struct CamOsListHead_t mem_sort_list;
        mi_sys_chunk_t *pChunkTmp, *pChunkTmp1;

        CamOsTsemDown(&g_mmaListSemlock);
        bExist = FALSE;
        u64ModuleUsdTotalSize = 0;
        _MI_SYS_IMPL_ModuleIdToPrefixName(u32Index, prefix_name);
        CAM_OS_INIT_LIST_HEAD(&mem_sort_list);
        CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
            MI_SYS_BUG_ON(337, !pst_mma_allocator);

            if (!strncmp("imi_mma_heap", pst_mma_allocator->heap_name, strlen("imi_mma_heap")))
                continue;

            chunk = pst_mma_allocator->chunk_mgr.chunks;
            while (chunk)
            {
                if (chunk->used == 1)
                {
                    MI_SYS_DevChn_t *pstDevChn = NULL;
                    MI_SYS_ModDev_t *pstModDev = NULL;
                    MI_U64 u64BufInfo = chunk->u64Private;

                    if (u64BufInfo)
                    {
                        MI_SYS_BUG_ON(352, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                        pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
                        if (pstDevChn)
                        {
                            MI_SYS_BUG_ON(356, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                            pstModDev = pstDevChn->pstModDev;
                            eModuleId = pstModDev->eModuleId;
                        }
                        else
                        {
                            pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64BufInfo >> 16);
                            if (pstModDev)
                                eModuleId = pstModDev->eModuleId;
                        }
                    }
                    else
                    {
                        if (!strncmp("mma_heap_codec", chunk->buf_name, strlen("mma_heap_codec")))
                            eModuleId = E_MI_MODULE_ID_VENC;
                        else if (!strncmp("mma_heap_ipu", chunk->buf_name, strlen("mma_heap_ipu")))
                            eModuleId = E_MI_MODULE_ID_IPU;
                        else
                            eModuleId = E_MI_MODULE_ID_SYS;
                    }

                    if (eModuleId == u32Index)
                    {
                        if (!bExist)
                        {
                            seq_printf(handle, "%20s\n", prefix_name);
                        }

                        if (CAM_OS_LIST_EMPTY(&mem_sort_list))
                        {
                            _CAM_OS_LIST_ADD(&chunk->sort_list, &mem_sort_list, mem_sort_list.pNext);
                        }
                        else
                        {
                            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &mem_sort_list, sort_list)
                            {
                                if ((strlen(pChunkTmp->buf_name) > strlen(chunk->buf_name))
                                    || ((strlen(pChunkTmp->buf_name) == strlen(chunk->buf_name))
                                        && (strcmp(pChunkTmp->buf_name, chunk->buf_name) >= 0)))
                                {
                                    _CAM_OS_LIST_ADD(&chunk->sort_list, pChunkTmp->sort_list.pPrev,
                                                     &pChunkTmp->sort_list);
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
        }

        if (bExist)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &mem_sort_list, sort_list)
            {
                seq_printf(handle, "%40s%20lx\n", pChunkTmp->buf_name, pChunkTmp->length);
                CAM_OS_LIST_DEL(&pChunkTmp->sort_list);
            }
            seq_printf(handle, "%40s%20llx\n", "TotalSize", u64ModuleUsdTotalSize);
        }
        u64TotalSize += u64ModuleUsdTotalSize;
        CamOsTsemUp(&g_mmaListSemlock);
    }
    seq_printf(handle, "%40s%20llx\n", "AllTotalSize", u64TotalSize);

    return 0;
}

CamOsMemCache_t g_miSysChunkCachep;

int mi_sys_init_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemInit(&pst_chunk_mgr->semlock, 1);
    CamOsTsemDown(&pst_chunk_mgr->semlock);

    chunk = CamOsMemCacheAlloc(&g_miSysChunkCachep);
    if (!chunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        DBG_ERR(440, " fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    CAM_OS_INIT_LIST_HEAD(&pst_chunk_mgr->children_list);
    pst_chunk_mgr->chunks = chunk;
    pst_chunk_mgr->offset = 0;
    pst_chunk_mgr->length = size;
    pst_chunk_mgr->avail = size;
    pst_chunk_mgr->u64Private = 0;
    CamOsAtomicSet(&pst_chunk_mgr->atomHighPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomLowPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomUserPrintLowPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomUserPrintHighPeakSize, 0);

    MI_SYS_SET_MAGIC(454, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk->offset = pst_chunk_mgr->offset;
    chunk->length = pst_chunk_mgr->avail;
    chunk->u64Private = 0;
    chunk->used = 0;

    MI_SYS_SET_MAGIC(461, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk->prev = NULL;
    chunk->next = NULL;

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void mi_sys_deinit_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr)
{
    mi_sys_chunk_t *chunk;
    void *next;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_BUG_ON(478, pst_chunk_mgr->avail != pst_chunk_mgr->length - pst_chunk_mgr->offset);
    MI_SYS_BUG_ON(479, !pst_chunk_mgr->chunks);
    MI_SYS_BUG_ON(480, pst_chunk_mgr->chunks->used);
    MI_SYS_BUG_ON(481, pst_chunk_mgr->chunks->next);
    MI_SYS_BUG_ON(482, pst_chunk_mgr->chunks->offset != pst_chunk_mgr->offset);
    MI_SYS_BUG_ON(483, pst_chunk_mgr->chunks->length != pst_chunk_mgr->avail);

    MI_SYS_CHECK_MAGIC(485, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk = pst_chunk_mgr->chunks;
    while (chunk)
    {
        next = chunk->next;
        MI_SYS_CLEAR_MAGIC(490, chunk);
        CamOsMemCacheFree(&g_miSysChunkCachep, chunk);
        chunk = next;
    }

    MI_SYS_CLEAR_MAGIC(495, pst_chunk_mgr);

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    CamOsTsemDeinit(&pst_chunk_mgr->semlock);
}

static inline mi_sys_chunk_t *split_chunk(mi_sys_chunk_t *chunk, int length, MI_BOOL bTailAlloc)
{
    mi_sys_chunk_t *newchunk;

    MI_SYS_CHECK_MAGIC(509, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (chunk->length == length)
        return chunk;

    MI_SYS_ASSERT(517, chunk->length > length);
    newchunk = CamOsMemCacheAlloc(&g_miSysChunkCachep);
    if (!newchunk)
    {
        DBG_ERR(521, " fail\n");
        return NULL;
    }

    memset(newchunk, 0, sizeof(mi_sys_chunk_t));

    if (bTailAlloc)
    {
        newchunk->offset = chunk->offset + chunk->length - length;
        newchunk->length = length;

        chunk->length -= length;
    }
    else
    {
        newchunk->offset = chunk->offset + length;
        newchunk->length = chunk->length - length;

        chunk->length = length;
    }

    newchunk->prev = chunk;
    newchunk->next = chunk->next;
    if (chunk->next)
    {
        chunk->next->prev = newchunk;
    }
    chunk->next = newchunk;

    MI_SYS_SET_MAGIC(556, newchunk, __MI_SYS_CHUNK_MAGIC_NUM__);
    if (bTailAlloc)
        return newchunk;

    return chunk;
}

static inline void shrink_used_chunk(mi_sys_chunk_t *chunk, int target_length)
{
    mi_sys_chunk_t *newchunk;

    MI_SYS_CHECK_MAGIC(571, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(572, chunk->used == 1);

    if (chunk->length == target_length)
        return;

    MI_SYS_ASSERT(579, chunk->length > target_length);
    newchunk = CamOsMemCacheAlloc(&g_miSysChunkCachep);
    if (!newchunk)
    {
        DBG_ERR(583, " fail\n");
        return;
    }

    newchunk->offset = chunk->offset + target_length;
    newchunk->length = chunk->length - target_length;

    newchunk->used = 0;

    chunk->length = target_length;

    newchunk->prev = chunk;
    newchunk->next = chunk->next;
    if (chunk->next)
    {
        chunk->next->prev = newchunk;
    }
    chunk->next = newchunk;

    MI_SYS_SET_MAGIC(603, newchunk, __MI_SYS_CHUNK_MAGIC_NUM__);
}

static inline mi_sys_chunk_t *occupy_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, mi_sys_chunk_t *chunk, int length, const char *name, MI_BOOL bTailAlloc)
{
    MI_SYS_CHECK_MAGIC(611, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_CHECK_MAGIC(612, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(613, chunk->used == 0);

    chunk = split_chunk(chunk, length, bTailAlloc);
    if (!chunk)
        return NULL;

    MI_SYS_BUG_ON(621, chunk->used);
    chunk->used = 1;

    CamOsThreadGetName(NULL, chunk->task_comm, sizeof(chunk->task_comm));
    if (name)
    {
        memset(chunk->buf_name, 0, sizeof(chunk->buf_name));
        CamOsSnprintf(chunk->buf_name, sizeof(chunk->buf_name), "%s", name);
    }

    pst_chunk_mgr->avail -= length;

    return chunk;
}

int mi_sys_alloc_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, MI_BOOL bTailAlloc)
{
    mi_sys_chunk_t *chunk;
    mi_sys_chunk_t *retChunk = NULL;
    mi_sys_chunk_t *bestFree = NULL;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_ASSERT(657, offset_in_heap);

    MI_SYS_CHECK_MAGIC(659, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (pst_chunk_mgr->avail < size_to_alloc)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);

        DBG_INFO(666, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx alloc_owner:%s\n", __FUNCTION__, 666,
                 pst_chunk_mgr->avail, size_to_alloc, name);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    if (size_to_alloc == 0)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        DBG_WRN(693, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx\n", __FUNCTION__, 693, pst_chunk_mgr->avail,
                size_to_alloc);
        *offset_in_heap = -1;
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    chunk = pst_chunk_mgr->chunks;
    MI_SYS_CHECK_MAGIC(700, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (bTailAlloc)
    {
        while (chunk->next)
        {
            MI_SYS_ASSERT(707, chunk->offset + chunk->length == chunk->next->offset);
            chunk = chunk->next;
            MI_SYS_CHECK_MAGIC(709, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
        }
    }

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(715, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (!chunk->used && chunk->length >= size_to_alloc)
        {
            if (!bestFree || chunk->length < bestFree->length)
            {
                bestFree = chunk;
                if (bTailAlloc)
                    break;
            }

            if (chunk->length == size_to_alloc)
                break;
        }

        chunk = bTailAlloc ? chunk->prev : chunk->next;
    }

    if (bestFree)
    {
        retChunk = occupy_chunk(pst_chunk_mgr, bestFree, size_to_alloc, name, bTailAlloc);
    }

    if (!retChunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    *offset_in_heap = retChunk->offset;

    retChunk->u64Private = pst_chunk_mgr->u64Private;
    if (retChunk->u64Private)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_U64 u64BufInfo = pst_chunk_mgr->u64Private;

        MI_SYS_BUG_ON(773, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(777, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            if (CamOsAtomicRead(&pstDevChn->s32ChnUsdPeakBufSize)
                < CamOsAtomicAddReturn(&pstDevChn->s32ChnUsdCurrentBufSize, size_to_alloc))
            {
                CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, CamOsAtomicRead(&pstDevChn->s32ChnUsdCurrentBufSize));
            }
        }
        else
        {
            MI_SYS_ModDev_t *pstModDev = NULL;

            pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64BufInfo >> 16);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(791, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                if (CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize)
                    < CamOsAtomicAddReturn(&pstModDev->s32DevUsdCurrentBufSize, size_to_alloc))
                {
                    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
                }
            }
        }
    }

    if (pst_chunk_mgr->length - pst_chunk_mgr->avail > CamOsAtomicRead(&pst_chunk_mgr->atomHighPeakSize))
    {
        CamOsAtomicSet(&pst_chunk_mgr->atomHighPeakSize, pst_chunk_mgr->length - pst_chunk_mgr->avail);
        if (pst_chunk_mgr->bPrintHighPeakInfo
            && CamOsAtomicRead(&pst_chunk_mgr->atomHighPeakSize) > CamOsAtomicRead(&pst_chunk_mgr->atomUserPrintHighPeakSize))
        {
            stat_memory_usage_printk(pst_chunk_mgr);
            pst_chunk_mgr->bPrintHighPeakInfo = FALSE;
        }
    }

    MI_SYS_PRINTK_OR_KMSG(CamOsAtomicRead(&g_atomMmuPrintLog), 812, "alloc buf offset:%lx size:%lx buf_name:%s\n",
                          *offset_in_heap, size_to_alloc, name);

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void mi_sys_shrink_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap, long unsigned int target_length)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(823, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(829, " fail\n");
        MI_SYS_BUG_ON(830, 1);
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(837, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(847, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            MI_SYS_BUG_ON(849, 1);
        }

        if (chunk->used)
            break;

        DBG_ERR(855, "can't find chunk at offset_in_heap=0x%lx , mi_sys_shrink_chunk(0x%lx, 0x%lx)\n", offset_in_heap,
                chunk->offset, chunk->length);
        MI_SYS_BUG_ON(857, 1);
    }

    if (chunk->length > target_length)
    {
        pst_chunk_mgr->avail += chunk->length - target_length;
        shrink_used_chunk(chunk, target_length);
        MI_SYS_ASSERT(875, chunk->length == target_length);
    }
    else if (chunk->length < target_length)
    {
        DBG_ERR(868, "Invalid parameter, chunk length%u less than target length%u\n", chunk->length, target_length);
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void mi_sys_free_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(894, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(900, " fail\n");
        MI_SYS_BUG_ON(901, 1);
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(908, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(918, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            MI_SYS_BUG_ON(920, 1);
        }

        if (chunk->used)
            break;

        DBG_ERR(926, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap, chunk->offset,
                chunk->length);
        MI_SYS_BUG_ON(928, 1);
    }

    if (chunk->u64Private)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_U64 u64BufInfo = chunk->u64Private;

        MI_SYS_BUG_ON(941, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(945, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            CamOsAtomicSubReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length);
        }
        else
        {
            MI_SYS_ModDev_t *pstModDev = NULL;

            pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64BufInfo >> 16);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(954, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                CamOsAtomicSubReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length);
            }
        }
    }

    MI_SYS_PRINTK_OR_KMSG(CamOsAtomicRead(&g_atomMmuPrintLog), 960, "free buf offset:%lx size:%lx buf_name:%s\n",
                          offset_in_heap, chunk->length, chunk->buf_name);

    pst_chunk_mgr->avail += chunk->length;
    chunk->used = 0;

    if (chunk->prev && !chunk->prev->used)
    {
        mi_sys_chunk_t *prev = chunk->prev;

        MI_SYS_BUG_ON(970, prev->offset + prev->length != chunk->offset);

        prev->length += chunk->length;

        prev->next = chunk->next;
        if (chunk->next)
        {
            chunk->next->prev = prev;
        }

        MI_SYS_CLEAR_MAGIC(981, chunk);
        CamOsMemCacheFree(&g_miSysChunkCachep, chunk);
        chunk = prev;
    }

    if (chunk->next && !chunk->next->used)
    {
        mi_sys_chunk_t *next = chunk->next;

        MI_SYS_BUG_ON(996, chunk->offset + chunk->length != next->offset);

        chunk->length += next->length;

        chunk->next = next->next;
        if (next->next)
        {
            next->next->prev = chunk;
        }

        MI_SYS_CLEAR_MAGIC(1006, next);

        CamOsMemCacheFree(&g_miSysChunkCachep, next);
    }

    if (pst_chunk_mgr->length - pst_chunk_mgr->avail < CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize)
        || !CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize))
    {
        CamOsAtomicSet(&pst_chunk_mgr->atomLowPeakSize, pst_chunk_mgr->length - pst_chunk_mgr->avail);
        if (pst_chunk_mgr->bPrintLowPeakInfo
            && CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize) < CamOsAtomicRead(&pst_chunk_mgr->atomUserPrintLowPeakSize))
        {
            stat_memory_usage_printk(pst_chunk_mgr);
            pst_chunk_mgr->bPrintLowPeakInfo = FALSE;
        }
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void mi_sys_exchange_bufinfo_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, MI_SYS_EXCHANGE_BUFINFO_TYPE_e eExchangeBufInfoType, void *pUsrData)
{
    mi_sys_chunk_t *chunk;
    long unsigned int offset_in_heap;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(1038, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk = pst_chunk_mgr->chunks;

    if (eExchangeBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY)
    {
        offset_in_heap = (long unsigned int)pUsrData;
        if (offset_in_heap < pst_chunk_mgr->offset
            || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
        {
            DBG_ERR(1050, " fail\n");
            MI_SYS_BUG_ON(1051, 1);
        }

        while (chunk)
        {
            MI_SYS_CHECK_MAGIC(1055, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

            if (chunk->offset + chunk->length <= offset_in_heap)
            {
                chunk = chunk->next;
                continue;
            }
            if (chunk->offset != offset_in_heap)
            {
                DBG_ERR(1065, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                        chunk->offset, chunk->length, chunk->used);
                MI_SYS_BUG_ON(1067, 1);
            }

            if (chunk->used)
            {
                if (chunk->u64Private)
                {
                    MI_SYS_DevChn_t *pstDevChn = NULL;
                    MI_U64 u64BufInfo = chunk->u64Private;

                    MI_SYS_BUG_ON(1089, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
                    if (pstDevChn)
                    {
                        MI_SYS_BUG_ON(1093, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                        CamOsAtomicSubReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length);
                    }
                    else
                    {
                        MI_SYS_ModDev_t *pstModDev = NULL;

                        pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64BufInfo >> 16);
                        if (pstModDev)
                        {
                            MI_SYS_BUG_ON(1102, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                            CamOsAtomicSubReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length);
                        }
                    }
                }
                break;
            }

            DBG_ERR(1073, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap,
                    chunk->offset, chunk->length);
            MI_SYS_BUG_ON(1075, 1);
        }

        if (pst_chunk_mgr->u64Private)
        {
            MI_SYS_DevChn_t *pstDevChn = NULL;
            MI_U64 u64BufInfo = pst_chunk_mgr->u64Private;

            MI_SYS_BUG_ON(1116, MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(1120, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                if (CamOsAtomicRead(&pstDevChn->s32ChnUsdPeakBufSize)
                    < CamOsAtomicAddReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length))
                {
                    CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, CamOsAtomicRead(&pstDevChn->s32ChnUsdCurrentBufSize));
                }
            }
            else
            {
                MI_SYS_ModDev_t *pstModDev = NULL;

                pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(u64BufInfo >> 16);
                if (pstModDev)
                {
                    MI_SYS_BUG_ON(1134, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                    if (CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize)
                        < CamOsAtomicAddReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length))
                    {
                        CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
                    }
                }
            }
            chunk->u64Private = pst_chunk_mgr->u64Private;
        }
    }
    else if (eExchangeBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE)
    {
        while (chunk)
        {
            MI_SYS_CHECK_MAGIC(1151, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
            if (chunk->u64Private)
            {
                MI_SYS_DevChn_t *pstDevChn = NULL;

                pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(chunk->u64Private);
                if (pstDevChn)
                {
                    if (pstDevChn->pstModDev == pUsrData)
                        chunk->u64Private = 0;
                }
                else
                {
                    MI_SYS_ModDev_t *pstModDev = NULL;

                    MI_SYS_BUG_ON(1166, MI_SYS_MAGIC_NUM(chunk->u64Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(chunk->u64Private >> 16);
                    if (pstModDev && pstModDev == pUsrData)
                        chunk->u64Private = 0;
                }
            }
            chunk = chunk->next;
        }
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

int mi_sys_merge_sram_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, MI_U64 *pu64Private, long unsigned int *old_offset_in_heap, long unsigned int *new_offset_in_heap)
{
    mi_sys_chunk_t *chunk;
    MI_BOOL bMergechunk = FALSE;
    MI_SYS_ModDev_t *pstModDev;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_ASSERT(1199, old_offset_in_heap);
    MI_SYS_ASSERT(1200, new_offset_in_heap);

    MI_SYS_CHECK_MAGIC(1202, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk = pst_chunk_mgr->chunks;
    MI_SYS_CHECK_MAGIC(1205, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    while (chunk->next)
    {
        MI_SYS_ASSERT(1209, chunk->offset + chunk->length == chunk->next->offset);
        chunk = chunk->next;
        MI_SYS_CHECK_MAGIC(1213, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    }

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(1220, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->used)
        {
            MI_SYS_BUG_ON(1225, MI_SYS_MAGIC_NUM(chunk->u64Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstModDev = (MI_SYS_ModDev_t *)(long unsigned int)(chunk->u64Private >> 16);
            if (pstModDev && pstModDev->astModuleDevOps.AllowMoveableSram)
            {
                if (!pstModDev->astModuleDevOps.AllowMoveableSram(pstModDev, pstModDev->u32DevId))
                {
                    chunk = chunk->prev;
                    continue;
                }
            }
        }

        if (chunk->used && chunk->prev && !chunk->prev->used)
        {
            mi_sys_chunk_t *prev = chunk->prev;

            *old_offset_in_heap = chunk->offset;

            chunk->offset = prev->offset;
            prev->offset = chunk->offset + chunk->length;

            if (prev->prev)
            {
                prev->prev->next = chunk;
            }
            chunk->prev = prev->prev;

            if (chunk->next)
            {
                chunk->next->prev = prev;
            }
            prev->next = chunk->next;

            chunk->next = prev;
            prev->prev = chunk;

            MI_SYS_BUG_ON(1268, MI_SYS_MAGIC_NUM(chunk->u64Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            *pu64Private = chunk->u64Private;
            *new_offset_in_heap = chunk->offset;
            if (chunk->offset == 0)
            {
                pst_chunk_mgr->chunks = chunk;
            }

            chunk = chunk->next;

            if (!chunk->used && chunk->next && !chunk->next->used)
            {
                mi_sys_chunk_t *next = chunk->next;

                MI_SYS_BUG_ON(1285, chunk->offset + chunk->length != next->offset);

                chunk->length += next->length;

                chunk->next = next->next;
                if (next->next)
                {
                    next->next->prev = chunk;
                }

                MI_SYS_CLEAR_MAGIC(1295, next);

                CamOsMemCacheFree(&g_miSysChunkCachep, next);

                bMergechunk = TRUE;
            }
            break;
        }

        chunk = chunk->prev;
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);

    return (bMergechunk == TRUE) ? MI_SUCCESS : MI_ERR_SYS_NOMEM;
}
