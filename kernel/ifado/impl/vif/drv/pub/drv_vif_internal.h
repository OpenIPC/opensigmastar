#ifndef _IMPL_VIF_DRV_PUB_DRV_VIF_INTERNAL_H_
#define _IMPL_VIF_DRV_PUB_DRV_VIF_INTERNAL_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_VIF_INPUT_MASK_CLIENT_MI = 0,
    E_VIF_INPUT_MASK_CLIENT_SENSORIF = 1,
} VIF_InputMaskClient_e;

s32 DRV_VIF_GetRealtimeWorkCh(u32 *u32VifCh);

#endif
