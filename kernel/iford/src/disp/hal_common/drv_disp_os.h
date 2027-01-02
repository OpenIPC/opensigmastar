#ifndef _IMPL_DISP_HAL_COMMON_DRV_DISP_OS_H_
#define _IMPL_DISP_HAL_COMMON_DRV_DISP_OS_H_

#include "../hal_linux/drv_disp_os_header.h"
#include "mi_common_datatype.h"

MI_U8 DRV_DISP_OS_SetClkOn(void *pClkEn, void *pClkRate, MI_U32 u32ClkRateSize);

MI_U8 DRV_DISP_OS_SetClkOff(void *pClkEn, void *pClkRate, MI_U32 u32ClkRateSize);

MI_U64 DRV_DISP_OS_GetSystemTimeStamp(void);

MI_U8 DRV_DISP_OS_CreateMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg);

MI_U8 DRV_DISP_OS_DestroyMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg);

MI_U8 DRV_DISP_OS_ObtainMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg);

MI_U8 DRV_DISP_OS_ReleaseMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg);

MI_S32 DRV_DISP_OS_StrCmp(MI_U8 *str, const char *dstr);

MI_U8 DRV_DISP_OS_SetLpllClkConfig(MI_U64 u64Dclk, MI_U8 bDsi);

#include "disp_macros.h"

#endif
