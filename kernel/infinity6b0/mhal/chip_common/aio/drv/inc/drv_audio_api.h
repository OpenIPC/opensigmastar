#ifndef _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_API_H_
#define _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_API_H_

#include "../../hal/common/hal_audio_common.h"
#include "../../hal/infinity6b0/pub/hal_audio_types.h"

typedef BOOL (*DmaStopChannelCbFn)(AudDmaChn_e);

void DrvAudApiDtsInit(void);

void DrvAudApiIrqInit(void);

void DrvAudApiIrqSetDmaStopCb(DmaStopChannelCbFn pfnCb);

unsigned int DrvAudApiIrqRequest(const char *name, void *dev_id);

unsigned int DrvAudApiIrqFree(void *dev_id);

unsigned int DrvAudApiAoAmpEnable(unsigned int bEnable);

unsigned int DrvAudApiAoAmpCtrlInit(void);

unsigned int DrvAudApiIoAddress(unsigned int addr);

#endif
