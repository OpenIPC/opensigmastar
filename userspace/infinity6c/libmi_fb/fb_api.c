#define MI_MODULE_NAME "fb"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_fb_datatype.h"
#include "fb_ioctl.h"
#include "mi_syscall.h"

#define MI_FB_INIT                  _IOW('i', 0, MI_U32)
#define MI_FB_DEINIT                _IOW('i', 1, MI_U32)
#define MI_FB_OPEN                  _IOW('i', 2, MI_U8)
#define MI_FB_CLOSE                 _IOW('i', 3, MI_U8)
#define MI_FB_MMAP                  _IOWR('i', 4, MI_FB_IoctlMmap_t)
#define MI_FB_PAN_DISPLAY           _IOW('i', 5, MI_FB_IoctlPanDisplay_t)
#define MI_FB_GET_VAR_SCREENINFO    _IOWR('i', 6, MI_FB_IoctlVarScreenInfo_t)
#define MI_FB_SET_VAR_SCREENINFO    _IOW('i', 7, MI_FB_IoctlVarScreenInfo_t)
#define MI_FB_GET_FIX_SCREENINFO    _IOWR('i', 8, MI_FB_IoctlFixScreenInfo_t)
#define MI_FB_MUNMAP                _IOW('i', 9, MI_FB_IoctlMunmap_t)
#define MI_FB_GET_SCREEN_LOCATION   _IOWR('i', 10, MI_FB_IoctlWinRect_t)
#define MI_FB_SET_SCREEN_LOCATION   _IOW('i', 11, MI_FB_IoctlWinRect_t)
#define MI_FB_GET_DISPLAYLAYER_ATTR _IOWR('i', 12, MI_FB_IoctlDisplayLayerAttr_t)
#define MI_FB_SET_DISPLAYLAYER_ATTR _IOW('i', 13, MI_FB_IoctlDisplayLayerAttr_t)
#define MI_FB_GET_CURSOR_ATTR       _IOWR('i', 14, MI_FB_IoctlCursorAttr_t)
#define MI_FB_SET_CURSOR_ATTR       _IOW('i', 15, MI_FB_IoctlCursorAttr_t)
#define MI_FB_GET_ALPHA             _IOWR('i', 16, MI_FB_IoctlAlpha_t)
#define MI_FB_SET_ALPHA             _IOW('i', 17, MI_FB_IoctlAlpha_t)
#define MI_FB_GET_COLORKEY          _IOWR('i', 18, MI_FB_IoctlClrKey_t)
#define MI_FB_SET_COLORKEY          _IOW('i', 19, MI_FB_IoctlClrKey_t)
#define MI_FB_SET_CMAP              _IOW('i', 20, MI_FB_IoctlCmap_t)
#define MI_FB_GET_CMAP              _IOWR('i', 21, MI_FB_IoctlCmap_t)
#define MI_FB_GET_SHOW              _IOWR('i', 22, MI_FB_IoctlShow_t)
#define MI_FB_SET_SHOW              _IOW('i', 23, MI_FB_IoctlShow_t)

MI_MODULE_DEFINE()

#define _MI_WRAPPER_DEVICE_Open(bGetPid) _MI_WRAPPER_DEVICE_Open(TRUE)

MI_S32 MI_FB_Init(void)
{
    MI_U32 u32DummyValue = 0;

    return MI_SYSCALL(0, MI_FB_INIT, &u32DummyValue);
}

MI_S32 MI_FB_DeInit(void)
{
    MI_U32 u32DummyValue = 0;

    return MI_SYSCALL(0, MI_FB_DEINIT, &u32DummyValue);
}

MI_S32 MI_FB_Open(MI_U8 u8FbId)
{
    return MI_SYSCALL(0, MI_FB_OPEN, &u8FbId);
}

MI_S32 MI_FB_Close(MI_U8 u8FbId)
{
    return MI_SYSCALL(0, MI_FB_CLOSE, &u8FbId);
}

