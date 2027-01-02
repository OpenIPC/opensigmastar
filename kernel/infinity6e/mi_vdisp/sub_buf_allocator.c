#include "cam_os_wrapper.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/bug.h>
#include <linux/string.h>
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "sub_buf_allocator.h"
#include "mi_vdisp_datatype.h"
#include "mi_vdisp_impl.h"

#define SBA_BUF_FLAG_SKIPALLOC 0x1
#define SBA_BUF_FLAG_COMPLETE 0x2
#define SBA_BUF_FLAG_QUEUED 0x4
#define SBA_PTSADJUST_INVALID 0x7fffffff

void vdisp_rgn_add_rect(CLIPRGN *dst, int x, int y, int width, int height);

static CamOsMemCache_t subbufhead_cache;
static CamOsMemCache_t bufhead_cache;
static CamOsIdr_t sba_idr;

static inline sba_subbufhead_t *_get_empty_subbufhead(void)
{
    sba_subbufhead_t *subhead;

    subhead = CamOsMemCacheAlloc(&subbufhead_cache);
    return subhead;
}

static inline void _put_subbufhead(sba_subbufhead_t *subhead)
{
    CamOsMemCacheFree(&subbufhead_cache, subhead);
}

static inline sba_subbufallocinfo_t *_allc_info_of_id(sba_buf_queue_t *bufq, int sub_buf_id)
{
    struct CamOsListHead_t *pos;
    sba_subbufallocinfo_t *allcinfo;

    if (sub_buf_id < 0)
        return NULL;
    CAM_OS_LIST_FOR_EACH(pos, &bufq->subbufinfo_list)
    {
        allcinfo = CAM_OS_LIST_ENTRY(pos, sba_subbufallocinfo_t, node);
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
        if (allcinfo->cur_alloc->node.pNext == &bufq->buf_queue)
        {
            allcinfo->cur_alloc = NULL;
            CAM_OS_LIST_ADD_TAIL(&allcinfo->pending_list_node, &bufq->subbufinfo_pending_list);
            break;
        }
        allcinfo->cur_alloc = CAM_OS_LIST_ENTRY(allcinfo->cur_alloc->node.pNext, sba_bufhead_t, node);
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
    struct CamOsListHead_t *pos;
    sba_subbufallocinfo_t *allcinfo;

    CAM_OS_LIST_FOR_EACH(pos, &bufq->subbufinfo_list)
    {
        allcinfo = CAM_OS_LIST_ENTRY(pos, sba_subbufallocinfo_t, node);
        if (allcinfo->cur_alloc == buf)
            _vdisp_allocstep(bufq, allcinfo);
    }
}

static inline void _sba_releaseallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    CAM_OS_LIST_DEL(&allcinfo->pending_list_node);
    CAM_OS_LIST_DEL(&allcinfo->node);
    CamOsMemRelease(allcinfo);
}

static inline void _sba_unregisterallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    allcinfo->sub_buf_id = -1;
    allcinfo->cur_alloc = NULL;
    if (CAM_OS_LIST_EMPTY(&allcinfo->allcinfo_subbuf_list))
    {
        _sba_releaseallcinfo(allcinfo);
        return;
    }
    allcinfo->bunregisted = 1;
    CAM_OS_LIST_DEL(&allcinfo->pending_list_node);
    CAM_OS_INIT_LIST_HEAD(&allcinfo->pending_list_node);
}

static inline void _sba_checkreleaseallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    if (allcinfo->bunregisted && CAM_OS_LIST_EMPTY(&allcinfo->allcinfo_subbuf_list))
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
    CamOsRet_e eRet;

    eRet = CamOsMemCacheCreate(&subbufhead_cache, "subbufhead-cache", sizeof(sba_subbufhead_t), 1);
    if (eRet != CAM_OS_OK)
        return eRet;
    eRet = CamOsMemCacheCreate(&bufhead_cache, "bufhead-cache", sizeof(sba_bufhead_t), 1);
    if (eRet != CAM_OS_OK)
    {
        CamOsMemCacheDestroy(&subbufhead_cache);
        return eRet;
    }
    CamOsIdrInit(&sba_idr);
    return eRet;
}

int sba_deinit(void)
{
    CamOsMemCacheDestroy(&subbufhead_cache);
    CamOsMemCacheDestroy(&bufhead_cache);
    CamOsIdrDestroy(&sba_idr);
    return 0;
}

