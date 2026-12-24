#include <string.h>

#include "mve_extra.h"

#define ALIGNMENT 16

struct box_table
{
    const MI_U32 *sums;
    int           stride;
};

static int align_width(int width)
{
    return (width + ALIGNMENT - 1) & -ALIGNMENT;
}

static int log2_floor(MI_U32 value)
{
    int shift = 0;

    while (value >>= 1)
        shift++;
    return shift;
}

static MI_S32 check(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, const MI_IVE_MemInfo_t *memory, int block)
{
    int    width  = align_width(src->u16Width);
    int    shift  = log2_floor(block);
    MI_U32 needed = (src->u16Height + 1) * (width + ALIGNMENT) * sizeof(MI_U32);

    if (memory->u32Size < needed)
    {
        MVE_LOG("%u bytes are too few for the integral image, it needs %u", memory->u32Size, needed);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (!block || dst->u16Height != src->u16Height >> shift || dst->u16Width != src->u16Width >> shift)
    {
        MVE_LOG("%dx%d output does not fit %dx%d input and block size %d", dst->u16Width, dst->u16Height, src->u16Width,
                src->u16Height, block);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (dst->u16Width * block > width ||
        (dst->u16Height && ((dst->u16Height - 1) << shift) + block > src->u16Height))
    {
        MVE_LOG("blocks of %d pixels leave the image", block);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (!memory->pu8VirAddr || mve_lacks_data(dst, 1))
        return MVE_ERR_NOT_ALLOCATED;
    return MVE_OK;
}

static MI_S32 integrate(struct mve_handle *mve, MI_IVE_Image_t *src, const MI_IVE_MemInfo_t *memory,
                        struct box_table *table)
{
    MI_IVE_IntegCtrl_t ctrl   = {E_MI_IVE_INTEG_OUT_CTRL_SUM};
    int                width  = align_width(src->u16Width);
    int                stride = width + ALIGNMENT;
    MI_U32             offset = (stride + ALIGNMENT) * sizeof(MI_U32);
    MI_IVE_Image_t     sums   = {
        .eType          = E_MI_IVE_IMAGE_TYPE_U32C1,
        .aphyPhyAddr[0] = memory->phyPhyAddr + offset,
        .apu8VirAddr[0] = memory->pu8VirAddr + offset,
        .azu16Stride[0] = stride,
        .u16Width       = width,
        .u16Height      = src->u16Height,
    };
    MI_U32 *first = (MI_U32 *)sums.apu8VirAddr[0];
    MI_S32  ret;
    int     y;

    ret = MI_MVE_Integ(mve, src, &sums, &ctrl, TRUE);
    if (ret)
    {
        MVE_LOG("integral image failed: 0x%x", ret);
        return ret;
    }
    MI_SYS_FlushInvCache(first, src->u16Height * stride * sizeof(MI_U32));

    memset(first - stride - 1, 0, (src->u16Width + 1) * sizeof(MI_U32));
    for (y = -1; y < src->u16Height; y++)
        first[y * stride - 1] = 0;
    table->sums   = first;
    table->stride = stride;
    return MVE_OK;
}

static void average(const struct box_table *table, const MI_IVE_Image_t *dst, int block)
{
    int shift = log2_floor(block);
    int x, y;

    for (y = 0; y < dst->u16Height; y++)
    {
        const MI_U32 *above = table->sums + ((y << shift) - 1) * table->stride - 1;
        const MI_U32 *last  = above + block * table->stride;
        MI_U8 *       out   = dst->apu8VirAddr[0] + y * dst->azu16Stride[0];

        for (x = 0; x < dst->u16Width; x++)
        {
            int left  = x * block;
            int right = left + block;

            out[x] = (last[right] - last[left] - above[right] + above[left]) >> shift >> shift;
        }
    }
}

MI_S32 MI_MVE_ImageBoxAvg(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_MemInfo_t *pstMem, const MI_U16 *pu16BlockSize)
{
    struct box_table table;
    MI_S32           ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstDst || !pstMem || !pu16BlockSize)
        return MVE_ERR_NOT_ALLOCATED;
    ret = check(pstSrc, pstDst, pstMem, *pu16BlockSize);
    if (!ret)
        ret = integrate(mve, pstSrc, pstMem, &table);
    if (!ret)
        average(&table, pstDst, *pu16BlockSize);
    return ret;
}
