/*
 * Feature points: choosing them (Shi and Tomasi, 1994) and following them from one picture to the next
 * with the pyramidal method of Lucas and Kanade (Tomasi and Kanade, 1991; Birchfield, 1997).
 */
#include <arm_neon.h>
#include <math.h>
#include "mve.h"

#define WINDOW 7
#define HALF_WINDOW (WINDOW / 2)
#define WINDOW_AREA (WINDOW * WINDOW)
#define BORDER 24
#define SMOOTH_SIGMA (WINDOW * 0.1f)
#define GRADIENT_SIGMA 1.0f
#define PYRAMID_SIGMA 0.9f
#define MIN_DETERMINANT 0.01f
#define MAX_RESIDUE 10.0f
#define EDGE 1.001f

#define MAX_LEVELS 2
#define MAX_POINTS 200
#define MAX_ITERATIONS 20
#define MAX_DISTANCE 255
#define FRACTION 128

#define KERNEL_MAX 71
#define KERNEL_HALF (KERNEL_MAX / 2)
#define KERNEL_CUT 0.01f
#define EXP_MINUS_HALF 0.6065306597126334

struct kernel
{
    int half;
    float tap[KERNEL_MAX];
};

struct plane
{
    int width;
    int height;
    float *data;
};

/* A picture and its gradients. */
struct level
{
    struct plane image;
    struct plane dx;
    struct plane dy;
};

struct pyramid
{
    struct level level[MAX_LEVELS];
};

struct klt
{
    int width;
    int height;
    int levels;
    int step;
    int has_last;
    struct pyramid *last;
    struct pyramid *current;
    struct pyramid pyramid[2];
    float *temp[2];
};

struct corner
{
    int x;
    int y;
    int strength;
};

/* Copies the middle of a kernel, without the small values at both ends. */
static void trim_kernel(const float *full, float max, struct kernel *kernel)
{
    int first = 0;

    while (first < KERNEL_HALF && fabsf(full[first] / max) < KERNEL_CUT)
        first++;
    kernel->half = KERNEL_HALF - first;
    memcpy(kernel->tap, full + first, (kernel->half * 2 + 1) * sizeof(float));
}

static void make_kernels(float sigma, struct kernel *gauss, struct kernel *derivative)
{
    float full[2][KERNEL_MAX], sum = 0;
    int i;

    for (i = 0; i < KERNEL_MAX; i++)
    {
        int x = KERNEL_HALF - i;

        full[0][i] = exp((float)(-x * x) / (sigma * (sigma + sigma)));
        full[1][i] = x * full[0][i];
    }
    trim_kernel(full[0], 1, gauss);
    for (i = 0; i <= gauss->half * 2; i++)
        sum += gauss->tap[i];
    for (i = 0; i <= gauss->half * 2; i++)
        gauss->tap[i] /= sum;

    if (!derivative)
        return;
    trim_kernel(full[1], sigma * EXP_MINUS_HALF, derivative);
    sum = 0;
    for (i = 0; i <= derivative->half * 2; i++)
        sum = fmaf(-(float)(i - derivative->half), derivative->tap[i], sum);
    for (i = 0; i <= derivative->half * 2; i++)
        derivative->tap[i] /= sum;
}

/* sum[i] += a[i] * b[i] */
static void add_products(float *sum, const float *a, const float *b, int count)
{
    for (; count >= 4; count -= 4, sum += 4, a += 4, b += 4)
        vst1q_f32(sum, vfmaq_f32(vld1q_f32(sum), vld1q_f32(a), vld1q_f32(b)));
    for (; count > 0; count--, sum++)
        *sum = fmaf(*a++, *b++, *sum);
}

static void add_scaled(float *sum, const float *a, float scale, int count)
{
    for (; count >= 4; count -= 4, sum += 4, a += 4)
        vst1q_f32(sum, vfmaq_f32(vld1q_f32(sum), vld1q_f32(a), vdupq_n_f32(scale)));
    for (; count > 0; count--, sum++)
        *sum = fmaf(*a++, scale, *sum);
}

