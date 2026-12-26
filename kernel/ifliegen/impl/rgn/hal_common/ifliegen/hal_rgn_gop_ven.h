#ifndef _HAL_RGN_GOP_VEN_H_
#define _HAL_RGN_GOP_VEN_H_

typedef struct HAL_RGN_GOP_Dev_s HAL_RGN_GOP_Dev_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"

MS_S32 HAL_RGN_GOP_VenCreate(HAL_RGN_GOP_Dev_t *pstGopDev, const MHAL_RGN_DevAttr_t *pstRgnDevAttr);

void HAL_RGN_GOP_VenDestory(HAL_RGN_GOP_Dev_t *pstGopDev);

#endif
