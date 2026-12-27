#ifndef _DRV_JPE_CLK_H_
#define _DRV_JPE_CLK_H_

typedef struct DRV_JPE_DEV_JpeDev_s DRV_JPE_DEV_JpeDev_t;

#include "mhve_def.h"

int DRV_JPE_CLK_SetRate(DRV_JPE_DEV_JpeDev_t *pstJpeDev, uint32 u32Rate);

int DRV_JPE_CLK_Enable(DRV_JPE_DEV_JpeDev_t *pstJpeDev, int s32On);

int DRV_JPE_CLK_Init(DRV_JPE_DEV_JpeDev_t *pstJpeDev, uint32 u32DevId);

int DRV_JPE_CLK_Deinit(DRV_JPE_DEV_JpeDev_t *pstJpeDev);

#endif
