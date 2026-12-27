#ifndef _DRV_JPE_RC_UTIL_H_
#define _DRV_JPE_RC_UTIL_H_


#include "mhve_def.h"

typedef struct
{
    int16 sig;
    int16 exp;
} JPE_FLOAT_T;

JPE_FLOAT_T DRV_JPE_RC_UtilFinit(int32 s32Sig, int32 s32Exp);

JPE_FLOAT_T DRV_JPE_RC_UtilFloatAdd(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

JPE_FLOAT_T DRV_JPE_RC_UtilFloatSub(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

JPE_FLOAT_T DRV_JPE_RC_UtilFloatMul(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

JPE_FLOAT_T DRV_JPE_RC_UtilFloatDiv(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

JPE_FLOAT_T DRV_JPE_RC_UtilFloatLog2(JPE_FLOAT_T stFloatX);

JPE_FLOAT_T DRV_JPE_RC_UtilFloatPower2(JPE_FLOAT_T x);

int32 DRV_JPE_RC_UtilFloatInt(JPE_FLOAT_T stFloatX);

JPE_FLOAT_T DRV_JPE_RC_UtilFloatMinMax(JPE_FLOAT_T stMin, JPE_FLOAT_T stMax, JPE_FLOAT_T stFloatX);

#endif
