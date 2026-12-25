#include "../../../inc/sensorif/drv_sensor_pwm.h"
#include "cam_os_wrapper.h"

struct DrvSnrPwmCtx_s
{
    u8 u8Enable;
    u8 u8PwmCount;
    u32 u32SnrPadMask;
    u32 u32BaseClock;
    u32 u32HiDuty;
    u32 u32LoDuty;
    s32 s32PwmPin;
    s16 s16PwmPin;
    u32 u32Fps;
};

typedef struct DrvSnrPwmCtx_s DrvSnrPwmCtx_t;

DrvSnrPwmCtx_t g_stSnrPwmCtx;

s32 DRV_SNR_PWM_MulSnrRTSetPwmCount(u32 u32Count)
{
    if (u32Count == 0 || u32Count > 3)
        return -1;

    g_stSnrPwmCtx.u8PwmCount = u32Count;

    return 0;
}

s32 DRV_SNR_PWM_MulSnrRTSetPwmPin(u32 nSNRPadID, u32 u32PwmId, u32 u32Polarity)
{
    return -1;
}

s32 DRV_SNR_PWM_MulSnrRTConfigPwm(u32 nSNRPadID, u32 u32Fps)
{
    if (!(g_stSnrPwmCtx.u32SnrPadMask & (1 << nSNRPadID)))
        return -1;

    if (u32Fps <= 1000)
        u32Fps *= 1000;

    if (!u32Fps)
        return -1;

    g_stSnrPwmCtx.u32Fps = u32Fps;

    return 0;
}

s32 DRV_SNR_PWM_MulSnrRTPwmEnable(u32 nSNRPadID)
{
    return -1;
}

s32 DRV_SNR_PWM_MulSnrRTPwmDisable(u32 nSNRPadID)
{
    return DRV_SNR_PWM_MulSnrRTPwmEnable(nSNRPadID);
}

s32 DRV_SNR_PWM_MulSnrRTPwmInit(void)
{
    g_stSnrPwmCtx.u32BaseClock = 0;
    g_stSnrPwmCtx.u32HiDuty = 0;
    g_stSnrPwmCtx.u32LoDuty = 0;
    g_stSnrPwmCtx.s32PwmPin = -1;
    g_stSnrPwmCtx.s16PwmPin = -1;
    g_stSnrPwmCtx.u8Enable = 0;

    return 0;
}

s32 DRV_SNR_PWM_MulSnrRTPwmDeInit(void)
{
    return 0;
}
