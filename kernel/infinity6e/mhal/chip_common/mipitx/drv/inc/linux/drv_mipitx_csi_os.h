#ifndef _CHIP_COMMON_MIPITX_DRV_INC_LINUX_DRV_MIPITX_CSI_OS_H_
#define _CHIP_COMMON_MIPITX_DRV_INC_LINUX_DRV_MIPITX_CSI_OS_H_

#include "int-ll64.h"
#include <linux/platform_device.h>

typedef struct platform_device MSOS_ST_PLATFORMDEVICE;

int DrvMipiTxCsiOsGetIrqID(void);

void DrvMipiTxCsiOsSetIrqID(MSOS_ST_PLATFORMDEVICE *pDev, u8 u8Idx);

#endif
