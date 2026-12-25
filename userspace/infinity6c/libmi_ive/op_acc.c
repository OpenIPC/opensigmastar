#include <string.h>

#include "mve_extra.h"

#define VECTOR_SIZE 16
#define PLANES      3

struct acc_layout
{
    MI_U8 half_bytes[PLANES];
    MI_U8 half_rows[PLANES];
    MI_U8 pixel_size;
};

static const struct acc_layout layouts[] = {
    [E_MI_IVE_IMAGE_TYPE_U8C1]          = {{2}, {2}, 1},
    [E_MI_IVE_IMAGE_TYPE_S8C1]          = {{2}, {2}, 1},
    [E_MI_IVE_IMAGE_TYPE_YUV420SP]      = {{2, 2}, {2, 1}, 1},
    [E_MI_IVE_IMAGE_TYPE_YUV422SP]      = {{2, 2}, {2, 1}, 1},
    [E_MI_IVE_IMAGE_TYPE_YUV420P]       = {{4}, {2}, 2},
    [E_MI_IVE_IMAGE_TYPE_YUV422P]       = {{3}, {2}, 2},
    [E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE]  = {{4}, {2}, 2},
    [E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR]   = {{2, 2}, {2, 2}, 1},
    [E_MI_IVE_IMAGE_TYPE_S16C1]         = {{4}, {2}, 2},
    [E_MI_IVE_IMAGE_TYPE_U16C1]         = {{4}, {2}, 2},
    [E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE]  = {{6}, {2}, 3},
    [E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR]   = {{2, 2, 2}, {2, 2, 2}, 1},
    [E_MI_IVE_IMAGE_TYPE_S32C1]         = {{8}, {2}, 4},
    [E_MI_IVE_IMAGE_TYPE_U32C1]         = {{8}, {2}, 4},
    [E_MI_IVE_IMAGE_TYPE_S64C1]         = {{16}, {2}, 8},
    [E_MI_IVE_IMAGE_TYPE_U64C1]         = {{16}, {2}, 8},
    [E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21] = {{0}},
    [E_MI_IVE_IMAGE_TYPE_MAX]           = {{0}},
    [E_MI_IVE_IMAGE_TYPE_MAX + 1]       = {{8}, {2}, 4},
    [E_MI_IVE_IMAGE_TYPE_MAX + 2]       = {{16}, {2}, 8},
};

struct acc_plane
{
    const MI_U8 *src0;
    const MI_U8 *src1;
    MI_U8 *      dst;
    MI_U32       bytes;
    MI_U32       rows;
    MI_U32       step;
};

static const struct acc_layout *find_layout(const MI_IVE_Image_t *image)
{
    MI_U32 type = image->eType;

    if (type >= sizeof(layouts) / sizeof(layouts[0]) || !layouts[type].half_bytes[0])
        return NULL;
    return &layouts[type];
}

static int same_shape(const MI_IVE_Image_t *a, const MI_IVE_Image_t *b)
{
    return mve_same_size(a, b) && a->azu16Stride[0] == b->azu16Stride[0] && a->eType == b->eType;
}

static void combine(const struct acc_plane *p, MI_U32 offset, MI_U32 count, MVE_IVE_AccMode_e mode)
{
    const MI_U8 *src0 = p->src0 + offset;
    const MI_U8 *src1 = p->src1 + offset;
    MI_U8 *      dst  = p->dst + offset;
    MI_U32       i;

    switch (mode)
    {
    case E_MI_IVE_ACC_MODE_INCREASE:
        for (i = 0; i < count; i++)
            dst[i] = src0[i] + src1[i];
        break;
    case E_MI_IVE_ACC_MODE_DECREASE:
        for (i = 0; i < count; i++)
            dst[i] = src0[i] - src1[i];
        break;
    default:
        for (i = 0; i < count; i++)
            dst[i] = src0[i] + (src1[i] & 1);
        break;
    }
}

static void accumulate_plane(const struct acc_plane *p, MVE_IVE_AccMode_e mode)
{
    MI_U32 whole = (p->bytes - 1) & -VECTOR_SIZE;
    MI_U32 y;

    for (y = 0; y < p->rows; y++)
    {
        MI_U32 row      = y * p->step;
        MI_U32 end      = row + p->bytes;
        MI_U32 restored = end > VECTOR_SIZE ? end - VECTOR_SIZE : 0;

        combine(p, row, whole, mode);
        if (restored < row + whole)
            memmove(p->dst + restored, p->src0 + restored, row + whole - restored);
        combine(p, row + whole, p->bytes - whole, mode);
    }
}

static MI_S32 accumulate(struct mve_handle *mve, MI_IVE_SrcImage_t *src0, MI_IVE_SrcImage_t *src1,
                         MI_IVE_DstImage_t *dst, const MVE_IVE_AccCtrl_t *ctrl)
{
    const struct acc_layout *layout;
    MI_U32                   padding;
    int                      i;

    if (!src0 || !src1 || !dst || !ctrl)
        return MVE_ERR_NOT_ALLOCATED;
    if ((MI_U32)ctrl->enMode >= E_MI_IVE_ACC_MODE_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    layout = find_layout(src0);
    if (!layout || !same_shape(src0, src1) || !same_shape(src0, dst))
        return MVE_ERR_ILLEGAL_PARAM;

    padding = (src0->azu16Stride[0] - src0->u16Width) * layout->pixel_size;
    for (i = 0; i < PLANES; i++)
    {
        struct acc_plane plane = {
            .src0  = src0->apu8VirAddr[i],
            .src1  = src1->apu8VirAddr[i],
            .dst   = dst->apu8VirAddr[i],
            .bytes = layout->half_bytes[i] * src0->u16Width >> 1,
            .rows  = layout->half_rows[i] * src0->u16Height >> 1,
        };

        plane.step = plane.bytes + padding;
        if (!plane.bytes || !plane.rows)
            continue;
        if (!plane.src0 || !plane.src1 || !plane.dst)
            return MVE_ERR_NOT_ALLOCATED;
        accumulate_plane(&plane, ctrl->enMode);
    }
    return MVE_OK;
}

MI_S32 MI_MVE_Acc(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc0, MI_IVE_SrcImage_t *pstSrc1,
                  MI_IVE_DstImage_t *pstDst, MVE_IVE_AccCtrl_t *pstAccCtrl, MI_BOOL bInstant)
{
    MI_S32 ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    mve_image_to_cpu(pstSrc0);
    mve_image_to_cpu(pstSrc1);
    ret = accumulate(mve, pstSrc0, pstSrc1, pstDst, pstAccCtrl);
    mve_mark_cpu(pstDst);
    return ret;
}
