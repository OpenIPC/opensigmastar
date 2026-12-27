#include "cam_os_wrapper.h"
#include "mi_common_rgnsub.h"

#define FALSE 0
#define TRUE  1

#define NULLREGION    0x00
#define SIMPLEREGION  0x01
#define COMPLEXREGION 0x02

#ifndef MAX
#define MAX(x, y) (((x) > (y)) ? (x) : (y))
#endif
#ifndef MIN
#define MIN(x, y) (((x) < (y)) ? (x) : (y))
#endif

#define EXTENTCHECK(r1, r2) \
    ((r1)->right > (r2)->left && (r1)->left < (r2)->right && (r1)->bottom > (r2)->top && (r1)->top < (r2)->bottom)

typedef void (*VOID_PROCP1)(MI_COMMON_RGNSUB_Handle_t *, MI_COMMON_RGNSUB_CliPrgn_t *, const MI_COMMON_RGNSUB_CliPrect_t *, const MI_COMMON_RGNSUB_CliPrect_t *, const MI_COMMON_RGNSUB_CliPrect_t *, const MI_COMMON_RGNSUB_CliPrect_t *, int, int);

typedef void (*VOID_PROCP2)(MI_COMMON_RGNSUB_Handle_t *, MI_COMMON_RGNSUB_CliPrgn_t *, const MI_COMMON_RGNSUB_CliPrect_t *, const MI_COMMON_RGNSUB_CliPrect_t *, int, int);

inline void *MI_COMMON_RGNSUB_ClipRectAlloc(MI_COMMON_RGNSUB_Handle_t *handle, PBLOCKHEAP heap)
{
    return CamOsMemCacheAlloc(&handle->rgnsubCache);
}

inline void MI_COMMON_RGNSUB_FreeClipRect(MI_COMMON_RGNSUB_Handle_t *handle, PBLOCKHEAP heap, void *data)
{
    CamOsMemCacheFree(&handle->rgnsubCache, data);
}

static MI_COMMON_RGNSUB_CliPrect_t *_MI_COMMON_RGNSUB_NewClipRect(MI_COMMON_RGNSUB_Handle_t *handle,
                                                                  MI_COMMON_RGNSUB_CliPrgn_t *region)
{
    MI_COMMON_RGNSUB_CliPrect_t *rect = MI_COMMON_RGNSUB_ClipRectAlloc(handle, region->heap);

    if (!rect)
    {
        CamOsPrintf("[%s][%d] ClipRectAlloc Failed\n", __FUNCTION__, 73);
        return NULL;
    }

    rect->next = NULL;
    rect->prev = region->tail;
    if (region->tail)
        region->tail->next = rect;
    region->tail = rect;
    if (region->head == NULL)
        region->head = rect;
    return rect;
}

static inline void _MI_COMMON_RGNSUB_SetRectEmpty(MI_COMMON_RGNSUB_Rect_t *prc)
{
    prc->left = prc->top = prc->right = prc->bottom = 0;
}

BOOL MI_COMMON_RGNSUB_IsEmptyClipRgn(const MI_COMMON_RGNSUB_CliPrgn_t *pRgn)
{
    if (pRgn->head == NULL)
        return TRUE;

    return FALSE;
}

BOOL MI_COMMON_RGNSUB_IsRectEmpty(const MI_COMMON_RGNSUB_Rect_t *prc)
{
    if (prc->left == prc->right)
        return TRUE;
    if (prc->top == prc->bottom)
        return TRUE;
    return FALSE;
}

void MI_COMMON_RGNSUB_EmptyClipRgn(MI_COMMON_RGNSUB_Handle_t *handle, PCLIPRGN pRgn)
{
    PCLIPRECT pCRect, pTemp;

    CamOsSmpMemoryBarrier();
    pCRect = pRgn->head;
    while (pCRect)
    {
        pTemp = pCRect->next;
        MI_COMMON_RGNSUB_FreeClipRect(handle, pRgn->heap, pCRect);
        pCRect = pTemp;
    }

    pRgn->type = NULLREGION;
    _MI_COMMON_RGNSUB_SetRectEmpty(&pRgn->rcBound);
    pRgn->head = NULL;
    pRgn->tail = NULL;
}

