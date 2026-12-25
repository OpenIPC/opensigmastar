#include <errno.h>
#include <poll.h>
#include <string.h>

#include "ive.h"
#include "ive_ioctl.h"
#include "md_log.h"

#define IVE_TIMEOUT_MS  5000
#define IVE_WIDTH_ALIGN 16
#define IVE_ADDR_ALIGN  16
#define IVE_MIN_HEIGHT  5
#define IVE_MAX_SIZE    2048

#define SOFTWARE __attribute__((weak, visibility("default")))

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);

int MI_MVE_Thresh_Neon(struct ive_handle *ive, struct ive_image *src, struct ive_image *dst,
                       const struct ive_thresh_ctrl *ctrl, MI_BOOL instant) SOFTWARE;
int MI_MVE_Thresh_U16_Neon(struct ive_handle *ive, struct ive_image *src, struct ive_image *dst,
                           const struct ive_thresh_u16_ctrl *ctrl, MI_BOOL instant) SOFTWARE;
int MI_MVE_Sub_Neon(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
                    const struct ive_sub_ctrl *ctrl, MI_BOOL instant) SOFTWARE;
int MI_MVE_And_Neon(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
                    MI_BOOL instant) SOFTWARE;
int MI_MVE_Or_Neon(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
                   MI_BOOL instant) SOFTWARE;
int MI_MVE_MagAndAng_PureC(struct ive_handle *ive, struct ive_image *src, struct ive_image *mag, struct ive_image *ang,
                          const struct ive_mag_ang_ctrl *ctrl, MI_BOOL instant) SOFTWARE;
int MI_MVE_Hist_PureC(struct ive_handle *ive, struct ive_image *src, struct ive_mem *dst, MI_BOOL instant) SOFTWARE;
int MI_MVE_SAD_Neon(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *sad,
                    struct ive_image *thresh, const struct ive_sad_ctrl *ctrl, MI_BOOL instant) SOFTWARE;

static int addr_ok(MI_PHY phys, const uint8_t *virt)
{
    return phys && phys != (uintptr_t)virt && phys % IVE_ADDR_ALIGN == 0;
}

static int size_ok(const struct ive_image *img)
{
    return img->height >= IVE_MIN_HEIGHT && img->height <= IVE_MAX_SIZE && img->width <= IVE_MAX_SIZE;
}

static int planes_ok(const struct ive_image *img)
{
    int i;

    for (i = 0; i < 3; i++)
    {
        if (img->virt[i] && (!addr_ok(img->phys[i], img->virt[i]) || img->stride[i] % IVE_WIDTH_ALIGN))
            return 0;
    }
    return size_ok(img);
}

static int hw_ok(const struct ive_image *img)
{
    return img->width % IVE_WIDTH_ALIGN == 0 && planes_ok(img);
}

static int same_size(const struct ive_image *a, const struct ive_image *b)
{
    return a->width == b->width && a->height == b->height;
}

static void config_plane(struct ive_ioc_image *ioc, int plane, const struct ive_image *img)
{
    if (!img)
        return;
    if (plane == 0)
    {
        ioc->format = img->type == IVE_IMAGE_U16C1 ? IVE_IOC_FORMAT_B16C1 : IVE_IOC_FORMAT_B8C1;
        ioc->width  = img->width;
        ioc->height = img->height;
    }
    ioc->address[plane] = img->phys[0];
    ioc->stride[plane]  = img->stride[0];
}

static struct ive_ioc_config new_config(enum ive_ioc_op op, const struct ive_image *in1, const struct ive_image *in2,
                                        const struct ive_image *out1, const struct ive_image *out2)
{
    struct ive_ioc_config config;

    memset(&config, 0, sizeof(config));
    config.op = op;
    config_plane(&config.input, 0, in1);
    config_plane(&config.input, 1, in2);
    config_plane(&config.output, 0, out1);
    config_plane(&config.output, 1, out2);
    return config;
}

static const char *ioctl_error(int ret)
{
    switch (ret)
    {
        case IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT:
            return "The input and output size must be the same";
        case IVE_IOC_ERROR_IMG_TOO_SMALL:
            return "The image size is too small";
        case IVE_IOC_ERROR_PROC_CONFIG:
            return "Incorrect configuration";
        case IVE_IOC_ERROR_BUSY:
            return "The HW is processing now";
        case IVE_IOC_ERROR_MEMORY_FAILURE:
            return "memory access failure";
        case IVE_IOC_ERROR_CLK:
            return "HW enable failure";
        default:
            return "(null)";
    }
}

