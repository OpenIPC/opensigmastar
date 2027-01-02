#ifndef MI_MVE_H
#define MI_MVE_H

#include "mi_common.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MVE_MAX_REGION_NUM 255

typedef void* MVE_HANDLE;
#define MVE_MAP_NUM 256
#define MVE_HIST_NUM 256

typedef U8 U0Q8;
typedef U16 U0Q16;
typedef U16 U8Q8;
typedef S16 S9Q7;
typedef S16 S1Q15;
typedef U32 U22Q10;
typedef S32 S25Q7;

typedef enum _MVE_IMAGE_TYPE_E
{
    MVE_IMAGE_TYPE_U8C1 = 0x00,
    MVE_IMAGE_TYPE_S8C1 = 0x01,
    MVE_IMAGE_TYPE_YUV420SP = 0x02,
    MVE_IMAGE_TYPE_YUV422SP = 0x03,
    MVE_IMAGE_TYPE_YUV420P = 0x04,
    MVE_IMAGE_TYPE_YUV422P = 0x05,
    MVE_IMAGE_TYPE_S8C2_PACKAGE = 0x06,
    MVE_IMAGE_TYPE_S8C2_PLANAR = 0x07,
    MVE_IMAGE_TYPE_S16C1 = 0x08,
    MVE_IMAGE_TYPE_U16C1 = 0x09,
    MVE_IMAGE_TYPE_U8C3_PACKAGE = 0x0A,
    MVE_IMAGE_TYPE_U8C3_PLANAR = 0x0B,
    MVE_IMAGE_TYPE_S32C1 = 0x0C,
    MVE_IMAGE_TYPE_U32C1 = 0x0D,
    MVE_IMAGE_TYPE_S64C1 = 0x0E,
    MVE_IMAGE_TYPE_U64C1 = 0x0F,
    MVE_IMAGE_TYPE_BUTT = 0xFF
} MVE_IMAGE_TYPE_E;

typedef enum _MVE_MEM_ALLOC_TYPE_E
{
    MVE_MEM_ALLOC_TYPE_VIRTUAL = 0x0,
    MVE_MEM_ALLOC_TYPE_PHYSICAL = 0x1
} MVE_MEM_ALLOC_TYPE_E;

typedef enum _MVE_CSC_MODE_E
{
    MVE_CSC_MODE_PIC_BT601_YUV2RGB = 0x00,
    MVE_CSC_MODE_PIC_BT601_RGB2YUV = 0x01,
    MVE_CSC_MODE_BUTT = 0xFF
} MVE_CSC_MODE_E;

typedef enum _MVE_SOBEL_OUT_CTRL_E
{
      MVE_SOBEL_OUT_CTRL_BOTH = 0x00,
      MVE_SOBEL_OUT_CTRL_HOR = 0x01,
      MVE_SOBEL_OUT_CTRL_VER = 0x02,
      MVE_SOBEL_OUT_CTRL_BUTT = 0xFF
} MVE_SOBEL_OUT_CTRL_E;

typedef enum _MVE_THRESH_MODE_E
{
    MVE_THRESH_MODE_BINARY = 0x00,
    MVE_THRESH_MODE_TRUNC = 0x01,
    MVE_THRESH_MODE_TO_MINVAL = 0x02,
    MVE_THRESH_MODE_MIN_MID_MAX = 0x03,
    MVE_THRESH_MODE_ORI_MID_MAX = 0x04,
    MVE_THRESH_MODE_MIN_MID_ORI = 0x05,
    MVE_THRESH_MODE_MIN_ORI_MAX = 0x06,
    MVE_THRESH_MODE_ORI_MID_ORI = 0x07,
    MVE_THRESH_MODE_BUTT = 0xFF
} MVE_THRESH_MODE_E;

typedef enum _MVE_MAG_AND_ANG_OUT_CTRL_E
{
MVE_MAG_AND_ANG_OUT_CTRL_MAG = 0x00,
MVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG = 0x01,
MVE_MAG_AND_ANG_OUT_CTRL_BUTT = 0xFF
} MVE_MAG_AND_ANG_OUT_CTRL_E;

