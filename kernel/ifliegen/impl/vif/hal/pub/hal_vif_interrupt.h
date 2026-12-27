#ifndef _HAL_VIF_INTERRUPT_H_
#define _HAL_VIF_INTERRUPT_H_


#include "cam_os_wrapper.h"

void HAL_VIF_IspDmaMaskIntAll(void);

u32 HAL_VIF_IspDmaGetIntStatus1(u32 wdma_id);

u32 HAL_VIF_IspDmaGetIntStatus3(void);

u32 HAL_VIF_IspDmaGetIntStatus5(void);

void HAL_VIF_IspDmaMaskClear1(u32 wdma_id, u32 nClear);

void HAL_VIF_IspDmaMaskClear3(u32 nClear);

void HAL_VIF_IspDmaMaskClear5(u32 nClear);

void HAL_VIF_IspDmaMaskInt1(u32 wdma_id, u32 nMask);

void HAL_VIF_IspDmaMaskInt3(u32 nMask);

void HAL_VIF_IspDmaMaskInt5(u32 nMask);

void HAL_VIF_IspDmaUnMaskInt1(u32 wdma_id, u32 nMask);

void HAL_VIF_IspDmaUnMaskInt3(u32 nMask);

void HAL_VIF_IspDmaUnMaskInt5(u32 nMask);

void HAL_VIF_IspVifIntMask(u32 chnId, u16 mask);

void HAL_VIF_IspVifIntUnMask(u32 chnId, u16 mask);

u16 HAL_VIF_IspVifIntMaskGet(u32 chnId);

void HAL_VIF_IspVifIntClr(u32 chnId, u32 mask);

u32 HAL_VIF_IspVifIntFinalStatus(u32 chnId);

#endif
