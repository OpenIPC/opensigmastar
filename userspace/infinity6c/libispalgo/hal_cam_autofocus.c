#include <string.h>
#include "hal_cam_autofocus.h"

void hal_AF_InitParameters_HWWin(MI_ISP_AF_HwWinType_t *ptr)
{
    MI_ISP_AF_HwWinType_t af_win =
    {
        .eMode = E_IQ_AF_ROI_MODE_NORMAL,
        .u32VerticalBlockNumber = 1,
        .stParaAPI =
        {
            {0, 0, 255, 255},
            {256, 0, 511, 255},
            {512, 0, 767, 255},
            {768, 0, 1023, 255},
            {0, 256, 255, 511},
            {256, 256, 511, 511},
            {512, 256, 767, 511},
            {768, 256, 1023, 511},
            {0, 512, 255, 767},
            {256, 512, 511, 767},
            {512, 512, 767, 767},
            {768, 512, 1023, 767},
            {0, 768, 255, 1023},
            {256, 768, 511, 1023},
            {512, 768, 767, 1023},
            {768, 768, 1023, 1023},
        },
    };

    memcpy(ptr, &af_win, sizeof(MI_ISP_AF_HwWinType_t));
}

void hal_AF_InitParameters_HWFilterAttr(MI_ISP_AF_HwFilterAttrType_t *ptr)
{
    MI_ISP_AF_HwFilterAttrType_t af_filter =
    {
        37, 0, 549, 15040, 3136, 0, 1023, 0, 1023,
        19, 0, 531, 16000, 3776, 0, 1023, 0, 1023,
        1, 37, 0, 549, 1600, 1792,
        1, 32, 0, 544, 10816, 0,
        1, 19, 0, 531, 12864, 2304,
        1, 17, 0, 529, 14016, 1920,
    };

    memcpy(ptr, &af_filter, sizeof(MI_ISP_AF_HwFilterAttrType_t));
}

void hal_AF_InitParameters_HWFilterSq(MI_ISP_AF_HwFilterSqType_t *ptr)
{
    MI_ISP_AF_HwFilterSqType_t af_filtersq =
    {
        .bSobelYSatEn = 0,
        .u16SobelYThd = 1023,
        .bIIRSquareAccEn = 1,
        .bSobelSquareAccEn = 0,
        .u16IIR1Thd = 0,
        .u16IIR2Thd = 0,
        .u16SobelHThd = 0,
        .u16SobelVThd = 0,
        .u8AFTbl1X = {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
        .u16AFTbl1Y = {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 4607, 6271, 7199, 8191},
        .u8AFTbl2X = {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
        .u16AFTbl2Y = {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 4607, 6271, 7199, 8191},
    };

    memcpy(ptr, &af_filtersq, sizeof(MI_ISP_AF_HwFilterSqType_t));
}

void hal_AF_InitParameters_HWBNR(MI_ISP_AF_HwBnrType_t *ptr)
{
    MI_ISP_AF_HwBnrType_t af_BNR =
    {
        .u8BnrEn = 0,
        .u8FilterStr = 32,
    };

    memcpy(ptr, &af_BNR, sizeof(MI_ISP_AF_HwBnrType_t));
}

void hal_AF_InitParameters_HWYParam(MI_ISP_AF_HwYParamType_t *ptr)
{
    MI_ISP_AF_HwYParamType_t af_YParam = {76, 75, 29};

    ptr->u8R = af_YParam.u8R;
    ptr->u8G = af_YParam.u8G;
    ptr->u8B = af_YParam.u8B;
}

void hal_AF_InitParameters_HWSource(MI_ISP_AF_HwSourceType_e *ptr)
{
    *ptr = E_IQ_AF_SOURCE_BF_3DNR_AF_HDR;
}

void hal_AF_InitParameters_HWPreFilter(MI_ISP_AF_HwPrefilterType_t *ptr)
{
    MI_ISP_AF_HwPrefilterType_t af_PreFilter =
    {
        .u8IIR1En = 0,
        .u8IIR1Cor = 0,
        .u8IIR1Hor = 0,
        .u8IIR1Vert = 0,
        .u8IIR1Cent = 0,
        .u8IIR1Div = 0,
        .u8IIR2En = 0,
        .u8IIR2Cor = 0,
        .u8IIR2Hor = 0,
        .u8IIR2Vert = 0,
        .u8IIR2Cent = 0,
        .u8IIR2Div = 0,
    };

    memcpy(ptr, &af_PreFilter, sizeof(MI_ISP_AF_HwPrefilterType_t));
}

void hal_AF_InitParameters_HWYMap(MI_ISP_AF_HwYMapType_t *ptr)
{
    MI_ISP_AF_HwYMapType_t af_YMap =
    {
        .u8YMapEn = 0,
        .u8YMapLumaSource = 0,
        .u8YMapX = {4, 4, 4, 4, 6, 7, 8, 9},
        .u16YMapY = {0, 72, 135, 183, 222, 340, 501, 722, 1023},
        .u8LumaSrc = 0,
    };

    memcpy(ptr, &af_YMap, sizeof(MI_ISP_AF_HwYMapType_t));
}

void hal_AF_InitParameters_HWLdg(MI_ISP_AF_HwLdgType_t *ptr)
{
    MI_ISP_AF_HwLdgType_t af_Ldg =
    {
        .u8IIR1En = 0,
        .u8IIR2En = 0,
        .u8FIRHEn = 0,
        .u8FIRVEn = 0,
        .u16IIRCurveX = {0, 300, 1023, 1023, 1023, 1023},
        .u8IIRCurveY = {255, 255, 40, 40, 40, 40},
        .u16FIRCurveX = {0, 300, 1023, 1023, 1023, 1023},
        .u8FIRCurveY = {255, 255, 40, 40, 40, 40},
    };

    memcpy(ptr, &af_Ldg, sizeof(MI_ISP_AF_HwLdgType_t));
}

void hal_AF_InitParameters_HWPeakMode(MI_ISP_AF_HwPeakModeType_t *ptr)
{
    MI_ISP_AF_HwPeakModeType_t af_PeakMode =
    {
        .u8IIR1En = 0,
        .u8IIR2En = 0,
        .u8SubSample = 31,
        .u8Overlap = 5,
    };

    memcpy(ptr, &af_PeakMode, sizeof(MI_ISP_AF_HwPeakModeType_t));
}
