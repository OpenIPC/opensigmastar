#include "ispalgo_types.h"
#include "sigma_isp_general.h"
#include "mi_isp_iq_datatype.h"
#include "mi_common_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include <string.h>

void hal_AF_InitParameters_HWRoiMode(MI_ISP_AF_HW_ROI_MODE_TYPE_t *ptr);
void hal_AF_InitParameters_HWWin(MI_ISP_AF_HW_WIN_TYPE_t *ptr);
void hal_AF_InitParameters_HWFilterAttr(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *ptr);
void hal_AF_InitParameters_HWFilterSq(MI_ISP_AF_HW_FILTERSQ_TYPE_t *ptr);
void hal_AF_InitParameters_HWYParam(MI_ISP_AF_HW_YPARAM_TYPE_t *ptr);
void hal_AF_InitParameters_HWSource(MI_ISP_AF_HW_SOURCE_TYPE_e *ptr);
void hal_AF_InitParameters_HWPreFilter(MI_ISP_AF_HW_PREFILTER_TYPE_t *ptr);
void hal_AF_InitParameters_HWYMap(MI_ISP_AF_HW_YMAP_TYPE_t *ptr);
void hal_AF_InitParameters_HWLdg(MI_ISP_AF_HW_LDG_TYPE_t *ptr);

void hal_AF_InitParameters_HWRoiMode(MI_ISP_AF_HW_ROI_MODE_TYPE_t *ptr)
{
    ptr->eMode = IQ_AF_ROI_MODE_NORMAL;
    ptr->u32VerticalBlockNumber = 1;
}

void hal_AF_InitParameters_HWWin(MI_ISP_AF_HW_WIN_TYPE_t *ptr)
{
    MS_U16 i;

    CusAFWin_t af_win[16] =
    {
        {0,  {0,   0,   255,  255}},
        {1,  {256, 0,   511,  255}},
        {2,  {512, 0,   767,  255}},
        {3,  {768, 0,   1023, 255}},
        {4,  {0,   256, 255,  511}},
        {5,  {256, 256, 511,  511}},
        {6,  {512, 256, 767,  511}},
        {7,  {768, 256, 1023, 511}},
        {8,  {0,   512, 255,  767}},
        {9,  {256, 512, 511,  767}},
        {10, {512, 512, 767,  767}},
        {11, {768, 512, 1023, 767}},
        {12, {0,   768, 255,  1023}},
        {13, {256, 768, 511,  1023}},
        {14, {512, 768, 767,  1023}},
        {15, {768, 768, 1023, 1023}},
    };

    for (i = 0; i < 16; i++)
    {
        ptr->stParaAPI[i].u16StartX = af_win[i].stParaAPI.u32StartX;
        ptr->stParaAPI[i].u16StartY = af_win[i].stParaAPI.u32StartY;
        ptr->stParaAPI[i].u16EndX = af_win[i].stParaAPI.u32EndX;
        ptr->stParaAPI[i].u16EndY = af_win[i].stParaAPI.u32EndY;
    }
}

void hal_AF_InitParameters_HWFilterAttr(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *ptr)
{
    CusAFFilter_t af_filter =
    {
        37, 0, 549, 235, 49, 0, 1023, 0, 1023,
        19, 0, 531, 250, 59, 0, 1023, 0, 1023,
        1, 37, 0, 549, 25, 28,
        1, 32, 0, 544, 169, 0,
        1, 19, 0, 531, 201, 36,
        1, 17, 0, 529, 219, 30,
    };

    memcpy(ptr, &af_filter, sizeof(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t));
}

void hal_AF_InitParameters_HWFilterSq(MI_ISP_AF_HW_FILTERSQ_TYPE_t *ptr)
{
    CusAFFilterSq_t af_filtersq =
    {
        .bSobelYSatEn = 0,
        .u16SobelYThd = 1023,
        .bIIRSquareAccEn = 1,
        .bSobelSquareAccEn = 0,
        .u16IIR1Thd = 0,
        .u16IIR2Thd = 0,
        .u16SobelHThd = 0,
        .u16SobelVThd = 0,
        .u8AFTblX = {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
        .u16AFTblY = {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 4607, 6271, 7199, 8191},
    };

    memcpy(ptr, &af_filtersq, sizeof(MI_ISP_AF_HW_FILTERSQ_TYPE_t));
}

void hal_AF_InitParameters_HWYParam(MI_ISP_AF_HW_YPARAM_TYPE_t *ptr)
{
    CusAFYParam_t af_YParam = {76, 75, 29};

    ptr->u8R = af_YParam.r;
    ptr->u8G = af_YParam.g;
    ptr->u8B = af_YParam.b;
}

void hal_AF_InitParameters_HWSource(MI_ISP_AF_HW_SOURCE_TYPE_e *ptr)
{
    *ptr = IQ_AF_SOURCE_FROM_SE_OBC_BF_HDR;
}

void hal_AF_InitParameters_HWPreFilter(MI_ISP_AF_HW_PREFILTER_TYPE_t *ptr)
{
    CusAFPreFilter_t af_PreFilter =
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

    memcpy(ptr, &af_PreFilter, sizeof(MI_ISP_AF_HW_PREFILTER_TYPE_t));
}

void hal_AF_InitParameters_HWYMap(MI_ISP_AF_HW_YMAP_TYPE_t *ptr)
{
    CusAFYMap_t af_YMap =
    {
        .u8En = 0,
        .u8LumaSource = 0,
        .u8YMapX = {4, 4, 4, 4, 6, 7, 8, 9},
        .u16YMapY = {0, 72, 135, 183, 222, 340, 501, 722, 1023},
    };

    memcpy(ptr, &af_YMap, sizeof(MI_ISP_AF_HW_YMAP_TYPE_t));
}

void hal_AF_InitParameters_HWLdg(MI_ISP_AF_HW_LDG_TYPE_t *ptr)
{
    CusAFLdg_t af_Ldg =
    {
        .u8IIR1En = 0,
        .u8IIR2En = 0,
        .u8FIRHEn = 0,
        .u8FIRVEn = 0,
        .u16IIRCurveX = {0, 300, 1023, 1023, 1023, 1023},
        .u8IIRCurveY = {255, 255, 40, 40, 40, 40},
        .u16FIRCurveX = {0, 0, 0, 0, 0, 0},
        .u8FIRCurveY = {0, 0, 0, 0, 0, 0},
    };

    memcpy(ptr, &af_Ldg, sizeof(MI_ISP_AF_HW_LDG_TYPE_t));
}
