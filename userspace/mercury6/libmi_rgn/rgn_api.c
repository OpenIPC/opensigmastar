#define MI_MODULE_NAME "rgn"

#include <pthread.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_sys.h"
#include "rgn_ioctl.h"

typedef struct MI_RGN_CanvasUserAddr_s
{
    void *pUsrAddr;
    MI_U32 u32Size;
} MI_RGN_CanvasUserAddr_t;

MI_MODULE_DEFINE(rgn)

static MI_RGN_CanvasUserAddr_t _gstCanvasUsrAddr[MI_RGN_MAX_HANDLE];
static CamOsTsem_t _gstCanvasAddrMutex;
static pthread_mutex_t _gstRegionLock = PTHREAD_MUTEX_INITIALIZER;

static void _MI_RGN_UnmapCanvas(MI_U32 u32First, MI_U32 u32End)
{
    CamOsTsemDown(&_gstCanvasAddrMutex);
    for (; u32First < u32End; u32First++)
    {
        if (_gstCanvasUsrAddr[u32First].pUsrAddr != NULL)
        {
            MI_SYS_Munmap(_gstCanvasUsrAddr[u32First].pUsrAddr, _gstCanvasUsrAddr[u32First].u32Size);
        }
        _gstCanvasUsrAddr[u32First].pUsrAddr = NULL;
        _gstCanvasUsrAddr[u32First].u32Size = 0;
    }
    CamOsTsemUp(&_gstCanvasAddrMutex);
}

static inline MI_S32 _MI_RGN_Internal_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_S32 s32Ret;

    CamOsTsemInit(&_gstCanvasAddrMutex, 1);
    s32Ret = MI_SYSCALL(MI_RGN_INIT, &pstPaletteTable);
    memset(_gstCanvasUsrAddr, 0, sizeof(_gstCanvasUsrAddr));

    return s32Ret;
}

static inline MI_S32 _MI_RGN_Internal_DeInit(void)
{
    MI_S32 s32Ret;

    pthread_mutex_lock(&_gstRegionLock);
    s32Ret = MI_SYSCALL_VOID(MI_RGN_DEINIT);
    _MI_RGN_UnmapCanvas(0, MI_RGN_MAX_HANDLE);
    pthread_mutex_unlock(&_gstRegionLock);
    CamOsTsemDeinit(&_gstCanvasAddrMutex);

    return s32Ret;
}

MI_S32 MI_RGN_Init(MI_U16 u16SocId, MI_RGN_PaletteTable_t *pstPaletteTable)
{
    return _MI_RGN_Internal_Init(pstPaletteTable);
}

MI_S32 MI_RGN_DeInit(MI_U16 u16SocId)
{
    return _MI_RGN_Internal_DeInit();
}

MI_S32 MI_RGN_Create(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32Ret;
    MI_RGN_CreatePara_t stCreate;

    stCreate.hHandle = hHandle;
    stCreate.stRegion = *pstRegion;
    s32Ret = MI_SYSCALL(MI_RGN_CREATE, &stCreate);

    return s32Ret;
}

MI_S32 MI_RGN_Destroy(MI_U16 u16SocId, MI_RGN_HANDLE hHandle)
{
    MI_S32 s32Ret;

    pthread_mutex_lock(&_gstRegionLock);
    s32Ret = MI_SYSCALL(MI_RGN_DESTROY, &hHandle);
    if (s32Ret == MI_RGN_OK && hHandle < MI_RGN_MAX_HANDLE)
    {
        _MI_RGN_UnmapCanvas(hHandle, hHandle + 1);
    }
    pthread_mutex_unlock(&_gstRegionLock);

    return s32Ret;
}

MI_S32 MI_RGN_GetAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32Ret;
    MI_RGN_CreatePara_t stGetAttr;

    stGetAttr.hHandle = hHandle;
    stGetAttr.stRegion = *pstRegion;
    s32Ret = MI_SYSCALL(MI_RGN_GET_ATTR, &stGetAttr);
    if (s32Ret == MI_RGN_OK)
    {
        *pstRegion = stGetAttr.stRegion;
    }

    return s32Ret;
}

MI_S32 MI_RGN_SetBitMap(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    MI_S32 s32Ret;
    MI_RGN_SetBitMapPara_t stSetBitMap;

    stSetBitMap.hHandle = hHandle;
    stSetBitMap.stBitmap = *pstBitmap;
    s32Ret = MI_SYSCALL(MI_RGN_SET_BITMAP, &stSetBitMap);

    return s32Ret;
}

MI_S32 MI_RGN_AttachToChn(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                          MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t stAttachToChn;

    stAttachToChn.hHandle = hHandle;
    stAttachToChn.stChnPort = *pstChnPort;
    stAttachToChn.stChnAttr = *pstChnAttr;
    s32Ret = MI_SYSCALL(MI_RGN_ATTACH_TO_CHN, &stAttachToChn);

    return s32Ret;
}

MI_S32 MI_RGN_DetachFromChn(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret;
    MI_RGN_DetachFromChnPara_t stDetachFromChn;

    stDetachFromChn.hHandle = hHandle;
    stDetachFromChn.stChnPort = *pstChnPort;
    s32Ret = MI_SYSCALL(MI_RGN_DETACH_FROM_CHN, &stDetachFromChn);

    return s32Ret;
}

MI_S32 MI_RGN_SetDisplayAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                             MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t stSetDisplayAttr;

    stSetDisplayAttr.hHandle = hHandle;
    stSetDisplayAttr.stChnPort = *pstChnPort;
    stSetDisplayAttr.stChnAttr = *pstChnPortAttr;
    s32Ret = MI_SYSCALL(MI_RGN_SET_DISPLAY_ATTR, &stSetDisplayAttr);

    return s32Ret;
}

