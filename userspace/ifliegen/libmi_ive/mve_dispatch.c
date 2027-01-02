#include "mve_extra.h"

#define ADP_THRESH_MAX_RATE 20
#define ADP_THRESH_MAX_HALF 40
#define ADP_THRESH_MAX_SIZE 2048

MI_S32 MI_MVE_Filter(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_FilterCtrl_t *ctrl,
                     MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_filter(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_CSC(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_CscCtrl_t *ctrl,
                  MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_csc(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_FilterAndCSC(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                           MI_IVE_FilterAndCscCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_filterandcsc(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Sobel(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *hor, MI_IVE_DstImage_t *ver,
                    MI_IVE_SobelCtrl_t *ctrl, MI_BOOL instant)
{
    MI_IVE_Image_t *targets[2];
    int             count = 0;
    int             i;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    if (src->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
    {
        MVE_LOG("the source must have 8 bits");
        return MVE_ERR_NOT_SUPPORTED;
    }

    if (ctrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_VER)
        targets[count++] = hor;
    if (ctrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_HOR)
        targets[count++] = ver;
    for (i = 0; i < count; i++)
    {
        if (targets[i]->eType != E_MI_IVE_IMAGE_TYPE_S16C1 || !mve_same_size(targets[i], src))
        {
            MVE_LOG("the output must have 16 bits and the size of the source");
            return MVE_ERR_ILLEGAL_PARAM;
        }
    }

    return mve_cpu_sobel(mve, src, hor, ver, ctrl);
}

MI_S32 MI_MVE_MagAndAng(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *mag, MI_IVE_DstImage_t *ang,
                        MI_IVE_MagAndAngCtrl_t *ctrl, MI_BOOL instant)
{
    int with_angle;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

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

    return mve_cpu_magandang(mve, src, mag, ang, ctrl);
}

MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                            MI_IVE_OrdStatFilter_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_ordstatfilter(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Bernsen(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                      MVE_IVE_BernsenCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_bernsen(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Median_Filter(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                            MI_IVE_MedianFilterCtrl_t *ctrl, MI_BOOL instant)
{
#ifdef CHIP_IFORD
    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
#else
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
#endif
    return mve_cpu_median_filter(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Dilate(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_DilateCtrl_t *ctrl,
                     MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_dilate(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Erode(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ErodeCtrl_t *ctrl,
                    MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_erode(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Thresh(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshCtrl_t *ctrl,
                     MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_thresh(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Thresh_S16(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                         MI_IVE_ThreshS16Ctrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_threshs16(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Thresh_U16(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                         MI_IVE_ThreshU16Ctrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_threshu16(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_16BitTo8Bit(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                          MI_IVE_16bitTo8BitCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_16bitto8bit(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Map(struct mve_handle *mve, MI_IVE_SrcImage_t *src, const MI_U8 *table, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_map(mve, src, table, dst);
}

MI_S32 MI_MVE_Integ(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_IntegCtrl_t *ctrl,
                    MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_integ(mve, src, dst, ctrl);
}

MI_S32 MI_MVE_Hist(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *dst, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    return mve_cpu_hist(mve, src, dst);
}

MI_S32 MI_MVE_And(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_and(mve, src1, src2, dst);
}

MI_S32 MI_MVE_Or(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                 MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_or(mve, src1, src2, dst);
}

MI_S32 MI_MVE_Xor(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_xor(mve, src1, src2, dst);
}

MI_S32 MI_MVE_Add(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_AddCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    return mve_cpu_add(mve, src1, src2, dst, ctrl);
}

MI_S32 MI_MVE_Sub(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_SubCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_sub(mve, src1, src2, dst, ctrl);
}

MI_S32 MI_MVE_Image_Dot(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                        MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return mve_cpu_image_dot(mve, src1, src2, dst);
}

MI_S32 MI_MVE_NCC(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_NccDstMem_t *dst,
                  MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    return mve_cpu_ncc(mve, src1, src2, dst);
}

MI_S32 MI_MVE_LBP(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_LbpCtrrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    if (ctrl->chMode >= E_MI_IVE_LBP_CHAL_MODE_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    return mve_cpu_lbp(mve, src1, src2, dst, ctrl);
}

MI_S32 MI_MVE_BAT(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *hor, MI_IVE_DstMemInfo_t *ver,
                  MVE_IVE_BatCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    return mve_cpu_bat(mve, src, hor, ver, ctrl);
}

static int adp_thresh_half_ok(MI_U32 half, MI_U32 size)
{
    return half >= 1 && half <= ADP_THRESH_MAX_HALF && 2 * (half + 1) <= size && 2 * half + size <= ADP_THRESH_MAX_SIZE;
}

MI_S32 MI_MVE_AdpThresh(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_SrcImage_t *integ, MI_IVE_DstImage_t *dst,
                        MVE_IVE_AdpThreshCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    if (ctrl->u8RateThr < 1 || ctrl->u8RateThr > ADP_THRESH_MAX_RATE || !ctrl->u8ValueThr
        || !adp_thresh_half_ok(ctrl->u8HalfMaskx, src->u16Width) || !adp_thresh_half_ok(ctrl->u8HalfMasky, src->u16Height))
        return MVE_ERR_ILLEGAL_PARAM;

    return mve_cpu_adpthresh(mve, src, integ, dst, ctrl);
}

MI_S32 MI_MVE_Matrix_Transform(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2,
                               MI_IVE_SrcImage_t *src3, MI_IVE_DstImage_t *dst1, MI_IVE_DstImage_t *dst2,
                               MI_IVE_DstImage_t *dst3, MI_IVE_MatrTranfCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    if (ctrl->enMode >= E_MI_IVE_MATRIX_TRANSFORM_TYPE_MAX)
        return MVE_ERR_NOT_SUPPORTED;
    return mve_cpu_matrix_transform(mve, src1, src2, src3, dst1, dst2, dst3, ctrl);
}

MI_S32 MI_MVE_AlphaBlending(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2,
                            MI_IVE_SrcImage_t *alpha, MI_IVE_DstImage_t *dst, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    return mve_cpu_alphablending(mve, src1, src2, alpha, dst);
}

MI_S32 MI_MVE_SAD(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *sad,
                  MI_IVE_DstImage_t *thresh, MI_IVE_SadCtrl_t *ctrl, MI_BOOL instant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    return mve_cpu_sad(mve, src1, src2, sad, thresh, ctrl);
}
