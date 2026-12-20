#include "cam_os_wrapper.h"
#include "../../../drv/inc/vif_log.h"
#include "../pub/hal_ispscl_vif.h"
#include "../pub/drv_ispscl.h"

int HalVifIspscl_Yuv2B_H_DN(u32 u32Pipe, u8 bEn, u8 bYc_swap)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] pipe %d, bEn %d bYc_swap %d\n", __FUNCTION__, u32Pipe, bEn, bYc_swap);
    DrvIspScl_Yuv2B_H_DN(NULL, u32Pipe, bEn, bYc_swap);
    return 0;
}

int HalVifIspscl_Yuv2B_H_DN_Status(u32 u32Pipe)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] pipe %d  %d\n", __FUNCTION__, u32Pipe, DrvIspScl_Yuv2B_H_DN_Status(NULL, u32Pipe));
    return DrvIspScl_Yuv2B_H_DN_Status(NULL, u32Pipe);
}

int HalVifIspscl_YUV2B_Enable(u32 u32Pipe, u8 bEn)
{
    DrvIspScl_Yuv2B_Enable(NULL, u32Pipe, bEn);
    return 0;
}

int HalVifIspscl_YUV2B_Config(u32 u32Pipe, VIF_ISPSCL_CONFIG_t *ptVIFIspSclCfg)
{
    ISPSCL_CONFIG_t tIspSclDrvCfg;

    tIspSclDrvCfg.eBayerId = ptVIFIspSclCfg->eBayerId;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] %d tIspSclDrvCfg.eBayerId  %d\n", __FUNCTION__, u32Pipe, tIspSclDrvCfg.eBayerId);
    tIspSclDrvCfg.nInHeight = ptVIFIspSclCfg->nInHeight;
    tIspSclDrvCfg.nInWidth = ptVIFIspSclCfg->nInWidth;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] %d nInHeight %d, nInWidth %d\n", __FUNCTION__, u32Pipe, tIspSclDrvCfg.nInHeight,
           tIspSclDrvCfg.nInWidth);
    tIspSclDrvCfg.tInCropWin.height = ptVIFIspSclCfg->tInCropWin.height;
    tIspSclDrvCfg.tInCropWin.width = ptVIFIspSclCfg->tInCropWin.width;
    tIspSclDrvCfg.tInCropWin.x_start = ptVIFIspSclCfg->tInCropWin.x_start;
    tIspSclDrvCfg.tInCropWin.y_start = ptVIFIspSclCfg->tInCropWin.y_start;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] %d height %d, width %d x %d, y %d\n", __FUNCTION__, u32Pipe,
           tIspSclDrvCfg.tInCropWin.height, tIspSclDrvCfg.tInCropWin.width, tIspSclDrvCfg.tInCropWin.x_start,
           tIspSclDrvCfg.tInCropWin.y_start);
    tIspSclDrvCfg.nOutHeight = ptVIFIspSclCfg->nOutHeight;
    tIspSclDrvCfg.nOutWidth = ptVIFIspSclCfg->nOutWidth;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] %d nOutHeight %d, nOutWidth %d\n", __FUNCTION__, u32Pipe,
           tIspSclDrvCfg.nOutHeight, tIspSclDrvCfg.nOutWidth);
    tIspSclDrvCfg.bYC_Swap = ptVIFIspSclCfg->bYC_Swap;
    tIspSclDrvCfg.bUV_Swap = ptVIFIspSclCfg->bUV_Swap;
    DrvIspScl_Yuv2B_Config(NULL, u32Pipe, &tIspSclDrvCfg);
    return 0;
}

int HalVifIspscl_YUV2B_SetRunningMode(u32 u32Pipe, VIF_ISPSCL_RuningMode_e mode)
{
    return DrvIspScl_Yuv2B_SetRunningMode(NULL, u32Pipe, mode);
}

int HalVifIspscl_YUV_RealTimePipe_Settle(u32 nInWidth, u32 nInHeight, u8 bEn)
{
    return DrvIspScl_YuvPipe_Settle(NULL, nInWidth, nInHeight, bEn);
}
