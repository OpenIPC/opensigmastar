#include <stdlib.h>
#include <string.h>

#include "mve_extra.h"

#define WEIGHT_ONE  2048
#define ROW_SHIFT   4
#define BLEND_SHIFT 16
#define TAPS        2

struct sample
{
    int    position;
    MI_S16 weight[TAPS];
};

struct plane
{
    const MI_U8 *src;
    int          src_stride;
    int          src_width;
    int          src_height;
    MI_U8 *      dst;
    int          dst_stride;
    int          dst_width;
    int          dst_height;
    int          channels;
};

static inline int round_weight(float weight)
{
    return (int)(weight + (weight < 0.0f ? -0.5f : 0.5f));
}

static void compute_samples(struct sample *samples, int dst_size, int src_size)
{
    double scale = (double)src_size / (double)dst_size;
    int    i;

    for (i = 0; i < dst_size; i++)
    {
        float center   = (float)((i + 0.5) * scale - 0.5);
        int   position = (int)center;
        float fraction;

        fraction = center - (float)position;
        if (src_size == 1)
        {
            position = 0;
            fraction = 0.0f;
        }
        else if (position < 0 || fraction < 0.0f)
        {
            position = 0;
            fraction = 0.0f;
        }
        else if (position >= src_size - 1)
        {
            position = src_size - 2;
            fraction = 1.0f;
        }
        samples[i].position  = position;
        samples[i].weight[0] = round_weight(WEIGHT_ONE - fraction * WEIGHT_ONE);
        samples[i].weight[1] = round_weight(fraction * WEIGHT_ONE);
    }
}

static inline void scale_row(MI_S16 *out, const MI_U8 *row, const struct plane *p, const struct sample *columns,
                             int channels)
{
    int next = p->src_width > 1 ? channels : 0;
    int x, c;

    for (x = 0; x < p->dst_width; x++)
    {
        const MI_U8 *pixel = row + columns[x].position * channels;

        for (c = 0; c < channels; c++)
            *out++ = (pixel[c] * columns[x].weight[0] + pixel[c + next] * columns[x].weight[1]) >> ROW_SHIFT;
    }
}

static void scale_source_row(MI_S16 *out, const struct plane *p, int y, const struct sample *columns)
{
    const MI_U8 *row = p->src + (y < p->src_height ? y : p->src_height - 1) * p->src_stride;

    if (p->channels == 1)
        scale_row(out, row, p, columns, 1);
    else if (p->channels == 2)
        scale_row(out, row, p, columns, 2);
    else
        scale_row(out, row, p, columns, 3);
}

static inline int blend(MI_S16 upper, MI_S16 lower, MI_S16 upper_weight, MI_S16 lower_weight)
{
    return ((upper * upper_weight >> BLEND_SHIFT) + (lower * lower_weight >> BLEND_SHIFT) + 2) >> 2;
}

static void blend_rows(MI_U8 *dst, const MI_S16 *upper, const MI_S16 *lower, const MI_S16 *weight, int count)
{
    MI_S16 upper_weight = weight[0], lower_weight = weight[1];
    int    blocks       = count & ~7;
    int    i;

    for (i = 0; i < blocks; i++)
    {
        int value = blend(upper[i], lower[i], upper_weight, lower_weight);

        dst[i] = value < 0 ? 0 : value > 255 ? 255 : value;
    }
    for (; i < count; i++)
    {
        int value = blend(upper[i], lower[i], upper_weight, lower_weight);

        dst[i] = value > 255 ? 255 : value;
    }
}

