#include "ive_api.h"

#define MAX_NORM            13
#define MAX_CANNY_THRESH    255
#define MAX_CORNERS         200
#define MAX_ITERATIONS      20
#define EQUALIZE_MEM_SIZE   0x500
#define ADP_MAX_RATE        20
#define ADP_MAX_HALF        40
#define ADP_MAX_SIZE        2048
#define FULL_WEIGHT         0x10000

#define CHECK(condition, fmt, args...)       \
    do                                       \
    {                                        \
        if (!(condition))                    \
        {                                    \
            DBG_ERR(fmt "\n", ##args);       \
            return MI_IVE_ERR_ILLEGAL_PARAM; \
        }                                    \
    } while (0)

#define CHECK_PTR(pointer)                     \
    do                                         \
    {                                          \
        if (!(pointer))                        \
        {                                      \
            DBG_ERR(#pointer " is missing\n"); \
            return MI_IVE_ERR_NULL_PTR;        \
        }                                      \
    } while (0)

#define CHECK_MODE(mode, max)   CHECK((MI_U32)(mode) < (max), "err " #mode "=%d", (mode))
#define CHECK_TYPE(image, type) CHECK((image)->eType == (type), "err " #image " type=%d", (image)->eType)
#define CHECK_RANGE(value, min, max) \
    CHECK((value) >= (min) && (value) <= (max), "err " #value "=%d, range from %d~%d", (value), (min), (max))

#define CHECK_SIZE(a, b)                                                                                        \
    CHECK(mve_same_size(a, b), "err " #a " w/h=%d/%d and " #b " w/h=%d/%d", (a)->u16Width, (a)->u16Height, \
          (b)->u16Width, (b)->u16Height)

static int is_yuv_semiplanar(MI_IVE_ImageType_e type)
{
    return type == E_MI_IVE_IMAGE_TYPE_YUV420SP || type == E_MI_IVE_IMAGE_TYPE_YUV422SP;
}

static int is_8bit(MI_IVE_ImageType_e type)
{
    return type == E_MI_IVE_IMAGE_TYPE_U8C1 || type == E_MI_IVE_IMAGE_TYPE_S8C1;
}

static MI_S32 check_gray_pair(const MI_IVE_Image_t *src, const MI_IVE_Image_t *dst)
{
    CHECK_SIZE(src, dst);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_U8C1);
    CHECK_TYPE(dst, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_filter(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_FilterCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_RANGE(ctrl->u8Norm, 0, MAX_NORM);
    CHECK_SIZE(src, dst);
    CHECK(src->eType == dst->eType, "err src type=%d and dst type=%d", src->eType, dst->eType);
    CHECK(src->eType == E_MI_IVE_IMAGE_TYPE_U8C1 || is_yuv_semiplanar(src->eType), "err img type=%d", src->eType);
    return MI_SUCCESS;
}

MI_S32 ive_check_csc(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_CscCtrl_t *ctrl)
{
    MI_IVE_CscMode_e mode;

    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    mode = ctrl->eMode;
    CHECK_MODE(ctrl->eMode, E_MI_IVE_CSC_MODE_MAX);
    CHECK_SIZE(src, dst);
    if (src->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP)
        CHECK(mode <= E_MI_IVE_CSC_MODE_PIC_BT601_YUV2BGR, "mode(%d) does not fit src type YUV420SP", mode);
    if (src->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21)
        CHECK(mode == E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2RGB || mode == E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2BGR,
              "mode(%d) does not fit src type YUV420SP_NV21", mode);
    if (dst->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP)
        CHECK(mode == E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV || mode == E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV,
              "mode(%d) does not fit dst type YUV420SP", mode);
    if (dst->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21)
        CHECK(mode == E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV_NV21 || mode == E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV_NV21,
              "mode(%d) does not fit dst type YUV420SP_NV21", mode);
    return MI_SUCCESS;
}

MI_S32 ive_check_filter_and_csc(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_FilterAndCscCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_RANGE(ctrl->u8Norm, 0, MAX_NORM);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV);
    CHECK_SIZE(src, dst);
    CHECK(is_yuv_semiplanar(src->eType), "err src img type=%d", src->eType);
    CHECK(dst->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE || dst->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR,
          "err dst img type=%d", dst->eType);
    return MI_SUCCESS;
}

MI_S32 ive_check_sobel(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *hor, MI_IVE_DstImage_t *ver, MI_IVE_SobelCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eOutCtrl, E_MI_IVE_SOBEL_OUT_CTRL_MAX);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_U8C1);
    if (ctrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_HOR)
    {
        CHECK_PTR(ver);
        CHECK_SIZE(src, ver);
        CHECK_TYPE(ver, E_MI_IVE_IMAGE_TYPE_S16C1);
    }
    if (ctrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_VER)
    {
        CHECK_PTR(hor);
        CHECK_SIZE(src, hor);
        CHECK_TYPE(hor, E_MI_IVE_IMAGE_TYPE_S16C1);
    }
    return MI_SUCCESS;
}

MI_S32 ive_check_mag_and_ang(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *mag, MI_IVE_DstImage_t *ang,
                             MI_IVE_MagAndAngCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(mag);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eOutCtrl, E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAX);
    CHECK_SIZE(src, mag);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_U8C1);
    CHECK_TYPE(mag, E_MI_IVE_IMAGE_TYPE_U16C1);
    if (ctrl->eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
    {
        CHECK_PTR(ang);
        CHECK_SIZE(mag, ang);
        CHECK_TYPE(ang, E_MI_IVE_IMAGE_TYPE_U8C1);
    }
    return MI_SUCCESS;
}

