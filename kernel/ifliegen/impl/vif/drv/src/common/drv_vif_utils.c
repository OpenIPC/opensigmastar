#include "cam_os_wrapper.h"
#include "drv_vif_log.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype.h"
#include "drv_vif_datatype.h"
#include "drv_vif_utils.h"
#include "hal_vif_datatype_pub.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "drv_clock.h"
#include "vif_macros.h"

#define VIF_PTS_LOW_MASK 0xFFFF

u32 g_u32ClkPreRate;

u8 DRV_VIF_VifRegBitShift(u16 nBitmask)
{
    u8 n;

    for (n = 0; n < 16; n++)
    {
        if ((nBitmask >> n) & 1)
            break;
    }
    return n;
}

s32 DRV_VIF_SwIdMappingPhyId(u32 id, u32 grp_num, u32 num_per_grp, u32 maskbits)
{
    u32 tempId   = 0;
    u32 bitIndex = 0;

    for (bitIndex = 0; bitIndex < grp_num * num_per_grp; bitIndex++)
    {
        if (maskbits & (1 << bitIndex))
        {
            if (tempId == id)
                return bitIndex;
            tempId++;
        }
    }
    VIF_DRV_ERR("sw:%d  map to phy id fail\n", id);
    return id;
}

s32 DRV_VIF_PhyIdMappingSwId(u32 id, u32 grp_num, u32 num_per_grp, u32 maskbits)
{
    u32 tempId   = 0;
    u32 bitIndex = 0;

    for (bitIndex = 0; bitIndex < grp_num * num_per_grp; bitIndex++)
    {
        if (maskbits & (1 << bitIndex))
        {
            if (bitIndex == id)
                return tempId;
            tempId++;
        }
    }
    VIF_DRV_ERR("phy:%d map to sw id fail\n", id);
    return id;
}

int DRV_VIF_ClkCtrl(u32 core_id, VifClkType_e clk_type, u8 enable)
{
    int   ret = 0;
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);

    if (!clk)
    {
        ret = -1;
        goto EXIT;
    }

    if (enable)
    {
        if (drv_clk_prepare_enable(clk))
        {
            ret = -1;
            goto EXIT;
        }
    }
    else
    {
        drv_clk_disable_unprepare(clk);
    }
EXIT:
    return ret;
}

int DRV_VIF_ClkSetRate(u32 core_id, VifClkType_e clk_type, u32 rate)
{
    s32   ret = 0;
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);
    u32   roundRate;

    if (!clk)
    {
        ret = -1;
        goto EXIT;
    }

    if (drv_clk_is_enabled(clk))
    {
        VIF_DRV_ERR("[%s] clk already enable\n", __func__);
        ret = -1;
        goto EXIT;
    }

    roundRate = drv_clk_round_rate(clk, rate);
    if (drv_clk_set_rate(clk, roundRate))
        ret = -1;
EXIT:
    return ret;
}

int DRV_VIF_ClkGetRate(u32 core_id, VifClkType_e clk_type, u32 *prate)
{
    s32   ret = 0;
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);

    if (!clk)
    {
        ret = -1;
        goto EXIT;
    }
    *prate = drv_clk_get_rate(clk);
EXIT:
    return ret;
}

int DRV_VIF_ClkGetPreRate(u32 core_id, VifClkType_e clk_type, u32 *prate)
{
    s32   ret = 0;
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);

    if (!clk)
    {
        ret = -1;
        goto EXIT;
    }
    *prate = g_u32ClkPreRate;
EXIT:
    return ret;
}

s32 DRV_VIF_ClkSetPreRate(u32 core_id, VifClkType_e clk_type, u32 rate)
{
    s32   ret = 0;
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);

    if (!clk)
    {
        ret = -1;
        goto EXIT;
    }
    g_u32ClkPreRate = rate;
EXIT:
    return ret;
}

