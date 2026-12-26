#include <linux/kernel.h>
#include <linux/math64.h>
#include <linux/string.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "hal_debug.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_disp.h"
#include "mi_debug_util.h"
#include "mi_disp_common.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "mi_sys_internal.h"

#define DISP_FILE_NAME_LEN      256
#define DISP_BUF_EXTRA_SIZE_MAX 0x1000000
#define DISP_PQ_FILE_SIZE_MAX   0x100000

#define DISP_INTF_BIT(intf) (1U << E_MI_DISP_INTF_##intf)
#define DISP_LCD_INTF                                                                                                          \
    (DISP_INTF_BIT(BT656) | DISP_INTF_BIT(BT1120) | DISP_INTF_BIT(LCD) | DISP_INTF_BIT(TTL) | DISP_INTF_BIT(MIPIDSI)           \
     | DISP_INTF_BIT(TTL_SPI_IF) | DISP_INTF_BIT(SRGB) | DISP_INTF_BIT(MCU) | DISP_INTF_BIT(MCU_NOFLM) | DISP_INTF_BIT(BT601)  \
     | DISP_INTF_BIT(BT1120_DDR) | DISP_INTF_BIT(LVDS) | DISP_INTF_BIT(LVDS1) | DISP_INTF_BIT(DUAL_LVDS) | DISP_INTF_BIT(MIPIDSI1))

#define DISP_PQ_LOAD_BIN     1
#define DISP_PQ_SRC_ID       2
#define DISP_PQ_PROCESS      3
#define DISP_PQ_LOAD_SETTING 4
#define DISP_PQ_FREE_BIN     5
#define DISP_PQ_BYPASS       6
#define DISP_PQ_INPUT_CFG    7

MI_DISP_IMPL_ModRefOpsParam_t **g_ppstDispModRefOpsParam;

static const char *const g_apcPixelName[] = {
    [E_MI_SYS_PIXEL_FRAME_YUV422_YUYV]              = "yuv422yuyv",
    [E_MI_SYS_PIXEL_FRAME_ARGB8888]                 = "argb8888",
    [E_MI_SYS_PIXEL_FRAME_ABGR8888]                 = "abgr8888",
    [E_MI_SYS_PIXEL_FRAME_BGRA8888]                 = "bgra8888",
    [E_MI_SYS_PIXEL_FRAME_RGB565]                   = "rgb565",
    [E_MI_SYS_PIXEL_FRAME_ARGB1555]                 = "argb1555",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422]       = "yuv422sp",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420]       = "yuv420sp",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21]  = "yuv420nv21",
    [E_MI_SYS_PIXEL_FRAME_YUV422_UYVY]              = "yuv422uyvy",
    [E_MI_SYS_PIXEL_FRAME_YUV422_YVYU]              = "yuv422yvyu",
    [E_MI_SYS_PIXEL_FRAME_YUV422_VYUY]              = "yuv422vyuy",
    [E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR]            = "yuv422p",
    [E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR]            = "yuv420p",
};

static const char *const g_apcCompressName[] = {
    [E_MI_SYS_COMPRESS_MODE_NONE]    = "none",
    [E_MI_SYS_COMPRESS_MODE_TO_6BIT] = "to6bit",
};

static const char *const g_apcInterfaceName[] = {
    [E_MI_DISP_INTF_CVBS]       = "CVBS",
    [E_MI_DISP_INTF_VGA]        = "VGA",
    [E_MI_DISP_INTF_BT656]      = "BT656",
    [E_MI_DISP_INTF_BT1120]     = "BT1120",
    [E_MI_DISP_INTF_HDMI]       = "HDMI",
    [E_MI_DISP_INTF_LCD]        = "LCD",
    [E_MI_DISP_INTF_TTL]        = "TTL",
    [E_MI_DISP_INTF_MIPIDSI]    = "MIPI_DSI",
    [E_MI_DISP_INTF_TTL_SPI_IF] = "TTL_SPI",
    [E_MI_DISP_INTF_SRGB]       = "SRGB",
    [E_MI_DISP_INTF_MCU]        = "MCU",
    [E_MI_DISP_INTF_MCU_NOFLM]  = "MCU_NOFLM",
    [E_MI_DISP_INTF_BT601]      = "BT601",
    [E_MI_DISP_INTF_BT1120_DDR] = "BT1120_DDR",
    [E_MI_DISP_INTF_LVDS]       = "LVDS",
    [E_MI_DISP_INTF_LVDS1]      = "LVDS1",
    [E_MI_DISP_INTF_DUAL_LVDS]  = "DUAL_LVDS",
    [E_MI_DISP_INTF_MIPIDSI1]   = "MIPI_DSI1",
};

