#ifndef _MI_DUMMY_INTERNAL_DATATYPE_H_
#define _MI_DUMMY_INTERNAL_DATATYPE_H_

typedef struct mi_dummy_ChnParams_s mi_dummy_ChnParams_t;

#include "mi_sys_datatype.h"

typedef enum
{
    E_MI_DUMMY_PIPEMODE_CMDQ = 1,
    E_MI_DUMMY_PIPEMODE_HWTIMER = 2,
    E_MI_DUMMY_PIPEMODE_CMDQTIMEOUT = 3,
    E_MI_DUMMY_PIPEMODE_MONITOR = 4,
    E_MI_DUMMY_PIPEMODE_MAX = 5,
} mi_dummy_PipeMode_e;

struct mi_dummy_ChnParams_s
{
    MI_SYS_BufDataType_e eBufType;
    mi_dummy_PipeMode_e ePipeMode;
};

typedef struct mi_dummy_ChnParams_s mi_dummy_ChnParams_t;

typedef struct
{
    MI_U32 u32Num;
    MI_U32 u32Den;
} mi_dummy_FrameRate_t;

#endif
