#ifndef _GFX_IOCTL_H_
#define _GFX_IOCTL_H_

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

typedef struct MI_GFX_IOCTL_DrawLine_s
{
    MI_GFX_Surface_t stDst;
    MI_GFX_Line_t stLine;
    MI_U16 u16Fence;
} MI_GFX_IOCTL_DrawLine_t;

typedef struct MI_GFX_BitBlit_s
{
    MI_GFX_Surface_t stSrc;
    MI_GFX_Rect_t stSrcRect;
    MI_GFX_Surface_t stDst;
    MI_GFX_Rect_t stDstRect;
    MI_GFX_Opt_t stOpt;
    MI_U16 u16Fence;
} MI_GFX_BitBlit_t;

typedef struct MI_GFX_IOCTL_Palette_s
{
    MI_GFX_Palette_t stPalette;
    MI_GFX_ColorFmt_e eColorFmt;
} MI_GFX_IOCTL_Palette_t;

#endif
