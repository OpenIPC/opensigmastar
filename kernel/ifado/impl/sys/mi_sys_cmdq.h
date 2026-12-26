#ifndef _MI_SYS_CMDQ_H_
#define _MI_SYS_CMDQ_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_cmdq.h"
#include "mi_common_datatype.h"

struct MI_SYS_Cmdq_Info_s
{
    MI_U32 u32MagicNumber;
    MI_S32 s32CmdqId;
    void *pstInterfaceData;
    MI_U16 u16LastKickOffFence;
    MI_U16 u16CmdqResetCount;
    MI_BOOL bDelayReset;
    MI_BOOL bOnRuning;
    MI_BOOL bPollNextFence;
    CamOsAtomic_t refCnt;
    MI_U32 au32Reserved[4];
    MI_U32 u32TotalKickoffCnt;
    MI_U32 u32TotalIdleBeforeKickoffCnt;
    MI_S64 s64StartResetTimeInNS;
};

typedef struct MI_SYS_Cmdq_Info_s MI_SYS_Cmdq_Info_t;

struct MI_SYS_CmdqBufferInfo_s
{
    MI_PHY phy_addr;
    MI_U32 length;
    MI_S32 s32CmdqId;
    MI_S32 s32Pid;
    MI_U8 u8DevId;
    char prefix_name[16];
    MI_BOOL bUsed;
    struct MI_SYS_CmdqBufferInfo_s *pPrev;
    struct MI_SYS_CmdqBufferInfo_s *pNext;
};

typedef struct MI_SYS_CmdqBufferInfo_s MI_SYS_CmdqBufferInfo_t;

static inline MI_BOOL _MI_SYS_Cmdq_IsFenceGe(MI_U16 u16FirstFence, MI_U16 u16SecondFence)
{
    int delta = u16FirstFence - u16SecondFence;

    if (u16FirstFence < u16SecondFence)
    {
        delta += 0x10000;
    }

    return (MI_U32)delta > 0x7FFF ? FALSE : TRUE;
}

static inline MI_U16 _MI_SYS_Cmdq_GetNextSwFence(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    return pstCMDQ->u16LastKickOffFence + 1;
}

static inline MI_U32 _MI_SYS_Cmdq_GetCmdqSWDummyRegAddr(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ = pstCMDQ->pstInterfaceData;

    return pstOriginalCMDQ->MHAL_CMDQ_CmdqGetSWDummyRegAddr(pstOriginalCMDQ);
}

static inline struct MHAL_CMDQ_CmdqInterface_s *_MI_SYS_Cmdq_GetPhaseMhalcmdq(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    if (!pstCMDQ)
        return NULL;
    return pstCMDQ->pstInterfaceData;
}

MI_SYS_Cmdq_Info_t *MI_SYS_Cmdq_GetCMDQ(MI_SYS_DevPass_t *pstDevPass);

MI_SYS_Cmdq_Info_t *MI_SYS_Cmdq_DupCMDQ(MI_SYS_Cmdq_Info_t *pstSrcCMDQ);

void MI_SYS_Cmdq_PutCMDQ(MI_SYS_Cmdq_Info_t *pstCMDQ);

void MI_SYS_Cmdq_KickOffCMDQ(MI_SYS_Cmdq_Info_t *pstCMDQ);

void MI_SYS_Cmdq_InitMmapInfo(void);

void MI_SYS_Cmdq_ExitMmapInfo(void);

MI_BOOL MI_SYS_Cmdq_IsSWFenceDone(MI_SYS_Cmdq_Info_t *pstCMDQ, MI_U16 u16SWFence);

MI_S32 MI_SYS_Cmdq_CalculatePts(MI_SYS_Cmdq_Info_t *pstCMDQ, MI_U16 u16SWFence, MI_U64 *pu64Pts, MI_BOOL bFinalRenderRoot);

MI_S32 MI_SYS_Cmdq_Reset(MI_SYS_Cmdq_Info_t *pstCMDQ);

void MI_SYS_Cmdq_ResetIsrNotify(MI_U32 u32CmdqId, void *pData);

MI_S32 MI_SYS_Cmdq_Suspend(void);

MI_S32 MI_SYS_Cmdq_Resume(void);

void MI_SYS_Cmdq_GetBufMap(MI_U32 *u32Size, MI_PHY *phyAddr);

#endif
