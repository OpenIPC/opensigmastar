#ifndef _CHIP_COMMON_MIPITX_HAL_INFINITY6E_PUB_HAL_MIPITX_CSI_IRQ_H_
#define _CHIP_COMMON_MIPITX_HAL_INFINITY6E_PUB_HAL_MIPITX_CSI_IRQ_H_


void HalMipiTxCsiIrqSetClear(short unsigned int u16IRQ, unsigned char bClear);

void HalMipiTxCsiIrqSetMask(short unsigned int u16IRQ, unsigned char bMask);

short unsigned int HalMipiTxCsiIrqIsr(long long unsigned int u64Time);

#endif
