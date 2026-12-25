#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "../../../inc/csi/drv_csi.h"
#include "../../../inc/csi/drv_csi_os.h"
#include "../../../inc/csi/csi_log.h"
#include "../../../../hal/pub/hal_csi_pub.h"
#include "../../../../hal/chip/ifado/inc/hal_csi.h"

#define CSI_CLK_TYPE_NUM 3

struct CsiClkHandler_s
{
    void *tClkGen[CSI_CLK_TYPE_NUM];
    u32 u32Enabled;
};

typedef struct CsiClkHandler_s CsiClkHandler_t;

CsiClkHandler_t gCsiClkkHandler[CSI_PAD_NUM];

u32 g_u32CsiPreClkRate[CSI_PAD_NUM];

s32 DRV_CSI_ClkInit(u32 u32SnrClkId)
{
    void *dev = csi_module_get_dev();
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        gCsiClkkHandler[u32SnrClkId].tClkGen[i] = sstar_clk_get(dev, u32SnrClkId * CSI_CLK_TYPE_NUM + i);
        if (!gCsiClkkHandler[u32SnrClkId].tClkGen[i])
            CamOsPrintf("[%s](%d) CSI clock clkid:%d type:%d register fail!!\n", __FUNCTION__, 47, u32SnrClkId, i);
    }

    return 0;
}

s32 DRV_CSI_ClkSetRate(u32 u32SnrClkId, u32 u32Rate)
{
    u32 i;
    u32 u32RoundRate;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (!gCsiClkkHandler[u32SnrClkId].tClkGen[i])
        {
            CSI_MSG(CSI_LOG_ERR, "[%s](%d) clk handler clkId:%u type:%d not register \n", __FUNCTION__, 69, u32SnrClkId, i);
            return -1;
        }

        if (!sstar_clk_is_enabled(gCsiClkkHandler[u32SnrClkId].tClkGen[i]))
        {
            if (g_u32CsiPreClkRate[u32SnrClkId])
                u32Rate = g_u32CsiPreClkRate[u32SnrClkId];

            u32RoundRate = sstar_clk_round_rate(gCsiClkkHandler[u32SnrClkId].tClkGen[i], u32Rate);
            if (sstar_clk_set_rate(gCsiClkkHandler[u32SnrClkId].tClkGen[i], u32RoundRate))
                CSI_MSG(CSI_LOG_ERR, "[%s](%d) CsiClk set rate fail clkId:%u type:%d rate:%u!\n", __FUNCTION__, 82, u32SnrClkId, i, u32Rate);

            if (i == 0)
                CSI_MSG(CSI_LOG_ERR, "\n\n\n Csi%d clk-->%u \n", u32SnrClkId, u32RoundRate);
        }
        else
        {
            CSI_MSG(CSI_LOG_ERR, "[%s](%d) CsiClk is enabled, skip set rate fail clkId:%u type:%d rate:%u!\n", __FUNCTION__, 92, u32SnrClkId, i, u32Rate);
        }
    }

    return 0;
}

s32 DRV_CSI_ClkGetRate(u32 u32SnrClkId, u32 *u32Rate)
{
    u32 au32Rate[CSI_CLK_TYPE_NUM];
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (!gCsiClkkHandler[u32SnrClkId].tClkGen[i])
        {
            CSI_MSG(CSI_LOG_ERR, "[%s](%d) clk handler pad:%u type:%d not register \n", __FUNCTION__, 113, u32SnrClkId, i);
            return -1;
        }

        au32Rate[i] = sstar_clk_get_rate(gCsiClkkHandler[u32SnrClkId].tClkGen[i]);
    }

    *u32Rate = au32Rate[0];

    return 0;
}

s32 DRV_CSI_CLKGetCurrentIdx(u32 u32SnrClkId)
{
    u32 i;
    u32 u32ParentNum;
    u32 u32CurRate;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    u32ParentNum = sstar_clk_get_num_parents(gCsiClkkHandler[u32SnrClkId].tClkGen[0]);
    u32CurRate = sstar_clk_get_rate(sstar_clk_get_parent(gCsiClkkHandler[u32SnrClkId].tClkGen[0]));

    for (i = 0; i < u32ParentNum; i++)
    {
        if (sstar_clk_get_rate(sstar_clk_get_parent_by_index(gCsiClkkHandler[u32SnrClkId].tClkGen[0], i)) == u32CurRate)
            return i;
    }

    CSI_MSG(CSI_LOG_ERR, "[%s] Can't find clock idx\n", __FUNCTION__);

    return -1;
}

