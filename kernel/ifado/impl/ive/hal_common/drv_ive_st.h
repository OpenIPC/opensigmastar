#ifndef _DRV_IVE_ST_H_
#define _DRV_IVE_ST_H_

#include "cam_os_wrapper.h"

typedef enum
{
    IVE_IOC_ERROR_NONE = 0,
    IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT = 4096,
    IVE_IOC_ERROR_IMG_TOO_SMALL = 4097,
    IVE_IOC_ERROR_PROC_CONFIG = 4098,
    IVE_IOC_ERROR_BUSY = 4099,
    IVE_IOC_ERROR_MEMROY_FAILURE = 4100,
    IVE_IOC_ERROR_CLK = 4101,
    IVE_IOC_ERROR_WRONG_SIZE = 4102,
} IVE_IOC_ERROR;

typedef enum
{
    IVE_IOC_OP_TYPE_FILTER = 0,
    IVE_IOC_OP_TYPE_CSC = 1,
    IVE_IOC_OP_TYPE_FILTER_AND_CSC = 2,
    IVE_IOC_OP_TYPE_SOBEL = 3,
    IVE_IOC_OP_TYPE_MAG_AND_ANG = 4,
    IVE_IOC_OP_TYPE_ORD_STA_FILTER = 5,
    IVE_IOC_OP_TYPE_BERNSEN = 6,
    IVE_IOC_OP_TYPE_DILATE = 7,
    IVE_IOC_OP_TYPE_ERODE = 8,
    IVE_IOC_OP_TYPE_THRESH = 9,
    IVE_IOC_OP_TYPE_THRESH_S16 = 10,
    IVE_IOC_OP_TYPE_THRESH_U16 = 11,
    IVE_IOC_OP_TYPE_AND = 12,
    IVE_IOC_OP_TYPE_OR = 13,
    IVE_IOC_OP_TYPE_XOR = 14,
    IVE_IOC_OP_TYPE_ADD = 15,
    IVE_IOC_OP_TYPE_SUB = 16,
    IVE_IOC_OP_TYPE_16BIT_TO_8BIT = 17,
    IVE_IOC_OP_TYPE_MAP = 18,
    IVE_IOC_OP_TYPE_HISTOGRAM = 19,
    IVE_IOC_OP_TYPE_INTEGRAL = 20,
    IVE_IOC_OP_TYPE_SAD = 21,
    IVE_IOC_OP_TYPE_NCC = 22,
    IVE_IOC_OP_TYPE_LBP = 24,
    IVE_IOC_OP_TYPE_BAT = 25,
    IVE_IOC_OP_TYPE_ADP_THRESH = 26,
    IVE_IOC_OP_TYPE_MATRIX_TRANSFORM = 31,
    IVE_IOC_OP_TYPE_IMAGE_DOT = 32,
    IVE_IOC_OP_TYPE_ALPHA_BLENDING = 33,
    IVE_IOC_OP_TYPE_CCL = 34,
    IVE_IOC_OP_TYPE_GMM = 35,
    IVE_IOC_OP_TYPE_RESIZE = 36,
    IVE_IOC_OP_TYPE_BGBLUR = 255,
} IVE_IOC_OP_TYPE;

typedef enum
{
    IVE_IOC_TASK_PRIORITY_DEFAULT = 0,
    IVE_IOC_TASK_PRIORITY_ONE = 1,
    IVE_IOC_TASK_PRIORITY_MAX = 2,
} IVE_IOC_TASK_PRIORITY_E;

typedef enum
{
    IVE_IOC_IMAGE_FORMAT_B8C1 = 0,
    IVE_IOC_IMAGE_FORMAT_B8C3_PLAN = 2,
    IVE_IOC_IMAGE_FORMAT_B16C1 = 3,
    IVE_IOC_IMAGE_FORMAT_B8C3_PACK = 4,
    IVE_IOC_IMAGE_FORMAT_420SP = 5,
    IVE_IOC_IMAGE_FORMAT_422SP = 6,
    IVE_IOC_IMAGE_FORMAT_422YUYV = 32,
    IVE_IOC_IMAGE_FORMAT_B32C1 = 128,
    IVE_IOC_IMAGE_FORMAT_B64C1 = 129,
} IVE_IOC_IMAGE_FORMAT;