/* A border of half the kernel stays 0. */
static void convolve(const struct plane *src, float *dst, float *temp, const struct kernel *hor, const struct kernel *ver)
{
    int width = src->width, height = src->height, y, tap;

    memset(temp, 0, width * height * sizeof(float));
    memset(dst, 0, width * height * sizeof(float));
    for (y = 0; y < height; y++)
        for (tap = -hor->half; tap <= hor->half; tap++)
            add_scaled(temp + y * width + hor->half, src->data + y * width + hor->half + tap, hor->tap[hor->half - tap], width - hor->half * 2);
    for (y = ver->half; y < height - ver->half; y++)
        for (tap = -ver->half; tap <= ver->half; tap++)
            add_scaled(dst + y * width, temp + (y + tap) * width, ver->tap[ver->half - tap], width);
}

static void smooth(const struct plane *src, float *dst, float *temp, float sigma)
{
    struct kernel gauss;

    make_kernels(sigma, &gauss, NULL);
    convolve(src, dst, temp, &gauss, &gauss);
}

static void smooth_picture(const U8 *picture, const struct plane *dst, float *const temp[2])
{
    struct plane raw = {dst->width, dst->height, temp[0]};
    int i;

    for (i = 0; i < raw.width * raw.height; i++)
        raw.data[i] = picture[i];
    smooth(&raw, dst->data, temp[1], SMOOTH_SIGMA);
}

static void gradients(const struct level *level, float *temp)
{
    struct kernel gauss, derivative;

    make_kernels(GRADIENT_SIGMA, &gauss, &derivative);
    convolve(&level->image, level->dx.data, temp, &derivative, &gauss);
    convolve(&level->image, level->dy.data, temp, &gauss, &derivative);
}

static void make_pyramid(struct klt *klt, const U8 *picture, struct pyramid *pyramid)
{
    int step = klt->step, i, x, y;

    smooth_picture(picture, &pyramid->level[0].image, klt->temp);
    for (i = 1; i < klt->levels; i++)
    {
        const struct plane *large = &pyramid->level[i - 1].image;
        const struct plane *small = &pyramid->level[i].image;

        smooth(large, klt->temp[0], klt->temp[1], step * PYRAMID_SIGMA);
        for (y = 0; y < small->height; y++)
            for (x = 0; x < small->width; x++)
                small->data[y * small->width + x] = klt->temp[0][(y * step + step / 2) * large->width + x * step + step / 2];
    }
    for (i = 0; i < klt->levels; i++)
        gradients(&pyramid->level[i], klt->temp[0]);
}

static inline float sample(const struct plane *plane, float x, float y)
{
    int column = x, row = y;
    float right = x - column, down = y - row;
    float left = 1 - right, up = 1 - down;
    const float *p = plane->data + row * plane->width + column;
    float value = right * up * p[1];

    value = fmaf(left * up, p[0], value);
    value = fmaf(down * left, p[plane->width], value);
    return fmaf(right * down, p[plane->width + 1], value);
}

static int window_inside(const struct plane *plane, float x, float y)
{
    return x - HALF_WINDOW >= 0 && plane->width - (x + HALF_WINDOW) >= EDGE &&
           y - HALF_WINDOW >= 0 && plane->height - (y + HALF_WINDOW) >= EDGE;
}

static void window_difference(const struct plane *a, const struct plane *b, float ax, float ay, float bx, float by, float *out)
{
    int x, y;

    for (y = -HALF_WINDOW; y <= HALF_WINDOW; y++)
        for (x = -HALF_WINDOW; x <= HALF_WINDOW; x++)
            *out++ = sample(a, ax + x, ay + y) - sample(b, bx + x, by + y);
}

