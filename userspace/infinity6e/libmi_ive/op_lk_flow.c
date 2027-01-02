#include <arm_neon.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "mve_extra.h"

#define MAX_CORNERS    200
#define MAX_ITERATIONS 20

#define PYRAMID_LEVELS 2
#define SUBSAMPLING    4
#define FEATURE_BORDER 24

#define WINDOW      7
#define WINDOW_HALF (WINDOW / 2)
#define WINDOW_AREA (WINDOW * WINDOW)

#define EDGE_MARGIN     1.001f
#define MIN_DETERMINANT 0.01f
#define MAX_RESIDUE     10.0f

#define MAX_TAPS       71
#define TAP_THRESHOLD  0.01f
#define SMOOTH_SIGMA   (0.1f * WINDOW)
#define PYRAMID_SIGMA  (0.9f * SUBSAMPLING)
#define GRADIENT_SIGMA 1.0f

#define MAX_DISTANCE    255
#define MIN_EIGENVALUE  1

#define STATUS_TRACKED 0
#define STATUS_LOST    (-1)

struct kernel
{
    int   count;
    float taps[MAX_TAPS];
};

struct kernel_pair
{
    struct kernel gauss;
    struct kernel derivative;
};

struct plane
{
    int    width;
    int    height;
    float *data;
};

struct pyramid
{
    struct plane image[PYRAMID_LEVELS];
    struct plane dx[PYRAMID_LEVELS];
    struct plane dy[PYRAMID_LEVELS];
};

struct tracker
{
    struct pyramid     previous;
    struct pyramid     current;
    struct plane       smoothed;
    struct plane       rows;
    struct kernel_pair smooth;
    struct kernel_pair reduce;
    struct kernel_pair gradient;
    int                iterations;
    float              epsilon;
};

struct point
{
    float x;
    float y;
};

static float add_lanes(float32x4_t v)
{
    float32x2_t half = vadd_f32(vget_low_f32(v), vget_high_f32(v));

    return vget_lane_f32(vpadd_f32(half, half), 0);
}

static float sum_products(const float *a, const float *b, int count)
{
    float32x4_t lanes = vdupq_n_f32(0.0f);
    float       total;
    int         i;

    for (i = 0; i + 4 <= count; i += 4)
        lanes = vmlaq_f32(lanes, vld1q_f32(a + i), vld1q_f32(b + i));
    total = add_lanes(lanes);
    for (; i < count; i++)
        total += a[i] * b[i];
    return total;
}

static void trim_kernel(struct kernel *k, float peak)
{
    int skip = 0;
    int i;

    while (fabsf(k->taps[skip] / peak) < TAP_THRESHOLD)
        skip++;
    k->count = MAX_TAPS - 2 * skip;
    for (i = 0; i < k->count; i++)
        k->taps[i] = k->taps[i + skip];
}

static void scale_kernel(struct kernel *k, float scale)
{
    int i;

    for (i = 0; i < k->count; i++)
        k->taps[i] *= scale;
}

static void build_kernels(struct kernel_pair *pair, float sigma)
{
    float ones[MAX_TAPS];
    float positions[MAX_TAPS];
    float slope = 0.5f / (sigma * sigma);
    int   i;

    for (i = 0; i < MAX_TAPS; i++)
    {
        int   distance = i - MAX_TAPS / 2;
        float value    = (float)exp((float)(-distance * distance) * slope);

        pair->gauss.taps[i]      = value;
        pair->derivative.taps[i] = (float)distance * value;
    }
    trim_kernel(&pair->gauss, 1.0f);
    trim_kernel(&pair->derivative, (float)(sigma * exp(-0.5)));

    for (i = 0; i < MAX_TAPS; i++)
        ones[i] = 1.0f;
    scale_kernel(&pair->gauss, 1.0f / sum_products(pair->gauss.taps, ones, pair->gauss.count));
    for (i = 0; i < pair->derivative.count; i++)
        positions[i] = (float)(i - pair->derivative.count / 2);
    scale_kernel(&pair->derivative,
                 1.0f / sum_products(pair->derivative.taps, positions, pair->derivative.count));
}

