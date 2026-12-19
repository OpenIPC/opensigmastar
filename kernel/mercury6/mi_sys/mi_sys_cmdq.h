#ifndef _MI_SYS_CMDQ_H_
#define _MI_SYS_CMDQ_H_

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"

struct mi_sys_CmdQ_s
{
    MI_U32 u32MagicNumber;
    MI_S32 s32CmdqId;
    void *pstInterfaceData[3];
    MI_U16 u16LastKickOffFence;
    MI_BOOL bOnRuning;
    MI_U16 u16CmdqResetCount;
    MI_BOOL bDelayReset;
    CamOsAtomic_t refCnt;
    MI_U32 u32TotalKickoffCnt;
    MI_U32 u32TotalIdleBeforeKickoffCnt;
};

typedef struct mi_sys_CmdQ_s mi_sys_CmdQ_t;

struct MI_SYS_DevPass_s;

mi_sys_CmdQ_t *MI_SYS_IMPL_GetCMDQ(struct MI_SYS_DevPass_s *pstDevPass);

mi_sys_CmdQ_t *MI_SYS_IMPL_DupCMDQ(mi_sys_CmdQ_t *pstSrcCMDQ);

void MI_SYS_IMPL_PutCMDQ(mi_sys_CmdQ_t *pstCMDQ);

void MI_SYS_IMPL_UpdateFence(mi_sys_CmdQ_t *pstCMDQ, MI_U16 u16KickOffFence);

void MI_SYS_IMPL_KickOffCMDQ(mi_sys_CmdQ_t *pstCMDQ);

MI_BOOL MI_SYS_IMPL_CMDQ_IsSWFenceDone(mi_sys_CmdQ_t *pstCMDQ, MI_U16 u16SWFence);

MI_S32 MI_SYS_IMPL_CMDQ_Reset(mi_sys_CmdQ_t *pstCMDQ);

static inline MHAL_CMDQ_CmdqInterface_t *MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(mi_sys_CmdQ_t *pstCMDQ)
{
    if (!pstCMDQ || !pstCMDQ->pstInterfaceData[0])
        return NULL;
    return pstCMDQ->pstInterfaceData[2];
}

static inline MHAL_CMDQ_CmdqInterface_t *MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(mi_sys_CmdQ_t *pstCMDQ)
{
    if (!pstCMDQ || !pstCMDQ->pstInterfaceData[0])
        return NULL;
    return pstCMDQ->pstInterfaceData[1];
}

static inline MI_U16 MI_SYS_IMPL_CMDQ_GetNextSWFence(mi_sys_CmdQ_t *pstCMDQ)
{
    return ++pstCMDQ->u16LastKickOffFence;
}

static inline MI_BOOL MI_SYS_IMPL_CMDQ_IsFenceGE(MI_U16 u16FirstFence, MI_U16 u16SecondFence)
{
    if (u16FirstFence >= u16SecondFence)
        return (MI_U32)(u16FirstFence - u16SecondFence) <= 0x7FFF;
    return (MI_U32)(u16FirstFence + 0x10000 - u16SecondFence) <= 0x7FFF;
}

static inline MI_U32 MI_SYS_IMPL_CMDQ_GetCMDQAppEventDummyRegAddr(mi_sys_CmdQ_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ = pstCMDQ->pstInterfaceData[0];

    return pstOriginalCMDQ->MHAL_CMDQ_CmdqGetAppEventDummyRegAddr(pstOriginalCMDQ);
}

#endif
