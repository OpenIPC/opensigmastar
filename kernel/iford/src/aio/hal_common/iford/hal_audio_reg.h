#ifndef _IMPL_AIO_HAL_COMMON_IFORD_HAL_AUDIO_REG_H_
#define _IMPL_AIO_HAL_COMMON_IFORD_HAL_AUDIO_REG_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_BACH_REG_BANK1 = 0,
    E_BACH_REG_BANK2 = 1,
    E_BACH_REG_BANK3 = 2,
    E_BACH_REG_BANK4 = 3,
    E_BACH_REG_BANK5 = 4,
    E_BACH_REG_BANK6 = 5,
    E_MIU_REG_BANK = 6,
} BachRegBank_e;

void HalBachSysSetBankBaseAddr(MI_U64 nAddr);

void HalBachWriteRegByte(MI_U32 nAddr, MI_U8 regMsk, MI_U8 nValue);

void HalBachWriteReg2Byte(MI_U32 nAddr, MI_U16 regMsk, MI_U16 nValue);

void HalBachWriteReg(BachRegBank_e nBank, MI_U8 nAddr, MI_U16 regMsk, MI_U16 nValue);

MI_U16 HalBachReadReg2Byte(MI_U32 nAddr);

MI_U8 HalBachReadRegByte(MI_U32 nAddr);

MI_U16 HalBachReadReg(BachRegBank_e nBank, MI_U8 nAddr);

#endif
