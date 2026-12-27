#ifndef _MI_IVE_MODPARAM_H_
#define _MI_IVE_MODPARAM_H_

typedef struct MI_IVE_MODPARAM_ModParam_s MI_IVE_MODPARAM_ModParam_t;

#include "mi_common_datatype.h"

struct MI_IVE_MODPARAM_ModParam_s
{
    MI_U32 u32IveClk;
};

typedef struct MI_IVE_MODPARAM_ModParam_s MI_IVE_MODPARAM_ModParam_t;

void MI_IVE_MODPARAM_Init(void);

void *MI_IVE_MODPARAM_GetHandle(void);

#endif