typedef enum _MVE_SUB_MODE_E
{
    MVE_SUB_MODE_ABS = 0x00,
    MVE_SUB_MODE_SHIFT = 0x01,
    MVE_SUB_MODE_BUTT = 0xFF
} MVE_SUB_MODE_E;

typedef enum _MVE_THRESH_S16_MODE_E
{
    MVE_THRESH_S16_MODE_S16_TO_S8_MIN_MID_MAX = 0x00,
    MVE_THRESH_S16_MODE_S16_TO_S8_MIN_ORI_MAX = 0x01,
    MVE_THRESH_S16_MODE_S16_TO_U8_MIN_MID_MAX = 0x02,
    MVE_THRESH_S16_MODE_S16_TO_U8_MIN_ORI_MAX = 0x03,
    MVE_THRESH_S16_MODE_BUTT = 0xFF
} MVE_THRESH_S16_MODE_E;

typedef enum _MVE_THRESH_U16_MODE_E
{
    MVE_THRESH_U16_MODE_U16_TO_U8_MIN_MID_MAX = 0x00,
    MVE_THRESH_U16_MODE_U16_TO_U8_MIN_ORI_MAX = 0x01,
    MVE_THRESH_U16_MODE_BUTT = 0xFF
} MVE_THRESH_U16_MODE_E;

typedef enum _MVE_16BIT_TO_8BIT_MODE_E
{
    MVE_16BIT_TO_8BIT_MODE_S16_TO_S8 = 0x00,
    MVE_16BIT_TO_8BIT_MODE_S16_TO_U8_ABS = 0x01,
    MVE_16BIT_TO_8BIT_MODE_S16_TO_U8_BIAS = 0x02,
    MVE_16BIT_TO_8BIT_MODE_U16_TO_U8 = 0x03,
    MVE_16BIT_TO_8BIT_MODE_BUTT = 0xFF
} MVE_16BIT_TO_8BIT_MODE_E;

typedef enum _MVE_ORD_STAT_FILTER_MODE_E
{
    MVE_ORD_STAT_FILTER_MODE_MEDIAN = 0x00,
    MVE_ORD_STAT_FILTER_MODE_MAX = 0x01,
    MVE_ORD_STAT_FILTER_MODE_MIN = 0x02,
    MVE_ORD_STAT_FILTER_MODE_BUTT = 0xFF
} MVE_ORD_STAT_FILTER_MODE_E;

typedef enum _MVE_BERNSEN_MODE_E
{
    MVE_BERNSEN_MODE_NORMAL = 0x00,
    MVE_BERNSEN_MODE_THRESH = 0x01,
    MVE_BERNSEN_MODE_BUTT = 0xFF
} MVE_BERNSEN_MODE_E;

typedef enum _MVE_INTEG_OUT_CTRL_E
{
    MVE_INTEG_OUT_CTRL_COMBINE = 0x00,
    MVE_INTEG_OUT_CTRL_SUM = 0x01,
    MVE_INTEG_OUT_CTRL_SQSUM = 0x02,
    MVE_INTEG_OUT_CTRL_BUTT = 0xFF
} MVE_INTEG_OUT_CTRL_E;

typedef enum _MVE_SAD_OUT_CTRL_E
{
    MVE_SAD_OUT_CTRL_16BIT_BOTH = 0x00,
    MVE_SAD_OUT_CTRL_8BIT_BOTH = 0x01,
    MVE_SAD_OUT_CTRL_16BIT_SAD = 0x02,
    MVE_SAD_OUT_CTRL_8BIT_SAD = 0x03,
    MVE_SAD_OUT_CTRL_THRESH = 0x04,
    MVE_SAD_OUT_CTRL_BUTT = 0xFF
} MVE_SAD_OUT_CTRL_E;

typedef enum _MVE_SAD_MODE_E
{
    MVE_SAD_MODE_MB_4X4 = 0x00,
    MVE_SAD_MODE_MB_8X8 = 0x01,
    MVE_SAD_MODE_MB_16X16 = 0x02,
    MVE_SAD_MODE_BUTT = 0xFF
} MVE_SAD_MODE_E;

