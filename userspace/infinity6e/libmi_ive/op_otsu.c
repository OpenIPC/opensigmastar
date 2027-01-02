#include "mve_extra.h"

#define LEVELS       256
#define MAX_OF(a, b) ((a) > (b) ? (a) : (b))

static double find_threshold(const MI_U32 *hist, int pixels)
{
    double scale = 1.0 / pixels;
    double total = 0.0, below = 0.0, weight = 0.0, best = 0.0, threshold = 0.0;
    int    i;

    for (i = 0; i < LEVELS; i++)
        total += (double)(int)hist[i] * (i + 1);
    for (i = 0; i < LEVELS; i++)
    {
        double share = (int)hist[i] * scale;
        double mean, distance, variance;

        weight += share;
        if (weight == 0.0) /* only empty levels so far */
            continue;
        mean     = (below + (i + 1) * share) / weight;
        below    = mean * weight;
        distance = mean - (scale * total - below) / (1.0 - weight);
        variance = (1.0 - weight) * weight * distance * distance;
        if (variance > best)
        {
            best      = variance;
            threshold = i;
        }
    }
    return threshold;
}

MI_S32 MI_MVE_Otsu(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_U8 *pu8Thr)
{
    MI_U32       hist[LEVELS] = {0};
    const MI_U8 *src;
    MI_U8 *      dst;
    int          pixels, threshold, src_stride, dst_stride, x, y;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst || !pu8Thr)
        return MVE_ERR_ILLEGAL_PARAM;
    src    = pstSrc->apu8VirAddr[0];
    dst    = pstDst->apu8VirAddr[0];
    pixels = pstSrc->u16Width * pstSrc->u16Height;
    if (!src || !dst)
        return MVE_ERR_NO_MEMORY;
    if (!mve_same_size(pstSrc, pstDst))
    {
        MVE_LOG("source and destination must have the same size");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    /* a caller with packed images may leave the stride empty */
    src_stride = MAX_OF(pstSrc->azu16Stride[0], pstSrc->u16Width);
    dst_stride = MAX_OF(pstDst->azu16Stride[0], pstDst->u16Width);
    for (y = 0; y < pstSrc->u16Height; y++)
        for (x = 0; x < pstSrc->u16Width; x++)
            hist[src[y * src_stride + x]]++;
    threshold = find_threshold(hist, pixels);
    *pu8Thr   = threshold;
    for (y = 0; y < pstSrc->u16Height; y++)
        for (x = 0; x < pstSrc->u16Width; x++)
            dst[y * dst_stride + x] = src[y * src_stride + x] > threshold ? 255 : 0;
    return MVE_OK;
}
