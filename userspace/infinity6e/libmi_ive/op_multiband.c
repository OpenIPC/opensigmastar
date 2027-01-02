#include <stdlib.h>
#include <string.h>

#include "mve_extra.h"

#define MAX_LAYERS   MVE_MULTIBAND_LAYERS
#define MAX_PLANES   3
#define STRIDE_ALIGN 16

#define ALIGN_UP(value, align) (((value) + (align) - 1) / (align) * (align))

struct plane
{
    MI_U8 *data;
    int    width;
    int    height;
    int    stride;
};

struct pyramid
{
    struct plane level[MAX_LAYERS];
};

struct bands
{
    struct pyramid picture;
    struct pyramid above;
    struct pyramid below;
};

struct blender
{
    struct mve_handle *mve;
    int                layers;
    int                shift[MAX_LAYERS];
    int                ratio[MAX_LAYERS];
    int                width;
    int                height;
    int                halved;
    MI_U8 *            next;
};

static int level_size(int size, int shift)
{
    while (shift--)
        size = (size + 1) >> 1;
    return size;
}

static int layer_limit(const struct blender *blend, MI_IVE_ImageType_e type)
{
    int size  = blend->width;
    int limit = 0;

#ifdef MVE_API_2020
    if (blend->height > size)
        size = blend->height;
#else
    if (blend->height < size)
        size = blend->height;
#endif
    while (1 << limit < size)
        limit++;
#ifndef MVE_API_2020
    limit -= type == E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR ? 1 : 2;
#endif
    return limit < MAX_LAYERS ? limit : MAX_LAYERS;
}

static int count_layers(struct blender *blend, const MVE_IVE_MultibandCtrl_t *ctrl, int limit)
{
    int count = 0;
    int i;

    for (i = 0; i < limit; i++)
    {
        if (!ctrl->au8LayerEnable[i])
            continue;
        blend->shift[count] = i;
        blend->ratio[count] = count ? 1 << (i - blend->shift[count - 1]) : 1;
        count++;
    }
#ifndef MVE_API_2020
    for (; i < MAX_LAYERS; i++)
    {
        if (ctrl->au8LayerEnable[i])
        {
            MVE_LOG("Layer %d is enabled, a %dx%d picture has only %d", i, blend->width, blend->height, limit);
            return 0;
        }
    }
#endif
    return count;
}

static size_t pyramid_size(const struct blender *blend)
{
    size_t size = 0;
    int    i;

    for (i = 0; i < blend->layers; i++)
        size += ALIGN_UP(level_size(blend->width, blend->shift[i]), STRIDE_ALIGN)
                * level_size(blend->height, blend->shift[i]);
    return size;
}

static void take_pyramid(struct blender *blend, struct pyramid *pyramid)
{
    int i;

    for (i = 0; i < blend->layers; i++)
    {
        struct plane *level = &pyramid->level[i];

        level->width  = level_size(blend->width, blend->shift[i]);
        level->height = level_size(blend->height, blend->shift[i]);
        level->stride = ALIGN_UP(level->width, STRIDE_ALIGN);
        level->data   = blend->next;
        blend->next += level->stride * level->height;
    }
}

static MI_IVE_Image_t as_image(const struct plane *plane)
{
    MI_IVE_Image_t image = {.eType = E_MI_IVE_IMAGE_TYPE_U8C1};

    image.apu8VirAddr[0] = plane->data;
    image.azu16Stride[0] = plane->stride;
    image.u16Width       = plane->width;
    image.u16Height      = plane->height;
    return image;
}

static void enlarge(const struct blender *blend, const struct plane *src, const struct plane *dst)
{
    MVE_IVE_ResizeCtrl_t ctrl = {E_MI_IVE_RESIZE_TYPE_U8C1};
    MI_IVE_Image_t       from = as_image(src);
    MI_IVE_Image_t       to   = as_image(dst);

    MI_MVE_Resize(blend->mve, &from, &to, &ctrl, TRUE);
}

static void mix(const struct blender *blend, const struct plane *first, const struct plane *second,
                const struct plane *weight)
{
    MI_IVE_Image_t src   = as_image(first);
    MI_IVE_Image_t dst   = as_image(second);
    MI_IVE_Image_t alpha = as_image(weight);

    MI_MVE_AlphaBlending(blend->mve, &src, &dst, &alpha, &dst, TRUE);
}

static void subtract(const struct plane *a, const struct plane *b, const struct plane *out)
{
    int x, y;

    for (y = 0; y < out->height; y++)
    {
        const MI_U8 *pa = a->data + y * a->stride;
        const MI_U8 *pb = b->data + y * b->stride;
        MI_U8 *      po = out->data + y * out->stride;

        for (x = 0; x < out->width; x++)
            po[x] = pa[x] > pb[x] ? pa[x] - pb[x] : 0;
    }
}

