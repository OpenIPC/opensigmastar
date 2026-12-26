#include "isp_macros.h"

void * DRV_ISP_ModuleGetClkDev(u32 dev);

ISP_ClockConfig_t g_stIspClkCfg[4];
u32 g_ispPreSetClkRate;
s32 g_ispPreSetClkIdx = -1;
u32 g_ispClkGenFlag;

int DRV_ISP_ClkAutoSetDscRate(void)
{
    int decRet;
    int ret;
    u32 dscRate;

    ret = drv_clk_get_rate(g_stIspClkCfg[E_CLK_ISP_NODE_ISP].pstClocks);
    dscRate = HAL_ISP_ClkGetAutoDscRate(ret);
    if (dscRate == 0)
    {
        ISP_ERR(69, "bad dsc rate:%d\n", 0);
        return 0xffffffff;
    }
    ret = drv_clk_set_rate(g_stIspClkCfg[E_CLK_ISP_NODE_DSC_ENC].pstClocks, dscRate);
    if (ret != 0)
    {
        ISP_ERR(54, "Set DSC_ENC clk fail, ret=%d, current clk=%u\n", 0, drv_clk_get_rate(g_stIspClkCfg[E_CLK_ISP_NODE_DSC_ENC].pstClocks));
    }
    decRet = drv_clk_set_rate(g_stIspClkCfg[E_CLK_ISP_NODE_DSC_DEC].pstClocks, dscRate);
    if (decRet != 0)
    {
        ISP_ERR(62, "Set DSC_DEC clk fail, ret=%d, current clk=%u\n", ret, drv_clk_get_rate(g_stIspClkCfg[E_CLK_ISP_NODE_DSC_DEC].pstClocks));
    }
    ret |= decRet;
    return ret;
}

u32 DRV_ISP_ClkGetStatus(u32 dev, u32 clkNode)
{
    return drv_clk_is_enabled(g_stIspClkCfg[clkNode].pstClocks);
}

u32 DRV_ISP_ClkGetRateByIdx(u32 dev, u32 clkNode, u32 idx)
{
    return drv_clk_get_rate(drv_clk_get_parent_by_index(g_stIspClkCfg[clkNode].pstClocks, idx));
}

s32 DRV_ISP_ClkGetCurrentIdx(u32 dev, u32 clkNode)
{
    void *pClocks = g_stIspClkCfg[clkNode].pstClocks;
    u32 maxClkIdx = drv_clk_get_num_parents(pClocks);
    u32 curClock = drv_clk_get_rate(drv_clk_get_parent(pClocks));
    u32 idx;

    for (idx = 0; idx != maxClkIdx; idx++)
    {
        if (drv_clk_get_rate(drv_clk_get_parent_by_index(g_stIspClkCfg[clkNode].pstClocks, idx)) == curClock)
        {
            return idx;
        }
    }
    ISP_ERR(113, "Can't find clock idx:%d\n", idx);
    return -1;
}

s32 DRV_ISP_ClkGetNodeIdx(u32 dev, u32 clkNode)
{
    s32 ispPreSetClkIdx;

    if (g_ispPreSetClkRate == 0 && g_ispPreSetClkIdx == -1)
    {
        return 0;
    }
    ispPreSetClkIdx = g_ispPreSetClkIdx;
    if (g_ispClkGenFlag == 0)
    {
        return ispPreSetClkIdx;
    }
    return DRV_ISP_ClkGetCurrentIdx(dev, clkNode);
}

u32 DRV_ISP_ClkGetNodeRate(u32 dev, u32 clkNode, void *m)
{
    int i;
    int num;
    u32 rate;
    u32 curIdx;

    if (g_ispPreSetClkRate == 0 && g_ispPreSetClkIdx == -1)
    {
        return HAL_ISP_ClkGetDefaultValue(dev, NULL);
    }
    if (g_ispClkGenFlag == 0)
    {
        return g_ispPreSetClkRate;
    }
    if (clkNode == 0)
    {
        num = drv_clk_get_num_parents(g_stIspClkCfg[E_CLK_ISP_NODE_ISP].pstClocks);
        curIdx = DRV_ISP_ClkGetCurrentIdx(dev, E_CLK_ISP_NODE_ISP);
        for (i = 0; i != num; i++)
        {
            rate = DRV_ISP_ClkGetRateByIdx(dev, E_CLK_ISP_NODE_ISP, i);
            if (i == curIdx)
            {
                if (m)
                {
                    CamProcSeqPrintf(m, "%u <--\n", rate);
                }
                else
                {
                    ISP_INF(164, "%u <--\n", rate);
                }
            }
            else if (m)
            {
                CamProcSeqPrintf(m, "%u\n", rate);
            }
            else
            {
                ISP_INF(175, "%u\n", rate);
            }
        }
    }
    return drv_clk_get_rate(g_stIspClkCfg[clkNode].pstClocks);
}

int DRV_ISP_ClkSetNodeRate(u32 dev, u32 clkNode, u32 clkRate)
{
    int ret;

    if (g_ispClkGenFlag == 0 || g_stIspClkCfg[clkNode].pstClocks == NULL)
    {
        return 0;
    }
    ret = drv_clk_is_enabled(g_stIspClkCfg[clkNode].pstClocks);
    if (ret != 1)
    {
        ret = drv_clk_set_rate(g_stIspClkCfg[clkNode].pstClocks, clkRate);
        return ret;
    }
    ISP_WRN(192, "Warning: Isp clock is enabled now, please disable first!!!\n");
    return 0;
}

