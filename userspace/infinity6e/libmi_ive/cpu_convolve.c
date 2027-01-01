#include "cpu.h"

#define KERNEL_WIDTH     5
#define GROUP_WEIGHT     128
#define GROUP_MAX        (KERNEL_WIDTH * KERNEL_WIDTH)
#define TAP_MAX          (3 * KERNEL_WIDTH * KERNEL_WIDTH + 2 * GROUP_MAX)
#define NEON_WEIGHT_MAX  127
#define NEON_SHIFT_MAX   7

struct tap
{
    const MI_U8 *source;
    MI_U8        line;
    MI_S8        offset;
    MI_U8        weight;
};

struct tap_group
{
    const struct tap *positive;
    const struct tap *negative;
    const struct tap *end;
};

struct tap_set
{
    int              groups;
    int              count;
    int              magnitude;
    struct tap_group group[GROUP_MAX];
    struct tap       taps[TAP_MAX];
};

struct weights
{
    int    columns;
    int    first_column;
    MI_S16 value[KERNEL_WIDTH][KERNEL_WIDTH];
};

typedef MI_U16 tap_table[KERNEL_WIDTH][KERNEL_WIDTH];
typedef const MI_U8 *line_window[KERNEL_WIDTH];

static struct tap *add_group_taps(struct tap *tap, tap_table left, const struct weights *weights, int step)
{
    struct tap *first = tap;
    int room = GROUP_WEIGHT;
    int row, column;

    for (row = 0; row < KERNEL_WIDTH; row++)
        for (column = 0; column < weights->columns && room; column++)
        {
            int part = CPU_MIN(left[row][column], room);

            if (!part)
                continue;
            tap->line = row;
            tap->offset = (weights->first_column + column) * step;
            tap->weight = part;
            tap++;
            left[row][column] -= part;
            room -= part;
        }
    if ((tap - first) % 2)
        *tap++ = (struct tap){.weight = 0};
    return tap;
}

static void build_taps(struct tap_set *set, const struct weights *weights, int step)
{
    tap_table positive = {{0}}, negative = {{0}};
    int positive_sum = 0, negative_sum = 0;
    struct tap *tap = set->taps;
    int row, column, i;

    set->magnitude = 0;
    for (row = 0; row < KERNEL_WIDTH; row++)
        for (column = 0; column < weights->columns; column++)
        {
            int weight = weights->value[row][column];

            positive[row][column] = CPU_MAX(weight, 0);
            negative[row][column] = CPU_MAX(-weight, 0);
            positive_sum += positive[row][column];
            negative_sum += negative[row][column];
        }

    set->groups = (CPU_MAX(CPU_MAX(positive_sum, negative_sum), 1) + GROUP_WEIGHT - 1) / GROUP_WEIGHT;
    for (i = 0; i < set->groups; i++)
    {
        set->group[i].positive = tap;
        tap = add_group_taps(tap, positive, weights, step);
        set->group[i].negative = tap;
        tap = add_group_taps(tap, negative, weights, step);
        set->group[i].end = tap;
    }
    set->count = tap - set->taps;
}

static void weights_from_mask(struct weights *weights, const MI_S8 *mask, int transpose)
{
    int row, column;

    weights->columns = KERNEL_WIDTH;
    weights->first_column = -CPU_MAX_RADIUS;
    for (row = 0; row < KERNEL_WIDTH; row++)
        for (column = 0; column < KERNEL_WIDTH; column++)
            weights->value[row][column] = transpose ? mask[column * KERNEL_WIDTH + row] : mask[row * KERNEL_WIDTH + column];
}

static void aim_taps(struct tap_set *set, const line_window lines)
{
    int i;

    for (i = 0; i < set->count; i++)
        set->taps[i].source = lines[set->taps[i].line] + set->taps[i].offset;
}

