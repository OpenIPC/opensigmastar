#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "../isplog.h"
#include "../drv_ms_isp_general.h"
#include "../drv_isp_clk.h"
#include "../iford/hal_clkpad.h"
#include "isp_init.h"

#define ISP_CLK_NODE_NUM 2

struct DRV_ISP_Clk_Config_t
{
    void *pstClocks;
};

typedef struct DRV_ISP_Clk_Config_t DRV_ISP_Clk_Config_t;

extern u32 g_u32PreSetClkRate[];
extern s32 g_s32PreSetClkIdx[];

u8 g_u8GenIspClk;
DRV_ISP_Clk_Config_t g_stIspClkCfg[4];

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
    u32 uVar1;
    void *p0;

    uVar1 = sstar_clk_get_num_parents(g_stIspClkCfg[u32ClkNode].pstClocks);
    if (idx < uVar1)
    {
        p0 = sstar_clk_get_parent_by_index(g_stIspClkCfg[u32ClkNode].pstClocks,(u16)idx);
        uVar1 = sstar_clk_get_rate(p0);
        return uVar1;
    }
    return 0;
}

u32 DRV_ISP_CLK_GetClkDfs(u32 nDevId, u32 u32ClkNode, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator)
{
    void *p0;
    u32 uVar1;

    sstar_clk_get_dfs_config(g_stIspClkCfg[u32ClkNode].pstClocks,u8ExtClkNumerator,u8ExtClkDenominator);
    p0 = sstar_clk_get_parent(g_stIspClkCfg[u32ClkNode].pstClocks);
    uVar1 = sstar_clk_get_rate(p0);
    return uVar1;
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
    s32 sVar1;

    if ((g_u32PreSetClkRate[0] == 0) && (g_s32PreSetClkIdx[0] == -1))
        return 0;
    if (g_u8GenIspClk == 0)
        return g_s32PreSetClkIdx[0];
    sVar1 = DRV_ISP_CLK_GetCurrentIdx(u32ClkNode);
    return sVar1;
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
    u32 uVar1;
    int iVar2;
    int iVar3;

    uVar1 = DRV_ISP_CLK_GetRateByIdx(0,2,(u32)idx);
    iVar2 = sstar_clk_set_rate(g_stIspClkCfg[2].pstClocks,uVar1);
    uVar1 = DRV_ISP_CLK_GetRateByIdx(0,3,(u32)idx);
    iVar3 = sstar_clk_set_rate(g_stIspClkCfg[3].pstClocks,uVar1);
    return (u8)iVar3 | (u8)iVar2;
}

u8 DRV_ISP_CLK_SetRate(u32 u32ClkNode, u32 u32Rate)
{
    u8 ret;
    s32 idx;

    if (!g_u8GenIspClk || !g_stIspClkCfg[u32ClkNode].pstClocks)
        return 0;
    if (DRV_ISP_CLK_GetStatus(u32ClkNode) == 1)
    {
        if (IspLogGetEn() & 2)
            CamOsPrintf("Warning: Isp clock is enabled now, please disable first!!!\n");
        return 0;
    }

    ret = sstar_clk_set_rate(g_stIspClkCfg[u32ClkNode].pstClocks, u32Rate);
    if (u32ClkNode == 0)
    {
        idx = DRV_ISP_CLK_GetCurrentIdx(u32ClkNode);
        if (idx != -1)
        {
            g_s32PreSetClkIdx[0] = idx;
            _DRV_ISP_CLK_AutoSetDscRate(idx);
        }
        DRV_ISP_CLK_PreSetClkRate(u32Rate);
    }

    return ret;
}

u8 DRV_ISP_CLK_SetRate2IspPll(u32 u32Rate)
{
    u8 uVar1;
    void *p1;
    int iVar2;

    uVar1 = 0;
    if ((g_u8GenIspClk != 0) && (uVar1 = 0, g_stIspClkCfg[0].pstClocks != NULL))
    {
        p1 = sstar_clk_get_parent_by_index(g_stIspClkCfg[0].pstClocks,0);
        sstar_clk_set_parent(g_stIspClkCfg[0].pstClocks,p1);
        iVar2 = sstar_clk_set_rate(p1,u32Rate);
        uVar1 = (u8)iVar2;
    }
    return uVar1;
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
    u32 u32ClkNode;
    u32 uVar1;

    u32ClkNode = 0;
    do
    {
        uVar1 = u32ClkNode + 1;
        DRV_ISP_CLK_SetParent(u32ClkNode,0);
        u32ClkNode = uVar1;
    } while (uVar1 != 4);
    return 0;
}

u8 DRV_ISP_CLK_Register(void)
{
    void *p0;
    u32 uVar1;
    void *pvVar2;
    int v1;
    DRV_ISP_Clk_Config_t *pDVar3;

    p0 = (void *)DRV_ISP_MODULE_GetClkDev(0);
    if ((p0 == NULL) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        CamOsPrintf("[%s] pdev wrong\n","DRV_ISP_CLK_Register");
    if (g_u8GenIspClk == 0)
    {
        v1 = 0;
        pDVar3 = g_stIspClkCfg;
        do
        {
            pvVar2 = sstar_clk_get(p0,(u16)v1);
            pDVar3->pstClocks = pvVar2;
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
                CamOsPrintf("[%s] clk_isp %d is register\n","DRV_ISP_CLK_Register",v1);
            v1 = v1 + 1;
            pDVar3 = pDVar3 + 1;
        } while (v1 != 4);
        g_u8GenIspClk = 1;
    }
    return 1;
}

u8 DRV_ISP_CLK_Unregister(void)
{
    int iVar1;
    DRV_ISP_Clk_Config_t *pDVar2;

    if (g_u8GenIspClk == 1)
    {
        iVar1 = 4;
        pDVar2 = g_stIspClkCfg;
        do
        {
            if (pDVar2->pstClocks != NULL)
            {
                sstar_clk_put(pDVar2->pstClocks);
                pDVar2->pstClocks = NULL;
            }
            iVar1 = iVar1 + -1;
            pDVar2 = pDVar2 + 1;
        } while (iVar1 != 0);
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
