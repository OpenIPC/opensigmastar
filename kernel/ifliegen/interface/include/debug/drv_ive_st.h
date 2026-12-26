#ifndef _DRV_IVE_ST_H_
#define _DRV_IVE_ST_H_


#include "drv_types.h"

typedef enum
{
    E_DRV_IVE_IOC_OP_TYPE_FILTER = 0,
    E_DRV_IVE_IOC_OP_TYPE_CSC = 1,
    E_DRV_IVE_IOC_OP_TYPE_FILTER_AND_CSC = 2,
    E_DRV_IVE_IOC_OP_TYPE_SOBEL = 3,
    E_DRV_IVE_IOC_OP_TYPE_MAG_AND_ANG = 4,
    E_DRV_IVE_IOC_OP_TYPE_ORD_STA_FILTER = 5,
    E_DRV_IVE_IOC_OP_TYPE_BERNSEN = 6,
    E_DRV_IVE_IOC_OP_TYPE_DILATE = 7,
    E_DRV_IVE_IOC_OP_TYPE_ERODE = 8,
    E_DRV_IVE_IOC_OP_TYPE_THRESH = 9,
    E_DRV_IVE_IOC_OP_TYPE_THRESH_S16 = 10,
    E_DRV_IVE_IOC_OP_TYPE_THRESH_U16 = 11,
    E_DRV_IVE_IOC_OP_TYPE_AND = 12,
    E_DRV_IVE_IOC_OP_TYPE_OR = 13,
    E_DRV_IVE_IOC_OP_TYPE_XOR = 14,
    E_DRV_IVE_IOC_OP_TYPE_ADD = 15,
    E_DRV_IVE_IOC_OP_TYPE_SUB = 16,
    E_DRV_IVE_IOC_OP_TYPE_16BIT_TO_8BIT = 17,
    E_DRV_IVE_IOC_OP_TYPE_MAP = 18,
    E_DRV_IVE_IOC_OP_TYPE_HISTOGRAM = 19,
    E_DRV_IVE_IOC_OP_TYPE_INTEGRAL = 20,
    E_DRV_IVE_IOC_OP_TYPE_SAD = 21,
    E_DRV_IVE_IOC_OP_TYPE_NCC = 22,
    E_DRV_IVE_IOC_OP_TYPE_LBP = 24,
    E_DRV_IVE_IOC_OP_TYPE_BAT = 25,
    E_DRV_IVE_IOC_OP_TYPE_ADP_THRESH = 26,
    E_DRV_IVE_IOC_OP_TYPE_MATRIX_TRANSFORM = 31,
    E_DRV_IVE_IOC_OP_TYPE_IMAGE_DOT = 32,
    E_DRV_IVE_IOC_OP_TYPE_ALPHA_BLENDING = 33,
    E_DRV_IVE_IOC_OP_TYPE_CCL = 34,
    E_DRV_IVE_IOC_OP_TYPE_GMM = 35,
    E_DRV_IVE_IOC_OP_TYPE_RESIZE = 36,
    E_DRV_IVE_IOC_OP_TYPE_MAU = 39,
    E_DRV_IVE_IOC_OP_TYPE_OPF = 40,
    E_DRV_IVE_IOC_OP_TYPE_FAST = 41,
    E_DRV_IVE_IOC_OP_TYPE_DMA = 42,
    E_DRV_IVE_IOC_OP_TYPE_BGBLUR = 255,
} DRV_IVE_IOC_OP_TYPE_e;

typedef enum
{
    E_DRV_IVE_IOC_TASK_PRIORITY_DEFAULT = 0,
    E_DRV_IVE_IOC_TASK_PRIORITY_ONE = 1,
    E_DRV_IVE_IOC_TASK_PRIORITY_MAX = 2,
} DRV_IVE_IOC_TASK_PRIORITY_e;

