#ifndef _MHAL_CHIP_COMMON_ISPSCL_HAL_INFINITY6C_INC_HAL_ISPSCL_REG_RW_H_
#define _MHAL_CHIP_COMMON_ISPSCL_HAL_INFINITY6C_INC_HAL_ISPSCL_REG_RW_H_

#include "../pub/hal_ispscl.h"

void IspSclRegWM(ISPSCL_HAL_HANDLE pIspSclHalHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask);

#endif
