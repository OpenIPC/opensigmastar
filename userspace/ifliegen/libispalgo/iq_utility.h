#ifndef _IQ_UTILITY_H_
#define _IQ_UTILITY_H_


#include "ispalgo_types.h"

typedef enum
{
    E_OP_TYP_AUTO = 0,
    E_OP_TYP_MANUAL = 1,
    E_OP_TYP_MODE_MAX = 2,
} OP_TYPE;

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
MS_S32 IQ_UTILITY_InterpIq(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);
MS_U64 IQ_UTILITY_InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX);
MS_S32 IQ_UTILITY_InterpLut(INTP_LUT strLUT, MS_S32 XX);
MS_S32 IQ_UTILITY_InterpLutP(INTP_LUT_P strLUT, MS_S32 XX);
int IQ_UTILITY_Compare(const void *a, const void *b);
MS_U32 IQ_UTILITY_CalcStdevPower(MS_U16 *Ratio, MS_U8 size, MS_U16 average);
MS_U16 IQ_UTILITY_GetColorRatio(MS_U16 *Ratio, MS_U8 size, MS_U8 UniformRow, char *ratioPrint, MS_U32 *Diff);
void IQ_UTILITY_CheckShadingInit(IQ_AUTOSHADING_CTRL *ALSC_adj, MS_BOOL reset);
MS_U16 IQ_UTILITY_GetUniformRowsAverage(IQ_AUTOSHADING *S_H, IQ_AUTOSHADING *S_V, MS_U8 *Uniformlinecheck, MS_U8 num, MS_BOOL print, IQ_AUTOSHADING_FITTING *UlineRatio);
MS_U8 IQ_UTILITY_ChkShadPerformance(ISPAESample1_t *tAvgs, IQ_AUTOSHADING *R_V, IQ_AUTOSHADING *B_V, IQ_AUTOSHADING *R_H, IQ_AUTOSHADING *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH, IQ_AUTOSHADING_FITTING *UlineRatio);
MS_S32 IQ_UTILITY_InterpLutIq(INTP_LUT_IQ strLUT, MS_S32 XX);
MS_S32 IQ_UTILITY_InterpLutIqP(INTP_LUT_IQ_P strLUT, MS_S32 XX);
MS_S32 IQ_UTILITY_Exp(MS_S32 a, MS_S32 b);
MS_S32 IQ_UTILITY_Int2TwoComp(MS_S32 in, MS_S32 range);
MS_S32 IQ_UTILITY_TwoComp2Int(MS_S32 in, MS_S32 range);
MS_S64 IQ_UTILITY_RoundRSl(MS_S64 indata, MS_U32 n);
MS_S32 IQ_UTILITY_TwosComplementToInter(MS_S32 in);
MS_S32 IQ_UTILITY_IntertoTwosComplement(MS_S32 in);
MS_U32 IQ_UTILITY_IqParaInter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
MS_U32 IQ_UTILITY_IqParaInterS(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_S32 yinL, MS_S32 yinR);
void **IQ_UTILITY_Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size);
void IQ_UTILITY_Decallocate2dArray(void **ptr);
int IQ_UTILITY_CeilLog2(int val);
MS_S32 IQ_UTILITY_MinMaxNormalizationS32(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax);
MS_U64 IQ_UTILITY_MinMaxNormalizationU64(MS_U64 inValue, MS_U64 inXMin, MS_U64 inXMax, MS_U64 outYMin, MS_U64 outYMax);
MS_S64 IQ_UTILITY_BezierCurve(MS_S64 p0, MS_S64 p1, MS_S64 p2, MS_S64 t, MS_S64 l, MS_U32 minVal, MS_U32 maxVal);
MS_U32 IQ_UTILITY_LeadingDetect(MS_U32 input, MS_U8 mbit);
void IQ_UTILITY_FindCurveMinMax(MS_S32 *Input, MS_S16 *IndexMin, MS_S16 *IndexMax);
void IQ_UTILITY_WdrCurve20To16(MS_S32 *Input, MS_S32 *f_curve_y, MS_U8 *f_curve_x_node);
void IQ_UTILITY_WdrInverseDeGammaTo16(MS_S32 *Input, MS_U32 *LinearCurve);
void IQ_UTILITY_GenerateWdrCurve(MS_S32 *Input, MS_S32 *Output, MS_S32 *f_curve_y, MS_U8 *f_curve_node);
MS_U8 IQ_UTILITY_SelectKSRangeIndex(MS_U32 iso, MS_S32 *KS_Curve_node);

#endif
