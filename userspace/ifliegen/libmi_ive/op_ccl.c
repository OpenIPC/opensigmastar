#include <string.h>

#include "mve_extra.h"

#define FOREGROUND      0xff
#define ABSORBED        0xff
#define EDGE_IGNORED    0xff
#define CCL_MAX_WIDTH   720
#define CCL_MAX_HEIGHT  640
#define CCL_LAST_BLOB   (MI_IVE_MAX_REGION_NUM - 1)
#define CCL_EMPTY_START 9999
#define CCL_CORNERS     4

#define CCL_KNOWN_MODE(ctrl)     ((MI_U32)(ctrl)->eCclMode < E_MI_IVE_CCL_MODE_MAX)
#define CCL_FOUR_CONNECTED(ctrl) ((ctrl)->eCclMode == E_MI_IVE_CCL_MODE_4C)

struct ccl
{
    int              width;
    int              height;
    int              pixels;
    MI_U32           count;
    MI_U32 *         label;
    MI_U32 *         parent;
    MI_U32 *         list;
    MI_U8 *          single;
    MI_IVE_Region_t *stat;
};

static MI_U32 merge(struct ccl *c, MI_U32 a, MI_U32 b)
{
    MI_U32 root_a = c->parent[a];
    MI_U32 root_b = c->parent[b];
    MI_U32 i;

    if (c->single[root_a] == 1)
    {
        c->parent[a]      = root_b;
        c->single[root_b] = 0;
        return root_b;
    }
    if (c->single[root_b] == 1)
    {
        c->parent[b]      = root_a;
        c->single[root_a] = 0;
        return root_a;
    }
    for (i = 0; i <= c->count; i++)
    {
        if (c->parent[i] == root_a)
        {
            c->parent[i] = root_b;
            root_b       = c->parent[b];
        }
    }
    return root_b;
}

static int connects(const struct ccl *c, MI_U32 a, MI_U32 b)
{
    return a && b && c->parent[a] != c->parent[b];
}

static MI_U32 choose_label(struct ccl *c, MI_U32 near1, MI_U32 near2, MI_U32 diag1, MI_U32 diag2)
{
    if (!near1 && !near2 && !diag1 && !diag2)
        return ++c->count;
    if (connects(c, near2, diag2))
        return merge(c, near2, diag2);
    if (connects(c, diag2, diag1))
        return merge(c, diag2, diag1);
    if (near1)
        return near1;
    if (near2)
        return near2;
    return diag2 ? diag2 : diag1;
}

static MI_U32 label_at(const struct ccl *c, int x, int y)
{
    if (x < 0 || y < 0 || x >= c->width || y >= c->height)
        return MVE_OK;
    return c->label[y * c->width + x];
}

static MI_U32 edge_label_at(const struct ccl *c, int x, int y)
{
    MI_U32 label = label_at(c, x, y);

    return label == EDGE_IGNORED ? 0 : label;
}

static void set_label(struct ccl *c, int x, int y, MI_U32 label)
{
    c->label[y * c->width + x] = label;
}

static void label_inside(struct ccl *c, const MI_U8 *data)
{
    int x, y, w = c->width;

    for (y = 1; y < c->height - 1; y++)
    {
        const MI_U8 * row   = data + y * w;
        MI_U32 *      label = c->label + y * w;
        const MI_U32 *above = label - w;

        for (x = 1; x < w - 1; x++)
        {
            if (row[x] == FOREGROUND)
                label[x] = choose_label(c, above[x], label[x - 1], above[x - 1], above[x + 1]);
        }
    }
}

static void label_edges(struct ccl *c, const MI_U8 *data)
{
    int x, y, w = c->width, h = c->height;

    for (x = 1; x < w - 1; x++)
    {
        if (data[x] == FOREGROUND)
            set_label(c, x, 0,
                      choose_label(c, label_at(c, x, 1), edge_label_at(c, x - 1, 0), label_at(c, x - 1, 1),
                                   label_at(c, x + 1, 1)));
    }
    for (x = 1; x < w - 1; x++)
    {
        if (data[(h - 1) * w + x] == FOREGROUND)
            set_label(c, x, h - 1,
                      choose_label(c, label_at(c, x, h - 2), edge_label_at(c, x - 1, h - 1),
                                   label_at(c, x - 1, h - 2), label_at(c, x + 1, h - 2)));
    }
    for (y = 1; y < h - 1; y++)
    {
        if (data[y * w] == FOREGROUND)
            set_label(c, 0, y,
                      choose_label(c, label_at(c, 1, y), edge_label_at(c, 0, y - 1), label_at(c, 1, y - 1),
                                   label_at(c, 1, y + 1)));
    }
    for (y = 1; y < h - 1; y++)
    {
        if (data[y * w + w - 1] == FOREGROUND)
            set_label(c, w - 1, y,
                      choose_label(c, label_at(c, w - 2, y), edge_label_at(c, w - 1, y - 1),
                                   label_at(c, w - 2, y - 1), label_at(c, w - 2, y + 1)));
    }
}

