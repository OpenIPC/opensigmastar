#include "cpu.h"

#define SAD_CHUNK 16

MI_S32 mve_cpu_hist(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst)
{
    MI_U32 counts[4][256];
    MI_U32 *total;
    int x, y, i;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc->apu8VirAddr[0] || !pstDst->pu8VirAddr)
        return MVE_ERR_NULL_PTR;

    memset(counts, 0, sizeof(counts));
    for (y = 0; y < pstSrc->u16Height; y++)
    {
        const MI_U8 *row = pstSrc->apu8VirAddr[0] + y * pstSrc->azu16Stride[0];

        for (x = 0; x + 4 <= pstSrc->u16Width; x += 4)
        {
            counts[0][row[x]]++;
            counts[1][row[x + 1]]++;
            counts[2][row[x + 2]]++;
            counts[3][row[x + 3]]++;
        }
        for (; x < pstSrc->u16Width; x++)
            counts[0][row[x]]++;
    }
    total = (MI_U32 *)pstDst->pu8VirAddr;
    for (i = 0; i < 256; i++)
        total[i] = counts[0][i] + counts[1][i] + counts[2][i] + counts[3][i];
    return MVE_OK;
}

CPU_INLINE uint32x4_t accumulate_products(uint32x4_t sum, uint8x16_t a, uint8x16_t b)
{
    sum = vpadalq_u16(sum, vmull_u8(vget_low_u8(a), vget_low_u8(b)));
    return vpadalq_u16(sum, vmull_u8(vget_high_u8(a), vget_high_u8(b)));
}

MI_S32 mve_cpu_ncc(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_NccDstMem_t *pstDst)
{
    uint64x2_t cross = vdupq_n_u64(0), first = vdupq_n_u64(0), second = vdupq_n_u64(0);
    int x, y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (pstSrc1->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || pstSrc2->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || !cpu_same_size(pstSrc1, pstSrc2))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstDst || !pstSrc1->apu8VirAddr[0] || !pstSrc2->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    for (y = 0; y < pstSrc1->u16Height; y++)
    {
        const MI_U8 *row_a = pstSrc1->apu8VirAddr[0] + y * pstSrc1->azu16Stride[0];
        const MI_U8 *row_b = pstSrc2->apu8VirAddr[0] + y * pstSrc2->azu16Stride[0];
        uint32x4_t row_cross = vdupq_n_u32(0), row_first = vdupq_n_u32(0), row_second = vdupq_n_u32(0);

        for (x = 0; x < pstSrc1->u16Width; x += CPU_VECTOR)
        {
            uint8x16_t a = cpu_load_u8(row_a + x, pstSrc1->u16Width - x);
            uint8x16_t b = cpu_load_u8(row_b + x, pstSrc1->u16Width - x);

            row_cross = accumulate_products(row_cross, a, b);
            row_first = accumulate_products(row_first, a, a);
            row_second = accumulate_products(row_second, b, b);
        }
        cross = vpadalq_u32(cross, row_cross);
        first = vpadalq_u32(first, row_first);
        second = vpadalq_u32(second, row_second);
    }
    pstDst->u64Numerator = vgetq_lane_u64(cross, 0) + vgetq_lane_u64(cross, 1);
    pstDst->u64QuadSum1 = vgetq_lane_u64(first, 0) + vgetq_lane_u64(first, 1);
    pstDst->u64QuadSum2 = vgetq_lane_u64(second, 0) + vgetq_lane_u64(second, 1);
    return MVE_OK;
}

struct sad_output
{
    MI_U8 *sums;
    MI_U8 *levels;
    int    wide_sums;
};

CPU_INLINE void block_sums(MI_U16 sums[SAD_CHUNK], const MI_U8 *a, MI_U32 stride_a, const MI_U8 *b, MI_U32 stride_b, int blocks, int block)
{
    int width = blocks * block;
    int x, row;

    for (x = 0; x < width; x += CPU_VECTOR)
    {
        uint16x8_t low = vdupq_n_u16(0), high = vdupq_n_u16(0);
        uint16x4_t folded;

        for (row = 0; row < block; row++)
        {
            uint8x16_t pixels_a = cpu_load_u8(a + row * stride_a + x, width - x);
            uint8x16_t pixels_b = cpu_load_u8(b + row * stride_b + x, width - x);

            low = vabal_u8(low, vget_low_u8(pixels_a), vget_low_u8(pixels_b));
            high = vabal_u8(high, vget_high_u8(pixels_a), vget_high_u8(pixels_b));
        }
        folded = vpadd_u16(vpadd_u16(vget_low_u16(low), vget_high_u16(low)), vpadd_u16(vget_low_u16(high), vget_high_u16(high)));
        if (block == 4)
        {
            vst1_u16(sums + x / 4, folded);
            continue;
        }
        folded = vpadd_u16(folded, folded);
        if (block == 8)
        {
            vst1_lane_u32((MI_U32 *)(sums + x / 8), vreinterpret_u32_u16(folded), 0);
            continue;
        }
        folded = vpadd_u16(folded, folded);
        vst1_lane_u16(sums + x / 16, folded, 0);
    }
}

