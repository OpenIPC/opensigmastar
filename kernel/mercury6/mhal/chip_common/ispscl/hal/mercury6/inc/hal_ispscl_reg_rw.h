#ifndef _CHIP_COMMON_ISPSCL_HAL_MERCURY6_INC_HAL_ISPSCL_REG_RW_H_
#define _CHIP_COMMON_ISPSCL_HAL_MERCURY6_INC_HAL_ISPSCL_REG_RW_H_

#include "../pub/hal_ispscl.h"

void ISPSCL_RegWM(ISPSCL_HAL_HANDLE pIspSclHalHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask);

#endif