static void add(const struct plane *a, const struct plane *b, const struct plane *out)
{
    int x, y;

    for (y = 0; y < out->height; y++)
    {
        const MI_U8 *pa = a->data + y * a->stride;
        const MI_U8 *pb = b->data + y * b->stride;
        MI_U8 *      po = out->data + y * out->stride;

        for (x = 0; x < out->width; x++)
            po[x] = pa[x] + pb[x] > 255 ? 255 : pa[x] + pb[x];
    }
}

static void copy_rows(const MI_U8 *src, int src_stride, MI_U8 *dst, int dst_stride, int width, int height)
{
    while (height-- > 0)
    {
        memcpy(dst, src, width);
        src += src_stride;
        dst += dst_stride;
    }
}

static void reduce(const struct plane *src, const struct plane *dst, int ratio)
{
    int x, y, i, j;

    if (ratio == 2)
    {
        mve_reduce_gray_2x2(src->data, src->stride, src->width, src->height, dst->data, dst->stride);
        return;
    }
    for (y = 0; y < dst->height; y++)
    {
        for (x = 0; x < dst->width; x++)
        {
            int    left  = src->width - x * ratio;
            int    count = left < ratio ? left : ratio;
            int    half  = left < ratio ? 0 : ratio * ratio / 2;
            MI_U32 sum   = 0;

            for (j = 0; j < ratio; j++)
            {
                int          row = y * ratio + j < src->height ? y * ratio + j : src->height - 1;
                const MI_U8 *in  = src->data + row * src->stride;

                for (i = 0; i < count; i++)
                    sum += in[x * ratio + i];
            }
            dst->data[y * dst->stride + x] = (sum + half) / (ratio * count);
        }
    }
}

static void split_bands(struct blender *blend, struct bands *bands, MI_U8 *data, int stride)
{
    int i;

    take_pyramid(blend, &bands->picture);
    take_pyramid(blend, &bands->above);
    take_pyramid(blend, &bands->below);
    bands->picture.level[0].data   = data;
    bands->picture.level[0].stride = stride;
    for (i = 1; i < blend->layers; i++)
        reduce(&bands->picture.level[i - 1], &bands->picture.level[i], blend->ratio[i]);

    for (i = blend->layers - 2; i >= 0; i--)
    {
        struct plane smooth = bands->below.level[i];

        enlarge(blend, &bands->picture.level[i + 1], &smooth);
        subtract(&bands->picture.level[i], &smooth, &bands->above.level[i]);
        subtract(&smooth, &bands->picture.level[i], &bands->below.level[i]);
    }
    bands->above.level[blend->layers - 1] = bands->picture.level[blend->layers - 1];
}

static void merge_bands(struct blender *blend, struct bands *first, struct bands *second, const struct pyramid *alpha)
{
    int last = blend->layers - 1;
    int i;

    for (i = 0; i <= last; i++)
    {
        mix(blend, &first->above.level[i], &second->above.level[i], &alpha->level[i]);
        if (i < last)
            mix(blend, &first->below.level[i], &second->below.level[i], &alpha->level[i]);
    }
    for (i = last - 1; i >= 0; i--)
    {
        const struct plane *smooth = &first->below.level[i];

        enlarge(blend, &second->above.level[i + 1], smooth);
        add(smooth, &second->above.level[i], smooth);
        subtract(smooth, &second->below.level[i], &second->above.level[i]);
    }
}

static void prepare_alpha(struct blender *blend, MI_IVE_Image_t *alpha, int plane, struct pyramid *pyramid)
{
    int i = 0;

    take_pyramid(blend, pyramid);
#ifdef MVE_API_2020
    plane = 0;
    if (alpha->u16Width == blend->width && alpha->u16Height == alpha->u16Width && alpha->apu8VirAddr[0])
    {
        pyramid->level[0].data   = alpha->apu8VirAddr[0];
        pyramid->level[0].stride = alpha->u16Width;
        i                        = 1;
    }
#endif
    for (; i < blend->layers; i++)
    {
        MVE_IVE_ResizeCtrl_t ctrl = {E_MI_IVE_RESIZE_TYPE_U8C1};
        struct plane         given = {alpha[i].apu8VirAddr[plane], alpha[i].u16Width, alpha[i].u16Height,
                              alpha[i].azu16Stride[plane]};
        MI_IVE_Image_t       from, to = as_image(&pyramid->level[i]);

        if (plane && blend->halved)
        {
            given.width >>= 1;
            given.height >>= 1;
        }
        from = as_image(&given);
        MI_MVE_Resize(blend->mve, &from, &to, &ctrl, TRUE);
    }
}