CPU_INLINE int16x8x2_t sum_group(const struct tap_group *group, int x)
{
    uint16x8_t low = vdupq_n_u16(0), high = vdupq_n_u16(0);
    const struct tap *tap;
    int16x8x2_t sum;

    for (tap = group->positive; tap < group->negative; tap += 2)
    {
        uint8x16_t first = vld1q_u8(tap[0].source + x), second = vld1q_u8(tap[1].source + x);
        uint8x8_t first_weight = vld1_dup_u8(&tap[0].weight), second_weight = vld1_dup_u8(&tap[1].weight);

        low = vmlal_u8(vmlal_u8(low, vget_low_u8(first), first_weight), vget_low_u8(second), second_weight);
        high = vmlal_u8(vmlal_u8(high, vget_high_u8(first), first_weight), vget_high_u8(second), second_weight);
    }
    for (; tap < group->end; tap += 2)
    {
        uint8x16_t first = vld1q_u8(tap[0].source + x), second = vld1q_u8(tap[1].source + x);
        uint8x8_t first_weight = vld1_dup_u8(&tap[0].weight), second_weight = vld1_dup_u8(&tap[1].weight);

        low = vmlsl_u8(vmlsl_u8(low, vget_low_u8(first), first_weight), vget_low_u8(second), second_weight);
        high = vmlsl_u8(vmlsl_u8(high, vget_high_u8(first), first_weight), vget_high_u8(second), second_weight);
    }
    sum.val[0] = vreinterpretq_s16_u16(low);
    sum.val[1] = vreinterpretq_s16_u16(high);
    return sum;
}

CPU_INLINE int16x8x2_t sum_wrapped(const struct tap_set *set, int x)
{
    int16x8x2_t total = sum_group(&set->group[0], x);
    int i;

    for (i = 1; i < set->groups; i++)
    {
        int16x8x2_t part = sum_group(&set->group[i], x);

        total.val[0] = vaddq_s16(total.val[0], part.val[0]);
        total.val[1] = vaddq_s16(total.val[1], part.val[1]);
    }
    return total;
}

CPU_INLINE int32x4x4_t sum_wide(const struct tap_set *set, int x)
{
    int32x4x4_t total;
    int i;

    total.val[0] = total.val[1] = total.val[2] = total.val[3] = vdupq_n_s32(0);
    for (i = 0; i < set->groups; i++)
    {
        int16x8x2_t part = sum_group(&set->group[i], x);

        total.val[0] = vaddw_s16(total.val[0], vget_low_s16(part.val[0]));
        total.val[1] = vaddw_s16(total.val[1], vget_high_s16(part.val[0]));
        total.val[2] = vaddw_s16(total.val[2], vget_low_s16(part.val[1]));
        total.val[3] = vaddw_s16(total.val[3], vget_high_s16(part.val[1]));
    }
    return total;
}

CPU_INLINE int16x8_t output_short(int16x8_t sum, int magnitude)
{
    return magnitude ? vqabsq_s16(sum) : vmaxq_s16(sum, vdupq_n_s16(0));
}

CPU_INLINE int32x4_t output_wide(int32x4_t sum, int magnitude)
{
    return magnitude ? vqabsq_s32(sum) : vmaxq_s32(sum, vdupq_n_s32(0));
}

static void smooth_row(const struct tap_set *set, MI_U8 *dst, int left, int right, int shift)
{
    int32x4_t shift_wide = vdupq_n_s32(-CPU_MIN(shift, 31));
    int16x8_t shift_short = vdupq_n_s16(-CPU_MIN(shift, 15));
    int x;

    if (set->groups == 1)
    {
        for (x = left; x < right; x += CPU_VECTOR)
        {
            int16x8x2_t sum = sum_group(&set->group[0], x);
            uint8x8_t low = vqmovun_s16(vshlq_s16(output_short(sum.val[0], set->magnitude), shift_short));
            uint8x8_t high = vqmovun_s16(vshlq_s16(output_short(sum.val[1], set->magnitude), shift_short));

            cpu_store_u8(dst + x, vcombine_u8(low, high), right - x);
        }
        return;
    }
    for (x = left; x < right; x += CPU_VECTOR)
    {
        int32x4x4_t sum = sum_wide(set, x);
        uint16x4_t part[4];
        int i;

        for (i = 0; i < 4; i++)
            part[i] = vqmovun_s32(vshlq_s32(output_wide(sum.val[i], set->magnitude), shift_wide));
        cpu_store_u8(dst + x, vcombine_u8(vqmovn_u16(vcombine_u16(part[0], part[1])), vqmovn_u16(vcombine_u16(part[2], part[3]))), right - x);
    }
}

