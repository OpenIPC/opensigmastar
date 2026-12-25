#include <string.h>

#include "mve_extra.h"

#define LEVELS    256
#define MAX_LEVEL 255

struct equalize_memory
{
    MI_U32 histogram[LEVELS];
    MI_U8  map[LEVELS];
};

static void count_pixels(MI_U32 *histogram, const MI_U8 *data, int stride, int width, int height)
{
    int x, y;

    memset(histogram, 0, LEVELS * sizeof(*histogram));
    for (y = 0; y < height; y++, data += stride)
    {
        for (x = 0; x < width; x++)
            histogram[data[x]]++;
    }
}

static int accumulate(MI_U32 *histogram)
{
    int darkest = 0;
    int i;

    while (darkest < LEVELS && !histogram[darkest])
        darkest++;
    for (i = darkest + 1; i < LEVELS; i++)
        histogram[i] += histogram[i - 1];
    return darkest;
}

static void build_map(struct equalize_memory *memory, int darkest, MI_U32 pixels)
{
    MI_U32 base = darkest < LEVELS ? memory->histogram[darkest] : 0;
    float  scale;
    int    i;

    memset(memory->map, 0, LEVELS);
    if (pixels == base)
        return;
    scale = 1.0f / (float)(pixels - base);
    for (i = darkest + 1; i < LEVELS; i++)
        memory->map[i] = (MI_U32)((double)((float)((memory->histogram[i] - base) * MAX_LEVEL) * scale) + 0.5);
}

MI_S32 MI_MVE_EqualizeHist_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                 MI_IVE_EqualizeHistCtrl_t *pstEqualizeHistCtrl, MI_BOOL bInstant)
{
    struct equalize_memory *memory;
    const MI_U8 *           src;
    MI_U8 *                 dst;
    int                     x, y, src_stride, dst_stride;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc)
        return MVE_ERR_NOT_ALLOCATED;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (mve_lacks_data(pstSrc, 1) || mve_lacks_data(pstDst, 1) || !pstEqualizeHistCtrl ||
        !pstEqualizeHistCtrl->stMem.pu8VirAddr)
        return MVE_ERR_NOT_ALLOCATED;

    memory     = (struct equalize_memory *)pstEqualizeHistCtrl->stMem.pu8VirAddr;
    src        = pstSrc->apu8VirAddr[0];
    dst        = pstDst->apu8VirAddr[0];
    src_stride = mve_row_length(pstSrc);
    dst_stride = pstDst->azu16Stride[0] < pstSrc->u16Width ? pstSrc->u16Width : pstDst->azu16Stride[0];

    count_pixels(memory->histogram, src, src_stride, pstSrc->u16Width, pstSrc->u16Height);
    build_map(memory, accumulate(memory->histogram), pstSrc->u16Width * pstSrc->u16Height);
    for (y = 0; y < pstSrc->u16Height; y++, src += src_stride, dst += dst_stride)
    {
        for (x = 0; x < pstSrc->u16Width; x++)
            dst[x] = memory->map[src[x]];
    }
    return MVE_OK;
}

MI_S32 MI_MVE_EqualizeHist(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_EqualizeHistCtrl_t *pstEqualizeHistCtrl, MI_BOOL bInstant)
{
    MI_S32 ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    mve_image_to_cpu(pstSrc);
    ret = MI_MVE_EqualizeHist_PureC(mve, pstSrc, pstDst, pstEqualizeHistCtrl, bInstant);
    mve_mark_cpu(pstDst);
    return ret;
}
