#ifndef _SGS_ISP_GENERAL_H_
#define _SGS_ISP_GENERAL_H_


#include "ispalgo_types.h"

typedef void *ISP_CFG_BUF_HANDLE;

typedef unsigned char MI_U8;

typedef short unsigned int MI_U16;

typedef unsigned int MI_U32;

typedef short int MI_S16;

typedef int MI_S32;

typedef enum
{
    E_MS_FALSE = 0,
    E_MS_TRUE = 1,
    E_MS_BOOL_MAX = 2147483647,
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
    ISP_AE_AVGS Avgs[11520];
    ISP_AE_AVGS Avgs1[11520];
} __attribute__((aligned(16))) ISP_AE_STATIS;

typedef struct
{
    MS_U8 r;
    MS_U8 g;
    MS_U8 b;
    MS_U8 y;
} __attribute__((aligned(1))) ISPAESample_t;

typedef struct
{
    MS_U16 u2HistY[128];
} __attribute__((packed)) ISPHistX_t;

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
} __attribute__((aligned(1))) ISP_AWB_AVGS;

typedef struct
{
    ISP_AWB_AVGS Avgs[11520] __attribute__((aligned(1)));
} __attribute__((aligned(16))) IspAwbStatis_t;

typedef struct
{
    MS_U8 high_iir[80];
    MS_U8 low_iir[80];
    MS_U8 luma_iir[80];
    MS_U8 sobel_v[80];
    MS_U8 sobel_h[80];
    MS_U8 ysat[64];
} ISP_AF_STATS;

#endif
