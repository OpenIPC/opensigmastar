#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../../../hal/infinity6b0/pub/hal_isp_vif.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/drv_isp_private_vif.h"
#include "../../inc/vif_log.h"
#include "../../inc/drv_vif.h"

static int DrvVifIsp_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId);
int DrvVifIsp_PreviewRAWStoreMode(ISP_DRV_HANDLE handle, unsigned int channel, int width, int height, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec, unsigned int raw_addr);
int DrvVifIsp_PreviewRAWStoreModeDisable(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);
int DrvVifIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIsp_WDMAMiuSel(ISP_DRV_HANDLE handle, unsigned int channel, short unsigned int wdma_miu_sel);
int DrvVifIsp_WDMAConfig(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int width, unsigned int height, ISP_DATAPRECISION in_prec, unsigned int raw_addr);
int DrvVifIsp_WDMAAuto(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIsp_WDMAEnable(ISP_DRV_HANDLE handle, unsigned int channel, unsigned char enable);
int DrvVifIsp_RawStorePipeUpdatePitch(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int pitch);
int DrvVifIsp_GetDmaInfo(ISP_DRV_HANDLE handle, unsigned int channel, WdmaInfo_t *info);
int DrvVifIsp_GetSubDmaInfo(ISP_DRV_HANDLE handle, unsigned int channel, WdmaInfo_t *info);
int DrvVifIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);
int DrvVifIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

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

int DrvVifIsp_PreviewRAWStoreMode(ISP_DRV_HANDLE handle, unsigned int channel, int width, int height, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec, unsigned int raw_addr)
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

int DrvVifIsp_WDMAMiuSel(ISP_DRV_HANDLE handle, unsigned int channel, short unsigned int wdma_miu_sel)
{
    int iVar1;

    if (channel != 1)
    {
        if (channel == 0)
        {
            channel = ISP_DMA_PIPE0;
        }
        else if (channel != 2)
        {
            return -1;
        }
    }
    iVar1 = VifIsp_WDMAMiuSel(*(ISP_HAL_HANDLE *)handle,channel,wdma_miu_sel);
    return iVar1;
}

int DrvVifIsp_WDMAConfig(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int width, unsigned int height, ISP_DATAPRECISION in_prec, unsigned int raw_addr)
{
    MS_BOOL enable;
    ISP_HAL_HANDLE hnd;
    ISP_DATAPRECISION isp_data_prec;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    hnd = *(ISP_HAL_HANDLE *)handle;
    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;
    switch(in_prec)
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
        default:
        return -1;
        case ISP_DATAPRECISION_FBC_12:
        isp_data_prec = ISP_DATAPRECISION_FBC_12;
    }
    DrvVifIsp_GetDmaIspPipeIdByCh(channel,&eIspDmaId,&eIspPipeId);
    VifIsp_EnableISP(hnd,eIspPipeId,0);
    VifIsp_SWReset(hnd,eIspPipeId,1);
    VifIsp_RAW_Store_Mode(hnd,eIspDmaId,ISP_DMA_POSITION_HEAD,1);
    VifIsp_WDMASetPitch(hnd,eIspDmaId,width,height,isp_data_prec);
    VifIsp_WDMADataPrecision(hnd,eIspDmaId,isp_data_prec);
    VifIsp_SenDataPrecision(hnd,eIspPipeId,in_prec);
    if (((isp_data_prec - ISP_DATAPRECISION_1T4P_8 < 2) || (isp_data_prec == ISP_DATAPRECISION_1T4P_12)) || (isp_data_prec == ISP_DATAPRECISION_FBC_12))
    {
        enable = 1;
    }
    else
    {
        enable = 0;
    }
    VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(hnd,eIspPipeId,enable);
    VifIsp_WDMABaseAddr(hnd,eIspDmaId,raw_addr);
    VifIsp_WDMASetHighPri(hnd,eIspDmaId,0);
    VifIsp_WDMAReqThd(hnd,eIspDmaId,0);
    VifIsp_WDMAReqHighPriThd(hnd,eIspDmaId,0xf);
    VifIsp_WDMAReqBustNum(hnd,eIspDmaId,0);
    VifIsp_WDMAStatusClear(hnd,eIspDmaId);
    VifIsp_SWReset(hnd,eIspPipeId,0);
    VifIsp_EnableISP(hnd,eIspPipeId,1);
    return 0;
}

int DrvVifIsp_WDMAAuto(ISP_DRV_HANDLE handle, unsigned int channel)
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

int DrvVifIsp_WDMAEnable(ISP_DRV_HANDLE handle, unsigned int channel, unsigned char enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;

    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    VifIsp_WdmaEnable(hal, eIspDmaId, enable);
    return 0;
}

int DrvVifIsp_RawStorePipeUpdatePitch(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int pitch)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;

    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    VifIsp_RawStorePipeUpdatePitch(hal, eIspDmaId, pitch);
    return 0;
}

int DrvVifIsp_GetDmaInfo(ISP_DRV_HANDLE handle, unsigned int channel, WdmaInfo_t *info)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = ISP_PIPE_0;

    DrvVifIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    HalVifIsp_GetDmaInfo(hal, eIspDmaId, info);
    return 0;
}

int DrvVifIsp_GetSubDmaInfo(ISP_DRV_HANDLE handle, unsigned int channel, WdmaInfo_t *info)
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