static MI_U8 smooth_first_reflected(const MI_S8 *mask, const line_window lines, int component, int shift)
{
    int sum = 0;
    int row;

    for (row = 0; row < KERNEL_WIDTH; row++, mask += KERNEL_WIDTH)
        sum += (mask[0] + mask[4]) * lines[row][component + 2] + (mask[1] + mask[2] + mask[3]) * lines[row][component];
    return CPU_MIN(CPU_MAX(sum, 0) >> CPU_MIN(shift, 31), 255);
}

static MI_S32 smooth_plane(struct tap_set *set, const struct cpu_plane *src, const struct cpu_plane *dst, int channels, int margin, int padding, int shift)
{
    int width = src->row_bytes / channels;
    int height = src->rows;
    struct cpu_lines lines;
    MI_S32 ret;
    int y, i;

    ret = cpu_lines_open(&lines, src->data, src->stride, width, height, channels, CPU_MAX_RADIUS, padding);
    if (ret)
        return ret;
    for (y = margin; y < height - margin; y++)
    {
        line_window window;

        for (i = 0; i < KERNEL_WIDTH; i++)
            window[i] = cpu_lines_get(&lines, y + i - CPU_MAX_RADIUS);
        aim_taps(set, window);
        smooth_row(set, dst->data + y * dst->stride, margin * channels, (width - margin) * channels, shift);
    }
    cpu_lines_close(&lines);
    return MVE_OK;
}

static int full_size_line(int y, int height, int padding)
{
    if (padding == MVE_PADDING_REFLECT)
        y = y < 0 ? -y : y >= height ? 2 * (height - 1) - y : y;
    return CPU_MIN(CPU_MAX(y, 0), height - 1);
}

static MI_S32 smooth_shared_chroma(const MI_IVE_FilterCtrl_t *ctrl, const MI_IVE_Image_t *src_image, const struct cpu_plane *src,
                                   const MI_IVE_Image_t *dst_image, const struct cpu_plane *dst, int margin, int padding, int shift, int magnitude)
{
    int src_shift = src_image->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP;
    int dst_shift = dst_image->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP;
    int height = src_image->u16Height;
    int pairs = (src_image->u16Width + 1) / 2;
    int side = margin ? 1 : 0;
    struct weights weights = {.columns = 3, .first_column = -1};
    struct cpu_lines lines;
    struct tap_set set;
    MI_S32 ret;
    int row, i;

    for (row = 0; row < KERNEL_WIDTH; row++)
    {
        const MI_S8 *mask = &ctrl->as8Mask[row * KERNEL_WIDTH];

        weights.value[row][0] = mask[0] + mask[1];
        weights.value[row][1] = mask[2] + mask[3];
        weights.value[row][2] = mask[4];
    }
    build_taps(&set, &weights, 2);
    set.magnitude = magnitude;

    ret = cpu_lines_open(&lines, src->data, src->stride, pairs, height >> src_shift, 2, 1, MVE_PADDING_REPLICATE);
    if (ret)
        return ret;
    lines.row_bytes = CPU_MIN(pairs * 2, (int)src->stride);
    for (row = 0; row < (int)dst->rows; row++)
    {
        int y = row << dst_shift;
        MI_U8 *out = dst->data + row * dst->stride;
        line_window window;

        if (y < margin || y >= height - margin)
            continue;
        for (i = 0; i < KERNEL_WIDTH; i++)
            window[i] = cpu_lines_get(&lines, full_size_line(y + i - CPU_MAX_RADIUS, height, padding) >> src_shift);
        aim_taps(&set, window);
        smooth_row(&set, out, side * 2, CPU_MIN((pairs - side) * 2, (int)dst->stride), shift);
        if (padding == MVE_PADDING_REFLECT)
            for (i = 0; i < 2; i++)
                out[i] = smooth_first_reflected(ctrl->as8Mask, window, i, shift);
    }
    cpu_lines_close(&lines);
    return MVE_OK;
}

static int is_luma_first(MI_IVE_ImageType_e type)
{
    return type == E_MI_IVE_IMAGE_TYPE_U8C1 || type == E_MI_IVE_IMAGE_TYPE_YUV420SP || type == E_MI_IVE_IMAGE_TYPE_YUV422SP;
}

