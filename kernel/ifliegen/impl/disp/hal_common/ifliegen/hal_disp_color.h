#ifndef _HAL_DISP_COLOR_H_
#define _HAL_DISP_COLOR_H_

typedef struct HAL_DISP_COLOR_Config_s HAL_DISP_COLOR_Config_t;

#include "mi_common_datatype.h"

typedef enum
{
    E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS = 0,
    E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV = 1,
    E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_SDTV = 2,
    E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_USER = 3,
    E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_MAX = 4,
} HAL_DISP_COLOR_YuvToRgbMatrixType_e;

struct HAL_DISP_COLOR_Config_s
{
    MI_S16 *tSrgbMatrix;
    MI_U8 bColorCorrectMatrixUpdate;
    MI_U8 u8ACEConfig;
    HAL_DISP_COLOR_YuvToRgbMatrixType_e enMatrixType;
    MI_U8 u8VideoRCon;
    MI_U8 u8VideoGCon;
    MI_U8 u8VideoBCon;
    MI_U8 u8VideoContrast;
    MI_U8 u8VideoSaturation;
    MI_U8 u8BrightnessR;
    MI_U8 u8BrightnessG;
    MI_U8 u8BrightnessB;
    MI_U8 u8VideoCb;
    MI_U8 u8VideoCr;
    MI_U8 u8VideoHue;
    MI_S16 sYuvToRGBMatrix[3][3];
    MI_S16 sVideoSatHueMatrix[3][3];
    MI_S16 sVideoContrastMatrix[3][3];
    MI_S16 sColorCorrrectMatrix[3][3];
    MI_U8 u8PCRCon;
    MI_U8 u8PCGCon;
    MI_U8 u8PCBCon;
    MI_U8 u8PCContrast;
    MI_S16 sPCConRGBMatrix[3][3];
};

typedef struct HAL_DISP_COLOR_Config_s HAL_DISP_COLOR_Config_t;

MI_U8 HAL_DISP_COLOR_InitVar(void *pCtx);

void HAL_DISP_COLOR_SetColorMatrixEn(MI_U8 u8Id, MI_U8 bEn, MI_U32 u32DevId, void *pstDispCtx);

void HAL_DISP_COLOR_SetColorMatrixMd(MI_U8 u8Id, HAL_DISP_COLOR_YuvToRgbMatrixType_e enMatrixType, MI_U32 u32DevId, void *pstDispCtx);

MI_U8 HAL_DISP_COLOR_SetColorCorrectMatrix(MI_U8 u8Id, MI_S16 *psColorCorrectMatrix, void *pCtx);

MI_U8 HAL_DISP_COLOR_SeletYuvToRgbMatrix(MI_U8 u8Id, HAL_DISP_COLOR_YuvToRgbMatrixType_e enType, MI_S16 *psYuv2RgbMatrix, void *pCtx);

MI_U8 HAL_DISP_COLOR_AdjustBrightness(MI_U8 u8Id, MI_U8 u8BrightnessR, MI_U8 u8BrightnessG, MI_U8 u8BrightnessB, void *pCtx);

MI_U8 HAL_DISP_COLOR_AdjustHCS(MI_U8 u8Id, MI_U8 u8Hue, MI_U8 u8Saturation, MI_U8 u8Contrast, void *pCtx);

MI_U8 HAL_DISP_COLOR_AdjustVideoRGB(MI_U8 u8Id, MI_U8 u8RCon, MI_U8 u8GCon, MI_U8 u8BCon, void *pCtx);

#endif
