#include "cam_os_wrapper.h"
#include "mi_common_cjson.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_fb_datatype.h"
#include "mi_fb_impl_datatype.h"
#include "mi_fb_macros.h"
#include "mi_fb_video.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "mi_sys_internal.h"

#define MI_FB_WAIT_DONE_MS 100
#define MI_FB_CLR_OPAQUE   0xFF000000

#define MI_RGN_API() ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())

#define MI_FB_VIDEO_DEVICE(pstDevice) CAM_OS_CONTAINER_OF(pstDevice, MI_FB_VIDEO_PathDevice_t, stDevice)

typedef struct
{
    MI_U8            u8GwinId;
    MI_RGN_ChnPort_t stChnPort;
    CamOsAtomic_t    stVideoPathDoneflag;
    CamOsCondition_t stWaitVideoPathDone;
} MI_FB_VIDEO_RgnData_t;

typedef struct MI_FB_VIDEO_PathDevice_s
{
    MI_FB_IMPL_Device_t   stDevice;
    MI_FB_VIDEO_RgnData_t stRgnData;
    mi_rgn_BufInfo_t      stBufInfo;
    MI_RGN_ChnPortParam_t stChnPortPara;
} MI_FB_VIDEO_PathDevice_t;

typedef struct MI_FB_VIDEO_Manger_s
{
    MI_BOOL               bInitialized;
    mi_rgn_WindowManger_t stRgnWinManger;
} MI_FB_VIDEO_Manger_t;

static MI_FB_VIDEO_Manger_t g_stManger;

static mi_rgn_BufFmt_e _MI_FB_VIDEO_ConvertToRgnPixFmt(MI_FB_ColorFmt_e eClrFmt)
{
    switch (eClrFmt)
    {
        case E_MI_FB_COLOR_FMT_ARGB1555:
            return E_MI_RGN_BUF_FMT_ARGB1555;
        case E_MI_FB_COLOR_FMT_ARGB4444:
            return E_MI_RGN_BUF_FMT_ARGB4444;
        case E_MI_FB_COLOR_FMT_I2:
            return E_MI_RGN_BUF_FMT_2BPP;
        case E_MI_FB_COLOR_FMT_I4:
            return E_MI_RGN_BUF_FMT_4BPP;
        case E_MI_FB_COLOR_FMT_I8:
            return E_MI_RGN_BUF_FMT_8BPP;
        case E_MI_FB_COLOR_FMT_RGB565:
            return E_MI_RGN_BUF_FMT_RGB565;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            return E_MI_RGN_BUF_FMT_ARGB8888;
        default:
            return E_MI_RGN_BUF_FMT_MAX;
    }
}

static MI_S32 _MI_FB_VIDEO_PathGetInstance(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (g_stManger.bInitialized)
    {
        return MI_SUCCESS;
    }
    s32Ret = MI_RGN_API()->fpGetWinInstance(&g_stManger.stRgnWinManger);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(80, "get video path instance failed\n");
        return s32Ret;
    }
    g_stManger.bInitialized = TRUE;
    return MI_SUCCESS;
}

static void _MI_FB_VIDEO_PathClearInstance(void)
{
    if (!g_stManger.bInitialized)
    {
        return;
    }
    CamOsMemset(&g_stManger.stRgnWinManger, 0, sizeof(mi_rgn_WindowManger_t));
    g_stManger.bInitialized = FALSE;
}

