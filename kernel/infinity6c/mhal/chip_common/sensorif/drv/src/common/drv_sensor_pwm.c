#include "cam_os_wrapper.h"
#include "../../inc/drv_sensor_pwm.h"

extern s32 WritePWMConfig(u16 PWM_Device, VIFCamPwmState_t *PwmState);
extern s32 WritePWMDuty(u16 PWM_Device, u64 duty);
extern s32 WritePWMPeriod(u16 PWM_Device, u64 Period);
extern s32 WritePWMOnoff(u16 PWM_Device, bool enabled);

s32 DrvSensorPWMDuty(u16 PWM_Device, u64 duty);
s32 DrvSensorPWMPeriod(u16 PWM_Device, u64 Period);
s32 DrvSensorPWMOnOff(u16 PWM_Device, bool enable);

s32 DrvSensorPWMConfig(u16 PWM_Device, VIFCamPwmState_t *PwmState)
{
    WritePWMConfig(PWM_Device, PwmState);
    return 0;
}

s32 DrvSensorPWMDuty(u16 PWM_Device, u64 duty)
{
    WritePWMDuty(PWM_Device, duty);
    return 0;
}

s32 DrvSensorPWMPeriod(u16 PWM_Device, u64 Period)
{
    WritePWMPeriod(PWM_Device, Period);
    return 0;
}

s32 DrvSensorPWMOnOff(u16 PWM_Device, bool enable)
{
    WritePWMOnoff(PWM_Device, enable);
    return 0;
}
