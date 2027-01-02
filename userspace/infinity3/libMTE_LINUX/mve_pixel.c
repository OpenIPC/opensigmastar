/* Operations that compute every pixel by itself, for the processor. */
#include "mve_neon.h"

static MI_RET fail_message(struct mve *mve, const char *function, const char *message)
{
    ALGO_ERR("%s\n", message);
    return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
}

/* "low" where the pixel is not above the low limit, "high" where it is above the high one, else "middle". */
NEON_INLINE uint8x16_t select_u8(uint8x16_t not_above, uint8x16_t above, uint8x16_t low, uint8x16_t middle, uint8x16_t high)
{
    uint8x16_t outside = veorq_u8(not_above, above);

    return vorrq_u8(vbicq_u8(middle, outside), vorrq_u8(vandq_u8(not_above, low), vandq_u8(above, high)));
}

NEON_INLINE uint8x8_t select_half(uint8x8_t not_above, uint8x8_t above, uint8x8_t low, uint8x8_t middle, uint8x8_t high)
{
    uint8x8_t outside = veor_u8(not_above, above);

    return vorr_u8(vbic_u8(middle, outside), vorr_u8(vand_u8(not_above, low), vand_u8(above, high)));
}

struct thresh_values
{
    uint8x16_t low_limit, high_limit, min, mid, max;
    int keep_low, keep_middle, keep_high;
};

NEON_INLINE void thresh_block(const U8 *src, const U8 *unused, U8 *dst, const void *context)
{
    const struct thresh_values *t = context;
    uint8x16_t pixel = vld1q_u8(src);

    vst1q_u8(dst, select_u8(vcgeq_u8(t->low_limit, pixel), vcgtq_u8(pixel, t->high_limit), t->keep_low ? pixel : t->min,
                            t->keep_middle ? pixel : t->mid, t->keep_high ? pixel : t->max));
}

NEON_INLINE void thresh_mode(MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, struct thresh_values t, int keep_low, int keep_middle, int keep_high)
{
    t.keep_low = keep_low;
    t.keep_middle = keep_middle;
    t.keep_high = keep_high;
    each_block(first_plane(src, 1), no_plane, first_plane(dst, 1), src->u16Width, src->u16Height, 16, thresh_block, &t);
}