static MI_S32 filter_full_size(const MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_FilterCtrl_t *ctrl, int padding, int magnitude)
{
    struct cpu_plane from[3], to[3];
    struct weights weights;
    struct tap_set set;
    int margin = cpu_pads_input(padding) ? 0 : CPU_MAX_RADIUS;
    MI_S32 ret;

    if (!cpu_same_size(src, dst) || src->u16Width < KERNEL_WIDTH || src->u16Height < KERNEL_WIDTH)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!is_luma_first(src->eType) || !is_luma_first(dst->eType))
        return MVE_ERR_ILLEGAL_PARAM;

    cpu_image_planes(src, from);
    cpu_image_planes(dst, to);
    weights_from_mask(&weights, ctrl->as8Mask, 0);
    build_taps(&set, &weights, 1);
    set.magnitude = magnitude;
    ret = smooth_plane(&set, &from[0], &to[0], 1, margin, padding, ctrl->u8Norm);
    if (!ret && src->eType != E_MI_IVE_IMAGE_TYPE_U8C1 && dst->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        ret = smooth_shared_chroma(ctrl, src, &from[1], dst, &to[1], margin, padding, ctrl->u8Norm, magnitude);
    return ret ? ret : mve_cpu_border(dst, KERNEL_WIDTH, padding);
}

static int weights_exceed_short(const MI_S8 *mask)
{
    int positive = 0, negative = 0;
    int i;

    for (i = 0; i < MI_IVE_MASK_SIZE_5X5; i++)
        if (mask[i] > 0)
            positive += mask[i];
        else
            negative -= mask[i];
    return positive > NEON_WEIGHT_MAX || negative > NEON_WEIGHT_MAX;
}

static int mask_radius(const MI_S8 *mask)
{
    int i;

    for (i = 0; i < MI_IVE_MASK_SIZE_5X5; i++)
    {
        int row = i / KERNEL_WIDTH, column = i % KERNEL_WIDTH;

        if (mask[i] && (row == 0 || row == KERNEL_WIDTH - 1 || column == 0 || column == KERNEL_WIDTH - 1))
            return 2;
    }
    return 1;
}

static MI_S32 filter_per_plane(const MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_FilterCtrl_t *ctrl, int padding, int immediate)
{
    struct cpu_plane from[3], to[3];
    MI_IVE_Image_t same_type;
    int channels = src->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE ? 3 : 1;
    int shift = ctrl->u8Norm > NEON_SHIFT_MAX ? 15 : ctrl->u8Norm;
    int radius = mask_radius(ctrl->as8Mask);
    int magnitude = radius == 1 && !immediate;
    struct weights weights;
    struct tap_set set;
    MI_S32 ret = MVE_OK;
    int planes, i;

    if (!cpu_same_size(src, dst) || weights_exceed_short(ctrl->as8Mask))
        return MVE_ERR_NOT_SUPPORTED;
    if (!is_luma_first(src->eType) && src->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE && src->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR)
        return MVE_ERR_NOT_SUPPORTED;

    planes = cpu_image_planes(src, from);
    same_type = *dst;
#ifdef MVE_API_2020
    same_type.eType = src->eType;
#endif
    if (cpu_image_planes(&same_type, to) != planes)
        return MVE_ERR_NOT_SUPPORTED;
    for (i = 0; i < planes; i++)
        if (from[i].rows != to[i].rows || from[i].row_bytes != to[i].row_bytes)
            return MVE_ERR_NOT_SUPPORTED;

    weights_from_mask(&weights, ctrl->as8Mask, 0);
    build_taps(&set, &weights, channels);
    set.magnitude = magnitude;
    if (src->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP || src->eType == E_MI_IVE_IMAGE_TYPE_YUV422SP)
    {
        int chroma_margin = src->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP ? 2 : radius;

        ret = smooth_shared_chroma(ctrl, src, &from[1], dst, &to[1], chroma_margin, padding, shift, 0);
        planes = 1;
    }
    for (i = 0; i < planes && !ret; i++)
        ret = smooth_plane(&set, &from[i], &to[i], channels, radius, padding, shift);
    return ret ? ret : mve_cpu_border(dst, KERNEL_WIDTH, padding);
}

