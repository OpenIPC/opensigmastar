/* Operations that compute a pixel from its neighbours, for the processor. */
#include "mve_neon.h"

struct mask
{
    int radius;
    S16 value[MVE_MASK_WIDTH][MVE_MASK_WIDTH + 3];
};

/* The outer ring of a mask is often zero; then only the inner nine values are used. */
static int mask_radius(const S8 *mask)
{
    int x, y;

    for (y = 0; y < MVE_MASK_WIDTH; y++)
        for (x = 0; x < MVE_MASK_WIDTH; x++)
            if ((x % 4 == 0 || y % 4 == 0) && mask[y * MVE_MASK_WIDTH + x])
                return 2;
    return 1;
}

static struct mask make_mask(const S8 *values, int transposed)
{
    struct mask mask = {.radius = mask_radius(values)};
    int x, y, skip = 2 - mask.radius;

    for (y = 0; y < 2 * mask.radius + 1; y++)
        for (x = 0; x < 2 * mask.radius + 1; x++)
            mask.value[y][x] = transposed ? values[(x + skip) * MVE_MASK_WIDTH + y + skip] : values[(y + skip) * MVE_MASK_WIDTH + x + skip];
    return mask;
}

/*
 * Every chroma sample stands for two pixels of a line, and with "rows" also for two lines:
 * the values of the mask that meet the same sample are added.
 */
static struct mask make_chroma_mask(const S8 *values, int rows)
{
    struct mask mask = {.radius = 1};
    int x, y;

    for (y = 0; y < MVE_MASK_WIDTH; y++)
        for (x = 0; x < MVE_MASK_WIDTH; x++)
            mask.value[rows ? y / 2 : y][x / 2] += values[y * MVE_MASK_WIDTH + x];
    return mask;
}

NEON_INLINE int16x8_t widen(const U8 *src)
{
    return vreinterpretq_s16_u16(vmovl_u8(vld1_u8(src)));
}

/* Sums of products, modulo 65536. "pixel" is the distance between the samples of one component. */
NEON_INLINE int16x8_t convolve(const U8 *src, int stride, const struct mask *mask, int radius_x, int radius_y, int pixel)
{
    int16x8_t sum = vdupq_n_s16(0);
    int y;

    src -= radius_y * stride + radius_x * pixel;
    for (y = 0; y < 2 * radius_y + 1; y++, src += stride)
    {
        int16x4_t values = vld1_s16(mask->value[y]);

        sum = vmlaq_lane_s16(sum, widen(src), values, 0);
        sum = vmlaq_lane_s16(sum, widen(src + pixel), values, 1);
        sum = vmlaq_lane_s16(sum, widen(src + 2 * pixel), values, 2);
        if (radius_x == 2)
        {
            sum = vmlaq_lane_s16(sum, widen(src + 3 * pixel), values, 3);
            sum = vmlaq_n_s16(sum, widen(src + 4 * pixel), mask->value[y][4]);
        }
    }
    return sum;
}

struct filter
{
    struct mask mask;
    int16x8_t shift;
};

NEON_INLINE void store_filtered(U8 *out, int16x8_t sum, int16x8_t shift)
{
    uint16x8_t positive = vreinterpretq_u16_s16(vhaddq_s16(vabsq_s16(sum), sum));

    vst1_u8(out, vqmovn_u16(vshlq_u16(positive, shift)));
}

#define FILTER_FUNCTION(name, radius_x, radius_y, pixel)                                                  \
    NEON_INLINE void name(const U8 *src, int stride, U8 *out, U8 *unused, const void *context)             \
    {                                                                                                     \
        const struct filter *filter = context;                                                            \
                                                                                                          \
        store_filtered(out, convolve(src, stride, &filter->mask, radius_x, radius_y, pixel), filter->shift); \
    }

FILTER_FUNCTION(filter_3x3, 1, 1, 1)
FILTER_FUNCTION(filter_5x5, 2, 2, 1)
FILTER_FUNCTION(filter_chroma_420, 1, 1, 2)
FILTER_FUNCTION(filter_chroma_422, 1, 2, 2)
FILTER_FUNCTION(filter_packed_3x3, 1, 1, 3)
FILTER_FUNCTION(filter_packed_5x5, 2, 2, 3)

static struct plane get_plane(const MVE_IMAGE_S *image, int i)
{
    struct plane plane = {image->pu8Addr[i], 1, image->u16Stride[i]};

    return plane;
}

/* The sums have 16 bits: masks whose positive values add up to more are refused. */
static int mask_fits(const S8 *mask, const char *function)
{
    int i, sum = 0;

    for (i = 0; i < MVE_MASK_SIZE; i++)
        sum += MAX(mask[i], 0);
    if (sum <= 127)
        return 1;
    ALGO_ERR("%s() does not support!!\n", function);
    return 0;
}