static inline float32x4_t weigh_four(const float *src, int step, const struct kernel *k)
{
    float32x4_t lane[4] = {vdupq_n_f32(0.0f), vdupq_n_f32(0.0f), vdupq_n_f32(0.0f), vdupq_n_f32(0.0f)};
    float32x4_t total;
    int         i, j;

    for (i = 0; i + 4 <= k->count; i += 4)
    {
        for (j = 0; j < 4; j++)
            lane[j] = vmlaq_n_f32(lane[j], vld1q_f32(src + (i + j) * step), k->taps[i + j]);
    }
    total = vaddq_f32(vaddq_f32(lane[0], lane[2]), vaddq_f32(lane[1], lane[3]));
    for (; i < k->count; i++)
        total = vmlaq_n_f32(total, vld1q_f32(src + i * step), k->taps[i]);
    return total;
}

static inline float weigh_one(const float *src, int step, const struct kernel *k)
{
    float lane[4] = {0};
    float total;
    int   i, j;

    for (i = 0; i + 4 <= k->count; i += 4)
    {
        for (j = 0; j < 4; j++)
            lane[j] += src[(i + j) * step] * k->taps[i + j];
    }
    total = (lane[0] + lane[2]) + (lane[1] + lane[3]);
    for (; i < k->count; i++)
        total += src[i * step] * k->taps[i];
    return total;
}

static void weigh_line(const float *src, int step, float *dst, int count, const struct kernel *k)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(dst + i, weigh_four(src + i, step, k));
    for (; i < count; i++)
        dst[i] = weigh_one(src + i, step, k);
}

static void clear(float *dst, int count)
{
    while (count-- > 0)
        *dst++ = 0.0f;
}

static void convolve_rows(const struct plane *src, struct plane *dst, const struct kernel *k)
{
    int half  = k->count / 2;
    int inner = src->width - 2 * half;
    int y;

    for (y = 0; y < src->height; y++)
    {
        const float *in  = src->data + y * src->width;
        float *      out = dst->data + y * src->width;

        if (inner <= 0)
        {
            clear(out, src->width);
            continue;
        }
        clear(out, half);
        weigh_line(in, 1, out + half, inner, k);
        clear(out + half + inner, half);
    }
}

static void convolve_columns(const struct plane *src, struct plane *dst, const struct kernel *k)
{
    int half = k->count / 2;
    int y;

    for (y = 0; y < src->height; y++)
    {
        float *out = dst->data + y * src->width;

        if (y < half || y >= src->height - half)
            clear(out, src->width);
        else
            weigh_line(src->data + (y - half) * src->width, src->width, out, src->width, k);
    }
}

static void convolve(struct tracker *t, const struct plane *src, struct plane *dst, const struct kernel *horizontal,
                     const struct kernel *vertical)
{
    t->rows.width  = src->width;
    t->rows.height = src->height;
    convolve_rows(src, &t->rows, horizontal);
    convolve_columns(&t->rows, dst, vertical);
}

static void load_row(const MI_U8 *src, float *dst, int count)
{
    int i;

    for (i = 0; i + 8 <= count; i += 8)
    {
        uint16x8_t wide = vmovl_u8(vld1_u8(src + i));

        vst1q_f32(dst + i, vcvtq_f32_u32(vmovl_u16(vget_low_u16(wide))));
        vst1q_f32(dst + i + 4, vcvtq_f32_u32(vmovl_u16(vget_high_u16(wide))));
    }
    for (; i < count; i++)
        dst[i] = src[i];
}

static void load_image(const MI_IVE_Image_t *src, struct plane *dst)
{
    int stride = mve_row_length(src);
    int y;

    for (y = 0; y < dst->height; y++)
        load_row(src->apu8VirAddr[0] + y * stride, dst->data + y * dst->width, dst->width);
}