void MI_COMMON_RGNSUB_InitClipRgn(PCLIPRGN pRgn, PBLOCKHEAP heap)
{
    pRgn->type = NULLREGION;
    _MI_COMMON_RGNSUB_SetRectEmpty(&pRgn->rcBound);
    pRgn->head = NULL;
    pRgn->tail = NULL;
    pRgn->heap = heap;
}

BOOL MI_COMMON_RGNSUB_SetClipRgn(MI_COMMON_RGNSUB_Handle_t *handle, PCLIPRGN pRgn, const MI_COMMON_RGNSUB_Rect_t *pRect)
{
    PCLIPRECT pClipRect;

    if (MI_COMMON_RGNSUB_IsRectEmpty(pRect))
        return FALSE;

    MI_COMMON_RGNSUB_EmptyClipRgn(handle, pRgn);

    pClipRect = MI_COMMON_RGNSUB_ClipRectAlloc(handle, pRgn->heap);
    if (pClipRect == NULL)
        return FALSE;

    pClipRect->rc   = *pRect;
    pClipRect->next = NULL;
    pClipRect->prev = NULL;

    pRgn->type    = SIMPLEREGION;
    pRgn->head    = pClipRect;
    pRgn->tail    = pClipRect;
    pRgn->rcBound = *pRect;

    return TRUE;
}

static void _MI_COMMON_RGNSUB_SetExtents(MI_COMMON_RGNSUB_CliPrgn_t *region)
{
    PCLIPRECT cliprect;
    MI_COMMON_RGNSUB_Rect_t *    pExtents;

    CamOsSmpMemoryBarrier();
    if (region->head == NULL)
    {
        region->rcBound.left   = 0;
        region->rcBound.top    = 0;
        region->rcBound.right  = 0;
        region->rcBound.bottom = 0;
        return;
    }

    pExtents = &region->rcBound;

    pExtents->left   = region->head->rc.left;
    pExtents->top    = region->head->rc.top;
    pExtents->right  = region->tail->rc.right;
    pExtents->bottom = region->tail->rc.bottom;

    cliprect = region->head;
    while (cliprect)
    {
        if (cliprect->rc.left < pExtents->left)
            pExtents->left = cliprect->rc.left;
        if (cliprect->rc.right > pExtents->right)
            pExtents->right = cliprect->rc.right;
        if (cliprect->next == cliprect)
        {
            CamOsPrintf(" %s %d %d %d %d\n", __FUNCTION__, cliprect->rc.left, cliprect->rc.top, cliprect->rc.right,
                        cliprect->rc.bottom);
            CamOsPrintf(" %s %d %d %d %d\n", __FUNCTION__, region->rcBound.left, region->rcBound.top,
                        region->rcBound.right, region->rcBound.bottom);
            break;
        }

        cliprect = cliprect->next;
    }
}

