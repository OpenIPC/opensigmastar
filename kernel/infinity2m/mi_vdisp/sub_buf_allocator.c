#include "cam_os_wrapper.h"
#include <linux/kernel.h>
#include <linux/bug.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_vdisp_sys.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "sub_buf_allocator.h"

#define SBA_BUF_FLAG_SKIPALLOC 0x1
#define SBA_BUF_FLAG_COMPLETE 0x2
#define SBA_BUF_FLAG_QUEUED 0x4
#define SBA_PTSADJUST_INVALID 0x7fffffffLL

static struct kmem_cache *subbufhead_cache;
static struct kmem_cache *bufhead_cache;
static CamOsIdr_t sba_idr;

static inline sba_subbufhead_t *_get_empty_subbufhead(void)
{
    sba_subbufhead_t *subhead;

    subhead = kmem_cache_alloc(subbufhead_cache, GFP_KERNEL);
    return subhead;
}

static inline void _put_subbufhead(sba_subbufhead_t *subhead)
{
    kmem_cache_free(subbufhead_cache, subhead);
}

static inline sba_subbufallocinfo_t *_allc_info_of_id(sba_buf_queue_t *bufq, int sub_buf_id)
{
    struct list_head *pos;
    sba_subbufallocinfo_t *allcinfo;

    if (sub_buf_id < 0)
        return NULL;
    list_for_each(pos, &bufq->subbufinfo_list)
    {
        allcinfo = list_entry(pos, sba_subbufallocinfo_t, node);
        if (allcinfo->sub_buf_id == sub_buf_id)
            return allcinfo;
    }
    return NULL;
}

static inline void _vdisp_allocstep(sba_buf_queue_t *bufq, sba_subbufallocinfo_t *allcinfo)
{
    if (!allcinfo->cur_alloc)
        return;
    do
    {
        if (allcinfo->cur_alloc->node.next == &bufq->buf_queue)
        {
            allcinfo->cur_alloc = NULL;
            list_add_tail(&allcinfo->pending_list_node, &bufq->subbufinfo_pending_list);
            break;
        }
        allcinfo->cur_alloc = list_entry(allcinfo->cur_alloc->node.next, sba_bufhead_t, node);
    } while (allcinfo->cur_alloc->flags & SBA_BUF_FLAG_SKIPALLOC);
}

static inline int _vdisp_cmp_pts(uint64_t pts, uint64_t dstpts, uint64_t threshold)
{
    if (pts >= dstpts)
    {
        if (pts - dstpts > threshold)
            return 1;
        return 0;
    }
    else
    {
        if (dstpts - pts > threshold)
            return -1;
        return 0;
    }
}

static inline void _sba_skipalloc(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    struct list_head *pos;
    sba_subbufallocinfo_t *allcinfo;

    list_for_each(pos, &bufq->subbufinfo_list)
    {
        allcinfo = list_entry(pos, sba_subbufallocinfo_t, node);
        if (allcinfo->cur_alloc == buf)
            _vdisp_allocstep(bufq, allcinfo);
    }
}

static inline void _sba_releaseallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    list_del(&allcinfo->pending_list_node);
    list_del(&allcinfo->node);
    kfree(allcinfo);
}

static inline void _sba_unregisterallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    allcinfo->sub_buf_id = -1;
    allcinfo->cur_alloc = NULL;
    if (list_empty(&allcinfo->allcinfo_subbuf_list))
    {
        _sba_releaseallcinfo(allcinfo);
        return;
    }
    allcinfo->bunregisted = 1;
    list_del(&allcinfo->pending_list_node);
    INIT_LIST_HEAD(&allcinfo->pending_list_node);
}

static inline void _sba_checkreleaseallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    if (allcinfo->bunregisted && list_empty(&allcinfo->allcinfo_subbuf_list))
        _sba_releaseallcinfo(allcinfo);
}

unsigned long sba_subbufvalidwidth(sba_subbufhead_t *subbuf)
{
    unsigned long x0, w0, w1;

    x0 = subbuf->suballcinfo->x;
    w0 = subbuf->suballcinfo->width;
    w1 = subbuf->buf->width;
    if (x0 >= w1)
        return 0;
    if (x0 + w0 > w1)
        return w1 - x0;
    return w0;
}

