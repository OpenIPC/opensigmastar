#ifndef _DRV_MS_ISP_GENERAL_H_
#define _DRV_MS_ISP_GENERAL_H_

typedef void *(*THREAD_P)(void *);
typedef struct
{
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
    unsigned int degree;
    char mirror_flip;
} ISP_CROP_RANGE;

typedef enum
{
    ISP_DATA_SRC_TV = 0,
    ISP_DATA_SRC_SENSOR = 1,
    ISP_DATA_SRC_RDMA = 2,
    ISP_DATA_DST_ICP = 3,
    ISP_DATA_DST_WDMA_SIF = 4,
    ISP_DATA_DST_WDMA_ISP = 5,
    ISP_DATA_DST_WDMA_ISPDS = 6,
    ISP_DATA_DST_WDMA_ISPSWAPYC = 7,
    ISP_DATA_DST_WDMA_VDOS = 8,
} ISP_DATA_SRCDST;

typedef enum
{
    ISP_COLOR_SPACE_YUV = 0,
    ISP_COLOR_SPACE_BAYER = 1,
    ISP_COLOR_SPACE_JPG = 2,
} ISP_COLOR_SPACE;

typedef enum
{
    ISP_DATAPRECISION_8 = 0,
    ISP_DATAPRECISION_10 = 1,
    ISP_DATAPRECISION_12 = 2,
    ISP_DATAPRECISION_16 = 3,
} ISP_DATAPRECISION;

typedef enum
{
    BAYER_RG = 0,
    BAYER_GR = 1,
    BAYER_BG = 2,
    BAYER_GB = 3,
} SEN_BAYER;

typedef enum
{
    RGBIR_R0 = 0,
    RGBIR_G0 = 1,
    RGBIR_B0 = 2,
    RGBIR_G1 = 3,
    RGBIR_G2 = 4,
    RGBIR_I0 = 5,
    RGBIR_G3 = 6,
    RGBIR_I1 = 7,
} SEN_RGBIR;

typedef struct
{
    ISP_CROP_RANGE crop_range;
    ISP_DATA_SRCDST srcdst;
    ISP_DATAPRECISION data_precision;
    ISP_COLOR_SPACE colorspace;
} ISP_INOUT_CONFIG;

#endif
