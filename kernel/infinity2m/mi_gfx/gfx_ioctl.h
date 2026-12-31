#ifndef _GFX_IOCTL_H_
#define _GFX_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_gfx_datatype.h"

typedef enum
{
    E_MI_GFX_CMD_OPEN_DEVICE,
    E_MI_GFX_CMD_CLOSE_DEVICE,
    E_MI_GFX_CMD_PENDING_DONE,
    E_MI_GFX_CMD_WAIT_ALL_DONE,
    E_MI_GFX_CMD_QUICK_FILL,
    E_MI_GFX_CMD_GET_ALPHA_THRESHOLD_VALUE,
    E_MI_GFX_CMD_SET_ALPHA_THRESHOLD_VALUE,
    E_MI_GFX_CMD_BITBLIT,
    E_MI_GFX_CMD_MAX,
} MI_GFX_Cmd_e;

struct MI_GFX_WaitAllDone_s
{
    MI_BOOL bWaitAllDone;
    MI_U16 u16TargetFence;
};

typedef struct MI_GFX_WaitAllDone_s MI_GFX_WaitAllDone_t;

struct MI_GFX_QuickFill_s
{
    MI_GFX_Surface_t stDst;
    MI_GFX_Rect_t stDstRect;
    MI_U32 u32ColorVal;
    MI_U16 u16Fence;
};

typedef struct MI_GFX_QuickFill_s MI_GFX_QuickFill_t;

struct MI_GFX_BitBlit_s
{
    MI_GFX_Surface_t stSrc;
    MI_GFX_Rect_t stSrcRect;
    MI_GFX_Surface_t stDst;
    MI_GFX_Rect_t stDstRect;
    MI_GFX_Opt_t stOpt;
    MI_U16 u16Fence;
};

typedef struct MI_GFX_BitBlit_s MI_GFX_BitBlit_t;

#define MI_GFX_IOCTL_MAGIC 'i'
#define MI_GFX_OPEN_DEVICE _IO(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_OPEN_DEVICE)
#define MI_GFX_CLOSE_DEVICE _IO(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_CLOSE_DEVICE)
#define MI_GFX_PENDING_DONE _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_PENDING_DONE, MI_U16)
#define MI_GFX_WAIT_ALL_DONE _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_WAIT_ALL_DONE, MI_GFX_WaitAllDone_t)
#define MI_GFX_QUICK_FILL _IOWR(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_QUICK_FILL, MI_GFX_QuickFill_t)
#define MI_GFX_GET_ALPHA_THRESHOLD_VALUE _IOR(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_GET_ALPHA_THRESHOLD_VALUE, MI_U8)
#define MI_GFX_SET_ALPHA_THRESHOLD_VALUE _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_SET_ALPHA_THRESHOLD_VALUE, MI_U8)
#define MI_GFX_BITBLIT _IOWR(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_BITBLIT, MI_GFX_BitBlit_t)

#endif