static const char *const g_apcTimingName[] = {
    [E_MI_DISP_OUTPUT_PAL]            = "PAL",
    [E_MI_DISP_OUTPUT_NTSC]           = "NTSC",
    [E_MI_DISP_OUTPUT_480i60]         = "480I60",
    [E_MI_DISP_OUTPUT_576i50]         = "576I50",
    [E_MI_DISP_OUTPUT_480P60]         = "480P60",
    [E_MI_DISP_OUTPUT_576P50]         = "576P50",
    [E_MI_DISP_OUTPUT_720P50]         = "720P50",
    [E_MI_DISP_OUTPUT_720P60]         = "720P60",
    [E_MI_DISP_OUTPUT_1080P24]        = "1080P24",
    [E_MI_DISP_OUTPUT_1080P25]        = "1080P25",
    [E_MI_DISP_OUTPUT_1080P30]        = "1080P30",
    [E_MI_DISP_OUTPUT_1080I50]        = "1080I50",
    [E_MI_DISP_OUTPUT_1080I60]        = "1080I60",
    [E_MI_DISP_OUTPUT_1080P50]        = "1080P50",
    [E_MI_DISP_OUTPUT_1080P60]        = "1080P60",
    [E_MI_DISP_OUTPUT_640x480_60]     = "640x480P60",
    [E_MI_DISP_OUTPUT_800x600_60]     = "800x600P60",
    [E_MI_DISP_OUTPUT_1024x768_60]    = "1024x768P60",
    [E_MI_DISP_OUTPUT_1280x1024_60]   = "1280x1024P60",
    [E_MI_DISP_OUTPUT_1366x768_60]    = "1366x768P60",
    [E_MI_DISP_OUTPUT_1440x900_60]    = "1440x900P60",
    [E_MI_DISP_OUTPUT_1280x800_60]    = "1280x800P60",
    [E_MI_DISP_OUTPUT_1680x1050_60]   = "1680x1050P60",
    [E_MI_DISP_OUTPUT_1920x2160_30]   = "1920x2160P30",
    [E_MI_DISP_OUTPUT_1600x1200_60]   = "1600x1200P60",
    [E_MI_DISP_OUTPUT_1920x1200_60]   = "1920x1200P60",
    [E_MI_DISP_OUTPUT_2560x1440_30]   = "2560x1440P30",
    [E_MI_DISP_OUTPUT_2560x1440_50]   = "2560x1440@50",
    [E_MI_DISP_OUTPUT_2560x1440_60]   = "2560x1440@60",
    [E_MI_DISP_OUTPUT_2560x1600_60]   = "2560x1600P60",
    [E_MI_DISP_OUTPUT_3840x2160_25]   = "3840x2160@25",
    [E_MI_DISP_OUTPUT_3840x2160_30]   = "3840x2160P30",
    [E_MI_DISP_OUTPUT_3840x2160_60]   = "3840x2160P60",
    [E_MI_DISP_OUTPUT_1920x1080_5994] = "1920x1080P59.94",
    [E_MI_DISP_OUTPUT_1920x1080_2997] = "1920x1080P29.97",
    [E_MI_DISP_OUTPUT_1280x720_5994]  = "1280x720P59.94",
    [E_MI_DISP_OUTPUT_1280x720_2997]  = "1280x720P29.97",
    [E_MI_DISP_OUTPUT_3840x2160_2997] = "3840x2160@29.97",
    [E_MI_DISP_OUTPUT_720P24]         = "720P24",
    [E_MI_DISP_OUTPUT_720P25]         = "720P25",
    [E_MI_DISP_OUTPUT_720P30]         = "720P30",
    [E_MI_DISP_OUTPUT_1920x1080_2398] = "1920x1080@23.98",
    [E_MI_DISP_OUTPUt_3840x2160_24]   = "3840x2160@24",
    [E_MI_DISP_OUTPUT_848x480_60]     = "848x480@60",
    [E_MI_DISP_OUTPUT_1280x768_60]    = "1280x768@60",
    [E_MI_DISP_OUTPUT_1280x960_60]    = "1280x960@60",
    [E_MI_DISP_OUTPUT_1360x768_60]    = "1360x768@60",
    [E_MI_DISP_OUTPUT_1400x1050_60]   = "1400x1050@60",
    [E_MI_DISP_OUTPUT_1600x900_60]    = "1600x900@60",
    [E_MI_DISP_OUTPUT_1920x1440_60]   = "1920x1440@60",
    [E_MI_DISP_OUTPUT_USER]           = "user",
    [E_MI_DISP_OUTPUT_720I25]         = "720I25",
    [E_MI_DISP_OUTPUT_720I30]         = "720I30",
    [E_MI_DISP_OUTPUT_720I50]         = "720I50",
    [E_MI_DISP_OUTPUT_720I60]         = "720I60",
    [E_MI_DISP_OUTPUT_1080I25]        = "1080I25",
    [E_MI_DISP_OUTPUT_1080I30]        = "1080I30",
};

static const char *const g_apcRotateName[] = {
    [E_MI_DISP_ROTATE_NONE] = "0",
    [E_MI_DISP_ROTATE_90]   = "90",
    [E_MI_DISP_ROTATE_180]  = "180",
    [E_MI_DISP_ROTATE_270]  = "270",
};

static const char *const g_apcPortStatusName[] = {
    [E_MI_LAYER_INPUTPORT_STATUS_INVALID] = "invalid",
    [E_MI_LAYER_INPUTPORT_STATUS_PAUSE]   = "pause",
    [E_MI_LAYER_INPUTPORT_STATUS_RESUME]  = "resume",
    [E_MI_LAYER_INPUTPORT_STATUS_STEP]    = "step",
    [E_MI_LAYER_INPUTPORT_STATUS_REFRESH] = "refresh",
    [E_MI_LAYER_INPUTPORT_STATUS_SHOW]    = "show",
    [E_MI_LAYER_INPUTPORT_STATUS_HIDE]    = "hide",
};

static const char *const g_apcSyncModeName[] = {
    [E_MI_DISP_SYNC_MODE_INVALID]   = "Invalid",
    [E_MI_DISP_SYNC_MODE_CHECK_PTS] = "CheckPts",
    [E_MI_DISP_SYNC_MODE_FREE_RUN]  = "FreeRun",
};

static const char *_MI_DISP_DEBUG_Name(const char *const *apcName, MI_U32 u32Num, MI_U32 u32Val)
{
    return u32Val < u32Num && apcName[u32Val] ? apcName[u32Val] : "UNKNOWN";
}

#define DISP_NAME(names, val) _MI_DISP_DEBUG_Name(names, ARRAY_SIZE(names), val)

const char *MI_DISP_DEBUG_PixelName(MI_SYS_PixelFormat_e ePixel)
{
    return DISP_NAME(g_apcPixelName, ePixel);
}

const char *MI_DISP_DEBUG_CompressName(MI_SYS_CompressMode_e eMode)
{
    return DISP_NAME(g_apcCompressName, eMode);
}

void MI_DISP_DEBUG_PrintPerf(mi_sys_DebugHandle_t handle, const MI_DISP_IMPL_PerfStatInfo_t *pstPerf)
{
    MI_U64 u64Ms     = CamOsJiffiesToMs(pstPerf->u64CntJiffiesDiff);
    MI_U32 u32Div    = clamp_t(MI_U64, u64Ms, 1, U32_MAX);
    MI_U64 u64Fps100 = div_u64(pstPerf->u64CntDiff * 100000, u32Div);

    handle.OnPrintOut(handle, "%10lld/%lld", pstPerf->u64CntDiff, u64Ms);
    handle.OnPrintOut(handle, "%8d.%02d", (MI_U32)div_u64(u64Fps100, 100), (MI_U32)u64Fps100 % 100);
    handle.OnPrintOut(handle, "%7d/%7d", pstPerf->au32MaxIntervalUs[0], pstPerf->au32MinIntervalUs[0]);
}

