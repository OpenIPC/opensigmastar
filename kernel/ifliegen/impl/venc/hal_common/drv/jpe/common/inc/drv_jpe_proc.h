#ifndef _DRV_JPE_PROC_H_
#define _DRV_JPE_PROC_H_

typedef struct DRV_JPE_DEV_JpeDev_s DRV_JPE_DEV_JpeDev_t;

#include "mhve_def.h"

int DRV_JPE_PROC_CoreDumpDevInfo(PROC_PRINT pFunc, void *handle, DRV_JPE_DEV_JpeDev_t *pstJpeDev);

int DRV_JPE_PROC_CoreDumpCtxInfo(PROC_PRINT pFunc, void *handle, DRV_JPE_DEV_JpeDev_t *pstJpeDev, uint32 u32ChannelBitMask);

#endif
