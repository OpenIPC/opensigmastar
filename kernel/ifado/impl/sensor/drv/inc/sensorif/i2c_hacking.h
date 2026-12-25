#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_I2C_HACKING_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_I2C_HACKING_H_

#include "../../../../../interface/include/sensor/sensor_i2c_api.h"
#include "../../../../common/hal_common/mhal_common.h"
#include "cam_os_wrapper.h"

MS_S32 I2C_HACKING_I2CWriteRegisterPair(s32 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt);

MS_S32 I2C_HACKING_I2CReadRegisterPair(s32 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt);

MS_S32 I2C_HACKING_I2CWriteRegisterBurst(s32 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);

MS_S32 I2C_HACKING_I2CReadRegisterBurst(s32 nr, u16 slaveAddr, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);

#endif
