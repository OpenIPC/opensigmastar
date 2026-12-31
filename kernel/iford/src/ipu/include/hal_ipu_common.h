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

void *Hal_Ipu_LockReg(volatile void *pReg);
void Hal_Ipu_UnlockReg(void);
void Hal_Ipu_WriteReg(volatile void *pReg, uint32_t u32Value, int s32Op, int s32Width);
uint32_t Hal_Ipu_ReadReg32(volatile void *pReg);

#define HAL_IPU_LOCK_REG(block, reg) \
    ((typeof(block))((unsigned long)Hal_Ipu_LockReg(&(block)->reg) - offsetof(typeof(*(block)), reg)))
#define HAL_IPU_SET(block, reg, field, value)           \
    do                                                  \
    {                                                   \
        uint32_t _value = (value);                      \
        HAL_IPU_LOCK_REG(block, reg)->field = _value;   \
        Hal_Ipu_UnlockReg();                            \
    } while (0)
#define HAL_IPU_GET(block, reg, field)                        \
    ({                                                        \
        uint32_t _value = HAL_IPU_LOCK_REG(block, reg)->field; \
        Hal_Ipu_UnlockReg();                                  \
        _value;                                               \
    })
#define HAL_IPU_CHIPTOP(base, offset) ((volatile void *)((unsigned long)(base) + (offset)))

#endif
