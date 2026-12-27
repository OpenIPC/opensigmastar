#ifndef _HAL_RGN_GOP_JPE_H_
#define _HAL_RGN_GOP_JPE_H_

typedef struct HAL_RGN_GOP_Dev_s HAL_RGN_GOP_Dev_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"

MS_S32 HAL_RGN_GOP_JpeSetPatternGen(MS_U32 u32Id, MHAL_RGN_PatternGenConfig_t *pstPatgenCfg);

MS_S32 HAL_RGN_GOP_JpeCreate(HAL_RGN_GOP_Dev_t *pstGopDev, const MHAL_RGN_DevAttr_t *pstRgnDevAttr);

void HAL_RGN_GOP_JpeDestory(HAL_RGN_GOP_Dev_t *pstGopDev);

#endif
