#ifndef _MHAL_CHIP_COMMON_VIF_DRV_PUB_DRV_ISP_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_PUB_DRV_ISP_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../hal/infinity6b0/pub/hal_isp_vif.h"

typedef void *ISP_DRV_HANDLE;

ISP_DRV_HANDLE DrvVifIsp_Open(void);

void DrvVifIsp_Close(ISP_DRV_HANDLE handle);

ISP_DRV_HANDLE DrvVifIsp_GetHandle(void);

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

#endif