typedef enum
{
    E_DRV_IVE_IOC_IMAGE_FORMAT_B8C1 = 0,
    E_DRV_IVE_IOC_IMAGE_FORMAT_B8C3_PLAN = 2,
    E_DRV_IVE_IOC_IMAGE_FORMAT_B16C1 = 3,
    E_DRV_IVE_IOC_IMAGE_FORMAT_B8C3_PACK = 4,
    E_DRV_IVE_IOC_IMAGE_FORMAT_420SP = 5,
    E_DRV_IVE_IOC_IMAGE_FORMAT_422SP = 6,
    E_DRV_IVE_IOC_IMAGE_FORMAT_422YUYV = 32,
    E_DRV_IVE_IOC_IMAGE_FORMAT_B32C1 = 128,
    E_DRV_IVE_IOC_IMAGE_FORMAT_B64C1 = 129,
    E_DRV_IVE_IOC_IMAGE_FORMAT_FP16 = 130,
    E_DRV_IVE_IOC_IMAGE_FORMAT_FP32 = 131,
} DRV_IVE_IOC_IMAGE_FORMAT_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_SOBEL_BOTH = 0,
    E_DRV_IVE_IOC_MODE_SOBEL_HORIZONTAL = 1,
    E_DRV_IVE_IOC_MODE_SOBEL_VERTICAL = 2,
} DRV_IVE_IOC_MODE_SOBEL_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_MAG_AND_ANG_ONLY_MAG = 0,
    E_DRV_IVE_IOC_MODE_MAG_AND_ANG_BOTH = 1,
} DRV_IVE_IOC_MODE_MAG_AND_ANG_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_ORD_STAT_FILTER_MEDIAN = 0,
    E_DRV_IVE_IOC_MODE_ORD_STAT_FILTER_MAX = 1,
    E_DRV_IVE_IOC_MODE_ORD_STAT_FILTER_MIN = 2,
} DRV_IVE_IOC_MODE_ORD_STAT_FILTER_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_BERNSEN_NORMAL_3_X3 = 0,
    E_DRV_IVE_IOC_MODE_BERNSEN_NORMAL_5_X5 = 1,
    E_DRV_IVE_IOC_MODE_BERNSEN_THRESH_3_X3 = 2,
    E_DRV_IVE_IOC_MODE_BERNSEN_THRESH_5_X5 = 3,
} DRV_IVE_IOC_MODE_BERNSEN_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_THRESH_BINARY = 0,
    E_DRV_IVE_IOC_MODE_THRESH_TRUNC = 1,
    E_DRV_IVE_IOC_MODE_THRESH_TO_MINVAL = 2,
    E_DRV_IVE_IOC_MODE_THRESH_MIN_MID_MAX = 3,
    E_DRV_IVE_IOC_MODE_THRESH_ORI_MID_MAX = 4,
    E_DRV_IVE_IOC_MODE_THRESH_MIN_MID_ORI = 5,
    E_DRV_IVE_IOC_MODE_THRESH_MIN_ORI_MAX = 6,
    E_DRV_IVE_IOC_MODE_THRESH_ORI_MID_ORI = 7,
} DRV_IVE_IOC_MODE_THRESH_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_THRESH_S16_TO_S8_MIN_MID_MAX = 0,
    E_DRV_IVE_IOC_MODE_THRESH_S16_TO_S8_MIN_ORI_MAX = 1,
    E_DRV_IVE_IOC_MODE_THRESH_S16_TO_U8_MIN_MID_MAX = 2,
    E_DRV_IVE_IOC_MODE_THRESH_S16_TO_U8_MIN_ORI_MAX = 3,
} DRV_IVE_IOC_MODE_THRESH_S16_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_THRESH_U16_TO_U8_MIN_MID_MAX = 0,
    E_DRV_IVE_IOC_MODE_THRESH_U16_TO_U8_MIN_ORI_MAX = 1,
} DRV_IVE_IOC_MODE_THRESH_U16_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_ADD_ROUNDING = 0,
    E_DRV_IVE_IOC_MODE_ADD_CLIPPING = 1,
} DRV_IVE_IOC_MODE_ADD_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_SUB_ABS = 0,
    E_DRV_IVE_IOC_MODE_SUB_SHIFT = 1,
} DRV_IVE_IOC_MODE_SUB_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_S16_TO_S8 = 0,
    E_DRV_IVE_IOC_MODE_S16_TO_U8_ABS = 1,
    E_DRV_IVE_IOC_MODE_S16_TO_U8_BIAS = 2,
    E_DRV_IVE_IOC_MODE_U16_TO_U8 = 3,
} DRV_IVE_IOC_MODE_16_TO_8_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_INTEGRAL_BOTH = 0,
    E_DRV_IVE_IOC_MODE_INTEGRAL_SUM = 1,
    E_DRV_IVE_IOC_MODE_INTEGRAL_SQUARE_SUM = 2,
} DRV_IVE_IOC_MODE_INTEGRAL_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_SAD_BLOCK_4_X4 = 0,
    E_DRV_IVE_IOC_MODE_SAD_BLOCK_8_X8 = 1,
    E_DRV_IVE_IOC_MODE_SAD_BLOCK_16_X16 = 2,
} DRV_IVE_IOC_MODE_SAD_BLOCK_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_SAD_OUT_CTRL_16_BIT_BOTH = 0,
    E_DRV_IVE_IOC_MODE_SAD_OUT_CTRL_8_BIT_BOTH = 1,
    E_DRV_IVE_IOC_MODE_SAD_OUT_CTRL_16_BIT_SAD = 2,
    E_DRV_IVE_IOC_MODE_SAD_OUT_CTRL_8_BIT_SAD = 3,
    E_DRV_IVE_IOC_MODE_SAD_OUT_CTRL_THRESH = 4,
} DRV_IVE_IOC_MODE_SAD_OUT_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_LBP_COMP_NORMAL = 0,
    E_DRV_IVE_IOC_MODE_LBP_COMP_ABS = 1,
    E_DRV_IVE_IOC_MODE_LBP_COMP_ABS_MUL = 2,
} DRV_IVE_IOC_MODE_LBP_e;

