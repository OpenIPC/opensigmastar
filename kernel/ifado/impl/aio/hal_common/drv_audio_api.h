#ifndef _IMPL_AIO_HAL_COMMON_DRV_AUDIO_API_H_
#define _IMPL_AIO_HAL_COMMON_DRV_AUDIO_API_H_

#include "ifado/hal_audio_types.h"
#include "mi_common_datatype.h"
#include "ms_platform.h"

typedef int (*DMA_STOP_CHANNEL_CB_FN)(CHIP_AIO_DMA_e);
typedef void (*DMA_INT_CB_FN)(void *);

int DrvAudApiIrqInit(void);

int DrvAudApiIrqDeInit(void);

void DrvAudApiIrqSetDmaStopCb(DMA_STOP_CHANNEL_CB_FN pfnCb);

void DrvAudApiIrqAiDmaThdCb(CHIP_AIO_DMA_e eAioDma, DMA_INT_CB_FN pfnCb);

void DrvAudApiIrqAoDmaThdCb(CHIP_AIO_DMA_e eAioDma, DMA_INT_CB_FN pfnCb);

int DrvAudApiGetThdCb(CHIP_AIO_DMA_e eAioDma);

void DrvAudApiIrqAoDmaXrunCb(CHIP_AIO_DMA_e eAioDma, DMA_INT_CB_FN pfnCb, void *pParam);

void DrvAudApiIrqAiDmaXrunCb(CHIP_AIO_DMA_e eAioDma, DMA_INT_CB_FN pfnCb, void *pParam);

int DrvAudApiIrqRequest(const char *name, void *dev_id);

MI_BOOL DrvAudApiIrqFree(void *dev_id);

u64 DrvAudApiIoAddress(u32 addr);

#endif
