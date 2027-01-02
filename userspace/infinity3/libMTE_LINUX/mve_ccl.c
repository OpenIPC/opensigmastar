/* Connected components: labels, bounding boxes and areas of the white regions. */
#include "mve.h"

#define WHITE 255
#define ABSORBED 0xff
#define CCL_MAX_WIDTH 720
#define CCL_MAX_HEIGHT 640
#define CCL_EMPTY_START 9999

struct ccl
{
    int width;
    int height;
    int pixels;
    U32 count;
    U32 last;
    const U8 *data;
    U32 *label;
    U32 *parent;
    U32 *list;
    U8 *single;
    MVE_REGION_S *stat;
};

static U32 merge(struct ccl *ccl, U32 a, U32 b)
{
    U32 root_a = ccl->parent[a];
    U32 root_b = ccl->parent[b];
    U32 i;

    if (ccl->single[root_a])
    {
        ccl->parent[a] = root_b;
        ccl->single[root_b] = 0;
        return root_b;
    }
    if (ccl->single[root_b])
    {
        ccl->parent[b] = root_a;
        ccl->single[root_a] = 0;
        return root_a;
    }
    for (i = 0; i <= ccl->count; i++)
        if (ccl->parent[i] == root_a)
            ccl->parent[i] = ccl->parent[b];
    return ccl->parent[b];
}

static int differ(const struct ccl *ccl, U32 a, U32 b)
{
    return a && b && ccl->parent[a] != ccl->parent[b];
}

static U32 label_at(const struct ccl *ccl, int x, int y)
{
    if (x < 0 || y < 0 || x >= ccl->width || y >= ccl->height)
        return 0;
    return ccl->label[y * ccl->width + x];
}

static int is_white(const struct ccl *ccl, int x, int y)
{
    return ccl->data[y * ccl->width + x] == WHITE;
}

static void set_label(struct ccl *ccl, int x, int y, U32 label)
{
    ccl->label[y * ccl->width + x] = label;
    ccl->last = label;
}

static U32 inner_label(struct ccl *ccl, U32 above, U32 left, U32 above_left, U32 above_right)
{
    if (!above && !left && !above_left && !above_right)
        return ++ccl->count;
    if (differ(ccl, left, above_right))
        return merge(ccl, left, above_right);
    if (differ(ccl, above_right, above_left))
        return merge(ccl, above_right, above_left);
    if (above)
        return above;
    if (left)
        return left;
    return above_right ? above_right : above_left;
}

/*
 * A pixel on the edge of the image looks only at the line next to it: two neighbours on the edge
 * itself are not connected unless something joins them inside.
 */
static void label_edge_pixel(struct ccl *ccl, int x, int y, int inner_x, int inner_y, int step_x, int step_y)
{
    U32 before, middle, after, label;

    if (!is_white(ccl, x, y))
        return;
    before = label_at(ccl, inner_x - step_x, inner_y - step_y);
    middle = label_at(ccl, inner_x, inner_y);
    after = label_at(ccl, inner_x + step_x, inner_y + step_y);
    if (!before && !middle && !after)
        label = ++ccl->count;
    else if (differ(ccl, before, after))
        label = merge(ccl, before, after);
    else
        label = before ? before : middle ? middle : after;
    set_label(ccl, x, y, label);
}

/* As in SigmaStar's library a corner without neighbours joins the region that was labelled last. */
static void label_corner(struct ccl *ccl, int x, int y, U32 first, U32 second, U32 third)
{
    if (is_white(ccl, x, y))
        set_label(ccl, x, y, first ? first : second ? second : third ? third : ccl->last);
}