static void window_sum(const struct plane *a, const struct plane *b, float ax, float ay, float bx, float by, float *out)
{
    int x, y;

    for (y = -HALF_WINDOW; y <= HALF_WINDOW; y++)
        for (x = -HALF_WINDOW; x <= HALF_WINDOW; x++)
            *out++ = sample(b, bx + x, by + y) + sample(a, ax + x, ay + y);
}

enum track
{
    TRACK_FOUND,
    TRACK_LOST,
    TRACK_UNSURE,
};

/* Moves (*bx, *by) until the window there looks like the one at (ax, ay). A level that is only "unsure" still gives a start for the next one. */
static enum track track_level(const struct level *a, const struct level *b, float ax, float ay, float *bx, float *by, int iterations, float min_move)
{
    float difference[WINDOW_AREA], dx[WINDOW_AREA], dy[WINDOW_AREA];
    float move_x, move_y, residue = 0;
    int n = 0, i;

    do
    {
        float xx = 0, xy = 0, yy = 0, ex = 0, ey = 0, determinant;

        if (!window_inside(&a->image, ax, ay) || !window_inside(&a->image, *bx, *by))
            return TRACK_LOST;
        window_difference(&a->image, &b->image, ax, ay, *bx, *by, difference);
        window_sum(&a->dx, &b->dx, ax, ay, *bx, *by, dx);
        window_sum(&a->dy, &b->dy, ax, ay, *bx, *by, dy);
        for (i = 0; i < WINDOW_AREA; i++)
        {
            xx = fmaf(dx[i], dx[i], xx);
            xy = fmaf(dx[i], dy[i], xy);
            yy = fmaf(dy[i], dy[i], yy);
            ex = fmaf(difference[i], dx[i], ex);
            ey = fmaf(difference[i], dy[i], ey);
        }
        determinant = fmaf(xx, yy, -(xy * xy));
        if (determinant < MIN_DETERMINANT)
            return TRACK_LOST;
        move_x = fmaf(yy, ex, -(ey * xy)) / determinant;
        move_y = fmaf(xx, ey, -(ex * xy)) / determinant;
        *bx += move_x;
        *by += move_y;
        n++;
    } while ((fabsf(move_x) >= min_move || fabsf(move_y) >= min_move) && n < iterations);

    if (!window_inside(&a->image, *bx, *by))
        return TRACK_LOST;
    window_difference(&a->image, &b->image, ax, ay, *bx, *by, difference);
    for (i = 0; i < WINDOW_AREA; i++)
        residue += fabsf(difference[i]);
    return residue / WINDOW_AREA > MAX_RESIDUE || n >= iterations ? TRACK_UNSURE : TRACK_FOUND;
}

static int track_point(const struct klt *klt, int levels, float *x, float *y, int iterations, float min_move)
{
    int step = klt->step;
    enum track track = TRACK_LOST;
    float ax = *x, ay = *y, bx, by;
    int i;

    for (i = 0; i < levels; i++)
    {
        ax /= step;
        ay /= step;
    }
    bx = ax;
    by = ay;
    for (i = levels - 1; i >= 0; i--)
    {
        ax *= step;
        ay *= step;
        bx *= step;
        by *= step;
        track = track_level(&klt->last->level[i], &klt->current->level[i], ax, ay, &bx, &by, iterations, min_move);
        if (track == TRACK_LOST)
            return 0;
    }
    *x = bx;
    *y = by;
    return track == TRACK_FOUND && bx >= BORDER && bx <= klt->width - 1 - BORDER && by >= BORDER && by <= klt->height - 1 - BORDER;
}

/* The number of levels for the wanted distance and the step between them. */
static int pyramid_levels(int distance, int *step)
{
    float ratio = distance / (WINDOW * 0.5f);

    if (ratio < 1)
        return 1;
    *step = ratio <= 3 ? 2 : ratio <= 5 ? 4 : 8;
    if (ratio <= 9)
        return 2;
    return (float)(log(ratio * 7.0 + 1) / log(8)) + 0.99;
}