typedef enum
{
    E_DRV_IVE_IOC_CHANNEL_MODE_LBP_C1 = 0,
    E_DRV_IVE_IOC_CHANNEL_MODE_LBP_C2 = 1,
} DRV_IVE_IOC_CHANNEL_MODE_LBP_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_MATRIX_TRANSFORM_C1 = 0,
    E_DRV_IVE_IOC_MODE_MATRIX_TRANSFORM_C2 = 1,
    E_DRV_IVE_IOC_MODE_MATRIX_TRANSFORM_C3 = 2,
} DRV_IVE_IOC_CHANNEL_MODE_MATRIX_TRANSFORM_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_MATRIX_TRANSFORM_ROUNDING = 0,
    E_DRV_IVE_IOC_MODE_MATRIX_TRANSFORM_CLIPPING = 1,
} DRV_IVE_IOC_CONTROL_MODE_MATRIX_TRANSFORM_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_IMAGE_DOT_ROUNDING = 0,
    E_DRV_IVE_IOC_MODE_IMAGE_DOT_CLIPPING = 1,
} DRV_IVE_IOC_MODE_IMAGE_DOT_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_CCL_C4 = 0,
    E_DRV_IVE_IOC_MODE_CCL_C8 = 1,
} DRV_IVE_IOC_MODE_CCL_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_GMM_ONE_FRAME = 0,
    E_DRV_IVE_IOC_MODE_GMM_TWO_FRAME = 1,
    E_DRV_IVE_IOC_MODE_GMM_THREE_FRAME = 2,
    E_DRV_IVE_IOC_MODE_GMM_FOUR_FRAME = 3,
} DRV_IVE_IOC_MODE_GMM_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_RESIZE_BILINEAR = 0,
    E_DRV_IVE_IOC_MODE_RESIZE_AREA = 1,
} DRV_IVE_IOC_MODE_RESIZE_e;

