#ifndef _MVE_H_
#define _MVE_H_

#include "mi_common_datatype.h"

#pragma GCC visibility push(default)
#include "mi_ive_datatype.h"
#include "mi_ive.h"
#pragma GCC visibility pop

enum mve_error
{
    MVE_OK                = 0,
    MVE_ERR_NOT_INIT      = 0x10000101,
    MVE_ERR_NULL_HANDLE   = 0x10000103,
    MVE_ERR_ILLEGAL_PARAM = 0x10000104,
    MVE_ERR_NOT_ALLOCATED = 0x10000105,
    MVE_ERR_NOT_SUPPORTED = 0x10000106,
    MVE_ERR_TIMEOUT       = 0x10000107,
    MVE_ERR_DEVICE        = 0x10000108,
    MVE_ERR_BUSY          = 0x10000109,
    MVE_ERR_NULL_PTR      = 0x1000010a,
    MVE_ERR_NO_MEMORY     = 0x1000010b,
};

enum mve_image_owner
{
    MVE_OWNER_CPU    = 1,
    MVE_OWNER_ENGINE = 2,
};

enum mve_padding
{
    MVE_PADDING_REFLECT = 1,
    MVE_PADDING_REPLICATE = 2,
    MVE_PADDING_ZERO = 3,
    MVE_PADDING_COPY = 4,
};

struct mve_handle
{
    int     fd;
    int     busy;
    MI_PHY  work_phys;
    void   *work_virt;
    MI_U32  work_size;
    int     padding;
#ifdef MVE_API_2020
    MI_BOOL immediate;
#endif
    void   *state;
};

void mve_state_release(struct mve_handle *mve);

void mve_image_to_cpu(MI_IVE_Image_t *image);
void mve_image_to_engine(MI_IVE_Image_t *image);

#ifdef MVE_API_2020
#include "mve_names.h"
#pragma GCC visibility push(hidden)
#else
#pragma GCC visibility push(default)
#endif
struct mve_handle *MI_MVE_Init(void);
MI_S32 MI_MVE_Uninit(struct mve_handle *mve);
MI_S32 MI_MVE_AllocateImage(struct mve_handle *mve, MI_IVE_Image_t *image, MI_IVE_ImageType_e type, MI_U32 stride,
                            MI_U16 width, MI_U16 height, const char *name, int location);
MI_S32 MI_MVE_FreeImage(struct mve_handle *mve, MI_IVE_Image_t *image);
MI_S32 MI_MVE_AllocateBuffer(struct mve_handle *mve, MI_IVE_MemInfo_t *buffer, MI_U32 size, const char *name,
                             int location);
MI_S32 MI_MVE_FreeBuffer(struct mve_handle *mve, MI_IVE_MemInfo_t *buffer);
MI_S32 MI_MVE_ConfigPadding(struct mve_handle *mve, int mode);

