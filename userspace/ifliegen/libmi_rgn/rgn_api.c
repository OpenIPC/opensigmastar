#define MI_MODULE_NAME "rgn"

#include <sys/param.h>

#include "mi_common_datatype.h"
#include "mi_sys.h"
#include "mi_rgn_datatype.h"
#include "rgn_ioctl.h"
#include "mi_print.h"
#include "mi_sys_env.h"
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
#define MI_RGN_GET_CANVAS_VA    _IOWR('i', 11, MI_RGN_GetCanvasVirtAddrPara_t)
#define MI_RGN_UPDATE_CANVAS    _IOW('i', 12, MI_RGN_HANDLE)
#define MI_RGN_SET_COLOR_INVERT _IOW('i', 13, MI_RGN_SetColorInvertAttrPara_t)
#define MI_RGN_GET_COLOR_INVERT _IOWR('i', 14, MI_RGN_SetColorInvertAttrPara_t)
#define MI_RGN_GET_LUMA         _IOWR('i', 15, MI_RGN_GetLumaPara_t)
#define MI_RGN_GET_LUMA_VA      _IOWR('i', 16, MI_RGN_GetLumaVirtAddrPara_t)

#define CHECK_HANDLE(hHandle)                    \
    do                                           \
    {                                            \
        if ((hHandle) >= MI_RGN_MAX_HANDLE)      \
        {                                        \
            DBG_ERR("Handle num out of range.\n"); \
            return MI_ERR_RGN_INVALID_HANDLE;    \
        }                                        \
    } while (0)

#define CHECK_PTR(ptr)                             \
    do                                             \
    {                                              \
        if (!(ptr))                                \
        {                                          \
            DBG_ERR("parameter pointer is null.\n"); \
            return MI_ERR_RGN_NULL_PTR;            \
        }                                          \
    } while (0)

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
    CHECK_PTR(pstPaletteTable);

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

    CHECK_HANDLE(hHandle);
    CHECK_PTR(pstRegion);

    stCreate.hHandle = hHandle;
    memcpy(&stCreate.stRegion, pstRegion, sizeof(stCreate.stRegion));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_CREATE, &stCreate);

    return s32Ret;
}

MI_S32 MI_RGN_Destroy(MI_U16 u16SocId, MI_RGN_HANDLE hHandle)
{
    MI_S32 s32Ret;

    CHECK_HANDLE(hHandle);

    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_DESTROY, &hHandle);

    return s32Ret;
}

MI_S32 MI_RGN_GetAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32Ret;
    MI_RGN_CreatePara_t stGetAttr;

    CHECK_HANDLE(hHandle);
    CHECK_PTR(pstRegion);

    stGetAttr.hHandle = hHandle;
    memcpy(&stGetAttr.stRegion, pstRegion, sizeof(stGetAttr.stRegion));
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_GET_ATTR, &stGetAttr);
    if (s32Ret == MI_RGN_OK)
    {
        memcpy(pstRegion, &stGetAttr.stRegion, sizeof(stGetAttr.stRegion));
    }

    return s32Ret;
}

static MI_U32 _MI_RGN_GetLineByte(MI_RGN_PixelFormat_e ePixelFormat, MI_U32 u32Width)
{
    MI_U32 u32BitPerPix = 0;

    switch (ePixelFormat)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
            u32BitPerPix = 16;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I2:
            u32BitPerPix = 2;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            u32BitPerPix = 4;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I8:
            u32BitPerPix = 8;
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
            u32BitPerPix = 32;
            break;
        default:
            DBG_ERR("Err format!!\n");
            break;
    }

    return (u32Width * u32BitPerPix + 7) / 8;
}

