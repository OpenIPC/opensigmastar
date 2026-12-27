#ifndef _DRV_SENSOR_PWM_H_
#define _DRV_SENSOR_PWM_H_


#include "cam_os_wrapper.h"

s32 DRV_SENSOR_MulSnrRTSetPwmCount(u32 uPwmCount);

s32 DRV_SENSOR_MulSnrRTSetPwmPin(u32 hndId, u8 PwmId, u8 PwmPol);

s32 DRV_SENSOR_MulSnrRTConfigPwm(u32 snrId, u32 fps);

s32 DRV_SENSOR_MulSnrRTPwmEnable(u32 snrId);

s32 DRV_SENSOR_MulSnrRTPwmDisable(u32 snrId);

s32 DRV_SENSOR_MulSnrRTPwmInit(void);

s32 DRV_SENSOR_MulSnrRTPwmDeInit(void);

#endif