static void subsample(const struct plane *src, struct plane *dst)
{
    int x, y;

    for (y = 0; y < dst->height; y++)
    {
        const float *in  = src->data + (y * SUBSAMPLING + SUBSAMPLING / 2) * src->width + SUBSAMPLING / 2;
        float *      out = dst->data + y * dst->width;

        for (x = 0; x < dst->width; x++)
            out[x] = in[x * SUBSAMPLING];
    }
}

static void build_pyramid(struct tracker *t, struct pyramid *p, const MI_IVE_Image_t *image)
{
    int level;

    t->smoothed.width  = p->image[0].width;
    t->smoothed.height = p->image[0].height;
    load_image(image, &t->smoothed);
    convolve(t, &t->smoothed, &p->image[0], &t->smooth.gauss, &t->smooth.gauss);
    for (level = 1; level < PYRAMID_LEVELS; level++)
    {
        t->smoothed.width  = p->image[level - 1].width;
        t->smoothed.height = p->image[level - 1].height;
        convolve(t, &p->image[level - 1], &t->smoothed, &t->reduce.gauss, &t->reduce.gauss);
        subsample(&t->smoothed, &p->image[level]);
    }
    for (level = 0; level < PYRAMID_LEVELS; level++)
    {
        convolve(t, &p->image[level], &p->dx[level], &t->gradient.derivative, &t->gradient.gauss);
        convolve(t, &p->image[level], &p->dy[level], &t->gradient.gauss, &t->gradient.derivative);
    }
}

static int inside(const struct plane *image, const struct point *p)
{
    float width  = (float)image->width;
    float height = (float)image->height;

    return p->x - WINDOW_HALF >= 0.0f && width - p->x - WINDOW_HALF >= EDGE_MARGIN &&
           p->y - WINDOW_HALF >= 0.0f && height - p->y - WINDOW_HALF >= EDGE_MARGIN;
}

static void sample_window(const struct plane *image, const struct point *center, float *out)
{
    int column, row;

    for (row = -WINDOW_HALF; row <= WINDOW_HALF; row++)
    {
        float        y     = (float)row + center->y;
        int          top   = (int)y;
        float        lower = y - (float)top;
        float        upper = (1.0f - y) + (float)top;
        const float *line  = image->data + top * image->width;

        for (column = -WINDOW_HALF; column <= WINDOW_HALF; column++)
        {
            float        x     = (float)column + center->x;
            int          left  = (int)x;
            float        after = x - (float)left;
            float        here  = (1.0f - x) + (float)left;
            const float *p     = line + left;
            const float *q     = p + image->width;

            *out++ = (here * p[0] + after * p[1]) * upper + (here * q[0] + after * q[1]) * lower;
        }
    }
}

static float mean_difference(const struct plane *a, const struct point *pa, const struct plane *b,
                             const struct point *pb)
{
    float total = 0.0f;
    int   column, row;

    for (row = -WINDOW_HALF; row <= WINDOW_HALF; row++)
    {
        float        ya     = (float)row + pa->y;
        float        yb     = (float)row + pb->y;
        int          top_a  = (int)ya;
        int          top_b  = (int)yb;
        float        low_a  = ya - (float)top_a;
        float        low_b  = yb - (float)top_b;
        float        high_a = (1.0f - ya) + (float)top_a;
        float        high_b = (1.0f - yb) + (float)top_b;
        const float *line_a = a->data + top_a * a->width;
        const float *line_b = b->data + top_b * b->width;
        float        lane[4];
        float        difference[WINDOW];

        for (column = 0; column < WINDOW; column++)
        {
            float        xa      = (float)(column - WINDOW_HALF) + pa->x;
            float        xb      = (float)(column - WINDOW_HALF) + pb->x;
            int          left_a  = (int)xa;
            int          left_b  = (int)xb;
            float        after_a = xa - (float)left_a;
            float        after_b = xb - (float)left_b;
            float        here_a  = (1.0f - xa) + (float)left_a;
            float        here_b  = (1.0f - xb) + (float)left_b;
            const float *p       = line_a + left_a;
            const float *q       = p + a->width;
            const float *r       = line_b + left_b;
            const float *s       = r + b->width;
            float        value;

            value = (here_a * p[0] + after_a * p[1]) * high_a;
            value -= after_b * high_b * r[1] + here_b * high_b * r[0];
            value -= here_b * low_b * s[0];
            value -= after_b * low_b * s[1];
            value += (here_a * q[0] + after_a * q[1]) * low_a;
            difference[column] = fabsf(value);
        }
        for (column = 0; column < 4; column++)
            lane[column] = difference[column];
        total += (lane[0] + lane[2]) + (lane[1] + lane[3]);
        for (; column < WINDOW; column++)
            total += difference[column];
    }
    return total / (float)WINDOW_AREA;
}

