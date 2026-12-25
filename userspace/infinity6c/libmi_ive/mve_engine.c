#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <string.h>
#include <unistd.h>

#include "cpu.h"
#include "mve_engine.h"
#include "mve_ioctl.h"

#define IVE_DEVICE         "/dev/mstar_ive0"
#define CHIP_ID_INFINITY6C 249
#define ENGINE_TIMEOUT_MS 5000
#define ENGINE_EVENTS     (POLLIN | POLLRDNORM)
#define WEIGHT_ONE        0x10000
#define LBP_MAX_SHIFT     7
#define LBP_SHIFT_OFFSET  2
#define BORDER_KERNEL_3X3 3
#define BORDER_KERNEL_5X5 5

struct csc_matrices
{
    struct ive_ioc_csc packed;
    struct ive_ioc_csc yuv420sp;
    struct ive_ioc_csc yuv420sp_nv21;
};

#define FULL_RANGE {{0, 255}, {0, 255}, {0, 255}}

static const struct csc_matrices yuv_to_rgb = {
    {{0x000, 0x1c5, 0x100, 0xf49, 0xfa8, 0x100, 0x167, 0x000, 0x100}, {0xf1d, 0x087, 0xf4d}, FULL_RANGE},
    {{0x100, 0x000, 0x1c5, 0x100, 0xf49, 0xfa8, 0x100, 0x167, 0x000}, {0xf1d, 0x087, 0xf4d}, FULL_RANGE},
    {{0x100, 0x1c5, 0x000, 0x100, 0xfa8, 0xf49, 0x100, 0x000, 0x167}, {0xf1d, 0x087, 0xf4d}, FULL_RANGE},
};

static const struct csc_matrices yuv_to_bgr = {
    {{0x167, 0x000, 0x100, 0xf49, 0xfa8, 0x100, 0x000, 0x1c5, 0x100}, {0xf4d, 0x087, 0xf1d}, FULL_RANGE},
    {{0x100, 0x167, 0x000, 0x100, 0xf49, 0xfa8, 0x100, 0x000, 0x1c5}, {0xf4d, 0x087, 0xf1d}, FULL_RANGE},
    {{0x100, 0x000, 0x167, 0x100, 0xfa8, 0xf49, 0x100, 0x1c5, 0x000}, {0xf4d, 0x087, 0xf1d}, FULL_RANGE},
};

static const struct csc_matrices rgb_to_yuv = {
    {{0xfeb, 0xf95, 0x080, 0x080, 0xfab, 0xfd5, 0x01d, 0x096, 0x04d}, {0x080, 0x080, 0x000}, FULL_RANGE},
    {{0x01d, 0x096, 0x04d, 0xfeb, 0xf95, 0x080, 0x080, 0xfab, 0xfd5}, {0x000, 0x080, 0x080}, FULL_RANGE},
    {{0x01d, 0x096, 0x04d, 0x080, 0xfab, 0xfd5, 0xfeb, 0xf95, 0x080}, {0x000, 0x080, 0x080}, FULL_RANGE},
};

static const struct csc_matrices bgr_to_yuv = {
    {{0x080, 0xf95, 0xfeb, 0xfd5, 0xfab, 0x080, 0x04d, 0x096, 0x01d}, {0x080, 0x080, 0x000}, FULL_RANGE},
    {{0x04d, 0x096, 0x01d, 0x080, 0xf95, 0xfeb, 0xfd5, 0xfab, 0x080}, {0x000, 0x080, 0x080}, FULL_RANGE},
    {{0x04d, 0x096, 0x01d, 0xfd5, 0xfab, 0x080, 0x080, 0xf95, 0xfeb}, {0x000, 0x080, 0x080}, FULL_RANGE},
};

static const char *ioctl_error(int error)
{
    switch (error)
    {
        case IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT:
            return "input and output size differ";
        case IVE_IOC_ERROR_IMG_TOO_SMALL:
            return "image too small";
        case IVE_IOC_ERROR_PROC_CONFIG:
            return "incorrect configuration";
        case IVE_IOC_ERROR_BUSY:
            return "engine is busy";
        case IVE_IOC_ERROR_MEMORY_FAILURE:
            return "memory access failure";
        case IVE_IOC_ERROR_CLK:
            return "can't enable the engine";
        default:
            return "unknown error";
    }
}

int CamOsChipId(void);

