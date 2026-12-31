#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "common/mi_common_rgnsub.h"
#include "sub_buf_allocator.h"
#include "mi_vdisp_datatype.h"
#include "mi_vdisp_impl.h"




static CamOsMemCache_t g_subbufheadCache;


static CamOsMemCache_t g_bufheadCache;


static CamOsIdr_t g_sbaIdr;

static sba_subbufhead_t *_SUB_BUF_ALLOCATOR_GetEmptySubbufhead(void)
{
    sba_subbufhead_t *psVar1;

    psVar1 = CamOsMemCacheAlloc(&g_subbufheadCache);
    return psVar1;
}

static void _SUB_BUF_ALLOCATOR_PutSubbufhead(sba_subbufhead_t *subhead)
{
    CamOsMemCacheFree(&g_subbufheadCache,subhead);
}

static sba_subbufallocinfo_t *_SUB_BUF_ALLOCATOR_AllcInfoOfId(sba_buf_queue_t *bufq, int sub_buf_id)
{
    sba_subbufallocinfo_t *psVar1;

    if (-1 < sub_buf_id)
    {
        for (psVar1 = (sba_subbufallocinfo_t *)bufq->subbufinfo_list.pNext; psVar1 != (sba_subbufallocinfo_t *)&bufq->subbufinfo_list; psVar1 = (sba_subbufallocinfo_t *)psVar1->node.pNext)
        {
            if (psVar1->sub_buf_id == sub_buf_id)
                return psVar1;
        }
    }
    return NULL;
}

static void _SUB_BUF_ALLOCATOR_VdispAllocstep(sba_buf_queue_t *bufq, sba_subbufallocinfo_t *allcinfo)
{
    int iVar1;
    struct CamOsListHead_t *pCVar2;
    sba_bufhead_t *psVar3;

    if (allcinfo->cur_alloc != NULL)
    {
        do
        {
            psVar3 = allcinfo->cur_alloc;
            iVar1 = CAM_OS_LIST_IS_LAST(&psVar3->node,&bufq->buf_queue);
            if (iVar1 != 0)
            {
                allcinfo->cur_alloc = NULL;
                CAM_OS_LIST_ADD_TAIL(&allcinfo->pending_list_node,&bufq->subbufinfo_pending_list);
                return;
            }
            pCVar2 = psVar3->node.pNext;
            allcinfo->cur_alloc = (sba_bufhead_t *)&pCVar2[-1].pPrev;
        } while ((int)pCVar2[2].pNext << 0x1f < 0);
    }
}

static int _SUB_BUF_ALLOCATOR_VdispCmpPts(long long unsigned int pts, long long unsigned int dstpts, long long unsigned int threshold)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    MI_BOOL bVar4;

    uVar2 = (u32)(dstpts >> 0x20);
    uVar1 = (u32)dstpts;
    uVar3 = (u32)(pts >> 0x20);
    bVar4 = uVar2 <= uVar3;
    if (uVar3 == uVar2)
        bVar4 = uVar1 <= (u32)pts;
    if (bVar4)
    {
        uVar3 = (u32)((pts - dstpts) >> 0x20);
        bVar4 = uVar3 <= *(u32 *)((char *)&threshold + 4);
        if (*(u32 *)((char *)&threshold + 4) == uVar3)
            bVar4 = (u32)(pts - dstpts) <= (u32)threshold;
        if (!bVar4)
            uVar1 = 1;
    }
    else
    {
        uVar3 = (u32)((dstpts - pts) >> 0x20);
        bVar4 = uVar3 <= *(u32 *)((char *)&threshold + 4);
        if (*(u32 *)((char *)&threshold + 4) == uVar3)
            bVar4 = (u32)(dstpts - pts) <= (u32)threshold;
        if (!bVar4)
            uVar1 = 0xffffffff;
    }
    if (bVar4)
        uVar1 = 0;
    return uVar1;
}

