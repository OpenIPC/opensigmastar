#include "cpu.h"

enum layout
{
    LAYOUT_SHARED_CHROMA,
    LAYOUT_PACKED,
    LAYOUT_PLANAR,
};

struct pixel_rows
{
    enum layout layout;
    int         without_chroma;
    MI_U8      *plane[3];
};

struct pixels
{
    uint8x16_t channel[3];
};

struct channel_order
{
    int blue_first;
    int chroma_swapped;
};

CPU_INLINE int plane_step(enum layout layout, int plane)
{
    if (layout == LAYOUT_PACKED)
        return plane ? 0 : 3 * CPU_VECTOR;
    if (layout == LAYOUT_SHARED_CHROMA)
        return plane == 2 ? 0 : CPU_VECTOR;
    return CPU_VECTOR;
}

CPU_INLINE struct pixels load_pixels(const struct pixel_rows *rows, enum layout layout)
{
    struct pixels pixels;

    if (layout == LAYOUT_PACKED)
    {
        uint8x16x3_t packed = vld3q_u8(rows->plane[0]);

        pixels.channel[0] = packed.val[0];
        pixels.channel[1] = packed.val[1];
        pixels.channel[2] = packed.val[2];
        return pixels;
    }
    pixels.channel[0] = vld1q_u8(rows->plane[0]);
    if (layout == LAYOUT_PLANAR)
    {
        pixels.channel[1] = vld1q_u8(rows->plane[1]);
        pixels.channel[2] = vld1q_u8(rows->plane[2]);
    }
    else
    {
        uint8x16_t shared = vld1q_u8(rows->plane[1]);
        uint8x16x2_t pairs = vtrnq_u8(shared, shared);

        pixels.channel[1] = pairs.val[0];
        pixels.channel[2] = pairs.val[1];
    }
    return pixels;
}

CPU_INLINE void store_pixels(const struct pixel_rows *rows, enum layout layout, struct pixels pixels, int with_chroma)
{
    if (layout == LAYOUT_PACKED)
    {
        uint8x16x3_t packed = {{pixels.channel[0], pixels.channel[1], pixels.channel[2]}};

        vst3q_u8(rows->plane[0], packed);
        return;
    }
    vst1q_u8(rows->plane[0], pixels.channel[0]);
    if (layout == LAYOUT_PLANAR)
    {
        vst1q_u8(rows->plane[1], pixels.channel[1]);
        vst1q_u8(rows->plane[2], pixels.channel[2]);
    }
    else if (with_chroma)
    {
        vst1q_u8(rows->plane[1], vtrnq_u8(pixels.channel[1], pixels.channel[2]).val[0]);
    }
}

CPU_INLINE struct pixels swap_channels(struct pixels pixels, int a, int b)
{
    uint8x16_t held = pixels.channel[a];

    pixels.channel[a] = pixels.channel[b];
    pixels.channel[b] = held;
    return pixels;
}

CPU_INLINE struct pixels yuv_to_rgb(struct pixels in)
{
    int8x16_t blue_chroma = vreinterpretq_s8_u8(veorq_u8(in.channel[1], vdupq_n_u8(0x80)));
    int8x16_t red_chroma = vreinterpretq_s8_u8(veorq_u8(in.channel[2], vdupq_n_u8(0x80)));
    int8x8_t u[2] = {vget_low_s8(blue_chroma), vget_high_s8(blue_chroma)};
    int8x8_t v[2] = {vget_low_s8(red_chroma), vget_high_s8(red_chroma)};
    uint8x8_t y[2] = {vget_low_u8(in.channel[0]), vget_high_u8(in.channel[0])};
    uint8x8_t red[2], green[2], blue[2];
    struct pixels out;
    int i;

    for (i = 0; i < 2; i++)
    {
        int16x8_t luma = vreinterpretq_s16_u16(vshll_n_u8(y[i], 6));

        red[i] = vqshrun_n_s16(vmlal_s8(luma, v[i], vdup_n_s8(89)), 6);
        green[i] = vqshrun_n_s16(vmlsl_s8(vmlsl_s8(luma, u[i], vdup_n_s8(22)), v[i], vdup_n_s8(45)), 6);
        blue[i] = vqshrun_n_s16(vmlal_s8(luma, u[i], vdup_n_s8(113)), 6);
    }
    out.channel[0] = vcombine_u8(red[0], red[1]);
    out.channel[1] = vcombine_u8(green[0], green[1]);
    out.channel[2] = vcombine_u8(blue[0], blue[1]);
    return out;
}

