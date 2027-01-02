#include <string.h>

#include "mve_extra.h"

#undef MI_MVE_16BitTo8Bit
#undef MI_MVE_Acc
#undef MI_MVE_Add
#undef MI_MVE_AdpThresh
#undef MI_MVE_AllocateBuffer
#undef MI_MVE_AllocateImage
#undef MI_MVE_AlphaBlending
#undef MI_MVE_And
#undef MI_MVE_BAT
#undef MI_MVE_Bernsen
#undef MI_MVE_CCL
#undef MI_MVE_CCL_PureC
#undef MI_MVE_CSC
#undef MI_MVE_CannyEdge
#undef MI_MVE_CannyEdge_PureC
#undef MI_MVE_CannyHysEdge
#undef MI_MVE_CannyHysEdge_PureC
#undef MI_MVE_ConfigPadding
#undef MI_MVE_DeinterleaveBgr
#undef MI_MVE_DeinterleaveUv
#undef MI_MVE_Dilate
#undef MI_MVE_EqualizeHist
#undef MI_MVE_EqualizeHist_PureC
#undef MI_MVE_Erode
#undef MI_MVE_Filter
#undef MI_MVE_FilterAndCSC
#undef MI_MVE_FreeBuffer
#undef MI_MVE_FreeImage
#undef MI_MVE_GMM
#undef MI_MVE_GMM_PureC
#undef MI_MVE_Hist
#undef MI_MVE_ImageHistMatch
#undef MI_MVE_Image_Dot
#undef MI_MVE_Init
#undef MI_MVE_Integ
#undef MI_MVE_InterleaveBgr
#undef MI_MVE_InterleaveUv
#undef MI_MVE_LBP
#undef MI_MVE_LKOpticalFlow
#undef MI_MVE_LKOpticalFlow_PureC
#undef MI_MVE_LK_Optical_Flow_SelectGoodFeatures
#undef MI_MVE_LineFilterHor
#undef MI_MVE_LineFilterVer
#undef MI_MVE_MagAndAng
#undef MI_MVE_Map
#undef MI_MVE_Matrix_Transform
#undef MI_MVE_Median_Filter
#undef MI_MVE_MultibandBlending
#undef MI_MVE_NCC
#undef MI_MVE_NoiseRemoveHor
#undef MI_MVE_NoiseRemoveVer
#undef MI_MVE_NormGrad
#undef MI_MVE_NormGrad_PureC
#undef MI_MVE_OptimalSeam
#undef MI_MVE_Or
#undef MI_MVE_OrdStatFilter
#undef MI_MVE_Otsu
#undef MI_MVE_RadonHor
#undef MI_MVE_RadonVer
#undef MI_MVE_Resize
#undef MI_MVE_SAD
#undef MI_MVE_Shift_Detector
#undef MI_MVE_Shift_Detector_Simd
#undef MI_MVE_Sobel
#undef MI_MVE_Sub
#undef MI_MVE_Thresh
#undef MI_MVE_Thresh_S16
#undef MI_MVE_Thresh_U16
#undef MI_MVE_Uninit
#undef MI_MVE_Xor
#undef MI_MVE_YUV420Pto444
#undef MI_MVE_YUV444to420P

#pragma GCC visibility push(default)

struct mve_image
{
    MI_IVE_ImageType_e type;
    MI_U32             phys[MVE_IMAGE_PLANES];
    MI_U8 *            virt[MVE_IMAGE_PLANES];
    MI_U16             stride[MVE_IMAGE_PLANES];
    MI_U16             width;
    MI_U16             height;
    MI_U16             reserved;
};

struct mve_memory
{
    MI_U32 phys;
    MI_U8 *virt;
    MI_U32 size;
};

struct mve_equalize_ctrl
{
    struct mve_memory memory;
};

struct mve_canny_ctrl
{
    struct mve_memory memory;
    MI_U16            low_threshold;
    MI_U16            high_threshold;
    MI_S8             mask[MI_IVE_MASK_SIZE_5X5];
};

