#include "cam_os_wrapper.h"
#include "common/mi_common_rgnsub.h"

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

#define REGION_NOT_EMPTY(region) region->head

#define _INTERNAL_ADDCLIPRECT(handle, rgn, newrect) \
    do                                              \
    {                                               \
        newrect->next = NULL;                       \
        newrect->prev = rgn->tail;                  \
        if (rgn->tail)                              \
            rgn->tail->next = newrect;              \
        rgn->tail = newrect;                        \
        if (rgn->head == NULL)                      \
            rgn->head = newrect;                    \
    } while (0)

#define MERGERECT(r)                                                                         \
    if (REGION_NOT_EMPTY(region) && (region->tail->rc.top == top)                            \
        && (region->tail->rc.bottom == bottom) && (region->tail->rc.right >= (r)->rc.left)) \
    {                                                                                        \
        if (region->tail->rc.right < (r)->rc.right)                                          \
            region->tail->rc.right = (r)->rc.right;                                          \
    }                                                                                        \
    else                                                                                     \
    {                                                                                        \
        newcliprect = ClipRectAlloc(handle, region->heap);                                   \
        _INTERNAL_ADDCLIPRECT(handle, region, newcliprect);                                  \
        newcliprect->rc.top    = top;                                                        \
        newcliprect->rc.bottom = bottom;                                                     \
        newcliprect->rc.left   = (r)->rc.left;                                               \
        newcliprect->rc.right  = (r)->rc.right;                                              \
    }                                                                                        \
    (r) = (r)->next

typedef void (*voidProcp1)(MI_COMMON_RgnsubHandle_t *, CLIPRGN *, const CLIPRECT *, const CLIPRECT *, const CLIPRECT *, const CLIPRECT *, int, int);

typedef void (*voidProcp2)(MI_COMMON_RgnsubHandle_t *, CLIPRGN *, const CLIPRECT *, const CLIPRECT *, int, int);

inline void *ClipRectAlloc(MI_COMMON_RgnsubHandle_t *handle, PBLOCKHEAP heap)
{
    return CamOsMemCacheAlloc(&handle->rgnsubCache);
}

inline void FreeClipRect(MI_COMMON_RgnsubHandle_t *handle, PBLOCKHEAP heap, void *data)
{
    CamOsMemCacheFree(&handle->rgnsubCache, data);
}

static inline void SetRectEmpty(RECT *prc)
{
    prc->left = prc->top = prc->right = prc->bottom = 0;
}

BOOL mi_common_RgnsubIsEmptyClipRgn(const CLIPRGN *pRgn)
{
    if (pRgn->head == NULL)
        return TRUE;

    return FALSE;
}

BOOL IsRectEmpty(const RECT *prc)
{
    if (prc->left == prc->right)
        return TRUE;
    if (prc->top == prc->bottom)
        return TRUE;
    return FALSE;
}

void mi_common_RgnsubEmptyClipRgn(MI_COMMON_RgnsubHandle_t *handle, PCLIPRGN pRgn)
{
    PCLIPRECT pCRect, pTemp;

    CamOsSmpMemoryBarrier();
    pCRect = pRgn->head;
    while (pCRect)
    {
        pTemp = pCRect->next;
        FreeClipRect(handle, pRgn->heap, pCRect);
        pCRect = pTemp;
    }

    pRgn->type = NULLREGION;
    SetRectEmpty(&pRgn->rcBound);
    pRgn->head = NULL;
    pRgn->tail = NULL;
}

void mi_common_RgnsubInitClipRgn(PCLIPRGN pRgn, PBLOCKHEAP heap)
{
    pRgn->type = NULLREGION;
    SetRectEmpty(&pRgn->rcBound);
    pRgn->head = NULL;
    pRgn->tail = NULL;
    pRgn->heap = heap;
}

