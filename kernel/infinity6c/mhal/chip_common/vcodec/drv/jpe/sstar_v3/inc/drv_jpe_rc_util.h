#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_JPE_SSTAR_V3_INC_DRV_JPE_RC_UTIL_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_JPE_SSTAR_V3_INC_DRV_JPE_RC_UTIL_H_

#include "../../../../hal/common/inc/mhve_def.h"

typedef struct
{
    int16 sig;
    int16 exp;
} FLOAT_T;

FLOAT_T DrvJpeRcUtilFinit(int32 s32Sig, int32 s32Exp);

FLOAT_T DrvJpeRcUtilFloatAdd(FLOAT_T stFloatX, FLOAT_T stFloatY);

FLOAT_T DrvJpeRcUtilFloatSub(FLOAT_T stFloatX, FLOAT_T stFloatY);

FLOAT_T DrvJpeRcUtilFloatMul(FLOAT_T stFloatX, FLOAT_T stFloatY);

FLOAT_T DrvJpeRcUtilFloatDiv(FLOAT_T stFloatX, FLOAT_T stFloatY);

FLOAT_T DrvJpeRcUtilFloatLog2(FLOAT_T stFloatX);

FLOAT_T DrvJpeRcUtilFloatPower2(FLOAT_T x);

int32 DrvJpeRcUtilFloatInt(FLOAT_T stFloatX);

FLOAT_T DrvJpeRcUtilFloatMinMax(FLOAT_T stMin, FLOAT_T stMax, FLOAT_T stFloatX);

#endif