MI_S32 mve_engine_open(struct mve_handle *mve)
{
    MI_S32 ret;

    if (CamOsChipId() != CHIP_ID_INFINITY6C)
    {
        MVE_LOG("this chip is not supported");
        return MVE_ERR_NOT_SUPPORTED;
    }
    mve->fd = open(IVE_DEVICE, O_RDWR);
    if (mve->fd < 0)
    {
        MVE_LOG("can't open " IVE_DEVICE);
        return MVE_ERR_DEVICE;
    }
    ret = MI_MVE_AllocateBuffer(mve, &mve->work, MVE_WORK_SIZE, "IVEWorkBuff", MVE_CONTIGUOUS);
    if (ret)
        close(mve->fd);
    return ret;
}

void mve_engine_close(struct mve_handle *mve)
{
    MI_MVE_FreeBuffer(mve, &mve->work);
    close(mve->fd);
}

static MI_S32 reserve_engine(struct mve_handle *mve)
{
    int idle = 0;

    if (__atomic_compare_exchange_n(&mve->busy, &idle, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
        return MVE_OK;
    return MVE_ERR_BUSY;
}

static void release_engine(struct mve_handle *mve)
{
    __atomic_store_n(&mve->busy, 0, __ATOMIC_RELEASE);
}

static MI_S32 wait_engine(struct mve_handle *mve)
{
    struct pollfd pfd = {.fd = mve->fd, .events = ENGINE_EVENTS};
    int           ret;

    do
        ret = poll(&pfd, 1, ENGINE_TIMEOUT_MS);
    while (ret < 0 && errno == EINTR);

    if (ret < 0)
    {
        MVE_LOG("engine poll error");
        return MVE_ERR_DEVICE;
    }
    if (ret == 0)
    {
        MVE_LOG("engine timeout");
        return MVE_ERR_TIMEOUT;
    }
    if (!(pfd.revents & ENGINE_EVENTS))
    {
        MVE_LOG("unexpected engine event 0x%x", pfd.revents);
        return MVE_ERR_DEVICE;
    }
    return MVE_OK;
}

static MI_S32 run_reserved(struct mve_handle *mve, struct ive_ioc_config *config)
{
    int ret = ioctl(mve->fd, IVE_IOC_PROCESS, config);

    if (ret)
    {
        MVE_LOG("engine refused operation %u: %d, %s", config->op, ret, ioctl_error(ret));
        return MVE_ERR_DEVICE;
    }
    return wait_engine(mve);
}

static MI_S32 run(struct mve_handle *mve, struct ive_ioc_config *config)
{
    MI_S32 ret = reserve_engine(mve);

    if (ret)
        return ret;
    ret = run_reserved(mve, config);
    release_engine(mve);
    return ret;
}

static MI_S32 fill_border(struct mve_handle *mve, MI_IVE_Image_t *image, int kernel)
{
    MI_S32 ret;

    if (mve->padding != MVE_PADDING_ZERO && mve->padding != MVE_PADDING_COPY)
        return MVE_OK;

    image->u16Reserved = MVE_OWNER_ENGINE;
    mve_image_to_cpu(image);
    ret                = mve_cpu_border(image, kernel, mve->padding);
    image->u16Reserved = MVE_OWNER_CPU;
    mve_image_to_engine(image);
    image->u16Reserved = MVE_OWNER_ENGINE;
    return ret;
}

static MI_S32 run_with_border(struct mve_handle *mve, struct ive_ioc_config *config, MI_IVE_Image_t *dst, int kernel)
{
    MI_S32 ret = run(mve, config);

    return ret ? ret : fill_border(mve, dst, kernel);
}

static void init_config(struct ive_ioc_config *config, enum ive_ioc_op op)
{
    memset(config, 0, sizeof(*config));
    config->op = op;
}

static int describe_image(struct ive_ioc_image *ioc, const MI_IVE_Image_t *image)
{
    switch (image->eType)
    {
        case E_MI_IVE_IMAGE_TYPE_U8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C1:
            ioc->format = IVE_IOC_FORMAT_B8C1;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21:
            ioc->format = IVE_IOC_FORMAT_YUV420SP;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
            ioc->format = IVE_IOC_FORMAT_YUV422SP;
            break;
        case E_MI_IVE_IMAGE_TYPE_S16C1:
        case E_MI_IVE_IMAGE_TYPE_U16C1:
            ioc->format = IVE_IOC_FORMAT_B16C1;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
            ioc->format = IVE_IOC_FORMAT_B8C3_PACKED;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            ioc->format = IVE_IOC_FORMAT_B8C3_PLANAR;
            break;
        case E_MI_IVE_IMAGE_TYPE_S32C1:
        case E_MI_IVE_IMAGE_TYPE_U32C1:
            ioc->format = IVE_IOC_FORMAT_B32C1;
            break;
        case E_MI_IVE_IMAGE_TYPE_S64C1:
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            ioc->format = IVE_IOC_FORMAT_B64C1;
            break;
        default:
            MVE_LOG("the engine does not support image type %d", image->eType);
            return 0;
    }
    ioc->width  = image->u16Width;
    ioc->height = image->u16Height;
    return 1;
}

static void set_plane(struct ive_ioc_image *ioc, int plane, MI_PHY address, MI_U16 stride)
{
    ioc->address[plane] = address;
    ioc->stride[plane]  = stride;
}

static void set_image(struct ive_ioc_image *ioc, const MI_IVE_Image_t *image)
{
    int i;

    if (!describe_image(ioc, image))
        return;
    for (i = 0; i < MVE_IMAGE_PLANES; i++)
        set_plane(ioc, i, image->aphyPhyAddr[i], image->azu16Stride[i]);
}

static void set_images(struct ive_ioc_image *ioc, const MI_IVE_Image_t *image0, const MI_IVE_Image_t *image1,
                       const MI_IVE_Image_t *image2)
{
    const MI_IVE_Image_t *images[MVE_IMAGE_PLANES] = {image0, image1, image2};
    int                   described                 = 0;
    int                   i;

    for (i = 0; i < MVE_IMAGE_PLANES; i++)
    {
        if (!images[i])
            continue;
        set_plane(ioc, i, images[i]->aphyPhyAddr[0], images[i]->azu16Stride[0]);
        if (!described)
            describe_image(ioc, images[i]);
        described = 1;
    }
}

static void set_buffers(struct ive_ioc_image *ioc, const MI_IVE_MemInfo_t *buffer0, const MI_IVE_MemInfo_t *buffer1)
{
    ioc->width  = 1;
    ioc->height = 1;
    set_plane(ioc, 0, buffer0->phyPhyAddr, buffer0->u32Size);
    if (buffer1)
        set_plane(ioc, 1, buffer1->phyPhyAddr, buffer1->u32Size);
}

static MI_S32 size_mismatch(MI_S32 error)
{
    MVE_LOG("image sizes differ");
    return error;
}

static MI_S32 bad_mode(int mode)
{
    MVE_LOG("mode %d is not supported", mode);
    return MVE_ERR_ILLEGAL_PARAM;
}

MI_S32 mve_engine_filter(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_FilterCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_FILTER);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_NOT_SUPPORTED);

    set_image(&config.input, src);
    set_image(&config.output, dst);
    memcpy(config.filter.mask, ctrl->as8Mask, sizeof(config.filter.mask));
    config.filter.shift = ctrl->u8Norm;
    return run_with_border(mve, &config, dst, BORDER_KERNEL_5X5);
}

