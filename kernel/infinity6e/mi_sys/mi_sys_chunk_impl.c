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

#define __MI_SYS_CHUNK_MGR_MAGIC_NUM__ 0x37382631
#define __MI_SYS_CHUNK_MAGIC_NUM__ 0x2b181d01

#ifndef __MI_SYS_BUFINFO_MAGIC_NUM__
#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e0000
#define MI_SYS_MAGIC_NUM(x) ((x) & 0xffff0000)
#endif
#ifndef __MI_SYS_DEVCHN_MAGIC_NUM__
#define __MI_SYS_DEVCHN_MAGIC_NUM__ 0x4d43484e
#endif
#ifndef __MI_SYS_MAGIC_NUM__
#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#endif

MI_SYS_DevChn_t *_MI_SYS_IMPL_GetDevChnInfo(MI_U32 u32BufInfo);
MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModuleDevInfo(MI_U32 u32BufInfo);

void dump_chunk_mgr(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_chunk_mgr_t *pst_chunk_mgr);
void dump_chunk_mgr_printk(mi_sys_chunk_mgr_t *pst_chunk_mgr);
int mi_sys_init_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size);
void mi_sys_deinit_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr);
static mi_sys_chunk_t *split_chunk(mi_sys_chunk_t *chunk, int length, bool bTailAlloc);
static void shrink_used_chunk(mi_sys_chunk_t *chunk, int target_length);
static mi_sys_chunk_t *occupy_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, mi_sys_chunk_t *chunk, int length, const char
                                    *name, bool bTailAlloc);
int mi_sys_alloc_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, unsigned long size_to_alloc, unsigned long *offset_in_heap,
                       const char *name, bool bTailAlloc);
void mi_sys_shrink_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap, long unsigned int target_length);
void mi_sys_free_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap);

