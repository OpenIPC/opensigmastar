#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_fb.h"
#include "mi_debug_util.h"
#include "mi_fb_datatype.h"
#include "mi_fb_impl_datatype.h"
#include "mi_sys_internal.h"

#define FB_BANNER_WIDTH 92

MI_FB_IMPL_ModRefOpsParam_t **gp_stFbModRefDbgParam;

static MI_FB_IMPL_Device_t *_MI_FB_DEBUG_GetDevice(MI_U8 u8DevId)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    (*gp_stFbModRefDbgParam)->pGetDevice(u8DevId, &pstDevice);
    return pstDevice;
}

static MI_S32 _MI_FB_DEBUG_GetLayerDevice(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, const char *szLayer, MI_FB_IMPL_Device_t **ppstDevice)
{
    *ppstDevice = _MI_FB_DEBUG_GetDevice(u8DevId);
    if (!*ppstDevice)
    {
        handle.OnPrintOut(handle, "[fb:%d] get device failed, invalid fb id.\n", u8DevId);
        return MI_ERR_FB_INVALID_DEVID;
    }
    if (!strcmp(szLayer, "GUI"))
    {
        return MI_SUCCESS;
    }
    if (!strcmp(szLayer, "CURSOR"))
    {
        handle.OnPrintOut(handle, "[fb:%d] the CURSOR layer has no settings here\n", u8DevId);
        return MI_ERR_FB_NOT_SUPPORT;
    }
    handle.OnPrintOut(handle, "param [layer]: %s is invalid should set GUI or CURSOR!\n", szLayer);
    return MI_ERR_FB_ILLEGAL_PARAM;
}

static MI_S32 _MI_FB_DEBUG_SetShow(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice;
    MI_BOOL bShow;
    MI_S32 s32Ret = _MI_FB_DEBUG_GetLayerDevice(handle, u8DevId, (char *)argv[1], &pstDevice);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (!MI_DEBUG_ParseOnOff((char *)argv[2], &bShow))
    {
        return MI_ERR_FB_ILLEGAL_PARAM;
    }

    CamOsTsemDown(&pstDevice->stProcessSem);
    s32Ret = pstDevice->stDeviceOps.fpSetShow(pstDevice, bShow);
    if (s32Ret == MI_SUCCESS)
    {
        pstDevice->bShown = bShow;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    CamOsTsemUp(&pstDevice->stProcessSem);

    if (s32Ret == MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "\n[fb:%d] set %s %s done\n", u8DevId, argv[1], bShow ? "show" : "hide");
    }
    return s32Ret;
}