CPU_INLINE void sad_row(const struct sad_output *out, const MI_U8 *a, MI_U32 stride_a, const MI_U8 *b, MI_U32 stride_b, int blocks, int block, const MI_IVE_SadCtrl_t *ctrl)
{
    uint8x16_t below = vdupq_n_u8(ctrl->u8MinVal), above = vdupq_n_u8(ctrl->u8MaxVal);
    int16x8_t to_byte = vdupq_n_s16(block == 4 ? -4 : block == 8 ? -6 : -8);
    uint16x8_t limit = vdupq_n_u16(ctrl->u16Thr);
    int x;

    for (x = 0; x < blocks; x += SAD_CHUNK)
    {
        MI_U16 buffer[SAD_CHUNK] __attribute__((aligned(16)));
        int left = blocks - x;
        uint16x8x2_t sums;

        if (left >= SAD_CHUNK)
            block_sums(buffer, a + x * block, stride_a, b + x * block, stride_b, SAD_CHUNK, block);
        else
            block_sums(buffer, a + x * block, stride_a, b + x * block, stride_b, left, block);
        sums.val[0] = vld1q_u16(buffer);
        sums.val[1] = vld1q_u16(buffer + 8);
        if (out->sums && out->wide_sums)
            cpu_store_u16(out->sums + 2 * x, sums, left);
        else if (out->sums)
            cpu_store_u8(out->sums + x, vcombine_u8(vmovn_u16(vshlq_u16(sums.val[0], to_byte)), vmovn_u16(vshlq_u16(sums.val[1], to_byte))), left);
        if (out->levels)
        {
            uint8x16_t over = vcombine_u8(vmovn_u16(vcgtq_u16(sums.val[0], limit)), vmovn_u16(vcgtq_u16(sums.val[1], limit)));

            cpu_store_u8(out->levels + x, vbslq_u8(over, above, below), left);
        }
    }
}

static int covers_blocks(const MI_IVE_Image_t *image, const MI_IVE_Image_t *blocks, int block)
{
    return blocks->u16Width * block == image->u16Width && blocks->u16Height * block == image->u16Height;
}

MI_S32 mve_cpu_sad(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstSadCtrl)
{
    MI_U32 control = pstSadCtrl->eOutCtrl;
    int wide = control == E_MI_IVE_SAD_OUT_CTRL_16BIT_BOTH || control == E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD;
    const MI_IVE_Image_t *size;
    struct cpu_plane a, b, results[2], *sums = NULL, *levels = NULL;
    void *memory_a, *memory_b;
    int count = 0, block, y;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_same_size(pstSrc1, pstSrc2) || (MI_U32)pstSadCtrl->eMode >= E_MI_IVE_SAD_MODE_MAX || control >= E_MI_IVE_SAD_OUT_CTRL_MAX)
        return MVE_ERR_ILLEGAL_PARAM;
    if (control == E_MI_IVE_SAD_OUT_CTRL_THRESH)
        pstSad = NULL;
    else if (control == E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD || control == E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD)
        pstThr = NULL;

    block = 4 << pstSadCtrl->eMode;
    if ((pstSad && !covers_blocks(pstSrc1, pstSad, block)) || (pstThr && !covers_blocks(pstSrc1, pstThr, block)))
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc1->apu8VirAddr[0] || !pstSrc2->apu8VirAddr[0] || (pstSad && !pstSad->apu8VirAddr[0]) || (pstThr && !pstThr->apu8VirAddr[0]))
        return MVE_ERR_NULL_PTR;

    if (pstSad)
    {
        sums = &results[count++];
        *sums = cpu_pixel_plane(pstSad, wide ? 2 : 1);
    }
    if (pstThr)
    {
        levels = &results[count++];
        *levels = cpu_pixel_plane(pstThr, 1);
    }
    a = cpu_pixel_plane(pstSrc1, 1);
    b = cpu_pixel_plane(pstSrc2, 1);
    ret = cpu_plane_detach(&a, results, count, &memory_a);
    if (ret)
        return ret;
    ret = cpu_plane_detach(&b, results, count, &memory_b);
    size = pstSad ? pstSad : pstThr;
    for (y = 0; y < size->u16Height && !ret; y++)
    {
        const MI_U8 *row_a = a.data + y * block * a.stride;
        const MI_U8 *row_b = b.data + y * block * b.stride;
        struct sad_output out = {
            .sums = sums ? sums->data + y * sums->stride : NULL,
            .levels = levels ? levels->data + y * levels->stride : NULL,
            .wide_sums = wide,
        };

        if (block == 4)
            sad_row(&out, row_a, a.stride, row_b, b.stride, size->u16Width, 4, pstSadCtrl);
        else if (block == 8)
            sad_row(&out, row_a, a.stride, row_b, b.stride, size->u16Width, 8, pstSadCtrl);
        else
            sad_row(&out, row_a, a.stride, row_b, b.stride, size->u16Width, 16, pstSadCtrl);
    }
    free(memory_a);
    free(memory_b);
    return ret;
}