unsigned long sba_subbufvalidheight(sba_subbufhead_t *subbuf)
{
    unsigned long y0, h0, h1;

    y0 = subbuf->suballcinfo->y;
    h0 = subbuf->suballcinfo->height;
    h1 = subbuf->buf->height;
    if (y0 >= h1)
        return 0;
    if (y0 + h0 > h1)
        return h1 - y0;
    return h0;
}

int sba_init(void)
{
    subbufhead_cache = kmem_cache_create("subbufhead-cache", sizeof(sba_subbufhead_t), 0, SLAB_HWCACHE_ALIGN, NULL);
    if (!subbufhead_cache)
        return -1;
    bufhead_cache = kmem_cache_create("bufhead-cache", sizeof(sba_bufhead_t), 0, SLAB_HWCACHE_ALIGN, NULL);
    if (!bufhead_cache)
    {
        kmem_cache_destroy(subbufhead_cache);
        return -1;
    }
    CamOsIdrInit(&sba_idr);
    return 0;
}

int sba_deinit(void)
{
    kmem_cache_destroy(subbufhead_cache);
    kmem_cache_destroy(bufhead_cache);
    CamOsIdrDestroy(&sba_idr);
    return 0;
}

int sba_bufqinit(sba_buf_queue_t *bufq)
{
    INIT_LIST_HEAD(&bufq->buf_queue);
    INIT_LIST_HEAD(&bufq->subbufinfo_list);
    INIT_LIST_HEAD(&bufq->subbufinfo_pending_list);
    CamOsMutexInit(&bufq->mtx);
    bufq->benable = 0;
    bufq->count = 0;
    bufq->next_buf_id = 1;
    return 0;
}

int sba_bufqdestroy(sba_buf_queue_t *bufq)
{
    MI_SYS_BUG_ON(233, !list_empty(&bufq->buf_queue));
    MI_SYS_BUG_ON(234, !list_empty(&bufq->subbufinfo_list));
    MI_SYS_BUG_ON(235, !list_empty(&bufq->subbufinfo_pending_list));
    MI_SYS_BUG_ON(236, bufq->count > 0);
    CamOsMutexDestroy(&bufq->mtx);
    return 0;
}

MI_BOOL sba_isEmptyBufAvailable(sba_buf_queue_t *bufq)
{
    struct list_head *pos;

    CamOsMutexLock(&bufq->mtx);
    list_for_each(pos, &bufq->buf_queue)
    {
        sba_bufhead_t *buf = list_entry(pos, sba_bufhead_t, node);

        if (!(buf->flags & (SBA_BUF_FLAG_SKIPALLOC | SBA_BUF_FLAG_COMPLETE)) && list_empty(&buf->subbuf_list))
        {
            CamOsMutexUnlock(&bufq->mtx);
            return TRUE;
        }
    }
    CamOsMutexUnlock(&bufq->mtx);
    return FALSE;
}

void sba_dump_bufQ1(sba_buf_queue_t *bufq)
{
}

void sba_dumpbufQ(sba_buf_queue_t *bufq, int *idMaskArray, int *flagMaskArray, int *bufCnt)
{
    struct list_head *pos;
    struct list_head *pos1;
    sba_bufhead_t *buf;
    sba_subbufhead_t *subbuf;
    int i = 0;

    CamOsMutexLock(&bufq->mtx);
    list_for_each(pos, &bufq->buf_queue)
    {
        buf = list_entry(pos, sba_bufhead_t, node);
        list_for_each(pos1, &buf->subbuf_list)
        {
            subbuf = list_entry(pos1, sba_subbufhead_t, node);
            if (idMaskArray)
                idMaskArray[i] |= 1 << (subbuf->suballcinfo->sub_buf_id - 1);
        }
        if (flagMaskArray)
            flagMaskArray[i] = buf->flags;
        i++;
    }
    if (bufCnt)
        *bufCnt = i;
    CamOsMutexUnlock(&bufq->mtx);
}

void sba_dumpsubbuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf, int *idarray, int *len)
{
    struct list_head *pos;
    sba_subbufhead_t *subbuf;

    if (*len < 16)
        DBG_ERR(321, "idarray too short\n");
    *len = 0;
    CamOsMutexLock(&bufq->mtx);
    list_for_each(pos, &buf->subbuf_list)
    {
        subbuf = list_entry(pos, sba_subbufhead_t, node);
        idarray[*len] = subbuf->suballcinfo->sub_buf_id;
        (*len)++;
    }
    CamOsMutexUnlock(&bufq->mtx);
}

