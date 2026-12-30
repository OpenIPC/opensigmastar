#include "cam_os_wrapper.h"
#include "../../inc/drv_vif_log.h"
#include "mi_sys_datatype.h"
#include "../../../hal/chip/iford/hal_vif_datatype.h"
#include "../../inc/drv_vif_utils.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "drv_clock.h"

u32 g_u32ClkPreRate;

u8 VifRegBitShift(u16 nBitmask)
{
    u8 i;

    for (i = 0; i < 16; i++)
    {
        if ((nBitmask >> i) & 1)
            return i;
    }
    return i;
}

s32 DRV_VIF_SwIdMappingPhyId(u32 id, u32 grp_num, u32 num_per_grp, u32 maskbits)
{
    u32 i;
    u32 idx   = 0;
    u32 total = grp_num * num_per_grp;

    for (i = 0; i < total; i++)
    {
        if (maskbits & (1 << i))
        {
            if (idx == id)
                return i;
            idx++;
        }
    }
    return -1;
}

s32 DRV_VIF_PhyIdMappingSwId(u32 id, u32 grp_num, u32 num_per_grp, u32 maskbits)
{
    u32 i;
    u32 idx   = 0;
    u32 total = grp_num * num_per_grp;

    for (i = 0; i < total; i++)
    {
        if (maskbits & (1 << i))
        {
            if (i == id)
                return idx;
            idx++;
        }
    }
    return -1;
}

int DRV_VIF_ClkCtrl(u32 core_id, enum vif_clk_type clk_type, u8 enable)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);

    if (!clk)
        return -1;

    if (enable)
    {
        if (sstar_clk_prepare_enable(clk))
            return -1;
    }
    else
    {
        sstar_clk_disable_unprepare(clk);
    }
    return 0;
}

int DRV_VIF_ClkSetRate(u32 core_id, enum vif_clk_type clk_type, u32 rate)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);

    if (!clk)
        return -1;

    if (sstar_clk_is_enabled(clk))
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s] clk already enabel\n", __FUNCTION__);
        return -1;
    }

    if (sstar_clk_set_rate(clk, sstar_clk_round_rate(clk, rate)))
        return -1;
    return 0;
}

int DRV_VIF_ClkGetRate(u32 core_id, enum vif_clk_type clk_type, u32 *prate)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);

    if (!clk)
        return -1;
    *prate = sstar_clk_get_rate(clk);
    return 0;
}

int DRV_VIF_ClkGetPreRate(u32 core_id, enum vif_clk_type clk_type, u32 *prate)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);

    if (!clk)
        return -1;
    *prate = g_u32ClkPreRate;
    return 0;
}

s32 DRV_VIF_ClkSetPreRate(u32 core_id, enum vif_clk_type clk_type, u32 rate)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);

    if (!clk)
        return -1;
    g_u32ClkPreRate = rate;
    return 0;
}

s32 DRV_VIF_CLKGetCurrentIdx(u32 core_id, enum vif_clk_type clk_type)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);
    u32 i, num;
    u32 rate;

    if (!clk)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s] clk handler core_id:%u not register \n", __FUNCTION__, core_id);
        return -1;
    }

    num  = sstar_clk_get_num_parents(clk);
    rate = sstar_clk_get_rate(sstar_clk_get_parent(clk));
    for (i = 0; i < num; i++)
    {
        if (sstar_clk_get_rate(sstar_clk_get_parent_by_index(clk, i)) == rate)
            return i;
    }
    if (DRV_VIF_GetLogLv() & 2)
        CamOsPrintf("[%s] Can't find clock idx\n", __FUNCTION__);
    return -1;
}

u32 DRV_VIF_CLK_GetRateByIdx(u32 core_id, enum vif_clk_type clk_type, u32 idx)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);

    if (idx >= sstar_clk_get_num_parents(clk))
        return 0;
    return sstar_clk_get_rate(sstar_clk_get_parent_by_index(clk, idx));
}

u32 DRV_VIF_CLK_GetClkDfs(u32 core_id, enum vif_clk_type clk_type, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);

    if (!clk)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s] clk handler core_id:%u not register \n", __FUNCTION__, core_id);
        return -1;
    }
    sstar_clk_get_dfs_config(clk, u8ExtClkNumerator, u8ExtClkDenominator);
    return sstar_clk_get_rate(sstar_clk_get_parent(clk));
}

s32 DRV_VIF_ClkGetNodeRate(u32 core_id, enum vif_clk_type clk_type, u32 *pu32Rate)
{
    void *clk = vif_module_get_clk_hd(core_id, clk_type);

    if (!clk)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s] clk handler core_id:%u not register \n", __FUNCTION__, core_id);
        *pu32Rate = 0;
        return -1;
    }
    *pu32Rate = sstar_clk_get_rate(clk);
    return 0;
}