static MI_S32 resize_plane(const struct plane *p)
{
    int            count = p->dst_width * p->channels;
    struct sample *columns;
    struct sample *rows;
    MI_S16 *       upper;
    MI_S16 *       lower;
    void *         memory;
    int            y, current = -1;

    if (!p->dst_width || !p->dst_height)
        return MVE_OK;
    if (!p->src_width || !p->src_height)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!p->src || !p->dst)
        return MVE_ERR_NOT_ALLOCATED;

    memory = malloc((p->dst_width + p->dst_height) * sizeof(struct sample) + TAPS * count * sizeof(MI_S16));
    if (!memory)
    {
        MVE_LOG("no memory to resize to %dx%d", p->dst_width, p->dst_height);
        return MVE_ERR_NO_MEMORY;
    }
    columns = memory;
    rows    = columns + p->dst_width;
    upper   = (MI_S16 *)(rows + p->dst_height);
    lower   = upper + count;
    compute_samples(columns, p->dst_width, p->src_width);
    compute_samples(rows, p->dst_height, p->src_height);

    for (y = 0; y < p->dst_height; y++)
    {
        int position = rows[y].position;

        if (y == 0 || position != current)
        {
            if (y && position == current + 1)
            {
                MI_S16 *previous = upper;

                upper = lower;
                lower = previous;
            }
            else
            {
                scale_source_row(upper, p, position, columns);
            }
            scale_source_row(lower, p, position + 1, columns);
            current = position;
        }
        blend_rows(p->dst + y * p->dst_stride, upper, lower, rows[y].weight, count);
    }
    free(memory);
    return MVE_OK;
}

static struct plane describe_plane(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, int index, int channels)
{
    struct plane p = {
        .src        = src->apu8VirAddr[index],
        .src_stride = src->azu16Stride[0],
        .src_width  = src->u16Width,
        .src_height = src->u16Height,
        .dst        = dst->apu8VirAddr[index],
        .dst_stride = dst->azu16Stride[0],
        .dst_width  = dst->u16Width,
        .dst_height = dst->u16Height,
        .channels   = channels,
    };

    return p;
}

static int is_even(const MI_IVE_Image_t *image)
{
    return !((image->u16Width | image->u16Height | image->azu16Stride[0]) & 1);
}

static MI_S32 resize_planar(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, int planes)
{
    MI_S32 ret = MVE_OK;
    int    i;

    for (i = 0; !ret && i < planes; i++)
    {
        struct plane p = describe_plane(src, dst, i, 1);

        ret = resize_plane(&p);
    }
    return ret;
}

static MI_S32 resize_package(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst)
{
    struct plane p = describe_plane(src, dst, 0, 3);

    p.src_stride *= p.channels;
    p.dst_stride *= p.channels;
    return resize_plane(&p);
}

static MI_S32 resize_yuv420sp(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst)
{
    struct plane chroma = describe_plane(src, dst, 1, 2);
    MI_S32       ret;

    if (!is_even(src) || !is_even(dst))
    {
        MVE_LOG("width, height and stride of a YUV420SP image must be even");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    ret = resize_planar(src, dst, 1);
    if (ret)
        return ret;
    chroma.src_width /= 2;
    chroma.src_height /= 2;
    chroma.dst_width /= 2;
    chroma.dst_height /= 2;
    return resize_plane(&chroma);
}

static MI_S32 resize(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, const MVE_IVE_ResizeCtrl_t *ctrl)
{
    if (!src || !dst || !ctrl)
        return MVE_ERR_NOT_ALLOCATED;
    if (src->azu16Stride[0] < src->u16Width || dst->azu16Stride[0] < dst->u16Width)
    {
        MVE_LOG("image stride is smaller than image width");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    switch (ctrl->eMode)
    {
    case E_MI_IVE_RESIZE_TYPE_U8C1:
        return resize_planar(src, dst, 1);
    case E_MI_IVE_RESIZE_TYPE_U8C3_PLANAR:
        return resize_planar(src, dst, 3);
    case E_MI_IVE_RESIZE_TYPE_U8C3_PACKAGE:
        return resize_package(src, dst);
    case E_MI_IVE_RESIZE_TYPE_YUV420SP:
        return resize_yuv420sp(src, dst);
    default:
        MVE_LOG("resize mode %d is not supported", ctrl->eMode);
        return MVE_ERR_ILLEGAL_PARAM;
    }
}

MI_S32 MI_MVE_Resize(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MVE_IVE_ResizeCtrl_t *pstResizeCtrl, MI_BOOL bInstant)
{
    MI_S32 ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    mve_image_to_cpu(pstSrc);
    ret = resize(pstSrc, pstDst, pstResizeCtrl);
    mve_mark_cpu(pstDst);
    return ret;
}