#ifdef MVE_API_2020
#define FITS_ENGINE(image) mve_image_fits_engine(image)
#define IS_IMMEDIATE(mve) ((mve)->immediate)
#else
#define FITS_ENGINE(image) 0
#define IS_IMMEDIATE(mve) 1
#endif

static int short_kernel_applies(int padding, const MI_S8 *mask, int fits_engine)
{
    int sum = 0;
    int i;

    for (i = 0; i < MI_IVE_MASK_SIZE_5X5; i++)
        sum += mask[i];
    return fits_engine || (!cpu_pads_input(padding) && sum >= -NEON_WEIGHT_MAX && sum <= NEON_WEIGHT_MAX);
}

MI_S32 mve_cpu_filter(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterCtrl_t *pstFltCtrl)
{
    MI_IVE_Image_t src;
    void *memory;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_image_has_memory(pstSrc) || !cpu_image_has_memory(pstDst))
        return MVE_ERR_NULL_PTR;
    ret = cpu_image_detach(&src, pstSrc, pstDst, &memory);
    if (ret)
        return ret;
    if (short_kernel_applies(mve->padding, pstFltCtrl->as8Mask, IS_IMMEDIATE(mve) && FITS_ENGINE(pstSrc) && FITS_ENGINE(pstDst)))
        ret = filter_per_plane(&src, pstDst, pstFltCtrl, cpu_pads_input(mve->padding) ? 0 : mve->padding, IS_IMMEDIATE(mve));
    else
        ret = filter_full_size(&src, pstDst, pstFltCtrl, mve->padding, !IS_IMMEDIATE(mve));
    free(memory);
    return ret;
}

static void gradient_row(const struct tap_set *set, MI_S16 *dst, int left, int right)
{
    int x;

    for (x = left; x < right; x += CPU_VECTOR)
    {
        uint16x8x2_t out;

        if (set->groups == 1)
        {
            int16x8x2_t sum = sum_group(&set->group[0], x);

            out.val[0] = vreinterpretq_u16_s16(sum.val[0]);
            out.val[1] = vreinterpretq_u16_s16(sum.val[1]);
        }
        else
        {
            int32x4x4_t sum = sum_wide(set, x);

            out.val[0] = vreinterpretq_u16_s16(vcombine_s16(vqmovn_s32(sum.val[0]), vqmovn_s32(sum.val[1])));
            out.val[1] = vreinterpretq_u16_s16(vcombine_s16(vqmovn_s32(sum.val[2]), vqmovn_s32(sum.val[3])));
        }
        cpu_store_u16(dst + x, out, right - x);
    }
}

static MI_S32 gradient_images(const MI_IVE_Image_t *src, MI_IVE_Image_t *horizontal, MI_IVE_Image_t *vertical, const MI_S8 *mask, int margin, int padding)
{
    MI_IVE_Image_t *image[2] = {horizontal, vertical};
    int width = src->u16Width, height = src->u16Height;
    struct tap_set set[2];
    struct cpu_lines lines;
    MI_S32 ret;
    int y, i;

    for (i = 0; i < 2; i++)
    {
        struct weights weights;

        weights_from_mask(&weights, mask, i);
        build_taps(&set[i], &weights, 1);
    }
    ret = cpu_lines_open(&lines, src->apu8VirAddr[0], src->azu16Stride[0], width, height, 1, CPU_MAX_RADIUS, padding);
    if (ret)
        return ret;
    for (y = margin; y < height - margin; y++)
    {
        line_window window;

        for (i = 0; i < KERNEL_WIDTH; i++)
            window[i] = cpu_lines_get(&lines, y + i - CPU_MAX_RADIUS);
        for (i = 0; i < 2; i++)
            if (image[i])
            {
                aim_taps(&set[i], window);
                gradient_row(&set[i], (MI_S16 *)image[i]->apu8VirAddr[0] + y * image[i]->azu16Stride[0], margin, width - margin);
            }
    }
    cpu_lines_close(&lines);
    for (i = 0; i < 2 && !ret; i++)
        if (image[i])
            ret = mve_cpu_border(image[i], KERNEL_WIDTH, padding);
    return ret;
}

