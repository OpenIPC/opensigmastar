#include <arm_neon.h>
#include <float.h>
#include <stdint.h>

#include "mve_extra.h"

#define MAX_LEVELS       16
#define MIN_REGION_AREA  25
#define MIN_BLOCK_SIZE   2
#define MIN_LIMIT        2
#define FINE_RADIUS      3
#define NOT_COMPUTED     DBL_MAX

struct area
{
    int left;
    int top;
    int right;
    int bottom;
};

struct offset
{
    int x;
    int y;
};

struct layer
{
    const MI_U8 *data;
    int          stride;
};

struct layers
{
    int          width;
    int          height;
    struct layer background;
    struct layer current;
};

struct cost_map
{
    double *      values;
    int           pitch;
    struct offset origin;
};

struct detector
{
    int             count;
    int             range;
    struct cost_map costs;
    struct layers   levels[MAX_LEVELS];
};

static double *cost_at(const struct cost_map *costs, const struct offset *shift)
{
    return costs->values + (shift->y - costs->origin.y) * costs->pitch + shift->x - costs->origin.x;
}

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

static int larger(int a, int b)
{
    return a > b ? a : b;
}

static int area_width(const struct area *a)
{
    return a->right - a->left;
}

static int area_height(const struct area *a)
{
    return a->bottom - a->top;
}

static int64_t area_size(const struct area *a)
{
    return (int64_t)area_width(a) * area_height(a);
}

static struct area shrink(const struct area *a, int level)
{
    struct area small = {a->left >> level, a->top >> level, a->right >> level, a->bottom >> level};

    return small;
}

static MI_U32 row_difference(const MI_U8 *a, const MI_U8 *b, int width)
{
    uint32x4_t lanes = vdupq_n_u32(0);
    uint64x2_t pairs;
    MI_U32     total;
    int        i;

    for (i = 0; i + 16 <= width; i += 16)
        lanes = vpadalq_u16(lanes, vpaddlq_u8(vabdq_u8(vld1q_u8(a + i), vld1q_u8(b + i))));
    pairs = vpaddlq_u32(lanes);
    total = (MI_U32)(vgetq_lane_u64(pairs, 0) + vgetq_lane_u64(pairs, 1));
    for (; i < width; i++)
        total += a[i] > b[i] ? a[i] - b[i] : b[i] - a[i];
    return total;
}

static double difference(const struct layers *l, const struct area *a, const struct offset *shift)
{
    const MI_U8 *current = l->current.data + a->top * l->current.stride + a->left;
    const MI_U8 *background =
        l->background.data + (a->top + shift->y) * l->background.stride + a->left + shift->x;
    uint64_t total = 0;
    int      y;

    for (y = a->top; y < a->bottom; y++)
    {
        total += row_difference(current, background, area_width(a));
        current += l->current.stride;
        background += l->background.stride;
    }
    return (double)total;
}

static struct area overlap(const struct layers *l, const struct area *region, const struct offset *shift)
{
    struct area a;

    a.left   = larger(region->left, -shift->x);
    a.top    = larger(region->top, -shift->y);
    a.right  = larger(smaller(region->right, l->width - shift->x), a.left);
    a.bottom = larger(smaller(region->bottom, l->height - shift->y), a.top);
    return a;
}

static int has_margin(const struct layers *l, const struct area *region, int x, int y)
{
    return region->left + x > 0 && region->top + y > 0 && region->right + x < l->width &&
           region->bottom + y < l->height;
}

static void compute_neighbours(const struct layers *l, const struct area *region, const struct offset *center,
                               struct cost_map *costs)
{
    double        weight = 1.0 / (double)area_size(region);
    struct offset shift;

    for (shift.y = center->y - 1; shift.y <= center->y + 1; shift.y++)
    {
        for (shift.x = center->x - 1; shift.x <= center->x + 1; shift.x++)
            *cost_at(costs, &shift) = difference(l, region, &shift) * weight;
    }
}

static int compute_cost(const struct layers *l, const struct area *region, const struct offset *shift, double *cost)
{
    struct area common = overlap(l, region, shift);

    if (area_size(&common) * 2 < area_size(region))
        return 0;
    *cost = difference(l, &common, shift) / (double)area_size(&common);
    return 1;
}

