#include "cam_os_wrapper.h"
#include "mi_debug_sys_proc.h"

static const char *const g_apszPixel[] = {
    [E_MI_SYS_PIXEL_FRAME_YUV422_YUYV]              = "YUV422YUYV",
    [E_MI_SYS_PIXEL_FRAME_ARGB8888]                 = "ARGB8888",
    [E_MI_SYS_PIXEL_FRAME_ABGR8888]                 = "ABGR8888",
    [E_MI_SYS_PIXEL_FRAME_BGRA8888]                 = "BGRA8888",
    [E_MI_SYS_PIXEL_FRAME_RGB565]                   = "RGB565",
    [E_MI_SYS_PIXEL_FRAME_ARGB1555]                 = "ARGB1555",
    [E_MI_SYS_PIXEL_FRAME_ARGB4444]                 = "ARGB4444",
    [E_MI_SYS_PIXEL_FRAME_I2]                       = "I2",
    [E_MI_SYS_PIXEL_FRAME_I4]                       = "I4",
    [E_MI_SYS_PIXEL_FRAME_I8]                       = "I8",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422]       = "YUV422SP",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420]       = "YUV420SP",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21]  = "NV21",
    [E_MI_SYS_PIXEL_FRAME_YUV_TILE_420]             = "TILE420",
    [E_MI_SYS_PIXEL_FRAME_YUV422_UYVY]              = "YUV422UYVY",
    [E_MI_SYS_PIXEL_FRAME_YUV422_YVYU]              = "YUV422YVYU",
    [E_MI_SYS_PIXEL_FRAME_YUV422_VYUY]              = "YUV422VYUY",
    [E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR]            = "YUV422P",
    [E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR]            = "YUV420P",
    [E_MI_SYS_PIXEL_FRAME_FBC_420]                  = "FBC420",
    [E_MI_SYS_PIXEL_FRAME_RGB888]                   = "RGB888",
    [E_MI_SYS_PIXEL_FRAME_BGR888]                   = "BGR888",
    [E_MI_SYS_PIXEL_FRAME_GRAY8]                    = "GRAY8",
    [E_MI_SYS_PIXEL_FRAME_RGB101010]                = "RGB101010",
    [E_MI_SYS_PIXEL_FRAME_RGB888_PLANAR]            = "RGB888P",
    [E_MI_SYS_PIXEL_FRAME_FORMAT_MAX]               = "MAX",
};

static const char *const g_apszBayer[] = {"RG", "GR", "BG", "GB", "R0", "G0", "B0", "G1", "G2", "I0", "G3", "I1", "MAX"};

static const char *const g_apszPrecision[] = {"8BPP", "10BPP", "12BPP", "14BPP", "16BPP", "MAX"};

const char *MI_SYS_Proc_Name(const char *const *apszName, MI_U32 u32Count, MI_U32 u32Value)
{
    if (u32Value >= u32Count || apszName[u32Value] == NULL)
    {
        return "ERROR";
    }
    return apszName[u32Value];
}

const char *MI_SYS_Proc_BayerName(MI_U32 eBayer)
{
    return DBG_NAME(g_apszBayer, eBayer);
}

const char *MI_SYS_Proc_PrecisionName(MI_U32 ePrecision)
{
    return DBG_NAME(g_apszPrecision, ePrecision);
}

const char *MI_SYS_Proc_PixelName(MI_U32 ePixel, char *pszBuf, MI_U32 u32Size)
{
    if (ePixel >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && ePixel < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        ePixel -= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE;
        CamOsSnprintf(pszBuf, u32Size, "%s_%s", MI_SYS_Proc_BayerName(ePixel % E_MI_SYS_PIXEL_BAYERID_MAX),
                      MI_SYS_Proc_PrecisionName(ePixel / E_MI_SYS_PIXEL_BAYERID_MAX));
        return pszBuf;
    }
    return DBG_NAME(g_apszPixel, ePixel);
}

const char *MI_SYS_Proc_BindName(MI_U32 u32BindMode)
{
    switch (u32BindMode)
    {
        case 1:
            return "Frame";
        case 4:
            return "Real";
        case 8:
            return "HWASYNC";
        case 16:
            return "Ring";
        default:
            return "ERROR";
    }
}
