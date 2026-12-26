#ifndef _MI_RGN_DEBUG_H_
#define _MI_RGN_DEBUG_H_

typedef struct MI_RGN_ChnPort_s MI_RGN_ChnPort_t;
typedef struct MI_RGN_DEBUG_WinInfo_s MI_RGN_DEBUG_WinInfo_t;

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
