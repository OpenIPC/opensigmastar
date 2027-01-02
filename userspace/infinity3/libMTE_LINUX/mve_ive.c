/* The operations of the picture engine behind /dev/mstar_ive0. */
#include "mve.h"
#include "mdrv_ive_io.h"

#define IVE_TIMEOUT_MS 5000
#define IVE_EVENTS (POLLIN | POLLRDNORM)
#define IVE_ERROR_FIRST IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT

static const struct
{
    MVE_IMAGE_TYPE_E type;
    IVE_IOC_IMAGE_FORMAT format;
} formats[] = {
    {MVE_IMAGE_TYPE_U8C1, IVE_IOC_IMAGE_FORMAT_B8C1},
    {MVE_IMAGE_TYPE_S8C1, IVE_IOC_IMAGE_FORMAT_B8C1},
    {MVE_IMAGE_TYPE_YUV420SP, IVE_IOC_IMAGE_FORMAT_420SP},
    {MVE_IMAGE_TYPE_YUV422SP, IVE_IOC_IMAGE_FORMAT_422SP},
    {MVE_IMAGE_TYPE_S16C1, IVE_IOC_IMAGE_FORMAT_B16C1},
    {MVE_IMAGE_TYPE_U16C1, IVE_IOC_IMAGE_FORMAT_B16C1},
    {MVE_IMAGE_TYPE_U8C3_PACKAGE, IVE_IOC_IMAGE_FORMAT_B8C3_PACK},
    {MVE_IMAGE_TYPE_U8C3_PLANAR, IVE_IOC_IMAGE_FORMAT_B8C3_PLAN},
    {MVE_IMAGE_TYPE_S32C1, IVE_IOC_IMAGE_FORMAT_B32C1},
    {MVE_IMAGE_TYPE_U32C1, IVE_IOC_IMAGE_FORMAT_B32C1},
    {MVE_IMAGE_TYPE_S64C1, IVE_IOC_IMAGE_FORMAT_B64C1},
    {MVE_IMAGE_TYPE_U64C1, IVE_IOC_IMAGE_FORMAT_B64C1},
};

#define CLAMP_NONE {{0, 255}, {0, 255}, {0, 255}}

static const ive_ioc_coeff_csc yuv_to_rgb_from_rgb_type = {
    {0, 359, 256, 4008, 3913, 256, 453, 0, 256}, {3917, 135, 3869}, CLAMP_NONE};
static const ive_ioc_coeff_csc yuv_to_rgb = {
    {256, 0, 359, 256, 4008, 3913, 256, 453, 0}, {3917, 135, 3869}, CLAMP_NONE};
static const ive_ioc_coeff_csc rgb_to_yuv_for_rgb_type = {
    {4053, 4011, 128, 128, 3989, 4075, 77, 150, 29}, {128, 128, 0}, CLAMP_NONE};
static const ive_ioc_coeff_csc rgb_to_yuv = {
    {77, 150, 29, 4053, 4011, 128, 128, 3989, 4075}, {0, 128, 128}, CLAMP_NONE};

static const char *const ioctl_errors[] = {
    "The input and output size must be the same",
    "The image size is too small",
    "Incorrect configuration",
    "The HW is processing now",
    "memory access failure",
    "HW enable failure",
};

int mve_ive_can_use(const MVE_IMAGE_S *image)
{
    int i;

    if (image->u16Width % 16 || image->u16Height < 5)
        return 0;
    for (i = 0; i < 3; i++)
    {
        void *phys = image->pu32PhyAddr[i];

        if (image->pu8Addr[i] && (phys == image->pu8Addr[i] || !phys || (U32)phys % 16 || image->u16Stride[i] % 16))
            return 0;
    }
    return 1;
}

static int set_size(ive_ioc_image *image, const MVE_IMAGE_S *source)
{
    U32 i;

    for (i = 0; i < sizeof(formats) / sizeof(formats[0]); i++)
        if (formats[i].type == source->enType)
        {
            image->format = formats[i].format;
            image->width = source->u16Width;
            image->height = source->u16Height;
            return 1;
        }
    ALGO_ERR("Unknow mve_format 0x%X\n", source->enType);
    return 0;
}

static void set_plane(ive_ioc_image *image, int plane, void *phys, U16 stride)
{
    image->address[plane] = phys;
    image->stride[plane] = stride;
}

