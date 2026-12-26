#include <string.h>

#include "mve_extra.h"

#define LEVELS    256
#define MAX_LEVEL 255

struct equalize_memory
{
    MI_U32 histogram[LEVELS];
    MI_U8  map[LEVELS];
};

static void count_pixels(MI_U32 *histogram, const MI_U8 *data, MI_U32 pixels)
{
    MI_U32 i;

    memset(histogram, 0, LEVELS * sizeof(*histogram));
    for (i = 0; i < pixels; i++)
        histogram[data[i]]++;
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
    MI_U32                  i, pixels;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc)
        return MVE_ERR_NOT_ALLOCATED;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (mve_lacks_data(pstSrc, 1) || mve_lacks_data(pstDst, 1) || !pstEqualizeHistCtrl ||
        !pstEqualizeHistCtrl->stMem.pu8VirAddr)
        return MVE_ERR_NOT_ALLOCATED;

    memory = (struct equalize_memory *)pstEqualizeHistCtrl->stMem.pu8VirAddr;
    pixels = pstSrc->u16Width * pstSrc->u16Height;
    src    = pstSrc->apu8VirAddr[0];
    dst    = pstDst->apu8VirAddr[0];

    count_pixels(memory->histogram, src, pixels);
    build_map(memory, accumulate(memory->histogram), pixels);
    for (i = 0; i < pixels; i++)
        dst[i] = memory->map[src[i]];
    return MVE_OK;
}

MI_S32 MI_MVE_EqualizeHist(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_EqualizeHistCtrl_t *pstEqualizeHistCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t *  images[] = {pstSrc, pstDst};
    struct mve_packed packed;
    MI_S32            ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    ret = mve_pack(&packed, images, 2);
    if (ret)
        return ret;
    ret = MI_MVE_EqualizeHist_PureC(mve, images[0], images[1], pstEqualizeHistCtrl, bInstant);
    mve_unpack(&packed, 1);
    return ret;
}