static int refine_position(const struct tracker *t, int level, const struct point *from, struct point *to)
{
    const struct pyramid *a         = &t->previous;
    const struct pyramid *b         = &t->current;
    int                   iteration = 0;
    int                   i;

    for (;;)
    {
        float        difference[WINDOW_AREA], dx[WINDOW_AREA], dy[WINDOW_AREA], other[WINDOW_AREA];
        float        gxx, gxy, gyy, ex, ey, determinant;
        struct point step;

        if (!inside(&a->image[level], from) || !inside(&b->image[level], to))
            return STATUS_LOST;
        sample_window(&a->image[level], from, difference);
        sample_window(&b->image[level], to, other);
        for (i = 0; i < WINDOW_AREA; i++)
            difference[i] -= other[i];
        sample_window(&a->dx[level], from, dx);
        sample_window(&b->dx[level], to, other);
        for (i = 0; i < WINDOW_AREA; i++)
            dx[i] += other[i];
        sample_window(&a->dy[level], from, dy);
        sample_window(&b->dy[level], to, other);
        for (i = 0; i < WINDOW_AREA; i++)
            dy[i] += other[i];

        gxx         = sum_products(dx, dx, WINDOW_AREA);
        gxy         = sum_products(dx, dy, WINDOW_AREA);
        gyy         = sum_products(dy, dy, WINDOW_AREA);
        ex          = sum_products(difference, dx, WINDOW_AREA);
        ey          = sum_products(difference, dy, WINDOW_AREA);
        determinant = gxx * gyy - gxy * gxy;
        if (determinant < MIN_DETERMINANT)
            return STATUS_LOST;
        step.x = (gyy * ex - gxy * ey) / determinant;
        step.y = (gxx * ey - gxy * ex) / determinant;
        to->x += step.x;
        to->y += step.y;
        iteration++;
        if (!(fabsf(step.x) >= t->epsilon || fabsf(step.y) >= t->epsilon) || iteration >= t->iterations)
            break;
    }
    if (!inside(&b->image[level], to))
        return STATUS_LOST;
    if (level > 0)
        return STATUS_TRACKED;
    if (iteration >= t->iterations)
        return STATUS_LOST;
    if (mean_difference(&a->image[level], from, &b->image[level], to) > MAX_RESIDUE)
        return STATUS_LOST;
    return STATUS_TRACKED;
}

static int track_point(const struct tracker *t, struct point from, struct point *to)
{
    const struct plane *image = &t->previous.image[0];
    int                 level;

    for (level = 0; level < PYRAMID_LEVELS; level++)
    {
        from.x *= 1.0f / SUBSAMPLING;
        from.y *= 1.0f / SUBSAMPLING;
    }
    *to = from;
    for (level = PYRAMID_LEVELS - 1; level >= 0; level--)
    {
        from.x *= SUBSAMPLING;
        from.y *= SUBSAMPLING;
        to->x *= SUBSAMPLING;
        to->y *= SUBSAMPLING;
        if (refine_position(t, level, &from, to) != STATUS_TRACKED)
            return STATUS_LOST;
    }
    if (to->x < FEATURE_BORDER || to->x > (float)(image->width - 1 - FEATURE_BORDER) || to->y < FEATURE_BORDER ||
        to->y > (float)(image->height - 1 - FEATURE_BORDER))
        return STATUS_LOST;
    return STATUS_TRACKED;
}