int sba_isbufempty(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    int ret;

    CamOsMutexLock(&bufq->mtx);
    ret = list_empty(&buf->subbuf_list);
    CamOsMutexUnlock(&bufq->mtx);
    return ret;
}

int sba_isbufcomplete(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    int ret;

    CamOsMutexLock(&bufq->mtx);
    ret = list_empty(&buf->subbuf_list) && !(buf->flags & SBA_BUF_FLAG_QUEUED);
    CamOsMutexUnlock(&bufq->mtx);
    return ret;
}

void sba_dump_bufQ(sba_buf_queue_t *bufq)
{
}

sba_subbufhead_t *sba_alloc(sba_buf_queue_t *bufq, int sub_buf_id, uint64_t u64pts, unsigned long flag)
{
    sba_subbufallocinfo_t *allcinfo;
    sba_subbufhead_t *subbufhead = NULL;

    CamOsMutexLock(&bufq->mtx);
    if (!bufq->benable)
        goto out;
    allcinfo = _allc_info_of_id(bufq, sub_buf_id);
    if (!allcinfo || !allcinfo->cur_alloc || !allcinfo->enabled)
        goto out;
    if (!(flag & 1))
    {
        if (allcinfo->ptsadjust == SBA_PTSADJUST_INVALID)
        {
            allcinfo->ptsadjust = allcinfo->cur_alloc->u64pts - u64pts;
        }
        else
        {
            int cmpval = _vdisp_cmp_pts(u64pts + allcinfo->ptsadjust, allcinfo->cur_alloc->u64pts, allcinfo->cur_alloc->pts_tolerance);

            if (cmpval < 0)
            {
                if (allcinfo->unsync_cnt <= 30 && allcinfo->cur_alloc->u64pts - (u64pts + allcinfo->ptsadjust) <= 1000000)
                {
                    allcinfo->unsync_cnt++;
                    goto out;
                }
                allcinfo->ptsadjust = allcinfo->cur_alloc->u64pts - u64pts;
            }
            else if (cmpval > 0)
            {
                allcinfo->ptsadjust = allcinfo->cur_alloc->u64pts - u64pts;
            }
        }
        allcinfo->unsync_cnt = 0;
    }
    subbufhead = _get_empty_subbufhead();
    if (!subbufhead)
        goto out;
    subbufhead->buf = allcinfo->cur_alloc;
    subbufhead->suballcinfo = allcinfo;
    if (allcinfo->alloccounter == 0)
        subbufhead->type = VIDSP_BUF_TYPE_SUB_FIRST;
    else
        subbufhead->type = VIDSP_BUF_TYPE_SUB;
    list_add_tail(&subbufhead->node, &allcinfo->cur_alloc->subbuf_list);
    list_add_tail(&subbufhead->allcinfo_subbuf_node, &allcinfo->allcinfo_subbuf_list);
    _vdisp_allocstep(bufq, allcinfo);
    allcinfo->alloccounter++;
    if (allcinfo->alloccounter == 0)
        allcinfo->alloccounter = 1;
out:
    CamOsMutexUnlock(&bufq->mtx);
    return subbufhead;
}

void sba_free(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead)
{
    sba_subbufallocinfo_t *allcinfo = subbufhead->suballcinfo;

    CamOsMutexLock(&bufq->mtx);
    list_del(&subbufhead->node);
    list_del(&subbufhead->allcinfo_subbuf_node);
    _sba_checkreleaseallcinfo(allcinfo);
    _put_subbufhead(subbufhead);
    CamOsMutexUnlock(&bufq->mtx);
}

int sba_queuebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    struct list_head *pos, *n;
    sba_subbufallocinfo_t *allcinfo;
    int ret = 0;

    CamOsMutexLock(&bufq->mtx);
    buf->flags |= SBA_BUF_FLAG_QUEUED;
    buf->buf_id = bufq->next_buf_id++;
    list_add_tail(&buf->node, &bufq->buf_queue);
    INIT_LIST_HEAD(&buf->subbuf_list);
    list_for_each_safe(pos, n, &bufq->subbufinfo_pending_list)
    {
        allcinfo = list_entry(pos, sba_subbufallocinfo_t, pending_list_node);
        allcinfo->cur_alloc = buf;
        list_del(&allcinfo->pending_list_node);
        INIT_LIST_HEAD(&allcinfo->pending_list_node);
    }
    bufq->count++;
    CamOsMutexUnlock(&bufq->mtx);
    return ret;
}

