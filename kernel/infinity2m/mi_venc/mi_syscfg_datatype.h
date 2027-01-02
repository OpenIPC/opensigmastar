#ifndef _MI_SYSCFG_DATATYPE_H_
#define _MI_SYSCFG_DATATYPE_H_

#include "mi_common_datatype.h"

struct MI_SYSCFG_MmapInfo_s
{
    MI_U8 u8Gid;
    MI_U8 u8Layer;
    MI_U8 u8MiuNo;
    MI_U8 u8CMAHid;
    MI_U32 u32Addr;
    MI_U32 u32Size;
    MI_U32 u32Align;
    MI_U32 u32MemoryType;
};

typedef struct MI_SYSCFG_MmapInfo_s MI_SYSCFG_MmapInfo_t;

#endif
