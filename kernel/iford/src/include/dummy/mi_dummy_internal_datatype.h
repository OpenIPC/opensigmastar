#ifndef _INTERFACE_INCLUDE_DUMMY_MI_DUMMY_INTERNAL_DATATYPE_H_
#define _INTERFACE_INCLUDE_DUMMY_MI_DUMMY_INTERNAL_DATATYPE_H_

#include "mi_sys_datatype.h"

typedef enum
{
    E_MI_DUMMY_PIPEMODE_CMDQ = 1,
    E_MI_DUMMY_PIPEMODE_HWTIMER = 2,
    E_MI_DUMMY_PIPEMODE_CMDQTIMEOUT = 3,
    E_MI_DUMMY_PIPEMODE_MAX = 4,
} mi_dummy_PipeMode_e;

typedef struct mi_dummy_ChnParams_s
{
    MI_SYS_BufDataType_e eBufType;
    mi_dummy_PipeMode_e ePipeMode;
} mi_dummy_ChnParams_t;

#endif
