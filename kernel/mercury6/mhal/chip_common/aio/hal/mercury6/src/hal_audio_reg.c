#include <linux/spinlock.h>
#include "cam_os_wrapper.h"
#include "../../common/hal_audio_common.h"
#include "../pub/hal_audio_reg.h"

#define BACH_RIU_BASE_ADDR 0x1F000000
#define BACH_REG_BANK_1 0x150200
#define BACH_REG_BANK_2 0x150300
#define BACH_REG_BANK_3 0x150400
#define BACH_REG_BANK_4 0x103400

#define WRITE_BYTE(_reg, _val) (*((volatile U8 *)(_reg))) = (U8)(_val)
#define WRITE_WORD(_reg, _val) (*((volatile U16 *)(_reg))) = (U16)(_val)
#define READ_BYTE(_reg) (*(volatile U8 *)(_reg))
#define READ_WORD(_reg) (*(volatile U16 *)(_reg))

static U32 _gnBaseRegAddr = BACH_RIU_BASE_ADDR;
static DEFINE_SPINLOCK(_gtBachRegLock);

void HalBachSysSetBankBaseAddr(U32 nAddr)
{
    _gnBaseRegAddr = nAddr;
}

void HalBachWriteRegByte(U32 nAddr, U8 regMsk, U8 nValue)
{
    U8 nConfigValue;
    unsigned long nFlags;

    spin_lock_irqsave(&_gtBachRegLock, nFlags);
    nConfigValue = READ_BYTE(_gnBaseRegAddr + ((nAddr) << 1) - ((nAddr) & 1));
    nConfigValue &= ~regMsk;
    nConfigValue |= (nValue & regMsk);
    WRITE_BYTE(_gnBaseRegAddr + ((nAddr) << 1) - ((nAddr) & 1), nConfigValue);
    spin_unlock_irqrestore(&_gtBachRegLock, nFlags);
}

void HalBachWriteReg2Byte(U32 nAddr, U16 regMsk, U16 nValue)
{
    U16 nConfigValue;
    unsigned long nFlags;

    spin_lock_irqsave(&_gtBachRegLock, nFlags);
    nConfigValue = READ_WORD(_gnBaseRegAddr + ((nAddr) << 1));
    nConfigValue &= ~regMsk;
    nConfigValue |= (nValue & regMsk);
    WRITE_WORD(_gnBaseRegAddr + ((nAddr) << 1), nConfigValue);
    spin_unlock_irqrestore(&_gtBachRegLock, nFlags);
}

void HalBachWriteReg(BachRegBank_e nBank, U8 nAddr, U16 regMsk, U16 nValue)
{
    U16 nConfigValue;
    unsigned long nFlags;

    spin_lock_irqsave(&_gtBachRegLock, nFlags);
    switch (nBank)
    {
        case BACH_REG_BANK1:
            nConfigValue = READ_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_1 + (U32)nAddr) << 1));
            nConfigValue &= ~regMsk;
            nConfigValue |= (nValue & regMsk);
            WRITE_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_1 + (U32)nAddr) << 1), nConfigValue);
            break;
        case BACH_REG_BANK2:
            nConfigValue = READ_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_2 + (U32)nAddr) << 1));
            nConfigValue &= ~regMsk;
            nConfigValue |= (nValue & regMsk);
            WRITE_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_2 + (U32)nAddr) << 1), nConfigValue);
            break;
        case BACH_REG_BANK3:
            nConfigValue = READ_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_3 + (U32)nAddr) << 1));
            nConfigValue &= ~regMsk;
            nConfigValue |= (nValue & regMsk);
            WRITE_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_3 + (U32)nAddr) << 1), nConfigValue);
            break;
        case BACH_REG_BANK4:
            nConfigValue = READ_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_4 + (U32)nAddr) << 1));
            nConfigValue &= ~regMsk;
            nConfigValue |= (nValue & regMsk);
            WRITE_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_4 + (U32)nAddr) << 1), nConfigValue);
            break;
        default:
            break;
    }
    spin_unlock_irqrestore(&_gtBachRegLock, nFlags);
}

U16 HalBachReadReg2Byte(U32 nAddr)
{
    return READ_WORD(_gnBaseRegAddr + ((nAddr) << 1));
}

U8 HalBachReadRegByte(U32 nAddr)
{
    return READ_BYTE(_gnBaseRegAddr + ((nAddr) << 1) - ((nAddr) & 1));
}

U16 HalBachReadReg(BachRegBank_e nBank, U8 nAddr)
{
    switch (nBank)
    {
        case BACH_REG_BANK1:
            return READ_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_1 + (U32)nAddr) << 1));
        case BACH_REG_BANK2:
            return READ_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_2 + (U32)nAddr) << 1));
        case BACH_REG_BANK3:
            return READ_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_3 + (U32)nAddr) << 1));
        case BACH_REG_BANK4:
            return READ_WORD(_gnBaseRegAddr + ((BACH_REG_BANK_4 + (U32)nAddr) << 1));
        default:
            return 0;
    }
}
