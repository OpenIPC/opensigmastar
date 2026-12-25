#include "cpu.h"

#define ADD_MODE_CEIL_FIRST E_MI_IVE_ADD_MODE_MAX

enum logic
{
    LOGIC_AND,
    LOGIC_OR,
    LOGIC_XOR,
};

CPU_INLINE void logic_block(MI_U8 *dst, const MI_U8 *a, const MI_U8 *b, enum logic operation, int count)
{
    uint8x16_t left = cpu_load_u8(a, count), right = cpu_load_u8(b, count);

    cpu_store_u8(dst, operation == LOGIC_AND ? vandq_u8(left, right) : operation == LOGIC_OR ? vorrq_u8(left, right) : veorq_u8(left, right), count);
}

CPU_INLINE void logic_row(MI_U8 *dst, const MI_U8 *a, const MI_U8 *b, int count, enum logic operation)
{
    for (; count >= CPU_VECTOR; count -= CPU_VECTOR, dst += CPU_VECTOR, a += CPU_VECTOR, b += CPU_VECTOR)
        logic_block(dst, a, b, operation, CPU_VECTOR);
    if (count)
        logic_block(dst, a, b, operation, count);
}

static MI_S32 detach_pair(MI_IVE_Image_t copy[2], const MI_IVE_Image_t *first, const MI_IVE_Image_t *second, const MI_IVE_Image_t *dst, void *memory[2])
{
    MI_S32 ret;

    ret = cpu_image_detach(&copy[0], first, dst, &memory[0]);
    if (ret)
        return ret;
    ret = cpu_image_detach(&copy[1], second, dst, &memory[1]);
    if (ret)
        free(memory[0]);
    return ret;
}

static MI_S32 combine(struct mve_handle *mve, const MI_IVE_Image_t *first, const MI_IVE_Image_t *second, MI_IVE_Image_t *dst, enum logic operation)
{
    struct cpu_plane a[3], b[3], out[3];
    MI_IVE_Image_t src[2];
    void *memory[2];
    MI_S32 ret;
    int planes, i;
    MI_U32 y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_same_size(first, second) || !cpu_same_size(first, dst) || first->eType != second->eType || first->eType != dst->eType)
        return MVE_ERR_ILLEGAL_PARAM;
    if ((MI_U32)first->eType >= E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!cpu_image_has_memory(first) || !cpu_image_has_memory(second) || !cpu_image_has_memory(dst))
        return MVE_ERR_NULL_PTR;

    ret = detach_pair(src, first, second, dst, memory);
    if (ret)
        return ret;
    planes = cpu_image_planes(&src[0], a);
    cpu_image_planes(&src[1], b);
    cpu_image_planes(dst, out);
    for (i = 0; i < planes; i++)
        for (y = 0; y < out[i].rows; y++)
        {
            MI_U8 *row = out[i].data + y * out[i].stride;
            const MI_U8 *row_a = a[i].data + y * a[i].stride;
            const MI_U8 *row_b = b[i].data + y * b[i].stride;

            if (operation == LOGIC_AND)
                logic_row(row, row_a, row_b, out[i].row_bytes, LOGIC_AND);
            else if (operation == LOGIC_OR)
                logic_row(row, row_a, row_b, out[i].row_bytes, LOGIC_OR);
            else
                logic_row(row, row_a, row_b, out[i].row_bytes, LOGIC_XOR);
        }
    free(memory[0]);
    free(memory[1]);
    return MVE_OK;
}

MI_S32 mve_cpu_and(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst)
{
    return combine(mve, pstSrc1, pstSrc2, pstDst, LOGIC_AND);
}

MI_S32 mve_cpu_or(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst)
{
    return combine(mve, pstSrc1, pstSrc2, pstDst, LOGIC_OR);
}

MI_S32 mve_cpu_xor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst)
{
    return combine(mve, pstSrc1, pstSrc2, pstDst, LOGIC_XOR);
}

CPU_INLINE void subtract_block(MI_U8 *dst, const MI_U8 *a, const MI_U8 *b, int absolute, int count)
{
    uint8x16_t left = cpu_load_u8(a, count), right = cpu_load_u8(b, count);

    cpu_store_u8(dst, absolute ? vabdq_u8(left, right) : vhsubq_u8(left, right), count);
}