static MI_S32 _MI_FB_VIDEO_UpdateHwCap(MI_RGN_ChnPort_t *pstChnPort, MI_FB_IMPL_HwCap_t *pstHwCap)
{
    MI_S32                        s32Ret = MI_SUCCESS;
    mi_rgn_DrvModTypeCapability_t stModTypeCap;

    pstHwCap->u16XPosAlign   = 1;
    pstHwCap->u16YPosAlign   = 1;
    pstHwCap->u16WidthAlign  = 1;
    pstHwCap->u16HeightAlign = 1;
    pstHwCap->u16PitchAlign  = 1;
    if (!g_stManger.stRgnWinManger.fpGetModTypeCapability)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    s32Ret = g_stManger.stRgnWinManger.fpGetModTypeCapability(pstChnPort, &stModTypeCap);
    if (s32Ret != MI_SUCCESS || !stModTypeCap.u8GopWidthAlign || !stModTypeCap.u8GopHeightAlign || !stModTypeCap.u8GopStrideAlign)
    {
        DBG_ERR(__LINE__, "[fb_video] get capability of module %d failed\n", pstChnPort->eModId);
        return MI_ERR_FB_NOT_SUPPORT;
    }
    pstHwCap->u16XPosAlign   = stModTypeCap.u8GopXPosAlign;
    pstHwCap->u16YPosAlign   = stModTypeCap.u8GopYPosAlign;
    pstHwCap->u16WidthAlign  = stModTypeCap.u8GopWidthAlign;
    pstHwCap->u16HeightAlign = stModTypeCap.u8GopHeightAlign;
    pstHwCap->u16PitchAlign  = stModTypeCap.u8GopStrideAlign;
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_VIDEO_ConfigDevice(MI_FB_IMPL_Device_t *pstDevice, cJSON *pJson)
{
    MI_U8                     u8BufCnt           = 0;
    MI_U32                    u32SmemLen         = 0;
    cJSON *                   pJsonChnPort       = NULL;
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = NULL;
    MI_FB_FixScreenInfo_t *   pstFixScreenInfo   = &pstDevice->stFixScreenInfo;
    MI_U16                    u16Bpp             = 0;

    pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);
    pJsonChnPort       = MI_COMMON_CJSON_GetObjectItem(pJson, "fb_buf_id_path");
    if (pJsonChnPort)
    {
        pstVideoPathDevice->stRgnData.u8GwinId            = MI_FB_GET_JSON_INT(pJsonChnPort, "fb_gwin_id", 7);
        pstVideoPathDevice->stRgnData.stChnPort.eModId    = MI_FB_GET_JSON_INT(pJsonChnPort, "fb_mod", E_MI_MODULE_ID_SCL);
        pstVideoPathDevice->stRgnData.stChnPort.s32DevId  = MI_FB_GET_JSON_INT(pJsonChnPort, "fb_dev", 1);
        pstVideoPathDevice->stRgnData.stChnPort.s32ChnId  = MI_FB_GET_JSON_INT(pJsonChnPort, "fb_chn", 0);
        pstVideoPathDevice->stRgnData.stChnPort.s32PortId = MI_FB_GET_JSON_INT(pJsonChnPort, "fb_port", 0);
    }
    pstDevice->ePixelFmt = MI_FB_GET_JSON_INT(pJson, "fb_hwwin_format", E_MI_FB_COLOR_FMT_ARGB1555);
    u16Bpp               = MI_FB_GET_BPP(pstDevice->ePixelFmt);
    if (u16Bpp == MI_FB_INVALID_BPP)
    {
        DBG_ERR(139, "Invalid colorfmt");
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    pstDevice->stRect.u16Width  = MI_FB_GET_JSON_INT(pJson, "fb_width", 1920);
    pstDevice->stRect.u16Height = MI_FB_GET_JSON_INT(pJson, "fb_height", 1080);
    pstDevice->u32ScreenWidth   = MI_FB_GET_JSON_INT(pJson, "fb_timing_width", 1920);
    pstDevice->u32ScreenHeight  = MI_FB_GET_JSON_INT(pJson, "fb_timing_height", 1080);
    u8BufCnt                    = MI_FB_GET_JSON_INT(pJson, "fb_buf_cnt", 3);
    u32SmemLen                  = (pstDevice->stRect.u16Width * pstDevice->stRect.u16Height * u16Bpp * u8BufCnt) >> 3;
    if (u32SmemLen == 0)
    {
        DBG_ERR(150, "[fb_video] Smem length cal zero, please check config.json");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstFixScreenInfo->u32SmemLen = u32SmemLen;
    pstDevice->u32MemLen         = u32SmemLen;
    _MI_FB_VIDEO_UpdateHwCap(&pstVideoPathDevice->stRgnData.stChnPort, &pstDevice->stHwCap);
    return MI_SUCCESS;
}

static void _MI_FB_VIDEO_PathNotifyDone(void *pPrivateData)
{
    MI_FB_VIDEO_RgnData_t *pstRgnData = (MI_FB_VIDEO_RgnData_t *)pPrivateData;

    CamOsAtomicSet(&pstRgnData->stVideoPathDoneflag, TRUE);
    CamOsConditionWakeUpAll(&pstRgnData->stWaitVideoPathDone);
}

static MI_S32 _MI_FB_VIDEO_PathUpdate(MI_FB_VIDEO_RgnData_t *pstRgnData, MI_RGN_ChnPortParam_t *pstChnPortPara, mi_rgn_BufInfo_t *pstBufInfo)
{
    if (!g_stManger.stRgnWinManger.fpUpdateFbInfo)
    {
        DBG_ERR(173, "[fb_video] fpUpdateFbInfo is null\n");
        return MI_ERR_FB_NOT_SUPPORT;
    }
    g_stManger.stRgnWinManger.fpUpdateFbInfo(pstRgnData->u8GwinId, &pstRgnData->stChnPort, pstChnPortPara, pstBufInfo);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_VIDEO_SetColorKey(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_ColorKey_t *pstClrKey)
{
    MI_U8                     u8R = 0, u8G = 0, u8B = 0;
    MI_U32                    u32FullClr         = 0;
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = NULL;
    MI_RGN_ChnPort_t *        pstChnPort         = NULL;

    pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);
    pstChnPort         = &pstVideoPathDevice->stRgnData.stChnPort;
    u8R                = pstClrKey->u8Red;
    u8G                = pstClrKey->u8Green;
    u8B                = pstClrKey->u8Blue;
    u32FullClr         = MI_FB_CLR_OPAQUE | (u8R << 16) | (u8G << 8) | u8B;
    if (!g_stManger.stRgnWinManger.fpSetColorKey)
    {
        DBG_ERR(198, "[fb_video] fpSetColorKey is null\n");
        return MI_ERR_FB_NOT_SUPPORT;
    }
    g_stManger.stRgnWinManger.fpSetColorKey(pstChnPort, pstClrKey->bKeyEnable, u32FullClr);
    return MI_SUCCESS;
}

static void _MI_FB_VIDEO_EndTransaction(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = NULL;
    MI_FB_VIDEO_RgnData_t *   pstRgnData         = NULL;

    if (!pstDevice->bInitialized)
    {
        return;
    }
    pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);
    pstRgnData         = &pstVideoPathDevice->stRgnData;
    CamOsAtomicSet(&pstRgnData->stVideoPathDoneflag, FALSE);
    CamOsConditionTimedWait(&pstRgnData->stWaitVideoPathDone, CamOsAtomicRead(&pstRgnData->stVideoPathDoneflag), MI_FB_WAIT_DONE_MS);
}

static MI_S32 _MI_FB_VIDEO_SetAlpha(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);
    MI_RGN_ChnPortParam_t *   pstChnPortPara     = &pstVideoPathDevice->stChnPortPara;

    if (pstAlpha->u8AlphaMode & E_MI_FB_ALPHA_CHANNEL)
    {
        pstChnPortPara->stOsdChnPort.stOsdAlphaAttr.eAlphaMode                            = E_MI_RGN_PIXEL_ALPHA;
        pstChnPortPara->stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha = pstAlpha->u8Alpha0;
        pstChnPortPara->stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha = pstAlpha->u8Alpha1;
    }
    else
    {
        pstChnPortPara->stOsdChnPort.stOsdAlphaAttr.eAlphaMode                  = E_MI_RGN_CONSTANT_ALPHA;
        pstChnPortPara->stOsdChnPort.stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha = pstAlpha->u8GlobalAlpha;
    }
    return _MI_FB_VIDEO_PathUpdate(&pstVideoPathDevice->stRgnData, pstChnPortPara, &pstVideoPathDevice->stBufInfo);
}

