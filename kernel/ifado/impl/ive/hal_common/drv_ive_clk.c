#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "drv_ive_st.h"
#include "ifado/hal_ive_reg.h"
#include "ifado/hal_ive.h"
#include "hal_ive_common.h"
#include "drv_ive_datatype.h"
#include "drv_ive_clk.h"

#define IVE_CLK_DEFAULT_RATE 216000000

int drv_ive_clock_init(ive_dev_data *dev_data)
{
    dev_data->pvClk = sstar_clk_get(dev_data->pDevNode, 0);
    if (!dev_data->pvClk)
    {
        IVE_MSG(IVE_MSG_ERR, "%s, can't get clock\n", __FUNCTION__);
        return -1;
    }

    dev_data->u32ClkRate = IVE_CLK_DEFAULT_RATE;
    CamOsAtomicSet(&dev_data->bClkEnable, 0);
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
    void *pvParent;
    int   ret;
    int   i;
    u8    u8ParentNum;

    if (!dev_data->pvClk || CamOsAtomicCompareAndSwap(&dev_data->bClkEnable, 0, 1))
    {
        return 0;
    }

    u8ParentNum = sstar_clk_get_num_parents(dev_data->pvClk);
    if (!u8ParentNum)
    {
        IVE_MSG(IVE_MSG_ERR, "err clk number(%d).\n", u8ParentNum);
        ret = -1;
        goto ERR;
    }

    for (i = 0; i < u8ParentNum; i++)
    {
        pvParent = sstar_clk_get_parent_by_index(dev_data->pvClk, i);
        if (pvParent && dev_data->u32ClkRate == sstar_clk_get_rate(pvParent))
        {
            ret = sstar_clk_set_parent(dev_data->pvClk, pvParent);
            if (ret)
            {
                IVE_MSG(IVE_MSG_ERR, "can't set parent, ret=%d\n", ret);
                goto ERR;
            }

            ret = sstar_clk_prepare_enable(dev_data->pvClk);
            if (ret)
            {
                IVE_MSG(IVE_MSG_ERR, "can't enable clock, ret=%d\n", ret);
                goto ERR;
            }
            break;
        }
    }

    if (i == u8ParentNum)
    {
        IVE_MSG(IVE_MSG_ERR, "err clk_rete(%u).\n", dev_data->u32ClkRate);
        ret = -1;
        goto ERR;
    }
    return 0;

ERR:
    CamOsAtomicSet(&dev_data->bClkEnable, 0);
    return ret;
}

void drv_ive_clock_disable(ive_dev_data *dev_data)
{
    void *pvParent;

    if (!dev_data->pvClk || CamOsAtomicCompareAndSwap(&dev_data->bClkEnable, 1, 0) != 1)
    {
        return;
    }

    pvParent = sstar_clk_get_parent_by_index(dev_data->pvClk, 0);
    if (pvParent && sstar_clk_set_parent(dev_data->pvClk, pvParent))
    {
        IVE_MSG(IVE_MSG_ERR, "can't set default parent\n");
    }
    sstar_clk_disable_unprepare(dev_data->pvClk);
}
