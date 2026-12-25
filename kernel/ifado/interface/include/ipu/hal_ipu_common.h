#ifndef _INTERFACE_INCLUDE_IPU_HAL_IPU_COMMON_H_
#define _INTERFACE_INCLUDE_IPU_HAL_IPU_COMMON_H_

#include "hal_ipu_datatype.h"

enum
{
    HAL_IPU_REG_COPY,
    HAL_IPU_REG_AND,
    HAL_IPU_REG_OR,
};

enum
{
    HAL_IPU_REG_8BIT,
    HAL_IPU_REG_16BIT,
    HAL_IPU_REG_32BIT,
};

extern ipu_dev *_gpstDev;

void *Hal_Get_Reg_Addr(volatile void *pReg);
void Hal_Ipu_WriteReg(volatile void *pReg, uint32_t u32Value, int s32Op, int s32Width);
uint32_t Hal_Ipu_ReadReg32(volatile void *pReg);

#define HAL_IPU_REG(block, reg) \
    ((typeof(block))((unsigned long)Hal_Get_Reg_Addr(&(block)->reg) - offsetof(typeof(*(block)), reg)))
#define HAL_IPU_CHIPTOP(base, offset) ((volatile void *)((unsigned long)(base) + (offset)))

#endif
