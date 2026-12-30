#include <stdlib.h>
#include <string.h>

#include "ive_edges.h"

#define MASK_SIZE   5
#define MASK_RADIUS 2
#define HIST_BINS   256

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

int ive_soft_thresh_u16(const struct ive_image *src, struct ive_image *dst, const struct ive_thresh_u16_ctrl *ctrl)
{
    int x, y;

    if (!src->virt[0] || !dst->virt[0] || !same_size(src, dst))
        return IVE_ERR_ILLEGAL_PARAMETER;
    for (y = 0; y < src->height; y++)
    {
        const uint16_t *in  = row16(src, y);
        uint8_t *       out = (uint8_t *)row8(dst, y);

        for (x = 0; x < src->width; x++)
        {
            uint8_t middle = ctrl->mode == IVE_THRESH_U16_MIN_ORI_MAX ? in[x] : ctrl->mid;

            out[x] = in[x] <= ctrl->low ? ctrl->min : in[x] > ctrl->high ? ctrl->max : middle;
        }
    }
    return 0;
}

static int nearest(int v, int size)
{
    return v < 0 ? 0 : v >= size ? size - 1 : v;
}

static uint8_t direction(int across, int down)
{
    static const uint8_t names[16] = {0, 7, 6, 7, 0, 1, 2, 1, 4, 5, 6, 5, 4, 3, 2, 3};
    int                  a = abs(across), d = abs(down);
    int                  small = a < d ? a : d, large = a < d ? d : a;
    int                  tangent = small * 2 + (small >> 2) + (small >> 3) + (small >> 5) + (small >> 7) + (small >> 13);

    return names[(across < 0) << 3 | (down < 0) << 2 | (d > a) << 1 | (tangent >= (large ? large : 1))];
}

int ive_mag_and_ang(struct ive_image *src, struct ive_image *mag, struct ive_image *ang,
                    const struct ive_mag_ang_ctrl *ctrl)
{
    int with_angle = ctrl->mode == IVE_MAG_AND_ANG;
    int x, y, i, j;

    if (!src->virt[0] || !mag->virt[0] || !same_size(src, mag)
        || (with_angle && (!ang->virt[0] || !same_size(src, ang))))
        return IVE_ERR_ILLEGAL_PARAMETER;
    for (y = 0; y < src->height; y++)
    {
        const uint8_t *in[MASK_SIZE];
        uint16_t *     out = row16(mag, y);

        for (j = 0; j < MASK_SIZE; j++)
            in[j] = row8(src, nearest(y + j - MASK_RADIUS, src->height));
        for (x = 0; x < src->width; x++)
        {
            int across = 0, down = 0, sum;

            for (j = 0; j < MASK_SIZE; j++)
            {
                for (i = 0; i < MASK_SIZE; i++)
                {
                    int pixel = in[j][nearest(x + i - MASK_RADIUS, src->width)];

                    across += pixel * ctrl->mask[j * MASK_SIZE + i];
                    down += pixel * ctrl->mask[i * MASK_SIZE + j];
                }
            }
            sum    = abs(across) + abs(down);
            sum    = sum > 0xffff ? 0xffff : sum;
            out[x] = sum >= ctrl->thresh ? sum : 0;
            if (with_angle)
                ang->virt[0][y * ang->stride[0] + x] = direction(across, down);
        }
    }
    return 0;
}

int ive_hist(struct ive_image *src, struct ive_mem *dst)
{
    uint32_t *bin = (uint32_t *)dst->virt;
    int       x, y;

    if (!src->virt[0] || !bin || dst->size < HIST_BINS * sizeof(uint32_t))
        return IVE_ERR_ILLEGAL_PARAMETER;
    memset(bin, 0, HIST_BINS * sizeof(uint32_t));
    for (y = 0; y < src->height; y++)
    {
        const uint8_t *in = row8(src, y);

        for (x = 0; x < src->width; x++)
            bin[in[x]]++;
    }
    return 0;
}
