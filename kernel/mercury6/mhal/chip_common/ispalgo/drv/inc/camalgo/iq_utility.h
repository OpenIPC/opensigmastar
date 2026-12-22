#ifndef _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_IQ_UTILITY_H_
#define _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_IQ_UTILITY_H_

#include "../../common/ispalgo_types.h"

typedef enum
{
    IQ_OFF = 0,
    IQ_ON = 1,
} IQ_EN;

typedef enum
{
    OP_TYP_AUTO = 0,
    OP_TYP_MANUAL = 1,
    OP_TYP_MODE_MAX = 2,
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

typedef enum ALSCAdjState
{
    SHADING_CHK = 0,
    COMPLEX_PAUSE = 1,
    COMPLEX_WATCH = 2,
    STABLE_PAUSE = 3,
    STABLE_WATCH = 4,
    NO_IMPROVE_PAUSE = 5,
    STATE_ERR = 6,
    STATE_TESTING = 7,
} ALSCAdjState;

typedef struct
{
    MS_U8 r;
    MS_U8 g;
    MS_U8 b;
    MS_U8 y;
} ISPAESample1_t;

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

void Check_Shading_Init(IQ_autoshading_ctrl *ALSC_adj, MS_BOOL reset);

MS_U8 Check_Shading_Performance(ISPAESample1_t *tAvgs, IQ_autoshading *R_V, IQ_autoshading *B_V, IQ_autoshading *R_H, IQ_autoshading *B_H, MS_U16 *RCurr, MS_U16 *BCurr, MS_U16 ComplexTH, MS_U8 SearchRange, MS_U8 DebugLevel, MS_U32 framecount, MS_U8 UniformLineTH);

MS_S32 Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);

MS_U64 InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX);

MS_S32 Interp_LUT(INTP_LUT strLUT, MS_S32 XX);

MS_S32 Interp_LUT_IQ(INTP_LUT_IQ strLUT, MS_S32 XX);

MS_S32 _exp(MS_S32 a, MS_S32 b);

MS_S32 TwoComp2Int(MS_S32 in, MS_S32 range);

MS_S64 roundRSl(MS_S64 indata, MS_U32 n);

MS_S32 interto_twos_complement(MS_S32 in);

MS_U32 IQ_para_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);

void **Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size);

void Decallocate2dArray(void **ptr);

int compare(const void *a, const void *b);

#endif
