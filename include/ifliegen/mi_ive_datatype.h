#ifndef _MI_IVE_DATATYPE_H_
#define _MI_IVE_DATATYPE_H_

#include "mi_common_datatype.h"

#define MI_IVE_HANDLE_MAX (128)
#define MI_IVE_HIST_NUM (256)
#define MI_IVE_MAP_NUM (256)
#define MI_IVE_MAX_REGION_NUM (255)
#define MI_IVE_ST_MAX_CORNER_NUM (200)
#define MI_IVE_MASK_SIZE_5X5 (25)
#define MI_IVE_CANNY_STACK_RESERVED_SIZE (12)
#define MI_IVE_ERR_INVALID_DEVID MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_DEVID)
#define MI_IVE_ERR_INVALID_CHNID MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_CHNID)
#define MI_IVE_ERR_ILLEGAL_PARAM MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_ILLEGAL_PARAM)
#define MI_IVE_ERR_EXIST MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_EXIST)
#define MI_IVE_ERR_UNEXIST MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_UNEXIST)
#define MI_IVE_ERR_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)
#define MI_IVE_ERR_NOT_CONFIG MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_CONFIG)
#define MI_IVE_ERR_NOT_SUPPORT MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_SUPPORT)
#define MI_IVE_ERR_NOT_PERM MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_PERM)
#define MI_IVE_ERR_NOMEM MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOMEM)
#define MI_IVE_ERR_NOBUF MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOBUF)
#define MI_IVE_ERR_BUF_EMPTY MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUF_EMPTY)
#define MI_IVE_ERR_BUF_FULL MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUF_FULL)
#define MI_IVE_ERR_SYS_NOTREADY MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_SYS_NOTREADY)
#define MI_IVE_ERR_BADADDR MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BADADDR)
#define MI_IVE_ERR_BUSY MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUSY)
#define MI_IVE_ERR_CHN_NOT_STARTED MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_CHN_NOT_STARTED)
#define MI_IVE_ERR_CHN_NOT_STOPED MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_CHN_NOT_STOPED)
#define MI_IVE_ERR_NOT_INIT MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_INIT)
#define MI_IVE_ERR_SYS_TIMEOUT MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_SYS_TIMEOUT)
#define MI_IVE_ERR_FAILED MI_DEF_ERR(E_MI_MODULE_ID_IVE, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)

typedef unsigned char MI_U0Q8;

typedef unsigned char MI_U1Q7;

typedef unsigned char MI_U5Q3;

typedef unsigned short MI_U0Q16;

typedef unsigned short MI_U4Q12;

typedef unsigned short MI_U6Q10;

typedef unsigned short MI_U8Q8;

typedef unsigned short MI_U12Q4;

typedef unsigned short MI_U14Q2;

typedef short MI_S9Q7;

typedef short MI_S14Q2;

typedef short MI_S1Q15;

typedef unsigned int MI_U22Q10;

typedef unsigned int MI_U25Q7;

typedef int MI_S25Q7;

typedef int MI_S16Q16;

typedef enum
{
    E_MI_IVE_IMAGE_TYPE_U8C1,
    E_MI_IVE_IMAGE_TYPE_S8C1,
    E_MI_IVE_IMAGE_TYPE_YUV420SP,
    E_MI_IVE_IMAGE_TYPE_YUV422SP,
    E_MI_IVE_IMAGE_TYPE_YUV420P,
    E_MI_IVE_IMAGE_TYPE_YUV422P,
    E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE,
    E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR,
    E_MI_IVE_IMAGE_TYPE_S16C1,
    E_MI_IVE_IMAGE_TYPE_U16C1,
    E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE,
    E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR,
    E_MI_IVE_IMAGE_TYPE_S32C1,
    E_MI_IVE_IMAGE_TYPE_U32C1,
    E_MI_IVE_IMAGE_TYPE_S64C1,
    E_MI_IVE_IMAGE_TYPE_U64C1,
    E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21,
    E_MI_IVE_IMAGE_TYPE_YUV422_YUYV,
    E_MI_IVE_IMAGE_TYPE_FP16,
    E_MI_IVE_IMAGE_TYPE_FP32,
    E_MI_IVE_IMAGE_TYPE_MAX,
} MI_IVE_ImageType_e;