int sba_bufqinit(sba_buf_queue_t *bufq)
{
    CAM_OS_INIT_LIST_HEAD(&bufq->buf_queue);
    CAM_OS_INIT_LIST_HEAD(&bufq->subbufinfo_list);
    CAM_OS_INIT_LIST_HEAD(&bufq->subbufinfo_pending_list);
    CamOsMutexInit(&bufq->mtx);
    bufq->benable = 0;
    bufq->count = 0;
    bufq->next_buf_id = 0;
    return 0;
}

int sba_bufqdestroy(sba_buf_queue_t *bufq)
{
    MI_SYS_BUG_ON(225, !CAM_OS_LIST_EMPTY(&bufq->buf_queue));
    MI_SYS_BUG_ON(226, !CAM_OS_LIST_EMPTY(&bufq->subbufinfo_list));
    MI_SYS_BUG_ON(227, !CAM_OS_LIST_EMPTY(&bufq->subbufinfo_pending_list));
    MI_SYS_BUG_ON(228, bufq->count > 0);
    CamOsMutexDestroy(&bufq->mtx);
    return 0;
}

MI_BOOL sba_isEmptyBufAvailable(sba_buf_queue_t *bufq)
{
    struct CamOsListHead_t *pos;

    CamOsMutexLock(&bufq->mtx);
    CAM_OS_LIST_FOR_EACH(pos, &bufq->buf_queue)
    {
        sba_bufhead_t *buf = CAM_OS_LIST_ENTRY(pos, sba_bufhead_t, node);

        if (!(buf->flags & (SBA_BUF_FLAG_SKIPALLOC | SBA_BUF_FLAG_COMPLETE)) && CAM_OS_LIST_EMPTY(&buf->subbuf_list))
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

void sba_dumpbufQ(sba_buf_queue_t *bufq, int *idMaskArray, int *idMaskArray1, int *flagMaskArray, int *bufCnt, int *bufid)
{
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *pos1;
    sba_subbufhead_t *subbuf;
    int i = 0;

    CamOsMutexLock(&bufq->mtx);
    CAM_OS_LIST_FOR_EACH(pos, &bufq->buf_queue)
    {
        sba_bufhead_t *buf = CAM_OS_LIST_ENTRY(pos, sba_bufhead_t, node);

        CAM_OS_LIST_FOR_EACH(pos1, &buf->subbuf_list)
        {
            subbuf = CAM_OS_LIST_ENTRY(pos1, sba_subbufhead_t, node);
            if (idMaskArray1)
                idMaskArray1[i] |= 1 << ((vdisp_inputport_t *)subbuf->suballcinfo->priv)->inputport.u32ChnId;
        }
        if (idMaskArray)
            idMaskArray[i] = buf->taintedChnMap;
        if (flagMaskArray)
            flagMaskArray[i] = buf->flags;
        if (bufid)
            bufid[i] = buf->buf_id;
        i++;
    }
    if (bufCnt)
        *bufCnt = i;
    CamOsMutexUnlock(&bufq->mtx);
}

void sba_dumpsubbuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf, int *idarray, int *len)
{
    struct CamOsListHead_t *pos;
    sba_subbufhead_t *subbuf;

    if (*len < 16)
        DBG_ERR(318, "idarray too short\n");
    *len = 0;
    CamOsMutexLock(&bufq->mtx);
    CAM_OS_LIST_FOR_EACH(pos, &buf->subbuf_list)
    {
        subbuf = CAM_OS_LIST_ENTRY(pos, sba_subbufhead_t, node);
        idarray[*len] = subbuf->suballcinfo->sub_buf_id;
        (*len)++;
    }
    CamOsMutexUnlock(&bufq->mtx);
}

int sba_isbufempty(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    int ret;

    CamOsMutexLock(&bufq->mtx);
    ret = CAM_OS_LIST_EMPTY(&buf->subbuf_list);
    CamOsMutexUnlock(&bufq->mtx);
    return ret;
}

void sba_completebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    CamOsMutexLock(&bufq->mtx);
    buf->flags |= SBA_BUF_FLAG_COMPLETE;
    CamOsMutexUnlock(&bufq->mtx);
}

