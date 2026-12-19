#ifndef _CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_API_H_
#define _CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_API_H_

#include "../../hal/mercury6/pub/hal_audio_types.h"
#include "cam_os_wrapper.h"

typedef unsigned int (*DmaStopChannelCbFn)(AudDmaChn_e);

void DrvAudApiDtsInit(void);

void DrvAudApiIrqInit(void);

void DrvAudApiIrqSetDmaStopCb(DmaStopChannelCbFn pfnCb);

unsigned int DrvAudApiIrqRequest(const char *name, void *dev_id);

unsigned int DrvAudApiIrqFree(void *dev_id);

unsigned int DrvAudApiAoAmpEnable(unsigned int bEnable, signed char s8Ch);

unsigned int DrvAudApiAoAmpCtrlInit(void);

u32 DrvAudApiIoAddress(u32 addr);

#endif