inline BOOL MI_COMMON_RGNSUB_ClipRgnCopy(MI_COMMON_RGNSUB_Handle_t *handle, PCLIPRGN pDstRgn, const MI_COMMON_RGNSUB_CliPrgn_t *pSrcRgn)
{
    PCLIPRECT pcr;
    PCLIPRECT pnewcr, prev;

    if (pDstRgn == pSrcRgn)
        return FALSE;

    MI_COMMON_RGNSUB_EmptyClipRgn(handle, pDstRgn);
    if (!(pcr = pSrcRgn->head))
        return TRUE;

    pnewcr = MI_COMMON_RGNSUB_ClipRectAlloc(handle, pDstRgn->heap);
    if (!pnewcr)
        return FALSE;
    pDstRgn->head = pnewcr;
    pnewcr->rc    = pcr->rc;
    prev          = NULL;
    pnewcr->prev  = prev;

    while (pcr->next)
    {
        pnewcr->next = MI_COMMON_RGNSUB_ClipRectAlloc(handle, pDstRgn->heap);
        if (!pnewcr->next)
        {
            CamOsPrintf(" %s alloc fail\n", __FUNCTION__);
            goto EXIT;
        }

        prev   = pnewcr;
        pcr    = pcr->next;
        pnewcr = pnewcr->next;

        pnewcr->rc   = pcr->rc;
        pnewcr->prev = prev;
    }

    pnewcr->next  = NULL;
    pDstRgn->tail = pnewcr;

    pDstRgn->type    = pSrcRgn->type;
    pDstRgn->rcBound = pSrcRgn->rcBound;

    return TRUE;

EXIT:
    while (pnewcr)
    {
        prev = pnewcr->prev;
        MI_COMMON_RGNSUB_FreeClipRect(handle, pDstRgn->heap, pnewcr);
        pnewcr = prev;
    }
    pDstRgn->head = NULL;
    return FALSE;
}

static MI_COMMON_RGNSUB_CliPrect_t *_MI_COMMON_RGNSUB_Coalesce(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *region, MI_COMMON_RGNSUB_CliPrect_t *prevStart, MI_COMMON_RGNSUB_CliPrect_t *curStart)
{
    MI_COMMON_RGNSUB_CliPrect_t *newStart;
    MI_COMMON_RGNSUB_CliPrect_t *pPrevRect;
    MI_COMMON_RGNSUB_CliPrect_t *pCurRect;
    MI_COMMON_RGNSUB_CliPrect_t *temp;
    int       curNumRects;
    int       prevNumRects;
    int       bandtop;

    if (prevStart == NULL)
        prevStart = region->head;
    if (curStart == NULL)
        curStart = region->head;

    if (prevStart == curStart)
        return prevStart;

    newStart     = pCurRect = curStart;
    pPrevRect    = prevStart;
    temp         = prevStart;
    prevNumRects = 0;
    while (temp != curStart)
    {
        prevNumRects++;
        temp = temp->next;
    }

    temp        = pCurRect;
    curNumRects = 0;
    bandtop     = pCurRect->rc.top;
    while (temp && (temp->rc.top == bandtop))
    {
        curNumRects++;
        temp = temp->next;
    }

    if (temp)
    {
        temp = region->tail;
        while (temp->prev->rc.top == temp->rc.top)
            temp = temp->prev;
        newStart = temp;
    }

    if ((curNumRects == prevNumRects) && (curNumRects != 0))
    {
        if (pPrevRect->rc.bottom == pCurRect->rc.top)
        {
            do
            {
                if ((pPrevRect->rc.left != pCurRect->rc.left) || (pPrevRect->rc.right != pCurRect->rc.right))
                    return newStart;
                pPrevRect = pPrevRect->next;
                pCurRect  = pCurRect->next;
                prevNumRects--;
            } while (prevNumRects != 0);

            if (pCurRect == NULL)
                newStart = prevStart;

            pPrevRect = prevStart;
            pCurRect  = curStart;
            do
            {
                pPrevRect->rc.bottom = pCurRect->rc.bottom;
                pPrevRect            = pPrevRect->next;

                if (pCurRect->next)
                    pCurRect->next->prev = pCurRect->prev;
                else
                    region->tail = pCurRect->prev;
                if (pCurRect->prev)
                    pCurRect->prev->next = pCurRect->next;
                else
                    region->head = pCurRect->next;

                temp     = pCurRect;
                pCurRect = pCurRect->next;
                MI_COMMON_RGNSUB_FreeClipRect(handle, region->heap, temp);
                curNumRects--;
            } while (curNumRects != 0);
        }
    }

    return newStart;
}

