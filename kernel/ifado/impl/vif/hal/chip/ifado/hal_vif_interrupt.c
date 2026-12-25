#include "cam_os_wrapper.h"
#include "../../pub/hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "reg_isp_vif.h"
#include "reg_isp_xvr.h"
#include "../../pub/hal_vif_interrupt.h"
#include "hal_vif.h"
#include "hal_vif_wdma.h"
#include "../../../drv/inc/drv_vif_utils.h"

void HAL_VIF_IspDmaMaskIntAll(void)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask  = 0xFFFF;
    reg->reg_c_irq_mask2 = 0xFFFF;
    reg->reg_c_irq_mask6 = 0xFFFF;
    reg->reg_c_irq_clr00 = 0xFF;
    reg->reg_c_irq_clr20 = 0xFF;
    reg->reg_c_irq_clr60 = 0xFF;
}

u32 HAL_VIF_IspDmaGetIntStatus1(void)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    return reg->reg_irq_final_status;
}

u32 HAL_VIF_IspDmaGetIntStatus2(void)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    return reg->reg_irq_final_status2;
}

u32 HAL_VIF_IspDmaGetIntStatus5(void)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    return reg->reg_irq_final_status5;
}

u32 HAL_VIF_IspDmaGetIntStatus6(void)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    return reg->reg_irq_final_status6;
}

void HAL_VIF_IspDmaMaskClear1(u32 nClear)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_clr00 |= nClear;
    reg->reg_c_irq_force &= ~nClear;
}

void HAL_VIF_IspDmaMaskClear2(u32 nClear)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_clr20 |= nClear;
    reg->reg_c_irq_force2 &= ~nClear;
}

void HAL_VIF_IspDmaMaskClear5(u32 nClear)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_clr50 |= nClear;
    reg->reg_c_irq_force5 &= ~nClear;
}

void HAL_VIF_IspDmaMaskClear6(u32 nClear)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_clr60 |= nClear;
    reg->reg_c_irq_force6 &= ~nClear;
}

void HAL_VIF_IspDmaMaskInt1(u32 nMask)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask |= nMask;
}

void HAL_VIF_IspDmaMaskInt2(u32 nMask)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask2 |= nMask;
}

void HAL_VIF_IspDmaMaskInt5(u32 nMask)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask5 |= nMask;
}

void HAL_VIF_IspDmaMaskInt6(u32 nMask)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask6 |= nMask;
}

void HAL_VIF_IspDmaUnMaskInt1(u32 nMask)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask &= ~nMask;
}

void HAL_VIF_IspDmaUnMaskInt2(u32 nMask)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask2 &= ~nMask;
}

void HAL_VIF_IspDmaUnMaskInt5(u32 nMask)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask5 &= ~nMask;
}

void HAL_VIF_IspDmaUnMaskInt6(u32 nMask)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    reg->reg_c_irq_mask6 &= ~nMask;
}

void HAL_VIF_IspDmaClearInt(volatile u32 *pnClear, u32 eIspScl_IntNum)
{
    *pnClear |= 1 << eIspScl_IntNum;
}