static void reset_costs(struct cost_map *costs, const struct offset *center, int radius)
{
    int i;

    costs->pitch  = 2 * radius + 1;
    costs->origin = (struct offset){center->x - radius, center->y - radius};
    for (i = 0; i < costs->pitch * costs->pitch; i++)
        costs->values[i] = NOT_COMPUTED;
}

static int find_minimum(const struct layers *l, const struct area *region, struct cost_map *costs, int radius,
                        int limit, struct offset *shift)
{
    double best = NOT_COMPUTED;
    int    step;

    reset_costs(costs, shift, radius);
    if (has_margin(l, region, 0, 0) && has_margin(l, region, shift->x, shift->y))
        compute_neighbours(l, region, shift, costs);

    for (step = 0; step < radius; step++)
    {
        struct offset center = *shift, probe;

        for (probe.y = center.y - 1; probe.y <= center.y + 1; probe.y++)
        {
            for (probe.x = center.x - 1; probe.x <= center.x + 1; probe.x++)
            {
                double *cost;

                if (probe.x > limit || probe.x < -limit || probe.y > limit || probe.y < -limit)
                    return 0;
                cost = cost_at(costs, &probe);
                if (*cost == NOT_COMPUTED && !compute_cost(l, region, &probe, cost))
                    return 0;
                if (*cost < best)
                {
                    best   = *cost;
                    *shift = probe;
                }
            }
        }
        if (shift->x == center.x && shift->y == center.y)
            return 1;
    }
    return 0;
}

static struct offset detect(struct detector *d, const struct area *region)
{
    const struct offset none  = {0, 0};
    struct offset       shift = none;
    int                 used  = 0;
    int                 level;

    for (level = 0; level < d->count; level++)
    {
        struct area small = shrink(region, level);

        if (area_size(&small) >= MIN_REGION_AREA)
            used = level + 1;
    }
    for (level = used - 1; level >= 0; level--)
    {
        struct area small  = shrink(region, level);
        int         limit  = larger((d->range >> level) + 1, MIN_LIMIT);
        int         radius = level == used - 1 ? limit : FINE_RADIUS;

        shift.x *= 2;
        shift.y *= 2;
        if (!find_minimum(&d->levels[level], &small, &d->costs, radius, limit, &shift))
            return none;
    }
    return shift;
}

static MI_U8 *add_layer(struct layer *layer, const struct layer *finer, const struct layers *size, int width,
                        MI_U8 *memory)
{
    mve_reduce_gray_2x2(finer->data, finer->stride, size->width, size->height, memory, width);
    layer->data   = memory;
    layer->stride = width;
    return memory + width * ((size->height + 1) / 2);
}

static int prepare(struct mve_handle *mve, struct detector *d, const MI_IVE_Image_t *background,
                   const MI_IVE_Image_t *current, const MI_IVE_SHIFT_DETECT_CTRL_t *ctrl)
{
    int      side   = 2 * larger(ctrl->search_range + 1, FINE_RADIUS) + 1;
    uint64_t bytes  = side * side * sizeof(double);
    int      width  = background->u16Width;
    int      height = background->u16Height;
    MI_U8 *  memory;
    int      level;

    d->range = ctrl->search_range;
    d->count = smaller(ctrl->pyramid_level, MAX_LEVELS);
    for (level = 1; level < d->count; level++)
    {
        width  = (width + 1) / 2;
        height = (height + 1) / 2;
        bytes += 2 * (uint64_t)width * height;
    }
    memory = bytes > INT32_MAX ? NULL : mve_scratch(mve, (MI_U32)bytes);
    if (!memory)
        return -1;

    d->costs.values = (double *)memory;
    memory += side * side * sizeof(double);
    d->levels[0].width             = background->u16Width;
    d->levels[0].height            = background->u16Height;
    d->levels[0].background.data   = background->apu8VirAddr[0];
    d->levels[0].background.stride = background->azu16Stride[0];
    d->levels[0].current.data      = current->apu8VirAddr[0];
    d->levels[0].current.stride    = current->azu16Stride[0];
    for (level = 1; level < d->count; level++)
    {
        const struct layers *finer = &d->levels[level - 1];
        struct layers *      l     = &d->levels[level];

        l->width  = (finer->width + 1) / 2;
        l->height = (finer->height + 1) / 2;
        memory    = add_layer(&l->background, &finer->background, finer, l->width, memory);
        memory    = add_layer(&l->current, &finer->current, finer, l->width, memory);
    }
    return 0;
}