static float *take(float **memory, int count)
{
    float *data = *memory;

    *memory += count;
    return data;
}

static struct plane take_plane(float **memory, int width, int height)
{
    struct plane plane = {width, height, take(memory, width * height)};

    return plane;
}

static struct level take_level(float **memory, int width, int height)
{
    struct level level;

    level.image = take_plane(memory, width, height);
    level.dx = take_plane(memory, width, height);
    level.dy = take_plane(memory, width, height);
    return level;
}

static struct klt *create(int width, int height, int levels, int step)
{
    int area = width * height, i;
    struct klt *klt = malloc(sizeof(*klt) + (2 + 6 * levels) * area * sizeof(float));
    float *memory = (float *)(klt + 1);

    if (!klt)
        return NULL;
    klt->width = width;
    klt->height = height;
    klt->levels = levels;
    klt->step = step;
    klt->has_last = 0;
    klt->last = &klt->pyramid[0];
    klt->current = &klt->pyramid[1];
    for (i = 0; i < 2; i++)
    {
        klt->temp[i] = take(&memory, area);
        klt->pyramid[i].level[0] = take_level(&memory, width, height);
        if (levels > 1)
            klt->pyramid[i].level[1] = take_level(&memory, width / step, height / step);
    }
    return klt;
}

void mve_klt_free(struct mve *mve)
{
    free(mve->klt);
    mve->klt = NULL;
}

/* The pyramids of the last call are used again when they fit. */
static int prepare(struct mve *mve, int width, int height, int levels, int step)
{
    struct klt *klt = mve->klt;

    if (klt && klt->width == width && klt->height == height && levels <= klt->levels && (levels == 1 || step == klt->step))
        return 0;
    mve_klt_free(mve);
    mve->klt = create(width, height, levels, step);
    return mve->klt ? 0 : -1;
}

