#ifndef _DRV_AUDIO_API_H_
#define _DRV_AUDIO_API_H_


#include "mi_common_datatype.h"

int DRV_AUDIO_ApiIrqInit(void);

int DRV_AUDIO_ApiIrqDeInit(void);

int DRV_AUDIO_ApiIrqRequest(const char *name, void *dev_id);

MI_BOOL DRV_AUDIO_ApiIrqFree(void *dev_id);

MI_U64 DRV_AUDIO_ApiIoAddress(MI_U32 addr);

#endif
