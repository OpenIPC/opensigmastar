#include "cam_os_wrapper.h"
#include "../../../../drv/common/ispalgo_types.h"
#include "../../../../../isp/hal/infinity6e/pub/hal_isp_af.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "../../../../drv/pub/isp_3a_if.h"
#include "../../pub/mi_isp_iq_datatype.h"

void hal_AF_InitParameters_HWRoiMode(IQ_CusAFRoiMode_t *ptr);
void hal_AF_InitParameters_HWWin(IQ_CusAFWin_t *ptr);
void hal_AF_InitParameters_HWFilterAttr(ISP_AF_FILTER_ATTR *ptr);
void hal_AF_InitParameters_HWFilterSq(ISP_AF_FILTERSQ *ptr);

void hal_AF_InitParameters_HWRoiMode(IQ_CusAFRoiMode_t *ptr)
{
    ptr->mode = AF_ROI_MODE_NORMAL;
    ptr->u32_vertical_block_number = 1;
}

void hal_AF_InitParameters_HWWin(IQ_CusAFWin_t *ptr)
{
    IQ_CusAFWin_t af_win[16] = {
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

    memcpy(ptr, af_win, sizeof(af_win));
}

void hal_AF_InitParameters_HWFilterAttr(ISP_AF_FILTER_ATTR *ptr)
{
    ISP_AF_FILTER_ATTR af_filter = {
        .iir1_a0 = 0x25,
        .iir1_a1 = 0,
        .iir1_a2 = 0x225,
        .iir1_b1 = 0xeb,
        .iir1_b2 = 0x31,
        .iir1_1st_low_clip = 0,
        .iir1_1st_high_clip = 0x3ff,
        .iir1_2nd_low_clip = 0,
        .iir1_2nd_high_clip = 0x3ff,
        .iir2_a0 = 0x13,
        .iir2_a1 = 0,
        .iir2_a2 = 0x213,
        .iir2_b1 = 0xfa,
        .iir2_b2 = 0x3b,
        .iir2_1st_low_clip = 0,
        .iir2_1st_high_clip = 0x3ff,
        .iir2_2nd_low_clip = 0,
        .iir2_2nd_high_clip = 0x3ff,
        .iir1_e1_en = 1,
        .iir1_e1_a0 = 0x25,
        .iir1_e1_a1 = 0,
        .iir1_e1_a2 = 0x225,
        .iir1_e1_b1 = 0x19,
        .iir1_e1_b2 = 0x1c,
        .iir1_e2_en = 1,
        .iir1_e2_a0 = 0x20,
        .iir1_e2_a1 = 0,
        .iir1_e2_a2 = 0x220,
        .iir1_e2_b1 = 0xa9,
        .iir1_e2_b2 = 0,
        .iir2_e1_en = 1,
        .iir2_e1_a0 = 0x13,
        .iir2_e1_a1 = 0,
        .iir2_e1_a2 = 0x213,
        .iir2_e1_b1 = 0xc9,
        .iir2_e1_b2 = 0x24,
        .iir2_e2_en = 1,
        .iir2_e2_a0 = 0x11,
        .iir2_e2_a1 = 0,
        .iir2_e2_a2 = 0x211,
        .iir2_e2_b1 = 0xdb,
        .iir2_e2_b2 = 0x1e,
    };

    memcpy(ptr, &af_filter, sizeof(af_filter));
}

void hal_AF_InitParameters_HWFilterSq(ISP_AF_FILTERSQ *ptr)
{
    ISP_AF_FILTERSQ af_filtersq = {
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

    *ptr = af_filtersq;
}