/* All planes of one image; nothing is set for a type that the engine does not know. */
static void set_image(ive_ioc_image *image, const MVE_IMAGE_S *source)
{
    int i;

    if (set_size(image, source))
        for (i = 0; i < 3; i++)
            set_plane(image, i, source->pu32PhyAddr[i], source->u16Stride[i]);
}

/* The first planes of up to two images. */
static void set_images(ive_ioc_image *image, const MVE_IMAGE_S *first, const MVE_IMAGE_S *second)
{
    if (first)
        set_plane(image, 0, first->pu32PhyAddr[0], first->u16Stride[0]);
    if (second)
        set_plane(image, 1, second->pu32PhyAddr[0], second->u16Stride[0]);
    if (first || second)
        set_size(image, first ? first : second);
}

MI_RET mve_ive_wait(struct mve *mve, int timeout)
{
    struct pollfd poll_fd = {.fd = mve->ive_fd, .events = IVE_EVENTS};
    int ready;

    if (!mve->busy)
        return MI_RET_SUCCESS;
    ready = poll(&poll_fd, 1, timeout);
    if (!ready)
        return MI_MVE_RET_HARDWARE_TIMEOUT;
    mve->busy = 0;
    if (ready == -1)
        ALGO_ERR("Polling error!!\n");
    else if (poll_fd.revents & IVE_EVENTS)
        return MI_RET_SUCCESS;
    else
        ALGO_ERR("Unexpected result!!\n");
    return MI_MVE_RET_HARDWARE_ERROR;
}

static MI_RET run(struct mve *mve, ive_ioc_config *config)
{
    U32 error;

    if (mve->busy)
        return MI_MVE_RET_HARDWARE_BUSY;
    error = ioctl(mve->ive_fd, IVE_IOC_PROCESS, config);
    if (!error)
    {
        mve->busy = 1;
        return mve_ive_wait(mve, IVE_TIMEOUT_MS);
    }
    error -= IVE_ERROR_FIRST;
    ALGO_ERR("%s\n", error < sizeof(ioctl_errors) / sizeof(ioctl_errors[0]) ? ioctl_errors[error] : "(null)");
    return MI_MVE_RET_HARDWARE_ERROR;
}

static int is_rgb(const MVE_IMAGE_S *image)
{
    return image->enType == MVE_IMAGE_TYPE_U8C3_PACKAGE || image->enType == MVE_IMAGE_TYPE_U8C3_PLANAR;
}

static const ive_ioc_coeff_csc *csc_matrix(MVE_CSC_MODE_E mode, const MVE_IMAGE_S *src, const MVE_IMAGE_S *dst)
{
    if (mode == MVE_CSC_MODE_PIC_BT601_YUV2RGB)
        return is_rgb(src) ? &yuv_to_rgb_from_rgb_type : &yuv_to_rgb;
    if (mode == MVE_CSC_MODE_PIC_BT601_RGB2YUV)
        return is_rgb(dst) ? &rgb_to_yuv_for_rgb_type : &rgb_to_yuv;
    ALGO_ERR("Incorrect CSC mode %d\n", mode);
    return NULL;
}

MI_RET mve_ive_filter(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_FILTER_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_FILTER};
    MI_RET ret;

    if (mve_enter(mve, "MI_MVE_Filter_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("size is not the same\n");
        return mve_fail(mve, "MI_MVE_Filter_Acc", MI_MVE_RET_NOT_SUPPORT);
    }
    set_image(&config.input, src);
    set_image(&config.output, dst);
    memcpy(config.coeff_filter.mask, ctrl->as8Mask, MVE_MASK_SIZE);
    config.coeff_filter.shift = ctrl->u8Norm;
    ret = run(mve, &config);
    return ret ? mve_fail(mve, "MI_MVE_Filter_Acc", ret) : mve_border(dst, 5);
}

MI_RET mve_ive_filter_csc(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_FILTER_AND_CSC_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_FILTER_AND_CSC};
    const ive_ioc_coeff_csc *matrix;
    MI_RET ret;

    if (mve_enter(mve, "MI_MVE_FilterAndCSC_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("size is not the same\n");
        return mve_fail(mve, "MI_MVE_FilterAndCSC_Acc", MI_MVE_RET_NOT_SUPPORT);
    }
    set_image(&config.input, src);
    set_image(&config.output, dst);
    memcpy(config.coeff_filter_csc.filter.mask, ctrl->as8Mask, MVE_MASK_SIZE);
    config.coeff_filter_csc.filter.shift = ctrl->u8Norm;
    matrix = csc_matrix(ctrl->enMode, src, dst);
    if (!matrix)
        return mve_fail(mve, "MI_MVE_FilterAndCSC_Acc", MI_MVE_RET_INVALID_PARAMETER);
    config.coeff_filter_csc.csc = *matrix;
    ret = run(mve, &config);
    return ret ? mve_fail(mve, "MI_MVE_FilterAndCSC_Acc", ret) : mve_border(dst, 5);
}