static MI_RET thresh(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_CTRL_S *ctrl)
{
    struct thresh_values t = {
        .low_limit = vdupq_n_u8(ctrl->u8LowThr),
        .high_limit = vdupq_n_u8(ctrl->enMode <= MVE_THRESH_MODE_TO_MINVAL ? ctrl->u8LowThr : ctrl->u8HighThr),
        .min = vdupq_n_u8(ctrl->u8MinVal),
        .mid = vdupq_n_u8(ctrl->u8MidVal),
        .max = vdupq_n_u8(ctrl->u8MaxVal),
    };

    if (mve_enter(mve, "MI_MVE_Thresh_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("Src/Dst format incompatible.\n");
        return MI_MVE_RET_INVALID_PARAMETER;
    }
    switch (ctrl->enMode)
    {
    case MVE_THRESH_MODE_BINARY:
        thresh_mode(src, dst, t, 0, 0, 0);
        break;
    case MVE_THRESH_MODE_TRUNC:
        thresh_mode(src, dst, t, 1, 0, 0);
        break;
    case MVE_THRESH_MODE_TO_MINVAL:
        thresh_mode(src, dst, t, 0, 0, 1);
        break;
    case MVE_THRESH_MODE_MIN_MID_MAX:
        thresh_mode(src, dst, t, 0, 0, 0);
        break;
    case MVE_THRESH_MODE_ORI_MID_MAX:
        thresh_mode(src, dst, t, 1, 0, 0);
        break;
    case MVE_THRESH_MODE_MIN_MID_ORI:
        thresh_mode(src, dst, t, 0, 0, 1);
        break;
    case MVE_THRESH_MODE_MIN_ORI_MAX:
        thresh_mode(src, dst, t, 0, 1, 0);
        break;
    case MVE_THRESH_MODE_ORI_MID_ORI:
        thresh_mode(src, dst, t, 1, 0, 1);
        break;
    default:
        return mve_fail(mve, "MI_MVE_Thresh_Neon", MI_MVE_RET_NOT_SUPPORT);
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Thresh(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_THRESH_CTRL_S *pstThrCtrl, bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_thresh(pMveHandle, pstSrc, pstDst, pstThrCtrl);
    return thresh(pMveHandle, pstSrc, pstDst, pstThrCtrl);
}

struct thresh16_values
{
    uint16x8_t low_limit, high_limit;
    uint8x8_t min, mid, max;
    int keep_middle;
};

NEON_INLINE void thresh_s16_block(const U8 *src, const U8 *unused, U8 *dst, const void *context)
{
    const struct thresh16_values *t = context;
    int16x8_t pixel = vld1q_s16((const S16 *)src);
    uint16x8_t not_above = vcgeq_s16(vreinterpretq_s16_u16(t->low_limit), pixel);
    uint16x8_t above = vcgtq_s16(pixel, vreinterpretq_s16_u16(t->high_limit));

    vst1_u8(dst, select_half(vmovn_u16(not_above), vmovn_u16(above), t->min,
                             t->keep_middle ? vreinterpret_u8_s8(vmovn_s16(pixel)) : t->mid, t->max));
}

/* A pixel that is kept becomes its high byte, whereas MI_MVE_Thresh_S16 keeps the low byte. */
NEON_INLINE void thresh_u16_block(const U8 *src, const U8 *unused, U8 *dst, const void *context)
{
    const struct thresh16_values *t = context;
    uint16x8_t pixel = vld1q_u16((const U16 *)src);
    uint16x8_t not_above = vcgeq_u16(t->low_limit, pixel);
    uint16x8_t above = vcgtq_u16(pixel, t->high_limit);

    vst1_u8(dst, select_half(vmovn_u16(not_above), vmovn_u16(above), t->min, t->keep_middle ? vshrn_n_u16(pixel, 8) : t->mid, t->max));
}

static MI_RET thresh_s16(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_S16_CTRL_S *ctrl)
{
    struct thresh16_values t = {
        .low_limit = vdupq_n_u16(ctrl->s16LowThr),
        .high_limit = vdupq_n_u16(ctrl->s16HighThr),
        .min = vdup_n_u8(ctrl->un8MinVal.u8Val),
        .mid = vdup_n_u8(ctrl->un8MidVal.u8Val),
        .max = vdup_n_u8(ctrl->un8MaxVal.u8Val),
        .keep_middle = ctrl->enMode == MVE_THRESH_S16_MODE_S16_TO_S8_MIN_ORI_MAX || ctrl->enMode == MVE_THRESH_S16_MODE_S16_TO_U8_MIN_ORI_MAX,
    };

    if (mve_enter(mve, "MI_MVE_Thresh_S16_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("Src/Dst format incompatible.\n");
        return MI_MVE_RET_INVALID_PARAMETER;
    }
    if (ctrl->enMode > MVE_THRESH_S16_MODE_S16_TO_U8_MIN_ORI_MAX)
        return MI_MVE_RET_NOT_SUPPORT;
    each_block(first_plane(src, 2), no_plane, first_plane(dst, 1), src->u16Width, src->u16Height, 8, thresh_s16_block, &t);
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Thresh_S16(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_THRESH_S16_CTRL_S *pstThrS16Ctrl, bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_thresh_s16(pMveHandle, pstSrc, pstDst, pstThrS16Ctrl);
    return thresh_s16(pMveHandle, pstSrc, pstDst, pstThrS16Ctrl);
}

static MI_RET thresh_u16(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_U16_CTRL_S *ctrl)
{
    struct thresh16_values t = {
        .low_limit = vdupq_n_u16(ctrl->u16LowThr),
        .high_limit = vdupq_n_u16(ctrl->u16HighThr),
        .min = vdup_n_u8(ctrl->u8MinVal),
        .mid = vdup_n_u8(ctrl->u8MidVal),
        .max = vdup_n_u8(ctrl->u8MaxVal),
        .keep_middle = ctrl->enMode == MVE_THRESH_U16_MODE_U16_TO_U8_MIN_ORI_MAX,
    };

    if (mve_enter(mve, "MI_MVE_Thresh_U16_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("Src/Dst format incompatible.\n");
        return MI_MVE_RET_INVALID_PARAMETER;
    }
    if (ctrl->enMode > MVE_THRESH_U16_MODE_U16_TO_U8_MIN_ORI_MAX)
        return mve_fail(mve, "MI_MVE_Thresh_U16_Neon", MI_MVE_RET_NOT_SUPPORT);
    each_block(first_plane(src, 2), no_plane, first_plane(dst, 1), src->u16Width, src->u16Height, 8, thresh_u16_block, &t);
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Thresh_U16(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_THRESH_U16_CTRL_S *pstThrU16Ctrl, bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_thresh_u16(pMveHandle, pstSrc, pstDst, pstThrU16Ctrl);
    return thresh_u16(pMveHandle, pstSrc, pstDst, pstThrU16Ctrl);
}

/* What And, Or, Xor and Acc process of an image, as doubled factors of its width and height. */
static const struct
{
    U8 width[3];
    U8 height[3];
} byte_planes[] = {
    [MVE_IMAGE_TYPE_U8C1] = {{2}, {2}},
    [MVE_IMAGE_TYPE_S8C1] = {{2}, {2}},
    [MVE_IMAGE_TYPE_YUV420SP] = {{2, 2}, {2, 1}},
    [MVE_IMAGE_TYPE_YUV422SP] = {{2, 2}, {2, 1}},
    [MVE_IMAGE_TYPE_YUV420P] = {{4}, {2}},
    [MVE_IMAGE_TYPE_YUV422P] = {{3}, {2}},
    [MVE_IMAGE_TYPE_S8C2_PACKAGE] = {{4}, {2}},
    [MVE_IMAGE_TYPE_S8C2_PLANAR] = {{2, 2}, {2, 2}},
    [MVE_IMAGE_TYPE_S16C1] = {{4}, {2}},
    [MVE_IMAGE_TYPE_U16C1] = {{4}, {2}},
    [MVE_IMAGE_TYPE_U8C3_PACKAGE] = {{6}, {2}},
    [MVE_IMAGE_TYPE_U8C3_PLANAR] = {{2, 2, 2}, {2, 2, 2}},
    [MVE_IMAGE_TYPE_S32C1] = {{8}, {2}},
    [MVE_IMAGE_TYPE_U32C1] = {{8}, {2}},
    [MVE_IMAGE_TYPE_S64C1] = {{16}, {2}},
    [MVE_IMAGE_TYPE_U64C1] = {{16}, {2}},
};

static int gap_bytes(const MVE_IMAGE_S *image)
{
    static const U8 pixel_bytes[] = {1, 1, 1, 1, 1, 1, 2, 1, 2, 2, 3, 1, 4, 4, 8, 8};

    return (image->u16Stride[0] - image->u16Width) * pixel_bytes[image->enType];
}

/* The gap between the lines of the first plane is used for all planes. */
NEON_INLINE void each_byte(MVE_IMAGE_S *src1, MVE_IMAGE_S *src2, MVE_IMAGE_S *dst, block_function function)
{
    int i;

    for (i = 0; i < 3; i++)
    {
        int width = src1->u16Width * byte_planes[src1->enType].width[i] / 2;
        int height = src1->u16Height * byte_planes[src1->enType].height[i] / 2;
        struct plane a = {src1->pu8Addr[i], 1, width + gap_bytes(src1)};
        struct plane b = {src2->pu8Addr[i], 1, width + gap_bytes(src2)};
        struct plane out = {dst->pu8Addr[i], 1, width + gap_bytes(dst)};

        if (width)
            each_block(a, b, out, width, height, 16, function, NULL);
    }
}

NEON_INLINE void and_block(const U8 *a, const U8 *b, U8 *out, const void *unused)
{
    vst1q_u8(out, vandq_u8(vld1q_u8(a), vld1q_u8(b)));
}

NEON_INLINE void or_block(const U8 *a, const U8 *b, U8 *out, const void *unused)
{
    vst1q_u8(out, vorrq_u8(vld1q_u8(a), vld1q_u8(b)));
}

NEON_INLINE void xor_block(const U8 *a, const U8 *b, U8 *out, const void *unused)
{
    vst1q_u8(out, veorq_u8(vld1q_u8(a), vld1q_u8(b)));
}

static int same_kind(const MVE_IMAGE_S *a, const MVE_IMAGE_S *b)
{
    return mve_same_size(a, b) && a->enType == b->enType && a->enType <= MVE_IMAGE_TYPE_U64C1;
}

MI_RET MI_MVE_And(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, bool bInstant)
{
    if (mve_ive_can_use(pstSrc1) && mve_ive_can_use(pstSrc2) && mve_ive_can_use(pstDst))
        return mve_ive_and(pMveHandle, pstSrc1, pstSrc2, pstDst);
    if (mve_enter(pMveHandle, "MI_MVE_And_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (!same_kind(pstSrc1, pstDst) || !same_kind(pstSrc2, pstDst))
        return mve_fail(pMveHandle, "MI_MVE_And_Neon", MI_MVE_RET_INVALID_PARAMETER);
    each_byte(pstSrc1, pstSrc2, pstDst, and_block);
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Or(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, bool bInstant)
{
    if (mve_ive_can_use(pstSrc1) && mve_ive_can_use(pstSrc2) && mve_ive_can_use(pstDst))
        return mve_ive_or(pMveHandle, pstSrc1, pstSrc2, pstDst);
    if (mve_enter(pMveHandle, "MI_MVE_Or_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (!same_kind(pstSrc1, pstDst) || !same_kind(pstSrc2, pstDst))
        return mve_fail(pMveHandle, "MI_MVE_Or_Neon", MI_MVE_RET_INVALID_PARAMETER);
    each_byte(pstSrc1, pstSrc2, pstDst, or_block);
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Xor(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, bool bInstant)
{
    if (mve_ive_can_use(pstSrc1) && mve_ive_can_use(pstSrc2) && mve_ive_can_use(pstDst))
        return mve_ive_xor(pMveHandle, pstSrc1, pstSrc2, pstDst);
    if (mve_enter(pMveHandle, "MI_MVE_Xor_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (!same_kind(pstSrc1, pstDst) || !same_kind(pstSrc2, pstDst))
        return mve_fail(pMveHandle, "MI_MVE_Xor_Neon", MI_MVE_RET_INVALID_PARAMETER);
    each_byte(pstSrc1, pstSrc2, pstDst, xor_block);
    return MI_RET_SUCCESS;
}

/* The result goes to the source image. */
MI_RET MI_MVE_Acc_Neon(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_ACC_CTRL_S *pstCtrl)
{
    int i, x, y;

    if (mve_enter(pMveHandle, "MI_MVE_Acc_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (pstCtrl->enMode > MVE_ACC_MODE_SUB)
        return mve_fail(pMveHandle, "MI_MVE_Acc_Neon", MI_MVE_RET_NOT_SUPPORT);
    if (!same_kind(pstSrc, pstDst) || pstSrc->u16Stride[0] != pstDst->u16Stride[0])
        return mve_fail(pMveHandle, "MI_MVE_Acc_Neon", MI_MVE_RET_INVALID_PARAMETER);
    for (i = 0; i < 3; i++)
    {
        int width = pstSrc->u16Width * byte_planes[pstSrc->enType].width[i] / 2;
        int height = pstSrc->u16Height * byte_planes[pstSrc->enType].height[i] / 2;
        int stride = width + gap_bytes(pstSrc);

        for (y = 0; y < height; y++)
        {
            U8 *sum = pstSrc->pu8Addr[i] + y * stride;
            const U8 *add = pstDst->pu8Addr[i] + y * stride;

            if (pstCtrl->enMode == MVE_ACC_MODE_ADD)
                for (x = 0; x < width; x++)
                    sum[x] += add[x];
            else
                for (x = 0; x < width; x++)
                    sum[x] -= add[x];
        }
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Acc(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_ACC_CTRL_S *pstCtrl, bool bInstant)
{
    return MI_MVE_Acc_Neon(pMveHandle, pstSrc, pstDst, pstCtrl);
}

/* Only the high bytes of the weights are used. */
NEON_INLINE void add_block(const U8 *a, const U8 *b, U8 *out, const void *context)
{
    const MVE_ADD_CTRL_S *ctrl = context;
    uint16x8_t sum = vmull_u8(vld1_u8(a), vdup_n_u8(ctrl->u0q16X >> 8));

    vst1_u8(out, vrshrn_n_u16(vmlal_u8(sum, vld1_u8(b), vdup_n_u8(ctrl->u0q16Y >> 8)), 8));
}

MI_RET MI_MVE_Add(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, MVE_ADD_CTRL_S *pstAddCtrl, bool bInstant)
{
    if (mve_ive_can_use(pstSrc1) && mve_ive_can_use(pstSrc2) && mve_ive_can_use(pstDst))
        return mve_ive_add(pMveHandle, pstSrc1, pstSrc2, pstDst, pstAddCtrl);
    if (mve_enter(pMveHandle, "MI_MVE_Add_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (pstAddCtrl->u0q16X + pstAddCtrl->u0q16Y != 65536)
        return fail_message(pMveHandle, "MI_MVE_Add_Neon", "pstAddCtrl X+Y != 65536");
    if (pstSrc1->enType != MVE_IMAGE_TYPE_U8C1)
        return fail_message(pMveHandle, "MI_MVE_Add_Neon", "only U8C1 is supported");
    if (!same_kind(pstSrc1, pstDst) || !same_kind(pstSrc2, pstDst))
        return mve_fail(pMveHandle, "MI_MVE_Add_Neon", MI_MVE_RET_INVALID_PARAMETER);
    each_block(first_plane(pstSrc1, 1), first_plane(pstSrc2, 1), first_plane(pstDst, 1), pstSrc1->u16Width, pstSrc1->u16Height, 8,
               add_block, pstAddCtrl);
    return MI_RET_SUCCESS;
}

NEON_INLINE void difference_block(const U8 *a, const U8 *b, U8 *out, const void *unused)
{
    vst1q_u8(out, vabdq_u8(vld1q_u8(a), vld1q_u8(b)));
}

NEON_INLINE void half_difference_block(const U8 *a, const U8 *b, U8 *out, const void *unused)
{
    vst1q_u8(out, vhsubq_u8(vld1q_u8(a), vld1q_u8(b)));
}

MI_RET MI_MVE_Sub(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, MVE_SUB_CTRL_S *pstSubCtrl, bool bInstant)
{
    MVE_SUB_MODE_E mode = pstSubCtrl->enMode;

    if (mve_ive_can_use(pstSrc1) && mve_ive_can_use(pstSrc2) && mve_ive_can_use(pstDst))
        return mve_ive_sub(pMveHandle, pstSrc1, pstSrc2, pstDst, pstSubCtrl);
    if (mve_enter(pMveHandle, "MI_MVE_Sub_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (pstSrc1->enType != MVE_IMAGE_TYPE_U8C1)
        return fail_message(pMveHandle, "MI_MVE_Sub_Neon", "only U8C1 is supported");
    if (mode > MVE_SUB_MODE_SHIFT)
        return mve_fail(pMveHandle, "MI_MVE_Sub_Neon", MI_MVE_RET_INVALID_PARAMETER);
    if (!(mode == MVE_SUB_MODE_ABS && pstDst->enType == MVE_IMAGE_TYPE_U8C1) && !(mode == MVE_SUB_MODE_SHIFT && pstDst->enType == MVE_IMAGE_TYPE_S8C1))
        return fail_message(pMveHandle, "MI_MVE_Sub_Neon", "Destination format incompatible with pstSubCtrl->enMode.");
    if (!mve_same_size(pstSrc1, pstDst) || !mve_same_size(pstSrc2, pstDst))
        return MI_MVE_RET_INVALID_PARAMETER;
    if (mode == MVE_SUB_MODE_ABS)
        each_block(first_plane(pstSrc1, 1), first_plane(pstSrc2, 1), first_plane(pstDst, 1), pstSrc1->u16Width, pstSrc1->u16Height, 16,
                   difference_block, NULL);
    else
        each_block(first_plane(pstSrc1, 1), first_plane(pstSrc2, 1), first_plane(pstDst, 1), pstSrc1->u16Width, pstSrc1->u16Height, 16,
                   half_difference_block, NULL);
    return MI_RET_SUCCESS;
}

struct scale
{
    int16x4_t factor;
    int32x4_t bias;
};

NEON_INLINE void scale_s8_block(const U8 *src, const U8 *unused, U8 *dst, const void *context)
{
    const struct scale *scale = context;
    int16x8_t pixel = vld1q_s16((const S16 *)src);
    int32x4_t low = vmull_s16(vget_low_s16(pixel), scale->factor), high = vmull_s16(vget_high_s16(pixel), scale->factor);

    vst1_s8((int8_t *)dst, vqshrn_n_s16(vcombine_s16(vqshrn_n_s32(low, 8), vqshrn_n_s32(high, 8)), 8));
}

NEON_INLINE void scale_abs_block(const U8 *src, const U8 *unused, U8 *dst, const void *context)
{
    const struct scale *scale = context;
    int16x8_t pixel = vld1q_s16((const S16 *)src);
    int32x4_t low = vmull_s16(vget_low_s16(pixel), scale->factor), high = vmull_s16(vget_high_s16(pixel), scale->factor);
    int16x8_t absolute = vabsq_s16(vcombine_s16(vqshrn_n_s32(low, 8), vqshrn_n_s32(high, 8)));

    vst1_u8(dst, vqshrn_n_u16(vreinterpretq_u16_s16(absolute), 8));
}

NEON_INLINE void scale_bias_block(const U8 *src, const U8 *unused, U8 *dst, const void *context)
{
    const struct scale *scale = context;
    int16x8_t pixel = vld1q_s16((const S16 *)src);
    int32x4_t low = vmlal_s16(scale->bias, vget_low_s16(pixel), scale->factor);
    int32x4_t high = vmlal_s16(scale->bias, vget_high_s16(pixel), scale->factor);

    vst1_u8(dst, vqshrn_n_u16(vcombine_u16(vqshrun_n_s32(low, 8), vqshrun_n_s32(high, 8)), 8));
}

NEON_INLINE void scale_u8_block(const U8 *src, const U8 *unused, U8 *dst, const void *context)
{
    const struct scale *scale = context;
    uint16x8_t pixel = vld1q_u16((const U16 *)src);
    uint16x4_t factor = vreinterpret_u16_s16(scale->factor);
    uint32x4_t low = vmull_u16(vget_low_u16(pixel), factor), high = vmull_u16(vget_high_u16(pixel), factor);

    vst1_u8(dst, vqshrn_n_u16(vcombine_u16(vqshrn_n_u32(low, 8), vqshrn_n_u32(high, 8)), 8));
}

MI_RET MI_MVE_16BitTo8Bit(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_16BIT_TO_8BIT_CTRL_S *pst16BitTo8BitCtrl, bool bInstant)
{
    MVE_16BIT_TO_8BIT_CTRL_S *ctrl = pst16BitTo8BitCtrl;
    struct plane from = first_plane(pstSrc, 2), to = first_plane(pstDst, 1);
    int width = pstSrc->u16Width, height = pstSrc->u16Height;
    struct scale scale;

    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_16to8(pMveHandle, pstSrc, pstDst, ctrl);
    if (mve_enter(pMveHandle, "MI_MVE_16BitTo8Bit_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (ctrl->enMode > MVE_16BIT_TO_8BIT_MODE_U16_TO_U8)
        return mve_fail(pMveHandle, "MI_MVE_16BitTo8Bit_Neon", MI_MVE_RET_NOT_SUPPORT);
    if (!mve_same_size(pstSrc, pstDst) || !ctrl->u16Denominator)
        return mve_fail(pMveHandle, "MI_MVE_16BitTo8Bit_Neon", MI_MVE_RET_INVALID_PARAMETER);
    scale.factor = vdup_n_s16((ctrl->u8Numerator << 16) / ctrl->u16Denominator);
    scale.bias = vdupq_n_s32(ctrl->s8Bias * 65536);
    switch (ctrl->enMode)
    {
    case MVE_16BIT_TO_8BIT_MODE_S16_TO_S8:
        each_block(from, no_plane, to, width, height, 8, scale_s8_block, &scale);
        break;
    case MVE_16BIT_TO_8BIT_MODE_S16_TO_U8_ABS:
        each_block(from, no_plane, to, width, height, 8, scale_abs_block, &scale);
        break;
    case MVE_16BIT_TO_8BIT_MODE_S16_TO_U8_BIAS:
        each_block(from, no_plane, to, width, height, 8, scale_bias_block, &scale);
        break;
    default:
        each_block(from, no_plane, to, width, height, 8, scale_u8_block, &scale);
        break;
    }
    return MI_RET_SUCCESS;
}

static MI_RET map(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_MAP_LUT_MEM_S *table, MVE_DST_IMAGE_S *dst)
{
    int x, y;

    if (mve_enter(mve, "MI_MVE_Map_PureC"))
        return MI_MVE_RET_INIT_ERROR;
    if (src->enType != MVE_IMAGE_TYPE_U8C1)
        return fail_message(mve, "MI_MVE_Map_PureC", "Source format must be MVE_IMAGE_TYPE_U8C1.");
    if (dst->enType != MVE_IMAGE_TYPE_U8C1)
        return fail_message(mve, "MI_MVE_Map_PureC", "Destination format must be MVE_IMAGE_TYPE_U8C1.");
    for (y = 0; y < src->u16Height && src->u16Stride[0]; y++)
    {
        const U8 *from = src->pu8Addr[0] + y * src->u16Stride[0];
        U8 *to = dst->pu8Addr[0] + y * dst->u16Stride[0];

        for (x = 0; x < src->u16Width; x++)
            to[x] = table->au8Map[from[x]];
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Map(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_MAP_LUT_MEM_S *pstMap, MVE_DST_IMAGE_S *pstDst, bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_map(pMveHandle, pstSrc, pstMap, pstDst);
    return map(pMveHandle, pstSrc, pstMap, pstDst);
}
