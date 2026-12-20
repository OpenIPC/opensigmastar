#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../inc/hal_clkpad.h"
#include "../pub/Mercury6_reg_CLKGEN.h"
#include "../../../drv/inc/isplog.h"
#include "../../../common/isp_mem_api.h"

int HalClkgenCtrl(ClkgenId_e nId, u32 nFreq, u8 nEn);
int HalClkgenGetFreq(ClkgenId_e nId, u32 *pFreq, u8 *pEn);
int HalIspClkgenToId(u32 u32SetFreq);
void HalIspSetClockRate(u32 u32Clk);
u32 HalIspGetDefaultClock(u32 *pu32DefClkIdx);
u32 HalIspGetClockRateByIdx(u32 u32Idx);
u32 HalIspGetSupportClockNum(void);

static u32 g_stIspClkRate[8] = {480000000, 432000000, 384000000, 320000000, 240000000, 216000000, 172800000, 72000000};

int HalClkgenCtrl(ClkgenId_e nId, u32 nFreq, u8 nEn)
{
    volatile Mercury6_reg_CLKGEN *pclkgen_cfg = (volatile Mercury6_reg_CLKGEN *)(IspSysGetRegBase() + 0x207000);
    u8 clk_dis = nEn ? 0 : 1;
    u8 clk_inv = 0;

    if (IspLogGetEn() & 0x8)
        CamOsPrintf("pclkgen_cfg: 0x%X\n", pclkgen_cfg);

    switch (nId)
    {
    case CLKGEN_ID_ISP_IMG:
        pclkgen_cfg->reg_ckg_isp = clk_dis | (clk_inv << 1) | (nFreq << 2);
        break;
    case CLKGEN_ID_SR0_MCLK:
    case CLKGEN_ID_SR1_MCLK:
        break;
    default:
        return -1;
    }
    return 0;
}

int HalClkgenGetFreq(ClkgenId_e nId, u32 *pFreq, u8 *pEn)
{
    u32 u32Freq[8] = {480, 432, 384, 320, 240, 216, 172, 72};
    volatile Mercury6_reg_CLKGEN *pclkgen_cfg = (volatile Mercury6_reg_CLKGEN *)(IspSysGetRegBase() + 0x207000);

    switch (nId)
    {
    case CLKGEN_ID_ISP_IMG:
        *pEn = (pclkgen_cfg->reg_ckg_isp & 0x1) ? 0 : 1;
        *pFreq = u32Freq[(pclkgen_cfg->reg_ckg_isp >> 2) & 0x7];
        break;
    default:
        return -1;
    }
    return 0;
}

int HalIspClkgenToId(u32 u32SetFreq)
{
    int i;
    u32 u32Freq[8] = {480, 432, 384, 320, 240, 216, 172, 72};

    if (u32SetFreq < 8)
        return u32SetFreq;

    if (u32SetFreq >= 1000000)
        u32SetFreq = u32SetFreq / 1000000;

    for (i = 0; i < 8; i++)
    {
        if (u32Freq[i] == u32SetFreq)
            return i;
    }
    return -1;
}

void HalIspSetClockRate(u32 u32Clk)
{
    u16 u16Val;

    if (u32Clk == 0)
    {
        HalClkgenCtrl(CLKGEN_ID_ISP_IMG, 0, 0);
        return;
    }

    switch (u32Clk)
    {
    case 480000000:
        u16Val = 0;
        break;
    case 432000000:
        u16Val = 1;
        break;
    case 384000000:
        u16Val = 2;
        break;
    case 320000000:
        u16Val = 3;
        break;
    case 240000000:
        u16Val = 4;
        break;
    case 216000000:
        u16Val = 5;
        break;
    case 172800000:
        u16Val = 6;
        break;
    case 72000000:
        u16Val = 7;
        break;
    default:
        u16Val = 0;
        break;
    }
    HalClkgenCtrl(CLKGEN_ID_ISP_IMG, u16Val, 1);
}

u32 HalIspGetDefaultClock(u32 *pu32DefClkIdx)
{
    u32 u32DefClkVal = 432000000;

    *pu32DefClkIdx = 1;
    return u32DefClkVal;
}

u32 HalIspGetClockRateByIdx(u32 u32Idx)
{
    return g_stIspClkRate[u32Idx];
}

u32 HalIspGetSupportClockNum(void)
{
    return 8;
}
