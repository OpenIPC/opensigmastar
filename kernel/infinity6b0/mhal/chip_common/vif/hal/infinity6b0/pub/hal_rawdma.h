#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6B0_PUB_HAL_RAWDMA_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6B0_PUB_HAL_RAWDMA_H_

#include "hal_dma.h"

int HalRawDma_GroupReset(unsigned int uGroup);

int HalRawDma_GlobalEnable(void);

int HalRawDma_Config(unsigned int uCh, WdmaCropParam_t *ptCrop, unsigned int uMiuBase);

int HalRawDma_Trigger(unsigned int uCh, WdmaTrigMode_e eMode);

int HalRawDma_GroupEnable(unsigned int uGroup);

#endif
