#include "mve_extra.h"

#define ENGINE_ALIGN           16
#define ENGINE_MIN_HEIGHT      5
#define ENGINE_MAX_SIZE        2048
#define BAT_MIN_SIZE           16
#define ADP_THRESH_MAX_RATE    20
#define ADP_THRESH_MAX_HALF    40
#define SAD_MAX_TARGETS        2
#define SAD_UNKNOWN_MODE_ALIGN 4096
#define MAX_MASK_SUM           127
#define COUNT(array)           (int)(sizeof(array) / sizeof((array)[0]))

enum sad_target_state
{
    SAD_TARGET_OK,
    SAD_TARGET_NEEDS_CPU,
    SAD_TARGET_TOO_NARROW,
};

static MI_S32 null_handle(const char *function)
{
    MVE_LOG("%s called without a handle", function);
    return MVE_ERR_NULL_HANDLE;
}

static int address_ok(MI_PHY phys, const void *virt)
{
    return phys && phys != (uintptr_t)virt && phys % ENGINE_ALIGN == 0;
}

static int size_ok(const MI_IVE_Image_t *image)
{
    return image && image->u16Width % ENGINE_ALIGN == 0 && image->u16Width <= ENGINE_MAX_SIZE
           && image->u16Height >= ENGINE_MIN_HEIGHT && image->u16Height <= ENGINE_MAX_SIZE;
}

static int engine_ok(const MI_IVE_Image_t *image)
{
    int i;

    if (!size_ok(image))
        return 0;
    for (i = 0; i < MVE_IMAGE_PLANES; i++)
    {
        if (!image->apu8VirAddr[i])
            continue;
        if (!address_ok(image->aphyPhyAddr[i], image->apu8VirAddr[i]) || image->azu16Stride[i] % ENGINE_ALIGN)
            return 0;
    }
    return 1;
}

static int all_engine_ok(MI_IVE_Image_t *const *images, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (!engine_ok(images[i]))
            return 0;
    }
    return 1;
}

static void images_to_cpu(MI_IVE_Image_t *const *images, int count)
{
    int i;

    for (i = 0; i < count; i++)
        mve_image_to_cpu(images[i]);
}

static void images_to_engine(MI_IVE_Image_t *const *images, int count)
{
    int i;

    for (i = 0; i < count; i++)
        mve_image_to_engine(images[i]);
}

static void set_owner(MI_IVE_Image_t *const *images, int count, enum mve_image_owner owner)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (!images[i])
            continue;
        images[i]->u16Reserved = owner;
    }
}

static int engine_fits(MI_IVE_Image_t *const *sources, int source_count, MI_IVE_Image_t *const *targets,
                       int target_count)
{
    return all_engine_ok(sources, source_count) && all_engine_ok(targets, target_count);
}

static int prepare(MI_IVE_Image_t *const *sources, int source_count, MI_IVE_Image_t *const *targets, int target_count)
{
    int engine = engine_fits(sources, source_count, targets, target_count);

    if (engine)
        images_to_engine(sources, source_count);
    else
        images_to_cpu(sources, source_count);
    set_owner(targets, target_count, engine ? MVE_OWNER_ENGINE : MVE_OWNER_CPU);
    return engine;
}

static int pads_input(const struct mve_handle *mve)
{
    return mve->padding == MVE_PADDING_REFLECT || mve->padding == MVE_PADDING_REPLICATE;
}

static int mask_sum_fits(const MI_S8 mask[MI_IVE_MASK_SIZE_5X5])
{
    int sum = 0;
    int i;

    for (i = 0; i < MI_IVE_MASK_SIZE_5X5; i++)
        sum += mask[i];
    return sum >= -MAX_MASK_SUM && sum <= MAX_MASK_SUM;
}

static int prepare_one(MI_IVE_Image_t *src, MI_IVE_Image_t *dst)
{
    return prepare(&src, 1, &dst, 1);
}

static int prepare_two(MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst)
{
    MI_IVE_Image_t *sources[] = {src1, src2};

    return prepare(sources, COUNT(sources), &dst, 1);
}

