#ifndef _DRV_DISP_OS_H_
#define _DRV_DISP_OS_H_


#include "drv_disp_os_header.h"
#include "mi_common_datatype.h"

void DRV_DISP_OS_Printf(MI_U32 flag, const char *szFmt, ...);

MI_U8 DRV_DISP_OS_SetClkOn(void *pClkEn, void *pClkRate, MI_U32 u32ClkRateSize);

MI_U8 DRV_DISP_OS_SetClkOff(MI_U32 u32ClkRateSize);

MI_U64 DRV_DISP_OS_GetSystemTimeStamp(void);

MI_U8 DRV_DISP_OS_CreateMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg);

MI_U8 DRV_DISP_OS_DestroyMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg);

MI_U8 DRV_DISP_OS_ObtainMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg);

MI_U8 DRV_DISP_OS_ReleaseMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg);

MI_S32 DRV_DISP_OS_StrCmp(MI_U8 *str, const char *dstr);

MI_U32 *DRV_DISP_OS_GpioPadModeToPadIndex(MI_U32 u32PadMode);

MI_U8 DRV_DISP_OS_GpioDrvSet(MI_U8 u8GpioIdx, MI_U8 u8Level);

MI_U8 DRV_DISP_OS_GpioDrvGet(MI_U8 u8GpioIdx, MI_U8 *pu8Level);

MI_U8 DRV_DISP_OS_SetPixelClkConfig(MI_U32 u32Dev, MI_U32 u32ParentClkIndex);

MI_U8 DRV_DISP_OS_PadMuxGetMode(MI_U32 u32Interface, MI_U32 *pu32PadMode);

#endif
