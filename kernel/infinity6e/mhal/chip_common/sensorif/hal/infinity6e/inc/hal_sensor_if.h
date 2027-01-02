#ifndef _CHIP_COMMON_SENSORIF_HAL_INFINITY6E_INC_HAL_SENSOR_IF_H_
#define _CHIP_COMMON_SENSORIF_HAL_INFINITY6E_INC_HAL_SENSOR_IF_H_

#include "cam_os_wrapper.h"

s32 HalSensorSetI2CMaster(u32 nGroup, u32 nI2CMaster);

s32 HalSensorGetI2CMaster(u32 nGroup);

#endif