static MI_S32 detach_from_both(MI_IVE_Image_t *src, const MI_IVE_Image_t *image, const MI_IVE_Image_t *first, const MI_IVE_Image_t *second, int second_bytes, void **memory)
{
    MI_S32 ret = MVE_OK;

    *src = *image;
    *memory = NULL;
    if (first)
        ret = cpu_pixels_detach(src, image, 1, first, 2, memory);
    if (!ret && !*memory && second)
        ret = cpu_pixels_detach(src, image, 1, second, second_bytes, memory);
    return ret;
}

MI_S32 mve_cpu_sobel(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstSobelCtrl)
{
    MI_U32 control = pstSobelCtrl->eOutCtrl;
    int with_horizontal = control == E_MI_IVE_SOBEL_OUT_CTRL_BOTH || (control & E_MI_IVE_SOBEL_OUT_CTRL_HOR);
    int with_vertical = control == E_MI_IVE_SOBEL_OUT_CTRL_BOTH || (control & E_MI_IVE_SOBEL_OUT_CTRL_VER);
    MI_IVE_Image_t src;
    int margin = 0;
    void *memory;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!pstSrc)
        return MVE_ERR_ILLEGAL_PARAM;
    if (short_kernel_applies(mve->padding, pstSobelCtrl->as8Mask, FITS_ENGINE(pstSrc) && FITS_ENGINE(pstDstH) && FITS_ENGINE(pstDstV)))
    {
        if (control > E_MI_IVE_SOBEL_OUT_CTRL_VER)
            return MVE_ERR_ILLEGAL_PARAM;
        if (weights_exceed_short(pstSobelCtrl->as8Mask) || pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
            return MVE_ERR_NOT_SUPPORTED;
#ifdef MVE_API_2020
        if ((with_horizontal && !cpu_same_size(pstSrc, pstDstH)) || (with_vertical && !cpu_same_size(pstSrc, pstDstV)))
            return MVE_ERR_NOT_SUPPORTED;
        if ((with_horizontal && pstDstH->eType != E_MI_IVE_IMAGE_TYPE_S16C1) || (with_vertical && pstDstV->eType != E_MI_IVE_IMAGE_TYPE_S16C1))
            return MVE_ERR_NOT_SUPPORTED;
#endif
        margin = mask_radius(pstSobelCtrl->as8Mask);
    }
    else if (!cpu_pads_input(mve->padding))
    {
        margin = CPU_MAX_RADIUS;
    }
    if (!with_horizontal)
        pstDstH = NULL;
    if (!with_vertical)
        pstDstV = NULL;
    if ((pstDstH && !cpu_fits_in(pstSrc, pstDstH)) || (pstDstV && !cpu_fits_in(pstSrc, pstDstV)))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || (pstDstH && !pstDstH->apu8VirAddr[0]) || (pstDstV && !pstDstV->apu8VirAddr[0]))
        return MVE_ERR_NULL_PTR;

    ret = detach_from_both(&src, pstSrc, pstDstH, pstDstV, 2, &memory);
    if (ret)
        return ret;
    ret = gradient_images(&src, pstDstH, pstDstV, pstSobelCtrl->as8Mask, margin, mve->padding);
    free(memory);
    return ret;
}

static const MI_U8 direction_names[16] = {0, 7, 6, 7, 0, 1, 2, 1, 4, 5, 6, 5, 4, 3, 2, 3};

CPU_INLINE int16x8_t scale_tangent(int16x8_t value)
{
    int16x8_t coarse = vqaddq_s16(vqshlq_n_s16(value, 1), vshrq_n_s16(value, 2));
    int16x8_t middle = vqaddq_s16(vshrq_n_s16(value, 3), vshrq_n_s16(value, 5));
    int16x8_t fine = vqaddq_s16(vshrq_n_s16(value, 7), vshrq_n_s16(value, 13));

    return vqaddq_s16(vqaddq_s16(coarse, middle), fine);
}

CPU_INLINE uint8x8_t direction_code(uint16x8_t across_negative, uint16x8_t down_negative, uint16x8_t down_larger, uint16x8_t diagonal)
{
    uint8x8_t code = vand_u8(vmovn_u16(across_negative), vdup_n_u8(8));

    code = vorr_u8(code, vand_u8(vmovn_u16(down_negative), vdup_n_u8(4)));
    code = vorr_u8(code, vand_u8(vmovn_u16(down_larger), vdup_n_u8(2)));
    return vorr_u8(code, vand_u8(vmovn_u16(diagonal), vdup_n_u8(1)));
}

