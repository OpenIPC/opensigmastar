#ifndef _MI_DUMMY_INTERNAL_DATATYPE_H_
#define _MI_DUMMY_INTERNAL_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

#define MI_ERR_DUMMY_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_DUMMY, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

typedef enum
{
    E_MI_DUMMY_PIPEMODE_CMDQ = 1,
    E_MI_DUMMY_PIPEMODE_HWTIMER,
    E_MI_DUMMY_PIPEMODE_MAX,
} mi_dummy_PipeMode_e;

typedef struct mi_dummy_ChnParams_s
{
    MI_SYS_BufDataType_e eBufType;
    mi_dummy_PipeMode_e ePipeMode;
} mi_dummy_ChnParams_t;

#endif
