#ifndef _CHIP_COMMON_JPD_HAL_COMMON_INC_OSALJPD_H_
#define _CHIP_COMMON_JPD_HAL_COMMON_INC_OSALJPD_H_

#include "MsCommon.h"

typedef void (*OSAL_NJPD_IsrFuncCb)(MS_U32);

MS_S32 OSAL_NJPD_MutexCreate(MS_U8 *pu8Name);

MS_BOOL OSAL_NJPD_MutexDelete(MS_S32 s32MutexId);

MS_BOOL OSAL_NJPD_ISR_Disable(void);

MS_BOOL OSAL_NJPD_ISR_Enable(void);

MS_BOOL OSAL_NJPD_ISR_Attach(OSAL_NJPD_IsrFuncCb pfnISRCB);

MS_BOOL OSAL_NJPD_ISR_Detach(void);

#endif
