#ifndef _HAL_RGN_GOP_SC_H_
#define _HAL_RGN_GOP_SC_H_

typedef struct HAL_RGN_GOP_Dev_s HAL_RGN_GOP_Dev_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"

MS_S32 HAL_RGN_GOP_ScSetPatternGen(MS_U32 u32Id, MHAL_RGN_PatternGenConfig_t *pstPatgenCfg);

MS_S32 HAL_RGN_GOP_ScSetIrq(MS_U32 u32Id, MHAL_RGN_GopIrqConfig_t *pstIrqCfg);

MS_S32 HAL_RGN_GOP_ScClearIrq(MS_U32 u32Id, MHAL_RGN_GopIrqType_e eIrqType);

MS_S32 HAL_RGN_GOP_ScCreate(HAL_RGN_GOP_Dev_t *pstGopDev, const MHAL_RGN_DevAttr_t *pstRgnDevAttr);

void HAL_RGN_GOP_ScDestory(HAL_RGN_GOP_Dev_t *pstGopDev);

#endif
