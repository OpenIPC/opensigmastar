#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_DMA_IF_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_DMA_IF_H_


unsigned char HalDispDmaIfInit(void *pCtx);

unsigned char HalDispDmaIfDeInit(void *pCtx);

unsigned char HalDispDmaIfBind(void *pCtx);

unsigned char HalDispDmaIfUnBind(void *pCtx);

unsigned char HalDispDmaIfSetAttr(void *pCtx);

unsigned char HalDispDmaIfSetBufferAttr(void *pCtx);

#endif
