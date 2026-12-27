#ifndef _MI_SYS_CMDQ_H_
#define _MI_SYS_CMDQ_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_SYS_CMDQ_Info_s MI_SYS_CMDQ_Info_t;
typedef struct MI_SYS_IMPL_DevPass_s MI_SYS_IMPL_DevPass_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct MI_SYS_CMDQ_Info_s
{
    MI_U32 u32MagicNumber;
    MI_S32 s32CmdqId;
    void *pstInterfaceData;
    MI_U16 u16LastKickOffFence;
    MI_U16 u16CmdqResetCount;
    MI_BOOL bDelayReset;
    MI_BOOL bEnableCmdqPts;
    MI_BOOL bOnRuning;
    MI_BOOL bTimeoutByCmd;
    CamOsAtomic_t refCnt;
    MI_U64 u64LastPts;
    MI_U64 u64LastLastPts;
    MI_U32 u32TotalKickoffCnt;
    MI_U32 u32TotalIdleBeforeKickoffCnt;
    MI_S64 s64StartResetTimeInNS;
};

typedef struct MI_SYS_CMDQ_Info_s MI_SYS_CMDQ_Info_t;

MI_SYS_CMDQ_Info_t *MI_SYS_CMDQ_GetCMDQ(MI_SYS_IMPL_DevPass_t *pstDevPass);

MI_SYS_CMDQ_Info_t *MI_SYS_CMDQ_DupCMDQ(MI_SYS_CMDQ_Info_t *pstSrcCMDQ);

void MI_SYS_CMDQ_PutCMDQ(MI_SYS_CMDQ_Info_t *pstCMDQ);

void MI_SYS_CMDQ_KickOffCMDQ(MI_SYS_CMDQ_Info_t *pstCMDQ, MI_BOOL bUpdatePtsFifo);

void MI_SYS_CMDQ_InitMmapInfo(void);

void MI_SYS_CMDQ_ExitMmapInfo(void);

MI_BOOL MI_SYS_CMDQ_IsSWFenceDone(MI_SYS_CMDQ_Info_t *pstCMDQ, MI_U16 u16SWFence);

MI_S32 MI_SYS_CMDQ_Reset(MI_SYS_CMDQ_Info_t *pstCMDQ);

MI_S32 MI_SYS_CMDQ_Suspend(void);

MI_S32 MI_SYS_CMDQ_Resume(void);

MI_S32 MI_SYS_CMDQ_CalculatePts(MI_SYS_CMDQ_Info_t *pstCMDQ, MI_U16 u16Fence, MI_U64 *u64TruePts, MI_BOOL bRoot);

static MHAL_CMDQ_CmdqInterface_t *_MI_SYS_CMDQ_GetPhaseMhalcmdq(MI_SYS_CMDQ_Info_t *pstCMDQ);

static MI_U16 _MI_SYS_CMDQ_GetNextSwFence(MI_SYS_CMDQ_Info_t *pstCMDQ);

static MI_BOOL _MI_SYS_CMDQ_IsFenceGe(MI_U16 u16FirstFence, MI_U16 u16SecondFence);

static MI_U32 _MI_SYS_CMDQ_GetCmdqSWDummyRegAddr(MI_SYS_CMDQ_Info_t *pstCMDQ);

#endif
