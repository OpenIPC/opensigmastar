#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "ms_platform.h"
#include "mhal_audio_common.h"
#include "hal_audio_common.h"
#include "hal_audio_sys.h"
#include "hal_audio_reg.h"

#define BACH_RIU_BASE_ADDR 0x1F000000
#define BACH_REG_BANK_1    0x150200
#define BACH_REG_BANK_2    0x150300
#define BACH_REG_BANK_3    0x150400
#define BACH_REG_BANK_4    0x150500
#define BACH_REG_BANK_5    0x103400

#define WRITE_REG_MSK(addr, msk, val)                   \
    do                                                  \
    {                                                   \
        a = g_nBaseRegAddr + (((MI_U32)(addr) >> 1) << 2); \
        v = (val);                                      \
        m = (msk);                                      \
        OUTREGMSK16_BIT_OP(a, v, m);                    \
    } while (0)

static MI_U32 g_nBaseRegAddr = BACH_RIU_BASE_ADDR;

void HAL_AUDIO_SysSetBankBaseAddr(MI_U64 nAddr)
{
    g_nBaseRegAddr = BACH_RIU_BASE_ADDR;
}

void HAL_AUDIO_WriteRegByte(MI_U32 nAddr, MI_U8 regMsk, MI_U8 nValue)
{
    MI_U32 a, v, m;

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

void HAL_AUDIO_WriteReg2Byte(MI_U32 nAddr, MI_U16 regMsk, MI_U16 nValue)
{
    MI_U32 a, v, m;

    WRITE_REG_MSK(nAddr, regMsk, nValue);
}

void HAL_AUDIO_WriteReg(BachRegBank_e nBank, MI_U8 nAddr, MI_U16 regMsk, MI_U16 nValue)
{
    MI_U32 a, v, m;

    a = g_nBaseRegAddr;
    v = nValue;
    m = regMsk;
    switch (nBank)
    {
        case E_BACH_REG_BANK1:
            a += ((BACH_REG_BANK_1 + nAddr) >> 1) << 2;
            OUTREGMSK16_BIT_OP(a, v, m);
            break;
        case E_BACH_REG_BANK2:
            a += ((BACH_REG_BANK_2 + nAddr) >> 1) << 2;
            OUTREGMSK16_BIT_OP(a, v, m);
            break;
        case E_BACH_REG_BANK3:
            a += ((BACH_REG_BANK_3 + nAddr) >> 1) << 2;
            OUTREGMSK16_BIT_OP(a, v, m);
            break;
        case E_BACH_REG_BANK4:
            a += ((BACH_REG_BANK_4 + nAddr) >> 1) << 2;
            OUTREGMSK16_BIT_OP(a, v, m);
            break;
        case E_BACH_REG_BANK5:
            a += ((BACH_REG_BANK_5 + nAddr) >> 1) << 2;
            OUTREGMSK16_BIT_OP(a, v, m);
            break;
        default:
            break;
    }
}

MI_U16 HAL_AUDIO_ReadReg2Byte(MI_U32 nAddr)
{
    return INREG16(g_nBaseRegAddr + (nAddr << 1));
}

MI_U8 HAL_AUDIO_ReadRegByte(MI_U32 nAddr)
{
    return INREG8(g_nBaseRegAddr + (nAddr << 1) - (nAddr & 1));
}

MI_U16 HAL_AUDIO_ReadReg(BachRegBank_e nBank, MI_U8 nAddr)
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