static MI_RET filter_neon(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_FILTER_CTRL_S *ctrl)
{
    const char *function = "MI_MVE_Filter_Neon";
    struct filter filter = {.mask = make_mask(ctrl->as8Mask, 0), .shift = vdupq_n_s16(ctrl->u8Norm > 7 ? -16 : -ctrl->u8Norm)};
    int width = src->u16Width, height = src->u16Height;
    int small = filter.mask.radius == 1;
    int planes = src->enType == MVE_IMAGE_TYPE_U8C3_PLANAR ? 3 : 1, i;
    MI_RET ret;

    if (mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("size is not the same\n");
        return mve_fail(mve, function, MI_MVE_RET_NOT_SUPPORT);
    }
    if (!mask_fits(ctrl->as8Mask, "MVE_Convolution_U8_Neon"))
        return mve_fail(mve, function, MI_MVE_RET_NOT_SUPPORT);
    switch (src->enType)
    {
    case MVE_IMAGE_TYPE_U8C1:
    case MVE_IMAGE_TYPE_U8C3_PLANAR:
    case MVE_IMAGE_TYPE_YUV420SP:
    case MVE_IMAGE_TYPE_YUV422SP:
        for (i = 0; i < planes; i++)
        {
            if (small)
                each_window(get_plane(src, i), get_plane(dst, i), no_plane, width, height, 1, 1, 8, filter_3x3, &filter);
            else
                each_window(get_plane(src, i), get_plane(dst, i), no_plane, width, height, 2, 2, 8, filter_5x5, &filter);
        }
        break;
    case MVE_IMAGE_TYPE_U8C3_PACKAGE:
        /* The width and the strides are taken as bytes, so only a part of the image is filtered. */
        if (small)
            each_window(get_plane(src, 0), get_plane(dst, 0), no_plane, width, height, 3, 1, 8, filter_packed_3x3, &filter);
        else
            each_window(get_plane(src, 0), get_plane(dst, 0), no_plane, width, height, 6, 2, 8, filter_packed_5x5, &filter);
        break;
    default:
        ALGO_ERR("Source format error\n");
        return mve_fail(mve, function, MI_MVE_RET_NOT_SUPPORT);
    }
    if (src->enType == MVE_IMAGE_TYPE_YUV420SP || src->enType == MVE_IMAGE_TYPE_YUV422SP)
    {
        int is_420 = src->enType == MVE_IMAGE_TYPE_YUV420SP;

        filter.mask = make_chroma_mask(ctrl->as8Mask, is_420);
        if (is_420)
            each_window(get_plane(src, 1), get_plane(dst, 1), no_plane, width, height / 2, 2, 1, 8, filter_chroma_420, &filter);
        else
            each_window(get_plane(src, 1), get_plane(dst, 1), no_plane, width, height, 2, 2, 8, filter_chroma_422, &filter);
    }
    ret = mve_border(dst, 5);
    return ret ? mve_fail(mve, function, ret) : MI_RET_SUCCESS;
}

static U8 filter_sum(int sum, int shift)
{
    sum = shift > 31 ? 0 : MAX(sum, 0) >> shift;
    return MIN(sum, 255);
}

static void filter_luma_plain(const MVE_IMAGE_S *src, U8 *out, const MVE_FILTER_CTRL_S *ctrl)
{
    int width = src->u16Width, stride = src->u16Stride[0];
    int x, y, i, k;

    for (y = 2; y < src->u16Height - 2; y++)
        for (x = 2; x < width - 2; x++)
        {
            const U8 *from = src->pu8Addr[0] + (y - 2) * stride + x - 2;
            int sum = 0;

            for (k = 0; k < MVE_MASK_WIDTH; k++)
                for (i = 0; i < MVE_MASK_WIDTH; i++)
                    sum += ctrl->as8Mask[k * MVE_MASK_WIDTH + i] * from[k * stride + i];
            out[y * width + x] = filter_sum(sum, ctrl->u8Norm);
        }
}

/* Filters the chroma as if it had the size of the luma, and keeps the sample of the first pixel. */
static void filter_chroma_plain(const MVE_IMAGE_S *src, U8 *out, int out_rows, const MVE_FILTER_CTRL_S *ctrl)
{
    int width = src->u16Width, stride = src->u16Stride[1];
    int in_rows = src->enType == MVE_IMAGE_TYPE_YUV420SP ? 2 : 1;
    int x, y, i, k;

    for (y = 0; y < src->u16Height; y += out_rows, out += width)
    {
        if (y < 2 || y >= src->u16Height - 2)
            continue;
        for (x = 2; x < width - 2; x++)
        {
            int sum = 0;

            for (k = 0; k < MVE_MASK_WIDTH; k++)
            {
                const U8 *from = src->pu8Addr[1] + (y + k - 2) / in_rows * stride + x - 2;

                for (i = 0; i < MVE_MASK_WIDTH; i++)
                    sum += ctrl->as8Mask[k * MVE_MASK_WIDTH + i] * from[i / 2 * 2];
            }
            out[x] = filter_sum(sum, ctrl->u8Norm);
        }
    }
}

