#ifndef _FB_IOCTL_H_
#define _FB_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_fb_datatype.h"

#define MI_ERR_FB_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_FB, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

typedef struct
{
    MI_U8 u8FbId;
    MI_U32 u32Size;
    void *pVirAddr;
} MI_FB_IoctlMmap_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_VarScreenInfo_t stVarScreenInfo;
} MI_FB_IoctlPanDisplay_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_VarScreenInfo_t stVarScreenInfo;
} MI_FB_IoctlVarScreenInfo_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_FixScreenInfo_t stFixScreenInfo;
} MI_FB_IoctlFixScreenInfo_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_U32 u32Size;
    void *pVirAddr;
} MI_FB_IoctlMunmap_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_Rectangle_t stWinRect;
} MI_FB_IoctlWinRect_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_DisplayLayerAttr_t stDisplayLayerAttr;
} MI_FB_IoctlDisplayLayerAttr_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_CursorAttr_t stCursorAttr;
} MI_FB_IoctlCursorAttr_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_GlobalAlpha_t stAlpha;
} MI_FB_IoctlAlpha_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_ColorKey_t stClrKey;
} MI_FB_IoctlClrKey_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_Cmap_t stCmap;
} MI_FB_IoctlCmap_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_BOOL bShown;
} MI_FB_IoctlShow_t;

#endif
