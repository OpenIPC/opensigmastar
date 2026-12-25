#ifndef _IMPL_RGN_HAL_COMMON_IFADO_HAL_RGN_CMDQ_H_
#define _IMPL_RGN_HAL_COMMON_IFADO_HAL_RGN_CMDQ_H_

#include "../../../common/hal_common/mhal_common.h"
#include "../mhal_rgn_datatype.h"
#include "../mhal_rgn_internal_datatype.h"

MHAL_RGN_Cmdq_t *HAL_RGN_CMDQ_Create(MHAL_RGN_TargetType_e eTargetType);

void HAL_RGN_CMDQ_Destory(MHAL_RGN_Cmdq_t *pstRgnCmdq);

void HAL_RGN_CMDQ_Enable(MHAL_RGN_Cmdq_t *pstRgnCmdq);

void HAL_RGN_CMDQ_Disable(MHAL_RGN_Cmdq_t *pstRgnCmdq);

#endif
