#ifndef _CHIP_COMMON_ISPALGO_HAL_MERCURY6_INC_CAMALGO_IQ_API_H_
#define _CHIP_COMMON_ISPALGO_HAL_MERCURY6_INC_CAMALGO_IQ_API_H_

#include "../../../../drv/common/ispalgo_types.h"
#include "iq_regset.h"

MS_U32 hal_IQ_API20_IP2API(MS_U32 blk_ind);

MS_U16 hal_IQ_API20_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr);

void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle);

MS_S32 hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2);

MS_S32 hal_IQ_API20_SET_ALL(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind);

int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData);

int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData);

int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData);

int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData);

#endif