static int run_hw(struct ive_handle *ive, struct ive_ioc_config *config)
{
    struct pollfd pfd = {.fd = ive->fd, .events = POLLIN | POLLRDNORM};
    int           ret;

    if (ive->busy)
        return IVE_ERR_BUSY;

    ret = ioctl(ive->fd, IVE_IOC_PROCESS, config);
    if (ret)
    {
        ALGO_ERR("IVE_IOC_PROCESS return %d, %s", ret, ioctl_error(ret));
        return IVE_ERR_IOCTL;
    }
    ive->busy = 1;

    do
        ret = poll(&pfd, 1, IVE_TIMEOUT_MS);
    while (ret == -1 && errno == EINTR);

    if (ret == 0)
    {
        ALGO_ERR("Polling timeout!!");
        return IVE_ERR_TIMEOUT;
    }
    ive->busy = 0;
    if (ret == -1)
    {
        ALGO_ERR("Polling error!!");
        return IVE_ERR_IOCTL;
    }
    if (!(pfd.revents & (POLLIN | POLLRDNORM)))
    {
        ALGO_ERR("Unexpected result!!");
        return IVE_ERR_IOCTL;
    }
    return 0;
}

static int incompatible(void)
{
    ALGO_ERR("Src/Dst format incompatible.");
    return IVE_ERR_ILLEGAL_PARAMETER;
}

int ive_thresh(struct ive_handle *ive, struct ive_image *src, struct ive_image *dst, const struct ive_thresh_ctrl *ctrl)
{
    struct ive_ioc_config config;
    int                   ret;

    if (hw_ok(src) && hw_ok(dst))
    {
        ive_sync_image(src, IVE_OWNER_HW);
        dst->owner = IVE_OWNER_HW;
        if (!same_size(src, dst))
            return incompatible();
        config             = new_config(IVE_IOC_OP_THRESH, src, NULL, dst, NULL);
        config.thresh.mode = ctrl->mode;
        config.thresh.low  = ctrl->low;
        config.thresh.high = ctrl->high;
        config.thresh.min  = ctrl->min;
        config.thresh.mid  = ctrl->mid;
        config.thresh.max  = ctrl->max;
        return run_hw(ive, &config);
    }
    ive_sync_image(src, IVE_OWNER_CPU);
    if (MI_MVE_Thresh_Neon)
        ret = MI_MVE_Thresh_Neon(ive, src, dst, ctrl, TRUE);
    else
        ret = ive_soft_thresh(src, dst, ctrl);
    dst->owner = IVE_OWNER_CPU;
    return ret;
}

int ive_thresh_u16(struct ive_handle *ive, struct ive_image *src, struct ive_image *dst,
                   const struct ive_thresh_u16_ctrl *ctrl)
{
    struct ive_ioc_config config;
    int                   ret;

    if (hw_ok(src) && hw_ok(dst))
    {
        ive_sync_image(src, IVE_OWNER_HW);
        dst->owner = IVE_OWNER_HW;
        if (!same_size(src, dst))
            return incompatible();
        config             = new_config(IVE_IOC_OP_THRESH_U16, src, NULL, dst, NULL);
        config.thresh.mode = ctrl->mode;
        config.thresh.low  = ctrl->low;
        config.thresh.high = ctrl->high;
        config.thresh.min  = ctrl->min;
        config.thresh.mid  = ctrl->mid;
        config.thresh.max  = ctrl->max;
        return run_hw(ive, &config);
    }
    ive_sync_image(src, IVE_OWNER_CPU);
    if (MI_MVE_Thresh_U16_Neon)
        ret = MI_MVE_Thresh_U16_Neon(ive, src, dst, ctrl, TRUE);
    else
        ret = ive_soft_thresh_u16(src, dst, ctrl);
    dst->owner = IVE_OWNER_CPU;
    return ret;
}

