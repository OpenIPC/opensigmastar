#include "cam_os_wrapper.h"
#include "../../common/mipitx_csi_debug.h"
#include "../pub/hal_mipitx_csi_st.h"

#define RIU_BASE_ADDR 0xFD000000

#define R2BYTE(u32Reg)                     (*(volatile unsigned short *)(RIU_BASE_ADDR + ((u32Reg) << 1)))
#define W2BYTE(u32Reg, u16Val)             (R2BYTE(u32Reg) = (u16Val))
#define W2BYTEMSK(u32Reg, u16Val, u16Mask) W2BYTE(u32Reg, (R2BYTE(u32Reg) & ~(u16Mask)) | ((u16Val) & (u16Mask)))

#define REG_MIPITX_CSI_MAC_BASE 0x153600

#define REG_MIPITX_CSI_IRQ_MASK   0xE0
#define REG_MIPITX_CSI_IRQ_CLEAR  0xE4
#define REG_MIPITX_CSI_IRQ_STATUS 0xE6

#define MIPITX_CSI_IRQ_MSK     0x0FFF
#define MIPITX_CSI_IRQ_TX_DONE 0x0002

#define HAL_MIPITX_CSI_IRQ_RET_FRAMEDONE 0x0001

void               HalMipiTxCsiIrqInit(void);
short unsigned int HalMipiTxCsiIrqGetFlag(short unsigned int u16IRQ);
void               HalMipiTxCsiIrqSetClear(short unsigned int u16IRQ, unsigned char bClear);
void               HalMipiTxCsiIrqSetMask(short unsigned int u16IRQ, unsigned char bMask);
short unsigned int HalMipiTxCsiIrqGetMask(short unsigned int u16IRQ);
short unsigned int HalMipiTxCsiIrqIsr(long long unsigned int u64Time);

void HalMipiTxCsiIrqInit(void)
{
}

short unsigned int HalMipiTxCsiIrqGetFlag(short unsigned int u16IRQ)
{
    unsigned int       u32Bank = REG_MIPITX_CSI_MAC_BASE;
    short unsigned int u16Mask;
    short unsigned int u16Flag = 0;

    u16Mask = u16IRQ & MIPITX_CSI_IRQ_MSK;

    if (u16Mask)
    {
        u16Flag = R2BYTE(u32Bank + REG_MIPITX_CSI_IRQ_STATUS) & u16Mask;
    }

    return u16Flag;
}

void HalMipiTxCsiIrqSetClear(short unsigned int u16IRQ, unsigned char bClear)
{
    short unsigned int u16Mask;
    unsigned int       u32Bank = REG_MIPITX_CSI_MAC_BASE;

    u16Mask = u16IRQ & MIPITX_CSI_IRQ_MSK;

    if (u16Mask)
    {
        W2BYTEMSK(u32Bank + REG_MIPITX_CSI_IRQ_CLEAR, bClear ? u16Mask : 0, bClear ? u16Mask : MIPITX_CSI_IRQ_MSK);
    }
}

void HalMipiTxCsiIrqSetMask(short unsigned int u16IRQ, unsigned char bMask)
{
    unsigned int       u32Bank = REG_MIPITX_CSI_MAC_BASE;
    short unsigned int u16Val;
    short unsigned int u16Mask;

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_IRQ, "[MIPITX_CSI_IRQ][%s @%d], Enable IRQ: 0x%x\n", __FUNCTION__, 76, u16IRQ);

    u16Mask = u16IRQ & MIPITX_CSI_IRQ_MSK;

    if (u16Mask)
    {
        u16Val = bMask ? u16Mask : 0;
        W2BYTEMSK(u32Bank + REG_MIPITX_CSI_IRQ_MASK, u16Val, u16Mask);
    }
}

short unsigned int HalMipiTxCsiIrqGetMask(short unsigned int u16IRQ)
{
    short unsigned int u16Val = 0;
    short unsigned int u16Mask;
    short unsigned int u16IrqMask;
    unsigned int       u32Bank = REG_MIPITX_CSI_MAC_BASE;

    u16Mask = u16IRQ & MIPITX_CSI_IRQ_MSK;

    if (u16Mask)
    {
        u16IrqMask = R2BYTE(u32Bank + REG_MIPITX_CSI_IRQ_MASK);
        u16Val     = u16IrqMask & ~u16Mask;
    }

    return u16Val;
}

short unsigned int HalMipiTxCsiIrqIsr(long long unsigned int u64Time)
{
    short unsigned int enRet = 0;
    short unsigned int u16Flag;
    short unsigned int u16Mask;
    short unsigned int u16RealFlag;
    short unsigned int u16ClrFlag = 0;
    short unsigned int u16OpenInt = MIPITX_CSI_IRQ_TX_DONE;

    u16Flag = HalMipiTxCsiIrqGetFlag(u16OpenInt);
    u16Mask = HalMipiTxCsiIrqGetMask(u16OpenInt);

    u16RealFlag = u16Flag & ~u16Mask;

    if (u16RealFlag & MIPITX_CSI_IRQ_TX_DONE)
    {
        u16ClrFlag = u16RealFlag;
        enRet |= HAL_MIPITX_CSI_IRQ_RET_FRAMEDONE;
        MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_IRQ, "[MIPITX_CSI_IRQ][%s @ %d], %s, Time: %llu\n", __FUNCTION__, 123, "TX_DONE",
                       u64Time);
    }

    HalMipiTxCsiIrqSetClear(u16ClrFlag, TRUE);
    HalMipiTxCsiIrqSetClear(~u16Mask, FALSE);

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_IRQ, "[MIPITX_CSI_IRQ][%s @ %d], Flag: 0x%x, Mask: 0x%x, Real: 0x%x, Clr: 0x%x, Ret: %d\n",
                   __FUNCTION__, 131, u16Flag, u16Mask, u16RealFlag, u16ClrFlag, enRet);

    return enRet;
}
