#ifndef _IMPL_IVE_MI_IVE_MODPARAM_H_
#define _IMPL_IVE_MI_IVE_MODPARAM_H_

#include "mi_common_datatype.h"

struct MI_IVE_ModParam_s
{
    MI_U32 u32IveClk;
};

typedef struct MI_IVE_ModParam_s MI_IVE_ModParam_t;

void MI_IVE_MODPARAM_Init(void);

void *MI_IVE_MODPARAM_GetHandle(void);

#endif
