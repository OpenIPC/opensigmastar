#ifndef _SIGMA_ISP_GENERAL_H_
#define _SIGMA_ISP_GENERAL_H_


typedef void *ISP_DBGBUF_HANDLE;

typedef unsigned char MS_U8;

typedef short unsigned int MS_U16;

typedef unsigned int MS_U32;

typedef long long unsigned int MS_U64;

typedef signed char MS_S8;

typedef short int MS_S16;

typedef int MS_S32;

typedef float MS_FLOAT;

typedef unsigned char MI_U8;

typedef short unsigned int MI_U16;

typedef unsigned int MI_U32;

typedef short int MI_S16;

typedef int MI_S32;

typedef enum
{
    MS_FALSE = 0,
    MS_TRUE = 1,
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

#ifdef CHIP_IFORD
#define ISP_AE_BLOCK_NUM 11520
#else
#define ISP_AE_BLOCK_NUM 1024
#endif

typedef struct
{
    ISP_AE_HIST0 Hist0;
    ISP_AE_HISTX Hist1;
    ISP_AE_HISTX Hist2;
    ISP_RGBIR_STATS HistIR;
    ISP_AE_AVGS Avgs[ISP_AE_BLOCK_NUM];
    ISP_AE_AVGS Avgs1[ISP_AE_BLOCK_NUM];
} __attribute__((aligned(16))) ISP_AE_STATIS;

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
    MS_U8 ysat[48];
} ISP_AF_STATS;

#endif