static float *place_plane(struct plane *plane, int width, int height, float *memory)
{
    plane->width  = width;
    plane->height = height;
    plane->data   = memory;
    return memory + width * height;
}

static float *place_pyramid(struct pyramid *p, int width, int height, float *memory)
{
    int level;

    for (level = 0; level < PYRAMID_LEVELS; level++)
    {
        memory = place_plane(&p->image[level], width, height, memory);
        memory = place_plane(&p->dx[level], width, height, memory);
        memory = place_plane(&p->dy[level], width, height, memory);
        width /= SUBSAMPLING;
        height /= SUBSAMPLING;
    }
    return memory;
}

static int prepare_tracker(struct mve_handle *mve, struct tracker *t, int width, int height)
{
    uint64_t planes = 2 * 3 * PYRAMID_LEVELS + 2;
    uint64_t bytes  = planes * width * height * sizeof(float) + sizeof(float);
    float *  memory;

    if (bytes > INT32_MAX)
        return -1;
    memory = mve_scratch(mve, (MI_U32)bytes);
    if (!memory)
        return -1;
    memory = place_pyramid(&t->previous, width, height, memory);
    memory = place_pyramid(&t->current, width, height, memory);
    memory = place_plane(&t->smoothed, width, height, memory);
    place_plane(&t->rows, width, height, memory);
    build_kernels(&t->smooth, SMOOTH_SIGMA);
    build_kernels(&t->reduce, PYRAMID_SIGMA);
    build_kernels(&t->gradient, GRADIENT_SIGMA);
    return 0;
}

static int too_small(const MI_IVE_MemInfo_t *memory, int entries, int entry_size)
{
    return memory->u32Size && memory->u32Size < (MI_U32)(entries * entry_size);
}

static MI_S32 check_arguments(const MI_IVE_Image_t *previous, const MI_IVE_Image_t *current,
                              const MI_IVE_MemInfo_t *points, const MI_IVE_MemInfo_t *motion,
                              const MI_IVE_LkOpticalFlowCtrl_t *ctrl)
{
    if (!previous || !current)
        return MVE_ERR_NOT_ALLOCATED;
    if (!previous->apu8VirAddr[0] || !current->apu8VirAddr[0])
        return MVE_ERR_NO_MEMORY;
    if (!points || !motion || !ctrl)
        return MVE_ERR_NOT_ALLOCATED;
    if (!points->pu8VirAddr || !motion->pu8VirAddr)
        return MVE_ERR_NO_MEMORY;
    if (!ctrl->u16CornerNum || ctrl->u16CornerNum > MAX_CORNERS || !ctrl->u0q8MinEigThr || !ctrl->u8IterCount ||
        ctrl->u8IterCount > MAX_ITERATIONS || !ctrl->u0q8Epsilon)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!mve_same_size(previous, current) ||
        too_small(points, ctrl->u16CornerNum, sizeof(MI_IVE_PointS25Q7_t)) ||
        too_small(motion, ctrl->u16CornerNum, sizeof(MI_IVE_MvS9Q7_t)))
        return MVE_ERR_ILLEGAL_PARAM;
    return MVE_OK;
}

static MI_IVE_PointS25Q7_t load_point(const MI_IVE_MemInfo_t *memory, MI_U32 index)
{
    MI_IVE_PointS25Q7_t point;

    memcpy(&point, memory->pu8VirAddr + index * sizeof(point), sizeof(point));
    return point;
}

static void store_motion(const MI_IVE_MemInfo_t *memory, MI_U32 index, MI_S32 status, MI_S32 dx, MI_S32 dy)
{
    MI_IVE_MvS9Q7_t motion = {.s32Status = status, .s9q7Dx = (MI_S9Q7)dx, .s9q7Dy = (MI_S9Q7)dy};

    memcpy(memory->pu8VirAddr + index * sizeof(motion), &motion, sizeof(motion));
}

