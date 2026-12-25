#ifndef _INTERFACE_SRC_IVE_IVE_IOCTL_H_
#define _INTERFACE_SRC_IVE_IVE_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_ive_datatype.h"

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

struct MI_IVE_Wp_Fiilter_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_FilterCtrl_t stFltCtrl;
};

typedef struct MI_IVE_Wp_Fiilter_s MI_IVE_Wp_Fiilter_t;

struct MI_IVE_Wp_Csc_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_CscCtrl_t stCscCtrl;
};

typedef struct MI_IVE_Wp_Csc_s MI_IVE_Wp_Csc_t;

struct MI_IVE_Wp_FilterAndCsc_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_FilterAndCscCtrl_t stFltCscCtrl;
};

typedef struct MI_IVE_Wp_FilterAndCsc_s MI_IVE_Wp_FilterAndCsc_t;

struct MI_IVE_Wp_Sobel_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDstH;
    MI_IVE_DstImage_t stDstV;
    MI_IVE_SobelCtrl_t stSobelCtrl;
};

typedef struct MI_IVE_Wp_Sobel_s MI_IVE_Wp_Sobel_t;

struct MI_IVE_Wp_MagAndAng_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDstMag;
    MI_IVE_DstImage_t stDstAng;
    MI_IVE_MagAndAngCtrl_t stMagAndAngCtrl;
};

typedef struct MI_IVE_Wp_MagAndAng_s MI_IVE_Wp_MagAndAng_t;

struct MI_IVE_Wp_Dilate_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_DilateCtrl_t stDilateCtrl;
};

typedef struct MI_IVE_Wp_Dilate_s MI_IVE_Wp_Dilate_t;

struct MI_IVE_Wp_Erode_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_ErodeCtrl_t stErodeCtrl;
};

typedef struct MI_IVE_Wp_Erode_s MI_IVE_Wp_Erode_t;

struct MI_IVE_Wp_Thresh_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_ThreshCtrl_t stThrCtrl;
};

typedef struct MI_IVE_Wp_Thresh_s MI_IVE_Wp_Thresh_t;

struct MI_IVE_Wp_And_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_Wp_And_s MI_IVE_Wp_And_t;

struct MI_IVE_Wp_Sub_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
    MI_IVE_SubCtrl_t stSubCtrl;
};

typedef struct MI_IVE_Wp_Sub_s MI_IVE_Wp_Sub_t;

struct MI_IVE_Wp_Or_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_Wp_Or_s MI_IVE_Wp_Or_t;

struct MI_IVE_Wp_Integ_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_IntegCtrl_t stIntegCtrl;
};

typedef struct MI_IVE_Wp_Integ_s MI_IVE_Wp_Integ_t;

struct MI_IVE_Wp_Hist_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstMemInfo_t stDst;
};

typedef struct MI_IVE_Wp_Hist_s MI_IVE_Wp_Hist_t;

struct MI_IVE_Wp_ThreshS16_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_ThreshS16Ctrl_t stThrS16Ctrl;
};

typedef struct MI_IVE_Wp_ThreshS16_s MI_IVE_Wp_ThreshS16_t;

struct MI_IVE_Wp_ThreshU16_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_ThreshU16Ctrl_t stThrU16Ctrl;
};

typedef struct MI_IVE_Wp_ThreshU16_s MI_IVE_Wp_ThreshU16_t;

struct MI_IVE_Wp_16BitTo8Bit_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_16bitTo8BitCtrl_t st16BitTo8BitCtrl;
};

typedef struct MI_IVE_Wp_16BitTo8Bit_s MI_IVE_Wp_16BitTo8Bit_t;

struct MI_IVE_Wp_OrdStatFilter_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MI_IVE_OrdStatFilter_t stOrdStatFltCtrl;
};

typedef struct MI_IVE_Wp_OrdStatFilter_s MI_IVE_Wp_OrdStatFilter_t;

struct MI_IVE_Wp_Map_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_SrcMemInfo_t stMap;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_Wp_Map_s MI_IVE_Wp_Map_t;

struct MI_IVE_Wp_Add_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
    MI_IVE_AddCtrl_t stAddCtrl;
};

typedef struct MI_IVE_Wp_Add_s MI_IVE_Wp_Add_t;

struct MI_IVE_Wp_Xor_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_Wp_Xor_s MI_IVE_Wp_Xor_t;

struct MI_IVE_Wp_Ncc_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstMemInfo_t stDst;
};

typedef struct MI_IVE_Wp_Ncc_s MI_IVE_Wp_Ncc_t;

struct MI_IVE_Wp_Ccl_s
{
    MI_IVE_HANDLE hHandle;
    MI_PHY u64PhyMidMem;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrcDst;
    MI_IVE_CclCtrl_t stCclCtrl;
};

typedef struct MI_IVE_Wp_Ccl_s MI_IVE_Wp_Ccl_t;

struct MI_IVE_Wp_Gmm_s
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

typedef struct MI_IVE_Wp_Gmm_s MI_IVE_Wp_Gmm_t;

struct MI_IVE_Wp_Lbp_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
    MI_IVE_LbpCtrrl_t stLbpCtrl;
};

typedef struct MI_IVE_Wp_Lbp_s MI_IVE_Wp_Lbp_t;

struct MI_IVE_Wp_Sad_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stSad;
    MI_IVE_DstImage_t stThr;
    MI_IVE_SadCtrl_t stSadCtrl;
};

typedef struct MI_IVE_Wp_Sad_s MI_IVE_Wp_Sad_t;

struct MI_IVE_Wp_Resize_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MVE_IVE_ResizeCtrl_t stResizeCtrl;
};

typedef struct MI_IVE_Wp_Resize_s MI_IVE_Wp_Resize_t;

struct MI_IVE_Wp_Bernsen_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstImage_t stDst;
    MVE_IVE_BernsenCtrl_t stBernsenCtrl;
};

typedef struct MI_IVE_Wp_Bernsen_s MI_IVE_Wp_Bernsen_t;

struct MI_IVE_Wp_AdpThresh_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_SrcImage_t stInteg;
    MI_IVE_DstImage_t stDst;
    MVE_IVE_AdpThreshCtrl_t stAdpThrCtrl;
};

typedef struct MI_IVE_Wp_AdpThresh_s MI_IVE_Wp_AdpThresh_t;

struct MI_IVE_Wp_Bat_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc;
    MI_IVE_DstMemInfo_t stDstH;
    MI_IVE_DstMemInfo_t stDstV;
    MVE_IVE_BatCtrl_t stCtrl;
};

typedef struct MI_IVE_Wp_Bat_s MI_IVE_Wp_Bat_t;

struct MI_IVE_Wp_MatrixTransform_s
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

typedef struct MI_IVE_Wp_MatrixTransform_s MI_IVE_Wp_MatrixTransform_t;

struct MI_IVE_Wp_ImageDot_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_Wp_ImageDot_s MI_IVE_Wp_ImageDot_t;

struct MI_IVE_Wp_AlphaBlending_s
{
    MI_IVE_HANDLE hHandle;
    MI_IVE_TaskPriority_e ePriority;
    MI_IVE_SrcImage_t stSrc1;
    MI_IVE_SrcImage_t stSrc2;
    MI_IVE_SrcImage_t stAlpha;
    MI_IVE_DstImage_t stDst;
};

typedef struct MI_IVE_Wp_AlphaBlending_s MI_IVE_Wp_AlphaBlending_t;

struct MI_IVE_Wp_Bgblur_s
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

typedef struct MI_IVE_Wp_Bgblur_s MI_IVE_Wp_Bgblur_t;

#endif