MI_RET mve_ive_csc(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_CSC_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_CSC};
    const ive_ioc_coeff_csc *matrix;
    MI_RET ret;

    if (mve_enter(mve, "MI_MVE_CSC_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("size is not the same\n");
        return mve_fail(mve, "MI_MVE_CSC_Acc", MI_MVE_RET_NOT_SUPPORT);
    }
    set_image(&config.input, src);
    set_image(&config.output, dst);
    matrix = csc_matrix(ctrl->enMode, src, dst);
    if (!matrix)
        return mve_fail(mve, "MI_MVE_CSC_Acc", MI_MVE_RET_INVALID_PARAMETER);
    config.coeff_csc = *matrix;
    ret = run(mve, &config);
    return ret ? mve_fail(mve, "MI_MVE_CSC_Acc", ret) : MI_RET_SUCCESS;
}

MI_RET mve_ive_sobel(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *hor, MVE_DST_IMAGE_S *ver, MVE_SOBEL_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_SOBEL};
    MI_RET ret;

    if (mve_enter(mve, "MI_MVE_Sobel_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    set_images(&config.input, src, NULL);
    set_images(&config.output, hor, ver);
    memcpy(config.coeff_sobel.mask, ctrl->as8Mask, MVE_MASK_SIZE);
    config.coeff_sobel.mode = (IVE_IOC_MODE_SOBEL)ctrl->enOutCtrl;
    ret = ctrl->enOutCtrl > MVE_SOBEL_OUT_CTRL_VER ? MI_MVE_RET_INVALID_PARAMETER : run(mve, &config);
    if (ret)
        return mve_fail(mve, "MI_MVE_Sobel_Acc", ret);
    if (ctrl->enOutCtrl != MVE_SOBEL_OUT_CTRL_VER)
        ret = mve_border(hor, 5);
    if (!ret && ctrl->enOutCtrl != MVE_SOBEL_OUT_CTRL_HOR)
        ret = mve_border(ver, 5);
    return ret;
}

MI_RET mve_ive_mag_and_ang(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *mag, MVE_DST_IMAGE_S *ang, MVE_MAG_AND_ANG_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_MAG_AND_ANG};
    MI_RET ret;

    if (mve_enter(mve, "MI_MVE_MagAndAng_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    set_images(&config.input, src, NULL);
    set_images(&config.output, mag, ang);
    memcpy(config.coeff_mag_and_ang.mask, ctrl->as8Mask, MVE_MASK_SIZE);
    config.coeff_mag_and_ang.thresh = ctrl->u16Thr;
    config.coeff_mag_and_ang.mode = (IVE_IOC_MODE_MAG_AND_ANG)ctrl->enOutCtrl;
    ret = run(mve, &config);
    if (ret)
        return mve_fail(mve, "MI_MVE_MagAndAng_Acc", ret);
    ret = mve_border(mag, 5);
    if (!ret && ctrl->enOutCtrl == MVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
        ret = mve_border(ang, 5);
    return ret;
}

MI_RET mve_ive_ord_stat(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_ORD_STAT_FILTER_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_ORD_STA_FILTER};
    MI_RET ret;

    if (mve_enter(mve, "MI_MVE_OrdStatFilter_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst) || src->enType != MVE_IMAGE_TYPE_U8C1 || dst->enType != MVE_IMAGE_TYPE_U8C1)
    {
        ALGO_ERR("Source/Destination format incompatible.\n");
        return mve_fail(mve, "MI_MVE_OrdStatFilter_Acc", MI_MVE_RET_INVALID_PARAMETER);
    }
    set_images(&config.input, src, NULL);
    set_images(&config.output, dst, NULL);
    config.coeff_ord_stat_filter.mode = (IVE_IOC_MODE_ORD_STAT_FILTER)ctrl->enMode;
    ret = ctrl->enMode > MVE_ORD_STAT_FILTER_MODE_MIN ? MI_MVE_RET_INVALID_PARAMETER : run(mve, &config);
    return ret ? mve_fail(mve, "MI_MVE_OrdStatFilter_Acc", ret) : mve_border(dst, 3);
}

MI_RET mve_ive_bernsen(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_BERNSEN_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_BERNSEN};
    MI_RET ret;

    if (mve_enter(mve, "MI_MVE_Bernsen_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
    {
        ALGO_ERR("size is not the same\n");
        return mve_fail(mve, "MI_MVE_Bernsen_Acc", MI_MVE_RET_NOT_SUPPORT);
    }
    set_image(&config.input, src);
    set_image(&config.output, dst);
    config.coeff_bernsen.thresh = ctrl->u8Thr;
    if (ctrl->enMode > MVE_BERNSEN_MODE_THRESH || (ctrl->u8WinSize != 3 && ctrl->u8WinSize != 5))
    {
        ALGO_ERR("Bernsen mode (%d) and win size (%d) is incorrect\n", ctrl->enMode, ctrl->u8WinSize);
        return mve_fail(mve, "MI_MVE_Bernsen_Acc", MI_MVE_RET_NOT_SUPPORT);
    }
    if (ctrl->enMode == MVE_BERNSEN_MODE_NORMAL)
        config.coeff_bernsen.mode = ctrl->u8WinSize == 3 ? IVE_IOC_MODE_BERNSEN_NORMAL_3X3 : IVE_IOC_MODE_BERNSEN_NORMAL_5X5;
    else
        config.coeff_bernsen.mode = ctrl->u8WinSize == 3 ? IVE_IOC_MODE_BERNSEN_THRESH_3X3 : IVE_IOC_MODE_BERNSEN_THRESH_5X5;
    ret = run(mve, &config);
    return ret ? mve_fail(mve, "MI_MVE_Bernsen_Acc", ret) : mve_border(dst, 5);
}

static int mask_is_binary(const U8 *mask)
{
    int i;

    for (i = 0; i < MVE_MASK_SIZE; i++)
        if (mask[i] != 0 && mask[i] != 255)
            return 0;
    return 1;
}

static MI_RET morph(struct mve *mve, IVE_IOC_OP_TYPE operation, const char *function, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, const U8 *mask)
{
    ive_ioc_config config = {.op_type = operation};
    MI_RET ret;

    if (mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst) || src->enType != dst->enType || !mask_is_binary(mask))
    {
        ALGO_ERR("Source/Destination format incompatible.\n");
        return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
    }
    set_images(&config.input, src, NULL);
    set_images(&config.output, dst, NULL);
    memcpy(config.coeff_dilate.mask, mask, MVE_MASK_SIZE);
    ret = run(mve, &config);
    return ret ? mve_fail(mve, function, ret) : mve_border(dst, 5);
}

MI_RET mve_ive_dilate(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_DILATE_CTRL_S *ctrl)
{
    return morph(mve, IVE_IOC_OP_TYPE_DILATE, "MI_MVE_Dilate_Acc", src, dst, ctrl->au8Mask);
}

MI_RET mve_ive_erode(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_ERODE_CTRL_S *ctrl)
{
    return morph(mve, IVE_IOC_OP_TYPE_ERODE, "MI_MVE_Erode_Acc", src, dst, ctrl->au8Mask);
}

/* Operations that compute every pixel by itself: one or two sources, no frame to repair. */
static MI_RET run_pixels(struct mve *mve, ive_ioc_config *config, const char *function, const MVE_IMAGE_S *src1,
                         const MVE_IMAGE_S *src2, const MVE_IMAGE_S *dst, int mode_ok)
{
    MI_RET ret = MI_MVE_RET_INVALID_PARAMETER;

    if (mve_enter(mve, function))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src1, dst) || (src2 && !mve_same_size(src2, dst)))
        ALGO_ERR("Src/Dst format incompatible.\n");
    else
    {
        set_images(&config->input, src1, src2);
        set_images(&config->output, dst, NULL);
        if (mode_ok)
            ret = run(mve, config);
    }
    return ret ? mve_fail(mve, function, ret) : MI_RET_SUCCESS;
}

MI_RET mve_ive_thresh(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_CTRL_S *ctrl)
{
    ive_ioc_config config = {
        .op_type = IVE_IOC_OP_TYPE_THRESH,
        .coeff_thresh = {(IVE_IOC_MODE_THRESH)ctrl->enMode, ctrl->u8LowThr, ctrl->u8HighThr, ctrl->u8MinVal, ctrl->u8MidVal, ctrl->u8MaxVal}};

    return run_pixels(mve, &config, "MI_MVE_Thresh_Acc", src, NULL, dst, ctrl->enMode <= MVE_THRESH_MODE_ORI_MID_ORI);
}

MI_RET mve_ive_thresh_s16(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_S16_CTRL_S *ctrl)
{
    ive_ioc_config config = {
        .op_type = IVE_IOC_OP_TYPE_THRESH_S16,
        .coeff_thresh_s16 = {(IVE_IOC_MODE_THRESH_S16)ctrl->enMode, ctrl->s16LowThr, ctrl->s16HighThr, ctrl->un8MinVal.u8Val,
                             ctrl->un8MidVal.u8Val, ctrl->un8MaxVal.u8Val}};

    return run_pixels(mve, &config, "MI_MVE_Thresh_S16_Acc", src, NULL, dst, ctrl->enMode <= MVE_THRESH_S16_MODE_S16_TO_U8_MIN_ORI_MAX);
}

MI_RET mve_ive_thresh_u16(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_U16_CTRL_S *ctrl)
{
    ive_ioc_config config = {
        .op_type = IVE_IOC_OP_TYPE_THRESH_U16,
        .coeff_thresh_u16 = {(IVE_IOC_MODE_THRESH_U16)ctrl->enMode, ctrl->u16LowThr, ctrl->u16HighThr, ctrl->u8MinVal, ctrl->u8MidVal, ctrl->u8MaxVal}};

    return run_pixels(mve, &config, "MI_MVE_Thresh_U16_Acc", src, NULL, dst, ctrl->enMode <= MVE_THRESH_U16_MODE_U16_TO_U8_MIN_ORI_MAX);
}

MI_RET mve_ive_and(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_AND};

    return run_pixels(mve, &config, "MI_MVE_And_Acc", src1, src2, dst, 1);
}

MI_RET mve_ive_or(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_OR};

    return run_pixels(mve, &config, "MI_MVE_Or_Acc", src1, src2, dst, 1);
}

