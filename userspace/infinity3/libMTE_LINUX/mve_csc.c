/* Colour conversion (BT.601, full range) for the processor. */
#include "mve_neon.h"

#define STEP 16

struct line
{
    U8 *plane[3];
};

struct pixels
{
    uint8x16_t value[3];
};

/* How a line of an image is stored: bytes of a pixel in every plane. */
static int plane_pixel(MVE_IMAGE_TYPE_E type, int plane)
{
    switch (type)
    {
    case MVE_IMAGE_TYPE_YUV420SP:
    case MVE_IMAGE_TYPE_YUV422SP:
        return plane < 2;
    case MVE_IMAGE_TYPE_U8C3_PACKAGE:
        return plane ? 0 : 3;
    default:
        return 1;
    }
}

/* All planes use the stride of the first one. */
static struct line get_line(const MVE_IMAGE_S *image, int y)
{
    struct line line;
    int i;

    for (i = 0; i < 3; i++)
    {
        int row = i && image->enType == MVE_IMAGE_TYPE_YUV420SP ? y / 2 : y;

        line.plane[i] = image->pu8Addr[i] + row * image->u16Stride[0] * plane_pixel(image->enType, i);
    }
    return line;
}

NEON_INLINE struct pixels load(struct line line, MVE_IMAGE_TYPE_E type, int x)
{
    struct pixels p;

    p.value[0] = vdupq_n_u8(0);
    if (type == MVE_IMAGE_TYPE_U8C3_PACKAGE)
    {
        uint8x16x3_t packed = vld3q_u8(line.plane[0] + 3 * x);

        p.value[0] = packed.val[0];
        p.value[1] = packed.val[1];
        p.value[2] = packed.val[2];
    }
    else if (type == MVE_IMAGE_TYPE_U8C3_PLANAR)
    {
        p.value[0] = vld1q_u8(line.plane[0] + x);
        p.value[1] = vld1q_u8(line.plane[1] + x);
        p.value[2] = vld1q_u8(line.plane[2] + x);
    }
    else
    {
        uint8x8x2_t chroma = vld2_u8(line.plane[1] + x);
        uint8x8x2_t u = vzip_u8(chroma.val[0], chroma.val[0]), v = vzip_u8(chroma.val[1], chroma.val[1]);

        p.value[0] = vld1q_u8(line.plane[0] + x);
        p.value[1] = vcombine_u8(u.val[0], u.val[1]);
        p.value[2] = vcombine_u8(v.val[0], v.val[1]);
    }
    return p;
}

/* Chroma is taken from every second pixel, and for YUV420 only from the even lines. */
NEON_INLINE void store(struct line line, MVE_IMAGE_TYPE_E type, int x, struct pixels p, int with_chroma)
{
    if (type == MVE_IMAGE_TYPE_U8C3_PACKAGE)
    {
        uint8x16x3_t packed = {{p.value[0], p.value[1], p.value[2]}};

        vst3q_u8(line.plane[0] + 3 * x, packed);
        return;
    }
    vst1q_u8(line.plane[0] + x, p.value[0]);
    if (type == MVE_IMAGE_TYPE_U8C3_PLANAR)
    {
        vst1q_u8(line.plane[1] + x, p.value[1]);
        vst1q_u8(line.plane[2] + x, p.value[2]);
    }
    else if (with_chroma)
    {
        uint8x16x2_t chroma = vuzpq_u8(p.value[1], p.value[2]);
        uint8x8x2_t pairs = {{vget_low_u8(chroma.val[0]), vget_high_u8(chroma.val[0])}};

        vst2_u8(line.plane[1] + x, pairs);
    }
}

NEON_INLINE uint8x8_t limit(int16x8_t value)
{
    return vqshrn_n_u16(vreinterpretq_u16_s16(vmaxq_s16(value, vdupq_n_s16(0))), 6);
}

/* The planes are in the order Y, V, U and B, G, R. */
NEON_INLINE uint8x8x3_t half_to_rgb(uint8x8_t y, uint8x8_t v, uint8x8_t u)
{
    const int16x8_t offset = vdupq_n_s16(128);
    int16x8_t luma = vreinterpretq_s16_u16(vshll_n_u8(y, 6));
    int16x8_t cb = vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(u)), offset);
    int16x8_t cr = vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(v)), offset);
    uint8x8x3_t result = {{limit(vmlaq_n_s16(luma, cb, 113)),
                           limit(vmlaq_n_s16(vmlaq_n_s16(luma, cb, -22), cr, -45)),
                           limit(vmlaq_n_s16(luma, cr, 89))}};

    return result;
}