static MI_S32 check_morphology(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, const MI_U8 *mask)
{
    int i;

    for (i = 0; i < MI_IVE_MASK_SIZE_5X5; i++)
        CHECK(mask[i] == 0 || mask[i] == 0xff, "the mask must be 0 or 255, not %d", mask[i]);
    return check_gray_pair(src, dst);
}

MI_S32 ive_check_dilate(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_DilateCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    return check_morphology(src, dst, ctrl->au8Mask);
}

MI_S32 ive_check_erode(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ErodeCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    return check_morphology(src, dst, ctrl->au8Mask);
}

MI_S32 ive_check_thresh(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_THRESH_MODE_MAX);
    return check_gray_pair(src, dst);
}

MI_S32 ive_check_logic(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst)
{
    CHECK_PTR(src1);
    CHECK_PTR(src2);
    CHECK_PTR(dst);
    CHECK_SIZE(src1, src2);
    CHECK_TYPE(src1, E_MI_IVE_IMAGE_TYPE_U8C1);
    return check_gray_pair(src2, dst);
}

MI_S32 ive_check_sub(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst, MI_IVE_SubCtrl_t *ctrl)
{
    CHECK_PTR(src1);
    CHECK_PTR(src2);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_SUB_MODE_MAX);
    CHECK_SIZE(src1, src2);
    CHECK_SIZE(src2, dst);
    CHECK_TYPE(src1, E_MI_IVE_IMAGE_TYPE_U8C1);
    CHECK_TYPE(src2, E_MI_IVE_IMAGE_TYPE_U8C1);
    CHECK(is_8bit(dst->eType), "err dst type=%d", dst->eType);
    return MI_SUCCESS;
}

MI_S32 ive_check_integ(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_IntegCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eOutCtrl, E_MI_IVE_INTEG_OUT_CTRL_MAX);
    CHECK_SIZE(src, dst);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_U8C1);
    CHECK(dst->eType == E_MI_IVE_IMAGE_TYPE_U32C1 || dst->eType == E_MI_IVE_IMAGE_TYPE_U64C1, "err dst type=%d",
          dst->eType);
    return MI_SUCCESS;
}

MI_S32 ive_check_hist(MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *dst)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(dst->pu8VirAddr);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_thresh_s16(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshS16Ctrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_THRESH_S16_MODE_MAX);
    CHECK(ctrl->s16LowThr <= ctrl->s16HighThr, "err s16LowThr:%d>s16HighThr:%d", ctrl->s16LowThr, ctrl->s16HighThr);
    CHECK_SIZE(src, dst);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_S16C1);
    CHECK(is_8bit(dst->eType), "err dst type=%d", dst->eType);
    return MI_SUCCESS;
}

MI_S32 ive_check_thresh_u16(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshU16Ctrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_THRESH_U16_MODE_MAX);
    CHECK(ctrl->u16LowThr <= ctrl->u16HighThr, "err u16LowThr:%d>u16HighThr:%d", ctrl->u16LowThr, ctrl->u16HighThr);
    CHECK_SIZE(src, dst);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_U16C1);
    CHECK_TYPE(dst, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_16bit_to_8bit(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_16bitTo8BitCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_16BIT_TO_8BIT_MODE_MAX);
    CHECK(ctrl->u8Numerator <= ctrl->u16Denominator, "err u8Numerator:%d>u16Denominator:%d", ctrl->u8Numerator,
          ctrl->u16Denominator);
    CHECK_SIZE(src, dst);
    CHECK(src->eType == E_MI_IVE_IMAGE_TYPE_S16C1 || src->eType == E_MI_IVE_IMAGE_TYPE_U16C1, "err src type=%d",
          src->eType);
    CHECK(is_8bit(dst->eType), "err dst type=%d", dst->eType);
    return MI_SUCCESS;
}