CPU_INLINE struct pixels rgb_to_yuv(struct pixels in, int with_chroma)
{
    uint8x8_t red[2] = {vget_low_u8(in.channel[0]), vget_high_u8(in.channel[0])};
    uint8x8_t green[2] = {vget_low_u8(in.channel[1]), vget_high_u8(in.channel[1])};
    uint8x8_t blue[2] = {vget_low_u8(in.channel[2]), vget_high_u8(in.channel[2])};
    uint8x16_t middle = vdupq_n_u8(0x80);
    uint8x8_t y[2], u[2], v[2];
    struct pixels out;
    int i;

    for (i = 0; i < 2; i++)
        y[i] = vshrn_n_u16(vmlal_u8(vmlal_u8(vmull_u8(red[i], vdup_n_u8(77)), green[i], vdup_n_u8(150)), blue[i], vdup_n_u8(29)), 8);
    out.channel[0] = vcombine_u8(y[0], y[1]);
    out.channel[1] = out.channel[2] = middle;
    if (!with_chroma)
        return out;

    for (i = 0; i < 2; i++)
    {
        u[i] = vshrn_n_u16(vmlsl_u8(vmlsl_u8(vshll_n_u8(blue[i], 7), red[i], vdup_n_u8(43)), green[i], vdup_n_u8(85)), 8);
        v[i] = vshrn_n_u16(vmlsl_u8(vmlsl_u8(vshll_n_u8(red[i], 7), green[i], vdup_n_u8(107)), blue[i], vdup_n_u8(21)), 8);
    }
    out.channel[1] = veorq_u8(vcombine_u8(u[0], u[1]), middle);
    out.channel[2] = veorq_u8(vcombine_u8(v[0], v[1]), middle);
    return out;
}

CPU_INLINE void convert_block(const struct pixel_rows *src, enum layout src_layout, const struct pixel_rows *dst, enum layout dst_layout, struct channel_order order, int to_rgb, int with_chroma)
{
    struct pixels pixels = load_pixels(src, src_layout);

    if (to_rgb)
    {
        pixels = yuv_to_rgb(order.chroma_swapped ? swap_channels(pixels, 1, 2) : pixels);
        store_pixels(dst, dst_layout, order.blue_first ? swap_channels(pixels, 0, 2) : pixels, 1);
    }
    else
    {
        pixels = rgb_to_yuv(order.blue_first ? swap_channels(pixels, 0, 2) : pixels, with_chroma);
        store_pixels(dst, dst_layout, order.chroma_swapped ? swap_channels(pixels, 1, 2) : pixels, with_chroma);
    }
}

CPU_INLINE void advance(struct pixel_rows *rows, enum layout layout)
{
    int i;

    for (i = 0; i < 3 && plane_step(layout, i); i++)
        rows->plane[i] += plane_step(layout, i);
}

CPU_INLINE void convert_row(struct pixel_rows src, enum layout src_layout, struct pixel_rows dst, enum layout dst_layout, int width, struct channel_order order, int to_rgb, int with_chroma)
{
    MI_U8 in[3][3 * CPU_VECTOR] = {{0}}, out[3][3 * CPU_VECTOR];
    struct pixel_rows from = src, to = dst;
    int i;

    for (; width >= CPU_VECTOR; width -= CPU_VECTOR)
    {
        convert_block(&src, src_layout, &dst, dst_layout, order, to_rgb, with_chroma);
        advance(&src, src_layout);
        advance(&dst, dst_layout);
    }
    if (!width)
        return;
    for (i = 0; i < 3; i++)
    {
        memcpy(in[i], src.plane[i], plane_step(src_layout, i) / CPU_VECTOR * width);
        from.plane[i] = in[i];
        to.plane[i] = out[i];
    }
    convert_block(&from, src_layout, &to, dst_layout, order, to_rgb, with_chroma);
    for (i = 0; i < (with_chroma ? 3 : 1); i++)
        memcpy(dst.plane[i], out[i], plane_step(dst_layout, i) / CPU_VECTOR * width);
}

