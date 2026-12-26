#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../sstar_v3/inc/drv_jpe_dev.h"
#include "cam_os_wrapper.h"
#include "drv_clock.h"

void MI_VENC_Wrapper_ShowJpeClock(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    int       i;
    u32       u32DevId = 0;
    u32       u32ClkRate;
    u32       u32MaxClk;
    u32       u32ParentNum;
    JpeDev_t *pstJpeDev;
    void *    pstClock;

    pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);
    if (pstJpeDev == NULL)
    {
        VenLogE("invalid device Id %d\n", u32DevId);
        return;
    }
    pstClock = pstJpeDev->pClock;
    if (pstClock == NULL)
    {
        VenLogE("venclk= NULL\n");
        return;
    }
    u32MaxClk = pstJpeDev->u32MaxClk;
    pFunc(pHandle, "-------Device %d---------\n", u32DevId);
    u32ParentNum = sstar_clk_get_num_parents(pstClock);
    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    for (i = 0; i < u32ParentNum; i++)
    {
        u32ClkRate = sstar_clk_get_rate(sstar_clk_get_parent_by_index(pstClock, i));
        if (u32ClkRate <= 1)
        {
            continue;
        }
        if (u32ClkRate <= u32MaxClk)
        {
            if (pstJpeDev->u32ClockRate == u32ClkRate || (pstJpeDev->u32ClockRate == 0 && DrvJpeClkGetClock(u32DevId) == u32ClkRate))
            {
                pFunc(pHandle, " %d%s\n", u32ClkRate, " <--");
            }
            else
            {
                pFunc(pHandle, " %d\n", u32ClkRate);
            }
        }
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
}

void MI_VENC_Wrapper_SetJpeClock(uint32 u32DevId, uint32 u32Rate)
{
    int       i;
    int       s32Best = 0;
    int       s32ClkRate;
    u32       u32ParentNum;
    JpeDev_t *pstJpeDev;
    void *    pstClock;
    void *    pstParent;

    pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);
    if (pstJpeDev == NULL)
    {
        VenLogE("invalid device Id %d\n", u32DevId);
        return;
    }
    pstClock = pstJpeDev->pClock;
    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    if (u32Rate == 0)
    {
        u32Rate = 1;
    }
    else if (u32Rate > pstJpeDev->u32MaxClk)
    {
        u32Rate = pstJpeDev->u32MaxClk;
    }
    u32ParentNum = sstar_clk_get_num_parents(pstClock);
    for (i = 0; i < u32ParentNum; i++)
    {
        pstParent = sstar_clk_get_parent_by_index(pstClock, i);
        if (pstParent == NULL)
        {
            break;
        }
        s32ClkRate = sstar_clk_get_rate(pstParent);
        if (s32Best < u32Rate && s32ClkRate > s32Best)
        {
            s32Best = s32ClkRate;
        }
        if (s32Best > u32Rate && s32ClkRate >= u32Rate && s32ClkRate <= s32Best)
        {
            s32Best = s32ClkRate;
        }
    }
    if (!sstar_clk_set_rate(pstClock, s32Best))
    {
        pstJpeDev->u32ClockRate = s32Best;
        DrvJpeClkSetClock(u32DevId, s32Best);
        DrvJpeClkSetCycle(pstJpeDev, s32Best);
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
}