sba_bufhead_t *sba_dequeuebuf(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf = NULL;

    CamOsMutexLock(&bufq->mtx);
    if (list_empty(&bufq->buf_queue))
        goto out;
    buf = list_entry(bufq->buf_queue.next, sba_bufhead_t, node);
    if (!list_empty(&buf->subbuf_list))
    {
        buf = NULL;
        goto out;
    }
    _sba_skipalloc(bufq, buf);
    list_del(&buf->node);
    INIT_LIST_HEAD(&buf->node);
    bufq->count--;
out:
    CamOsMutexUnlock(&bufq->mtx);
    return buf;
}

sba_bufhead_t *sba_dequeuebufnocheck(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf = NULL;

    CamOsMutexLock(&bufq->mtx);
    if (list_empty(&bufq->buf_queue))
        goto out;
    buf = list_entry(bufq->buf_queue.next, sba_bufhead_t, node);
    _sba_skipalloc(bufq, buf);
    list_del(&buf->node);
    INIT_LIST_HEAD(&buf->node);
    bufq->count--;
out:
    CamOsMutexUnlock(&bufq->mtx);
    return buf;
}

int sba_registersubbuf(sba_buf_queue_t *bufq, unsigned long x, unsigned long y, unsigned long width, unsigned long height, int old_subbufid, void *priv)
{
    int id = -1;
    sba_subbufallocinfo_t *allcinfo, *oldallcinfo = NULL;

    if (width == 0 || height == 0)
        return -1;
    CamOsMutexLock(&bufq->mtx);
    if (old_subbufid >= 0)
    {
        oldallcinfo = _allc_info_of_id(bufq, old_subbufid);
        if (!oldallcinfo)
            goto out;
    }
    allcinfo = kmalloc(sizeof(*allcinfo), GFP_KERNEL);
    if (!allcinfo)
        goto out;
    id = CamOsIdrAlloc(&sba_idr, NULL, 1, 0);
    if (id < 0)
    {
        kfree(allcinfo);
        goto out;
    }
    memset(allcinfo, 0, sizeof(*allcinfo));
    allcinfo->x = x;
    allcinfo->y = y;
    allcinfo->width = width;
    allcinfo->height = height;
    allcinfo->sub_buf_id = id;
    INIT_LIST_HEAD(&allcinfo->allcinfo_subbuf_list);
    INIT_LIST_HEAD(&allcinfo->pending_list_node);
    list_add_tail(&allcinfo->node, &bufq->subbufinfo_list);
    allcinfo->priv = priv;
    if (oldallcinfo)
    {
        allcinfo->enabled = oldallcinfo->enabled;
        allcinfo->cur_alloc = oldallcinfo->cur_alloc;
        allcinfo->ptsadjust = oldallcinfo->ptsadjust;
        oldallcinfo->cur_alloc = NULL;
        if (!allcinfo->cur_alloc)
            list_add_tail(&allcinfo->pending_list_node, &bufq->subbufinfo_pending_list);
        CamOsIdrRemove(&sba_idr, old_subbufid);
        _sba_unregisterallcinfo(oldallcinfo);
    }
    else
    {
        allcinfo->ptsadjust = SBA_PTSADJUST_INVALID;
        if (list_empty(&bufq->buf_queue))
        {
            list_add_tail(&allcinfo->pending_list_node, &bufq->subbufinfo_pending_list);
        }
        else
        {
            sba_bufhead_t *bufhead = list_entry(bufq->buf_queue.next, sba_bufhead_t, node);

            allcinfo->cur_alloc = bufhead;
            if (bufhead->flags & SBA_BUF_FLAG_SKIPALLOC)
                _vdisp_allocstep(bufq, allcinfo);
        }
    }
out:
    CamOsMutexUnlock(&bufq->mtx);
    return id;
}

void sba_unregistersubbuf(sba_buf_queue_t *bufq, int sub_buf_id)
{
    sba_subbufallocinfo_t *allcinfo;

    CamOsMutexLock(&bufq->mtx);
    allcinfo = _allc_info_of_id(bufq, sub_buf_id);
    if (allcinfo)
    {
        CamOsIdrRemove(&sba_idr, sub_buf_id);
        _sba_unregisterallcinfo(allcinfo);
    }
    CamOsMutexUnlock(&bufq->mtx);
}

