#include <stdlib.h>
#include <string.h>

#include "mve_extra.h"

#define WEIGHT_ONE  2048
#define ROW_SHIFT   4
#define BLEND_SHIFT 16
#define TAPS        2

#ifdef IVE_METHODS
#define RESIZE_KNOWN_METHOD(ctrl) ((MI_U32)(ctrl)->eResizeMethod < E_MI_IVE_RESIZE_METHOD_MAX)
#define RESIZE_BY_AREA(ctrl)      ((ctrl)->eResizeMethod == E_MI_IVE_RESIZE_METHOD_AREA)
#else
#define RESIZE_KNOWN_METHOD(ctrl) 1
#define RESIZE_BY_AREA(ctrl)      0
#endif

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
    int          area;
};

static void compute_samples(struct sample *samples, int dst_size, int src_size)
{
    double scale = (double)src_size / (double)dst_size;
    int    i;

    for (i = 0; i < dst_size; i++)
    {
        float center   = (float)((i + 0.5) * scale - 0.5);
        int   position = (int)center;
        float fraction;

        if ((float)position > center)
            position--;
        fraction = center - (float)position;
        if (src_size == 1)
        {
            position = 0;
            fraction = 0.0f;
        }
        else if (position < 0)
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
        samples[i].weight[0] = (int)((WEIGHT_ONE - fraction * WEIGHT_ONE) + 0.5f);
        samples[i].weight[1] = (int)(fraction * WEIGHT_ONE + 0.5f);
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

static void blend_rows(MI_U8 *dst, const MI_S16 *upper, const MI_S16 *lower, const MI_S16 *weight, int count)
{
    MI_S16 upper_weight = weight[0], lower_weight = weight[1];
    int    i;

    for (i = 0; i < count; i++)
        dst[i] = ((upper[i] * upper_weight >> BLEND_SHIFT) + (lower[i] * lower_weight >> BLEND_SHIFT) + 2) >> 2;
}

static MI_U32 overlap(int src, int dst, int src_size, int dst_size)
{
    int start = src * dst_size > dst * src_size ? src * dst_size : dst * src_size;
    int end   = (src + 1) * dst_size < (dst + 1) * src_size ? (src + 1) * dst_size : (dst + 1) * src_size;

    return end - start;
}

static MI_U8 average_area(const struct plane *p, int x, int y, int channel)
{
    int    first_x = x * p->src_width / p->dst_width;
    int    last_x  = ((x + 1) * p->src_width - 1) / p->dst_width;
    int    first_y = y * p->src_height / p->dst_height;
    int    last_y  = ((y + 1) * p->src_height - 1) / p->dst_height;
    MI_U64 total   = (MI_U64)p->src_width * p->src_height;
    MI_U64 sum     = total / 2;
    int    i, j;

    for (j = first_y; j <= last_y; j++)
    {
        const MI_U8 *pixel = p->src + j * p->src_stride + first_x * p->channels + channel;
        MI_U32       row   = 0;

        for (i = first_x; i <= last_x; i++, pixel += p->channels)
            row += *pixel * overlap(i, x, p->src_width, p->dst_width);
        sum += (MI_U64)row * overlap(j, y, p->src_height, p->dst_height);
    }
    return sum / total;
}

static void average_plane(const struct plane *p)
{
    int x, y, c;

    for (y = 0; y < p->dst_height; y++)
    {
        MI_U8 *out = p->dst + y * p->dst_stride;

        for (x = 0; x < p->dst_width; x++)
        {
            for (c = 0; c < p->channels; c++)
                *out++ = average_area(p, x, y, c);
        }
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
    if (p->area)
    {
        average_plane(p);
        return MVE_OK;
    }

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

static struct plane describe_plane(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, int index, int channels,
                                   int area)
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
        .area       = area,
    };

    return p;
}

static int is_even(const MI_IVE_Image_t *image)
{
    return !((image->u16Width | image->u16Height | image->azu16Stride[0]) & 1);
}

static MI_S32 resize_planar(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, int planes, int area)
{
    MI_S32 ret = MVE_OK;
    int    i;

    for (i = 0; !ret && i < planes; i++)
    {
        struct plane p = describe_plane(src, dst, i, 1, area);

        ret = resize_plane(&p);
    }
    return ret;
}

static MI_S32 resize_package(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, int area)
{
    struct plane p = describe_plane(src, dst, 0, 3, area);

    p.src_stride *= p.channels;
    p.dst_stride *= p.channels;
    return resize_plane(&p);
}

static MI_S32 resize_yuv420sp(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, int area)
{
    struct plane chroma = describe_plane(src, dst, 1, 2, area);
    MI_S32       ret;

    if (!is_even(src) || !is_even(dst))
    {
        MVE_LOG("width, height and stride of a YUV420SP image must be even");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    ret = resize_planar(src, dst, 1, area);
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
    int area;

    if (!src || !dst || !ctrl)
        return MVE_ERR_NOT_ALLOCATED;
    if (!RESIZE_KNOWN_METHOD(ctrl))
        return MVE_ERR_ILLEGAL_PARAM;
    area = RESIZE_BY_AREA(ctrl);
    if (area && (dst->u16Width > src->u16Width || dst->u16Height > src->u16Height))
    {
        MVE_LOG("%dx%d can't be enlarged to %dx%d by area", src->u16Width, src->u16Height, dst->u16Width, dst->u16Height);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (src->azu16Stride[0] < src->u16Width || dst->azu16Stride[0] < dst->u16Width)
    {
        MVE_LOG("image stride is smaller than image width");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    switch (ctrl->eMode)
    {
    case E_MI_IVE_RESIZE_TYPE_U8C1:
        return resize_planar(src, dst, 1, area);
    case E_MI_IVE_RESIZE_TYPE_U8C3_PLANAR:
        return resize_planar(src, dst, 3, area);
    case E_MI_IVE_RESIZE_TYPE_U8C3_PACKAGE:
        return resize_package(src, dst, area);
    case E_MI_IVE_RESIZE_TYPE_YUV420SP:
        return resize_yuv420sp(src, dst, area);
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