MI_S32 ive_check_ord_stat_filter(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_OrdStatFilter_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_ORD_STAT_FILTER_MODE_ENUM_MAX);
    return check_gray_pair(src, dst);
}

MI_S32 ive_check_map(MI_IVE_SrcImage_t *src, MI_IVE_SrcMemInfo_t *map, MI_IVE_DstImage_t *dst)
{
    CHECK_PTR(src);
    CHECK_PTR(map);
    CHECK_PTR(map->pu8VirAddr);
    CHECK_PTR(dst);
    return check_gray_pair(src, dst);
}

MI_S32 ive_check_equalize_hist(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_EqualizeHistCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_PTR(ctrl->stMem.pu8VirAddr);
    CHECK(ctrl->stMem.u32Size >= EQUALIZE_MEM_SIZE, "err mem size=%d, require %d", ctrl->stMem.u32Size,
          EQUALIZE_MEM_SIZE);
    return check_gray_pair(src, dst);
}

static MI_S32 check_weighted_sum(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst, MI_U32 x,
                                 MI_U32 y)
{
    CHECK(x + y == FULL_WEIGHT, "X(%d)+Y(%d) != 65536", x, y);
    return ive_check_logic(src1, src2, dst);
}

MI_S32 ive_check_add(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst, MI_IVE_AddCtrl_t *ctrl)
{
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_ADD_MODE_MAX);
    return check_weighted_sum(src1, src2, dst, ctrl->u0q16X, ctrl->u0q16Y);
}

MI_S32 ive_check_add_ex(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                        MI_IVE_AddExCtrl_t *ctrl)
{
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_ADD_EX_MODE_MAX);
    return check_weighted_sum(src1, src2, dst, ctrl->u0q16X, ctrl->u0q16Y);
}

MI_S32 ive_check_ncc(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstMemInfo_t *dst)
{
    CHECK_PTR(src1);
    CHECK_PTR(src2);
    CHECK_PTR(dst);
    CHECK_PTR(dst->pu8VirAddr);
    CHECK(dst->u32Size >= sizeof(MI_IVE_NccDstMem_t), "err dst size=%d, required %d", dst->u32Size,
          (int)sizeof(MI_IVE_NccDstMem_t));
    return check_gray_pair(src1, src2);
}

