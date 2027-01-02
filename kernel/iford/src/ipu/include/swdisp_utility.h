#ifndef _INTERFACE_INCLUDE_IPU_SWDISP_UTILITY_H_
#define _INTERFACE_INCLUDE_IPU_SWDISP_UTILITY_H_

#include "swdisp_task_datatype.h"

typedef struct
{
    union
    {
        struct
        {
            SGS_U32 swDispCallbackType : 16;
            SGS_U32 u32RegisterOrderWithSameCallbackType : 16;
        };
        SGS_U32 u32TaskId;
    };
    SGS_U32 u32FuncParamOffsetInZone;
} ST_SwDispOfflineFuncParamInfoEntry_t;

#endif
