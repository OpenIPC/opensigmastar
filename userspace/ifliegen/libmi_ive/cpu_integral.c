#include "cpu.h"

#define SUM_BITS 28
#define SUM_MASK ((1ULL << SUM_BITS) - 1)

static MI_U32 sum_block(MI_U32 *out, const MI_U32 *above, uint8x16_t pixels, MI_U32 before)
{
    uint16x8_t zero = vdupq_n_u16(0);
    uint16x8_t part[2] = {vmovl_u8(vget_low_u8(pixels)), vmovl_u8(vget_high_u8(pixels))};
    uint32x4_t carry = vdupq_n_u32(before);
    int i;

    for (i = 0; i < 2; i++)
    {
        uint16x8_t run = part[i];
        uint32x4_t low, high;

        run = vaddq_u16(run, vextq_u16(zero, run, 7));
        run = vaddq_u16(run, vextq_u16(zero, run, 6));
        run = vaddq_u16(run, vextq_u16(zero, run, 4));
        low = vaddw_u16(carry, vget_low_u16(run));
        high = vaddw_u16(carry, vget_high_u16(run));
        carry = vdupq_lane_u32(vget_high_u32(high), 1);
        if (above)
        {
            low = vqaddq_u32(low, vld1q_u32(above + 8 * i));
            high = vqaddq_u32(high, vld1q_u32(above + 8 * i + 4));
        }
        vst1q_u32(out + 8 * i, low);
        vst1q_u32(out + 8 * i + 4, high);
    }
    return vgetq_lane_u32(carry, 0);
}

static void sum_row(MI_U32 *out, const MI_U32 *above, const MI_U8 *src, int width)
{
    MI_U32 sum = 0;
    int x;

    for (x = 0; x + CPU_VECTOR <= width; x += CPU_VECTOR)
        sum = sum_block(out + x, above ? above + x : NULL, vld1q_u8(src + x), sum);
    for (; x < width; x++)
    {
        sum += src[x];
        out[x] = sum + (above ? above[x] : 0);
    }
}

static void square_row(MI_U64 *out, const MI_U64 *above, const MI_U8 *src, int width)
{
    MI_U64 sum = 0;
    int x;

    for (x = 0; x < width; x++)
    {
        sum += src[x] * src[x];
        out[x] = sum + (above ? above[x] : 0);
    }
}

static void combined_row(MI_U64 *out, const MI_U64 *above, const MI_U8 *src, int width)
{
    MI_U64 squares = 0;
    MI_U32 sum = 0;
    int x;

    for (x = 0; x < width; x++)
    {
        MI_U64 previous = above ? above[x] : 0;

        sum += src[x];
        squares += src[x] * src[x];
        out[x] = ((sum + previous) & SUM_MASK) | ((squares + (previous >> SUM_BITS)) << SUM_BITS);
    }
}

