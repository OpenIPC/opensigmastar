#ifndef _CHIP_COMMON_VIF_DRV_PUB_DRV_ISP_VIF_H_
#define _CHIP_COMMON_VIF_DRV_PUB_DRV_ISP_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../hal/infinity6e/pub/hal_isp_vif.h"
#include "cam_os_wrapper.h"

typedef void *ISP_DRV_HANDLE;

ISP_DRV_HANDLE DrvVifIsp_Open(void);

void DrvVifIsp_Close(ISP_DRV_HANDLE handle);

ISP_DRV_HANDLE DrvVifIsp_GetHandle(void);

int DrvVifIsp_PreviewRAWStoreMode(ISP_DRV_HANDLE handle, unsigned int channel, int width, int height, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec, u32 raw_addr);

int DrvVifIsp_PreviewRAWStoreModeDisable(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);

int DrvVifIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int channel);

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

int DrvVifIsp_SWReset(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIsp_WDMAReset(ISP_DRV_HANDLE handle, unsigned int channel);

#endif
