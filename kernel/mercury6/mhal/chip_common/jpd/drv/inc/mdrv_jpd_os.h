#ifndef _CHIP_COMMON_JPD_DRV_INC_MDRV_JPD_OS_H_
#define _CHIP_COMMON_JPD_DRV_INC_MDRV_JPD_OS_H_

#include "../../../../include/common/mhal_common.h"
#include "int-ll64.h"
#include "mdrv_jpd_st.h"
#include <linux/device.h>

MS_S32 JPD_OS_GetResourceBank(MS_S32 u32DevId, void **ppvLdcBase, MS_S32 *pu32Size);

MS_S32 JPD_OS_InitRegBase(int u32DevId, void *pJDDBase);

int JpdDevClkInit(JPD_Dev_t *pJpdDev, u32 uDevId, u32 clk_rate);

int JpdDevClkDeinit(JPD_Dev_t *pJpdDev);

void DrvJPDSysfsInit(struct device *device);

MS_BOOL DrvJPDOsSetDeviceNode(void *pPlatFormDev);

int DrvJpdOsSetClk(MS_U32 GE_Clk);

#endif