static void _MI_COMMON_RGNSUB_RegionOp(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *newReg, const MI_COMMON_RGNSUB_CliPrgn_t *reg1, const MI_COMMON_RGNSUB_CliPrgn_t *reg2, VOID_PROCP1 overlapFunc, VOID_PROCP2 nonOverlap1Func, VOID_PROCP2 nonOverlap2Func)
{
    MI_COMMON_RGNSUB_CliPrgn_t         myDst;
    MI_COMMON_RGNSUB_CliPrgn_t *       pdst;
    const MI_COMMON_RGNSUB_CliPrect_t *r1;
    const MI_COMMON_RGNSUB_CliPrect_t *r2;
    const MI_COMMON_RGNSUB_CliPrect_t *r1BandEnd;
    const MI_COMMON_RGNSUB_CliPrect_t *r2BandEnd;
    int             ybot;
    int             ytop;
    MI_COMMON_RGNSUB_CliPrect_t *      prevBand;
    MI_COMMON_RGNSUB_CliPrect_t *      curBand;
    int             top;
    int             bot;

    CamOsMemset(&myDst, 0, sizeof(myDst));
    r1 = reg1->head;
    r2 = reg2->head;

    if ((newReg == reg1) || (newReg == reg2))
    {
        MI_COMMON_RGNSUB_InitClipRgn(&myDst, newReg->heap);
        pdst = &myDst;
    }
    else
    {
        MI_COMMON_RGNSUB_EmptyClipRgn(handle, newReg);
        pdst = newReg;
    }

    if (reg1->rcBound.top < reg2->rcBound.top)
        ybot = reg1->rcBound.top;
    else
        ybot = reg2->rcBound.top;

    prevBand = pdst->head;

    do
    {
        curBand = pdst->tail;

        r1BandEnd = r1;
        while (r1BandEnd && (r1BandEnd->rc.top == r1->rc.top))
            r1BandEnd = r1BandEnd->next;

        r2BandEnd = r2;
        while (r2BandEnd && (r2BandEnd->rc.top == r2->rc.top))
            r2BandEnd = r2BandEnd->next;

        if (r2->rc.top > r1->rc.top)
        {
            top = MAX(r1->rc.top, ybot);
            bot = MIN(r1->rc.bottom, r2->rc.top);

            if ((top != bot) && (nonOverlap1Func != NULL))
                (*nonOverlap1Func)(handle, pdst, r1, r1BandEnd, top, bot);

            ytop = r2->rc.top;
        }
        else if (r2->rc.top < r1->rc.top)
        {
            top = MAX(r2->rc.top, ybot);
            bot = MIN(r2->rc.bottom, r1->rc.top);

            if ((top != bot) && (nonOverlap2Func != NULL))
                (*nonOverlap2Func)(handle, pdst, r2, r2BandEnd, top, bot);

            ytop = r1->rc.top;
        }
        else
        {
            ytop = r1->rc.top;
        }

        if (pdst->tail != curBand)
            prevBand = _MI_COMMON_RGNSUB_Coalesce(handle, pdst, prevBand, curBand ? curBand->next : NULL);

        ybot    = MIN(r1->rc.bottom, r2->rc.bottom);
        if (ybot > ytop)
        {
            curBand = pdst->tail;
            (*overlapFunc)(handle, pdst, r1, r1BandEnd, r2, r2BandEnd, ytop, ybot);

            if (pdst->tail != curBand)
                prevBand = _MI_COMMON_RGNSUB_Coalesce(handle, pdst, prevBand, curBand ? curBand->next : NULL);
        }

        if (r1->rc.bottom == ybot)
            r1 = r1BandEnd;
        if (r2->rc.bottom == ybot)
            r2 = r2BandEnd;
    } while (r1 && r2);

    curBand = pdst->tail;
    if (r1)
    {
        if (nonOverlap1Func != NULL)
        {
            do
            {
                r1BandEnd = r1;
                while (r1BandEnd && (r1BandEnd->rc.top == r1->rc.top))
                    r1BandEnd = r1BandEnd->next;
                (*nonOverlap1Func)(handle, pdst, r1, r1BandEnd, MAX(r1->rc.top, ybot), r1->rc.bottom);
                r1 = r1BandEnd;
            } while (r1);
        }
    }
    else if (r2 && (nonOverlap2Func != NULL))
    {
        do
        {
            r2BandEnd = r2;
            while (r2BandEnd && (r2BandEnd->rc.top == r2->rc.top))
                r2BandEnd = r2BandEnd->next;
            (*nonOverlap2Func)(handle, pdst, r2, r2BandEnd, MAX(r2->rc.top, ybot), r2->rc.bottom);
            r2 = r2BandEnd;
        } while (r2);
    }

    if (pdst->tail != curBand)
        _MI_COMMON_RGNSUB_Coalesce(handle, pdst, prevBand, curBand ? curBand->next : NULL);

    if (pdst != newReg)
    {
        MI_COMMON_RGNSUB_EmptyClipRgn(handle, newReg);
        *newReg = myDst;
    }
}

