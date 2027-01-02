#include "mve_extra.h"

#define FOREGROUND 255
#define MARKED     1
#define MAX_LENGTH 100

struct run_limits
{
    int shortest;
    int longest;
};

static int are_valid(const struct run_limits *limits)
{
    return limits->shortest >= 1 && limits->shortest <= MAX_LENGTH && limits->longest >= 1 &&
           limits->longest <= MAX_LENGTH;
}

static void clear_run(MI_U8 *start, int step, int length, const struct run_limits *limits)
{
    if (length >= limits->shortest && length <= limits->longest)
        return;
    while (length-- > 0)
    {
        *start = 0;
        start += step;
    }
}

static void filter_line(MI_U8 *line, int step, int count, const struct run_limits *limits)
{
    int length = 0;
    int i;

    for (i = 0; i < count; i++)
    {
        MI_U8 *pixel = line + i * step;

        if (*pixel == FOREGROUND)
        {
            length++;
            continue;
        }
        if (*pixel == MARKED)
            *pixel = FOREGROUND;
        clear_run(pixel - length * step, step, length, limits);
        length = 0;
    }
    clear_run(line + (count - length) * step, step, length, limits);
}

static MI_S32 check(const MI_IVE_Image_t *image, const struct run_limits *limits)
{
    if (!image)
        return MVE_ERR_NOT_ALLOCATED;
    if (image->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!are_valid(limits))
    {
        MVE_LOG("run length limits %d and %d must be between 1 and %d", limits->shortest, limits->longest, MAX_LENGTH);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    return mve_lacks_data(image, 1) ? MVE_ERR_NOT_ALLOCATED : MVE_OK;
}

MI_S32 MI_MVE_NoiseRemoveHor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst,
                             MVE_IVE_NoiseRemoveHorCtrl_t *pstNoiseRemoveHorCtrl, MI_BOOL bInstant)
{
    struct run_limits limits;
    MI_S32            ret;
    int               y;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    if (!pstNoiseRemoveHorCtrl)
        return MVE_ERR_NOT_ALLOCATED;
    limits.shortest = pstNoiseRemoveHorCtrl->u8HorThr;
    limits.longest  = pstNoiseRemoveHorCtrl->u8HorThrMax;
    mve_image_to_cpu(pstSrcDst);
    ret = check(pstSrcDst, &limits);
    for (y = 0; !ret && y < pstSrcDst->u16Height; y++)
        filter_line(pstSrcDst->apu8VirAddr[0] + y * pstSrcDst->azu16Stride[0], 1, pstSrcDst->u16Width, &limits);
    mve_mark_cpu(pstSrcDst);
    return ret;
}

MI_S32 MI_MVE_NoiseRemoveVer(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst,
                             MVE_IVE_NoiseRemoveVerCtrl_t *pstNoiseRemoveVerCtrl, MI_BOOL bInstant)
{
    struct run_limits limits;
    MI_S32            ret;
    int               x;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    if (!pstNoiseRemoveVerCtrl)
        return MVE_ERR_NOT_ALLOCATED;
    limits.shortest = pstNoiseRemoveVerCtrl->u8VerThr;
    limits.longest  = pstNoiseRemoveVerCtrl->u8VerThrMax;
    mve_image_to_cpu(pstSrcDst);
    ret = check(pstSrcDst, &limits);
    for (x = 0; !ret && x < pstSrcDst->u16Width; x++)
        filter_line(pstSrcDst->apu8VirAddr[0] + x, pstSrcDst->azu16Stride[0], pstSrcDst->u16Height, &limits);
    mve_mark_cpu(pstSrcDst);
    return ret;
}