static void label_four_connected(struct ccl *c, const MI_U8 *data)
{
    int x, y;

    for (y = 0; y < c->height; y++)
    {
        for (x = 0; x < c->width; x++)
        {
            MI_U32 above, left;

            if (data[y * c->width + x] != FOREGROUND)
                continue;
            above = label_at(c, x, y - 1);
            left  = label_at(c, x - 1, y);
            set_label(c, x, y, connects(c, above, left) ? merge(c, above, left) : choose_label(c, above, left, 0, 0));
        }
    }
}

static void label_corner(struct ccl *c, const MI_U8 *data, int x, int y, MI_U32 first, MI_U32 second,
                         MI_U32 third)
{
    if (data[y * c->width + x] != FOREGROUND)
        return;
    if (!first)
        first = second;
    if (!first)
        first = third;
    set_label(c, x, y, first ? first : ++c->count);
}

static void label_corners(struct ccl *c, const MI_U8 *data)
{
    int r = c->width - 1, b = c->height - 1;

    label_corner(c, data, 0, 0, label_at(c, 1, 0), label_at(c, 0, 1), label_at(c, 1, 1));
    label_corner(c, data, r, 0, label_at(c, r - 1, 0), label_at(c, r - 1, 1), label_at(c, r, 1));
    label_corner(c, data, 0, b, label_at(c, 0, b - 1), label_at(c, 1, b - 1), label_at(c, 1, b));
    label_corner(c, data, r, b, label_at(c, r, b - 1), label_at(c, r - 1, b - 1), label_at(c, r - 1, b));
}

static void extend(MI_IVE_Region_t *blob, const MI_IVE_Region_t *other)
{
    blob->u32Area += other->u32Area;
    if (other->u16Left < blob->u16Left)
        blob->u16Left = other->u16Left;
    if (other->u16Right > blob->u16Right)
        blob->u16Right = other->u16Right;
    if (other->u16Top < blob->u16Top)
        blob->u16Top = other->u16Top;
    if (other->u16Bottom > blob->u16Bottom)
        blob->u16Bottom = other->u16Bottom;
}

static void collect_stats(struct ccl *c)
{
    MI_U32 *label = c->label;
    int     x, y;

    for (y = 0; y < c->height; y++)
    {
        for (x = 0; x < c->width; x++, label++)
        {
            MI_IVE_Region_t pixel = {1, x, x, y, y};

            if (!*label)
                continue;
            *label = c->parent[*label];
            extend(&c->stat[*label], &pixel);
        }
    }
}

static MI_U32 list_blobs(struct ccl *c)
{
    MI_U32 n = 0;
    int    i;

    for (i = 1; i < c->pixels - 1; i++)
    {
        if (c->stat[i].u32Area)
            c->list[n++] = i;
    }
    return n;
}

static void absorb_small(struct ccl *c, MI_U32 blobs, MI_IVE_CcBlob_t *result, const MI_IVE_CclCtrl_t *ctrl)
{
    MI_IVE_Region_t *rest = &c->stat[c->pixels - 1];
    MI_U32           i, left;

    result->u16CurAreaThr = ctrl->u16InitAreaThr;
    for (;;)
    {
        left = 0;
        for (i = 0; i < blobs; i++)
        {
            MI_IVE_Region_t *blob = &c->stat[c->list[i]];

            if (!blob->u32Area)
                continue;
            if (blob->u32Area < result->u16CurAreaThr)
            {
                extend(rest, blob);
                blob->u32Area         = 0;
                c->parent[c->list[i]] = ABSORBED;
            }
            else
            {
                left++;
            }
        }
        if (left <= MI_IVE_MAX_REGION_NUM || !ctrl->u16Step)
            return;
        result->u16CurAreaThr += ctrl->u16Step;
    }
}

static MI_S32 report_blobs(struct ccl *c, MI_U32 blobs, MI_IVE_CcBlob_t *result)
{
    MI_U32 i;

    result->u8RegionNum = 0;
    for (i = 0; i < blobs; i++)
    {
        const MI_IVE_Region_t *blob = &c->stat[c->list[i]];

        if (!blob->u32Area)
            continue;
        if (result->u8RegionNum == MI_IVE_MAX_REGION_NUM)
        {
            MVE_LOG("more than %d regions are left", MI_IVE_MAX_REGION_NUM);
            return MVE_ERR_ILLEGAL_PARAM;
        }
        result->astRegion[result->u8RegionNum++] = *blob;
        c->parent[c->list[i]]                    = result->u8RegionNum;
    }
    return MVE_OK;
}

