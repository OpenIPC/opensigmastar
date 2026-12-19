#ifndef _CHIP_COMMON_ISPSCL_COMMON_DRV_ISPSCL_GENERAL_H_
#define _CHIP_COMMON_ISPSCL_COMMON_DRV_ISPSCL_GENERAL_H_


typedef enum
{
    ISPSCL_DMA_PIPE0 = 0,
    ISPSCL_DMA_PIPE1 = 1,
    ISPSCL_DMA_PIPE2 = 2,
    ISPSCL_DMA_PIPE3 = 3,
    ISPSCL_DMA_PIPE4 = 4,
    ISPSCL_DMA_PIPE5 = 5,
    ISPSCL_DMA_PIPE6 = 6,
    ISPSCL_DMA_PIPE7 = 7,
    ISPSCL_DMA_PIPE8 = 8,
    ISPSCL_DMA_PIPE9 = 9,
    ISPSCL_DMA_PIPE10 = 10,
    ISPSCL_DMA_PIPE11 = 11,
    ISPSCL_DMA_PIPE12 = 12,
    ISPSCL_DMA_PIPE13 = 13,
    ISPSCL_DMA_PIPE14 = 14,
    ISPSCL_DMA_PIPE15 = 15,
    ISPSCL_DMA_MAX = 16,
} IspSclDmaId_e;

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} ISPSCL_CROP_WIN_t;

typedef enum
{
    eIspSclBayerID_RG = 0,
    eIspSclBayerID_GR = 1,
    eIspSclBayerID_BG = 2,
    eIspSclBayerID_GB = 3,
} ISPSCL_BAYER_ID_e;

typedef struct
{
    int nInWidth;
    int nInHeight;
    ISPSCL_CROP_WIN_t tInCropWin;
    int nOutWidth;
    int nOutHeight;
    ISPSCL_BAYER_ID_e eBayerId;
    unsigned char bYC_Swap;
    unsigned char bUV_Swap;
} ISPSCL_CONFIG_t;

typedef enum
{
    eIspSclRealtimeMode = 0,
    eIspSclFrameMode = 1,
} IspSclRuningMode_e;

#endif