s32 HAL_VIF_IspDmaIsr(IspDmaIntResult_t *IspDmaIntResultWQ)
{
    volatile u32 clear1 = 0, clear2 = 0, clear5 = 0, clear6 = 0;
    volatile u32 status1 = HAL_VIF_IspDmaGetIntStatus1();
    volatile u32 status2 = HAL_VIF_IspDmaGetIntStatus2();
    volatile u32 status5 = HAL_VIF_IspDmaGetIntStatus5();
    volatile u32 status6 = HAL_VIF_IspDmaGetIntStatus6();
    u32 phy_id           = 0;
    u32 i;

    HAL_VIF_WdmaGateClkEn(0, 0);
    for (i = 0; i < 2; i++)
    {
        phy_id = DRV_VIF_SwIdMappingPhyId(i, 1, 2, 3);
        if ((status1 >> phy_id) & 1)
        {
            HAL_VIF_IspDmaClearInt(&clear1, phy_id);
            IspDmaIntResultWQ->IspDmaIntResultWQ |= 1 << i;
        }
        if ((status2 >> phy_id) & 1)
        {
            HAL_VIF_IspDmaClearInt(&clear2, phy_id);
            IspDmaIntResultWQ->IspDmaIntResultWQ2 |= 1 << i;
        }
        if ((status6 >> phy_id) & 1)
        {
            HAL_VIF_IspDmaClearInt(&clear6, phy_id);
            IspDmaIntResultWQ->IspDmaIntResultWQ6 |= 1 << i;
        }
    }
    if (status5 & 1)
    {
        HAL_VIF_IspDmaClearInt(&clear5, 0);
        IspDmaIntResultWQ->IspDmaIntResultWQ5 |= 1;
    }
    if (status5 & 2)
    {
        HAL_VIF_IspDmaClearInt(&clear5, 1);
        IspDmaIntResultWQ->IspDmaIntResultWQ5 |= 2;
    }
    HAL_VIF_IspDmaMaskClear1(clear1);
    HAL_VIF_IspDmaMaskClear2(clear2);
    HAL_VIF_IspDmaMaskClear5(clear5);
    HAL_VIF_IspDmaMaskClear6(clear6);
    HAL_VIF_WdmaGateClkEn(phy_id, 1);
    return 0;
}

void HAL_VIF_IspVifIntMask(u32 chn_id, u16 mask)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    mask &= 0xF;
    switch (chn_id % 4)
    {
        case 0:
            reg->reg_vif_ch0_new_irq_mask0 |= mask;
            break;
        case 1:
            reg->reg_vif_ch0_new_irq_mask1 |= mask;
            break;
        case 2:
            reg->reg_vif_ch0_new_irq_mask2 |= mask;
            break;
        case 3:
            reg->reg_vif_ch0_new_irq_mask3 |= mask;
            break;
    }
}

void HAL_VIF_IspVifIntUnMask(u32 chn_id, u16 mask)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    mask &= 0xF;
    switch (chn_id % 4)
    {
        case 0:
            reg->reg_vif_ch0_new_irq_mask0 &= ~mask;
            break;
        case 1:
            reg->reg_vif_ch0_new_irq_mask1 &= ~mask;
            break;
        case 2:
            reg->reg_vif_ch0_new_irq_mask2 &= ~mask;
            break;
        case 3:
            reg->reg_vif_ch0_new_irq_mask3 &= ~mask;
            break;
    }
}

u16 HAL_VIF_IspVifIntMaskGet(u32 chn_id)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u16 mask                             = 0;

    switch (chn_id % 4)
    {
        case 0:
            mask = reg->reg_vif_ch0_new_irq_mask0;
            break;
        case 1:
            mask = reg->reg_vif_ch0_new_irq_mask1;
            break;
        case 2:
            mask = reg->reg_vif_ch0_new_irq_mask2;
            break;
        case 3:
            mask = reg->reg_vif_ch0_new_irq_mask3;
            break;
    }
    return mask;
}

void HAL_VIF_IspVifIntForce(u32 chn_id, u32 mask)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_new_irq_force = mask << ((chn_id % 4) * 4);
}

void HAL_VIF_IspVifIntClr(u32 chn_id, u32 mask)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_new_irq_clr = mask << ((chn_id % 4) * 4);
}

u32 HAL_VIF_IspVifIntFinalStatus(u32 chn_id)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    return (reg->reg_vif_ch0_new_irq_final_status >> ((chn_id % 4) * 4)) & 0xF;
}

u32 HAL_VIF_IspVifIntRawStatus(u32 chn_id)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    return reg->reg_vif_ch0_new_irq_raw_status >> ((chn_id % 4) * 4);
}