static struct plane chroma_plane(const MI_IVE_Image_t *image, int height)
{
    struct plane plane = {image->apu8VirAddr[1], image->u16Width, height, image->azu16Stride[0]};

    return plane;
}

static void blend_chroma(const struct blender *blend, const MI_IVE_Image_t *src1, const MI_IVE_Image_t *src2,
                         const MI_IVE_Image_t *alpha, const MI_IVE_Image_t *dst)
{
    int          height = dst->u16Height >> 1;
    struct plane first  = chroma_plane(src1, height);
    struct plane second = chroma_plane(dst, height);
    struct plane weight = chroma_plane(alpha, height);

    if (src2->apu8VirAddr[1] != dst->apu8VirAddr[1])
        copy_rows(src2->apu8VirAddr[1], src2->azu16Stride[1], dst->apu8VirAddr[1], dst->azu16Stride[1],
                  src2->u16Width, src2->u16Height >> 1);
    mix(blend, &first, &second, &weight);
}

static int supported_type(MI_IVE_ImageType_e type)
{
#ifndef MVE_API_2020
    if (type == E_MI_IVE_IMAGE_TYPE_YUV420P)
        return 1;
#endif
    return type == E_MI_IVE_IMAGE_TYPE_YUV420SP || type == E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR;
}

static int check_arguments(struct blender *blend, const MI_IVE_Image_t *src1, const MI_IVE_Image_t *src2,
                           const MI_IVE_Image_t *alpha, const MI_IVE_Image_t *dst,
                           const MVE_IVE_MultibandCtrl_t *ctrl)
{
    if (src1->eType != src2->eType || src1->eType != dst->eType)
    {
        MVE_LOG("Src1/src2/dst image format must be the same");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (!supported_type(src1->eType))
    {
        MVE_LOG("Src1/src2/dst image format is not supported");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (src1->azu16Stride[0] != src1->u16Width || src2->azu16Stride[0] != src2->u16Width
        || alpha->azu16Stride[0] != alpha->u16Width || dst->azu16Stride[0] != dst->u16Width)
    {
        MVE_LOG("Src1/src2/alpha/dst width and stride must be the same");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (!ctrl->au8LayerEnable[0])
    {
        MVE_LOG("Layer 0 must be enabled");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    blend->width  = src1->u16Width;
    blend->height = src1->u16Height;
    blend->layers = count_layers(blend, ctrl, layer_limit(blend, src1->eType));
    blend->halved = src1->eType == E_MI_IVE_IMAGE_TYPE_YUV420P;
    if (!blend->layers || ctrl->u8LayerNum != blend->layers)
    {
        MVE_LOG("Number of enabled layers does not match the layer count");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    return MVE_OK;
}

MI_S32 MI_MVE_MultibandBlending(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst,
                                MVE_IVE_MultibandCtrl_t *pstCtrl)
{
    struct blender blend = {.mve = mve};
    MI_U8 *        memory;
    int            planes, ret, i;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc1 || !pstSrc2 || !pstAlpha || !pstDst)
        return MVE_ERR_ILLEGAL_PARAM;
    ret = check_arguments(&blend, pstSrc1, pstSrc2, pstAlpha, pstDst, pstCtrl);
    if (ret)
        return ret;

    planes = pstSrc1->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP ? 1 : MAX_PLANES;
    memory = malloc(pyramid_size(&blend) * 7);
    if (!memory)
        return MVE_ERR_NO_MEMORY;
    for (i = 0; i < planes; i++)
    {
        struct pyramid alpha;
        struct bands   first, second;

        if (i == 1 && blend.halved)
        {
            blend.width >>= 1;
            blend.height >>= 1;
        }
        blend.next = memory;
        prepare_alpha(&blend, pstAlpha, i, &alpha);
        split_bands(&blend, &first, pstSrc1->apu8VirAddr[i], pstSrc1->azu16Stride[i]);
        split_bands(&blend, &second, pstSrc2->apu8VirAddr[i], pstSrc2->azu16Stride[i]);
        merge_bands(&blend, &first, &second, &alpha);
        copy_rows(second.above.level[0].data, second.above.level[0].stride, pstDst->apu8VirAddr[i],
                  pstDst->azu16Stride[i], blend.width, blend.height);
    }
    if (planes == 1)
        blend_chroma(&blend, pstSrc1, pstSrc2, pstAlpha, pstDst);
    free(memory);
    return MVE_OK;
}
