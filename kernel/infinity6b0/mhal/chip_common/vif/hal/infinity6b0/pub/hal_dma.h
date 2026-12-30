#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6B0_PUB_HAL_DMA_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6B0_PUB_HAL_DMA_H_

#include "vif_datatype.h"

typedef struct
{
    unsigned int uX;
    unsigned int uY;
    unsigned int uW;
    unsigned int uH;
} WdmaCropParam_t;

typedef enum
{
    WDMA_TRIG_SINGLE = 0,
    WDMA_TRIG_CONTINUE = 1,
    WDMA_TRIG_STOP = 2,
} WdmaTrigMode_e;

void HalDmaSetBaseAddr(void);

int HalDma_TriggerSub(unsigned int uCh, WdmaTrigMode_e eMode);

void HalDma_LineCntIrqMask(VIF_CHANNEL_e ch, unsigned char mask, unsigned char on_off);

void HalDma_LineCntIrqClr(VIF_CHANNEL_e ch, unsigned char mask);

void HalDma_SetDmaLineCnt(VIF_CHANNEL_e ch, short unsigned int cntY, short unsigned int cntC, short unsigned int cnty, short unsigned int cntc);

#endif