MI_RET mve_ive_xor(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_XOR};

    return run_pixels(mve, &config, "MI_MVE_Xor_Acc", src1, src2, dst, 1);
}

MI_RET mve_ive_add(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst, MVE_ADD_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_ADD, .coeff_add = {ctrl->u0q16X, ctrl->u0q16Y}};
    MI_RET ret = MI_MVE_RET_INVALID_PARAMETER;

    if (mve_enter(mve, "MI_MVE_Add_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (ctrl->u0q16X + ctrl->u0q16Y != 65536)
        ALGO_ERR("pstAddCtrl X+Y != 65536\n");
    else if (src1->enType != MVE_IMAGE_TYPE_U8C1)
        ALGO_ERR("only U8C1 is supported\n");
    else
    {
        set_images(&config.input, src1, src2);
        set_images(&config.output, dst, NULL);
        ret = run(mve, &config);
    }
    return ret ? mve_fail(mve, "MI_MVE_Add_Acc", ret) : MI_RET_SUCCESS;
}

MI_RET mve_ive_sub(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst, MVE_SUB_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_SUB, .coeff_sub = {(IVE_IOC_MODE_SUB)ctrl->enMode}};

    return run_pixels(mve, &config, "MI_MVE_Sub_Acc", src1, src2, dst, ctrl->enMode <= MVE_SUB_MODE_SHIFT);
}

