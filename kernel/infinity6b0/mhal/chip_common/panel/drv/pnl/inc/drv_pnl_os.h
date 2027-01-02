#ifndef _MHAL_CHIP_COMMON_PANEL_DRV_PNL_INC_DRV_PNL_OS_H_
#define _MHAL_CHIP_COMMON_PANEL_DRV_PNL_INC_DRV_PNL_OS_H_

#include <linux/types.h>

void *DrvPnlOsMemAlloc(unsigned int u32Size);

void DrvPnlOsMemRelease(void *pPtr);

bool DrvPnlOsPadMuxActive(void);

int DrvPnlOsPadMuxGetMode(void);

bool DrvPnlOsSetDeviceNode(void *pPlatFormDev);

bool DrvPnlOsSetClkOn(void *pClkRate, unsigned int u32ClkRateSize);

bool DrvPnlOsSetClkOff(void);

#endif
