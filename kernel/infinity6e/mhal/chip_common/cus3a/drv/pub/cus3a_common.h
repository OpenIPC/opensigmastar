#ifndef _CHIP_COMMON_CUS3A_DRV_PUB_CUS3A_COMMON_H_
#define _CHIP_COMMON_CUS3A_DRV_PUB_CUS3A_COMMON_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_ALGO_TYPE_AE = 0,
    E_ALGO_TYPE_AWB = 1,
    E_ALGO_TYPE_AF = 2,
    E_ALGO_TYPE_MAX = 3,
} CUS3A_ALGO_TYPE_e;

typedef struct
{
    u32 start_x;
    u32 start_y;
    u32 end_x;
    u32 end_y;
} AF_WINDOW_PARAM_t;

typedef struct
{
    u8 high_iir[80];
    u8 low_iir[80];
    u8 luma[64];
    u8 sobel_v[80];
    u8 sobel_h[80];
    u8 ysat[48];
} __attribute__((aligned(1))) AF_STATS_PARAM_t;

typedef struct
{
    AF_STATS_PARAM_t stParaAPI[16] __attribute__((aligned(1)));
} __attribute__((aligned(1))) CusAFStats_t;

typedef struct
{
    u8 u8WindowIndex;
    AF_WINDOW_PARAM_t stParaAPI;
} CusAFWin_t;

typedef struct
{
    u16 u16IIR1_a0;
    u16 u16IIR1_a1;
    u16 u16IIR1_a2;
    u16 u16IIR1_b1;
    u16 u16IIR1_b2;
    u16 u16IIR1_1st_low_clip;
    u16 u16IIR1_1st_high_clip;
    u16 u16IIR1_2nd_low_clip;
    u16 u16IIR1_2nd_high_clip;
    u16 u16IIR2_a0;
    u16 u16IIR2_a1;
    u16 u16IIR2_a2;
    u16 u16IIR2_b1;
    u16 u16IIR2_b2;
    u16 u16IIR2_1st_low_clip;
    u16 u16IIR2_1st_high_clip;
    u16 u16IIR2_2nd_low_clip;
    u16 u16IIR2_2nd_high_clip;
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
} CusAFFilter_t;

typedef struct
{
    u16 u16Coeff[70];
} CusAFFilter_Geo_t;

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
} CusAFFilterSq_t;

typedef enum
{
    _AF_ROI_MODE_NORMAL = 0,
    _AF_ROI_MODE_MATRIX = 1,
} _ISP_AF_ROI_MODE_e;

typedef struct
{
    _ISP_AF_ROI_MODE_e mode;
    u32 u32_vertical_block_number;
} CusAFRoiMode_t;

#endif
