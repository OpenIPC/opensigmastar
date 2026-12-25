#ifndef _MVE_EXTRA_H_
#define _MVE_EXTRA_H_

#include "mve_engine.h"

#define MVE_CHECK_HANDLE(mve, error)                          \
    do                                                        \
    {                                                         \
        if (!(mve))                                           \
        {                                                     \
            MVE_LOG("%s is called without a handle", __func__); \
            return error;                                     \
        }                                                     \
    } while (0)

struct mve_gmm;

struct mve_state
{
    void *          scratch;
    MI_U32          scratch_size;
    struct mve_gmm *gmm;
};

struct mve_state *mve_state_get(struct mve_handle *mve);
void *            mve_scratch(struct mve_handle *mve, MI_U32 size);

static inline void mve_mark_cpu(MI_IVE_Image_t *image)
{
    if (image)
        image->u16Reserved = MVE_OWNER_CPU;
}

static inline int mve_lacks_data(const MI_IVE_Image_t *image, int planes)
{
    if (!image)
        return 1;
    while (image->u16Width && image->u16Height && planes--)
    {
        if (!image->apu8VirAddr[planes])
            return 1;
    }
    return 0;
}

static inline int mve_row_length(const MI_IVE_Image_t *image)
{
    return image->azu16Stride[0] < image->u16Width ? image->u16Width : image->azu16Stride[0];
}

void mve_reduce_gray_2x2(const MI_U8 *src, int src_stride, int src_width, int src_height, MI_U8 *dst, int dst_stride);

#pragma GCC visibility push(default)

MI_S32 MI_MVE_CCL_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_CcBlob_t *pstBlob,
                        MI_IVE_CclCtrl_t *pstCclCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_CannyEdge_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack,
                              MI_BOOL bInstant);
MI_S32 MI_MVE_CannyHysEdge_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge,
                                 MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCannyHysEdgeCtrl,
                                 MI_BOOL bInstant);
MI_S32 MI_MVE_EqualizeHist_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                 MI_IVE_EqualizeHistCtrl_t *pstEqualizeHistCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_GMM_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg,
                        MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl,
                        MI_BOOL bInstant);
MI_S32 MI_MVE_LKOpticalFlow_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                                  MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv,
                                  MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_NormGrad_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                             MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV,
                             MI_IVE_NormGradCtrl_t *pstNormGradCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Shift_Detector_Simd(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                  MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY,
                                  MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl, MI_BOOL bInstant);

MI_S32 MI_MVE_ImageBoxAvg(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_MemInfo_t *pstMem, const MI_U16 *pu16BlockSize);
MI_S32 MI_MVE_YUV420Pto444(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_MVE_YUV444to420P(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_MVE_OptimalSeam(struct mve_handle *mve);
MI_S32 MI_MVE_BGBlur(struct mve_handle *mve);
MI_S32 MI_MVE_MatrixMultiply(struct mve_handle *mve);

#pragma GCC visibility pop

#endif
