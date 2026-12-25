#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "../../../../hal/pub/hal_sensor_if_pub.h"
#include "../../../inc/sensorif/drv_sensor_if.h"
#include "../../../inc/sensorif/drv_sensor_os.h"
#include "../../../inc/sensorif/sensorif_log.h"

#define SNR_CLK_HANDLER_NUM 2

struct ClkHandler_s
{
    u32 u32Enable;
    u32 u32CurRate;
    u32 u32CurClkID;
    u32 u32ClkMax;
    void *tClkGen;
};

static struct ClkHandler_s gSnrClkHandler[SNR_CLK_HANDLER_NUM];

s32 DRV_SENSOR_ClkInit(u32 u32ClkHanlerID)
{
    gSnrClkHandler[u32ClkHanlerID].tClkGen = sstar_clk_get(sensorif_module_get_dev(), u32ClkHanlerID);
    if (!gSnrClkHandler[u32ClkHanlerID].tClkGen)
    {
        SNR_LOG(SNR_LOG_ERR, "SNR get clk handler [%u] fail!\n", u32ClkHanlerID);
        return -1;
    }

    gSnrClkHandler[u32ClkHanlerID].u32CurRate = 0;
    gSnrClkHandler[u32ClkHanlerID].u32CurClkID = 0;
    gSnrClkHandler[u32ClkHanlerID].u32ClkMax = HalSnrGetMclkMax(u32ClkHanlerID);
    SNR_LOG(SNR_LOG_MSG, "Clk handler:%u u32ClkMax:%u\n", u32ClkHanlerID, HalSnrGetMclkMax(u32ClkHanlerID));

    return 0;
}

s32 DRV_SENSOR_ClkEnable(u32 u32ClkHanlerID)
{
    if (gSnrClkHandler[u32ClkHanlerID].u32Enable)
    {
        SNR_LOG(SNR_LOG_MSG, "Clk handler %u enable!\n", u32ClkHanlerID);
        return 0;
    }

    if (!gSnrClkHandler[u32ClkHanlerID].tClkGen)
    {
        SNR_LOG(SNR_LOG_ERR, "Clk handler %u not register!\n", u32ClkHanlerID);
        return -1;
    }

    if (sstar_clk_prepare_enable(gSnrClkHandler[u32ClkHanlerID].tClkGen))
    {
        SNR_LOG(SNR_LOG_ERR, "Fail to enable Clk %u!\n", u32ClkHanlerID);
        return -1;
    }

    gSnrClkHandler[u32ClkHanlerID].u32Enable = 1;

    return 0;
}

s32 DRV_SENSOR_ClkDisable(u32 u32ClkHanlerID)
{
    if (gSnrClkHandler[u32ClkHanlerID].u32Enable)
        sstar_clk_disable_unprepare(gSnrClkHandler[u32ClkHanlerID].tClkGen);

    gSnrClkHandler[u32ClkHanlerID].u32Enable = 0;
    SNR_LOG(SNR_LOG_DBG, "disable Clk %u!\n", u32ClkHanlerID);

    return 0;
}

s32 DRV_SENSOR_ClkSetRate(u32 u32ClkHanlerID, u32 u32Rate)
{
    if (!gSnrClkHandler[u32ClkHanlerID].u32Enable)
    {
        SNR_LOG(SNR_LOG_ERR, "Clk:%u  not enable!\n", u32ClkHanlerID);
        return -1;
    }

    if (sstar_clk_set_rate(gSnrClkHandler[u32ClkHanlerID].tClkGen, u32Rate))
    {
        SNR_LOG(SNR_LOG_ERR, "SNR_FAIL to set_rate Clk:%u rate:%u!\n", u32ClkHanlerID, u32Rate);
        return -1;
    }

    if (sstar_clk_get_rate(gSnrClkHandler[u32ClkHanlerID].tClkGen) != u32Rate)
        SNR_LOG(SNR_LOG_ERR, "Clk:%u has no rate %u, got %u!\n", u32ClkHanlerID, u32Rate, sstar_clk_get_rate(gSnrClkHandler[u32ClkHanlerID].tClkGen));

    gSnrClkHandler[u32ClkHanlerID].u32CurRate = u32Rate;
    SNR_LOG(SNR_LOG_DBG, "set_rate Clk:%u  rate:%u\n", u32ClkHanlerID, u32Rate);

    return 0;
}

s32 DRV_SENSOR_ClkDeInit(void)
{
    int i;

    for (i = 0; i < SNR_CLK_HANDLER_NUM; i++)
    {
        DRV_SENSOR_ClkDisable(i);
        sstar_clk_put(gSnrClkHandler[i].tClkGen);
        gSnrClkHandler[i].tClkGen = NULL;
        gSnrClkHandler[i].u32CurRate = 0;
        gSnrClkHandler[i].u32CurClkID = 0;
        gSnrClkHandler[i].u32ClkMax = 0;
    }

    return 0;
}