void dump_chunk_mgr(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_chunk_mgr_t *pst_chunk_mgr)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);
    handle.OnPrintOut(handle, "chunk_mgr info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s\n", "offset", "length", "avail");
    handle.OnPrintOut(handle, "%20lx%20lx%20lx\n", pst_chunk_mgr->offset, pst_chunk_mgr->length, pst_chunk_mgr->avail);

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

        if (chunk->used == 1 && chunk->pPrivate)
        {
            MI_U32 u32BufInfo = (MI_U32)chunk->pPrivate;

            MI_SYS_BUG_ON(48, MI_SYS_MAGIC_NUM(u32BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u32BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(52, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                pid = pstDevChn->s32Pid;
                eModId = pstDevChn->pstModDev->eModuleId;
            }
            else
            {
                pstModDev = _MI_SYS_IMPL_GetModuleDevInfo(u32BufInfo);
                if (pstModDev)
                    eModId = pstModDev->eModuleId;
            }
            _MI_SYS_IMPL_ModuleIdToPrefixName(eModId, prefix_name);
        }

        if (!chunk->buf_name || !strlen(chunk->buf_name))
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

    CamOsTsemDown(&pst_chunk_mgr->semlock);
    DBG_KMSG(90, "chunk_mgr info:\n");
    DBG_KMSG(91, "%20s%20s%20s\n", "offset", "length", "avail");
    DBG_KMSG(93, "%20lx%20lx%20lx\n", pst_chunk_mgr->offset, pst_chunk_mgr->length,
                          pst_chunk_mgr->avail);

    chunk = pst_chunk_mgr->chunks;
    DBG_KMSG(96, "\neach chunk info:\n");
    DBG_KMSG(97, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name",
                          "pid", "Module");

    while (chunk)
    {
        int pid = -1;
        char prefix_name[16] = "mi_sys";
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_SYS_ModDev_t *pstModDev = NULL;
        MI_ModuleId_e eModId = E_MI_MODULE_ID_SYS;

        if (chunk->used == 1 && chunk->pPrivate)
        {
            MI_U32 u32BufInfo = (MI_U32)chunk->pPrivate;

            MI_SYS_BUG_ON(111, MI_SYS_MAGIC_NUM(u32BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u32BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(115, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                pid = pstDevChn->s32Pid;
                eModId = pstDevChn->pstModDev->eModuleId;
            }
            else
            {
                pstModDev = _MI_SYS_IMPL_GetModuleDevInfo(u32BufInfo);
                if (pstModDev)
                    eModId = pstModDev->eModuleId;
            }
            _MI_SYS_IMPL_ModuleIdToPrefixName(eModId, prefix_name);
        }

        if (!chunk->buf_name || !strlen(chunk->buf_name))
            DBG_KMSG(134, "%20lx%20lx%20x%20s%20x%20s\n", chunk->offset, chunk->length,
                                  chunk->used, chunk->used == 1 ? chunk->task_comm : "NA", pid, prefix_name);
        else
            DBG_KMSG(139, "%20lx%20lx%20x%20s%20x%20s\n", chunk->offset, chunk->length,
                                  chunk->used, chunk->used == 1 ? chunk->buf_name : "NA", pid, prefix_name);

        chunk = chunk->next;
    }
    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

CamOsMemCache_t g_mi_sys_chunk_cachep;

int mi_sys_init_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemInit(&pst_chunk_mgr->semlock, 1);
    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_ASSERT(158, (size & (PAGE_SIZE - 1)) == 0);

    chunk = CamOsMemCacheAlloc(&g_mi_sys_chunk_cachep);
    if (!chunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        DBG_ERR(164, " fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    CAM_OS_INIT_LIST_HEAD(&pst_chunk_mgr->children_list);
    pst_chunk_mgr->chunks = chunk;
    pst_chunk_mgr->offset = 0;
    pst_chunk_mgr->length = size;
    pst_chunk_mgr->avail = size;

    MI_SYS_SET_MAGIC(173, pst_chunk_mgr, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    chunk->offset = pst_chunk_mgr->offset;
    chunk->length = pst_chunk_mgr->avail;
    chunk->used = 0;
    chunk->prev = NULL;
    chunk->next = NULL;
    MI_SYS_SET_MAGIC(461, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void mi_sys_deinit_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr)
{
    mi_sys_chunk_t *chunk;
    void *next;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_BUG_ON(196, pst_chunk_mgr->avail != pst_chunk_mgr->length- pst_chunk_mgr->offset);
    MI_SYS_BUG_ON(197, !pst_chunk_mgr->chunks);
    MI_SYS_BUG_ON(198, pst_chunk_mgr->chunks->used);
    MI_SYS_BUG_ON(199, pst_chunk_mgr->chunks->next);
    MI_SYS_BUG_ON(200, pst_chunk_mgr->chunks->offset!=pst_chunk_mgr->offset);
    MI_SYS_BUG_ON(201, pst_chunk_mgr->chunks->length!=pst_chunk_mgr->avail);

    MI_SYS_CHECK_MAGIC(203, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    chunk = pst_chunk_mgr->chunks;
    while (chunk)
    {
        next = chunk->next;
        MI_SYS_CLEAR_MAGIC(208, chunk);
        CamOsMemCacheFree(&g_mi_sys_chunk_cachep, chunk);
        chunk = next;
    }

    MI_SYS_CLEAR_MAGIC(213, pst_chunk_mgr);

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    CamOsTsemDeinit(&pst_chunk_mgr->semlock);
}

static mi_sys_chunk_t *split_chunk(mi_sys_chunk_t *chunk, int length, bool bTailAlloc)
{
    mi_sys_chunk_t *newchunk;

    MI_SYS_CHECK_MAGIC(227, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (chunk->length == length)
        return chunk;

    MI_SYS_ASSERT(233, chunk->length > length);
    newchunk = CamOsMemCacheAlloc(&g_mi_sys_chunk_cachep);
    if (!newchunk)
    {
        DBG_ERR(237, " fail\n");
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

static void shrink_used_chunk(mi_sys_chunk_t *chunk, int target_length)
{
    mi_sys_chunk_t *newchunk;

    MI_SYS_CHECK_MAGIC(284, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(285, chunk->used == 1);

    if (chunk->length == target_length)
        return;

    MI_SYS_ASSERT(290, chunk->length > target_length);
    newchunk = CamOsMemCacheAlloc(&g_mi_sys_chunk_cachep);
    if (!newchunk)
    {
        DBG_ERR(294, " fail\n");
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

static mi_sys_chunk_t *occupy_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, mi_sys_chunk_t *chunk, int length, const char
                                    *name, bool bTailAlloc)
{
    MI_SYS_CHECK_MAGIC(322, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);
    MI_SYS_CHECK_MAGIC(323, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(324, chunk->used == 0);

    chunk = split_chunk(chunk, length, bTailAlloc);
    if (!chunk)
        return NULL;

    MI_SYS_BUG_ON(330, chunk->used);
    chunk->used = 1;

    memcpy(chunk->task_comm, current->comm, sizeof(chunk->task_comm));
    if (name)
    {
        memset(chunk->buf_name, 0, sizeof(chunk->buf_name));
        CamOsSnprintf(chunk->buf_name, sizeof(chunk->buf_name), "%s", name);
    }

    pst_chunk_mgr->avail -= length;

    return chunk;
}

int mi_sys_alloc_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, unsigned long size_to_alloc, unsigned long *offset_in_heap,
                       const char *name, bool bTailAlloc)
{
    mi_sys_chunk_t *chunk;
    mi_sys_chunk_t *ret_chunk = NULL;
    mi_sys_chunk_t *best_free = NULL;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_ASSERT(368, offset_in_heap);

    MI_SYS_CHECK_MAGIC(370, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    if (pst_chunk_mgr->avail < size_to_alloc)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);

        DBG_INFO(377, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx alloc_owner:%s\n", __FUNCTION__, 377,
                 pst_chunk_mgr->avail, size_to_alloc, name);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    if (size_to_alloc == 0)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        DBG_WRN(403, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx\n", __FUNCTION__, 403, pst_chunk_mgr->avail,
                size_to_alloc);
        *offset_in_heap = -1;
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    chunk = pst_chunk_mgr->chunks;
    MI_SYS_CHECK_MAGIC(409, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    while (chunk->next)
    {
        MI_SYS_ASSERT(414, chunk->offset + chunk->length == chunk->next->offset);
        chunk = chunk->next;
        MI_SYS_CHECK_MAGIC(418, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    }

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(424, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (!chunk->used && chunk->length >= size_to_alloc)
        {
            if (!best_free || chunk->length < best_free->length)
            {
                best_free = chunk;
                if (bTailAlloc)
                    break;
            }

            if (chunk->length == size_to_alloc)
                break;
        }

        chunk = chunk->prev;
    }

    if (best_free)
    {
        ret_chunk = occupy_chunk(pst_chunk_mgr, best_free, size_to_alloc, name, bTailAlloc);
    }

    if (!ret_chunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    *offset_in_heap = ret_chunk->offset;

    ret_chunk->pPrivate = pst_chunk_mgr->pPrivate;
    if (ret_chunk->pPrivate)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_U32 u32BufInfo = (MI_U32)pst_chunk_mgr->pPrivate;

        MI_SYS_BUG_ON(477, MI_SYS_MAGIC_NUM(u32BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u32BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(481, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            if (CamOsAtomicRead(&pstDevChn->s32ChnUsdPeakBufSize)
                < CamOsAtomicAddReturn(&pstDevChn->s32ChnUsdCurrentBufSize, size_to_alloc))
            {
                CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, CamOsAtomicRead(&pstDevChn->s32ChnUsdCurrentBufSize));
            }
        }
        else
        {
            MI_SYS_ModDev_t *pstModDev = NULL;

            pstModDev = _MI_SYS_IMPL_GetModuleDevInfo(u32BufInfo);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(490, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                if (CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize)
                    < CamOsAtomicAddReturn(&pstModDev->s32DevUsdCurrentBufSize, size_to_alloc))
                {
                    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
                }
            }
        }
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void mi_sys_shrink_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap, long unsigned int target_length)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(507, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(512, " fail\n");
        MI_SYS_BUG_ON(513, 1);
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(520, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(529, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            MI_SYS_BUG_ON(531, 1);
        }

        if (chunk->used)
            break;

        DBG_ERR(537, "can't find chunk at offset_in_heap=0x%lx , mi_sys_shrink_chunk(0x%lx, 0x%lx)\n", offset_in_heap,
                chunk->offset, chunk->length);
        MI_SYS_BUG_ON(539, 1);
    }

    if (chunk->length < target_length)
    {
        DBG_ERR(549, "Invalid parameter, chunk length%u less than target length%u\n", chunk->length, target_length);
    }
    else if (chunk->length > target_length)
    {
        pst_chunk_mgr->avail += chunk->length - target_length;
        shrink_used_chunk(chunk, target_length);
        MI_SYS_ASSERT(556, chunk->length == target_length);
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void mi_sys_free_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(578, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(583, " fail\n");
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        return;
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(591, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(600, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            CamOsTsemUp(&pst_chunk_mgr->semlock);
            return;
        }

        if (chunk->used)
            break;

        DBG_ERR(608, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap, chunk->offset,
                chunk->length);
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        return;
    }

    if (!chunk)
    {
        DBG_ERR(612, "no chunk at 0x%lx\n", offset_in_heap);
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        return;
    }

    if (chunk->pPrivate)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_U32 u32BufInfo = (MI_U32)chunk->pPrivate;

        MI_SYS_BUG_ON(623, MI_SYS_MAGIC_NUM(u32BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u32BufInfo);
        if (pstDevChn)
        {
            BUG_ON(pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            CamOsAtomicSubReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length);
        }
        else
        {
            MI_SYS_ModDev_t *pstModDev = NULL;

            pstModDev = _MI_SYS_IMPL_GetModuleDevInfo(u32BufInfo);
            if (pstModDev)
            {
                BUG_ON(pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                CamOsAtomicSubReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length);
            }
        }
    }

    pst_chunk_mgr->avail += chunk->length;
    chunk->used = 0;

    if (chunk->prev && !chunk->prev->used)
    {
        mi_sys_chunk_t *prev = chunk->prev;

        MI_SYS_BUG_ON(650, prev->offset+prev->length !=chunk->offset);

        prev->length += chunk->length;

        prev->next = chunk->next;
        if (chunk->next)
        {
            chunk->next->prev = prev;
        }

        MI_SYS_CLEAR_MAGIC(659, chunk);
        CamOsMemCacheFree(&g_mi_sys_chunk_cachep, chunk);
        chunk = prev;
    }

    if (chunk->next && !chunk->next->used)
    {
        mi_sys_chunk_t *next = chunk->next;

        MI_SYS_BUG_ON(672, chunk->offset+chunk->length !=next->offset);

        chunk->length += next->length;

        chunk->next = next->next;
        if (next->next)
        {
            next->next->prev = chunk;
        }

        MI_SYS_CLEAR_MAGIC(680, next);

        CamOsMemCacheFree(&g_mi_sys_chunk_cachep, next);
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