BOOL SetClipRgn(MI_COMMON_RgnsubHandle_t *handle, PCLIPRGN pRgn, const RECT *pRect)
{
    PCLIPRECT pClipRect;

    if (IsRectEmpty(pRect))
        return FALSE;

    mi_common_RgnsubEmptyClipRgn(handle, pRgn);

    pClipRect = ClipRectAlloc(handle, pRgn->heap);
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

static inline void REGION_SetExtents(CLIPRGN *region)
{
    PCLIPRECT cliprect;
    RECT *    pExtents;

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
            CamOsPrintf(" %s %d %d %d %d\n", __FUNCTION__, pExtents->left, pExtents->top, pExtents->right,
                        pExtents->bottom);
            return;
        }
        cliprect = cliprect->next;
    }
}

inline BOOL ClipRgnCopy(MI_COMMON_RgnsubHandle_t *handle, PCLIPRGN pDstRgn, const CLIPRGN *pSrcRgn)
{
    PCLIPRECT pcr;
    PCLIPRECT pnewcr, prev;

    if (pDstRgn == pSrcRgn)
        return FALSE;

    mi_common_RgnsubEmptyClipRgn(handle, pDstRgn);
    if (!(pcr = pSrcRgn->head))
        return TRUE;

    pnewcr        = ClipRectAlloc(handle, pDstRgn->heap);
    pDstRgn->head = pnewcr;
    pnewcr->rc    = pcr->rc;

    prev = NULL;
    while (pcr->next)
    {
        pnewcr->next = ClipRectAlloc(handle, pDstRgn->heap);
        pnewcr->prev = prev;

        prev   = pnewcr;
        pcr    = pcr->next;
        pnewcr = pnewcr->next;

        pnewcr->rc = pcr->rc;
    }

    pnewcr->prev  = prev;
    pnewcr->next  = NULL;
    pDstRgn->tail = pnewcr;

    pDstRgn->type    = pSrcRgn->type;
    pDstRgn->rcBound = pSrcRgn->rcBound;

    return TRUE;
}

static CLIPRECT *REGION_Coalesce(MI_COMMON_RgnsubHandle_t *handle, CLIPRGN *region, CLIPRECT *prevStart, CLIPRECT *curStart)
{
    CLIPRECT *newStart;
    CLIPRECT *pPrevRect;
    CLIPRECT *pCurRect;
    CLIPRECT *temp;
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
                if (pCurRect == NULL)
                    return NULL;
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
                FreeClipRect(handle, region->heap, temp);
                curNumRects--;
            } while (curNumRects != 0);
        }
    }

    return newStart;
}

