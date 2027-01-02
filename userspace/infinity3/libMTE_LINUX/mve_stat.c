/* Sums over an image: histogram, integral images, block differences and correlation. */
#include <math.h>
#include "mve_neon.h"

static MI_RET refuse(struct mve *mve, const char *function, const char *message)
{
    ALGO_ERR("%s\n", message);
    return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
}

static MI_RET hist(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_MEM_INFO_S *dst)
{
    U32 *bins = (U32 *)dst->pu8VirAddr;
    int x, y;

    if (mve_enter(mve, "MI_MVE_Hist_PureC"))
        return MI_MVE_RET_INIT_ERROR;
    if (src->enType != MVE_IMAGE_TYPE_U8C1)
        return refuse(mve, "MI_MVE_Hist_PureC", "Source format must be MVE_IMAGE_TYPE_U8C1.");
    memset(bins, 0, dst->u32Size);
    for (y = 0; y < src->u16Height && src->u16Stride[0]; y++)
    {
        const U8 *line = src->pu8Addr[0] + y * src->u16Stride[0];

        for (x = 0; x < src->u16Width; x++)
            bins[line[x]]++;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Hist(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_MEM_INFO_S *pstDst, bool bInstant)
{
    void *phys = pstDst->pu32PhyAddr;

    if (mve_ive_can_use(pstSrc) && phys != pstDst->pu8VirAddr && phys && (U32)phys % 16 == 0)
        return mve_ive_hist(pMveHandle, pstSrc, pstDst);
    return hist(pMveHandle, pstSrc, pstDst);
}

/* "columns" holds the sums of the columns above a line, so that the result itself is never read. */
static void integrate_sum(const U8 *src, U32 *out, U32 *columns, int width)
{
    U32 sum = 0;
    int x;

    for (x = 0; x < width; x++)
    {
        columns[x] += src[x];
        sum += columns[x];
        out[x] = sum;
    }
}

static void integrate_squares(const U8 *src, U64 *out, U64 *columns, int width)
{
    U64 sum = 0;
    int x;

    for (x = 0; x < width; x++)
    {
        columns[x] += src[x] * src[x];
        sum += columns[x];
        out[x] = sum;
    }
}

/* 36 bits of the squares above 28 bits of the sum */
static void integrate_both(const U8 *src, U64 *out, U64 *square_columns, U32 *columns, int width)
{
    U64 squares = 0;
    U32 sum = 0;
    int x;

    for (x = 0; x < width; x++)
    {
        columns[x] += src[x];
        square_columns[x] += src[x] * src[x];
        sum += columns[x];
        squares += square_columns[x];
        out[x] = squares << 28 | (sum & 0xfffffff);
    }
}

static MI_RET integ(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_INTEG_CTRL_S *ctrl)
{
    const char *function = "MI_MVE_Integ_PureC";
    MVE_INTEG_OUT_CTRL_E mode = ctrl->enOutCtrl;
    int width = src->u16Width;
    U64 *square_columns;
    U32 *columns;
    int y;

    if (mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    if (src->enType != MVE_IMAGE_TYPE_U8C1)
        return refuse(mve, function, "Source format must be MVE_IMAGE_TYPE_U8C1.");
    if (!mve_same_size(src, dst))
        return refuse(mve, function, "Src/Dst format incompatible.");
    if (mode > MVE_INTEG_OUT_CTRL_SQSUM)
        return mve_fail(mve, function, MI_MVE_RET_NOT_SUPPORT);
    if (mode == MVE_INTEG_OUT_CTRL_SUM && dst->enType != MVE_IMAGE_TYPE_U32C1)
        return refuse(mve, function, "Dst format must be MVE_IMAGE_TYPE_U32C1.");
    if (mode != MVE_INTEG_OUT_CTRL_SUM && dst->enType != MVE_IMAGE_TYPE_U64C1)
        return refuse(mve, function, "Dst format must be MVE_IMAGE_TYPE_U64C1.");
    if (mve_work_buffer(mve, width * (sizeof(*square_columns) + sizeof(*columns))))
        return mve_fail(mve, function, MI_MVE_RET_MALLOC_ERROR);
    square_columns = (U64 *)mve->work;
    columns = (U32 *)(square_columns + width);
    memset(mve->work, 0, width * (sizeof(*square_columns) + sizeof(*columns)));

    for (y = 0; y < src->u16Height; y++)
    {
        const U8 *from = src->pu8Addr[0] + y * src->u16Stride[0];
        int at = y * dst->u16Stride[0];

        if (mode == MVE_INTEG_OUT_CTRL_SUM)
            integrate_sum(from, (U32 *)dst->pu8Addr[0] + at, columns, width);
        else if (mode == MVE_INTEG_OUT_CTRL_SQSUM)
            integrate_squares(from, (U64 *)dst->pu8Addr[0] + at, square_columns, width);
        else
            integrate_both(from, (U64 *)dst->pu8Addr[0] + at, square_columns, columns, width);
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_Integ(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_INTEG_CTRL_S *pstIntegCtrl, bool bInstant)
{
    if (mve_ive_can_use(pstSrc) && mve_ive_can_use(pstDst))
        return mve_ive_integ(pMveHandle, pstSrc, pstDst, pstIntegCtrl);
    return integ(pMveHandle, pstSrc, pstDst, pstIntegCtrl);
}

NEON_INLINE U32 add_all(uint16x8_t sums)
{
    uint64x2_t sum = vpaddlq_u32(vpaddlq_u16(sums));

    return vgetq_lane_u64(sum, 0) + vgetq_lane_u64(sum, 1);
}

static U32 block_difference(const U8 *a, int stride_a, const U8 *b, int stride_b, int size)
{
    uint16x8_t sums = vdupq_n_u16(0);
    int y;

    for (y = 0; y < size; y++, a += stride_a, b += stride_b)
    {
        if (size == 4)
        {
            U32 four_a, four_b;

            memcpy(&four_a, a, 4);
            memcpy(&four_b, b, 4);
            sums = vabal_u8(sums, vreinterpret_u8_u32(vdup_n_u32(four_a)), vreinterpret_u8_u32(vdup_n_u32(four_b)));
        }
        else
        {
            sums = vabal_u8(sums, vld1_u8(a), vld1_u8(b));
            if (size == 16)
                sums = vabal_u8(sums, vld1_u8(a + 8), vld1_u8(b + 8));
        }
    }
    return size == 4 ? add_all(sums) / 2 : add_all(sums);
}

static MI_RET sad(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *sad, MVE_DST_IMAGE_S *over, MVE_SAD_CTRL_S *ctrl)
{
    MVE_SAD_OUT_CTRL_E out = ctrl->enOutCtrl;
    int write_16 = out == MVE_SAD_OUT_CTRL_16BIT_BOTH || out == MVE_SAD_OUT_CTRL_16BIT_SAD;
    int write_8 = out == MVE_SAD_OUT_CTRL_8BIT_BOTH || out == MVE_SAD_OUT_CTRL_8BIT_SAD;
    int write_over = out == MVE_SAD_OUT_CTRL_16BIT_BOTH || out == MVE_SAD_OUT_CTRL_8BIT_BOTH || out == MVE_SAD_OUT_CTRL_THRESH;
    MVE_DST_IMAGE_S *first = out == MVE_SAD_OUT_CTRL_THRESH ? over : sad;
    int size = 4 << ctrl->enMode, x, y;

    if (mve_enter(mve, "MI_MVE_SAD_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src1, src2) || ctrl->enMode > MVE_SAD_MODE_MB_16X16 || out > MVE_SAD_OUT_CTRL_THRESH ||
        first->u16Width * size != src1->u16Width || first->u16Height * size != src1->u16Height ||
        (write_over && !mve_same_size(first, over)))
        return MI_MVE_RET_INVALID_PARAMETER;
    for (y = 0; y < first->u16Height; y++)
        for (x = 0; x < first->u16Width; x++)
        {
            U32 difference = block_difference(src1->pu8Addr[0] + y * size * src1->u16Stride[0] + x * size, src1->u16Stride[0],
                                              src2->pu8Addr[0] + y * size * src2->u16Stride[0] + x * size, src2->u16Stride[0], size);

            if (write_16)
                ((U16 *)sad->pu8Addr[0])[y * sad->u16Stride[0] + x] = difference;
            else if (write_8)
                sad->pu8Addr[0][y * sad->u16Stride[0] + x] = difference / (size * size);
            if (write_over)
                over->pu8Addr[0][y * over->u16Stride[0] + x] = difference > ctrl->u16Thr ? ctrl->u8MaxVal : ctrl->u8MinVal;
        }
    return MI_RET_SUCCESS;
}

/* The hardware needs source strides that are multiples of more than 16. */
static int source_usable(const MVE_IMAGE_S *image, const MVE_SAD_CTRL_S *ctrl)
{
    static const U16 align[3][5] = {{32, 64, 32, 64, 64}, {64, 128, 64, 128, 128}, {128, 256, 128, 256, 256}};
    int needed = 4096, i;

    if (ctrl->enMode <= MVE_SAD_MODE_MB_16X16 && ctrl->enOutCtrl <= MVE_SAD_OUT_CTRL_THRESH)
        needed = align[ctrl->enMode][ctrl->enOutCtrl];
    for (i = 0; i < 3; i++)
        if (image->pu8Addr[i] && image->u16Stride[i] % needed)
            return 0;
    return mve_ive_can_use(image);
}

MI_RET MI_MVE_SAD(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst1, MVE_DST_IMAGE_S *pstDst2,
                  MVE_SAD_CTRL_S *pstSADCtrl, bool bInstant)
{
    MVE_SAD_OUT_CTRL_E out = pstSADCtrl->enOutCtrl;

    if (!source_usable(pstSrc1, pstSADCtrl) || !source_usable(pstSrc2, pstSADCtrl))
        return sad(pMveHandle, pstSrc1, pstSrc2, pstDst1, pstDst2, pstSADCtrl);
    /* SigmaStar's library is content with one result image that the hardware can use, whichever it is. */
    if (out <= MVE_SAD_OUT_CTRL_THRESH &&
        ((out != MVE_SAD_OUT_CTRL_THRESH && mve_ive_can_use(pstDst1)) || (pstDst2 && mve_ive_can_use(pstDst2))))
        return mve_ive_sad(pMveHandle, pstSrc1, pstSrc2, pstDst1, pstDst2, pstSADCtrl);
    return MI_MVE_RET_NOT_SUPPORT;
}

static MI_RET ncc(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_NCC_DST_MEM_S *dst)
{
    U64 product = 0, square1 = 0, square2 = 0;
    int x, y;

    if (mve_enter(mve, "MI_MVE_NCC_Neon"))
        return MI_MVE_RET_INIT_ERROR;
    if (src1->enType != MVE_IMAGE_TYPE_U8C1)
        return refuse(mve, "MI_MVE_NCC_Neon", "Source format must be MVE_IMAGE_TYPE_U8C1.");
    if (!mve_same_size(src1, src2) || src2->enType != MVE_IMAGE_TYPE_U8C1)
        return MI_MVE_RET_INVALID_PARAMETER;
    for (y = 0; y < src1->u16Height; y++)
    {
        const U8 *a = src1->pu8Addr[0] + y * src1->u16Stride[0], *b = src2->pu8Addr[0] + y * src2->u16Stride[0];
        U32 line_product = 0, line_square1 = 0, line_square2 = 0;

        for (x = 0; x < src1->u16Width; x++)
        {
            line_product += a[x] * b[x];
            line_square1 += a[x] * a[x];
            line_square2 += b[x] * b[x];
        }
        product += line_product;
        square1 += line_square1;
        square2 += line_square2;
    }
    dst->u64Numerator = product;
    dst->u64QuadSum1 = square1;
    dst->u64QuadSum2 = square2;
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_NCC(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_NCC_DST_MEM_S *pstDst, bool bInstant)
{
    if (mve_ive_can_use(pstSrc1) && mve_ive_can_use(pstSrc2))
        return mve_ive_ncc(pMveHandle, pstSrc1, pstSrc2, pstDst);
    return ncc(pMveHandle, pstSrc1, pstSrc2, pstDst);
}

static U8 equalized_level(U32 pixels, U32 darkest, U32 total)
{
    if (total == darkest)
        return 0;
    return roundf((float)((pixels - darkest) * 255) / (float)(total - darkest));
}

/* The width is also used as the stride, as in SigmaStar's library. */
MI_RET MI_MVE_EqualizeHist(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_EQUALIZE_HIST_CTRL_S *pstEqualizeHistCtrl, bool bInstant)
{
    MVE_EQUALIZE_HIST_CTRL_MEM_S *memory = (MVE_EQUALIZE_HIST_CTRL_MEM_S *)pstEqualizeHistCtrl->stMem.pu8VirAddr;
    int pixels = pstSrc->u16Width * pstSrc->u16Height;
    U32 *hist = memory->au32Hist;
    int i, first = 0;

    if (mve_enter(pMveHandle, "MI_MVE_EqualizeHist"))
        return MI_MVE_RET_INIT_ERROR;
    if (pstSrc->enType != MVE_IMAGE_TYPE_U8C1)
        return refuse(pMveHandle, "MI_MVE_EqualizeHist", "Source format must be MVE_IMAGE_TYPE_U8C1.");
    memset(memory, 0, sizeof(*memory));
    for (i = 0; i < pixels; i++)
        hist[pstSrc->pu8Addr[0][i]]++;
    while (first < MVE_HIST_NUM && !hist[first])
        first++;
    for (i = first + 1; i < MVE_HIST_NUM; i++)
    {
        hist[i] += hist[i - 1];
        memory->au8Map[i] = equalized_level(hist[i], hist[first], pixels);
    }
    for (i = 0; i < pixels; i++)
        pstDst->pu8Addr[0][i] = memory->au8Map[pstSrc->pu8Addr[0][i]];
    return MI_RET_SUCCESS;
}