MI_S32 MI_MVE_Filter(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_FilterCtrl_t *ctrl,
                     MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (!src || !dst)
        return MVE_ERR_ILLEGAL_PARAM;
    if (prepare_one(src, dst))
        return mve_engine_filter(mve, src, dst, ctrl);
    return mve_cpu_filter(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_CSC(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_CscCtrl_t *ctrl,
                  MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_one(src, dst))
        return mve_engine_csc(mve, src, dst, ctrl);
    return mve_cpu_csc(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_FilterAndCSC(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                           MI_IVE_FilterAndCscCtrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_one(src, dst))
        return mve_engine_filter_and_csc(mve, src, dst, ctrl);
    return mve_cpu_filterandcsc(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Sobel(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *hor, MI_IVE_DstImage_t *ver,
                    MI_IVE_SobelCtrl_t *ctrl, MI_BOOL instant)
{
    MI_IVE_Image_t *targets[] = {hor, ver};
    int             needs_pure;

    if (!mve)
        return null_handle(__func__);

    needs_pure = pads_input(mve) || !mask_sum_fits(ctrl->as8Mask);
    if (needs_pure && !MI_MVE_Sobel_PureC && !engine_fits(&src, 1, targets, COUNT(targets)))
        return MVE_ERR_NOT_SUPPORTED;
    if (prepare(&src, 1, targets, COUNT(targets)))
        return mve_engine_sobel(mve, src, hor, ver, ctrl);
    if (needs_pure)
        return MI_MVE_Sobel_PureC(mve, src, hor, ver, ctrl, instant);
    return mve_cpu_sobel(mve, src, hor, ver, ctrl);
}

MI_S32 MI_MVE_MagAndAng(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *mag, MI_IVE_DstImage_t *ang,
                        MI_IVE_MagAndAngCtrl_t *ctrl, MI_BOOL instant)
{
    MI_IVE_Image_t *targets[] = {mag, ang};
    int             with_angle;
    int             count;

    if (!mve)
        return null_handle(__func__);

    with_angle = ctrl->eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG;
    if (ctrl->eOutCtrl >= E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAX || !src || !mag || (with_angle && !ang))
    {
        MVE_LOG("mode %d is not supported or an image is missing", ctrl->eOutCtrl);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (src->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || mag->eType != E_MI_IVE_IMAGE_TYPE_U16C1 || !mve_same_size(src, mag)
        || (with_angle && (ang->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || !mve_same_size(src, ang))))
    {
        MVE_LOG("image types or sizes do not fit");
        return MVE_ERR_ILLEGAL_PARAM;
    }

    count = ang ? 2 : 1;
    if (pads_input(mve) && !MI_MVE_MagAndAng_PureC && !engine_fits(&src, 1, targets, count))
        return MVE_ERR_NOT_SUPPORTED;
    if (prepare(&src, 1, targets, count))
        return mve_engine_mag_and_ang(mve, src, mag, ang, ctrl);
    if (pads_input(mve))
        return MI_MVE_MagAndAng_PureC(mve, src, mag, ang, ctrl, instant);
    return mve_cpu_magandang(mve, src, mag, ang, ctrl);
}

MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                            MI_IVE_OrdStatFilter_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (!src || !dst)
        return MVE_ERR_ILLEGAL_PARAM;
    if (pads_input(mve) && !MI_MVE_OrdStatFilter_PureC && !engine_fits(&src, 1, &dst, 1))
        return MVE_ERR_NOT_SUPPORTED;
    if (prepare_one(src, dst))
        return mve_engine_ord_stat_filter(mve, src, dst, ctrl);
    if (pads_input(mve))
        return MI_MVE_OrdStatFilter_PureC(mve, src, dst, ctrl, instant);
    return mve_cpu_ordstatfilter(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Bernsen(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                      MVE_IVE_BernsenCtrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (pads_input(mve) && !MI_MVE_Bernsen_PureC && !engine_fits(&src, 1, &dst, 1))
        return MVE_ERR_NOT_SUPPORTED;
    if (prepare_one(src, dst))
        return mve_engine_bernsen(mve, src, dst, ctrl);
    if (pads_input(mve))
        return MI_MVE_Bernsen_PureC(mve, src, dst, ctrl, instant);
    return mve_cpu_bernsen(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Dilate(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_DilateCtrl_t *ctrl,
                     MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (pads_input(mve) && !MI_MVE_Dilate_PureC && !engine_fits(&src, 1, &dst, 1))
        return MVE_ERR_NOT_SUPPORTED;
    if (prepare_one(src, dst))
        return mve_engine_dilate(mve, src, dst, ctrl);
    if (pads_input(mve))
        return MI_MVE_Dilate_PureC(mve, src, dst, ctrl, instant);
    return mve_cpu_dilate(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Erode(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ErodeCtrl_t *ctrl,
                    MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (pads_input(mve) && !MI_MVE_Erode_PureC && !engine_fits(&src, 1, &dst, 1))
        return MVE_ERR_NOT_SUPPORTED;
    if (prepare_one(src, dst))
        return mve_engine_erode(mve, src, dst, ctrl);
    if (pads_input(mve))
        return MI_MVE_Erode_PureC(mve, src, dst, ctrl, instant);
    return mve_cpu_erode(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Thresh(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshCtrl_t *ctrl,
                     MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_one(src, dst))
        return mve_engine_thresh(mve, src, dst, ctrl);
    return mve_cpu_thresh(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Thresh_S16(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                         MI_IVE_ThreshS16Ctrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_one(src, dst))
        return mve_engine_thresh_s16(mve, src, dst, ctrl);
    return mve_cpu_threshs16(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Thresh_U16(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                         MI_IVE_ThreshU16Ctrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_one(src, dst))
        return mve_engine_thresh_u16(mve, src, dst, ctrl);
    return mve_cpu_threshu16(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_16BitTo8Bit(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                          MI_IVE_16bitTo8BitCtrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_one(src, dst))
        return mve_engine_16bit_to_8bit(mve, src, dst, ctrl);
    return mve_cpu_16bitto8bit(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Map(struct mve_handle *mve, MI_IVE_SrcImage_t *src, const MI_U8 *table, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (!src || !dst)
        return MVE_ERR_ILLEGAL_PARAM;
    if (prepare_one(src, dst))
        return mve_engine_map(mve, src, table, dst);
    return mve_cpu_map(mve, src, table, dst);
}

MI_S32 MI_MVE_Integ(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_IntegCtrl_t *ctrl,
                    MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (!src || !dst)
        return MVE_ERR_ILLEGAL_PARAM;
    if (prepare_one(src, dst))
        return mve_engine_integ(mve, src, dst, ctrl);
    return mve_cpu_integ(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Hist(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *dst, MI_BOOL instant)
{
    MI_S32 ret;

    if (!mve)
        return null_handle(__func__);
    if (!src || !dst)
        return MVE_ERR_ILLEGAL_PARAM;

    if (engine_ok(src) && address_ok(dst->phyPhyAddr, dst->pu8VirAddr))
    {
        mve_image_to_engine(src);
        ret = mve_engine_hist(mve, src, dst);
    }
    else
    {
        mve_image_to_cpu(src);
        ret = mve_cpu_hist(mve, src, dst);
    }
    MI_SYS_FlushInvCache(dst->pu8VirAddr, MVE_HISTOGRAM_SIZE);
    return ret;
}

MI_S32 MI_MVE_And(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_two(src1, src2, dst))
        return mve_engine_and(mve, src1, src2, dst);
    return mve_cpu_and(mve, src1, src2, dst);
}

MI_S32 MI_MVE_Or(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                 MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_two(src1, src2, dst))
        return mve_engine_or(mve, src1, src2, dst);
    return mve_cpu_or(mve, src1, src2, dst);
}

MI_S32 MI_MVE_Xor(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_two(src1, src2, dst))
        return mve_engine_xor(mve, src1, src2, dst);
    return mve_cpu_xor(mve, src1, src2, dst);
}

MI_S32 MI_MVE_Add(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_AddCtrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_two(src1, src2, dst))
        return mve_engine_add(mve, src1, src2, dst, ctrl);
    return mve_cpu_add(mve, src1, src2, dst, ctrl);
}

MI_S32 MI_MVE_Sub(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_SubCtrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_two(src1, src2, dst))
        return mve_engine_sub(mve, src1, src2, dst, ctrl);
    return mve_cpu_sub(mve, src1, src2, dst, ctrl);
}

MI_S32 MI_MVE_Image_Dot(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                        MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (prepare_two(src1, src2, dst))
        return mve_engine_image_dot(mve, src1, src2, dst);
    return mve_cpu_image_dot(mve, src1, src2, dst);
}

MI_S32 MI_MVE_NCC(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_NccDstMem_t *dst,
                  MI_BOOL instant)
{
    MI_IVE_Image_t *sources[] = {src1, src2};

    if (!mve)
        return null_handle(__func__);
    if (!src1 || !src2 || !dst)
        return MVE_ERR_ILLEGAL_PARAM;
    if (prepare(sources, COUNT(sources), NULL, 0))
        return mve_engine_ncc(mve, src1, src2, dst);
    return mve_cpu_ncc(mve, src1, src2, dst);
}

MI_S32 MI_MVE_LBP(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_LbpCtrrl_t *ctrl, MI_BOOL instant)
{
    MI_IVE_Image_t *sources[] = {src1, src2};
    int             used;

    if (!mve)
        return null_handle(__func__);
    if (!src1 || !dst || (!src2 && ctrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2))
        return MVE_ERR_ILLEGAL_PARAM;
    if (ctrl->chMode >= E_MI_IVE_LBP_CHAL_MODE_MAX)
        return MVE_ERR_NOT_SUPPORTED;

    used = ctrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2 ? 2 : 1;
    if (prepare(sources, used, &dst, 1))
        return mve_engine_lbp(mve, src1, src2, dst, ctrl);
    images_to_cpu(sources + used, COUNT(sources) - used);
    return mve_cpu_lbp(mve, src1, src2, dst, ctrl);
}

MI_S32 MI_MVE_BAT(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *hor, MI_IVE_DstMemInfo_t *ver,
                  MVE_IVE_BatCtrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);

    if (engine_ok(src) && address_ok(hor->phyPhyAddr, hor->pu8VirAddr) && address_ok(ver->phyPhyAddr, ver->pu8VirAddr)
        && src->u16Width >= BAT_MIN_SIZE && src->u16Height >= BAT_MIN_SIZE)
    {
        mve_image_to_engine(src);
        return mve_engine_bat(mve, src, hor, ver, ctrl);
    }
    mve_image_to_cpu(src);
    return mve_cpu_bat(mve, src, hor, ver, ctrl);
}

static int adp_thresh_half_ok(MI_U32 half, MI_U32 size)
{
    return half >= 1 && half <= ADP_THRESH_MAX_HALF && 2 * (half + 1) <= size && 2 * half + size <= ENGINE_MAX_SIZE;
}

MI_S32 MI_MVE_AdpThresh(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_SrcImage_t *integ, MI_IVE_DstImage_t *dst,
                        MVE_IVE_AdpThreshCtrl_t *ctrl, MI_BOOL instant)
{
    if (!mve)
        return null_handle(__func__);
    if (ctrl->u8RateThr < 1 || ctrl->u8RateThr > ADP_THRESH_MAX_RATE || !ctrl->u8ValueThr || !src
        || !adp_thresh_half_ok(ctrl->u8HalfMaskx, src->u16Width) || !adp_thresh_half_ok(ctrl->u8HalfMasky, src->u16Height))
        return MVE_ERR_ILLEGAL_PARAM;

    if (prepare_two(src, integ, dst))
        return mve_engine_adp_thresh(mve, src, integ, dst, ctrl);
    return mve_cpu_adpthresh(mve, src, integ, dst, ctrl);
}

MI_S32 MI_MVE_Matrix_Transform(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2,
                               MI_IVE_SrcImage_t *src3, MI_IVE_DstImage_t *dst1, MI_IVE_DstImage_t *dst2,
                               MI_IVE_DstImage_t *dst3, MI_IVE_MatrTranfCtrl_t *ctrl, MI_BOOL instant)
{
    MI_IVE_Image_t *sources[] = {src1, src2, src3};
    MI_IVE_Image_t *targets[] = {dst1, dst2, dst3};
    int             used;

    if (!mve)
        return null_handle(__func__);
    if (ctrl->enMode >= E_MI_IVE_MATRIX_TRANSFORM_TYPE_MAX && ctrl->enCtrlMode == E_MI_IVE_MATRIX_TRANSFORM_CTRL_ROUNDING)
        return MVE_ERR_NOT_SUPPORTED;

    used = ctrl->enMode + 1;
    if (ctrl->enCtrlMode == E_MI_IVE_MATRIX_TRANSFORM_CTRL_ROUNDING && engine_fits(sources, used, targets, used))
    {
        prepare(sources, used, targets, used);
        return mve_engine_matrix_transform(mve, sources, targets, ctrl);
    }
    images_to_cpu(sources, COUNT(sources));
    set_owner(targets, COUNT(targets), MVE_OWNER_CPU);
    return mve_cpu_matrix_transform(mve, src1, src2, src3, dst1, dst2, dst3, ctrl);
}

MI_S32 MI_MVE_AlphaBlending(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2,
                            MI_IVE_SrcImage_t *alpha, MI_IVE_DstImage_t *dst, MI_BOOL instant)
{
    MI_IVE_Image_t *sources[] = {src1, src2, alpha};

    if (!mve)
        return null_handle(__func__);
    if (!src1 || !src2 || !alpha || !dst)
        return MVE_ERR_ILLEGAL_PARAM;

    images_to_cpu(sources, COUNT(sources));
    dst->u16Reserved = MVE_OWNER_CPU;
    return mve_cpu_alphablending(mve, src1, src2, alpha, dst);
}

static MI_U32 sad_source_stride_align(const MI_IVE_SadCtrl_t *ctrl)
{
    MI_U32 block_size = 4 << ctrl->eMode;

    if (ctrl->eOutCtrl >= E_MI_IVE_SAD_OUT_CTRL_MAX)
        return SAD_UNKNOWN_MODE_ALIGN;
    return ctrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD ? block_size / 2 : block_size;
}

static int sad_source_ok(const MI_IVE_Image_t *image, const MI_IVE_SadCtrl_t *ctrl, MI_U32 min_stride[MVE_IMAGE_PLANES])
{
    int i;

    if (!size_ok(image) || ctrl->eMode >= E_MI_IVE_SAD_MODE_MAX)
        return 0;
    if (image->u16Width == ENGINE_MAX_SIZE && ctrl->eMode != E_MI_IVE_SAD_MODE_MB_4X4)
        return 0;
    for (i = 0; i < MVE_IMAGE_PLANES; i++)
    {
        if (image->apu8VirAddr[i]
            && (!address_ok(image->aphyPhyAddr[i], image->apu8VirAddr[i])
                || image->azu16Stride[i] % sad_source_stride_align(ctrl)))
            return 0;
        min_stride[i] = image->azu16Stride[i] / (4 << ctrl->eMode);
    }
    return 1;
}

static enum sad_target_state sad_target_state(const MI_IVE_Image_t *image, const MI_U32 min_stride[MVE_IMAGE_PLANES])
{
    int i;

    if (!image)
        return SAD_TARGET_NEEDS_CPU;
    for (i = 0; i < MVE_IMAGE_PLANES; i++)
    {
        if (!image->apu8VirAddr[i])
            continue;
        if (image->azu16Stride[i] < min_stride[i])
            return SAD_TARGET_TOO_NARROW;
        if (!address_ok(image->aphyPhyAddr[i], image->apu8VirAddr[i]) || image->azu16Stride[i] % ENGINE_ALIGN)
            return SAD_TARGET_NEEDS_CPU;
    }
    return image->u16Height >= ENGINE_MIN_HEIGHT ? SAD_TARGET_OK : SAD_TARGET_NEEDS_CPU;
}

MI_S32 MI_MVE_SAD(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *sad,
                  MI_IVE_DstImage_t *thresh, MI_IVE_SadCtrl_t *ctrl, MI_BOOL instant)
{
    MI_IVE_Image_t       *sources[]                    = {src1, src2};
    MI_IVE_Image_t       *results[]                    = {sad, thresh};
    MI_U32                min_stride[MVE_IMAGE_PLANES] = {0};
    MI_IVE_Image_t       *targets[SAD_MAX_TARGETS];
    enum sad_target_state state = SAD_TARGET_OK;
    int                   count = 0;
    int                   i;

    if (!mve)
        return null_handle(__func__);

    if (!sad_source_ok(src1, ctrl, min_stride) || !sad_source_ok(src2, ctrl, min_stride))
        goto use_cpu;
    if (ctrl->eOutCtrl >= E_MI_IVE_SAD_OUT_CTRL_MAX)
        return MVE_ERR_NOT_SUPPORTED;

    if (ctrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_THRESH)
        targets[count++] = sad;
    if (ctrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD && ctrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD)
        targets[count++] = thresh;

    for (i = 0; i < count && state == SAD_TARGET_OK; i++)
        state = sad_target_state(targets[i], min_stride);
    if (state == SAD_TARGET_TOO_NARROW)
        return MVE_ERR_ILLEGAL_PARAM;
    if (state == SAD_TARGET_NEEDS_CPU)
        goto use_cpu;

    images_to_engine(sources, COUNT(sources));
    set_owner(targets, count, MVE_OWNER_ENGINE);
    return mve_engine_sad(mve, src1, src2, sad, thresh, ctrl);

use_cpu:
    images_to_cpu(sources, COUNT(sources));
    set_owner(results, COUNT(results), MVE_OWNER_CPU);
    return mve_cpu_sad(mve, src1, src2, sad, thresh, ctrl);
}