int sba_isbufcomplete(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    int ret;

    CamOsMutexLock(&bufq->mtx);
    ret = CAM_OS_LIST_EMPTY(&buf->subbuf_list) && !(buf->flags & SBA_BUF_FLAG_QUEUED);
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
    subbufhead->buf->taintedChnMap |= 1 << ((vdisp_inputport_t *)allcinfo->priv)->inputport.u32ChnId;
    if (allcinfo->alloccounter == 0)
        subbufhead->type = VIDSP_BUF_TYPE_SUB_FIRST;
    else
        subbufhead->type = VIDSP_BUF_TYPE_SUB;
    CAM_OS_LIST_ADD_TAIL(&subbufhead->node, &allcinfo->cur_alloc->subbuf_list);
    CAM_OS_LIST_ADD_TAIL(&subbufhead->allcinfo_subbuf_node, &allcinfo->allcinfo_subbuf_list);
    _vdisp_allocstep(bufq, allcinfo);
    allcinfo->alloccounter++;
    if (allcinfo->alloccounter == 0)
        allcinfo->alloccounter = 1;
out:
    CamOsMutexUnlock(&bufq->mtx);
    return subbufhead;
}

void sba_completeChn(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead, MI_U16 u16Chn, void *inputport, MI_BOOL bNotCopyPreFrame)
{
    vdisp_device_t *device = container_of(bufq, vdisp_device_t, bufqueue);
    vdisp_inputport_t *port = (vdisp_inputport_t *)inputport;

    if (!subbufhead || !subbufhead->buf)
        return;
    CamOsMutexLock(&bufq->mtx);
    if (!((subbufhead->buf->dirtyChnMap >> u16Chn) & 1))
    {
        if (!bNotCopyPreFrame)
        {
            vdisp_rgn_add_rect(&subbufhead->buf->dirtyRGN, port->attr.u32OutX, port->attr.u32OutY, port->attr.u32OutWidth, port->attr.u32OutHeight);
            subbufhead->buf->deprecatedChnMap |= 1 << u16Chn;
        }
        subbufhead->buf->dirtyChnMap |= 1 << u16Chn;
        if (subbufhead->buf->dirtyChnMap != !device->enabledChnMap)
            subbufhead->buf->flags |= SBA_BUF_FLAG_COMPLETE;
    }
    CamOsMutexUnlock(&bufq->mtx);
}

void sba_free(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead)
{
    sba_subbufallocinfo_t *allcinfo = subbufhead->suballcinfo;

    CamOsMutexLock(&bufq->mtx);
    CAM_OS_LIST_DEL(&subbufhead->node);
    CAM_OS_LIST_DEL(&subbufhead->allcinfo_subbuf_node);
    _sba_checkreleaseallcinfo(allcinfo);
    _put_subbufhead(subbufhead);
    CamOsMutexUnlock(&bufq->mtx);
}

int sba_queuebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    struct CamOsListHead_t *pos, *n;
    sba_subbufallocinfo_t *allcinfo;
    int ret = 0;

    CamOsMutexLock(&bufq->mtx);
    buf->flags |= SBA_BUF_FLAG_QUEUED;
    buf->buf_id = bufq->next_buf_id++;
    CAM_OS_LIST_ADD_TAIL(&buf->node, &bufq->buf_queue);
    CAM_OS_INIT_LIST_HEAD(&buf->subbuf_list);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &bufq->subbufinfo_pending_list)
    {
        allcinfo = CAM_OS_LIST_ENTRY(pos, sba_subbufallocinfo_t, pending_list_node);
        allcinfo->cur_alloc = buf;
        CAM_OS_LIST_DEL(&allcinfo->pending_list_node);
        CAM_OS_INIT_LIST_HEAD(&allcinfo->pending_list_node);
    }
    bufq->count++;
    CamOsMutexUnlock(&bufq->mtx);
    return ret;
}

sba_bufhead_t *sba_dequeuebuf(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf = NULL;

    CamOsMutexLock(&bufq->mtx);
    if (CAM_OS_LIST_EMPTY(&bufq->buf_queue))
        goto out;
    buf = CAM_OS_LIST_ENTRY(bufq->buf_queue.pNext, sba_bufhead_t, node);
    if (!CAM_OS_LIST_EMPTY(&buf->subbuf_list))
    {
        buf = NULL;
        goto out;
    }
    _sba_skipalloc(bufq, buf);
    CAM_OS_LIST_DEL(&buf->node);
    CAM_OS_INIT_LIST_HEAD(&buf->node);
    bufq->count--;
out:
    CamOsMutexUnlock(&bufq->mtx);
    return buf;
}

