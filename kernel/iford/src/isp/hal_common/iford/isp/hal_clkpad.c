#include "../iford_reg_CLKGEN.h"
#include "mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../../drv_ms_isp_general.h"
#include "../hal_clkpad.h"
#include "../../isplog.h"
#include "../../isp_mem_api.h"
#include "cam_os_wrapper.h"

static u32 g_stIspClkRate[4] = {0x112a8800, 0xe4e1c00, 0xb71b000, 0x1312d000};

int HalClkgenCtrl(u32 nDevId, ClkgenId_e nId, u32 nFreq, u8 nEn);
int HalClkgenGetFreq(u32 nDevId, ClkgenId_e nId, u32 *pFreq, u8 *pEn);
u32 HalIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx);
u32 HalIspGetClockRateByIdx(u32 nDevId, u32 u32Idx);
u32 HalIspGetSupportClockNum(u32 nDevId);

int HalClkgenCtrl(u32 nDevId, ClkgenId_e nId, u32 nFreq, u8 nEn)
{
    volatile iford_reg_CLKGEN *pstPclkGenCfg = (volatile iford_reg_CLKGEN *)(IspSysGetRegBase() + 0x207000);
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
    int iVar1;
    u32 u32Freq[4];

    u32Freq[0] = 0x120;
    u32Freq[1] = 0xf0;
    u32Freq[2] = 0xc0;
    u32Freq[3] = 0x140;
    iVar1 = (int)IspSysGetRegBase();
    if (nId == E_CLKGEN_ID_ISP_IMG)
    {
        *pEn = ~*(u8 *)(iVar1 + 0x207185) & 1;
        *pFreq = *(u32 *)((int)u32Freq + (*(u8 *)(iVar1 + 0x207185) & 0x1c));
        iVar1 = 0;
    }
    else
        iVar1 = -1;
    return iVar1;
}

int HalIspClkgenToId(u32 nDevId, u32 u32SetFreq)
{
    int iVar1;
    u32 *puVar2;
    u32 u32Freq[4];

    u32Freq[0] = 0x120;
    u32Freq[1] = 0xf0;
    u32Freq[2] = 0xc0;
    u32Freq[3] = 0x140;
    if (3 < u32SetFreq)
    {
        iVar1 = 0;
        puVar2 = u32Freq;
        if (999999 < u32SetFreq)
            u32SetFreq = u32SetFreq / 1000000;
        do
        {
            if (*puVar2 == u32SetFreq)
                return iVar1;
            iVar1 = iVar1 + 1;
            puVar2 = puVar2 + 1;
        } while (iVar1 != 4);
        u32SetFreq = 0xffffffff;
    }
    return u32SetFreq;
}

void HalIspSetClockRate(u32 nDevId, u32 u32Clk)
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
        if (u32Clk == 288000000)
        {
            nFreq = 0;
        }
        else if (u32Clk == 240000000)
        {
            nFreq = 1;
        }
        else if (u32Clk == 192000000)
        {
            nFreq = 2;
        }
        else if (u32Clk == 320000000)
        {
            nFreq = 3;
        }
        else
            nFreq = 0;
        nEn = 1;
    }
    HalClkgenCtrl(nDevId,E_CLKGEN_ID_ISP_IMG,nFreq,nEn);
}

u32 HalIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx)
{
    if (pu32DefClkIdx)
        *pu32DefClkIdx = 0;
    return g_stIspClkRate[0];
}

u32 HalIspGetClockRateByIdx(u32 nDevId, u32 u32Idx)
{
    return g_stIspClkRate[u32Idx];
}

u32 HalIspGetSupportClockNum(u32 nDevId)
{
    return 0x4;
}