static void yuv_to_rgb_row(const struct pixel_rows *src, const struct pixel_rows *dst, int width, struct channel_order order)
{
    int packed = dst->layout == LAYOUT_PACKED;

    if (src->layout == LAYOUT_SHARED_CHROMA && packed)
        convert_row(*src, LAYOUT_SHARED_CHROMA, *dst, LAYOUT_PACKED, width, order, 1, 1);
    else if (src->layout == LAYOUT_SHARED_CHROMA)
        convert_row(*src, LAYOUT_SHARED_CHROMA, *dst, LAYOUT_PLANAR, width, order, 1, 1);
    else if (src->layout == LAYOUT_PACKED && packed)
        convert_row(*src, LAYOUT_PACKED, *dst, LAYOUT_PACKED, width, order, 1, 1);
    else if (src->layout == LAYOUT_PACKED)
        convert_row(*src, LAYOUT_PACKED, *dst, LAYOUT_PLANAR, width, order, 1, 1);
    else if (packed)
        convert_row(*src, LAYOUT_PLANAR, *dst, LAYOUT_PACKED, width, order, 1, 1);
    else
        convert_row(*src, LAYOUT_PLANAR, *dst, LAYOUT_PLANAR, width, order, 1, 1);
}

static void rgb_to_yuv_row(const struct pixel_rows *src, const struct pixel_rows *dst, int width, struct channel_order order)
{
    int packed = src->layout == LAYOUT_PACKED;

    if (dst->without_chroma && packed)
        convert_row(*src, LAYOUT_PACKED, *dst, LAYOUT_SHARED_CHROMA, width, order, 0, 0);
    else if (dst->without_chroma)
        convert_row(*src, LAYOUT_PLANAR, *dst, LAYOUT_SHARED_CHROMA, width, order, 0, 0);
    else if (dst->layout == LAYOUT_SHARED_CHROMA && packed)
        convert_row(*src, LAYOUT_PACKED, *dst, LAYOUT_SHARED_CHROMA, width, order, 0, 1);
    else if (dst->layout == LAYOUT_SHARED_CHROMA)
        convert_row(*src, LAYOUT_PLANAR, *dst, LAYOUT_SHARED_CHROMA, width, order, 0, 1);
    else if (dst->layout == LAYOUT_PACKED && packed)
        convert_row(*src, LAYOUT_PACKED, *dst, LAYOUT_PACKED, width, order, 0, 1);
    else if (dst->layout == LAYOUT_PACKED)
        convert_row(*src, LAYOUT_PLANAR, *dst, LAYOUT_PACKED, width, order, 0, 1);
    else if (packed)
        convert_row(*src, LAYOUT_PACKED, *dst, LAYOUT_PLANAR, width, order, 0, 1);
    else
        convert_row(*src, LAYOUT_PLANAR, *dst, LAYOUT_PLANAR, width, order, 0, 1);
}

static struct pixel_rows rows_of(const MI_IVE_Image_t *image, const struct cpu_plane planes[3], int y)
{
    struct pixel_rows rows = {.layout = LAYOUT_PLANAR};
    int i;

    if (image->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE)
        rows.layout = LAYOUT_PACKED;
    else if (image->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR)
        rows.layout = LAYOUT_SHARED_CHROMA;

    for (i = 0; i < 3; i++)
    {
        int is_half = plane_step(rows.layout, i) && planes[i].rows != image->u16Height;

        rows.plane[i] = plane_step(rows.layout, i) ? planes[i].data + (is_half ? y / 2 : y) * planes[i].stride : planes[0].data;
        rows.without_chroma |= is_half && (y & 1);
    }
    return rows;
}

static int is_shared_420(MI_IVE_ImageType_e type)
{
    return type == E_MI_IVE_IMAGE_TYPE_YUV420SP || type == E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21;
}

static int is_three_channel(MI_IVE_ImageType_e type)
{
    return type == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE || type == E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR;
}

static int is_yuv(MI_IVE_ImageType_e type)
{
    return is_shared_420(type) || type == E_MI_IVE_IMAGE_TYPE_YUV422SP || is_three_channel(type);
}

static int makes_rgb(MI_IVE_CscMode_e mode)
{
    return mode == E_MI_IVE_CSC_MODE_PIC_BT601_YUV2RGB || mode == E_MI_IVE_CSC_MODE_PIC_BT601_YUV2BGR ||
           mode == E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2RGB || mode == E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2BGR;
}

