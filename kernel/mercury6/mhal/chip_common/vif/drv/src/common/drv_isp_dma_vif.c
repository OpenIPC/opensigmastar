#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "cam_os_wrapper.h"
#include "../../../hal/mercury6/pub/hal_isp_vif.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/drv_isp_private_vif.h"
#include "../../inc/vif_log.h"
#include "../../inc/drv_vif.h"

static int DrvVifIsp_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId)
{
    switch (nCh)
    {
        case 0:
            *peIspDmaId = ISP_DMA_PIPE0;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 1:
            *peIspDmaId = ISP_DMA_PIPE1;
            *peIspPipeId = ISP_PIPE_1;
            break;
        case 2:
            *peIspDmaId = ISP_DMA_PIPE2;
            *peIspPipeId = ISP_PIPE_2;
            break;
        case 3:
            *peIspDmaId = ISP_DMA_PIPE3;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 4:
            *peIspDmaId = ISP_DMA_PIPE4;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 5:
            *peIspDmaId = ISP_DMA_PIPE5;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 6:
            *peIspDmaId = ISP_DMA_PIPE6;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 7:
            *peIspDmaId = ISP_DMA_PIPE7;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 8:
            *peIspDmaId = ISP_DMA_PIPE8;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 9:
            *peIspDmaId = ISP_DMA_PIPE9;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 10:
            *peIspDmaId = ISP_DMA_PIPE10;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 11:
            *peIspDmaId = ISP_DMA_PIPE11;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 12:
            *peIspDmaId = ISP_DMA_PIPE12;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 13:
            *peIspDmaId = ISP_DMA_PIPE13;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 14:
            *peIspDmaId = ISP_DMA_PIPE14;
            *peIspPipeId = ISP_PIPE_0;
            break;
        case 15:
            *peIspDmaId = ISP_DMA_PIPE15;
            *peIspPipeId = ISP_PIPE_0;
            break;
        default:
            *peIspDmaId = ISP_DMA_PIPE0;
            *peIspPipeId = ISP_PIPE_0;
            break;
    }

    return 0;
}

int DrvVifIsp_PreviewRAWStoreMode(ISP_DRV_HANDLE handle, unsigned int channel, int width, int height, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec, u32 raw_addr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;

    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_RAW_Store_Mode(hal, eIspDmaId, ISP_DMA_POSITION_HEAD, 1);
    VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(hal, eIspDmaId, 0);

    if (in_cs == ISP_COLOR_SPACE_YUV || in_cs == ISP_COLOR_SPACE_BAYER)
    {
        VifIsp_SenDataType(hal, eIspPipeId, (SEN_DATATYPE)in_cs);
    }

    VifIsp_SenYCOrder(hal, eIspPipeId, SEN_YCODR_CY);

    VifIsp_WDMAStatusClear(hal, eIspDmaId);
    VifIsp_WdmaEnable(hal, eIspDmaId, 1);
    VifIsp_WDMAAuto(hal, eIspDmaId, 1);
    VifIsp_WDMASetPitch(hal, eIspDmaId, width, height, ISP_DATAPRECISION_1T4P_16);
    VifIsp_WDMADataPrecision(hal, eIspDmaId, ISP_DATAPRECISION_1T4P_16);
    VifIsp_WDMABaseAddr(hal, eIspDmaId, raw_addr);
    VifIsp_WDMASwTrig(hal, eIspDmaId);

    return 0;
}

int DrvVifIsp_PreviewRAWStoreModeDisable(ISP_DRV_HANDLE handle, unsigned int channel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;

    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    VifIsp_WdmaEnable(hal, eIspDmaId, 0);
    VifIsp_RAW_Store_Mode(hal, eIspDmaId, ISP_DMA_POSITION_HEAD, 0);
    VifIsp_WDMABaseAddr(hal, eIspDmaId, 0);
    VifIsp_WDMABase1Addr(hal, eIspDmaId, 0);
    VifIsp_WDMASwTrig(hal, eIspDmaId);

    return 0;
}

