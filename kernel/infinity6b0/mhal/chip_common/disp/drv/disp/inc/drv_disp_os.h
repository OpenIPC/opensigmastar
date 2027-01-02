#ifndef _MHAL_CHIP_COMMON_DISP_DRV_DISP_INC_DRV_DISP_OS_H_
#define _MHAL_CHIP_COMMON_DISP_DRV_DISP_INC_DRV_DISP_OS_H_

#include "linux/drv_disp_os_header.h"
#include <linux/types.h>

void *DrvDispOsMemAlloc(unsigned int u32Size);

void DrvDispOsMemRelease(void *pPtr);

bool DrvDispOsSetDeviceNode(void *pPlatFormDev);

bool DrvDispOsSetClkOn(void *pClkRate, unsigned int u32ClkRateSize);

bool DrvDispOsSetClkOff(void);

int DrvDispOsSplit(unsigned char **arr, unsigned char *str, unsigned char *del);

void DrvDispOsParsingTxt(unsigned char *pFileName, DrvDispOsTextConfig_t *pstTxtCfg);

#endif