static MI_DISP_IMPL_ModRefOps_t *_MI_DISP_DEBUG_GetOps(void)
{
    return &(*g_ppstDispModRefOpsParam)->stDispProcfsOps;
}

static MI_S32 _MI_DISP_DEBUG_OnDumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = _MI_DISP_DEBUG_GetOps()->GetDevRes(u8DevId);
    const MI_DISP_Csc_t *pstCsc;
    MI_U32 i;

    if (!pstDevRes)
    {
        return MI_ERR_DISP_INVALID_DEVID;
    }
    handle.OnPrintOut(handle, "----------------------------------------disp dev%d info----------------------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%10s%15s%15s%17s%7s%15s%10s\n", "EnableCnt", "IrqNum", "IrqCnt", "IrqCnt/Ms", "Ips", "MaxIv/MinIv", "BgColor");
    handle.OnPrintOut(handle, "%10d", pstDevRes->s32EnableCnt);
    handle.OnPrintOut(handle, "%15d", pstDevRes->stDevIrqInfo.u32IrqNum);
    handle.OnPrintOut(handle, "%15lld", pstDevRes->stDevIrqInfo.u64IrqCnt);
    MI_DISP_DEBUG_PrintPerf(handle, &pstDevRes->stPerfStatInfo);
    handle.OnPrintOut(handle, "%10x", pstDevRes->stPubAttr.u32BgColor);
    handle.OnPrintOut(handle, "\n");

    for (i = 0; i < ARRAY_SIZE(pstDevRes->astCscParam); i++)
    {
        if (!(pstDevRes->u32Interface & (1U << i)))
        {
            continue;
        }
        pstCsc = &pstDevRes->astCscParam[i];
        handle.OnPrintOut(handle, "%10s%20s%12s%12s%12s%12s%12s%12s%12s\n", "Interface", "DevTiming", "CscMatrix", "Luma", "Contrast", "Hue",
                          "Saturation", "Sharpness", "Gain");
        handle.OnPrintOut(handle, "%10s", DISP_NAME(g_apcInterfaceName, i));
        handle.OnPrintOut(handle, "%20s", DISP_NAME(g_apcTimingName, pstDevRes->stPubAttr.eIntfSync));
        handle.OnPrintOut(handle, "%12d%12d%12d%12d%12d%12d", pstCsc->eCscMatrix, pstCsc->u32Luma, pstCsc->u32Contrast, pstCsc->u32Hue,
                          pstCsc->u32Saturation, pstDevRes->au32Sharpness[i]);
        handle.OnPrintOut(handle, "%12d\n", pstDevRes->au32Gain[i]);
    }
    return MI_SUCCESS;
}

static void _MI_DISP_DEBUG_DumpLayer(mi_sys_DebugHandle_t handle, const MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    const MI_DISP_VideoLayerAttr_t *pstAttr = &pstLayerRes->stVideoLayerAttr;

    handle.OnPrintOut(handle, "----------------------------------------disp layer Info----------------------------------------\n");
    handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "LayerId", "BindedDevID", "LayerWidth", "LayerHeight");
    if (pstLayerRes->s32EnableCnt)
    {
        handle.OnPrintOut(handle, "%10d%15d%15d%15d\n", pstLayerRes->u32LayerId, pstLayerRes->u32BindDispId, pstAttr->stVidLayerSize.u16Width,
                          pstAttr->stVidLayerSize.u16Height);
    }
    handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s\n", "LayerId", "LayDispWidth", "LayDispHeight", "Toleration", "rotatemode");
    if (pstLayerRes->s32EnableCnt)
    {
        handle.OnPrintOut(handle, "%10d%15d%15d%15d%15s\n", pstLayerRes->u32LayerId, pstAttr->stVidLayerDispWin.u16Width,
                          pstAttr->stVidLayerDispWin.u16Height, pstLayerRes->u32Toleration,
                          DISP_NAME(g_apcRotateName, pstLayerRes->stRotateConfig.eRotateMode));
    }
}

static void _MI_DISP_DEBUG_DumpPortAttr(mi_sys_DebugHandle_t handle, const MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    const MI_DISP_InputPortAttr_t *pstAttr = &pstChnRes->stInputPortAttr;

    handle.OnPrintOut(handle, "%10d%10d%15s%10d%10d", pstChnRes->u8PortId, !!(pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE),
                      DISP_NAME(g_apcPortStatusName, pstChnRes->eStatus), pstAttr->u16SrcWidth, pstAttr->u16SrcHeight);
    handle.OnPrintOut(handle, "%10d%10d%10d%10d", pstChnRes->stCropWin.u16X, pstChnRes->stCropWin.u16Y, pstChnRes->stCropWin.u16Width,
                      pstChnRes->stCropWin.u16Height);
    handle.OnPrintOut(handle, "%10d%10d%10d%10d", pstAttr->stDispWin.u16X, pstAttr->stDispWin.u16Y, pstAttr->stDispWin.u16Width,
                      pstAttr->stDispWin.u16Height);
    handle.OnPrintOut(handle, "%10s\n", MI_DISP_DEBUG_CompressName(pstAttr->eDecompressMode));
}

static void _MI_DISP_DEBUG_DumpPortBuf(mi_sys_DebugHandle_t handle, const MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    const MI_DISP_IMPL_CheckBuffInfo_t *pstBuf = &pstChnRes->stDispCheckBuffInfo;

    handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d%15d", pstChnRes->u8PortId, pstBuf->u32InportRecvBufCnt, pstBuf->u32RecvBufWidth,
                      pstBuf->u32RecvBufHeight, pstBuf->u32ContentWidth, pstBuf->u32ContentHeight, pstBuf->u32RecvBufStride);
    handle.OnPrintOut(handle, "%15s%15s%15s\n", MI_DISP_DEBUG_PixelName(pstBuf->ePixFormat),
                      DISP_NAME(g_apcSyncModeName, pstChnRes->eSyncMode), MI_DISP_DEBUG_CompressName(pstBuf->eCompressMode));
}

static void _MI_DISP_DEBUG_DumpPortTask(mi_sys_DebugHandle_t handle, const MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    handle.OnPrintOut(handle, "%10d%20s%20s%15d", pstChnRes->u8PortId, pstChnRes->pstOnScreenTask ? "yes" : "no",
                      pstChnRes->pstFiredTask ? "yes" : "no", !!(pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_STOP));
    MI_DISP_DEBUG_PrintPerf(handle, &pstChnRes->stPerfStatInfo);
    handle.OnPrintOut(handle, "\n");
}

