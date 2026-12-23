#include "cam_os_wrapper.h"
#include "cam_drv_pwm.h"
#include "../../inc/drv_sensor_pwm.h"

static struct pwm_device *pwm_dev;

s32 WritePWMConfig(u16 PWM_Device, VIFCamPwmState_t *PwmState)
{
    struct CamPwmState tCamPwmState;

    if (pwm_dev)
        CamPwmFree(pwm_dev);
    pwm_dev = CamPwmRequest(PWM_Device, NULL);
    if (!pwm_dev)
    {
        CamOsPrintf("[Error] Pwm device %d config fail\n", PWM_Device);
        return -1;
    }
    tCamPwmState.period = PwmState->period;
    tCamPwmState.duty = PwmState->duty;
    tCamPwmState.polarity = PwmState->polarity;
    tCamPwmState.enabled = PwmState->enabled;
    CamPwmConfig(pwm_dev, 4, &tCamPwmState);
    return 0;
}
EXPORT_SYMBOL(WritePWMConfig);

s32 WritePWMDuty(u16 PWM_Device, u64 duty)
{
    struct CamPwmState tCamPwmState;

    if (pwm_dev)
        CamPwmFree(pwm_dev);
    pwm_dev = CamPwmRequest(PWM_Device, NULL);
    tCamPwmState.duty = duty;
    CamPwmConfig(pwm_dev, 0, &tCamPwmState);
    return 0;
}
EXPORT_SYMBOL(WritePWMDuty);

s32 WritePWMPeriod(u16 PWM_Device, u64 Period)
{
    struct CamPwmState tCamPwmState;

    if (pwm_dev)
        CamPwmFree(pwm_dev);
    pwm_dev = CamPwmRequest(PWM_Device, NULL);
    tCamPwmState.period = Period;
    CamPwmConfig(pwm_dev, 0, &tCamPwmState);
    return 0;
}
EXPORT_SYMBOL(WritePWMPeriod);

s32 WritePWMOnoff(u16 PWM_Device, bool enabled)
{
    struct CamPwmState tCamPwmState;

    if (pwm_dev)
        CamPwmFree(pwm_dev);
    pwm_dev = CamPwmRequest(PWM_Device, NULL);
    tCamPwmState.enabled = enabled;
    CamPwmConfig(pwm_dev, 3, &tCamPwmState);
    return 0;
}
EXPORT_SYMBOL(WritePWMOnoff);