u32 DRV_CSI_CLK_GetRateByIdx(u32 u32SnrClkId, u32 idx)
{
    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    if (idx >= sstar_clk_get_num_parents(gCsiClkkHandler[u32SnrClkId].tClkGen[0]))
        return 0;

    return sstar_clk_get_rate(sstar_clk_get_parent_by_index(gCsiClkkHandler[u32SnrClkId].tClkGen[0], idx));
}

u32 DRV_CSI_CLK_GetClkDfs(u32 u32SnrClkId, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator)
{
    if (u32SnrClkId >= CSI_PAD_NUM || !gCsiClkkHandler[u32SnrClkId].tClkGen[0])
        return 0;

    sstar_clk_get_dfs_config(gCsiClkkHandler[u32SnrClkId].tClkGen[0], u8ExtClkNumerator, u8ExtClkDenominator);

    return sstar_clk_get_rate(sstar_clk_get_parent(gCsiClkkHandler[u32SnrClkId].tClkGen[0]));
}

s32 DRV_CSI_ClkGetNodeRate(u32 u32SnrClkId, u32 *pu32Rate)
{
    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    if (!gCsiClkkHandler[u32SnrClkId].tClkGen[0])
    {
        CSI_MSG(CSI_LOG_ERR, "[%s](%d) clk handler pad:%u not register \n", __FUNCTION__, 203, u32SnrClkId);
        *pu32Rate = 0;
        return -1;
    }

    *pu32Rate = sstar_clk_get_rate(gCsiClkkHandler[u32SnrClkId].tClkGen[0]);

    return 0;
}

s32 DRV_CSI_ClkEnable(u32 u32SnrClkId)
{
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    if (gCsiClkkHandler[u32SnrClkId].u32Enabled)
        return 0;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (!gCsiClkkHandler[u32SnrClkId].tClkGen[i])
        {
            CSI_MSG(CSI_LOG_ERR, "[%s](%d) clk handler clkId:%u type:%d not register \n", __FUNCTION__, 231, u32SnrClkId, i);
            break;
        }

        if (sstar_clk_prepare_enable(gCsiClkkHandler[u32SnrClkId].tClkGen[i]))
            break;
    }

    if (i < CSI_CLK_TYPE_NUM)
    {
        while (i--)
            sstar_clk_disable_unprepare(gCsiClkkHandler[u32SnrClkId].tClkGen[i]);
        return -1;
    }

    gCsiClkkHandler[u32SnrClkId].u32Enabled = 1;
    CSI_MSG(CSI_LOG_ERR, "[%s](%d) enable CSI ClkId:%u ! \n", __FUNCTION__, 239, u32SnrClkId);

    return 0;
}

s32 DRV_CSI_ClkDisable(u32 u32SnrClkId)
{
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (gCsiClkkHandler[u32SnrClkId].u32Enabled)
            sstar_clk_disable_unprepare(gCsiClkkHandler[u32SnrClkId].tClkGen[i]);
    }

    gCsiClkkHandler[u32SnrClkId].u32Enabled = 0;

    return 0;
}

void DRV_CSI_ClkDeInit(u32 u32SnrClkId)
{
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (gCsiClkkHandler[u32SnrClkId].tClkGen[i])
            sstar_clk_put(gCsiClkkHandler[u32SnrClkId].tClkGen[i]);
        gCsiClkkHandler[u32SnrClkId].tClkGen[i] = NULL;
    }
}

void DRV_CSI_SetClkPreRate(u32 usmipi_pad, u32 clk)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return;

    g_u32CsiPreClkRate[usmipi_pad] = clk;
}

u32 DRV_CSI_GetClkPreRate(u32 usmipi_pad)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return 0;

    return g_u32CsiPreClkRate[usmipi_pad];
}

int DRV_CSI_SetClkRate(u32 usmipi_pad, u32 clk)
{
    u32 u32ClkId;

    if (!clk)
        return 0;

    if (HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId) == -2)
        return 0;

    DRV_CSI_ClkSetRate(u32ClkId, clk);

    return 0;
}

u32 DRV_CSI_GetRateByIdx(u32 usmipi_pad, u32 idx)
{
    u32 u32ClkId;

    if (HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId) == -2)
        return 0;

    return DRV_CSI_CLK_GetRateByIdx(u32ClkId, idx);
}

u32 DRV_CSI_GetClkDfs(u32 usmipi_pad, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator)
{
    u32 u32ClkId;

    if (HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId) == -2)
        return 0;

    return DRV_CSI_CLK_GetClkDfs(u32ClkId, u8ExtClkNumerator, u8ExtClkDenominator);
}

int DRV_CSI_GetClkRate(u32 usmipi_pad, u32 *pclk, void *m)
{
    u32 u32ClkId;

    if (!pclk)
        return 0;

    if (HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId) == -2)
        return 0;

    return DRV_CSI_ClkGetNodeRate(u32ClkId, pclk);
}