struct mve_match_ctrl
{
    MVE_IVE_HistMatchMode_e mode;
    struct mve_memory       memory;
};

struct mve_matrix_ctrl
{
    MVE_IVE_MatrTranfMode_e mode;
    int                          rounding;
    MI_S32                       matrix[9];
};

static MI_IVE_Image_t *widen_image(MI_IVE_Image_t *wide, const struct mve_image *image)
{
    int i;

    if (!image)
        return NULL;
    wide->eType = image->type;
    for (i = 0; i < MVE_IMAGE_PLANES; i++)
    {
        wide->aphyPhyAddr[i]  = image->phys[i];
        wide->apu8VirAddr[i]  = image->virt[i];
        wide->azu16Stride[i] = image->stride[i];
    }
    wide->u16Width    = image->width;
    wide->u16Height   = image->height;
    wide->u16Reserved = image->reserved;
    return wide;
}

static void narrow_image(struct mve_image *image, const MI_IVE_Image_t *wide)
{
    int i;

    image->type = wide->eType;
    for (i = 0; i < MVE_IMAGE_PLANES; i++)
    {
        image->phys[i]   = wide->aphyPhyAddr[i];
        image->virt[i]   = wide->apu8VirAddr[i];
        image->stride[i] = wide->azu16Stride[i];
    }
    image->width    = wide->u16Width;
    image->height   = wide->u16Height;
    image->reserved = wide->u16Reserved;
}

static MI_IVE_MemInfo_t *widen_memory(MI_IVE_MemInfo_t *wide, const struct mve_memory *memory)
{
    if (!memory)
        return NULL;
    wide->phyPhyAddr = memory->phys;
    wide->pu8VirAddr = memory->virt;
    wide->u32Size    = memory->size;
    return wide;
}

static void narrow_memory(struct mve_memory *memory, const MI_IVE_MemInfo_t *wide)
{
    memory->phys = wide->phyPhyAddr;
    memory->virt = wide->pu8VirAddr;
    memory->size = wide->u32Size;
}

static MI_IVE_EqualizeHistCtrl_t *widen_equalize_ctrl(MI_IVE_EqualizeHistCtrl_t *wide, const struct mve_equalize_ctrl *ctrl)
{
    if (!ctrl)
        return NULL;
    widen_memory(&wide->stMem, &ctrl->memory);
    return wide;
}

static MI_IVE_CannyHysEdgeCtrl_t *widen_canny_ctrl(MI_IVE_CannyHysEdgeCtrl_t *wide, const struct mve_canny_ctrl *ctrl)
{
    if (!ctrl)
        return NULL;
    widen_memory(&wide->stMem, &ctrl->memory);
    wide->u16LowThr  = ctrl->low_threshold;
    wide->u16HighThr = ctrl->high_threshold;
    memcpy(wide->as8Mask, ctrl->mask, sizeof(wide->as8Mask));
    return wide;
}

static MVE_IVE_HistMatchCtrl_t *widen_match_ctrl(MVE_IVE_HistMatchCtrl_t *wide, const struct mve_match_ctrl *ctrl)
{
    if (!ctrl)
        return NULL;
    wide->enMode = ctrl->mode;
    widen_memory(&wide->stMem, &ctrl->memory);
    return wide;
}

struct mve_handle *MI_MVE_Init(void)
{
    return mve_call_Init();
}

MI_S32 MI_MVE_Uninit(struct mve_handle *mve)
{
    return mve_call_Uninit(mve);
}

MI_S32 MI_MVE_ConfigPadding(struct mve_handle *mve, int mode)
{
    return mve_call_ConfigPadding(mve, mode);
}

MI_S32 MI_MVE_OptimalSeam(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstDst,
                          const struct mve_image *pstSrc2, const struct mve_memory *pstMem,
                          MVE_IVE_OptimalSeamCtrl_t *pstCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstSrc1_wide;
    MI_IVE_Image_t   pstDst_wide;
    MI_IVE_Image_t   pstSrc2_wide;
    MI_IVE_MemInfo_t pstMem_wide;

    return mve_call_OptimalSeam(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstDst_wide, pstDst),
                                widen_image(&pstSrc2_wide, pstSrc2), widen_memory(&pstMem_wide, pstMem), pstCtrl,
                                bInstant);
}

