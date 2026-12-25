#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "../isplog.h"
#include "../drv_ms_isp_general.h"
#include "../drv_isp_clk.h"
#include "../ifado/hal_clkpad.h"
#include "../../../../linux/init/isp/isp_init.h"

#define ISP_CLK_NODE_NUM 2

struct DRV_ISP_Clk_Config_t
{
    void *pstClocks;
};

typedef struct DRV_ISP_Clk_Config_t DRV_ISP_Clk_Config_t;

extern u32 g_u32PreSetClkRate[];
extern s32 g_s32PreSetClkIdx[];

u8 g_u8GenIspClk;
DRV_ISP_Clk_Config_t g_stIspClkCfg[ISP_CLK_NODE_NUM];

u32 DRV_ISP_CLK_GetNodeRate(u32 nDevId, u32 u32ClkNode)
{
    if (g_u32PreSetClkRate[0] == 0 && g_s32PreSetClkIdx[0] == -1)
        return HalIspGetDefaultClock(nDevId, NULL);

    if (g_u8GenIspClk)
        return sstar_clk_get_rate(g_stIspClkCfg[u32ClkNode].pstClocks);

    return g_u32PreSetClkRate[0];
}

u32 DRV_ISP_CLK_GetRateByIdx(u32 nDevId, u32 u32ClkNode, u32 idx)
{
    return sstar_clk_get_rate(sstar_clk_get_parent_by_index(g_stIspClkCfg[u32ClkNode].pstClocks, idx));
}

s32 DRV_ISP_CLK_GetCurrentIdx(u32 u32ClkNode)
{
    s32 idx;
    u32 u32MaxClkIdx = sstar_clk_get_num_parents(g_stIspClkCfg[u32ClkNode].pstClocks);
    void *curParent = sstar_clk_get_parent(g_stIspClkCfg[u32ClkNode].pstClocks);
    u32 curClock = sstar_clk_get_rate(curParent);

    if (IspLogGetEn() & 0x8)
        CamOsPrintf(KERN_WARNING "u32MaxClkIdx = %d, curClcok = %d\n", u32MaxClkIdx, curClock);

    for (idx = 0; idx < u32MaxClkIdx; idx++)
    {
        if (sstar_clk_get_rate(sstar_clk_get_parent_by_index(g_stIspClkCfg[u32ClkNode].pstClocks, idx)) == curClock)
            return idx;
    }

    if (IspLogGetEn() & 0x2)
        CamOsPrintf("[%s] Can't find clock idx\n", __FUNCTION__);

    return -1;
}

s32 DRV_ISP_CLK_GetNodeIdx(u32 nDevId, u32 u32ClkNode)
{
    if (g_u32PreSetClkRate[0] == 0 && g_s32PreSetClkIdx[0] == -1)
        return 0;

    if (g_u8GenIspClk)
        return DRV_ISP_CLK_GetCurrentIdx(u32ClkNode);

    return g_s32PreSetClkIdx[0];
}

u32 DRV_ISP_CLK_GetStatus(u32 u32ClkNode)
{
    return sstar_clk_is_enabled(g_stIspClkCfg[u32ClkNode].pstClocks);
}

u8 DRV_ISP_CLK_ClkOnOff(u32 u32ClkNode, u8 u8En)
{
    u8 ret = 0;

    if (g_u8GenIspClk && g_stIspClkCfg[u32ClkNode].pstClocks)
    {
        if (u8En)
            sstar_clk_prepare_enable(g_stIspClkCfg[u32ClkNode].pstClocks);
        else
            sstar_clk_disable_unprepare(g_stIspClkCfg[u32ClkNode].pstClocks);
    }

    return ret;
}

u8 _DRV_ISP_CLK_AutoSetDscRate(u8 idx)
{
    return 0;
}

u8 DRV_ISP_CLK_SetRate(u32 u32ClkNode, u32 u32Rate)
{
    u8 ret = 0;
    s32 idx;

    if (g_u8GenIspClk && g_stIspClkCfg[u32ClkNode].pstClocks)
    {
        ret = sstar_clk_set_rate(g_stIspClkCfg[u32ClkNode].pstClocks, u32Rate);
        if (u32ClkNode == 0)
        {
            idx = DRV_ISP_CLK_GetCurrentIdx(u32ClkNode);
            if (idx != -1)
                g_s32PreSetClkIdx[0] = idx;
        }
    }

    return ret;
}

