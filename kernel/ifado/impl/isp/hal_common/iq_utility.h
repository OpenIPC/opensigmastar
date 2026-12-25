#ifndef _IMPL_ISP_HAL_COMMON_IQ_UTILITY_H_
#define _IMPL_ISP_HAL_COMMON_IQ_UTILITY_H_

#include "../../common/hal_common/mhal_common.h"
#include "ispalgo_types.h"

typedef enum
{
    IQ_OFF = 0,
    IQ_ON = 1,
} IQ_EN;

typedef struct
{
    MS_U16 u2NumOfPoints;
    MS_S32 i4Y[16];
    MS_S32 i4X[16];
} INTP_LUT;

typedef struct
{
    MS_U16 u2NumOfPoints;
    MS_S32 *i4Y;
    MS_S32 *i4X;
} INTP_LUT_P;

typedef struct
{
    MS_U16 u2NumOfPoints;
    MS_S32 i4Y[16];
    MS_S32 i4X[16];
} INTP_LUT_IQ;

typedef struct
{
    MS_U16 u2NumOfPoints;
    MS_U16 *u16Y;
    MS_U16 *u16X;
} INTP_LUT_IQ_P;

typedef struct
{
    MS_U32 Diff;
    MS_U16 Ratio;
} IQ_autoshading_fitting;

typedef struct
{
    MS_U16 ratio[16];
} IQ_autoshading;

typedef enum ALSCAdjState ALSCAdjState;

enum ALSCAdjState
{
    SHADING_CHK = 0,
    COMPLEX_PAUSE = 1,
    COMPLEX_WATCH = 2,
    STABLE_PAUSE = 3,
    STABLE_WATCH = 4,
    NO_IMPROVE_PAUSE = 5,
    STATE_ERR = 6,
    STATE_TESTING = 7,
};

typedef struct
{
    MS_U8 r;
    MS_U8 g;
    MS_U8 b;
    MS_U8 y;
} __attribute__((aligned(1))) ISPAESample1_t;

typedef struct
{
    MS_U16 AdjustRatioR;
    MS_U16 AdjustRatioB;
    MS_U16 LastRatioR;
    MS_U16 LastRatioB;
    MS_U8 InverseR;
    MS_U8 InverseB;
    MS_U8 LastStableFcount;
    MS_U8 StableCount;
    MS_U8 ComplexCount;
    MS_U8 NoImproveCount;
    ALSCAdjState ALSCState;
    MS_BOOL ALSCInit;
    MS_U8 ALSCSleepCounter;
} IQ_autoshading_ctrl;

MS_S32 Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);

MS_S32 Interp_LUT(INTP_LUT strLUT, MS_S32 XX);

MS_U8 Check_Shading_Performance(ISPAESample1_t *tAvgs, IQ_autoshading *R_V, IQ_autoshading *B_V, IQ_autoshading *R_H, IQ_autoshading *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH, IQ_autoshading_fitting *UlineRatio);

void Check_Shading_Init(IQ_autoshading_ctrl *ALSC_adj, MS_BOOL reset);

MS_S32 Interp_LUT_IQ(INTP_LUT_IQ strLUT, MS_S32 XX);

MS_S32 _exp(MS_S32 a, MS_S32 b);

MS_S32 TwoComp2Int(MS_S32 in, MS_S32 range);

MS_S64 roundRSl(MS_S64 indata, MS_U32 n);

MS_S32 interto_twos_complement(MS_S32 in);

MS_U32 IQ_para_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);

MS_U32 IQ_para_interS(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_S32 yinL, MS_S32 yinR);

void **Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size);

void Decallocate2dArray(void **ptr);

MS_S32 MinMaxNormalizationS32(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax);

int Ceil_Log2(int val);

void FindCurveMinMax(MS_S16 *Input, MS_S16 *IndexMin, MS_S16 *IndexMax);

void WDRCurve16To12(MS_S32 *Input, MS_S16 *f_curve_y, MS_U8 *f_curve_x_node);

void WDRInverseDeGammaTo12(MS_S32 *Input, MS_U16 *LinearCurve);

void GenerateWDRCurve(MS_S32 *Input, MS_S32 *Output, MS_S16 *f_curve_y, MS_U8 *f_curve_node);

#endif
