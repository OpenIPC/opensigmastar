#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "hal_sensor_if_pub.h"
#include "drv_sensor_if.h"
#include "drv_sensor_os.h"
#include "sensorif_log.h"
#include "sensor_macros.h"

#define SNR_CLK_HANDLER_NUM 2

typedef struct
{
    u32 u32Enable;
    u32 u32CurRate;
    u32 u32CurClkID;
    u32 u32ClkMax;
    void *tClkGen;
} ClkHandler_t;

ClkHandler_t g_snrClkHandler[SNR_CLK_HANDLER_NUM];

s32 DRV_SENSOR_ClkInit(u32 u32ClkHanlerID)
{
    g_snrClkHandler[u32ClkHanlerID].tClkGen = drv_clk_get(DRV_SENSOR_IfModuleGetDev(), u32ClkHanlerID);
    if (!g_snrClkHandler[u32ClkHanlerID].tClkGen)
    {
        SNR_LOG(SNR_LOG_ERR, "SNR get clk handler [%u] fail!\n", u32ClkHanlerID);
        return -1;
    }

    g_snrClkHandler[u32ClkHanlerID].u32CurRate = 0;
    g_snrClkHandler[u32ClkHanlerID].u32CurClkID = 0;
    g_snrClkHandler[u32ClkHanlerID].u32ClkMax = HAL_SENSOR_GetMclkMax(u32ClkHanlerID);

    return 0;
}

s32 DRV_SENSOR_ClkEnable(u32 u32ClkHanlerID)
{
    if (g_snrClkHandler[u32ClkHanlerID].u32Enable)
        return 0;

    if (!g_snrClkHandler[u32ClkHanlerID].tClkGen)
    {
        SNR_LOG(SNR_LOG_ERR, "Clk handler %u not register!\n", u32ClkHanlerID);
        return -1;
    }

    if (drv_clk_prepare_enable(g_snrClkHandler[u32ClkHanlerID].tClkGen))
    {
        SNR_LOG(SNR_LOG_ERR, "Fail to enable Clk %u!\n", u32ClkHanlerID);
        return -1;
    }

    g_snrClkHandler[u32ClkHanlerID].u32Enable = 1;

    return 0;
}

s32 DRV_SENSOR_ClkDisable(u32 u32ClkHanlerID)
{
    if (g_snrClkHandler[u32ClkHanlerID].u32Enable)
        drv_clk_disable_unprepare(g_snrClkHandler[u32ClkHanlerID].tClkGen);

    g_snrClkHandler[u32ClkHanlerID].u32Enable = 0;

    return 0;
}

s32 DRV_SENSOR_ClkSetRate(u32 u32ClkHanlerID, u32 u32Rate)
{
    if (!g_snrClkHandler[u32ClkHanlerID].u32Enable)
    {
        SNR_LOG(SNR_LOG_ERR, "Clk:%u  not enable!\n", u32ClkHanlerID);
        return -1;
    }

    if (drv_clk_set_rate(g_snrClkHandler[u32ClkHanlerID].tClkGen, u32Rate))
    {
        SNR_LOG(SNR_LOG_ERR, "SNR_FAIL to set_rate Clk:%u rate:%u!\n", u32ClkHanlerID, u32Rate);
        return -1;
    }

    g_snrClkHandler[u32ClkHanlerID].u32CurRate = u32Rate;

    return 0;
}

s32 DRV_SENSOR_ClkDeInit(void)
{
    int i;

    for (i = 0; i < SNR_CLK_HANDLER_NUM; i++)
    {
        DRV_SENSOR_ClkDisable(i);
        drv_clk_put(g_snrClkHandler[i].tClkGen);
        g_snrClkHandler[i].tClkGen = NULL;
        g_snrClkHandler[i].u32CurRate = 0;
        g_snrClkHandler[i].u32CurClkID = 0;
        g_snrClkHandler[i].u32ClkMax = 0;
    }

    return 0;
}