static void _SUB_BUF_ALLOCATOR_Skipalloc(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    sba_subbufallocinfo_t *allcinfo;

    for (allcinfo = (sba_subbufallocinfo_t *)bufq->subbufinfo_list.pNext; allcinfo != (sba_subbufallocinfo_t *)&bufq->subbufinfo_list; allcinfo = (sba_subbufallocinfo_t *)allcinfo->node.pNext)
    {
        if (allcinfo->cur_alloc == buf)
            _SUB_BUF_ALLOCATOR_VdispAllocstep(bufq,allcinfo);
    }
}

static void _SUB_BUF_ALLOCATOR_Releaseallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    CAM_OS_LIST_DEL(&allcinfo->pending_list_node);
    CAM_OS_LIST_DEL(&allcinfo->node);
    CamOsMemRelease(allcinfo);
}

static void _SUB_BUF_ALLOCATOR_Unregisterallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    int iVar1;

    allcinfo->sub_buf_id = -1;
    allcinfo->cur_alloc = NULL;
    iVar1 = CAM_OS_LIST_EMPTY(&allcinfo->allcinfo_subbuf_list);
    if (iVar1 != 0)
    {
        _SUB_BUF_ALLOCATOR_Releaseallcinfo(allcinfo);
        return;
    }
    allcinfo->bunregisted = 1;
    CAM_OS_LIST_DEL(&allcinfo->pending_list_node);
    CAM_OS_INIT_LIST_HEAD(&allcinfo->pending_list_node);
}

static void _SUB_BUF_ALLOCATOR_Checkreleaseallcinfo(sba_subbufallocinfo_t *allcinfo)
{
    int iVar1;

    if ((allcinfo->bunregisted != 0) && (iVar1 = CAM_OS_LIST_EMPTY(&allcinfo->allcinfo_subbuf_list), iVar1 != 0))
    {
        _SUB_BUF_ALLOCATOR_Releaseallcinfo(allcinfo);
        return;
    }
}

long unsigned int SUB_BUF_ALLOCATOR_Subbufvalidwidth(sba_subbufhead_t *subbuf)
{
    unsigned long uVar1;
    u32 uVar2;
    u32 uVar3;

    uVar2 = subbuf->suballcinfo->x;
    uVar3 = subbuf->buf->width;
    uVar1 = subbuf->suballcinfo->width;
    if (uVar2 < uVar3)
    {
        if (uVar3 < uVar2 + uVar1)
            return uVar3 - uVar2;
    }
    else
        uVar1 = 0;
    return uVar1;
}

long unsigned int SUB_BUF_ALLOCATOR_Subbufvalidheight(sba_subbufhead_t *subbuf)
{
    unsigned long uVar1;
    u32 uVar2;
    u32 uVar3;

    uVar2 = subbuf->suballcinfo->y;
    uVar3 = subbuf->buf->height;
    uVar1 = subbuf->suballcinfo->height;
    if (uVar2 < uVar3)
    {
        if (uVar3 < uVar2 + uVar1)
            return uVar3 - uVar2;
    }
    else
        uVar1 = 0;
    return uVar1;
}

int SUB_BUF_ALLOCATOR_Init(void)
{
    u32 uVar1;

    uVar1 = CamOsMemCacheCreate(&g_subbufheadCache,"subbufhead-cache",0x40,1);
    if (uVar1 == 0)
    {
        uVar1 = CamOsMemCacheCreate(&g_bufheadCache,"bufhead-cache",0xc0,1);
        if (uVar1 != 0)
        {
            CamOsMemCacheDestroy(&g_subbufheadCache);
        }
        else
            CamOsIdrInit(&g_sbaIdr);
    }
    return uVar1;
}

int SUB_BUF_ALLOCATOR_Deinit(void)
{
    CamOsMemCacheDestroy(&g_subbufheadCache);
    CamOsMemCacheDestroy(&g_bufheadCache);
    CamOsIdrDestroy(&g_sbaIdr);
    return 0;
}

