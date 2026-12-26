#ifndef _HAL_DISP_IF_H_
#define _HAL_DISP_IF_H_


#include "mi_common_datatype.h"
#include "mi_disp_impl_datatype.h"

extern MI_DISP_IMPL_MhalDeviceConfig_t g_stInterCfg[];

MI_U8 HAL_DISP_IF_Init(void);

MI_U8 HAL_DISP_IF_DeInit(void);

MI_U8 HAL_DISP_IF_Query(void *pCtx, void *pCfg);

MI_U8 HAL_DISP_IF_ParseFunc(MI_U8 *ps8FuncType, MI_DISP_IMPL_MhalDeviceConfig_t *pstCfg, MI_U8 val);

#endif
