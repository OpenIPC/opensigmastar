#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "drv_ive_clk.h"
#include "drv_ive_datatype.h"
#include "ive_macros.h"

#define IVE_CLK_RATE_DEFAULT 480000000
#define IVE_CLK_GEAR_STEP    25000000
#define IVE_CLK_GEAR_MAX     3

unsigned int DRV_IVE_CLK_RoundRate(DRV_IVE_DEV_DATA *dev_data, u32 u32TargetRate)
{
    u32 u32RoundRate = 0;
    u8  u8ParentNum;

    if (!u32TargetRate)
    {
        return 0;
    }

    u8ParentNum = drv_clk_get_num_parents(dev_data->pvClk);
    if (u8ParentNum)
    {
        u32   u32LowBoundRate = 0, u32UpBoundRate = (u32)-1;
        u32   u32ParentClk;
        u8    i;
        void *pstClkParent;

        for (i = 0; i < u8ParentNum; i++)
        {
            pstClkParent = drv_clk_get_parent_by_index(dev_data->pvClk, i);
            if (pstClkParent)
            {
                u32ParentClk = drv_clk_get_rate(pstClkParent);
                if (u32TargetRate == u32ParentClk)
                {
                    return u32TargetRate;
                }
                if (u32TargetRate > u32ParentClk && u32LowBoundRate < u32ParentClk)
                {
                    u32LowBoundRate = u32ParentClk;
                }
                if (u32TargetRate < u32ParentClk && u32UpBoundRate >= u32ParentClk)
                {
                    u32UpBoundRate = u32ParentClk;
                }
            }
        }

        if (u32UpBoundRate == (u32)-1)
        {
            u32RoundRate = u32LowBoundRate;
        }
        else if (u32UpBoundRate - u32LowBoundRate < 2 * IVE_CLK_GEAR_STEP)
        {
            u32RoundRate = u32UpBoundRate;
        }
        else
        {
            u32 u32AvgRateIntval, u32CmpStartRate;
            u8  u8GearNum = (u32UpBoundRate - u32LowBoundRate) / IVE_CLK_GEAR_STEP - 1;

            if (u8GearNum > IVE_CLK_GEAR_MAX)
            {
                u8GearNum = IVE_CLK_GEAR_MAX;
            }

            u32AvgRateIntval = (u32UpBoundRate - u32LowBoundRate) / (u8GearNum + 1);
            for (i = 1, u32CmpStartRate = u32LowBoundRate + u32AvgRateIntval; i <= u8GearNum; i++, u32CmpStartRate += u32AvgRateIntval)
            {
                if (u32CmpStartRate >= u32UpBoundRate)
                {
                    break;
                }

                if (u32TargetRate <= u32CmpStartRate)
                {
                    u32RoundRate = drv_clk_round_rate(dev_data->pvClk, u32CmpStartRate);
                    break;
                }
            }

            if (i > u8GearNum)
            {
                u32RoundRate = drv_clk_round_rate(dev_data->pvClk, u32UpBoundRate);
            }
        }
    }
    else
    {
        IVE_MSG(IVE_MSG_ERR, "err clk parent num(%d).\n", u8ParentNum);
    }

    return u32RoundRate;
}

int DRV_IVE_CLK_SetRate(DRV_IVE_DEV_DATA *dev_data)
{
    int s32Ret;

    s32Ret = drv_clk_set_max_rate(dev_data->pvClk, dev_data->u32ClkRate);
    if (s32Ret)
    {
        IVE_MSG(IVE_MSG_ERR, "can't set max clk rate=%u, ret=%d\n", dev_data->u32ClkRate, s32Ret);
        return s32Ret;
    }

    s32Ret = drv_clk_set_rate(dev_data->pvClk, dev_data->u32ClkRate);
    if (s32Ret)
    {
        IVE_MSG(IVE_MSG_ERR, "can't set clk rate=%u, ret=%d\n", dev_data->u32ClkRate, s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

int DRV_IVE_CLK_Init(DRV_IVE_DEV_DATA *dev_data, u32 u32InitClkRate)
{
    u32 u32RoundRate;

    dev_data->pvClk = drv_clk_get(dev_data->pDevNode, 0);
    if (!dev_data->pvClk)
    {
        IVE_MSG(IVE_MSG_ERR, "can't get clk\n");
        return -1;
    }

    u32RoundRate = DRV_IVE_CLK_RoundRate(dev_data, u32InitClkRate);
    if (!u32RoundRate)
    {
        IVE_MSG(IVE_MSG_ERR, "can't round rate=%d, force to def rate=%d\n", u32InitClkRate, IVE_CLK_RATE_DEFAULT);
        u32RoundRate = IVE_CLK_RATE_DEFAULT;
    }

    dev_data->u32ClkRate = u32RoundRate;
    CamOsAtomicSet(&dev_data->bClkEnable, 0);
    return 0;
}

void DRV_IVE_CLK_Release(DRV_IVE_DEV_DATA *dev_data)
{
    if (dev_data->pvClk)
    {
        drv_clk_put(dev_data->pvClk);
        dev_data->pvClk = NULL;
    }
}

int DRV_IVE_CLK_Enable(DRV_IVE_DEV_DATA *dev_data)
{
    int ret = 0;

    if (dev_data->pvClk && !CamOsAtomicCompareAndSwap(&dev_data->bClkEnable, 0, 1))
    {
        u32 u32DesClkRate;

        ret = DRV_IVE_CLK_SetRate(dev_data);
        if (ret)
        {
            IVE_MSG(IVE_MSG_ERR, "can't set rate, ret=%d\n", ret);
            goto ERR;
        }

        ret = drv_clk_prepare_enable(dev_data->pvClk);
        if (ret)
        {
            IVE_MSG(IVE_MSG_ERR, "can't enable clk, ret=%d\n", ret);
            goto ERR;
        }

        u32DesClkRate = drv_clk_get_rate(dev_data->pvClk);
        if (dev_data->u32ClkRate != u32DesClkRate)
        {
            u8 u8DfsNum = 0, u8DfsDen = 0;

            ret = drv_clk_get_dfs_config(dev_data->pvClk, &u8DfsNum, &u8DfsDen);
            if (ret)
            {
                IVE_MSG(IVE_MSG_ERR, "can't get dfs cfg, ret=%d\n", ret);
                goto DISABLE_CLK;
            }

            IVE_MSG(IVE_MSG_ERR, "tar rate(%d) != des rate(%d), dfs num(%d)/den(%d)\n", dev_data->u32ClkRate, u32DesClkRate, u8DfsNum, u8DfsDen);
            ret = -1;
            goto DISABLE_CLK;
        }
    }
    return ret;

DISABLE_CLK:
    drv_clk_disable_unprepare(dev_data->pvClk);
ERR:
    CamOsAtomicSet(&dev_data->bClkEnable, 0);
    return ret;
}

void DRV_IVE_CLK_Disable(DRV_IVE_DEV_DATA *dev_data, u8 bResetParent)
{
    if (!dev_data->pvClk)
    {
        return;
    }

    if (CamOsAtomicCompareAndSwap(&dev_data->bClkEnable, 1, 0) == 1)
    {
        drv_clk_disable_unprepare(dev_data->pvClk);
    }

    if (bResetParent)
    {
        void *pstClkParent = drv_clk_get_parent_by_index(dev_data->pvClk, 0);

        if (pstClkParent && drv_clk_set_parent(dev_data->pvClk, pstClkParent))
        {
            IVE_MSG(IVE_MSG_ERR, "can't set default parent\n");
        }
    }
}