MI_S32 MI_MVE_LKOpticalFlow_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                                  MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv,
                                  MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl, MI_BOOL bInstant)
{
    struct tracker tracker;
    MI_S32         ret;
    MI_U32         i;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    ret = check_arguments(pstSrcPre, pstSrcCur, pstPoint, pstMv, pstLkOptiFlowCtrl);
    if (ret)
    {
        MVE_LOG("optical flow refused, error 0x%x", ret);
        return ret;
    }
    if (prepare_tracker(mve, &tracker, pstSrcPre->u16Width, pstSrcPre->u16Height))
        return MVE_ERR_NO_MEMORY;
    tracker.iterations = pstLkOptiFlowCtrl->u8IterCount;
    tracker.epsilon    = pstLkOptiFlowCtrl->u0q8Epsilon * (1.0f / 255.0f);
    build_pyramid(&tracker, &tracker.previous, pstSrcPre);
    build_pyramid(&tracker, &tracker.current, pstSrcCur);

    for (i = 0; i < pstMv->u32Size / sizeof(MI_IVE_MvS9Q7_t); i++)
        store_motion(pstMv, i, STATUS_LOST, 0, 0);
    for (i = 0; i < pstLkOptiFlowCtrl->u16CornerNum; i++)
    {
        MI_IVE_PointS25Q7_t point = load_point(pstPoint, i);
        struct point        from  = {(float)(point.s25q7X / 128.0), (float)(point.s25q7Y / 128.0)};
        struct point        to;

        if (track_point(&tracker, from, &to) == STATUS_TRACKED)
            store_motion(pstMv, i, STATUS_TRACKED, (MI_S32)(to.x * 128.0 - point.s25q7X),
                         (MI_S32)(to.y * 128.0 - point.s25q7Y));
    }
    return MVE_OK;
}

MI_S32 MI_MVE_LKOpticalFlow(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                            MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv,
                            MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl, MI_BOOL bInstant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    mve_image_to_cpu(pstSrcPre);
    mve_image_to_cpu(pstSrcCur);
    return MI_MVE_LKOpticalFlow_PureC(mve, pstSrcPre, pstSrcCur, pstPoint, pstMv, pstLkOptiFlowCtrl, bInstant);
}

struct candidate
{
    int x;
    int y;
    int strength;
};

static int corner_strength(const struct tracker *t, int x, int y)
{
    int   width = t->smoothed.width;
    float xx = 0.0f, xy = 0.0f, yy = 0.0f, strength;
    int   i, row;

    for (row = y - WINDOW_HALF; row <= y + WINDOW_HALF; row++)
    {
        const float *dx = t->previous.dx[0].data + row * width + x - WINDOW_HALF;
        const float *dy = t->previous.dy[0].data + row * width + x - WINDOW_HALF;

        xx += sum_products(dx, dx, 4);
        xy += sum_products(dx, dy, 4);
        yy += sum_products(dy, dy, 4);
        for (i = 4; i < WINDOW; i++)
        {
            xx += dx[i] * dx[i];
            xy += dx[i] * dy[i];
            yy += dy[i] * dy[i];
        }
    }
    strength = ((xx + yy) - sqrtf((xx - yy) * (xx - yy) + xy * xy * 4.0f)) * 0.5f;
    return (int)strength;
}

static int find_candidates(const struct tracker *t, struct candidate *list)
{
    int count = 0, x, y;

    for (y = FEATURE_BORDER; y < t->smoothed.height - FEATURE_BORDER; y++)
        for (x = FEATURE_BORDER; x < t->smoothed.width - FEATURE_BORDER; x++)
            list[count++] = (struct candidate){x, y, corner_strength(t, x, y)};
    return count;
}

static void swap_candidates(struct candidate *a, struct candidate *b)
{
    struct candidate held = *a;

    *a = *b;
    *b = held;
}

