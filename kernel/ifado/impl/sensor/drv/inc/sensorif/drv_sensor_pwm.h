#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_PWM_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSOR_PWM_H_

#include "cam_os_wrapper.h"

s32 DRV_SNR_PWM_MulSnrRTPwmInit(void);

s32 DRV_SNR_PWM_MulSnrRTPwmDeInit(void);

s32 DRV_SNR_PWM_MulSnrRTSetPwmPin(u32 nSNRPadID, u32 u32PwmId, u32 u32Polarity);

s32 DRV_SNR_PWM_MulSnrRTSetPwmCount(u32 u32Count);

s32 DRV_SNR_PWM_MulSnrRTConfigPwm(u32 nSNRPadID, u32 u32Fps);

s32 DRV_SNR_PWM_MulSnrRTPwmEnable(u32 nSNRPadID);

s32 DRV_SNR_PWM_MulSnrRTPwmDisable(u32 nSNRPadID);

#endif
