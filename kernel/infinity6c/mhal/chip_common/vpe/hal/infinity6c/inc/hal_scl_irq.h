#ifndef _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6C_INC_HAL_SCL_IRQ_H_
#define _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6C_INC_HAL_SCL_IRQ_H_

#include "../../../drv/inc/hal_scl_common.h"
#include "../../../drv/pub/mhal_vpe.h"
#include "hal_scl_utility.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_HAL_SCL_IRQ_VSYNC = 0,
    E_HAL_SCL_IRQ_DONE = 1,
    E_HAL_SCL_IRQ_CRC_FAIL = 2,
    E_HAL_SCL_IRQ_MAX = 3,
} HAL_SCL_IRQ_Type_e;

typedef struct
{
    MI_U16 u16ProcCnt;
    MI_U16 u16IrqCnt[3];
    MI_U64 u64ProcTime;
    MI_U64 u64VsyncTime;
    MI_U64 u64CurProcDiffProcTime;
    MI_U64 u64AccProcDiffProcTime;
    MI_U64 u64CurVsyncDiffDoneTime;
    MI_U64 u64AccVsyncDiffDoneTime;
    MI_U16 u16SwFps100x;
    MI_U16 u16HwFps100x;
} HAL_SCL_IRQ_Stastic_t;

void HAL_SCL_IRQ_ForceCmdqIrqEn(MI_BOOL bEn, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_IRQ_CmdqIntMskEn(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_U32 HAL_SCL_IRQ_GetIrqId(MHalVpeSclIrq_t *pstIrq);

void HAL_SCL_IRQ_SetIrqId(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U32 u32IrqId);

MI_BOOL HAL_SCL_IRQ_EnableIrq(MHalVpeSclIrq_t *pstIrq);

MHalVpeIrqStatus_e HAL_SCL_IRQ_IsrHandler(MHalVpeSclIrq_t *pstIrq);

void HAL_SCL_IRQ_Init(void);

void HAL_SCL_IRQ_Deinit(void);

void HAL_SCL_IRQ_CalcProcDiffProcTime(HAL_SCL_IRQ_Stastic_t *pIrqSt, MI_U64 u64CurTime);

#endif
