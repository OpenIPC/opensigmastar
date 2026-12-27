#ifndef _DRV_SENSOR_I2C_H_
#define _DRV_SENSOR_I2C_H_

typedef struct _i2c_handle_t i2c_handle_t;

#include "mhal_common.h"

MS_S32 DRV_SENSOR_I2CAttach(MS_U32 nCamID, i2c_handle_t *i2c_bus);

#endif