static const struct ive_ioc_csc *select_matrix(const struct csc_matrices *matrices, MI_IVE_ImageType_e type)
{
    switch (type)
    {
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            return &matrices->packed;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
            return &matrices->yuv420sp;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21:
            return &matrices->yuv420sp_nv21;
        default:
            return NULL;
    }
}

static const struct ive_ioc_csc *find_matrix(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, MI_IVE_CscMode_e mode)
{
    switch (mode)
    {
        case E_MI_IVE_CSC_MODE_PIC_BT601_YUV2RGB:
        case E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2RGB:
            return select_matrix(&yuv_to_rgb, src->eType);
        case E_MI_IVE_CSC_MODE_PIC_BT601_YUV2BGR:
        case E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2BGR:
            return select_matrix(&yuv_to_bgr, src->eType);
        case E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV:
        case E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV_NV21:
            return select_matrix(&rgb_to_yuv, dst->eType);
        case E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV:
        case E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV_NV21:
            return select_matrix(&bgr_to_yuv, dst->eType);
        default:
            return NULL;
    }
}

static int yuv420sp_mode_ok(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, MI_IVE_CscMode_e mode)
{
    if (src->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP && mode != E_MI_IVE_CSC_MODE_PIC_BT601_YUV2RGB
        && mode != E_MI_IVE_CSC_MODE_PIC_BT601_YUV2BGR)
        return 0;
    if (src->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21 && mode != E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2RGB
        && mode != E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2BGR)
        return 0;
    if (dst->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP && mode != E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV
        && mode != E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV)
        return 0;
    if (dst->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21 && mode != E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV_NV21
        && mode != E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV_NV21)
        return 0;
    return 1;
}