static MI_S32 _MI_RGN_CopyBitMap(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    MI_S32                     s32Ret;
    MI_RGN_GetCanvasInfoPara_t stGetCanvasInfo;
    MI_RGN_CanvasInfo_t *      pstCanvas = &stGetCanvasInfo.stCanvasInfo;
    MI_U8 *                    pBitmapBufDst;
    MI_U8 *                    pBitmapBufSrc;
    MI_U32                     u32CopyByte, u32CopyHeight, u32SrcStride, i;

    memset(&stGetCanvasInfo, 0, sizeof(stGetCanvasInfo));
    stGetCanvasInfo.hHandle = hHandle;
    s32Ret                  = MI_SYSCALL(u16SocId, MI_RGN_GET_CANVAS_INFO, &stGetCanvasInfo);
    if (s32Ret != MI_RGN_OK)
    {
        return s32Ret;
    }

    if (pstBitmap->ePixelFormat != pstCanvas->ePixelFmt)
    {
        DBG_ERR("Format not match!\n");
        MI_SYSCALL(u16SocId, MI_RGN_UPDATE_CANVAS, &hHandle);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }

    pBitmapBufSrc = pstBitmap->pData;
    pBitmapBufDst = (MI_U8 *)pstCanvas->virtAddr;
    u32CopyByte   = _MI_RGN_GetLineByte(pstBitmap->ePixelFormat, MIN(pstBitmap->stSize.u32Width, pstCanvas->stSize.u32Width));
    u32SrcStride  = _MI_RGN_GetLineByte(pstBitmap->ePixelFormat, pstBitmap->stSize.u32Width);
    u32CopyHeight = MIN(pstBitmap->stSize.u32Height, pstCanvas->stSize.u32Height);
    for (i = 0; u32CopyByte && i < u32CopyHeight; i++)
    {
        memcpy(pBitmapBufDst + i * pstCanvas->u32Stride, pBitmapBufSrc + i * u32SrcStride, u32CopyByte);
    }
    MI_SYS_FlushInvCache((void *)pstCanvas->virtAddr, pstCanvas->u32Stride * pstCanvas->stSize.u32Height);

    return MI_SYSCALL(u16SocId, MI_RGN_UPDATE_CANVAS, &hHandle);
}

MI_S32 MI_RGN_SetBitMap(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    MI_RGN_SetBitMapPara_t stSetBitMap;
    MI_SYS_RunEnv_e        eRunEnv;

    CHECK_HANDLE(hHandle);
    CHECK_PTR(pstBitmap);
    if (!pstBitmap->pData)
    {
        DBG_ERR("parameter pointer is null.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
    {
        return MI_ERR_RGN_BUSY;
    }
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
    {
        return _MI_RGN_CopyBitMap(u16SocId, hHandle, pstBitmap);
    }

    memset(&stSetBitMap, 0, sizeof(stSetBitMap));
    stSetBitMap.hHandle  = hHandle;
    stSetBitMap.stBitmap = *pstBitmap;

    return MI_SYSCALL(u16SocId, MI_RGN_SET_BITMAP, &stSetBitMap);
}

MI_S32 MI_RGN_AttachToChn(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                          MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t stAttachToChn;

    CHECK_HANDLE(hHandle);
    CHECK_PTR(pstChnPort);
    CHECK_PTR(pstChnAttr);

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

    CHECK_HANDLE(hHandle);
    CHECK_PTR(pstChnPort);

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

    CHECK_HANDLE(hHandle);
    CHECK_PTR(pstChnPort);
    CHECK_PTR(pstChnPortAttr);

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

    CHECK_HANDLE(hHandle);
    CHECK_PTR(pstChnPort);
    CHECK_PTR(pstChnPortAttr);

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

    CHECK_HANDLE(hHandle);
    CHECK_PTR(pstCanvasInfo);

    memset(&stGetCanvasInfo, 0, sizeof(MI_RGN_GetCanvasInfoPara_t));
    stGetCanvasInfo.hHandle = hHandle;
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_GET_CANVAS_INFO, &stGetCanvasInfo);
    if (s32Ret == MI_RGN_OK)
    {
        memcpy(pstCanvasInfo, &stGetCanvasInfo.stCanvasInfo, sizeof(stGetCanvasInfo.stCanvasInfo));
        MI_SYS_FlushInvCache((void *)pstCanvasInfo->virtAddr,
                             pstCanvasInfo->stSize.u32Height * pstCanvasInfo->u32Stride);
    }

    return s32Ret;
}

MI_S32 MI_RGN_UpdateCanvas(MI_U16 u16SocId, MI_RGN_HANDLE hHandle)
{
    MI_S32                         s32Ret;
    MI_RGN_GetCanvasVirtAddrPara_t stCanvasVirtAddr;

    CHECK_HANDLE(hHandle);

    memset(&stCanvasVirtAddr, 0, sizeof(stCanvasVirtAddr));
    stCanvasVirtAddr.hHandle = hHandle;
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_GET_CANVAS_VA, &stCanvasVirtAddr);
    if (s32Ret != MI_RGN_OK)
    {
        return s32Ret;
    }
    MI_SYS_FlushInvCache((void *)stCanvasVirtAddr.virtAddr, stCanvasVirtAddr.u32Length);

    return MI_SYSCALL(u16SocId, MI_RGN_UPDATE_CANVAS, &hHandle);
}

