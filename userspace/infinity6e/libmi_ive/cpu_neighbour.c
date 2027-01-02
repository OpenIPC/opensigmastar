#include "cpu.h"
#include "mve_extra.h"

typedef const MI_U8 *line_window[CPU_MAX_LINES];

struct structuring
{
    int   full_count;
    int   partial_count;
    MI_U8 full_line[MI_IVE_MASK_SIZE_5X5];
    MI_S8 full_offset[MI_IVE_MASK_SIZE_5X5];
    MI_U8 partial_line[MI_IVE_MASK_SIZE_5X5];
    MI_S8 partial_offset[MI_IVE_MASK_SIZE_5X5];
    MI_U8 partial_mask[MI_IVE_MASK_SIZE_5X5];
};

static void get_window(struct cpu_lines *lines, line_window window, int y)
{
    int i;

    for (i = -lines->radius; i <= lines->radius; i++)
        window[i + lines->radius] = cpu_lines_get(lines, y + i);
}

static MI_S32 open_lines(struct cpu_lines *lines, const MI_IVE_Image_t *image, int radius, int padding)
{
    return cpu_lines_open(lines, image->apu8VirAddr[0], image->azu16Stride[0], image->u16Width, image->u16Height, 1, radius, padding);
}

static void split_mask(struct structuring *element, const MI_U8 *mask)
{
    int i;

    element->full_count = element->partial_count = 0;
    for (i = 0; i < MI_IVE_MASK_SIZE_5X5; i++)
    {
#ifdef MVE_API_2020
        if (mask[i])
#else
        if (mask[i] == 0xff)
#endif
        {
            element->full_line[element->full_count] = i / CPU_MAX_LINES;
            element->full_offset[element->full_count++] = i % CPU_MAX_LINES - CPU_MAX_RADIUS;
        }
        else if (mask[i])
        {
            element->partial_line[element->partial_count] = i / CPU_MAX_LINES;
            element->partial_offset[element->partial_count] = i % CPU_MAX_LINES - CPU_MAX_RADIUS;
            element->partial_mask[element->partial_count++] = mask[i];
        }
    }
}

static void dilate_row(const struct structuring *element, const line_window lines, MI_U8 *dst, int left, int right)
{
    int x, i;

    for (x = left; x < right; x += CPU_VECTOR)
    {
        uint8x16_t out = vdupq_n_u8(0);

        for (i = 0; i < element->full_count; i++)
            out = vorrq_u8(out, vld1q_u8(lines[element->full_line[i]] + x + element->full_offset[i]));
        for (i = 0; i < element->partial_count; i++)
            out = vorrq_u8(out, vandq_u8(vld1q_u8(lines[element->partial_line[i]] + x + element->partial_offset[i]), vld1q_dup_u8(&element->partial_mask[i])));
        cpu_store_u8(dst + x, out, right - x);
    }
}

static void erode_row(const struct structuring *element, const line_window lines, MI_U8 *dst, int left, int right)
{
    int x, i;

    for (x = left; x < right; x += CPU_VECTOR)
    {
        uint8x16_t out = vdupq_n_u8(0xff);

        for (i = 0; i < element->full_count; i++)
            out = vandq_u8(out, vld1q_u8(lines[element->full_line[i]] + x + element->full_offset[i]));
        for (i = 0; i < element->partial_count; i++)
            out = vandq_u8(out, vornq_u8(vld1q_u8(lines[element->partial_line[i]] + x + element->partial_offset[i]), vld1q_dup_u8(&element->partial_mask[i])));
        cpu_store_u8(dst + x, out, right - x);
    }
}

