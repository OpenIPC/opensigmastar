#ifndef _HAL_SCL_IRQ_H_
#define _HAL_SCL_IRQ_H_


#include "hal_scl_utility.h"
#include "mi_common_datatype.h"
#include "mi_scl_impl_datatype.h"
#include "scl_init.h"

void HAL_SCL_IRQ_SetIrqMask(MI_BOOL bEn, MI_U64 u64Bit, HAL_SCL_COMMON_InModeType_e enHalInMode);

MI_BOOL HAL_SCL_IRQ_GetIrqBit(MI_SCL_IMPL_IrqType_e enIrq, HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U64 *pu64Bit);

void HAL_SCL_IRQ_SetIrqClear(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U64 u64Bit);

void HAL_SCL_IRQ_ForceCmdqIrqEn(MI_BOOL bEn, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_IRQ_CmdqIntMskEn(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_U64 HAL_SCL_IRQ_GetFlag(HAL_SCL_COMMON_InModeType_e enHalInMode);

void HAL_SCL_IRQ_Init(void);

void HAL_SCL_IRQ_Deinit(void);

#endif
