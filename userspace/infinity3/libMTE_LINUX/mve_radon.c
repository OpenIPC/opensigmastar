/* Sums along slanted lines: one line of the result for every whole degree. */
#include "mve.h"

#define HOR_LIMIT 10
#define VER_LIMIT 11

/* 4096 * tan(i degrees) */
static const U16 tangents[] = {0, 71, 143, 215, 286, 358, 431, 503, 576, 649, 722, 796};

struct radon
{
    const U8 *src;
    int src_stride;
    U16 *sums;
    int sums_stride;
    int width;
    int height;
    int limit;
    int max_pixel;
};

static int slope(int degrees, int distance)
{
    int shift = (tangents[abs(degrees)] * distance + 2048) >> 12;

    return degrees < 0 ? -shift : shift;
}

static int wrap(int position, int length)
{
    position %= length;
    return position < 0 ? position + length : position;
}

static int clip_pixel(const struct radon *radon, int x, int y)
{
    int pixel = radon->src[y * radon->src_stride + x];

    return pixel < radon->max_pixel ? pixel : radon->max_pixel;
}

static void sum_rows(const struct radon *radon)
{
    int degrees, x, y;

    for (degrees = -radon->limit; degrees <= radon->limit; degrees++)
    {
        U16 *line = radon->sums + (degrees + radon->limit) * radon->sums_stride;

        for (x = 0; x < radon->width; x++)
        {
            int shift = slope(degrees, x);

            for (y = 0; y < radon->height; y++)
            {
                U16 *sum = &line[wrap(y - shift, radon->height)];
                int value = *sum + clip_pixel(radon, x, y);

                *sum = value > 0xffff ? 0xffff : value;
            }
        }
    }
}

/* These sums wrap around at 65536, unlike the ones along the rows. */
static void sum_columns(const struct radon *radon)
{
    int degrees, x, y;

    for (degrees = -radon->limit; degrees <= radon->limit; degrees++)
    {
        U16 *line = radon->sums + (degrees + radon->limit) * radon->sums_stride;

        for (y = 0; y < radon->height; y++)
        {
            int shift = slope(degrees, y);

            for (x = 0; x < radon->width; x++)
                line[wrap(x - shift, radon->width)] += clip_pixel(radon, x, y);
        }
    }
}

static void scale_sums(const struct radon *radon, U8 *dst, int length)
{
    int lines = 2 * radon->limit + 1;
    double max = 0;
    int x, y;

    for (y = 0; y < lines; y++)
        for (x = 0; x < length; x++)
            if (radon->sums[y * radon->sums_stride + x] > max)
                max = radon->sums[y * radon->sums_stride + x];
    for (y = 0; y < lines; y++)
        for (x = 0; x < length; x++)
            dst[y * radon->sums_stride + x] = max > 0 ? (U8)(radon->sums[y * radon->sums_stride + x] / max * 255.0) : 0;
}

static int align4(int size)
{
    return (size + 3) / 4 * 4;
}

static MI_RET project(struct mve *mve, const char *function, const MVE_IMAGE_S *src, MVE_IMAGE_S *dst, const MVE_RADON_CTRL_S *ctrl, int along_rows)
{
    struct radon radon = {
        .src = src->pu8Addr[0],
        .width = src->u16Width & ~1,
        .height = src->u16Height & ~1,
        .limit = along_rows ? HOR_LIMIT : VER_LIMIT,
        .max_pixel = ctrl->u8Thr,
    };
    int length = along_rows ? radon.height : radon.width;
    int lines = 2 * radon.limit + 1;
    const char *problem = NULL;

    if (mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    /* The stride of the source is only checked: the lines are expected to be as short as possible. */
    radon.src_stride = align4(radon.width);
    radon.sums_stride = align4(length);
    if (src->enType != MVE_IMAGE_TYPE_U8C1)
        problem = "Source format must be MVE_IMAGE_TYPE_U8C1.";
    else if (!src->pu8Addr[0] || !dst->pu8Addr[0])
        goto no_buffer;
    else if (ctrl->u8Theta < 1 || ctrl->u8Theta > 16)
        problem = "RadonCtrl u8Theta out of [1, 16]";
    else if (!ctrl->u8Thr)
        problem = "RadonCtrl u8Thr out of [1, 255]";
    else if (src->u16Stride[0] < radon.src_stride)
        problem = "Source stride is too small.";
    else if (dst->u16Height != lines)
        problem = "Dest height is incorrect.";
    else if (dst->u16Stride[0] != radon.sums_stride)
        problem = "Dest stride is incorrect.";
    if (problem)
    {
        ALGO_ERR("%s\n", problem);
        return mve_fail(mve, function, MI_MVE_RET_NOT_SUPPORT);
    }
    if (!length)
        return MI_RET_SUCCESS;

    radon.sums = calloc(radon.sums_stride * lines, sizeof(U16));
    if (!radon.sums)
        goto no_buffer;
    if (along_rows)
        sum_rows(&radon);
    else
        sum_columns(&radon);
    scale_sums(&radon, dst->pu8Addr[0], length);
    free(radon.sums);
    return MI_RET_SUCCESS;

no_buffer:
    ALGO_ERR("Buf is NULL\n");
    return mve_fail(mve, function, MI_MVE_RET_MALLOC_ERROR);
}

MI_RET MI_MVE_RadonHor(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_RADON_CTRL_S *pstRadonCtrl)
{
    return project(pMveHandle, "MI_MVE_RadonHor", pstSrc, pstDst, pstRadonCtrl, 1);
}

MI_RET MI_MVE_RadonVer(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_RADON_CTRL_S *pstRadonCtrl)
{
    return project(pMveHandle, "MI_MVE_RadonVer", pstSrc, pstDst, pstRadonCtrl, 0);
}
