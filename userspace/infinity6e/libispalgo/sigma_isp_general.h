#ifndef _SIGMA_ISP_GENERAL_H_
#define _SIGMA_ISP_GENERAL_H_

#include "ispalgo_types.h"

typedef void *ISP_DBGBUF_HANDLE;

typedef unsigned char MS_U8;

typedef short unsigned int MS_U16;

typedef unsigned int MS_U32;

typedef long long unsigned int MS_U64;

typedef signed char MS_S8;

typedef short int MS_S16;

typedef int MS_S32;

typedef unsigned char MI_U8;

typedef short unsigned int MI_U16;

typedef unsigned int MI_U32;

typedef int MI_S32;

typedef enum
{
    MS_FALSE,
    MS_TRUE,
    MS_BOOL_MAX = 2147483647,
} MS_CAM_BOOL;

typedef struct
{
    MS_U16 Rgbir_stats[256];
} ISP_RGBIR_STATS;

typedef struct
{
    MS_U8 uAvgR;
    MS_U8 uAvgG;
    MS_U8 uAvgB;
    MS_U8 uAvgY;
} ISP_AE_AVGS;

typedef struct
{
    MS_U16 u2HistR[40];
    MS_U16 u2HistG[40];
    MS_U16 u2HistB[40];
} ISP_AE_HIST0;

typedef struct
{
    MS_U16 u2HistY[128];
} ISP_AE_HISTX;

typedef struct
{
    ISP_AE_HIST0 Hist0;
    ISP_AE_HISTX Hist1;
    ISP_AE_HISTX Hist2;
    ISP_RGBIR_STATS HistIR;
    ISP_AE_AVGS Avgs[1024];
    ISP_AE_AVGS Avgs1[1024];
} ISP_AE_STATIS;

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} IspCropWin_t;

typedef struct
{
    MS_U16 u2BlkNum_x;
    MS_U16 u2BlkNum_y;
    MS_U16 u2BlkVaild_x;
    MS_U16 u2BlkVaild_y;
    MS_U16 u2BlkValidLowLux_x;
    MS_U16 u2BlkValidLowLux_y;
    MS_U8 AccEnhanceRatio;
} IspAwbWin_t;

typedef struct
{
    MS_U16 nRgain;
    MS_U16 nGrgain;
    MS_U16 nGbgain;
    MS_U16 nBgain;
} IspAwbGain_t;

typedef struct
{
    MS_U8 uAvgR;
    MS_U8 uAvgG;
    MS_U8 uAvgB;
} ISP_AWB_AVGS;

typedef struct
{
    ISP_AWB_AVGS Avgs[11520];
} IspAwbStatis_t;

typedef struct
{
    MS_U8 high_iir[80];
    MS_U8 low_iir[80];
    MS_U8 luma_iir[64];
    MS_U8 sobel_v[80];
    MS_U8 sobel_h[80];
    MS_U8 ysat[48];
} ISP_AF_STATS;

typedef enum
{
    IQ_AF_ROI_MODE_NORMAL,
    IQ_AF_ROI_MODE_MATRIX,
} ISP_AF_ROI_MODE;

typedef struct
{
    MS_S32 x_start;
    MS_S32 y_start;
    MS_S32 x_end;
    MS_S32 y_end;
} ISP_AF_WIN;

typedef struct
{
    MS_U16 iir1_a0;
    MS_U16 iir1_a1;
    MS_U16 iir1_a2;
    MS_U16 iir1_b1;
    MS_U16 iir1_b2;
    MS_U16 iir1_1st_low_clip;
    MS_U16 iir1_1st_high_clip;
    MS_U16 iir1_2nd_low_clip;
    MS_U16 iir1_2nd_high_clip;
    MS_U16 iir2_a0;
    MS_U16 iir2_a1;
    MS_U16 iir2_a2;
    MS_U16 iir2_b1;
    MS_U16 iir2_b2;
    MS_U16 iir2_1st_low_clip;
    MS_U16 iir2_1st_high_clip;
    MS_U16 iir2_2nd_low_clip;
    MS_U16 iir2_2nd_high_clip;
    MS_U16 iir1_e1_en;
    MS_U16 iir1_e1_a0;
    MS_U16 iir1_e1_a1;
    MS_U16 iir1_e1_a2;
    MS_U16 iir1_e1_b1;
    MS_U16 iir1_e1_b2;
    MS_U16 iir1_e2_en;
    MS_U16 iir1_e2_a0;
    MS_U16 iir1_e2_a1;
    MS_U16 iir1_e2_a2;
    MS_U16 iir1_e2_b1;
    MS_U16 iir1_e2_b2;
    MS_U16 iir2_e1_en;
    MS_U16 iir2_e1_a0;
    MS_U16 iir2_e1_a1;
    MS_U16 iir2_e1_a2;
    MS_U16 iir2_e1_b1;
    MS_U16 iir2_e1_b2;
    MS_U16 iir2_e2_en;
    MS_U16 iir2_e2_a0;
    MS_U16 iir2_e2_a1;
    MS_U16 iir2_e2_a2;
    MS_U16 iir2_e2_b1;
    MS_U16 iir2_e2_b2;
} ISP_AF_FILTER_ATTR;

typedef struct
{
    MS_U8 bSobelYSatEn;
    MS_U16 u16SobelYThd;
    MS_U8 bIIRSquareAccEn;
    MS_U8 bSobelSquareAccEn;
    MS_U16 u16IIR1Thd;
    MS_U16 u16IIR2Thd;
    MS_U16 u16SobelHThd;
    MS_U16 u16SobelVThd;
    MS_U8 u8AFTblX[12];
    MS_U16 u16AFTblY[13];
} ISP_AF_FILTERSQ;

#endif
