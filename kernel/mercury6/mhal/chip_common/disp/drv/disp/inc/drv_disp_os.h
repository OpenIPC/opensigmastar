#ifndef _CHIP_COMMON_DISP_DRV_DISP_INC_DRV_DISP_OS_H_
#define _CHIP_COMMON_DISP_DRV_DISP_INC_DRV_DISP_OS_H_

#include "int-ll64.h"
#include "linux/drv_disp_os_header.h"
#include <linux/types.h>

void *DrvDispOsMemAlloc(u32 u32Size);

void DrvDispOsMemRelease(void *pPtr);

void DrvDispOsUsSleep(u32 u32Usec);

void DrvDispOsMsDelay(u32 u32Msec);

bool DrvDispOsPadMuxActive(void);

bool DrvDispOsSetDeviceNode(void *pPlatFormDev);

bool DrvDispOsSetClkOn(void *pClkEn, void *pClkRate, u32 u32ClkRateSize);

bool DrvDispOsSetClkOff(void *pClkEn, void *pClkRate, u32 u32ClkRateSize);

u32 DrvDispOsGetSystemTime(void);

u64 DrvDispOsGetSystemTimeStamp(void);

bool DrvDispOsCreateMutex(DrvDispOsMutexConfig_t *pstMutexCfg);

bool DrvDispOsDestroyMutex(DrvDispOsMutexConfig_t *pstMutexCfg);

bool DrvDispOsObtainMutex(DrvDispOsMutexConfig_t *pstMutexCfg);

bool DrvDispOsReleaseMutex(DrvDispOsMutexConfig_t *pstMutexCfg);

s32 DrvDispOsSplit(u8 **arr, u8 *str, u8 *del);

void DrvDispOsParsingTxt(u8 *pFileName, DrvDispOsTextConfig_t *pstTxtCfg);

#endif
