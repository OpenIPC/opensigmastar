#include "../../../../../../linux/init/venc/venc_init.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../sstar_v3/inc/drv_jpe_dev.h"
#include "cam_os_wrapper.h"
#include "drv_clock.h"

#define JPE_DEV_NUM            1
#define JPE_CLK_MAX_RATE       CODEC_CLKGEN_288MHZ
#define JPE_CLK_REG            0xfd2071a8
#define JPE_CLK_CYCLE_BASE     524288000
#define JPE_CLK_CYCLE_MAX      0xff
#define JPE_CLK_CYCLE_ST_MIN   0x3d
#define JPE_CLK_CYCLE_AF_MIN   5

#define JPE_CLK_CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v)) > (hi) ? (hi) : ((v) < (lo) ? (lo) : (v))

static uint32 g_u32JpeClock[JPE_DEV_NUM];

uint32 DrvJpeGetBestClkRate(JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    int    i;
    uint32 u32Best = 0;
    uint32 u32TempRate;
    void * pstCkgClock        = pstJpeDev->pClock;
    uint32 u32ValidParentsNum = sstar_clk_get_num_parents(pstCkgClock);

    for (i = 0; i < u32ValidParentsNum; i++)
    {
        u32TempRate = sstar_clk_get_rate(sstar_clk_get_parent_by_index(pstCkgClock, i));
        if (u32Best < u32Rate && u32TempRate > u32Best)
        {
            u32Best = u32TempRate;
        }
        if (u32Best > u32Rate && u32TempRate >= u32Rate && u32TempRate <= u32Best)
        {
            u32Best = u32TempRate;
        }
    }
    return u32Best;
}

uint32 DrvJpeClkGetClock(uint32 u32DevId)
{
    if (u32DevId >= JPE_DEV_NUM)
    {
        VenLogE("%d is invalid device id \n", u32DevId);
        return JPE_CLK_MAX_RATE;
    }
    return g_u32JpeClock[u32DevId];
}

void DrvJpeClkSetClock(uint32 u32DevId, uint32 u32Clk)
{
    if (u32DevId >= JPE_DEV_NUM)
    {
        VenLogE("%d is invalid device id ignore set device clock\n", u32DevId);
        return;
    }
    g_u32JpeClock[u32DevId] = u32Clk;
}

int DrvJpeClkSetCycle(JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    pstJpeDev->u32ClockCycle[0] = JPE_CLK_CLAMP((uint32)((u64)u32Rate * 400 / JPE_CLK_CYCLE_BASE), JPE_CLK_CYCLE_ST_MIN, JPE_CLK_CYCLE_MAX);
    pstJpeDev->u32ClockCycle[1] = JPE_CLK_CLAMP((uint32)((u64)u32Rate * 32 / JPE_CLK_CYCLE_BASE), JPE_CLK_CYCLE_AF_MIN, JPE_CLK_CYCLE_MAX);
    return 0;
}

int DrvJpeSetDefaultClkAttribute(JpeDev_t *pstJpeDev, uint32 u32DevId)
{
    DrvJpeClkSetClock(u32DevId, JPE_CLK_MAX_RATE);
    pstJpeDev->u32MaxClk = JPE_CLK_MAX_RATE;
    return 0;
}

int DrvJpeClkInit(JpeDev_t *pstJpeDev, uint32 u32DevId)
{
    void * pstDeviceNode;
    void * pstCkgClock;
    uint32 u32ClkRate;

    DrvJpeSetDefaultClkAttribute(pstJpeDev, u32DevId);
    u32ClkRate    = g_u32JpeClock[u32DevId];
    pstDeviceNode = DrvVencOfFindCompatibleNode(NULL, NULL, "sstar,cedric-jpe");
    pstCkgClock   = sstar_clk_get(pstDeviceNode, u32DevId);
    if (pstCkgClock == NULL)
    {
        return -1;
    }
    pstJpeDev->pClock       = pstCkgClock;
    pstJpeDev->u32ClockRate = sstar_clk_get_rate(pstCkgClock);
    u32ClkRate              = DrvJpeGetBestClkRate(pstJpeDev, u32ClkRate);
    if (!sstar_clk_set_rate(pstJpeDev->pClock, u32ClkRate))
    {
        pstJpeDev->u32ClockRate = u32ClkRate;
        DrvJpeClkSetClock(u32DevId, u32ClkRate);
        DrvJpeClkSetCycle(pstJpeDev, u32ClkRate);
    }
    sstar_clk_prepare_enable(pstCkgClock);
    DrvJpeClkEnableClock(pstJpeDev, 0);
    pstJpeDev->uClkEnabled = 0;
    return 0;
}

int DrvJpeClkDeinit(JpeDev_t *pstJpeDev)
{
    void *pstCkgClock = pstJpeDev->pClock;

    if (pstCkgClock == NULL)
    {
        return -1;
    }
    if (pstJpeDev->uClkEnabled)
    {
        DrvJpeClkEnableClock(pstJpeDev, 0);
    }
    sstar_clk_disable_unprepare(pstCkgClock);
    sstar_clk_put(pstCkgClock);
    return 0;
}

int DrvJpeClkGetResourceMem(uint32 uDevId, void **ppBase, int *ps32Size)
{
    return 0;
}

int DrvJpeClkGetResourceIrq(uint32 u32DevId, int *ps32Irq)
{
    void *pstDeviceNode;

    if (ps32Irq == NULL)
    {
        return -1;
    }
    pstDeviceNode = DrvVencOfFindCompatibleNode(NULL, NULL, "sstar,cedric-jpe");
    if (pstDeviceNode == NULL)
    {
        return -1;
    }
    *ps32Irq = DrvVencCamIrqOfParseAndMap(pstDeviceNode, 0);
    return 0;
}

int DrvJpeClkEnableClock(JpeDev_t *pstJpeDev, int s32On)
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

int DrvJpeSetSStarClkRate(void *pstClock, uint32 u32Rate)
{
    return sstar_clk_set_rate(pstClock, u32Rate);
}