typedef enum
{
    E_DRV_IVE_IOC_MODE_BGBLUR_BLUR = 0,
    E_DRV_IVE_IOC_MODE_BGBLUR_REPLACE = 1,
    E_DRV_IVE_IOC_MODE_BGBLUR_MOSAIC = 2,
    E_DRV_IVE_IOC_MODE_BGBLUR_BLUR_AND_MOSAIC = 3,
} DRV_IVE_IOC_MODE_BGBLUR_e;

typedef enum
{
    E_DRV_IVE_IOC_LUT_DISABLE = 0,
    E_DRV_IVE_IOC_LUT_ENABLE = 1,
} DRV_IVE_IOC_LUT_EN_BGBLUR_e;

typedef enum
{
    E_DRV_IVE_IOC_MAU_MATRIX_MULTIIPLY = 0,
    E_DRV_IVE_IOC_MAU_COS_SIMI = 1,
    E_DRV_IVE_IOC_MAU_EUCLID_DIST = 2,
} DRV_IVE_IOC_MAU_MODE_e;

typedef enum
{
    E_DRV_IVE_IOC_MAU_OUT_RESULT_ONLY = 0,
    E_DRV_IVE_IOC_MAU_OUT_SORT_AND_IDX = 1,
    E_DRV_IVE_IOC_MAU_OUT_ALL = 2,
} DRV_IVE_IOC_MAU_OUT_MODE_e;

typedef enum
{
    E_DRV_IVE_IOC_OPF_OUT_CORNER_ONLY = 0,
    E_DRV_IVE_IOC_OPF_OUT_CORNER_AND_STATUS = 1,
    E_DRV_IVE_IOC_OPF_OUT_ALL = 2,
} DRV_IVE_IOC_OPF_OUT_MODE_e;

typedef enum
{
    E_DRV_IVE_IOC_FAST_FAS_T16_BASE = 0,
    E_DRV_IVE_IOC_FAST_FAS_T16_WITH_SUPRRESS = 1,
    E_DRV_IVE_IOC_FAST_FAS_T16_WITH_SORT = 2,
    E_DRV_IVE_IOC_FAST_FAS_T16_WITH_SUPRRESS_AND_SORT = 3,
    E_DRV_IVE_IOC_FAST_FAS_T12_BASE = 4,
    E_DRV_IVE_IOC_FAST_FAS_T12_WITH_SUPRRESS = 5,
    E_DRV_IVE_IOC_FAST_FAS_T12_WITH_SORT = 6,
    E_DRV_IVE_IOC_FAST_FAS_T12_WITH_SUPRRESS_AND_SORT = 7,
    E_DRV_IVE_IOC_FAST_FAS_T8_BASE = 8,
    E_DRV_IVE_IOC_FAST_FAS_T8_WITH_SUPRRESS = 9,
    E_DRV_IVE_IOC_FAST_FAS_T8_WITH_SORT = 10,
    E_DRV_IVE_IOC_FAST_FAS_T8_WITH_SUPRRESS_AND_SORT = 11,
} DRV_IVE_IOC_FAST_MODE_e;

typedef enum
{
    E_DRV_IVE_IOC_FAST_OUT_CORNER_U32 = 0,
    E_DRV_IVE_IOC_FAST_OUT_CORNER_U64 = 1,
    E_DRV_IVE_IOC_FAST_OUT_CORNER_U32_AND_SCORE = 2,
    E_DRV_IVE_IOC_FAST_OUT_CORNER_U64_AND_SCORE = 3,
    E_DRV_IVE_IOC_FAST_OUT_COMBINE = 4,
} DRV_IVE_IOC_FAST_OUT_MODE_e;

typedef enum
{
    E_DRV_IVE_IOC_DMA_PADDING_NONE = 0,
    E_DRV_IVE_IOC_DMA_PADDING_MIRRO_R1 = 1,
    E_DRV_IVE_IOC_DMA_PADDING_REPLICAT_E1 = 2,
    E_DRV_IVE_IOC_DMA_PADDING_MIRRO_R2 = 3,
    E_DRV_IVE_IOC_DMA_PADDING_REPLICAT_E2 = 4,
} DRV_IVE_IOC_DMA_PADDING_MODE_e;