typedef enum
{
    IVE_IOC_MODE_SOBEL_BOTH = 0,
    IVE_IOC_MODE_SOBEL_HORIZONTAL = 1,
    IVE_IOC_MODE_SOBEL_VERTICAL = 2,
} IVE_IOC_MODE_SOBEL;

typedef enum
{
    IVE_IOC_MODE_MAG_AND_ANG_ONLY_MAG = 0,
    IVE_IOC_MODE_MAG_AND_ANG_BOTH = 1,
} IVE_IOC_MODE_MAG_AND_ANG;

typedef enum
{
    IVE_IOC_MODE_ORD_STAT_FILTER_MEDIAN = 0,
    IVE_IOC_MODE_ORD_STAT_FILTER_MAX = 1,
    IVE_IOC_MODE_ORD_STAT_FILTER_MIN = 2,
} IVE_IOC_MODE_ORD_STAT_FILTER;

typedef enum
{
    IVE_IOC_MODE_BERNSEN_NORMAL_3X3 = 0,
    IVE_IOC_MODE_BERNSEN_NORMAL_5X5 = 1,
    IVE_IOC_MODE_BERNSEN_THRESH_3X3 = 2,
    IVE_IOC_MODE_BERNSEN_THRESH_5X5 = 3,
} IVE_IOC_MODE_BERNSEN;

typedef enum
{
    IVE_IOC_MODE_THRESH_BINARY = 0,
    IVE_IOC_MODE_THRESH_TRUNC = 1,
    IVE_IOC_MODE_THRESH_TO_MINVAL = 2,
    IVE_IOC_MODE_THRESH_MIN_MID_MAX = 3,
    IVE_IOC_MODE_THRESH_ORI_MID_MAX = 4,
    IVE_IOC_MODE_THRESH_MIN_MID_ORI = 5,
    IVE_IOC_MODE_THRESH_MIN_ORI_MAX = 6,
    IVE_IOC_MODE_THRESH_ORI_MID_ORI = 7,
} IVE_IOC_MODE_THRESH;

typedef enum
{
    IVE_IOC_MODE_THRESH_S16_TO_S8_MIN_MID_MAX = 0,
    IVE_IOC_MODE_THRESH_S16_TO_S8_MIN_ORI_MAX = 1,
    IVE_IOC_MODE_THRESH_S16_TO_U8_MIN_MID_MAX = 2,
    IVE_IOC_MODE_THRESH_S16_TO_U8_MIN_ORI_MAX = 3,
} IVE_IOC_MODE_THRESH_S16;

typedef enum
{
    IVE_IOC_MODE_THRESH_U16_TO_U8_MIN_MID_MAX = 0,
    IVE_IOC_MODE_THRESH_U16_TO_U8_MIN_ORI_MAX = 1,
} IVE_IOC_MODE_THRESH_U16;

typedef enum
{
    IVE_IOC_MODE_ADD_ROUNDING = 0,
    IVE_IOC_MODE_ADD_CLIPPING = 1,
} IVE_IOC_MODE_ADD;

typedef enum
{
    IVE_IOC_MODE_SUB_ABS = 0,
    IVE_IOC_MODE_SUB_SHIFT = 1,
} IVE_IOC_MODE_SUB;

typedef enum
{
    IVE_IOC_MODE_S16_TO_S8 = 0,
    IVE_IOC_MODE_S16_TO_U8_ABS = 1,
    IVE_IOC_MODE_S16_TO_U8_BIAS = 2,
    IVE_IOC_MODE_U16_TO_U8 = 3,
} IVE_IOC_MODE_16_TO_8;

