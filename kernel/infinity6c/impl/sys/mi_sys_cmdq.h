#ifndef _IMPL_SYS_MI_SYS_CMDQ_H_
#define _IMPL_SYS_MI_SYS_CMDQ_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct MI_SYS_Cmdq_Info_s
{
    MI_U32 u32MagicNumber;
    MI_S32 s32CmdqId;
    void *pstInterfaceData;
    MI_U16 u16LastKickOffFence;
    MI_U16 u16CmdqResetCount;
    MI_U16 u32RetryCheckCnt;
    MI_BOOL bDelayReset;
    MI_BOOL bOnRuning;
    CamOsAtomic_t refCnt;
    MI_U32 u32TotalKickoffCnt;
    MI_U32 u32TotalIdleBeforeKickoffCnt;
};

typedef struct MI_SYS_Cmdq_Info_s MI_SYS_Cmdq_Info_t;

MI_SYS_Cmdq_Info_t *MI_SYS_Cmdq_GetCMDQ(MI_SYS_DevPass_t *pstDevPass);

MI_SYS_Cmdq_Info_t *MI_SYS_Cmdq_DupCMDQ(MI_SYS_Cmdq_Info_t *pstSrcCMDQ);

void MI_SYS_Cmdq_PutCMDQ(MI_SYS_Cmdq_Info_t *pstCMDQ);

void MI_SYS_Cmdq_KickOffCMDQ(MI_SYS_Cmdq_Info_t *pstCMDQ);

void MI_SYS_Cmdq_InitMmapInfo(void);

void MI_SYS_Cmdq_ExitMmapInfo(void);

MI_BOOL MI_SYS_Cmdq_IsSWFenceDone(MI_SYS_Cmdq_Info_t *pstCMDQ, MI_U16 u16SWFence);

MI_S32 MI_SYS_Cmdq_Reset(MI_SYS_Cmdq_Info_t *pstCMDQ);

static inline MHAL_CMDQ_CmdqInterface_t *_MI_SYS_Cmdq_GetPhaseMhalcmdq(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    if (!pstCMDQ)
        return NULL;
    return pstCMDQ->pstInterfaceData;
}

static inline MI_U16 _MI_SYS_Cmdq_GetNextSwFence(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    return pstCMDQ->u16LastKickOffFence + 1;
}

static inline MI_BOOL _MI_SYS_Cmdq_IsFenceGe(MI_U16 u16FirstFence, MI_U16 u16SecondFence)
{
    if (u16FirstFence >= u16SecondFence)
        return (MI_U32)(u16FirstFence - u16SecondFence) <= 0x7FFF;
    return (MI_U32)(u16FirstFence + 0x10000 - u16SecondFence) <= 0x7FFF;
}

static inline MI_U32 _MI_SYS_Cmdq_GetCmdqSWDummyRegAddr(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ = pstCMDQ->pstInterfaceData;

    return pstOriginalCMDQ->MHAL_CMDQ_CmdqGetSWDummyRegAddr(pstOriginalCMDQ);
}

#endif