sba_bufhead_t *sba_dequeuebufnocheck(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf = NULL;

    CamOsMutexLock(&bufq->mtx);
    if (CAM_OS_LIST_EMPTY(&bufq->buf_queue))
        goto out;
    buf = CAM_OS_LIST_ENTRY(bufq->buf_queue.pNext, sba_bufhead_t, node);
    _sba_skipalloc(bufq, buf);
    CAM_OS_LIST_DEL(&buf->node);
    CAM_OS_INIT_LIST_HEAD(&buf->node);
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
    allcinfo = CamOsMemAlloc(sizeof(*allcinfo));
    if (!allcinfo)
        goto out;
    id = CamOsIdrAlloc(&sba_idr, allcinfo, 0, 100);
    if (id < 0)
    {
        CamOsMemRelease(allcinfo);
        goto out;
    }
    memset(allcinfo, 0, sizeof(*allcinfo));
    allcinfo->x = x;
    allcinfo->y = y;
    allcinfo->width = width;
    allcinfo->height = height;
    allcinfo->sub_buf_id = id;
    CAM_OS_INIT_LIST_HEAD(&allcinfo->allcinfo_subbuf_list);
    CAM_OS_INIT_LIST_HEAD(&allcinfo->pending_list_node);
    CAM_OS_LIST_ADD_TAIL(&allcinfo->node, &bufq->subbufinfo_list);
    allcinfo->priv = priv;
    if (oldallcinfo)
    {
        allcinfo->enabled = oldallcinfo->enabled;
        allcinfo->cur_alloc = oldallcinfo->cur_alloc;
        allcinfo->ptsadjust = oldallcinfo->ptsadjust;
        oldallcinfo->cur_alloc = NULL;
        if (!allcinfo->cur_alloc)
            CAM_OS_LIST_ADD_TAIL(&allcinfo->pending_list_node, &bufq->subbufinfo_pending_list);
        CamOsIdrRemove(&sba_idr, old_subbufid);
        _sba_unregisterallcinfo(oldallcinfo);
    }
    else
    {
        allcinfo->ptsadjust = SBA_PTSADJUST_INVALID;
        if (CAM_OS_LIST_EMPTY(&bufq->buf_queue))
        {
            CAM_OS_LIST_ADD_TAIL(&allcinfo->pending_list_node, &bufq->subbufinfo_pending_list);
        }
        else
        {
            sba_bufhead_t *bufhead = CAM_OS_LIST_ENTRY(bufq->buf_queue.pNext, sba_bufhead_t, node);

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
    if (!CAM_OS_LIST_EMPTY(&bufq->buf_queue))
        buf = CAM_OS_LIST_ENTRY(bufq->buf_queue.pNext, sba_bufhead_t, node);
    CamOsMutexUnlock(&bufq->mtx);
    return buf;
}

sba_bufhead_t *sba_firstincompletebuf(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf = NULL;
    struct CamOsListHead_t *pos;

    CamOsMutexLock(&bufq->mtx);
    if (CAM_OS_LIST_EMPTY(&bufq->buf_queue))
        goto out;
    CAM_OS_LIST_FOR_EACH(pos, &bufq->buf_queue)
    {
        buf = CAM_OS_LIST_ENTRY(pos, sba_bufhead_t, node);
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
    if (CAM_OS_LIST_EMPTY(&bufq->buf_queue))
        goto out;
    buf = CAM_OS_LIST_ENTRY(bufq->buf_queue.pNext, sba_bufhead_t, node);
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
    struct CamOsListHead_t *pos;

    CamOsMutexLock(&bufq->mtx);
    if (CAM_OS_LIST_EMPTY(&bufq->buf_queue))
        goto out;
    CAM_OS_LIST_FOR_EACH(pos, &bufq->buf_queue)
    {
        buf = CAM_OS_LIST_ENTRY(pos, sba_bufhead_t, node);
        if (!CAM_OS_LIST_EMPTY(&buf->subbuf_list) || (pos->pPrev == &bufq->buf_queue && bufq->count != 1))
        {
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
    struct CamOsListHead_t *pos;
    sba_subbufallocinfo_t *allcinfo;
    sba_subbufhead_t *subbuf, *ret = NULL;

    if (!buf)
    {
        DBG_ERR(805, "Invalid operation!Try to find subbuf in a NULL buf!!\n");
        return NULL;
    }
    CamOsMutexLock(&bufq->mtx);
    CAM_OS_LIST_FOR_EACH(pos, &buf->subbuf_list)
    {
        subbuf = CAM_OS_LIST_ENTRY(pos, sba_subbufhead_t, node);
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

    bufhead = CamOsMemCacheAlloc(&bufhead_cache);
    return bufhead;
}

void sba_freebufhead(sba_bufhead_t *bufhead)
{
    CamOsMemCacheFree(&bufhead_cache, bufhead);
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
