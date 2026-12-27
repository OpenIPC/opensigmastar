#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_clock.h"
#include "drv_csi.h"
#include "drv_csi_os.h"
#include "csi_log.h"
#include "hal_csi_pub.h"
#include "sensor_macros.h"

#define CSI_CLK_TYPE_NUM 3

typedef struct
{
    void *tClkGen[CSI_CLK_TYPE_NUM];
} CsiClkHandler_t;

CsiClkHandler_t g_csiClkkHandler[CSI_PAD_NUM];

s32 DRV_CSI_ClkInit(u32 u32SnrClkId)
{
    void *devNode = DRV_CSI_ModuleGetDev();
    int i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        g_csiClkkHandler[u32SnrClkId].tClkGen[i] = drv_clk_get(devNode, u32SnrClkId * CSI_CLK_TYPE_NUM + i);
        if (!g_csiClkkHandler[u32SnrClkId].tClkGen[i])
            CamOsPrintf("[%s](%d) CSI clock clkid:%d type:%d register fail!!\n", __FUNCTION__, 45, u32SnrClkId, i);
    }

    return 0;
}

s32 DRV_CSI_ClkSetRate(u32 u32SnrClkId, u32 u32Rate)
{
    int i, u32RoundRate;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (!g_csiClkkHandler[u32SnrClkId].tClkGen[i])
            return -1;

        if (!drv_clk_is_enabled(g_csiClkkHandler[u32SnrClkId].tClkGen[i]))
        {
            u32RoundRate = drv_clk_round_rate(g_csiClkkHandler[u32SnrClkId].tClkGen[i], u32Rate);
            drv_clk_set_rate(g_csiClkkHandler[u32SnrClkId].tClkGen[i], u32RoundRate);
        }
    }

    return 0;
}

s32 DRV_CSI_ClkGetRate(u32 u32SnrClkId, u32 *u32Rate)
{
    int i;
    u32 u32ClkRate[CSI_CLK_TYPE_NUM];

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (!g_csiClkkHandler[u32SnrClkId].tClkGen[i])
            return -1;

        u32ClkRate[i] = drv_clk_get_rate(g_csiClkkHandler[u32SnrClkId].tClkGen[i]);
    }

    *u32Rate = u32ClkRate[0];

    return 0;
}

s32 DRV_CSI_CLKGetCurrentIdx(u32 u32SnrClkId)
{
    s32 idx;
    u32 u32MaxClkIdx;
    void *curParent;
    u32 curClock;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    u32MaxClkIdx = drv_clk_get_num_parents(g_csiClkkHandler[u32SnrClkId].tClkGen[0]);
    curParent = drv_clk_get_parent(g_csiClkkHandler[u32SnrClkId].tClkGen[0]);
    curClock = drv_clk_get_rate(curParent);

    for (idx = 0; idx < u32MaxClkIdx; idx++)
    {
        if (drv_clk_get_rate(drv_clk_get_parent_by_index(g_csiClkkHandler[u32SnrClkId].tClkGen[0], idx)) == curClock)
            return idx;
    }

    return -1;
}

u32 DRV_CSI_ClkGetRateByIdx(u32 u32SnrClkId, u32 idx)
{
    void *phandlerParent;
    u32 u32MaxClkIdx;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    if (!g_csiClkkHandler[u32SnrClkId].tClkGen[0])
        return 0;

    u32MaxClkIdx = drv_clk_get_num_parents(g_csiClkkHandler[u32SnrClkId].tClkGen[0]);
    if (idx >= u32MaxClkIdx)
        return 0;

    phandlerParent = drv_clk_get_parent_by_index(g_csiClkkHandler[u32SnrClkId].tClkGen[0], idx);

    return drv_clk_get_rate(phandlerParent);
}

u32 DRV_CSI_ClkGetClkDfs(u32 u32SnrClkId, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator)
{
    void *pClkparent;

    if (u32SnrClkId >= CSI_PAD_NUM || !g_csiClkkHandler[u32SnrClkId].tClkGen[0])
        return 0;

    drv_clk_get_dfs_config(g_csiClkkHandler[u32SnrClkId].tClkGen[0], u8ExtClkNumerator, u8ExtClkDenominator);
    pClkparent = drv_clk_get_parent(g_csiClkkHandler[u32SnrClkId].tClkGen[0]);

    return drv_clk_get_rate(pClkparent);
}

s32 DRV_CSI_ClkGetNodeRate(u32 u32SnrClkId, u32 *pu32Rate, void *m)
{
    u32 u32MaxClkIdx, u32ParentRate;
    s32 idx, s32CurIdx;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    if (!g_csiClkkHandler[u32SnrClkId].tClkGen[0])
    {
        *pu32Rate = 0;
        return -1;
    }

    u32MaxClkIdx = drv_clk_get_num_parents(g_csiClkkHandler[u32SnrClkId].tClkGen[0]);
    s32CurIdx = DRV_CSI_CLKGetCurrentIdx(u32SnrClkId);

    for (idx = 0; idx < u32MaxClkIdx; idx++)
    {
        u32ParentRate = DRV_CSI_ClkGetRateByIdx(u32SnrClkId, idx);
        if (idx == s32CurIdx)
        {
            if (m)
                CamProcSeqPrintf(m, "%u <--\n", u32ParentRate);
            else
                CamOsPrintf("%u <--\n", u32ParentRate);
        }
        else
        {
            if (m)
                CamProcSeqPrintf(m, "%u\n", u32ParentRate);
            else
                CamOsPrintf("%u\n", u32ParentRate);
        }
    }

    *pu32Rate = drv_clk_get_rate(g_csiClkkHandler[u32SnrClkId].tClkGen[0]);

    return 0;
}

s32 DRV_CSI_ClkEnable(u32 u32SnrClkId)
{
    int i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (!g_csiClkkHandler[u32SnrClkId].tClkGen[i])
            return -1;

        if (drv_clk_is_enabled(g_csiClkkHandler[u32SnrClkId].tClkGen[i]))
            break;

        drv_clk_prepare_enable(g_csiClkkHandler[u32SnrClkId].tClkGen[i]);
    }

    return 0;
}

s32 DRV_CSI_ClkDisable(u32 u32SnrClkId)
{
    int i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (!g_csiClkkHandler[u32SnrClkId].tClkGen[i] || !drv_clk_is_enabled(g_csiClkkHandler[u32SnrClkId].tClkGen[i]))
            break;

        drv_clk_disable_unprepare(g_csiClkkHandler[u32SnrClkId].tClkGen[i]);
    }

    return 0;
}

void DRV_CSI_ClkDeInit(u32 u32SnrClkId)
{
    int i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (g_csiClkkHandler[u32SnrClkId].tClkGen[i])
            drv_clk_put(g_csiClkkHandler[u32SnrClkId].tClkGen[i]);
        g_csiClkkHandler[u32SnrClkId].tClkGen[i] = NULL;
    }
}
