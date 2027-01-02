#ifndef _I2M_MHAL_JPE_H_
#define _I2M_MHAL_JPE_H_

#include "mhal_venc.h"

MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev);

MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);

#endif
