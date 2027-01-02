#ifndef _IMPL_DISP_HAL_COMMON_DRV_DISP_IRQ_H_
#define _IMPL_DISP_HAL_COMMON_DRV_DISP_IRQ_H_

#include "disp/mi_disp_impl_datatype.h"
#include "drv_disp_ctx.h"
#include "mi_common_datatype.h"

void DRV_DISP_IRQ_Init(void);

MI_U8 DRV_DISP_IRQ_GetIsrNum(void *pDevCtx, MI_U32 *pu32IsrNum);

MI_U8 DRV_DISP_IRQ_Enable(void *pDevCtx, MI_U32 u32DevIrq, MI_U8 bEnable);

MI_U8 DRV_DISP_IRQ_GetFlag(void *pDevCtx, MI_DISP_IMPL_MhalIRQFlag_t *pstIrqFlag);

MI_U8 DRV_DISP_IRQ_Clear(void *pDevCtx, void *pData);

MI_U8 DRV_DISP_IRQ_Str(DRV_DISP_CTX_Config_t *pCtx, MI_U8 bResume);

MI_U8 DRV_DISP_IRQ_CreateInternalIsr(void *pDispCtx);

MI_U8 DRV_DISP_IRQ_DestroyInternalIsr(void *pDispCtx);

#endif