static MI_S32 prepare(struct mve_handle *mve, struct ccl *c, int width, int height)
{
    MI_U32 n    = width * height + CCL_CORNERS;
    MI_U32 size = n * (3 * sizeof(MI_U32) + sizeof(MI_IVE_Region_t) + 1);
    void * work = mve_scratch(mve, size);
    MI_U32 i;

    if (!work)
        return MVE_ERR_NO_MEMORY;
    memset(work, 0, size);

    c->width  = width;
    c->height = height;
    c->pixels = width * height;
    c->count  = 0;
    c->label  = work;
    c->parent = c->label + n;
    c->list   = c->parent + n;
    c->stat   = (MI_IVE_Region_t *)(c->list + n);
    c->single = (MI_U8 *)(c->stat + n);
    for (i = 0; i < n; i++)
    {
        c->parent[i]       = i;
        c->single[i]       = 1;
        c->stat[i].u16Left = 0xffff;
        c->stat[i].u16Top  = 0xffff;
    }
    return MVE_OK;
}

static MI_S32 label_components(struct mve_handle *mve, const MI_IVE_Image_t *img, MI_IVE_CcBlob_t *result,
                            const MI_IVE_CclCtrl_t *ctrl)
{
    MI_U8 *    data;
    struct ccl c;
    MI_U32     blobs;
    MI_S32     ret;
    int        i;

    if (!img || !result || !ctrl)
        return MVE_ERR_NOT_ALLOCATED;
    if (img->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_NOT_SUPPORTED;
    if (!CCL_KNOWN_MODE(ctrl))
        return MVE_ERR_ILLEGAL_PARAM;
    if (img->u16Width > CCL_MAX_WIDTH || img->u16Height > CCL_MAX_HEIGHT)
    {
        MVE_LOG("%dx%d image is larger than the %dx%d limit", img->u16Width, img->u16Height, CCL_MAX_WIDTH,
                CCL_MAX_HEIGHT);
        return MVE_ERR_NOT_SUPPORTED;
    }
    if (mve_lacks_data(img, 1))
        return MVE_ERR_NOT_ALLOCATED;
    ret = prepare(mve, &c, img->u16Width, img->u16Height);
    if (ret)
        return ret;

    for (i = 0; i < MI_IVE_MAX_REGION_NUM; i++)
        result->astRegion[i] = (MI_IVE_Region_t){.u16Left = CCL_EMPTY_START, .u16Top = CCL_EMPTY_START};

    data = img->apu8VirAddr[0];
    if (CCL_FOUR_CONNECTED(ctrl))
    {
        label_four_connected(&c, data);
    }
    else if (c.pixels)
    {
        label_inside(&c, data);
        label_edges(&c, data);
        label_corners(&c, data);
    }
    collect_stats(&c);
    blobs = list_blobs(&c);

    result->s8LabelStatus = blobs > MI_IVE_MAX_REGION_NUM ? -1 : 0;
    result->u16CurAreaThr = 0;
    if (result->s8LabelStatus)
        absorb_small(&c, blobs, result, ctrl);
    ret = report_blobs(&c, blobs, result);
    if (ret)
        return ret;

    for (i = 0; i < c.pixels; i++)
    {
        if (c.label[i])
            data[i] = c.parent[c.label[i]];
    }
    if (result->s8LabelStatus)
        extend(&result->astRegion[CCL_LAST_BLOB], &c.stat[c.pixels - 1]);
    return MVE_OK;
}

MI_S32 MI_MVE_CCL_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_CcBlob_t *pstBlob,
                        MI_IVE_CclCtrl_t *pstCclCtrl, MI_BOOL bInstant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    return label_components(mve, pstSrcDst, pstBlob, pstCclCtrl);
}

MI_S32 MI_MVE_CCL(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_CcBlob_t *pstBlob,
                  MI_IVE_CclCtrl_t *pstCclCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t *  images[] = {pstSrcDst};
    struct mve_packed packed;
    MI_S32            ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    ret = mve_pack(&packed, images, 1);
    if (ret)
        return ret;
    ret = MI_MVE_CCL_PureC(mve, images[0], pstBlob, pstCclCtrl, bInstant);
    mve_unpack(&packed, 0);
    return ret;
}
