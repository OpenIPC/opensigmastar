#ifndef _IQ_UTILITY_H_
#define _IQ_UTILITY_H_

#include "ispalgo_types.h"

typedef enum
{
    OP_TYP_AUTO,
    OP_TYP_MANUAL,
    OP_TYP_MODE_MAX,
} OP_TYPE;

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

MS_S32 Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);
MS_S32 Interp_LUT_P(INTP_LUT_P strLUT, MS_S32 XX);

MS_U64 InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX);

MS_S32 Interp_LUT(INTP_LUT strLUT, MS_S32 XX);

int compare(const void *a, const void *b);

#endif