typedef enum _MVE_NORM_GRAD_OUT_CTRL_E
{
    MVE_NORM_GRAD_OUT_CTRL_HOR_AND_VER = 0x00,
    MVE_NORM_GRAD_OUT_CTRL_HOR = 0x01,
    MVE_NORM_GRAD_OUT_CTRL_VER = 0x02,
    MVE_NORM_GRAD_OUT_CTRL_COMBINE = 0X03,
    MVE_NORM_GRAD_OUT_CTRL_BUTT = 0xFF
} MVE_NORM_GARD_OUT_CTRL_E;

typedef enum _MVE_SVM_TYPE_E
{
    MVE_SVM_TYPE_C_SVC = 0x00,
    MVE_SVM_TYPE_NU_SVC = 0x01,
    MVE_SVM_TYPE_BUTT = 0xFF
} MVE_SVM_TYPE_E;

typedef enum _MVE_SVM_KERNEL_TYPE_E
{
    MVE_SVM_KERNEL_TYPE_LINEAR = 0x00,
    MVE_SVM_KERNEL_TYPE_POLY = 0x01,
    MVE_SVM_KERNEL_TYPE_RBF = 0x02,
    MVE_SVM_KERNEL_TYPE_SIGMOID = 0x03,
    MVE_SVM_KERNEL_TYPE_BUTT = 0xFF
} MVE_SVM_KERNEL_TYPE_E;

typedef enum _MVE_LBP_CMP_MODE_E
{
    MVE_LBP_CMP_MODE_NORMAL = 0x00,
    MVE_LBP_CMP_MODE_ABS = 0x01,
    MVE_LBP_CMP_MODE_BUTT = 0xFF
} MVE_LBP_CMP_MODE_E;

typedef enum _MVE_ANN_MLP_ACTIV_FUNC_E
{
    MVE_ANN_MLP_ACTIV_FUNC_IDENTITY = 0x0,
    MVE_ANN_MLP_ACTIV_FUNC_SIGMOID_SYM = 0x1,
    MVE_ANN_MLP_ACTIV_FUNC_GAUSSIAN = 0x2,

    MVE_ANN_MLP_ACTIV_FUNC_BUTT
}MVE_ANN_MLP_ACTIV_FUNC_E;

typedef struct _MVE_IMG_INFO
{
    S16 width;
    S16 height;
} MVE_IMG_INFO;

typedef struct _MVE_IMAGE_S
{
    MVE_IMAGE_TYPE_E enType;
    void   *pu32PhyAddr[3];
    U8  *pu8Addr[3];
    U16 u16Stride[3];
    U16 u16Width;
    U16 u16Height;
    U16 u16Reserved;
} MVE_IMAGE_S;

typedef MVE_IMAGE_S MVE_SRC_IMAGE_S;
typedef MVE_IMAGE_S MVE_DST_IMAGE_S;

typedef struct _MVE_FILTER_CTRL_S
{
    S8 as8Mask[25];
    U8 u8Norm;
} MVE_FILTER_CTRL_S;

typedef struct _MVE_CSC_CTRL_S
{
    MVE_CSC_MODE_E enMode;
} MVE_CSC_CTRL_S;

typedef struct _MVE_FILTER_AND_CSC_CTRL_S
{
    MVE_CSC_MODE_E enMode;
    S8 as8Mask[25];
    U8 u8Norm;
} MVE_FILTER_AND_CSC_CTRL_S;

typedef struct _MVE_SOBEL_CTRL_S
{
    MVE_SOBEL_OUT_CTRL_E enOutCtrl;
    S8 as8Mask[25];
} MVE_SOBEL_CTRL_S;

typedef struct _MVE_DILATE_CTRL_S
{
    U8 au8Mask[25];
} MVE_DILATE_CTRL_S;

typedef struct _MVE_ERODE_CTRL_S
{
    U8 au8Mask[25];
} MVE_ERODE_CTRL_S;

