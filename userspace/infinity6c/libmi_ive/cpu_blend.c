#include "cpu.h"

CPU_INLINE uint8x8_t blend_eight(uint8x8_t front, uint8x8_t back, uint8x8_t alpha)
{
    uint16x8_t sum = vmlal_u8(vmull_u8(front, alpha), back, vmvn_u8(alpha));

    return vaddhn_u16(sum, vsraq_n_u16(vdupq_n_u16(1), sum, 8));
}

CPU_INLINE uint8x16_t blend(uint8x16_t front, uint8x16_t back, uint8x16_t alpha)
{
    return vcombine_u8(blend_eight(vget_low_u8(front), vget_low_u8(back), vget_low_u8(alpha)),
                       blend_eight(vget_high_u8(front), vget_high_u8(back), vget_high_u8(alpha)));
}

CPU_INLINE void blend_block(MI_U8 *dst, const MI_U8 *front, const MI_U8 *back, const MI_U8 *alpha, int x, int count)
{
    cpu_store_u8(dst + x, blend(cpu_load_u8(front + x, count), cpu_load_u8(back + x, count), cpu_load_u8(alpha + x, count)), count);
}

static void blend_row(MI_U8 *dst, const MI_U8 *front, const MI_U8 *back, const MI_U8 *alpha, int count)
{
    int x;

    CPU_FOR_BLOCKS(x, 0, count, blend_block, dst, front, back, alpha);
}

static void blend_row_packed(MI_U8 *dst, const MI_U8 *front, const MI_U8 *back, const MI_U8 *alpha, int count)
{
    int x, i;

    for (x = 0; x + CPU_VECTOR <= count; x += CPU_VECTOR)
    {
        uint8x16x3_t over = vld3q_u8(front + 3 * x), under = vld3q_u8(back + 3 * x), out;
        uint8x16_t weight = vld1q_u8(alpha + x);

        for (i = 0; i < 3; i++)
            out.val[i] = blend(over.val[i], under.val[i], weight);
        vst3q_u8(dst + 3 * x, out);
    }
    for (; x < count; x++)
        for (i = 3 * x; i < 3 * x + 3; i++)
        {
            MI_U32 sum = front[i] * alpha[x] + back[i] * (255 - alpha[x]);

            dst[i] = (sum + 1 + (sum >> 8)) >> 8;
        }
}

static int can_blend(MI_IVE_ImageType_e type)
{
    switch (type)
    {
    case E_MI_IVE_IMAGE_TYPE_U8C1:
    case E_MI_IVE_IMAGE_TYPE_YUV420SP:
    case E_MI_IVE_IMAGE_TYPE_YUV422SP:
    case E_MI_IVE_IMAGE_TYPE_YUV420P:
    case E_MI_IVE_IMAGE_TYPE_YUV422P:
    case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
    case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
        return 1;
    default:
        return 0;
    }
}

static MI_IVE_Image_t weights_view(const MI_IVE_Image_t *alpha)
{
    MI_IVE_Image_t view = *alpha;

    if (view.eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE || view.eType == E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR)
        view.eType = E_MI_IVE_IMAGE_TYPE_U8C1;
    return view;
}

MI_S32 mve_cpu_alphablending(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst)
{
    MI_IVE_Image_t weights = weights_view(pstAlpha);
    const MI_IVE_Image_t *inputs[3] = {pstSrc1, pstSrc2, &weights};
    struct cpu_plane planes[3][3], out[3];
    void *memory[3] = {NULL, NULL, NULL};
    MI_IVE_Image_t copies[3];
    MI_S32 ret = MVE_OK;
    int count, i;
    MI_U32 y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_same_size(pstSrc1, pstSrc2) || !cpu_same_size(pstSrc1, pstAlpha) || !cpu_same_size(pstSrc1, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if (pstSrc1->eType != pstSrc2->eType || pstSrc1->eType != pstDst->eType || pstSrc1->eType != pstAlpha->eType || !can_blend(pstSrc1->eType))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!cpu_image_has_memory(pstSrc1) || !cpu_image_has_memory(pstSrc2) || !cpu_image_has_memory(&weights) || !cpu_image_has_memory(pstDst))
        return MVE_ERR_NULL_PTR;

    count = cpu_image_planes(pstDst, out);
    for (i = 0; i < 3 && !ret; i++)
    {
        ret = cpu_image_detach(&copies[i], inputs[i], pstDst, &memory[i]);
        if (!ret)
            cpu_image_planes(&copies[i], planes[i]);
    }
    for (i = count - 1; i >= 0 && !ret; i--)
    {
        const struct cpu_plane *front = &planes[0][i], *back = &planes[1][i];
        const struct cpu_plane *alpha = &planes[2][weights.eType == E_MI_IVE_IMAGE_TYPE_U8C1 ? 0 : i];

        for (y = 0; y < out[i].rows; y++)
        {
            MI_U8 *row = out[i].data + y * out[i].stride;

            if (pstDst->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE)
                blend_row_packed(row, front->data + y * front->stride, back->data + y * back->stride, alpha->data + y * alpha->stride, pstDst->u16Width);
            else
                blend_row(row, front->data + y * front->stride, back->data + y * back->stride, alpha->data + y * alpha->stride, out[i].row_bytes);
        }
    }
    for (i = 0; i < 3; i++)
        free(memory[i]);
    return ret;
}
