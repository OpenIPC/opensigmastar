#ifndef _HAL_AUDIO_REG_H_
#define _HAL_AUDIO_REG_H_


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

void HAL_AUDIO_SysSetBankBaseAddr(MI_U64 nAddr);

void HAL_AUDIO_WriteRegByte(MI_U32 nAddr, MI_U8 regMsk, MI_U8 nValue);

void HAL_AUDIO_WriteReg2Byte(MI_U32 nAddr, MI_U16 regMsk, MI_U16 nValue);

void HAL_AUDIO_WriteReg(BachRegBank_e nBank, MI_U8 nAddr, MI_U16 regMsk, MI_U16 nValue);

MI_U16 HAL_AUDIO_ReadReg2Byte(MI_U32 nAddr);

MI_U16 HAL_AUDIO_ReadReg(BachRegBank_e nBank, MI_U8 nAddr);

#endif
