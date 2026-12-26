#include "hal_vcodec_common.h"
#include "drv_jpe_dev.h"
#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "drv_jpe_clk.h"
#include "venc_init.h"
#include "venc_macros.h"

#define JPE_CLK_DEFAULT_RATE  320000000
#define JPE_CLK_REG           0xfd2071a8
#define JPE_CLK_CYCLE_BASE    524288000
#define JPE_CLK_CYCLE_MAX     0xff
#define JPE_CLK_CYCLE_ST_MIN  0x3d

#define JPE_CLK_CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v)) > (hi) ? (hi) : ((v) < (lo) ? (lo) : (v))

static void _DRV_JPE_CLK_GetTotalRate(DRV_JPE_DEV_JpeDev_t *pstJpeDev)
{
    int    i;
    void * pstCkgClock        = pstJpeDev->pClock;
    void * pstClock;
    uint32 u32ValidParentsNums = drv_clk_get_num_parents(pstCkgClock);

    for (i = 0; i < u32ValidParentsNums; i++)
    {
        pstClock                    = drv_clk_get_parent_by_index(pstCkgClock, i);
        pstJpeDev->u32TotalClock[i] = drv_clk_get_rate(pstClock);
    }
    for (i = 0; i < pstJpeDev->u32DfsClockNum; i++)
    {
        pstJpeDev->u32TotalClock[u32ValidParentsNums + i] = pstJpeDev->u32DfsClock[i];
    }
    pstJpeDev->u32TotalClockNum = u32ValidParentsNums + pstJpeDev->u32DfsClockNum;
    if (pstJpeDev->u32TotalClockNum == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("clk num: %d\n", pstJpeDev->u32TotalClockNum);
        return;
    }
    for (i = 1; i < pstJpeDev->u32TotalClockNum; i++)
    {
        int    j;
        uint32 u32TempRate = pstJpeDev->u32TotalClock[i];

        for (j = i - 1; j >= 0; j--)
        {
            if (u32TempRate > pstJpeDev->u32TotalClock[j])
            {
                pstJpeDev->u32TotalClock[j + 1] = pstJpeDev->u32TotalClock[j];
            }
            else
            {
                pstJpeDev->u32TotalClock[j + 1] = u32TempRate;
                break;
            }
        }
        pstJpeDev->u32TotalClock[j + 1] = u32TempRate;
    }
    pstJpeDev->u32MaxClk = pstJpeDev->u32TotalClock[0];
}

static uint32 _DRV_JPE_CLK_GetBestRate(DRV_JPE_DEV_JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    int    i;
    uint32 u32Best = pstJpeDev->u32TotalClock[0];

    for (i = 0; i < pstJpeDev->u32TotalClockNum; i++)
    {
        if (pstJpeDev->u32TotalClock[i] < u32Rate)
        {
            break;
        }
        u32Best = pstJpeDev->u32TotalClock[i];
    }
    return u32Best;
}

static int _DRV_JPE_CLK_SetCycle(DRV_JPE_DEV_JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    pstJpeDev->u32ClockCycle[0] = JPE_CLK_CLAMP((uint32)((u64)u32Rate * 400 / JPE_CLK_CYCLE_BASE), JPE_CLK_CYCLE_ST_MIN, JPE_CLK_CYCLE_MAX);
    pstJpeDev->u32ClockCycle[1] = JPE_CLK_CYCLE_MAX;
    return 0;
}

static int _DRV_JPE_CLK_SetDefaultAttribute(DRV_JPE_DEV_JpeDev_t *pstJpeDev, uint32 u32DevId)
{
    pstJpeDev->u32MaxClk        = JPE_CLK_DEFAULT_RATE;
    pstJpeDev->u32ClockRate     = 0;
    pstJpeDev->u32DfsClockNum   = 0;
    pstJpeDev->u32TotalClockNum = 0;
    return 0;
}

int DRV_JPE_CLK_Init(DRV_JPE_DEV_JpeDev_t *pstJpeDev, uint32 u32DevId)
{
    void *pstDeviceNode;
    void *pstCkgClock;

    _DRV_JPE_CLK_SetDefaultAttribute(pstJpeDev, u32DevId);
    pstDeviceNode = DrvVencOfFindCompatibleNode(NULL, NULL, "sgs,cedric-jpe");
    pstCkgClock   = drv_clk_get(pstDeviceNode, u32DevId);
    if (pstCkgClock == NULL)
    {
        return -1;
    }
    pstJpeDev->pClock = pstCkgClock;
    _DRV_JPE_CLK_GetTotalRate(pstJpeDev);
    drv_clk_set_max_rate(pstJpeDev->pClock, pstJpeDev->u32MaxClk);
    DRV_JPE_CLK_SetRate(pstJpeDev, JPE_CLK_DEFAULT_RATE);
    drv_clk_prepare_enable(pstCkgClock);
    DRV_JPE_CLK_Enable(pstJpeDev, 0);
    pstJpeDev->uClkEnabled = 0;
    return 0;
}

int DRV_JPE_CLK_Deinit(DRV_JPE_DEV_JpeDev_t *pstJpeDev)
{
    void *pstCkgClock = pstJpeDev->pClock;

    if (pstCkgClock == NULL)
    {
        return -1;
    }
    if (pstJpeDev->uClkEnabled)
    {
        DRV_JPE_CLK_Enable(pstJpeDev, 0);
    }
    drv_clk_disable_unprepare(pstCkgClock);
    CamOsMemset(pstJpeDev->u32TotalClock, 0, sizeof(pstJpeDev->u32TotalClock));
    pstJpeDev->u32TotalClockNum = 0;
    drv_clk_put(pstCkgClock);
    return 0;
}

int DRV_JPE_CLK_Enable(DRV_JPE_DEV_JpeDev_t *pstJpeDev, int s32On)
{
    void *pstCkgClock = pstJpeDev->pClock;
    u16   u16RegVal   = JPE_IOS_READ(JPE_CLK_REG, 0);

    if (pstCkgClock == NULL)
    {
        return 0;
    }
    if (s32On == 1)
    {
        u16RegVal &= ~1;
        JPE_IOS_WRITE(JPE_CLK_REG, 0, u16RegVal);
        pstJpeDev->uClkEnabled = 1;
    }
    else
    {
        u16RegVal |= 1;
        JPE_IOS_WRITE(JPE_CLK_REG, 0, u16RegVal);
        pstJpeDev->uClkEnabled = 0;
    }
    return 0;
}

int DRV_JPE_CLK_SetRate(DRV_JPE_DEV_JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    uint32 u32ClkRate = _DRV_JPE_CLK_GetBestRate(pstJpeDev, u32Rate);

    if (drv_clk_set_rate(pstJpeDev->pClock, u32ClkRate))
    {
        HAL_VCODEC_COMMON_VenLogE("set clock rate %d failed\n", u32ClkRate);
        return -1;
    }
    pstJpeDev->u32ClockRate = u32ClkRate;
    _DRV_JPE_CLK_SetCycle(pstJpeDev, drv_clk_get_rate(pstJpeDev->pClock));
    return 0;
}