u8 DRV_ISP_CLK_SetParent(u32 u32ClkNode, u32 u32ParentId)
{
    u8 ret = 0;

    if (g_u8GenIspClk && g_stIspClkCfg[u32ClkNode].pstClocks)
        ret = sstar_clk_set_parent(g_stIspClkCfg[u32ClkNode].pstClocks, sstar_clk_get_parent_by_index(g_stIspClkCfg[u32ClkNode].pstClocks, u32ParentId));

    return ret;
}

u8 _DRV_IS_CLK_SetDefaultSource(void)
{
    u8 i;

    for (i = 0; i < ISP_CLK_NODE_NUM; i++)
        DRV_ISP_CLK_SetParent(i, 0);

    return 0;
}

u8 DRV_ISP_CLK_Register(void)
{
    u32 u32ClkIdx;
    struct device_node *pstDevNode = DRV_ISP_MODULE_GetClkDev(0);

    if (!pstDevNode && (IspLogGetEn() & 0x2))
        CamOsPrintf("[%s] pdev wrong\n", __FUNCTION__);

    if (!g_u8GenIspClk)
    {
        for (u32ClkIdx = 0; u32ClkIdx < ISP_CLK_NODE_NUM; u32ClkIdx++)
        {
            g_stIspClkCfg[u32ClkIdx].pstClocks = sstar_clk_get(pstDevNode, u32ClkIdx);
            if (IspLogGetEn() & 0x1)
                CamOsPrintf("[%s] clk_isp enable %d\n", __func__, u32ClkIdx);
        }
        g_u8GenIspClk = 1;
    }

    return 1;
}

u8 DRV_ISP_CLK_Unregister(void)
{
    u32 u32ClkIdx;

    if (g_u8GenIspClk == 1)
    {
        for (u32ClkIdx = 0; u32ClkIdx < ISP_CLK_NODE_NUM; u32ClkIdx++)
        {
            if (g_stIspClkCfg[u32ClkIdx].pstClocks)
            {
                sstar_clk_put(g_stIspClkCfg[u32ClkIdx].pstClocks);
                g_stIspClkCfg[u32ClkIdx].pstClocks = NULL;
            }
        }
        g_u8GenIspClk = 0;
    }

    return 1;
}

void DRV_ISP_CLK_Init(u32 nDevId)
{
    u32 u32DefClkRate = 0;

    DRV_ISP_CLK_Register();

    if (g_u32PreSetClkRate[0] == 0 && g_s32PreSetClkIdx[0] == -1)
        u32DefClkRate = HalIspGetDefaultClock(nDevId, NULL);

    if (g_u32PreSetClkRate[0])
    {
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("[%s] Use Preset Rate [%ld]\n", __FUNCTION__, g_u32PreSetClkRate[0]);
        DRV_ISP_CLK_SetRate(0, g_u32PreSetClkRate[0]);
    }
    else if (g_s32PreSetClkIdx[0] != -1)
    {
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("[%s] Use Preset Idx [%ld]\n", __FUNCTION__, g_s32PreSetClkIdx[0]);
        DRV_ISP_CLK_SetParent(0, g_s32PreSetClkIdx[0]);
    }
    else
    {
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("[%s] Use Default Clk [%ld]\n", __FUNCTION__, u32DefClkRate);
        DRV_ISP_CLK_SetRate(0, u32DefClkRate);
    }
}

u8 DRV_ISP_CLK_EnableAll(void)
{
    DRV_ISP_CLK_ClkOnOff(0, 1);
    return DRV_ISP_CLK_ClkOnOff(1, 1);
}

u8 DRV_ISP_CLK_DisableAll(void)
{
    DRV_ISP_CLK_ClkOnOff(0, 0);
    return DRV_ISP_CLK_ClkOnOff(1, 0);
}

void DRV_ISP_CLK_DeInit(void)
{
    _DRV_IS_CLK_SetDefaultSource();
    DRV_ISP_CLK_Unregister();
}

void DRV_ISP_CLK_PreSetClkRate(u32 u32ClockRate)
{
    g_u32PreSetClkRate[0] = u32ClockRate;
}

u32 DRV_ISP_CLK_GetPreClkRate(void)
{
    return g_u32PreSetClkRate[0];
}

void DRV_ISP_CLK_PreSetClkIdx(s32 s32ClockIdx)
{
    g_s32PreSetClkIdx[0] = s32ClockIdx;
}

s32 DRV_ISP_CLK_GetPreClkIdx(void)
{
    return g_s32PreSetClkIdx[0];
}

u32 DRV_ISP_CLK_GetClkRate(u32 nDevId)
{
    return DRV_ISP_CLK_GetNodeRate(nDevId, 0);
}

void DRV_ISP_CLK_SetClkRate(u32 nDevId, u32 clock)
{
    DRV_ISP_CLK_SetRate(0, clock);
}