CPU_INLINE uint8x8_t direction_short(int16x8_t across, int16x8_t down)
{
    int16x8_t across_size = vabsq_s16(across), down_size = vabsq_s16(down);
    int16x8_t large = vmaxq_s16(vmaxq_s16(across_size, down_size), vdupq_n_s16(1));
    uint16x8_t diagonal = vcgeq_s16(scale_tangent(vminq_s16(across_size, down_size)), large);

    return direction_code(vcltq_s16(across, vdupq_n_s16(0)), vcltq_s16(down, vdupq_n_s16(0)), vcgtq_s16(down_size, across_size), diagonal);
}

CPU_INLINE uint32x4_t is_diagonal_wide(int32x4_t across, int32x4_t down)
{
    int32x4_t large = vmaxq_s32(vmaxq_s32(across, down), vdupq_n_s32(1));
    int32x4_t small = vminq_s32(across, down);
    int32x4_t scaled = vshlq_n_s32(small, 1);

    scaled = vsraq_n_s32(scaled, small, 2);
    scaled = vsraq_n_s32(scaled, small, 3);
    scaled = vsraq_n_s32(scaled, small, 5);
    scaled = vsraq_n_s32(scaled, small, 7);
    scaled = vsraq_n_s32(scaled, small, 13);
    return vcgeq_s32(scaled, large);
}

CPU_INLINE uint8x8_t direction_wide(int32x4_t across_low, int32x4_t across_high, int32x4_t down_low, int32x4_t down_high)
{
    int32x4_t zero = vdupq_n_s32(0);
    int32x4_t across_size_low = vabsq_s32(across_low), across_size_high = vabsq_s32(across_high);
    int32x4_t down_size_low = vabsq_s32(down_low), down_size_high = vabsq_s32(down_high);

#define NARROW(low, high) vcombine_u16(vmovn_u32(low), vmovn_u32(high))
    return direction_code(NARROW(vcltq_s32(across_low, zero), vcltq_s32(across_high, zero)),
                          NARROW(vcltq_s32(down_low, zero), vcltq_s32(down_high, zero)),
                          NARROW(vcgtq_s32(down_size_low, across_size_low), vcgtq_s32(down_size_high, across_size_high)),
                          NARROW(is_diagonal_wide(across_size_low, down_size_low), is_diagonal_wide(across_size_high, down_size_high)));
#undef NARROW
}

CPU_INLINE uint8x16_t name_directions(uint8x8_t low, uint8x8_t high)
{
    uint8x8x2_t names = {{vld1_u8(direction_names), vld1_u8(direction_names + 8)}};

    return vcombine_u8(vtbl2_u8(names, low), vtbl2_u8(names, high));
}

CPU_INLINE uint16x8_t keep_strong(uint16x8_t magnitude, uint16x8_t threshold)
{
    return vandq_u16(magnitude, vcgeq_u16(magnitude, threshold));
}

static void magnitude_row_short(const struct tap_set set[2], MI_U8 *magnitude, MI_U8 *angle, int left, int right, MI_U16 threshold, int signed_limit)
{
    uint16x8_t limit = vdupq_n_u16(threshold);
    int x, i;

    for (x = left; x < right; x += CPU_VECTOR)
    {
        int16x8x2_t across = sum_wrapped(&set[0], x);
        int16x8x2_t down = sum_wrapped(&set[1], x);
        uint16x8x2_t out;

        for (i = 0; i < 2; i++)
        {
            int16x8_t across_size = vabsq_s16(across.val[i]), down_size = vabsq_s16(down.val[i]);

            out.val[i] = vreinterpretq_u16_s16(signed_limit ? vqaddq_s16(across_size, down_size) : vaddq_s16(across_size, down_size));
            out.val[i] = keep_strong(out.val[i], limit);
        }
        cpu_store_u16(magnitude + x * 2, out, right - x);
        if (angle)
            cpu_store_u8(angle + x, name_directions(direction_short(across.val[0], down.val[0]), direction_short(across.val[1], down.val[1])), right - x);
    }
}