static void _MI_COMMON_RGNSUB_SubtractNonO1(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *region, const MI_COMMON_RGNSUB_CliPrect_t *r, const MI_COMMON_RGNSUB_CliPrect_t *rEnd, int top, int bottom)
{
    MI_COMMON_RGNSUB_CliPrect_t *newcliprect;

    while (r && r != rEnd)
    {
        newcliprect = _MI_COMMON_RGNSUB_NewClipRect(handle, region);
        if (!newcliprect)
            return;
        newcliprect->rc.left   = r->rc.left;
        newcliprect->rc.top    = top;
        newcliprect->rc.right  = r->rc.right;
        newcliprect->rc.bottom = bottom;

        r = r->next;
    }
}

static int _MI_COMMON_RGNSUB_SubtractO1(const MI_COMMON_RGNSUB_CliPrect_t **ppR1, const MI_COMMON_RGNSUB_CliPrect_t **ppR2, const MI_COMMON_RGNSUB_CliPrect_t *r1End)
{
    const MI_COMMON_RGNSUB_CliPrect_t *r1   = *ppR1;
    const MI_COMMON_RGNSUB_CliPrect_t *r2   = *ppR2;
    int                                left = r2->rc.right;

    if (left >= r1->rc.right)
    {
        *ppR1 = r1->next;
        if (*ppR1 && *ppR1 != r1End)
            left = (*ppR1)->rc.left;
    }
    else
    {
        *ppR2 = r2->next;
    }
    return left;
}

static void _MI_COMMON_RGNSUB_SubtractO(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *region, const MI_COMMON_RGNSUB_CliPrect_t *r1, const MI_COMMON_RGNSUB_CliPrect_t *r1End, const MI_COMMON_RGNSUB_CliPrect_t *r2, const MI_COMMON_RGNSUB_CliPrect_t *r2End, int top, int bottom)
{
    MI_COMMON_RGNSUB_CliPrect_t *newcliprect;
    int       left;

    left = r1->rc.left;
    while (r1 && r2 && (r1 != r1End) && (r2 != r2End))
    {
        if (r2->rc.right <= left)
        {
            r2 = r2->next;
        }
        else if (r2->rc.left <= left)
        {
            left = _MI_COMMON_RGNSUB_SubtractO1(&r1, &r2, r1End);
        }
        else if (r2->rc.left < r1->rc.right)
        {
            newcliprect = _MI_COMMON_RGNSUB_NewClipRect(handle, region);
            if (!newcliprect)
                break;
            newcliprect->rc.left   = left;
            newcliprect->rc.top    = top;
            newcliprect->rc.right  = r2->rc.left;
            newcliprect->rc.bottom = bottom;

            left = _MI_COMMON_RGNSUB_SubtractO1(&r1, &r2, r1End);
        }
        else
        {
            if (r1->rc.right > left)
            {
                newcliprect = _MI_COMMON_RGNSUB_NewClipRect(handle, region);
                if (!newcliprect)
                    break;
                newcliprect->rc.left   = left;
                newcliprect->rc.top    = top;
                newcliprect->rc.right  = r1->rc.right;
                newcliprect->rc.bottom = bottom;
            }
            r1 = r1->next;
            if (r1 && r1 != r1End)
                left = r1->rc.left;
        }
    }

    while (r1 && r1 != r1End)
    {
        newcliprect = _MI_COMMON_RGNSUB_NewClipRect(handle, region);
        if (!newcliprect)
            break;
        newcliprect->rc.left   = left;
        newcliprect->rc.top    = top;
        newcliprect->rc.right  = r1->rc.right;
        newcliprect->rc.bottom = bottom;

        r1 = r1->next;
        if (r1 && r1 != r1End)
            left = r1->rc.left;
    }
}

