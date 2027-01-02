#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "cam_proc_wrapper.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "cam_device_wrapper.h"
#include "mi_fb_datatype.h"
#include "common/cjson.h"
#include "../fb/mi_fb_impl_datatype.h"
#include "mi_debug.h"

#define IS_ARG(arg, name) (CamOsStrncmp((char *)(arg), name, CamOsStrlen(name)) == 0)

static MI_S32 _MI_FB_Debug_ProcPrintHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_FB_DEBUG_ProcSetGlobalAlpha(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_FB_DEBUG_ProcMaskPandisplay(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_FB_DEBUG_ProcDumpCursorIcon(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_FB_DEBUG_ProcSetAlpha01(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_FB_DEBUG_ProcSetColorKey(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_FB_DEBUG_ProcSetShow(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_SYS_DRV_HANDLE g_miFbDeBugHandle;

MI_FB_IMPL_ModRefOpsParam_t **gp_stFbModRefDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astFbDbgFsCmds[7] = {
    {.pu8Cmd = "SHOW", .fpExecCmd = _MI_FB_DEBUG_ProcSetShow},
    {.pu8Cmd = "COLORKEY", .fpExecCmd = _MI_FB_DEBUG_ProcSetColorKey},
    {.pu8Cmd = "ALPHA01", .fpExecCmd = _MI_FB_DEBUG_ProcSetAlpha01},
    {.pu8Cmd = "DUMP_CURSOR", .fpExecCmd = _MI_FB_DEBUG_ProcDumpCursorIcon},
    {.pu8Cmd = "MASK_PAN", .fpExecCmd = _MI_FB_DEBUG_ProcMaskPandisplay},
    {.pu8Cmd = "GLOBAL_ALPHA", .fpExecCmd = _MI_FB_DEBUG_ProcSetGlobalAlpha},
    {.pu8Cmd = "HELP", .fpExecCmd = _MI_FB_Debug_ProcPrintHelp},
};

static void _MI_FB_DEBUG_ProcDumpModInfo(MI_SYS_DEBUG_HANDLE_t handle)
{
    handle.OnPrintOut(handle, "Frame buffer disp path: disable\n");
    handle.OnPrintOut(handle, "Frame buffer video path: disable\n");
    handle.OnPrintOut(handle, "\ndefault_reserved_mem_name: \"%s\"", (char *)(*gp_stFbModRefDbgParam)->pu8ReservedMemName);
}

#define FB_TITLE_WIDTH 92

#define FB_DEBUG_PRINT_TITLE(fill, fmt, args...)                                              \
    do                                                                                        \
    {                                                                                         \
        char __as8ShowStr[FB_TITLE_WIDTH + 2];                                                \
        int  __s32Len;                                                                        \
                                                                                              \
        CamOsMemset(__as8ShowStr, fill, FB_TITLE_WIDTH);                                      \
        __s32Len = CamOsSnprintf(__as8ShowStr, FB_TITLE_WIDTH - 2, fmt, ##args);              \
        if (__s32Len > 0 && __s32Len < FB_TITLE_WIDTH)                                        \
        {                                                                                     \
            __as8ShowStr[__s32Len]                                   = fill;                  \
            __as8ShowStr[(FB_TITLE_WIDTH - __s32Len) / 2 + __s32Len] = 0;                     \
            handle.OnPrintOut(handle, "\n%s%s\n", __as8ShowStr + __s32Len, __as8ShowStr);     \
        }                                                                                     \
    } while (0)

#define IS_ARG_ON(arg)  (IS_ARG(arg, "on") || IS_ARG(arg, "ON") || IS_ARG(arg, "1"))
#define IS_ARG_OFF(arg) (IS_ARG(arg, "off") || IS_ARG(arg, "OFF") || IS_ARG(arg, "0"))

static const char *_MI_FB_DEBUG_ClrFmt2String(MI_FB_ColorFmt_e eClrFmt)
{
    switch (eClrFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
            return "RGB565";
        case E_MI_FB_COLOR_FMT_ARGB4444:
            return "ARGB4444";
        case E_MI_FB_COLOR_FMT_I8:
            return "I8";
        case E_MI_FB_COLOR_FMT_ARGB8888:
            return "ARGB8888";
        case E_MI_FB_COLOR_FMT_ARGB1555:
            return "ARGB1555";
        case E_MI_FB_COLOR_FMT_YUV422:
            return "YUV422";
        default:
            return "COLORFORMAT_UNKNOW";
    }
}

static const char *_MI_FB_DEBUG_OutputClrSpace2String(MI_FB_OutputColorSpace_e eOutputClrSpace)
{
    switch (eOutputClrSpace)
    {
        case E_MI_FB_OUTPUT_RGB:
            return "RGB";
        case E_MI_FB_OUTPUT_YUV:
            return "YUV";
        default:
            return "COLORSPACE_UNKNOW";
    }
}

static MI_S32 _MI_FB_DEBUG_ProcDumpUiAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_FB_IMPL_Device_t *pstDevice)
{
    handle.OnPrintOut(handle, "Framebuffer id=%s\n", (char *)&pstDevice->stFixScreenInfo);
    handle.OnPrintOut(handle, "open count:%d\n", pstDevice->u32RefCnt);
    handle.OnPrintOut(handle, "fix.smem_start=0x%llx    fix.smem_length=%d\n", pstDevice->stFixScreenInfo.phySmemStart,
                      pstDevice->stFixScreenInfo.u32SmemLen);
    handle.OnPrintOut(handle, "fix.line_length=%d    colorFmt=%s\n", pstDevice->stFixScreenInfo.u32LineLength,
                      _MI_FB_DEBUG_ClrFmt2String(pstDevice->ePixelFmt));
    handle.OnPrintOut(handle, "xres=%d    yres=%d\n", pstDevice->stVarScreenInfo.u32Xres, pstDevice->stVarScreenInfo.u32Yres);
    handle.OnPrintOut(handle, "xres_virtual=%d    yres_virtual=%d\n", pstDevice->stVarScreenInfo.u32Xres_virtual,
                      pstDevice->stVarScreenInfo.u32Yres_virtual);
    handle.OnPrintOut(handle, "xoffset=%d    yoffset=%d\n", pstDevice->stVarScreenInfo.u32Xoffset, pstDevice->stVarScreenInfo.u32Yoffset);
    handle.OnPrintOut(handle, "Show=%s    Output Space=%s\n", pstDevice->bShown ? "TRUE" : "FALSE",
                      _MI_FB_DEBUG_OutputClrSpace2String(pstDevice->eOutputColorSpace));
    handle.OnPrintOut(handle, "ScreenLocation Info ==>    Pos=[%d, %d]    Size=[%d, %d]\n", pstDevice->stRect.u16Xpos, pstDevice->stRect.u16Ypos,
                      pstDevice->stRect.u16Width, pstDevice->stRect.u16Height);
    handle.OnPrintOut(handle, "Alpha Info ==>    Channel=%d    Invert=%d    PreMultiplied=%d    Plane=%d\n", pstDevice->stAlpha.u8AlphaMode & 1,
                      pstDevice->stAlpha.u8AlphaMode & 2, pstDevice->stAlpha.u8AlphaMode & 4, pstDevice->stAlpha.u8AlphaMode & 8);
    handle.OnPrintOut(handle, "                  GlobalAlphaValue=%#x    Alpha0=%#x    Aalpha1=%#x    PlaneAlpha=%#x\n",
                      pstDevice->stAlpha.u8GlobalAlpha, pstDevice->stAlpha.u8Alpha0, pstDevice->stAlpha.u8Alpha1, pstDevice->stAlpha.u16PlaneAlpha);
    handle.OnPrintOut(handle, "ColorKey Info ==>    Enable=%d    ColorKey Value=[%#x, %#x, %#x]", pstDevice->stClrKey.bKeyEnable,
                      pstDevice->stClrKey.u8Red, pstDevice->stClrKey.u8Green, pstDevice->stClrKey.u8Blue);
    FB_DEBUG_PRINT_TITLE('-', "[ Dump Gop Info ]");
    pstDevice->stDeviceOps.fpDumpPathInfo(pstDevice, handle);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_ProcDumpCursorAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_FB_IMPL_HwCursor_t *pstHwCursor)
{
    handle.OnPrintOut(handle, "Init=%d    Show=%s\n", pstHwCursor->bInitialized, pstHwCursor->bShown ? "TRUE" : "FALSE");
    handle.OnPrintOut(handle, "Icon Size=[%d, %d]\n", pstHwCursor->u16IconWidth, pstHwCursor->u16IconHeight);
    handle.OnPrintOut(handle, "Icon Pos=[%d, %d]    Hotspot=[%d, %d]\n", pstHwCursor->u16PositionX, pstHwCursor->u16PositionY,
                      pstHwCursor->u16HotSpotX, pstHwCursor->u16HotSpotY);
    handle.OnPrintOut(handle, "Alpha Info ==>    Channel=%d    Invert=%d    PreMultiplied=%d    Plane=%d\n", pstHwCursor->stAlpha.u8AlphaMode & 1,
                      pstHwCursor->stAlpha.u8AlphaMode & 2, pstHwCursor->stAlpha.u8AlphaMode & 4, pstHwCursor->stAlpha.u8AlphaMode & 8);
    handle.OnPrintOut(handle, "                  GlobalAlphaValue=%#x    Alpha0=%#x    Aalpha1=%#x    PlaneAlpha=%#x\n",
                      pstHwCursor->stAlpha.u8GlobalAlpha, pstHwCursor->stAlpha.u8Alpha0, pstHwCursor->stAlpha.u8Alpha1,
                      pstHwCursor->stAlpha.u16PlaneAlpha);
    handle.OnPrintOut(handle, "ColorKey Info ==>    Enable=%d    ColorKey Value=[%#x, %#x, %#x]", pstHwCursor->stClrKey.bKeyEnable,
                      pstHwCursor->stClrKey.u8Red, pstHwCursor->stClrKey.u8Green, pstHwCursor->stClrKey.u8Blue);
    FB_DEBUG_PRINT_TITLE('-', "[ Dump Gop Info ]");
    pstHwCursor->stHwCursorOps.fpDumpPathInfo(pstHwCursor, handle);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_PorcDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    FB_DEBUG_PRINT_TITLE('#', "[ Start dump fb ]");
    FB_DEBUG_PRINT_TITLE('=', "[ Start dump MI_FB module info ]");
    _MI_FB_DEBUG_ProcDumpModInfo(handle);
    FB_DEBUG_PRINT_TITLE('=', "[ End dump MI_FB module info ]");
    (*gp_stFbModRefDbgParam)->pGetDevice(u8DevId, &pstDevice);
    if (pstDevice)
    {
        FB_DEBUG_PRINT_TITLE('=', "[ FB %d ]", u8DevId);
        _MI_FB_DEBUG_ProcDumpUiAttr(handle, pstDevice);
        if (pstDevice->pstHwCursor)
        {
            FB_DEBUG_PRINT_TITLE('+', "[ CURSOR %d ]", u8DevId);
            _MI_FB_DEBUG_ProcDumpCursorAttr(handle, pstDevice->pstHwCursor);
        }
    }
    FB_DEBUG_PRINT_TITLE('#', "[ End dump fb ]");
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_ProcSetColorKey(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;
    MI_FB_ColorKey_t     stClrKey;
    MI_S32               s32Ret;

    if (argc != 6)
    {
        DBG_WRN(247, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    (*gp_stFbModRefDbgParam)->pGetDevice(u8DevId, &pstDevice);
    if (!pstDevice)
    {
        DBG_ERR(253, "[fb:%d] get device failed, invalid fb id.", u8DevId);
        return E_MI_ERR_ILLEGAL_PARAM;
    }
    CamOsMemset(&stClrKey, 0, sizeof(stClrKey));
    if (IS_ARG_ON(argv[2]))
    {
        stClrKey.bKeyEnable = TRUE;
        stClrKey.u8Red      = CamOsStrtoul((char *)argv[3], NULL, 16);
        stClrKey.u8Green    = CamOsStrtoul((char *)argv[4], NULL, 16);
        stClrKey.u8Blue     = CamOsStrtoul((char *)argv[5], NULL, 16);
    }
    else if (IS_ARG_OFF(argv[2]))
    {
        stClrKey.bKeyEnable = FALSE;
    }
    else
    {
        DBG_ERR(270, "[fb:%d] param [enable]: %s is invalid, should set on or off!", u8DevId, argv[3]);
        return E_MI_ERR_FAILED;
    }
    if (IS_ARG(argv[1], "GUI"))
    {
        s32Ret = pstDevice->stDeviceOps.fpSetColorKey(pstDevice, &stClrKey);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        CamOsMemcpy(&pstDevice->stClrKey, &stClrKey, sizeof(MI_FB_ColorKey_t));
    }
    else if (IS_ARG(argv[1], "CURSOR"))
    {
        if (!pstDevice->pstHwCursor)
        {
            DBG_ERR(285, "[fb:%d] not support cursor", u8DevId);
            return E_MI_ERR_NOT_SUPPORT;
        }
        s32Ret = pstDevice->pstHwCursor->stHwCursorOps.fpSetColorKey(pstDevice->pstHwCursor, &stClrKey);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        CamOsMemcpy(&pstDevice->pstHwCursor->stClrKey, &stClrKey, sizeof(MI_FB_ColorKey_t));
    }
    else
    {
        DBG_ERR(296, "[fb:%d] param [layer]: \"%s\" is invalid!", u8DevId, argv[1]);
        return E_MI_ERR_FAILED;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    handle.OnPrintOut(handle, "\n[fb:%d] set %s colorkey done\n", u8DevId, argv[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_ProcSetAlpha01(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;
    MI_FB_GlobalAlpha_t  stAlpha;
    MI_S32               s32Ret;

    if (argc != 4)
    {
        DBG_WRN(319, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    (*gp_stFbModRefDbgParam)->pGetDevice(u8DevId, &pstDevice);
    if (!pstDevice)
    {
        DBG_ERR(325, "[fb:%d] get device failed, invalid fb id.", u8DevId);
        return E_MI_ERR_ILLEGAL_PARAM;
    }
    if (IS_ARG(argv[1], "GUI"))
    {
        if (pstDevice->ePixelFmt != E_MI_FB_COLOR_FMT_ARGB1555)
        {
            DBG_ERR(333, "[fb:%d] Only set when colorfmt is ARGB1555", u8DevId);
            return E_MI_ERR_FAILED;
        }
        CamOsMemcpy(&stAlpha, &pstDevice->stAlpha, sizeof(MI_FB_GlobalAlpha_t));
        stAlpha.u8Alpha0 = CamOsStrtoul((char *)argv[2], NULL, 16);
        stAlpha.u8Alpha1 = CamOsStrtoul((char *)argv[3], NULL, 16);
        s32Ret = pstDevice->stDeviceOps.fpSetAlpha(pstDevice, &stAlpha);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        CamOsMemcpy(&pstDevice->stAlpha, &stAlpha, sizeof(MI_FB_GlobalAlpha_t));
    }
    else if (IS_ARG(argv[1], "CURSOR"))
    {
        if (!pstDevice->pstHwCursor)
        {
            DBG_ERR(349, "[fb:%d] not support cursor", u8DevId);
            return E_MI_ERR_NOT_SUPPORT;
        }
        if (pstDevice->pstHwCursor->ePixelFmt != E_MI_FB_COLOR_FMT_ARGB1555)
        {
            DBG_ERR(354, "[fb:%d] Only set when colorfmt is ARGB1555", u8DevId);
            return E_MI_ERR_FAILED;
        }
        CamOsMemcpy(&stAlpha, &pstDevice->pstHwCursor->stAlpha, sizeof(MI_FB_GlobalAlpha_t));
        stAlpha.u8Alpha0 = CamOsStrtoul((char *)argv[2], NULL, 16);
        stAlpha.u8Alpha1 = CamOsStrtoul((char *)argv[3], NULL, 16);
        s32Ret = pstDevice->pstHwCursor->stHwCursorOps.fpSetAlpha(pstDevice->pstHwCursor, &stAlpha);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        CamOsMemcpy(&pstDevice->pstHwCursor->stAlpha, &stAlpha, sizeof(MI_FB_GlobalAlpha_t));
    }
    else
    {
        DBG_ERR(368, "[fb:%d] param [layer]: \"%s\" is invalid!\n", u8DevId, argv[1]);
        return E_MI_ERR_FAILED;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    handle.OnPrintOut(handle, "\n[fb:%d] set %s alpha01 done\n", u8DevId, argv[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_ProcDumpCursorIcon(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *  pstDevice        = NULL;
    MI_U8 *                pu8FilePath[100] = {0};
    MI_FB_IMPL_HwCursor_t *pstHwCursor;
    MI_U32                 u32Bpp;

    if (argc != 2)
    {
        DBG_WRN(392, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    (*gp_stFbModRefDbgParam)->pGetDevice(u8DevId, &pstDevice);
    if (!pstDevice)
    {
        DBG_ERR(398, "[fb:%d] get device failed, invalid fb id.", u8DevId);
        return E_MI_ERR_ILLEGAL_PARAM;
    }
    pstHwCursor = pstDevice->pstHwCursor;
    if (!pstHwCursor || !pstHwCursor->bInitialized)
    {
        DBG_ERR(403, "[fb:%d] not support cursor or have not init cursor", u8DevId);
        return E_MI_ERR_NOT_SUPPORT;
    }
    switch (pstDevice->ePixelFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
        case E_MI_FB_COLOR_FMT_ARGB4444:
        case E_MI_FB_COLOR_FMT_ARGB1555:
        case E_MI_FB_COLOR_FMT_YUV422:
            u32Bpp = 2;
            break;
        case E_MI_FB_COLOR_FMT_I8:
            u32Bpp = 1;
            break;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            u32Bpp = 4;
            break;
        default:
            u32Bpp = 0xffff;
            break;
    }
    CamOsSprintf((char *)pu8FilePath, "%s/CursorIcon_width%d_currentBuf%d", argv[1], pstHwCursor->u16IconWidth * u32Bpp, pstHwCursor->u8DstbufIdx);
    if (pstHwCursor->virHwCursorVaddr[0])
    {
        MI_SYS_Proc_Debug_WriteFile((MI_U8 *)pu8FilePath, (MI_U8 *)pstHwCursor->virHwCursorVaddr[0], 0x20000, 0);
    }
    handle.OnPrintOut(handle, "\n[fb:%d] dump cursor %s done\n", u8DevId, (char *)pu8FilePath);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_ProcMaskPandisplay(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;
    MI_BOOL              bMask;

    if (argc != 2)
    {
        DBG_WRN(429, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    (*gp_stFbModRefDbgParam)->pGetDevice(u8DevId, &pstDevice);
    if (!pstDevice)
    {
        DBG_ERR(435, "[fb:%d] get device failed, invalid fb id.", u8DevId);
        return E_MI_ERR_ILLEGAL_PARAM;
    }
    if (IS_ARG_ON(argv[1]))
    {
        bMask = TRUE;
    }
    else if (IS_ARG_OFF(argv[1]))
    {
        bMask = FALSE;
    }
    else
    {
        DBG_ERR(448, "[fb:%d] param [enable]: %s is invalid!", u8DevId, argv[1]);
        return E_MI_ERR_FAILED;
    }
    pstDevice->bMaskPan = bMask;
    handle.OnPrintOut(handle, "\n[fb:%d] set mask FBIOPAN_DISPLAY done\n", u8DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_ProcSetGlobalAlpha(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;
    MI_FB_GlobalAlpha_t  stAlpha;
    MI_S32               s32Ret;

    if (argc != 3)
    {
        DBG_WRN(466, "The number of input parameters is %u!\n", argc);
        DBG_WRN(467, "Please enter again!\n");
        return E_MI_ERR_FAILED;
    }
    (*gp_stFbModRefDbgParam)->pGetDevice(u8DevId, &pstDevice);
    if (!pstDevice)
    {
        DBG_ERR(473, "[fb:%d] get device failed, invalid fb id.", u8DevId);
        return E_MI_ERR_ILLEGAL_PARAM;
    }
    if (IS_ARG(argv[1], "GUI"))
    {
        CamOsMemcpy(&stAlpha, &pstDevice->stAlpha, sizeof(MI_FB_GlobalAlpha_t));
        stAlpha.u8AlphaMode   = 0;
        stAlpha.u16PlaneAlpha = 0;
        stAlpha.u8GlobalAlpha = CamOsStrtoul((char *)argv[2], NULL, 16);
        s32Ret = pstDevice->stDeviceOps.fpSetAlpha(pstDevice, &stAlpha);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        CamOsMemcpy(&pstDevice->stAlpha, &stAlpha, sizeof(MI_FB_GlobalAlpha_t));
    }
    else if (IS_ARG(argv[1], "CURSOR"))
    {
        if (!pstDevice->pstHwCursor)
        {
            DBG_ERR(493, "[fb:%d] not support cursor", u8DevId);
            return E_MI_ERR_NOT_SUPPORT;
        }
        CamOsMemcpy(&stAlpha, &pstDevice->pstHwCursor->stAlpha, sizeof(MI_FB_GlobalAlpha_t));
        stAlpha.u8AlphaMode   = 0;
        stAlpha.u16PlaneAlpha = 0;
        stAlpha.u8GlobalAlpha = CamOsStrtoul((char *)argv[2], NULL, 16);
        s32Ret = pstDevice->pstHwCursor->stHwCursorOps.fpSetAlpha(pstDevice->pstHwCursor, &stAlpha);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        CamOsMemcpy(&pstDevice->pstHwCursor->stAlpha, &stAlpha, sizeof(MI_FB_GlobalAlpha_t));
    }
    else
    {
        DBG_ERR(508, "[fb:%d] param [layer]: \"%s\" is invalid!\n", u8DevId, argv[1]);
        return E_MI_ERR_FAILED;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    handle.OnPrintOut(handle, "\n[fb:%d] set %s GlobalAlpha done\n", u8DevId, argv[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_Debug_ProcPrintHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    FB_DEBUG_PRINT_TITLE('-', "MI_FB help msg");
    handle.OnPrintOut(handle, "| %-27s| %-60s|\n", "SHOW", "[Layer] [enable]");
    handle.OnPrintOut(handle, "| %-27s| %-60s|\n", "COLORKEY", "[Layer] [enable] [R] [G] [B]");
    handle.OnPrintOut(handle, "| %-27s| %-60s|\n", "ALPHA01", "[Layer] [alpha0] [alpha1]");
    handle.OnPrintOut(handle, "| %-27s| %-60s|\n", "DUMP_CURSOR", "[filePath]");
    handle.OnPrintOut(handle, "| %-27s| %-60s|\n", "MASK_PAN", "[enable]");
    handle.OnPrintOut(handle, "| %-27s| %-60s|", "GLOBAL_ALPHA", "[Layer] [GlobalAlpha]");
    FB_DEBUG_PRINT_TITLE('-', "MI_FB help end");
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_DEBUG_ProcSetShow(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;
    MI_BOOL              bShow;
    MI_S32               s32Ret;

    if (argc != 3)
    {
        DBG_WRN(179, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    (*gp_stFbModRefDbgParam)->pGetDevice(u8DevId, &pstDevice);
    if (!pstDevice)
    {
        DBG_ERR(185, "[fb:%d] get device failed, invalid fb id.", u8DevId);
        return E_MI_ERR_ILLEGAL_PARAM;
    }
    if (IS_ARG_ON(argv[2]))
    {
        bShow = TRUE;
    }
    else if (IS_ARG_OFF(argv[2]))
    {
        bShow = FALSE;
    }
    else
    {
        DBG_ERR(198, "[fb:%d] param [enable]: %s is invalid should set on or off!\n", u8DevId, argv[3]);
        return E_MI_ERR_FAILED;
    }
    if (IS_ARG(argv[1], "GUI"))
    {
        s32Ret = pstDevice->stDeviceOps.fpSetShow(pstDevice, bShow);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        pstDevice->bShown = bShow;
    }
    else if (IS_ARG(argv[1], "CURSOR"))
    {
        if (!pstDevice->pstHwCursor)
        {
            DBG_ERR(213, "[fb:%d] not support cursor", u8DevId);
            return E_MI_ERR_NOT_SUPPORT;
        }
        s32Ret = pstDevice->pstHwCursor->stHwCursorOps.fpSetShow(pstDevice->pstHwCursor, bShow);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        pstDevice->pstHwCursor->bShown = bShow;
    }
    else
    {
        DBG_ERR(224, "[fb:%d] param [layer]: %s is invalid should set on or off!\n", u8DevId, argv[1]);
        return E_MI_ERR_FAILED;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    handle.OnPrintOut(handle, "\n[fb:%d] set %s %s done\n", u8DevId, argv[1], bShow ? "show" : "hide");
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int i;

    for (i = 0; i < 7; i++)
    {
        if (g_astFbDbgFsCmds[i].fpExecCmd
            && !CamOsStrncmp((char *)argv[0], g_astFbDbgFsCmds[i].pu8Cmd, CamOsStrlen(g_astFbDbgFsCmds[i].pu8Cmd) + 1))
        {
            g_astFbDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            return MI_SUCCESS;
        }
    }
    DBG_ERR(566, "no parsed cmd\n");
    _MI_FB_Debug_ProcPrintHelp(handle, u8DevId, argc, argv, pUsrData);
    return MI_SUCCESS;
}

void MI_DEBUG_Fb_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pstProcfsOps;
    MI_S32                       s32Ret;

    pstProcfsOps = CamOsMemAlloc(sizeof(mi_sys_ModuleDevProcfsOps_t));
    if (!pstProcfsOps)
    {
        DBG_ERR(580, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pstProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pstProcfsOps->OnDumpDevAttr       = _MI_FB_DEBUG_PorcDumpDevAttr;
    pstProcfsOps->OnDumpChannelAttr   = NULL;
    pstProcfsOps->OnDumpInputPortAttr = NULL;
    pstProcfsOps->OnDumpOutPortAttr   = NULL;
    pstProcfsOps->OnExecCmd           = _MI_FB_Debug_OnExecCmd;

    s32Ret = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_FB, pstProcfsOps, (void ***)&gp_stFbModRefDbgParam);
    CamOsMemRelease(pstProcfsOps);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("RGN debug ops register fail\n");
    }
    else if (!gp_stFbModRefDbgParam)
    {
        CamOsPrintf("RGN debug Param set fail\n");
    }
    else
    {
        CamOsPrintf("mi FB debug init success\n");
    }
}

void MI_DEBUG_Fb_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_FB);
    CamOsPrintf("mi FB debug deinit success\n");
}
