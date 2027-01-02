#ifndef _IMPL_DUMMY_MI_DUMMY_IMPL_DATATYPE_H_
#define _IMPL_DUMMY_MI_DUMMY_IMPL_DATATYPE_H_

#include "mi_common_datatype.h"

typedef struct MI_DUMMY_IMPL_InitParam_s
{
    MI_BOOL bNeedCmdq;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
} MI_DUMMY_IMPL_InitParam_t;

#endif
