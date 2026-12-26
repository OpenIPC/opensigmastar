#include <poll.h>

#include "cpu.h"
#include "mve_engine.h"
#include "ive_ioctl.h"

#define MI_MODULE_NAME "ive"
#include "mi_syscall.h"

#define MI_IVE_CREATE        _IOWR('i', 0, MI_IVE_CreateData_t)
#define MI_IVE_DESTROY       _IOW('i', 1, MI_IVE_HANDLE)
#define MI_IVE_GET_POLL_DATA _IOWR('i', 2, MI_IVE_GetPollData_t)
#define MI_IVE_RESET         _IOW('i', 3, MI_IVE_HANDLE)
#define MI_IVE_THRESH        _IOW('i', 12, MI_IVE_Wp_Thresh_t)
#define MI_IVE_AND           _IOW('i', 13, MI_IVE_Wp_And_t)
#define MI_IVE_SUB           _IOW('i', 14, MI_IVE_Wp_Sub_t)
#define MI_IVE_OR            _IOW('i', 15, MI_IVE_Wp_Or_t)
#define MI_IVE_THRESH_S16    _IOW('i', 18, MI_IVE_Wp_ThreshS16_t)
#define MI_IVE_THRESH_U16    _IOW('i', 19, MI_IVE_Wp_ThreshU16_t)
#define MI_IVE_ADD           _IOW('i', 23, MI_IVE_Wp_Add_t)
#define MI_IVE_XOR           _IOW('i', 24, MI_IVE_Wp_Xor_t)
#define MI_IVE_SAD           _IOW('i', 29, MI_IVE_Wp_Sad_t)

#define ENGINE_TIMEOUT_MS 5000
#define WEIGHT_ONE        0x10000
#define COUNT(array)      (int)(sizeof(array) / sizeof((array)[0]))

MI_MODULE_DEFINE()

static MI_S32 engine_result(MI_S32 error)
{
    if (error == MI_SUCCESS)
        return MVE_OK;
    MVE_LOG("engine error 0x%x", error);
    return error == MI_IVE_ERR_BUSY ? MVE_ERR_BUSY : MVE_ERR_DEVICE;
}

static MI_S32 create_channel(struct mve_handle *mve)
{
    MI_IVE_CreateData_t create = {0};
    MI_S32              ret    = MI_IVE_ERR_EXIST;

    for (create.hHandle = 0; create.hHandle < MI_IVE_HANDLE_MAX && ret == MI_IVE_ERR_EXIST; create.hHandle++)
    {
        ret = MI_SYSCALL(0, MI_IVE_CREATE, &create);
        if (ret == MI_SUCCESS)
        {
            mve->channel = create.hHandle;
            break;
        }
    }
    return engine_result(ret);
}

static MI_S32 mve_engine_open(struct mve_handle *mve)
{
    MI_IVE_GetPollData_t poll_data = {0};
    MI_S32               ret       = create_channel(mve);

    if (ret)
        return ret;

    mve->fd = open("/dev/mi_poll", O_RDWR | O_CLOEXEC);
    if (mve->fd < 0)
    {
        MVE_LOG("can't open /dev/mi_poll");
        goto destroy;
    }
    poll_data.hHandle = mve->channel;
    poll_data.s32Fd   = mve->fd;
    if (MI_SYSCALL(0, MI_IVE_GET_POLL_DATA, &poll_data) == MI_SUCCESS && !ioctl(mve->fd, 0, poll_data.pPrivateData))
        return MVE_OK;

    MVE_LOG("can't watch the engine");
    close(mve->fd);
destroy:
    MI_SYSCALL(0, MI_IVE_DESTROY, &mve->channel);
    return MVE_ERR_DEVICE;
}

static void mve_engine_close(struct mve_handle *mve)
{
    close(mve->fd);
    engine_result(MI_SYSCALL(0, MI_IVE_DESTROY, &mve->channel));
}

struct mve_handle *MI_MVE_Init(void)
{
    struct mve_handle *mve = calloc(1, sizeof(*mve));

    if (!mve)
        return NULL;

