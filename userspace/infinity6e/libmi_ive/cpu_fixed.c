#include "cpu.h"

#define MATRIX_ORDER 3

CPU_INLINE int32x4_t multiply_q15(int32x4_t a, int32x4_t b, int truncate)
{
    int64x2_t low = vmull_s32(vget_low_s32(a), vget_low_s32(b));
    int64x2_t high = vmull_s32(vget_high_s32(a), vget_high_s32(b));

    if (truncate)
    {
        low = vreinterpretq_s64_u64(vsraq_n_u64(vreinterpretq_u64_s64(low), vreinterpretq_u64_s64(vshrq_n_s64(low, 63)), 49));
        high = vreinterpretq_s64_u64(vsraq_n_u64(vreinterpretq_u64_s64(high), vreinterpretq_u64_s64(vshrq_n_s64(high, 63)), 49));
        return vcombine_s32(vshrn_n_s64(low, 15), vshrn_n_s64(high, 15));
    }
    low = vsraq_n_s64(low, low, 63);
    high = vsraq_n_s64(high, high, 63);
    return vcombine_s32(vrshrn_n_s64(low, 15), vrshrn_n_s64(high, 15));
}

CPU_INLINE int32x4_t load_s32(const MI_U8 *src, int count)
{
    return vreinterpretq_s32_u8(cpu_load_u8(src, count * sizeof(MI_S32)));
}

CPU_INLINE void store_s32(MI_U8 *dst, int32x4_t value, int count)
{
    cpu_store_u8(dst, vreinterpretq_u8_s32(value), count * sizeof(MI_S32));
}

static struct cpu_plane plane_s32(const MI_IVE_Image_t *image)
{
    struct cpu_plane plane = {
        .data = image->apu8VirAddr[0],
        .stride = image->azu16Stride[0] * sizeof(MI_S32),
        .row_bytes = image->u16Width * sizeof(MI_S32),
        .rows = image->u16Height,
    };

    return plane;
}

MI_S32 mve_cpu_image_dot(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst)
{
    struct cpu_plane a, b, out;
    void *memory_a, *memory_b;
    MI_S32 ret;
    MI_U32 y;
    int x;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!cpu_same_size(pstSrc1, pstSrc2) || !cpu_same_size(pstSrc1, pstDst) || pstSrc1->azu16Stride[0] != pstSrc2->azu16Stride[0] ||
        pstSrc1->azu16Stride[0] < pstSrc1->u16Width || pstDst->azu16Stride[0] < pstDst->u16Width)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!pstSrc1->apu8VirAddr[0] || !pstSrc2->apu8VirAddr[0] || !pstDst->apu8VirAddr[0])
        return MVE_ERR_NULL_PTR;

    a = plane_s32(pstSrc1);
    b = plane_s32(pstSrc2);
    out = plane_s32(pstDst);
    ret = cpu_plane_detach(&a, &out, 1, &memory_a);
    if (ret)
        return ret;
    ret = cpu_plane_detach(&b, &out, 1, &memory_b);
    for (y = 0; y < out.rows && !ret; y++)
    {
        const MI_U8 *row_a = a.data + y * a.stride, *row_b = b.data + y * b.stride;
        MI_U8 *row = out.data + y * out.stride;

        for (x = 0; x < pstDst->u16Width; x += 4)
        {
            int left = pstDst->u16Width - x;

            store_s32(row + 4 * x, multiply_q15(load_s32(row_a + 4 * x, left), load_s32(row_b + 4 * x, left), 0), left);
        }
    }
    free(memory_a);
    free(memory_b);
    return ret;
}

CPU_INLINE void transform_row(const struct cpu_plane *src, const struct cpu_plane *dst, MI_U32 y, int width, const MI_S32 *matrix, int order, int truncate)
{
    int x, i, j;

    for (x = 0; x < width; x += 4)
    {
        int32x4_t in[MATRIX_ORDER];

        for (i = 0; i < order; i++)
            in[i] = load_s32(src[i].data + y * src[i].stride + 4 * x, width - x);
        for (i = 0; i < order; i++)
        {
            int32x4_t sum = multiply_q15(in[0], vdupq_n_s32(matrix[i * order]), truncate);

            for (j = 1; j < order; j++)
                sum = vaddq_s32(sum, multiply_q15(in[j], vdupq_n_s32(matrix[i * order + j]), truncate));
            store_s32(dst[i].data + y * dst[i].stride + 4 * x, sum, width - x);
        }
    }
}

