#ifndef _HAL_RGN_CMDQ_H_
#define _HAL_RGN_CMDQ_H_

typedef struct MHAL_RGN_Cmdq_s MHAL_RGN_Cmdq_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"
#include "mhal_rgn_internal_datatype.h"

MHAL_RGN_Cmdq_t *HAL_RGN_CMDQ_Create(MHAL_RGN_TargetType_e eTargetType);

void HAL_RGN_CMDQ_Destory(MHAL_RGN_Cmdq_t *pstRgnCmdq);

void HAL_RGN_CMDQ_Enable(MHAL_RGN_Cmdq_t *pstRgnCmdq);

void HAL_RGN_CMDQ_Disable(MHAL_RGN_Cmdq_t *pstRgnCmdq);

static void HAL_RGN_CMDQ_W2BMSK(MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask, const MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    pstRgnCmdq->pstOps->fpWrite2ByteMsk(pstRgnCmdq, u32Reg, u16Val, u16Mask);
}

static void HAL_RGN_CMDQ_W4BMSK(MS_U32 u32Reg, MS_U32 u32Val, MS_U32 u32Mask, const MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    pstRgnCmdq->pstOps->fpWrite4ByteMsk(pstRgnCmdq, u32Reg, u32Val, u32Mask);
}

static MS_S32 HAL_RGN_CMDQ_RegUpdate(const MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    return pstRgnCmdq->pstOps->fpRegUpdate(pstRgnCmdq);
}

#endif
