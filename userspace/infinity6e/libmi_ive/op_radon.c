#include <stdlib.h>

#include "mve_extra.h"

#define HOR_REACH   10
#define VER_REACH   11
#define MAX_THETA   16
#define TAN_BITS    12
#define MAX_COUNT   0xffff
#define FULL_SCALE  255.0
#define ALIGN4(x)   (((x) + 3) & ~3)

static const MI_U16 tangents[VER_REACH + 1] = {0, 71, 143, 215, 286, 358, 431, 503, 576, 649, 722, 796};

static int shift_at(int position, int degrees)
{
    int shift = (position * tangents[abs(degrees)] + (1 << (TAN_BITS - 1))) >> TAN_BITS;

    return degrees < 0 ? -shift : shift;
}

static int wrap(int position, int size)
{
    while (position < 0)
        position += size;
    while (position >= size)
        position -= size;
    return position;
}

static void project_hor(const MI_U8 *src, int src_stride, int width, int height, MI_U16 *sums, int limit)
{
    int stride = ALIGN4(height), degrees, x, y;

    for (y = 0; y < height; y++)
    {
        const MI_U8 *row = src + y * src_stride;

        for (x = 0; x < width; x++)
        {
            int value = row[x] < limit ? row[x] : limit;

            for (degrees = -HOR_REACH; degrees <= HOR_REACH; degrees++)
            {
                MI_U16 *sum = &sums[(degrees + HOR_REACH) * stride + wrap(y - shift_at(x, degrees), height)];

                *sum = *sum + value > MAX_COUNT ? MAX_COUNT : *sum + value;
            }
        }
    }
}

static void project_ver(const MI_U8 *src, int src_stride, int width, int height, MI_U16 *sums, int limit)
{
    int stride = ALIGN4(width), degrees, x, y;

    for (y = 0; y < height; y++)
    {
        const MI_U8 *row = src + y * src_stride;

        for (x = 0; x < width; x++)
        {
            int value = row[x] < limit ? row[x] : limit;

            for (degrees = -VER_REACH; degrees <= VER_REACH; degrees++)
                sums[(degrees + VER_REACH) * stride + wrap(x - shift_at(y, degrees), width)] += value;
        }
    }
}

static void normalize(const MI_U16 *sums, MI_U8 *dst, int stride, int width, int height)
{
    int    largest = 0, x, y;
    double scale;

    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++)
            if (sums[y * stride + x] > largest)
                largest = sums[y * stride + x];
    if (!largest)
        largest = 1;
    scale = FULL_SCALE / largest;
    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++)
            dst[y * stride + x] = sums[y * stride + x] * scale;
}

static MI_S32 check(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, const MVE_IVE_RadonCtrl_t *ctrl, int length,
                    int angles)
{
    if (src->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_NOT_SUPPORTED;
    if (!src->apu8VirAddr[0] || !dst->apu8VirAddr[0])
        return MVE_ERR_NO_MEMORY;
    if (!ctrl->u8Theta || ctrl->u8Theta > MAX_THETA || !ctrl->u8Thr)
    {
        MVE_LOG("theta %d or threshold %d is out of range", ctrl->u8Theta, ctrl->u8Thr);
        return MVE_ERR_NOT_SUPPORTED;
    }
    if (src->azu16Stride[0] < ALIGN4(src->u16Width & ~1) || dst->u16Height != angles ||
        dst->azu16Stride[0] != ALIGN4(length))
    {
        MVE_LOG("source stride %d, destination stride %d or height %d is wrong", src->azu16Stride[0],
                dst->azu16Stride[0], dst->u16Height);
        return MVE_ERR_NOT_SUPPORTED;
    }
    return MVE_OK;
}

static MI_S32 transform(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, const MVE_IVE_RadonCtrl_t *ctrl,
                        int length, int reach,
                        void (*project)(const MI_U8 *src, int src_stride, int width, int height, MI_U16 *sums,
                                        int limit))
{
    int     angles = 2 * reach + 1;
    MI_S32  ret    = check(src, dst, ctrl, length, angles);
    MI_U16 *sums;

    if (ret)
        return ret;
    sums = calloc(ALIGN4(length) * angles, sizeof(*sums));
    if (!sums)
        return length ? MVE_ERR_NO_MEMORY : MVE_OK;
    project(src->apu8VirAddr[0], src->azu16Stride[0], src->u16Width & ~1, src->u16Height & ~1, sums, ctrl->u8Thr);
    normalize(sums, dst->apu8VirAddr[0], ALIGN4(length), length, angles);
    free(sums);
    return MVE_OK;
}

MI_S32 MI_MVE_RadonHor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                       MVE_IVE_RadonCtrl_t *pstCtrl)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst)
        return MVE_ERR_ILLEGAL_PARAM;
    return transform(pstSrc, pstDst, pstCtrl, pstSrc->u16Height & ~1, HOR_REACH, project_hor);
}

MI_S32 MI_MVE_RadonVer(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                       MVE_IVE_RadonCtrl_t *pstCtrl)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst)
        return MVE_ERR_ILLEGAL_PARAM;
    return transform(pstSrc, pstDst, pstCtrl, pstSrc->u16Width & ~1, VER_REACH, project_ver);
}