    mve->padding = MVE_PADDING_REPLICATE;
    if (mve_engine_open(mve))
    {
        free(mve);
        return NULL;
    }
    return mve;
}

MI_S32 MI_MVE_Uninit(struct mve_handle *mve)
{
    if (!mve)
        return MVE_ERR_NULL_HANDLE;

    mve_state_release(mve);
    mve_engine_close(mve);
    free(mve);
    return MVE_OK;
}

static MI_S32 wait_engine(struct mve_handle *mve)
{
    struct pollfd pfd = {.fd = mve->fd, .events = POLLIN};
    int           ret;

    do
        ret = poll(&pfd, 1, ENGINE_TIMEOUT_MS);
    while (ret < 0 && errno == EINTR);

    if (ret > 0 && (pfd.revents & POLLIN))
        return MVE_OK;
    MVE_LOG("%s", ret ? "engine poll error" : "engine timeout");
    engine_result(MI_SYSCALL(0, MI_IVE_RESET, &mve->channel));
    return ret ? MVE_ERR_DEVICE : MVE_ERR_TIMEOUT;
}

#define RUN(mve, request, arg)                                          \
    ({                                                                  \
        MI_S32 _ret = engine_result(MI_SYSCALL(0, request, arg));       \
        _ret ? _ret : wait_engine(mve);                                 \
    })

static int has_engine_format(const MI_IVE_Image_t *image)
{
    switch (image->eType)
    {
        case E_MI_IVE_IMAGE_TYPE_YUV420P:
        case E_MI_IVE_IMAGE_TYPE_YUV422P:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            return 0;
        default:
            return image->eType < E_MI_IVE_IMAGE_TYPE_MAX;
    }
}

static int fits_engine(MI_IVE_Image_t *const *images, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (!has_engine_format(images[i]) || images[i]->u16Height % 2)
            return 0;
    }
    return 1;
}

static void use_cpu(MI_IVE_Image_t *const *sources, int source_count, MI_IVE_Image_t *const *targets, int target_count)
{
    int i;

    for (i = 0; i < source_count; i++)
        mve_image_to_cpu(sources[i]);
    for (i = 0; i < target_count; i++)
    {
        if (targets[i])
            targets[i]->u16Reserved = MVE_OWNER_CPU;
    }
}

static void use_cpu_one(MI_IVE_Image_t *src, MI_IVE_Image_t *dst)
{
    use_cpu(&src, 1, &dst, 1);
}

static void use_cpu_two(MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    MI_IVE_Image_t *sources[] = {src1, src2};

    use_cpu(sources, COUNT(sources), &dst, 1);
}

static MI_S32 bad_argument(const char *reason)
{
    MVE_LOG("%s", reason);
    return MVE_ERR_ILLEGAL_PARAM;
}

MI_S32 mve_engine_thresh(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                         const MI_IVE_ThreshCtrl_t *ctrl)
{
    MI_IVE_Image_t *images[] = {src, dst};
    MI_IVE_Wp_Thresh_t wrapper = {.hHandle = mve->channel, .stSrc = *src, .stDst = *dst, .stThrCtrl = *ctrl};

    if (!fits_engine(images, COUNT(images)))
    {
        use_cpu_one(src, dst);
        return mve_cpu_thresh(mve, src, dst, (MI_IVE_ThreshCtrl_t *)ctrl);
    }
    if (!mve_same_size(src, dst))
        return bad_argument("image sizes differ");
    if (ctrl->eMode >= E_MI_IVE_THRESH_MODE_MAX)
        return bad_argument("mode is not supported");
    return RUN(mve, MI_IVE_THRESH, &wrapper);
}