MI_S32 ive_check_ccl(MI_IVE_SrcImage_t *image, MI_IVE_DstMemInfo_t *blob, MI_IVE_CclCtrl_t *ctrl)
{
    CHECK_PTR(image);
    CHECK_PTR(blob);
    CHECK_PTR(blob->pu8VirAddr);
    CHECK_PTR(ctrl);
    CHECK(blob->u32Size >= sizeof(MI_IVE_CcBlob_t), "err blob size=%d, required %d", blob->u32Size,
          (int)sizeof(MI_IVE_CcBlob_t));
    CHECK(ctrl->u16Step, "err step(%d)", ctrl->u16Step);
    CHECK_MODE(ctrl->eCclMode, E_MI_IVE_CCL_MODE_MAX);
    CHECK_TYPE(image, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_gmm(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *fg, MI_IVE_DstImage_t *bg, MI_IVE_MemInfo_t *model,
                     MI_IVE_GmmCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(fg);
    CHECK_PTR(bg);
    CHECK_PTR(model);
    CHECK_PTR(ctrl);
    CHECK(ctrl->u8ModelNum == 3 || ctrl->u8ModelNum == 5, "err model num(%d)", ctrl->u8ModelNum);
    CHECK(ctrl->u0q16LearnRate && ctrl->u0q16BgRatio, "err params, learn rate(%d), bg ratio(%d)", ctrl->u0q16LearnRate,
          ctrl->u0q16BgRatio);
    CHECK_SIZE(src, fg);
    CHECK_SIZE(src, bg);
    CHECK(src->eType == E_MI_IVE_IMAGE_TYPE_U8C1 || src->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE, "err src type=%d",
          src->eType);
    CHECK_TYPE(fg, E_MI_IVE_IMAGE_TYPE_U8C1);
    CHECK_TYPE(bg, src->eType);
    return MI_SUCCESS;
}

MI_S32 ive_check_canny_hys_edge(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *edge, MI_IVE_DstMemInfo_t *stack,
                                MI_IVE_CannyHysEdgeCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(edge);
    CHECK_PTR(stack);
    CHECK_PTR(ctrl);
    CHECK(ctrl->u16LowThr <= ctrl->u16HighThr && ctrl->u16HighThr <= MAX_CANNY_THRESH, "err u16LowThr=%d, u16HighThr=%d",
          ctrl->u16LowThr, ctrl->u16HighThr);
    return check_gray_pair(src, edge);
}

MI_S32 ive_check_canny_edge(MI_IVE_SrcImage_t *edge, MI_IVE_MemInfo_t *stack)
{
    CHECK_PTR(edge);
    CHECK_PTR(stack);
    CHECK_TYPE(edge, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_lbp(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst, MI_IVE_LbpCtrrl_t *ctrl)
{
    CHECK_PTR(src1);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_LBP_CMP_MODE_MAX);
    CHECK_MODE(ctrl->chMode, E_MI_IVE_LBP_CHAL_MODE_MAX);
    if (ctrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2)
    {
        CHECK_PTR(src2);
        CHECK_SIZE(src2, dst);
        CHECK_TYPE(src2, E_MI_IVE_IMAGE_TYPE_U8C1);
    }
    return check_gray_pair(src1, dst);
}

MI_S32 ive_check_norm_grad(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *hor, MI_IVE_DstImage_t *ver, MI_IVE_DstImage_t *both,
                           MI_IVE_NormGradCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eOutCtrl, E_MI_IVE_NORM_GRAD_OUT_CTRL_MAX);
    CHECK_RANGE(ctrl->u8Norm, 0, MAX_NORM);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_U8C1);
    if (ctrl->eOutCtrl != E_MI_IVE_NORM_GRAD_OUT_CTRL_VER)
    {
        CHECK_PTR(hor);
        CHECK_TYPE(hor, E_MI_IVE_IMAGE_TYPE_S8C1);
        CHECK_SIZE(src, hor);
    }
    if (ctrl->eOutCtrl != E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR)
    {
        CHECK_PTR(ver);
        CHECK_TYPE(ver, E_MI_IVE_IMAGE_TYPE_S8C1);
        CHECK_SIZE(src, ver);
    }
    if (ctrl->eOutCtrl == E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE)
    {
        CHECK_PTR(both);
        CHECK_TYPE(both, E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE);
        CHECK(both->u16Width >= src->u16Width && both->u16Height >= src->u16Height, "err src w/h=%d/%d and both w/h=%d/%d",
              src->u16Width, src->u16Height, both->u16Width, both->u16Height);
    }
    return MI_SUCCESS;
}

MI_S32 ive_check_lk_optical_flow(MI_IVE_SrcImage_t *pre, MI_IVE_SrcImage_t *cur, MI_IVE_SrcMemInfo_t *points,
                                 MI_IVE_MemInfo_t *mv, MI_IVE_LkOpticalFlowCtrl_t *ctrl)
{
    CHECK_PTR(pre);
    CHECK_PTR(cur);
    CHECK_PTR(points);
    CHECK_PTR(mv);
    CHECK_PTR(ctrl);
    CHECK_RANGE(ctrl->u16CornerNum, 1, MAX_CORNERS);
    CHECK_RANGE(ctrl->u8IterCount, 1, MAX_ITERATIONS);
    CHECK(ctrl->u0q8MinEigThr && ctrl->u0q8Epsilon, "err u0q8MinEigThr=%d, u0q8Epsilon=%d", ctrl->u0q8MinEigThr,
          ctrl->u0q8Epsilon);
    return check_gray_pair(pre, cur);
}

MI_S32 ive_check_sad(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *sad, MI_IVE_DstImage_t *thr,
                     MI_IVE_SadCtrl_t *ctrl)
{
    CHECK_PTR(src1);
    CHECK_PTR(src2);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eOutCtrl, E_MI_IVE_SAD_OUT_CTRL_MAX);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_SAD_MODE_MAX);
    if (ctrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_THRESH)
    {
        CHECK_PTR(sad);
        CHECK(sad->eType == E_MI_IVE_IMAGE_TYPE_U8C1 || sad->eType == E_MI_IVE_IMAGE_TYPE_U16C1, "err sad type=%d",
              sad->eType);
    }
    if (ctrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD && ctrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD)
    {
        CHECK_PTR(thr);
        CHECK_TYPE(thr, E_MI_IVE_IMAGE_TYPE_U8C1);
    }
    return check_gray_pair(src1, src2);
}