static int same_layout(const MI_IVE_Image_t *a, const MI_IVE_Image_t *b)
{
    return mve_same_size(a, b) && a->azu16Stride[0] == b->azu16Stride[0] && a->eType == b->eType;
}

static MI_S32 check_arguments(const MI_IVE_Image_t *background, const MI_IVE_Image_t *current,
                              const MI_IVE_Image_t *dst_x, const MI_IVE_Image_t *dst_y,
                              const MI_IVE_SHIFT_DETECT_CTRL_t *ctrl)
{
    int columns = 1, rows = 1;

    if (!background || !current || !dst_x || !dst_y || !ctrl)
    {
        MVE_LOG("an image or the control structure is missing");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (!same_layout(background, current) || background->eType != E_MI_IVE_IMAGE_TYPE_U8C1 ||
        !same_layout(dst_x, dst_y))
    {
        MVE_LOG("sources must be equal U8C1 images, destinations must be equal too");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (ctrl->u16Width < MIN_BLOCK_SIZE || ctrl->u16Height < MIN_BLOCK_SIZE ||
        ctrl->u16Left + ctrl->u16Width > background->u16Width || ctrl->u16Top + ctrl->u16Height > background->u16Height)
    {
        MVE_LOG("block %u,%u %ux%u is too small or outside the image", ctrl->u16Left, ctrl->u16Top, ctrl->u16Width,
                ctrl->u16Height);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (ctrl->enMode == E_MI_IVE_SHIFT_DETECT_MODE_MULTI)
    {
        columns = background->u16Width / ctrl->u16Width;
        rows    = background->u16Height / ctrl->u16Height;
    }
    if (!ctrl->pyramid_level || !background->apu8VirAddr[0] || !current->apu8VirAddr[0] || !dst_x->apu8VirAddr[0] ||
        !dst_y->apu8VirAddr[0] || dst_x->u16Width < columns || dst_x->u16Height < rows)
    {
        MVE_LOG("no pyramid level, no memory or less than %dx%d results in the destination", columns, rows);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    return MVE_OK;
}

static void detect_block(struct detector *d, const MI_IVE_SHIFT_DETECT_CTRL_t *ctrl, int left, int top, MI_U8 *x,
                         MI_U8 *y)
{
    struct area   region = {left, top, left + ctrl->u16Width - 1, top + ctrl->u16Height - 1};
    struct offset shift  = detect(d, &region);

    *x = (MI_U8)shift.x;
    *y = (MI_U8)shift.y;
}

MI_S32 MI_MVE_Shift_Detector_Simd(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                  MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY,
                                  MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl, MI_BOOL bInstant)
{
    struct detector detector;
    MI_U8 *         x;
    MI_U8 *         y;
    MI_S32          ret;
    int             column, row;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    ret = check_arguments(pstSrc1, pstSrc2, pstDstX, pstDstY, pstCtrl);
    if (ret)
        return ret;
    if (prepare(mve, &detector, pstSrc1, pstSrc2, pstCtrl))
        return MVE_ERR_NO_MEMORY;

    x = pstDstX->apu8VirAddr[0];
    y = pstDstY->apu8VirAddr[0];
    if (pstCtrl->enMode != E_MI_IVE_SHIFT_DETECT_MODE_MULTI)
    {
        detect_block(&detector, pstCtrl, pstCtrl->u16Left, pstCtrl->u16Top, x, y);
        return MVE_OK;
    }
    for (row = 0; (row + 1) * pstCtrl->u16Height <= pstSrc1->u16Height; row++)
    {
        for (column = 0; (column + 1) * pstCtrl->u16Width <= pstSrc1->u16Width; column++)
            detect_block(&detector, pstCtrl, column * pstCtrl->u16Width, row * pstCtrl->u16Height, x + column,
                         y + column);
        x += pstDstX->azu16Stride[0];
        y += pstDstY->azu16Stride[0];
    }
    return MVE_OK;
}

MI_S32 MI_MVE_Shift_Detector(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                             MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY,
                             MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl, MI_BOOL bInstant)
{
    MI_S32 ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    mve_image_to_cpu(pstSrc1);
    mve_image_to_cpu(pstSrc2);
    ret = MI_MVE_Shift_Detector_Simd(mve, pstSrc1, pstSrc2, pstDstX, pstDstY, pstCtrl, bInstant);
    mve_mark_cpu(pstDstX);
    mve_mark_cpu(pstDstY);
    return ret;
}