static MI_S32 set_csc(struct ive_ioc_csc *csc, const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst, MI_IVE_CscMode_e mode)
{
    const struct ive_ioc_csc *matrix = find_matrix(src, dst, mode);

    if (!matrix || !yuv420sp_mode_ok(src, dst, mode))
    {
        MVE_LOG("colour conversion mode %d does not fit image types %d and %d", mode, src->eType, dst->eType);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    *csc = *matrix;
    return MVE_OK;
}

MI_S32 mve_engine_csc(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_CscCtrl_t *ctrl)
{
    struct ive_ioc_config config;
    MI_S32                ret;

    init_config(&config, IVE_IOC_OP_CSC);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_NOT_SUPPORTED);

    set_image(&config.input, src);
    set_image(&config.output, dst);
    ret = set_csc(&config.csc, src, dst, ctrl->eMode);
    return ret ? ret : run(mve, &config);
}

MI_S32 mve_engine_filter_and_csc(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                 const MI_IVE_FilterAndCscCtrl_t *ctrl)
{
    struct ive_ioc_config config;
    MI_S32                ret;

    init_config(&config, IVE_IOC_OP_FILTER_AND_CSC);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_NOT_SUPPORTED);

    set_image(&config.input, src);
    set_image(&config.output, dst);
    memcpy(config.filter_and_csc.filter.mask, ctrl->as8Mask, sizeof(config.filter_and_csc.filter.mask));
    config.filter_and_csc.filter.shift = ctrl->u8Norm;
    ret                                = set_csc(&config.filter_and_csc.csc, src, dst, ctrl->eMode);
    return ret ? ret : run_with_border(mve, &config, dst, BORDER_KERNEL_5X5);
}

MI_S32 mve_engine_sobel(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *hor, MI_IVE_Image_t *ver,
                        const MI_IVE_SobelCtrl_t *ctrl)
{
    struct ive_ioc_config config;
    MI_S32                ret;

    init_config(&config, IVE_IOC_OP_SOBEL);
    set_images(&config.input, src, NULL, NULL);
    config.sobel.mode = ctrl->eOutCtrl;
    memcpy(config.sobel.mask, ctrl->as8Mask, sizeof(config.sobel.mask));

    switch (ctrl->eOutCtrl)
    {
        case E_MI_IVE_SOBEL_OUT_CTRL_BOTH:
            set_images(&config.output, hor, ver, NULL);
            ret = run_with_border(mve, &config, hor, BORDER_KERNEL_5X5);
            return ret ? ret : fill_border(mve, ver, BORDER_KERNEL_5X5);
        case E_MI_IVE_SOBEL_OUT_CTRL_HOR:
            set_images(&config.output, hor, NULL, NULL);
            return run_with_border(mve, &config, hor, BORDER_KERNEL_5X5);
        case E_MI_IVE_SOBEL_OUT_CTRL_VER:
            set_images(&config.output, ver, NULL, NULL);
            return run_with_border(mve, &config, ver, BORDER_KERNEL_5X5);
        default:
            return bad_mode(ctrl->eOutCtrl);
    }
}

MI_S32 mve_engine_mag_and_ang(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *mag, MI_IVE_Image_t *ang,
                              const MI_IVE_MagAndAngCtrl_t *ctrl)
{
    struct ive_ioc_config config;
    MI_S32                ret;

    init_config(&config, IVE_IOC_OP_MAG_AND_ANG);
    set_images(&config.input, src, NULL, NULL);
    set_images(&config.output, mag, ang, NULL);
    config.mag_and_ang.mode   = ctrl->eOutCtrl;
    config.mag_and_ang.thresh = ctrl->u16Thr;
    memcpy(config.mag_and_ang.mask, ctrl->as8Mask, sizeof(config.mag_and_ang.mask));

    ret = run_with_border(mve, &config, mag, BORDER_KERNEL_5X5);
    if (!ret && ctrl->eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
        ret = fill_border(mve, ang, BORDER_KERNEL_5X5);
    return ret;
}

MI_S32 mve_engine_ord_stat_filter(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                  const MI_IVE_OrdStatFilter_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_ORD_STAT_FILTER);

    if (!mve_same_size(src, dst) || src->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || dst->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);
    if (ctrl->eMode >= E_MI_IVE_ORD_STAT_FILTER_MODE_ENUM_MAX)
        return bad_mode(ctrl->eMode);

    set_images(&config.input, src, NULL, NULL);
    set_images(&config.output, dst, NULL, NULL);
    config.ord_stat_filter.mode = ctrl->eMode;
    return run_with_border(mve, &config, dst, BORDER_KERNEL_3X3);
}