typedef struct _MVE_THRESH_CTRL_S
{
    MVE_THRESH_MODE_E enMode;
    U8 u8LowThr;
    U8 u8HighThr;
    U8 u8MinVal;
    U8 u8MidVal;
    U8 u8MaxVal;
} MVE_THRESH_CTRL_S;

typedef struct _MVE_MAG_AND_ANG_CTRL_S
{
    MVE_MAG_AND_ANG_OUT_CTRL_E enOutCtrl;
    U16 u16Thr;
    S8 as8Mask[25];
} MVE_MAG_AND_ANG_CTRL_S;

typedef struct _MVE_SUB_CTRL_S
{
    MVE_SUB_MODE_E enMode;
} MVE_SUB_CTRL_S;

typedef struct _MVE_ADD_CTRL_S
{
    U0Q16 u0q16X;
    U0Q16 u0q16Y;
} MVE_ADD_CTRL_S;

typedef enum _MVE_ACC_MODE_E
{
    MVE_ACC_MODE_ADD = 0x00,
    MVE_ACC_MODE_SUB = 0x01,
} MVE_ACC_MODE_E;

typedef struct _MVE_ACC_CTRL_S
{
    MVE_ACC_MODE_E enMode;
} MVE_ACC_CTRL_S;

typedef union _MVE_8BIT_U
{
    S8 s8Val;
    U8 u8Val;
} MVE_8BIT_U;

typedef struct _MVE_THRESH_S16_CTRL_S
{
    MVE_THRESH_S16_MODE_E enMode;
    S16 s16LowThr;
    S16 s16HighThr;
    MVE_8BIT_U un8MinVal;
    MVE_8BIT_U un8MidVal;
    MVE_8BIT_U un8MaxVal;
} MVE_THRESH_S16_CTRL_S;

typedef struct _MVE_THRESH_U16_CTRL_S
{
    MVE_THRESH_U16_MODE_E enMode;
    U16 u16LowThr;
    U16 u16HighThr;
    U8 u8MinVal;
    U8 u8MidVal;
    U8 u8MaxVal;
} MVE_THRESH_U16_CTRL_S;

typedef struct _MVE_16BIT_TO_8BIT_CTRL_S
{
    MVE_16BIT_TO_8BIT_MODE_E enMode;
    U16 u16Denominator;
    U8 u8Numerator;
    S8 s8Bias;
} MVE_16BIT_TO_8BIT_CTRL_S;

typedef struct _MVE_ORD_STAT_FILTER_CTRL_S
{
    MVE_ORD_STAT_FILTER_MODE_E enMode;
} MVE_ORD_STAT_FILTER_CTRL_S;

typedef struct _MVE_BERNSEN_CTRL_S
{
    MVE_BERNSEN_MODE_E enMode;
    U8 u8WinSize;
    U8 u8Thr;
} MVE_BERNSEN_CTRL_S;

typedef struct _MVE_CCL_CTRL_S
{
    U16 u16InitAreaThr;
    U16 u16Step;
} MVE_CCL_CTRL_S;

typedef struct _MVE_REGION_S
{
    U32 u32Area;
    U16 u16Left;
    U16 u16Right;
    U16 u16Top;
    U16 u16Bottom;
} MVE_REGION_S;

typedef struct _MVE_CCBLOB_S
{
    U16 u16CurAreaThr;
    S8 s8LabelStatus;
    U8 u8RegionNum;
    MVE_REGION_S astRegion[MVE_MAX_REGION_NUM];
} MVE_CCBLOB_S;

typedef struct _MVE_INTEG_CTRL_S
{
    MVE_INTEG_OUT_CTRL_E enOutCtrl;
} MVE_INTEG_CTRL_S;

typedef struct _MVE_SAD_CTRL_S
{
    MVE_SAD_MODE_E enMode;
    MVE_SAD_OUT_CTRL_E enOutCtrl;
    U16 u16Thr;
    U8 u8MinVal;
    U8 u8MaxVal;
} MVE_SAD_CTRL_S;