typedef enum
{
    IVE_IOC_MODE_INTEGRAL_BOTH = 0,
    IVE_IOC_MODE_INTEGRAL_SUM = 1,
    IVE_IOC_MODE_INTEGRAL_SQUARE_SUM = 2,
} IVE_IOC_MODE_INTEGRAL;

typedef enum
{
    IVE_IOC_MODE_SAD_BLOCK_4X4 = 0,
    IVE_IOC_MODE_SAD_BLOCK_8X8 = 1,
    IVE_IOC_MODE_SAD_BLOCK_16X16 = 2,
} IVE_IOC_MODE_SAD_BLOCK;

typedef enum
{
    IVE_IOC_MODE_SAD_OUT_CTRL_16BIT_BOTH = 0,
    IVE_IOC_MODE_SAD_OUT_CTRL_8BIT_BOTH = 1,
    IVE_IOC_MODE_SAD_OUT_CTRL_16BIT_SAD = 2,
    IVE_IOC_MODE_SAD_OUT_CTRL_8BIT_SAD = 3,
    IVE_IOC_MODE_SAD_OUT_CTRL_THRESH = 4,
} IVE_IOC_MODE_SAD_OUT;

typedef enum
{
    IVE_IOC_MODE_LBP_COMP_NORMAL = 0,
    IVE_IOC_MODE_LBP_COMP_ABS = 1,
    IVE_IOC_MODE_LBP_COMP_ABS_MUL = 2,
} IVE_IOC_MODE_LBP;

typedef enum
{
    IVE_IOC_CHANNEL_MODE_LBP_C1 = 0,
    IVE_IOC_CHANNEL_MODE_LBP_C2 = 1,
} IVE_IOC_CHANNEL_MODE_LBP;

typedef enum
{
    IVE_IOC_MODE_MATRIX_TRANSFORM_C1 = 0,
    IVE_IOC_MODE_MATRIX_TRANSFORM_C2 = 1,
    IVE_IOC_MODE_MATRIX_TRANSFORM_C3 = 2,
} IVE_IOC_CHANNEL_MODE_MATRIX_TRANSFORM;

typedef enum
{
    IVE_IOC_MODE_MATRIX_TRANSFORM_ROUNDING = 0,
    IVE_IOC_MODE_MATRIX_TRANSFORM_CLIPPING = 1,
} IVE_IOC_CONTROL_MODE_MATRIX_TRANSFORM;

typedef enum
{
    IVE_IOC_MODE_IMAGE_DOT_ROUNDING = 0,
    IVE_IOC_MODE_IMAGE_DOT_CLIPPING = 1,
} IVE_IOC_MODE_IMAGE_DOT;

typedef enum
{
    IVE_IOC_MODE_CCL_C4 = 0,
    IVE_IOC_MODE_CCL_C8 = 1,
} IVE_IOC_MODE_CCL;

typedef enum
{
    IVE_IOC_MODE_GMM_ONE_FRAME = 0,
    IVE_IOC_MODE_GMM_TWO_FRAME = 1,
    IVE_IOC_MODE_GMM_THREE_FRAME = 2,
    IVE_IOC_MODE_GMM_FOUR_FRAME = 3,
} IVE_IOC_MODE_GMM;

typedef enum
{
    IVE_IOC_MODE_RESIZE_BILINEAR = 0,
    IVE_IOC_MODE_RESIZE_AREA = 1,
} IVE_IOC_MODE_RESIZE;

typedef enum
{
    IVE_IOC_MODE_BGBLUR_BLUR = 0,
    IVE_IOC_MODE_BGBLUR_REPLACE = 1,
    IVE_IOC_MODE_BGBLUR_MOSAIC = 2,
    IVE_IOC_MODE_BGBLUR_BLUR_AND_MOSAIC = 3,
} IVE_IOC_MODE_BGBLUR;

typedef enum
{
    IVE_IOC_LUT_DISABLE = 0,
    IVE_IOC_LUT_ENABLE = 1,
} IVE_IOC_LUT_EN_BGBLUR;

