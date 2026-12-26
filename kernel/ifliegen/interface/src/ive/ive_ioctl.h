#ifndef _IVE_IOCTL_H_
#define _IVE_IOCTL_H_

typedef struct MI_IVE_16bitTo8BitCtrl_s MI_IVE_16bitTo8BitCtrl_t;
typedef struct MI_IVE_AddCtrl_s MI_IVE_AddCtrl_t;
typedef struct MI_IVE_BgBlurCtrl_S MI_IVE_BgBlurCtrl_t;
typedef struct MI_IVE_Ccl_CTRL_S MI_IVE_CclCtrl_t;
typedef struct MI_IVE_CreateData_s MI_IVE_CreateData_t;
typedef struct MI_IVE_CscCtrl_s MI_IVE_CscCtrl_t;
typedef struct MI_IVE_DMACtrl_s MI_IVE_DMACtrl_t;
typedef struct MI_IVE_DilateCtrl_s MI_IVE_DilateCtrl_t;
typedef struct MI_IVE_ErodeCtrl_s MI_IVE_ErodeCtrl_t;
typedef struct MI_IVE_FASTCtrl_s MI_IVE_FASTCtrl_t;
typedef struct MI_IVE_FilterAndCscCtrl_s MI_IVE_FilterAndCscCtrl_t;
typedef struct MI_IVE_FilterCtrl_s MI_IVE_FilterCtrl_t;
typedef struct MI_IVE_GetPollData_s MI_IVE_GetPollData_t;
typedef struct MI_IVE_GmmCtrl_s MI_IVE_GmmCtrl_t;
typedef struct MI_IVE_Image_s MI_IVE_Image_t;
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
typedef struct MI_IVE_Wp16BitTo8Bit_s MI_IVE_Wp16BitTo8Bit_t;
typedef struct MI_IVE_WpAdd_s MI_IVE_WpAdd_t;
typedef struct MI_IVE_WpAdpThresh_s MI_IVE_WpAdpThresh_t;
typedef struct MI_IVE_WpAlphaBlending_s MI_IVE_WpAlphaBlending_t;
typedef struct MI_IVE_WpAnd_s MI_IVE_WpAnd_t;
typedef struct MI_IVE_WpBat_s MI_IVE_WpBat_t;
typedef struct MI_IVE_WpBernsen_s MI_IVE_WpBernsen_t;
typedef struct MI_IVE_WpBgblur_s MI_IVE_WpBgblur_t;
typedef struct MI_IVE_WpCcl_s MI_IVE_WpCcl_t;
typedef struct MI_IVE_WpCsc_s MI_IVE_WpCsc_t;
typedef struct MI_IVE_WpDMA_s MI_IVE_WpDMA_t;
typedef struct MI_IVE_WpDilate_s MI_IVE_WpDilate_t;
typedef struct MI_IVE_WpErode_s MI_IVE_WpErode_t;
typedef struct MI_IVE_WpFAST_s MI_IVE_WpFAST_t;
typedef struct MI_IVE_WpFiilter_s MI_IVE_WpFiilter_t;
typedef struct MI_IVE_WpFilterAndCsc_s MI_IVE_WpFilterAndCsc_t;
typedef struct MI_IVE_WpGmm_s MI_IVE_WpGmm_t;
typedef struct MI_IVE_WpHist_s MI_IVE_WpHist_t;
typedef struct MI_IVE_WpImageDot_s MI_IVE_WpImageDot_t;
typedef struct MI_IVE_WpInteg_s MI_IVE_WpInteg_t;
typedef struct MI_IVE_WpLbp_s MI_IVE_WpLbp_t;
typedef struct MI_IVE_WpLkOPFPyr_s MI_IVE_WpLkOPFPyr_t;
typedef struct MI_IVE_WpMAU_s MI_IVE_WpMAU_t;
typedef struct MI_IVE_WpMagAndAng_s MI_IVE_WpMagAndAng_t;
typedef struct MI_IVE_WpMap_s MI_IVE_WpMap_t;
typedef struct MI_IVE_WpMatrixTransform_s MI_IVE_WpMatrixTransform_t;
typedef struct MI_IVE_WpNcc_s MI_IVE_WpNcc_t;
typedef struct MI_IVE_WpOr_s MI_IVE_WpOr_t;
typedef struct MI_IVE_WpOrdStatFilter_s MI_IVE_WpOrdStatFilter_t;
typedef struct MI_IVE_WpResize_s MI_IVE_WpResize_t;
typedef struct MI_IVE_WpSad_s MI_IVE_WpSad_t;
typedef struct MI_IVE_WpSobel_s MI_IVE_WpSobel_t;
typedef struct MI_IVE_WpSub_s MI_IVE_WpSub_t;
typedef struct MI_IVE_WpThreshS16_s MI_IVE_WpThreshS16_t;
typedef struct MI_IVE_WpThreshU16_s MI_IVE_WpThreshU16_t;
typedef struct MI_IVE_WpThresh_s MI_IVE_WpThresh_t;
typedef struct MI_IVE_WpXor_s MI_IVE_WpXor_t;
typedef struct MVE_IVE_AdpThreshCtrl_s MVE_IVE_AdpThreshCtrl_t;
typedef struct MVE_IVE_BatCtrl_s MVE_IVE_BatCtrl_t;
typedef struct MVE_IVE_BernsenCtrl_s MVE_IVE_BernsenCtrl_t;
typedef struct _MVE_IVE_ResizeCtrl_s MVE_IVE_ResizeCtrl_t;

