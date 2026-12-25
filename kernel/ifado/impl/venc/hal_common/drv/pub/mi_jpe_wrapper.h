#ifndef _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_JPE_WRAPPER_H_
#define _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_JPE_WRAPPER_H_

#include "../../../../common/hal_common/mhal_common.h"
#include "../../hal/common/inc/mhve_def.h"

void MI_JPE_Wrapper_SetModParam(void);

MS_S32 MI_JPE_WRAPPER_DriverProbe(void);

MS_S32 MI_JPE_WRAPPER_DriverRemove(void);

int _DrvJpeProcShowDevInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData);

int _DrvJpeProcShowCtxInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData, uint32 u32ChannelBitMask);

#endif