static void REGION_RegionOp(MI_COMMON_RgnsubHandle_t *handle, CLIPRGN *newReg, const CLIPRGN *reg1, const CLIPRGN *reg2, voidProcp1 overlapFunc, voidProcp2 nonOverlap1Func, voidProcp2 nonOverlap2Func)
{
    CLIPRGN         my_dst;
    CLIPRGN *       pdst;
    const CLIPRECT *r1;
    const CLIPRECT *r2;
    const CLIPRECT *r1BandEnd;
    const CLIPRECT *r2BandEnd;
    int             ybot;
    int             ytop;
    CLIPRECT *      prevBand;
    CLIPRECT *      curBand;
    int             top;
    int             bot;

    r1 = reg1->head;
    r2 = reg2->head;

    if ((newReg == reg1) || (newReg == reg2))
    {
        mi_common_RgnsubInitClipRgn(&my_dst, newReg->heap);
        pdst = &my_dst;
    }
    else
    {
        mi_common_RgnsubEmptyClipRgn(handle, newReg);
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
        else if (r1->rc.top > r2->rc.top)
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
            prevBand = REGION_Coalesce(handle, pdst, prevBand, curBand ? curBand->next : NULL);

        ybot    = MIN(r1->rc.bottom, r2->rc.bottom);
        if (ybot > ytop)
        {
            curBand = pdst->tail;
            (*overlapFunc)(handle, pdst, r1, r1BandEnd, r2, r2BandEnd, ytop, ybot);

            if (pdst->tail != curBand)
                prevBand = REGION_Coalesce(handle, pdst, prevBand, curBand ? curBand->next : NULL);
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
        REGION_Coalesce(handle, pdst, prevBand, curBand ? curBand->next : NULL);

    if (pdst != newReg)
    {
        mi_common_RgnsubEmptyClipRgn(handle, newReg);
        *newReg = my_dst;
    }
}

static void REGION_SubtractNonO1(MI_COMMON_RgnsubHandle_t *handle, CLIPRGN *region, const CLIPRECT *r, const CLIPRECT *rEnd, int top, int bottom)
{
    CLIPRECT *newcliprect;

    while (r && r != rEnd)
    {
        newcliprect = ClipRectAlloc(handle, region->heap);
        _INTERNAL_ADDCLIPRECT(handle, region, newcliprect);
        newcliprect->rc.left   = r->rc.left;
        newcliprect->rc.top    = top;
        newcliprect->rc.right  = r->rc.right;
        newcliprect->rc.bottom = bottom;

        r = r->next;
    }
}

static void REGION_SubtractO(MI_COMMON_RgnsubHandle_t *handle, CLIPRGN *region, const CLIPRECT *r1, const CLIPRECT *r1End, const CLIPRECT *r2, const CLIPRECT *r2End, int top, int bottom)
{
    CLIPRECT *newcliprect;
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
            left = r2->rc.right;
            if (left >= r1->rc.right)
            {
                r1 = r1->next;
                if (r1 != r1End)
                    left = r1->rc.left;
            }
            else
            {
                r2 = r2->next;
            }
        }
        else if (r2->rc.left < r1->rc.right)
        {
            newcliprect = ClipRectAlloc(handle, region->heap);
            _INTERNAL_ADDCLIPRECT(handle, region, newcliprect);
            newcliprect->rc.left   = left;
            newcliprect->rc.top    = top;
            newcliprect->rc.right  = r2->rc.left;
            newcliprect->rc.bottom = bottom;

            left = r2->rc.right;
            if (left >= r1->rc.right)
            {
                r1 = r1->next;
                if (r1 != r1End)
                    left = r1->rc.left;
            }
            else
            {
                r2 = r2->next;
            }
        }
        else
        {
            if (r1->rc.right > left)
            {
                newcliprect = ClipRectAlloc(handle, region->heap);
                _INTERNAL_ADDCLIPRECT(handle, region, newcliprect);
                newcliprect->rc.left   = left;
                newcliprect->rc.top    = top;
                newcliprect->rc.right  = r1->rc.right;
                newcliprect->rc.bottom = bottom;
            }
            r1 = r1->next;
            if (r1 != r1End)
                left = r1->rc.left;
        }
    }

    while (r1 && r1 != r1End)
    {
        newcliprect = ClipRectAlloc(handle, region->heap);
        _INTERNAL_ADDCLIPRECT(handle, region, newcliprect);
        newcliprect->rc.left   = left;
        newcliprect->rc.top    = top;
        newcliprect->rc.right  = r1->rc.right;
        newcliprect->rc.bottom = bottom;

        r1 = r1->next;
        if (r1 != r1End)
            left = r1->rc.left;
    }
}

BOOL mi_common_RgnsubSubtractRgn(MI_COMMON_RgnsubHandle_t *handle, CLIPRGN *rgnD, const CLIPRGN *rgnM, const CLIPRGN *rgnS)
{
    if (!(rgnM->head) || !(rgnS->head) || !EXTENTCHECK(&rgnM->rcBound, &rgnS->rcBound))
    {
        ClipRgnCopy(handle, rgnD, rgnM);
        return TRUE;
    }

    CamOsSmpMemoryBarrier();
    REGION_RegionOp(handle, rgnD, rgnM, rgnS, REGION_SubtractO, REGION_SubtractNonO1, NULL);
    REGION_SetExtents(rgnD);
    rgnD->type = (rgnD->head) ? COMPLEXREGION : NULLREGION;

    return TRUE;
}

static void REGION_UnionNonO(MI_COMMON_RgnsubHandle_t *handle, CLIPRGN *region, const CLIPRECT *r, const CLIPRECT *rEnd, int top, int bottom)
{
    CLIPRECT *newcliprect;

    while (r && r != rEnd)
    {
        newcliprect = ClipRectAlloc(handle, region->heap);
        _INTERNAL_ADDCLIPRECT(handle, region, newcliprect);
        newcliprect->rc.left   = r->rc.left;
        newcliprect->rc.top    = top;
        newcliprect->rc.right  = r->rc.right;
        newcliprect->rc.bottom = bottom;

        r = r->next;
    }
}

