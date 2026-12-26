#include "drv_sensor_pwm.h"
#include "cam_os_wrapper.h"
#include "drv_pwm.h"
#include "sensor_macros.h"

#define SNR_PWM_NUM 4

typedef struct
{
    u8 pwm_id;
    u8 pwm_pol;
} SnrPwmAttr_t;

typedef struct
{
    u8 enable_count;
    u8 pwm_cnt;
    u32 pwm_id_mask;
    void *pwm_handle[SNR_PWM_NUM];
    SnrPwmAttr_t snr_pwm_attr[SNR_PWM_NUM];
    u32 fpsx1000;
    CamOsMutex_t pwmMutex;
} SnrPwmCtx_t;

SnrPwmCtx_t g_stSnrPwmCtx;

s32 DRV_SENSOR_MulSnrRTSetPwmCount(u32 uPwmCount)
{
    if (uPwmCount == 0 || uPwmCount > SNR_PWM_NUM)
        return -1;

    g_stSnrPwmCtx.pwm_cnt = uPwmCount;

    return 0;
}

s32 DRV_SENSOR_MulSnrRTSetPwmPin(u32 hndId, u8 PwmId, u8 PwmPol)
{
    void *handle = NULL;

    handle = drv_pwm_common_request(PwmId);
    if (!handle)
        return -1;

    g_stSnrPwmCtx.pwm_handle[hndId] = handle;
    g_stSnrPwmCtx.snr_pwm_attr[hndId].pwm_id = PwmId;
    g_stSnrPwmCtx.snr_pwm_attr[hndId].pwm_pol = PwmPol;
    g_stSnrPwmCtx.pwm_id_mask |= 1 << PwmId;

    return 0;
}

static int _DRV_SENSOR_MulSnrRTPwmReady(void)
{
    u32 idx;

    if (g_stSnrPwmCtx.pwm_cnt == 0 || g_stSnrPwmCtx.fpsx1000 == 0)
        return 0;

    for (idx = 0; idx < g_stSnrPwmCtx.pwm_cnt; idx++)
    {
        if (!g_stSnrPwmCtx.pwm_handle[idx])
            return 0;
    }

    return 1;
}

static void _DRV_SENSOR_DualSnrRTPwmEnable(void)
{
    u32 period;
    u32 duty;
    struct pwm_common_state pwmState = {0};

    period = 1000000000000ULL / g_stSnrPwmCtx.fpsx1000;
    duty = period / 2;

    pwmState.period = period;
    pwmState.duty = duty;
    pwmState.polarity = g_stSnrPwmCtx.snr_pwm_attr[0].pwm_pol;
    pwmState.enabled = 1;
    drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[0], COMMON_PWM_ALL, &pwmState);
}

s32 DRV_SENSOR_MulSnrRTConfigPwm(u32 snrId, u32 fps)
{
    if (fps <= 1000)
        fps *= 1000;

    if (!fps)
        return -1;

    g_stSnrPwmCtx.fpsx1000 = fps;

    if (g_stSnrPwmCtx.enable_count)
    {
        if (g_stSnrPwmCtx.pwm_cnt == 1 && _DRV_SENSOR_MulSnrRTPwmReady())
            _DRV_SENSOR_DualSnrRTPwmEnable();
    }

    return 0;
}