CPU_INLINE void subtract_row(MI_U8 *dst, const MI_U8 *a, const MI_U8 *b, int count, int absolute)
{
    for (; count >= CPU_VECTOR; count -= CPU_VECTOR, dst += CPU_VECTOR, a += CPU_VECTOR, b += CPU_VECTOR)
        subtract_block(dst, a, b, absolute, CPU_VECTOR);
    if (count)
        subtract_block(dst, a, b, absolute, count);
}

MI_S32 mve_cpu_sub(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstSubCtrl)
{
    int absolute = pstSubCtrl->eMode == E_MI_IVE_SUB_MODE_ABS;
    struct cpu_plane first, second, out;
    void *first_memory, *second_memory;
    MI_S32 ret;
    MI_U32 y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if ((MI_U32)pstSubCtrl->eMode >= E_MI_IVE_SUB_MODE_MAX || pstSrc1->eType != E_MI_IVE_IMAGE_TYPE_U8C1 ||
        pstDst->eType != (absolute ? E_MI_IVE_IMAGE_TYPE_U8C1 : E_MI_IVE_IMAGE_TYPE_S8C1) ||
        !cpu_same_size(pstSrc1, pstSrc2) || !cpu_same_size(pstSrc1, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc1->apu8VirAddr[0] || !pstSrc2->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    first = cpu_pixel_plane(pstSrc1, 1);
    second = cpu_pixel_plane(pstSrc2, 1);
    out = cpu_pixel_plane(pstDst, 1);
    ret = cpu_plane_detach(&first, &out, 1, &first_memory);
    if (ret)
        return ret;
    ret = cpu_plane_detach(&second, &out, 1, &second_memory);
    for (y = 0; y < out.rows && !ret; y++)
    {
        MI_U8 *row = out.data + y * out.stride;
        const MI_U8 *row_a = first.data + y * first.stride;
        const MI_U8 *row_b = second.data + y * second.stride;

        if (absolute)
            subtract_row(row, row_a, row_b, out.row_bytes, 1);
        else
            subtract_row(row, row_a, row_b, out.row_bytes, 0);
    }
    free(first_memory);
    free(second_memory);
    return ret;
}

CPU_INLINE uint16x8x2_t load_u16(const MI_U8 *src, int count)
{
    uint16x8x2_t pixels;

    pixels.val[0] = vreinterpretq_u16_u8(cpu_load_u8(src, CPU_MIN(count, 8) * 2));
    pixels.val[1] = vreinterpretq_u16_u8(count > 8 ? cpu_load_u8(src + 16, (count - 8) * 2) : vdupq_n_u8(0));
    return pixels;
}

CPU_INLINE void add_block_u8(MI_U8 *dst, const MI_U8 *a, const MI_U8 *b, uint8x8_t weight_a, uint8x8_t weight_b, MI_U32 mode, int x, int count)
{
    uint8x16_t left = cpu_load_u8(a + x, count), right = cpu_load_u8(b + x, count), out;
    uint16x8_t low = vmlal_u8(vmull_u8(vget_low_u8(left), weight_a), vget_low_u8(right), weight_b);
    uint16x8_t high = vmlal_u8(vmull_u8(vget_high_u8(left), weight_a), vget_high_u8(right), weight_b);

    if (mode == E_MI_IVE_ADD_MODE_ROUNDING)
        out = vcombine_u8(vrshrn_n_u16(low, 8), vrshrn_n_u16(high, 8));
    else
        out = vcombine_u8(vshrn_n_u16(low, 8), vshrn_n_u16(high, 8));
    if (mode == ADD_MODE_CEIL_FIRST)
        out = vsubq_u8(out, vcltq_u8(right, left));
    cpu_store_u8(dst + x, out, count);
}

CPU_INLINE uint16x8_t add_weighted_u16(uint16x8_t left, uint16x8_t right, uint16x4_t weight_a, uint16x4_t weight_b, MI_U32 mode)
{
    uint32x4_t low = vmlal_u16(vmull_u16(vget_low_u16(left), weight_a), vget_low_u16(right), weight_b);
    uint32x4_t high = vmlal_u16(vmull_u16(vget_high_u16(left), weight_a), vget_high_u16(right), weight_b);
    uint16x8_t out;

    if (mode == E_MI_IVE_ADD_MODE_ROUNDING)
        return vcombine_u16(vrshrn_n_u32(low, 16), vrshrn_n_u32(high, 16));
    out = vcombine_u16(vshrn_n_u32(low, 16), vshrn_n_u32(high, 16));
    return mode == ADD_MODE_CEIL_FIRST ? vsubq_u16(out, vcltq_u16(right, left)) : out;
}

CPU_INLINE void add_block_u16(MI_U8 *dst, const MI_U8 *a, const MI_U8 *b, uint16x4_t weight_a, uint16x4_t weight_b, MI_U32 mode, int x, int count)
{
    uint16x8x2_t left = load_u16(a + 2 * x, count), right = load_u16(b + 2 * x, count), out;

    out.val[0] = add_weighted_u16(left.val[0], right.val[0], weight_a, weight_b, mode);
    out.val[1] = add_weighted_u16(left.val[1], right.val[1], weight_a, weight_b, mode);
    cpu_store_u16(dst + 2 * x, out, count);
}

CPU_INLINE void add_row(MI_U8 *dst, const MI_U8 *a, const MI_U8 *b, int count, MI_U16 weight_a, MI_U16 weight_b, MI_U32 mode, int is_wide)
{
    uint8x8_t byte_a = vdup_n_u8(weight_a >> 8), byte_b = vdup_n_u8(weight_b >> 8);
    uint16x4_t half_a = vdup_n_u16(weight_a), half_b = vdup_n_u16(weight_b);
    int x;

    if (is_wide)
        CPU_FOR_BLOCKS(x, 0, count, add_block_u16, dst, a, b, half_a, half_b, mode);
    else
        CPU_FOR_BLOCKS(x, 0, count, add_block_u8, dst, a, b, byte_a, byte_b, mode);
}

MI_S32 mve_cpu_add(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstAddCtrl)
{
    MI_U32 mode = pstAddCtrl->eMode;
    MI_U16 weight_a = pstAddCtrl->u0q16X, weight_b = pstAddCtrl->u0q16Y;
    int is_wide = pstDst->eType == E_MI_IVE_IMAGE_TYPE_U16C1;
    struct cpu_plane a[3], b[3], out[3];
    MI_IVE_Image_t src[2];
    void *memory[2];
    MI_S32 ret;
    int y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (weight_a + weight_b != 0x10000 || mode > ADD_MODE_CEIL_FIRST)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!cpu_same_size(pstSrc1, pstSrc2) || !cpu_same_size(pstSrc1, pstDst) || pstSrc1->eType != pstSrc2->eType || pstSrc1->eType != pstDst->eType)
        return MVE_ERR_ILLEGAL_PARAM;
    if (pstSrc1->eType != E_MI_IVE_IMAGE_TYPE_U8C1 && pstSrc1->eType != E_MI_IVE_IMAGE_TYPE_U16C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc1->apu8VirAddr[0] || !pstSrc2->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    ret = detach_pair(src, pstSrc1, pstSrc2, pstDst, memory);
    if (ret)
        return ret;
    cpu_image_planes(&src[0], a);
    cpu_image_planes(&src[1], b);
    cpu_image_planes(pstDst, out);
    for (y = 0; y < pstDst->u16Height; y++)
    {
        MI_U8 *row = out[0].data + y * out[0].stride;
        const MI_U8 *row_a = a[0].data + y * a[0].stride;
        const MI_U8 *row_b = b[0].data + y * b[0].stride;

        if (mode == E_MI_IVE_ADD_MODE_ROUNDING)
            add_row(row, row_a, row_b, pstDst->u16Width, weight_a, weight_b, E_MI_IVE_ADD_MODE_ROUNDING, is_wide);
        else if (mode == ADD_MODE_CEIL_FIRST)
            add_row(row, row_a, row_b, pstDst->u16Width, weight_a, weight_b, ADD_MODE_CEIL_FIRST, is_wide);
        else
            add_row(row, row_a, row_b, pstDst->u16Width, weight_a, weight_b, E_MI_IVE_ADD_MOD_CLIPPING, is_wide);
    }
    free(memory[0]);
    free(memory[1]);
    return MVE_OK;
}

CPU_INLINE uint8x16_t select_level(uint8x16_t is_dark, uint8x16_t is_bright, uint8x16_t dark, uint8x16_t middle, uint8x16_t bright)
{
    uint8x16_t result = vorrq_u8(vandq_u8(is_dark, dark), vandq_u8(is_bright, bright));

    return vorrq_u8(result, vandq_u8(vceqq_u8(is_dark, is_bright), middle));
}

CPU_INLINE uint8x16_t threshold(uint8x16_t pixels, const MI_IVE_ThreshCtrl_t *ctrl, MI_IVE_ThreshMode_e mode)
{
    uint8x16_t is_dark = vcleq_u8(pixels, vdupq_n_u8(ctrl->u8LowThr));
    uint8x16_t is_bright = vcgtq_u8(pixels, vdupq_n_u8(ctrl->u8HighThr));
    uint8x16_t dark = vdupq_n_u8(ctrl->u8MinVal), middle = vdupq_n_u8(ctrl->u8MidVal), bright = vdupq_n_u8(ctrl->u8MaxVal);

    switch (mode)
    {
    case E_MI_IVE_THRESH_MODE_BINARY:
        return vbslq_u8(is_dark, dark, bright);
    case E_MI_IVE_THRESH_MODE_TRUNC:
        return vbslq_u8(is_dark, pixels, bright);
    case E_MI_IVE_THRESH_MODE_TO_MINVAL:
        return vbslq_u8(is_dark, dark, pixels);
    case E_MI_IVE_THRESH_MODE_MIN_MID_MAX:
        return select_level(is_dark, is_bright, dark, middle, bright);
    case E_MI_IVE_THRESH_MODE_ORI_MID_MAX:
        return select_level(is_dark, is_bright, pixels, middle, bright);
    case E_MI_IVE_THRESH_MODE_MIN_MID_ORI:
        return select_level(is_dark, is_bright, dark, middle, pixels);
    case E_MI_IVE_THRESH_MODE_MIN_ORI_MAX:
        return select_level(is_dark, is_bright, dark, pixels, bright);
    default:
        return select_level(is_dark, is_bright, pixels, middle, pixels);
    }
}

CPU_INLINE void threshold_block(MI_U8 *dst, const MI_U8 *src, const MI_IVE_ThreshCtrl_t *ctrl, MI_IVE_ThreshMode_e mode, int x, int count)
{
    cpu_store_u8(dst + x, threshold(cpu_load_u8(src + x, count), ctrl, mode), count);
}

CPU_INLINE void threshold_row(MI_U8 *dst, const MI_U8 *src, int count, const MI_IVE_ThreshCtrl_t *ctrl, MI_IVE_ThreshMode_e mode)
{
    MI_IVE_ThreshCtrl_t levels = *ctrl;
    int x;

    CPU_FOR_BLOCKS(x, 0, count, threshold_block, dst, src, &levels, mode);
}

MI_S32 mve_cpu_thresh(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshCtrl_t *pstThrCtrl)
{
    struct cpu_plane src, dst;
    void *memory;
    MI_S32 ret;
    MI_U32 y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_same_size(pstSrc, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if ((MI_U32)pstThrCtrl->eMode >= E_MI_IVE_THRESH_MODE_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    if (!pstSrc->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    src = cpu_pixel_plane(pstSrc, 1);
    dst = cpu_pixel_plane(pstDst, 1);
    ret = cpu_plane_detach(&src, &dst, 1, &memory);
    if (ret)
        return ret;
    for (y = 0; y < dst.rows; y++)
    {
        const MI_U8 *in = src.data + y * src.stride;
        MI_U8 *out = dst.data + y * dst.stride;

        switch (pstThrCtrl->eMode)
        {
        case E_MI_IVE_THRESH_MODE_BINARY:
            threshold_row(out, in, dst.row_bytes, pstThrCtrl, E_MI_IVE_THRESH_MODE_BINARY);
            break;
        case E_MI_IVE_THRESH_MODE_TRUNC:
            threshold_row(out, in, dst.row_bytes, pstThrCtrl, E_MI_IVE_THRESH_MODE_TRUNC);
            break;
        case E_MI_IVE_THRESH_MODE_TO_MINVAL:
            threshold_row(out, in, dst.row_bytes, pstThrCtrl, E_MI_IVE_THRESH_MODE_TO_MINVAL);
            break;
        case E_MI_IVE_THRESH_MODE_MIN_MID_MAX:
            threshold_row(out, in, dst.row_bytes, pstThrCtrl, E_MI_IVE_THRESH_MODE_MIN_MID_MAX);
            break;
        case E_MI_IVE_THRESH_MODE_ORI_MID_MAX:
            threshold_row(out, in, dst.row_bytes, pstThrCtrl, E_MI_IVE_THRESH_MODE_ORI_MID_MAX);
            break;
        case E_MI_IVE_THRESH_MODE_MIN_MID_ORI:
            threshold_row(out, in, dst.row_bytes, pstThrCtrl, E_MI_IVE_THRESH_MODE_MIN_MID_ORI);
            break;
        case E_MI_IVE_THRESH_MODE_MIN_ORI_MAX:
            threshold_row(out, in, dst.row_bytes, pstThrCtrl, E_MI_IVE_THRESH_MODE_MIN_ORI_MAX);
            break;
        default:
            threshold_row(out, in, dst.row_bytes, pstThrCtrl, E_MI_IVE_THRESH_MODE_ORI_MID_ORI);
            break;
        }
    }
    free(memory);
    return MVE_OK;
}

CPU_INLINE uint8x16_t narrow_masks(uint16x8_t low, uint16x8_t high)
{
    return vcombine_u8(vmovn_u16(low), vmovn_u16(high));
}

struct wide_threshold
{
    int      is_signed;
    int      keep_middle;
    MI_U16   low;
    MI_U16   high;
    MI_U8    dark;
    MI_U8    middle;
    MI_U8    bright;
};

CPU_INLINE void wide_threshold_block(MI_U8 *dst, const MI_U8 *src, const struct wide_threshold *threshold, int is_signed, int keep_middle, int x, int count)
{
    uint16x8_t low = vdupq_n_u16(threshold->low), high = vdupq_n_u16(threshold->high);
    uint8x16_t middle = vdupq_n_u8(threshold->middle);
    uint16x8x2_t pixels = load_u16(src + 2 * x, count);
    uint16x8_t is_dark[2], is_bright[2];
    int i;

    for (i = 0; i < 2; i++)
        if (is_signed)
        {
            is_dark[i] = vcleq_s16(vreinterpretq_s16_u16(pixels.val[i]), vreinterpretq_s16_u16(low));
            is_bright[i] = vcgtq_s16(vreinterpretq_s16_u16(pixels.val[i]), vreinterpretq_s16_u16(high));
        }
        else
        {
            is_dark[i] = vcleq_u16(pixels.val[i], low);
            is_bright[i] = vcgtq_u16(pixels.val[i], high);
        }
    if (keep_middle && is_signed)
        middle = vcombine_u8(vmovn_u16(pixels.val[0]), vmovn_u16(pixels.val[1]));
    else if (keep_middle)
        middle = vcombine_u8(vshrn_n_u16(pixels.val[0], 8), vshrn_n_u16(pixels.val[1], 8));
    cpu_store_u8(dst + x, select_level(narrow_masks(is_dark[0], is_dark[1]), narrow_masks(is_bright[0], is_bright[1]),
                                       vdupq_n_u8(threshold->dark), middle, vdupq_n_u8(threshold->bright)), count);
}

CPU_INLINE void wide_threshold_row(MI_U8 *dst, const MI_U8 *src, int width, const struct wide_threshold *threshold, int is_signed, int keep_middle)
{
    struct wide_threshold levels = *threshold;
    int x;

    CPU_FOR_BLOCKS(x, 0, width, wide_threshold_block, dst, src, &levels, is_signed, keep_middle);
}

static MI_S32 apply_wide_threshold(const MI_IVE_Image_t *source, const MI_IVE_Image_t *target, const struct wide_threshold *threshold)
{
    struct cpu_plane src = cpu_pixel_plane(source, 2), dst = cpu_pixel_plane(target, 1);
    void *memory;
    MI_S32 ret;
    MI_U32 y;

    if (!src.data || !dst.data)
        return MVE_ERR_NULL_PTR;
    ret = cpu_plane_detach(&src, &dst, 1, &memory);
    if (ret)
        return ret;
    for (y = 0; y < dst.rows; y++)
    {
        const MI_U8 *in = src.data + y * src.stride;
        MI_U8 *out = dst.data + y * dst.stride;

        if (threshold->is_signed && threshold->keep_middle)
            wide_threshold_row(out, in, dst.row_bytes, threshold, 1, 1);
        else if (threshold->is_signed)
            wide_threshold_row(out, in, dst.row_bytes, threshold, 1, 0);
        else if (threshold->keep_middle)
            wide_threshold_row(out, in, dst.row_bytes, threshold, 0, 1);
        else
            wide_threshold_row(out, in, dst.row_bytes, threshold, 0, 0);
    }
    free(memory);
    return MVE_OK;
}

MI_S32 mve_cpu_threshs16(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshS16Ctrl_t *pstThrS16Ctrl)
{
    struct wide_threshold threshold = {
        .is_signed = 1,
        .keep_middle = pstThrS16Ctrl->eMode == E_MI_IVE_THRESH_S16_MODE_S16_TO_S8_MIN_ORI_MAX || pstThrS16Ctrl->eMode == E_MI_IVE_THRESH_S16_MODE_S16_TO_U8_MIN_ORI_MAX,
        .low = pstThrS16Ctrl->s16LowThr,
        .high = pstThrS16Ctrl->s16HighThr,
        .dark = pstThrS16Ctrl->un8MinVal.u8Val,
        .middle = pstThrS16Ctrl->un8MidVal.u8Val,
        .bright = pstThrS16Ctrl->un8MaxVal.u8Val,
    };

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_same_size(pstSrc, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if ((MI_U32)pstThrS16Ctrl->eMode >= E_MI_IVE_THRESH_S16_MODE_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    return apply_wide_threshold(pstSrc, pstDst, &threshold);
}

MI_S32 mve_cpu_threshu16(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstThrU16Ctrl)
{
    struct wide_threshold threshold = {
        .is_signed = 0,
        .keep_middle = pstThrU16Ctrl->eMode == E_MI_IVE_THRESH_U16_MODE_U16_TO_U8_MIN_ORI_MAX,
        .low = pstThrU16Ctrl->u16LowThr,
        .high = pstThrU16Ctrl->u16HighThr,
        .dark = pstThrU16Ctrl->u8MinVal,
        .middle = pstThrU16Ctrl->u8MidVal,
        .bright = pstThrU16Ctrl->u8MaxVal,
    };

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_same_size(pstSrc, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if ((MI_U32)pstThrU16Ctrl->eMode >= E_MI_IVE_THRESH_U16_MODE_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    return apply_wide_threshold(pstSrc, pstDst, &threshold);
}

CPU_INLINE uint8x8_t scale_to_byte(uint16x8_t pixels, MI_U16 ratio, int bias, MI_IVE_16BitTo8BitMode_e mode)
{
    if (mode == E_MI_IVE_16BIT_TO_8BIT_MODE_U16_TO_U8)
    {
        uint16x4_t factor = vdup_n_u16(ratio);
        uint16x4_t low = vqshrn_n_u32(vmull_u16(vget_low_u16(pixels), factor), 8);
        uint16x4_t high = vqshrn_n_u32(vmull_u16(vget_high_u16(pixels), factor), 8);

        return vqshrn_n_u16(vcombine_u16(low, high), 8);
    }
    else
    {
        int16x4_t factor = vdup_n_s16((MI_S16)ratio);
        int32x4_t low = vmull_s16(vget_low_s16(vreinterpretq_s16_u16(pixels)), factor);
        int32x4_t high = vmull_s16(vget_high_s16(vreinterpretq_s16_u16(pixels)), factor);
        int16x8_t rounded;

        if (mode == E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_U8_BIAS)
        {
            int32x4_t offset = vdupq_n_s32(bias * 0x10000);

            return vqshrn_n_u16(vcombine_u16(vqshrun_n_s32(vaddq_s32(low, offset), 8), vqshrun_n_s32(vaddq_s32(high, offset), 8)), 8);
        }
        rounded = vcombine_s16(vqshrn_n_s32(low, 8), vqshrn_n_s32(high, 8));
        if (mode == E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_U8_ABS)
            return vqshrn_n_u16(vreinterpretq_u16_s16(vabsq_s16(rounded)), 8);
        return vreinterpret_u8_s8(vqshrn_n_s16(rounded, 8));
    }
}

CPU_INLINE void scale_block(MI_U8 *dst, const MI_U8 *src, MI_U16 ratio, int bias, MI_IVE_16BitTo8BitMode_e mode, int x, int count)
{
    uint16x8x2_t pixels = load_u16(src + 2 * x, count);

    cpu_store_u8(dst + x, vcombine_u8(scale_to_byte(pixels.val[0], ratio, bias, mode), scale_to_byte(pixels.val[1], ratio, bias, mode)), count);
}

CPU_INLINE void scale_row(MI_U8 *dst, const MI_U8 *src, int width, MI_U16 ratio, int bias, MI_IVE_16BitTo8BitMode_e mode)
{
    int x;

    CPU_FOR_BLOCKS(x, 0, width, scale_block, dst, src, ratio, bias, mode);
}

MI_S32 mve_cpu_16bitto8bit(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_16bitTo8BitCtrl_t *pst16BitTo8BitCtrl)
{
    MI_IVE_16BitTo8BitMode_e mode = pst16BitTo8BitCtrl->eMode;
    MI_U32 denominator = pst16BitTo8BitCtrl->u16Denominator;
    int bias = pst16BitTo8BitCtrl->s8Bias;
    struct cpu_plane src, dst;
    void *memory;
    MI_U16 ratio;
    MI_S32 ret;
    MI_U32 y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if ((MI_U32)mode >= E_MI_IVE_16BIT_TO_8BIT_MODE_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    if (!cpu_same_size(pstSrc, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    src = cpu_pixel_plane(pstSrc, 2);
    dst = cpu_pixel_plane(pstDst, 1);
    ret = cpu_plane_detach(&src, &dst, 1, &memory);
    if (ret)
        return ret;
    ratio = denominator ? (pst16BitTo8BitCtrl->u8Numerator << 16) / denominator : 0;
    for (y = 0; y < dst.rows; y++)
    {
        const MI_U8 *in = src.data + y * src.stride;
        MI_U8 *out = dst.data + y * dst.stride;

        switch (mode)
        {
        case E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_S8:
            scale_row(out, in, dst.row_bytes, ratio, bias, E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_S8);
            break;
        case E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_U8_ABS:
            scale_row(out, in, dst.row_bytes, ratio, bias, E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_U8_ABS);
            break;
        case E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_U8_BIAS:
            scale_row(out, in, dst.row_bytes, ratio, bias, E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_U8_BIAS);
            break;
        default:
            scale_row(out, in, dst.row_bytes, ratio, bias, E_MI_IVE_16BIT_TO_8BIT_MODE_U16_TO_U8);
            break;
        }
    }
    free(memory);
    return MVE_OK;
}

MI_S32 mve_cpu_map(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, const MI_U8 *table, MI_IVE_DstImage_t *pstDst)
{
    int width = CPU_MIN(pstSrc->u16Width, pstDst->u16Width);
    MI_IVE_Image_t src;
    MI_U8 lookup[256];
    void *memory;
    MI_S32 ret;
    int x, y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || pstDst->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!table || !pstSrc->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    memcpy(lookup, table, sizeof(lookup));
    ret = cpu_image_detach(&src, pstSrc, pstDst, &memory);
    if (ret)
        return ret;
    for (y = 0; y < CPU_MIN(src.u16Height, pstDst->u16Height); y++)
    {
        const MI_U8 *in = src.apu8VirAddr[0] + y * src.azu16Stride[0];
        MI_U8 *out = pstDst->apu8VirAddr[0] + y * pstDst->azu16Stride[0];

        for (x = 0; x < width; x++)
            out[x] = lookup[in[x]];
    }
    free(memory);
    return MVE_OK;
}
