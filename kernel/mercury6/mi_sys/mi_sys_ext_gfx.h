#ifndef _MI_SYS_EXT_GFX_H_
#define _MI_SYS_EXT_GFX_H_

#include "mi_common_datatype.h"
#include "mi_gfx_datatype.h"

struct mi_sys_ModuleDevGfxOps_s
{
    MI_S32 (*MI_GFX_OpenFunc)(MI_GFX_DEV);
    MI_S32 (*MI_GFX_CloseFunc)(MI_GFX_DEV);
    MI_S32 (*MI_GFX_WaitAllDoneFunc)(MI_GFX_DEV, MI_BOOL, MI_U16);
    MI_S32 (*MI_GFX_QuickFillFunc)(MI_GFX_DEV, MI_GFX_Surface_t *, MI_GFX_Rect_t *, MI_U32, MI_U16 *);
    MI_S32 (*MI_GFX_GetAlphaThresholdValueFunc)(MI_GFX_DEV, MI_U8 *);
    MI_S32 (*MI_GFX_SetAlphaThresholdValueFunc)(MI_GFX_DEV, MI_U8);
    MI_S32 (*MI_GFX_BitBlitFunc)(MI_GFX_DEV, MI_GFX_Surface_t *, MI_GFX_Rect_t *, MI_GFX_Surface_t *, MI_GFX_Rect_t *, MI_GFX_Opt_t *, MI_U16 *);
    MI_S32 (*mi_gfx_PendingDoneFunc)(MI_GFX_DEV, MI_U16);
};

typedef struct mi_sys_ModuleDevGfxOps_s mi_sys_ModuleDevGfxOps_t;

#endif
