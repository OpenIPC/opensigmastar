#include "mve_extra.h"
#include "mve_resize_area.h"

struct plane
{
    const MI_U8 *src;
    int src_stride;
    int src_width;
    int src_height;
    MI_U8 *dst;
    int dst_stride;
    int dst_width;
    int dst_height;
    int channels;
};

static MI_U32 overlap(int src, int dst, int src_size, int dst_size)
{
    int start = src * dst_size > dst * src_size ? src * dst_size : dst * src_size;
    int end = (src + 1) * dst_size < (dst + 1) * src_size ? (src + 1) * dst_size : (dst + 1) * src_size;

    return end - start;
}

static MI_U8 average_area(const struct plane *p, int x, int y, int channel)
{
    int first_x = x * p->src_width / p->dst_width;
    int last_x = ((x + 1) * p->src_width - 1) / p->dst_width;
    int first_y = y * p->src_height / p->dst_height;
    int last_y = ((y + 1) * p->src_height - 1) / p->dst_height;
    MI_U64 total = (MI_U64)p->src_width * p->src_height;
    MI_U64 sum = total / 2;
    int i, j;

    for (j = first_y; j <= last_y; j++)
    {
        const MI_U8 *pixel = p->src + j * p->src_stride + first_x * p->channels + channel;
        MI_U32 row = 0;

        for (i = first_x; i <= last_x; i++, pixel += p->channels)
            row += *pixel * overlap(i, x, p->src_width, p->dst_width);
        sum += (MI_U64)row * overlap(j, y, p->src_height, p->dst_height);
    }
    return sum / total;
}

static MI_S32 average_plane(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, int index, int channels, int divisor)
{
    int scale = channels == 3 ? channels : 1;
    struct plane p = {
        .src = src->apu8VirAddr[index],
        .src_stride = src->azu16Stride[0] * scale,
        .src_width = src->u16Width / divisor,
        .src_height = src->u16Height / divisor,
        .dst = dst->apu8VirAddr[index],
        .dst_stride = dst->azu16Stride[0] * scale,
        .dst_width = dst->u16Width / divisor,
        .dst_height = dst->u16Height / divisor,
        .channels = channels,
    };
    int x, y, c;

    if (!p.dst_width || !p.dst_height)
        return MVE_OK;
    if (!p.src_width || !p.src_height)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!p.src || !p.dst)
        return MVE_ERR_NOT_ALLOCATED;

    for (y = 0; y < p.dst_height; y++)
    {
        MI_U8 *out = p.dst + y * p.dst_stride;

        for (x = 0; x < p.dst_width; x++)
        {
            for (c = 0; c < channels; c++)
                *out++ = average_area(&p, x, y, c);
        }
    }
    return MVE_OK;
}

static int is_even(const MI_IVE_Image_t *image)
{
    return !((image->u16Width | image->u16Height | image->azu16Stride[0]) & 1);
}

MI_S32 mve_resize_area(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, MVE_IVE_ResizeMode_e mode)
{
    MI_S32 ret = MVE_OK;
    int i;

    if (dst->u16Width > src->u16Width || dst->u16Height > src->u16Height)
    {
        MVE_LOG("%dx%d can't be enlarged to %dx%d by area", src->u16Width, src->u16Height, dst->u16Width,
                dst->u16Height);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    switch (mode)
    {
    case E_MI_IVE_RESIZE_TYPE_U8C1:
        return average_plane(src, dst, 0, 1, 1);
    case E_MI_IVE_RESIZE_TYPE_U8C3_PLANAR:
        for (i = 0; !ret && i < 3; i++)
            ret = average_plane(src, dst, i, 1, 1);
        return ret;
    case E_MI_IVE_RESIZE_TYPE_U8C3_PACKAGE:
        return average_plane(src, dst, 0, 3, 1);
    case E_MI_IVE_RESIZE_TYPE_YUV420SP:
        if (!is_even(src) || !is_even(dst))
        {
            MVE_LOG("width, height and stride of a YUV420SP image must be even");
            return MVE_ERR_ILLEGAL_PARAM;
        }
        ret = average_plane(src, dst, 0, 1, 1);
        return ret ? ret : average_plane(src, dst, 1, 2, 2);
    default:
        MVE_LOG("resize mode %d is not supported", mode);
        return MVE_ERR_ILLEGAL_PARAM;
    }
}