int SUB_BUF_ALLOCATOR_Bufqinit(sba_buf_queue_t *bufq)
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

int SUB_BUF_ALLOCATOR_Bufqdestroy(sba_buf_queue_t *bufq)
{
    int iVar1;

    iVar1 = CAM_OS_LIST_EMPTY(&bufq->buf_queue);
    if (iVar1 == 0)
        MI_SYS_Proc_BugOn(0xf1);
    iVar1 = CAM_OS_LIST_EMPTY(&bufq->subbufinfo_list);
    if (iVar1 == 0)
        MI_SYS_Proc_BugOn(0xf2);
    iVar1 = CAM_OS_LIST_EMPTY(&bufq->subbufinfo_pending_list);
    if (iVar1 == 0)
        MI_SYS_Proc_BugOn(0xf3);
    if (0 < bufq->count)
        MI_SYS_Proc_BugOn(0xf4);
    CamOsMutexDestroy(&bufq->mtx);
    return 0;
}

void SUB_BUF_ALLOCATOR_DumpbufQ(sba_buf_queue_t *bufq, MI_U64 *idMaskArray, MI_U64 *idMaskArray1, int *flagMaskArray, int *bufCnt, int *bufid)
{
    int iVar1;
    sba_buf_queue_t *psVar2;
    MI_U64 *pMVar3;
    unsigned long uVar4;
    struct CamOsListHead_t *pCVar5;
    struct CamOsListHead_t *pCVar6;

    CamOsMutexLock(&bufq->mtx);
    iVar1 = 0;
    pMVar3 = idMaskArray1;
    for (psVar2 = (sba_buf_queue_t *)bufq->buf_queue.pNext; bufq != psVar2; psVar2 = (sba_buf_queue_t *)psVar2->buf_queue.pNext)
    {
        for (pCVar6 = psVar2->subbufinfo_list.pNext; pCVar6 != &psVar2->subbufinfo_list; pCVar6 = pCVar6->pNext)
        {
            if (idMaskArray1 != NULL)
            {
                pCVar5 = pCVar6[2].pPrev[10].pPrev[4].pNext;
                *(u32 *)pMVar3 = 1 << ((u32)pCVar5 & 0xff) | (u32)*pMVar3;
                *(u32 *)((int)pMVar3 + 4) = 1 << ((u32)(pCVar5 + -4) & 0xff) | 1U >> ((0x20U - (int)pCVar5) & 0xff) | *(u32 *)((int)pMVar3 + 4);
            }
        }
        if (idMaskArray != NULL)
        {
            uVar4 = psVar2[3].next_buf_id;
            *(int *)(idMaskArray + iVar1) = psVar2[3].count;
            *(unsigned long *)((int)(idMaskArray + iVar1) + 4) = uVar4;
        }
        if (flagMaskArray != NULL)
            flagMaskArray[iVar1] = (int)psVar2->subbufinfo_pending_list.pNext;
        if (bufid != NULL)
            bufid[iVar1] = (int)psVar2[2].subbufinfo_pending_list.pNext;
        iVar1 = iVar1 + 1;
        pMVar3 = pMVar3 + 1;
    }
    if (bufCnt != NULL)
        *bufCnt = iVar1;
    CamOsMutexUnlock(&bufq->mtx);
}

int SUB_BUF_ALLOCATOR_Isbufempty(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    int iVar1;

    CamOsMutexLock(&bufq->mtx);
    iVar1 = CAM_OS_LIST_EMPTY(&buf->subbuf_list);
    CamOsMutexUnlock(&bufq->mtx);
    return iVar1;
}

void SUB_BUF_ALLOCATOR_Completebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    CamOsMutexLock(&bufq->mtx);
    buf->flags = (buf->flags & 0xfffffffb) | 2;
    CamOsMutexUnlock(&bufq->mtx);
}

