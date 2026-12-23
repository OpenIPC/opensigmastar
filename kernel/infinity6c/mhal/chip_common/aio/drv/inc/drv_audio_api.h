#ifndef _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_API_H_
#define _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_API_H_

#include "../../hal/infinity6c/pub/hal_audio_types.h"
#include <linux/types.h>

typedef int (*DMA_STOP_CHANNEL_CB_FN)(CHIP_AIO_DMA_e);

int DrvAudApiIrqInit(void);

int DrvAudApiIrqDeInit(void);

void DrvAudApiIrqSetDmaStopCb(DMA_STOP_CHANNEL_CB_FN pfnCb);

int DrvAudApiIrqRequest(const char *name, void *dev_id);

unsigned int DrvAudApiIrqFree(void *dev_id);

u64 DrvAudApiIoAddress(u32 addr);

#endif
