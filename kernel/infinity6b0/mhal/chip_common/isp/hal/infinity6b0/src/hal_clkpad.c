#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../inc/hal_clkpad.h"
#include "../../../common/iNfinity6b0_reg_CLKGEN.h"
#include "../../../drv/inc/isplog.h"
#include "../../../common/isp_mem_api.h"
#include "cam_os_wrapper.h"

int HalClkgenCtrl(ClkgenId_e nId, unsigned int nFreq, unsigned char nEn);
int HalClkgenGetFreq(ClkgenId_e nId, unsigned int *pFreq, unsigned char *pEn);
int HalIspClkgenToId(unsigned int u32SetFreq);
void HalIspSetClockRate(unsigned int u32Clk);
unsigned int HalIspGetDefaultClock(unsigned int *pu32DefClkIdx);
unsigned int HalIspGetClockRateByIdx(unsigned int u32Idx);
unsigned int HalIspGetSupportClockNum(void);

static const unsigned int g_stIspClkRate[8] = {0x75AEF40, 0x5204180, 0x44AA200, 0xCDFE600, 0x8954400, 0xA4CB800, 0xB71B000, 0xE4E1C00};

int HalClkgenCtrl(ClkgenId_e nId, unsigned int nFreq, unsigned char nEn)
{
    void *pvVar1;
    u32 uVar2;
    int iVar3;

    pvVar1 = IspSysGetRegBase();
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1c) < 0)
    {
        CamOsPrintf("pclkgen_cfg: 0x%X\n",(int)pvVar1 + 0x207000);
    }
    if (nId == CLKGEN_ID_ISP_IMG)
    {
        uVar2 = nFreq << 2;
        if (nEn == 0)
        {
            uVar2 = uVar2 | 1;
        }
        *(volatile u32 *)((int)pvVar1 + 0x207184) = *(volatile u32 *)((int)pvVar1 + 0x207184) & 0xffffe0ff | (uVar2 & 0x1d) << 8;
        return 0;
    }
    if (nId < (CLKGEN_ID_SR1_MCLK|CLKGEN_ID_SR0_MCLK))
    {
        iVar3 = 0;
    }
    else
    {
        iVar3 = -1;
    }
    return iVar3;
}

int HalClkgenGetFreq(ClkgenId_e nId, unsigned int *pFreq, unsigned char *pEn)
{
    void *pvVar1;
    int iVar2;
    u32 u32Freq[8];

    u32Freq[0] = 0x7b;
    u32Freq[1] = 0x56;
    u32Freq[2] = 0x48;
    u32Freq[3] = 0xd8;
    u32Freq[4] = 0x90;
    u32Freq[5] = 0xac;
    u32Freq[6] = 0xc0;
    u32Freq[7] = 0xf0;
    pvVar1 = IspSysGetRegBase();
    if (nId == CLKGEN_ID_ISP_IMG)
    {
        *pEn = (u8)((u32)(*(volatile int *)((int)pvVar1 + 0x207184) << 0x17) >> 0x1f) ^ 1;
        *pFreq = u32Freq[(*(volatile u32 *)((int)pvVar1 + 0x207184) & 0x1fff) >> 10];
        iVar2 = 0;
    }
    else
    {
        iVar2 = -1;
    }
    return iVar2;
}

int HalIspClkgenToId(unsigned int u32SetFreq)
{
    int i;
    u32 u32Freq[8] = {123, 86, 72, 216, 144, 172, 192, 240};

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

void HalIspSetClockRate(unsigned int u32Clk)
{
    u32 nFreq;
    u8 nEn;

    if (u32Clk == 0)
    {
        nEn = 0;
        nFreq = 0;
    }
    else
    {
        if (u32Clk == 0x75aef40)
        {
            nFreq = 0;
        }
        else if (u32Clk == 86000000)
        {
            nFreq = 1;
        }
        else if (u32Clk == 72000000)
        {
            nFreq = 2;
        }
        else if (u32Clk == 216000000)
        {
            nFreq = 3;
        }
        else if (u32Clk == 144000000)
        {
            nFreq = 4;
        }
        else if (u32Clk == 0xa4cb800)
        {
            nFreq = 5;
        }
        else if (u32Clk == 192000000)
        {
            nFreq = 6;
        }
        else if (u32Clk == 240000000)
        {
            nFreq = 7;
        }
        else
        {
            nFreq = 0;
        }
        nEn = 1;
    }
    HalClkgenCtrl(CLKGEN_ID_ISP_IMG,nFreq,nEn);
}

unsigned int HalIspGetDefaultClock(unsigned int *pu32DefClkIdx)
{
    *pu32DefClkIdx = 5;
    return 0xa4cb800;
}

unsigned int HalIspGetClockRateByIdx(unsigned int u32Idx)
{
    return g_stIspClkRate[u32Idx];
}

unsigned int HalIspGetSupportClockNum(void)
{
    return 8;
}
