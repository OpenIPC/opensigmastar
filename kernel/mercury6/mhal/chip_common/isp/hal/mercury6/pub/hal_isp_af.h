#ifndef _CHIP_COMMON_ISP_HAL_MERCURY6_PUB_HAL_ISP_AF_H_
#define _CHIP_COMMON_ISP_HAL_MERCURY6_PUB_HAL_ISP_AF_H_

#include "../../../../common/mhal_common.h"
#include "cam_os_wrapper.h"

typedef enum
{
    AF_MODE_CONT = 0,
    AF_MODE_ONCE = 1,
} ISP_AF_STATS_MODE;

typedef enum
{
    AF_ROI_MODE_NORMAL = 0,
    AF_ROI_MODE_MATRIX = 1,
} ISP_AF_ROI_MODE;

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
} ISP_AF_FILTER_ATTR;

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
    u8 u8AFTblX[12];
    u16 u16AFTblY[13];
} ISP_AF_FILTERSQ;

typedef struct
{
    u8 r;
    u8 g;
    u8 b;
} ISP_AF_YPARAM;

typedef struct
{
    MS_U8 iir1_en;
    MS_U8 iir1_cor;
    MS_U8 iir1_hor;
    MS_U8 iir1_vert;
    MS_U8 iir1_cent;
    MS_U8 iir1_div;
    MS_U8 iir2_en;
    MS_U8 iir2_cor;
    MS_U8 iir2_hor;
    MS_U8 iir2_vert;
    MS_U8 iir2_cent;
    MS_U8 iir2_div;
} ISP_AF_PRE_FILTER;

typedef struct
{
    MS_U8 en;
    MS_U8 luma_source;
    MS_U8 ymap_x[8];
    MS_U16 ymap_y[9];
} ISP_AF_YMAP;

typedef struct
{
    MS_U8 iir_1_en;
    MS_U8 iir_2_en;
    MS_U8 fir_h_en;
    MS_U8 fir_v_en;
    MS_U16 iir_curve_x[6];
    MS_U8 iir_curve_y[6];
    MS_U16 fir_curve_x[6];
    MS_U8 fir_curve_y[6];
} ISP_AF_LDG;

#endif