int SUB_BUF_ALLOCATOR_Isbufcomplete(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    int iVar1;

    CamOsMutexLock(&bufq->mtx);
    iVar1 = CAM_OS_LIST_EMPTY(&buf->subbuf_list);
    if ((iVar1 != 0) && ((buf->flags & 4) != 0))
        iVar1 = 0;
    CamOsMutexUnlock(&bufq->mtx);
    return iVar1;
}

sba_subbufhead_t *SUB_BUF_ALLOCATOR_Alloc(sba_buf_queue_t *bufq, int sub_buf_id, long long unsigned int u64pts, long unsigned int flag)
{
    s64 *plVar1;
    u32 uVar2;
    u32 uVar3;
    s64 lVar4;
    sba_subbufallocinfo_t *allcinfo;
    sba_bufhead_t *psVar5;
    int iVar6;
    u32 uVar7;
    sba_buf_type_e sVar8;
    sba_subbufhead_t *psVar9;
    int iVar10;
    u32 uVar11;
    MI_BOOL bVar12;

    CamOsMutexLock(&bufq->mtx);
    if ((((bufq->benable != 0) && (allcinfo = _SUB_BUF_ALLOCATOR_AllcInfoOfId(bufq,sub_buf_id), allcinfo != NULL)) && (psVar5 = allcinfo->cur_alloc, psVar5 != NULL)) && ((allcinfo->enabled != 0 && (-1 < (int)(psVar5->flags << 0x1f)))))
    {
        if ((flag & 1) == 0)
        {
            plVar1 = &allcinfo->ptsadjust;
            lVar4 = *plVar1;
            uVar7 = (u32)psVar5->u64pts;
            iVar10 = *(int *)((int)&psVar5->u64pts + 4);
            if (*(int *)((int)&allcinfo->ptsadjust + 4) == 0 && (int)*plVar1 == 0x7fffffff)
            {
            LAB_60005830:
                *(u32 *)&allcinfo->ptsadjust = uVar7 - (u32)u64pts;
                *(u32 *)((int)&allcinfo->ptsadjust + 4) = (iVar10 - (int)(u64pts >> 0x20)) - (u32)(uVar7 < (u32)u64pts);
            }
            else
            {
                uVar11 = (u32)(u64pts + lVar4);
                iVar6 = _SUB_BUF_ALLOCATOR_VdispCmpPts(u64pts + *plVar1,psVar5->u64pts, (((u64)(u32)(flag) << 32) | (u32)(psVar5->pts_tolerance)) & 0x1ffffffff);
                if (iVar6 < 0)
                {
                    if (allcinfo->unsync_cnt < 0x1f)
                    {
                        uVar2 = iVar10 - (int)((u64pts + lVar4) >> 0x20);
                        uVar3 = (u32)(uVar7 < uVar11);
                        bVar12 = uVar2 == uVar3;
                        if (uVar2 == uVar3)
                            bVar12 = uVar7 - uVar11 < 0xf4241;
                        if (bVar12)
                        {
                            allcinfo->unsync_cnt = allcinfo->unsync_cnt + 1;
                            goto LAB_600057e2;
                        }
                    }
                    goto LAB_60005830;
                }
                if (iVar6 != 0)
                    goto LAB_60005830;
            }
            allcinfo->unsync_cnt = 0;
        }
        psVar9 = _SUB_BUF_ALLOCATOR_GetEmptySubbufhead();
        if (psVar9 != NULL)
        {
            psVar5 = allcinfo->cur_alloc;
            psVar9->suballcinfo = allcinfo;
            psVar9->buf = psVar5;
            uVar11 = *(u32 *)((int)allcinfo->priv + 0x20);
            uVar7 = *(u32 *)((int)&psVar5->taintedChnMap + 4);
            *(u32 *)&psVar5->taintedChnMap = 1 << (uVar11 & 0xff) | (u32)psVar5->taintedChnMap;
            *(u32 *)((int)&psVar5->taintedChnMap + 4) = 1 << ((uVar11 - 0x20) & 0xff) | 1U >> ((0x20 - uVar11) & 0xff) | uVar7;
            if (allcinfo->alloccounter == 0)
            {
                sVar8 = E_VIDSP_BUF_TYPE_SUB_FIRST;
            }
            else
                sVar8 = E_VIDSP_BUF_TYPE_SUB;
            psVar9->type = sVar8;
            CAM_OS_LIST_ADD_TAIL(&psVar9->node,&allcinfo->cur_alloc->subbuf_list);
            CAM_OS_LIST_ADD_TAIL(&psVar9->allcinfo_subbuf_node,&allcinfo->allcinfo_subbuf_list);
            _SUB_BUF_ALLOCATOR_VdispAllocstep(bufq,allcinfo);
            uVar7 = (u32)allcinfo->alloccounter;
            iVar10 = *(int *)((int)&allcinfo->alloccounter + 4);
            if (iVar10 == -1 && uVar7 == 0xffffffff)
            {
                *(u32 *)&allcinfo->alloccounter = 1;
                *(u32 *)((int)&allcinfo->alloccounter + 4) = 0;
            }
            else
            {
                *(u32 *)&allcinfo->alloccounter = uVar7 + 1;
                *(u32 *)((int)&allcinfo->alloccounter + 4) = iVar10 + (u32)(0xfffffffe < uVar7);
            }
            goto LAB_600057e4;
        }
    }
LAB_600057e2:
    psVar9 = NULL;
LAB_600057e4:
    CamOsMutexUnlock(&bufq->mtx);
    return psVar9;
}