MI_S32 MI_MVE_AllocateImage(struct mve_handle *mve, struct mve_image *image, MI_IVE_ImageType_e type, MI_U32 stride,
                            MI_U16 width, MI_U16 height, const char *name, int location)
{
    MI_IVE_Image_t wide;
    MI_S32         ret = mve_call_AllocateImage(mve, widen_image(&wide, image), type, stride, width, height, name, location);

    if (image)
        narrow_image(image, &wide);
    return ret;
}

MI_S32 MI_MVE_FreeImage(struct mve_handle *mve, struct mve_image *image)
{
    MI_IVE_Image_t wide;
    MI_S32         ret = mve_call_FreeImage(mve, widen_image(&wide, image));

    if (image)
        narrow_image(image, &wide);
    return ret;
}

MI_S32 MI_MVE_AllocateBuffer(struct mve_handle *mve, struct mve_memory *buffer, MI_U32 size, const char *name, int location)
{
    MI_IVE_MemInfo_t wide;
    MI_S32           ret = mve_call_AllocateBuffer(mve, widen_memory(&wide, buffer), size, name, location);

    if (buffer)
        narrow_memory(buffer, &wide);
    return ret;
}

MI_S32 MI_MVE_FreeBuffer(struct mve_handle *mve, struct mve_memory *buffer)
{
    MI_IVE_MemInfo_t wide;
    MI_S32           ret = mve_call_FreeBuffer(mve, widen_memory(&wide, buffer));

    if (buffer)
        narrow_memory(buffer, &wide);
    return ret;
}

MI_S32 MI_MVE_Matrix_Transform(struct mve_handle *mve, const struct mve_image *src1, const struct mve_image *src2,
                               const struct mve_image *src3, const struct mve_image *dst1, const struct mve_image *dst2,
                               const struct mve_image *dst3, const struct mve_matrix_ctrl *ctrl, MI_BOOL instant)
{
    MI_IVE_Image_t         src1_wide, src2_wide, src3_wide;
    MI_IVE_Image_t         dst1_wide, dst2_wide, dst3_wide;
    MI_IVE_MatrTranfCtrl_t wide;

    if (!ctrl)
        return MVE_ERR_ILLEGAL_PARAM;
    wide.enMode = ctrl->mode;
    memcpy(wide.s32MatrixArray, ctrl->matrix, sizeof(wide.s32MatrixArray));
    return mve_call_Matrix_Transform(mve, widen_image(&src1_wide, src1), widen_image(&src2_wide, src2),
                                     widen_image(&src3_wide, src3), widen_image(&dst1_wide, dst1),
                                     widen_image(&dst2_wide, dst2), widen_image(&dst3_wide, dst3), &wide, instant);
}

MI_S32 MI_MVE_16BitTo8Bit(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                          MI_IVE_16bitTo8BitCtrl_t *pst16BitTo8BitCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_16BitTo8Bit(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst),
                                pst16BitTo8BitCtrl, bInstant);
}

MI_S32 MI_MVE_Acc(struct mve_handle *mve, const struct mve_image *pstSrc0, const struct mve_image *pstSrc1,
                  const struct mve_image *pstDst, MVE_IVE_AccCtrl_t *pstAccCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc0_wide;
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Acc(mve, widen_image(&pstSrc0_wide, pstSrc0), widen_image(&pstSrc1_wide, pstSrc1),
                        widen_image(&pstDst_wide, pstDst), pstAccCtrl, bInstant);
}

MI_S32 MI_MVE_Add(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                  const struct mve_image *pstDst, MI_IVE_AddCtrl_t *pstAddCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Add(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                        widen_image(&pstDst_wide, pstDst), pstAddCtrl, bInstant);
}