typedef struct _MVE_NCC_DST_MEM_S
{
    U64 u64Numerator;
    U64 u64QuadSum1;
    U64 u64QuadSum2;
} MVE_NCC_DST_MEM_S;

typedef struct _MVE_MAP_LUT_MEM_S
{
    U8 au8Map[MVE_MAP_NUM];
} MVE_MAP_LUT_MEM_S;

typedef struct _MVE_MEM_INFO_S
{
    void  *pu32PhyAddr;
    U8  *pu8VirAddr;
    U32 u32Size;
} MVE_MEM_INFO_S;

typedef MVE_MEM_INFO_S MVE_SRC_MEM_INFO_S;
typedef MVE_MEM_INFO_S MVE_DST_MEM_INFO_S;

typedef struct _MVE_HIST_MEM_S
{
    U32 au32Hist[MVE_HIST_NUM];
} MVE_HIST_TABLE_MEM_S;

typedef struct _MVE_EQUALIZE_HIST_CTRL_S
{
    MVE_MEM_INFO_S stMem;
} MVE_EQUALIZE_HIST_CTRL_S;

typedef struct _MVE_EQUALIZE_HIST_CTRL_MEM_S
{
    U32 au32Hist[MVE_HIST_NUM];
    U8 au8Map[MVE_MAP_NUM];
} MVE_EQUALIZE_HIST_CTRL_MEM_S;

typedef struct _MVE_NORM_GARD_CTRL_S
{
    MVE_NORM_GARD_OUT_CTRL_E enOutCtrl;
    S8 as8Mask[25];
    U8 u8Norm;
} MVE_NORM_GRAD_CTRL_S;

typedef struct _MVE_CANNY_HYS_EDGE_CTRL_S
{
    MVE_MEM_INFO_S stMem;
    U16 u16LowThr;
    U16 u16HighThr;
    S8 as8Mask[25];
} MVE_CANNY_HYS_EDGE_CTRL_S;

typedef struct _MVE_POINT_U16_S
{
    U16 u16X;
    U16 u16Y;
} MVE_POINT_U16_S;

typedef struct _MVE_CANNY_STACK_SIZE_S
{
    U32 u32StackSize;
    U8 u8Reserved[12];
} MVE_CANNY_STACK_SIZE_S;

typedef struct _MVE_LOOK_UP_TABLE_S
{
    MVE_MEM_INFO_S stTable;
    U16 u16ElemNum;
    U8 u8TabInPreci;
    U8 u8TabOutNorm;
    S32 s32TabInLower;
    S32 s32TabInUpper;
} MVE_LOOK_UP_TABLE_S;

typedef struct _MVE_SVM_MODEL_S
{
    MVE_SVM_TYPE_E enType;
    MVE_SVM_KERNEL_TYPE_E enKernelType;
    MVE_MEM_INFO_S stSv;
    MVE_MEM_INFO_S stDf;
    U32 u32TotalDfSize;

    U16 u16FeatureDim;
    U16 u16SvTotal;
    U8 u8ClassCount;
} MVE_SVM_MODEL_S;

typedef struct _MVE_LBP_CTRL_S
{
    MVE_LBP_CMP_MODE_E enMode;
    MVE_8BIT_U un8BitThr;
} MVE_LBP_CTRL_S;

typedef struct _MVE_GMM_CTRL_S
{
    U22Q10 u22q10NoiseVar;
    U22Q10 u22q10MaxVar;
    U22Q10 u22q10MinVar;
    U0Q16 u0q16LearnRate;
    U0Q16 u0q16BgRatio;
    U8Q8 u8q8VarThr;
    U0Q16 u0q16InitWeight;
    U8 u8ModelNum;
} MVE_GMM_CTRL_S;

typedef struct _MVE_LINE_FILTER_HOR_CTRL_S
{
    U8 u8GapMinLen;
    U8 u8DensityThr;
    U8 u8HorThr;
} MVE_LINE_FILTER_HOR_CTRL_S;

typedef struct _MVE_LINE_FILTER_VER_CTRL_S
{
    U8 u8VerThr;
} MVE_LINE_FILTER_VER_CTRL_S;