MI_S32 MI_FB_Mmap(MI_U8 u8FbId, MI_U32 u32Size, void **pVirAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlMmap_t stIoctlMmap = {0};

    if (pVirAddr == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlMmap.u8FbId = u8FbId;
    stIoctlMmap.u32Size = u32Size;
    s32Ret = MI_SYSCALL(0, MI_FB_MMAP, &stIoctlMmap);
    *pVirAddr = stIoctlMmap.pVirAddr;

    return s32Ret;
}

MI_S32 MI_FB_PanDisplay(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_FB_IoctlPanDisplay_t stIoctlPanDisplay = {0};

    if (pstVarScreenInfo == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlPanDisplay.u8FbId = u8FbId;
    stIoctlPanDisplay.stVarScreenInfo = *pstVarScreenInfo;

    return MI_SYSCALL(0, MI_FB_PAN_DISPLAY, &stIoctlPanDisplay);
}

MI_S32 MI_FB_GetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlVarScreenInfo_t stIoctlVarScreenInfo = {0};

    if (pstVarScreenInfo == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlVarScreenInfo.u8FbId = u8FbId;
    s32Ret = MI_SYSCALL(0, MI_FB_GET_VAR_SCREENINFO, &stIoctlVarScreenInfo);
    if (s32Ret == MI_SUCCESS)
    {
        *pstVarScreenInfo = stIoctlVarScreenInfo.stVarScreenInfo;
    }

    return s32Ret;
}

MI_S32 MI_FB_SetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_FB_IoctlVarScreenInfo_t stIoctlVarScreenInfo = {0};

    if (pstVarScreenInfo == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlVarScreenInfo.u8FbId = u8FbId;
    stIoctlVarScreenInfo.stVarScreenInfo = *pstVarScreenInfo;

    return MI_SYSCALL(0, MI_FB_SET_VAR_SCREENINFO, &stIoctlVarScreenInfo);
}

MI_S32 MI_FB_GetFixScreenInfo(MI_U8 u8FbId, MI_FB_FixScreenInfo_t *pstFixScreenInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlFixScreenInfo_t stIoctlFixScreenInfo = {0};

    if (pstFixScreenInfo == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlFixScreenInfo.u8FbId = u8FbId;
    s32Ret = MI_SYSCALL(0, MI_FB_GET_FIX_SCREENINFO, &stIoctlFixScreenInfo);
    if (s32Ret == MI_SUCCESS)
    {
        *pstFixScreenInfo = stIoctlFixScreenInfo.stFixScreenInfo;
    }

    return s32Ret;
}

MI_S32 MI_FB_Munmap(MI_U8 u8FbId, void *pVirAddr, MI_U32 u32Size)
{
    MI_FB_IoctlMunmap_t stIoctlMunmap = {0};

    stIoctlMunmap.u8FbId = u8FbId;
    stIoctlMunmap.pVirAddr = pVirAddr;
    stIoctlMunmap.u32Size = u32Size;

    return MI_SYSCALL(0, MI_FB_MUNMAP, &stIoctlMunmap);
}

MI_S32 MI_FB_GetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlWinRect_t stIoctlWinRect = {0};

    if (pstWinRect == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlWinRect.u8FbId = u8FbId;
    s32Ret = MI_SYSCALL(0, MI_FB_GET_SCREEN_LOCATION, &stIoctlWinRect);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstWinRect, &stIoctlWinRect.stWinRect, sizeof(stIoctlWinRect.stWinRect));
    }

    return s32Ret;
}

MI_S32 MI_FB_SetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_FB_IoctlWinRect_t stIoctlWinRect = {0};

    if (pstWinRect == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlWinRect.u8FbId = u8FbId;
    stIoctlWinRect.stWinRect = *pstWinRect;

    return MI_SYSCALL(0, MI_FB_SET_SCREEN_LOCATION, &stIoctlWinRect);
}

MI_S32 MI_FB_GetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlDisplayLayerAttr_t stIoctlDisplayLayerAttr = {0};

    if (pstDisplayLayerAttr == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlDisplayLayerAttr.u8FbId = u8FbId;
    s32Ret = MI_SYSCALL(0, MI_FB_GET_DISPLAYLAYER_ATTR, &stIoctlDisplayLayerAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstDisplayLayerAttr, &stIoctlDisplayLayerAttr.stDisplayLayerAttr, sizeof(stIoctlDisplayLayerAttr.stDisplayLayerAttr));
    }

    return s32Ret;
}

MI_S32 MI_FB_SetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    MI_FB_IoctlDisplayLayerAttr_t stIoctlDisplayLayerAttr = {0};

    if (pstDisplayLayerAttr == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlDisplayLayerAttr.u8FbId = u8FbId;
    memcpy(&stIoctlDisplayLayerAttr.stDisplayLayerAttr, pstDisplayLayerAttr, sizeof(stIoctlDisplayLayerAttr.stDisplayLayerAttr));

    return MI_SYSCALL(0, MI_FB_SET_DISPLAYLAYER_ATTR, &stIoctlDisplayLayerAttr);
}

MI_S32 MI_FB_GetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlCursorAttr_t stIoctlCursorAttr = {0};

    if (pstCursorAttr == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlCursorAttr.u8FbId = u8FbId;
    s32Ret = MI_SYSCALL(0, MI_FB_GET_CURSOR_ATTR, &stIoctlCursorAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstCursorAttr, &stIoctlCursorAttr.stCursorAttr, sizeof(stIoctlCursorAttr.stCursorAttr));
    }

    return s32Ret;
}