MI_S32 MI_MVE_AdpThresh(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstInteg,
                        const struct mve_image *pstDst, MVE_IVE_AdpThreshCtrl_t *pstAdpThrCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstInteg_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_AdpThresh(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstInteg_wide, pstInteg),
                              widen_image(&pstDst_wide, pstDst), pstAdpThrCtrl, bInstant);
}

MI_S32 MI_MVE_AlphaBlending(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                            const struct mve_image *pstAlpha, const struct mve_image *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstAlpha_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_AlphaBlending(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                                  widen_image(&pstAlpha_wide, pstAlpha), widen_image(&pstDst_wide, pstDst), bInstant);
}

MI_S32 MI_MVE_And(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                  const struct mve_image *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_And(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                        widen_image(&pstDst_wide, pstDst), bInstant);
}

MI_S32 MI_MVE_BAT(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_memory *pstDstH,
                  const struct mve_memory *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstSrc_wide;
    MI_IVE_MemInfo_t pstDstH_wide;
    MI_IVE_MemInfo_t pstDstV_wide;

    return mve_call_BAT(mve, widen_image(&pstSrc_wide, pstSrc), widen_memory(&pstDstH_wide, pstDstH),
                        widen_memory(&pstDstV_wide, pstDstV), pstCtrl, bInstant);
}

MI_S32 MI_MVE_Bernsen(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                      MVE_IVE_BernsenCtrl_t *pstBernsenCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Bernsen(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstBernsenCtrl,
                            bInstant);
}

MI_S32 MI_MVE_CannyEdge(struct mve_handle *mve, const struct mve_image *pstEdge, const struct mve_memory *pstStack,
                        MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstEdge_wide;
    MI_IVE_MemInfo_t pstStack_wide;

    return mve_call_CannyEdge(mve, widen_image(&pstEdge_wide, pstEdge), widen_memory(&pstStack_wide, pstStack),
                              bInstant);
}

MI_S32 MI_MVE_CannyEdge_PureC(struct mve_handle *mve, const struct mve_image *pstEdge,
                              const struct mve_memory *pstStack, MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstEdge_wide;
    MI_IVE_MemInfo_t pstStack_wide;

    return mve_call_CannyEdge_PureC(mve, widen_image(&pstEdge_wide, pstEdge), widen_memory(&pstStack_wide, pstStack),
                                    bInstant);
}

MI_S32 MI_MVE_CannyHysEdge(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstEdge,
                           const struct mve_memory *pstStack, const struct mve_canny_ctrl *pstCannyHysEdgeCtrl,
                           MI_BOOL bInstant)
{
    MI_IVE_Image_t            pstSrc_wide;
    MI_IVE_Image_t            pstEdge_wide;
    MI_IVE_MemInfo_t          pstStack_wide;
    MI_IVE_CannyHysEdgeCtrl_t pstCannyHysEdgeCtrl_wide;

    return mve_call_CannyHysEdge(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstEdge_wide, pstEdge),
                                 widen_memory(&pstStack_wide, pstStack),
                                 widen_canny_ctrl(&pstCannyHysEdgeCtrl_wide, pstCannyHysEdgeCtrl), bInstant);
}

MI_S32 MI_MVE_CannyHysEdge_PureC(struct mve_handle *mve, const struct mve_image *pstSrc,
                                 const struct mve_image *pstEdge, const struct mve_memory *pstStack,
                                 const struct mve_canny_ctrl *pstCannyHysEdgeCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t            pstSrc_wide;
    MI_IVE_Image_t            pstEdge_wide;
    MI_IVE_MemInfo_t          pstStack_wide;
    MI_IVE_CannyHysEdgeCtrl_t pstCannyHysEdgeCtrl_wide;

    return mve_call_CannyHysEdge_PureC(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstEdge_wide, pstEdge),
                                       widen_memory(&pstStack_wide, pstStack),
                                       widen_canny_ctrl(&pstCannyHysEdgeCtrl_wide, pstCannyHysEdgeCtrl), bInstant);
}

