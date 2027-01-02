#include <string.h>

#include "mve_extra.h"

struct plane
{
    MI_U8 *data;
    int    stride;
};

static struct plane plane_of(const MI_IVE_Image_t *image, int index, int channels)
{
    struct plane plane = {NULL, 0};

    if (image)
    {
        plane.data   = image->apu8VirAddr[index];
        plane.stride = image->azu16Stride[index] * channels;
    }
    return plane;
}

static void copy_rows(struct plane src, struct plane dst, int width, int height)
{
    for (; height > 0; height--, src.data += src.stride, dst.data += dst.stride)
        memmove(dst.data, src.data, width);
}

static void gather(const struct plane *src, struct plane dst, int channels, int width, int height)
{
    int c, x, y;

    for (y = 0; y < height; y++)
    {
        MI_U8 *out = dst.data + y * dst.stride;

        for (x = 0; x < width; x++)
            for (c = 0; c < channels; c++)
                *out++ = src[c].data[y * src[c].stride + x];
    }
}

static void scatter(struct plane src, const struct plane *dst, int channels, int width, int height)
{
    int c, x, y;

    for (y = 0; y < height; y++)
    {
        const MI_U8 *in = src.data + y * src.stride;

        for (x = 0; x < width; x++)
            for (c = 0; c < channels; c++)
                dst[c].data[y * dst[c].stride + x] = *in++;
    }
}

MI_S32 MI_MVE_InterleaveUv(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst)
{
    struct plane chroma[2] = {plane_of(pstSrc, 1, 1), plane_of(pstSrc, 2, 1)};

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst || pstSrc->eType != E_MI_IVE_IMAGE_TYPE_YUV420P || pstDst->eType != E_MI_IVE_IMAGE_TYPE_YUV420SP)
    {
        MVE_LOG("only YUV420P to YUV420SP is supported");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    copy_rows(plane_of(pstSrc, 0, 1), plane_of(pstDst, 0, 1), pstSrc->u16Width, pstSrc->u16Height);
    gather(chroma, plane_of(pstDst, 1, 1), 2, pstSrc->u16Width / 2, pstSrc->u16Height / 2);
    return MVE_OK;
}

MI_S32 MI_MVE_DeinterleaveUv(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst)
{
    struct plane chroma[2] = {plane_of(pstDst, 1, 1), plane_of(pstDst, 2, 1)};

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst || pstSrc->eType != E_MI_IVE_IMAGE_TYPE_YUV420SP || pstDst->eType != E_MI_IVE_IMAGE_TYPE_YUV420P)
    {
        MVE_LOG("only YUV420SP to YUV420P is supported");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    copy_rows(plane_of(pstSrc, 0, 1), plane_of(pstDst, 0, 1), pstSrc->u16Width, pstSrc->u16Height);
    scatter(plane_of(pstSrc, 1, 1), chroma, 2, pstSrc->u16Width / 2, pstSrc->u16Height / 2);
    return MVE_OK;
}

MI_S32 MI_MVE_InterleaveBgr(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst)
{
    struct plane colors[3] = {plane_of(pstSrc, 0, 1), plane_of(pstSrc, 1, 1), plane_of(pstSrc, 2, 1)};

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst || pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR || pstDst->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE)
    {
        MVE_LOG("only RGB planar to RGB package is supported");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    gather(colors, plane_of(pstDst, 0, 3), 3, pstSrc->u16Width, pstSrc->u16Height);
    return MVE_OK;
}

MI_S32 MI_MVE_DeinterleaveBgr(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst)
{
    struct plane colors[3] = {plane_of(pstDst, 0, 1), plane_of(pstDst, 1, 1), plane_of(pstDst, 2, 1)};

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst || pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE || pstDst->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR)
    {
        MVE_LOG("only RGB package to RGB planar is supported");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    scatter(plane_of(pstSrc, 0, 3), colors, 3, pstDst->u16Width, pstDst->u16Height);
    return MVE_OK;
}