int DrvVifIsp_SWReset(ISP_DRV_HANDLE handle, unsigned int channel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_SWReset(hal, eIspPipeId, 1);
    VifIsp_SWReset(hal, eIspPipeId, 0);

    return 0;
}

int DrvVifIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_WDMABaseAddr(hal, eIspDmaId, raw_addr);

    return 0;
}

int DrvVifIsp_RawStorePipeUpdateFieldAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_WDMABase1Addr(hal, eIspDmaId, raw_addr);

    return 0;
}

s32 DrvVifIsp_RawStorePipeUpdateLimit(ISP_DRV_HANDLE handle, u32 channel, u32 width, u32 height, unsigned int base_raw_addr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    unsigned int limit_raw_addr;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    limit_raw_addr = base_raw_addr + (width * 16) * height;

    VifIsp_RawStorePipeUpdateLimit(hal, eIspDmaId, limit_raw_addr);

    return 0;
}

int DrvVifIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int channel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_WDMASwTrig(hal, eIspDmaId);

    return 0;
}

int DrvVifIsp_WDMAReset(ISP_DRV_HANDLE handle, unsigned int channel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_WDMAReset(hal, eIspDmaId);

    return 0;
}

int DrvVifIsp_AFIFO_WDMAReset(ISP_DRV_HANDLE handle, unsigned int channel)
{
    u32 nVIF_Pipe;
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;

    DrvVif_GetPipeByPhyChn(channel, &nVIF_Pipe);
    if (nVIF_Pipe >= 8)
    {
        VIFLOG(VIF_LOG_LV_ERR, "CH%d Rst fail!!\n", channel);
        return -1;
    }

    DrvVifIsp_GetDmaIspPipeIdByCh(nVIF_Pipe, &eIspDmaId, &eIspPipeId);

    if (DrvVif_GetPipe2PortStatus(nVIF_Pipe, 0))
        VifIsp_WDMAReset(hal, eIspDmaId);
    if (DrvVif_GetPipe2PortStatus(nVIF_Pipe, 1))
        VifIsp_WDMAReset(hal, eIspDmaId + ISP_DMA_PIPE8);

    VifIsp_AffReset(hal, channel / 4);

    return 0;
}

int DrvVifIsp_AFIFOReset(ISP_DRV_HANDLE handle, unsigned int Group)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIsp_AffReset(hal, Group);

    return 0;
}

int DrvVifIsp_WDMAMiuSel(ISP_DRV_HANDLE handle, unsigned int channel, u16 wdma_miu_sel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    return VifIsp_WDMAMiuSel(hal, eIspDmaId, wdma_miu_sel);
}

int DrvVifIsp_WDMASetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int channel, WDMA_FRAMEINDEX frame_index_mode)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    return VifIsp_WDMASetFrameIndexMode(hal, eIspDmaId, frame_index_mode);
}

s32 DrvVifIsp_WDMAConfig(ISP_DRV_HANDLE handle, u32 channel, u32 width, u32 height, ISP_DATAPRECISION in_prec, u32 raw_addr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;

    ISP_DATAPRECISION out_prec;

    switch (in_prec)
    {
        case ISP_DATAPRECISION_8:
            out_prec = ISP_DATAPRECISION_1T4P_8;
            break;
        case ISP_DATAPRECISION_10:
            out_prec = ISP_DATAPRECISION_1T4P_10;
            break;
        case ISP_DATAPRECISION_12:
            out_prec = ISP_DATAPRECISION_1T4P_12;
            break;
        case ISP_DATAPRECISION_FBC_12:
            out_prec = ISP_DATAPRECISION_FBC_12;
            break;
        case ISP_DATAPRECISION_16:
            out_prec = ISP_DATAPRECISION_1T4P_16;
            break;
        default:
            return -1;
    }

    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_RAW_Store_Mode(hal, eIspDmaId, ISP_DMA_POSITION_HEAD, 1);

    VifIsp_WDMASetPitch(hal, eIspDmaId, width, height, out_prec);
    VifIsp_WDMADataPrecision(hal, eIspDmaId, out_prec);
    VifIsp_SenDataPrecision(hal, eIspDmaId, in_prec);
    if (out_prec == ISP_DATAPRECISION_1T4P_8 || out_prec == ISP_DATAPRECISION_1T4P_10
        || out_prec == ISP_DATAPRECISION_1T4P_12 || out_prec == ISP_DATAPRECISION_FBC_12)
    {
        VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(hal, eIspDmaId, 1);
    }
    else
    {
        VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(hal, eIspDmaId, 0);
    }

    VifIsp_WDMABaseAddr(hal, eIspDmaId, raw_addr);
    VifIsp_WDMABase1Addr(hal, eIspDmaId, raw_addr);

    VifIsp_WDMASetHighPri(hal, eIspDmaId, 0);
    VifIsp_WDMAReqThd(hal, eIspDmaId, 0, width, height, out_prec);
    VifIsp_WDMAReqHighPriThd(hal, eIspDmaId, 0xf);
    VifIsp_WDMAReqBustNum(hal, eIspDmaId, 0, width, height, out_prec);

    VifIsp_WDMAStatusClear(hal, eIspDmaId);

    if (raw_addr == 0)
    {
        VifIsp_WDMASwTrig(hal, eIspDmaId);
    }

    return 0;
}

