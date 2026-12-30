#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_INC_HAL_REG_RW_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_INC_HAL_REG_RW_H_

#include "../pub/hal_isp.h"

typedef struct
{
    short unsigned int nOffsetReg;
    short unsigned int nMaskReg;
} tIspRegIndexTableWM;

typedef struct
{
    short unsigned int nOffsetReg;
    short unsigned int nMaskReg;
    short unsigned int nValue;
} tIspRegValueTableWM;

void ISP_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal);

void ISP_RegWM(void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask);

void ISP_RegIndexTableWM(void *pVirtBankBase, void *pSrcShadow, tIspRegIndexTableWM *pIspRegTable, short unsigned int nTableLength);

void ISP_RegValueTableWM(void *pVirtBankBase, tIspRegValueTableWM *pIspRegTable, short unsigned int nTableLength);

#endif