void SUB_BUF_ALLOCATOR_CompleteChn(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead, MI_U16 u16Chn, MI_BOOL bNotCopyPreFrame)
{
    u32 uVar1;
    u32 uVar2;
    sba_bufhead_t *psVar3;
    u32 uVar4;
    struct CamOsListHead_t *pCVar5;

    uVar2 = (u32)u16Chn;
    if ((subbufhead != NULL) && (subbufhead->buf != NULL))
    {
        CamOsMutexLock(&bufq->mtx);
        psVar3 = subbufhead->buf;
        uVar4 = *(u32 *)((int)&psVar3->dirtyChnMap + 4);
        if ((((u32)psVar3->dirtyChnMap >> (uVar2 & 0xff) | uVar4 << ((0x20 - uVar2) & 0xff) | uVar4 >> ((uVar2 - 0x20) & 0xff)) & 1) == 0)
        {
            uVar4 = 1 << ((uVar2 - 0x20) & 0xff) | 1U >> ((0x20 - uVar2) & 0xff);
            uVar1 = 1 << (uVar2 & 0xff);
            if ((bNotCopyPreFrame == 0) && (pCVar5 = bufq[0x1a].subbufinfo_pending_list.pPrev, (((u32)bufq[0x1a].subbufinfo_pending_list.pNext >> (uVar2 & 0xff) | (int)pCVar5 << ((0x20 - uVar2) & 0xff) | (u32)pCVar5 >> ((uVar2 - 0x20) & 0xff)) & 1) != 0))
            {
                uVar2 = *(u32 *)((int)&psVar3->deprecatedChnMap + 4);
                *(u32 *)&psVar3->deprecatedChnMap = (u32)psVar3->deprecatedChnMap | uVar1;
                *(u32 *)((int)&psVar3->deprecatedChnMap + 4) = uVar2 | uVar4;
            }
            psVar3 = subbufhead->buf;
            uVar2 = *(u32 *)((int)&psVar3->dirtyChnMap + 4);
            *(u32 *)&psVar3->dirtyChnMap = uVar1 | (u32)psVar3->dirtyChnMap;
            *(u32 *)((int)&psVar3->dirtyChnMap + 4) = uVar4 | uVar2;
            psVar3 = subbufhead->buf;
            if (*(int *)((int)&psVar3->dirtyChnMap + 4) != 0 || (u32)(bufq[0x1a].subbufinfo_list.pPrev == NULL && bufq[0x1a].subbufinfo_list.pNext == NULL) != (u32)psVar3->dirtyChnMap)
                psVar3->flags = psVar3->flags | 2;
        }
        CamOsMutexUnlock(&bufq->mtx);
        return;
    }
}

