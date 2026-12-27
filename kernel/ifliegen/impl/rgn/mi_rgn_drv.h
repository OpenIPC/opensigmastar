#ifndef _MI_RGN_DRV_H_
#define _MI_RGN_DRV_H_

typedef struct mi_rgn_WindowManger_s mi_rgn_WindowManger_t;

#include "mi_common_datatype.h"

MI_S32 MI_RGN_DRV_Init(void);

MI_S32 MI_RGN_DRV_Deinit(void);

MI_S32 MI_RGN_DRV_SetEnv(void);

void MI_RGN_DRV_Rmmod(void);

MI_S32 MI_RGN_DRV_InitBufWork(void);

MI_S32 MI_RGN_DRV_DeinitBufWork(void);

MI_S32 MI_RGN_DRV_GetInstance(mi_rgn_WindowManger_t *pstWm);

#endif
