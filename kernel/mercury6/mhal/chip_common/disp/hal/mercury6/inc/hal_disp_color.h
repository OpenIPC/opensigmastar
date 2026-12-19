#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_COLOR_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_COLOR_H_


typedef enum
{
    E_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS = 0,
    E_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV = 1,
    E_DISP_COLOR_YUV_2_RGB_MATRIX_SDTV = 2,
    E_DISP_COLOR_YUV_2_RGB_MATRIX_USER = 3,
    E_DISP_COLOR_YUV_2_RGB_MATRIX_MAX = 4,
} HalDispColorYuvToRgbMatrixType_e;

typedef enum
{
    E_DISP_COLOR_CSC_ID_0 = 0,
    E_DISP_COLOR_CSC_ID_1 = 1,
    E_DISP_COLOR_CSC_ID_2 = 2,
    E_DISP_COLOR_CSC_ID_3 = 3,
    E_DISP_COLOR_CSC_ID_NUM = 4,
} HalDispColorCscIdType_e;

unsigned char HalDispColorInitVar(void *pCtx);

unsigned char HalDispColorSetColorCorrectMatrix(unsigned char u8Id, short int *psColorCorrectMatrix, void *pCtx);

unsigned char HalDispColorSeletYuvToRgbMatrix(unsigned char u8Id, HalDispColorYuvToRgbMatrixType_e enType, short int *psYuv2RgbMatrix, void *pCtx);

unsigned char HalDispColorAdjustBrightness(unsigned char u8Id, unsigned char u8BrightnessR, unsigned char u8BrightnessG, unsigned char u8BrightnessB, void *pCtx);

unsigned char HalDispColorAdjustHCS(unsigned char u8Id, unsigned char u8Hue, unsigned char u8Saturation, unsigned char u8Contrast, void *pCtx);

unsigned char HalDispColorAdjustVideoRGB(unsigned char u8Id, unsigned char u8RCon, unsigned char u8GCon, unsigned char u8BCon, void *pCtx);

#endif
