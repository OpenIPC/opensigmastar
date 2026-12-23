#ifndef _MHAL_CHIP_COMMON_CSI_DRV_INC_DRV_CSI_ISR_H_
#define _MHAL_CHIP_COMMON_CSI_DRV_INC_DRV_CSI_ISR_H_

#include "cam_os_wrapper.h"

s32 DrvCsiIntShow(u32 nSnrPad, char *sBuf, unsigned int nStrLen);

s32 DrvCsiIsrHandler(u32 nSnrPad, void *para);

#endif
