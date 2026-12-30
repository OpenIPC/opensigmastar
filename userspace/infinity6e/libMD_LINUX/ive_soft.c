#include <stdlib.h>
#include <string.h>

#include "ive.h"
#include "ive_ioctl.h"

static const uint8_t *row8(const struct ive_image *img, int y)
{
    return img->virt[0] + y * img->stride[0];
}

static uint16_t *row16(const struct ive_image *img, int y)
{
    return (uint16_t *)img->virt[0] + y * img->stride[0];
}

static int same_size(const struct ive_image *a, const struct ive_image *b)
{
    return a->width == b->width && a->height == b->height;
}

int ive_soft_thresh(const struct ive_image *src, struct ive_image *dst, const struct ive_thresh_ctrl *ctrl)
{
    uint8_t map[256];
    int     x, y, v;

    if (!src->virt[0] || !dst->virt[0] || !same_size(src, dst))
        return IVE_ERR_ILLEGAL_PARAMETER;
    if (ctrl->mode != IVE_THRESH_BINARY && ctrl->mode != IVE_THRESH_TRUNC)
        return IVE_ERR_UNSUPPORTED;
    for (v = 0; v < 256; v++)
        map[v] = v > ctrl->low ? ctrl->max : ctrl->mode == IVE_THRESH_TRUNC ? v : ctrl->min;
    for (y = 0; y < src->height; y++)
    {
        const uint8_t *in  = row8(src, y);
        uint8_t *      out = (uint8_t *)row8(dst, y);

        for (x = 0; x < src->width; x++)
            out[x] = map[in[x]];
    }
    return 0;
}

int ive_soft_combine(int op, const struct ive_image *src1, const struct ive_image *src2, struct ive_image *dst)
{
    int x, y;

    if (!src1->virt[0] || !src2->virt[0] || !dst->virt[0] || !same_size(src1, src2) || !same_size(src1, dst))
        return IVE_ERR_ILLEGAL_PARAMETER;
    for (y = 0; y < src1->height; y++)
    {
        const uint8_t *a   = row8(src1, y);
        const uint8_t *b   = row8(src2, y);
        uint8_t *      out = (uint8_t *)row8(dst, y);

        if (op == IVE_IOC_OP_AND)
        {
            for (x = 0; x < src1->width; x++)
                out[x] = a[x] & b[x];
        }
        else if (op == IVE_IOC_OP_OR)
        {
            for (x = 0; x < src1->width; x++)
                out[x] = a[x] | b[x];
        }
        else
        {
            for (x = 0; x < src1->width; x++)
                out[x] = abs(a[x] - b[x]);
        }
    }
    return 0;
}

static uint32_t block_sad(const struct ive_image *src1, const struct ive_image *src2, int x, int y, int size)
{
    uint32_t sum = 0;
    int      i, j;

    for (j = 0; j < size; j++)
    {
        const uint8_t *a = row8(src1, y * size + j) + x * size;
        const uint8_t *b = row8(src2, y * size + j) + x * size;

        for (i = 0; i < size; i++)
            sum += abs(a[i] - b[i]);
    }
    return sum;
}

int ive_soft_sad(const struct ive_image *src1, const struct ive_image *src2, struct ive_image *sad,
                 struct ive_image *thresh, const struct ive_sad_ctrl *ctrl)
{
    int shift = ctrl->block + 2;
    int size  = 1 << shift;
    int wide  = ctrl->out == IVE_SAD_OUT_16BIT_BOTH || ctrl->out == IVE_SAD_OUT_16BIT_SAD;
    int cols  = src1->width >> shift;
    int rows  = src1->height >> shift;
    int x, y;

    if (!src1->virt[0] || !src2->virt[0] || !sad->virt[0] || !same_size(src1, src2) || sad->stride[0] < cols
        || sad->height < rows || (thresh && (!thresh->virt[0] || thresh->stride[0] < cols || thresh->height < rows)))
        return IVE_ERR_ILLEGAL_PARAMETER;
    for (y = 0; y < rows; y++)
    {
        for (x = 0; x < cols; x++)
        {
            uint32_t sum = block_sad(src1, src2, x, y, size);

            if (wide)
                row16(sad, y)[x] = sum;
            else
                sad->virt[0][y * sad->stride[0] + x] = sum >> 2 * shift;
            if (thresh)
                thresh->virt[0][y * thresh->stride[0] + x] = sum > ctrl->thresh ? ctrl->max : ctrl->min;
        }
    }
    return 0;
}
