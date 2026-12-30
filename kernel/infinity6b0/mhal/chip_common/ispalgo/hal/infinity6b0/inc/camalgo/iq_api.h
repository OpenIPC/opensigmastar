#ifndef _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6B0_INC_CAMALGO_IQ_API_H_
#define _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6B0_INC_CAMALGO_IQ_API_H_

#include "iq_regset.h"

unsigned int hal_IQ_API20_IP2API(unsigned int blk_ind);

short unsigned int hal_IQ_API20_EnGet(iq_handle_t *handle, unsigned char omxind, short unsigned int *LevArr);

void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle);

int hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2);

int hal_IQ_API20_SET_ALL(iq_handle_t *handle, unsigned char omx_ind, unsigned char isoind);

#endif