MI_S32 ive_check_resize(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MVE_IVE_ResizeCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eResizeMethod, E_MI_IVE_RESIZE_METHOD_MAX);
    if (ctrl->eResizeMethod == E_MI_IVE_RESIZE_METHOD_AREA)
        CHECK(dst->u16Width <= src->u16Width && dst->u16Height <= src->u16Height,
              "err dst w/h(%d/%d) in area mode, src(%d/%d)", dst->u16Width, dst->u16Height, src->u16Width, src->u16Height);
    CHECK(src->eType == dst->eType, "err src type(%d), dst type(%d)", src->eType, dst->eType);
    CHECK(src->eType == E_MI_IVE_IMAGE_TYPE_U8C1 || src->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP
              || src->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE || src->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR,
          "err src type(%d)", src->eType);
    return MI_SUCCESS;
}

MI_S32 ive_check_bernsen(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MVE_IVE_BernsenCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->enMode, E_MI_IVE_BERNSEN_MODE_MAX);
    CHECK(ctrl->u8WinSize == 3 || ctrl->u8WinSize == 5, "err u8WinSize=%d", ctrl->u8WinSize);
    return check_gray_pair(src, dst);
}

MI_S32 ive_check_adp_thresh(MI_IVE_SrcImage_t *src, MI_IVE_SrcImage_t *integ, MI_IVE_DstImage_t *dst,
                            MVE_IVE_AdpThreshCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(integ);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_RANGE(ctrl->u8RateThr, 1, ADP_MAX_RATE);
    CHECK_RANGE(ctrl->u8HalfMaskx, 1, ADP_MAX_HALF);
    CHECK_RANGE(ctrl->u8HalfMasky, 1, ADP_MAX_HALF);
    CHECK(ctrl->u8ValueThr, "err u8ValueThr=%d", ctrl->u8ValueThr);
    CHECK_RANGE(src->u16Width, 2 * ctrl->u8HalfMaskx + 2, ADP_MAX_SIZE - 2 * ctrl->u8HalfMaskx);
    CHECK_RANGE(src->u16Height, 2 * ctrl->u8HalfMasky + 2, ADP_MAX_SIZE - 2 * ctrl->u8HalfMasky);
    CHECK_SIZE(src, integ);
    CHECK_TYPE(integ, E_MI_IVE_IMAGE_TYPE_U32C1);
    return check_gray_pair(src, dst);
}

