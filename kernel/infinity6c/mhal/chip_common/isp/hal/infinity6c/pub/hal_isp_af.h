#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_HAL_ISP_AF_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_HAL_ISP_AF_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_AF_ROI_MODE_NORMAL = 0,
    E_AF_ROI_MODE_MATRIX = 1,
} ISP_AF_ROI_MODE_e;

typedef struct
{
    int x_start;
    int y_start;
    int x_end;
    int y_end;
} ISP_AF_WIN;

typedef struct
{
    u8 high_iir[80];
    u8 low_iir[80];
    u8 luma_iir[80];
    u8 sobel_v[80];
    u8 sobel_h[80];
    u8 ysat[48];
} ISP_AF_STATS;

typedef struct
{
    u16 iir1_a0;
    u16 iir1_a1;
    u16 iir1_a2;
    u16 iir1_b1;
    u16 iir1_b2;
    u16 iir1_1st_low_clip;
    u16 iir1_1st_high_clip;
    u16 iir1_2nd_low_clip;
    u16 iir1_2nd_high_clip;
    u16 iir2_a0;
    u16 iir2_a1;
    u16 iir2_a2;
    u16 iir2_b1;
    u16 iir2_b2;
    u16 iir2_1st_low_clip;
    u16 iir2_1st_high_clip;
    u16 iir2_2nd_low_clip;
    u16 iir2_2nd_high_clip;
    u16 iir1_e1_en;
    u16 iir1_e1_a0;
    u16 iir1_e1_a1;
    u16 iir1_e1_a2;
    u16 iir1_e1_b1;
    u16 iir1_e1_b2;
    u16 iir1_e2_en;
    u16 iir1_e2_a0;
    u16 iir1_e2_a1;
    u16 iir1_e2_a2;
    u16 iir1_e2_b1;
    u16 iir1_e2_b2;
    u16 iir2_e1_en;
    u16 iir2_e1_a0;
    u16 iir2_e1_a1;
    u16 iir2_e1_a2;
    u16 iir2_e1_b1;
    u16 iir2_e1_b2;
    u16 iir2_e2_en;
    u16 iir2_e2_a0;
    u16 iir2_e2_a1;
    u16 iir2_e2_a2;
    u16 iir2_e2_b1;
    u16 iir2_e2_b2;
} IspAfFilterAttr_t;

typedef struct
{
    u8 bSobelYSatEn;
    u16 u16SobelYThd;
    u8 bIIRSquareAccEn;
    u8 bSobelSquareAccEn;
    u16 u16IIR1Thd;
    u16 u16IIR2Thd;
    u16 u16SobelHThd;
    u16 u16SobelVThd;
    u8 u8AFTbl1X[12];
    u16 u16AFTbl1Y[13];
    u8 u8AFTbl2X[12];
    u16 u16AFTbl2Y[13];
} IspAfFilterSq_t;

typedef struct
{
    u8 bnr_en;
    u8 filter_str;
} IspAfBnr_t;

typedef struct
{
    u8 r;
    u8 g;
    u8 b;
} IspAfYParam_t;

typedef struct
{
    u8 iir1_en;
    u8 iir1_cor;
    u8 iir1_hor;
    u8 iir1_vert;
    u8 iir1_cent;
    u8 iir1_div;
    u8 iir2_en;
    u8 iir2_cor;
    u8 iir2_hor;
    u8 iir2_vert;
    u8 iir2_cent;
    u8 iir2_div;
} IspAfPreFilter_t;

typedef struct
{
    u8 fir_b0;
    u8 fir_b1;
    u8 fir_b2;
} IspAfFirFilter_t;

typedef struct
{
    u8 ymap_en;
    u8 ymap_x[8];
    u16 ymap_y[9];
    u8 ymap_filter_source;
    u8 luma_source;
} IspAfYMap_t;

typedef struct
{
    u8 iir1_en;
    u8 iir2_en;
    u8 fir1_en;
    u8 fir2_en;
    u16 iir_curve_x[6];
    u8 iir_curve_y[6];
    u16 fir_curve_x[6];
    u8 fir_curve_y[6];
} IspAfLdg_t;

typedef struct
{
    u8 iir1_en;
    u8 iir2_en;
    u8 subsample;
    u8 overlap;
} IspAfPeakMode_t;

typedef struct
{
    u8 gmode_en;
} IspAfGMode_t;

#endif
