#define MI_MODULE_NAME "rgn"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "rgn_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"

#define MI_RGN_INIT             _IOW('i', 0, MI_RGN_PaletteTable_t)
#define MI_RGN_DEINIT           _IO('i', 1)
#define MI_RGN_CREATE           _IOW('i', 2, MI_RGN_CreatePara_t)
#define MI_RGN_DESTROY          _IOW('i', 3, MI_RGN_HANDLE)
#define MI_RGN_GET_ATTR         _IOWR('i', 4, MI_RGN_CreatePara_t)
#define MI_RGN_SET_BITMAP       _IOW('i', 5, MI_RGN_SetBitMapPara_t)
#define MI_RGN_ATTACH_TO_CHN    _IOW('i', 6, MI_RGN_AttachToChnPara_t)
#define MI_RGN_DETACH_FROM_CHN  _IOW('i', 7, MI_RGN_DetachFromChnPara_t)
#define MI_RGN_SET_DISPLAY_ATTR _IOW('i', 8, MI_RGN_AttachToChnPara_t)
#define MI_RGN_GET_DISPLAY_ATTR _IOWR('i', 9, MI_RGN_AttachToChnPara_t)
#define MI_RGN_GET_CANVAS_INFO  _IOWR('i', 10, MI_RGN_GetCanvasInfoPara_t)
#define MI_RGN_UPDATE_CANVAS    _IOW('i', 11, MI_RGN_HANDLE)

MI_MODULE_DEFINE()

static inline MI_S32 _MI_RGN_InternalInit(MI_U16 u16SocId, MI_RGN_PaletteTable_t *pstPaletteTable)
{
    return MI_SYSCALL(u16SocId, MI_RGN_INIT, pstPaletteTable);
}

static inline MI_S32 _MI_RGN_InternalDeInit(void)
{
    return MI_SYSCALL_VOID(MI_RGN_DEINIT);
}

MI_S32 MI_RGN_Init(MI_U16 u16SocId, MI_RGN_PaletteTable_t *pstPaletteTable)
{
    return _MI_RGN_InternalInit(u16SocId, pstPaletteTable);
}

MI_S32 MI_RGN_DeInit(MI_U16 u16SocId)
{
    return _MI_RGN_InternalDeInit();
}

MI_S32 MI_RGN_Create(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32Ret;
    MI_RGN_CreatePara_t stCreate;

    stCreate.hHandle = hHandle;
    memcpy(&stCreate.stRegion, pstRegion, sizeof(stCreate.stRegion));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_CREATE, &stCreate);

    return s32Ret;
}

MI_S32 MI_RGN_Destroy(MI_U16 u16SocId, MI_RGN_HANDLE hHandle)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_DESTROY, &hHandle);

    return s32Ret;
}

MI_S32 MI_RGN_GetAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32Ret;
    MI_RGN_CreatePara_t stGetAttr;

    stGetAttr.hHandle = hHandle;
    memcpy(&stGetAttr.stRegion, pstRegion, sizeof(stGetAttr.stRegion));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_GET_ATTR, &stGetAttr);
    if (s32Ret == MI_RGN_OK)
    {
        memcpy(pstRegion, &stGetAttr.stRegion, sizeof(stGetAttr.stRegion));
    }

    return s32Ret;
}

MI_S32 MI_RGN_SetBitMap(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    MI_S32 s32Ret;
    MI_RGN_SetBitMapPara_t stSetBitMap;

    stSetBitMap.hHandle = hHandle;
    memcpy(&stSetBitMap.stBitmap, pstBitmap, sizeof(stSetBitMap.stBitmap));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_SET_BITMAP, &stSetBitMap);

    return s32Ret;
}

