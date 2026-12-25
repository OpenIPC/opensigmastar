#include <arm_neon.h>

#include "ive.h"
#include "md_log.h"

static uint8x8_t blend(uint8x8_t a, uint8x8_t b, uint8x8_t wa, uint8x8_t wb, enum ive_add_mode mode)
{
    uint16x8_t sum = vmlal_u8(vmull_u8(a, wa), b, wb);

    if (mode == IVE_ADD_ROUNDING)
        return vrshrn_n_u16(sum, 8);
    if (mode == IVE_ADD_TRUNCATING)
        return vshrn_n_u16(sum, 8);
    return vsub_u8(vshrn_n_u16(sum, 8), vcgt_u8(a, b));
}

static uint8_t blend_pixel(uint8_t a, uint8_t b, unsigned int wa, unsigned int wb, enum ive_add_mode mode)
{
    unsigned int sum = a * wa + b * wb;

    if (mode == IVE_ADD_ROUNDING)
        sum += 128;
    return (sum >> 8) + (mode == IVE_ADD_TRUNCATING_UP && a > b);
}

int ive_add_software(const struct ive_image *src1, const struct ive_image *src2, struct ive_image *dst,
                     const struct ive_add_ctrl *ctrl)
{
    unsigned int wa = ctrl->x >> 8, wb = ctrl->y >> 8;
    int          x, y;

    if (ctrl->x + ctrl->y != 0x10000)
    {
        ALGO_ERR("pstAddCtrl X+Y != 65536");
        return IVE_ERR_ILLEGAL_PARAMETER;
    }
    if (src1->width != dst->width || src2->width != src1->width || src1->height != dst->height
        || src2->height != src1->height)
        return IVE_ERR_ILLEGAL_PARAMETER;

    for (y = 0; y < src1->height; y++)
    {
        const uint8_t *a   = src1->virt[0] + y * src1->stride[0];
        const uint8_t *b   = src2->virt[0] + y * src2->stride[0];
        uint8_t *      out = dst->virt[0] + y * dst->stride[0];

        for (x = 0; x + 8 <= src1->width; x += 8)
            vst1_u8(out + x, blend(vld1_u8(a + x), vld1_u8(b + x), vdup_n_u8(wa), vdup_n_u8(wb), ctrl->mode));
        for (; x < src1->width; x++)
            out[x] = blend_pixel(a[x], b[x], wa, wb, ctrl->mode);
    }
    return 0;
}
