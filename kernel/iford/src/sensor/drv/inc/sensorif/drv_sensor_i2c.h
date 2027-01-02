#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_I2C_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_I2C_H_

#include "sensor/sensor_i2c_api.h"
#include "mhal_common.h"

MS_S32 DRV_SENSOR_I2C_Attach(MS_U32 nCamID, i2c_handle_t *i2c_bus);

#endif