MI_S32 mve_cpu_integ(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_IntegCtrl_t *pstIntegCtrl)
{
    MI_U32 control = pstIntegCtrl->eOutCtrl;
    MI_U32 element = control == E_MI_IVE_INTEG_OUT_CTRL_SUM ? sizeof(MI_U32) : sizeof(MI_U64);
    MI_IVE_Image_t src;
    const MI_U8 *above = NULL;
    void *memory;
    MI_S32 ret;
    int y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || !cpu_same_size(pstSrc, pstDst))
        return MVE_ERR_ILLEGAL_PARAM;
    if (control >= E_MI_IVE_INTEG_OUT_CTRL_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    if (control != E_MI_IVE_INTEG_OUT_CTRL_SUM && pstDst->eType != E_MI_IVE_IMAGE_TYPE_U64C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    ret = cpu_pixels_detach(&src, pstSrc, 1, pstDst, element, &memory);
    if (ret)
        return ret;
    for (y = 0; y < src.u16Height; y++)
    {
        const MI_U8 *in = src.apu8VirAddr[0] + y * src.azu16Stride[0];
        MI_U8 *out = pstDst->apu8VirAddr[0] + y * pstDst->azu16Stride[0] * element;

        if (control == E_MI_IVE_INTEG_OUT_CTRL_SUM)
            sum_row((MI_U32 *)out, (const MI_U32 *)above, in, src.u16Width);
        else if (control == E_MI_IVE_INTEG_OUT_CTRL_SQSUM)
            square_row((MI_U64 *)out, (const MI_U64 *)above, in, src.u16Width);
        else
            combined_row((MI_U64 *)out, (const MI_U64 *)above, in, src.u16Width);
        above = out;
    }
    free(memory);
    return MVE_OK;
}

struct window_rows
{
    const MI_U32 *bottom;
    const MI_U32 *top;
    int           rows;
};

static MI_U8 adapt_pixel(const struct window_rows *window, const MI_U8 *src, int x, int width, const MVE_IVE_AdpThreshCtrl_t *ctrl)
{
    int left = CPU_MAX(x - ctrl->u8HalfMaskx, 0) - 1;
    int right = CPU_MIN(x + ctrl->u8HalfMaskx, width - 1);
    MI_U32 sum = window->bottom[right] - (window->top ? window->top[right] : 0);
    MI_U32 area = (right - left) * window->rows;

    if (left >= 0)
        sum -= window->bottom[left] - (window->top ? window->top[left] : 0);
    if (src[x] >= ctrl->u8ValueThr)
        return 255;
    return (MI_S32)((MI_U32)(src[x] + ctrl->s8Offset) * area * 10) <= (MI_S32)(sum * ctrl->u8RateThr) ? 0 : 255;
}

CPU_INLINE uint32x4_t column_sums(const struct window_rows *window, int x)
{
    uint32x4_t bottom = vld1q_u32(window->bottom + x);

    return window->top ? vsubq_u32(bottom, vld1q_u32(window->top + x)) : bottom;
}

static void adapt_row(MI_U8 *dst, const struct window_rows *window, const MI_U8 *src, int width, int count, const MVE_IVE_AdpThreshCtrl_t *ctrl)
{
    int reach = ctrl->u8HalfMaskx;
    int inner_end = CPU_MIN(width - reach, count);
    int16x8_t offset = vdupq_n_s16(ctrl->s8Offset);
    MI_S32 weight = (2 * reach + 1) * window->rows * 10;
    MI_U32 rate = ctrl->u8RateThr;
    int x;

    for (x = 0; x < CPU_MIN(reach + 1, count); x++)
        dst[x] = adapt_pixel(window, src, x, width, ctrl);
    for (; x + 8 <= inner_end; x += 8)
    {
        uint8x8_t pixels = vld1_u8(src + x);
        int16x8_t shifted = vaddq_s16(vreinterpretq_s16_u16(vmovl_u8(pixels)), offset);
        uint32x4_t low = vsubq_u32(column_sums(window, x + reach), column_sums(window, x - reach - 1));
        uint32x4_t high = vsubq_u32(column_sums(window, x + reach + 4), column_sums(window, x - reach + 3));
        uint32x4_t below_low = vcleq_s32(vmulq_n_s32(vmovl_s16(vget_low_s16(shifted)), weight), vreinterpretq_s32_u32(vmulq_n_u32(low, rate)));
        uint32x4_t below_high = vcleq_s32(vmulq_n_s32(vmovl_s16(vget_high_s16(shifted)), weight), vreinterpretq_s32_u32(vmulq_n_u32(high, rate)));
        uint8x8_t below = vmovn_u16(vcombine_u16(vmovn_u32(below_low), vmovn_u32(below_high)));

        vst1_u8(dst + x, vmvn_u8(vand_u8(below, vclt_u8(pixels, vdup_n_u8(ctrl->u8ValueThr)))));
    }
    for (; x < count; x++)
        dst[x] = adapt_pixel(window, src, x, width, ctrl);
}

static int is_aligned_stride(const MI_IVE_Image_t *image, int width)
{
    return image->azu16Stride[0] >= width && !(image->azu16Stride[0] & 15);
}

MI_S32 mve_cpu_adpthresh(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg, MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstAdpThrCtrl)
{
    int width = CPU_MIN(pstSrc->u16Width, pstInteg->u16Width);
    int height = CPU_MIN(pstSrc->u16Height, pstInteg->u16Height);
    MI_IVE_Image_t src, integral;
    void *src_memory, *integral_memory;
    MI_S32 ret;
    int y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || !is_aligned_stride(pstSrc, pstSrc->u16Width) || !is_aligned_stride(pstInteg, pstSrc->u16Width) || !is_aligned_stride(pstDst, pstSrc->u16Width))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || !pstInteg->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    ret = cpu_pixels_detach(&src, pstSrc, 1, pstDst, 1, &src_memory);
    if (ret)
        return ret;
    ret = cpu_pixels_detach(&integral, pstInteg, sizeof(MI_U32), pstDst, 1, &integral_memory);
    for (y = 0; y < CPU_MIN(height, pstDst->u16Height) && !ret; y++)
    {
        int above = CPU_MAX(y - pstAdpThrCtrl->u8HalfMasky, 0) - 1;
        int last = CPU_MIN(y + pstAdpThrCtrl->u8HalfMasky, height - 1);
        const MI_U32 *sums = (const MI_U32 *)integral.apu8VirAddr[0];
        MI_U8 *out = pstDst->apu8VirAddr[0] + y * pstDst->azu16Stride[0];
        struct window_rows window = {
            .bottom = sums + last * integral.azu16Stride[0],
            .top = above >= 0 ? sums + above * integral.azu16Stride[0] : NULL,
            .rows = last - above,
        };

        adapt_row(out, &window, src.apu8VirAddr[0] + y * src.azu16Stride[0], width, CPU_MIN(width, pstDst->u16Width), pstAdpThrCtrl);
        if (pstDst->u16Width > width)
            memset(out + width, 0, pstDst->u16Width - width);
    }
    free(src_memory);
    free(integral_memory);
    return ret;
}
