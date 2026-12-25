#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_I2C_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_I2C_H_

#include "../../../../../interface/include/sensor/sensor_i2c_api.h"
#include "../../../../common/hal_common/mhal_common.h"

MS_S32 DRV_SENSOR_I2C_Attach(MS_U32 nCamID, i2c_handle_t *i2c_bus);

#endif
