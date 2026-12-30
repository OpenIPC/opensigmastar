#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSOR_I2C_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSOR_I2C_H_

#include "../../../../sensordriver/sensor_i2c_api.h"

int DrvSensorI2CAttach(unsigned int nCamID, i2c_handle_t *i2c_bus);

#endif