/* The picture before is only looked at in the first call; later the current picture of the last call takes its place. */
MI_RET MI_MVE_LKOpticalFlow(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrcPre, MVE_SRC_IMAGE_S *pstSrcCur, MVE_SRC_MEM_INFO_S *pstPoint, MVE_MEM_INFO_S *pstMv, MVE_LK_OPTICAL_FLOW_CTRL_S *pstLkOptiFlowCtrl, bool bInstant)
{
    struct mve *mve = pMveHandle;
    const MVE_POINT_S25Q7_S *point;
    MVE_MV_S9Q7_S *mv;
    struct pyramid *swap;
    struct klt *klt;
    int levels, step = 1, room, i;

    if (mve_enter(mve, __func__))
        return MI_MVE_RET_INIT_ERROR;
    if (!pstSrcCur || !pstSrcPre)
        return mve_fail(mve, __func__, MI_MVE_RET_INVALID_ADDRESS);
    if (!pstSrcPre->pu8Addr[0] || !pstSrcCur->pu8Addr[0])
        return mve_fail(mve, __func__, MI_MVE_RET_MALLOC_ERROR);
    if (!pstMv || !pstPoint)
        return mve_fail(mve, __func__, MI_MVE_RET_INVALID_ADDRESS);
    if (!pstPoint->pu8VirAddr || !pstMv->pu8VirAddr)
        return mve_fail(mve, __func__, MI_MVE_RET_MALLOC_ERROR);
    if (pstLkOptiFlowCtrl->u16CornerNum < 1 || pstLkOptiFlowCtrl->u16CornerNum > MAX_POINTS || !pstLkOptiFlowCtrl->u0q8MinEigThr ||
        pstLkOptiFlowCtrl->u8IterCount < 1 || pstLkOptiFlowCtrl->u8IterCount > MAX_ITERATIONS || !pstLkOptiFlowCtrl->u0q8Epsilon)
        return mve_fail(mve, __func__, MI_MVE_RET_INVALID_PARAMETER);

    levels = pyramid_levels(pstLkOptiFlowCtrl->u16PyrLevel, &step);
    if (levels > MAX_LEVELS || prepare(mve, pstSrcPre->u16Width, pstSrcPre->u16Height, levels, step))
        return MI_MVE_RET_MALLOC_ERROR;
    klt = mve->klt;
    if (!klt->has_last)
        make_pyramid(klt, pstSrcPre->pu8Addr[0], klt->last);
    make_pyramid(klt, pstSrcCur->pu8Addr[0], klt->current);

    point = (const MVE_POINT_S25Q7_S *)pstPoint->pu8VirAddr;
    mv = (MVE_MV_S9Q7_S *)pstMv->pu8VirAddr;
    room = pstMv->u32Size / sizeof(*mv);
    for (i = 0; i < pstLkOptiFlowCtrl->u16CornerNum && (i < room || !pstMv->u32Size); i++)
    {
        float x = point[i].s25q7X / (double)FRACTION, y = point[i].s25q7Y / (double)FRACTION;
        int found = track_point(klt, levels, &x, &y, pstLkOptiFlowCtrl->u8IterCount, pstLkOptiFlowCtrl->u0q8Epsilon / 255.0f);

        if (!found && i >= room)
            continue;
        mv[i].s32Status = found ? 0 : -1;
        mv[i].s9q7Dx = found ? (int)(x * (double)FRACTION - point[i].s25q7X) : 0;
        mv[i].s9q7Dy = found ? (int)(y * (double)FRACTION - point[i].s25q7Y) : 0;
    }
    for (; i < room; i++)
    {
        mv[i].s32Status = -1;
        mv[i].s9q7Dx = 0;
        mv[i].s9q7Dy = 0;
    }

    swap = klt->last;
    klt->last = klt->current;
    klt->current = swap;
    klt->has_last = 1;
    return MI_RET_SUCCESS;
}

static inline void swap_corners(struct corner *a, struct corner *b)
{
    struct corner corner = *a;

    *a = *b;
    *b = corner;
}

/* Quicksort, the strongest first. The order of equally strong corners decides which of them is taken. */
static void sort_corners(struct corner *corner, int count)
{
    while (count > 1)
    {
        int first = 0, last = count - 1, after;

        swap_corners(&corner[0], &corner[count / 2]);
        for (;;)
        {
            while (corner[last].strength < corner[0].strength)
                last--;
            do
                first++;
            while (first < last && corner[first].strength > corner[0].strength);
            if (first >= last)
                break;
            swap_corners(&corner[first], &corner[last]);
            last--;
        }
        swap_corners(&corner[0], &corner[last]);

        after = count - last - 1;
        if (last < after)
        {
            sort_corners(corner, last);
            corner += last + 1;
            count = after;
        }
        else
        {
            sort_corners(corner + last + 1, after);
            count = last;
        }
    }
}

/* The strength of a corner is the smaller eigenvalue of the gradients in a window around it. */
static int find_corners(const struct level *level, float *xx, struct corner *corner)
{
    int width = level->image.width, height = level->image.height, inside = width - 2 * BORDER, found = 0, x, y, i, k;
    float *xy = xx + width, *yy = xy + width;

    for (y = BORDER; y < height - BORDER && inside > 0; y++)
    {
        memset(xx, 0, 3 * width * sizeof(float));
        for (i = -HALF_WINDOW; i <= HALF_WINDOW; i++)
            for (k = -HALF_WINDOW; k <= HALF_WINDOW; k++)
            {
                const float *dx = level->dx.data + (y + i) * width + BORDER + k;
                const float *dy = level->dy.data + (y + i) * width + BORDER + k;

                add_products(xx, dx, dx, inside);
                add_products(xy, dx, dy, inside);
                add_products(yy, dy, dy, inside);
            }
        for (x = 0; x < inside; x++, found++)
        {
            float difference = xx[x] - yy[x];
            float square = fmaf(difference, difference, xy[x] * (xy[x] * 4));

            corner[found].x = BORDER + x;
            corner[found].y = y;
            corner[found].strength = (float)(((double)(xx[x] + yy[x]) - sqrt(square)) * 0.5);
        }
    }
    return found;
}

