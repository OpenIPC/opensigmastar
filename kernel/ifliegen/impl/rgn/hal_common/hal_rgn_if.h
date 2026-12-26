#ifndef _HAL_RGN_IF_H_
#define _HAL_RGN_IF_H_

typedef struct MHAL_RGN_ChipCapOps_s MHAL_RGN_ChipCapOps_t;
typedef struct MHAL_RGN_Dev_s MHAL_RGN_Dev_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"

MS_S32 HAL_RGN_IF_GetChipCapOps(MHAL_RGN_ChipCapOps_t *pstChipCapOps);

MHAL_RGN_Dev_t *HAL_RGN_IF_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr);

void HAL_RGN_IF_Destory(const MHAL_RGN_Dev_t *pstRgnDev);

MS_S32 HAL_RGN_IF_Active(const MHAL_RGN_Dev_t *pstRgnDev);

MS_S32 HAL_RGN_IF_Deactive(const MHAL_RGN_Dev_t *pstRgnDev);

MS_S32 HAL_RGN_IF_Reset(const MHAL_RGN_Dev_t *pstRgnDev);

#endif
