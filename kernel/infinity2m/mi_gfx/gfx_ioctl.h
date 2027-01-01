#ifndef _GFX_IOCTL_H_
#define _GFX_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_common_internal.h"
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
    E_MI_GFX_CMD_BITBLIT_2020,
    E_MI_GFX_CMD_SET_PALETTE,
    E_MI_GFX_CMD_GET_ARGB1555_ALPHA_VALUE,
    E_MI_GFX_CMD_SET_ARGB1555_ALPHA_VALUE,
    E_MI_GFX_CMD_GET_SCALING_COEFFICIENT,
    E_MI_GFX_CMD_SET_SCALING_COEFFICIENT,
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

struct MI_GFX_DrawLine_s
{
    MI_GFX_Surface_t stDst;
    MI_GFX_Line_t stLine;
    MI_U16 u16Fence;
};

typedef struct MI_GFX_DrawLine_s MI_GFX_DrawLine_t;

struct MI_GFX_SetPalette_s
{
    MI_GFX_Palette_t stPalette;
    MI_GFX_ColorFmt_e eColorFmt;
};

typedef struct MI_GFX_SetPalette_s MI_GFX_SetPalette_t;

/* the 2022 programs: one more member in the options */
struct MI_GFX_BitBlitMode_s
{
    MI_GFX_Surface_t stSrc;
    MI_GFX_Rect_t stSrcRect;
    MI_GFX_Surface_t stDst;
    MI_GFX_Rect_t stDstRect;
    struct
    {
        MI_GFX_Rect_t stClipRect;
        MI_GFX_ColorKeyInfo_t stSrcColorKeyInfo;
        MI_GFX_ColorKeyInfo_t stDstColorKeyInfo;
        MI_GFX_DfbBldOp_e eSrcDfbBldOp;
        MI_GFX_DfbBldOp_e eDstDfbBldOp;
        MI_GFX_Mirror_e eMirror;
        MI_GFX_Rotate_e eRotate;
        MI_Gfx_DfbBlendFlags_e eDFBBlendFlag;
        MI_U32 u32Nearest;
        MI_U32 u32GlobalSrcConstColor;
        MI_U32 u32GlobalDstConstColor;
    } stOpt;
    MI_U16 u16Fence;
};

typedef struct MI_GFX_BitBlitMode_s MI_GFX_BitBlitMode_t;

#define MI_GFX_IOCTL_MAGIC 'i'
#define MI_GFX_OPEN_DEVICE _IO(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_OPEN_DEVICE)
#define MI_GFX_CLOSE_DEVICE _IO(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_CLOSE_DEVICE)
#define MI_GFX_PENDING_DONE _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_PENDING_DONE, MI_U16)
#define MI_GFX_WAIT_ALL_DONE _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_WAIT_ALL_DONE, MI_GFX_WaitAllDone_t)
#define MI_GFX_QUICK_FILL _IOWR(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_QUICK_FILL, MI_GFX_QuickFill_t)
#define MI_GFX_GET_ALPHA_THRESHOLD_VALUE _IOR(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_GET_ALPHA_THRESHOLD_VALUE, MI_U8)
#define MI_GFX_SET_ALPHA_THRESHOLD_VALUE _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_SET_ALPHA_THRESHOLD_VALUE, MI_U8)
#define MI_GFX_BITBLIT _IOWR(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_BITBLIT, MI_GFX_BitBlit_t)
/* since the SDK of 2020-12 the numbers 5 to 8 mean something else; size and direction tell them apart */
#define MI_GFX_DRAW_LINE _IOWR(MI_GFX_IOCTL_MAGIC, 5, MI_GFX_DrawLine_t)
#define MI_GFX_GET_ALPHA_THRESHOLD_VALUE_2020 _IOR(MI_GFX_IOCTL_MAGIC, 6, MI_U8)
#define MI_GFX_SET_ALPHA_THRESHOLD_VALUE_2020 _IOW(MI_GFX_IOCTL_MAGIC, 7, MI_U8)
#define MI_GFX_BITBLIT_2020 _IOWR(MI_GFX_IOCTL_MAGIC, 8, MI_GFX_BitBlit_t)
#define MI_GFX_BITBLIT_2022 _IOWR(MI_GFX_IOCTL_MAGIC, 8, MI_GFX_BitBlitMode_t)
#define MI_GFX_SET_PALETTE _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_SET_PALETTE, MI_GFX_SetPalette_t)
#define MI_GFX_GET_ARGB1555_ALPHA_VALUE _IOR(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_GET_ARGB1555_ALPHA_VALUE, MI_U8)
#define MI_GFX_SET_ARGB1555_ALPHA_VALUE _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_SET_ARGB1555_ALPHA_VALUE, MI_U8)
#define MI_GFX_GET_SCALING_COEFFICIENT _IOR(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_GET_SCALING_COEFFICIENT, MI_U16)
#define MI_GFX_SET_SCALING_COEFFICIENT _IOW(MI_GFX_IOCTL_MAGIC, E_MI_GFX_CMD_SET_SCALING_COEFFICIENT, MI_U16)

/* mi_common hands over the command behind the members every module knows */
struct MI_GFX_Context_s
{
    MI_DEVICE_Context_t stEnv;
    unsigned int u32Cmd;
};

typedef struct MI_GFX_Context_s MI_GFX_Context_t;

#endif
