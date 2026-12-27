#ifndef _I2C_HACKING_H_
#define _I2C_HACKING_H_


#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "sensor_i2c_api.h"

MS_S32 I2C_HACKING_I2CWriteRegisterPair(s32 nr, u16 slaveAddr, u32 speed, u16 reg, u16 value, ISP_I2C_FMT fmt);

MS_S32 I2C_HACKING_I2CReadRegisterPair(s32 nr, u16 slaveAddr, u32 speed, u16 reg, u16 *val, ISP_I2C_FMT fmt);

MS_S32 I2C_HACKING_I2CWriteRegisterBurst(s32 nr, u16 slaveAddr, u32 speed, u16 reg, void *value, s32 len, ISP_I2C_FMT fmt);

MS_S32 I2C_HACKING_I2CReadRegisterBurst(s32 nr, u16 slaveAddr, u32 speed, u16 reg, void *value, u32 len, ISP_I2C_FMT fmt);

#endif