static int max(int a, int b)
{
    return a > b ? a : b;
}

static int min(int a, int b)
{
    return a < b ? a : b;
}

MI_RET MI_MVE_LK_Optical_Flow_SelectGoodFeatures(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_MEM_INFO_S *pstCorner, MVE_ST_CORNER_CTRL_S *pstCornerCtrl, U0Q8 u0q8MinEigThr)
{
    struct mve *mve = pMveHandle;
    int width, height, area, count, limit, distance, taken = 0, i, y;
    MVE_POINT_S25Q7_S *out;
    struct corner *corner;
    struct level level;
    float *memory, *next, *temp[2];
    U8 *near;

    if (mve_enter(mve, __func__))
        return MI_MVE_RET_INIT_ERROR;
    if (!pstSrc)
        return mve_fail(mve, __func__, MI_MVE_RET_INVALID_ADDRESS);
    if (!pstSrc->pu8Addr[0])
        return mve_fail(mve, __func__, MI_MVE_RET_MALLOC_ERROR);
    if (!pstCorner)
        return mve_fail(mve, __func__, MI_MVE_RET_INVALID_ADDRESS);
    if (!pstCorner->pu8VirAddr)
        return mve_fail(mve, __func__, MI_MVE_RET_MALLOC_ERROR);
    if (pstCornerCtrl->maxCorners < 1 || pstCornerCtrl->maxCorners > MAX_POINTS || pstCornerCtrl->minDistance < 1 ||
        pstCornerCtrl->minDistance > MAX_DISTANCE || !u0q8MinEigThr)
        return mve_fail(mve, __func__, MI_MVE_RET_INVALID_PARAMETER);

    width = pstSrc->u16Width;
    height = pstSrc->u16Height;
    area = width * height;
    memory = next = malloc((5 * area + 3 * width) * sizeof(float) + area * sizeof(*corner) + area);
    if (!memory)
        return MI_MVE_RET_MALLOC_ERROR;
    level = take_level(&next, width, height);
    temp[0] = take(&next, area);
    temp[1] = take(&next, area);
    corner = (struct corner *)(next + 3 * width);
    near = (U8 *)(corner + area);
    if (mve->klt)
        mve->klt->has_last = 0;

    smooth_picture(pstSrc->pu8Addr[0], &level.image, temp);
    gradients(&level, temp[0]);
    count = find_corners(&level, next, corner);
    sort_corners(corner, count);

    memset(near, 0, area);
    memset(pstCorner->pu8VirAddr, 0, pstCorner->u32Size);
    out = (MVE_POINT_S25Q7_S *)pstCorner->pu8VirAddr;
    limit = pstCornerCtrl->maxCorners;
    if (pstCorner->u32Size)
        limit = min(limit, pstCorner->u32Size / sizeof(*out));
    distance = pstCornerCtrl->minDistance - 1;
    for (i = 0; i < count && taken < limit && corner[i].strength > 0; i++)
    {
        int left = max(corner[i].x - distance, 0), right = min(corner[i].x + distance, width - 1);

        if (near[corner[i].y * width + corner[i].x])
            continue;
        out[taken].s25q7X = corner[i].x * FRACTION;
        out[taken].s25q7Y = corner[i].y * FRACTION;
        taken++;
        for (y = max(corner[i].y - distance, 0); y <= min(corner[i].y + distance, height - 1); y++)
            memset(near + y * width + left, 1, right - left + 1);
    }
    free(memory);
    return MI_RET_SUCCESS;
}
