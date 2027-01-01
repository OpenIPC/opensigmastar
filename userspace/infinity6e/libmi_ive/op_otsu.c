#include "mve_extra.h"

#define LEVELS 256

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
    int          pixels, threshold, i;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst)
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
    for (i = 0; i < pixels; i++)
        hist[src[i]]++;
    threshold = find_threshold(hist, pixels);
    *pu8Thr   = threshold;
    for (i = 0; i < pixels; i++)
        dst[i] = src[i] > threshold ? 255 : 0;
    return MVE_OK;
}