BOOL MI_COMMON_RGNSUB_SubtractRgn(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *rgnD, const MI_COMMON_RGNSUB_CliPrgn_t *rgnM, const MI_COMMON_RGNSUB_CliPrgn_t *rgnS)
{
    if (!(rgnM->head) || !(rgnS->head) || !EXTENTCHECK(&rgnM->rcBound, &rgnS->rcBound))
    {
        MI_COMMON_RGNSUB_ClipRgnCopy(handle, rgnD, rgnM);
        return TRUE;
    }

    CamOsSmpMemoryBarrier();
    _MI_COMMON_RGNSUB_RegionOp(handle, rgnD, rgnM, rgnS, _MI_COMMON_RGNSUB_SubtractO, _MI_COMMON_RGNSUB_SubtractNonO1, NULL);
    _MI_COMMON_RGNSUB_SetExtents(rgnD);
    rgnD->type = (rgnD->head) ? COMPLEXREGION : NULLREGION;

    return TRUE;
}

static void _MI_COMMON_RGNSUB_UnionNonO(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *region, const MI_COMMON_RGNSUB_CliPrect_t *r, const MI_COMMON_RGNSUB_CliPrect_t *rEnd, int top, int bottom)
{
    _MI_COMMON_RGNSUB_SubtractNonO1(handle, region, r, rEnd, top, bottom);
}

static MI_COMMON_RGNSUB_CliPrect_t *_MI_COMMON_RGNSUB_MergeRect(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *region, const MI_COMMON_RGNSUB_CliPrect_t *r, int top, int bottom)
{
    MI_COMMON_RGNSUB_CliPrect_t *newcliprect;

    if (region->head && (region->tail->rc.top == top) && (region->tail->rc.bottom == bottom)
        && (region->tail->rc.right >= r->rc.left))
    {
        if (region->tail->rc.right < r->rc.right)
            region->tail->rc.right = r->rc.right;
    }
    else
    {
        newcliprect = _MI_COMMON_RGNSUB_NewClipRect(handle, region);
        if (newcliprect)
        {
            newcliprect->rc.top    = top;
            newcliprect->rc.bottom = bottom;
            newcliprect->rc.left   = r->rc.left;
            newcliprect->rc.right  = r->rc.right;
        }
    }
    return r->next;
}

static void _MI_COMMON_RGNSUB_UnionO(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *region, const MI_COMMON_RGNSUB_CliPrect_t *r1, const MI_COMMON_RGNSUB_CliPrect_t *r1End, const MI_COMMON_RGNSUB_CliPrect_t *r2, const MI_COMMON_RGNSUB_CliPrect_t *r2End, int top, int bottom)
{
    while (r1 && r2 && (r1 != r1End) && (r2 != r2End))
    {
        if (r1->rc.left < r2->rc.left)
        {
            r1 = _MI_COMMON_RGNSUB_MergeRect(handle, region, r1, top, bottom);
        }
        else
        {
            r2 = _MI_COMMON_RGNSUB_MergeRect(handle, region, r2, top, bottom);
        }
    }

    if (r1 && r1 != r1End)
    {
        do
        {
            r1 = _MI_COMMON_RGNSUB_MergeRect(handle, region, r1, top, bottom);
        } while (r1 && r1 != r1End);
    }
    else
    {
        while (r2 && r2 != r2End)
        {
            r2 = _MI_COMMON_RGNSUB_MergeRect(handle, region, r2, top, bottom);
        }
    }
}

