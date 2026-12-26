#ifndef _IMPL_RGN_HAL_COMMON_IFADO_HAL_RGN_MFF_H_
#define _IMPL_RGN_HAL_COMMON_IFADO_HAL_RGN_MFF_H_

#include "../../../common/hal_common/mhal_common.h"
#include "../mhal_rgn_datatype.h"
#include "../mhal_rgn_internal_datatype.h"

MS_S32 HAL_RGN_MFF_GetCap(MHAL_RGN_ChipCapOps_t *pstChipCapOps);

MHAL_RGN_Dev_t *HAL_RGN_MFF_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr);

void HAL_RGN_MFF_Destory(const MHAL_RGN_Dev_t *pstRgnDev);

#endif
