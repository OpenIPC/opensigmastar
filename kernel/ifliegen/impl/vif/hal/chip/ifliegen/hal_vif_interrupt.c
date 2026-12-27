#include "cam_os_wrapper.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_log.h"
#include "reg_isp_vif.h"
#include "reg_isp_xvr.h"
#include "hal_vif_interrupt.h"
#include "hal_vif.h"
#include "hal_vif_wdma.h"
#include "drv_vif_utils.h"
#include "vif_macros.h"

void HAL_VIF_IspDmaMaskIntAll(void)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    xvrCfg->reg_c_irq_mask1 = 0xFFFF;
    xvrCfg->reg_c_irq_mask2 = 0xFFFF;
    xvrCfg->reg_c_irq_clr1  = 0xFFFF;
    xvrCfg->reg_c_irq_clr2  = 0xFFFF;
}

u32 HAL_VIF_IspDmaGetIntStatus1(u32 wdma_id)
{
    u32                   status = 0;
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    if (wdma_id <= 3)
    {
        status = (xvrCfg->reg_irq_final_status1 >> (wdma_id * 4)) & 0xF;
    }
    else if (wdma_id >= 4 && wdma_id <= 7)
    {
        status = (xvrCfg->reg_irq_final_status2 >> ((wdma_id % 4) * 4)) & 0xF;
    }
    else
    {
        VIF_DRV_ERR("[%s] %d wdma_id(%u) not supported!\n", __FUNCTION__, 52, wdma_id);
    }
    return status;
}

u32 HAL_VIF_IspDmaGetIntStatus3(void)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    return xvrCfg->reg_irq_final_status3 & 0xF;
}

void HAL_VIF_IspDmaMaskClear3(u32 nClear)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    xvrCfg->reg_c_irq_clr3 |= nClear;
    xvrCfg->reg_c_irq_force3 &= ~nClear;
}

u32 HAL_VIF_IspDmaGetIntStatus5(void)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    return xvrCfg->reg_irq_final_status5 & 0xF;
}

void HAL_VIF_IspDmaMaskClear1(u32 wdma_id, u32 nClear)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    if (wdma_id <= 3)
    {
        xvrCfg->reg_c_irq_clr1 |= nClear << (wdma_id * 4);
        xvrCfg->reg_c_irq_force1 &= ~nClear << (wdma_id * 4);
    }
    else if (wdma_id >= 4 && wdma_id <= 7)
    {
        xvrCfg->reg_c_irq_clr2 |= nClear << ((wdma_id % 4) * 4);
        xvrCfg->reg_c_irq_force2 &= ~nClear << ((wdma_id % 4) * 4);
    }
    else
    {
        VIF_DRV_ERR("[%s] %d wdma_id(%u) not supported!\n", __FUNCTION__, 96, wdma_id);
    }
}

void HAL_VIF_IspDmaMaskClear5(u32 nClear)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    xvrCfg->reg_c_irq_clr5 |= nClear;
    xvrCfg->reg_c_irq_force5 &= ~nClear;
}

void HAL_VIF_IspDmaMaskInt5(u32 nMask)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    xvrCfg->reg_c_irq_mask5 |= nMask & 0xF;
}

void HAL_VIF_IspDmaMaskInt1(u32 wdma_id, u32 nMask)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    if (wdma_id <= 3)
    {
        xvrCfg->reg_c_irq_mask1 |= (nMask & 0xF) << (wdma_id * 4);
    }
    else if (wdma_id >= 4 && wdma_id <= 7)
    {
        xvrCfg->reg_c_irq_mask2 |= (nMask & 0xF) << ((wdma_id % 4) * 4);
    }
    else
    {
        VIF_DRV_ERR("[%s] %d wdma_id(%u) not supported!\n", __FUNCTION__, 129, wdma_id);
    }
}