MI_S32 MI_MVE_CCL(struct mve_handle *mve, const struct mve_image *pstSrcDst, MI_IVE_CcBlob_t *pstBlob,
                  MI_IVE_CclCtrl_t *pstCclCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrcDst_wide;

    return mve_call_CCL(mve, widen_image(&pstSrcDst_wide, pstSrcDst), pstBlob, pstCclCtrl, bInstant);
}

MI_S32 MI_MVE_CSC(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                  MI_IVE_CscCtrl_t *pstCscCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_CSC(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstCscCtrl,
                        bInstant);
}

MI_S32 MI_MVE_DeinterleaveBgr(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_DeinterleaveBgr(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst));
}

MI_S32 MI_MVE_DeinterleaveUv(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_DeinterleaveUv(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst));
}

MI_S32 MI_MVE_Dilate(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                     MI_IVE_DilateCtrl_t *pstDilateCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Dilate(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstDilateCtrl,
                           bInstant);
}

MI_S32 MI_MVE_EqualizeHist(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                           const struct mve_equalize_ctrl *pstEqualizeHistCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t            pstSrc_wide;
    MI_IVE_Image_t            pstDst_wide;
    MI_IVE_EqualizeHistCtrl_t pstEqualizeHistCtrl_wide;

    return mve_call_EqualizeHist(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst),
                                 widen_equalize_ctrl(&pstEqualizeHistCtrl_wide, pstEqualizeHistCtrl), bInstant);
}

MI_S32 MI_MVE_Erode(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                    MI_IVE_ErodeCtrl_t *pstErodeCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Erode(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstErodeCtrl,
                          bInstant);
}

MI_S32 MI_MVE_Filter(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                     MI_IVE_FilterCtrl_t *pstFltCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Filter(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstFltCtrl,
                           bInstant);
}

MI_S32 MI_MVE_FilterAndCSC(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                           MI_IVE_FilterAndCscCtrl_t *pstFltCscCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_FilterAndCSC(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst),
                                 pstFltCscCtrl, bInstant);
}

MI_S32 MI_MVE_GMM(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstFg,
                  const struct mve_image *pstBg, const struct mve_memory *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl,
                  MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstSrc_wide;
    MI_IVE_Image_t   pstFg_wide;
    MI_IVE_Image_t   pstBg_wide;
    MI_IVE_MemInfo_t pstModel_wide;

    return mve_call_GMM(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstFg_wide, pstFg),
                        widen_image(&pstBg_wide, pstBg), widen_memory(&pstModel_wide, pstModel), pstGmmCtrl, bInstant);
}

MI_S32 MI_MVE_GMM_PureC(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstFg,
                        const struct mve_image *pstBg, const struct mve_memory *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl,
                        MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstSrc_wide;
    MI_IVE_Image_t   pstFg_wide;
    MI_IVE_Image_t   pstBg_wide;
    MI_IVE_MemInfo_t pstModel_wide;

    return mve_call_GMM_PureC(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstFg_wide, pstFg),
                              widen_image(&pstBg_wide, pstBg), widen_memory(&pstModel_wide, pstModel), pstGmmCtrl,
                              bInstant);
}

MI_S32 MI_MVE_Hist(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_memory *pstDst,
                   MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstSrc_wide;
    MI_IVE_MemInfo_t pstDst_wide;

    return mve_call_Hist(mve, widen_image(&pstSrc_wide, pstSrc), widen_memory(&pstDst_wide, pstDst), bInstant);
}

MI_S32 MI_MVE_Image_Dot(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                        const struct mve_image *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Image_Dot(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                              widen_image(&pstDst_wide, pstDst), bInstant);
}

MI_S32 MI_MVE_ImageHistMatch(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                             const struct mve_match_ctrl *pstCtrl)
{
    MI_IVE_Image_t          pstSrc1_wide;
    MI_IVE_Image_t          pstSrc2_wide;
    MVE_IVE_HistMatchCtrl_t pstCtrl_wide;

    return mve_call_ImageHistMatch(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                                   widen_match_ctrl(&pstCtrl_wide, pstCtrl));
}