#include "mi_common_datatype.h"
#include "mi_ive_datatype.h"
#include "mi_ive_internal.h"

struct MI_IVE_CreateData_s
{
    MI_IVE_HANDLE hHandle;
    void *pDebugMemUsrVa;
};

typedef struct MI_IVE_CreateData_s MI_IVE_CreateData_t;

struct MI_IVE_GetPollData_s
{
    MI_IVE_HANDLE hHandle;
    MI_S32 s32Fd;
    void *pPrivateData;
};

typedef struct MI_IVE_GetPollData_s MI_IVE_GetPollData_t;

typedef enum
{
    E_MI_IVE_TASK_PRIORITY_DEFAULT = 0,
    E_MI_IVE_TASK_PRIORITY_ONE = 1,
    E_MI_IVE_TASK_PRIORITY_MAX = 2,
} MI_IVE_TaskPriority_e;

struct MI_IVE_WpFiilter_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_FilterCtrl_t stFltCtrl;
};

typedef struct MI_IVE_WpFiilter_s MI_IVE_WpFiilter_t;

struct MI_IVE_WpCsc_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_CscCtrl_t stCscCtrl;
};

typedef struct MI_IVE_WpCsc_s MI_IVE_WpCsc_t;

struct MI_IVE_WpFilterAndCsc_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_FilterAndCscCtrl_t stFltCscCtrl;
};

typedef struct MI_IVE_WpFilterAndCsc_s MI_IVE_WpFilterAndCsc_t;

struct MI_IVE_WpSobel_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDstH;
    MI_IVE_DstImage_t stDstV;
    MI_IVE_SobelCtrl_t stSobelCtrl;
};

typedef struct MI_IVE_WpSobel_s MI_IVE_WpSobel_t;

struct MI_IVE_WpMagAndAng_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDstMag;
    MI_IVE_DstImage_t stDstAng;
    MI_IVE_MagAndAngCtrl_t stMagAndAngCtrl;
};

typedef struct MI_IVE_WpMagAndAng_s MI_IVE_WpMagAndAng_t;

struct MI_IVE_WpDilate_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_DilateCtrl_t stDilateCtrl;
};

typedef struct MI_IVE_WpDilate_s MI_IVE_WpDilate_t;

struct MI_IVE_WpErode_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_ErodeCtrl_t stErodeCtrl;
};

typedef struct MI_IVE_WpErode_s MI_IVE_WpErode_t;

struct MI_IVE_WpThresh_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_ThreshCtrl_t stThrCtrl;
};

typedef struct MI_IVE_WpThresh_s MI_IVE_WpThresh_t;

struct MI_IVE_WpAnd_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_WpAnd_s MI_IVE_WpAnd_t;

struct MI_IVE_WpSub_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
    MI_IVE_SubCtrl_t stSubCtrl;
};

typedef struct MI_IVE_WpSub_s MI_IVE_WpSub_t;

struct MI_IVE_WpOr_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_WpOr_s MI_IVE_WpOr_t;

struct MI_IVE_WpInteg_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_IntegCtrl_t stIntegCtrl;
};

typedef struct MI_IVE_WpInteg_s MI_IVE_WpInteg_t;

struct MI_IVE_WpHist_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstMemInfo_t stDst;
};

typedef struct MI_IVE_WpHist_s MI_IVE_WpHist_t;

struct MI_IVE_WpThreshS16_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_ThreshS16Ctrl_t stThrS16Ctrl;
};

typedef struct MI_IVE_WpThreshS16_s MI_IVE_WpThreshS16_t;

struct MI_IVE_WpThreshU16_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_ThreshU16Ctrl_t stThrU16Ctrl;
};

typedef struct MI_IVE_WpThreshU16_s MI_IVE_WpThreshU16_t;

struct MI_IVE_Wp16BitTo8Bit_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_16bitTo8BitCtrl_t st16BitTo8BitCtrl;
};

typedef struct MI_IVE_Wp16BitTo8Bit_s MI_IVE_Wp16BitTo8Bit_t;

struct MI_IVE_WpOrdStatFilter_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_OrdStatFilter_t stOrdStatFltCtrl;
};

typedef struct MI_IVE_WpOrdStatFilter_s MI_IVE_WpOrdStatFilter_t;

struct MI_IVE_WpMap_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_SrcMemInfo_t stMap;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_WpMap_s MI_IVE_WpMap_t;

struct MI_IVE_WpAdd_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
    MI_IVE_AddCtrl_t stAddCtrl;
};

typedef struct MI_IVE_WpAdd_s MI_IVE_WpAdd_t;

struct MI_IVE_WpXor_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_WpXor_s MI_IVE_WpXor_t;

struct MI_IVE_WpNcc_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstMemInfo_t stDst;
};