int DRV_ISP_ClkOnOff(u32 dev, u8 enable)
{
    int clkNode;
    void *pClocks;

    for (clkNode = 0; clkNode < 4; clkNode++)
    {
        pClocks = g_stIspClkCfg[clkNode].pstClocks;
        if (g_ispClkGenFlag != 0 && pClocks != NULL)
        {
            if (enable == 0)
            {
                drv_clk_disable_unprepare(pClocks);
            }
            else
            {
                drv_clk_prepare_enable(pClocks);
            }
        }
    }
    return 0;
}

u8 DRV_ISP_ClkSetRate(u32 u32ClkNode, u32 u32Rate)
{
    u8 ret;

    ret = 0;
    if (g_ispClkGenFlag == 0)
    {
        return ret;
    }
    if (g_stIspClkCfg[u32ClkNode].pstClocks == NULL)
    {
        return 0;
    }
    ret = drv_clk_set_rate(g_stIspClkCfg[u32ClkNode].pstClocks, u32Rate);
    DRV_ISP_ClkAutoSetDscRate();
    return ret;
}

int DRV_ISP_ClkSetParent(u32 dev, u32 clkNode, u32 parentId)
{
    int ret;
    void *pClocks;

    ret = 0;
    if (g_ispClkGenFlag == 0)
    {
        return ret;
    }
    pClocks = g_stIspClkCfg[clkNode].pstClocks;
    if (pClocks == NULL)
    {
        return 0;
    }
    return drv_clk_set_parent(pClocks, drv_clk_get_parent_by_index(pClocks, parentId));
}

int DRV_ISP_ClkSetDefaultSource(u32 dev)
{
    int i;

    for (i = 0; i < 4; i++)
    {
        DRV_ISP_ClkSetParent(dev, i, 0);
    }
    return 0;
}

int DRV_ISP_ClkRegister(u32 dev)
{
    u32 i;
    struct device_node *pstDevNode;

    pstDevNode = DRV_ISP_ModuleGetClkDev(dev);
    if (pstDevNode == NULL)
    {
        ISP_ERR(281, "pdev wrong, register clk fail\n");
        return -1;
    }
    if (g_ispClkGenFlag == 0)
    {
        for (i = 0; i < 4; i++)
        {
            g_stIspClkCfg[i].pstClocks = drv_clk_get(pstDevNode, i);
            ISP_INF(299, "clk_isp %d is register\n", i);
        }
        g_ispClkGenFlag = 1;
    }
    return 0;
}

int DRV_ISP_ClkUnregister(u32 dev)
{
    int i;

    if (g_ispClkGenFlag != 1)
    {
        return 0;
    }
    for (i = 0; i < 4; i++)
    {
        if (g_stIspClkCfg[i].pstClocks != NULL)
        {
            drv_clk_put(g_stIspClkCfg[i].pstClocks);
            g_stIspClkCfg[i].pstClocks = NULL;
        }
    }
    g_ispClkGenFlag = 0;
    return 0;
}

void DRV_ISP_ClkInit(u32 dev, s32 clkIdx)
{
    u32 defaultClkRate;

    DRV_ISP_ClkRegister(dev);
    g_ispPreSetClkIdx = clkIdx;
    if (g_ispPreSetClkRate == 0)
    {
        if (clkIdx != -1)
        {
            ISP_INF(346, " Use Preset Idx [%d]\n", clkIdx);
            DRV_ISP_ClkSetParent(dev, E_CLK_ISP_NODE_ISP, g_ispPreSetClkIdx);
            DRV_ISP_ClkAutoSetDscRate();
            return;
        }
        defaultClkRate = HAL_ISP_ClkGetDefaultValue(dev, NULL);
        ISP_INF(352, "Use Default Clk [%d]\n", defaultClkRate);
    }
    else
    {
        defaultClkRate = g_ispPreSetClkRate;
        ISP_INF(341, "Use Preset Rate [%d]\n", defaultClkRate);
    }
    DRV_ISP_ClkSetNodeRate(dev, E_CLK_ISP_NODE_ISP, defaultClkRate);
    DRV_ISP_ClkAutoSetDscRate();
}

void DRV_ISP_ClkDeInit(u32 dev)
{
    DRV_ISP_ClkSetDefaultSource(dev);
    DRV_ISP_ClkUnregister(dev);
}

void DRV_ISP_ClkSetPreClkRate(u32 dev, u32 clkRate)
{
    g_ispPreSetClkRate = clkRate;
}

u32 DRV_ISP_ClkGetPreClkRate(u32 dev)
{
    return g_ispPreSetClkRate;
}

void DRV_ISP_ClkSetPreClkIdx(u32 dev, s32 clkIdx)
{
    g_ispPreSetClkIdx = clkIdx;
}

s32 DRV_ISP_ClkGetPreClkIdx(u32 dev)
{
    return g_ispPreSetClkIdx;
}

u32 DRV_ISP_ClkGetClkRate(u32 nDevId, void *m)
{
    return DRV_ISP_ClkGetNodeRate(nDevId, E_CLK_ISP_NODE_ISP, m);
}

void DRV_ISP_ClkSetClkRate(u32 nDevId, u32 clock)
{
    DRV_ISP_ClkSetRate(0, clock);
}
