#ifndef _CHIP_COMMON_MIPITX_DRV_INC_LINUX_DRV_MIPITX_CSI_OS_H_
#define _CHIP_COMMON_MIPITX_DRV_INC_LINUX_DRV_MIPITX_CSI_OS_H_

#include "int-ll64.h"
#include <linux/platform_device.h>

typedef struct platform_device MSOS_ST_PLATFORMDEVICE;

typedef struct
{
    u32 argc;
    u8 **argv;
} DrvMipiTxCsiOsStrConfig_t;

void *DrvMipiTxCsiOsMemalloc(u32 size, u32 flags);

void DrvMipiTxCsiOsMemFree(void *pVirAddr);

void DrvMipiTxCsiOsSplitString(u8 *str, DrvMipiTxCsiOsStrConfig_t *pstStrCfg);

u32 DrvMipiTxCsiOsStrToL(u8 *str, u16 u16Base, u32 *pValue);

void DrvMipiTxCsiSysfsInit(void *device);

int DrvMipiTxCsiOsGetIrqID(void);

void DrvMipiTxCsiOsSetIrqID(MSOS_ST_PLATFORMDEVICE *pDev, u8 u8Idx);

#endif