MI_S32 MI_MVE_Integ(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                    MI_IVE_IntegCtrl_t *pstIntegCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Integ(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstIntegCtrl,
                          bInstant);
}

MI_S32 MI_MVE_InterleaveBgr(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_InterleaveBgr(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst));
}

MI_S32 MI_MVE_InterleaveUv(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_InterleaveUv(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst));
}

MI_S32 MI_MVE_LBP(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                  const struct mve_image *pstDst, MI_IVE_LbpCtrrl_t *pstLbpCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_LBP(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                        widen_image(&pstDst_wide, pstDst), pstLbpCtrl, bInstant);
}

MI_S32 MI_MVE_LineFilterHor(struct mve_handle *mve, const struct mve_image *pstSrcDst,
                            MVE_IVE_LineFilterHorCtrl_t *pstLineFilterHorCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrcDst_wide;

    return mve_call_LineFilterHor(mve, widen_image(&pstSrcDst_wide, pstSrcDst), pstLineFilterHorCtrl, bInstant);
}

MI_S32 MI_MVE_LineFilterVer(struct mve_handle *mve, const struct mve_image *pstSrcDst,
                            MVE_IVE_LineFilterVerCtrl_t *pstLineFilterVerCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrcDst_wide;

    return mve_call_LineFilterVer(mve, widen_image(&pstSrcDst_wide, pstSrcDst), pstLineFilterVerCtrl, bInstant);
}

MI_S32 MI_MVE_LKOpticalFlow(struct mve_handle *mve, const struct mve_image *pstSrcPre,
                            const struct mve_image *pstSrcCur, const struct mve_memory *pstPoint,
                            const struct mve_memory *pstMv, MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl,
                            MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstSrcPre_wide;
    MI_IVE_Image_t   pstSrcCur_wide;
    MI_IVE_MemInfo_t pstPoint_wide;
    MI_IVE_MemInfo_t pstMv_wide;

    return mve_call_LKOpticalFlow(mve, widen_image(&pstSrcPre_wide, pstSrcPre),
                                  widen_image(&pstSrcCur_wide, pstSrcCur), widen_memory(&pstPoint_wide, pstPoint),
                                  widen_memory(&pstMv_wide, pstMv), pstLkOptiFlowCtrl, bInstant);
}

MI_S32 MI_MVE_LKOpticalFlow_PureC(struct mve_handle *mve, const struct mve_image *pstSrcPre,
                                  const struct mve_image *pstSrcCur, const struct mve_memory *pstPoint,
                                  const struct mve_memory *pstMv, MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl,
                                  MI_BOOL bInstant)
{
    MI_IVE_Image_t   pstSrcPre_wide;
    MI_IVE_Image_t   pstSrcCur_wide;
    MI_IVE_MemInfo_t pstPoint_wide;
    MI_IVE_MemInfo_t pstMv_wide;

    return mve_call_LKOpticalFlow_PureC(mve, widen_image(&pstSrcPre_wide, pstSrcPre),
                                        widen_image(&pstSrcCur_wide, pstSrcCur),
                                        widen_memory(&pstPoint_wide, pstPoint), widen_memory(&pstMv_wide, pstMv),
                                        pstLkOptiFlowCtrl, bInstant);
}

MI_S32 MI_MVE_LK_Optical_Flow_SelectGoodFeatures(struct mve_handle *mve, const struct mve_image *pstSrc,
                                                 const struct mve_memory *pstPoint,
                                                 MVE_IVE_SelectFeaturesCtrl_t *pstCtrl, MI_U8 u8Quality)
{
    MI_IVE_Image_t   pstSrc_wide;
    MI_IVE_MemInfo_t pstPoint_wide;

    return mve_call_LK_Optical_Flow_SelectGoodFeatures(mve, widen_image(&pstSrc_wide, pstSrc),
                                                       widen_memory(&pstPoint_wide, pstPoint), pstCtrl, u8Quality);
}