static MI_S32 _MI_FB_DEBUG_SetColorKey(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_ColorKey_t stClrKey = {0};
    MI_U32 u32Red, u32Green, u32Blue;
    MI_S32 s32Ret = _MI_FB_DEBUG_GetLayerDevice(handle, u8DevId, (char *)argv[1], &pstDevice);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (!MI_DEBUG_ParseOnOff((char *)argv[2], &stClrKey.bKeyEnable) || !MI_DEBUG_ParseHex((char *)argv[3], U8_MAX, &u32Red)
        || !MI_DEBUG_ParseHex((char *)argv[4], U8_MAX, &u32Green) || !MI_DEBUG_ParseHex((char *)argv[5], U8_MAX, &u32Blue))
    {
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    stClrKey.u8Red   = u32Red;
    stClrKey.u8Green = u32Green;
    stClrKey.u8Blue  = u32Blue;

    CamOsTsemDown(&pstDevice->stProcessSem);
    s32Ret = pstDevice->stDeviceOps.fpSetColorKey(pstDevice, &stClrKey);
    if (s32Ret == MI_SUCCESS)
    {
        pstDevice->stClrKey = stClrKey;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    CamOsTsemUp(&pstDevice->stProcessSem);

    if (s32Ret == MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "\n[fb:%d] set %s colorkey done\n", u8DevId, argv[1]);
    }
    return s32Ret;
}

static MI_S32 _MI_FB_DEBUG_ApplyAlpha(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_S32 s32Ret = pstDevice->stDeviceOps.fpSetAlpha(pstDevice, pstAlpha);

    if (s32Ret == MI_SUCCESS)
    {
        pstDevice->stAlpha = *pstAlpha;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    return s32Ret;
}

static MI_S32 _MI_FB_DEBUG_SetAlpha01(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_GlobalAlpha_t stAlpha;
    MI_U32 u32Alpha0, u32Alpha1;
    MI_S32 s32Ret = _MI_FB_DEBUG_GetLayerDevice(handle, u8DevId, (char *)argv[1], &pstDevice);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (!MI_DEBUG_ParseHex((char *)argv[2], U8_MAX, &u32Alpha0) || !MI_DEBUG_ParseHex((char *)argv[3], U8_MAX, &u32Alpha1))
    {
        return MI_ERR_FB_ILLEGAL_PARAM;
    }

    CamOsTsemDown(&pstDevice->stProcessSem);
    if (pstDevice->ePixelFmt != E_MI_FB_COLOR_FMT_ARGB1555)
    {
        CamOsTsemUp(&pstDevice->stProcessSem);
        handle.OnPrintOut(handle, "[fb:%d] Only set when colorfmt is ARGB1555\n", u8DevId);
        return MI_ERR_FB_NOT_SUPPORT;
    }
    stAlpha          = pstDevice->stAlpha;
    stAlpha.u8Alpha0 = u32Alpha0;
    stAlpha.u8Alpha1 = u32Alpha1;
    s32Ret           = _MI_FB_DEBUG_ApplyAlpha(pstDevice, &stAlpha);
    CamOsTsemUp(&pstDevice->stProcessSem);

    if (s32Ret == MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "\n[fb:%d] set %s alpha01 done\n", u8DevId, argv[1]);
    }
    return s32Ret;
}

static MI_S32 _MI_FB_DEBUG_SetGlobalAlpha(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_GlobalAlpha_t stAlpha;
    MI_U32 u32Alpha;
    MI_S32 s32Ret = _MI_FB_DEBUG_GetLayerDevice(handle, u8DevId, (char *)argv[1], &pstDevice);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (!MI_DEBUG_ParseHex((char *)argv[2], U8_MAX, &u32Alpha))
    {
        return MI_ERR_FB_ILLEGAL_PARAM;
    }

    CamOsTsemDown(&pstDevice->stProcessSem);
    stAlpha               = pstDevice->stAlpha;
    stAlpha.u8AlphaMode   = 0;
    stAlpha.u16PlaneAlpha = 0;
    stAlpha.u8GlobalAlpha = u32Alpha;
    s32Ret                = _MI_FB_DEBUG_ApplyAlpha(pstDevice, &stAlpha);
    CamOsTsemUp(&pstDevice->stProcessSem);

    if (s32Ret == MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "\n[fb:%d] set %s GlobalAlpha done\n", u8DevId, argv[1]);
    }
    return s32Ret;
}

