#ifndef _MI_IVE_IMPL_H_
#define _MI_IVE_IMPL_H_

typedef struct MI_IVE_16bitTo8BitCtrl_s MI_IVE_16bitTo8BitCtrl_t;
typedef struct MI_IVE_AddCtrl_s MI_IVE_AddCtrl_t;
typedef struct MI_IVE_BgBlurCtrl_S MI_IVE_BgBlurCtrl_t;
typedef struct MI_IVE_Ccl_CTRL_S MI_IVE_CclCtrl_t;
typedef struct MI_IVE_CscCtrl_s MI_IVE_CscCtrl_t;
typedef struct MI_IVE_DMACtrl_s MI_IVE_DMACtrl_t;
typedef struct MI_IVE_DilateCtrl_s MI_IVE_DilateCtrl_t;
typedef struct MI_IVE_ErodeCtrl_s MI_IVE_ErodeCtrl_t;
typedef struct MI_IVE_FASTCtrl_s MI_IVE_FASTCtrl_t;
typedef struct MI_IVE_FilterAndCscCtrl_s MI_IVE_FilterAndCscCtrl_t;
typedef struct MI_IVE_FilterCtrl_s MI_IVE_FilterCtrl_t;
typedef struct MI_IVE_GmmCtrl_s MI_IVE_GmmCtrl_t;
typedef struct MI_IVE_IntegCtrl_s MI_IVE_IntegCtrl_t;
typedef struct MI_IVE_LbpCtrrl_s MI_IVE_LbpCtrrl_t;
typedef struct MI_IVE_LkOPFPyrCtrl_s MI_IVE_LkOPFPyrCtrl_t;
typedef struct MI_IVE_MAUCtrl_S MI_IVE_MAUCtrl_t;
typedef struct MI_IVE_MagAndAngCtrl_s MI_IVE_MagAndAngCtrl_t;
typedef struct MI_IVE_MatrTranfCtrl_S MI_IVE_MatrTranfCtrl_t;
typedef struct MI_IVE_MemInfo_s MI_IVE_MemInfo_t;
typedef struct MI_IVE_OrdStatFilter_s MI_IVE_OrdStatFilter_t;
typedef struct MI_IVE_SadCtrl_s MI_IVE_SadCtrl_t;
typedef struct MI_IVE_SobelCtrl_s MI_IVE_SobelCtrl_t;
typedef struct MI_IVE_SubCtrl_s MI_IVE_SubCtrl_t;
typedef struct MI_IVE_ThreshCtrl_s MI_IVE_ThreshCtrl_t;
typedef struct MI_IVE_ThreshS16Ctrl_s MI_IVE_ThreshS16Ctrl_t;
typedef struct MI_IVE_ThreshU16Ctrl_s MI_IVE_ThreshU16Ctrl_t;
typedef struct MVE_IVE_AdpThreshCtrl_s MVE_IVE_AdpThreshCtrl_t;
typedef struct MVE_IVE_BatCtrl_s MVE_IVE_BatCtrl_t;
typedef struct MVE_IVE_BernsenCtrl_s MVE_IVE_BernsenCtrl_t;
typedef struct _MVE_IVE_ResizeCtrl_s MVE_IVE_ResizeCtrl_t;

#include "mi_common_datatype.h"
#include "mi_ive_datatype.h"

void MI_IVE_IMPL_Insmod(void);

void MI_IVE_IMPL_Rmmod(void);

MI_S32 MI_IVE_IMPL_Resume(void);

MI_S32 MI_IVE_IMPL_Suspend(void);

MI_S32 MI_IVE_IMPL_Create(MI_IVE_HANDLE hHandle, void **ppDebugMemUsrVa);

MI_S32 MI_IVE_IMPL_Destroy(MI_IVE_HANDLE hHandle);

MI_S32 MI_IVE_IMPL_ForceDestroy(MI_IVE_HANDLE hHandle);

MI_S32 MI_IVE_IMPL_GetPollData(MI_IVE_HANDLE hHandle, void **pPrivate, MI_S32 s32Fd);

MI_S32 MI_IVE_IMPL_Reset(MI_IVE_HANDLE hHandle);

MI_S32 MI_IVE_IMPL_Poll(MI_IVE_HANDLE hHandle);

MI_S32 MI_IVE_IMPL_DumpDbgReg(MI_IVE_HANDLE hHandle);

MI_S32 MI_IVE_IMPL_Filter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_CSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_CscCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_FilterAndCSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterAndCscCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Sobel(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_MagAndAng(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag, MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Dilate(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DilateCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Erode(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ErodeCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Thresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_And(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Sub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Or(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Integ(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_IntegCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Hist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_ThreshS16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshS16Ctrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_ThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_16To8Bit(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_16bitTo8BitCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_OrdStatFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_OrdStatFilter_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Map(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Add(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Xor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Ncc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstMemInfo_t *pstDst, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Ccl(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_CclCtrl_t *pstCtrl, MI_PHY u64PhyMidMem, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Gmm(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg, MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstCtrl, MI_U8 bRestartLearning, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Lbp(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Sad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Resize(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_ResizeCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Bernsen(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_BernsenCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_AdpThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg, MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Bat(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH, MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_MatrixTransform(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2, MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_ImageDot(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_AlphaBlending(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_Bgblur(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask, MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst, MI_IVE_BgBlurCtrl_t *pstCtrl, MI_PHY u64PhyMidMem, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_MAU(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstLeftMat, MI_IVE_SrcImage_t *pstRightMat, MI_IVE_SrcImage_t *pstLeftIdxMat, MI_IVE_SrcImage_t *pstRightIdxMat, MI_IVE_DstImage_t *pstDst, MI_IVE_DstImage_t *pstSortMat, MI_IVE_DstImage_t *pstSortIdxMat, MI_IVE_MAUCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_OPF(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstPrePyr, MI_IVE_SrcImage_t *pstCurPyr, MI_IVE_SrcMemInfo_t *pstCornerDataPre, MI_IVE_DstMemInfo_t *pstCornerDataCur, MI_IVE_DstMemInfo_t *pstStatus, MI_IVE_DstMemInfo_t *pstErr, MI_IVE_LkOPFPyrCtrl_t *pstCtrl, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_FAST(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_MemInfo_t *pstCornerData, MI_IVE_MemInfo_t *pstScore, MI_IVE_FASTCtrl_t *pstCtrl, MI_PHY u64PhyMidMem, MI_U8 u8TaskPriority);

MI_S32 MI_IVE_IMPL_DMA(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DMACtrl_t *pstCtrl, MI_U8 u8TaskPriority);

#endif
