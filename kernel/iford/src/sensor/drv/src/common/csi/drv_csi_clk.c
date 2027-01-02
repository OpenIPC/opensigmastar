#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_clock.h"
#include "../../../inc/csi/drv_csi.h"
#include "../../../inc/csi/drv_csi_os.h"
#include "../../../inc/csi/csi_log.h"
#include "../../../../hal/pub/hal_csi_pub.h"
#include "../../../../hal/chip/iford/inc/hal_csi.h"

#define CSI_CLK_TYPE_NUM 3

struct CsiClkHandler_s
{
    void *tClkGen[3];
};

typedef struct CsiClkHandler_s CsiClkHandler_t;

CsiClkHandler_t gCsiClkkHandler[CSI_PAD_NUM];

s32 DRV_CSI_ClkInit(u32 u32SnrClkId)
{
    void *dev = csi_module_get_dev();
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        gCsiClkkHandler[u32SnrClkId].tClkGen[i] = sstar_clk_get(dev, u32SnrClkId * CSI_CLK_TYPE_NUM + i);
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
            return -1;
        }

        if (!sstar_clk_is_enabled(gCsiClkkHandler[u32SnrClkId].tClkGen[i]))
        {
            u32RoundRate = sstar_clk_round_rate(gCsiClkkHandler[u32SnrClkId].tClkGen[i], u32Rate);
            sstar_clk_set_rate(gCsiClkkHandler[u32SnrClkId].tClkGen[i], u32RoundRate);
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
    sstar_clk_get_dfs_config(gCsiClkkHandler[u32SnrClkId].tClkGen[0], u8ExtClkNumerator, u8ExtClkDenominator);

    return sstar_clk_get_rate(sstar_clk_get_parent(gCsiClkkHandler[u32SnrClkId].tClkGen[0]));
}

s32 DRV_CSI_ClkGetNodeRate(u32 u32SnrClkId, u32 *pu32Rate, void *m)
{
    u32 i;
    u32 u32ParentNum;
    u32 u32CurIdx;
    unsigned long rate;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    if (!gCsiClkkHandler[u32SnrClkId].tClkGen[0])
    {
        *pu32Rate = 0;
        return -1;
    }

    u32ParentNum = sstar_clk_get_num_parents(gCsiClkkHandler[u32SnrClkId].tClkGen[0]);
    u32CurIdx = DRV_CSI_CLKGetCurrentIdx(u32SnrClkId);

    for (i = 0; i < u32ParentNum; i++)
    {
        rate = DRV_CSI_CLK_GetRateByIdx(u32SnrClkId, i);
        if (i == u32CurIdx)
        {
            if (m)
                CamProcSeqPrintf(m, "%lu <--\n", rate);
            else
                CamOsPrintf("%lu <--\n", rate);
        }
        else
        {
            if (m)
                CamProcSeqPrintf(m, "%lu\n", rate);
            else
                CamOsPrintf("%lu\n", rate);
        }
    }

    *pu32Rate = sstar_clk_get_rate(gCsiClkkHandler[u32SnrClkId].tClkGen[0]);

    return 0;
}

s32 DRV_CSI_ClkEnable(u32 u32SnrClkId)
{
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
    {
        if (!gCsiClkkHandler[u32SnrClkId].tClkGen[i])
        {
            return -1;
        }

        sstar_clk_prepare_enable(gCsiClkkHandler[u32SnrClkId].tClkGen[i]);
    }

    return 0;
}

s32 DRV_CSI_ClkDisable(u32 u32SnrClkId)
{
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return -1;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
        sstar_clk_disable_unprepare(gCsiClkkHandler[u32SnrClkId].tClkGen[i]);

    return 0;
}

void DRV_CSI_ClkDeInit(u32 u32SnrClkId)
{
    u32 i;

    if (u32SnrClkId >= CSI_PAD_NUM)
        return;

    for (i = 0; i < CSI_CLK_TYPE_NUM; i++)
        sstar_clk_put(gCsiClkkHandler[u32SnrClkId].tClkGen[i]);
}