typedef struct MI_IVE_WpNcc_s MI_IVE_WpNcc_t;

struct MI_IVE_WpCcl_s
{
    MI_IVE_HANDLE hHandle;
    MI_PHY u64PhyMidMem;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrcDst;
    MI_IVE_CclCtrl_t stCclCtrl;
};

typedef struct MI_IVE_WpCcl_s MI_IVE_WpCcl_t;

struct MI_IVE_WpGmm_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_U8 bRestartLearning;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stFg;
    MI_IVE_DstImage_t stBg;
    MI_IVE_MemInfo_t stModel;
    MI_IVE_GmmCtrl_t stGmmCtrl;
};

typedef struct MI_IVE_WpGmm_s MI_IVE_WpGmm_t;

struct MI_IVE_WpLbp_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
    MI_IVE_LbpCtrrl_t stLbpCtrl;
};

typedef struct MI_IVE_WpLbp_s MI_IVE_WpLbp_t;

struct MI_IVE_WpSad_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stSad;
    MI_IVE_DstImage_t stThr;
    MI_IVE_SadCtrl_t stSadCtrl;
};

typedef struct MI_IVE_WpSad_s MI_IVE_WpSad_t;

struct MI_IVE_WpResize_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MVE_IVE_ResizeCtrl_t stResizeCtrl;
};

typedef struct MI_IVE_WpResize_s MI_IVE_WpResize_t;

struct MI_IVE_WpBernsen_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MVE_IVE_BernsenCtrl_t stBernsenCtrl;
};

typedef struct MI_IVE_WpBernsen_s MI_IVE_WpBernsen_t;

struct MI_IVE_WpAdpThresh_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_SrcImage_t stInteg;
    MI_IVE_DstImage_t stDst;
    MVE_IVE_AdpThreshCtrl_t stAdpThrCtrl;
};

typedef struct MI_IVE_WpAdpThresh_s MI_IVE_WpAdpThresh_t;

struct MI_IVE_WpBat_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstMemInfo_t stDstH;
    MI_IVE_DstMemInfo_t stDstV;
    MVE_IVE_BatCtrl_t stCtrl;
};

typedef struct MI_IVE_WpBat_s MI_IVE_WpBat_t;

struct MI_IVE_WpMatrixTransform_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_SrcImage_t stSrc3;
    MI_IVE_DstImage_t stDst1;
    MI_IVE_DstImage_t stDst2;
    MI_IVE_DstImage_t stDst3;
    MI_IVE_MatrTranfCtrl_t stMatrTranfCtrl;
};

typedef struct MI_IVE_WpMatrixTransform_s MI_IVE_WpMatrixTransform_t;

struct MI_IVE_WpImageDot_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_WpImageDot_s MI_IVE_WpImageDot_t;

struct MI_IVE_WpAlphaBlending_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_SrcImage_t stAlpha;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_WpAlphaBlending_s MI_IVE_WpAlphaBlending_t;

struct MI_IVE_WpBgblur_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_PHY u64PhyMidMem;
    MI_IVE_SrcImage_t stSrcYMask;
    MI_IVE_SrcImage_t stSrcUvMask;
    MI_IVE_SrcImage_t stSrcOri;
    MI_IVE_SrcImage_t stSrcRepBg;
    MI_IVE_DstImage_t stDst;
    MI_IVE_BgBlurCtrl_t stCtrl;
};

typedef struct MI_IVE_WpBgblur_s MI_IVE_WpBgblur_t;

struct MI_IVE_WpMAU_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stLeftMat;
    MI_IVE_SrcImage_t stRightMat;
    MI_IVE_SrcImage_t stLeftIdxMat;
    MI_IVE_SrcImage_t stRightIdxMat;
    MI_IVE_DstImage_t stDst;
    MI_IVE_DstImage_t stSortMat;
    MI_IVE_DstImage_t stSortIdxMat;
    MI_IVE_MAUCtrl_t stCtrl;
};

typedef struct MI_IVE_WpMAU_s MI_IVE_WpMAU_t;

struct MI_IVE_WpLkOPFPyr_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_Image_t stPrePyrImg[4];
    MI_IVE_Image_t stCurPyrImg[4];
    MI_IVE_SrcMemInfo_t stCornerDataPre;
    MI_IVE_MemInfo_t stCornerDataCur;
    MI_IVE_DstMemInfo_t stStatus;
    MI_IVE_DstMemInfo_t stErr;
    MI_IVE_LkOPFPyrCtrl_t stCtrl;
};

typedef struct MI_IVE_WpLkOPFPyr_s MI_IVE_WpLkOPFPyr_t;

struct MI_IVE_WpFAST_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_PHY u64PhyMidMem;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_MemInfo_t stCornerData;
    MI_IVE_MemInfo_t stScore;
    MI_IVE_FASTCtrl_t stCtrl;
};

typedef struct MI_IVE_WpFAST_s MI_IVE_WpFAST_t;

struct MI_IVE_WpDMA_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_DMACtrl_t stCtrl;
};

typedef struct MI_IVE_WpDMA_s MI_IVE_WpDMA_t;

#endif
