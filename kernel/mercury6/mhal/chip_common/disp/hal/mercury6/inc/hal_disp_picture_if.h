#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_PICTURE_IF_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_PICTURE_IF_H_

#include "../../pub/hal_disp_st.h"

typedef enum
{
    E_HAL_DISP_PICTURE_CONTRAST = 0,
    E_HAL_DISP_PICTURE_R_BRIGHTNESS = 1,
    E_HAL_DISP_PICTURE_G_BRIGHTNESS = 2,
    E_HAL_DISP_PICTURE_B_BRIGHTNESS = 3,
    E_HAL_DISP_PICTURE_SATURATION = 4,
    E_HAL_DISP_PICTURE_SHARPNESS = 5,
    E_HAL_DISP_PICTURE_SHARPNESS1 = 6,
    E_HAL_DISP_PICTURE_HUE = 7,
    E_HAL_DISP_PICTURE_NUM = 8,
} HalDispPictureIfType_e;

typedef struct
{
    short unsigned int u16OSD_0;
    short unsigned int u16OSD_25;
    short unsigned int u16OSD_50;
    short unsigned int u16OSD_75;
    short unsigned int u16OSD_100;
} HalDispPictureIfNonLinearCurveType_t;

typedef struct
{
    HalDispPictureIfNonLinearCurveType_t stDispDevice0[8];
    HalDispPictureIfNonLinearCurveType_t stDispDevice1[8];
} HalDispPictureIfNonLinearCurveConfig_t;

typedef struct
{
    short unsigned int u16Hue;
    short unsigned int u16Saturation;
    short unsigned int u16Contrast;
    short unsigned int u16BrightnessR;
    short unsigned int u16BrightnessG;
    short unsigned int u16BrightnessB;
    short unsigned int u16Sharpness[2];
} HalDispPictureConfig_t;

typedef struct
{
    unsigned char bUpdate;
    short unsigned int u16GainR;
    short unsigned int u16GainG;
    short unsigned int u16GainB;
    short unsigned int u16BrightnessR;
    short unsigned int u16BrightnessG;
    short unsigned int u16BrightnessB;
    short unsigned int u16Hue;
    short unsigned int u16Saturation;
    short unsigned int u16Contrast;
    short unsigned int u16Sharpness;
    short unsigned int u16Sharpness1;
    short int as16Coef[9];
} HalDispPicturePqConfig_t;

void HalDispPictureIfSetConfig(HalDispCscmatrix_e eCscMatrix, HalDispPictureConfig_t *pstPictureCfg, void *pCtx);

unsigned char HalDispPictureIfTransNonLinear(void *pCtx, HalDispCsc_t *pstCsc, long unsigned int *pu32Sharpness, HalDispPictureConfig_t *pstPictureCfg);

void HalDispPictureIfSetPqConfig(long unsigned int u32DevId, HalDispPicturePqConfig_t *pstPqInCfg);

void HalDispPictureIfApplyPqConfig(void *pCtx);

#endif
