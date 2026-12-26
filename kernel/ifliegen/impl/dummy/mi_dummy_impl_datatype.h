#ifndef _MI_DUMMY_IMPL_DATATYPE_H_
#define _MI_DUMMY_IMPL_DATATYPE_H_

typedef struct MI_DUMMY_IMPL_InitParam_s MI_DUMMY_IMPL_InitParam_t;

#include "mi_common_datatype.h"

struct MI_DUMMY_IMPL_InitParam_s
{
    MI_BOOL bNeedCmdq;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
};

typedef struct MI_DUMMY_IMPL_InitParam_s MI_DUMMY_IMPL_InitParam_t;

#endif
