#include "../pub/mipitx_csi_debug.h"
#include "../pub/hal_mipitx_csi_st.h"

#define RIU_BASE_ADDR 0xFD000000

#define R2BYTE(u32Reg)                     (*(volatile unsigned short *)(RIU_BASE_ADDR + ((u32Reg) << 1)))
#define W2BYTE(u32Reg, u16Val)             (R2BYTE(u32Reg) = (u16Val))
#define W2BYTEMSK(u32Reg, u16Val, u16Mask) W2BYTE(u32Reg, (R2BYTE(u32Reg) & ~(u16Mask)) | ((u16Val) & (u16Mask)))

#define REG_MIPITX_CSI_MAC_BASE 0x120600

#define REG_MIPITX_CSI_IRQ_MASK   0xE0
#define REG_MIPITX_CSI_IRQ_CLEAR  0xE4
#define REG_MIPITX_CSI_IRQ_STATUS 0xE6

#define MIPITX_CSI_IRQ_MSK     0x0FFF
#define MIPITX_CSI_IRQ_TX_DONE 0x0002

#define HAL_MIPITX_CSI_IRQ_RET_FRAMEDONE 0x0001

void HalMipiTxCsiIrqInit(void);
short unsigned int HalMipiTxCsiIrqGetFlag(short unsigned int u16IRQ);
void HalMipiTxCsiIrqSetClear(short unsigned int u16IRQ, unsigned char bClear);
void HalMipiTxCsiIrqSetMask(short unsigned int u16IRQ, unsigned char bMask);
short unsigned int HalMipiTxCsiIrqGetMask(short unsigned int u16IRQ);
short unsigned int HalMipiTxCsiIrqIsr(long long unsigned int u64Time);

void HalMipiTxCsiIrqInit(void)
{
}

short unsigned int HalMipiTxCsiIrqGetFlag(short unsigned int u16IRQ)
{
    u16IRQ = u16IRQ & MIPITX_CSI_IRQ_MSK;
    if (u16IRQ)
        return R2BYTE(REG_MIPITX_CSI_MAC_BASE + REG_MIPITX_CSI_IRQ_STATUS) & u16IRQ;
    return 0;
}


void HalMipiTxCsiIrqSetClear(short unsigned int u16IRQ, unsigned char bClear)
{
    short unsigned int u16Mask;
    unsigned int       u32Bank = REG_MIPITX_CSI_MAC_BASE;

    u16Mask = u16IRQ & MIPITX_CSI_IRQ_MSK;
    if (u16Mask)
        W2BYTEMSK(u32Bank + REG_MIPITX_CSI_IRQ_CLEAR, bClear ? u16Mask : 0, bClear ? u16Mask : MIPITX_CSI_IRQ_MSK);
}

void HalMipiTxCsiIrqSetMask(short unsigned int u16IRQ, unsigned char bMask)
{
    u16IRQ = u16IRQ & MIPITX_CSI_IRQ_MSK;
    if (u16IRQ)
        W2BYTE(REG_MIPITX_CSI_MAC_BASE + REG_MIPITX_CSI_IRQ_MASK, (R2BYTE(REG_MIPITX_CSI_MAC_BASE + REG_MIPITX_CSI_IRQ_MASK) & ~u16IRQ) | (bMask ? u16IRQ : 0));
}



short unsigned int HalMipiTxCsiIrqGetMask(short unsigned int u16IRQ)
{
    u16IRQ = u16IRQ & MIPITX_CSI_IRQ_MSK;
    if (u16IRQ)
        return R2BYTE(REG_MIPITX_CSI_MAC_BASE + REG_MIPITX_CSI_IRQ_MASK) & ~u16IRQ;
    return 0;
}


short unsigned int HalMipiTxCsiIrqIsr(long long unsigned int u64Time)
{
    u16 u16Flag;
    u16 u16Mask;
    u16 u16Ret = 0;

    u16Flag = HalMipiTxCsiIrqGetFlag(MIPITX_CSI_IRQ_TX_DONE);
    u16Mask = ~HalMipiTxCsiIrqGetMask(MIPITX_CSI_IRQ_TX_DONE);
    u16Flag &= u16Mask;
    if (u16Flag)
        u16Ret = HAL_MIPITX_CSI_IRQ_RET_FRAMEDONE;
    HalMipiTxCsiIrqSetClear(u16Flag, 1);
    HalMipiTxCsiIrqSetClear(u16Mask, 0);
    return u16Ret;
}