s32 DRV_SENSOR_MulSnrRTPwmEnable(u32 snrId)
{
    s32 ret = 0;
    struct pwm_common_state pwmState;
    u32 period, duty, targetFps;

    CamOsMutexLock(&g_stSnrPwmCtx.pwmMutex);

    g_stSnrPwmCtx.enable_count++;
    if (g_stSnrPwmCtx.enable_count != 1)
        goto EXIT;

    if (!_DRV_SENSOR_MulSnrRTPwmReady())
    {
        ret = -1;
        goto EXIT;
    }

    if (g_stSnrPwmCtx.pwm_cnt == 1)
    {
        _DRV_SENSOR_DualSnrRTPwmEnable();
    }
    else if (g_stSnrPwmCtx.pwm_cnt == 3)
    {
        targetFps = g_stSnrPwmCtx.fpsx1000;
        period = 1000000000000ULL / targetFps;
        duty = period / 3;

        pwmState.period = period;
        pwmState.duty = duty;
        pwmState.polarity = g_stSnrPwmCtx.snr_pwm_attr[0].pwm_pol;
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[0], COMMON_PWM_PERIOD, &pwmState);
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[0], COMMON_PWM_DUTY, &pwmState);
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[0], COMMON_PWM_POLAR, &pwmState);

        pwmState.period = duty * 2;
        pwmState.duty = duty * 2;
        pwmState.polarity = g_stSnrPwmCtx.snr_pwm_attr[1].pwm_pol;
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[1], COMMON_PWM_PERIOD, &pwmState);
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[1], COMMON_PWM_DUTY, &pwmState);
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[1], COMMON_PWM_POLAR, &pwmState);

        pwmState.period = period;
        pwmState.duty = duty * 2;
        pwmState.polarity = g_stSnrPwmCtx.snr_pwm_attr[2].pwm_pol;
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[2], COMMON_PWM_PERIOD, &pwmState);
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[2], COMMON_PWM_DUTY, &pwmState);
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[2], COMMON_PWM_POLAR, &pwmState);

        pwmState.enabled = 1;
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[1], COMMON_PWM_SYNC_ONOFF, &pwmState);

        pwmState.period = period;
        pwmState.duty = duty * 2;
        pwmState.polarity = g_stSnrPwmCtx.snr_pwm_attr[1].pwm_pol;
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[1], COMMON_PWM_PERIOD, &pwmState);
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[1], COMMON_PWM_DUTY, &pwmState);
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[1], COMMON_PWM_POLAR, &pwmState);
    }

EXIT:
    CamOsMutexUnlock(&g_stSnrPwmCtx.pwmMutex);

    return ret;
}

s32 DRV_SENSOR_MulSnrRTPwmDisable(u32 snrId)
{
    struct pwm_common_state pwmState;
    s32 ret = 0;

    CamOsMutexLock(&g_stSnrPwmCtx.pwmMutex);

    if (g_stSnrPwmCtx.enable_count == 0)
        goto EXIT;

    g_stSnrPwmCtx.enable_count--;
    if (g_stSnrPwmCtx.enable_count != 0)
        goto EXIT;

    if (!_DRV_SENSOR_MulSnrRTPwmReady() || snrId >= SNR_PWM_NUM)
        goto EXIT;

    pwmState.enabled = 0;

    if (g_stSnrPwmCtx.pwm_cnt == 1)
    {
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[0], COMMON_PWM_ONOFF, &pwmState);
    }
    else if (g_stSnrPwmCtx.pwm_cnt == 3)
    {
        drv_pwm_common_config(g_stSnrPwmCtx.pwm_handle[snrId], COMMON_PWM_SYNC_ONOFF, &pwmState);
    }

EXIT:
    CamOsMutexUnlock(&g_stSnrPwmCtx.pwmMutex);

    return ret;
}

s32 DRV_SENSOR_MulSnrRTPwmInit(void)
{
    s32 idx;

    CamOsMemset(&g_stSnrPwmCtx, 0, sizeof(g_stSnrPwmCtx));

    for (idx = 0; idx < SNR_PWM_NUM; idx++)
    {
        g_stSnrPwmCtx.snr_pwm_attr[idx].pwm_id = 0xff;
        g_stSnrPwmCtx.snr_pwm_attr[idx].pwm_pol = 0xff;
        g_stSnrPwmCtx.pwm_handle[idx] = NULL;
    }

    CamOsMutexInit(&g_stSnrPwmCtx.pwmMutex);

    return 0;
}

s32 DRV_SENSOR_MulSnrRTPwmDeInit(void)
{
    s32 idx;

    CamOsMutexDestroy(&g_stSnrPwmCtx.pwmMutex);

    for (idx = 0; idx < SNR_PWM_NUM; idx++)
    {
        if (g_stSnrPwmCtx.pwm_handle[idx])
        {
            drv_pwm_common_free(g_stSnrPwmCtx.pwm_handle[idx]);
            g_stSnrPwmCtx.pwm_handle[idx] = NULL;
        }
    }

    CamOsMemset(&g_stSnrPwmCtx, 0, sizeof(g_stSnrPwmCtx));

    return 0;
}