typedef struct
{
    IVE_IOC_IMAGE_FORMAT format;
    u16 width;
    u16 height;
    u64 address[3];
    u16 stride[3];
} ive_ioc_image;

typedef struct
{
    u8 mask[25];
    u8 shift;
} ive_ioc_coeff_filter;

typedef struct
{
    u8 clamp_low;
    u8 clamp_high;
} ive_ioc_coeff_csc_clamp;

typedef struct
{
    u16 coeff[9];
    u16 offset[3];
    ive_ioc_coeff_csc_clamp clamp[3];
} ive_ioc_coeff_csc;

typedef struct
{
    ive_ioc_coeff_filter filter;
    ive_ioc_coeff_csc csc;
} ive_ioc_coeff_filter_csc;

typedef struct
{
    IVE_IOC_MODE_SOBEL mode;
    u8 mask[25];
} ive_ioc_coeff_sobel;

typedef struct
{
    IVE_IOC_MODE_MAG_AND_ANG mode;
    u8 mask[25];
    u16 thresh;
} ive_ioc_coeff_mag_and_ang;

typedef struct
{
    IVE_IOC_MODE_ORD_STAT_FILTER mode;
} ive_ioc_coeff_ord_stat_filter;

typedef struct
{
    IVE_IOC_MODE_BERNSEN mode;
    u16 thresh;
} ive_ioc_coeff_bernsen;

typedef struct
{
    u8 mask[25];
} ive_ioc_coeff_dilate;

typedef struct
{
    u8 mask[25];
} ive_ioc_coeff_erode;

typedef struct
{
    IVE_IOC_MODE_THRESH mode;
    u16 low;
    u16 high;
    u8 min;
    u8 mid;
    u8 max;
} ive_ioc_coeff_thresh;

typedef struct
{
    IVE_IOC_MODE_THRESH_S16 mode;
    u16 low;
    u16 high;
    u8 min;
    u8 mid;
    u8 max;
} ive_ioc_coeff_thresh_s16;

typedef struct
{
    IVE_IOC_MODE_THRESH_U16 mode;
    u16 low;
    u16 high;
    u8 min;
    u8 mid;
    u8 max;
} ive_ioc_coeff_thresh_u16;

typedef struct
{
    IVE_IOC_MODE_ADD mode;
    u16 weight_x;
    u16 weight_y;
} ive_ioc_coeff_add;

typedef struct
{
    IVE_IOC_MODE_SUB mode;
} ive_ioc_coeff_sub;

typedef struct
{
    IVE_IOC_MODE_16_TO_8 mode;
    u16 denominator;
    u8 numerator;
    s8 bias;
} ive_ioc_coeff_16to8;

typedef struct
{
    u64 map;
} ive_ioc_coeff_map;

typedef struct
{
    IVE_IOC_MODE_INTEGRAL mode;
} ive_ioc_coeff_integral;

typedef struct
{
    IVE_IOC_MODE_SAD_BLOCK block_mode;
    IVE_IOC_MODE_SAD_OUT out_mode;
    u16 thresh;
    u8 min;
    u8 max;
} ive_ioc_coeff_sad;

typedef struct
{
    IVE_IOC_MODE_LBP mode;
    IVE_IOC_CHANNEL_MODE_LBP chlmode;
    u16 thresh;
} ive_ioc_coeff_lbp;

typedef struct
{
    u16 h_times;
    u16 v_times;
} ive_ioc_coeff_bat;

typedef struct
{
    u8 u8RateThr;
    u8 u8HalfMaskx;
    u8 u8HalfMasky;
    s8 s8Offset;
    u8 u8ValueThr;
} ive_ioc_coeff_adp_thresh;

typedef struct
{
    IVE_IOC_CHANNEL_MODE_MATRIX_TRANSFORM chl_mode;
    IVE_IOC_CONTROL_MODE_MATRIX_TRANSFORM ctrl_mode;
    s32 s32MatrixArray[9];
} ive_ioc_coeff_matrix_transform;