MI_U16 _MI_FB_GetBytesPerPixel(MI_FB_ColorFmt_e eColorFmt)
{
    MI_U16 u16bpp = 0;

    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
        case E_MI_FB_COLOR_FMT_ARGB4444:
        case E_MI_FB_COLOR_FMT_ARGB1555:
        case E_MI_FB_COLOR_FMT_YUV422:
            u16bpp = 2;
            break;
        case E_MI_FB_COLOR_FMT_I8:
            u16bpp = 1;
            break;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            u16bpp = 4;
            break;
        default:
            u16bpp = 0xFFFF;
            break;
    }

    return u16bpp;
}

MI_S32 MI_FB_SetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    MI_FB_IoctlCursorAttr_t stIoctlCursorAttr = {0};

    if (pstCursorAttr == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlCursorAttr.u8FbId = u8FbId;
    memcpy(&stIoctlCursorAttr.stCursorAttr, pstCursorAttr, sizeof(stIoctlCursorAttr.stCursorAttr));

    return MI_SYSCALL(0, MI_FB_SET_CURSOR_ATTR, &stIoctlCursorAttr);
}

MI_S32 MI_FB_GetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlAlpha_t stIoctlAlpha = {0};

    if (pstAlpha == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlAlpha.u8FbId = u8FbId;
    s32Ret = MI_SYSCALL(0, MI_FB_GET_ALPHA, &stIoctlAlpha);
    if (s32Ret == MI_SUCCESS)
    {
        *pstAlpha = stIoctlAlpha.stAlpha;
    }

    return s32Ret;
}

MI_S32 MI_FB_SetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_FB_IoctlAlpha_t stIoctlAlpha = {0};

    if (pstAlpha == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlAlpha.u8FbId = u8FbId;
    stIoctlAlpha.stAlpha = *pstAlpha;

    return MI_SYSCALL(0, MI_FB_SET_ALPHA, &stIoctlAlpha);
}

MI_S32 MI_FB_GetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlClrKey_t stIoctlClrKey = {0};

    if (pstClrKey == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlClrKey.u8FbId = u8FbId;
    s32Ret = MI_SYSCALL(0, MI_FB_GET_COLORKEY, &stIoctlClrKey);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstClrKey, &stIoctlClrKey.stClrKey, sizeof(stIoctlClrKey.stClrKey));
    }

    return s32Ret;
}

MI_S32 MI_FB_SetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    MI_FB_IoctlClrKey_t stIoctlClrKey = {0};

    if (pstClrKey == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlClrKey.u8FbId = u8FbId;
    stIoctlClrKey.stClrKey = *pstClrKey;

    return MI_SYSCALL(0, MI_FB_SET_COLORKEY, &stIoctlClrKey);
}

MI_S32 MI_FB_SetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_FB_IoctlCmap_t stIoctlCmap = {0};

    if (pstCmap == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlCmap.u8FbId = u8FbId;
    memcpy(&stIoctlCmap.stCmap, pstCmap, sizeof(stIoctlCmap.stCmap));

    return MI_SYSCALL(0, MI_FB_SET_CMAP, &stIoctlCmap);
}

MI_S32 MI_FB_GetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_FB_IoctlCmap_t stIoctlCmap = {0};

    if (pstCmap == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlCmap.u8FbId = u8FbId;
    memcpy(&stIoctlCmap.stCmap, pstCmap, sizeof(stIoctlCmap.stCmap));

    return MI_SYSCALL(0, MI_FB_GET_CMAP, &stIoctlCmap);
}

MI_S32 MI_FB_GetShow(MI_U8 u8FbId, MI_BOOL *pbShown)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlShow_t stIoctlShow = {0};

    if (pbShown == NULL)
    {
        return MI_ERR_FB_NULL_PTR;
    }

    stIoctlShow.u8FbId = u8FbId;
    s32Ret = MI_SYSCALL(0, MI_FB_GET_SHOW, &stIoctlShow);
    if (s32Ret == MI_SUCCESS)
    {
        *pbShown = stIoctlShow.bShown;
    }

    return s32Ret;
}

MI_S32 MI_FB_SetShow(MI_U8 u8FbId, MI_BOOL bShown)
{
    MI_FB_IoctlShow_t stIoctlShow = {0};

    stIoctlShow.u8FbId = u8FbId;
    stIoctlShow.bShown = bShown;

    return MI_SYSCALL(0, MI_FB_SET_SHOW, &stIoctlShow);
}
