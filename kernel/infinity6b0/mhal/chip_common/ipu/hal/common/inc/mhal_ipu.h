#ifndef _MHAL_CHIP_COMMON_IPU_HAL_COMMON_INC_MHAL_IPU_H_
#define _MHAL_CHIP_COMMON_IPU_HAL_COMMON_INC_MHAL_IPU_H_

#include "../../../drv/pub/mdrv_ipu_datatype.h"

int MHAL_IPU_clear_dla_irq(void);

int MHAL_IPU_GET_DLAPowerSts(void);

void MHAL_IPU_DLA_PowerOn(void);

void MHAL_IPU_DLA_PowerOff(void);

void MHAL_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr);

#endif
