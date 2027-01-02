#ifndef _CHIP_COMMON_VIF_HAL_INFINITY6E_PUB_HAL_DMA_H_
#define _CHIP_COMMON_VIF_HAL_INFINITY6E_PUB_HAL_DMA_H_

#include "cam_os_wrapper.h"
#include "vif_datatype.h"

typedef struct
{
    u32 uX;
    u32 uY;
    u32 uW;
    u32 uH;
} WdmaCropParam_t;

typedef enum
{
    WDMA_TRIG_SINGLE = 0,
    WDMA_TRIG_CONTINUE = 1,
    WDMA_TRIG_STOP = 2,
} WdmaTrigMode_e;

void HalDmaSetBaseAddr(void);

s32 HalDma_TriggerSub(u32 uCh, WdmaTrigMode_e eMode);

void HalDma_LineCntIrqMask(VIF_CHANNEL_e ch, u8 mask, u8 on_off);

void HalDma_LineCntIrqClr(VIF_CHANNEL_e ch, u8 mask);

void HalDma_SetDmaLineCnt(VIF_CHANNEL_e ch, u16 cntY, u16 cntC, u16 cnty, u16 cntc);

#endif