MI_RET mve_ive_16to8(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_16BIT_TO_8BIT_CTRL_S *ctrl)
{
    ive_ioc_config config = {
        .op_type = IVE_IOC_OP_TYPE_16BIT_TO_8BIT,
        .coeff_16to8 = {(IVE_IOC_MODE_16_TO_8)ctrl->enMode, ctrl->u16Denominator, ctrl->u8Numerator, ctrl->s8Bias}};

    return run_pixels(mve, &config, "MI_MVE_16BitTo8Bit_Acc", src, NULL, dst, ctrl->enMode <= MVE_16BIT_TO_8BIT_MODE_U16_TO_U8);
}

MI_RET mve_ive_map(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_MAP_LUT_MEM_S *map, MVE_DST_IMAGE_S *dst)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_MAP};
    MI_RET ret = MI_MVE_RET_INVALID_PARAMETER;

    if (mve_enter(mve, "MI_MVE_Map_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
        ALGO_ERR("Src/Dst format incompatible.\n");
    else
    {
        set_images(&config.input, NULL, src);
        set_images(&config.output, dst, NULL);
        memcpy(config.coeff_map.map, map->au8Map, sizeof(config.coeff_map.map));
        ret = run(mve, &config);
    }
    return ret ? mve_fail(mve, "MI_MVE_Map_Acc", ret) : MI_RET_SUCCESS;
}

MI_RET mve_ive_hist(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_MEM_INFO_S *dst)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_HISTOGRAM, .output = {IVE_IOC_IMAGE_FORMAT_B8C1, 1, 1}};
    MI_RET ret;

    if (mve_enter(mve, "MI_MVE_Hist_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    set_images(&config.input, src, NULL);
    set_plane(&config.output, 0, dst->pu32PhyAddr, dst->u32Size);
    ret = run(mve, &config);
    return ret ? mve_fail(mve, "MI_MVE_Hist_Acc", ret) : MI_RET_SUCCESS;
}

MI_RET mve_ive_integ(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_INTEG_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_INTEGRAL, .coeff_integral = {(IVE_IOC_MODE_INTEGRAL)ctrl->enOutCtrl}};

    return run_pixels(mve, &config, "MI_MVE_Integ_Acc", src, NULL, dst, ctrl->enOutCtrl <= MVE_INTEG_OUT_CTRL_SQSUM);
}

