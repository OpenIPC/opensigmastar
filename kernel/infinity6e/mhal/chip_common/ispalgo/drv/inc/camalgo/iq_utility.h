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

MS_S32 Interp(MS_S32 X1, MS_S32 X2, MS_S32 Y1, MS_S32 Y2, MS_S32 XX);

MS_S32 Interp_LUT_P(INTP_LUT_P strLUT, MS_S32 XX);
MS_S32 Interp_LUT(INTP_LUT strLUT, MS_S32 XX);

MS_S32 Interp_LUT_IQ(INTP_LUT_IQ strLUT, MS_S32 XX);

MS_S32 Interp_LUT_IQ_P(INTP_LUT_IQ_P strLUT, MS_S32 XX);

MS_S32 _exp(MS_S32 a, MS_S32 b);

MS_S32 TwoComp2Int(MS_S32 in, MS_S32 range);

MS_S64 roundRSl(MS_S64 indata, MS_U32 n);

MS_S32 interto_twos_complement(MS_S32 in);

MS_U32 IQ_para_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);

void **Callocate2dArray(MS_U32 h, MS_U32 w, MS_U32 size);

void Decallocate2dArray(void **ptr);

#endif
