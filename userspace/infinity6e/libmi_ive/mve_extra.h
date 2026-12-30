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

#ifdef MVE_API_2020
#define MVE_MULTIBAND_LAYERS 10

typedef struct MVE_IVE_MultibandCtrl_s
{
    MI_U8 u8LayerNum;
    MI_U8 au8LayerEnable[MVE_MULTIBAND_LAYERS];
} MVE_IVE_MultibandCtrl_t;
#endif

typedef enum
{
    E_MVE_IVE_MEDIAN_FILTER_MODE_SQUARE = 0,
    E_MVE_IVE_MEDIAN_FILTER_MODE_RHOMB  = 1,
    E_MVE_IVE_MEDIAN_FILTER_MODE_MAX,
} MVE_IVE_MedianFilterMode_e;

typedef enum
{
    E_MVE_IVE_MEDIAN_FILTER_SIZE_3X3 = 0,
    E_MVE_IVE_MEDIAN_FILTER_SIZE_5X5 = 1,
    E_MVE_IVE_MEDIAN_FILTER_SIZE_MAX,
} MVE_IVE_MedianFilterSize_e;

typedef struct
{
    MVE_IVE_MedianFilterMode_e enMode;
    MVE_IVE_MedianFilterSize_e enSize;
} MVE_IVE_MedianFilterCtrl_t;

typedef struct
{
    MI_U16 u16CornerNum;
    MI_U16 u16MinDistance;
} MVE_IVE_SelectFeaturesCtrl_t;

typedef struct
{
    MI_U8 u8Theta;
    MI_U8 u8Thr;
} MVE_IVE_RadonCtrl_t;

typedef enum
{
    E_MVE_IVE_HIST_MATCH_DST_TO_SRC = 0,
    E_MVE_IVE_HIST_MATCH_SRC_TO_DST = 1,
    E_MVE_IVE_HIST_MATCH_AVERAGE    = 2,
    E_MVE_IVE_HIST_MATCH_MAX,
} MVE_IVE_HistMatchMode_e;

typedef struct
{
    MVE_IVE_HistMatchMode_e enMode;
    MI_IVE_MemInfo_t        stMem;
} MVE_IVE_HistMatchCtrl_t;

typedef struct
{
    MI_U8  au8Head[16];
    void * pWeight;
    MI_U32 u32WeightSize;
    MI_U8  au8Tail[24];
} MVE_IVE_AnnMlpModel_t;

typedef struct
{
    MI_U0Q16 u0q16Difference; /* weight of the difference; both weights together are 1 */
    MI_U0Q16 u0q16Prior;
    MI_BOOL  bPrior;          /* add the U8 image that lies width * height bytes into the memory */
    MI_U16   u16EndX;         /* result: where the seam leaves the last row */
    MI_U16   u16EndY;
} MVE_IVE_OptimalSeamCtrl_t;

#pragma GCC visibility push(default)
MI_S32 MI_MVE_ANN_CreateTable(void);
MI_S32 MI_MVE_ANN_MLP_LoadModel(const char *pFileName, MVE_IVE_AnnMlpModel_t *pstModel);
MI_S32 MI_MVE_ANN_MLP_Predict(void);
MI_S32 MI_MVE_ANN_MLP_UnloadModel(MVE_IVE_AnnMlpModel_t *pstModel);
#ifdef MVE_API_2020
#pragma GCC visibility push(hidden)
#else
#pragma GCC visibility push(default)
#endif
MI_S32 MI_MVE_InterleaveUv(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_MVE_DeinterleaveUv(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_MVE_InterleaveBgr(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_MVE_DeinterleaveBgr(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_MVE_Median_Filter(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                            MVE_IVE_MedianFilterCtrl_t *pstCtrl);
MI_S32 MI_MVE_LK_Optical_Flow_SelectGoodFeatures(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc,
                                                 MI_IVE_MemInfo_t *pstPoint, MVE_IVE_SelectFeaturesCtrl_t *pstCtrl,
                                                 MI_U8 u8Quality);
MI_S32 MI_MVE_Otsu(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_U8 *pu8Thr);
MI_S32 MI_MVE_RadonHor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                       MVE_IVE_RadonCtrl_t *pstCtrl);
MI_S32 MI_MVE_RadonVer(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                       MVE_IVE_RadonCtrl_t *pstCtrl);
MI_S32 MI_MVE_ImageHistMatch(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                             MVE_IVE_HistMatchCtrl_t *pstCtrl);

#pragma weak MI_MVE_Sobel_PureC
MI_S32 MI_MVE_Sobel_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                            MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstSobelCtrl, MI_BOOL bInstant);
#pragma weak MI_MVE_MagAndAng_PureC
MI_S32 MI_MVE_MagAndAng_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag,
                                MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstMagAndAngCtrl, MI_BOOL bInstant);
#pragma weak MI_MVE_OrdStatFilter_PureC
MI_S32 MI_MVE_OrdStatFilter_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                    MI_IVE_OrdStatFilter_t *pstOrdStatFltCtrl, MI_BOOL bInstant);
#pragma weak MI_MVE_Bernsen_PureC
MI_S32 MI_MVE_Bernsen_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                              MVE_IVE_BernsenCtrl_t *pstBernsenCtrl, MI_BOOL bInstant);
#pragma weak MI_MVE_Dilate_PureC
MI_S32 MI_MVE_Dilate_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                             MI_IVE_DilateCtrl_t *pstDilateCtrl, MI_BOOL bInstant);
#pragma weak MI_MVE_Erode_PureC
MI_S32 MI_MVE_Erode_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                            MI_IVE_ErodeCtrl_t *pstErodeCtrl, MI_BOOL bInstant);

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

MI_S32 MI_MVE_MultibandBlending(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst,
                                MVE_IVE_MultibandCtrl_t *pstCtrl);
MI_S32 MI_MVE_YUV420Pto444(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_MVE_YUV444to420P(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_MVE_OptimalSeam(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_SrcImage_t *pstSrc2, MI_IVE_MemInfo_t *pstMem, MVE_IVE_OptimalSeamCtrl_t *pstCtrl,
                          MI_BOOL bInstant);

#pragma GCC visibility pop
#pragma GCC visibility pop

#endif
