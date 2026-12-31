#include "venc_init.h"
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

static void DrvJpeGetTotalClkRate(JpeDev_t *pstJpeDev)
{
    u32 uVar1;
    u32 uVar2;
    void *p0;
    u32 uVar3;
    u32 *puVar4;
    u32 *puVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    void *p0_00;

    p0_00 = pstJpeDev->pClock;
    uVar2 = sstar_clk_get_num_parents(p0_00);
    for (uVar8 = 0; uVar8 != uVar2; uVar8 = uVar8 + 1)
    {
        p0 = sstar_clk_get_parent_by_index(p0_00,(u16)uVar8);
        uVar3 = sstar_clk_get_rate(p0);
        if (uVar3 <= pstJpeDev->u32MaxClk)
        {
            uVar6 = pstJpeDev->u32TotalClockNum;
            if (uVar6 == 0)
            {
                pstJpeDev->u32TotalClock[0] = uVar3;
                pstJpeDev->u32TotalClockNum = 1;
            }
            else
            {
                uVar1 = uVar6;
                for (puVar4 = pstJpeDev->u32TotalClock + uVar6; (-1 < (int)(uVar1 - 1) && (puVar4[-1] < uVar3)); puVar4 = puVar4 + -1)
                {
                    *puVar4 = puVar4[-1];
                    uVar1 = uVar1 - 1;
                }
                pstJpeDev->u32TotalClock[uVar1] = uVar3;
                pstJpeDev->u32TotalClockNum = uVar6 + 1;
            }
        }
    }
    uVar6 = pstJpeDev->u32DfsClockNum;
    puVar4 = pstJpeDev->u32DfsClock;
    while (puVar4 != pstJpeDev->u32DfsClock + uVar6)
    {
        puVar5 = puVar4 + 1;
        uVar2 = *puVar4;
        puVar4 = puVar5;
        if (uVar2 <= pstJpeDev->u32MaxClk)
        {
            uVar7 = pstJpeDev->u32TotalClockNum;
            uVar1 = uVar7;
            for (puVar5 = pstJpeDev->u32TotalClock + uVar7; (-1 < (int)(uVar1 - 1) && (puVar5[-1] < uVar2)); puVar5 = puVar5 + -1)
            {
                *puVar5 = puVar5[-1];
                uVar1 = uVar1 - 1;
            }
            pstJpeDev->u32TotalClock[uVar1] = uVar2;
            pstJpeDev->u32TotalClockNum = uVar7 + 1;
        }
    }
}

uint32 DrvJpeGetBestClkRate(JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    u32 uVar1;
    u32 uVar2;
    u32 *puVar3;

    uVar2 = 0;
    uVar1 = pstJpeDev->u32TotalClock[0];
    puVar3 = pstJpeDev->u32TotalClock;
    while ( 1 )
    {
        if (uVar2 == pstJpeDev->u32TotalClockNum)
            return uVar1;
        if (*puVar3 < u32Rate)
            break;
        uVar2 = uVar2 + 1;
        uVar1 = *puVar3;
        puVar3 = puVar3 + 1;
    }
    return uVar1;
}

int DrvJpeClkSetCycle(JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    pstJpeDev->u32ClockCycle[0] = JPE_CLK_CLAMP((uint32)((u64)u32Rate * 400 / JPE_CLK_CYCLE_BASE), JPE_CLK_CYCLE_ST_MIN, JPE_CLK_CYCLE_MAX);
    pstJpeDev->u32ClockCycle[1] = JPE_CLK_CLAMP((uint32)((u64)u32Rate * 32 / JPE_CLK_CYCLE_BASE), JPE_CLK_CYCLE_AF_MIN, JPE_CLK_CYCLE_MAX);
    return 0;
}

int DrvJpeSetDefaultClkAttribute(JpeDev_t *pstJpeDev, uint32 u32DevId)
{
    pstJpeDev->u32MaxClk = 288000000;
    pstJpeDev->u32ClockRate = 0;
    pstJpeDev->u32DfsClock[0] = 120000000;
    pstJpeDev->u32DfsClock[1] = 144000000;
    pstJpeDev->u32DfsClock[2] = 168000000;
    pstJpeDev->u32DfsClock[3] = 261000000;
    pstJpeDev->u32DfsClockNum = 4;
    return 0;
}

int DrvJpeClkInit(JpeDev_t *pstJpeDev, uint32 u32DevId)
{
    void *pvVar1;
    int iVar2;

    DrvJpeSetDefaultClkAttribute(pstJpeDev,u32DevId);
    pvVar1 = (void *)DrvVencOfFindCompatibleNode(0,0,"sstar,cedric-jpe");
    pvVar1 = sstar_clk_get(pvVar1,(u16)u32DevId);
    if (pvVar1 == NULL)
    {
        iVar2 = -1;
    }
    else
    {
        pstJpeDev->pClock = pvVar1;
        DrvJpeGetTotalClkRate(pstJpeDev);
        sstar_clk_set_max_rate(pstJpeDev->pClock,pstJpeDev->u32MaxClk);
        DrvJpeSetSStarClkRate(pstJpeDev,288000000);
        sstar_clk_prepare_enable(pvVar1);
        DrvJpeClkEnableClock(pstJpeDev,0);
        iVar2 = 0;
        pstJpeDev->uClkEnabled = 0;
    }
    return iVar2;
}

int DrvJpeClkDeinit(JpeDev_t *pstJpeDev)
{
    int iVar1;
    void *p0;

    p0 = pstJpeDev->pClock;
    if (p0 == NULL)
    {
        iVar1 = -1;
    }
    else
    {
        if (pstJpeDev->uClkEnabled != 0)
            DrvJpeClkEnableClock(pstJpeDev,0);
        sstar_clk_disable_unprepare(p0);
        CamOsMemset(pstJpeDev->u32TotalClock,0,0x40);
        pstJpeDev->u32TotalClockNum = 0;
        sstar_clk_put(p0);
        iVar1 = 0;
    }
    return iVar1;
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

int DrvJpeSetSStarClkRate(JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    uint32 p1;
    int iVar1;
    u32 u32Rate_00;

    p1 = DrvJpeGetBestClkRate(pstJpeDev,u32Rate);
    iVar1 = sstar_clk_set_rate(pstJpeDev->pClock,p1);
    if (iVar1 == 0)
    {
        pstJpeDev->u32ClockRate = p1;
        u32Rate_00 = sstar_clk_get_rate(pstJpeDev->pClock);
        DrvJpeClkSetCycle(pstJpeDev,u32Rate_00);
    }
    return 0;
}

