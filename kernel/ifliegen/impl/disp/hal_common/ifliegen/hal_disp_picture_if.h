#ifndef _HAL_DISP_PICTURE_IF_H_
#define _HAL_DISP_PICTURE_IF_H_

typedef struct MI_DISP_Csc_s MI_DISP_Csc_t;

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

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
} HAL_DISP_PICTURE_Type_e;

typedef struct
{
    MI_U16 u16OSD_0;
    MI_U16 u16OSD_25;
    MI_U16 u16OSD_50;
    MI_U16 u16OSD_75;
    MI_U16 u16OSD_100;
} HAL_DISP_PICTURE_NonLinearCurveType_t;

typedef struct
{
    HAL_DISP_PICTURE_NonLinearCurveType_t stDispDevice[8];
} HAL_DISP_PICTURE_NonLinearCurveConfig_t;

typedef struct
{
    MI_U16 u16Hue;
    MI_U16 u16Saturation;
    MI_U16 u16Contrast;
    MI_U16 u16BrightnessR;
    MI_U16 u16BrightnessG;
    MI_U16 u16BrightnessB;
    MI_U16 u16Sharpness[2];
} HAL_DISP_PICTURE_Config_t;

typedef struct
{
    MI_U8 bUpdate;
    MI_U16 u16GainR;
    MI_U16 u16GainG;
    MI_U16 u16GainB;
    MI_U16 u16BrightnessR;
    MI_U16 u16BrightnessG;
    MI_U16 u16BrightnessB;
    MI_U16 u16Hue;
    MI_U16 u16Saturation;
    MI_U16 u16Contrast;
    MI_U16 u16Sharpness;
    MI_U16 u16Sharpness1;
    MI_S16 as16Coef[9];
} HAL_DISP_PICTURE_PqConfig_t;

void HAL_DISP_PICTURE_SetConfig(MI_DISP_CscMatrix_e eCscMatrix, HAL_DISP_PICTURE_Config_t *pstPictureCfg, void *pCtx);

MI_U8 HAL_DISP_PICTURE_TransNonLinear(void *pCtx, MI_DISP_Csc_t *pstCsc, MI_U32 *pu32Sharpness, HAL_DISP_PICTURE_Config_t *pstPictureCfg);

MI_U8 HAL_DISP_PICTURE_IsPqUpdate(MI_U32 u32DevId);

void HAL_DISP_PICTURE_ApplyPqConfig(void *pCtx);

void HAL_DISP_PICTURE_SetPqConfig(MI_U32 u32DevId, HAL_DISP_PICTURE_PqConfig_t *pstPqInCfg);

#endif
