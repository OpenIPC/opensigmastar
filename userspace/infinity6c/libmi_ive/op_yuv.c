#include <string.h>

#include "mve_extra.h"

#define CHROMA_PLANES 2

static MI_S32 check(const MI_IVE_Image_t *planar420, const MI_IVE_Image_t *planar444)
{
    if (!planar420 || !planar444)
        return MVE_ERR_NOT_ALLOCATED;
    if (planar420->eType != E_MI_IVE_IMAGE_TYPE_YUV420P || planar444->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR)
    {
        MVE_LOG("image types %d and %d must be YUV420P and U8C3_PLANAR", planar420->eType, planar444->eType);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (!mve_same_size(planar420, planar444) || (planar420->u16Width | planar420->u16Height) & 1)
    {
        MVE_LOG("both images must have the same even size");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (mve_lacks_data(planar420, 1 + CHROMA_PLANES) || mve_lacks_data(planar444, 1 + CHROMA_PLANES))
        return MVE_ERR_NOT_ALLOCATED;
    return MVE_OK;
}

static void double_plane(const MI_U8 *src, int src_stride, MI_U8 *dst, int dst_stride, int width, int height)
{
    int x, y;

    for (y = 0; y < height; y++)
    {
        MI_U8 *row = dst + 2 * y * dst_stride;

        for (x = 0; x < width; x++)
        {
            row[2 * x]     = src[x];
            row[2 * x + 1] = src[x];
        }
        memcpy(row + dst_stride, row, 2 * width);
        src += src_stride;
    }
}

void mve_reduce_gray_2x2(const MI_U8 *src, int src_stride, int src_width, int src_height, MI_U8 *dst, int dst_stride)
{
    int pairs = src_width / 2;
    int x, y;

    for (y = 0; y < src_height; y += 2)
    {
        const MI_U8 *upper = src + y * src_stride;
        const MI_U8 *lower = y + 1 < src_height ? upper + src_stride : upper;

        for (x = 0; x < pairs; x++)
            dst[x] = (upper[2 * x] + upper[2 * x + 1] + lower[2 * x] + lower[2 * x + 1] + 2) >> 2;
        if (src_width & 1)
            dst[pairs] = (upper[src_width - 1] + lower[src_width - 1] + 1) >> 1;
        dst += dst_stride;
    }
}

MI_S32 MI_MVE_YUV420Pto444(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst)
{
    MI_S32 ret;
    int    i;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    ret = check(pstSrc, pstDst);
    if (ret)
        return ret;

    memcpy(pstDst->apu8VirAddr[0], pstSrc->apu8VirAddr[0], pstSrc->azu16Stride[0] * pstSrc->u16Height);
    for (i = 1; i <= CHROMA_PLANES; i++)
        double_plane(pstSrc->apu8VirAddr[i], pstSrc->azu16Stride[i], pstDst->apu8VirAddr[i], pstDst->azu16Stride[i],
                     pstSrc->u16Width / 2, pstSrc->u16Height / 2);
    return MVE_OK;
}

MI_S32 MI_MVE_YUV444to420P(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst)
{
    MI_S32 ret;
    int    i, y;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    ret = check(pstDst, pstSrc);
    if (ret)
        return ret;

    for (y = 0; y < pstSrc->u16Height; y++)
        memcpy(pstDst->apu8VirAddr[0] + y * pstDst->azu16Stride[0], pstSrc->apu8VirAddr[0] + y * pstSrc->azu16Stride[0],
               pstSrc->u16Width);
    for (i = 1; i <= CHROMA_PLANES; i++)
        mve_reduce_gray_2x2(pstSrc->apu8VirAddr[i], pstSrc->azu16Stride[i], pstSrc->u16Width, pstSrc->u16Height,
                            pstDst->apu8VirAddr[i], pstDst->azu16Stride[i]);
    return MVE_OK;
}
