#include "ispalgo_types.h"
#include "sigma_isp_general.h"
#include "hal_cam_autofocus.h"
#include <string.h>

void hal_AF_InitParameters_HWRoiMode(IQ_CusAFRoiMode_t *ptr)
{
    ptr->mode = IQ_AF_ROI_MODE_NORMAL;
    ptr->u32_vertical_block_number = 1;
}

void hal_AF_InitParameters_HWWin(IQ_CusAFWin_t *ptr)
{
    IQ_CusAFWin_t af_win[16] =
    {
        {0, {0, 0, 255, 255}},
        {1, {256, 0, 511, 255}},
        {2, {512, 0, 767, 255}},
        {3, {768, 0, 1023, 255}},
        {4, {0, 256, 255, 511}},
        {5, {256, 256, 511, 511}},
        {6, {512, 256, 767, 511}},
        {7, {768, 256, 1023, 511}},
        {8, {0, 512, 255, 767}},
        {9, {256, 512, 511, 767}},
        {10, {512, 512, 767, 767}},
        {11, {768, 512, 1023, 767}},
        {12, {0, 768, 255, 1023}},
        {13, {256, 768, 511, 1023}},
        {14, {512, 768, 767, 1023}},
        {15, {768, 768, 1023, 1023}},
    };

    memcpy(ptr, &af_win, sizeof(af_win));
}

void hal_AF_InitParameters_HWFilterAttr(ISP_AF_FILTER_ATTR *ptr)
{
    ISP_AF_FILTER_ATTR af_filter =
    {
        37, 0, 549, 235, 49, 0, 1023, 0, 1023,
        19, 0, 531, 250, 59, 0, 1023, 0, 1023,
        1, 37, 0, 549, 25, 28,
        1, 32, 0, 544, 169, 0,
        1, 19, 0, 531, 201, 36,
        1, 17, 0, 529, 219, 30,
    };

    memcpy(ptr, &af_filter, sizeof(af_filter));
}

void hal_AF_InitParameters_HWFilterSq(ISP_AF_FILTERSQ *ptr)
{
    ISP_AF_FILTERSQ af_filtersq =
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

    memcpy(ptr, &af_filtersq, sizeof(af_filtersq));
}
