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
#include "mi_sys_impl.h"
#include "mi_sys_debug.h"

#define __MI_SYS_CHUNK_MGR_MAGIC_NUM__ 0x37382631
#define __MI_SYS_CHUNK_MAGIC_NUM__ 0x2b181d01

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
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name");

    while (chunk)
    {
        if (!chunk->buf_name || !strlen(chunk->buf_name))
            handle.OnPrintOut(handle, "%20lx%20lx%20x%20s\n", chunk->offset, chunk->length, chunk->used,
                              chunk->used == 1 ? chunk->task_comm : "NA");
        else
            handle.OnPrintOut(handle, "%20lx%20lx%20x%20s\n", chunk->offset, chunk->length, chunk->used,
                              chunk->used == 1 ? chunk->buf_name : "NA");

        chunk = chunk->next;
    }
    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void dump_chunk_mgr_printk(mi_sys_chunk_mgr_t *pst_chunk_mgr)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);
    DBG_API(54, "chunk_mgr info:\n");
    DBG_API(56, "%20s%20s%20s\n", "offset", "length", "avail");
    DBG_API(57, "%20lx%20lx%20lx\n", pst_chunk_mgr->offset, pst_chunk_mgr->length,
                          pst_chunk_mgr->avail);

    chunk = pst_chunk_mgr->chunks;
    DBG_API(60, "\neach chunk info:\n");
    DBG_API(62, "%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name");

    while (chunk)
    {
        if (!chunk->buf_name || !strlen(chunk->buf_name))
            DBG_API(68, "%20lx%20lx%20x%20s\n", chunk->offset, chunk->length,
                                  chunk->used, chunk->used == 1 ? chunk->task_comm : "NA");
        else
            DBG_API(73, "%20lx%20lx%20x%20s\n", chunk->offset, chunk->length,
                                  chunk->used, chunk->used == 1 ? chunk->buf_name : "NA");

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

    MI_SYS_ASSERT(91, (size & (PAGE_SIZE - 1)) == 0);

    chunk = CamOsMemCacheAlloc(&g_mi_sys_chunk_cachep);
    if (!chunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        DBG_ERR(97, " fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    CAM_OS_INIT_LIST_HEAD(&pst_chunk_mgr->children_list);
    pst_chunk_mgr->chunks = chunk;
    pst_chunk_mgr->offset = 0;
    pst_chunk_mgr->length = size;
    pst_chunk_mgr->avail = size;

    MI_SYS_SET_MAGIC(106, pst_chunk_mgr, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    chunk->offset = pst_chunk_mgr->offset;
    chunk->length = pst_chunk_mgr->avail;
    chunk->used = 0;
    chunk->buf_name[0] = 0;
    chunk->prev = NULL;
    chunk->next = NULL;
    MI_SYS_SET_MAGIC(112, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void mi_sys_deinit_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr)
{
    mi_sys_chunk_t *chunk;
    void *next;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_BUG_ON(129, pst_chunk_mgr->avail != pst_chunk_mgr->length- pst_chunk_mgr->offset);
    MI_SYS_BUG_ON(130, !pst_chunk_mgr->chunks);
    MI_SYS_BUG_ON(131, pst_chunk_mgr->chunks->used);
    MI_SYS_BUG_ON(132, pst_chunk_mgr->chunks->next);
    MI_SYS_BUG_ON(133, pst_chunk_mgr->chunks->offset!=pst_chunk_mgr->offset);
    MI_SYS_BUG_ON(134, pst_chunk_mgr->chunks->length!=pst_chunk_mgr->avail);

    MI_SYS_CHECK_MAGIC(136, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    chunk = pst_chunk_mgr->chunks;
    while (chunk)
    {
        next = chunk->next;
        MI_SYS_CLEAR_MAGIC(141, chunk);
        CamOsMemCacheFree(&g_mi_sys_chunk_cachep, chunk);
        chunk = next;
    }

    MI_SYS_CLEAR_MAGIC(146, pst_chunk_mgr);

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    CamOsTsemDeinit(&pst_chunk_mgr->semlock);
}

static mi_sys_chunk_t *split_chunk(mi_sys_chunk_t *chunk, int length, bool bTailAlloc)
{
    mi_sys_chunk_t *newchunk;

    MI_SYS_CHECK_MAGIC(160, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (chunk->length == length)
        return chunk;

    MI_SYS_ASSERT(166, chunk->length > length);
    newchunk = CamOsMemCacheAlloc(&g_mi_sys_chunk_cachep);
    if (!newchunk)
    {
        DBG_ERR(170, " fail\n");
        return NULL;
    }

    if (bTailAlloc)
    {
        newchunk->offset = chunk->offset + chunk->length - length;
        newchunk->length = length;
        newchunk->used = 0;
        newchunk->buf_name[0] = 0;

        chunk->length -= length;
    }
    else
    {
        newchunk->offset = chunk->offset + length;
        newchunk->length = chunk->length - length;
        newchunk->used = 0;
        newchunk->buf_name[0] = 0;

        chunk->length = length;
    }

    newchunk->prev = chunk;
    newchunk->next = chunk->next;
    if (chunk->next)
    {
        chunk->next->prev = newchunk;
    }
    chunk->next = newchunk;

    MI_SYS_SET_MAGIC(201, newchunk, __MI_SYS_CHUNK_MAGIC_NUM__);
    if (bTailAlloc)
        return newchunk;

    return chunk;
}

static void shrink_used_chunk(mi_sys_chunk_t *chunk, int target_length)
{
    mi_sys_chunk_t *newchunk;

    MI_SYS_CHECK_MAGIC(215, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(216, chunk->used == 1);

    if (chunk->length == target_length)
        return;

    MI_SYS_ASSERT(221, chunk->length > target_length);
    newchunk = CamOsMemCacheAlloc(&g_mi_sys_chunk_cachep);
    if (!newchunk)
    {
        DBG_ERR(225, " fail\n");
        return;
    }

    newchunk->offset = chunk->offset + target_length;
    newchunk->length = chunk->length - target_length;

    newchunk->used = 0;
    newchunk->buf_name[0] = 0;

    chunk->length = target_length;

    newchunk->prev = chunk;
    newchunk->next = chunk->next;
    if (chunk->next)
    {
        chunk->next->prev = newchunk;
    }
    chunk->next = newchunk;

    MI_SYS_SET_MAGIC(245, newchunk, __MI_SYS_CHUNK_MAGIC_NUM__);
}

static mi_sys_chunk_t *occupy_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, mi_sys_chunk_t *chunk, int length, const char
                                    *name, bool bTailAlloc)
{
    MI_SYS_CHECK_MAGIC(253, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);
    MI_SYS_CHECK_MAGIC(254, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(255, chunk->used == 0);

    chunk = split_chunk(chunk, length, bTailAlloc);
    if (!chunk)
        return NULL;

    MI_SYS_BUG_ON(261, chunk->used);
    chunk->used = 1;

    memcpy(chunk->task_comm, current->comm, sizeof(chunk->task_comm));
    if (name)
    {
        memset(chunk->buf_name, 0, sizeof(chunk->buf_name));
        CamOsSnprintf(chunk->buf_name, sizeof(chunk->buf_name), "%s", name);
    }
    else
    {
        chunk->buf_name[0] = 0;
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

    MI_SYS_ASSERT(299, offset_in_heap);

    MI_SYS_CHECK_MAGIC(301, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    if (pst_chunk_mgr->avail < size_to_alloc)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);

        DBG_INFO(308, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx alloc_owner:%s\n", __FUNCTION__, 308,
                 pst_chunk_mgr->avail, size_to_alloc, name);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    if (size_to_alloc == 0)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        DBG_WRN(334, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx\n", __FUNCTION__, 334, pst_chunk_mgr->avail,
                size_to_alloc);
        *offset_in_heap = -1;
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    chunk = pst_chunk_mgr->chunks;
    MI_SYS_CHECK_MAGIC(340, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    while (chunk->next)
    {
        MI_SYS_ASSERT(345, chunk->offset + chunk->length == chunk->next->offset);
        chunk = chunk->next;
        MI_SYS_CHECK_MAGIC(349, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    }

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(355, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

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

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void mi_sys_shrink_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap, long unsigned int target_length)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(411, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(416, " fail\n");
        MI_SYS_BUG_ON(417, 1);
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(424, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(434, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            MI_SYS_BUG_ON(435, 1);
        }

        if (chunk->used)
            break;

        DBG_ERR(442, "can't find chunk at offset_in_heap=0x%lx , mi_sys_shrink_chunk(0x%lx, 0x%lx)\n", offset_in_heap,
                chunk->offset, chunk->length);
        MI_SYS_BUG_ON(443, 1);
    }

    if (chunk->length <= target_length)
    {
        if (chunk->length < target_length)
            DBG_ERR(454, "Invalid parameter, chunk length%u less than target length%u\n", chunk->length, target_length);
    }
    else
    {
        pst_chunk_mgr->avail += chunk->length - target_length;
        shrink_used_chunk(chunk, target_length);
        MI_SYS_ASSERT(460, chunk->length == target_length);
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void mi_sys_free_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(482, pst_chunk_mgr, mi_sys_chunk_mgr_t, __MI_SYS_CHUNK_MGR_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(487, " fail\n");
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        return;
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(495, chunk, mi_sys_chunk_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(505, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            CamOsTsemUp(&pst_chunk_mgr->semlock);
            return;
        }

        if (chunk->used)
            break;

        DBG_ERR(513, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap, chunk->offset,
                chunk->length);
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        return;
    }

    pst_chunk_mgr->avail += chunk->length;
    chunk->used = 0;

    if (chunk->prev && !chunk->prev->used)
    {
        mi_sys_chunk_t *prev = chunk->prev;

        MI_SYS_BUG_ON(529, prev->offset+prev->length !=chunk->offset);

        prev->length += chunk->length;

        prev->next = chunk->next;
        if (chunk->next)
        {
            chunk->next->prev = prev;
        }

        MI_SYS_CLEAR_MAGIC(539, chunk);
        CamOsMemCacheFree(&g_mi_sys_chunk_cachep, chunk);
        chunk = prev;
    }

    if (chunk->next && !chunk->next->used)
    {
        mi_sys_chunk_t *next = chunk->next;

        MI_SYS_BUG_ON(552, chunk->offset+chunk->length !=next->offset);

        chunk->length += next->length;

        chunk->next = next->next;
        if (next->next)
        {
            next->next->prev = chunk;
        }

        MI_SYS_CLEAR_MAGIC(560, next);

        CamOsMemCacheFree(&g_mi_sys_chunk_cachep, next);
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

