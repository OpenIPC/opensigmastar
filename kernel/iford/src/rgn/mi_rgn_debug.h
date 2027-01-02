#ifndef _IMPL_RGN_MI_RGN_DEBUG_H_
#define _IMPL_RGN_MI_RGN_DEBUG_H_

#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

struct MI_RGN_DEBUG_WinInfo_s
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 u32TypeMask;
    MI_BOOL bSetCnt;
    MI_U32 u32SliceCnt;
};

typedef struct MI_RGN_DEBUG_WinInfo_s MI_RGN_DEBUG_WinInfo_t;

#endif
