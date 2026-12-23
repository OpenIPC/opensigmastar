#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSOR_PWM_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSOR_PWM_H_

#include "cam_os_wrapper.h"
#include <linux/types.h>

struct VIF_CamPwmState_s
{
    u64 duty;
    u64 period;
    bool enabled;
    u8 polarity;
};

typedef struct VIF_CamPwmState_s VIFCamPwmState_t;

s32 DrvSensorPWMConfig(u16 PWM_Device, VIFCamPwmState_t *PwmState);

#endif
