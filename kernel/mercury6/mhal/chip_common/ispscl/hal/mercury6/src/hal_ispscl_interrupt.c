#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/Mercury6_reg_isp_3dnr0.h"
#include "../pub/Mercury6_reg_isp_3dnr1.h"
#include "../pub/Mercury6_reg_isp_3dnr2.h"
#include "../pub/Mercury6_reg_isp_3dnr3.h"
#include "../pub/Mercury6_reg_isp_3dnr4.h"
#include "../pub/Mercury6_reg_isp_3dnr5.h"
#include "../pub/Mercury6_reg_isp_af.h"
#include "../pub/Mercury6_reg_isp_af1.h"
#include "../pub/Mercury6_reg_isp_alsc.h"
#include "../pub/Mercury6_reg_isp_bnr.h"
#include "../pub/Mercury6_reg_isp_bpfc.h"
#include "../pub/Mercury6_reg_isp_ci.h"
#include "../pub/Mercury6_reg_isp_ct_spk.h"
#include "../pub/Mercury6_reg_isp_decomp.h"
#include "../pub/Mercury6_reg_isp_dma_fbc.h"
#include "../pub/Mercury6_reg_isp_dma0.h"
#include "../pub/Mercury6_reg_isp_dma1.h"
#include "../pub/Mercury6_reg_isp_dma420.h"
#include "../pub/Mercury6_reg_isp_dpc.h"
#include "../pub/Mercury6_reg_isp_fbcd.h"
#include "../pub/Mercury6_reg_isp_gain0.h"
#include "../pub/Mercury6_reg_isp_gain1.h"
#include "../pub/Mercury6_reg_isp_hdr.h"
#include "../pub/Mercury6_reg_isp_log.h"
#include "../pub/Mercury6_reg_isp_lsc.h"
#include "../pub/Mercury6_reg_isp_mlnr0.h"
#include "../pub/Mercury6_reg_isp_mlnr1.h"
#include "../pub/Mercury6_reg_isp_mload.h"
#include "../pub/Mercury6_reg_isp_pxl0.h"
#include "../pub/Mercury6_reg_isp_pxl1.h"
#include "../pub/Mercury6_reg_isp_rgbir.h"
#include "../pub/Mercury6_reg_isp_rot.h"
#include "../pub/Mercury6_reg_isp_shp.h"
#include "../pub/Mercury6_reg_isp_sta.h"
#include "../pub/Mercury6_reg_isp_wdr0.h"
#include "../pub/Mercury6_reg_isp_wdr1.h"
#include "../pub/Mercury6_reg_isp_xnr.h"
#include "../pub/Mercury6_reg_isp_xvr.h"
#include "../pub/Mercury6_reg_isp_yee0.h"
#include "../pub/Mercury6_reg_isp_yee1.h"
#include "../pub/Mercury6_reg_isp_yee2.h"
#include "../pub/Mercury6_reg_isp_yuv.h"
#include "../pub/Mercury6_reg_isp0.h"
#include "../pub/Mercury6_reg_isp1.h"
#include "../pub/Mercury6_reg_isp_scl.h"
#include "../pub/Mercury6_reg_isp_yuv2bay.h"
#include "../pub/hal_ispscl.h"
#include "../inc/hal_ispscl_private.h"
#include "../pub/hal_ispscl_interrupt.h"

static volatile u32 u4IspSclIntDefDisable[6] = {0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF0, 0xFFFF};

void HalIspScl_DisableInt(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask = 0xFFFF;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask2 = 0xFFFF;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask3 = 0xFFFF;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask4 = 0xFFFF;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask5 = 0xFFFF;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask6 = 0xFFFF;
    }
}

void HalIspScl_EnableInt(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask = u4IspSclIntDefDisable[0];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask2 = u4IspSclIntDefDisable[1];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask3 = u4IspSclIntDefDisable[2];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask4 = u4IspSclIntDefDisable[3];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask5 = u4IspSclIntDefDisable[4];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask6 = u4IspSclIntDefDisable[5];

        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr = ~u4IspSclIntDefDisable[0];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr2 = ~u4IspSclIntDefDisable[1];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr3 = ~u4IspSclIntDefDisable[2];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr4 = ~u4IspSclIntDefDisable[3];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr5 = ~u4IspSclIntDefDisable[4];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr6 = ~u4IspSclIntDefDisable[5];
    }
}

void HalIspScl_MaskIntAll(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        HalIspScl_DisableInt(pIspSclHalHnd);

        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr = ~u4IspSclIntDefDisable[0];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr2 = ~u4IspSclIntDefDisable[1];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr3 = ~u4IspSclIntDefDisable[2];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr4 = ~u4IspSclIntDefDisable[3];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr5 = ~u4IspSclIntDefDisable[4];
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr6 = ~u4IspSclIntDefDisable[5];
    }
}

unsigned int HalIspScl_GetIntStatus1(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    return pIspSclHalHandle ? (~pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask & pIspSclHalHandle->isp_xvr_cfg->reg_irq_final_status) : 0;
}

