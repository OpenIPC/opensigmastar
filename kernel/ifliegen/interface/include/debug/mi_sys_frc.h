#ifndef _MI_SYS_FRC_H_
#define _MI_SYS_FRC_H_

typedef struct MI_SYS_FRC_Debug_s MI_SYS_FRC_Debug_t;
typedef struct MI_SYS_FRC_RateClac_s MI_SYS_FRC_RateClac_t;
typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;

#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_FRC_RateClac_s
{
    mi_sys_FrameRate_t stFR;
    MI_U32 u32CurFrmCnt;
    MI_U64 u64LastJiffies;
    MI_U64 u64TimeStamp;
    MI_U64 u64LastTimeStamp;
    MI_U32 u32SurplusTimeDiffMs;
    MI_U64 u64RefreshJitter;
};

typedef struct MI_SYS_FRC_RateClac_s MI_SYS_FRC_RateClac_t;

struct MI_SYS_FRC_Debug_s
{
    MI_ModuleId_e eModId;
    MI_U8 u8DevId;
    MI_U8 u8PassId;
    MI_U16 u16ChnId;
    MI_U8 u8PortId;
    MI_U32 u32BufType;
    MI_BOOL bEnableDebugFRC;
};

typedef struct MI_SYS_FRC_Debug_s MI_SYS_FRC_Debug_t;

typedef enum
{
    E_MI_SYS_FRC_APPLY = 0,
    E_MI_SYS_FRC_OBTAIN = 1,
    E_MI_SYS_FRC_MAX = 2,
} MI_SYS_FRC_Type_e;

#endif
