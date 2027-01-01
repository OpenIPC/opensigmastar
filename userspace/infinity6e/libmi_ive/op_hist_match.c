#include <stdlib.h>
#include <string.h>

#include "mve_extra.h"

#define LEVELS     256
#define MAX_PLANES 3
#define FAR        999999

struct match_plane
{
    MI_U32 src1[LEVELS];
    MI_U32 src2[LEVELS];
    MI_U8  map1[LEVELS];
    MI_U8  map2[LEVELS];
};

static void accumulate(MI_U32 *hist)
{
    int i;

    for (i = 1; i < LEVELS; i++)
        hist[i] += hist[i - 1];
}

static MI_S32 plane_histogram(struct mve_handle *mve, const MI_IVE_Image_t *image, int plane, MI_PHY phys, MI_U32 *hist)
{
    MI_IVE_Image_t      gray   = *image;
    MI_IVE_DstMemInfo_t memory = {.phyPhyAddr = phys, .pu8VirAddr = (MI_U8 *)hist, .u32Size = LEVELS * sizeof(*hist)};
    MI_S32              ret;

    gray.eType          = E_MI_IVE_IMAGE_TYPE_U8C1;
    gray.aphyPhyAddr[0] = image->aphyPhyAddr[plane];
    gray.apu8VirAddr[0] = image->apu8VirAddr[plane];
    if (plane && image->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR)
    {
        gray.azu16Stride[0] /= 2;
        gray.u16Width /= 2;
        if (image->eType == E_MI_IVE_IMAGE_TYPE_YUV420P)
            gray.u16Height /= 2;
    }
    ret = MI_MVE_Hist(mve, &gray, &memory, TRUE);
    MI_SYS_FlushInvCache(hist, LEVELS * sizeof(*hist));
    accumulate(hist);
    return ret;
}

static int first_full_level(const MI_U32 *hist)
{
    int level = LEVELS - 1;

    while (level > 0 && hist[level - 1] == hist[LEVELS - 1])
        level--;
    return level;
}

static MI_U32 distance(MI_U32 a, MI_U32 b)
{
    return abs((int)(a - b));
}

static void match(MI_U8 *map, const MI_U32 *from, const MI_U32 *to)
{
    int last = first_full_level(to), level = 0, i;

    for (i = 0; i < LEVELS; i++)
    {
        MI_U32 best = FAR;

        if (!from[i])
            continue;
        if (distance(to[level], from[i]) <= best)
        {
            best = distance(to[level], from[i]);
            while (level < last && distance(to[level + 1], from[i]) <= best)
                best = distance(to[++level], from[i]);
        }
        map[i] = level;
    }
}

static MI_S32 match_average(struct mve_handle *mve, struct match_plane *planes, int count)
{
    MI_U32 *average = mve_scratch(mve, count * LEVELS * sizeof(MI_U32));
    int     i, plane;

    if (!average)
        return MVE_ERR_NO_MEMORY;
    for (plane = 0; plane < count; plane++, average += LEVELS)
    {
        for (i = 0; i < LEVELS; i++)
            average[i] = (planes[plane].src1[i] + planes[plane].src2[i]) >> 1;
        match(planes[plane].map2, planes[plane].src2, average);
        match(planes[plane].map1, planes[plane].src1, average);
    }
    return MVE_OK;
}

static int plane_count(MI_IVE_ImageType_e type)
{
    switch (type)
    {
    case E_MI_IVE_IMAGE_TYPE_U8C1:
        return 1;
    case E_MI_IVE_IMAGE_TYPE_YUV420P:
    case E_MI_IVE_IMAGE_TYPE_YUV422P:
    case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
        return MAX_PLANES;
    default:
        return 0;
    }
}

MI_S32 MI_MVE_ImageHistMatch(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                             MVE_IVE_HistMatchCtrl_t *pstCtrl)
{
    struct match_plane *planes;
    MI_S32              ret = MVE_OK;
    int                 count, i, plane;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc1 || !pstSrc2)
        return MVE_ERR_ILLEGAL_PARAM;
    count = plane_count(pstSrc1->eType);
    if (pstSrc1->eType != pstSrc2->eType || !mve_same_size(pstSrc1, pstSrc2) || !count ||
        pstCtrl->enMode >= E_MVE_IVE_HIST_MATCH_MAX)
    {
        MVE_LOG("images of type %d and %d or mode %d are not supported", pstSrc1->eType, pstSrc2->eType,
                pstCtrl->enMode);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    planes = (struct match_plane *)pstCtrl->stMem.pu8VirAddr;
    for (plane = 0; plane < count; plane++)
    {
        MI_PHY phys = pstCtrl->stMem.phyPhyAddr + plane * sizeof(*planes);

        for (i = 0; i < LEVELS; i++)
            planes[plane].map1[i] = planes[plane].map2[i] = i;
        ret |= plane_histogram(mve, pstSrc1, plane, phys, planes[plane].src1);
        ret |= plane_histogram(mve, pstSrc2, plane, phys + sizeof(planes->src1), planes[plane].src2);
    }
    if (ret)
        return ret;

    if (pstCtrl->enMode == E_MVE_IVE_HIST_MATCH_AVERAGE)
        ret = match_average(mve, planes, count);
    for (plane = 0; !ret && plane < count; plane++)
    {
        if (pstCtrl->enMode == E_MVE_IVE_HIST_MATCH_DST_TO_SRC)
            match(planes[plane].map2, planes[plane].src2, planes[plane].src1);
        else if (pstCtrl->enMode == E_MVE_IVE_HIST_MATCH_SRC_TO_DST)
            match(planes[plane].map1, planes[plane].src1, planes[plane].src2);
        MI_SYS_FlushInvCache(planes[plane].map1, sizeof(planes->map1));
        MI_SYS_FlushInvCache(planes[plane].map2, sizeof(planes->map2));
    }
    return ret;
}