static int find_bernsen_mode(const MVE_IVE_BernsenCtrl_t *ctrl)
{
    if (ctrl->enMode == E_MI_IVE_BERNSEN_MODE_NORMAL && ctrl->u8WinSize == 3)
        return IVE_IOC_BERNSEN_NORMAL_3X3;
    if (ctrl->enMode == E_MI_IVE_BERNSEN_MODE_NORMAL && ctrl->u8WinSize == 5)
        return IVE_IOC_BERNSEN_NORMAL_5X5;
    if (ctrl->enMode == E_MI_IVE_BERNSEN_MODE_THRESH && ctrl->u8WinSize == 3)
        return IVE_IOC_BERNSEN_THRESH_3X3;
    if (ctrl->enMode == E_MI_IVE_BERNSEN_MODE_THRESH && ctrl->u8WinSize == 5)
        return IVE_IOC_BERNSEN_THRESH_5X5;
    return -1;
}

MI_S32 mve_engine_bernsen(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                          const MVE_IVE_BernsenCtrl_t *ctrl)
{
    struct ive_ioc_config config;
    int                   mode = find_bernsen_mode(ctrl);

    init_config(&config, IVE_IOC_OP_BERNSEN);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_NOT_SUPPORTED);
    if (mode < 0)
    {
        MVE_LOG("bernsen mode %d with window %u is not supported", ctrl->enMode, ctrl->u8WinSize);
        return MVE_ERR_NOT_SUPPORTED;
    }

    set_image(&config.input, src);
    set_image(&config.output, dst);
    config.bernsen.mode   = mode;
    config.bernsen.thresh = ctrl->u8Thr;
    return run_with_border(mve, &config, dst, BORDER_KERNEL_5X5);
}

static MI_S32 run_morph(struct mve_handle *mve, enum ive_ioc_op op, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                        const MI_U8 mask[MI_IVE_MASK_SIZE_5X5])
{
    struct ive_ioc_config config;
    int                   i;

    init_config(&config, op);

    if (!mve_same_size(src, dst) || src->eType != dst->eType)
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);

    for (i = 0; i < MI_IVE_MASK_SIZE_5X5; i++)
    {
        if (mask[i] != 0 && mask[i] != 255)
        {
            MVE_LOG("mask values must be 0 or 255");
            return MVE_ERR_ILLEGAL_PARAM;
        }
        config.morph.mask[i] = mask[i];
    }

    set_images(&config.input, src, NULL, NULL);
    set_images(&config.output, dst, NULL, NULL);
    return run_with_border(mve, &config, dst, BORDER_KERNEL_5X5);
}

MI_S32 mve_engine_dilate(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_DilateCtrl_t *ctrl)
{
    return run_morph(mve, IVE_IOC_OP_DILATE, src, dst, ctrl->au8Mask);
}

MI_S32 mve_engine_erode(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_ErodeCtrl_t *ctrl)
{
    return run_morph(mve, IVE_IOC_OP_ERODE, src, dst, ctrl->au8Mask);
}

MI_S32 mve_engine_thresh(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_ThreshCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_THRESH);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);
    if (ctrl->eMode >= E_MI_IVE_THRESH_MODE_MAX)
        return bad_mode(ctrl->eMode);

    set_images(&config.input, src, NULL, NULL);
    set_images(&config.output, dst, NULL, NULL);
    config.thresh.mode = ctrl->eMode;
    config.thresh.low  = ctrl->u8LowThr;
    config.thresh.high = ctrl->u8HighThr;
    config.thresh.min  = ctrl->u8MinVal;
    config.thresh.mid  = ctrl->u8MidVal;
    config.thresh.max  = ctrl->u8MaxVal;
    return run(mve, &config);
}

MI_S32 mve_engine_thresh_s16(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                             const MI_IVE_ThreshS16Ctrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_THRESH_S16);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);
    if (ctrl->eMode >= E_MI_IVE_THRESH_S16_MODE_MAX)
        return bad_mode(ctrl->eMode);

    set_images(&config.input, src, NULL, NULL);
    set_images(&config.output, dst, NULL, NULL);
    config.thresh.mode = ctrl->eMode;
    config.thresh.low  = ctrl->s16LowThr;
    config.thresh.high = ctrl->s16HighThr;
    config.thresh.min  = ctrl->un8MinVal.u8Val;
    config.thresh.mid  = ctrl->un8MidVal.u8Val;
    config.thresh.max  = ctrl->un8MaxVal.u8Val;
    return run(mve, &config);
}