void SUB_BUF_ALLOCATOR_Free(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead)
{
    sba_subbufallocinfo_t *allcinfo;

    allcinfo = subbufhead->suballcinfo;
    CamOsMutexLock(&bufq->mtx);
    CAM_OS_LIST_DEL(&subbufhead->node);
    CAM_OS_LIST_DEL(&subbufhead->allcinfo_subbuf_node);
    _SUB_BUF_ALLOCATOR_Checkreleaseallcinfo(allcinfo);
    _SUB_BUF_ALLOCATOR_PutSubbufhead(subbufhead);
    CamOsMutexUnlock(&bufq->mtx);
}

int SUB_BUF_ALLOCATOR_Queuebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    unsigned long uVar1;
    struct CamOsListHead_t *pEntry;
    struct CamOsListHead_t *pCVar2;

    CamOsMutexLock(&bufq->mtx);
    buf->flags = buf->flags | 4;
    uVar1 = bufq->next_buf_id;
    bufq->next_buf_id = uVar1 + 1;
    buf->buf_id = uVar1;
    CAM_OS_LIST_ADD_TAIL(&buf->node,&bufq->buf_queue);
    CAM_OS_INIT_LIST_HEAD(&buf->subbuf_list);
    pEntry = bufq->subbufinfo_pending_list.pNext;
    pCVar2 = pEntry->pNext;
    while (pEntry != &bufq->subbufinfo_pending_list)
    {
        pEntry[-2].pPrev = (struct CamOsListHead_t *)buf;
        CAM_OS_LIST_DEL(pEntry);
        CAM_OS_INIT_LIST_HEAD(pEntry);
        pEntry = pCVar2;
        pCVar2 = pCVar2->pNext;
    }
    bufq->count = bufq->count + 1;
    CamOsMutexUnlock(&bufq->mtx);
    return 0;
}

sba_bufhead_t *SUB_BUF_ALLOCATOR_Dequeuebuf(sba_buf_queue_t *bufq)
{
    sba_bufhead_t *buf;
    struct CamOsListHead_t *pEntry;

    CamOsMutexLock(&bufq->mtx);
    if (CAM_OS_LIST_EMPTY(&bufq->buf_queue) == 0)
    {
        pEntry = bufq->buf_queue.pNext;
        buf = CAM_OS_CONTAINER_OF(pEntry, sba_bufhead_t, node);
        if (CAM_OS_LIST_EMPTY(pEntry + 1))
        {
            _SUB_BUF_ALLOCATOR_Skipalloc(bufq,buf);
            CAM_OS_LIST_DEL(pEntry);
            CAM_OS_INIT_LIST_HEAD(pEntry);
            bufq->count = bufq->count + -1;
        }
        else
            buf = NULL;
        CamOsMutexUnlock(&bufq->mtx);
        return buf;
    }
    CamOsMutexUnlock(&bufq->mtx);
    return NULL;
}