int ive_add(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
            const struct ive_add_ctrl *ctrl)
{
    struct ive_ioc_config config;
    int                   ret;

    if (ctrl->mode != IVE_ADD_TRUNCATING_UP && hw_ok(src1) && hw_ok(src2) && hw_ok(dst))
    {
        ive_sync_image(src1, IVE_OWNER_HW);
        ive_sync_image(src2, IVE_OWNER_HW);
        dst->owner = IVE_OWNER_HW;
        if (ctrl->x + ctrl->y != 0x10000)
        {
            ALGO_ERR("pstAddCtrl X+Y != 65536");
            return IVE_ERR_ILLEGAL_PARAMETER;
        }
        config              = new_config(IVE_IOC_OP_ADD, src1, src2, dst, NULL);
        config.add.mode     = ctrl->mode;
        config.add.weight_x = ctrl->x;
        config.add.weight_y = ctrl->y;
        return run_hw(ive, &config);
    }
    ive_sync_image(src1, IVE_OWNER_CPU);
    ive_sync_image(src2, IVE_OWNER_CPU);
    ret        = ive_add_software(src1, src2, dst, ctrl);
    dst->owner = IVE_OWNER_CPU;
    return ret;
}

int ive_sub(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
            const struct ive_sub_ctrl *ctrl)
{
    struct ive_ioc_config config;
    int                   ret;

    if (hw_ok(src1) && hw_ok(src2) && hw_ok(dst))
    {
        ive_sync_image(src1, IVE_OWNER_HW);
        ive_sync_image(src2, IVE_OWNER_HW);
        dst->owner = IVE_OWNER_HW;
        if (!same_size(src1, dst) || !same_size(src2, src1))
            return incompatible();
        config          = new_config(IVE_IOC_OP_SUB, src1, src2, dst, NULL);
        config.sub.mode = ctrl->mode;
        return run_hw(ive, &config);
    }
    ive_sync_image(src1, IVE_OWNER_CPU);
    ive_sync_image(src2, IVE_OWNER_CPU);
    if (MI_MVE_Sub_Neon)
        ret = MI_MVE_Sub_Neon(ive, src1, src2, dst, ctrl, TRUE);
    else
        ret = ive_soft_combine(IVE_IOC_OP_SUB, src1, src2, dst);
    dst->owner = IVE_OWNER_CPU;
    return ret;
}

static int logic(struct ive_handle *ive, enum ive_ioc_op op, struct ive_image *src1, struct ive_image *src2,
                 struct ive_image *dst)
{
    int (*software)(struct ive_handle *, struct ive_image *, struct ive_image *, struct ive_image *, MI_BOOL);
    struct ive_ioc_config config;
    int                   ret;

    if (hw_ok(src1) && hw_ok(src2) && hw_ok(dst))
    {
        ive_sync_image(src1, IVE_OWNER_HW);
        ive_sync_image(src2, IVE_OWNER_HW);
        dst->owner = IVE_OWNER_HW;
        if (!same_size(src1, dst) || !same_size(src2, src1))
            return incompatible();
        config = new_config(op, src1, src2, dst, NULL);
        return run_hw(ive, &config);
    }
    software = op == IVE_IOC_OP_AND ? MI_MVE_And_Neon : MI_MVE_Or_Neon;
    ive_sync_image(src1, IVE_OWNER_CPU);
    ive_sync_image(src2, IVE_OWNER_CPU);
    ret        = software ? software(ive, src1, src2, dst, TRUE) : ive_soft_combine(op, src1, src2, dst);
    dst->owner = IVE_OWNER_CPU;
    return ret;
}

int ive_and(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst)
{
    return logic(ive, IVE_IOC_OP_AND, src1, src2, dst);
}

int ive_or(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst)
{
    return logic(ive, IVE_IOC_OP_OR, src1, src2, dst);
}

int ive_mag_and_ang(struct ive_handle *ive, struct ive_image *src, struct ive_image *mag, struct ive_image *ang,
                    const struct ive_mag_ang_ctrl *ctrl)
{
    struct ive_ioc_config config;
    int                   ret;

    if (!same_size(src, mag) || (ctrl->mode == IVE_MAG_AND_ANG && !same_size(src, ang)))
    {
        ALGO_ERR("Source/Destination dimension is not the same.");
        return IVE_ERR_ILLEGAL_PARAMETER;
    }
    if (hw_ok(src) && hw_ok(mag) && hw_ok(ang))
    {
        ive_sync_image(src, IVE_OWNER_HW);
        mag->owner                = IVE_OWNER_HW;
        if (ctrl->mode == IVE_MAG_AND_ANG)
            ang->owner = IVE_OWNER_HW;
        config                    = new_config(IVE_IOC_OP_MAG_AND_ANG, src, NULL, mag, ang);
        config.mag_and_ang.mode   = ctrl->mode;
        config.mag_and_ang.thresh = ctrl->thresh;
        memcpy(config.mag_and_ang.mask, ctrl->mask, sizeof(ctrl->mask));
        return run_hw(ive, &config);
    }
    ive_sync_image(src, IVE_OWNER_CPU);
    if (MI_MVE_MagAndAng_PureC)
        ret = MI_MVE_MagAndAng_PureC(ive, src, mag, ang, ctrl, TRUE);
    else
        ret = ive_soft_mag_and_ang(src, mag, ang, ctrl);
    mag->owner = IVE_OWNER_CPU;
    ang->owner = IVE_OWNER_CPU;
    return ret;
}