MI_S32 MI_RGN_AttachToChn(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                          MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t stAttachToChn;

    stAttachToChn.hHandle = hHandle;
    memcpy(&stAttachToChn.stChnPort, pstChnPort, sizeof(stAttachToChn.stChnPort));
    memcpy(&stAttachToChn.stChnAttr, pstChnAttr, sizeof(stAttachToChn.stChnAttr));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_ATTACH_TO_CHN, &stAttachToChn);

    return s32Ret;
}

MI_S32 MI_RGN_DetachFromChn(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret;
    MI_RGN_DetachFromChnPara_t stDetachFromChn;

    stDetachFromChn.hHandle = hHandle;
    memcpy(&stDetachFromChn.stChnPort, pstChnPort, sizeof(stDetachFromChn.stChnPort));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_DETACH_FROM_CHN, &stDetachFromChn);

    return s32Ret;
}

MI_S32 MI_RGN_SetDisplayAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                             MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t stSetDisplayAttr;

    stSetDisplayAttr.hHandle = hHandle;
    memcpy(&stSetDisplayAttr.stChnPort, pstChnPort, sizeof(stSetDisplayAttr.stChnPort));
    memcpy(&stSetDisplayAttr.stChnAttr, pstChnPortAttr, sizeof(stSetDisplayAttr.stChnAttr));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_SET_DISPLAY_ATTR, &stSetDisplayAttr);

    return s32Ret;
}

MI_S32 MI_RGN_GetDisplayAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                             MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t stGetDisplayAttr;

    memset(&stGetDisplayAttr, 0, sizeof(MI_RGN_AttachToChnPara_t));
    stGetDisplayAttr.hHandle = hHandle;
    memcpy(&stGetDisplayAttr.stChnPort, pstChnPort, sizeof(stGetDisplayAttr.stChnPort));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_GET_DISPLAY_ATTR, &stGetDisplayAttr);
    if (s32Ret == MI_RGN_OK)
    {
        memcpy(pstChnPortAttr, &stGetDisplayAttr.stChnAttr, sizeof(stGetDisplayAttr.stChnAttr));
    }

    return s32Ret;
}

MI_S32 MI_RGN_GetCanvasInfo(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_S32 s32Ret;
    MI_RGN_GetCanvasInfoPara_t stGetCanvasInfo;

    memset(&stGetCanvasInfo, 0, sizeof(MI_RGN_GetCanvasInfoPara_t));
    if (hHandle >= MI_RGN_MAX_HANDLE)
    {
        DBG_ERR("RGN support max handle is %d", MI_RGN_MAX_HANDLE);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    stGetCanvasInfo.hHandle = hHandle;
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_GET_CANVAS_INFO, &stGetCanvasInfo);
    if (s32Ret == MI_RGN_OK)
    {
        memcpy(pstCanvasInfo, &stGetCanvasInfo.stCanvasInfo, sizeof(stGetCanvasInfo.stCanvasInfo));
    }

    return s32Ret;
}

MI_S32 MI_RGN_UpdateCanvas(MI_U16 u16SocId, MI_RGN_HANDLE hHandle)
{
    MI_S32 s32Ret;

    if (hHandle >= MI_RGN_MAX_HANDLE)
    {
        DBG_ERR("RGN support max handle is %d", MI_RGN_MAX_HANDLE);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_UPDATE_CANVAS, &hHandle);

    return s32Ret;
}

MI_S32 MI_RGN_InitDev(MI_U16 u16SocId, MI_RGN_InitParam_t *pstInitParam)
{
    if (_MI_WRAPPER_DEVICE_Open(TRUE) < 0)
    {
        return E_MI_ERR_FAILED;
    }

    return _MI_RGN_InternalInit(u16SocId, pstInitParam->pstPaletteTable);
}

MI_S32 MI_RGN_DeInitDev(MI_U16 u16SocId)
{
    MI_S32 s32Ret;

    s32Ret = _MI_RGN_InternalDeInit();
    if (s32Ret >= MI_SUCCESS)
    {
        s32Ret = MI_SYSCALL_CLOSE();
    }

    return s32Ret;
}