static MI_S32 _MI_FB_DEBUG_MaskPandisplay(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = _MI_FB_DEBUG_GetDevice(u8DevId);

    if (!pstDevice)
    {
        return MI_ERR_FB_INVALID_DEVID;
    }
    if (!MI_DEBUG_ParseOnOff((char *)argv[1], &pstDevice->bMaskPan))
    {
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "\n[fb:%d] set mask FBIOPAN_DISPLAY done\n", u8DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_PrintHelp(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

static const MI_DEBUG_Cmd_t g_astFbDbgCmd[] = {
    {"SHOW", "[Layer] [enable]", 2, _MI_FB_DEBUG_SetShow},
    {"COLORKEY", "[Layer] [enable] [R] [G] [B]", 5, _MI_FB_DEBUG_SetColorKey},
    {"ALPHA01", "[Layer] [alpha0] [alpha1]", 3, _MI_FB_DEBUG_SetAlpha01},
    {"MASK_PAN", "[enable]", 1, _MI_FB_DEBUG_MaskPandisplay},
    {"GLOBAL_ALPHA", "[Layer] [GlobalAlpha]", 2, _MI_FB_DEBUG_SetGlobalAlpha},
    {"HELP", "", 0, _MI_FB_DEBUG_PrintHelp},
};

static MI_S32 _MI_FB_DEBUG_PrintHelp(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i;

    DBG_BANNER_WIDTH(handle, FB_BANNER_WIDTH, '-', "MI_FB help msg");
    for (i = 0; i < ARRAY_SIZE(g_astFbDbgCmd) - 1; i++)
    {
        handle.OnPrintOut(handle, "| %-27s| %-60s|\n", g_astFbDbgCmd[i].szName, g_astFbDbgCmd[i].szUsage);
    }
    DBG_BANNER_WIDTH(handle, FB_BANNER_WIDTH, '-', "MI_FB help end");
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_OnExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 *pu8Name;

    for (pu8Name = argc ? argv[0] : (MI_U8 *)""; *pu8Name; pu8Name++)
    {
        if (*pu8Name >= 'a' && *pu8Name <= 'z')
        {
            *pu8Name -= 'a' - 'A';
        }
    }
    return MI_DEBUG_RunCmd(g_astFbDbgCmd, ARRAY_SIZE(g_astFbDbgCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const char *_MI_FB_DEBUG_ColorFmtName(MI_FB_ColorFmt_e eColorFmt)
{
    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
            return "RGB565";
        case E_MI_FB_COLOR_FMT_ARGB4444:
            return "ARGB4444";
        case E_MI_FB_COLOR_FMT_ARGB8888:
            return "ARGB8888";
        case E_MI_FB_COLOR_FMT_ARGB1555:
            return "ARGB1555";
        case E_MI_FB_COLOR_FMT_YUV422:
            return "YUV422";
        case E_MI_FB_COLOR_FMT_I8:
            return "I8";
        case E_MI_FB_COLOR_FMT_I4:
            return "I4";
        case E_MI_FB_COLOR_FMT_I2:
            return "I2";
        default:
            return "COLORFORMAT_UNKNOW";
    }
}

static const char *_MI_FB_DEBUG_ColorSpaceName(MI_FB_OutputColorSpace_e eColorSpace)
{
    switch (eColorSpace)
    {
        case E_MI_FB_OUTPUT_RGB:
            return "RGB";
        case E_MI_FB_OUTPUT_YUV:
            return "YUV";
        default:
            return "COLORSPACE_UNKNOW";
    }
}

static void _MI_FB_DEBUG_DumpDevice(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_FB_IMPL_Device_t *pstDevice)
{
    const MI_FB_FixScreenInfo_t *pstFix = &pstDevice->stFixScreenInfo;
    const MI_FB_VarScreenInfo_t *pstVar = &pstDevice->stVarScreenInfo;
    const MI_FB_GlobalAlpha_t *pstAlpha = &pstDevice->stAlpha;

    DBG_BANNER_WIDTH(handle, FB_BANNER_WIDTH, '=', "[ FB %d ]", u8DevId);
    handle.OnPrintOut(handle, "Framebuffer id=%s\n", pstFix->u8Id);
    handle.OnPrintOut(handle, "open count:%d\n", pstDevice->u32RefCnt);
    handle.OnPrintOut(handle, "fix.smem_start=0x%llx    fix.smem_length=%d\n", pstFix->phySmemStart, pstFix->u32SmemLen);
    handle.OnPrintOut(handle, "fix.line_length=%d    colorFmt=%s\n", pstFix->u32LineLength, _MI_FB_DEBUG_ColorFmtName(pstDevice->ePixelFmt));
    handle.OnPrintOut(handle, "xres=%d    yres=%d\n", pstVar->u32Xres, pstVar->u32Yres);
    handle.OnPrintOut(handle, "xres_virtual=%d    yres_virtual=%d\n", pstVar->u32Xres_virtual, pstVar->u32Yres_virtual);
    handle.OnPrintOut(handle, "xoffset=%d    yoffset=%d\n", pstVar->u32Xoffset, pstVar->u32Yoffset);
    handle.OnPrintOut(handle, "Show=%s    Output Space=%s\n", pstDevice->bShown ? "TRUE" : "FALSE",
                      _MI_FB_DEBUG_ColorSpaceName(pstDevice->eOutputColorSpace));
    handle.OnPrintOut(handle, "ScreenLocation Info ==>    Pos=[%d, %d]    Size=[%d, %d]\n", pstDevice->stRect.u16Xpos,
                      pstDevice->stRect.u16Ypos, pstDevice->stRect.u16Width, pstDevice->stRect.u16Height);
    handle.OnPrintOut(handle, "Alpha Info ==>    Channel=%d    Invert=%d    PreMultiplied=%d    Plane=%d\n", pstAlpha->u8AlphaMode & 1,
                      pstAlpha->u8AlphaMode & 2, pstAlpha->u8AlphaMode & 4, pstAlpha->u8AlphaMode & 8);
    handle.OnPrintOut(handle, "                  GlobalAlphaValue=%#x    Alpha0=%#x    Aalpha1=%#x    PlaneAlpha=%#x\n",
                      pstAlpha->u8GlobalAlpha, pstAlpha->u8Alpha0, pstAlpha->u8Alpha1, pstAlpha->u16PlaneAlpha);
    handle.OnPrintOut(handle, "ColorKey Info ==>    Enable=%d    ColorKey Value=[%#x, %#x, %#x]", pstDevice->stClrKey.bKeyEnable,
                      pstDevice->stClrKey.u8Red, pstDevice->stClrKey.u8Green, pstDevice->stClrKey.u8Blue);
    DBG_BANNER_WIDTH(handle, FB_BANNER_WIDTH, '-', "[ Dump Gop Info ]");
    pstDevice->stDeviceOps.fpDumpPathInfo(pstDevice, handle);
}

static MI_S32 _MI_FB_DEBUG_OnDumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = _MI_FB_DEBUG_GetDevice(u8DevId);

    DBG_BANNER_WIDTH(handle, FB_BANNER_WIDTH, '#', "[ Start dump fb ]");
    DBG_BANNER_WIDTH(handle, FB_BANNER_WIDTH, '=', "[ Start dump MI_FB module info ]");
    handle.OnPrintOut(handle, "Frame buffer disp path: enable\n");
    handle.OnPrintOut(handle, "Frame buffer video path: enable\n");
    handle.OnPrintOut(handle, "\ndefault_reserved_mem_name: \"%s\"", (*gp_stFbModRefDbgParam)->pu8ReservedMemName);
    DBG_BANNER_WIDTH(handle, FB_BANNER_WIDTH, '=', "[ End dump MI_FB module info ]");
    if (pstDevice)
    {
        _MI_FB_DEBUG_DumpDevice(handle, u8DevId, pstDevice);
    }
    DBG_BANNER_WIDTH(handle, FB_BANNER_WIDTH, '#', "[ End dump fb ]");
    return MI_SUCCESS;
}

static const mi_sys_ModuleDevProcfsOps_t g_stFbOps = {
    .OnDumpDevAttr = _MI_FB_DEBUG_OnDumpDevAttr,
    .OnExecCmd     = _MI_FB_DEBUG_OnExecCmd,
};

void MI_DEBUG_Fb_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_FB, "FB", &g_stFbOps, (void ***)&gp_stFbModRefDbgParam);
}

void MI_DEBUG_Fb_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_FB);
    CamOsPrintf("mi FB debug deinit success\n");
}
