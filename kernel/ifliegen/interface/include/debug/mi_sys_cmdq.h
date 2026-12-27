#ifndef _MI_SYS_CMDQ_H_
#define _MI_SYS_CMDQ_H_

typedef struct MI_SYS_CMDQ_BufferInfo_s MI_SYS_CMDQ_BufferInfo_t;
typedef struct MI_SYS_CMDQ_Info_s MI_SYS_CMDQ_Info_t;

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

struct MI_SYS_CMDQ_BufferInfo_s
{
    MI_PHY phyAddr;
    MI_U32 length;
    MI_S32 s32CmdqId;
    MI_U8 u8DevId;
    char au8PrefixName[16];
    MI_BOOL bUsed;
    struct MI_SYS_CMDQ_BufferInfo_s *pPrev;
    struct MI_SYS_CMDQ_BufferInfo_s *pNext;
};

typedef struct MI_SYS_CMDQ_BufferInfo_s MI_SYS_CMDQ_BufferInfo_t;

#endif
