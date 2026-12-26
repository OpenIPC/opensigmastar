#ifndef _IMPL_RGN_HAL_COMMON_HAL_RGN_IF_H_
#define _IMPL_RGN_HAL_COMMON_HAL_RGN_IF_H_

#include "../../common/hal_common/mhal_common.h"
#include "mhal_rgn_datatype.h"
#include "mhal_rgn_internal_datatype.h"

MS_S32 HAL_RGN_IF_GetChipCapOps(MHAL_RGN_ChipCapOps_t *pstChipCapOps);

MHAL_RGN_Dev_t *HAL_RGN_IF_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr);

void HAL_RGN_IF_Destory(const MHAL_RGN_Dev_t *pstRgnDev);

MS_S32 HAL_RGN_IF_Active(const MHAL_RGN_Dev_t *pstRgnDev);

MS_S32 HAL_RGN_IF_Deactive(const MHAL_RGN_Dev_t *pstRgnDev);

MS_S32 HAL_RGN_IF_Reset(const MHAL_RGN_Dev_t *pstRgnDev);

#endif
