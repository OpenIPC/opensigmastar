#ifndef _CHIP_COMMON_VIF_DRV_PUB_DRV_ISP_VIF_H_
#define _CHIP_COMMON_VIF_DRV_PUB_DRV_ISP_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../hal/mercury6/pub/hal_isp_vif.h"
#include "cam_os_wrapper.h"

typedef void *ISP_DRV_HANDLE;

typedef struct
{
    u32 uX;
    u32 uY;
    u32 uW;
    u32 uH;
} WdmaCropParam_t;

typedef enum
{
    WDMA_STRIDE_0 = 0,
    WDMA_INTERLOCK_01 = 1,
    WDMA_RESERVER = 2,
    WDMA_EX_FIELD_INFO = 3,
} WDMA_FRAMEINDEX;

ISP_DRV_HANDLE DrvVifIsp_Open(void);

void DrvVifIsp_Close(ISP_DRV_HANDLE handle);

ISP_DRV_HANDLE DrvVifIsp_GetHandle(void);

int DrvVifIsp_PreviewRAWStoreModeDisable(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);

int DrvVifIsp_RawStorePipeUpdateFieldAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);

int DrvVifIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIsp_WDMAMiuSel(ISP_DRV_HANDLE handle, unsigned int channel, u16 wdma_miu_sel);

int DrvVifIsp_WDMASetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int channel, WDMA_FRAMEINDEX frame_index_mode);

s32 DrvVifIsp_WDMAConfig(ISP_DRV_HANDLE handle, u32 channel, u32 width, u32 height, ISP_DATAPRECISION in_prec, u32 raw_addr);

s32 DrvVifIsp_WDMAAuto(ISP_DRV_HANDLE handle, u32 channel);

s32 DrvVifIsp_WDMAAutoDisable(ISP_DRV_HANDLE handle, u32 channel);

s32 DrvVifIsp_WDMAEnable(ISP_DRV_HANDLE handle, u32 channel, u8 enable);

s32 DrvVifIsp_RawStorePipeUpdatePitch(ISP_DRV_HANDLE handle, u32 channel, u32 pitch);

s32 DrvVifIsp_GetDmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info);

s32 DrvVifIsp_GetSubDmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info);

int DrvVifIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);

int DrvVifIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL bEn);

int DrvVifIsp_SWReset(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIsp_WDMAReset(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIsp_AFIFO_WDMAReset(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIsp_AFIFOReset(ISP_DRV_HANDLE handle, unsigned int Group);

int DrvVifIsp_DMA_FbcConfig(ISP_DRV_HANDLE handle, u32 channel, u32 Width);

s32 DrvVifIsp_DMA_GetDoneBase(ISP_DRV_HANDLE handle, u32 channel, u32 *done_base);

s32 DrvVifIsp_DMA_SetFenceID(ISP_DRV_HANDLE handle, u32 channel, u32 fence_id);

s32 DrvVifIsp_DMA_GetFenceID(ISP_DRV_HANDLE handle, u32 channel, u32 *fence_id);

#endif