static void _MI_DISP_DEBUG_DumpPorts(mi_sys_DebugHandle_t handle, const MI_DISP_IMPL_LayerRes_t *pstLayerRes,
                                     void (*pfnDump)(mi_sys_DebugHandle_t, const MI_DISP_IMPL_InputChnRes_t *))
{
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnRes, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
    {
        if (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE)
        {
            pfnDump(handle, pstChnRes);
        }
    }
}

static MI_S32 _MI_DISP_DEBUG_OnDumpInputPortAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = _MI_DISP_DEBUG_GetOps()->GetDevRes(u8DevId);
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    struct CamOsListHead_t *pstNode;
    struct CamOsListHead_t *pstNext;

    if (!pstDevRes)
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    for (pstNode = pstDevRes->stBindedLayer.pNext; pstNode != &pstDevRes->stBindedLayer; pstNode = pstNext)
    {
        pstLayerRes = CAM_OS_CONTAINER_OF(pstNode, MI_DISP_IMPL_LayerRes_t, stLayerNode);
        CamOsTsemDown(&pstLayerRes->stLayerResSem);
        if (pstLayerRes->pstDevRes != pstDevRes)
        {
            CamOsTsemUp(&pstLayerRes->stLayerResSem);
            break;
        }
        pstNext = pstNode->pNext;
        _MI_DISP_DEBUG_DumpLayer(handle, pstLayerRes);

        handle.OnPrintOut(handle, "%10s%10s%15s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s\n", "PortId", "enable", "CurStatus", "src_w", "src_h",
                          "crop_x", "crop_y", "crop_w", "crop_h", "show_x", "show_y", "show_w", "show_h", "Decom");
        _MI_DISP_DEBUG_DumpPorts(handle, pstLayerRes, _MI_DISP_DEBUG_DumpPortAttr);

        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "PortId", "RecvBufCnt", "RecvBuf_W", "RecvBuf_H", "Content_W",
                          "Content_H", "RecvBufStride", "PixFmt", "syncmode", "RecvBufCom");
        _MI_DISP_DEBUG_DumpPorts(handle, pstLayerRes, _MI_DISP_DEBUG_DumpPortBuf);

        handle.OnPrintOut(handle, "%10s%20s%20s%15s%17s%7s%15s", "PortId", "OnScreenTask", "FiredTask", "bClearAllTask", "FinishCnt/Ms", "fps",
                          "MaxIv/MinIv");
        handle.OnPrintOut(handle, "\n");
        _MI_DISP_DEBUG_DumpPorts(handle, pstLayerRes, _MI_DISP_DEBUG_DumpPortTask);
        CamOsTsemUp(&pstLayerRes->stLayerResSem);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_OnDumpNothing(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_DISP_IMPL_InputChnRes_t *_MI_DISP_DEBUG_GetArgChn(MI_U8 **argv, MI_U32 *pu32Port)
{
    static const MI_U32 au32Max[] = {S32_MAX, S32_MAX};

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, pu32Port))
    {
        return NULL;
    }
    return _MI_DISP_DEBUG_GetOps()->GetChnRes(pu32Port[0], pu32Port[1]);
}

static void _MI_DISP_DEBUG_ClearPerf(MI_DISP_IMPL_PerfStatInfo_t *pstPerf, MI_U64 u64DurationSec)
{
    CamOsMemset(pstPerf, 0, sizeof(*pstPerf));
    pstPerf->u64StatDurationSec = u64DurationSec;
}

static MI_S32 _MI_DISP_DEBUG_DumpFrame(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Port[2];
    MI_DISP_IMPL_InputChnRes_t *pstChnRes = _MI_DISP_DEBUG_GetArgChn(argv, au32Port);
    const MI_SYS_FrameData_t *pstFrame;
    MI_SYS_BufInfo_t *pstBuf;
    MI_S32 s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
    char szFile[DISP_FILE_NAME_LEN];

    if (!pstChnRes)
    {
        return MI_ERR_DISP_INVALID_CHNID;
    }
    CamOsTsemDown(&pstChnRes->stChnResSem);
    if (!pstChnRes->pstOnScreenTask)
    {
        handle.OnPrintOut(handle, "layer %u port %u shows no frame\n", au32Port[0], au32Port[1]);
        s32Ret = MI_SUCCESS;
        goto out;
    }
    pstBuf = pstChnRes->pstOnScreenTask->pastInputPortBufInfo[0];
    if (!pstBuf || pstBuf->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        goto out;
    }
    if (!MI_DEBUG_CopyPath((char *)pstChnRes->pu8DumpFramePath, sizeof(pstChnRes->pu8DumpFramePath), (char *)argv[3]))
    {
        goto out;
    }
    pstFrame = &pstBuf->stFrameData;
    CamOsSnprintf(szFile, sizeof(szFile), "%s/dump_disp_layer%d_inport%d_size%u_%u_%s_frame%u.yuv", pstChnRes->pu8DumpFramePath,
                  pstChnRes->pstLayerRes->u32LayerId, pstChnRes->u16ChnId, pstFrame->u32Stride[0], pstFrame->u16Height,
                  MI_DISP_DEBUG_PixelName(pstFrame->ePixelFormat), pstChnRes->u32DumpFrameSeq++);
    _MI_DISP_DEBUG_GetOps()->DumpFrame(pstBuf, (MI_S8 *)szFile);
    s32Ret = MI_SUCCESS;

out:
    CamOsTsemUp(&pstChnRes->stChnResSem);
    return s32Ret;
}