static MI_S32 morph(struct mve_handle *mve, const MI_IVE_Image_t *image, MI_IVE_Image_t *dst, const MI_U8 *mask,
                    void (*morph_row)(const struct structuring *, const line_window, MI_U8 *, int, int))
{
    struct structuring element;
    struct cpu_lines lines;
    line_window window;
    MI_IVE_Image_t src;
    int margin, y;
    void *memory;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_same_size(image, dst) || image->eType != dst->eType)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!image->apu8VirAddr[0] || !dst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    ret = cpu_pixels_detach(&src, image, 1, dst, 1, &memory);
    if (ret)
        return ret;
    margin = cpu_pads_input(mve->padding) ? 0 : CPU_MAX_RADIUS;
    split_mask(&element, mask);
    ret = open_lines(&lines, &src, CPU_MAX_RADIUS, mve->padding);
    if (!ret)
    {
        for (y = margin; y < src.u16Height - margin; y++)
        {
            get_window(&lines, window, y);
            morph_row(&element, window, dst->apu8VirAddr[0] + y * dst->azu16Stride[0], margin, src.u16Width - margin);
        }
        cpu_lines_close(&lines);
    }
    free(memory);
    return ret ? ret : mve_cpu_border(dst, 5, mve->padding);
}

MI_S32 mve_cpu_dilate(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DilateCtrl_t *pstDilateCtrl)
{
    return morph(mve, pstSrc, pstDst, pstDilateCtrl->au8Mask, dilate_row);
}

MI_S32 mve_cpu_erode(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ErodeCtrl_t *pstErodeCtrl)
{
    return morph(mve, pstSrc, pstDst, pstErodeCtrl->au8Mask, erode_row);
}

CPU_INLINE void sort_pair(uint8x16_t *low, uint8x16_t *high)
{
    uint8x16_t smaller = vminq_u8(*low, *high);

    *high = vmaxq_u8(*low, *high);
    *low = smaller;
}

CPU_INLINE uint8x16_t median_of_nine(uint8x16_t p[9])
{
    sort_pair(&p[1], &p[2]);
    sort_pair(&p[4], &p[5]);
    sort_pair(&p[7], &p[8]);
    sort_pair(&p[0], &p[1]);
    sort_pair(&p[3], &p[4]);
    sort_pair(&p[6], &p[7]);
    sort_pair(&p[1], &p[2]);
    sort_pair(&p[4], &p[5]);
    sort_pair(&p[7], &p[8]);
    p[3] = vmaxq_u8(p[0], p[3]);
    p[5] = vminq_u8(p[5], p[8]);
    sort_pair(&p[4], &p[7]);
    p[6] = vmaxq_u8(p[3], p[6]);
    p[4] = vmaxq_u8(p[1], p[4]);
    p[2] = vminq_u8(p[2], p[5]);
    p[4] = vminq_u8(p[4], p[7]);
    sort_pair(&p[4], &p[2]);
    p[4] = vmaxq_u8(p[6], p[4]);
    return vminq_u8(p[4], p[2]);
}

CPU_INLINE uint8x16_t extreme_of_nine(const uint8x16_t p[9], int largest)
{
    uint8x16_t out = p[0];
    int i;

    for (i = 1; i < 9; i++)
        out = largest ? vmaxq_u8(out, p[i]) : vminq_u8(out, p[i]);
    return out;
}

CPU_INLINE void order_row(const line_window lines, MI_U8 *dst, int left, int right, MI_IVE_OrdStatFilterMode_e mode)
{
    int x, i;

    for (x = left; x < right; x += CPU_VECTOR)
    {
        uint8x16_t pixels[9], out;

        for (i = 0; i < 9; i++)
            pixels[i] = vld1q_u8(lines[i / 3] + x + i % 3 - 1);
        if (mode == E_MI_IVE_ORD_STAT_FILTER_MODE_MEDIAN)
            out = median_of_nine(pixels);
        else
            out = extreme_of_nine(pixels, mode == E_MI_IVE_ORD_STAT_FILTER_MODE_MAX);
        cpu_store_u8(dst + x, out, right - x);
    }
}