static void sort_candidates(struct candidate *list, int count)
{
    while (count > 1)
    {
        int left = 0, right = count;

        swap_candidates(&list[0], &list[count / 2]);
        for (;;)
        {
            do
                right--;
            while (list[right].strength < list[0].strength);
            do
                left++;
            while (left < right && list[left].strength > list[0].strength);
            if (left >= right)
                break;
            swap_candidates(&list[left], &list[right]);
        }
        swap_candidates(&list[0], &list[right]);
        left = right + 1;
        if (right < count - left)
        {
            sort_candidates(list, right);
            list += left;
            count -= left;
        }
        else
        {
            sort_candidates(list + left, count - left);
            count = right;
        }
    }
}

static void occupy(MI_U8 *map, const struct tracker *t, const struct candidate *center, int reach)
{
    int x, y;

    for (y = center->y - reach; y <= center->y + reach; y++)
        for (x = center->x - reach; x <= center->x + reach; x++)
            if (x > 0 && x < t->smoothed.width && y > 0 && y < t->smoothed.height)
                map[y * t->smoothed.width + x] = 1;
}

static MI_S32 check_selection(const MI_IVE_Image_t *image, const MI_IVE_MemInfo_t *points,
                              const MVE_IVE_SelectFeaturesCtrl_t *ctrl, MI_U8 quality)
{
    if (!image)
        return MVE_ERR_NOT_ALLOCATED;
    if (!image->apu8VirAddr[0])
        return MVE_ERR_NO_MEMORY;
    if (!points)
        return MVE_ERR_NOT_ALLOCATED;
    if (!points->pu8VirAddr)
        return MVE_ERR_NO_MEMORY;
    if (!ctrl->u16CornerNum || ctrl->u16CornerNum > MAX_CORNERS || !ctrl->u16MinDistance ||
        ctrl->u16MinDistance > MAX_DISTANCE || !quality || too_small(points, ctrl->u16CornerNum, sizeof(MI_IVE_PointS25Q7_t)))
        return MVE_ERR_ILLEGAL_PARAM;
    return MVE_OK;
}

MI_S32 MI_MVE_LK_Optical_Flow_SelectGoodFeatures(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc,
                                                 MI_IVE_MemInfo_t *pstPoint, MVE_IVE_SelectFeaturesCtrl_t *pstCtrl,
                                                 MI_U8 u8Quality)
{
    MI_IVE_PointS25Q7_t *points;
    struct candidate *   list;
    struct tracker       t;
    MI_U8 *              map;
    MI_S32               ret;
    int                  pixels, count, found = 0, i;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    ret = check_selection(pstSrc, pstPoint, pstCtrl, u8Quality);
    if (ret)
        return ret;
    pixels = pstSrc->u16Width * pstSrc->u16Height;
    if (prepare_tracker(mve, &t, pstSrc->u16Width, pstSrc->u16Height))
        return MVE_ERR_NO_MEMORY;
    list = malloc(pixels * (sizeof(*list) + 1) + 1);
    if (!list)
        return MVE_ERR_NO_MEMORY;
    map = (MI_U8 *)(list + pixels);
    memset(map, 0, pixels);

    load_image(pstSrc, &t.smoothed);
    convolve(&t, &t.smoothed, &t.previous.image[0], &t.smooth.gauss, &t.smooth.gauss);
    convolve(&t, &t.previous.image[0], &t.previous.dx[0], &t.gradient.derivative, &t.gradient.gauss);
    convolve(&t, &t.previous.image[0], &t.previous.dy[0], &t.gradient.gauss, &t.gradient.derivative);
    count = find_candidates(&t, list);
    sort_candidates(list, count);

    memset(pstPoint->pu8VirAddr, 0, pstPoint->u32Size);
    points = (MI_IVE_PointS25Q7_t *)pstPoint->pu8VirAddr;
    for (i = 0; i < count && found < pstCtrl->u16CornerNum && list[i].strength >= MIN_EIGENVALUE; i++)
    {
        if (map[list[i].y * pstSrc->u16Width + list[i].x])
            continue;
        occupy(map, &t, &list[i], pstCtrl->u16MinDistance - 1);
        points[found].s25q7X   = list[i].x << 7;
        points[found++].s25q7Y = list[i].y << 7;
    }
    free(list);
    return MVE_OK;
}