int SUB_BUF_ALLOCATOR_Registersubbuf(sba_buf_queue_t *bufq, long unsigned int x, long unsigned int y, long unsigned int width, long unsigned int height, int old_subbufid, void *priv)
{
    sba_subbufallocinfo_t *allcinfo;
    sba_subbufallocinfo_t *allcinfo_00;
    int iVar1;
    u32 uVar2;
    struct CamOsListHead_t *pCVar3;
    int iVar4;

    if ((width == 0) || (height == 0))
        return -1;
    CamOsMutexLock(&bufq->mtx);
    if (old_subbufid < 0)
    {
        allcinfo = NULL;
    LAB_60005b28:
        allcinfo_00 = CamOsMemAlloc(0x58);
        if (allcinfo_00 != NULL)
        {
            iVar4 = CamOsIdrAlloc(&g_sbaIdr,allcinfo_00,0,100);
            if (iVar4 < 0)
            {
                CamOsMemRelease(allcinfo_00);
            }
            else
            {
                CamOsMemset(allcinfo_00,0,0x58);
                allcinfo_00->x = x;
                allcinfo_00->sub_buf_id = iVar4;
                allcinfo_00->y = y;
                allcinfo_00->width = width;
                pCVar3 = &allcinfo_00->pending_list_node;
                allcinfo_00->height = height;
                CAM_OS_INIT_LIST_HEAD(&allcinfo_00->allcinfo_subbuf_list);
                CAM_OS_INIT_LIST_HEAD(pCVar3);
                CAM_OS_LIST_ADD_TAIL(&allcinfo_00->node,&bufq->subbufinfo_list);
                allcinfo_00->priv = priv;
                if (allcinfo == NULL)
                {
                    *(u32 *)&allcinfo_00->ptsadjust = 0x7fffffff;
                    *(u32 *)((int)&allcinfo_00->ptsadjust + 4) = 0;
                    iVar1 = CAM_OS_LIST_EMPTY(&bufq->buf_queue);
                    if (iVar1 == 0)
                    {
                        pCVar3 = bufq->buf_queue.pNext;
                        allcinfo_00->cur_alloc = (sba_bufhead_t *)&pCVar3[-1].pPrev;
                        if ((int)pCVar3[2].pNext << 0x1f < 0)
                            _SUB_BUF_ALLOCATOR_VdispAllocstep(bufq,allcinfo_00);
                    }
                    else
                        CAM_OS_LIST_ADD_TAIL(pCVar3,&bufq->subbufinfo_pending_list);
                }
                else
                {
                    allcinfo_00->enabled = allcinfo->enabled;
                    allcinfo_00->cur_alloc = allcinfo->cur_alloc;
                    uVar2 = *(u32 *)((int)&allcinfo->ptsadjust + 4);
                    *(int *)&allcinfo_00->ptsadjust = (int)allcinfo->ptsadjust;
                    *(u32 *)((int)&allcinfo_00->ptsadjust + 4) = uVar2;
                    allcinfo->cur_alloc = NULL;
                    if (allcinfo_00->cur_alloc == NULL)
                        CAM_OS_LIST_ADD_TAIL(pCVar3,&bufq->subbufinfo_pending_list);
                    CamOsIdrRemove(&g_sbaIdr,old_subbufid);
                    _SUB_BUF_ALLOCATOR_Unregisterallcinfo(allcinfo);
                }
            }
            goto LAB_60005b18;
        }
    }
    else
    {
        allcinfo = _SUB_BUF_ALLOCATOR_AllcInfoOfId(bufq,old_subbufid);
        if (allcinfo != NULL)
            goto LAB_60005b28;
    }
    iVar4 = -1;
LAB_60005b18:
    CamOsMutexUnlock(&bufq->mtx);
    return iVar4;
}

void SUB_BUF_ALLOCATOR_Unregistersubbuf(sba_buf_queue_t *bufq, int sub_buf_id)
{
    sba_subbufallocinfo_t *allcinfo;

    CamOsMutexLock(&bufq->mtx);
    allcinfo = _SUB_BUF_ALLOCATOR_AllcInfoOfId(bufq,sub_buf_id);
    if (allcinfo != NULL)
    {
        CamOsIdrRemove(&g_sbaIdr,sub_buf_id);
        _SUB_BUF_ALLOCATOR_Unregisterallcinfo(allcinfo);
    }
    CamOsMutexUnlock(&bufq->mtx);
}

