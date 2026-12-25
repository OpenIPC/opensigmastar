#ifndef _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_VENC_WRAPPER_H_
#define _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_VENC_WRAPPER_H_

#include "../../../../common/hal_common/mhal_common.h"
#include "../../hal/common/inc/mhve_def.h"

MS_S32 MI_VENC_WRAPPER_DriverProbe(void);

MS_S32 MI_VENC_WRAPPER_DriverRemove(void);

int _DrvVencProcShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData);

int _DrvVencProcShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask);

void MI_VENC_Wrapper_Venc50ProcShowVcoreClk(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_Venc50ProcWriteVcoreClk(uint32 u32DevId, uint32 u32ClkRate);

void MI_VENC_Wrapper_Venc50ProcShowRiscvClk(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_Venc50ProcWriteRiscvClk(uint32 u32DevId, uint32 u32ClkRate);

void MI_VENC_Wrapper_ShowJpeClock(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_SetJpeClock(uint32 u32DevId, uint32 u32Rate);

void MI_VENC_Wrapper_SetModParam(void);

#endif