typedef struct
{
    DRV_IVE_IOC_IMAGE_FORMAT_e format;
    u16 width;
    u16 height;
    u64 address[3];
    u16 stride[3];
} DRV_IVE_IOC_IMAGE;

typedef struct
{
    u8 mask[25];
    u8 shift;
} DRV_IVE_IOC_COEFF_FILTER;

typedef struct
{
    u8 clamp_low;
    u8 clamp_high;
} DRV_IVE_IOC_COEFF_CSC_CLAMP;

typedef struct
{
    u16 coeff[9];
    u16 offset[3];
    DRV_IVE_IOC_COEFF_CSC_CLAMP clamp[3];
} DRV_IVE_IOC_COEFF_CSC;

typedef struct
{
    DRV_IVE_IOC_COEFF_FILTER filter;
    DRV_IVE_IOC_COEFF_CSC csc;
} DRV_IVE_IOC_COEFF_FILTER_CSC;

typedef struct
{
    DRV_IVE_IOC_MODE_SOBEL_e mode;
    u8 mask[25];
} DRV_IVE_IOC_COEFF_SOBEL;

typedef struct
{
    DRV_IVE_IOC_MODE_MAG_AND_ANG_e mode;
    u8 mask[25];
    u16 thresh;
} DRV_IVE_IOC_COEFF_MAG_AND_ANG;

typedef struct
{
    DRV_IVE_IOC_MODE_ORD_STAT_FILTER_e mode;
} DRV_IVE_IOC_COEFF_ORD_STAT_FILTER;

typedef struct
{
    DRV_IVE_IOC_MODE_BERNSEN_e mode;
    u16 thresh;
} DRV_IVE_IOC_COEFF_BERNSEN;

typedef struct
{
    u8 mask[25];
} DRV_IVE_IOC_COEFF_DILATE;

typedef struct
{
    u8 mask[25];
} DRV_IVE_IOC_COEFF_ERODE;

typedef struct
{
    DRV_IVE_IOC_MODE_THRESH_e mode;
    u16 low;
    u16 high;
    u8 min;
    u8 mid;
    u8 max;
} DRV_IVE_IOC_COEFF_THRESH;

typedef struct
{
    DRV_IVE_IOC_MODE_THRESH_S16_e mode;
    u16 low;
    u16 high;
    u8 min;
    u8 mid;
    u8 max;
} DRV_IVE_IOC_COEFF_THRESH_S16;

typedef struct
{
    DRV_IVE_IOC_MODE_THRESH_U16_e mode;
    u16 low;
    u16 high;
    u8 min;
    u8 mid;
    u8 max;
} DRV_IVE_IOC_COEFF_THRESH_U16;

typedef struct
{
    DRV_IVE_IOC_MODE_ADD_e mode;
    u16 weight_x;
    u16 weight_y;
} DRV_IVE_IOC_COEFF_ADD;

typedef struct
{
    DRV_IVE_IOC_MODE_SUB_e mode;
} DRV_IVE_IOC_COEFF_SUB;

typedef struct
{
    DRV_IVE_IOC_MODE_16_TO_8_e mode;
    u16 denominator;
    u8 numerator;
    s8 bias;
} DRV_IVE_IOC_COEFF_16TO8;

typedef struct
{
    u64 map;
} DRV_IVE_IOC_COEFF_MAP;

typedef struct
{
    DRV_IVE_IOC_MODE_INTEGRAL_e mode;
} DRV_IVE_IOC_COEFF_INTEGRAL;

typedef struct
{
    DRV_IVE_IOC_MODE_SAD_BLOCK_e block_mode;
    DRV_IVE_IOC_MODE_SAD_OUT_e out_mode;
    u16 thresh;
    u8 min;
    u8 max;
} DRV_IVE_IOC_COEFF_SAD;

