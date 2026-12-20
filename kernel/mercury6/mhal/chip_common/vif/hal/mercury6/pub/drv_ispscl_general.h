#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_DRV_ISPSCL_GENERAL_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_DRV_ISPSCL_GENERAL_H_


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

#endif
