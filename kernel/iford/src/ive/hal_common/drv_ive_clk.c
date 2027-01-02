#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "drv_ive_st.h"
#include "iford/hal_ive_reg.h"
#include "iford/hal_ive.h"
#include "hal_ive_common.h"
#include "drv_ive_datatype.h"
#include "drv_ive_clk.h"

#define IVE_CLK_DEFAULT_RATE 216000000

unsigned int drv_ive_clock_round_rate(ive_dev_data *dev_data, u32 u32TargetRate)
{
    u32 uVar1;
    void *p0;
    u32 uVar2;
    u32 p1;
    u32 p1_00;
    u32 uVar3;

    if (u32TargetRate != 0)
    {
        uVar1 = sstar_clk_get_num_parents(dev_data->pvClk);
        if ((uVar1 & 0xff) != 0)
        {
            uVar3 = 0;
            p1_00 = 0xffffffff;
            p1 = 0;
            do
            {
                p0 = sstar_clk_get_parent_by_index(dev_data->pvClk,(u16)uVar3);
                if (p0 != NULL)
                {
                    uVar2 = sstar_clk_get_rate(p0);
                    if (u32TargetRate == uVar2)
                        return u32TargetRate;
                    if ((uVar2 < u32TargetRate) && (p1 < uVar2))
                        p1 = uVar2;
                    if ((u32TargetRate < uVar2) && (uVar2 <= p1_00))
                        p1_00 = uVar2;
                }
                uVar3 = uVar3 + 1;
            } while ((uVar3 & 0xff) < (uVar1 & 0xff));
            if (p1_00 == 0xffffffff)
                return p1;
            uVar1 = p1_00 - p1;
            if (uVar1 < 50000000)
                return p1_00;
            uVar2 = 1;
            uVar3 = (uVar1 / 25000000 - 1) & 0xff;
            if (2 < uVar3)
                uVar3 = 3;
            uVar1 = ((u32)(uVar1) / (u32)(uVar3 + 1));
            while ( 1 )
            {
                p1 = p1 + uVar1;
                if (p1_00 <= p1)
                    return 0;
                if (u32TargetRate <= p1)
                    break;
                uVar2 = (uVar2 + 1) & 0xff;
                if (uVar3 < uVar2)
                {
                LAB_60002efc:
                    uVar1 = sstar_clk_round_rate(dev_data->pvClk,p1_00);
                    return uVar1;
                }
            }
            uVar1 = sstar_clk_round_rate(dev_data->pvClk,p1);
            if (uVar2 <= uVar3)
                return uVar1;
            goto LAB_60002efc;
        }
        CamOsPrintf("[%s, %s] err clk parent num(%d).\n","(3)","drv_ive_clock_round_rate",0);
    }
    return 0;
}

int drv_ive_clock_set_rate(ive_dev_data *dev_data)
{
    int iVar1;
    u32 uVar2_1a;
    u32 uVar2_1b;

    iVar1 = sstar_clk_set_max_rate(dev_data->pvClk,dev_data->u32ClkRate);
    if (iVar1 != 0)
    {
        uVar2_1a = dev_data->u32ClkRate;
        CamOsPrintf("[%s, %s] can\'t set max clk rate=%u, ret=%d\n", "(3)", __FUNCTION__, uVar2_1a, iVar1);
    }
    else
    {
        iVar1 = sstar_clk_set_rate(dev_data->pvClk,dev_data->u32ClkRate);
        if (iVar1 == 0)
            return 0;
        uVar2_1b = dev_data->u32ClkRate;
        CamOsPrintf("[%s, %s] can\'t set clk rate=%u, ret=%d\n", "(3)", __FUNCTION__, uVar2_1b, iVar1);
    }
    return iVar1;
}

int drv_ive_clock_init(ive_dev_data *dev_data, u32 u32InitClkRate)
{
    void *pvVar1;
    u32 uVar3;
    u32 uVar4;

    uVar4 = u32InitClkRate;
    pvVar1 = sstar_clk_get(dev_data->pDevNode,0);
    dev_data->pvClk = pvVar1;
    if (pvVar1 == NULL)
    {
        CamOsPrintf("[%s, %s] can\'t get clk\n", "(3)", __FUNCTION__);
        return -1;
    }
    uVar3 = drv_ive_clock_round_rate(dev_data,u32InitClkRate);
    if (uVar3 == 0)
    {
        CamOsPrintf("[%s, %s] can\'t round rate=%d, force to def rate=%d\n", "(3)", __FUNCTION__, u32InitClkRate, 288000000);
        uVar3 = 288000000;
    }
    dev_data->u32ClkRate = uVar3;
    CamOsAtomicSet(&dev_data->bClkEnable,0);
    return 0;
}

void drv_ive_clock_release(ive_dev_data *dev_data)
{
    if (dev_data->pvClk)
    {
        sstar_clk_put(dev_data->pvClk);
        dev_data->pvClk = NULL;
    }
}

int drv_ive_clock_enable(ive_dev_data *dev_data)
{
    char *p0;
    u32 v3;
    int iVar1;
    u8 u8DfsNum;
    u8 u8DfsDen;

    if (dev_data->pvClk != NULL)
    {
        iVar1 = CamOsAtomicCompareAndSwap(&dev_data->bClkEnable,0,1);
        if (iVar1 == 0)
        {
            iVar1 = drv_ive_clock_set_rate(dev_data);
            if (iVar1 == 0)
            {
                iVar1 = sstar_clk_prepare_enable(dev_data->pvClk);
                if (iVar1 != 0)
                {
                    p0 = "[%s, %s] can\'t enable clk, ret=%d\n";
                    goto LAB_60003052;
                }
                v3 = sstar_clk_get_rate(dev_data->pvClk);
                if (dev_data->u32ClkRate == v3)
                    goto LAB_6000301e;
                u8DfsNum = 0;
                u8DfsDen = 0;
                iVar1 = sstar_clk_get_dfs_config(dev_data->pvClk,&u8DfsNum,&u8DfsDen);
                if (iVar1 != 0)
                {
                    p0 = "[%s, %s] can\'t get dfs cfg, ret=%d\n";
                    goto LAB_60003052;
                }
                iVar1 = -1;
                CamOsPrintf("[%s, %s] tar rate(%d) != des rate(%d), dfs num(%d)/den(%d)\n","(3)", "drv_ive_clock_enable",dev_data->u32ClkRate,v3,(u32)u8DfsNum,(u32)u8DfsDen);
            }
            else
            {
                p0 = "[%s, %s] can\'t set rate, ret=%d\n";
            LAB_60003052:
                CamOsPrintf(p0,"(3)","drv_ive_clock_enable",iVar1);
            }
            CamOsAtomicSet(&dev_data->bClkEnable,0);
            goto LAB_60003020;
        }
    }
LAB_6000301e:
    iVar1 = 0;
LAB_60003020:
    return iVar1;
}

void drv_ive_clock_disable(ive_dev_data *dev_data, u8 bResetParent)
{
    void *p1;

    if (dev_data->pvClk != NULL)
    {
        if (CamOsAtomicCompareAndSwap(&dev_data->bClkEnable,1,0) == 1)
            sstar_clk_disable_unprepare(dev_data->pvClk);
        if (((bResetParent != 0) && (p1 = sstar_clk_get_parent_by_index(dev_data->pvClk,0), p1 != NULL)) && sstar_clk_set_parent(dev_data->pvClk,p1) != 0)
        {
            CamOsPrintf("[%s, %s] can\'t set default parent\n", "(3)", __FUNCTION__);
            return;
        }
    }
}