MI_S32 MI_MVE_MagAndAng(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDstMag,
                        const struct mve_image *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstMagAndAngCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDstMag_wide;
    MI_IVE_Image_t pstDstAng_wide;

    return mve_call_MagAndAng(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDstMag_wide, pstDstMag),
                              widen_image(&pstDstAng_wide, pstDstAng), pstMagAndAngCtrl, bInstant);
}

MI_S32 MI_MVE_Map(struct mve_handle *mve, const struct mve_image *pstSrc, const MI_U8 *table,
                  const struct mve_image *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Map(mve, widen_image(&pstSrc_wide, pstSrc), table, widen_image(&pstDst_wide, pstDst), bInstant);
}

MI_S32 MI_MVE_Median_Filter(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                            MVE_IVE_MedianFilterCtrl_t *pstCtrl)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Median_Filter(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstCtrl);
}

MI_S32 MI_MVE_MultibandBlending(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                                const struct mve_image *pstAlpha, const struct mve_image *pstDst,
                                MVE_IVE_MultibandCtrl_t *pstCtrl)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstAlpha_wide[MVE_MULTIBAND_LAYERS];
    MI_IVE_Image_t pstDst_wide;
    int            i;

    for (i = 0; pstAlpha && i < MVE_MULTIBAND_LAYERS && (!i || i < pstCtrl->u8LayerNum); i++)
        widen_image(&pstAlpha_wide[i], &pstAlpha[i]);
    return mve_call_MultibandBlending(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                                      pstAlpha ? pstAlpha_wide : NULL, widen_image(&pstDst_wide, pstDst), pstCtrl);
}

MI_S32 MI_MVE_NCC(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                  MI_IVE_NccDstMem_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;

    return mve_call_NCC(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2), pstDst,
                        bInstant);
}

MI_S32 MI_MVE_NoiseRemoveHor(struct mve_handle *mve, const struct mve_image *pstSrcDst,
                             MVE_IVE_NoiseRemoveHorCtrl_t *pstNoiseRemoveHorCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrcDst_wide;

    return mve_call_NoiseRemoveHor(mve, widen_image(&pstSrcDst_wide, pstSrcDst), pstNoiseRemoveHorCtrl, bInstant);
}

MI_S32 MI_MVE_NoiseRemoveVer(struct mve_handle *mve, const struct mve_image *pstSrcDst,
                             MVE_IVE_NoiseRemoveVerCtrl_t *pstNoiseRemoveVerCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrcDst_wide;

    return mve_call_NoiseRemoveVer(mve, widen_image(&pstSrcDst_wide, pstSrcDst), pstNoiseRemoveVerCtrl, bInstant);
}

MI_S32 MI_MVE_NormGrad(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDstH,
                       const struct mve_image *pstDstV, const struct mve_image *pstDstHV,
                       MI_IVE_NormGradCtrl_t *pstNormGradCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDstH_wide;
    MI_IVE_Image_t pstDstV_wide;
    MI_IVE_Image_t pstDstHV_wide;

    return mve_call_NormGrad(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDstH_wide, pstDstH),
                             widen_image(&pstDstV_wide, pstDstV), widen_image(&pstDstHV_wide, pstDstHV),
                             pstNormGradCtrl, bInstant);
}

MI_S32 MI_MVE_NormGrad_PureC(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDstH,
                             const struct mve_image *pstDstV, const struct mve_image *pstDstHV,
                             MI_IVE_NormGradCtrl_t *pstNormGradCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDstH_wide;
    MI_IVE_Image_t pstDstV_wide;
    MI_IVE_Image_t pstDstHV_wide;

    return mve_call_NormGrad_PureC(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDstH_wide, pstDstH),
                                   widen_image(&pstDstV_wide, pstDstV), widen_image(&pstDstHV_wide, pstDstHV),
                                   pstNormGradCtrl, bInstant);
}

MI_S32 MI_MVE_Or(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                 const struct mve_image *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Or(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                       widen_image(&pstDst_wide, pstDst), bInstant);
}

MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                            MI_IVE_OrdStatFilter_t *pstOrdStatFltCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_OrdStatFilter(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst),
                                  pstOrdStatFltCtrl, bInstant);
}

MI_S32 MI_MVE_Otsu(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                   MI_U8 *pu8Thr)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Otsu(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pu8Thr);
}

MI_S32 MI_MVE_RadonHor(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                       MVE_IVE_RadonCtrl_t *pstCtrl)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_RadonHor(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstCtrl);
}

MI_S32 MI_MVE_RadonVer(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                       MVE_IVE_RadonCtrl_t *pstCtrl)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_RadonVer(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstCtrl);
}

MI_S32 MI_MVE_Resize(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                     MVE_IVE_ResizeCtrl_t *pstResizeCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Resize(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstResizeCtrl,
                           bInstant);
}

MI_S32 MI_MVE_SAD(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                  const struct mve_image *pstSad, const struct mve_image *pstThr, MI_IVE_SadCtrl_t *pstSadCtrl,
                  MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstSad_wide;
    MI_IVE_Image_t pstThr_wide;

    return mve_call_SAD(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                        widen_image(&pstSad_wide, pstSad), widen_image(&pstThr_wide, pstThr), pstSadCtrl, bInstant);
}

MI_S32 MI_MVE_Shift_Detector(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                             const struct mve_image *pstDstX, const struct mve_image *pstDstY,
                             MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstDstX_wide;
    MI_IVE_Image_t pstDstY_wide;

    return mve_call_Shift_Detector(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                                   widen_image(&pstDstX_wide, pstDstX), widen_image(&pstDstY_wide, pstDstY), pstCtrl,
                                   bInstant);
}

MI_S32 MI_MVE_Sobel(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDstH,
                    const struct mve_image *pstDstV, MI_IVE_SobelCtrl_t *pstSobelCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDstH_wide;
    MI_IVE_Image_t pstDstV_wide;

    return mve_call_Sobel(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDstH_wide, pstDstH),
                          widen_image(&pstDstV_wide, pstDstV), pstSobelCtrl, bInstant);
}

MI_S32 MI_MVE_Sub(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                  const struct mve_image *pstDst, MI_IVE_SubCtrl_t *pstSubCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Sub(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                        widen_image(&pstDst_wide, pstDst), pstSubCtrl, bInstant);
}

MI_S32 MI_MVE_Thresh(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                     MI_IVE_ThreshCtrl_t *pstThrCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Thresh(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst), pstThrCtrl,
                           bInstant);
}

MI_S32 MI_MVE_Thresh_S16(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                         MI_IVE_ThreshS16Ctrl_t *pstThrS16Ctrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Thresh_S16(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst),
                               pstThrS16Ctrl, bInstant);
}

MI_S32 MI_MVE_Thresh_U16(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst,
                         MI_IVE_ThreshU16Ctrl_t *pstThrU16Ctrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Thresh_U16(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst),
                               pstThrU16Ctrl, bInstant);
}

MI_S32 MI_MVE_Xor(struct mve_handle *mve, const struct mve_image *pstSrc1, const struct mve_image *pstSrc2,
                  const struct mve_image *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Image_t pstSrc1_wide;
    MI_IVE_Image_t pstSrc2_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_Xor(mve, widen_image(&pstSrc1_wide, pstSrc1), widen_image(&pstSrc2_wide, pstSrc2),
                        widen_image(&pstDst_wide, pstDst), bInstant);
}

MI_S32 MI_MVE_YUV420Pto444(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_YUV420Pto444(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst));
}

MI_S32 MI_MVE_YUV444to420P(struct mve_handle *mve, const struct mve_image *pstSrc, const struct mve_image *pstDst)
{
    MI_IVE_Image_t pstSrc_wide;
    MI_IVE_Image_t pstDst_wide;

    return mve_call_YUV444to420P(mve, widen_image(&pstSrc_wide, pstSrc), widen_image(&pstDst_wide, pstDst));
}

#pragma GCC visibility pop