MI_S32 mve_cpu_ordstatfilter(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_OrdStatFilter_t *pstOrdStatFltCtrl)
{
    struct cpu_lines lines;
    line_window window;
    MI_IVE_Image_t src;
    int margin, y;
    void *memory;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || pstDst->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || pstOrdStatFltCtrl->eMode >= E_MI_IVE_ORD_STAT_FILTER_MODE_ENUM_MAX)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    ret = cpu_pixels_detach(&src, pstSrc, 1, pstDst, 1, &memory);
    if (ret)
        return ret;
    margin = cpu_pads_input(mve->padding) ? 0 : 1;
    ret = open_lines(&lines, &src, 1, mve->padding);
    if (!ret)
    {
        for (y = margin; y < CPU_MIN(src.u16Height - margin, pstDst->u16Height); y++)
        {
            MI_U8 *out = pstDst->apu8VirAddr[0] + y * pstDst->azu16Stride[0];
            int right = CPU_MIN(src.u16Width - margin, pstDst->u16Width);

            get_window(&lines, window, y);
            switch (pstOrdStatFltCtrl->eMode)
            {
            case E_MI_IVE_ORD_STAT_FILTER_MODE_MEDIAN:
                order_row(window, out, margin, right, E_MI_IVE_ORD_STAT_FILTER_MODE_MEDIAN);
                break;
            case E_MI_IVE_ORD_STAT_FILTER_MODE_MAX:
                order_row(window, out, margin, right, E_MI_IVE_ORD_STAT_FILTER_MODE_MAX);
                break;
            default:
                order_row(window, out, margin, right, E_MI_IVE_ORD_STAT_FILTER_MODE_MIN);
                break;
            }
        }
        cpu_lines_close(&lines);
    }
    free(memory);
    return ret ? ret : mve_cpu_border(pstDst, 3, mve->padding);
}

CPU_INLINE uint8x16_t median_of(uint8x16_t *p, int count)
{
    int held = count / 2 + 2, next = held, i;

    for (;;)
    {
        for (i = 0; i < held / 2; i++)
            sort_pair(&p[i], &p[held - 1 - i]);
        for (i = 1; i <= (held - 1) / 2; i++)
            sort_pair(&p[0], &p[i]);
        for (i = held / 2; i < held - 1; i++)
            sort_pair(&p[i], &p[held - 1]);
        if (next == count)
            return p[1];
        p[0] = p[next++];
        held--;
    }
}

CPU_INLINE void median_row(const line_window lines, MI_U8 *dst, int bytes, int channels, int radius, int rhomb)
{
    int x, row, column;

    for (x = 0; x < bytes; x += CPU_VECTOR)
    {
        uint8x16_t pixels[MI_IVE_MASK_SIZE_5X5];
        int count = 0;

        for (row = -radius; row <= radius; row++)
        {
            int reach = rhomb ? radius - abs(row) : radius;

            for (column = -reach; column <= reach; column++)
                pixels[count++] = vld1q_u8(lines[row + radius] + x + column * channels);
        }
        cpu_store_u8(dst + x, median_of(pixels, count), bytes - x);
    }
}

