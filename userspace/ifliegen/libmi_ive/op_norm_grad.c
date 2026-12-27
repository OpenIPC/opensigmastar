#include <string.h>

#include "mve_extra.h"

#define MASK_SIZE 5
#define MARGIN    (MASK_SIZE / 2)
#define MAX_SHIFT 31

struct gradient
{
    MI_U8 * padded;
    MI_S32 *sums;
    MI_S8 * spare[2];
    MI_S8   mask[MASK_SIZE][MASK_SIZE];
    int     shift;
    int     width;
    int     height;
};

struct grid
{
    const MI_U8 *data;
    int          stride;
    int          width;
    int          height;
};

static void transpose(struct gradient *g)
{
    int x, y;

    for (y = 0; y < MASK_SIZE; y++)
    {
        for (x = 0; x < y; x++)
        {
            MI_S8 value = g->mask[y][x];

            g->mask[y][x] = g->mask[x][y];
            g->mask[x][y] = value;
        }
    }
}

static MI_S8 saturate(MI_S32 value)
{
    return value > 127 ? 127 : value < -128 ? -128 : value;
}

static void convolve(const struct gradient *g, const struct grid *src, MI_S8 *dst)
{
    int columns = src->width - 2 * MARGIN;
    int rows    = src->height - 2 * MARGIN;
    int x, y, i, j;

    for (y = 0; y < rows; y++)
    {
        memset(g->sums, 0, columns * sizeof(*g->sums));
        for (j = 0; j < MASK_SIZE; j++)
        {
            const MI_U8 *row = src->data + (y + j) * src->stride;

            for (i = 0; i < MASK_SIZE; i++)
            {
                MI_S16 weight = g->mask[j][i];

                if (!weight)
                    continue;
                for (x = 0; x < columns; x++)
                    g->sums[x] += (MI_S16)row[x + i] * weight;
            }
        }
        for (x = 0; x < columns; x++)
            dst[x] = saturate(g->sums[x] >> g->shift);
        dst += g->width;
    }
}

static int border_source(int distance, int padding)
{
    return padding == MVE_PADDING_REFLECT ? distance : 0;
}

static struct grid pad(const struct gradient *g, const MI_IVE_Image_t *src, int padding)
{
    struct grid padded = {g->padded, g->width + 2 * MARGIN, g->width + 2 * MARGIN, g->height + 2 * MARGIN};
    MI_U8 *     first  = g->padded + MARGIN * padded.stride;
    MI_U8 *     last   = first + (g->height - 1) * padded.stride;
    int         i, y;

    for (y = 0; y < g->height; y++)
    {
        MI_U8 *left  = first + y * padded.stride + MARGIN;
        MI_U8 *right = left + g->width - 1;

        memcpy(left, src->apu8VirAddr[0] + y * src->azu16Stride[0], g->width);
        for (i = 1; i <= MARGIN; i++)
        {
            left[-i] = left[border_source(i, padding)];
            right[i] = right[-border_source(i, padding)];
        }
    }
    for (i = 1; i <= MARGIN; i++)
    {
        memcpy(first - i * padded.stride, first + border_source(i, padding) * padded.stride, padded.stride);
        memcpy(last + i * padded.stride, last - border_source(i, padding) * padded.stride, padded.stride);
    }
    return padded;
}

static void clear_border(const struct gradient *g, MI_S8 *data, int stride)
{
    int y;

    for (y = 0; y < g->height; y++)
    {
        MI_S8 *row = data + y * stride;

        if (y < MARGIN || y >= g->height - MARGIN)
            memset(row, 0, g->width);
        memset(row, 0, MARGIN);
        memset(row + g->width - MARGIN, 0, MARGIN);
    }
}

static void extend_border(const struct gradient *g, MI_S8 *data, int stride)
{
    MI_S8 *last = data + (g->height - 1) * stride;
    int    i, y;

    for (y = 0; y < g->height; y++)
    {
        MI_S8 *row = data + y * stride;

        memset(row, row[MARGIN], MARGIN);
        memset(row + g->width - MARGIN, row[g->width - MARGIN - 1], MARGIN);
    }
    for (i = 0; i < MARGIN; i++)
    {
        memcpy(data + i * stride, data + MARGIN * stride, g->width);
        memcpy(last - i * stride, last - MARGIN * stride, g->width);
    }
}

static void compute_direction(const struct gradient *g, const MI_IVE_Image_t *src, MI_S8 *dst, int dst_stride,
                              int padding)
{
    struct grid grid = {src->apu8VirAddr[0], g->width, g->width, g->height};

    if (padding == MVE_PADDING_REFLECT || padding == MVE_PADDING_REPLICATE)
    {
        grid = pad(g, src, padding);
        convolve(g, &grid, dst);
        return;
    }
    convolve(g, &grid, dst + MARGIN * g->width + MARGIN);
    if (padding == MVE_PADDING_ZERO)
        clear_border(g, dst, dst_stride);
    else if (padding == MVE_PADDING_COPY)
        extend_border(g, dst, dst_stride);
}

static void compute_output(const struct gradient *g, const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst,
                           MI_S8 *data, int padding)
{
    int own_buffer = dst && data == (MI_S8 *)dst->apu8VirAddr[0];

    compute_direction(g, src, data, own_buffer ? dst->azu16Stride[0] : g->width, padding);
}

