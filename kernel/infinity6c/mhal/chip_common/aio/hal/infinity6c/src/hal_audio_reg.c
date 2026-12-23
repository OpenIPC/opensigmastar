#include "../../../drv/pub/mhal_audio_common.h"
#include "../../common/hal_audio_common.h"
#include "../pub/hal_audio_sys.h"
#include "../pub/hal_audio_reg.h"
#include "ms_platform.h"

#define BACH_RIU_BASE_ADDR 0x1F000000
#define BACH_REG_BANK_1    0x150200
#define BACH_REG_BANK_2    0x150300
#define BACH_REG_BANK_3    0x150400
#define BACH_REG_BANK_4    0x150500
#define BACH_REG_BANK_5    0x103400

#define WRITE_REG_MSK(addr, msk, val)                   \
    do                                                  \
    {                                                   \
        a = g_nBaseRegAddr + (((U32)(addr) >> 1) << 2); \
        v = (val);                                      \
        m = (msk);                                      \
        OUTREGMSK16_BIT_OP(a, v, m);                    \
    } while (0)

static U32 g_nBaseRegAddr = BACH_RIU_BASE_ADDR;

void HalBachSysSetBankBaseAddr(U64 nAddr)
{
    g_nBaseRegAddr = BACH_RIU_BASE_ADDR;
}

void HalBachWriteRegByte(U32 nAddr, U8 regMsk, U8 nValue)
{
    U32 a, v, m;

    a = g_nBaseRegAddr + ((nAddr >> 1) << 2);
    v = nValue;
    m = regMsk;
    if (nAddr & 1)
    {
        v <<= 8;
        m <<= 8;
    }
    OUTREGMSK16_BIT_OP(a, v, m);
}

void HalBachWriteReg2Byte(U32 nAddr, U16 regMsk, U16 nValue)
{
    U32 a, v, m;

    WRITE_REG_MSK(nAddr, regMsk, nValue);
}

void HalBachWriteReg(BachRegBank_e nBank, U8 nAddr, U16 regMsk, U16 nValue)
{
    U32 a, v, m;

    switch (nBank)
    {
        case E_BACH_REG_BANK1:
            WRITE_REG_MSK(BACH_REG_BANK_1 + nAddr, regMsk, nValue);
            break;
        case E_BACH_REG_BANK2:
            WRITE_REG_MSK(BACH_REG_BANK_2 + nAddr, regMsk, nValue);
            break;
        case E_BACH_REG_BANK3:
            WRITE_REG_MSK(BACH_REG_BANK_3 + nAddr, regMsk, nValue);
            break;
        case E_BACH_REG_BANK4:
            WRITE_REG_MSK(BACH_REG_BANK_4 + nAddr, regMsk, nValue);
            break;
        case E_BACH_REG_BANK5:
            WRITE_REG_MSK(BACH_REG_BANK_5 + nAddr, regMsk, nValue);
            break;
        default:
            break;
    }
}

U16 HalBachReadReg2Byte(U32 nAddr)
{
    return INREG16(g_nBaseRegAddr + (nAddr << 1));
}

U8 HalBachReadRegByte(U32 nAddr)
{
    return INREG8(g_nBaseRegAddr + (nAddr << 1) - (nAddr & 1));
}

U16 HalBachReadReg(BachRegBank_e nBank, U8 nAddr)
{
    switch (nBank)
    {
        case E_BACH_REG_BANK1:
            return INREG16(g_nBaseRegAddr + ((BACH_REG_BANK_1 + nAddr) << 1));
        case E_BACH_REG_BANK2:
            return INREG16(g_nBaseRegAddr + ((BACH_REG_BANK_2 + nAddr) << 1));
        case E_BACH_REG_BANK3:
            return INREG16(g_nBaseRegAddr + ((BACH_REG_BANK_3 + nAddr) << 1));
        case E_BACH_REG_BANK4:
            return INREG16(g_nBaseRegAddr + ((BACH_REG_BANK_4 + nAddr) << 1));
        case E_BACH_REG_BANK5:
            return INREG16(g_nBaseRegAddr + ((BACH_REG_BANK_5 + nAddr) << 1));
        default:
            return 0;
    }
}
