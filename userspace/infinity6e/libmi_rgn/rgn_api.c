#define MI_MODULE_NAME "rgn"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_rgn.h"
#include "mi_sys.h"
#include "mi_syscall.h"
#include "rgn_ioctl.h"

typedef struct MI_RGN_CanvasUserAddr_s
{
    void *pUsrAddr;
    MI_U32 u32Size;
} MI_RGN_CanvasUserAddr_t;

static MI_RGN_CanvasUserAddr_t _gstCanvasUsrAddr[MI_RGN_MAX_HANDLE];
static CamOsTsem_t _gstCanvasAddrMutex;

MI_MODULE_DEFINE()

static MI_S32 _MI_RGN_Internal_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;

    CamOsTsemInit(&_gstCanvasAddrMutex, 1);
    s32Ret = MI_SYSCALL(MI_RGN_INIT, (MI_RGN_InitPara_t *)&pstPaletteTable);
    memset(_gstCanvasUsrAddr, 0, sizeof(_gstCanvasUsrAddr));
    return s32Ret;
}

static MI_S32 _MI_RGN_Internal_DeInit(void)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;

    s32Ret = MI_SYSCALL_VOID(MI_RGN_DEINIT);
    CamOsTsemDeinit(&_gstCanvasAddrMutex);
    return s32Ret;
}

MI_S32 MI_RGN_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    return _MI_RGN_Internal_Init(pstPaletteTable);
}

MI_S32 MI_RGN_DeInit(void)
{
    return _MI_RGN_Internal_DeInit();
}

MI_S32 MI_RGN_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_CreatePara_t stCreate;

    memset(&stCreate, 0, sizeof(MI_RGN_CreatePara_t));
    stCreate.hHandle = hHandle;
    memcpy(&stCreate.stRegion, pstRegion, sizeof(MI_RGN_Attr_t));
    s32Ret = MI_SYSCALL(MI_RGN_CREATE, &stCreate);
    return s32Ret;
}

MI_S32 MI_RGN_Destroy(MI_RGN_HANDLE hHandle)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;

    s32Ret = MI_SYSCALL(MI_RGN_DESTROY, &hHandle);
    return s32Ret;
}

MI_S32 MI_RGN_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_CreatePara_t stGetAttr;

    memset(&stGetAttr, 0, sizeof(MI_RGN_CreatePara_t));
    stGetAttr.hHandle = hHandle;
    memcpy(&stGetAttr.stRegion, pstRegion, sizeof(MI_RGN_Attr_t));
    s32Ret = MI_SYSCALL(MI_RGN_GET_ATTR, &stGetAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstRegion, &stGetAttr.stRegion, sizeof(MI_RGN_Attr_t));
    }
    return s32Ret;
}

MI_S32 MI_RGN_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_SetBitMapPara_t stSetBitMap;

    memset(&stSetBitMap, 0, sizeof(MI_RGN_SetBitMapPara_t));
    stSetBitMap.hHandle = hHandle;
    memcpy(&stSetBitMap.stBitmap, pstBitmap, sizeof(MI_RGN_Bitmap_t));
    s32Ret = MI_SYSCALL(MI_RGN_SET_BIT_MAP, &stSetBitMap);
    return s32Ret;
}