typedef struct MI_IVE_Image_s
{
    MI_IVE_ImageType_e eType;
    MI_PHY aphyPhyAddr[3];
    MI_U8 *apu8VirAddr[3];
    MI_U16 azu16Stride[3];
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16Reserved;
} MI_IVE_Image_t;

typedef MI_IVE_Image_t MI_IVE_SrcImage_t;

typedef MI_IVE_Image_t MI_IVE_DstImage_t;

typedef struct MI_IVE_MemInfo_s
{
    MI_PHY phyPhyAddr;
    MI_U8 *pu8VirAddr;
    MI_U32 u32Size;
} MI_IVE_MemInfo_t;

typedef MI_IVE_MemInfo_t MI_IVE_SrcMemInfo_t;

typedef MI_IVE_MemInfo_t MI_IVE_DstMemInfo_t;

typedef struct MI_IVE_Data_s
{
    MI_PHY phyPhyAddr;
    MI_U8 *pu8VirAddr;
    MI_U16 u16Stride;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16Reserved;
} MI_IVE_Data_s;

typedef MI_IVE_Data_s MI_IVE_SrcData_t;

typedef MI_IVE_Data_s MI_IVE_DstData_t;

typedef union
{
    MI_S8 s8Val;
    MI_U8 u8Val;
} MI_IVE_Length8bit_u;

typedef struct MI_IVE_PointU16_s
{
    MI_U16 u16X;
    MI_U16 u16Y;
} MI_IVE_PointU16_t;

typedef struct MI_IVE_PointS25Q7_s
{
    MI_S25Q7 s25q7X;
    MI_S25Q7 s25q7Y;
} MI_IVE_PointS25Q7_t;