MI_S32 MI_MVE_Filter(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterCtrl_t *pstFltCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_CSC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_CscCtrl_t *pstCscCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_FilterAndCSC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterAndCscCtrl_t *pstFltCscCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Sobel(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstSobelCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_MagAndAng(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag, MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstMagAndAngCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Dilate(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DilateCtrl_t *pstDilateCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Erode(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ErodeCtrl_t *pstErodeCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Thresh(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshCtrl_t *pstThrCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_And(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant);
MI_S32 MI_MVE_Sub(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstSubCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Or(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant);
MI_S32 MI_MVE_Integ(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_IntegCtrl_t *pstIntegCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Hist(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst, MI_BOOL bInstant);
MI_S32 MI_MVE_Thresh_S16(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshS16Ctrl_t *pstThrS16Ctrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Thresh_U16(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstThrU16Ctrl, MI_BOOL bInstant);
MI_S32 MI_MVE_16BitTo8Bit(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_16bitTo8BitCtrl_t *pst16BitTo8BitCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_OrdStatFilter_t *pstOrdStatFltCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Map(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, const MI_U8 *table, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant);
MI_S32 MI_MVE_EqualizeHist(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_EqualizeHistCtrl_t *pstEqualizeHistCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Add(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstAddCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Xor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant);
MI_S32 MI_MVE_NCC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_NccDstMem_t *pstDst, MI_BOOL bInstant);
MI_S32 MI_MVE_CCL(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_CcBlob_t *pstBlob, MI_IVE_CclCtrl_t *pstCclCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_GMM(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg, MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_CannyHysEdge(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge, MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCannyHysEdgeCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_CannyEdge(struct mve_handle *mve, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack, MI_BOOL bInstant);
MI_S32 MI_MVE_LBP(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstLbpCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_NormGrad(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV, MI_IVE_NormGradCtrl_t *pstNormGradCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_LKOpticalFlow(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur, MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv, MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_SAD(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstSadCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Resize(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_ResizeCtrl_t *pstResizeCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Bernsen(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_BernsenCtrl_t *pstBernsenCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_AdpThresh(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg, MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstAdpThrCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_LineFilterHor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst, MVE_IVE_LineFilterHorCtrl_t *pstLineFilterHorCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_LineFilterVer(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst, MVE_IVE_LineFilterVerCtrl_t *pstLineFilterVerCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_NoiseRemoveHor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst, MVE_IVE_NoiseRemoveHorCtrl_t *pstNoiseRemoveHorCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_NoiseRemoveVer(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst, MVE_IVE_NoiseRemoveVerCtrl_t *pstNoiseRemoveVerCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Acc(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc0, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_DstImage_t *pstDst, MVE_IVE_AccCtrl_t *pstAccCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_BAT(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH, MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Matrix_Transform(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2, MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstMatrTranfCtrl, MI_BOOL bInstant);
MI_S32 MI_MVE_Image_Dot(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant);
MI_S32 MI_MVE_AlphaBlending(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant);
MI_S32 MI_MVE_Shift_Detector(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY, MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl, MI_BOOL bInstant);
#pragma GCC visibility pop

#ifdef MVE_API_2020
int mve_image_fits_engine(const MI_IVE_Image_t *image);
#endif
MI_S32 mve_cpu_filter(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterCtrl_t *pstFltCtrl);
MI_S32 mve_cpu_csc(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_CscCtrl_t *pstCscCtrl);
MI_S32 mve_cpu_filterandcsc(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterAndCscCtrl_t *pstFltCscCtrl);
MI_S32 mve_cpu_sobel(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstSobelCtrl);
MI_S32 mve_cpu_magandang(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag, MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstMagAndAngCtrl);
MI_S32 mve_cpu_dilate(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DilateCtrl_t *pstDilateCtrl);
MI_S32 mve_cpu_erode(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ErodeCtrl_t *pstErodeCtrl);
MI_S32 mve_cpu_thresh(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshCtrl_t *pstThrCtrl);
MI_S32 mve_cpu_and(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst);
MI_S32 mve_cpu_sub(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstSubCtrl);
MI_S32 mve_cpu_or(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst);
MI_S32 mve_cpu_integ(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_IntegCtrl_t *pstIntegCtrl);
MI_S32 mve_cpu_hist(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst);
MI_S32 mve_cpu_threshs16(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshS16Ctrl_t *pstThrS16Ctrl);
MI_S32 mve_cpu_threshu16(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstThrU16Ctrl);
MI_S32 mve_cpu_16bitto8bit(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_16bitTo8BitCtrl_t *pst16BitTo8BitCtrl);
MI_S32 mve_cpu_ordstatfilter(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_OrdStatFilter_t *pstOrdStatFltCtrl);
MI_S32 mve_cpu_map(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, const MI_U8 *table, MI_IVE_DstImage_t *pstDst);
MI_S32 mve_cpu_add(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstAddCtrl);
MI_S32 mve_cpu_xor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst);
MI_S32 mve_cpu_ncc(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_NccDstMem_t *pstDst);
MI_S32 mve_cpu_lbp(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstLbpCtrl);
MI_S32 mve_cpu_sad(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstSadCtrl);
MI_S32 mve_cpu_bernsen(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_BernsenCtrl_t *pstBernsenCtrl);
MI_S32 mve_cpu_adpthresh(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg, MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstAdpThrCtrl);
MI_S32 mve_cpu_bat(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH, MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl);
MI_S32 mve_cpu_matrix_transform(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2, MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstMatrTranfCtrl);
MI_S32 mve_cpu_image_dot(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst);
MI_S32 mve_cpu_alphablending(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst);

#endif
