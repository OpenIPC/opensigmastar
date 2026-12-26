#ifndef _IQ_API_H_
#define _IQ_API_H_

typedef struct IQ_REGSET_HANDLE_s iq_handle_t;

#include "iq_regset.h"
#include "ispalgo_types.h"

MS_U16 IQ_API_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr);

MS_S32 IQ_API_InitParameters(iq_handle_t *handle, IQAPI20_t *pApi);

MS_S32 IQ_API_SetAll(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind);

#endif