static MI_S32 _MI_DISP_DEBUG_StopGetInBuff(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Port[2];
    MI_DISP_IMPL_InputChnRes_t *pstChnRes = _MI_DISP_DEBUG_GetArgChn(argv, au32Port);
    MI_DISP_IMPL_DevRes_t *pstDevRes      = _MI_DISP_DEBUG_GetOps()->GetDevRes(u8DevId);
    MI_BOOL bStop;

    if (!pstChnRes || !pstDevRes || !MI_DEBUG_ParseOnOff((char *)argv[3], &bStop))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    pstChnRes->bStopGetInBuf = bStop;
    if (!bStop)
    {
        _MI_DISP_DEBUG_GetOps()->SetWakeUpMcu(pstDevRes);
    }
    pstChnRes->bStopGetInMcu = bStop;
    _MI_DISP_DEBUG_ClearPerf(&pstChnRes->stPerfStatInfo, pstChnRes->stPerfStatInfo.u64StatDurationSec);
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_SetBgColor(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U32 u32DevId;
    MI_U32 u32Color;

    if (!MI_DEBUG_ParseNum((char *)argv[1], U8_MAX, &u32DevId) || !MI_DEBUG_ParseHex((char *)argv[2], U32_MAX, &u32Color))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    pstDevRes = _MI_DISP_DEBUG_GetOps()->GetDevRes(u32DevId);
    if (!pstDevRes || !pstDevRes->pDispDevObj)
    {
        return MI_ERR_DISP_INVALID_DEVID;
    }
    if (!_MI_DISP_DEBUG_GetOps()->SetBackGroundColor(pstDevRes->pDispDevObj, u32Color))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    pstDevRes->stPubAttr.u32BgColor = u32Color;
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_SetCsc(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]        = {U8_MAX, E_MI_DISP_CSC_MATRIX_NUM - 1, U32_MAX, U32_MAX, U32_MAX, U32_MAX, U32_MAX, U32_MAX};
    const MI_DISP_IMPL_ModRefOps_t *pstOps = _MI_DISP_DEBUG_GetOps();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_HdmiParam_t stHdmiParam;
    MI_DISP_CvbsParam_t stCvbsParam;
    MI_DISP_LcdParam_t stLcdParam;
    MI_DISP_VgaParam_t stVgaParam;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_Csc_t stCsc;
    MI_U32 u32DevId;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    u32DevId  = au32Val[0];
    pstDevRes = pstOps->GetDevRes(u32DevId);
    if (!pstDevRes)
    {
        return MI_ERR_DISP_INVALID_DEVID;
    }
    stCsc.eCscMatrix    = au32Val[1];
    stCsc.u32Contrast   = au32Val[2];
    stCsc.u32Hue        = au32Val[3];
    stCsc.u32Luma       = au32Val[4];
    stCsc.u32Saturation = au32Val[5];

    if (pstDevRes->u32Interface & DISP_INTF_BIT(HDMI))
    {
        s32Ret = pstOps->GetHdmiParam(u32DevId, &stHdmiParam);
        if (s32Ret)
        {
            return s32Ret;
        }
        stHdmiParam.stCsc        = stCsc;
        stHdmiParam.u32Sharpness = au32Val[6];
        s32Ret                   = pstOps->SetHdmiParam(u32DevId, &stHdmiParam);
    }
    if (!s32Ret && (pstDevRes->u32Interface & DISP_LCD_INTF))
    {
        stLcdParam.stCsc        = stCsc;
        stLcdParam.u32Sharpness = au32Val[6];
        s32Ret                  = pstOps->SetLcdParam(u32DevId, &stLcdParam);
    }
    if (!s32Ret && (pstDevRes->u32Interface & DISP_INTF_BIT(VGA)))
    {
        stVgaParam.stCsc        = stCsc;
        stVgaParam.u32Sharpness = au32Val[6];
        stVgaParam.u32Gain      = au32Val[7];
        s32Ret                  = pstOps->SetVgaParam(u32DevId, &stVgaParam);
    }
    if (!s32Ret && (pstDevRes->u32Interface & DISP_INTF_BIT(CVBS)))
    {
        stCvbsParam.stCsc        = stCsc;
        stCvbsParam.u32Sharpness = au32Val[6];
        s32Ret                   = pstOps->SetCvbsParam(u32DevId, &stCvbsParam);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DEBUG_SetColorTempInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {U8_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_DISP_ColorTemperature_t stTemp;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    stTemp.u16BlueOffset  = au32Val[1];
    stTemp.u16GreenOffset = au32Val[2];
    stTemp.u16RedOffset   = au32Val[3];
    stTemp.u16BlueColor   = au32Val[4];
    stTemp.u16GreenColor  = au32Val[5];
    stTemp.u16RedColor    = au32Val[6];
    return _MI_DISP_DEBUG_GetOps()->SetDeviceColorTempeture(au32Val[0], &stTemp);
}

static MI_S32 _MI_DISP_DEBUG_SetRotateMode(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {S32_MAX, E_MI_DISP_ROTATE_NUM - 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_DISP_RotateConfig_t stRotate;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    stRotate.eRotateMode = au32Val[1];
    return _MI_DISP_DEBUG_GetOps()->SetVideoLayerRotateMode(au32Val[0], &stRotate);
}

static MI_S32 _MI_DISP_DEBUG_SetInputPortCrop(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {S32_MAX, S32_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_DISP_VidWinRect_t stCrop;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    stCrop.u16X      = au32Val[2];
    stCrop.u16Y      = au32Val[3];
    stCrop.u16Width  = au32Val[4];
    stCrop.u16Height = au32Val[5];
    return _MI_DISP_DEBUG_GetOps()->SetInputPortCrop(au32Val[0], au32Val[1], &stCrop);
}

static MI_S32 _MI_DISP_DEBUG_HideInputPort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Port[2];

    return _MI_DISP_DEBUG_GetArgChn(argv, au32Port) ? _MI_DISP_DEBUG_GetOps()->SetInputPortHide(au32Port[0], au32Port[1])
                                                    : MI_ERR_DISP_INVALID_CHNID;
}

static MI_S32 _MI_DISP_DEBUG_ShowInputPort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Port[2];

    return _MI_DISP_DEBUG_GetArgChn(argv, au32Port) ? _MI_DISP_DEBUG_GetOps()->SetInputPortShow(au32Port[0], au32Port[1])
                                                    : MI_ERR_DISP_INVALID_CHNID;
}

static MI_S32 _MI_DISP_DEBUG_PauseInputPort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Port[2];
    MI_DISP_IMPL_InputChnRes_t *pstChnRes = _MI_DISP_DEBUG_GetArgChn(argv, au32Port);
    MI_S32 s32Ret;

    if (!pstChnRes)
    {
        return MI_ERR_DISP_INVALID_CHNID;
    }
    s32Ret = _MI_DISP_DEBUG_GetOps()->SetInputPortPause(au32Port[0], au32Port[1]);
    if (!s32Ret)
    {
        pstChnRes->bStopGetInMcu = TRUE;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DEBUG_ResumeInputPort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Port[2];
    MI_DISP_IMPL_InputChnRes_t *pstChnRes = _MI_DISP_DEBUG_GetArgChn(argv, au32Port);
    MI_DISP_IMPL_DevRes_t *pstDevRes      = _MI_DISP_DEBUG_GetOps()->GetDevRes(u8DevId);
    MI_S32 s32Ret;

    if (!pstChnRes || !pstDevRes)
    {
        return MI_ERR_DISP_INVALID_CHNID;
    }
    s32Ret = _MI_DISP_DEBUG_GetOps()->SetInputPortResume(au32Port[0], au32Port[1]);
    if (!s32Ret)
    {
        _MI_DISP_DEBUG_GetOps()->SetWakeUpMcu(pstDevRes);
        pstChnRes->bStopGetInMcu = FALSE;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DEBUG_StepInputPort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Port[2];

    return _MI_DISP_DEBUG_GetArgChn(argv, au32Port) ? _MI_DISP_DEBUG_GetOps()->SetInputPortStep(au32Port[0], au32Port[1])
                                                    : MI_ERR_DISP_INVALID_CHNID;
}

static void _MI_DISP_DEBUG_EnableAllPorts(MI_BOOL bEnable)
{
    const MI_DISP_IMPL_ModRefOps_t *pstOps = _MI_DISP_DEBUG_GetOps();
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U32 i, j;

    for (i = 0; i < (*g_ppstDispModRefOpsParam)->pstModRes->stCapabilityCfg.u32DeviceCnt; i++)
    {
        pstDevRes = pstOps->GetDevRes(i);
        for (j = 0; pstDevRes && j < ARRAY_SIZE(pstDevRes->apstInputChnRes); j++)
        {
            pstChnRes = pstDevRes->apstInputChnRes[j];
            if (!pstChnRes || !pstChnRes->pstLayerRes)
            {
                continue;
            }
            if (bEnable)
            {
                pstOps->SetInputPortEnable(pstDevRes, pstChnRes);
            }
            else
            {
                pstOps->SetInputPortDisable(pstDevRes, pstChnRes);
            }
        }
    }
}

static MI_S32 _MI_DISP_DEBUG_ClearInputPort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Port[2];
    MI_BOOL bDisable;

    if (!strcasecmp((char *)argv[1], "all"))
    {
        if (!MI_DEBUG_ParseOnOff((char *)argv[2], &bDisable))
        {
            return MI_ERR_DISP_ILLEGAL_PARAM;
        }
        _MI_DISP_DEBUG_EnableAllPorts(!bDisable);
        return MI_SUCCESS;
    }
    return _MI_DISP_DEBUG_GetArgChn(argv, au32Port) ? _MI_DISP_DEBUG_GetOps()->SetInputPortClear(au32Port[0], au32Port[1], FALSE)
                                                    : MI_ERR_DISP_INVALID_CHNID;
}

static MI_S32 _MI_DISP_DEBUG_TraceOnOff(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_MODPARAM_ModeInfo_t *pstParam = (*g_ppstDispModRefOpsParam)->pstModuleParam;
    MI_U32 u32Level;
    MI_S32 s32Layer;
    MI_U32 i;

    if (!MI_DEBUG_ParseInt((char *)argv[1], -1, ARRAY_SIZE(pstParam->au32LayerTraceLevel) - 1, &s32Layer)
        || !MI_DEBUG_ParseNum((char *)argv[2], U32_MAX, &u32Level))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    for (i = 0; i < ARRAY_SIZE(pstParam->au32LayerTraceLevel); i++)
    {
        if (s32Layer < 0 || i == s32Layer)
        {
            pstParam->au32LayerTraceLevel[i] = u32Level;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_SetDecompressMode(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_FrameBufExtraConfig_t stBufCfg = {0};
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U32 au32Port[2];
    MI_U32 u32Mode;

    pstChnRes = _MI_DISP_DEBUG_GetArgChn(argv, au32Port);
    if (!pstChnRes || !MI_DEBUG_ParseNum((char *)argv[3], E_MI_SYS_COMPRESS_MODE_BUTT - 1, &u32Mode))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    pstDevRes = pstChnRes->pstLayerRes->pstDevRes;
    if (!pstDevRes)
    {
        return MI_ERR_DISP_LAYER_NOT_BIND;
    }
    pstChnRes->stInputPortAttr.eDecompressMode = u32Mode;
    _MI_DISP_DEBUG_GetOps()->GetInputPortBufConfig(pstChnRes, &stBufCfg);
    return g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0, &stBufCfg);
}

static MI_DISP_IMPL_InputChnRes_t *_MI_DISP_DEBUG_NextPort(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_U32 *pu32Port)
{
    MI_DISP_IMPL_InputChnRes_t *pstNext = NULL;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnRes, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
    {
        if (pstChnRes->u8PortId >= *pu32Port && (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE)
            && (!pstNext || pstChnRes->u8PortId < pstNext->u8PortId))
        {
            pstNext = pstChnRes;
        }
    }
    if (pstNext)
    {
        *pu32Port = pstNext->u8PortId + 1;
    }
    return pstNext;
}

static MI_S32 _MI_DISP_DEBUG_SetBufExtraSize(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    const MI_DISP_IMPL_ModRes_t *pstModRes = (*g_ppstDispModRefOpsParam)->pstModRes;
    MI_SYS_FrameBufExtraConfig_t stBufCfg;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U16 u16ChnId;
    MI_U32 u32Size;
    MI_U32 u32Port;
    MI_U32 i;

    if (!MI_DEBUG_ParseNum((char *)argv[1], DISP_BUF_EXTRA_SIZE_MAX, &u32Size))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    (*g_ppstDispModRefOpsParam)->pstModuleParam->s32InBufExtraSize = u32Size;
    handle.OnPrintOut(handle, "BufExtraSize: %d\n", u32Size);

    for (i = 0; i < pstModRes->stCapabilityCfg.u32LayerCnt; i++)
    {
        pstLayerRes = pstModRes->apstLayerRes[i];
        u32Port     = 0;
        while (pstLayerRes)
        {
            CamOsTsemDown(&pstLayerRes->stLayerResSem);
            pstChnRes = pstLayerRes->pstDevRes ? _MI_DISP_DEBUG_NextPort(pstLayerRes, &u32Port) : NULL;
            if (!pstChnRes)
            {
                CamOsTsemUp(&pstLayerRes->stLayerResSem);
                break;
            }
            CamOsMemset(&stBufCfg, 0, sizeof(stBufCfg));
            _MI_DISP_DEBUG_GetOps()->GetInputPortBufConfig(pstChnRes, &stBufCfg);
            hDevSysHandle = pstLayerRes->pstDevRes->hDevSysHandle;
            u16ChnId      = pstChnRes->u16ChnId;
            CamOsTsemUp(&pstLayerRes->stLayerResSem);
            g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(hDevSysHandle, u16ChnId, 0, 0, &stBufCfg);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_SetStatDuration(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    const MI_DISP_IMPL_ModRes_t *pstModRes = (*g_ppstDispModRefOpsParam)->pstModRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes       = _MI_DISP_DEBUG_GetOps()->GetDevRes(u8DevId);
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_U32 u32Sec;
    MI_U32 i;

    if (!pstDevRes || !MI_DEBUG_ParseNum((char *)argv[1], U32_MAX, &u32Sec))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    _MI_DISP_DEBUG_ClearPerf(&pstDevRes->stPerfStatInfo, u32Sec);
    for (i = 0; i < pstModRes->stCapabilityCfg.u32LayerCnt; i++)
    {
        pstLayerRes = pstModRes->apstLayerRes[i];
        if (!pstLayerRes)
        {
            continue;
        }
        CamOsTsemDown(&pstLayerRes->stLayerResSem);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnRes, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
        {
            if (pstLayerRes->pstDevRes && (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
            {
                _MI_DISP_DEBUG_ClearPerf(&pstChnRes->stPerfStatInfo, u32Sec);
            }
        }
        CamOsTsemUp(&pstLayerRes->stLayerResSem);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_SetVideoLayerPriority(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]          = {S32_MAX, U32_MAX};
    const MI_DISP_IMPL_ModRefOps_t *pstOps = _MI_DISP_DEBUG_GetOps();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    pstLayerRes = pstOps->GetLayerRes(au32Val[0]);
    if (!pstLayerRes)
    {
        pstLayerRes = pstOps->CreatLayerRes(au32Val[0]);
    }
    if (!pstLayerRes)
    {
        return MI_ERR_DISP_INVALID_LAYERID;
    }
    if (pstLayerRes->s32BindCnt == 0)
    {
        s32Ret = pstOps->SetBindVideoLayer(au32Val[0], u8DevId);
        if (s32Ret)
        {
            return s32Ret;
        }
    }
    if (!pstOps->SetVideoLayerPriority(pstLayerRes->pVideoLayerObj, au32Val[1]))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "Layer: %d, Priority: %d\n", au32Val[0], au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_ShowPanelParam(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    if (pstDevRes->pstPanelInfo)
    {
        _MI_DISP_DEBUG_GetOps()->ShowPanelInfo(pstDevRes->pstPanelInfo);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_PqSet(MI_U32 u32DevId, MI_U32 u32Flags, void *pData, MI_U32 u32Size)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes  = _MI_DISP_DEBUG_GetOps()->GetDevRes(u32DevId);
    MI_DISP_IMPL_MhalPqConfig_t stCfg = {
        .u32PqFlags  = u32Flags,
        .u32DataSize = u32Size,
        .pData       = pData,
    };

    if (!pstDevRes)
    {
        return MI_ERR_DISP_INVALID_DEVID;
    }
    _MI_DISP_DEBUG_GetOps()->SetPqConfig(pstDevRes, &stCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_PqLoadBin(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_MhalPqConfig_t stCfg = {.u32PqFlags = DISP_PQ_LOAD_BIN};
    MI_S32 s32Ret                     = MI_ERR_DISP_ILLEGAL_PARAM;
    MI_S32 s32Size;
    CamFsFd fd;

    if (CamFsOpen(&fd, (char *)argv[1], CAM_FS_O_RDONLY, 0) != CAM_FS_OK)
    {
        handle.OnPrintOut(handle, "cannot open %s\n", argv[1]);
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    s32Size = CamFsSeek(fd, 0, CAM_FS_SEEK_END);
    CamFsSeek(fd, 0, CAM_FS_SEEK_SET);
    if (s32Size <= 0 || s32Size > DISP_PQ_FILE_SIZE_MAX)
    {
        handle.OnPrintOut(handle, "PQ file size: %d\n", s32Size);
        goto out;
    }
    stCfg.u32DataSize = s32Size;
    stCfg.pData       = CamOsMemAlloc(s32Size);
    if (!stCfg.pData)
    {
        s32Ret = MI_ERR_DISP_NO_MEM;
        goto out;
    }
    if (CamFsRead(fd, stCfg.pData, s32Size) == s32Size)
    {
        _MI_DISP_DEBUG_GetOps()->SetPqConfig(NULL, &stCfg);
        s32Ret = MI_SUCCESS;
    }
    CamOsMemRelease(stCfg.pData);

out:
    CamFsClose(fd);
    return s32Ret;
}

static MI_S32 _MI_DISP_DEBUG_PqFreeBin(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_MhalPqConfig_t stCfg = {.u32PqFlags = DISP_PQ_FREE_BIN};

    _MI_DISP_DEBUG_GetOps()->SetPqConfig(NULL, &stCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_PqBypass(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32DevId;

    if (!MI_DEBUG_ParseNum((char *)argv[1], U8_MAX, &u32DevId))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    return _MI_DISP_DEBUG_PqSet(u32DevId, DISP_PQ_BYPASS, &u32DevId, sizeof(u32DevId));
}

static MI_S32 _MI_DISP_DEBUG_PqSrcId(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {U16_MAX, U8_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_U32 u32Data;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    u32Data = au32Val[0] | au32Val[1] << 16;
    return _MI_DISP_DEBUG_PqSet(au32Val[1], DISP_PQ_SRC_ID, &u32Data, sizeof(u32Data));
}

static MI_S32 _MI_DISP_DEBUG_PqProcess(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, U8_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    return _MI_DISP_DEBUG_PqSet(au32Val[1], DISP_PQ_PROCESS, &au32Val[1], sizeof(au32Val[1]));
}

static MI_S32 _MI_DISP_DEBUG_PqLoadSetting(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Manual                  = strcasecmp((char *)argv[1], "manual") == 0;
    MI_DISP_IMPL_MhalPqConfig_t stCfg = {
        .u32PqFlags  = DISP_PQ_LOAD_SETTING,
        .u32DataSize = sizeof(u32Manual),
        .pData       = &u32Manual,
    };

    if (!u32Manual && strcasecmp((char *)argv[1], "auto"))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    _MI_DISP_DEBUG_GetOps()->SetPqConfig(NULL, &stCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_PqInputCfg(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const char *const apcType[] = {
        [E_MI_DISP_PQ_INPUT_NONE]         = "none",
        [E_MI_DISP_PQ_INPUT_GENERAL]      = "general",
        [E_MI_DISP_PQ_INPUT_HDMIRX]       = "hdmirx",
        [E_MI_DISP_PQ_INPUT_ONLINE_VIDEO] = "ov",
        [E_MI_DISP_PQ_INPUT_MULTI_MEDIA]  = "mm",
    };
    static const MI_U32 au32Max[] = {U16_MAX, U16_MAX, U8_MAX};
    MI_DISP_IMPL_MhalPqInputConfig_t stInput;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_U32 u32Type;

    for (u32Type = 0; u32Type < ARRAY_SIZE(apcType) && strcasecmp((char *)argv[1], apcType[u32Type]); u32Type++)
    {
    }
    if (u32Type == ARRAY_SIZE(apcType) || !MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    stInput.enType    = u32Type;
    stInput.u16Width  = au32Val[0];
    stInput.u16Height = au32Val[1];
    return _MI_DISP_DEBUG_PqSet(au32Val[2], DISP_PQ_INPUT_CFG, &stInput, sizeof(stInput));
}

static MI_S32 _MI_DISP_DEBUG_SetPq(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_DEBUG_Cmd_t astPqCmd[] = {
        {"loadbin", "[file]", 1, _MI_DISP_DEBUG_PqLoadBin},
        {"freebin", "", 0, _MI_DISP_DEBUG_PqFreeBin},
        {"bypass", "[dev]", 1, _MI_DISP_DEBUG_PqBypass},
        {"srcid", "[src id] [dev]", 2, _MI_DISP_DEBUG_PqSrcId},
        {"process", "[0/1] [dev]", 2, _MI_DISP_DEBUG_PqProcess},
        {"loadsetting", "[auto/manual]", 1, _MI_DISP_DEBUG_PqLoadSetting},
        {"inputcfg", "[none/general/hdmirx/ov/mm] [width] [height] [dev]", 4, _MI_DISP_DEBUG_PqInputCfg},
    };

    MI_DEBUG_RunCmd(astPqCmd, ARRAY_SIZE(astPqCmd), handle, u8DevId, argc - 1, &argv[1], pUsrData);
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_OnExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_DEBUG_Cmd_t astCmd[] = {
        {"dumpframe", "[layer] [port] [path]", 3, _MI_DISP_DEBUG_DumpFrame},
        {"stopgetbuff", "[layer] [port] [ON/OFF]", 3, _MI_DISP_DEBUG_StopGetInBuff},
        {"bgcolor", "[dev] [hex value]", 2, _MI_DISP_DEBUG_SetBgColor},
        {"csc", "[dev] [CscMatrix] [Contrast] [Hue] [Luma] [Saturation] [Sharpness] [Gain]", 8, _MI_DISP_DEBUG_SetCsc},
        {"colortemp", "[dev] [BlueOffset] [GreenOffset] [RedOffset] [BlueColor] [GreenColor] [RedColor]", 7, _MI_DISP_DEBUG_SetColorTempInfo},
        {"rotate", "[layer] [0/1/2/3]", 2, _MI_DISP_DEBUG_SetRotateMode},
        {"crop", "[layer] [port] [x] [y] [width] [height]", 6, _MI_DISP_DEBUG_SetInputPortCrop},
        {"hide", "[layer] [port]", 2, _MI_DISP_DEBUG_HideInputPort},
        {"show", "[layer] [port]", 2, _MI_DISP_DEBUG_ShowInputPort},
        {"pause", "[layer] [port]", 2, _MI_DISP_DEBUG_PauseInputPort},
        {"resume", "[layer] [port]", 2, _MI_DISP_DEBUG_ResumeInputPort},
        {"step", "[layer] [port]", 2, _MI_DISP_DEBUG_StepInputPort},
        {"clear", "[layer] [port], or all [1: disable all ports, 0: enable them]", 2, _MI_DISP_DEBUG_ClearInputPort},
        {"trace", "[layer, -1: all] [port mask]", 2, _MI_DISP_DEBUG_TraceOnOff},
        {"setdecompress", "[layer] [port] [mode]", 3, _MI_DISP_DEBUG_SetDecompressMode},
        {"setbufextra", "[size]", 1, _MI_DISP_DEBUG_SetBufExtraSize},
        {"setstatdut", "[seconds]", 1, _MI_DISP_DEBUG_SetStatDuration},
        {"setpriority", "[layer] [priority]", 2, _MI_DISP_DEBUG_SetVideoLayerPriority},
        {"showpnlparam", "", 0, _MI_DISP_DEBUG_ShowPanelParam},
        {"pq", "[loadbin/freebin/bypass/srcid/process/loadsetting/inputcfg] ...", 1, _MI_DISP_DEBUG_SetPq},
    };

    return MI_DEBUG_RunCmd(astCmd, ARRAY_SIZE(astCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stDispOps = {
    .OnDumpDevAttr       = _MI_DISP_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr   = _MI_DISP_DEBUG_OnDumpNothing,
    .OnDumpInputPortAttr = _MI_DISP_DEBUG_OnDumpInputPortAttr,
    .OnDumpOutPortAttr   = _MI_DISP_DEBUG_OnDumpNothing,
    .OnExecCmd           = _MI_DISP_DEBUG_OnExecCmd,
    .OnDbgHalInit        = HAL_DISP_DEBUG_Init,
    .OnDbgHalDeInit      = HAL_DISP_DEBUG_DeInit,
};

void MI_DEBUG_Disp_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_DISP, "disp", &g_stDispOps, (void ***)&g_ppstDispModRefOpsParam);
}

void MI_DEBUG_Disp_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_DISP);
    CamOsPrintf("mi disp debug deinit success\n");
}