MI_S32 MI_RGN_GetDisplayAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                             MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t stGetDisplayAttr;

    memset(&stGetDisplayAttr, 0, sizeof(MI_RGN_AttachToChnPara_t));
    stGetDisplayAttr.hHandle = hHandle;
    stGetDisplayAttr.stChnPort = *pstChnPort;
    s32Ret = MI_SYSCALL(MI_RGN_GET_DISPLAY_ATTR, &stGetDisplayAttr);
    if (s32Ret == MI_RGN_OK)
    {
        *pstChnPortAttr = stGetDisplayAttr.stChnAttr;
    }

    return s32Ret;
}

static MI_S32 _MI_RGN_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_S32 s32Ret;
    MI_RGN_GetCanvasInfoPara_t stGetCanvasInfo;

    if (hHandle >= MI_RGN_MAX_HANDLE)
    {
        return MI_ERR_RGN_INVALID_HANDLE;
    }

    memset(&stGetCanvasInfo, 0, sizeof(MI_RGN_GetCanvasInfoPara_t));
    stGetCanvasInfo.hHandle = hHandle;
    s32Ret = MI_SYSCALL(MI_RGN_GET_CANVAS_INFO, &stGetCanvasInfo);
    if (s32Ret == MI_RGN_OK)
    {
        CamOsTsemDown(&_gstCanvasAddrMutex);
        if (_gstCanvasUsrAddr[hHandle].pUsrAddr == NULL)
        {
            MI_U32 u32ApplySize = stGetCanvasInfo.stCanvasInfo.stSize.u32Height * stGetCanvasInfo.stCanvasInfo.u32Stride;
            void *pAddr = NULL;

            s32Ret = MI_SYS_Mmap(stGetCanvasInfo.stCanvasInfo.phyAddr, u32ApplySize, &pAddr, TRUE);
            if (s32Ret != MI_SUCCESS || pAddr == NULL)
            {
                CamOsTsemUp(&_gstCanvasAddrMutex);
                return MI_ERR_RGN_BADADDR;
            }
            _gstCanvasUsrAddr[hHandle].pUsrAddr = pAddr;
            _gstCanvasUsrAddr[hHandle].u32Size = u32ApplySize;
        }
        stGetCanvasInfo.stCanvasInfo.virtAddr = (MI_VIRT)_gstCanvasUsrAddr[hHandle].pUsrAddr;
        CamOsTsemUp(&_gstCanvasAddrMutex);
        *pstCanvasInfo = stGetCanvasInfo.stCanvasInfo;
    }

    return s32Ret;
}

MI_S32 MI_RGN_GetCanvasInfo(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_S32 s32Ret;

    pthread_mutex_lock(&_gstRegionLock);
    s32Ret = _MI_RGN_GetCanvasInfo(hHandle, pstCanvasInfo);
    pthread_mutex_unlock(&_gstRegionLock);

    return s32Ret;
}

MI_S32 MI_RGN_UpdateCanvas(MI_U16 u16SocId, MI_RGN_HANDLE hHandle)
{
    MI_S32 s32Ret;

    if (hHandle >= MI_RGN_MAX_HANDLE)
    {
        return MI_ERR_RGN_INVALID_HANDLE;
    }

    CamOsTsemDown(&_gstCanvasAddrMutex);
    if (_gstCanvasUsrAddr[hHandle].pUsrAddr != NULL)
    {
        s32Ret = MI_SYS_FlushInvCache(_gstCanvasUsrAddr[hHandle].pUsrAddr, _gstCanvasUsrAddr[hHandle].u32Size);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsTsemUp(&_gstCanvasAddrMutex);
            return MI_ERR_RGN_BADADDR;
        }
        s32Ret = MI_SYS_Munmap(_gstCanvasUsrAddr[hHandle].pUsrAddr, _gstCanvasUsrAddr[hHandle].u32Size);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsTsemUp(&_gstCanvasAddrMutex);
            return MI_ERR_RGN_BADADDR;
        }
        _gstCanvasUsrAddr[hHandle].pUsrAddr = NULL;
        _gstCanvasUsrAddr[hHandle].u32Size = 0;
    }
    CamOsTsemUp(&_gstCanvasAddrMutex);
    s32Ret = MI_SYSCALL(MI_RGN_UPDATE_CANVAS, &hHandle);

    return s32Ret;
}

MI_S32 MI_RGN_ScaleRect(MI_U16 u16SocId, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstCanvasSize,
                        MI_RGN_Size_t *pstScreenSize)
{
    MI_S32 s32Ret;
    MI_RGN_ScaleRectPara_t stScaleRect;

    stScaleRect.stChnPort = *pstChnPort;
    stScaleRect.stCanvasSize = *pstCanvasSize;
    stScaleRect.stScreenSize = *pstScreenSize;
    s32Ret = MI_SYSCALL(MI_RGN_SCALE_RECT, &stScaleRect);

    return s32Ret;
}

MI_S32 MI_RGN_InitDev(MI_U16 u16SocId, MI_RGN_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret;

    if (_MI_WRAPPER_DEVICE_Open() < 0)
    {
        s32Ret = E_MI_ERR_FAILED;
    }
    else
    {
        s32Ret = _MI_RGN_Internal_Init(pstInitParam->pstPaletteTable);
    }

    return s32Ret;
}

MI_S32 MI_RGN_DeInitDev(MI_U16 u16SocId)
{
    MI_S32 s32Ret;

    s32Ret = _MI_RGN_Internal_DeInit();
    if (s32Ret >= MI_SUCCESS)
    {
        s32Ret = MI_SYSCALL_CLOSE();
    }

    return s32Ret;
}