MI_S32 mve_cpu_matrix_transform(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2, MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstMatrTranfCtrl)
{
    const MI_IVE_Image_t *sources[MATRIX_ORDER] = {pstSrc1, pstSrc2, pstSrc3};
    const MI_IVE_Image_t *targets[MATRIX_ORDER] = {pstDst1, pstDst2, pstDst3};
    void *memory[MATRIX_ORDER] = {NULL, NULL, NULL};
    struct cpu_plane in[MATRIX_ORDER], out[MATRIX_ORDER];
    MI_S32 matrix[MATRIX_ORDER * MATRIX_ORDER];
#ifdef MVE_API_2020
    int truncate = 0;
#else
    int truncate = pstMatrTranfCtrl->enCtrlMode == E_MI_IVE_MATRIX_TRANSFORM_CTRL_CLIPPING;
#endif
    int order = (int)pstMatrTranfCtrl->enMode + 1;
    int width;
    MI_S32 ret = MVE_OK;
    int i;
    MI_U32 y;

    if (!mve)
        return MVE_ERR_NOT_INIT;
    if (!pstSrc1 || !pstDst1)
        return MVE_ERR_ILLEGAL_PARAM;
    width = pstSrc1->u16Width;
#ifndef MVE_API_2020
    if ((MI_U32)pstMatrTranfCtrl->enCtrlMode >= E_MI_IVE_MATRIX_TRANSFORM_CTRL_MAX)
        return MVE_ERR_ILLEGAL_PARAM;
#endif
    if ((MI_U32)pstMatrTranfCtrl->enMode >= E_MI_IVE_MATRIX_TRANSFORM_TYPE_MAX)
        return MVE_ERR_ILLEGAL_PARAM;
    for (i = 0; i < order; i++)
        if (!cpu_same_size(sources[i], pstSrc1) || !cpu_same_size(targets[i], pstSrc1) ||
            sources[i]->azu16Stride[0] != pstSrc1->azu16Stride[0] || targets[i]->azu16Stride[0] != pstDst1->azu16Stride[0])
            return MVE_ERR_ILLEGAL_PARAM;
    if (pstSrc1->azu16Stride[0] < width || pstDst1->azu16Stride[0] < width)
        return MVE_ERR_ILLEGAL_PARAM;

    for (i = 0; i < order * order; i++)
    {
#ifdef MVE_API_2020
        matrix[i] = pstMatrTranfCtrl->s32MatrixArray[i];
#else
        if (pstMatrTranfCtrl->s32MatrixArray[i] != (MI_S16)pstMatrTranfCtrl->s32MatrixArray[i])
            return MVE_ERR_ILLEGAL_PARAM;
        matrix[i] = pstMatrTranfCtrl->s32MatrixArray[i] * 2;
#endif
    }
    for (i = 0; i < order; i++)
    {
        in[i] = plane_s32(sources[i]);
        out[i] = plane_s32(targets[i]);
        if (!in[i].data || !out[i].data)
            return MVE_ERR_NULL_PTR;
    }
    for (i = 0; i < order && !ret; i++)
        ret = cpu_plane_detach(&in[i], out, order, &memory[i]);

    for (y = 0; y < out[0].rows && !ret; y++)
        switch (order * 2 + truncate)
        {
        case 2:
            transform_row(in, out, y, width, matrix, 1, 0);
            break;
        case 3:
            transform_row(in, out, y, width, matrix, 1, 1);
            break;
        case 4:
            transform_row(in, out, y, width, matrix, 2, 0);
            break;
        case 5:
            transform_row(in, out, y, width, matrix, 2, 1);
            break;
        case 6:
            transform_row(in, out, y, width, matrix, 3, 0);
            break;
        default:
            transform_row(in, out, y, width, matrix, 3, 1);
            break;
        }
    for (i = 0; i < MATRIX_ORDER; i++)
        free(memory[i]);
    return ret;
}