static void mark_busy_rows(const MI_IVE_Image_t *src, MI_U8 *marks, MI_U32 times)
{
    int width = src->u16Width;
    int x, y;

    for (y = 0; y < src->u16Height; y++)
    {
        const MI_U8 *row = src->apu8VirAddr[0] + y * src->azu16Stride[0];
        MI_U32 changes = 0;

        for (x = 1; x < width;)
        {
            int blocks = CPU_MIN((width - x) / CPU_VECTOR, 255);
            uint8x16_t count = vdupq_n_u8(0);
            uint64x2_t sum;

            if (!blocks)
            {
                changes += row[x] != row[x - 1];
                x++;
                continue;
            }
            for (; blocks; blocks--, x += CPU_VECTOR)
                count = vsubq_u8(count, vmvnq_u8(vceqq_u8(vld1q_u8(row + x), vld1q_u8(row + x - 1))));
            sum = vpaddlq_u32(vpaddlq_u16(vpaddlq_u8(count)));
            changes += vgetq_lane_u64(sum, 0) + vgetq_lane_u64(sum, 1);
        }
        if (changes >= times)
            marks[y] = 1;
    }
}

static MI_S32 mark_busy_columns(const MI_IVE_Image_t *src, MI_U8 *marks, MI_U32 times)
{
    int width = src->u16Width;
    MI_U16 *changes = calloc(width + 1, sizeof(*changes));
    int x, y;

    if (!changes)
        return MVE_ERR_NO_MEMORY;
    for (y = 1; y < src->u16Height; y++)
    {
        const MI_U8 *row = src->apu8VirAddr[0] + y * src->azu16Stride[0];
        const MI_U8 *above = row - src->azu16Stride[0];

        for (x = 0; x < width; x++)
            changes[x] += row[x] != above[x];
    }
    for (x = 0; x < width; x++)
        if (changes[x] >= times)
            marks[x] = 1;
    free(changes);
    return MVE_OK;
}

static int holds_marks(const MI_IVE_DstMemInfo_t *marks, MI_U32 count)
{
    return marks && marks->pu8VirAddr && marks->u32Size >= count;
}

MI_S32 mve_cpu_bat(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH, MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl)
{
    int rows = pstCtrl->enMode == E_MI_IVE_BAT_OUT_CTRL_BOTH || pstCtrl->enMode == E_MI_IVE_BAT_OUT_CTRL_HOR;
    int columns = pstCtrl->enMode == E_MI_IVE_BAT_OUT_CTRL_BOTH || pstCtrl->enMode == E_MI_IVE_BAT_OUT_CTRL_VER;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!pstSrc || !pstSrc->apu8VirAddr[0])
        return MVE_ERR_NOT_ALLOCATED;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || (MI_U32)pstCtrl->enMode >= E_MI_IVE_BAT_OUT_CTRL_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    if ((rows && !holds_marks(pstDstH, pstSrc->u16Height)) || (columns && !holds_marks(pstDstV, pstSrc->u16Width)))
        return MVE_ERR_NOT_ALLOCATED;

    if (rows)
    {
        memset(pstDstH->pu8VirAddr, 0, pstDstH->u32Size);
        mark_busy_rows(pstSrc, pstDstH->pu8VirAddr, pstCtrl->u16HorTimes);
    }
    if (columns)
    {
        memset(pstDstV->pu8VirAddr, 0, pstDstV->u32Size);
        return mark_busy_columns(pstSrc, pstDstV->pu8VirAddr, pstCtrl->u16VerTimes);
    }
    return MVE_OK;
}