unsigned int HalIspScl_GetIntStatus2(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    return pIspSclHalHandle ? (~pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask2 & pIspSclHalHandle->isp_xvr_cfg->reg_irq_final_status2) : 0;
}

unsigned int HalIspScl_GetIntStatus3(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    return pIspSclHalHandle ? (~pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask3 & pIspSclHalHandle->isp_xvr_cfg->reg_irq_final_status3) : 0;
}

unsigned int HalIspScl_GetIntStatus4(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    return pIspSclHalHandle ? (~pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask4 & pIspSclHalHandle->isp_xvr_cfg->reg_irq_final_status4) : 0;
}

unsigned int HalIspScl_GetIntStatus5(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    return pIspSclHalHandle ? (~pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask5 & pIspSclHalHandle->isp_xvr_cfg->reg_irq_final_status5) : 0;
}

unsigned int HalIspScl_GetIntStatus6(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    return pIspSclHalHandle ? (~pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask6 & pIspSclHalHandle->isp_xvr_cfg->reg_irq_final_status6) : 0;
}

void HalIspScl_MaskClear1(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr |= nClear;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_force &= ~nClear;
    }
}

void HalIspScl_MaskClear2(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr2 |= nClear;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_force2 &= ~nClear;
    }
}

void HalIspScl_MaskClear3(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr3 |= nClear;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_force3 &= ~nClear;
    }
}

void HalIspScl_MaskClear4(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr4 |= nClear;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_force4 &= ~nClear;
    }
}

void HalIspScl_MaskClear5(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr5 |= nClear;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_force5 &= ~nClear;
    }
}

void HalIspScl_MaskClear6(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nClear)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
    {
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_clr6 |= nClear;
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_force6 &= ~nClear;
    }
}

void HalIspScl_MaskInt1(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask |= nMask | u4IspSclIntDefDisable[0];
}

void HalIspScl_MaskInt2(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask2 |= nMask | u4IspSclIntDefDisable[0];
}

void HalIspScl_MaskInt3(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask3 |= nMask | u4IspSclIntDefDisable[0];
}

void HalIspScl_MaskInt4(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask4 |= nMask | u4IspSclIntDefDisable[0];
}

void HalIspScl_MaskInt5(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask5 |= nMask | u4IspSclIntDefDisable[0];
}

void HalIspScl_MaskInt6(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned int nMask)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
        pIspSclHalHandle->isp_xvr_cfg->reg_c_irq_mask6 |= nMask | u4IspSclIntDefDisable[0];
}

inline void HalIspScl_ClearInt(ISPSCL_HAL_HANDLE pIspSclHalHnd, volatile unsigned int *pnClear, ISPSCL_INT_STATUS eIspScl_IntNum)
{
    *pnClear |= (1 << eIspScl_IntNum);
}

IspSclIntStatisCnt_t gIspSclIntCnts;

u32 HalIspScl_Isr(ISPSCL_HAL_HANDLE pIspSclHalHnd, u32 *pu32IspSclIsrParamWQ)
{
    u32 nIspSclIntResultWQ = 0;
    volatile u32 u4Clear = 0;
    volatile u32 u4Clear2 = 0;
    volatile u32 u4Clear3 = 0;
    volatile u32 u4Clear4 = 0;
    volatile u32 u4Clear5 = 0;
    volatile u32 u4Clear6 = 0;
    volatile u32 u4Status;
    volatile u32 u4Status2;
    volatile u32 u4Status3;
    volatile u32 u4Status4;
    volatile u32 u4Status5;
    volatile u32 u4Status6;

    u4Status = HalIspScl_GetIntStatus1(pIspSclHalHnd);
    u4Status2 = HalIspScl_GetIntStatus2(pIspSclHalHnd);
    u4Status3 = HalIspScl_GetIntStatus3(pIspSclHalHnd);
    u4Status4 = HalIspScl_GetIntStatus4(pIspSclHalHnd);
    u4Status5 = HalIspScl_GetIntStatus5(pIspSclHalHnd);
    u4Status6 = HalIspScl_GetIntStatus6(pIspSclHalHnd);

    if (u4Status & (1 << ISPSCL_INT_WDMA0_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA0_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA0_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA0_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA1_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA1_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA1_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA1_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA2_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA2_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA2_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA2_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA3_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA3_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA3_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA3_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA4_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA4_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA4_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA4_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA5_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA5_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA5_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA5_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA6_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA6_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA6_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA6_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA7_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA7_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA7_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA7_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA8_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA8_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA8_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA8_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA9_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA9_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA9_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA9_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA10_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA10_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA10_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA10_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA11_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA11_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA11_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA11_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA12_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA12_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA12_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA12_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA13_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA13_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA13_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA13_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA14_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA14_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA14_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA14_DONE);
    }

    if (u4Status & (1 << ISPSCL_INT_WDMA15_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear, ISPSCL_INT_WDMA15_DONE);
        gIspSclIntCnts.nIspSclIntCnt[ISPSCL_INT_WDMA15_DONE]++;
        nIspSclIntResultWQ |= (1 << ISPSCL_INT_WDMA15_DONE);
    }

    if (u4Status5 & (1 << 0))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear5, 0);
        gIspSclIntCnts.nIspSclInt5Cnt[0]++;
    }

    if (u4Status5 & (1 << 1))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear5, 1);
        gIspSclIntCnts.nIspSclInt5Cnt[1]++;
    }

    if (u4Status5 & (1 << 2))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear5, 2);
        gIspSclIntCnts.nIspSclInt5Cnt[2]++;
    }

    if (u4Status5 & (1 << 3))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear5, 3);
        gIspSclIntCnts.nIspSclInt5Cnt[3]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA0_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA0_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA0_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA1_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA1_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA1_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA2_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA2_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA2_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA3_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA3_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA3_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA4_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA4_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA4_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA5_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA5_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA5_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA6_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA6_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA6_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA7_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA7_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA7_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA8_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA8_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA8_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA9_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA9_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA9_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA10_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA10_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA10_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA11_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA11_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA11_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA12_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA12_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA12_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA13_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA13_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA13_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA14_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA14_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA14_DONE]++;
    }

    if (u4Status6 & (1 << ISPSCL_INT_WDMA15_DONE))
    {
        HalIspScl_ClearInt(pIspSclHalHnd, &u4Clear6, ISPSCL_INT_WDMA15_DONE);
        gIspSclIntCnts.nIspSclInt6Cnt[ISPSCL_INT_WDMA15_DONE]++;
    }

    HalIspScl_MaskClear1(pIspSclHalHnd, u4Clear);
    HalIspScl_MaskClear2(pIspSclHalHnd, u4Clear2);
    HalIspScl_MaskClear3(pIspSclHalHnd, u4Clear3);
    HalIspScl_MaskClear4(pIspSclHalHnd, u4Clear4);
    HalIspScl_MaskClear5(pIspSclHalHnd, u4Clear5);
    HalIspScl_MaskClear6(pIspSclHalHnd, u4Clear6);

    return nIspSclIntResultWQ;
}