static MI_S32 _MI_FB_VIDEO_SetShow(MI_FB_IMPL_Device_t *pstDevice, const MI_BOOL bShow)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);
    MI_RGN_ChnPortParam_t *   pstChnPortPara     = &pstVideoPathDevice->stChnPortPara;

    pstChnPortPara->bShow = bShow;
    return _MI_FB_VIDEO_PathUpdate(&pstVideoPathDevice->stRgnData, pstChnPortPara, &pstVideoPathDevice->stBufInfo);
}

static MI_S32 _MI_FB_VIDEO_SetWindow(MI_FB_IMPL_Device_t *pstDevice, MI_FB_Rectangle_t *pstWinRect, const MI_FB_IMPL_Buf_t *pstBuf)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);
    MI_RGN_ChnPortParam_t *   pstChnPortPara     = &pstVideoPathDevice->stChnPortPara;
    mi_rgn_BufInfo_t *        pstBufInfo         = &pstVideoPathDevice->stBufInfo;
    MI_U16                    u16Bpp             = 0;

    if (pstWinRect->u16Width < pstBuf->u32Width || pstWinRect->u16Height < pstBuf->u32Height)
    {
        DBG_ERR(267, "[fb_video] not support scaler up\n");
        return MI_ERR_FB_NOT_SUPPORT;
    }
    u16Bpp = MI_FB_GET_BPP(pstBuf->eColorFmt);
    if (u16Bpp == MI_FB_INVALID_BPP)
    {
        DBG_ERR(273, "Invalid colorfmt");
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    pstChnPortPara->stOsdChnPort.stPoint.s32X = pstWinRect->u16Xpos;
    pstChnPortPara->stOsdChnPort.stPoint.s32Y = pstWinRect->u16Ypos;
    pstBufInfo->eFmt                          = _MI_FB_VIDEO_ConvertToRgnPixFmt(pstBuf->eColorFmt);
    pstBufInfo->stSize.u32Width               = pstBuf->u32Width;
    pstBufInfo->stSize.u32Height              = pstBuf->u32Height;
    pstBufInfo->phyAddr                       = pstDevice->phyAddr + pstBuf->u32HotSpotY * pstBuf->u32Stride + ((pstBuf->u32HotSpotX * u16Bpp) >> 3);
    pstBufInfo->u32Stride                     = pstBuf->u32Stride;
    return _MI_FB_VIDEO_PathUpdate(&pstVideoPathDevice->stRgnData, pstChnPortPara, pstBufInfo);
}