MI_S32 ive_check_line_filter_hor(MI_IVE_SrcImage_t *image, MVE_IVE_LineFilterHorCtrl_t *ctrl)
{
    CHECK_PTR(image);
    CHECK_PTR(ctrl);
    CHECK_RANGE(ctrl->u8GapMinLen, 1, 20);
    CHECK_RANGE(ctrl->u8DensityThr, 1, 50);
    CHECK_RANGE(ctrl->u8HorThr, 1, 50);
    CHECK_TYPE(image, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_line_filter_ver(MI_IVE_SrcImage_t *image, MVE_IVE_LineFilterVerCtrl_t *ctrl)
{
    CHECK_PTR(image);
    CHECK_PTR(ctrl);
    CHECK_RANGE(ctrl->u8VerThr, 1, 64);
    CHECK_TYPE(image, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_noise_remove_hor(MI_IVE_SrcImage_t *image, MVE_IVE_NoiseRemoveHorCtrl_t *ctrl)
{
    CHECK_PTR(image);
    CHECK_PTR(ctrl);
    CHECK_RANGE(ctrl->u8HorThr, 1, 100);
    CHECK_RANGE(ctrl->u8HorThrMax, 1, 100);
    CHECK_TYPE(image, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_noise_remove_ver(MI_IVE_SrcImage_t *image, MVE_IVE_NoiseRemoveVerCtrl_t *ctrl)
{
    CHECK_PTR(image);
    CHECK_PTR(ctrl);
    CHECK_RANGE(ctrl->u8VerThr, 1, 100);
    CHECK_RANGE(ctrl->u8VerThrMax, 1, 100);
    CHECK_TYPE(image, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_acc(MI_IVE_SrcImage_t *src0, MI_IVE_SrcImage_t *src1, MI_IVE_DstImage_t *dst, MVE_IVE_AccCtrl_t *ctrl)
{
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->enMode, E_MI_IVE_ACC_MODE_MAX);
    return ive_check_logic(src0, src1, dst);
}

MI_S32 ive_check_bat(MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *hor, MI_IVE_DstMemInfo_t *ver, MVE_IVE_BatCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->enMode, E_MI_IVE_BAT_OUT_CTRL_MAX);
    if (ctrl->enMode != E_MI_IVE_BAT_OUT_CTRL_VER)
        CHECK_PTR(hor);
    if (ctrl->enMode != E_MI_IVE_BAT_OUT_CTRL_HOR)
        CHECK_PTR(ver);
    CHECK_TYPE(src, E_MI_IVE_IMAGE_TYPE_U8C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_matrix_transform(MI_IVE_SrcImage_t *const src[], MI_IVE_DstImage_t *const dst[],
                                  MI_IVE_MatrTranfCtrl_t *ctrl)
{
    int channels;
    int i;

    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->enMode, E_MI_IVE_MATRIX_TRANSFORM_TYPE_MAX);
    CHECK_MODE(ctrl->enCtrlMode, E_MI_IVE_MATRIX_TRANSFORM_CTRL_MAX);
    channels = ctrl->enMode - E_MI_IVE_MATRIX_TRANSFORM_TYPE_C1 + 1;
    for (i = 0; i < channels; i++)
    {
        CHECK_PTR(src[i]);
        CHECK_PTR(dst[i]);
        CHECK_SIZE(src[i], dst[i]);
        CHECK_SIZE(src[0], src[i]);
        CHECK_TYPE(src[i], E_MI_IVE_IMAGE_TYPE_S32C1);
        CHECK_TYPE(dst[i], E_MI_IVE_IMAGE_TYPE_S32C1);
    }
    return MI_SUCCESS;
}

MI_S32 ive_check_image_dot(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst)
{
    CHECK_PTR(src1);
    CHECK_PTR(src2);
    CHECK_PTR(dst);
    CHECK_SIZE(src1, dst);
    CHECK_SIZE(src2, dst);
    CHECK_TYPE(src1, E_MI_IVE_IMAGE_TYPE_S32C1);
    CHECK_TYPE(src2, E_MI_IVE_IMAGE_TYPE_S32C1);
    CHECK_TYPE(dst, E_MI_IVE_IMAGE_TYPE_S32C1);
    return MI_SUCCESS;
}

MI_S32 ive_check_alpha_blending(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_SrcImage_t *alpha,
                                MI_IVE_DstImage_t *dst)
{
    MI_S32 ret = ive_check_logic(src1, src2, dst);

    if (ret)
        return ret;
    CHECK_PTR(alpha);
    return check_gray_pair(alpha, dst);
}

MI_S32 ive_check_shift_detector(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *x,
                                MI_IVE_DstImage_t *y, MI_IVE_SHIFT_DETECT_CTRL_t *ctrl)
{
    CHECK_PTR(src1);
    CHECK_PTR(src2);
    CHECK_PTR(x);
    CHECK_PTR(y);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->enMode, E_MI_IVE_SHIFT_DETECT_MODE_MAX);
    CHECK(ctrl->u16Left + ctrl->u16Width <= src1->u16Width && ctrl->u16Top + ctrl->u16Height <= src1->u16Height,
          "the position of tracking ROI exceeds the image size");
    CHECK_SIZE(x, y);
    return check_gray_pair(src1, src2);
}

MI_S32 ive_check_median_filter(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_MedianFilterCtrl_t *ctrl)
{
    CHECK_PTR(src);
    CHECK_PTR(dst);
    CHECK_PTR(ctrl);
    CHECK_MODE(ctrl->eMode, E_MI_IVE_MEDIAN_FILTER_MODE_MAX);
    CHECK_MODE(ctrl->eKernelSize, MI_IVE_MEDIAN_FILTER_KERNEL_SIZE_MAX);
    CHECK_SIZE(src, dst);
    CHECK(src->eType == dst->eType, "err src type=%d and dst type=%d", src->eType, dst->eType);
    CHECK(src->eType == E_MI_IVE_IMAGE_TYPE_U8C1 || src->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE, "err img type=%d",
          src->eType);
    return MI_SUCCESS;
}