typedef struct MI_IVE_Rect_s
{
    MI_U16 u16X;
    MI_U16 u16Y;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_IVE_Rect_t;

typedef struct MI_IVE_FilterCtrl_s
{
    MI_S8 as8Mask[MI_IVE_MASK_SIZE_5X5];
    MI_U8 u8Norm;
} MI_IVE_FilterCtrl_t;

typedef enum
{
    E_MI_IVE_CSC_MODE_PIC_BT601_YUV2RGB,
    E_MI_IVE_CSC_MODE_PIC_BT601_YUV2BGR,
    E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV,
    E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV,
    E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2RGB,
    E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2BGR,
    E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV_NV21,
    E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV_NV21,
    E_MI_IVE_CSC_MODE_MAX,
} MI_IVE_CscMode_e;

typedef struct MI_IVE_CscCtrl_s
{
    MI_IVE_CscMode_e eMode;
} MI_IVE_CscCtrl_t;

typedef struct MI_IVE_FilterAndCscCtrl_s
{
    MI_IVE_CscMode_e eMode;
    MI_S8 as8Mask[MI_IVE_MASK_SIZE_5X5];
    MI_U8 u8Norm;
} MI_IVE_FilterAndCscCtrl_t;

typedef enum
{
    E_MI_IVE_SOBEL_OUT_CTRL_BOTH,
    E_MI_IVE_SOBEL_OUT_CTRL_HOR,
    E_MI_IVE_SOBEL_OUT_CTRL_VER,
    E_MI_IVE_SOBEL_OUT_CTRL_MAX,
} MI_IVE_SobelOutCtrl_e;

typedef struct MI_IVE_SobelCtrl_s
{
    MI_IVE_SobelOutCtrl_e eOutCtrl;
    MI_S8 as8Mask[MI_IVE_MASK_SIZE_5X5];
} MI_IVE_SobelCtrl_t;

typedef enum
{
    E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG,
    E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG,
    E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAX,
} MI_IVE_MagAndAngOutCtrl_e;

typedef struct MI_IVE_MagAndAngCtrl_s
{
    MI_IVE_MagAndAngOutCtrl_e eOutCtrl;
    MI_U16 u16Thr;
    MI_S8 as8Mask[MI_IVE_MASK_SIZE_5X5];
} MI_IVE_MagAndAngCtrl_t;

typedef struct MI_IVE_DilateCtrl_s
{
    MI_U8 au8Mask[MI_IVE_MASK_SIZE_5X5];
} MI_IVE_DilateCtrl_t;

typedef struct MI_IVE_ErodeCtrl_s
{
    MI_U8 au8Mask[MI_IVE_MASK_SIZE_5X5];
} MI_IVE_ErodeCtrl_t;

typedef enum
{
    E_MI_IVE_THRESH_MODE_BINARY,
    E_MI_IVE_THRESH_MODE_TRUNC,
    E_MI_IVE_THRESH_MODE_TO_MINVAL,
    E_MI_IVE_THRESH_MODE_MIN_MID_MAX,
    E_MI_IVE_THRESH_MODE_ORI_MID_MAX,
    E_MI_IVE_THRESH_MODE_MIN_MID_ORI,
    E_MI_IVE_THRESH_MODE_MIN_ORI_MAX,
    E_MI_IVE_THRESH_MODE_ORI_MID_ORI,
    E_MI_IVE_THRESH_MODE_MAX,
} MI_IVE_ThreshMode_e;

typedef struct MI_IVE_ThreshCtrl_s
{
    MI_IVE_ThreshMode_e eMode;
    MI_U8 u8LowThr;
    MI_U8 u8HighThr;
    MI_U8 u8MinVal;
    MI_U8 u8MidVal;
    MI_U8 u8MaxVal;
} MI_IVE_ThreshCtrl_t;

typedef enum
{
    E_MI_IVE_SUB_MODE_ABS,
    E_MI_IVE_SUB_MODE_SMIFT,
    E_MI_IVE_SUB_MODE_MAX,
} MI_IVE_SubMode_e;

typedef struct MI_IVE_SubCtrl_s
{
    MI_IVE_SubMode_e eMode;
} MI_IVE_SubCtrl_t;

typedef enum
{
    E_MI_IVE_INTEG_OUT_CTRL_COMBINE,
    E_MI_IVE_INTEG_OUT_CTRL_SUM,
    E_MI_IVE_INTEG_OUT_CTRL_SQSUM,
    E_MI_IVE_INTEG_OUT_CTRL_MAX,
} MI_IVE_IntegOutCtrl_e;

typedef struct MI_IVE_IntegCtrl_s
{
    MI_IVE_IntegOutCtrl_e eOutCtrl;
} MI_IVE_IntegCtrl_t;

typedef enum
{
    E_MI_IVE_THRESH_S16_MODE_S16_TO_S8_MIN_MID_MAX,
    E_MI_IVE_THRESH_S16_MODE_S16_TO_S8_MIN_ORI_MAX,
    E_MI_IVE_THRESH_S16_MODE_S16_TO_U8_MIN_MID_MAX,
    E_MI_IVE_THRESH_S16_MODE_S16_TO_U8_MIN_ORI_MAX,
    E_MI_IVE_THRESH_S16_MODE_MAX,
} MI_IVE_ThreshS16Mode_e;

typedef struct MI_IVE_ThreshS16Ctrl_s
{
    MI_IVE_ThreshS16Mode_e eMode;
    MI_S16 s16LowThr;
    MI_S16 s16HighThr;
    MI_IVE_Length8bit_u un8MinVal;
    MI_IVE_Length8bit_u un8MidVal;
    MI_IVE_Length8bit_u un8MaxVal;
} MI_IVE_ThreshS16Ctrl_t;

typedef enum
{
    E_MI_IVE_THRESH_U16_MODE_U16_TO_U8_MIN_MID_MAX,
    E_MI_IVE_THRESH_U16_MODE_U16_TO_U8_MIN_ORI_MAX,
    E_MI_IVE_THRESH_U16_MODE_MAX,
} MI_IVE_ThreshU16Mode_e;

typedef struct MI_IVE_ThreshU16Ctrl_s
{
    MI_IVE_ThreshU16Mode_e eMode;
    MI_U16 u16LowThr;
    MI_U16 u16HighThr;
    MI_U8 u8MinVal;
    MI_U8 u8MidVal;
    MI_U8 u8MaxVal;
} MI_IVE_ThreshU16Ctrl_t;

typedef enum
{
    E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_S8,
    E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_U8_ABS,
    E_MI_IVE_16BIT_TO_8BIT_MODE_S16_TO_U8_BIAS,
    E_MI_IVE_16BIT_TO_8BIT_MODE_U16_TO_U8,
    E_MI_IVE_16BIT_TO_8BIT_MODE_MAX,
} MI_IVE_16BitTo8BitMode_e;

typedef struct MI_IVE_16bitTo8BitCtrl_s
{
    MI_IVE_16BitTo8BitMode_e eMode;
    MI_U16 u16Denominator;
    MI_U8 u8Numerator;
    MI_S8 s8Bias;
} MI_IVE_16bitTo8BitCtrl_t;

typedef enum
{
    E_MI_IVE_ORD_STAT_FILTER_MODE_MEDIAN,
    E_MI_IVE_ORD_STAT_FILTER_MODE_MAX,
    E_MI_IVE_ORD_STAT_FILTER_MODE_MIN,
    E_MI_IVE_ORD_STAT_FILTER_MODE_ENUM_MAX,
} MI_IVE_OrdStatFilterMode_e;

typedef struct MI_IVE_OrdStatFilter_s
{
    MI_IVE_OrdStatFilterMode_e eMode;
} MI_IVE_OrdStatFilter_t;

typedef struct MI_IVE_MapLutMem_s
{
    MI_U8 au8Map[MI_IVE_MAP_NUM];
} MI_IVE_MapLutMem_t;

typedef struct MI_IVE_EqualizeHistCtrlMem_s
{
    MI_U32 au32Hist[MI_IVE_HIST_NUM];
    MI_U8 au8Map[MI_IVE_MAP_NUM];
} MI_IVE_EqualizeHistCtrlMem_t;

typedef struct MI_IVE_EqualizeHistCtrl_s
{
    MI_IVE_MemInfo_t stMem;
} MI_IVE_EqualizeHistCtrl_t;

typedef enum
{
    E_MI_IVE_ADD_MODE_ROUNDING,
    E_MI_IVE_ADD_MOD_CLIPPING,
    E_MI_IVE_ADD_MODE_MAX,
} MI_IVE_AddMode_e;

typedef struct MI_IVE_AddCtrl_s
{
    MI_IVE_AddMode_e eMode;
    MI_U0Q16 u0q16X;
    MI_U0Q16 u0q16Y;
} MI_IVE_AddCtrl_t;

typedef struct MI_IVE_NccDstMem_s
{
    MI_U64 u64Numerator;
    MI_U64 u64QuadSum1;
    MI_U64 u64QuadSum2;
    MI_U8 au8Reserved[8];
} MI_IVE_NccDstMem_t;

typedef struct MI_IVE_Region_s
{
    MI_U32 u32Area;
    MI_U16 u16Left;
    MI_U16 u16Right;
    MI_U16 u16Top;
    MI_U16 u16Bottom;
} MI_IVE_Region_t;

typedef struct MI_IVE_CcBlob_s
{
    MI_U16 u16CurAreaThr;
    MI_S8 s8LabelStatus;
    MI_U8 u8RegionNum;
    MI_IVE_Region_t astRegion[MI_IVE_MAX_REGION_NUM];
} MI_IVE_CcBlob_t;

typedef enum
{
    E_MI_IVE_CCL_MODE_8C,
    E_MI_IVE_CCL_MODE_4C,
    E_MI_IVE_CCL_MODE_MAX,
} MI_IVE_CclMode_e;

typedef struct MI_IVE_Ccl_CTRL_S
{
    MI_U16 u16InitAreaThr;
    MI_U16 u16Step;
    MI_IVE_CclMode_e eCclMode;
} MI_IVE_CclCtrl_t;

typedef struct MI_IVE_GmmCtrl_s
{
    MI_U22Q10 u22q10NoiseVar;
    MI_U22Q10 u22q10MaxVar;
    MI_U22Q10 u22q10MinVar;
    MI_U0Q16 u0q16LearnRate;
    MI_U0Q16 u0q16BgRatio;
    MI_U8Q8 u8q8VarThr;
    MI_U0Q16 u0q16InitWeight;
    MI_U8 u8ModelNum;
} MI_IVE_GmmCtrl_t;

typedef struct MI_IVE_CannyHysEdgeCtrl_s
{
    MI_IVE_MemInfo_t stMem;
    MI_U16 u16LowThr;
    MI_U16 u16HighThr;
    MI_S8 as8Mask[MI_IVE_MASK_SIZE_5X5];
} MI_IVE_CannyHysEdgeCtrl_t;

typedef struct MI_IVE_CannyStackSize_s
{
    MI_U32 u32StackSize;
    MI_U8 u8Reserved[MI_IVE_CANNY_STACK_RESERVED_SIZE];
} MI_IVE_CannyStackSize_t;

typedef enum
{
    E_MI_IVE_LBP_CMP_MODE_NORMAL,
    E_MI_IVE_LBP_CMP_MODE_ABS,
    E_MI_IVE_LBP_CMP_MODE_ABS_MUL,
    E_MI_IVE_LBP_CMP_MODE_MAX,
} MI_IVE_LbpCmpMode_e;

typedef enum
{
    E_MI_IVE_LBP_CHAL_MODE_U8C1,
    E_MI_IVE_LBP_CHAL_MODE_U8C2,
    E_MI_IVE_LBP_CHAL_MODE_MAX,
} MI_IVE_LbpChalMode_e;

typedef struct MI_IVE_LbpCtrrl_s
{
    MI_IVE_LbpCmpMode_e eMode;
    MI_IVE_LbpChalMode_e chMode;
    MI_IVE_Length8bit_u un8BitThr;
} MI_IVE_LbpCtrrl_t;

typedef enum
{
    E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR_AND_VER,
    E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR,
    E_MI_IVE_NORM_GRAD_OUT_CTRL_VER,
    E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE,
    E_MI_IVE_NORM_GRAD_OUT_CTRL_MAX,
} MI_IVE_NormGradOutCtrl_e;

typedef struct MI_IVE_NormGradCtrl_s
{
    MI_IVE_NormGradOutCtrl_e eOutCtrl;
    MI_S8 as8Mask[MI_IVE_MASK_SIZE_5X5];
    MI_U8 u8Norm;
} MI_IVE_NormGradCtrl_t;

typedef struct MI_IVE_MvS9Q7_s
{
    MI_S32 s32Status;
    MI_S9Q7 s9q7Dx;
    MI_S9Q7 s9q7Dy;
} MI_IVE_MvS9Q7_t;

typedef struct MI_IVE_LkOpticalFlowCtrl_s
{
    MI_U16 u16CornerNum;
    MI_U0Q8 u0q8MinEigThr;
    MI_U8 u8IterCount;
    MI_U0Q8 u0q8Epsilon;
} MI_IVE_LkOpticalFlowCtrl_t;

typedef enum
{
    E_MI_IVE_SAD_MODE_MB_4X4,
    E_MI_IVE_SAD_MODE_MB_8X8,
    E_MI_IVE_SAD_MODE_MB_16X16,
    E_MI_IVE_SAD_MODE_MAX,
} MI_IVE_SadMode_e;

typedef enum
{
    E_MI_IVE_SAD_OUT_CTRL_16BIT_BOTH,
    E_MI_IVE_SAD_OUT_CTRL_8BIT_BOTH,
    E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD,
    E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD,
    E_MI_IVE_SAD_OUT_CTRL_THRESH,
    E_MI_IVE_SAD_OUT_CTRL_MAX,
} MI_IVE_SadOutCtrl_e;

typedef struct MI_IVE_SadCtrl_s
{
    MI_IVE_SadMode_e eMode;
    MI_IVE_SadOutCtrl_e eOutCtrl;
    MI_U16 u16Thr;
    MI_U8 u8MinVal;
    MI_U8 u8MaxVal;
} MI_IVE_SadCtrl_t;

typedef enum
{
    E_MI_IVE_RESIZE_TYPE_U8C1,
    E_MI_IVE_RESIZE_TYPE_U8C3_PLANAR,
    E_MI_IVE_RESIZE_TYPE_U8C3_PACKAGE,
    E_MI_IVE_RESIZE_TYPE_YUV420SP,
    E_MI_IVE_RESIZE_TYPE_MAX,
} MVE_IVE_ResizeMode_e;

typedef enum
{
    E_MI_IVE_RESIZE_METHOD_BILINEAR,
    E_MI_IVE_RESIZE_METHOD_AREA,
    E_MI_IVE_RESIZE_METHOD_MAX,
} MI_IVE_ResizeMethod_e;

typedef struct _MVE_IVE_ResizeCtrl_s
{
    MVE_IVE_ResizeMode_e eMode;
    MI_IVE_ResizeMethod_e eResizeMethod;
} MVE_IVE_ResizeCtrl_t;

typedef enum
{
    E_MI_IVE_BERNSEN_MODE_NORMAL,
    E_MI_IVE_BERNSEN_MODE_THRESH,
    E_MI_IVE_BERNSEN_MODE_MAX,
} MVE_IVE_BernsenMode_e;

typedef struct MVE_IVE_BernsenCtrl_s
{
    MVE_IVE_BernsenMode_e enMode;
    MI_U8 u8WinSize;
    MI_U8 u8Thr;
} MVE_IVE_BernsenCtrl_t;

typedef struct MVE_IVE_AdpThreshCtrl_s
{
    MI_U8 u8RateThr;
    MI_U8 u8HalfMaskx;
    MI_U8 u8HalfMasky;
    MI_S8 s8Offset;
    MI_U8 u8ValueThr;
} MVE_IVE_AdpThreshCtrl_t;

typedef struct MVE_IVE_LineFilterHorCtrl_s
{
    MI_U8 u8GapMinLen;
    MI_U8 u8DensityThr;
    MI_U8 u8HorThr;
} MVE_IVE_LineFilterHorCtrl_t;

typedef struct MVE_IVE_LineFilterVerCtrl_s
{
    MI_U8 u8VerThr;
} MVE_IVE_LineFilterVerCtrl_t;

typedef struct MVE_IVE_NoiseRemoveHorCtrl_s
{
    MI_U8 u8HorThr;
    MI_U8 u8HorThrMax;
} MVE_IVE_NoiseRemoveHorCtrl_t;

typedef struct MVE_IVE_NoiseRemoveVerCtrl_s
{
    MI_U8 u8VerThr;
    MI_U8 u8VerThrMax;
} MVE_IVE_NoiseRemoveVerCtrl_t;

typedef enum
{
    E_MI_IVE_ACC_MODE_INCREASE,
    E_MI_IVE_ACC_MODE_DECREASE,
    E_MI_IVE_ACC_MODE_INCREASE_MAP_255TO1,
    E_MI_IVE_ACC_MODE_MAX,
} MVE_IVE_AccMode_e;

typedef struct MVE_IVE_AccCtrl_s
{
    MVE_IVE_AccMode_e enMode;
} MVE_IVE_AccCtrl_t;

typedef enum
{
    E_MI_IVE_BAT_OUT_CTRL_BOTH,
    E_MI_IVE_BAT_OUT_CTRL_HOR,
    E_MI_IVE_BAT_OUT_CTRL_VER,
    E_MI_IVE_BAT_OUT_CTRL_MAX,
} MVE_IVE_BatMode_e;

typedef struct MVE_IVE_BatCtrl_s
{
    MVE_IVE_BatMode_e enMode;
    MI_U16 u16HorTimes;
    MI_U16 u16VerTimes;
} MVE_IVE_BatCtrl_t;

typedef enum
{
    E_MI_IVE_MATRIX_TRANSFORM_TYPE_C1,
    E_MI_IVE_MATRIX_TRANSFORM_TYPE_C2,
    E_MI_IVE_MATRIX_TRANSFORM_TYPE_C3,
    E_MI_IVE_MATRIX_TRANSFORM_TYPE_MAX,
} MVE_IVE_MatrTranfMode_e;

typedef enum
{
    E_MI_IVE_MATRIX_TRANSFORM_CTRL_ROUNDING,
    E_MI_IVE_MATRIX_TRANSFORM_CTRL_CLIPPING,
    E_MI_IVE_MATRIX_TRANSFORM_CTRL_MAX,
} MVE_IVE_MatrTranfCtrlMode_e;

typedef struct MI_IVE_MatrTranfCtrl_S
{
    MVE_IVE_MatrTranfMode_e enMode;
    MVE_IVE_MatrTranfCtrlMode_e enCtrlMode;
    MI_S32 s32MatrixArray[9];
} MI_IVE_MatrTranfCtrl_t;

typedef enum
{
    E_MI_IVE_SHIFT_DETECT_MODE_SINGLE,
    E_MI_IVE_SHIFT_DETECT_MODE_MULTI,
    E_MI_IVE_SHIFT_DETECT_MODE_MAX,
} MVE_IVE_SHIFT_DETECT_MODE_e;

typedef struct MVE_IVE_SHIFT_DETECT_CTRL_S
{
    MVE_IVE_SHIFT_DETECT_MODE_e enMode;
    MI_U8 pyramid_level;
    MI_U8 search_range;
    MI_U16 u16Left;
    MI_U16 u16Top;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_IVE_SHIFT_DETECT_CTRL_t;

typedef enum
{
    E_MI_IVE_BGBLUR_MODE_BLUR,
    E_MI_IVE_BGBLUR_MODE_REPLACE,
    E_MI_IVE_BGBLUR_MODE_MOSAIC,
    E_MI_IVE_BGBLUR_MODE_BLUR_AND_MOSAIC,
    E_MI_IVE_BGBLUR_MODE_MAX,
} MI_IVE_BgBlurMode_e;

typedef enum
{
    E_MI_IVE_BGBLUR_MASK_OP_DILATE,
    E_MI_IVE_BGBLUR_MASK_OP_NONE,
    E_MI_IVE_BGBLUR_MASK_OP_ERODE,
    E_MI_IVE_BGBLUR_MASK_OP_MAX,
} MI_IVE_BgBlurMaskOp_e;

typedef struct MI_IVE_BgBlurCtrl_S
{
    MI_IVE_BgBlurMode_e eBgBlurMode;
    MI_U8 u8MaskThr;
    MI_U8 u8BlurLv;
    MI_U8 u8ScalingStage;
    MI_IVE_BgBlurMaskOp_e eBgBlurMaskOp;
    MI_U8 u8SaturationLv;
    MI_U8 u8MosaicSize;
} MI_IVE_BgBlurCtrl_t;

typedef enum
{
    E_MI_IVE_MAU_MODE_MATRIX_MULTIPLY,
    E_MI_IVE_MAU_MODE_COS_SIMI,
    E_MI_IVE_MAU_MODE_EUCLID_DIST,
    E_MI_IVE_MAU_MODE_MAX,
} MI_IVE_MAUMode_e;

typedef enum
{
    E_MI_IVE_MAU_OUT_MODE_RESULT_ONLY,
    E_MI_IVE_MAU_OUT_MODE_SORT_ONLY,
    E_MI_IVE_MAU_OUT_MODE_ALL,
    E_MI_IVE_MAU_OUT_MODE_MAX,
} MI_IVE_MAUOutMode_e;

typedef struct MI_IVE_MAUCtrl_S
{
    MI_IVE_MAUMode_e eMode;
    MI_IVE_MAUOutMode_e eOutMode;
    MI_U8 bUseLeftIdxMat;
    MI_U8 bUseRightIdxMat;
    MI_U8 bInFp32ToFp16;
} MI_IVE_MAUCtrl_t;

typedef enum
{
    E_MI_IVE_LK_OPF_PYR_OUT_MODE_CORNER_ONLY,
    E_MI_IVE_LK_OPF_PYR_OUT_MODE_CORNER_AND_STATUS,
    E_MI_IVE_LK_OPF_PYR_OUT_MODE_ALL,
    E_MI_IVE_LK_OPF_PYR_OUT_MODE_MAX,
} MI_IVE_LkOPFPyrOutMode_e;

typedef struct MI_IVE_LkOPFPyrCtrl_s
{
    MI_U16 u16CornerNum;
    MI_U0Q8 u0q8MinEigThr;
    MI_U8 u8IterCount;
    MI_U0Q8 u0q8Epsilon;
    MI_U8 u8PyramidLv;
    MI_U8 bUseInitFlow;
    MI_IVE_LkOPFPyrOutMode_e eOutMode;
    MI_IVE_MemInfo_t stHelperMemInfo;
} MI_IVE_LkOPFPyrCtrl_t;

typedef enum
{
    E_MI_IVE_FAST_MODE_FAST16,
    E_MI_IVE_FAST_MODE_FAST12,
    E_MI_IVE_FAST_MODE_FAST8,
    E_MI_IVE_FAST_MODE_MAX,
} MI_IVE_FASTMode_e;

typedef enum
{
    E_MI_IVE_FAST_OUT_MODE_CORNER_U32,
    E_MI_IVE_FAST_OUT_MODE_CORNER_U64,
    E_MI_IVE_FAST_OUT_MODE_CORNER_U32_AND_SCORE,
    E_MI_IVE_FAST_OUT_MODE_CORNER_U64_AND_SCORE,
    E_MI_IVE_FAST_OUT_MODE_COMBINE_U64,
    E_MI_IVE_FAST_OUT_MODE_MAX,
} MI_IVE_FASTOutMode_e;

typedef struct MI_IVE_FASTCtrl_s
{
    MI_IVE_FASTMode_e eMode;
    MI_IVE_FASTOutMode_e eOutMode;
    MI_U8 u8FastThr;
    MI_U8 bUseNonMaxSuppress;
    MI_U8 bSortCornerData;
    MI_U16 u16MaxSortCornerNum;
    MI_U32 u32OutputCornerNum;
} MI_IVE_FASTCtrl_t;

#endif