typedef struct
{
    DRV_IVE_IOC_MODE_LBP_e mode;
    DRV_IVE_IOC_CHANNEL_MODE_LBP_e chlmode;
    u16 thresh;
} DRV_IVE_IOC_COEFF_LBP;

typedef struct
{
    u16 h_times;
    u16 v_times;
} DRV_IVE_IOC_COEFF_BAT;

typedef struct
{
    u8 u8RateThr;
    u8 u8HalfMaskx;
    u8 u8HalfMasky;
    s8 s8Offset;
    u8 u8ValueThr;
} DRV_IVE_IOC_COEFF_ADP_THRESH;

typedef struct
{
    DRV_IVE_IOC_CHANNEL_MODE_MATRIX_TRANSFORM_e chl_mode;
    DRV_IVE_IOC_CONTROL_MODE_MATRIX_TRANSFORM_e ctrl_mode;
    s32 s32MatrixArray[9];
} DRV_IVE_IOC_COEFF_MATRIX_TRANSFORM;

typedef struct
{
    DRV_IVE_IOC_MODE_IMAGE_DOT_e mode;
} DRV_IVE_IOC_COEFF_IMAGE_DOT;

typedef struct
{
    DRV_IVE_IOC_MODE_CCL_e eCclMode;
    u16 u16InitAreaThr;
    u16 u16Step;
} DRV_IVE_IOC_COEFF_CCL;

typedef struct
{
    DRV_IVE_IOC_MODE_GMM_e eFrameMode;
    u8 bRestartLearning;
    u8 u8ModelNum;
    u16 u16LearnRate;
    u16 u16BgRatio;
    u64 u64MaxVariance;
    u64 u64MinVariance;
    u64 u64VarianceThr;
    u64 u64ModelAddr;
    DRV_IVE_IOC_IMAGE stSrc[4];
    DRV_IVE_IOC_IMAGE stDstFg[4];
    DRV_IVE_IOC_IMAGE stDstBg[4];
} DRV_IVE_IOC_COEFF_GMM;

typedef struct
{
    DRV_IVE_IOC_IMAGE_FORMAT_e eResizeFmt;
    DRV_IVE_IOC_MODE_RESIZE_e eResizeMode;
} DRV_IVE_IOC_COEFF_RESIZE;

typedef struct
{
    DRV_IVE_IOC_MODE_BGBLUR_e eBgBlurMode;
    u8 u8MaskThr;
    u8 u8AlphaBlendingVal;
    DRV_IVE_IOC_IMAGE stSrcYMask;
    DRV_IVE_IOC_IMAGE stSrcUvMask;
    DRV_IVE_IOC_IMAGE stSrcRepBg;
    DRV_IVE_IOC_IMAGE stSrcOri;
    union
    {
        struct
        {
            DRV_IVE_IOC_IMAGE stMarkFillImg;
            DRV_IVE_IOC_IMAGE stSmallImg;
            DRV_IVE_IOC_IMAGE stBlurImg;
            DRV_IVE_IOC_IMAGE stAlphaBlendingImg;
        };
        struct
        {
            u8 u8SaturationLv;
            u8 u8MosaicSize;
            u16 u16DownWidth;
            u16 u16DownHeight;
            u16 u16FgFillSize;
            u8 u8LutKey[15];
            u8 u8LutVal[16];
            DRV_IVE_IOC_LUT_EN_BGBLUR_e eLutEn;
            DRV_IVE_IOC_IMAGE stMidImg;
        };
    };
} DRV_IVE_IOC_COEFF_BGBLUR;

typedef struct
{
    DRV_IVE_IOC_MAU_MODE_e eMode;
    DRV_IVE_IOC_MAU_OUT_MODE_e eOutMode;
    u8 bInFp32ToFp16;
    DRV_IVE_IOC_IMAGE stInIdxMat[2];
    DRV_IVE_IOC_IMAGE stInMat[2];
} DRV_IVE_IOC_COEFF_MAU;