#pragma GCC visibility push(default)
MI_S32 MI_MVE_Median_Filter(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_MedianFilterCtrl_t *pstCtrl)
{
    int channels = pstSrc && pstSrc->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE ? 3 : 1;
    int radius = pstCtrl->enSize == E_MVE_IVE_MEDIAN_FILTER_SIZE_5X5 ? 2 : 1;
    int rhomb = pstCtrl->enMode == E_MVE_IVE_MEDIAN_FILTER_MODE_RHOMB;
    struct cpu_lines lines;
    line_window window;
    MI_IVE_Image_t src;
    void *memory;
    MI_S32 ret;
    int y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!pstSrc || !pstDst)
        return MVE_ERR_ILLEGAL_PARAM;
    if ((MI_U32)pstCtrl->enMode >= E_MVE_IVE_MEDIAN_FILTER_MODE_MAX || (MI_U32)pstCtrl->enSize >= E_MVE_IVE_MEDIAN_FILTER_SIZE_MAX)
        return MVE_ERR_ILLEGAL_PARAM;
    if (pstSrc->eType != pstDst->eType || (channels == 1 && pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1) || !cpu_same_size(pstSrc, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    ret = cpu_pixels_detach(&src, pstSrc, channels, pstDst, channels, &memory);
    if (ret)
        return ret;
    ret = cpu_lines_open(&lines, src.apu8VirAddr[0], src.azu16Stride[0] * channels, src.u16Width, src.u16Height, channels, radius, MVE_PADDING_REPLICATE);
    if (!ret)
    {
        for (y = 0; y < src.u16Height; y++)
        {
            MI_U8 *out = pstDst->apu8VirAddr[0] + y * pstDst->azu16Stride[0] * channels;
            int bytes = src.u16Width * channels;

            get_window(&lines, window, y);
            if (radius == 1 && rhomb)
                median_row(window, out, bytes, channels, 1, 1);
            else if (radius == 1)
                median_row(window, out, bytes, channels, 1, 0);
            else if (rhomb)
                median_row(window, out, bytes, channels, 2, 1);
            else
                median_row(window, out, bytes, channels, 2, 0);
        }
        cpu_lines_close(&lines);
    }
    free(memory);
    return ret;
}
#pragma GCC visibility pop

CPU_INLINE void bernsen_row(const line_window lines, MI_U8 *dst, int left, int right, int radius, int blend, MI_U8 threshold, MI_U8 bright)
{
    int x, row, column;

    for (x = left; x < right; x += CPU_VECTOR)
    {
        uint8x16_t center = vld1q_u8(lines[radius] + x);
        uint8x16_t low = center, high = center, limit;

        for (row = 0; row <= 2 * radius; row++)
            for (column = -radius; column <= radius; column++)
            {
                uint8x16_t pixels = vld1q_u8(lines[row] + x + column);

                low = vminq_u8(low, pixels);
                high = vmaxq_u8(high, pixels);
            }
        limit = vhaddq_u8(low, high);
        if (blend)
            limit = vhaddq_u8(limit, vdupq_n_u8(threshold));
        cpu_store_u8(dst + x, vandq_u8(vcgeq_u8(center, limit), vdupq_n_u8(bright)), right - x);
    }
}

MI_S32 mve_cpu_bernsen(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_BernsenCtrl_t *pstBernsenCtrl)
{
    int blend = pstBernsenCtrl->enMode != E_MI_IVE_BERNSEN_MODE_NORMAL;
    int radius = pstBernsenCtrl->u8WinSize / 2;
    MI_U8 bright = 1;
    struct cpu_lines lines;
    line_window window;
    MI_IVE_Image_t src;
    int margin, y;
    void *memory;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!pstSrc || !pstDst)
        return MVE_ERR_ILLEGAL_PARAM;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || pstDst->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || !cpu_same_size(pstSrc, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if (pstBernsenCtrl->enMode >= E_MI_IVE_BERNSEN_MODE_MAX)
        return MVE_ERR_ILLEGAL_PARAM;
    if (pstBernsenCtrl->u8WinSize != 3 && pstBernsenCtrl->u8WinSize != 5)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    ret = cpu_pixels_detach(&src, pstSrc, 1, pstDst, 1, &memory);
    if (ret)
        return ret;
#ifdef MVE_API_2020
    if (!mve->immediate)
        bright = 0xff;
#endif
    margin = cpu_pads_input(mve->padding) ? 0 : radius;
    ret = open_lines(&lines, &src, radius, mve->padding);
    if (!ret)
    {
        for (y = margin; y < src.u16Height - margin; y++)
        {
            MI_U8 *out = pstDst->apu8VirAddr[0] + y * pstDst->azu16Stride[0];
            int right = src.u16Width - margin;

            get_window(&lines, window, y);
            if (radius == 1)
                bernsen_row(window, out, margin, right, 1, blend, pstBernsenCtrl->u8Thr, bright);
            else
                bernsen_row(window, out, margin, right, 2, blend, pstBernsenCtrl->u8Thr, bright);
        }
        cpu_lines_close(&lines);
    }
    free(memory);
    return ret ? ret : mve_cpu_border(pstDst, pstBernsenCtrl->u8WinSize, mve->padding);
}

CPU_INLINE uint8x16_t brighter_by(uint8x16_t pixels, uint8x16_t center, int threshold)
{
    if (threshold > 0)
        return vcgeq_u8(vqsubq_u8(pixels, center), vdupq_n_u8(threshold));
    return vcleq_u8(vqsubq_u8(center, pixels), vdupq_n_u8(-threshold));
}

CPU_INLINE void pattern_row(const line_window lines, const MI_U8 *center_line, MI_U8 *dst, int left, int right, MI_IVE_LbpCmpMode_e mode, int threshold)
{
    static const struct { MI_U8 line; MI_S8 offset; } neighbours[8] = {{0, -1}, {0, 0}, {0, 1}, {1, -1}, {1, 1}, {2, -1}, {2, 0}, {2, 1}};
    int x, i;

    for (x = left; x < right; x += CPU_VECTOR)
    {
        uint8x16_t center = vld1q_u8(center_line + x);
        uint8x16_t code = vdupq_n_u8(0);
        uint8x16_t limit = vdupq_n_u8(threshold);

        if (mode == E_MI_IVE_LBP_CMP_MODE_ABS_MUL)
        {
            uint8x8_t factor = vdup_n_u8(threshold);

            limit = vcombine_u8(vshrn_n_u16(vmull_u8(vget_low_u8(center), factor), 3), vshrn_n_u16(vmull_u8(vget_high_u8(center), factor), 3));
        }
        for (i = 0; i < 8; i++)
        {
            uint8x16_t pixels = vld1q_u8(lines[neighbours[i].line] + x + neighbours[i].offset);
            uint8x16_t set;

            if (mode == E_MI_IVE_LBP_CMP_MODE_NORMAL)
                set = brighter_by(pixels, center, threshold);
            else if (mode == E_MI_IVE_LBP_CMP_MODE_ABS)
                set = vcgeq_u8(vabdq_u8(pixels, center), limit);
            else
                set = vcgtq_u8(vabdq_u8(pixels, center), limit);
            code = vorrq_u8(code, vandq_u8(set, vdupq_n_u8(1 << i)));
        }
        cpu_store_u8(dst + x, code, right - x);
    }
}

MI_S32 mve_cpu_lbp(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstLbpCtrl)
{
    int second = pstLbpCtrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2;
    struct cpu_lines lines, second_lines, *center_lines = second ? &second_lines : &lines;
    int margin = mve && cpu_pads_input(mve->padding) ? 0 : 1;
    void *src_memory = NULL, *second_memory = NULL;
    line_window window, centers;
    MI_IVE_Image_t src;
    MI_S32 ret;
    int y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (pstSrc1->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || pstDst->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || !cpu_same_size(pstSrc1, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if (second && (!pstSrc2->apu8VirAddr[0] || pstSrc2->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || !cpu_same_size(pstSrc2, pstDst)))
        return MVE_ERR_ILLEGAL_PARAM;
    if ((MI_U32)pstLbpCtrl->eMode >= E_MI_IVE_LBP_CMP_MODE_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    if (!pstSrc1->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    second_lines.memory = NULL;
    if (second)
    {
        ret = cpu_pixels_detach(&src, pstSrc2, 1, pstDst, 1, &second_memory);
        if (ret)
            return ret;
        ret = open_lines(&second_lines, &src, 1, mve->padding);
        if (ret)
            goto free_second;
    }
    ret = cpu_pixels_detach(&src, pstSrc1, 1, pstDst, 1, &src_memory);
    if (ret)
        goto close_second;
    ret = open_lines(&lines, &src, 1, mve->padding);
    if (ret)
        goto free_src;

    for (y = margin; y < src.u16Height - margin; y++)
    {
        MI_U8 *out = pstDst->apu8VirAddr[0] + y * pstDst->azu16Stride[0];
        const MI_U8 *center;

        get_window(&lines, window, y);
        get_window(center_lines, centers, y);
        center = centers[1 - margin] - margin;
        switch (pstLbpCtrl->eMode)
        {
        case E_MI_IVE_LBP_CMP_MODE_NORMAL:
            pattern_row(window, center, out, margin, src.u16Width - margin, E_MI_IVE_LBP_CMP_MODE_NORMAL, pstLbpCtrl->un8BitThr.s8Val);
            break;
        case E_MI_IVE_LBP_CMP_MODE_ABS:
            pattern_row(window, center, out, margin, src.u16Width - margin, E_MI_IVE_LBP_CMP_MODE_ABS, pstLbpCtrl->un8BitThr.u8Val);
            break;
        default:
            pattern_row(window, center, out, margin, src.u16Width - margin, E_MI_IVE_LBP_CMP_MODE_ABS_MUL, CPU_MIN(pstLbpCtrl->un8BitThr.u8Val, 7) + 1);
            break;
        }
    }
    cpu_lines_close(&lines);
    ret = mve_cpu_border(pstDst, 3, mve->padding);

free_src:
    free(src_memory);
close_second:
    cpu_lines_close(&second_lines);
free_second:
    free(second_memory);
    return ret;
}