static int swaps_chroma(MI_IVE_CscMode_e mode)
{
    return mode >= E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2RGB;
}

static int has_blue_first(MI_IVE_CscMode_e mode)
{
    return mode == E_MI_IVE_CSC_MODE_PIC_BT601_YUV2BGR || mode == E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV ||
           mode == E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2BGR || mode == E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV_NV21;
}

static MI_S32 check_csc(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, MI_IVE_CscMode_e mode)
{
    int to_rgb;

    if (!cpu_same_size(src, dst) || (src->u16Width & 1) || (src->u16Height & 1) || (MI_U32)mode >= E_MI_IVE_CSC_MODE_MAX)
        return MVE_ERR_ILLEGAL_PARAM;

    to_rgb = makes_rgb(mode);
    if (is_shared_420(src->eType) && (!to_rgb || swaps_chroma(mode) != (src->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21)))
        return MVE_ERR_ILLEGAL_PARAM;
    if (is_shared_420(dst->eType) && (to_rgb || swaps_chroma(mode) != (dst->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21)))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!is_yuv(to_rgb ? src->eType : dst->eType))
        return MVE_ERR_NOT_SUPPORTED;
    if (!is_three_channel(to_rgb ? dst->eType : src->eType))
        return MVE_ERR_ILLEGAL_PARAM;
    return cpu_image_has_memory(src) && cpu_image_has_memory(dst) ? MVE_OK : MVE_ERR_NULL_PTR;
}

MI_S32 mve_cpu_csc(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_CscCtrl_t *pstCscCtrl)
{
    struct channel_order order;
    struct cpu_plane from[3], to[3];
    MI_IVE_Image_t src;
    void *memory;
    MI_S32 ret;
    int y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    ret = check_csc(pstSrc, pstDst, pstCscCtrl->eMode);
    if (ret)
        return ret;
    ret = cpu_image_detach(&src, pstSrc, pstDst, &memory);
    if (ret)
        return ret;

    order.blue_first = has_blue_first(pstCscCtrl->eMode);
    order.chroma_swapped = swaps_chroma(pstCscCtrl->eMode);
    cpu_image_planes(&src, from);
    cpu_image_planes(pstDst, to);
    for (y = 0; y < src.u16Height; y++)
    {
        struct pixel_rows in = rows_of(&src, from, y);
        struct pixel_rows out = rows_of(pstDst, to, y);

        if (makes_rgb(pstCscCtrl->eMode))
            yuv_to_rgb_row(&in, &out, src.u16Width, order);
        else
            rgb_to_yuv_row(&in, &out, src.u16Width, order);
    }
    free(memory);
    return MVE_OK;
}

static MI_U8 *alloc_like(MI_IVE_Image_t *copy, const MI_IVE_Image_t *image)
{
    struct cpu_plane planes[3];
    int count = cpu_image_planes(image, planes);
    MI_U32 size = 0;
    MI_U8 *memory;
    int i;

    for (i = 0; i < count; i++)
        size += planes[i].stride * planes[i].rows;
    memory = calloc(1, size ? size : 1);
    *copy = *image;
    size = 0;
    for (i = 0; i < count && memory; i++)
    {
        copy->apu8VirAddr[i] = memory + size;
        size += planes[i].stride * planes[i].rows;
    }
    return memory;
}

MI_S32 mve_cpu_filterandcsc(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterAndCscCtrl_t *pstFltCscCtrl)
{
    MI_IVE_CscCtrl_t csc_ctrl = {.eMode = pstFltCscCtrl->eMode};
    MI_IVE_FilterCtrl_t filter_ctrl;
    MI_IVE_Image_t filtered;
    MI_U8 *memory;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    ret = check_csc(pstSrc, pstDst, csc_ctrl.eMode);
    if (ret)
        return ret;
    memory = alloc_like(&filtered, pstSrc);
    if (!memory)
        return MVE_ERR_NO_MEMORY;

    memcpy(filter_ctrl.as8Mask, pstFltCscCtrl->as8Mask, sizeof(filter_ctrl.as8Mask));
    filter_ctrl.u8Norm = pstFltCscCtrl->u8Norm;
    ret = mve_cpu_filter(mve, pstSrc, &filtered, &filter_ctrl);
    if (!ret)
        ret = mve_cpu_csc(mve, &filtered, pstDst, &csc_ctrl);
    free(memory);
    return ret;
}