static MI_S32 _MI_FB_VIDEO_DumpInfo(MI_FB_IMPL_Device_t *pstDevice, mi_sys_DebugHandle_t handle)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);
    MI_FB_VIDEO_RgnData_t *   pstRgnData         = &pstVideoPathDevice->stRgnData;
    MI_RGN_ChnPortParam_t *   pstChnPortPara     = &pstVideoPathDevice->stChnPortPara;
    mi_rgn_BufInfo_t *        pstBufInfo         = &pstVideoPathDevice->stBufInfo;

    handle.OnPrintOut(handle, "Path=[%d, %d, %d, %d]\n", pstRgnData->stChnPort.eModId, pstRgnData->stChnPort.s32DevId, pstRgnData->stChnPort.s32ChnId, pstRgnData->stChnPort.s32PortId);
    handle.OnPrintOut(handle, "Gwin ID=%d\n", pstRgnData->u8GwinId);
    handle.OnPrintOut(handle, "Buf Info ==>    Pos=[%d, %d]    Size=[%d, %d]    colorFmt=%d    Stride=%d    phyAddr=0x%llx\n", pstChnPortPara->stOsdChnPort.stPoint.s32X,
                      pstChnPortPara->stOsdChnPort.stPoint.s32Y, pstBufInfo->stSize.u32Width, pstBufInfo->stSize.u32Height, pstBufInfo->eFmt, pstBufInfo->u32Stride, pstBufInfo->phyAddr);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_VIDEO_Init(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);

    if (!g_stManger.stRgnWinManger.fpNotifyFbVsync)
    {
        DBG_ERR(322, "[fb_video] fpNotifyFbVsync is null\n");
        return MI_ERR_FB_NOT_SUPPORT;
    }
    MI_RGN_API()->fpAccessDevice();
    CamOsConditionInit(&pstVideoPathDevice->stRgnData.stWaitVideoPathDone);
    pstVideoPathDevice->stChnPortPara.bShow = pstDevice->bShown;
    if (pstDevice->stAlpha.u8AlphaMode & E_MI_FB_ALPHA_CHANNEL)
    {
        pstVideoPathDevice->stChnPortPara.stOsdChnPort.stOsdAlphaAttr.eAlphaMode = E_MI_RGN_PIXEL_ALPHA;
        if (pstDevice->ePixelFmt == E_MI_FB_COLOR_FMT_ARGB1555)
        {
            pstVideoPathDevice->stChnPortPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha = pstDevice->stAlpha.u8Alpha0;
            pstVideoPathDevice->stChnPortPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha = pstDevice->stAlpha.u8Alpha1;
        }
    }
    else
    {
        pstVideoPathDevice->stChnPortPara.stOsdChnPort.stOsdAlphaAttr.eAlphaMode                  = E_MI_RGN_CONSTANT_ALPHA;
        pstVideoPathDevice->stChnPortPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha = pstDevice->stAlpha.u8GlobalAlpha;
    }
    pstVideoPathDevice->stChnPortPara.stOsdChnPort.stPoint.s32X = pstDevice->stRect.u16Xpos;
    pstVideoPathDevice->stChnPortPara.stOsdChnPort.stPoint.s32Y = pstDevice->stRect.u16Ypos;
    g_stManger.stRgnWinManger.fpNotifyFbVsync(&pstVideoPathDevice->stRgnData.stChnPort, &pstVideoPathDevice->stRgnData, _MI_FB_VIDEO_PathNotifyDone);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_VIDEO_Deinit(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);

    if (!pstDevice->bInitialized)
    {
        return MI_SUCCESS;
    }
    if (!g_stManger.stRgnWinManger.fpNotifyFbVsync)
    {
        DBG_ERR(357, "[fb_video] fpNotifyFbVsync is null\n");
        return MI_ERR_FB_NOT_SUPPORT;
    }
    g_stManger.stRgnWinManger.fpNotifyFbVsync(&pstVideoPathDevice->stRgnData.stChnPort, NULL, NULL);
    if (!g_stManger.stRgnWinManger.fpClearFbInfo)
    {
        DBG_ERR(364, "[fb_video] fpClearFbInfo is null\n");
        return MI_ERR_FB_NOT_SUPPORT;
    }
    g_stManger.stRgnWinManger.fpClearFbInfo(pstVideoPathDevice->stRgnData.u8GwinId, &pstVideoPathDevice->stRgnData.stChnPort);
    CamOsConditionDeinit(&pstVideoPathDevice->stRgnData.stWaitVideoPathDone);
    MI_RGN_API()->fpLeaveDevice();
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_VIDEO_GetDeviceOps(MI_FB_IMPL_DeviceOps_t *pstDeviceOps)
{
    pstDeviceOps->fpConfig         = _MI_FB_VIDEO_ConfigDevice;
    pstDeviceOps->fpInit           = _MI_FB_VIDEO_Init;
    pstDeviceOps->fpDeinit         = _MI_FB_VIDEO_Deinit;
    pstDeviceOps->fpSetWindow      = _MI_FB_VIDEO_SetWindow;
    pstDeviceOps->fpSetAlpha       = _MI_FB_VIDEO_SetAlpha;
    pstDeviceOps->fpSetColorKey    = _MI_FB_VIDEO_SetColorKey;
    pstDeviceOps->fpSetShow        = _MI_FB_VIDEO_SetShow;
    pstDeviceOps->fpEndTransaction = _MI_FB_VIDEO_EndTransaction;
    pstDeviceOps->fpDumpPathInfo   = _MI_FB_VIDEO_DumpInfo;
    return MI_SUCCESS;
}

MI_FB_IMPL_Device_t *MI_FB_VIDEO_CreateDevice(void)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = NULL;

    pstVideoPathDevice = CamOsMemAlloc(sizeof(MI_FB_VIDEO_PathDevice_t));
    if (!pstVideoPathDevice)
    {
        return NULL;
    }
    CamOsMemset(pstVideoPathDevice, 0, sizeof(MI_FB_VIDEO_PathDevice_t));
    _MI_FB_VIDEO_PathGetInstance();
    _MI_FB_VIDEO_GetDeviceOps(&pstVideoPathDevice->stDevice.stDeviceOps);
    return &pstVideoPathDevice->stDevice;
}

MI_S32 MI_FB_VIDEO_DestroyDevice(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_FB_VIDEO_PathDevice_t *pstVideoPathDevice = MI_FB_VIDEO_DEVICE(pstDevice);

    CamOsMemRelease(pstVideoPathDevice);
    _MI_FB_VIDEO_PathClearInstance();
    return MI_SUCCESS;
}