s32 DRV_VIF_CLKGetCurrentIdx(u32 core_id, VifClkType_e clk_type)
{
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);
    s32   idx;
    u32   u32MaxClkIdx;
    void *curParent;
    u32   curClock;

    if (!clk)
    {
        VIF_DRV_ERR("[%s](%d) clk handler core_id:%u not register \n", __FUNCTION__, 201, core_id);
        return -1;
    }

    u32MaxClkIdx = drv_clk_get_num_parents(clk);
    curParent    = drv_clk_get_parent(clk);
    curClock     = drv_clk_get_rate(curParent);
    for (idx = 0; idx < u32MaxClkIdx; idx++)
    {
        if (drv_clk_get_rate(drv_clk_get_parent_by_index(clk, idx)) == curClock)
            return idx;
    }
    VIF_DRV_ERR("[%s] Can't find clock idx\n", __FUNCTION__);
    return -1;
}

u32 DRV_VIF_ClkGetRateByIdx(u32 core_id, VifClkType_e clk_type, u32 idx)
{
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);
    void *phandlerParent;
    u32   u32MaxClkIdx = clk ? drv_clk_get_num_parents(clk) : 0;

    if (idx >= u32MaxClkIdx)
        return 0;
    phandlerParent = drv_clk_get_parent_by_index(clk, idx);
    return drv_clk_get_rate(phandlerParent);
}

u32 DRV_VIF_ClkGetClkDfs(u32 core_id, VifClkType_e clk_type, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator)
{
    void *pClkparent;
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);

    if (!clk)
    {
        VIF_DRV_ERR("[%s](%d) clk handler core_id:%u not register \n", __FUNCTION__, 249, core_id);
        return -1;
    }
    drv_clk_get_dfs_config(clk, u8ExtClkNumerator, u8ExtClkDenominator);
    pClkparent = drv_clk_get_parent(clk);
    return drv_clk_get_rate(pClkparent);
}

s32 DRV_VIF_ClkGetNodeRate(u32 core_id, VifClkType_e clk_type, u32 *pu32Rate)
{
    void *clk = DRV_VIF_ModuleGetClkHd(core_id, clk_type);

    if (!clk)
    {
        VIF_DRV_ERR("[%s](%d) clk handler core_id:%u not register \n", __FUNCTION__, 265, core_id);
        *pu32Rate = 0;
        return -1;
    }
    *pu32Rate = drv_clk_get_rate(clk);
    return 0;
}

u64 DRV_VIF_GetUsTimeStamp(void)
{
    u64             u64Time = 0;
    CamOsTimespec_t stTime1;

    CamOsGetMonotonicTime(&stTime1);
    u64Time = (u64)stTime1.nNanoSec / 1000 + (u64)stTime1.nSec * 1000000;
    return u64Time;
}

void DRV_VIF_FrameCalculatePts(VifFramesInfo_t *buff_info, u64 pts1, u64 pts2)
{
    u64 ptsHighBit;
    u64 ptsAvg;
    u64 shiftTime;
    u64 currentTime = buff_info->cur_time;
    u64 finishTime;
    u32 cnt = 0;

    ptsHighBit = pts1 & ~(u64)VIF_PTS_LOW_MASK;
    pts1       = pts1 & VIF_PTS_LOW_MASK;
    pts2       = pts2 & VIF_PTS_LOW_MASK;
    if (pts2 < pts1)
        pts2 += VIF_PTS_LOW_MASK;
    ptsAvg = (pts1 + pts2) >> 1;
    ptsAvg = ptsHighBit + ptsAvg;

    for (cnt = 0; cnt < buff_info->buff_cnt; cnt++)
    {
        finishTime = buff_info->info[cnt].finish_time;
        if (currentTime >= finishTime)
            shiftTime = (currentTime - finishTime) * 10000000000ULL;
        else
            shiftTime = (currentTime + 0xFFFFFFFF - finishTime) * 10000000000ULL;
        buff_info->info[cnt].pts = ptsAvg - shiftTime / 1000000000;
    }
}
