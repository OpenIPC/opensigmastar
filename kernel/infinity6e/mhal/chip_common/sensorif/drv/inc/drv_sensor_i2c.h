#ifndef _CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSOR_I2C_H_
#define _CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSOR_I2C_H_

#include "../../../../sensordriver/sensor_i2c_api.h"
#include "cam_os_wrapper.h"

s32 DrvSensorI2CAttach(u32 nCamID, i2c_handle_t *i2c_bus);

#endif
