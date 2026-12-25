#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_SENSOR_DRV_MATH_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_SENSOR_DRV_MATH_H_

#include "cam_os_wrapper.h"

u64 EXT_log_2(u32 value);

u64 intlog10(u32 value);

u64 intpow(u64 base, unsigned int exp);

u64 intsqrt(u64 x);

u64 ufact(u64 n);

u32 round_float(u32 x, u32 piont_offset);

u64 base2_exp_float_pow(u64 x);

#endif