typedef struct _MVE_NOISE_REMOVE_HOR_CTRL_S
{
    U8 u8HorThr;
    U8 u8HorThrMax;
} MVE_NOISE_REMOVE_HOR_CTRL_S;

typedef struct _MVE_NOISE_REMOVE_VER_CTRL_S
{
    U8 u8VerThr;
    U8 u8VerThrMax;
} MVE_NOISE_REMOVE_VER_CTRL_S;

typedef struct _MVE_ADP_THRESH_CTRL_S
{
    U8 u8RateThr;
    U8 u8HalfMaskx;
    U8 u8HalfMasky;
    S16 s16Offset;
    U8 u8ValueThr;
} MVE_ADP_THRESH_CTRL_S;

typedef struct _MVE_LINE_S
{
    void   *pu32PhyAddr;
    U8  *pu8Addr;
    U16 u16Len;
    U16 u16Reserved;
} MVE_LINE_S;

typedef struct _MVE_RADON_CTRL_S
{
    U8 u8Theta;
    U8 u8Thr;
} MVE_RADON_CTRL_S;

typedef struct _MVE_POINT_S25Q7_S
{
    S25Q7 s25q7X;
    S25Q7 s25q7Y;
} MVE_POINT_S25Q7_S;

typedef struct _MVE_MV_S9Q7_S
{
    S32 s32Status;
    S9Q7 s9q7Dx;
    S9Q7 s9q7Dy;
} MVE_MV_S9Q7_S;

typedef struct _MVE_LK_OPTICAL_FLOW_CTRL_S
{
    U16 u16CornerNum;
    U0Q8 u0q8MinEigThr;
    U8 u8IterCount;
    U0Q8 u0q8Epsilon;
    U16 u16PyrLevel;
} MVE_LK_OPTICAL_FLOW_CTRL_S;

typedef struct _MVE_ST_CORNER_CTRL_S
{
    U16 maxCorners;
    U16 minDistance;
} MVE_ST_CORNER_CTRL_S;

typedef enum _MVE_BINARY_ALTER_TIMES_MODE_E
{
    MVE_BINARY_ALTER_TIMES_MODE_BOTH = 0,
    MVE_BINARY_ALTER_TIMES_MODE_HOR = 1,
    MVE_BINARY_ALTER_TIMES_MODE_VER = 2,
} MVE_BINARY_ALTER_TIMES_MODE_E;

typedef struct _MVE_BINARY_ALTER_TIMES_CTRL_S
{
    MVE_BINARY_ALTER_TIMES_MODE_E enMode;
    U16 u16HorThr;
    U16 u16VerThr;
} MVE_BINARY_ALTER_TIMES_CTRL_S;

typedef struct _MVE_ANN_MLP_MODEL_S
{
    MVE_ANN_MLP_ACTIV_FUNC_E enActivFunc;
    MVE_MEM_INFO_S stWeight;
    U32 u32TotalWeightSize;
    U16 au16LayerCount[8];
    U16 u16MaxCount;
    U8 u8LayerNum;
}MVE_ANN_MLP_MODEL_S;

MVE_HANDLE MI_MVE_Init(MVE_IMG_INFO *pstImgInfo);
MI_RET MI_MVE_Uninit(MVE_HANDLE handle);

MI_RET MI_MVE_AllocateImage(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstImage, MVE_IMAGE_TYPE_E enImageType, U16 u16Stride, U16 u16Width, U16 u16Height, const char *pszName, MVE_MEM_ALLOC_TYPE_E enAllocType);
MI_RET MI_MVE_FreeImage(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstImage);
MI_RET MI_MVE_AllocateBuffer(MVE_HANDLE pMveHandle, MVE_MEM_INFO_S *pstBuffer, S32 u32Size, const char *pszName, MVE_MEM_ALLOC_TYPE_E enAllocType);
MI_RET MI_MVE_FreeBuffer(MVE_HANDLE pMveHandle, MVE_MEM_INFO_S *pstBuffer);

