#ifndef _CHIP_COMMON_PANEL_DRV_PNL_INC_DRV_PNL_OS_H_
#define _CHIP_COMMON_PANEL_DRV_PNL_INC_DRV_PNL_OS_H_

#include "int-ll64.h"
#include <linux/types.h>

void *DrvPnlOsMemAlloc(u32 u32Size);

void DrvPnlOsMemRelease(void *pPtr);

void DrvPnlOsMsSleep(u32 u32Msec);

void DrvPnlOsUsSleep(u32 u32Usec);

bool DrvPnlOsPadMuxActive(void);

int DrvPnlOsPadMuxGetMode(void);

int DrvPnlOsGetMode(u16 u16LinkType, u16 u16OutputFormatBitMode);

bool DrvPnlOsSetDeviceNode(void *pPlatFormDev);

bool DrvPnlOsSetClkOn(void *pClkEn, void *pClkRate, u32 u32ClkRateSize);

bool DrvPnlOsSetClkOff(void *pClkEn, void *pClkRate, u32 u32ClkRateSize);

#endif
