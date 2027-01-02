#include <stdlib.h>
#include <string.h>

#include "ive.h"
#include "md_log.h"

#define FOREGROUND      0xff
#define ABSORBED        0xff
#define EDGE_IGNORED    0xff
#define CCL_MAX_WIDTH   720
#define CCL_MAX_HEIGHT  640
#define CCL_LAST_BLOB   (IVE_CCL_BLOBS - 1)
#define CCL_EMPTY_START 9999
#define CCL_CORNERS     4

struct ccl
{
    int                  width;
    int                  height;
    int                  pixels;
    uint32_t             count;
    uint32_t *           label;
    uint32_t *           parent;
    uint32_t *           list;
    uint8_t *            single;
    struct ive_ccl_blob *stat;
};

static uint32_t merge(struct ccl *c, uint32_t a, uint32_t b)
{
    uint32_t root_a = c->parent[a];
    uint32_t root_b = c->parent[b];
    uint32_t i;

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

static int connects(const struct ccl *c, uint32_t a, uint32_t b)
{
    return a && b && c->parent[a] != c->parent[b];
}

static uint32_t choose_label(struct ccl *c, uint32_t near1, uint32_t near2, uint32_t diag1, uint32_t diag2)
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

static uint32_t label_at(const struct ccl *c, int x, int y)
{
    if (x < 0 || y < 0 || x >= c->width || y >= c->height)
        return 0;
    return c->label[y * c->width + x];
}

static uint32_t edge_label_at(const struct ccl *c, int x, int y)
{
    uint32_t label = label_at(c, x, y);

    return label == EDGE_IGNORED ? 0 : label;
}

static void set_label(struct ccl *c, int x, int y, uint32_t label)
{
    c->label[y * c->width + x] = label;
}

static void label_inside(struct ccl *c, const uint8_t *data)
{
    int x, y, w = c->width;

    for (y = 1; y < c->height - 1; y++)
    {
        const uint8_t * row   = data + y * w;
        uint32_t *      label = c->label + y * w;
        const uint32_t *above = label - w;

        for (x = 1; x < w - 1; x++)
        {
            if (row[x] == FOREGROUND)
                label[x] = choose_label(c, above[x], label[x - 1], above[x - 1], above[x + 1]);
        }
    }
}

static void label_edges(struct ccl *c, const uint8_t *data)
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

static void label_corner(struct ccl *c, const uint8_t *data, int x, int y, uint32_t first, uint32_t second,
                         uint32_t third)
{
    if (data[y * c->width + x] != FOREGROUND)
        return;
    if (!first)
        first = second;
    if (!first)
        first = third;
    set_label(c, x, y, first ? first : ++c->count);
}

static void label_corners(struct ccl *c, const uint8_t *data)
{
    int r = c->width - 1, b = c->height - 1;

    label_corner(c, data, 0, 0, label_at(c, 1, 0), label_at(c, 0, 1), label_at(c, 1, 1));
    label_corner(c, data, r, 0, label_at(c, r - 1, 0), label_at(c, r - 1, 1), label_at(c, r, 1));
    label_corner(c, data, 0, b, label_at(c, 0, b - 1), label_at(c, 1, b - 1), label_at(c, 1, b));
    label_corner(c, data, r, b, label_at(c, r, b - 1), label_at(c, r - 1, b - 1), label_at(c, r - 1, b));
}

static void extend(struct ive_ccl_blob *blob, const struct ive_ccl_blob *other)
{
    blob->area += other->area;
    if (other->left < blob->left)
        blob->left = other->left;
    if (other->right > blob->right)
        blob->right = other->right;
    if (other->top < blob->top)
        blob->top = other->top;
    if (other->bottom > blob->bottom)
        blob->bottom = other->bottom;
}

static void collect_stats(struct ccl *c)
{
    uint32_t *label = c->label;
    int       x, y;

    for (y = 0; y < c->height; y++)
    {
        for (x = 0; x < c->width; x++, label++)
        {
            struct ive_ccl_blob pixel = {1, x, x, y, y};

            if (!*label)
                continue;
            *label = c->parent[*label];
            extend(&c->stat[*label], &pixel);
        }
    }
}

static uint32_t list_blobs(struct ccl *c)
{
    uint32_t n = 0;
    int      i;

    for (i = 1; i < c->pixels - 1; i++)
    {
        if (c->stat[i].area)
            c->list[n++] = i;
    }
    return n;
}

static void absorb_small(struct ccl *c, uint32_t blobs, struct ive_ccl_result *result, const struct ive_ccl_ctrl *ctrl)
{
    struct ive_ccl_blob *rest = &c->stat[c->pixels - 1];
    uint32_t             i, left;

    result->area_thresh = ctrl->init_area;
    for (;;)
    {
        left = 0;
        for (i = 0; i < blobs; i++)
        {
            struct ive_ccl_blob *blob = &c->stat[c->list[i]];

            if (!blob->area)
                continue;
            if (blob->area < result->area_thresh)
            {
                extend(rest, blob);
                blob->area            = 0;
                c->parent[c->list[i]] = ABSORBED;
            }
            else
            {
                left++;
            }
        }
        if (left <= IVE_CCL_BLOBS || !ctrl->area_step)
            return;
        result->area_thresh += ctrl->area_step;
    }
}

static int report_blobs(struct ccl *c, uint32_t blobs, struct ive_ccl_result *result)
{
    uint32_t i;

    result->count = 0;
    for (i = 0; i < blobs; i++)
    {
        const struct ive_ccl_blob *blob = &c->stat[c->list[i]];

        if (!blob->area)
            continue;
        if (result->count == IVE_CCL_BLOBS)
        {
            ALGO_ERR("CCL u8RegionNum overflow!!");
            return IVE_ERR_ILLEGAL_PARAMETER;
        }
        result->blob[result->count++] = *blob;
        c->parent[c->list[i]]         = result->count;
    }
    return 0;
}

static int prepare(struct ive_handle *ive, struct ccl *c, int width, int height)
{
    uint32_t n    = width * height + CCL_CORNERS;
    uint32_t size = n * (3 * sizeof(uint32_t) + sizeof(struct ive_ccl_blob) + 1);
    uint32_t i;

    if (ive->work_size < size)
    {
        free(ive->work);
        ive->work      = malloc(size);
        ive->work_size = ive->work ? size : 0;
        if (!ive->work)
            return IVE_ERR_MEMORY;
    }
    memset(ive->work, 0, size);

    c->width  = width;
    c->height = height;
    c->pixels = width * height;
    c->count  = 0;
    c->label  = ive->work;
    c->parent = c->label + n;
    c->list   = c->parent + n;
    c->stat   = (struct ive_ccl_blob *)(c->list + n);
    c->single = (uint8_t *)(c->stat + n);
    for (i = 0; i < n; i++)
    {
        c->parent[i]    = i;
        c->single[i]    = 1;
        c->stat[i].left = 0xffff;
        c->stat[i].top  = 0xffff;
    }
    return 0;
}

static int label_components(struct ive_handle *ive, const struct ive_image *img, struct ive_ccl_result *result,
                            const struct ive_ccl_ctrl *ctrl)
{
    uint8_t *  data = img->virt[0];
    struct ccl c;
    uint32_t   blobs;
    int        i, ret;

    if (img->width > CCL_MAX_WIDTH || img->height > CCL_MAX_HEIGHT)
    {
        ALGO_ERR("Source size (%dx%d), CCL limit (%dx%d).", img->width, img->height, CCL_MAX_WIDTH, CCL_MAX_HEIGHT);
        return IVE_ERR_UNSUPPORTED;
    }
    ret = prepare(ive, &c, img->width, img->height);
    if (ret)
        return ret;

    for (i = 0; i < IVE_CCL_BLOBS; i++)
        result->blob[i] = (struct ive_ccl_blob){.left = CCL_EMPTY_START, .top = CCL_EMPTY_START};

    if (c.pixels)
    {
        label_inside(&c, data);
        label_edges(&c, data);
        label_corners(&c, data);
    }
    collect_stats(&c);
    blobs = list_blobs(&c);

    result->overflow    = blobs > IVE_CCL_BLOBS ? -1 : 0;
    result->area_thresh = 0;
    if (result->overflow)
        absorb_small(&c, blobs, result, ctrl);
    ret = report_blobs(&c, blobs, result);
    if (ret)
        return ret;

    for (i = 0; i < c.pixels; i++)
    {
        if (c.label[i])
            data[i] = c.parent[c.label[i]];
    }
    if (result->overflow)
        extend(&result->blob[CCL_LAST_BLOB], &c.stat[c.pixels - 1]);
    return 0;
}

int ive_ccl(struct ive_handle *ive, struct ive_image *img, struct ive_ccl_result *result,
            const struct ive_ccl_ctrl *ctrl)
{
    int ret;

    ive_sync_image(img, IVE_OWNER_CPU);
    ret        = label_components(ive, img, result, ctrl);
    img->owner = IVE_OWNER_CPU;
    return ret;
}