MI_RET MI_MVE_Filter(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc,MVE_DST_IMAGE_S *pstDst, MVE_FILTER_CTRL_S *pstFltCtrl, bool bInstant);
MI_RET MI_MVE_FilterAndCSC(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S*pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_FILTER_AND_CSC_CTRL_S *pstFltCscCtrl, bool bInstant);
MI_RET MI_MVE_CSC(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc,MVE_DST_IMAGE_S *pstDst, MVE_CSC_CTRL_S *pstCscCtrl, bool bInstant);
MI_RET MI_MVE_Sobel(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc,MVE_DST_IMAGE_S *pstDstH, MVE_DST_IMAGE_S *pstDstV, MVE_SOBEL_CTRL_S *pstSobelCtrl, bool bInstant);
MI_RET MI_MVE_MagAndAng(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDstMag, MVE_DST_IMAGE_S *pstDstAng, MVE_MAG_AND_ANG_CTRL_S *pstMagAndAngCtrl, bool bInstant);
MI_RET MI_MVE_Dilate(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_DILATE_CTRL_S *pstDilateCtrl,bool bInstant);
MI_RET MI_MVE_Erode(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_ERODE_CTRL_S *pstErodeCtrl,bool bInstant);
MI_RET MI_MVE_Thresh(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_THRESH_CTRL_S *pstThrCtrl, bool bInstant);
MI_RET MI_MVE_OrdStatFilter(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc,MVE_DST_IMAGE_S *pstDst,MVE_ORD_STAT_FILTER_CTRL_S *pstOrdStatFltCtrl, bool bInstant);
MI_RET MI_MVE_Bernsen(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc,MVE_DST_IMAGE_S *pstDst,MVE_BERNSEN_CTRL_S *pstBernsenCtrl,bool bInstant);
MI_RET MI_MVE_Map(MVE_HANDLE pMveHandle,MVE_SRC_IMAGE_S *pstSrc,MVE_MAP_LUT_MEM_S *pstMap, MVE_DST_IMAGE_S *pstDst,bool bInstant);
MI_RET MI_MVE_And(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, bool bInstant);
MI_RET MI_MVE_Or(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, bool bInstant);
MI_RET MI_MVE_Xor(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, bool bInstant);
MI_RET MI_MVE_Sub(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, MVE_SUB_CTRL_S *pstSubCtrl, bool bInstant);
MI_RET MI_MVE_Add(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst, MVE_ADD_CTRL_S *pstAddCtrl, bool bInstant);
MI_RET MI_MVE_Acc(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_ACC_CTRL_S *pstCtrl, bool bInstant);
MI_RET MI_MVE_Acc_Neon(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_ACC_CTRL_S *pstCtrl);
MI_RET MI_MVE_Thresh_S16(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_THRESH_S16_CTRL_S *pstThrS16Ctrl, bool bInstant);
MI_RET MI_MVE_Thresh_U16(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_THRESH_U16_CTRL_S *pstThrU16Ctrl, bool bInstant);
MI_RET MI_MVE_16BitTo8Bit(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_16BIT_TO_8BIT_CTRL_S *pst16BitTo8BitCtrl, bool bInstant);
MI_RET MI_MVE_CCL(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_CCBLOB_S *pstBlob, MVE_CCL_CTRL_S *pstCclCtrl, bool bInstant);
MI_RET MI_MVE_Integ(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_INTEG_CTRL_S *pstIntegCtrl, bool bInstant);
MI_RET MI_MVE_NCC(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_NCC_DST_MEM_S *pstDst, bool bInstant);
MI_RET MI_MVE_Hist(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_MEM_INFO_S *pstDst, bool bInstant);
MI_RET MI_MVE_EqualizeHist(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_EQUALIZE_HIST_CTRL_S *pstEqualizeHistCtrl, bool bInstant);
MI_RET MI_MVE_SAD(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_DST_IMAGE_S *pstDst1, MVE_DST_IMAGE_S *pstDst2, MVE_SAD_CTRL_S *pstSADCtrl,bool bInstant);
MI_RET MI_MVE_NormGrad(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc,MVE_DST_IMAGE_S *pstDstH, MVE_DST_IMAGE_S *pstDstV, MVE_DST_IMAGE_S *pstDstHV, MVE_NORM_GRAD_CTRL_S *pstNormGradCtrl, bool bInstant);
MI_RET MI_MVE_CannyHysEdge(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstEdge, MVE_DST_MEM_INFO_S *pstStack, MVE_CANNY_HYS_EDGE_CTRL_S *pstCannyHysEdgeCtrl, bool bInstant);
MI_RET MI_MVE_CannyEdge(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstEdge, MVE_MEM_INFO_S *pstStack);
MI_RET MI_MVE_GMM(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstFg, MVE_DST_IMAGE_S *pstBg, MVE_MEM_INFO_S *pstModel, MVE_GMM_CTRL_S *pstGmmCtrl, bool bInstant);
MI_RET MI_MVE_LBP(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_LBP_CTRL_S *pstLbpCtrl, bool bInstant);
MI_RET MI_MVE_LineFilterHor(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_LINE_FILTER_HOR_CTRL_S *pstLineFilterHorCtrl, bool bInstant);
MI_RET MI_MVE_LineFilterVer(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_LINE_FILTER_VER_CTRL_S *pstLineFilterVerCtrl, bool bInstant);
MI_RET MI_MVE_NoiseRemoveHor(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_NOISE_REMOVE_HOR_CTRL_S *pstNoiseRemoveHorCtrl, bool bInstant);
MI_RET MI_MVE_NoiseRemoveVer(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_NOISE_REMOVE_VER_CTRL_S *pstNoiseRemoveVerCtrl, bool bInstant);
MI_RET MI_MVE_AdpThresh(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_SRC_IMAGE_S *pstInteg, MVE_DST_IMAGE_S *pstDst, MVE_ADP_THRESH_CTRL_S *pstAdpThrCtrl, bool bInstant);