MI_RET mve_ive_sad(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *sad, MVE_DST_IMAGE_S *thresh, MVE_SAD_CTRL_S *ctrl)
{
    ive_ioc_config config = {
        .op_type = IVE_IOC_OP_TYPE_SAD,
        .coeff_sad = {(IVE_IOC_MODE_SAD_BLOCK)ctrl->enMode, (IVE_IOC_MODE_SAD_OUT)ctrl->enOutCtrl, ctrl->u16Thr, ctrl->u8MinVal, ctrl->u8MaxVal}};
    MI_RET ret = MI_MVE_RET_INVALID_PARAMETER;

    if (mve_enter(mve, "MI_MVE_SAD_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    set_images(&config.input, src1, src2);
    if (ctrl->enOutCtrl == MVE_SAD_OUT_CTRL_THRESH)
        set_images(&config.output, thresh, NULL);
    else
        set_images(&config.output, sad, thresh);
    if (ctrl->enMode > MVE_SAD_MODE_MB_16X16)
        ALGO_ERR("Incorrect block mode 0x%X\n", ctrl->enMode);
    else
        ret = run(mve, &config);
    return ret ? mve_fail(mve, "MI_MVE_SAD_Acc", ret) : MI_RET_SUCCESS;
}

MI_RET mve_ive_ncc(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_NCC_DST_MEM_S *dst)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_NCC, .coeff_ncc = (ive_ioc_coeff_ncc *)dst};
    MI_RET ret = MI_MVE_RET_INVALID_PARAMETER;

    if (mve_enter(mve, "MI_MVE_NCC_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src1, src2))
        ALGO_ERR("Src/Dst format incompatible.\n");
    else
    {
        set_images(&config.input, src1, src2);
        set_images(&config.output, src1, NULL);
        ret = run(mve, &config);
        if (ret)
            ALGO_ERR("startup_hw_accelerator() return error %d\n", ret);
    }
    return ret ? mve_fail(mve, "MI_MVE_NCC_Acc", ret) : MI_RET_SUCCESS;
}

MI_RET mve_ive_lbp(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_LBP_CTRL_S *ctrl)
{
    ive_ioc_config config = {.op_type = IVE_IOC_OP_TYPE_LBP, .coeff_lbp = {(IVE_IOC_MODE_LBP)ctrl->enMode}};
    MI_RET ret = MI_MVE_RET_INVALID_PARAMETER;

    if (mve_enter(mve, "MI_MVE_LBP_Acc"))
        return MI_MVE_RET_INIT_ERROR;
    if (!mve_same_size(src, dst))
        ALGO_ERR("Src/Dst format incompatible.\n");
    else if (ctrl->enMode > MVE_LBP_CMP_MODE_ABS)
        ALGO_ERR("Unsupport mode.\n");
    else
    {
        set_images(&config.input, src, NULL);
        set_images(&config.output, dst, NULL);
        config.coeff_lbp.thresh = ctrl->enMode == MVE_LBP_CMP_MODE_NORMAL ? (U16)ctrl->un8BitThr.s8Val : ctrl->un8BitThr.u8Val;
        ret = run(mve, &config);
    }
    return ret ? mve_fail(mve, "MI_MVE_LBP_Acc", ret) : mve_border(dst, 3);
}
