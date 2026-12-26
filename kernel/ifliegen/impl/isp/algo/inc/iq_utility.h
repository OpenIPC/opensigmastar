#ifndef _IQ_UTILITY_H_
#define _IQ_UTILITY_H_


#include "ispalgo_types.h"
#include "mhal_common.h"

typedef enum
{
    E_IQ_OFF = 0,
    E_IQ_ON = 1,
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
} IQ_AUTOSHADING_FITTING;

typedef struct
{
    MS_U16 ratio[16];
} IQ_AUTOSHADING;

typedef enum
{
    E_SHADING_CHK = 0,
    E_COMPLEX_PAUSE = 1,
    E_COMPLEX_WATCH = 2,
    E_STABLE_PAUSE = 3,
    E_STABLE_WATCH = 4,
    E_NO_IMPROVE_PAUSE = 5,
    E_STATE_ERR = 6,
    E_STATE_TESTING = 7,
} ALSC_ADJ_STATE;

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
    ALSC_ADJ_STATE ALSCState;
    MS_BOOL ALSCInit;
    MS_U8 ALSCSleepCounter;
} IQ_AUTOSHADING_CTRL;

MS_S32 IQ_UTILITY_Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);

MS_S32 IQ_UTILITY_InterpLut(INTP_LUT strLUT, MS_S32 XX);

MS_U8 IQ_UTILITY_ChkShadPerformance(ISPAESample1_t *tAvgs, IQ_AUTOSHADING *R_V, IQ_AUTOSHADING *B_V, IQ_AUTOSHADING *R_H, IQ_AUTOSHADING *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH, IQ_AUTOSHADING_FITTING *UlineRatio);

void IQ_UTILITY_CheckShadingInit(IQ_AUTOSHADING_CTRL *ALSC_adj, MS_BOOL reset);

MS_S32 IQ_UTILITY_InterpLutIq(INTP_LUT_IQ strLUT, MS_S32 XX);

MS_S32 IQ_UTILITY_Exp(MS_S32 a, MS_S32 b);

MS_S32 IQ_UTILITY_TwoComp2Int(MS_S32 in, MS_S32 range);

MS_S64 IQ_UTILITY_RoundRSl(MS_S64 indata, MS_U32 n);

MS_S32 IQ_UTILITY_IntertoTwosComplement(MS_S32 in);

MS_U32 IQ_UTILITY_IqParaInter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);

MS_U32 IQ_UTILITY_IqParaInterS(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_S32 yinL, MS_S32 yinR);

void **IQ_UTILITY_Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size);

void IQ_UTILITY_Decallocate2dArray(void **ptr);

MS_S32 IQ_UTILITY_MinMaxNormalizationS32(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax);

MS_U64 IQ_UTILITY_MinMaxNormalizationU64(MS_U64 inValue, MS_U64 inXMin, MS_U64 inXMax, MS_U64 outYMin, MS_U64 outYMax);

int IQ_UTILITY_CeilLog2(int val);

void IQ_UTILITY_FindCurveMinMax(MS_S32 *Input, MS_S16 *IndexMin, MS_S16 *IndexMax);

MS_S32 IQ_UTILITY_WdrCurve20To16(MS_S32 *Input, MS_S32 *f_curve_y, MS_U8 *f_curve_x_node);

void IQ_UTILITY_WdrInverseDeGammaTo16(MS_S32 *Input, MS_U32 *LinearCurve);

MS_S32 IQ_UTILITY_GenerateWdrCurve(MS_S32 *Input, MS_S32 *Output, MS_S32 *f_curve_y, MS_U8 *f_curve_node);

MS_U8 IQ_UTILITY_SelectKSRangeIndex(MS_U32 iso, MS_S32 *KS_Curve_node);

#endif
