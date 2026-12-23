#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../inc/hal_clkpad.h"
#include "../pub/infinity6c_reg_CLKGEN.h"
#include "../../../drv/inc/isplog.h"
#include "../../../common/isp_mem_api.h"

int HalClkgenCtrl(u32 nDevId, ClkgenId_e nId, u32 nFreq, u8 nEn);
int HalClkgenGetFreq(u32 nDevId, ClkgenId_e nId, u32 *pFreq, u8 *pEn);
int HalIspClkgenToId(u32 nDevId, u32 u32SetFreq);
void HalIspSetClockRate(u32 nDevId, u32 u32Clk);
u32 HalIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx);
u32 HalIspGetClockRateByIdx(u32 nDevId, u32 u32Idx);
u32 HalIspGetSupportClockNum(u32 nDevId);

static u32 g_stIspClkRate[8] = {320000000, 288000000, 216000000, 192000000, 172000000, 123000000, 72000000, 384000000};

int HalClkgenCtrl(u32 nDevId, ClkgenId_e nId, u32 nFreq, u8 nEn)
{
    volatile infinity6c_reg_CLKGEN *pstPclkGenCfg = (volatile infinity6c_reg_CLKGEN *)(IspSysGetRegBase() + 0x207000);
    u8 u8ClkDis = nEn ? 0 : 1;
    u8 u8ClkInv = 0;

    if (IspLogGetEn() & 0x8)
        CamOsPrintf(KERN_WARNING "pstPclkGenCfg: 0x%p\n", pstPclkGenCfg);

    switch (nId)
    {
    case E_CLKGEN_ID_ISP_IMG:
        pstPclkGenCfg->reg_ckg_isp = u8ClkDis | (u8ClkInv << 1) | (nFreq << 2);
        break;
    case E_CLKGEN_ID_SR0_MCLK:
    case E_CLKGEN_ID_SR1_MCLK:
        break;
    default:
        return -1;
    }
    return 0;
}

int HalClkgenGetFreq(u32 nDevId, ClkgenId_e nId, u32 *pFreq, u8 *pEn)
{
    u32 u32Freq[8] = {320, 288, 216, 192, 172, 123, 72, 384};
    volatile infinity6c_reg_CLKGEN *pstPclkGenCfg = (volatile infinity6c_reg_CLKGEN *)(IspSysGetRegBase() + 0x207000);

    switch (nId)
    {
    case E_CLKGEN_ID_ISP_IMG:
        *pEn = (pstPclkGenCfg->reg_ckg_isp & 0x1) ? 0 : 1;
        *pFreq = u32Freq[(pstPclkGenCfg->reg_ckg_isp >> 2) & 0x7];
        break;
    default:
        return -1;
    }
    return 0;
}

int HalIspClkgenToId(u32 nDevId, u32 u32SetFreq)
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

void HalIspSetClockRate(u32 nDevId, u32 u32Clk)
{
    u16 u16Val;

    if (u32Clk == 0)
    {
        HalClkgenCtrl(nDevId, E_CLKGEN_ID_ISP_IMG, 0, 0);
        return;
    }

    switch (u32Clk)
    {
    case 320000000:
        u16Val = 0;
        break;
    case 288000000:
        u16Val = 1;
        break;
    case 216000000:
        u16Val = 2;
        break;
    case 192000000:
        u16Val = 3;
        break;
    case 172000000:
        u16Val = 4;
        break;
    case 123000000:
        u16Val = 5;
        break;
    case 72000000:
        u16Val = 6;
        break;
    case 384000000:
        u16Val = 7;
        break;
    default:
        u16Val = 0;
        break;
    }
    HalClkgenCtrl(nDevId, E_CLKGEN_ID_ISP_IMG, u16Val, 1);
}

u32 HalIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx)
{
    u32 u32DefClkVal = 320000000;

    *pu32DefClkIdx = 0;
    return u32DefClkVal;
}

u32 HalIspGetClockRateByIdx(u32 nDevId, u32 u32Idx)
{
    return g_stIspClkRate[u32Idx];
}

u32 HalIspGetSupportClockNum(u32 nDevId)
{
    return 8;
}