MI_S32 mve_engine_thresh_u16(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                             const MI_IVE_ThreshU16Ctrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_THRESH_U16);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);
    if (ctrl->eMode >= E_MI_IVE_THRESH_U16_MODE_MAX)
        return bad_mode(ctrl->eMode);

    set_images(&config.input, src, NULL, NULL);
    set_images(&config.output, dst, NULL, NULL);
    config.thresh.mode = ctrl->eMode;
    config.thresh.low  = ctrl->u16LowThr;
    config.thresh.high = ctrl->u16HighThr;
    config.thresh.min  = ctrl->u8MinVal;
    config.thresh.mid  = ctrl->u8MidVal;
    config.thresh.max  = ctrl->u8MaxVal;
    return run(mve, &config);
}

static MI_S32 run_two_sources(struct mve_handle *mve, struct ive_ioc_config *config, MI_IVE_Image_t *src1,
                              MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    if (!mve_same_size(src1, dst) || !mve_same_size(src2, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);

    set_images(&config->input, src1, src2, NULL);
    set_images(&config->output, dst, NULL, NULL);
    return run(mve, config);
}

MI_S32 mve_engine_and(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_AND);
    return run_two_sources(mve, &config, src1, src2, dst);
}

MI_S32 mve_engine_or(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_OR);
    return run_two_sources(mve, &config, src1, src2, dst);
}

MI_S32 mve_engine_xor(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_XOR);
    return run_two_sources(mve, &config, src1, src2, dst);
}

MI_S32 mve_engine_add(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_AddCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_ADD);

    if (ctrl->u0q16X + ctrl->u0q16Y != WEIGHT_ONE)
    {
        MVE_LOG("the sum of both weights must be 65536");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (src1->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
    {
        MVE_LOG("the engine adds only 8 bit images");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (ctrl->eMode >= E_MI_IVE_ADD_MODE_MAX)
        return bad_mode(ctrl->eMode);

    config.add.mode     = ctrl->eMode;
    config.add.weight_x = ctrl->u0q16X;
    config.add.weight_y = ctrl->u0q16Y;
    return run_two_sources(mve, &config, src1, src2, dst);
}

MI_S32 mve_engine_sub(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_SubCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_SUB);

    if (ctrl->eMode >= E_MI_IVE_SUB_MODE_MAX)
        return bad_mode(ctrl->eMode);

    config.sub.mode = ctrl->eMode;
    return run_two_sources(mve, &config, src1, src2, dst);
}

MI_S32 mve_engine_16bit_to_8bit(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                const MI_IVE_16bitTo8BitCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_16BIT_TO_8BIT);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);
    if (ctrl->eMode >= E_MI_IVE_16BIT_TO_8BIT_MODE_MAX)
        return bad_mode(ctrl->eMode);

    set_images(&config.input, src, NULL, NULL);
    set_images(&config.output, dst, NULL, NULL);
    config.to_8bit.mode        = ctrl->eMode;
    config.to_8bit.denominator = ctrl->u16Denominator;
    config.to_8bit.numerator   = ctrl->u8Numerator;
    config.to_8bit.bias        = ctrl->s8Bias;
    return run(mve, &config);
}

MI_S32 mve_engine_map(struct mve_handle *mve, MI_IVE_Image_t *src, const MI_U8 *table, MI_IVE_Image_t *dst)
{
    struct ive_ioc_config config;
    MI_S32                ret;

    init_config(&config, IVE_IOC_OP_MAP);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);

    ret = reserve_engine(mve);
    if (ret)
        return ret;

    set_images(&config.input, NULL, src, NULL);
    set_images(&config.output, dst, NULL, NULL);
    memcpy(mve->work.pu8VirAddr, table, MVE_MAP_SIZE);
    MI_SYS_FlushInvCache(mve->work.pu8VirAddr, MVE_MAP_SIZE);
    config.map.table = mve->work.phyPhyAddr;

    ret = run_reserved(mve, &config);
    release_engine(mve);
    return ret;
}

MI_S32 mve_engine_hist(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_MemInfo_t *dst)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_HISTOGRAM);
    set_images(&config.input, src, NULL, NULL);
    set_buffers(&config.output, dst, NULL);
    return run(mve, &config);
}

