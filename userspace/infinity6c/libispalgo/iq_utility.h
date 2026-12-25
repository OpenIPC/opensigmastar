#ifndef _IQ_UTILITY_H_
#define _IQ_UTILITY_H_

#include "ispalgo_types.h"
#include "sigma_isp_general.h"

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

MS_U64 InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX);

MS_S32 Interp_LUT(INTP_LUT strLUT, MS_S32 XX);

MS_S32 Interp_LUT_P(INTP_LUT_P strLUT, MS_S32 XX);

MS_S32 Interp_LUT_IQ(INTP_LUT_IQ strLUT, MS_S32 XX);


int compare(const void *a, const void *b);

#endif