MI_RET MI_MVE_BinaryAlterTimes(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_MEM_INFO_S *pstHor, MVE_DST_MEM_INFO_S *pstVer, MVE_BINARY_ALTER_TIMES_CTRL_S *pstCtrl, bool bInstant);
MI_RET MI_MVE_Otsu(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, U8 *pu8Thr);
MI_RET MI_MVE_RadonHor(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_RADON_CTRL_S *pstRadonCtrl);
MI_RET MI_MVE_RadonVer(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_RADON_CTRL_S *pstRadonCtrl);
MI_RET MI_MVE_LKOpticalFlow(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S* pstSrcPre, MVE_SRC_IMAGE_S* pstSrcCur, MVE_SRC_MEM_INFO_S *pstPoint, MVE_MEM_INFO_S *pstMv, MVE_LK_OPTICAL_FLOW_CTRL_S *pstLkOptiFlowCtrl, bool bInstant );
MI_RET MI_MVE_LK_Optical_Flow_SelectGoodFeatures(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_MEM_INFO_S *pstCorner, MVE_ST_CORNER_CTRL_S *pstCornerCtrl, U0Q8 u0q8MinEigThr);
MI_RET MI_MVE_ANN_CreateTable(S16 *ps16Table, U16 u16ElemNum, U8 u8TabInPreci, U8 u8TabOutNorm, float fAlpha, float fBeta, MVE_ANN_MLP_ACTIV_FUNC_E enActivFunc);
MI_RET MI_MVE_ANN_MLP_LoadModel(const char *pchFileName, MVE_ANN_MLP_MODEL_S *pstAnnModel);
MI_RET MI_MVE_ANN_MLP_Predict(MVE_HANDLE pMveHandle, MVE_SRC_MEM_INFO_S *pstSrc, MVE_LOOK_UP_TABLE_S *pstActivFuncTab, MVE_ANN_MLP_MODEL_S *pstAnnModel, MVE_DST_MEM_INFO_S *pstDst);
MI_RET MI_MVE_ANN_MLP_UnloadModel(MVE_ANN_MLP_MODEL_S *pstAnnModel);

#ifdef __cplusplus
}
#endif

#endif
