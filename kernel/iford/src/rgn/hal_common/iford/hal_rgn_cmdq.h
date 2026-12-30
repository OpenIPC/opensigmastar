#ifndef _IMPL_RGN_HAL_COMMON_IFORD_HAL_RGN_CMDQ_H_
#define _IMPL_RGN_HAL_COMMON_IFORD_HAL_RGN_CMDQ_H_

#include "mhal_common.h"
#include "../mhal_rgn_datatype.h"
#include "../mhal_rgn_internal_datatype.h"

#define HAL_RGN_CMDQ_SCL_SIZE 0xa0
#define HAL_RGN_CMDQ_CUR_SIZE 0x588
#define HAL_RGN_CMDQ_VENC_SIZE 0x6ce

MHAL_RGN_Cmdq_t *HAL_RGN_CMDQ_Create(MHAL_RGN_TargetType_e eTargetType);

void HAL_RGN_CMDQ_Destory(MHAL_RGN_Cmdq_t *pstRgnCmdq);

void HAL_RGN_CMDQ_Enable(MHAL_RGN_Cmdq_t *pstRgnCmdq);

void HAL_RGN_CMDQ_Disable(MHAL_RGN_Cmdq_t *pstRgnCmdq);

static inline void HAL_RGN_CMDQ_W2BMSK(MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask, const MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    pstRgnCmdq->pstOps->fpWrite2ByteMsk(pstRgnCmdq, u32Reg, u16Val, u16Mask);
}

static inline void HAL_RGN_CMDQ_RegUpdate(const MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    pstRgnCmdq->pstOps->fpRegUpdate(pstRgnCmdq);
}

static inline void HAL_RGN_CMDQ_PollyRegEq(MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask, const MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    pstRgnCmdq->pstOps->fpPollRegEq(pstRgnCmdq, u32Reg, u16Val, u16Mask);
}

#endif