MI_S32 mve_engine_integ(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_IntegCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_INTEGRAL);

    if (!mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);
    if (ctrl->eOutCtrl >= E_MI_IVE_INTEG_OUT_CTRL_MAX)
        return bad_mode(ctrl->eOutCtrl);

    set_images(&config.input, src, NULL, NULL);
    set_images(&config.output, dst, NULL, NULL);
    config.integral.mode = ctrl->eOutCtrl;
    return run(mve, &config);
}

MI_S32 mve_engine_sad(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *sad,
                      MI_IVE_Image_t *thresh, const MI_IVE_SadCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_SAD);
    set_images(&config.input, src1, src2, NULL);
    if (ctrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_THRESH)
        set_images(&config.output, thresh, NULL, NULL);
    else
        set_images(&config.output, sad, thresh, NULL);
    config.sad.block_mode = ctrl->eMode;
    config.sad.out_mode   = ctrl->eOutCtrl;
    config.sad.thresh     = ctrl->u16Thr;
    config.sad.min        = ctrl->u8MinVal;
    config.sad.max        = ctrl->u8MaxVal;
    return run(mve, &config);
}

MI_S32 mve_engine_ncc(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_NccDstMem_t *result)
{
    struct ive_ioc_config config;
    MI_S32                ret;

    init_config(&config, IVE_IOC_OP_NCC);

    if (!mve_same_size(src1, src2))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);

    ret = reserve_engine(mve);
    if (ret)
        return ret;

    set_images(&config.input, src1, src2, NULL);
    set_images(&config.output, src1, NULL, NULL);
    config.ncc.result = mve->work.phyPhyAddr;

    ret = run_reserved(mve, &config);
    if (!ret)
    {
        const struct ive_ioc_ncc_result *sums = (const void *)mve->work.pu8VirAddr;

        MI_SYS_FlushInvCache(mve->work.pu8VirAddr, sizeof(*sums));
        result->u64Numerator = sums->numerator;
        result->u64QuadSum1  = sums->quad_sum1;
        result->u64QuadSum2  = sums->quad_sum2;
    }
    release_engine(mve);
    return ret;
}

static MI_U16 lbp_threshold(const MI_IVE_LbpCtrrl_t *ctrl)
{
    MI_U8 value = ctrl->un8BitThr.u8Val;

    switch (ctrl->eMode)
    {
        case E_MI_IVE_LBP_CMP_MODE_NORMAL:
            return ctrl->un8BitThr.s8Val;
        case E_MI_IVE_LBP_CMP_MODE_ABS_MUL:
            return (value > LBP_MAX_SHIFT ? LBP_MAX_SHIFT : value) + LBP_SHIFT_OFFSET;
        default:
            return value;
    }
}

MI_S32 mve_engine_lbp(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_LbpCtrrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_LBP);

    if (!mve_same_size(src1, dst) || (ctrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2 && !mve_same_size(src2, dst)))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);
    if (ctrl->eMode >= E_MI_IVE_LBP_CMP_MODE_MAX)
        return bad_mode(ctrl->eMode);

    set_images(&config.input, src1, src2, NULL);
    set_images(&config.output, dst, NULL, NULL);
    config.lbp.mode     = ctrl->eMode;
    config.lbp.channels = ctrl->chMode;
    config.lbp.thresh   = lbp_threshold(ctrl);
    return run_with_border(mve, &config, dst, BORDER_KERNEL_3X3);
}

MI_S32 mve_engine_bat(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_MemInfo_t *hor, MI_IVE_MemInfo_t *ver,
                      const MVE_IVE_BatCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_BAT);

    if (hor->u32Size < src->u16Height || ver->u32Size < src->u16Width)
    {
        MVE_LOG("the result buffers are too small");
        return MVE_ERR_ILLEGAL_PARAM;
    }

    set_images(&config.input, src, NULL, NULL);
    set_buffers(&config.output, hor, ver);
    config.bat.hor_times = ctrl->u16HorTimes;
    config.bat.ver_times = ctrl->u16VerTimes;
    return run(mve, &config);
}

