#ifndef _IMPL_VENC_HAL_COMMON_DRV_JPE_SSTAR_V3_INC_DRV_JPE_RC_UTIL_H_
#define _IMPL_VENC_HAL_COMMON_DRV_JPE_SSTAR_V3_INC_DRV_JPE_RC_UTIL_H_

#include "../../../../hal/common/inc/mhve_def.h"

typedef struct
{
    int16 sig;
    int16 exp;
} JPE_FLOAT_T;

JPE_FLOAT_T DrvJpeRcUtilFinit(int32 s32Sig, int32 s32Exp);

JPE_FLOAT_T DrvJpeRcUtilFloatAdd(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

JPE_FLOAT_T DrvJpeRcUtilFloatSub(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

JPE_FLOAT_T DrvJpeRcUtilFloatMul(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

JPE_FLOAT_T DrvJpeRcUtilFloatDiv(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

JPE_FLOAT_T DrvJpeRcUtilFloatLog2(JPE_FLOAT_T stFloatX);

JPE_FLOAT_T DrvJpeRcUtilFloatPower2(JPE_FLOAT_T x);

int32 DrvJpeRcUtilFloatInt(JPE_FLOAT_T stFloatX);

JPE_FLOAT_T DrvJpeRcUtilFloatMinMax(JPE_FLOAT_T stMin, JPE_FLOAT_T stMax, JPE_FLOAT_T stFloatX);

#endif