typedef struct
{
    IVE_IOC_MODE_IMAGE_DOT mode;
} ive_ioc_coeff_image_dot;

typedef struct
{
    IVE_IOC_MODE_CCL eCclMode;
    u16 u16InitAreaThr;
    u16 u16Step;
} ive_ioc_coeff_ccl;

typedef struct
{
    IVE_IOC_MODE_GMM eFrameMode;
    u8 bRestartLearning;
    u8 u8ModelNum;
    u16 u16LearnRate;
    u16 u16BgRatio;
    u64 u64MaxVariance;
    u64 u64MinVariance;
    u64 u64VarianceThr;
    u64 u64ModelAddr;
    ive_ioc_image stSrc[4];
    ive_ioc_image stDstFg[4];
    ive_ioc_image stDstBg[4];
} ive_ioc_coeff_gmm;

typedef struct
{
    IVE_IOC_IMAGE_FORMAT eResizeFmt;
    IVE_IOC_MODE_RESIZE eResizeMode;
} ive_ioc_coeff_resize;

typedef struct
{
    IVE_IOC_MODE_BGBLUR eBgBlurMode;
    u8 u8MaskThr;
    u8 u8AlphaBlendingVal;
    ive_ioc_image stSrcYMask;
    ive_ioc_image stSrcUvMask;
    ive_ioc_image stSrcRepBg;
    ive_ioc_image stSrcOri;
    union
    {
        struct
        {
            ive_ioc_image stMarkFillImg;
            ive_ioc_image stSmallImg;
            ive_ioc_image stBlurImg;
            ive_ioc_image stAlphaBlendingImg;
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
            IVE_IOC_LUT_EN_BGBLUR eLutEn;
            ive_ioc_image stMidImg;
        };
    };
} ive_ioc_coeff_bgblur;

typedef struct
{
    void *pvFileData;
    IVE_IOC_OP_TYPE op_type;
    IVE_IOC_TASK_PRIORITY_E eTaskPriority;
    ive_ioc_image input;
    ive_ioc_image output;
    union
    {
        ive_ioc_coeff_filter coeff_filter;
        ive_ioc_coeff_csc coeff_csc;
        ive_ioc_coeff_filter_csc coeff_filter_csc;
        ive_ioc_coeff_sobel coeff_sobel;
        ive_ioc_coeff_mag_and_ang coeff_mag_and_ang;
        ive_ioc_coeff_ord_stat_filter coeff_ord_stat_filter;
        ive_ioc_coeff_bernsen coeff_bernsen;
        ive_ioc_coeff_dilate coeff_dilate;
        ive_ioc_coeff_erode coeff_erode;
        ive_ioc_coeff_thresh coeff_thresh;
        ive_ioc_coeff_thresh_s16 coeff_thresh_s16;
        ive_ioc_coeff_thresh_u16 coeff_thresh_u16;
        ive_ioc_coeff_add coeff_add;
        ive_ioc_coeff_sub coeff_sub;
        ive_ioc_coeff_16to8 coeff_16to8;
        ive_ioc_coeff_map coeff_map;
        ive_ioc_coeff_integral coeff_integral;
        ive_ioc_coeff_sad coeff_sad;
        u64 coeff_ncc;
        ive_ioc_coeff_lbp coeff_lbp;
        ive_ioc_coeff_bat coeff_bat;
        ive_ioc_coeff_adp_thresh coeff_adp_thresh;
        ive_ioc_coeff_matrix_transform coeff_matrix_transform;
        ive_ioc_coeff_image_dot coeff_image_dot;
        ive_ioc_coeff_ccl coeff_ccl;
        ive_ioc_coeff_gmm coeff_gmm;
        ive_ioc_coeff_resize coeff_resize;
        ive_ioc_coeff_bgblur coeff_bgblur;
    };
} ive_ioc_config;

#endif