static MI_S32 check_output(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst)
{
    if (dst->eType != E_MI_IVE_IMAGE_TYPE_S8C1 || !mve_same_size(src, dst))
    {
        MVE_LOG("gradient image must be S8C1 and as large as the source");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    return MVE_OK;
}

static MI_S32 check(const MI_IVE_Image_t *src, const MI_IVE_Image_t *hor, const MI_IVE_Image_t *ver,
                    const MI_IVE_Image_t *both, MI_IVE_NormGradOutCtrl_e output)
{
    int    combine = output == E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE;
    int    use_hor = !combine && output != E_MI_IVE_NORM_GRAD_OUT_CTRL_VER;
    int    use_ver = !combine && output != E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR;
    MI_S32 ret     = MVE_OK;

    if (src->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || (MI_U32)output >= E_MI_IVE_NORM_GRAD_OUT_CTRL_MAX)
        return MVE_ERR_ILLEGAL_PARAM;
    if ((combine && !both) || (use_hor && !hor) || (use_ver && !ver))
        return MVE_ERR_NOT_ALLOCATED;
    if (combine)
        ret = both->eType == E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE ? MVE_OK : MVE_ERR_ILLEGAL_PARAM;
    if (use_hor)
        ret = check_output(src, hor);
    if (!ret && use_ver)
        ret = check_output(src, ver);
    if (!ret && (src->u16Width < MASK_SIZE || src->u16Height < MASK_SIZE))
    {
        MVE_LOG("source image is smaller than the filter");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    return ret;
}

static MI_S32 prepare(struct mve_handle *mve, struct gradient *g, const MI_IVE_Image_t *src,
                      const MI_IVE_NormGradCtrl_t *ctrl)
{
    MI_U32 padded_size, pixels;

    g->width    = src->u16Width;
    g->height   = src->u16Height;
    g->shift    = ctrl->u8Norm < MAX_SHIFT ? ctrl->u8Norm : MAX_SHIFT;
    pixels      = g->width * g->height;
    padded_size = (g->width + 2 * MARGIN) * (g->height + 2 * MARGIN);
    memcpy(g->mask, ctrl->as8Mask, sizeof(g->mask));

    g->sums = mve_scratch(mve, g->width * sizeof(MI_S32) + padded_size + 2 * pixels);
    if (!g->sums)
        return MVE_ERR_NO_MEMORY;
    g->padded   = (MI_U8 *)(g->sums + g->width);
    g->spare[0] = (MI_S8 *)g->padded + padded_size;
    g->spare[1] = g->spare[0] + pixels;
    return MVE_OK;
}

static MI_S8 *choose_buffer(const MI_IVE_Image_t *image, MI_S8 *spare)
{
    return image && image->apu8VirAddr[0] ? (MI_S8 *)image->apu8VirAddr[0] : spare;
}

MI_S32 MI_MVE_NormGrad_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                             MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV,
                             MI_IVE_NormGradCtrl_t *pstNormGradCtrl, MI_BOOL bInstant)
{
    MI_IVE_NormGradOutCtrl_e output;
    struct gradient          g;
    MI_S8 *                  hor;
    MI_S8 *                  ver;
    MI_S32                   ret;
    int                      i;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstNormGradCtrl)
        return MVE_ERR_NOT_ALLOCATED;
    output = pstNormGradCtrl->eOutCtrl;
    ret    = check(pstSrc, pstDstH, pstDstV, pstDstHV, output);
    if (ret)
        return ret;
    if (mve_lacks_data(pstSrc, 1) ||
        (output == E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE && mve_lacks_data(pstDstHV, 1)))
        return MVE_ERR_NOT_ALLOCATED;
    ret = prepare(mve, &g, pstSrc, pstNormGradCtrl);
    if (ret)
        return ret;

    hor = choose_buffer(pstDstH, g.spare[0]);
    ver = choose_buffer(pstDstV, g.spare[1]);
    if (output != E_MI_IVE_NORM_GRAD_OUT_CTRL_VER)
        compute_output(&g, pstSrc, pstDstH, hor, mve->padding);
    transpose(&g);
    if (output != E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR)
        compute_output(&g, pstSrc, pstDstV, ver, mve->padding);

    if (output == E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE)
    {
        MI_S8 *pair = (MI_S8 *)pstDstHV->apu8VirAddr[0];

        for (i = 0; i < g.width * g.height; i++)
        {
            pair[2 * i]     = hor[i];
            pair[2 * i + 1] = ver[i];
        }
    }
    return MVE_OK;
}

MI_S32 MI_MVE_NormGrad(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                       MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV,
                       MI_IVE_NormGradCtrl_t *pstNormGradCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t *  images[] = {pstSrc, pstDstH, pstDstV, pstDstHV};
    struct mve_packed packed;
    MI_S32            ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    ret = mve_pack(&packed, images, 4);
    if (ret)
        return ret;
    ret = MI_MVE_NormGrad_PureC(mve, images[0], images[1], images[2], images[3], pstNormGradCtrl, bInstant);
    mve_unpack(&packed, 1);
    return ret;
}
