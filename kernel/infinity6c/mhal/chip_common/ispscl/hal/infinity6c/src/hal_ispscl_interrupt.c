#include "cam_os_wrapper.h"
#include "../../../common/drv_ispscl_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/infinity6c_reg_isp_xvr.h"
#include "../pub/infinity6c_reg_isp0.h"
#include "../pub/infinity6c_reg_isp1.h"
#include "../pub/infinity6c_reg_isp_vif.h"
#include "../pub/hal_ispscl.h"
#include "../inc/hal_ispscl_private.h"
#include "../pub/hal_ispscl_interrupt.h"

void HalIspSclDisableInt(ISPSCL_HAL_HANDLE pIspSclHalHnd);
void HalIspSclEnableItuWdmaInt(ISPSCL_HAL_HANDLE pIspSclHalHnd);
void HalIspSclMaskIntAll(ISPSCL_HAL_HANDLE pIspSclHalHnd);
unsigned int HalIspSclGetIntStatus1(ISPSCL_HAL_HANDLE pIspSclHalHnd);
unsigned int HalIspSclGetIntStatus2(ISPSCL_HAL_HANDLE pIspSclHalHnd);
unsigned int HalIspSclGetIntStatus6(ISPSCL_HAL_HANDLE pIspSclHalHnd);
void HalIspSclMaskClear1(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear);
void HalIspSclMaskClear2(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear);
void HalIspSclMaskClear6(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear);
void HalIspSclMaskInt1(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask);
void HalIspSclMaskInt2(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask);
void HalIspSclMaskInt6(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask);
inline void HalIspSclClearInt(ISPSCL_HAL_HANDLE pIspSclHalHnd, volatile unsigned int *pnClear, u32 eIspScl_IntNum);
void HalIspSclSetVifDummy(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nBit);
int HalIspSclShowInts(u32 nDevId, char *sBuf, u32 nStrLen);

static volatile unsigned int g_au32IspSclIntDefDisable[8] = {0xFFCC, 0xFFCC, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF0, 0xFFFF, 0xFFFF};

#define ISPSCL_HAL(hnd) ((IspScl_Hal_Handle_t *)(hnd))

void HalIspSclDisableInt(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    if (pIspSclHalHnd)
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask = 0xFFFF;
}

void HalIspSclEnableInt(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    if (pIspSclHalHnd)
    {
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask = g_au32IspSclIntDefDisable[0];
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask2 = g_au32IspSclIntDefDisable[1];
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask6 = g_au32IspSclIntDefDisable[5];

        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr00 = ~g_au32IspSclIntDefDisable[0];
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr20 = ~g_au32IspSclIntDefDisable[1];
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr60 = ~g_au32IspSclIntDefDisable[5];
    }
}

void HalIspSclEnableItuWdmaInt(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
}

void HalIspSclMaskIntAll(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    if (pIspSclHalHnd)
    {
        HalIspSclDisableInt(pIspSclHalHnd);

        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr00 = ~g_au32IspSclIntDefDisable[0];
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr20 = ~g_au32IspSclIntDefDisable[1];
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr60 = ~g_au32IspSclIntDefDisable[5];
    }
}

unsigned int HalIspSclGetIntStatus1(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    return pIspSclHalHnd ? (~ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask & ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_irq_final_status) : 0;
}

unsigned int HalIspSclGetIntStatus2(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    return pIspSclHalHnd ? (~ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask2 & ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_irq_final_status2) : 0;
}

unsigned int HalIspSclGetIntStatus6(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    return pIspSclHalHnd ? (~ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask6 & ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_irq_final_status6) : 0;
}

void HalIspSclMaskClear1(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    if (pIspSclHalHnd)
    {
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr00 |= nClear;
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_force &= ~nClear;
    }
}

void HalIspSclMaskClear2(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    if (pIspSclHalHnd)
    {
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr20 |= nClear;
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_force2 &= ~nClear;
    }
}

void HalIspSclMaskClear6(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    if (pIspSclHalHnd)
    {
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_clr60 |= nClear;
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_force6 &= ~nClear;
    }
}

void HalIspSclMaskInt1(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    if (pIspSclHalHnd)
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask |= (nMask | g_au32IspSclIntDefDisable[0]);
}

void HalIspSclMaskInt2(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    if (pIspSclHalHnd)
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask2 |= (nMask | g_au32IspSclIntDefDisable[1]);
}

void HalIspSclMaskInt6(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    if (pIspSclHalHnd)
        ISPSCL_HAL(pIspSclHalHnd)->isp_xvr_cfg->reg_c_irq_mask6 |= (nMask | g_au32IspSclIntDefDisable[5]);
}

inline void HalIspSclClearInt(ISPSCL_HAL_HANDLE pIspSclHalHnd, volatile unsigned int *pnClear, u32 eIspScl_IntNum)
{
    *pnClear |= (1 << eIspScl_IntNum);
}

void HalIspSclSetVifDummy(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nBit)
{
    if (pIspSclHalHnd)
        ISPSCL_HAL(pIspSclHalHnd)->isp_vif_cfg->reg_vif_ch0_sw_used0 |= (1 << nBit);
}

IspSclIntStatisCnt_t gIspSclIntCnts[1];