int sba_enable(sba_buf_queue_t *bufq, int sub_buf_id, int enable)
{
    sba_subbufallocinfo_t *allcinfo;
    int ret = -1;

    CamOsMutexLock(&bufq->mtx);
    if (sub_buf_id < 0)
    {
        ret = bufq->benable;
        bufq->benable = enable ? 1 : 0;
    }
    else
    {
        allcinfo = _allc_info_of_id(bufq, sub_buf_id);
        if (allcinfo)
        {
            ret = allcinfo->enabled;
            allcinfo->enabled = enable ? 1 : 0;
        }
    }
    CamOsMutexUnlock(&bufq->mtx);
    return ret;
}

sba_bufhead_t *sba_firstbuf(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf = NULL;

    CamOsMutexLock(&bufq->mtx);
    if (!list_empty(&bufq->buf_queue))
        buf = list_entry(bufq->buf_queue.next, sba_bufhead_t, node);
    CamOsMutexUnlock(&bufq->mtx);
    return buf;
}

sba_bufhead_t *sba_firstincompletebuf(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf = NULL;
    struct list_head *pos;

    CamOsMutexLock(&bufq->mtx);
    if (list_empty(&bufq->buf_queue))
        goto out;
    list_for_each(pos, &bufq->buf_queue)
    {
        buf = list_entry(pos, sba_bufhead_t, node);
        if (!(buf->flags & SBA_BUF_FLAG_COMPLETE))
            break;
    }
out:
    CamOsMutexUnlock(&bufq->mtx);
    return buf;
}

void sba_skipallocfromfirst(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf;

    CamOsMutexLock(&bufq->mtx);
    if (list_empty(&bufq->buf_queue))
        goto out;
    buf = list_entry(bufq->buf_queue.next, sba_bufhead_t, node);
    if (buf->flags & SBA_BUF_FLAG_QUEUED)
        goto out;
    buf->flags |= SBA_BUF_FLAG_SKIPALLOC;
    _sba_skipalloc(bufq, buf);
out:
    CamOsMutexUnlock(&bufq->mtx);
}

void sba_skipalloctaintedbuf(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf;
    struct list_head *pos;

    CamOsMutexLock(&bufq->mtx);
    if (list_empty(&bufq->buf_queue))
        goto out;
    list_for_each(pos, &bufq->buf_queue)
    {
        buf = list_entry(pos, sba_bufhead_t, node);
        if (!list_empty(&buf->subbuf_list) || (pos->prev == &bufq->buf_queue && bufq->count != 1))
        {
            DBG_WRN(752, "skip buf %d\n", buf->buf_id);
            buf->flags |= SBA_BUF_FLAG_SKIPALLOC;
            _sba_skipalloc(bufq, buf);
        }
        else
        {
            break;
        }
    }
out:
    CamOsMutexUnlock(&bufq->mtx);
}

sba_subbufhead_t *sba_findsubbuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf, void *allcinfo_priv)
{
    struct list_head *pos;
    sba_subbufallocinfo_t *allcinfo;
    sba_subbufhead_t *subbuf, *ret = NULL;

    if (!buf)
    {
        DBG_ERR(770, "Invalid operation!Try to find subbuf in a NULL buf!!\n");
        return NULL;
    }
    CamOsMutexLock(&bufq->mtx);
    list_for_each(pos, &buf->subbuf_list)
    {
        subbuf = list_entry(pos, sba_subbufhead_t, node);
        allcinfo = subbuf->suballcinfo;
        if (allcinfo->priv == allcinfo_priv)
        {
            ret = subbuf;
            break;
        }
    }
    CamOsMutexUnlock(&bufq->mtx);
    return ret;
}

sba_bufhead_t *sba_newbufhead(void)
{
    sba_bufhead_t *bufhead;

    bufhead = kmem_cache_alloc(bufhead_cache, GFP_KERNEL);
    return bufhead;
}

void sba_freebufhead(sba_bufhead_t *bufhead)
{
    kmem_cache_free(bufhead_cache, bufhead);
}

unsigned long sba_getnextbufid(sba_buf_queue_t *bufq, int subbufid)
{
    unsigned long id = -1;
    sba_subbufallocinfo_t *allcinfo;

    CamOsMutexLock(&bufq->mtx);
    if (subbufid >= 0)
    {
        allcinfo = _allc_info_of_id(bufq, subbufid);
        if (!allcinfo)
            goto out;
        if (allcinfo->cur_alloc)
        {
            id = allcinfo->cur_alloc->buf_id;
            goto out;
        }
    }
    id = bufq->next_buf_id;
out:
    CamOsMutexUnlock(&bufq->mtx);
    return id;
}
