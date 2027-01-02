#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../inc/hal_clkpad.h"
#include "../../../common/infinity6e_reg_CLKGEN.h"
#include "../../../drv/inc/isplog.h"
#include "../../../common/isp_mem_api.h"

int HalClkgenCtrl(ClkgenId_e nId, u32 nFreq, u8 nEn);
int HalClkgenGetFreq(ClkgenId_e nId, u32 *pFreq, u8 *pEn);
int HalIspClkgenToId(u32 u32SetFreq);
void HalIspSetClockRate(u32 u32Clk);
u32 HalIspGetDefaultClock(u32 *pu32DefClkIdx);
u32 HalIspGetClockRateByIdx(u32 u32Idx);
u32 HalIspGetSupportClockNum(void);

static u32 g_stIspClkRate[8] = {0x1312D000, 0x112A8800, 0xCDFE600, 0xB71B000, 0xA4CB800, 0x75AEF40, 0x44AA200, 0x16E36000};

int HalClkgenCtrl(ClkgenId_e nId, u32 nFreq, u8 nEn)
{
    volatile infinity6e_reg_CLKGEN *pclkgen_cfg = (volatile infinity6e_reg_CLKGEN *)(IspSysGetRegBase() + 0x207000);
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
    void *pvVar1;
    u32 u32Freq[8];

    u32Freq[0] = 0x140;
    u32Freq[1] = 0x120;
    u32Freq[2] = 0xd8;
    u32Freq[3] = 0xc0;
    u32Freq[4] = 0xac;
    u32Freq[5] = 0x7b;
    u32Freq[6] = 0x48;
    u32Freq[7] = 0x180;
    pvVar1 = IspSysGetRegBase();
    if (nId == CLKGEN_ID_ISP_IMG)
    {
        *pEn = ~*(volatile u8 *)((int)pvVar1 + 0x207185) & 1;
        *pFreq = *(volatile u32 *)((int)u32Freq + (*(volatile u8 *)((int)pvVar1 + 0x207185) & 0x1c));
        return 0;
    }
    return -1;
}

int HalIspClkgenToId(u32 u32SetFreq)
{
    int i;
    u32 u32Freq[8] = {320, 288, 216, 192, 172, 123, 72, 384};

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
    u32 nFreq;
    u8 nEn;

    if (u32Clk == 0)
    {
        nFreq = 0;
        nEn = 0;
    }
    else
    {
        nFreq = (u32Clk == 320000000) ? 0 : (u32Clk == 288000000) ? 1 : (u32Clk == 216000000) ? 2 : (u32Clk == 192000000) ? 3 : (u32Clk == 0xa4cb800) ? 4 : (u32Clk == 0x75aef40) ? 5 : (u32Clk == 72000000) ? 6 : (u32Clk == 384000000) ? 7 : 0;
        nEn = 1;
    }
    HalClkgenCtrl(CLKGEN_ID_ISP_IMG,nFreq,nEn);
}

u32 HalIspGetDefaultClock(u32 *pu32DefClkIdx)
{
    *pu32DefClkIdx = 0;
    return 320000000;
}

u32 HalIspGetClockRateByIdx(u32 u32Idx)
{
    return g_stIspClkRate[u32Idx];
}

u32 HalIspGetSupportClockNum(void)
{
    return 8;
}
