#ifndef _IMPL_ISP_HAL_COMMON_IFADO_IQ_API_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_IQ_API_H_

#include "../ispalgo_types.h"
#include "iq_regset.h"

MS_U16 hal_IQ_API20_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr);

void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle);

MS_S32 hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2);

MS_S32 hal_IQ_API20_SET_ALL(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind);

int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData);
inline int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_AWB_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_FPN_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_NE_Apply(iq_handle_t *iq_handle, void *pData);

#endif