static void magnitude_row_wide(const struct tap_set set[2], MI_U8 *magnitude, MI_U8 *angle, int left, int right, MI_U16 threshold)
{
    uint16x8_t limit = vdupq_n_u16(threshold);
    int x, i;

    for (x = left; x < right; x += CPU_VECTOR)
    {
        int32x4x4_t across = sum_wide(&set[0], x);
        int32x4x4_t down = sum_wide(&set[1], x);
        uint16x4_t sum[4];
        uint16x8x2_t out;

        for (i = 0; i < 4; i++)
            sum[i] = vqmovn_u32(vreinterpretq_u32_s32(vaddq_s32(vabsq_s32(across.val[i]), vabsq_s32(down.val[i]))));
        out.val[0] = keep_strong(vcombine_u16(sum[0], sum[1]), limit);
        out.val[1] = keep_strong(vcombine_u16(sum[2], sum[3]), limit);
        cpu_store_u16(magnitude + x * 2, out, right - x);
        if (angle)
            cpu_store_u8(angle + x, name_directions(direction_wide(across.val[0], across.val[1], down.val[0], down.val[1]),
                                                    direction_wide(across.val[2], across.val[3], down.val[2], down.val[3])), right - x);
    }
}

static MI_S32 magnitude_images(const MI_IVE_Image_t *src, MI_IVE_Image_t *magnitude, MI_IVE_Image_t *angle, const MI_IVE_MagAndAngCtrl_t *ctrl, int padding)
{
    int width = src->u16Width, height = src->u16Height;
    int pads = cpu_pads_input(padding);
    int margin = pads ? 0 : mask_radius(ctrl->as8Mask);
    struct tap_set set[2];
    struct cpu_lines lines;
    MI_S32 ret;
    int y, i;

    for (i = 0; i < 2; i++)
    {
        struct weights weights;

        weights_from_mask(&weights, ctrl->as8Mask, i);
        build_taps(&set[i], &weights, 1);
    }
    ret = cpu_lines_open(&lines, src->apu8VirAddr[0], src->azu16Stride[0], width, height, 1, CPU_MAX_RADIUS, padding);
    if (ret)
        return ret;
    for (y = margin; y < height - margin; y++)
    {
        MI_U8 *magnitude_row = magnitude->apu8VirAddr[0] + y * magnitude->azu16Stride[0] * 2;
        MI_U8 *angle_row = angle ? angle->apu8VirAddr[0] + y * angle->azu16Stride[0] : NULL;
        line_window window;

        for (i = 0; i < KERNEL_WIDTH; i++)
            window[i] = cpu_lines_get(&lines, y + i - CPU_MAX_RADIUS);
        aim_taps(&set[0], window);
        aim_taps(&set[1], window);
        if (!pads || set[0].groups == 1)
            magnitude_row_short(set, magnitude_row, angle_row, margin, width - margin, ctrl->u16Thr, !pads);
        else
            magnitude_row_wide(set, magnitude_row, angle_row, margin, width - margin, ctrl->u16Thr);
    }
    cpu_lines_close(&lines);
    return MVE_OK;
}

MI_S32 mve_cpu_magandang(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag, MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstMagAndAngCtrl)
{
    MI_IVE_Image_t *angle = pstMagAndAngCtrl->eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG ? pstDstAng : NULL;
    MI_IVE_Image_t src;
    void *memory;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_pads_input(mve->padding) && (MI_U32)pstMagAndAngCtrl->eOutCtrl >= E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAX)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!cpu_fits_in(pstSrc, pstDstMag) || (angle && !cpu_fits_in(pstSrc, angle)))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || !pstDstMag->apu8VirAddr[0] || (angle && !angle->apu8VirAddr[0]))
        return MVE_ERR_NULL_PTR;

    ret = detach_from_both(&src, pstSrc, pstDstMag, angle, 1, &memory);
    if (ret)
        return ret;
    ret = magnitude_images(&src, pstDstMag, angle, pstMagAndAngCtrl, mve->padding);
    free(memory);
    if (!ret && angle)
        ret = mve_cpu_border(angle, KERNEL_WIDTH, mve->padding);
    return ret ? ret : mve_cpu_border(pstDstMag, KERNEL_WIDTH, mve->padding);
}