NEON_INLINE uint8x8x3_t half_to_yuv(uint8x8_t b, uint8x8_t g, uint8x8_t r)
{
    const uint16x8_t offset = vdupq_n_u16(128 << 8);
    uint16x8_t y = vmlal_u8(vmlal_u8(vmull_u8(b, vdup_n_u8(29)), g, vdup_n_u8(150)), r, vdup_n_u8(77));
    uint16x8_t u = vmlsl_u8(vmlsl_u8(vaddq_u16(offset, vshll_n_u8(b, 7)), g, vdup_n_u8(85)), r, vdup_n_u8(43));
    uint16x8_t v = vmlsl_u8(vmlsl_u8(vaddq_u16(offset, vshll_n_u8(r, 7)), g, vdup_n_u8(107)), b, vdup_n_u8(21));
    uint8x8x3_t result = {{vshrn_n_u16(y, 8), vshrn_n_u16(v, 8), vshrn_n_u16(u, 8)}};

    return result;
}

NEON_INLINE struct pixels convert(struct pixels p, int to_rgb)
{
    uint8x8x3_t low, high;
    int i;

    if (to_rgb)
    {
        low = half_to_rgb(vget_low_u8(p.value[0]), vget_low_u8(p.value[1]), vget_low_u8(p.value[2]));
        high = half_to_rgb(vget_high_u8(p.value[0]), vget_high_u8(p.value[1]), vget_high_u8(p.value[2]));
    }
    else
    {
        low = half_to_yuv(vget_low_u8(p.value[0]), vget_low_u8(p.value[1]), vget_low_u8(p.value[2]));
        high = half_to_yuv(vget_high_u8(p.value[0]), vget_high_u8(p.value[1]), vget_high_u8(p.value[2]));
    }
    for (i = 0; i < 3; i++)
        p.value[i] = vcombine_u8(low.val[i], high.val[i]);
    return p;
}

static void convert_line(struct line from, MVE_IMAGE_TYPE_E from_type, struct line to, MVE_IMAGE_TYPE_E to_type, int width, int to_rgb,
                         int with_chroma)
{
    int x;

    for (x = 0; x < width; x += STEP)
    {
        int at = MIN(x, width - STEP);

        store(to, to_type, at, convert(load(from, from_type, at), to_rgb), with_chroma);
    }
}

static void convert_short_line(struct line from, MVE_IMAGE_TYPE_E from_type, struct line to, MVE_IMAGE_TYPE_E to_type, int width, int to_rgb,
                               int with_chroma)
{
    U8 in[3][3 * STEP] = {{0}}, out[3][3 * STEP];
    struct line copy_in = {{in[0], in[1], in[2]}}, copy_out = {{out[0], out[1], out[2]}};
    int i;

    for (i = 0; i < 3; i++)
        memcpy(in[i], from.plane[i], width * plane_pixel(from_type, i));
    convert_line(copy_in, from_type, copy_out, to_type, STEP, to_rgb, with_chroma);
    for (i = 0; i < 3; i++)
        if (i == 0 || with_chroma)
            memcpy(to.plane[i], out[i], width * plane_pixel(to_type, i));
}

static int is_yuv(MVE_IMAGE_TYPE_E type)
{
    return type == MVE_IMAGE_TYPE_YUV420SP || type == MVE_IMAGE_TYPE_YUV422SP;
}

static int has_three_channels(MVE_IMAGE_TYPE_E type)
{
    return type == MVE_IMAGE_TYPE_U8C3_PACKAGE || type == MVE_IMAGE_TYPE_U8C3_PLANAR;
}

static MI_RET csc(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_CSC_CTRL_S *ctrl)
{
    const char *function = "MI_MVE_CSC_Neon";
    int to_rgb = ctrl->enMode == MVE_CSC_MODE_PIC_BT601_YUV2RGB;
    MVE_IMAGE_TYPE_E yuv = to_rgb ? src->enType : dst->enType, rgb = to_rgb ? dst->enType : src->enType;
    int width = src->u16Width, height = src->u16Height;
    int y;

    if (mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("input/output format incompatible.\n");
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    if ((width | height) & 1)
    {
        ALGO_ERR("width/height must be even value\n");
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    if (ctrl->enMode > MVE_CSC_MODE_PIC_BT601_RGB2YUV)
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    if (!has_three_channels(yuv) && !is_yuv(yuv))
        return MI_MVE_RET_NOT_SUPPORT;
    if (!has_three_channels(rgb))
        return MI_MVE_RET_INVALID_PARAMETER;
    for (y = 0; y < height; y++)
        (width < STEP ? convert_short_line : convert_line)(get_line(src, y), src->enType, get_line(dst, y), dst->enType, width, to_rgb,
                                                           dst->enType != MVE_IMAGE_TYPE_YUV420SP || y % 2 == 0);
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_CSC(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_CSC_CTRL_S *pstCscCtrl, bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_csc(pMveHandle, pstSrc, pstDst, pstCscCtrl);
    return csc(pMveHandle, pstSrc, pstDst, pstCscCtrl);
}