int ive_hist(struct ive_handle *ive, struct ive_image *src, struct ive_mem *dst)
{
    struct ive_ioc_config config;
    int                   ret;

    if (hw_ok(src) && addr_ok(dst->phys, dst->virt))
    {
        ive_sync_image(src, IVE_OWNER_HW);
        config                   = new_config(IVE_IOC_OP_HISTOGRAM, src, NULL, NULL, NULL);
        config.output.format     = IVE_IOC_FORMAT_B8C1;
        config.output.width      = 1;
        config.output.height     = 1;
        config.output.address[0] = dst->phys;
        config.output.stride[0]  = dst->size;
        ret                      = run_hw(ive, &config);
    }
    else
    {
        ive_sync_image(src, IVE_OWNER_CPU);
        ret = MI_MVE_Hist_PureC ? MI_MVE_Hist_PureC(ive, src, dst, TRUE) : ive_soft_hist(src, dst);
    }
    MI_SYS_FlushInvCache(dst->virt, 256 * sizeof(uint32_t));
    return ret;
}

static int sad_input_ok(const struct ive_image *img, const struct ive_sad_ctrl *ctrl)
{
    unsigned int align = 4u << ctrl->block;

    if (ctrl->out == IVE_SAD_OUT_16BIT_SAD)
        align /= 2;
    if (img->width == IVE_MAX_SIZE && ctrl->block != IVE_SAD_BLOCK_4X4)
        return 0;
    return img->width % IVE_WIDTH_ALIGN == 0 && size_ok(img)
           && (!img->virt[0] || (addr_ok(img->phys[0], img->virt[0]) && img->stride[0] % align == 0));
}

static int sad_stride_short(const struct ive_image *img, const struct ive_image *src, const struct ive_sad_ctrl *ctrl)
{
    return img->virt[0] && img->stride[0] < src->stride[0] >> (ctrl->block + 2);
}

int ive_sad(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *sad,
            struct ive_image *thresh, const struct ive_sad_ctrl *ctrl)
{
    struct ive_image *    out[2] = {sad, thresh};
    struct ive_ioc_config config;
    int                   ret, i, hw;

    if (ctrl->out == IVE_SAD_OUT_16BIT_SAD || ctrl->out == IVE_SAD_OUT_8BIT_SAD)
        out[1] = NULL;

    hw = sad_input_ok(src1, ctrl) && sad_input_ok(src2, ctrl);
    for (i = 0; hw && i < 2; i++)
    {
        if (!out[i])
            continue;
        if (sad_stride_short(out[i], src2, ctrl))
            return IVE_ERR_ILLEGAL_PARAMETER;
        hw = planes_ok(out[i]);
    }
    if (hw)
    {
        ive_sync_image(src1, IVE_OWNER_HW);
        ive_sync_image(src2, IVE_OWNER_HW);
        config                = new_config(IVE_IOC_OP_SAD, src1, src2, sad, thresh);
        config.sad.block_mode = ctrl->block;
        config.sad.out_mode   = ctrl->out;
        config.sad.thresh     = ctrl->thresh;
        config.sad.min        = ctrl->min;
        config.sad.max        = ctrl->max;
        ret                   = run_hw(ive, &config);
    }
    else
    {
        ive_sync_image(src1, IVE_OWNER_CPU);
        ive_sync_image(src2, IVE_OWNER_CPU);
        if (MI_MVE_SAD_Neon)
            ret = MI_MVE_SAD_Neon(ive, src1, src2, sad, thresh, ctrl, TRUE);
        else
            ret = ive_soft_sad(src1, src2, sad, out[1], ctrl);
        out[1] = thresh;
    }
    for (i = 0; i < 2; i++)
    {
        if (out[i])
            out[i]->owner = hw ? IVE_OWNER_HW : IVE_OWNER_CPU;
    }
    return ret;
}