int HalIspScl_ShowInts(char *sBuf, u32 nStrLen)
{
    int iFilled = 0;
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_DONE", gIspSclIntCnts.nIspSclIntCnt[0]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_DONE", gIspSclIntCnts.nIspSclIntCnt[1]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_DONE", gIspSclIntCnts.nIspSclIntCnt[2]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_DONE", gIspSclIntCnts.nIspSclIntCnt[3]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA4_DONE", gIspSclIntCnts.nIspSclIntCnt[4]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA5_DONE", gIspSclIntCnts.nIspSclIntCnt[5]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA6_DONE", gIspSclIntCnts.nIspSclIntCnt[6]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA7_DONE", gIspSclIntCnts.nIspSclIntCnt[7]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA8_DONE", gIspSclIntCnts.nIspSclIntCnt[8]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA9_DONE", gIspSclIntCnts.nIspSclIntCnt[9]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA10_DONE", gIspSclIntCnts.nIspSclIntCnt[10]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA11_DONE", gIspSclIntCnts.nIspSclIntCnt[11]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA12_DONE", gIspSclIntCnts.nIspSclIntCnt[12]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA13_DONE", gIspSclIntCnts.nIspSclIntCnt[13]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA14_DONE", gIspSclIntCnts.nIspSclIntCnt[14]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA15_DONE", gIspSclIntCnts.nIspSclIntCnt[15]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_ST", gIspSclIntCnts.nIspSclInt6Cnt[0]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_ST", gIspSclIntCnts.nIspSclInt6Cnt[1]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_ST", gIspSclIntCnts.nIspSclInt6Cnt[2]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_ST", gIspSclIntCnts.nIspSclInt6Cnt[3]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA4_ST", gIspSclIntCnts.nIspSclInt6Cnt[4]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA5_ST", gIspSclIntCnts.nIspSclInt6Cnt[5]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA6_ST", gIspSclIntCnts.nIspSclInt6Cnt[6]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA7_ST", gIspSclIntCnts.nIspSclInt6Cnt[7]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA8_ST", gIspSclIntCnts.nIspSclInt6Cnt[8]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA9_ST", gIspSclIntCnts.nIspSclInt6Cnt[9]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA10_ST", gIspSclIntCnts.nIspSclInt6Cnt[10]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA11_ST", gIspSclIntCnts.nIspSclInt6Cnt[11]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA12_ST", gIspSclIntCnts.nIspSclInt6Cnt[12]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA13_ST", gIspSclIntCnts.nIspSclInt6Cnt[13]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA14_ST", gIspSclIntCnts.nIspSclInt6Cnt[14]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA15_ST", gIspSclIntCnts.nIspSclInt6Cnt[15]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "FIFO0_FULL", gIspSclIntCnts.nIspSclInt5Cnt[0]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "FIFO1_FULL", gIspSclIntCnts.nIspSclInt5Cnt[1]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "FIFO2_FULL", gIspSclIntCnts.nIspSclInt5Cnt[2]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "FIFO3_FULL", gIspSclIntCnts.nIspSclInt5Cnt[3]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "\n");

    return iFilled;
}