BOOL MI_COMMON_RGNSUB_UnionRegion(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *dst, const MI_COMMON_RGNSUB_CliPrgn_t *src1, const MI_COMMON_RGNSUB_CliPrgn_t *src2)
{
    if ((src1 == src2) || (!(src1->head)))
    {
        if (dst != src2)
            MI_COMMON_RGNSUB_ClipRgnCopy(handle, dst, src2);
        return TRUE;
    }

    if (!(src2->head))
    {
        if (dst != src1)
            MI_COMMON_RGNSUB_ClipRgnCopy(handle, dst, src1);
        return TRUE;
    }

    if ((src1->head == src1->tail) && (src1->rcBound.left <= src2->rcBound.left) && (src1->rcBound.top <= src2->rcBound.top)
        && (src1->rcBound.right >= src2->rcBound.right) && (src1->rcBound.bottom >= src2->rcBound.bottom))
    {
        if (dst != src1)
            MI_COMMON_RGNSUB_ClipRgnCopy(handle, dst, src1);
        return TRUE;
    }

    if ((src2->head == src2->tail) && (src2->rcBound.left <= src1->rcBound.left) && (src2->rcBound.top <= src1->rcBound.top)
        && (src2->rcBound.right >= src1->rcBound.right) && (src2->rcBound.bottom >= src1->rcBound.bottom))
    {
        if (dst != src2)
            MI_COMMON_RGNSUB_ClipRgnCopy(handle, dst, src2);
        return TRUE;
    }

    _MI_COMMON_RGNSUB_RegionOp(handle, dst, src1, src2, _MI_COMMON_RGNSUB_UnionO, _MI_COMMON_RGNSUB_UnionNonO, _MI_COMMON_RGNSUB_UnionNonO);
    _MI_COMMON_RGNSUB_SetExtents(dst);
    dst->type = (dst->head) ? COMPLEXREGION : NULLREGION;

    return TRUE;
}

BOOL MI_COMMON_RGNSUB_AddClipRect(MI_COMMON_RGNSUB_Handle_t *handle, PCLIPRGN region, const MI_COMMON_RGNSUB_Rect_t *rect)
{
    MI_COMMON_RGNSUB_CliPrgn_t  myRegion;
    MI_COMMON_RGNSUB_CliPrect_t myCliprect;

    if (MI_COMMON_RGNSUB_IsRectEmpty(rect))
        return FALSE;

    myCliprect.rc   = *rect;
    myCliprect.next = NULL;
    myCliprect.prev = NULL;

    myRegion.type    = SIMPLEREGION;
    myRegion.rcBound = *rect;
    myRegion.head    = &myCliprect;
    myRegion.tail    = &myCliprect;
    myRegion.heap    = NULL;

    CamOsSmpMemoryBarrier();
    MI_COMMON_RGNSUB_UnionRegion(handle, region, region, &myRegion);

    return TRUE;
}

void MI_COMMON_RGNSUB_DbgDumpRgn(MI_COMMON_RGNSUB_CliPrgn_t *region)
{
    MI_COMMON_RGNSUB_CliPrect_t *cliprect;

    for (cliprect = region->head; cliprect; cliprect = cliprect->next)
        ;
}

int MI_COMMON_RGNSUB_InitRgn(MI_COMMON_RGNSUB_Handle_t *handle)
{
    if (CamOsMemCacheCreate(&handle->rgnsubCache, "cliprect-cache", sizeof(MI_COMMON_RGNSUB_CliPrect_t), 0) != CAM_OS_OK)
        return -1;

    return 0;
}

int MI_COMMON_RGNSUB_DeinitRgn(MI_COMMON_RGNSUB_Handle_t *handle)
{
    CamOsMemCacheDestroy(&handle->rgnsubCache);
    return 0;
}
