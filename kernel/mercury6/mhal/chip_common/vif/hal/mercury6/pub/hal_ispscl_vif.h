#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_HAL_ISPSCL_VIF_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_HAL_ISPSCL_VIF_H_

#include "cam_os_wrapper.h"

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} VIF_ISPSCL_CROP_WIN_t;

typedef enum
{
    eYUV2BayerID_RG = 0,
    eYUV2BayerID_GR = 1,
    eYUV2BayerID_BG = 2,
    eYUV2BayerID_GB = 3,
} VIF_ISPSCL_BAYER_ID_e;

typedef struct
{
    int nInWidth;
    int nInHeight;
    VIF_ISPSCL_CROP_WIN_t tInCropWin;
    int nOutWidth;
    int nOutHeight;
    VIF_ISPSCL_BAYER_ID_e eBayerId;
    unsigned char bYC_Swap;
    unsigned char bUV_Swap;
} VIF_ISPSCL_CONFIG_t;

typedef enum
{
    eVIF_IspSclRealtimeMode = 0,
    eVIF_IspSclFrameMode = 1,
} VIF_ISPSCL_RuningMode_e;

int HalVifIspscl_YUV2B_Enable(u32 u32Pipe, u8 bEn);

int HalVifIspscl_YUV2B_Config(u32 u32Pipe, VIF_ISPSCL_CONFIG_t *ptVIFIspSclCfg);

int HalVifIspscl_Yuv2B_H_DN(u32 u32Pipe, u8 bEn, u8 bYc_swap);

int HalVifIspscl_Yuv2B_H_DN_Status(u32 u32Pipe);

int HalVifIspscl_YUV2B_SetRunningMode(u32 u32Pipe, VIF_ISPSCL_RuningMode_e mode);

int HalVifIspscl_YUV_RealTimePipe_Settle(u32 nInWidth, u32 nInHeight, u8 bEn);

#endif