MI_S32 MI_RGN_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_AttachToChnPara_t stAttachToChn;

    memset(&stAttachToChn, 0, sizeof(MI_RGN_AttachToChnPara_t));
    stAttachToChn.hHandle = hHandle;
    memcpy(&stAttachToChn.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
    memcpy(&stAttachToChn.stChnAttr, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    s32Ret = MI_SYSCALL(MI_RGN_ATTACH_TO_CHN, &stAttachToChn);
    return s32Ret;
}

MI_S32 MI_RGN_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_DetachFromChnPara_t stDetachFromChn;

    memset(&stDetachFromChn, 0, sizeof(MI_RGN_DetachFromChnPara_t));
    stDetachFromChn.hHandle = hHandle;
    memcpy(&stDetachFromChn.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
    s32Ret = MI_SYSCALL(MI_RGN_DETACH_FROM_CHN, &stDetachFromChn);
    return s32Ret;
}

MI_S32 MI_RGN_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_AttachToChnPara_t stSetDisplayAttr;

    memset(&stSetDisplayAttr, 0, sizeof(MI_RGN_AttachToChnPara_t));
    stSetDisplayAttr.hHandle = hHandle;
    memcpy(&stSetDisplayAttr.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
    memcpy(&stSetDisplayAttr.stChnAttr, pstChnPortAttr, sizeof(MI_RGN_ChnPortParam_t));
    s32Ret = MI_SYSCALL(MI_RGN_SET_DISPLAY_ATTR, &stSetDisplayAttr);
    return s32Ret;
}

MI_S32 MI_RGN_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_AttachToChnPara_t stGetDisplayAttr;

    memset(&stGetDisplayAttr, 0, sizeof(MI_RGN_AttachToChnPara_t));
    stGetDisplayAttr.hHandle = hHandle;
    memcpy(&stGetDisplayAttr.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
    s32Ret = MI_SYSCALL(MI_RGN_GET_DISPLAY_ATTR, &stGetDisplayAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnPortAttr, &stGetDisplayAttr.stChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    }
    return s32Ret;
}

MI_S32 MI_RGN_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_GetCanvasInfoPara_t stGetCanvasInfo;

    if (hHandle >= MI_RGN_MAX_HANDLE)
    {
        return MI_ERR_RGN_INVALID_HANDLE;
    }

    memset(&stGetCanvasInfo, 0, sizeof(MI_RGN_GetCanvasInfoPara_t));
    stGetCanvasInfo.hHandle = hHandle;
    s32Ret = MI_SYSCALL(MI_RGN_GET_CANVAS_INFO, &stGetCanvasInfo);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsTsemDown(&_gstCanvasAddrMutex);
        if (_gstCanvasUsrAddr[hHandle].pUsrAddr == NULL)
        {
            MI_U32 u32ApplySize;
            void *pAddr = NULL;
            u32ApplySize = stGetCanvasInfo.stCanvasInfo.u32Stride * stGetCanvasInfo.stCanvasInfo.stSize.u32Height;
            s32Ret = MI_SYS_Mmap(stGetCanvasInfo.stCanvasInfo.phyAddr, u32ApplySize, &pAddr, 1);
            if (s32Ret != MI_SUCCESS || pAddr == NULL)
            {
                CamOsTsemUp(&_gstCanvasAddrMutex);
                s32Ret = MI_ERR_RGN_BADADDR;
                return s32Ret;
            }
            s32Ret = 0;
            _gstCanvasUsrAddr[hHandle].pUsrAddr = pAddr;
            _gstCanvasUsrAddr[hHandle].u32Size = u32ApplySize;
        }
        stGetCanvasInfo.stCanvasInfo.virtAddr = (MI_VIRT)_gstCanvasUsrAddr[hHandle].pUsrAddr;
        CamOsTsemUp(&_gstCanvasAddrMutex);
        memcpy(pstCanvasInfo, &stGetCanvasInfo.stCanvasInfo, sizeof(MI_RGN_CanvasInfo_t));
    }
    return s32Ret;
}

MI_S32 MI_RGN_UpdateCanvas(MI_RGN_HANDLE hHandle)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;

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
            s32Ret = MI_ERR_RGN_BADADDR;
            CamOsTsemUp(&_gstCanvasAddrMutex);
            return s32Ret;
        }
        s32Ret = MI_SYS_Munmap(_gstCanvasUsrAddr[hHandle].pUsrAddr, _gstCanvasUsrAddr[hHandle].u32Size);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_RGN_BADADDR;
            CamOsTsemUp(&_gstCanvasAddrMutex);
            return s32Ret;
        }
        s32Ret = 0;
        _gstCanvasUsrAddr[hHandle].pUsrAddr = NULL;
        _gstCanvasUsrAddr[hHandle].u32Size = 0;
    }
    CamOsTsemUp(&_gstCanvasAddrMutex);
    s32Ret = MI_SYSCALL(MI_RGN_UPDATE_CANVAS, &hHandle);
    return s32Ret;
}

MI_S32 MI_RGN_ScaleRect(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstCanvasSize, MI_RGN_Size_t *pstScreenSize)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;
    MI_RGN_ScaleRectPara_t stScaleRect;

    memset(&stScaleRect, 0, sizeof(MI_RGN_ScaleRectPara_t));
    memcpy(&stScaleRect.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
    memcpy(&stScaleRect.stCanvasSize, pstCanvasSize, sizeof(MI_RGN_Size_t));
    memcpy(&stScaleRect.stScreenSize, pstScreenSize, sizeof(MI_RGN_Size_t));
    s32Ret = MI_SYSCALL(MI_RGN_SCALE_RECT, &stScaleRect);
    return s32Ret;
}

MI_S32 MI_RGN_InitDev(MI_RGN_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    s32Ret = _MI_RGN_Internal_Init(pstInitParam->pstPaletteTable);
    return s32Ret;
}

MI_S32 MI_RGN_DeInitDev(void)
{
    MI_S32 s32Ret = MI_ERR_RGN_BUSY;

    s32Ret = _MI_RGN_Internal_DeInit();
    if (s32Ret < 0)
    {
        return s32Ret;
    }
    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
