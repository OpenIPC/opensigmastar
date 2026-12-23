#ifndef _MHAL_CHIP_COMMON_SENSORIF_HAL_INFINITY6C_INC_HAL_SENSOR_IF_H_
#define _MHAL_CHIP_COMMON_SENSORIF_HAL_INFINITY6C_INC_HAL_SENSOR_IF_H_

#include "../../../../../../driver/SensorDriver/drv/pub/drv_ms_cus_sensor.h"
#include "cam_os_wrapper.h"

s32 HalSensorSetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nI2CMaster, u32 nNumLane);

s32 HalSensorGetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nNumLane);

#endif
