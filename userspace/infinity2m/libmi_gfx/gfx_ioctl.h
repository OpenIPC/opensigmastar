#ifndef _GFX_IOCTL_H_
#define _GFX_IOCTL_H_

#include <sys/ioctl.h>

#include "mi_common_datatype.h"
#include "mi_gfx_datatype.h"

typedef struct MI_GFX_WaitAllDone_s
{
    MI_BOOL bWaitAllDone;
    MI_U16 u16TargetFence;
} MI_GFX_WaitAllDone_t;

typedef struct MI_GFX_QuickFill_s
{
    MI_GFX_Surface_t stDst;
    MI_GFX_Rect_t stDstRect;
    MI_U32 u32ColorVal;
    MI_U16 u16Fence;
} MI_GFX_QuickFill_t;

typedef struct MI_GFX_BitBlit_s
{
    MI_GFX_Surface_t stSrc;
    MI_GFX_Rect_t stSrcRect;
    MI_GFX_Surface_t stDst;
    MI_GFX_Rect_t stDstRect;
    MI_GFX_Opt_t stOpt;
    MI_U16 u16Fence;
} MI_GFX_BitBlit_t;

#define MI_GFX_OPEN                      _IO('i', 0)
#define MI_GFX_CLOSE                     _IO('i', 1)
#define MI_GFX_PENDING_DONE              _IOW('i', 2, MI_U16)
#define MI_GFX_WAIT_ALL_DONE             _IOW('i', 3, MI_GFX_WaitAllDone_t)
#define MI_GFX_QUICK_FILL                _IOWR('i', 4, MI_GFX_QuickFill_t)
#define MI_GFX_GET_ALPHA_THRESHOLD_VALUE _IOR('i', 5, MI_U8)
#define MI_GFX_SET_ALPHA_THRESHOLD_VALUE _IOW('i', 6, MI_U8)
#define MI_GFX_BIT_BLIT                  _IOWR('i', 7, MI_GFX_BitBlit_t)

#endif
