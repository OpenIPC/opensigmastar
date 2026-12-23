#ifndef _MHAL_CHIP_COMMON_ISPSCL_COMMON_DRV_ISPSCL_GENERAL_H_
#define _MHAL_CHIP_COMMON_ISPSCL_COMMON_DRV_ISPSCL_GENERAL_H_

#include "cam_os_wrapper.h"

typedef enum
{
    ISPSCL_DMA_PIPE0 = 0,
    ISPSCL_DMA_PIPE1 = 1,
    ISPSCL_DMA_PIPE2 = 2,
    ISPSCL_DMA_PIPE3 = 3,
    ISPSCL_DMA_MAX = 4,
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

typedef struct
{
    u64 u64IspSclIntResultWQ;
    u64 u64IspSclIntResultWQ1;
} ISPSCL_Int_Result_t;

#endif