s32 DrvVifIsp_WDMAAuto(ISP_DRV_HANDLE handle, u32 channel)
{
    return 0;
}

s32 DrvVifIsp_WDMAAutoDisable(ISP_DRV_HANDLE handle, u32 channel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_WDMAAuto(hal, eIspDmaId, 0);

    return 0;
}

s32 DrvVifIsp_WDMAEnable(ISP_DRV_HANDLE handle, u32 channel, u8 enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_WdmaEnable(hal, eIspDmaId, enable);

    return 0;
}

s32 DrvVifIsp_RawStorePipeUpdatePitch(ISP_DRV_HANDLE handle, u32 channel, u32 pitch)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_RawStorePipeUpdatePitch(hal, eIspDmaId, pitch);

    return 0;
}

s32 DrvVifIsp_GetDmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIsp_GetDmaInfo(hal, eIspDmaId, info);

    return 0;
}

s32 DrvVifIsp_GetSubDmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIsp_GetSubDmaInfo(hal, eIspDmaId, info);

    return 0;
}

int DrvVifIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIsp_DmaCompressEnable(hal, bEn);

    return 0;
}

int DrvVifIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_DmaFbcEnable(hal, eIspDmaId, bEn);

    return 0;
}

int DrvVifIsp_DMA_FbcConfig(ISP_DRV_HANDLE handle, u32 channel, u32 Width)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VifIsp_DmaFbcWidth(hal, eIspDmaId, Width);

    return 0;
}

s32 DrvVifIsp_DMA_GetFIFOPushRdy(ISP_DRV_HANDLE handle, u32 channel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    return VifIsp_DmaGetPushRdy(hal, eIspDmaId);
}

s32 DrvVifIsp_DMA_GetFIFOPopRdy(ISP_DRV_HANDLE handle, u32 channel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    return VifIsp_DmaGetPopRdy(hal, eIspDmaId);
}

s32 DrvVifIsp_DMA_GetDoneBase(ISP_DRV_HANDLE handle, u32 channel, u32 *done_base)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    if (eIspDmaId == ISP_DMA_PIPE3 || eIspDmaId == ISP_DMA_PIPE7 || eIspDmaId == ISP_DMA_PIPE11 || eIspDmaId == ISP_DMA_PIPE15)
        return VifIsp_DmaGetDoneBase_1(hal, (eIspDmaId / 4) * 4, done_base);
    else
        return VifIsp_DmaGetDoneBase(hal, eIspDmaId, done_base);
}

s32 DrvVifIsp_DMA_SetFenceID(ISP_DRV_HANDLE handle, u32 channel, u32 fence_id)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    return VifIsp_DmaSetFenceId(hal, (eIspDmaId / 4) * 4, eIspDmaId % 4, fence_id);
}

s32 DrvVifIsp_DMA_GetFenceID(ISP_DRV_HANDLE handle, u32 channel, u32 *fence_id)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    return VifIsp_DmaGetFenceId(hal, (eIspDmaId / 4) * 4, eIspDmaId % 4, fence_id);
}
