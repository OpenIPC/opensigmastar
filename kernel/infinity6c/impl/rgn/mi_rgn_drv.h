#ifndef _IMPL_RGN_MI_RGN_DRV_H_
#define _IMPL_RGN_MI_RGN_DRV_H_

#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "mi_common_datatype.h"

MI_S32 MI_RGN_DRV_Init(void);

MI_S32 MI_RGN_DRV_Deinit(void);

MI_S32 MI_RGN_DRV_SetEnv(void);

MI_S32 MI_RGN_DRV_InitBufWork(void);

MI_S32 MI_RGN_DRV_DeinitBufWork(void);

MI_S32 MI_RGN_DRV_GetInstance(mi_rgn_WindowManger_t *pstWm, mi_rgn_BufferManager_t *pstBm, mi_rgn_CanvasManager_t *pstCm);

#endif