/* For masks that need more than 16 bits. */
static MI_RET filter_plain(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_FILTER_CTRL_S *ctrl)
{
    const char *function = "MI_MVE_Filter_PureC";
    int width = src->u16Width, height = src->u16Height, area = width * height;
    int out_rows = dst->enType == MVE_IMAGE_TYPE_YUV420SP ? 2 : 1;
    U8 *chroma;
    int y;

    if (mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("Source/Destination format incompatible.\n");
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    if (width < MVE_MASK_WIDTH || height < MVE_MASK_WIDTH)
    {
        ALGO_ERR("Source width/height is smaller than filter size.\n");
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    if (mve_work_buffer(mve, MVE_ALIGN4(area * 3) + MVE_ALIGN4((width + 4) * (height + 4))))
        return mve_fail(mve, function, MI_MVE_RET_MALLOC_ERROR);
    if ((src->enType != MVE_IMAGE_TYPE_U8C1 && src->enType != MVE_IMAGE_TYPE_YUV420SP && src->enType != MVE_IMAGE_TYPE_YUV422SP) ||
        (dst->enType != MVE_IMAGE_TYPE_U8C1 && (dst->enType != MVE_IMAGE_TYPE_YUV420SP && dst->enType != MVE_IMAGE_TYPE_YUV422SP)) ||
        (src->enType == MVE_IMAGE_TYPE_U8C1 && dst->enType != MVE_IMAGE_TYPE_U8C1))
    {
        ALGO_ERR("Source format error\n");
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    }

    chroma = mve->work + area;
    filter_luma_plain(src, mve->work, ctrl);
    if (dst->enType != MVE_IMAGE_TYPE_U8C1)
        filter_chroma_plain(src, chroma, out_rows, ctrl);
    for (y = 2; y < height - 2; y++)
        memcpy(dst->pu8Addr[0] + y * dst->u16Stride[0] + 2, mve->work + y * width + 2, width - 4);
    if (dst->enType != MVE_IMAGE_TYPE_U8C1)
        for (y = 2 / out_rows; y < height / out_rows - 2 / out_rows; y++)
            memcpy(dst->pu8Addr[1] + y * dst->u16Stride[1] + 2, chroma + y * width + 2, width - 4);
    return mve_border(dst, 5);
}

static int small_sum(const S8 *mask)
{
    int i, sum = 0;

    for (i = 0; i < MVE_MASK_SIZE; i++)
        sum += mask[i];
    return sum >= -127 && sum <= 127;
}

MI_RET MI_MVE_Filter(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_FILTER_CTRL_S *pstFltCtrl, bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_filter(pMveHandle, pstSrc, pstDst, pstFltCtrl);
    if (small_sum(pstFltCtrl->as8Mask))
        return filter_neon(pMveHandle, pstSrc, pstDst, pstFltCtrl);
    return filter_plain(pMveHandle, pstSrc, pstDst, pstFltCtrl);
}

/* Filters into an image of its own, then converts the colours. */
static MI_RET filter_and_csc(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_FILTER_AND_CSC_CTRL_S *ctrl)
{
    const char *function = "MI_MVE_FilterAndCSC_Neon";
    int is_small = small_sum(ctrl->as8Mask);
    MVE_IMAGE_S filtered = *src;
    MVE_FILTER_CTRL_S filter = {.u8Norm = ctrl->u8Norm};
    MVE_CSC_CTRL_S csc = {.enMode = ctrl->enMode};
    MI_RET ret = MI_RET_SUCCESS;
    int i;

    if (is_small && mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    memcpy(filter.as8Mask, ctrl->as8Mask, sizeof(filter.as8Mask));
    for (i = 0; i < 3; i++)
        if (src->pu8Addr[i])
        {
            filtered.pu8Addr[i] = calloc(src->u16Height, mve_stride_bytes(src));
            filtered.pu32PhyAddr[i] = filtered.pu8Addr[i];
            if (!filtered.pu8Addr[i])
                ret = MI_MVE_RET_MALLOC_ERROR;
        }
    if (!ret)
    {
        ret = MI_MVE_Filter(mve, src, &filtered, &filter, true);
        /* SigmaStar's library goes on after an error of the plain filter: the result is made from zeros. */
        if (!ret || !is_small)
            ret = MI_MVE_CSC(mve, &filtered, dst, &csc, true);
    }
    for (i = 0; i < 3; i++)
        if (src->pu8Addr[i])
            free(filtered.pu8Addr[i]);
    return ret && is_small ? mve_fail(mve, function, ret) : ret;
}

MI_RET MI_MVE_FilterAndCSC(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_FILTER_AND_CSC_CTRL_S *pstFltCscCtrl,
                           bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_filter_csc(pMveHandle, pstSrc, pstDst, pstFltCscCtrl);
    return filter_and_csc(pMveHandle, pstSrc, pstDst, pstFltCscCtrl);
}

NEON_INLINE void sobel_3x3(const U8 *src, int stride, U8 *out, U8 *unused, const void *mask)
{
    vst1q_s16((S16 *)out, convolve(src, stride, mask, 1, 1, 1));
}

NEON_INLINE void sobel_5x5(const U8 *src, int stride, U8 *out, U8 *unused, const void *mask)
{
    vst1q_s16((S16 *)out, convolve(src, stride, mask, 2, 2, 1));
}

static MI_RET sobel_direction(MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, const S8 *values, int transposed)
{
    struct mask mask = make_mask(values, transposed);

    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("size is not the same\n");
        return MI_MVE_RET_NOT_SUPPORT;
    }
    if (dst->enType != MVE_IMAGE_TYPE_S16C1)
    {
        ALGO_ERR("Destination format must be MVE_IMAGE_TYPE_S16C1.\n");
        return MI_MVE_RET_NOT_SUPPORT;
    }
    if (!mask_fits(values, "MVE_Convolution_S16_Neon"))
        return MI_MVE_RET_NOT_SUPPORT;
    if (mask.radius == 1)
        each_window(first_plane(src, 1), first_plane(dst, 2), no_plane, src->u16Width, src->u16Height, 1, 1, 8, sobel_3x3, &mask);
    else
        each_window(first_plane(src, 1), first_plane(dst, 2), no_plane, src->u16Width, src->u16Height, 2, 2, 8, sobel_5x5, &mask);
    return mve_border(dst, 5);
}

static MI_RET sobel_neon(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *hor, MVE_DST_IMAGE_S *ver, MVE_SOBEL_CTRL_S *ctrl)
{
    MVE_SOBEL_OUT_CTRL_E mode = ctrl->enOutCtrl;
    MI_RET ret = MI_RET_SUCCESS;

    if (mve_enter(mve, "MI_MVE_Sobel_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (src->enType != MVE_IMAGE_TYPE_U8C1)
    {
        ALGO_ERR("Source format must be MVE_IMAGE_TYPE_U8C1.\n");
        return MI_MVE_RET_NOT_SUPPORT;
    }
    if (mode == MVE_SOBEL_OUT_CTRL_BOTH || mode == MVE_SOBEL_OUT_CTRL_HOR)
        ret = sobel_direction(src, hor, ctrl->as8Mask, 0);
    if (!ret && (mode == MVE_SOBEL_OUT_CTRL_BOTH || mode == MVE_SOBEL_OUT_CTRL_VER))
        ret = sobel_direction(src, ver, ctrl->as8Mask, 1);
    return ret;
}

/* The lines are "width" apart, not the stride of the source; both results use the stride of the first. */
static void sobel_direction_plain(MVE_SRC_IMAGE_S *src, S16 *out, int stride, const S8 *mask, int step_x, int step_y)
{
    int width = src->u16Width;
    int x, y, i, k;

    for (y = 2; y < src->u16Height - 2; y++)
        for (x = 2; x < width - 2; x++)
        {
            const U8 *from = src->pu8Addr[0] + (y - 2) * width + x - 2;
            int sum = 0;

            for (k = 0; k < MVE_MASK_WIDTH; k++)
                for (i = 0; i < MVE_MASK_WIDTH; i++)
                    sum += mask[k * step_y + i * step_x] * from[k * width + i];
            out[y * stride + x] = MIN(MAX(sum, -32768), 32767);
        }
}

static MI_RET sobel_plain(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *hor, MVE_DST_IMAGE_S *ver, MVE_SOBEL_CTRL_S *ctrl)
{
    const char *function = "MI_MVE_Sobel_PureC";
    MVE_SOBEL_OUT_CTRL_E mode = ctrl->enOutCtrl;
    MI_RET ret = MI_RET_SUCCESS;

    if (mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    if (src->enType != MVE_IMAGE_TYPE_U8C1)
    {
        ALGO_ERR("Source format must be MVE_IMAGE_TYPE_U8C1.\n");
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    if (hor->enType != MVE_IMAGE_TYPE_S16C1 || ver->enType != MVE_IMAGE_TYPE_S16C1)
    {
        ALGO_ERR("Destination format must be MVE_IMAGE_TYPE_S16C1.\n");
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    if (mode == MVE_SOBEL_OUT_CTRL_BOTH || mode & 1)
    {
        sobel_direction_plain(src, (S16 *)hor->pu8Addr[0], hor->u16Stride[0], ctrl->as8Mask, 1, MVE_MASK_WIDTH);
        ret = mve_border(hor, 5);
    }
    if (mode == MVE_SOBEL_OUT_CTRL_BOTH || mode & 2)
    {
        sobel_direction_plain(src, (S16 *)ver->pu8Addr[0], hor->u16Stride[0], ctrl->as8Mask, MVE_MASK_WIDTH, 1);
        ret = mve_border(ver, 5);
    }
    return ret;
}

MI_RET MI_MVE_Sobel(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDstH, MVE_DST_IMAGE_S *pstDstV,
                    MVE_SOBEL_CTRL_S *pstSobelCtrl, bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDstH) && mve_ive_can_use(pstDstV))
        return mve_ive_sobel(pMveHandle, pstSrc, pstDstH, pstDstV, pstSobelCtrl);
    if (small_sum(pstSobelCtrl->as8Mask))
        return sobel_neon(pMveHandle, pstSrc, pstDstH, pstDstV, pstSobelCtrl);
    return sobel_plain(pMveHandle, pstSrc, pstDstH, pstDstV, pstSobelCtrl);
}

struct gradient
{
    struct mask hor, ver;
    uint16x8_t threshold;
};

/* Bits: 8 and 4 for a negative horizontal and vertical part, 2 for a steep one, 1 for one near a diagonal. */
static const U8 direction_of_bits[16] = {0, 7, 6, 7, 0, 1, 2, 1, 4, 5, 6, 5, 4, 3, 2, 3};

NEON_INLINE uint8x8_t bit_where(uint16x8_t condition, int bit)
{
    return vand_u8(vmovn_u16(condition), vdup_n_u8(bit));
}

NEON_INLINE void magnitude(int16x8_t hor, int16x8_t ver, uint16x8_t threshold, U8 *out_mag, U8 *out_ang, int with_angle)
{
    int16x8_t size_hor = vabsq_s16(hor), size_ver = vabsq_s16(ver);
    uint16x8_t sum = vreinterpretq_u16_s16(vqaddq_s16(size_hor, size_ver));

    vst1q_u16((U16 *)out_mag, vandq_u16(sum, vcgeq_u16(sum, threshold)));
    if (with_angle)
    {
        int16x8_t less = vminq_s16(size_hor, size_ver);
        int16x8_t more = vmaxq_s16(vmaxq_s16(size_hor, size_ver), vdupq_n_s16(1));
        /* tan(67.5 degrees) = 2.414 */
        int16x8_t scaled = vqaddq_s16(vqaddq_s16(vqaddq_s16(vqshlq_n_s16(less, 1), vshrq_n_s16(less, 2)),
                                                 vqaddq_s16(vshrq_n_s16(less, 3), vshrq_n_s16(less, 5))),
                                      vqaddq_s16(vshrq_n_s16(less, 7), vshrq_n_s16(less, 13)));
        uint8x8_t bits = vorr_u8(bit_where(vcltq_s16(hor, vdupq_n_s16(0)), 8), bit_where(vcltq_s16(ver, vdupq_n_s16(0)), 4));
        uint8x8x2_t table = {{vld1_u8(direction_of_bits), vld1_u8(direction_of_bits + 8)}};

        bits = vorr_u8(bits, vorr_u8(bit_where(vcgtq_s16(size_ver, size_hor), 2), bit_where(vcgeq_s16(scaled, more), 1)));
        vst1_u8(out_ang, vtbl2_u8(table, bits));
    }
}

#define GRADIENT_FUNCTION(name, radius, with_angle)                                                     \
    NEON_INLINE void name(const U8 *src, int stride, U8 *out_mag, U8 *out_ang, const void *context)      \
    {                                                                                                   \
        const struct gradient *gradient = context;                                                      \
                                                                                                        \
        magnitude(convolve(src, stride, &gradient->hor, radius, radius, 1),                             \
                  convolve(src, stride, &gradient->ver, radius, radius, 1), gradient->threshold, out_mag, out_ang, with_angle); \
    }

GRADIENT_FUNCTION(magnitude_3x3, 1, 0)
GRADIENT_FUNCTION(magnitude_5x5, 2, 0)
GRADIENT_FUNCTION(magnitude_angle_3x3, 1, 1)
GRADIENT_FUNCTION(magnitude_angle_5x5, 2, 1)

static MI_RET mag_and_ang(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *mag, MVE_DST_IMAGE_S *ang, MVE_MAG_AND_ANG_CTRL_S *ctrl)
{
    struct gradient gradient = {.hor = make_mask(ctrl->as8Mask, 0), .ver = make_mask(ctrl->as8Mask, 1), .threshold = vdupq_n_u16(ctrl->u16Thr)};
    int width = src->u16Width, height = src->u16Height;
    int with_angle = ctrl->enOutCtrl == MVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG;
    MI_RET ret = MI_RET_SUCCESS;

    if (mve_enter(mve, "MI_MVE_MagAndAng_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (gradient.hor.radius == 1 && with_angle)
        each_window(first_plane(src, 1), first_plane(mag, 2), first_plane(ang, 1), width, height, 1, 1, 8, magnitude_angle_3x3, &gradient);
    else if (with_angle)
        each_window(first_plane(src, 1), first_plane(mag, 2), first_plane(ang, 1), width, height, 2, 2, 8, magnitude_angle_5x5, &gradient);
    else if (gradient.hor.radius == 1)
        each_window(first_plane(src, 1), first_plane(mag, 2), no_plane, width, height, 1, 1, 8, magnitude_3x3, &gradient);
    else
        each_window(first_plane(src, 1), first_plane(mag, 2), no_plane, width, height, 2, 2, 8, magnitude_5x5, &gradient);
    if (with_angle)
        ret = mve_border(ang, 5);
    if (ret)
        return mve_fail(mve, "MI_MVE_MagAndAng_Neon", ret);
    return mve_border(mag, 5);
}

static int refuse(const char *message)
{
    ALGO_ERR("%s\n", message);
    return MI_MVE_RET_INVALID_PARAMETER;
}

MI_RET MI_MVE_MagAndAng(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDstMag, MVE_DST_IMAGE_S *pstDstAng,
                        MVE_MAG_AND_ANG_CTRL_S *pstMagAndAngCtrl, bool bInstant)
{
    int with_angle = pstMagAndAngCtrl->enOutCtrl == MVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG;

    if (!with_angle && pstMagAndAngCtrl->enOutCtrl != MVE_MAG_AND_ANG_OUT_CTRL_MAG)
        return refuse("Operation type incompatible.");
    if (!pstSrc || (with_angle && !pstDstAng))
        return refuse("Image pointer is NULL");
    if (with_angle && !mve_same_size(pstSrc, pstDstAng))
        return refuse("Source/Destination dimension is not the same.");
    if (with_angle && (pstSrc->enType != MVE_IMAGE_TYPE_U8C1 || pstDstAng->enType != MVE_IMAGE_TYPE_U8C1))
        return refuse("Source/Destination format is not support.");
    if (!pstDstMag)
        return refuse("Image pointer is NULL");
    if (!mve_same_size(pstSrc, pstDstMag))
        return refuse("Source/Destination dimension is not the same.");
    if (pstSrc->enType != MVE_IMAGE_TYPE_U8C1 || pstDstMag->enType != MVE_IMAGE_TYPE_U16C1)
        return refuse("Source/Destination format is not support.");
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDstMag) && (!pstDstAng || mve_ive_can_use(pstDstAng)))
        return mve_ive_mag_and_ang(pMveHandle, pstSrc, pstDstMag, pstDstAng, pstMagAndAngCtrl);
    return mag_and_ang(pMveHandle, pstSrc, pstDstMag, pstDstAng, pstMagAndAngCtrl);
}

struct morphology
{
    int radius;
    U8 mask[MVE_MASK_WIDTH][MVE_MASK_WIDTH];
};

static struct morphology make_morphology(const U8 *values)
{
    struct morphology m = {.radius = mask_radius((const S8 *)values)};
    int x, y, skip = 2 - m.radius;

    for (y = 0; y < 2 * m.radius + 1; y++)
        for (x = 0; x < 2 * m.radius + 1; x++)
            m.mask[y][x] = values[(y + skip) * MVE_MASK_WIDTH + x + skip] ? 255 : 0;
    return m;
}

/* OR of the pixels where the mask is not zero */
NEON_INLINE uint8x16_t dilate(const U8 *src, int stride, const struct morphology *m, int radius)
{
    uint8x16_t result = vdupq_n_u8(0);
    int x, y;

    src -= radius * stride + radius;
    for (y = 0; y < 2 * radius + 1; y++, src += stride)
        for (x = 0; x < 2 * radius + 1; x++)
            result = vorrq_u8(result, vandq_u8(vld1q_u8(src + x), vdupq_n_u8(m->mask[y][x])));
    return result;
}

/* AND of the pixels where the mask is not zero */
NEON_INLINE uint8x16_t erode(const U8 *src, int stride, const struct morphology *m, int radius)
{
    uint8x16_t result = vdupq_n_u8(255);
    int x, y;

    src -= radius * stride + radius;
    for (y = 0; y < 2 * radius + 1; y++, src += stride)
        for (x = 0; x < 2 * radius + 1; x++)
            result = vandq_u8(result, vornq_u8(vld1q_u8(src + x), vdupq_n_u8(m->mask[y][x])));
    return result;
}

#define MORPHOLOGY_FUNCTION(name, operation, radius)                                              \
    NEON_INLINE void name(const U8 *src, int stride, U8 *out, U8 *unused, const void *context)     \
    {                                                                                             \
        vst1q_u8(out, operation(src, stride, context, radius));                                   \
    }

MORPHOLOGY_FUNCTION(dilate_3x3, dilate, 1)
MORPHOLOGY_FUNCTION(dilate_5x5, dilate, 2)
MORPHOLOGY_FUNCTION(erode_3x3, erode, 1)
MORPHOLOGY_FUNCTION(erode_5x5, erode, 2)

static MI_RET check_formats(struct mve *mve, const char *function, int correct)
{
    if (correct)
        return MI_RET_SUCCESS;
    ALGO_ERR("Source/Destination format incompatible.\n");
    return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
}

MI_RET MI_MVE_Dilate(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_DILATE_CTRL_S *pstDilateCtrl, bool bInstant)
{
    struct morphology m = make_morphology(pstDilateCtrl->au8Mask);

    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_dilate(pMveHandle, pstSrc, pstDst, pstDilateCtrl);
    if (mve_enter(pMveHandle, "MI_MVE_Dilate_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (check_formats(pMveHandle, "MI_MVE_Dilate_Neon", mve_same_size(pstSrc, pstDst) && pstSrc->enType == pstDst->enType))
        return MI_MVE_RET_INVALID_PARAMETER;
    if (m.radius == 1)
        each_window(first_plane(pstSrc, 1), first_plane(pstDst, 1), no_plane, pstSrc->u16Width, pstSrc->u16Height, 1, 1, 16, dilate_3x3, &m);
    else
        each_window(first_plane(pstSrc, 1), first_plane(pstDst, 1), no_plane, pstSrc->u16Width, pstSrc->u16Height, 2, 2, 16, dilate_5x5, &m);
    return mve_border(pstDst, 5);
}

MI_RET MI_MVE_Erode(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_ERODE_CTRL_S *pstErodeCtrl, bool bInstant)
{
    struct morphology m = make_morphology(pstErodeCtrl->au8Mask);

    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_erode(pMveHandle, pstSrc, pstDst, pstErodeCtrl);
    if (mve_enter(pMveHandle, "MI_MVE_Erode_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (check_formats(pMveHandle, "MI_MVE_Erode_Neon", mve_same_size(pstSrc, pstDst) && pstSrc->enType == pstDst->enType))
        return MI_MVE_RET_INVALID_PARAMETER;
    if (m.radius == 1)
        each_window(first_plane(pstSrc, 1), first_plane(pstDst, 1), no_plane, pstSrc->u16Width, pstSrc->u16Height, 1, 1, 16, erode_3x3, &m);
    else
        each_window(first_plane(pstSrc, 1), first_plane(pstDst, 1), no_plane, pstSrc->u16Width, pstSrc->u16Height, 2, 2, 16, erode_5x5, &m);
    return mve_border(pstDst, 5);
}

struct range
{
    uint8x16_t least, most;
};

/* The least and the most of a square, at first of its columns and then of neighbouring columns. */
NEON_INLINE struct range range_of_square(const U8 *src, int stride, int radius)
{
    uint8x16_t low, high, low_next, high_next, line, line_next;
    struct range range;
    int i;

    src -= radius * stride + radius;
    low = high = vld1q_u8(src);
    low_next = high_next = vcombine_u8(vld1_u8(src + 16), vdup_n_u8(0));
    for (i = 0; i < 2 * radius; i++)
    {
        src += stride;
        line = vld1q_u8(src);
        line_next = vcombine_u8(vld1_u8(src + 16), vdup_n_u8(0));
        low = vminq_u8(low, line);
        high = vmaxq_u8(high, line);
        low_next = vminq_u8(low_next, line_next);
        high_next = vmaxq_u8(high_next, line_next);
    }
    range.least = vminq_u8(vminq_u8(low, vextq_u8(low, low_next, 1)), vextq_u8(low, low_next, 2));
    range.most = vmaxq_u8(vmaxq_u8(high, vextq_u8(high, high_next, 1)), vextq_u8(high, high_next, 2));
    if (radius == 2)
    {
        range.least = vminq_u8(range.least, vminq_u8(vextq_u8(low, low_next, 3), vextq_u8(low, low_next, 4)));
        range.most = vmaxq_u8(range.most, vmaxq_u8(vextq_u8(high, high_next, 3), vextq_u8(high, high_next, 4)));
    }
    return range;
}

NEON_INLINE void bernsen(const U8 *src, int stride, U8 *out, const uint8x16_t *threshold, int radius)
{
    struct range range = range_of_square(src, stride, radius);
    uint8x16_t limit = vhaddq_u8(range.least, range.most);

    if (threshold)
        limit = vhaddq_u8(limit, *threshold);
    vst1q_u8(out, vandq_u8(vcgeq_u8(vld1q_u8(src), limit), vdupq_n_u8(1)));
}

#define BERNSEN_FUNCTION(name, radius, threshold)                                              \
    NEON_INLINE void name(const U8 *src, int stride, U8 *out, U8 *unused, const void *context)  \
    {                                                                                          \
        bernsen(src, stride, out, threshold, radius);                                          \
    }

BERNSEN_FUNCTION(bernsen_3x3, 1, NULL)
BERNSEN_FUNCTION(bernsen_5x5, 2, NULL)
BERNSEN_FUNCTION(bernsen_threshold_3x3, 1, context)
BERNSEN_FUNCTION(bernsen_threshold_5x5, 2, context)

MI_RET MI_MVE_Bernsen(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_BERNSEN_CTRL_S *pstBernsenCtrl, bool bInstant)
{
    const char *function = "MI_MVE_Bernsen_Neon";
    uint8x16_t threshold = vdupq_n_u8(pstBernsenCtrl->u8Thr);
    struct plane src = first_plane(pstSrc, 1), dst = first_plane(pstDst, 1);
    int width = pstSrc->u16Width, height = pstSrc->u16Height, size = pstBernsenCtrl->u8WinSize;

    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_bernsen(pMveHandle, pstSrc, pstDst, pstBernsenCtrl);
    if (mve_enter(pMveHandle, function))
        return MI_MVE_RET_INIT_ERROR;
    if (check_formats(pMveHandle, function, mve_same_size(pstSrc, pstDst) && pstSrc->enType == MVE_IMAGE_TYPE_U8C1 &&
                                                pstDst->enType == MVE_IMAGE_TYPE_U8C1))
        return MI_MVE_RET_INVALID_PARAMETER;
    if (pstBernsenCtrl->enMode > MVE_BERNSEN_MODE_THRESH || (size != 3 && size != 5))
        return mve_fail(pMveHandle, function, MI_MVE_RET_INVALID_PARAMETER);
    if (pstBernsenCtrl->enMode == MVE_BERNSEN_MODE_NORMAL && size == 3)
        each_window(src, dst, no_plane, width, height, 1, 1, 16, bernsen_3x3, NULL);
    else if (pstBernsenCtrl->enMode == MVE_BERNSEN_MODE_NORMAL)
        each_window(src, dst, no_plane, width, height, 2, 2, 16, bernsen_5x5, NULL);
    else if (size == 3)
        each_window(src, dst, no_plane, width, height, 1, 1, 16, bernsen_threshold_3x3, &threshold);
    else
        each_window(src, dst, no_plane, width, height, 2, 2, 16, bernsen_threshold_5x5, &threshold);
    return mve_border(pstDst, size);
}

NEON_INLINE void least_3x3(const U8 *src, int stride, U8 *out, U8 *unused, const void *context)
{
    vst1q_u8(out, range_of_square(src, stride, 1).least);
}

NEON_INLINE void most_3x3(const U8 *src, int stride, U8 *out, U8 *unused, const void *context)
{
    vst1q_u8(out, range_of_square(src, stride, 1).most);
}

NEON_INLINE void order(uint8x16_t *a, uint8x16_t *b)
{
    uint8x16_t less = vminq_u8(*a, *b);

    *b = vmaxq_u8(*a, *b);
    *a = less;
}

/* The sorting steps of the nine pixels that the middle one depends on. */
NEON_INLINE void median_3x3(const U8 *src, int stride, U8 *out, U8 *unused, const void *context)
{
    uint8x16_t a = vld1q_u8(src - stride - 1), b = vld1q_u8(src - stride), c = vld1q_u8(src - stride + 1);
    uint8x16_t d = vld1q_u8(src - 1), e = vld1q_u8(src), f = vld1q_u8(src + 1);
    uint8x16_t g = vld1q_u8(src + stride - 1), h = vld1q_u8(src + stride), i = vld1q_u8(src + stride + 1);

    order(&a, &b), order(&b, &c), order(&a, &b);
    order(&d, &e), order(&e, &f), order(&d, &e);
    order(&g, &h), order(&h, &i), order(&g, &h);
    a = vmaxq_u8(vmaxq_u8(a, d), g);
    c = vminq_u8(vminq_u8(c, f), i);
    order(&b, &e);
    e = vmaxq_u8(b, vminq_u8(e, h));
    order(&a, &c);
    vst1q_u8(out, vmaxq_u8(a, vminq_u8(c, e)));
}

MI_RET MI_MVE_OrdStatFilter(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_ORD_STAT_FILTER_CTRL_S *pstOrdStatFltCtrl,
                            bool bInstant)
{
    const char *function = "MI_MVE_OrdStatFilter_Neon";
    struct plane src = first_plane(pstSrc, 1), dst = first_plane(pstDst, 1);
    int width = pstSrc->u16Width, height = pstSrc->u16Height;

    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_ord_stat(pMveHandle, pstSrc, pstDst, pstOrdStatFltCtrl);
    if (mve_enter(pMveHandle, function))
        return MI_MVE_RET_INIT_ERROR;
    if (check_formats(pMveHandle, function, mve_same_size(pstSrc, pstDst) && pstSrc->enType == MVE_IMAGE_TYPE_U8C1 &&
                                                pstDst->enType == MVE_IMAGE_TYPE_U8C1))
        return MI_MVE_RET_INVALID_PARAMETER;
    switch (pstOrdStatFltCtrl->enMode)
    {
    case MVE_ORD_STAT_FILTER_MODE_MEDIAN:
        each_window(src, dst, no_plane, width, height, 1, 1, 16, median_3x3, NULL);
        break;
    case MVE_ORD_STAT_FILTER_MODE_MAX:
        each_window(src, dst, no_plane, width, height, 1, 1, 16, most_3x3, NULL);
        break;
    case MVE_ORD_STAT_FILTER_MODE_MIN:
        each_window(src, dst, no_plane, width, height, 1, 1, 16, least_3x3, NULL);
        break;
    default:
        return mve_fail(pMveHandle, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    return mve_border(pstDst, 3);
}

/* The lines of both images are taken as "width" bytes apart. */
static void lbp_lines(const U8 *src, U8 *dst, int width, int height, int threshold, int absolute)
{
    const int neighbour[8] = {-width - 1, -width, -width + 1, -1, 1, width - 1, width, width + 1};
    int x, y, i;

    for (y = 1; y < height - 1; y++)
        for (x = 1; x < width - 1; x++)
        {
            const U8 *from = src + y * width + x;
            int bits = 0;

            for (i = 0; i < 8; i++)
            {
                int difference = from[neighbour[i]] - from[0];

                bits |= ((absolute ? abs(difference) : difference) >= threshold) << i;
            }
            dst[y * width + x] = bits;
        }
}

MI_RET MI_MVE_LBP(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_LBP_CTRL_S *pstLbpCtrl, bool bInstant)
{
    const char *function = "MI_MVE_LBP_PureC";
    int width = pstSrc->u16Width, height = pstSrc->u16Height;
    const char *message = NULL;

    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_lbp(pMveHandle, pstSrc, pstDst, pstLbpCtrl);
    if (mve_enter(pMveHandle, function))
        return MI_MVE_RET_INIT_ERROR;
    if (pstSrc->enType != MVE_IMAGE_TYPE_U8C1)
        message = "Source format must be MVE_IMAGE_TYPE_U8C1.";
    else if (pstDst->enType != MVE_IMAGE_TYPE_U8C1)
        message = "Destination format must be MVE_IMAGE_TYPE_U8C1.";
    else if (!mve_same_size(pstSrc, pstDst))
        message = "Src/Dst format incompatible.";
    if (message)
    {
        refuse(message);
        return mve_fail(pMveHandle, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    if (pstLbpCtrl->enMode > MVE_LBP_CMP_MODE_ABS)
    {
        mve_fail(pMveHandle, function, MI_MVE_RET_INVALID_PARAMETER);
        return MI_MVE_RET_NOT_SUPPORT;
    }
    if (pstLbpCtrl->enMode == MVE_LBP_CMP_MODE_ABS)
        lbp_lines(pstSrc->pu8Addr[0], pstDst->pu8Addr[0], width, height, pstLbpCtrl->un8BitThr.u8Val, 1);
    else
        lbp_lines(pstSrc->pu8Addr[0], pstDst->pu8Addr[0], width, height, pstLbpCtrl->un8BitThr.s8Val, 0);
    return mve_border(pstDst, 3);
}

/* The width is also used as the stride of both images, as in SigmaStar's library. */
static void gradient(const U8 *src, S8 *dst, int width, int height, const S8 *mask, int transposed, int shift)
{
    int i, k, x, y;

    if (shift > 31)
        shift = 31;
    for (y = 2; y < height - 2; y++)
    {
        for (x = 2; x < width - 2; x++)
        {
            const U8 *window = src + (y - 2) * width + x - 2;
            int sum = 0;

            for (i = 0; i < MVE_MASK_WIDTH; i++)
                for (k = 0; k < MVE_MASK_WIDTH; k++)
                    sum += window[i * width + k] * (transposed ? mask[k * MVE_MASK_WIDTH + i] : mask[i * MVE_MASK_WIDTH + k]);
            sum >>= shift;
            dst[y * width + x] = sum > 127 ? 127 : sum < -128 ? -128 : sum;
        }
    }
}

MI_RET MI_MVE_NormGrad(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDstH, MVE_DST_IMAGE_S *pstDstV, MVE_DST_IMAGE_S *pstDstHV, MVE_NORM_GRAD_CTRL_S *pstNormGradCtrl, bool bInstant)
{
    int width = pstSrc->u16Width, height = pstSrc->u16Height;
    int mode = pstNormGradCtrl->enOutCtrl;
    const char *problem = NULL;
    int i;

    if (mve_enter(pMveHandle, "MI_MVE_NormGrad"))
        return MI_MVE_RET_INIT_ERROR;
    if (pstSrc->enType != MVE_IMAGE_TYPE_U8C1)
        problem = "Source format must be MVE_IMAGE_TYPE_U8C1.";
    else if (pstDstV->enType != MVE_IMAGE_TYPE_S8C1 || pstDstH->enType != MVE_IMAGE_TYPE_S8C1)
        problem = "Destination format must be MVE_IMAGE_TYPE_S8C1.";
    else if (mode == MVE_NORM_GRAD_OUT_CTRL_COMBINE && pstDstHV->enType != MVE_IMAGE_TYPE_S8C2_PACKAGE)
        problem = "Destination HV format must be MVE_IMAGE_TYPE_S8C2_PACKAGE.";
    else if (!mve_same_size(pstSrc, pstDstV) || !mve_same_size(pstSrc, pstDstH))
        problem = "Source/Destination format incompatible.";
    else if (height < MVE_MASK_WIDTH || width < MVE_MASK_WIDTH)
        problem = "Source width/height is smaller than filter size.";
    if (problem)
    {
        ALGO_ERR("%s\n", problem);
        return mve_fail(pMveHandle, "MI_MVE_NormGrad", MI_MVE_RET_INVALID_PARAMETER);
    }

    if (mode == MVE_NORM_GRAD_OUT_CTRL_HOR_AND_VER || mode & MVE_NORM_GRAD_OUT_CTRL_HOR)
    {
        gradient(pstSrc->pu8Addr[0], (S8 *)pstDstH->pu8Addr[0], width, height, pstNormGradCtrl->as8Mask, 0, pstNormGradCtrl->u8Norm);
        mve_border(pstDstH, MVE_MASK_WIDTH);
    }
    if (mode == MVE_NORM_GRAD_OUT_CTRL_HOR_AND_VER || mode & MVE_NORM_GRAD_OUT_CTRL_VER)
    {
        gradient(pstSrc->pu8Addr[0], (S8 *)pstDstV->pu8Addr[0], width, height, pstNormGradCtrl->as8Mask, 1, pstNormGradCtrl->u8Norm);
        mve_border(pstDstV, MVE_MASK_WIDTH);
    }
    for (i = 0; mode == MVE_NORM_GRAD_OUT_CTRL_COMBINE && i < width * height; i++)
    {
        pstDstHV->pu8Addr[0][2 * i] = pstDstH->pu8Addr[0][i];
        pstDstHV->pu8Addr[0][2 * i + 1] = pstDstV->pu8Addr[0][i];
    }
    return MI_RET_SUCCESS;
}