MI_S32 MI_RGN_SetColorInvertAttr(MI_U16 u16SocId, MI_RGN_ChnPort_t *pstChnPort,
                                 MI_RGN_ColorInvertAttr_t *pstColorInvertAttr)
{
    MI_RGN_GetLumaVirtAddrPara_t    stLumaVirtAddr;
    MI_RGN_SetColorInvertAttrPara_t stColorInvert;

    CHECK_PTR(pstChnPort);
    CHECK_PTR(pstColorInvertAttr);

    memset(&stLumaVirtAddr, 0, sizeof(stLumaVirtAddr));
    stLumaVirtAddr.stChnPort = *pstChnPort;
    if (MI_SYSCALL(u16SocId, MI_RGN_GET_LUMA_VA, &stLumaVirtAddr) == MI_RGN_OK && stLumaVirtAddr.virtAddr
        && stLumaVirtAddr.u32Length)
    {
        MI_SYS_FlushInvCache((void *)stLumaVirtAddr.virtAddr, stLumaVirtAddr.u32Length);
    }

    stColorInvert.stChnPort = *pstChnPort;
    stColorInvert.stColorInvertAttr = *pstColorInvertAttr;

    return MI_SYSCALL(u16SocId, MI_RGN_SET_COLOR_INVERT, &stColorInvert);
}

MI_S32 MI_RGN_GetColorInvertAttr(MI_U16 u16SocId, MI_RGN_ChnPort_t *pstChnPort,
                                 MI_RGN_ColorInvertAttr_t *pstColorInvertAttr)
{
    MI_S32                          s32Ret;
    MI_RGN_SetColorInvertAttrPara_t stColorInvert;

    CHECK_PTR(pstChnPort);
    CHECK_PTR(pstColorInvertAttr);

    memset(&stColorInvert, 0, sizeof(stColorInvert));
    stColorInvert.stChnPort = *pstChnPort;
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_GET_COLOR_INVERT, &stColorInvert);
    if (s32Ret == MI_RGN_OK)
    {
        *pstColorInvertAttr = stColorInvert.stColorInvertAttr;
    }

    return s32Ret;
}

MI_S32 MI_RGN_GetLuma(MI_U16 u16SocId, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_LumaInfo_t *pstLuma)
{
    MI_S32               s32Ret;
    MI_RGN_GetLumaPara_t stGetLuma;

    CHECK_PTR(pstChnPort);
    CHECK_PTR(pstLuma);

    memset(&stGetLuma, 0, sizeof(stGetLuma));
    stGetLuma.stChnPort = *pstChnPort;
    s32Ret = MI_SYSCALL(u16SocId, MI_RGN_GET_LUMA, &stGetLuma);
    if (s32Ret == MI_RGN_OK)
    {
        MI_SYS_FlushInvCache((void *)stGetLuma.stLuma.virtAddr,
                             stGetLuma.stLuma.stSize.u32Height * stGetLuma.stLuma.u32Stride);
        *pstLuma = stGetLuma.stLuma;
    }

    return s32Ret;
}