MI_S32 mve_engine_thresh_s16(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                             const MI_IVE_ThreshS16Ctrl_t *ctrl)
{
    MI_IVE_Image_t *images[] = {src, dst};
    MI_IVE_Wp_ThreshS16_t wrapper = {.hHandle = mve->channel, .stSrc = *src, .stDst = *dst, .stThrS16Ctrl = *ctrl};

    if (!fits_engine(images, COUNT(images)))
    {
        use_cpu_one(src, dst);
        return mve_cpu_threshs16(mve, src, dst, (MI_IVE_ThreshS16Ctrl_t *)ctrl);
    }
    if (!mve_same_size(src, dst))
        return bad_argument("image sizes differ");
    if (ctrl->eMode >= E_MI_IVE_THRESH_S16_MODE_MAX)
        return bad_argument("mode is not supported");
    return RUN(mve, MI_IVE_THRESH_S16, &wrapper);
}

MI_S32 mve_engine_thresh_u16(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                             const MI_IVE_ThreshU16Ctrl_t *ctrl)
{
    MI_IVE_Image_t *images[] = {src, dst};
    MI_IVE_Wp_ThreshU16_t wrapper = {.hHandle = mve->channel, .stSrc = *src, .stDst = *dst, .stThrU16Ctrl = *ctrl};

    if (!fits_engine(images, COUNT(images)))
    {
        use_cpu_one(src, dst);
        return mve_cpu_threshu16(mve, src, dst, (MI_IVE_ThreshU16Ctrl_t *)ctrl);
    }
    if (!mve_same_size(src, dst))
        return bad_argument("image sizes differ");
    if (ctrl->eMode >= E_MI_IVE_THRESH_U16_MODE_MAX)
        return bad_argument("mode is not supported");
    return RUN(mve, MI_IVE_THRESH_U16, &wrapper);
}

MI_S32 mve_engine_and(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    MI_IVE_Image_t *images[] = {src1, src2, dst};
    MI_IVE_Wp_And_t wrapper = {.hHandle = mve->channel, .stSrc1 = *src1, .stSrc2 = *src2, .stDst = *dst};

    if (!fits_engine(images, COUNT(images)))
    {
        use_cpu_two(src1, src2, dst);
        return mve_cpu_and(mve, src1, src2, dst);
    }
    if (!mve_same_size(src1, dst) || !mve_same_size(src2, dst))
        return bad_argument("image sizes differ");
    return RUN(mve, MI_IVE_AND, &wrapper);
}

MI_S32 mve_engine_or(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    MI_IVE_Image_t *images[] = {src1, src2, dst};
    MI_IVE_Wp_Or_t wrapper = {.hHandle = mve->channel, .stSrc1 = *src1, .stSrc2 = *src2, .stDst = *dst};

    if (!fits_engine(images, COUNT(images)))
    {
        use_cpu_two(src1, src2, dst);
        return mve_cpu_or(mve, src1, src2, dst);
    }
    if (!mve_same_size(src1, dst) || !mve_same_size(src2, dst))
        return bad_argument("image sizes differ");
    return RUN(mve, MI_IVE_OR, &wrapper);
}

MI_S32 mve_engine_xor(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    MI_IVE_Image_t *images[] = {src1, src2, dst};
    MI_IVE_Wp_Xor_t wrapper = {.hHandle = mve->channel, .stSrc1 = *src1, .stSrc2 = *src2, .stDst = *dst};

    if (!fits_engine(images, COUNT(images)))
    {
        use_cpu_two(src1, src2, dst);
        return mve_cpu_xor(mve, src1, src2, dst);
    }
    if (!mve_same_size(src1, dst) || !mve_same_size(src2, dst))
        return bad_argument("image sizes differ");
    return RUN(mve, MI_IVE_XOR, &wrapper);
}

