#ifndef _DRV_VENC_PROC_H_
#define _DRV_VENC_PROC_H_


#include "mhve_def.h"

int32 DRV_VENC_PROC_ClkGet(PROC_PRINT pFunc, void *pHandle, uint32 u32ClkIdx);

int32 DRV_VENC_PROC_ClkSet(uint32 u32DevId, uint32 u32ClkRate, uint32 u32ClkIdx);

int DRV_VENC_PROC_ShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData);

int DRV_VENC_PROC_ShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask);

#endif
