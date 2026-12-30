#ifndef _MHAL_CHIP_COMMON_AIO_HAL_INFINITY6B0_PUB_HAL_AUDIO_REG_H_
#define _MHAL_CHIP_COMMON_AIO_HAL_INFINITY6B0_PUB_HAL_AUDIO_REG_H_

#include "../../common/hal_audio_common.h"

typedef enum
{
    BACH_REG_BANK1 = 0,
    BACH_REG_BANK2 = 1,
    BACH_REG_BANK3 = 2,
    BACH_REG_BANK4 = 3,
} BachRegBank_e;

void HalBachSysSetBankBaseAddr(U32 nAddr);

void HalBachWriteRegByte(U32 nAddr, U8 regMsk, U8 nValue);

void HalBachWriteReg2Byte(U32 nAddr, U16 regMsk, U16 nValue);

void HalBachWriteReg(BachRegBank_e nBank, U8 nAddr, U16 regMsk, U16 nValue);

U16 HalBachReadReg2Byte(U32 nAddr);

U16 HalBachReadReg(BachRegBank_e nBank, U8 nAddr);

#endif