MI_S32 mve_engine_adp_thresh(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *integ, MI_IVE_Image_t *dst,
                             const MVE_IVE_AdpThreshCtrl_t *ctrl)
{
    struct ive_ioc_config config;
    MI_IVE_Image_t        window = *integ;

    init_config(&config, IVE_IOC_OP_ADP_THRESH);

    if (!mve_same_size(src, integ) || !mve_same_size(src, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);

    window.aphyPhyAddr[0] += integ->azu16Stride[0] * ctrl->u8HalfMasky * sizeof(MI_U32);
    set_images(&config.input, integ, &window, src);
    set_images(&config.output, dst, NULL, NULL);
    config.adp_thresh.rate        = ctrl->u8RateThr;
    config.adp_thresh.half_mask_x = ctrl->u8HalfMaskx;
    config.adp_thresh.half_mask_y = ctrl->u8HalfMasky;
    config.adp_thresh.offset      = ctrl->s8Offset;
    config.adp_thresh.value       = ctrl->u8ValueThr;
    return run(mve, &config);
}

static int matrix_images_ok(MI_IVE_Image_t *const src[MVE_IMAGE_PLANES], MI_IVE_Image_t *const dst[MVE_IMAGE_PLANES],
                            int count)
{
    int i;

    if (src[0]->azu16Stride[0] < src[0]->u16Width || dst[0]->azu16Stride[0] < dst[0]->u16Width)
        return 0;
    for (i = 0; i < count; i++)
    {
        if (!mve_same_size(src[i], src[0]) || !mve_same_size(dst[i], src[0]))
            return 0;
        if (src[i]->azu16Stride[0] != src[0]->azu16Stride[0] || dst[i]->azu16Stride[0] != dst[0]->azu16Stride[0])
            return 0;
    }
    return 1;
}

MI_S32 mve_engine_matrix_transform(struct mve_handle *mve, MI_IVE_Image_t *const src[MVE_IMAGE_PLANES],
                                   MI_IVE_Image_t *const dst[MVE_IMAGE_PLANES], const MI_IVE_MatrTranfCtrl_t *ctrl)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_MATRIX_TRANSFORM);

    if (ctrl->enMode >= E_MI_IVE_MATRIX_TRANSFORM_TYPE_MAX)
        return bad_mode(ctrl->enMode);
    if (ctrl->enCtrlMode >= E_MI_IVE_MATRIX_TRANSFORM_CTRL_MAX)
        return bad_mode(ctrl->enCtrlMode);
    if (!matrix_images_ok(src, dst, ctrl->enMode + 1))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);

    set_images(&config.input, src[0], src[1], src[2]);
    set_images(&config.output, dst[0], dst[1], dst[2]);
    config.matrix.channels = ctrl->enMode;
    config.matrix.mode     = ctrl->enCtrlMode;
    memcpy(config.matrix.matrix, ctrl->s32MatrixArray, sizeof(config.matrix.matrix));
    return run(mve, &config);
}

MI_S32 mve_engine_image_dot(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_IMAGE_DOT);
    return run_two_sources(mve, &config, src1, src2, dst);
}

static MI_S32 blend_plane(struct mve_handle *mve, const MI_IVE_Image_t *src1, const MI_IVE_Image_t *src2,
                          const MI_IVE_Image_t *alpha, const MI_IVE_Image_t *dst, int plane)
{
    struct ive_ioc_config config;

    init_config(&config, IVE_IOC_OP_ALPHA_BLENDING);
    config.input.width   = src1->u16Width;
    config.input.height  = src1->u16Height;
    config.output.width  = dst->u16Width;
    config.output.height = dst->u16Height;
    set_plane(&config.input, 0, src1->aphyPhyAddr[plane], src1->azu16Stride[plane]);
    set_plane(&config.input, 1, src2->aphyPhyAddr[plane], src2->azu16Stride[plane]);
    set_plane(&config.input, 2, alpha->aphyPhyAddr[0], alpha->azu16Stride[0]);
    set_plane(&config.output, 0, dst->aphyPhyAddr[plane], dst->azu16Stride[plane]);
    return run(mve, &config);
}

MI_S32 mve_engine_alpha_blending(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2,
                                 MI_IVE_Image_t *alpha, MI_IVE_Image_t *dst)
{
    MI_S32 ret = MVE_ERR_ILLEGAL_PARAM;
    int    plane;

    if (!mve_same_size(src1, src2) || !mve_same_size(src1, alpha) || !mve_same_size(src1, dst))
        return size_mismatch(MVE_ERR_ILLEGAL_PARAM);
    if (src1->eType != src2->eType || src1->eType != dst->eType || src1->eType != alpha->eType)
    {
        MVE_LOG("image types differ");
        return MVE_ERR_ILLEGAL_PARAM;
    }

    for (plane = mve_image_planes(src1) - 1; plane >= 0; plane--)
    {
        ret = blend_plane(mve, src1, src2, alpha, dst, plane);
        if (ret)
            break;
    }
    return ret;
}