static void label_pixels(struct ccl *ccl)
{
    int x, y, right = ccl->width - 1, bottom = ccl->height - 1;

    for (y = 1; y < bottom; y++)
        for (x = 1; x < right; x++)
            if (is_white(ccl, x, y))
                set_label(ccl, x, y, inner_label(ccl, label_at(ccl, x, y - 1), label_at(ccl, x - 1, y), label_at(ccl, x - 1, y - 1), label_at(ccl, x + 1, y - 1)));
    for (x = 1; x < right; x++)
        label_edge_pixel(ccl, x, 0, x, 1, 1, 0);
    for (x = 1; x < right; x++)
        label_edge_pixel(ccl, x, bottom, x, bottom - 1, 1, 0);
    for (y = 1; y < bottom; y++)
        label_edge_pixel(ccl, 0, y, 1, y, 0, 1);
    for (y = 1; y < bottom; y++)
        label_edge_pixel(ccl, right, y, right - 1, y, 0, 1);

    label_corner(ccl, 0, 0, label_at(ccl, 1, 0), label_at(ccl, 0, 1), label_at(ccl, 1, 1));
    label_corner(ccl, right, 0, label_at(ccl, right - 1, 0), label_at(ccl, right - 1, 1), label_at(ccl, right, 1));
    label_corner(ccl, 0, bottom, label_at(ccl, 0, bottom - 1), label_at(ccl, 1, bottom - 1), label_at(ccl, 1, bottom));
    label_corner(ccl, right, bottom, label_at(ccl, right, bottom - 1), label_at(ccl, right - 1, bottom - 1), label_at(ccl, right - 1, bottom));
}

static void extend(MVE_REGION_S *region, const MVE_REGION_S *other)
{
    region->u32Area += other->u32Area;
    if (other->u16Left < region->u16Left)
        region->u16Left = other->u16Left;
    if (other->u16Right > region->u16Right)
        region->u16Right = other->u16Right;
    if (other->u16Top < region->u16Top)
        region->u16Top = other->u16Top;
    if (other->u16Bottom > region->u16Bottom)
        region->u16Bottom = other->u16Bottom;
}

static void measure(struct ccl *ccl)
{
    U32 *label = ccl->label;
    int x, y;

    for (y = 0; y < ccl->height; y++)
    {
        for (x = 0; x < ccl->width; x++, label++)
        {
            MVE_REGION_S pixel = {1, x, x, y, y};

            if (!*label)
                continue;
            *label = ccl->parent[*label];
            extend(&ccl->stat[*label], &pixel);
        }
    }
}

static int list_regions(struct ccl *ccl)
{
    int count = 0;
    int i;

    for (i = 1; i < ccl->pixels - 1; i++)
        if (ccl->stat[i].u32Area)
            ccl->list[count++] = i;
    return count;
}

/* Raises the limit for the area until at most MVE_MAX_REGION_NUM regions are left. */
static void absorb_small(struct ccl *ccl, int count, MVE_CCBLOB_S *result, const MVE_CCL_CTRL_S *ctrl)
{
    MVE_REGION_S *rest = &ccl->stat[ccl->pixels - 1];
    int i, left;

    result->u16CurAreaThr = ctrl->u16InitAreaThr;
    for (;;)
    {
        left = 0;
        for (i = 0; i < count; i++)
        {
            MVE_REGION_S *region = &ccl->stat[ccl->list[i]];

            if (!region->u32Area)
                continue;
            if (region->u32Area >= result->u16CurAreaThr)
            {
                left++;
                continue;
            }
            extend(rest, region);
            region->u32Area = 0;
            ccl->parent[ccl->list[i]] = ABSORBED;
        }
        if (left <= MVE_MAX_REGION_NUM || !ctrl->u16Step)
            return;
        result->u16CurAreaThr += ctrl->u16Step;
    }
}

static MI_RET report(struct ccl *ccl, int count, MVE_CCBLOB_S *result)
{
    int i;

    result->u8RegionNum = 0;
    for (i = 0; i < count; i++)
    {
        const MVE_REGION_S *region = &ccl->stat[ccl->list[i]];

        if (!region->u32Area)
            continue;
        if (result->u8RegionNum == MVE_MAX_REGION_NUM)
        {
            ALGO_ERR("CCL u8RegionNum overflow!!\n");
            return MI_MVE_RET_INVALID_PARAMETER;
        }
        result->astRegion[result->u8RegionNum++] = *region;
        ccl->parent[ccl->list[i]] = result->u8RegionNum;
    }
    return MI_RET_SUCCESS;
}

