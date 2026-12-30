#ifndef _IMPL_VIF_HAL_PUB_HAL_VIF_INTERRUPT_H_
#define _IMPL_VIF_HAL_PUB_HAL_VIF_INTERRUPT_H_

#include "cam_os_wrapper.h"

struct IspDmaIntResult_s
{
    u32 IspDmaIntResultWQ;
    u32 IspDmaIntResultWQ1;
    u32 IspDmaIntResultWQ2;
    u32 IspDmaIntResultWQ3;
    u32 IspDmaIntResultWQ4;
    u32 IspDmaIntResultWQ5;
    u32 IspDmaIntResultWQ6;
    u32 IspDmaIntResultWQ7;
};

typedef struct IspDmaIntResult_s IspDmaIntResult_t;

void HAL_VIF_IspDmaMaskIntAll(void);

void HAL_VIF_IspDmaMaskInt1(u32 nMask);

void HAL_VIF_IspDmaMaskInt2(u32 nMask);

void HAL_VIF_IspDmaMaskInt5(u32 nMask);

void HAL_VIF_IspDmaMaskInt6(u32 nMask);

void HAL_VIF_IspDmaUnMaskInt1(u32 nMask);

void HAL_VIF_IspDmaUnMaskInt2(u32 nMask);

void HAL_VIF_IspDmaUnMaskInt5(u32 nMask);

void HAL_VIF_IspDmaUnMaskInt6(u32 nMask);

s32 HAL_VIF_IspDmaIsr(IspDmaIntResult_t *IspDmaIntResultWQ);

void HAL_VIF_IspVifIntMask(u32 chn_id, u16 mask);

void HAL_VIF_IspVifIntUnMask(u32 chn_id, u16 mask);

u16 HAL_VIF_IspVifIntMaskGet(u32 chn_id);

void HAL_VIF_IspVifIntClr(u32 chn_id, u32 mask);

u32 HAL_VIF_IspVifIntFinalStatus(u32 chn_id);

#endif