typedef struct
{
    u16 u16CornerNum;
    u8 u8MinEigThr;
    u8 u8IterCount;
    u8 u8Epsilon;
    u8 u8PyramidLv;
    u8 bUseInitFlow;
    DRV_IVE_IOC_OPF_OUT_MODE_e eOutMode;
    DRV_IVE_IOC_IMAGE stPrePyrImg[4];
    DRV_IVE_IOC_IMAGE stCurPyrImg[4];
} DRV_IVE_IOC_COEFF_OPF;

typedef struct
{
    DRV_IVE_IOC_FAST_MODE_e eMode;
    DRV_IVE_IOC_FAST_OUT_MODE_e eOutMode;
    u16 u16MaxSortCornerNum;
    u8 u8FastThr;
} DRV_IVE_IOC_COEFF_FAST;

typedef struct
{
    DRV_IVE_IOC_DMA_PADDING_MODE_e ePaddingMode;
    u8 u8WidthIntval;
    u8 u8CopyLen;
    u8 u8AlignVal;
    u8 bCopyFromTail;
} DRV_IVE_IOC_COEFF_DMA;

typedef struct
{
    void *pvFileData;
    DRV_IVE_IOC_OP_TYPE_e op_type;
    DRV_IVE_IOC_TASK_PRIORITY_e eTaskPriority;
    DRV_IVE_IOC_IMAGE input;
    DRV_IVE_IOC_IMAGE output;
    union
    {
        DRV_IVE_IOC_COEFF_FILTER coeff_filter;
        DRV_IVE_IOC_COEFF_CSC coeff_csc;
        DRV_IVE_IOC_COEFF_FILTER_CSC coeff_filter_csc;
        DRV_IVE_IOC_COEFF_SOBEL coeff_sobel;
        DRV_IVE_IOC_COEFF_MAG_AND_ANG coeff_mag_and_ang;
        DRV_IVE_IOC_COEFF_ORD_STAT_FILTER coeff_ord_stat_filter;
        DRV_IVE_IOC_COEFF_BERNSEN coeff_bernsen;
        DRV_IVE_IOC_COEFF_DILATE coeff_dilate;
        DRV_IVE_IOC_COEFF_ERODE coeff_erode;
        DRV_IVE_IOC_COEFF_THRESH coeff_thresh;
        DRV_IVE_IOC_COEFF_THRESH_S16 coeff_thresh_s16;
        DRV_IVE_IOC_COEFF_THRESH_U16 coeff_thresh_u16;
        DRV_IVE_IOC_COEFF_ADD coeff_add;
        DRV_IVE_IOC_COEFF_SUB coeff_sub;
        DRV_IVE_IOC_COEFF_16TO8 coeff_16to8;
        DRV_IVE_IOC_COEFF_MAP coeff_map;
        DRV_IVE_IOC_COEFF_INTEGRAL coeff_integral;
        DRV_IVE_IOC_COEFF_SAD coeff_sad;
        u64 coeff_ncc;
        DRV_IVE_IOC_COEFF_LBP coeff_lbp;
        DRV_IVE_IOC_COEFF_BAT coeff_bat;
        DRV_IVE_IOC_COEFF_ADP_THRESH coeff_adp_thresh;
        DRV_IVE_IOC_COEFF_MATRIX_TRANSFORM coeff_matrix_transform;
        DRV_IVE_IOC_COEFF_IMAGE_DOT coeff_image_dot;
        DRV_IVE_IOC_COEFF_CCL coeff_ccl;
        DRV_IVE_IOC_COEFF_GMM coeff_gmm;
        DRV_IVE_IOC_COEFF_RESIZE coeff_resize;
        DRV_IVE_IOC_COEFF_BGBLUR coeff_bgblur;
        DRV_IVE_IOC_COEFF_MAU coeff_mau;
        DRV_IVE_IOC_COEFF_OPF coeff_opf;
        DRV_IVE_IOC_COEFF_FAST coeff_fast;
        DRV_IVE_IOC_COEFF_DMA coeff_dma;
    };
} DRV_IVE_IOC_CONFIG;

#endif