MI_S32 mve_engine_add(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_AddCtrl_t *ctrl)
{
    MI_IVE_Image_t *images[] = {src1, src2, dst};
    MI_IVE_Wp_Add_t wrapper = {.hHandle = mve->channel, .stSrc1 = *src1, .stSrc2 = *src2, .stDst = *dst, .stAddCtrl = *ctrl};

    if (!fits_engine(images, COUNT(images)))
    {
        use_cpu_two(src1, src2, dst);
        return mve_cpu_add(mve, src1, src2, dst, (MI_IVE_AddCtrl_t *)ctrl);
    }
    if (!mve_same_size(src1, dst) || !mve_same_size(src2, dst))
        return bad_argument("image sizes differ");
    if (ctrl->u0q16X + ctrl->u0q16Y != WEIGHT_ONE)
        return bad_argument("the sum of both weights must be 65536");
    if (src1->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return bad_argument("the engine adds only 8 bit images");
    if (ctrl->eMode >= E_MI_IVE_ADD_MODE_MAX)
        return bad_argument("mode is not supported");
    return RUN(mve, MI_IVE_ADD, &wrapper);
}

MI_S32 mve_engine_sub(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_SubCtrl_t *ctrl)
{
    MI_IVE_Image_t *images[] = {src1, src2, dst};
    MI_IVE_Wp_Sub_t wrapper = {.hHandle = mve->channel, .stSrc1 = *src1, .stSrc2 = *src2, .stDst = *dst, .stSubCtrl = *ctrl};

    if (!fits_engine(images, COUNT(images)))
    {
        use_cpu_two(src1, src2, dst);
        return mve_cpu_sub(mve, src1, src2, dst, (MI_IVE_SubCtrl_t *)ctrl);
    }
    if (!mve_same_size(src1, dst) || !mve_same_size(src2, dst))
        return bad_argument("image sizes differ");
    if (ctrl->eMode >= E_MI_IVE_SUB_MODE_MAX)
        return bad_argument("mode is not supported");
    return RUN(mve, MI_IVE_SUB, &wrapper);
}

MI_S32 mve_engine_sad(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *sad,
                      MI_IVE_Image_t *thresh, const MI_IVE_SadCtrl_t *ctrl)
{
    MI_IVE_Image_t *sources[] = {src1, src2};
    MI_IVE_Image_t *targets[] = {sad, thresh};
    MI_IVE_Wp_Sad_t wrapper   = {
        .hHandle = mve->channel, .stSrc1 = *src1, .stSrc2 = *src2, .stSad = *sad, .stThr = *thresh, .stSadCtrl = *ctrl};

    if (!fits_engine(sources, COUNT(sources)))
    {
        use_cpu(sources, COUNT(sources), targets, COUNT(targets));
        return mve_cpu_sad(mve, src1, src2, sad, thresh, (MI_IVE_SadCtrl_t *)ctrl);
    }
    return RUN(mve, MI_IVE_SAD, &wrapper);
}

MI_S32 mve_engine_filter(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_FilterCtrl_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_filter(mve, src, dst, (MI_IVE_FilterCtrl_t *)ctrl);
}

MI_S32 mve_engine_csc(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_CscCtrl_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_csc(mve, src, dst, (MI_IVE_CscCtrl_t *)ctrl);
}

MI_S32 mve_engine_filter_and_csc(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                 const MI_IVE_FilterAndCscCtrl_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_filterandcsc(mve, src, dst, (MI_IVE_FilterAndCscCtrl_t *)ctrl);
}

MI_S32 mve_engine_sobel(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *hor, MI_IVE_Image_t *ver,
                        const MI_IVE_SobelCtrl_t *ctrl)
{
    MI_IVE_Image_t *sources[] = {src};
    MI_IVE_Image_t *targets[] = {hor, ver};

    use_cpu(sources, COUNT(sources), targets, COUNT(targets));
    return mve_cpu_sobel(mve, src, hor, ver, (MI_IVE_SobelCtrl_t *)ctrl);
}

MI_S32 mve_engine_mag_and_ang(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *mag, MI_IVE_Image_t *ang,
                              const MI_IVE_MagAndAngCtrl_t *ctrl)
{
    MI_IVE_Image_t *sources[] = {src};
    MI_IVE_Image_t *targets[] = {mag, ang};

    use_cpu(sources, COUNT(sources), targets, COUNT(targets));
    return mve_cpu_magandang(mve, src, mag, ang, (MI_IVE_MagAndAngCtrl_t *)ctrl);
}

MI_S32 mve_engine_ord_stat_filter(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                  const MI_IVE_OrdStatFilter_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_ordstatfilter(mve, src, dst, (MI_IVE_OrdStatFilter_t *)ctrl);
}

MI_S32 mve_engine_bernsen(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                          const MVE_IVE_BernsenCtrl_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_bernsen(mve, src, dst, (MVE_IVE_BernsenCtrl_t *)ctrl);
}

MI_S32 mve_engine_dilate(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_DilateCtrl_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_dilate(mve, src, dst, (MI_IVE_DilateCtrl_t *)ctrl);
}

MI_S32 mve_engine_erode(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_ErodeCtrl_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_erode(mve, src, dst, (MI_IVE_ErodeCtrl_t *)ctrl);
}

MI_S32 mve_engine_16bit_to_8bit(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                const MI_IVE_16bitTo8BitCtrl_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_16bitto8bit(mve, src, dst, (MI_IVE_16bitTo8BitCtrl_t *)ctrl);
}

MI_S32 mve_engine_map(struct mve_handle *mve, MI_IVE_Image_t *src, const MI_U8 *table, MI_IVE_Image_t *dst)
{
    use_cpu_one(src, dst);
    return mve_cpu_map(mve, src, table, dst);
}

MI_S32 mve_engine_hist(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_MemInfo_t *dst)
{
    MI_IVE_Image_t *sources[] = {src};

    use_cpu(sources, COUNT(sources), NULL, 0);
    return mve_cpu_hist(mve, src, dst);
}

MI_S32 mve_engine_integ(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_IntegCtrl_t *ctrl)
{
    use_cpu_one(src, dst);
    return mve_cpu_integ(mve, src, dst, (MI_IVE_IntegCtrl_t *)ctrl);
}

MI_S32 mve_engine_ncc(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2,
                      MI_IVE_NccDstMem_t *result)
{
    MI_IVE_Image_t *sources[] = {src1, src2};

    use_cpu(sources, COUNT(sources), NULL, 0);
    return mve_cpu_ncc(mve, src1, src2, result);
}

MI_S32 mve_engine_lbp(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_LbpCtrrl_t *ctrl)
{
    use_cpu_two(src1, src2, dst);
    return mve_cpu_lbp(mve, src1, src2, dst, (MI_IVE_LbpCtrrl_t *)ctrl);
}

MI_S32 mve_engine_bat(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_MemInfo_t *hor, MI_IVE_MemInfo_t *ver,
                      const MVE_IVE_BatCtrl_t *ctrl)
{
    MI_IVE_Image_t *sources[] = {src};

    use_cpu(sources, COUNT(sources), NULL, 0);
    return mve_cpu_bat(mve, src, hor, ver, (MVE_IVE_BatCtrl_t *)ctrl);
}

MI_S32 mve_engine_adp_thresh(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *integ, MI_IVE_Image_t *dst,
                             const MVE_IVE_AdpThreshCtrl_t *ctrl)
{
    use_cpu_two(src, integ, dst);
    return mve_cpu_adpthresh(mve, src, integ, dst, (MVE_IVE_AdpThreshCtrl_t *)ctrl);
}

MI_S32 mve_engine_image_dot(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    use_cpu_two(src1, src2, dst);
    return mve_cpu_image_dot(mve, src1, src2, dst);
}

MI_S32 mve_engine_alpha_blending(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2,
                                 MI_IVE_Image_t *alpha, MI_IVE_Image_t *dst)
{
    MI_IVE_Image_t *sources[] = {src1, src2, alpha};

    use_cpu(sources, COUNT(sources), &dst, 1);
    return mve_cpu_alphablending(mve, src1, src2, alpha, dst);
}

MI_S32 mve_engine_matrix_transform(struct mve_handle *mve, MI_IVE_Image_t *const src[MVE_IMAGE_PLANES],
                                   MI_IVE_Image_t *const dst[MVE_IMAGE_PLANES], const MI_IVE_MatrTranfCtrl_t *ctrl)
{
    use_cpu(src, MVE_IMAGE_PLANES, dst, ctrl->enMode + 1);
    return mve_cpu_matrix_transform(mve, src[0], src[1], src[2], dst[0], dst[1], dst[2], (MI_IVE_MatrTranfCtrl_t *)ctrl);
}