static MI_RET prepare(struct mve *mve, struct ccl *ccl)
{
    U32 pixels = ccl->pixels;
    U32 size = MVE_ALIGN4(pixels) + pixels * (3 * sizeof(U32) + sizeof(MVE_REGION_S));
    MI_RET ret = mve_work_buffer(mve, size);
    U32 i;

    if (ret)
        return mve_fail(mve, "MI_MVE_CCL", ret);
    memset(mve->work, 0, size);
    ccl->label = (U32 *)mve->work;
    ccl->parent = ccl->label + pixels;
    ccl->list = ccl->parent + pixels;
    ccl->stat = (MVE_REGION_S *)(ccl->list + pixels);
    ccl->single = (U8 *)(ccl->stat + pixels);
    for (i = 0; i < pixels; i++)
    {
        ccl->parent[i] = i;
        ccl->single[i] = 1;
        ccl->stat[i].u16Left = 0xffff;
        ccl->stat[i].u16Top = 0xffff;
    }
    return MI_RET_SUCCESS;
}

/* The width is also used as the stride, as in SigmaStar's library. */
MI_RET MI_MVE_CCL(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_CCBLOB_S *pstBlob, MVE_CCL_CTRL_S *pstCclCtrl, bool bInstant)
{
    U8 *data = pstSrcDst->pu8Addr[0];
    struct ccl ccl = {
        .width = pstSrcDst->u16Width,
        .height = pstSrcDst->u16Height,
        .pixels = pstSrcDst->u16Width * pstSrcDst->u16Height,
        .data = data,
    };
    MI_RET ret;
    int i, count;

    if (mve_enter(pMveHandle, "MI_MVE_CCL"))
        return MI_MVE_RET_INIT_ERROR;
    if (pstSrcDst->enType != MVE_IMAGE_TYPE_U8C1)
    {
        ALGO_ERR("Source format must be MVE_IMAGE_TYPE_U8C1.\n");
        return MI_MVE_RET_NOT_SUPPORT;
    }
    if (ccl.width > CCL_MAX_WIDTH || ccl.height > CCL_MAX_HEIGHT)
    {
        ALGO_ERR("Source size (%dx%d), CCL limit (%dx%d).\n", ccl.width, ccl.height, CCL_MAX_WIDTH, CCL_MAX_HEIGHT);
        return MI_MVE_RET_NOT_SUPPORT;
    }
    ret = prepare(pMveHandle, &ccl);
    if (ret)
        return ret;

    for (i = 0; i < MVE_MAX_REGION_NUM; i++)
        pstBlob->astRegion[i] = (MVE_REGION_S){.u16Left = CCL_EMPTY_START, .u16Top = CCL_EMPTY_START};
    if (ccl.pixels)
        label_pixels(&ccl);
    measure(&ccl);
    count = list_regions(&ccl);
    pstBlob->s8LabelStatus = count > MVE_MAX_REGION_NUM ? -1 : 0;
    pstBlob->u16CurAreaThr = 0;
    if (pstBlob->s8LabelStatus)
        absorb_small(&ccl, count, pstBlob, pstCclCtrl);
    ret = report(&ccl, count, pstBlob);
    if (ret)
        return ret;

    for (i = 0; i < ccl.pixels; i++)
        if (ccl.label[i])
            data[i] = ccl.parent[ccl.label[i]];
    if (pstBlob->s8LabelStatus)
        extend(&pstBlob->astRegion[MVE_MAX_REGION_NUM - 1], &ccl.stat[ccl.pixels - 1]);
    return MI_RET_SUCCESS;
}