static void REGION_UnionO(MI_COMMON_RgnsubHandle_t *handle, CLIPRGN *region, const CLIPRECT *r1, const CLIPRECT *r1End, const CLIPRECT *r2, const CLIPRECT *r2End, int top, int bottom)
{
    CLIPRECT *newcliprect;

    while (r1 && r2 && (r1 != r1End) && (r2 != r2End))
    {
        if (r1->rc.left < r2->rc.left)
        {
            MERGERECT(r1);
        }
        else
        {
            MERGERECT(r2);
        }
    }

    if (r1 && r1 != r1End)
    {
        do
        {
            MERGERECT(r1);
        } while (r1 && r1 != r1End);
    }
    else
    {
        while (r2 && r2 != r2End)
        {
            MERGERECT(r2);
        }
    }
}

BOOL UnionRegion(MI_COMMON_RgnsubHandle_t *handle, CLIPRGN *dst, const CLIPRGN *src1, const CLIPRGN *src2)
{
    if ((src1 == src2) || (!(src1->head)))
    {
        if (dst != src2)
            ClipRgnCopy(handle, dst, src2);
        return TRUE;
    }

    if (!(src2->head))
    {
        if (dst != src1)
            ClipRgnCopy(handle, dst, src1);
        return TRUE;
    }

    if ((src1->head == src1->tail) && (src1->rcBound.left <= src2->rcBound.left) && (src1->rcBound.top <= src2->rcBound.top)
        && (src1->rcBound.right >= src2->rcBound.right) && (src1->rcBound.bottom >= src2->rcBound.bottom))
    {
        if (dst != src1)
            ClipRgnCopy(handle, dst, src1);
        return TRUE;
    }

    if ((src2->head == src2->tail) && (src2->rcBound.left <= src1->rcBound.left) && (src2->rcBound.top <= src1->rcBound.top)
        && (src2->rcBound.right >= src1->rcBound.right) && (src2->rcBound.bottom >= src1->rcBound.bottom))
    {
        if (dst != src2)
            ClipRgnCopy(handle, dst, src2);
        return TRUE;
    }

    REGION_RegionOp(handle, dst, src1, src2, REGION_UnionO, REGION_UnionNonO, REGION_UnionNonO);
    REGION_SetExtents(dst);
    dst->type = (dst->head) ? COMPLEXREGION : NULLREGION;

    return TRUE;
}

BOOL mi_common_RgnsubAddClipRect(MI_COMMON_RgnsubHandle_t *handle, PCLIPRGN region, const RECT *rect)
{
    CLIPRGN  my_region;
    CLIPRECT my_cliprect;

    if (IsRectEmpty(rect))
        return FALSE;

    my_cliprect.rc   = *rect;
    my_cliprect.next = NULL;
    my_cliprect.prev = NULL;

    my_region.type    = SIMPLEREGION;
    my_region.rcBound = *rect;
    my_region.head    = &my_cliprect;
    my_region.tail    = &my_cliprect;
    my_region.heap    = NULL;

    CamOsSmpMemoryBarrier();
    UnionRegion(handle, region, region, &my_region);

    return TRUE;
}

void mi_common_RgnsubDbgDumpRgn(CLIPRGN *region)
{
    CLIPRECT *cliprect;

    cliprect = region->head;
    while (cliprect)
        cliprect = cliprect->next;
}

int mi_common_RgnsubInitRgn(MI_COMMON_RgnsubHandle_t *handle)
{
    if (CamOsMemCacheCreate(&handle->rgnsubCache, "cliprect-cache", sizeof(CLIPRECT), 0) != CAM_OS_OK)
        return -1;

    return 0;
}

int mi_common_RgnsubDeinitRgn(MI_COMMON_RgnsubHandle_t *handle)
{
    CamOsMemCacheDestroy(&handle->rgnsubCache);
    return 0;
}