s32 HalIspSclIsr(u32 nDevId, ISPSCL_HAL_HANDLE pIspSclHalHnd, u32 *pu32IspSclIsrParamWQ, ISPSCL_Int_Result_t *pstIspSclIntResultWQ)
{
    volatile u32 u4Clear = 0;
    volatile u32 u4Clear2 = 0;
    volatile u32 u4Clear6 = 0;
    volatile u32 u4Status;
    volatile u32 u4Status2;
    volatile u32 u4Status6;

    u4Status = HalIspSclGetIntStatus1(pIspSclHalHnd);
    u4Status2 = HalIspSclGetIntStatus2(pIspSclHalHnd);
    u4Status6 = HalIspSclGetIntStatus6(pIspSclHalHnd);

    if (u4Status & (1 << 0))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear, 0);
        gIspSclIntCnts[nDevId].nIspSclIntCnt[0]++;
        HalIspSclSetVifDummy(pIspSclHalHnd, 0);
        pstIspSclIntResultWQ->u64IspSclIntResultWQ |= (1ULL << 0);
    }

    if (u4Status & (1 << 1))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear, 1);
        gIspSclIntCnts[nDevId].nIspSclIntCnt[1]++;
        HalIspSclSetVifDummy(pIspSclHalHnd, 1);
        pstIspSclIntResultWQ->u64IspSclIntResultWQ |= (1ULL << 1);
    }

    if (u4Status & (1 << 4))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear, 4);
        gIspSclIntCnts[nDevId].nIspSclIntCnt[2]++;
        HalIspSclSetVifDummy(pIspSclHalHnd, 2);
        pstIspSclIntResultWQ->u64IspSclIntResultWQ |= (1ULL << 2);
    }

    if (u4Status & (1 << 5))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear, 5);
        gIspSclIntCnts[nDevId].nIspSclIntCnt[3]++;
        HalIspSclSetVifDummy(pIspSclHalHnd, 3);
        pstIspSclIntResultWQ->u64IspSclIntResultWQ |= (1ULL << 3);
    }

    if (u4Status2 & (1 << 0))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear2, 0);
        gIspSclIntCnts[nDevId].nIspSclInt2Cnt[0]++;
        pstIspSclIntResultWQ->u64IspSclIntResultWQ |= (1ULL << 32);
    }

    if (u4Status2 & (1 << 1))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear2, 1);
        gIspSclIntCnts[nDevId].nIspSclInt2Cnt[1]++;
        pstIspSclIntResultWQ->u64IspSclIntResultWQ |= (1ULL << 33);
    }

    if (u4Status2 & (1 << 4))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear2, 4);
        gIspSclIntCnts[nDevId].nIspSclInt2Cnt[2]++;
        pstIspSclIntResultWQ->u64IspSclIntResultWQ |= (1ULL << 34);
    }

    if (u4Status2 & (1 << 5))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear2, 5);
        gIspSclIntCnts[nDevId].nIspSclInt2Cnt[3]++;
        pstIspSclIntResultWQ->u64IspSclIntResultWQ |= (1ULL << 35);
    }

    if (u4Status6 & (1 << 0))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear6, 0);
        gIspSclIntCnts[nDevId].nIspSclInt6Cnt[0]++;
        pstIspSclIntResultWQ->u64IspSclIntResultWQ1 |= (1ULL << 0);
    }

    if (u4Status6 & (1 << 1))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear6, 1);
        gIspSclIntCnts[nDevId].nIspSclInt6Cnt[1]++;
        pstIspSclIntResultWQ->u64IspSclIntResultWQ1 |= (1ULL << 1);
    }

    if (u4Status6 & (1 << 2))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear6, 2);
        gIspSclIntCnts[nDevId].nIspSclInt6Cnt[2]++;
        pstIspSclIntResultWQ->u64IspSclIntResultWQ1 |= (1ULL << 2);
    }

    if (u4Status6 & (1 << 3))
    {
        HalIspSclClearInt(pIspSclHalHnd, &u4Clear6, 3);
        gIspSclIntCnts[nDevId].nIspSclInt6Cnt[3]++;
        pstIspSclIntResultWQ->u64IspSclIntResultWQ1 |= (1ULL << 3);
    }

    HalIspSclMaskClear1(pIspSclHalHnd, u4Clear);
    HalIspSclMaskClear2(pIspSclHalHnd, u4Clear2);
    HalIspSclMaskClear6(pIspSclHalHnd, u4Clear6);

    return 0;
}

int HalIspSclShowInts(u32 nDevId, char *sBuf, u32 nStrLen)
{
    int iFilled = 0;
    char *sStr = sBuf;

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_DONE", gIspSclIntCnts[nDevId].nIspSclIntCnt[0]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_DONE", gIspSclIntCnts[nDevId].nIspSclIntCnt[1]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_DONE", gIspSclIntCnts[nDevId].nIspSclIntCnt[2]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_DONE", gIspSclIntCnts[nDevId].nIspSclIntCnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "WDMA0_LINE_CNT_HIT", gIspSclIntCnts[nDevId].nIspSclInt2Cnt[0]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "WDMA1_LINE_CNT_HIT", gIspSclIntCnts[nDevId].nIspSclInt2Cnt[1]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "WDMA2_LINE_CNT_HIT", gIspSclIntCnts[nDevId].nIspSclInt2Cnt[4]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "WDMA3_LINE_CNT_HIT", gIspSclIntCnts[nDevId].nIspSclInt2Cnt[5]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_ST", gIspSclIntCnts[nDevId].nIspSclInt6Cnt[0]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_ST", gIspSclIntCnts[nDevId].nIspSclInt6Cnt[1]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_ST", gIspSclIntCnts[nDevId].nIspSclInt6Cnt[2]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_ST", gIspSclIntCnts[nDevId].nIspSclInt6Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "\n");

    return iFilled;
}
