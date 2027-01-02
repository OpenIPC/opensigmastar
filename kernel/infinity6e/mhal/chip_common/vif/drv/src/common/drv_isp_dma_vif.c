#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "cam_os_wrapper.h"
#include "../../../hal/infinity6e/pub/hal_isp_vif.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/drv_isp_private_vif.h"
#include "../../inc/vif_log.h"
#include "../../inc/drv_vif.h"

static int DrvVifIsp_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId);
int DrvVifIsp_PreviewRAWStoreMode(ISP_DRV_HANDLE handle, unsigned int channel, int width, int height, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec, u32 raw_addr);
int DrvVifIsp_PreviewRAWStoreModeDisable(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIsp_SWReset(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);
int DrvVifIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIsp_WDMAReset(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIsp_WDMAMiuSel(ISP_DRV_HANDLE handle, unsigned int channel, u16 wdma_miu_sel);
s32 DrvVifIsp_WDMAConfig(ISP_DRV_HANDLE handle, u32 channel, u32 width, u32 height, ISP_DATAPRECISION in_prec, u32 raw_addr);
s32 DrvVifIsp_WDMAAuto(ISP_DRV_HANDLE handle, u32 channel);
s32 DrvVifIsp_WDMAEnable(ISP_DRV_HANDLE handle, u32 channel, u8 enable);
s32 DrvVifIsp_RawStorePipeUpdatePitch(ISP_DRV_HANDLE handle, u32 channel, u32 pitch);
s32 DrvVifIsp_GetDmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info);
s32 DrvVifIsp_GetSubDmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info);
int DrvVifIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);
int DrvVifIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DrvVifIsp_DMA_WFFStart(ISP_DRV_HANDLE handle, unsigned int nChannel, u8 wff_start);
int DrvVifIsp_DMA_WFFSize(ISP_DRV_HANDLE handle, unsigned int nChannel, u8 wff_size);

static int DrvVifIsp_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId)
{
    if ((nCh == 1) || (nCh == 2))
    {
        *peIspDmaId = nCh;
        *peIspPipeId = nCh;
    }
    else
    {
        *peIspDmaId = ISP_DMA_PIPE0;
        *peIspPipeId = ISP_PIPE_0;
    }
    return 0;
}

int DrvVifIsp_PreviewRAWStoreMode(ISP_DRV_HANDLE handle, unsigned int channel, int width, int height, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec, u32 raw_addr)
{
    ISP_HAL_HANDLE hnd;
    IspDmaId_e local_20;
    ISP_PIPE_e local_1c;

    hnd = *(ISP_HAL_HANDLE *)handle;
    local_20 = ISP_DMA_PIPE0;
    local_1c = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel,&local_20,&local_1c);
    VifIsp_EnableISP(hnd,local_1c,0);
    VifIsp_SWReset(hnd,local_1c,1);
    VifIsp_RAW_Store_Mode(hnd,local_20,ISP_DMA_POSITION_HEAD,1);
    VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(hnd,local_1c,0);
    if ((in_cs == ISP_COLOR_SPACE_YUV) || (in_cs == ISP_COLOR_SPACE_BAYER))
        VifIsp_SenDataType(hnd,local_1c,in_cs);
    VifIsp_SenYCOrder(hnd,local_1c,0);
    VifIsp_WDMAStatusClear(hnd,local_20);
    VifIsp_WdmaEnable(hnd,local_20,1);
    VifIsp_WDMAAuto(hnd,local_20,1);
    VifIsp_WDMASetPitch(hnd,local_20,width,height,ISP_DATAPRECISION_1T4P_16);
    VifIsp_WDMADataPrecision(hnd,local_20,ISP_DATAPRECISION_1T4P_16);
    VifIsp_WDMABaseAddr(hnd,local_20,raw_addr);
    VifIsp_WDMASwTrig(hnd,local_20);
    VifIsp_SWReset(hnd,local_1c,0);
    VifIsp_EnableISP(hnd,local_1c,1);
    return 0;
}

int DrvVifIsp_PreviewRAWStoreModeDisable(ISP_DRV_HANDLE handle, unsigned int channel)
{
    ISP_HAL_HANDLE hnd;
    IspDmaId_e local_18;
    ISP_PIPE_e aIStack_14;

    hnd = *(ISP_HAL_HANDLE *)handle;
    local_18 = ISP_DMA_PIPE0;
    aIStack_14 = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel,&local_18,&aIStack_14);
    VifIsp_WdmaEnable(hnd,local_18,0);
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

int DrvVifIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int channel)
{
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

int DrvVifIsp_WDMAMiuSel(ISP_DRV_HANDLE handle, unsigned int channel, u16 wdma_miu_sel)
{
    if (channel >= 3)
        return -1;
    return VifIsp_WDMAMiuSel(*(ISP_HAL_HANDLE *)handle,channel,wdma_miu_sel);
}

s32 DrvVifIsp_WDMAConfig(ISP_DRV_HANDLE handle, u32 channel, u32 width, u32 height, ISP_DATAPRECISION in_prec, u32 raw_addr)
{
    ISP_HAL_HANDLE hnd;
    ISP_DATAPRECISION isp_data_prec;
    IspDmaId_e local_20;
    ISP_PIPE_e IStack_1c;

    hnd = *(ISP_HAL_HANDLE *)handle;
    local_20 = ISP_DMA_PIPE0;
    IStack_1c = ISP_PIPE_0;
    switch (in_prec)
    {
        case ISP_DATAPRECISION_8:
            isp_data_prec = ISP_DATAPRECISION_1T4P_8;
            break;
        case ISP_DATAPRECISION_10:
            isp_data_prec = ISP_DATAPRECISION_1T4P_10;
            break;
        case ISP_DATAPRECISION_16:
            isp_data_prec = ISP_DATAPRECISION_1T4P_16;
            break;
        case ISP_DATAPRECISION_12:
            isp_data_prec = ISP_DATAPRECISION_1T4P_12;
            break;
        case ISP_DATAPRECISION_FBC_12:
            isp_data_prec = in_prec;
            break;
        default:
            return -1;
    }
    DrvVifIsp_GetDmaIspPipeIdByCh(channel,&local_20,&IStack_1c);
    VifIsp_EnableISP(hnd,IStack_1c,0);
    VifIsp_SWReset(hnd,IStack_1c,1);
    VifIsp_RAW_Store_Mode(hnd,local_20,ISP_DMA_POSITION_HEAD,1);
    VifIsp_WDMASetPitch(hnd,local_20,width,height,isp_data_prec);
    VifIsp_WDMADataPrecision(hnd,local_20,isp_data_prec);
    VifIsp_SenDataPrecision(hnd,IStack_1c,in_prec);
    VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma (hnd,IStack_1c,(int)((0x4b0U >> (isp_data_prec & 0xff)) << 0x1f) < 0);
    VifIsp_WDMABaseAddr(hnd,local_20,raw_addr);
    VifIsp_WDMASetHighPri(hnd,local_20,0);
    VifIsp_WDMAReqThd(hnd,local_20,0);
    VifIsp_WDMAReqHighPriThd(hnd,local_20,0xf);
    VifIsp_WDMAReqBustNum(hnd,local_20,0);
    VifIsp_WDMAStatusClear(hnd,local_20);
    VifIsp_SWReset(hnd,IStack_1c,0);
    VifIsp_EnableISP(hnd,IStack_1c,1);
    return 0;
}

s32 DrvVifIsp_WDMAAuto(ISP_DRV_HANDLE handle, u32 channel)
{
    ISP_HAL_HANDLE hnd;
    IspDmaId_e local_18;
    ISP_PIPE_e aIStack_14;

    hnd = *(ISP_HAL_HANDLE *)handle;
    local_18 = ISP_DMA_PIPE0;
    aIStack_14 = ISP_PIPE_0;
    DrvVifIsp_GetDmaIspPipeIdByCh(channel,&local_18,&aIStack_14);
    VifIsp_WDMAAuto(hnd,local_18,1);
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

int DrvVifIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    VifIsp_DmaFbcEnable(*(ISP_HAL_HANDLE *)handle,nChannel,bEn);
    return 0;
}

int DrvVifIsp_DMA_WFFStart(ISP_DRV_HANDLE handle, unsigned int nChannel, u8 wff_start)
{
    VifIsp_DmaWFFStart(*(ISP_HAL_HANDLE *)handle,nChannel,wff_start);
    return 0;
}

int DrvVifIsp_DMA_WFFSize(ISP_DRV_HANDLE handle, unsigned int nChannel, u8 wff_size)
{
    VifIsp_DmaWFFSize(*(ISP_HAL_HANDLE *)handle,nChannel,wff_size);
    return 0;
}