int SUB_BUF_ALLOCATOR_Enable(sba_buf_queue_t *bufq, int sub_buf_id, int enable)
{
    sba_subbufallocinfo_t *psVar1;
    int iVar2;

    CamOsMutexLock(&bufq->mtx);
    if (sub_buf_id < 0)
    {
        iVar2 = bufq->benable;
        bufq->benable = (u32)(enable != 0);
    }
    else
    {
        psVar1 = _SUB_BUF_ALLOCATOR_AllcInfoOfId(bufq,sub_buf_id);
        if (psVar1 == NULL)
        {
            iVar2 = -1;
        }
        else
        {
            iVar2 = psVar1->enabled;
            psVar1->enabled = (u32)(enable != 0);
        }
    }
    CamOsMutexUnlock(&bufq->mtx);
    return iVar2;
}

sba_bufhead_t *SUB_BUF_ALLOCATOR_Firstbuf(sba_buf_queue_t *bufq)
{
    int iVar1;
    sba_bufhead_t *psVar2;

    CamOsMutexLock(&bufq->mtx);
    iVar1 = CAM_OS_LIST_EMPTY(&bufq->buf_queue);
    if (iVar1 == 0)
    {
        psVar2 = (sba_bufhead_t *)&bufq->buf_queue.pNext[-1].pPrev;
    }
    else
        psVar2 = NULL;
    CamOsMutexUnlock(&bufq->mtx);
    return psVar2;
}

MI_BOOL SUB_BUF_ALLOCATOR_Skipalloc(sba_buf_queue_t *bufq, sba_bufhead_t *buf)
{
    int iVar1;
    u32 uVar2;
    MI_BOOL MVar3;

    CamOsMutexLock(&bufq->mtx);
    iVar1 = CAM_OS_LIST_EMPTY(&bufq->buf_queue);
    if ((iVar1 == 0) && (buf != NULL))
    {
        iVar1 = CAM_OS_LIST_EMPTY(&buf->subbuf_list);
        MVar3 = 0;
        if (iVar1 == 0)
            goto LAB_60005cd2;
        uVar2 = buf->flags;
        buf->flags = uVar2 | 1;
        if (-1 < (int)(uVar2 << 0x1d))
            _SUB_BUF_ALLOCATOR_Skipalloc(bufq,buf);
    }
    MVar3 = 1;
LAB_60005cd2:
    CamOsMutexUnlock(&bufq->mtx);
    return MVar3;
}

sba_bufhead_t *SUB_BUF_ALLOCATOR_Newbufhead(void)
{
    sba_bufhead_t *psVar1;

    psVar1 = CamOsMemCacheAlloc(&g_bufheadCache);
    return psVar1;
}

void SUB_BUF_ALLOCATOR_Freebufhead(sba_bufhead_t *bufhead)
{
    CamOsMemCacheFree(&g_bufheadCache,bufhead);
}

long unsigned int SUB_BUF_ALLOCATOR_Getnextbufid(sba_buf_queue_t *bufq, int subbufid)
{
    sba_subbufallocinfo_t *psVar1;
    unsigned long uVar2;

    CamOsMutexLock(&bufq->mtx);
    if (-1 < subbufid)
    {
        psVar1 = _SUB_BUF_ALLOCATOR_AllcInfoOfId(bufq,subbufid);
        if (psVar1 == NULL)
        {
            uVar2 = 0xffffffff;
            goto LAB_00015d20;
        }
        if (psVar1->cur_alloc != NULL)
        {
            uVar2 = psVar1->cur_alloc->buf_id;
            goto LAB_00015d20;
        }
    }
    uVar2 = bufq->next_buf_id;
LAB_00015d20:
    CamOsMutexUnlock(&bufq->mtx);
    return uVar2;
}
