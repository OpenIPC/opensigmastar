#include "mve.h"

int mve_same_size(const MVE_IMAGE_S *a, const MVE_IMAGE_S *b)
{
    return a->u16Width == b->u16Width && a->u16Height == b->u16Height;
}

static int channels_per_step(const MVE_IMAGE_S *image)
{
    if (image->enType > MVE_IMAGE_TYPE_U64C1)
        return 0;
    if (image->enType == MVE_IMAGE_TYPE_U8C3_PACKAGE)
        return 3;
    return image->enType == MVE_IMAGE_TYPE_S8C2_PACKAGE ? 2 : 1;
}

/* Without the size of the elements: a line of a 16-bit image has twice as many bytes. */
U32 mve_stride_bytes(const MVE_IMAGE_S *image)
{
    return image->u16Stride[0] * channels_per_step(image);
}

int mve_row_gap(const MVE_IMAGE_S *image)
{
    return (image->u16Stride[0] - image->u16Width) * channels_per_step(image);
}

/* Fills the frame that a size x size window cannot reach with the nearest computed pixels. */
static void replicate_frame(U8 *data, int width, int height, int stride, int size, int pixel)
{
    int margin = size / 2;
    int row_bytes = width * pixel;
    int x, y;

    stride *= pixel;
    if (size != 3 && size != 5)
        return;
    for (y = 0; y < height; y++)
    {
        U8 *row = data + y * stride;
        U8 *last = row + row_bytes - pixel;

        for (x = 0; x < margin; x++)
        {
            memcpy(row + x * pixel, row + margin * pixel, pixel);
            memcpy(last - x * pixel, last - margin * pixel, pixel);
        }
    }
    for (y = 0; y < margin; y++)
    {
        memcpy(data + y * stride, data + margin * stride, row_bytes);
        memcpy(data + (height - 1 - y) * stride, data + (height - 1 - margin) * stride, row_bytes);
    }
}

/* One pair of chroma samples on each side and one line above and below. */
static void replicate_chroma_420(U8 *data, int width, int rows, int stride)
{
    int y;

    if (rows < 2 || width < 4)
        return;
    for (y = 0; y < rows; y++)
    {
        U8 *row = data + y * stride;

        memcpy(row, row + 2, 2);
        memcpy(row + width - 2, row + width - 4, 2);
    }
    memcpy(data, data + stride, width);
    memcpy(data + (rows - 1) * stride, data + (rows - 2) * stride, width);
}

static void replicate_chroma_422(U8 *data, int width, int height, int stride, int size)
{
    int y;

    if (height < 3 || width < 4)
        return;
    if (size == 3)
    {
        memcpy(data, data + stride, width);
        /* SigmaStar's library multiplies by the width here, not by the stride. */
        memcpy(data + (height - 1) * width, data + (height - 2) * stride, width);
        return;
    }
    for (y = 0; y < height; y++)
    {
        U8 *row = data + y * stride;

        memcpy(row, row + 2, 2);
        memcpy(row + width - 2, row + width - 4, 2);
    }
    for (y = 0; y < 2; y++)
    {
        memcpy(data + y * stride, data + 2 * stride, width);
        memcpy(data + (height - 1 - y) * stride, data + (height - 3) * stride, width);
    }
}

MI_RET mve_border(MVE_IMAGE_S *image, int size)
{
    int width = image->u16Width, height = image->u16Height;
    int pixel = 1, planes = 1, i;

    switch (image->enType)
    {
    case MVE_IMAGE_TYPE_U8C1:
    case MVE_IMAGE_TYPE_S8C1:
        break;
    case MVE_IMAGE_TYPE_YUV420SP:
        if (size == 5)
            replicate_chroma_420(image->pu8Addr[1], width, height / 2, image->u16Stride[1]);
        break;
    case MVE_IMAGE_TYPE_YUV422SP:
        replicate_chroma_422(image->pu8Addr[1], width, height, image->u16Stride[1], size);
        break;
    case MVE_IMAGE_TYPE_S8C2_PACKAGE:
    case MVE_IMAGE_TYPE_S16C1:
    case MVE_IMAGE_TYPE_U16C1:
        pixel = 2;
        break;
    case MVE_IMAGE_TYPE_S8C2_PLANAR:
        planes = 2;
        break;
    case MVE_IMAGE_TYPE_U8C3_PACKAGE:
        pixel = 3;
        break;
    case MVE_IMAGE_TYPE_U8C3_PLANAR:
        planes = 3;
        break;
    case MVE_IMAGE_TYPE_S32C1:
    case MVE_IMAGE_TYPE_U32C1:
        pixel = 4;
        break;
    case MVE_IMAGE_TYPE_S64C1:
    case MVE_IMAGE_TYPE_U64C1:
        pixel = 8;
        break;
    default:
        return MI_MVE_RET_NOT_SUPPORT;
    }
    for (i = 0; i < planes; i++)
        replicate_frame(image->pu8Addr[i], width, height, image->u16Stride[i], size, pixel);
    return MI_RET_SUCCESS;
}
