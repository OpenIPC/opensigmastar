#ifndef _CHIP_COMMON_ISP_HAL_INFINITY6E_INC_HAL_REG_RW_H_
#define _CHIP_COMMON_ISP_HAL_INFINITY6E_INC_HAL_REG_RW_H_

#include "../pub/hal_isp.h"
#include "cam_os_wrapper.h"

typedef struct
{
    u16 nOffsetReg;
    u16 nMaskReg;
} tIspRegIndexTableWM;

typedef struct
{
    u16 nOffsetReg;
    u16 nMaskReg;
    u16 nValue;
} tIspRegValueTableWM;

void ISP_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, u16 nOffset, u16 nVal);

void ISP_RegWM(void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask);

void ISP_RegIndexTableWM(void *pVirtBankBase, void *pSrcShadow, tIspRegIndexTableWM *pIspRegTable, u16 nTableLength);

void ISP_RegValueTableWM(void *pVirtBankBase, tIspRegValueTableWM *pIspRegTable, u16 nTableLength);

#endif