void HAL_VIF_IspDmaUnMaskInt1(u32 wdma_id, u32 nMask)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    if (wdma_id <= 3)
    {
        xvrCfg->reg_c_irq_mask1 &= ~((nMask & 0xF) << (wdma_id * 4));
    }
    else if (wdma_id >= 4 && wdma_id <= 7)
    {
        xvrCfg->reg_c_irq_mask2 &= ~((nMask & 0xF) << ((wdma_id % 4) * 4));
    }
    else
    {
        VIF_DRV_ERR("[%s] %d wdma_id(%u) not supported!\n", __FUNCTION__, 147, wdma_id);
    }
}

void HAL_VIF_IspDmaUnMaskInt3(u32 nMask)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    xvrCfg->reg_c_irq_mask3 &= ~(nMask & 0xF);
}

void HAL_VIF_IspDmaMaskInt3(u32 nMask)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    xvrCfg->reg_c_irq_mask3 |= nMask & 0xF;
}

void HAL_VIF_IspDmaUnMaskInt5(u32 nMask)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    xvrCfg->reg_c_irq_mask5 &= ~(nMask & 0xF);
}

void HAL_VIF_IspVifIntMask(u32 chnId, u16 mask)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    switch (chnId % 4)
    {
        case 0:
            pstVifHandle->reg_vif_ch0_new_irq_mask_0 |= (mask & 0xF);
            break;
        case 1:
            pstVifHandle->reg_vif_ch0_new_irq_mask_0 |= (mask & 0xF) << 4;
            break;
        case 2:
            pstVifHandle->reg_vif_ch0_new_irq_mask_0 |= (mask & 0xF) << 8;
            break;
        case 3:
            pstVifHandle->reg_vif_ch0_new_irq_mask_0 |= (mask & 0xF) << 12;
            break;
    }
}

void HAL_VIF_IspVifIntUnMask(u32 chnId, u16 mask)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    switch (chnId % 4)
    {
        case 0:
            pstVifHandle->reg_vif_ch0_new_irq_mask_0 &= ~(mask & 0xF);
            break;
        case 1:
            pstVifHandle->reg_vif_ch0_new_irq_mask_0 &= ~((mask & 0xF) << 4);
            break;
        case 2:
            pstVifHandle->reg_vif_ch0_new_irq_mask_0 &= ~((mask & 0xF) << 8);
            break;
        case 3:
            pstVifHandle->reg_vif_ch0_new_irq_mask_0 &= ~((mask & 0xF) << 12);
            break;
    }
}

u16 HAL_VIF_IspVifIntMaskGet(u32 chnId)
{
    u16                   mask         = 0;
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    switch (chnId % 4)
    {
        case 0:
            mask = pstVifHandle->reg_vif_ch0_new_irq_mask_0 & 0xF;
            break;
        case 1:
            mask = (pstVifHandle->reg_vif_ch0_new_irq_mask_0 >> 4) & 0xF;
            break;
        case 2:
            mask = (pstVifHandle->reg_vif_ch0_new_irq_mask_0 >> 8) & 0xF;
            break;
        case 3:
            mask = (pstVifHandle->reg_vif_ch0_new_irq_mask_0 >> 12) & 0xF;
            break;
    }
    return mask;
}

void HAL_VIF_IspVifIntForce(u32 chnId, u32 mask)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    pstVifHandle->reg_vif_ch0_new_irq_force_0 = mask << ((chnId % 4) * 4);
}

void HAL_VIF_IspVifIntClr(u32 chnId, u32 mask)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    pstVifHandle->reg_vif_ch0_new_irq_clr_0 = mask << ((chnId % 4) * 4);
}

u32 HAL_VIF_IspVifIntFinalStatus(u32 chnId)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    return (pstVifHandle->reg_vif_ch0_new_irq_final_status_0 >> ((chnId % 4) * 4)) & 0xF;
}

u32 HAL_VIF_IspVifIntRawStatus(u32 chnId)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    return pstVifHandle->reg_vif_ch0_new_irq_raw_status_0 >> ((chnId % 4) * 4);
}
