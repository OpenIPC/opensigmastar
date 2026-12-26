#include "../ifado_reg_CLKGEN.h"
#include "../../../../sys/hal_common/mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../../drv_ms_isp_general.h"
#include "../hal_clkpad.h"
#include "../../isplog.h"
#include "../../isp_mem_api.h"
#include "cam_os_wrapper.h"

static const u32 g_stIspClkRate[8] = {172800000, 160000000, 144000000, 36000000, 108000000, 72000000, 54000000, 216000000};

int HalClkgenCtrl(u32 nDevId, ClkgenId_e nId, u32 nFreq, u8 nEn);
int HalClkgenGetFreq(u32 nDevId, ClkgenId_e nId, u32 *pFreq, u8 *pEn);
u32 HalIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx);
u32 HalIspGetClockRateByIdx(u32 nDevId, u32 u32Idx);
u32 HalIspGetSupportClockNum(u32 nDevId);

int HalClkgenCtrl(u32 nDevId, ClkgenId_e nId, u32 nFreq, u8 nEn)
{
    volatile ifado_reg_CLKGEN *pstPclkGenCfg = (volatile ifado_reg_CLKGEN *)(IspSysGetRegBase() + 0x207000);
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
    volatile ifado_reg_CLKGEN *pstPclkGenCfg = (volatile ifado_reg_CLKGEN *)(IspSysGetRegBase() + 0x207000);

    switch (nId)
    {
    case E_CLKGEN_ID_ISP_IMG:
        *pEn = (pstPclkGenCfg->reg_ckg_isp & 0x1) ? 0 : 1;
        *pFreq = g_stIspClkRate[(pstPclkGenCfg->reg_ckg_isp >> 2) & 0x7];
        break;
    default:
        return -1;
    }
    return 0;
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
    return 8;
}

