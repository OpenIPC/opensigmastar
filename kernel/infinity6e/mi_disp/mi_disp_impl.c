#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/jiffies.h>
#include <asm/uaccess.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_disp_datatype.h"
#include "mhal_disp_datatype.h"
#include "mhal_disp.h"
#include "mi_disp_datatype_internal.h"
#include "mi_disp_impl.h"

#define MI_DISP_DEV_NUM           1
#define MI_DISP_LAYER_NUM         1
#define MI_DISP_INPUTPORT_NUM     1
#define MI_DISP_DEV_CHN_NUM       1
#define MI_DISP_SUBLAYER_CHN      16
#define MI_DISP_DEV_PASS_NUM      1

#define DISP_SIDEBAND_TYPE_ROTATE 2

#define DISP_HAL_INTF_HDMI        0x000001
#define DISP_HAL_INTF_CVBS        0x000002
#define DISP_HAL_INTF_VGA         0x000004
#define DISP_HAL_INTF_YPBPR       0x000008
#define DISP_HAL_INTF_LCD         0x000010
#define DISP_HAL_INTF_TTL         0x010000
#define DISP_HAL_INTF_MIPIDSI     0x020000
#define DISP_HAL_INTF_BT656       0x040000
#define DISP_HAL_INTF_BT1120      0x100000

#define DISP_MAX(a, b)            (((a) > (b)) ? (a) : (b))
#define DISP_ABS_DIFF(a, b)       (((a) <= (b)) ? ((b) - (a)) : ((a) - (b)))
#define DISP_MIN(a, b)            (((a) < (b)) ? (a) : (b))
#define DISP_ALIGN2_UP(x)         (((x) + 1) / 2 * 2)
#define DISP_ALIGN2_DOWN(x)       ((x) / 2 * 2)

#define DISP_FUNC_ENTRY(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DISP_FUNC_EXIT(line)                MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", "")
#define DISP_FUNC_EXIT_MSG(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)
#define DISP_FUNC_EXIT_ERR(line, err)       MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m<<<%s[%d] ", "err:0x%X\n", err)

#define DISP_TRACE(line, fmt, args...) \
    do \
    { \
        if (gbDispDebugOn) \
        { \
            CamOsPrintf(KERN_DEBUG "[%s][%d]" fmt, __FUNCTION__, line, ##args); \
        } \
    } while (0)

#define DISP_CHECK_DEVID(line, devid) \
    ({ \
        int ret = 0; \
        if ((devid) < 0 || (devid) >= MI_DISP_DEV_NUM) \
        { \
            DBG_ERR(line, "Invild Display Dev:%d!!!\n", devid); \
            ret = 1; \
        } \
        ret; \
    })

#define DISP_CHECK_LAYERID(line, layerid) \
    ({ \
        int ret = 0; \
        if ((layerid) < 0 || (layerid) >= MI_DISP_LAYER_NUM) \
        { \
            DBG_ERR(line, "Invild Display Layer:%d!!!\n", layerid); \
            ret = 1; \
        } \
        ret; \
    })

#define DISP_CHECK_PORTID(line, portid) \
    ({ \
        int ret = 0; \
        if ((portid) < 0 || (portid) >= MI_DISP_INPUTPORT_NUM) \
        { \
            DBG_ERR(line, "Invild Input Port:%d!!!\n", portid); \
            ret = 1; \
        } \
        ret; \
    })

#define DISP_CHECK_POINTER(line, ptr) \
    ({ \
        int ret = 0; \
        if (!(ptr)) \
        { \
            DBG_ERR(line, "NULL pointer!!!\n"); \
            ret = 1; \
        } \
        ret; \
    })

#define DISP_GET_DEVRES(line, devid) \
    ({ \
        MI_DISP_DevRes_t *pstDevRes = NULL; \
        if (!DISP_CHECK_DEVID(line, devid)) \
        { \
            pstDevRes = &_stModRes.astDevRes[devid]; \
        } \
        else \
        { \
            DBG_ERR(line, "invalid devid:%d\n", devid); \
        } \
        pstDevRes; \
    })

#define DISP_GET_LAYERRES(line, layerid) \
    ({ \
        MI_DISP_LayerRes_t *pstLayerRes = NULL; \
        if (!DISP_CHECK_LAYERID(line, layerid)) \
        { \
            pstLayerRes = &_stModRes.astLayerRes[layerid]; \
        } \
        else \
        { \
            DBG_ERR(line, "invalid layerid:%d\n", layerid); \
        } \
        pstLayerRes; \
    })

#define DISP_GET_PORTRES(line, layerid, portid) \
    ({ \
        MI_DISP_PortRes_t *pstPortRes = NULL; \
        if (!DISP_CHECK_LAYERID(line, layerid) && !DISP_CHECK_PORTID(line, portid)) \
        { \
            pstPortRes = &_stModRes.astLayerRes[layerid].astPortRes[portid]; \
        } \
        else \
        { \
            DBG_ERR(line, "invalid layerid:%d portid:%d\n", layerid, portid); \
        } \
        pstPortRes; \
    })

#define DISP_DEV_SEM_OP(line, op, devid) \
    do \
    { \
        MI_DISP_DevRes_t *pstDevRes = DISP_GET_DEVRES(line, devid); \
        if (pstDevRes) \
        { \
            op(&pstDevRes->stDevResSem); \
        } \
        else \
        { \
            DBG_ERR(line, "invalid devid:%d\n", devid); \
        } \
    } while (0)

#define DISP_LAYER_SEM_OP(line, op, layerid) \
    do \
    { \
        MI_DISP_LayerRes_t *pstLayerRes = DISP_GET_LAYERRES(line, layerid); \
        if (pstLayerRes) \
        { \
            op(&pstLayerRes->stLayerResSem); \
        } \
        else \
        { \
            DBG_ERR(line, "invalid layerid:%d\n", layerid); \
        } \
    } while (0)

#define DISP_PORT_SEM_OP(line, op, layerid, portid) \
    do \
    { \
        MI_DISP_PortRes_t *pstPortRes = DISP_GET_PORTRES(line, layerid, portid); \
        if (pstPortRes) \
        { \
            op(&pstPortRes->stPortResSem); \
        } \
        else \
        { \
            DBG_ERR(line, "invalid layerid:%d portid:%d\n", layerid, portid); \
        } \
    } while (0)

#define DISP_LOCK_DEV(line, devid)              DISP_DEV_SEM_OP(line, CamOsTsemDown, devid)
#define DISP_UNLOCK_DEV(line, devid)            DISP_DEV_SEM_OP(line, CamOsTsemUp, devid)
#define DISP_LOCK_LAYER(line, layerid)          DISP_LAYER_SEM_OP(line, CamOsTsemDown, layerid)
#define DISP_UNLOCK_LAYER(line, layerid)        DISP_LAYER_SEM_OP(line, CamOsTsemUp, layerid)
#define DISP_LOCK_PORT(line, layerid, portid)   DISP_PORT_SEM_OP(line, CamOsTsemDown, layerid, portid)
#define DISP_UNLOCK_PORT(line, layerid, portid) DISP_PORT_SEM_OP(line, CamOsTsemUp, layerid, portid)

#define DISP_DEVCHN_TO_LAYER(line, devid, chn) \
    ({ \
        int layerid = 0; \
        if ((devid) == 0 && (chn) < MI_DISP_SUBLAYER_CHN) \
        { \
            layerid = 0; \
        } \
        else if ((devid) == 0 && (chn) == MI_DISP_SUBLAYER_CHN) \
        { \
            layerid = 1; \
        } \
        else if ((devid) == 1 && (chn) < MI_DISP_SUBLAYER_CHN) \
        { \
            layerid = 2; \
        } \
        else if ((devid) == 1 && (chn) == MI_DISP_SUBLAYER_CHN) \
        { \
            layerid = 3; \
        } \
        else \
        { \
            DBG_ERR(line, "invalid dev:%d chn:%d\n", devid, chn); \
        } \
        layerid; \
    })

#define DISP_CHN_TO_PORT(line, chn) \
    ({ \
        int portid = 0; \
        if ((chn) < MI_DISP_SUBLAYER_CHN) \
        { \
            portid = (chn); \
        } \
        else if ((chn) == MI_DISP_SUBLAYER_CHN) \
        { \
            portid = 0; \
        } \
        else \
        { \
            DBG_ERR(line, "invalid chn:%d\n", chn); \
        } \
        portid; \
    })

#define DISP_LAYERPORT_TO_CHN(line, layerid, portid) \
    ({ \
        int chnid = 0; \
        if (((layerid) == 0 || (layerid) == 2) && (portid) < MI_DISP_SUBLAYER_CHN) \
        { \
            chnid = (portid); \
        } \
        else if (((layerid) == 1 || (layerid) == 3) && (portid) == 0) \
        { \
            chnid = MI_DISP_SUBLAYER_CHN; \
        } \
        else \
        { \
            DBG_ERR(line, "invalid layer:%d port:%d\n", layerid, portid); \
        } \
        chnid; \
    })

#define DISP_CONV_INTF(line, intf) \
    ({ \
        MI_U32 u32HalInterface; \
        switch (intf) \
        { \
            case E_MI_DISP_INTF_HDMI: \
                u32HalInterface = DISP_HAL_INTF_HDMI; \
                break; \
            case E_MI_DISP_INTF_CVBS: \
                u32HalInterface = DISP_HAL_INTF_CVBS; \
                break; \
            case E_MI_DISP_INTF_VGA: \
                u32HalInterface = DISP_HAL_INTF_VGA; \
                break; \
            case E_MI_DISP_INTF_LCD: \
                u32HalInterface = DISP_HAL_INTF_LCD; \
                break; \
            case E_MI_DISP_INTF_YPBPR: \
                u32HalInterface = DISP_HAL_INTF_YPBPR; \
                break; \
            case E_MI_DISP_INTF_TTL: \
            case E_MI_DISP_INTF_TTL_SPI_IF: \
                u32HalInterface = DISP_HAL_INTF_TTL; \
                break; \
            case E_MI_DISP_INTF_MIPIDSI: \
                u32HalInterface = DISP_HAL_INTF_MIPIDSI; \
                break; \
            case E_MI_DISP_INTF_BT656: \
                u32HalInterface = DISP_HAL_INTF_BT656; \
                break; \
            case E_MI_DISP_INTF_BT1120: \
                u32HalInterface = DISP_HAL_INTF_BT1120; \
                break; \
            default: \
                u32HalInterface = DISP_HAL_INTF_HDMI; \
                DBG_ERR(line, "invalid intf:%d\n", intf); \
                break; \
        } \
        u32HalInterface; \
    })

#define DISP_CONV_PANEL_INTF(line, intf) \
    ({ \
        MAPI_PNL_INTF_TYPE eMapiIntfType; \
        switch (intf) \
        { \
            case E_MI_DISP_INTF_TTL: \
                eMapiIntfType = E_MAPI_PNL_INTF_TTL; \
                break; \
            case E_MI_DISP_INTF_MIPIDSI: \
                eMapiIntfType = E_MAPI_PNL_INTF_MIPI_DSI; \
                break; \
            case E_MI_DISP_INTF_TTL_SPI_IF: \
                eMapiIntfType = E_MAPI_PNL_INTF_TTL_SPI_IF; \
                break; \
            default: \
                eMapiIntfType = E_MAPI_PNL_INTF_DAC_P; \
                DBG_ERR(line, "invalid intf:%d\n", intf); \
                break; \
        } \
        eMapiIntfType; \
    })

#define DISP_CONV_TIMING(line, timing) \
    ({ \
        MHAL_DISP_DeviceTiming_e eHalDeviceTiming; \
        switch (timing) \
        { \
        case E_MI_DISP_OUTPUT_PAL: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_PAL; \
            break; \
        case E_MI_DISP_OUTPUT_NTSC: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_NTSC; \
            break; \
        case E_MI_DISP_OUTPUT_960H_PAL: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_960H_PAL; \
            break; \
        case E_MI_DISP_OUTPUT_960H_NTSC: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_960H_NTSC; \
            break; \
        case E_MI_DISP_OUTPUT_480i60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_PAL; \
            break; \
        case E_MI_DISP_OUTPUT_576i50: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_NTSC; \
            break; \
        case E_MI_DISP_OUTPUT_576P50: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_576P50; \
            break; \
        case E_MI_DISP_OUTPUT_720P50: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_720P50; \
            break; \
        case E_MI_DISP_OUTPUT_720P60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_720P60; \
            break; \
        case E_MI_DISP_OUTPUT_1080P24: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P24; \
            break; \
        case E_MI_DISP_OUTPUT_1080P25: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P25; \
            break; \
        case E_MI_DISP_OUTPUT_1080P30: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P30; \
            break; \
        case E_MI_DISP_OUTPUT_1080I50: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080I50; \
            break; \
        case E_MI_DISP_OUTPUT_1080P50: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P50; \
            break; \
        case E_MI_DISP_OUTPUT_1080P60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P60; \
            break; \
        case E_MI_DISP_OUTPUT_640x480_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_640x480_60; \
            break; \
        case E_MI_DISP_OUTPUT_800x600_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_800x600_60; \
            break; \
        case E_MI_DISP_OUTPUT_1024x768_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1024x768_60; \
            break; \
        case E_MI_DISP_OUTPUT_1280x1024_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1280x1024_60; \
            break; \
        case E_MI_DISP_OUTPUT_1366x768_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1366x768_60; \
            break; \
        case E_MI_DISP_OUTPUT_1440x900_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1440x900_60; \
            break; \
        case E_MI_DISP_OUTPUT_1280x800_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1280x800_60; \
            break; \
        case E_MI_DISP_OUTPUT_1680x1050_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1680x1050_60; \
            break; \
        case E_MI_DISP_OUTPUT_1920x2160_30: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1920x2160_30; \
            break; \
        case E_MI_DISP_OUTPUT_1600x1200_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1600x1200_60; \
            break; \
        case E_MI_DISP_OUTPUT_1920x1200_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1920x1200_60; \
            break; \
        case E_MI_DISP_OUTPUT_2560x1440_30: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_2560x1440_30; \
            break; \
        case E_MI_DISP_OUTPUT_2560x1600_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_2560x1600_60; \
            break; \
        case E_MI_DISP_OUTPUT_3840x2160_30: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_3840x2160_30; \
            break; \
        case E_MI_DISP_OUTPUT_3840x2160_60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_3840x2160_60; \
            break; \
        case E_MI_DISP_OUTPUT_480P60: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_480P60; \
            break; \
        case E_MI_DISP_OUTPUT_USER: \
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_USER; \
            break; \
            default: \
                eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P60; \
                DBG_ERR(line, "invalid timing:%d\n", timing); \
                break; \
        } \
        eHalDeviceTiming; \
    })

#define DISP_CONV_ROTATE(rotate) \
    ({ \
        MHAL_DISP_RorateMode_e eHalRotateMode; \
        switch (rotate) \
        { \
            case E_MI_DISP_ROTATE_NONE: \
                eHalRotateMode = E_MHAL_DISP_ROTATE_NONE; \
                break; \
            case E_MI_DISP_ROTATE_90: \
                eHalRotateMode = E_MHAL_DISP_ROTATE_90; \
                break; \
            case E_MI_DISP_ROTATE_180: \
                eHalRotateMode = E_MHAL_DISP_ROTATE_180; \
                break; \
            case E_MI_DISP_ROTATE_270: \
                eHalRotateMode = E_MHAL_DISP_ROTATE_270; \
                break; \
            default: \
                eHalRotateMode = E_MHAL_DISP_ROTATE_NONE; \
                break; \
        } \
        eHalRotateMode; \
    })

#define DISP_CONV_PIXEL(line, pixel) \
    ({ \
        MHalPixelFormat_e eHalPxlFmt; \
        switch (pixel) \
        { \
            case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_YUV422_YUYV; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_ARGB8888: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_ARGB8888; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_ABGR8888: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_ABGR8888; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_BGRA8888: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_BGRA8888; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_RGB565: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_RGB565; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_ARGB1555: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_ARGB1555; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_ARGB4444: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_ARGB4444; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_I2: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_I2; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_I4: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_I4; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_I8: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_I8; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_YUV_MST_420: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_YUV_MST_420; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265; \
                break; \
            case E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265; \
                break; \
            default: \
                eHalPxlFmt = (MHalPixelFormat_e)E_MI_SYS_PIXEL_FRAME_YUV422_YUYV; \
                DBG_ERR(line, "invalid PixelFormat:%d\n", pixel); \
                break; \
        } \
        eHalPxlFmt; \
    })

#define DISP_TIMING_NAME(e) \
    ((e) == E_MI_DISP_OUTPUT_PAL) ? "PAL" : \
    ((e) == E_MI_DISP_OUTPUT_NTSC) ? "NTSC" : \
    ((e) == E_MI_DISP_OUTPUT_960H_PAL) ? "960H_PAL" : \
    ((e) == E_MI_DISP_OUTPUT_960H_NTSC) ? "960H_NTSC" : \
    ((e) == E_MI_DISP_OUTPUT_480i60) ? "480i60" : \
    ((e) == E_MI_DISP_OUTPUT_576i50) ? "576i50" : \
    ((e) == E_MI_DISP_OUTPUT_480P60) ? "480P60" : \
    ((e) == E_MI_DISP_OUTPUT_576P50) ? "576P50" : \
    ((e) == E_MI_DISP_OUTPUT_720P50) ? "720P50" : \
    ((e) == E_MI_DISP_OUTPUT_720P60) ? "720P60" : \
    ((e) == E_MI_DISP_OUTPUT_1080P24) ? "1080P24" : \
    ((e) == E_MI_DISP_OUTPUT_1080P25) ? "1080P25" : \
    ((e) == E_MI_DISP_OUTPUT_1080P30) ? "1080P30" : \
    ((e) == E_MI_DISP_OUTPUT_1080I50) ? "1080I50" : \
    ((e) == E_MI_DISP_OUTPUT_1080I60) ? "1080I60" : \
    ((e) == E_MI_DISP_OUTPUT_1080P50) ? "1080P50" : \
    ((e) == E_MI_DISP_OUTPUT_1080P60) ? "1080P60" : \
    ((e) == E_MI_DISP_OUTPUT_640x480_60) ? "640x480P60" : \
    ((e) == E_MI_DISP_OUTPUT_800x600_60) ? "800x600P60" : \
    ((e) == E_MI_DISP_OUTPUT_1024x768_60) ? "1024x768P60" : \
    ((e) == E_MI_DISP_OUTPUT_1280x1024_60) ? "1280x1024P60" : \
    ((e) == E_MI_DISP_OUTPUT_1366x768_60) ? "1366x768P60" : \
    ((e) == E_MI_DISP_OUTPUT_1440x900_60) ? "1440x900P60" : \
    ((e) == E_MI_DISP_OUTPUT_1280x800_60) ? "1280x800P60" : \
    ((e) == E_MI_DISP_OUTPUT_1680x1050_60) ? "1680x1050P60" : \
    ((e) == E_MI_DISP_OUTPUT_1920x2160_30) ? "1920x2160P30" : \
    ((e) == E_MI_DISP_OUTPUT_1600x1200_60) ? "1600x1200P60" : \
    ((e) == E_MI_DISP_OUTPUT_1920x1200_60) ? "1920x1200P60" : \
    ((e) == E_MI_DISP_OUTPUT_2560x1440_30) ? "2560x1440P30" : \
    ((e) == E_MI_DISP_OUTPUT_2560x1600_60) ? "2560x1600P60" : \
    ((e) == E_MI_DISP_OUTPUT_3840x2160_30) ? "3840x2160P30" : \
    ((e) == E_MI_DISP_OUTPUT_3840x2160_60) ? "3840x2160P60" : \
    "UNKNOWN"

#define DISP_PIXEL_NAME(e) \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) ? "yuv422_yuyv" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ARGB8888) ? "argb888" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? "abgr888" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_RGB565) ? "rgb565" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ARGB1555) ? "argb1555" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I2) ? "i2" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I4) ? "i4" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I8) ? "i8" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422) ? "semiplanar_422" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) ? "semiplanar_420" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_MST_420) ? "mst_420" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264) ? "msttile1_h264" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265) ? "msttile2_h265" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265) ? "msttile3_h265" : \
    "UNKNOWN"

#define DISP_SYNCMODE_NAME(e) \
    ((e) == E_MI_DISP_SYNC_MODE_INVALID) ? "Invalid" : \
    ((e) == E_MI_DISP_SYNC_MODE_CHECK_PTS) ? "CheckPts" : \
    ((e) == E_MI_DISP_SYNC_MODE_FREE_RUN) ? "FreeRun" : \
    "UNKNOWN"

#define DISP_ROTATE_NAME(e) \
    ((e) == E_MI_DISP_ROTATE_NONE) ? "NONE" : \
    ((e) == E_MI_DISP_ROTATE_90) ? "rotate_90" : \
    ((e) == E_MI_DISP_ROTATE_180) ? "rotate_180" : \
    ((e) == E_MI_DISP_ROTATE_270) ? "rotate_270" : \
    "UNKNOWN"

extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

unsigned long chn_release[1];
static MI_DISP_ModRes_t _stModRes;
static MHAL_DISP_AllocPhyMem_t gstDispHalAlloc;
static MI_BOOL gbDispDebugOn;

static MI_U32 _MI_DISP_GetVsyncInterval(MI_DISP_OutputTiming_e eOutputTiming)
{
    MI_U32 u32HZ;
    MI_U32 u32VsyncInterval;

    switch (eOutputTiming)
    {
        case E_MI_DISP_OUTPUT_PAL:
            u32HZ = 25;
            break;
        case E_MI_DISP_OUTPUT_NTSC:
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_960H_PAL:
            u32HZ = 25;
            break;
        case E_MI_DISP_OUTPUT_960H_NTSC:
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_480i60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_576i50:
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_480P60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_576P50:
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_720P50:
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_720P60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1080P24:
            u32HZ = 24;
            break;
        case E_MI_DISP_OUTPUT_1080P25:
            u32HZ = 25;
            break;
        case E_MI_DISP_OUTPUT_1080P30:
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_1080I50:
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_1080I60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1080P50:
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_1080P60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_640x480_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_800x600_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1024x768_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1280x1024_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1366x768_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1440x900_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1280x800_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1680x1050_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1920x2160_30:
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_1600x1200_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1920x1200_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_30:
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_2560x1600_60:
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_30:
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_60:
            u32HZ = 60;
            break;
        default:
            u32HZ = 60;
            break;
    }
    u32VsyncInterval = 1000000 / u32HZ;
    return u32VsyncInterval;
}

static void _MI_DISP_InitVar(MI_U8 u8DevId)
{
    MI_DISP_DevRes_t *pstDevRes = NULL;

    pstDevRes = DISP_GET_DEVRES(289, u8DevId);
    if (pstDevRes)
    {
        pstDevRes->u32BgColor = 0x800080;
        pstDevRes->stHdmiParam.stCsc.eCscMatrix = E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC;
        pstDevRes->stHdmiParam.stCsc.u32Luma = 50;
        pstDevRes->stHdmiParam.stCsc.u32Contrast = 50;
        pstDevRes->stHdmiParam.stCsc.u32Hue = 50;
        pstDevRes->stHdmiParam.stCsc.u32Saturation = 50;
        pstDevRes->stVgaParam.stCsc.eCscMatrix = E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC;
        pstDevRes->stVgaParam.stCsc.u32Luma = 50;
        pstDevRes->stVgaParam.stCsc.u32Contrast = 50;
        pstDevRes->stVgaParam.stCsc.u32Hue = 50;
        pstDevRes->stVgaParam.stCsc.u32Saturation = 50;
        pstDevRes->stLcdParam.stCsc.eCscMatrix = E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC;
        pstDevRes->stLcdParam.stCsc.u32Luma = 50;
        pstDevRes->stLcdParam.stCsc.u32Contrast = 50;
        pstDevRes->stLcdParam.stCsc.u32Hue = 50;
        pstDevRes->stLcdParam.stCsc.u32Saturation = 50;
    }
}

static MI_S32 _MI_DISP_CheckInvaildIntfType(MI_DISP_Interface_e eIntfType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eIntfType >= E_MI_DISP_INTF_MAX)
    {
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static inline MI_BOOL _MI_DISP_CheckCropInfo(MI_DISP_VidWinRect_t *pstCropWin, MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_BOOL bValid = TRUE;

    if (pstCropWin->u16Width > pstInputPortAttr->u16SrcWidth)
    {
        pstCropWin->u16Width = pstInputPortAttr->u16SrcWidth;
    }
    if (pstCropWin->u16Height > pstInputPortAttr->u16SrcHeight)
    {
        pstCropWin->u16Height = pstInputPortAttr->u16SrcHeight;
    }
    if (pstCropWin->u16X > pstInputPortAttr->u16SrcWidth || pstCropWin->u16Y > pstInputPortAttr->u16SrcHeight
        || pstCropWin->u16X + pstCropWin->u16Width > pstInputPortAttr->u16SrcWidth
        || pstCropWin->u16Y + pstCropWin->u16Height > pstInputPortAttr->u16SrcHeight
        || pstCropWin->u16Width == 0 || pstCropWin->u16Height == 0)
    {
        bValid = FALSE;
    }
    return bValid;
}

static inline MI_BOOL _MI_DISP_IsCropChange(MI_DISP_VidWinRect_t *pstOrgCropWin, MI_DISP_VidWinRect_t *pstCurCropWin)
{
    MI_BOOL bChanged = FALSE;

    if (pstOrgCropWin->u16X != pstCurCropWin->u16X || pstOrgCropWin->u16Y != pstCurCropWin->u16Y
        || pstOrgCropWin->u16Width != pstCurCropWin->u16Width || pstOrgCropWin->u16Height != pstCurCropWin->u16Height)
    {
        bChanged = TRUE;
    }
    return bChanged;
}

static void _MI_DISP_WaitDoubleBufFired(MI_DISP_DEV DispDev)
{
    MI_U8 u8WaitVsyncCnt = 2;
    MI_U32 u32MonitorTime = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MHAL_DISP_TimeZone_t stHalTimeZone;

    pstDevRes = DISP_GET_DEVRES(530, DispDev);
    if (!pstDevRes)
    {
        DBG_ERR(532, "disp devid invalid\n");
        return;
    }
    for (; u8WaitVsyncCnt > 0; u8WaitVsyncCnt--)
    {
        u32MonitorTime = jiffies;
        MHAL_DISP_DeviceGetTimeZone(pstDevRes->pDispDevObj, &stHalTimeZone);
        while (stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_FRONTPORCH && jiffies - u32MonitorTime < SSTAR_CONFIG_HZ)
        {
            MHAL_DISP_DeviceGetTimeZone(pstDevRes->pDispDevObj, &stHalTimeZone);
        }
        if (jiffies - u32MonitorTime >= SSTAR_CONFIG_HZ)
        {
            DBG_WRN(542, "wait disp timezone vfp timeout, current status:%d\n", stHalTimeZone.enType);
            continue;
        }
        u32MonitorTime = jiffies;
        MHAL_DISP_DeviceGetTimeZone(pstDevRes->pDispDevObj, &stHalTimeZone);
        while (stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_BACKPORCH && jiffies - u32MonitorTime < SSTAR_CONFIG_HZ)
        {
            MHAL_DISP_DeviceGetTimeZone(pstDevRes->pDispDevObj, &stHalTimeZone);
        }
        if (jiffies - u32MonitorTime >= SSTAR_CONFIG_HZ)
        {
            DBG_WRN(553, "wait disp timezone vbp timeout, current status:%d\n", stHalTimeZone.enType);
        }
    }
}

static MI_S32 _MI_DISP_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MI_SYS_FrameBufExtraConfig_t stInputAlignment;

    DISP_FUNC_ENTRY(644, "DispLayer = %d,  LayerInputPort = %d. \n", DispLayer, LayerInputPort);
    pstLayerRes = DISP_GET_LAYERRES(646, DispLayer);
    pstPortRes = DISP_GET_PORTRES(647, DispLayer, LayerInputPort);
    if (!pstLayerRes || !pstPortRes)
    {
        return s32Ret;
    }
    pstDevRes = DISP_GET_DEVRES(650, pstLayerRes->u8BindedDevID);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    memset(&stInputAlignment, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    u32ChnId = DISP_LAYERPORT_TO_CHN(654, DispLayer, LayerInputPort);
    stInputAlignment.u16BufHAlignment = 16;
    stInputAlignment.u16BufVAlignment = 2;
    if (mi_sys_SetInputPortBufExtConf(pstDevRes->hDevSysHandle, u32ChnId, 0, 0, &stInputAlignment) != MI_SUCCESS)
    {
        DBG_ERR(662, "[layer:%d][port:%d]Set Input port ext conf fail\n", DispLayer, LayerInputPort);
        return s32Ret;
    }
    if (mi_sys_EnableChannel(pstDevRes->hDevSysHandle, u32ChnId) != MI_SUCCESS)
    {
        DBG_ERR(667, "[layer:%d][port:%d]enable sys chn[%d] fail!!!\n", DispLayer, LayerInputPort, u32ChnId);
        return s32Ret;
    }
    if (mi_sys_EnableInputPort(pstDevRes->hDevSysHandle, u32ChnId, 0, 0) != MI_SUCCESS)
    {
        DBG_ERR(674, "[layer:%d][port:%d]enable sys chn[%d] port[%d] Fail!!!\n", DispLayer, LayerInputPort, u32ChnId, 0);
        return s32Ret;
    }
    pstPortRes->bEnable = TRUE;
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_DISP_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MHAL_DISP_RegAccessConfig_t stRegAccessCfg;

    DISP_FUNC_ENTRY(694, "DispLayer = %d,  LayerInputPort = %d. \n", DispLayer, LayerInputPort);
    pstLayerRes = DISP_GET_LAYERRES(696, DispLayer);
    pstPortRes = DISP_GET_PORTRES(697, DispLayer, LayerInputPort);
    if (pstLayerRes && pstPortRes)
    {
        pstDevRes = DISP_GET_DEVRES(700, pstLayerRes->u8BindedDevID);
        if (pstDevRes)
        {
            u32ChnId = DISP_LAYERPORT_TO_CHN(703, DispLayer, LayerInputPort);
            mi_sys_DisableInputPort(pstDevRes->hDevSysHandle, u32ChnId, 0, 0);
            mi_sys_DisableChannel(pstDevRes->hDevSysHandle, u32ChnId);
            if (pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq == FALSE)
            {
                stRegAccessCfg.enType = E_MHAL_DISP_REG_ACCESS_CPU;
                stRegAccessCfg.pCmdqInf = NULL;
                MHAL_DISP_SetRegAccessConfig(pstDevRes->pDispDevObj, &stRegAccessCfg);
            }
            if (MHAL_DISP_InputPortEnable(pstPortRes->pInputPortObj, FALSE) != TRUE)
            {
                DBG_ERR(717, "MHAL_DISP_InputPortEnable Fail!!!\n");
                stRegAccessCfg.enType = E_MHAL_DISP_REG_ACCESS_CMDQ;
                MHAL_DISP_SetRegAccessConfig(pstDevRes->pDispDevObj, &stRegAccessCfg);
                return s32Ret;
            }
            pstPortRes->bEnable = FALSE;
            pstPortRes->bClrAllBuff = TRUE;
            pstPortRes->bCrop = FALSE;
            pstPortRes->bFirstShowFrame = FALSE;
            pstPortRes->eSyncMode = E_MI_DISP_SYNC_MODE_INVALID;
            pstPortRes->u8PortFps = 0;
            pstPortRes->u32StepTaskCnt = 0;
            pstPortRes->u32DropTaskCnt = 0;
            pstPortRes->u32FinishTaskCnt = 0;
            memset(&pstPortRes->stCropWin, 0, sizeof(MI_DISP_VidWinRect_t));
            memset(&pstPortRes->stDispCheckFramePts, 0, sizeof(stDispCheckFramePts_t));
            memset(&pstPortRes->stDispCheckBuffInfo, 0, sizeof(stDispCheckBuffInfo_t));
            if (pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq == FALSE)
            {
                stRegAccessCfg.enType = E_MHAL_DISP_REG_ACCESS_CMDQ;
                stRegAccessCfg.pCmdqInf = NULL;
                MHAL_DISP_SetRegAccessConfig(pstDevRes->pDispDevObj, &stRegAccessCfg);
            }
            s32Ret = MI_SUCCESS;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_ConvertTimingToRes(MI_DISP_OutputTiming_e eOutputTiming, MI_DISP_SyncInfo_t *pstSyncInfo, MI_U16 *pu16Width, MI_U16 *pu16Height)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;

    switch (eOutputTiming)
    {
        case E_MI_DISP_OUTPUT_PAL:
            u16Width = 720;
            u16Height = 576;
            break;
        case E_MI_DISP_OUTPUT_NTSC:
            u16Width = 720;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_960H_PAL:
            u16Width = 960;
            u16Height = 576;
            break;
        case E_MI_DISP_OUTPUT_960H_NTSC:
            u16Width = 960;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_480i60:
        case E_MI_DISP_OUTPUT_480P60:
            u16Width = 720;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_576i50:
        case E_MI_DISP_OUTPUT_576P50:
            u16Width = 720;
            u16Height = 576;
            break;
        case E_MI_DISP_OUTPUT_720P50:
        case E_MI_DISP_OUTPUT_720P60:
            u16Width = 1280;
            u16Height = 720;
            break;
        case E_MI_DISP_OUTPUT_1080P24:
        case E_MI_DISP_OUTPUT_1080P25:
        case E_MI_DISP_OUTPUT_1080P30:
        case E_MI_DISP_OUTPUT_1080I50:
        case E_MI_DISP_OUTPUT_1080I60:
        case E_MI_DISP_OUTPUT_1080P50:
        case E_MI_DISP_OUTPUT_1080P60:
            u16Width = 1920;
            u16Height = 1080;
            break;
        case E_MI_DISP_OUTPUT_640x480_60:
            u16Width = 640;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_800x600_60:
            u16Width = 800;
            u16Height = 600;
            break;
        case E_MI_DISP_OUTPUT_1024x768_60:
            u16Width = 1024;
            u16Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1280x1024_60:
            u16Width = 1280;
            u16Height = 1024;
            break;
        case E_MI_DISP_OUTPUT_1366x768_60:
            u16Width = 1366;
            u16Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1440x900_60:
            u16Width = 1440;
            u16Height = 900;
            break;
        case E_MI_DISP_OUTPUT_1280x800_60:
            u16Width = 1280;
            u16Height = 800;
            break;
        case E_MI_DISP_OUTPUT_1680x1050_60:
            u16Width = 1680;
            u16Height = 1050;
            break;
        case E_MI_DISP_OUTPUT_1920x2160_30:
            u16Width = 1920;
            u16Height = 2160;
            break;
        case E_MI_DISP_OUTPUT_1600x1200_60:
            u16Width = 1600;
            u16Height = 1200;
            break;
        case E_MI_DISP_OUTPUT_1920x1200_60:
            u16Width = 1920;
            u16Height = 1200;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_30:
            u16Width = 2560;
            u16Height = 1440;
            break;
        case E_MI_DISP_OUTPUT_2560x1600_60:
            u16Width = 2560;
            u16Height = 1600;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_30:
        case E_MI_DISP_OUTPUT_3840x2160_60:
            u16Width = 3840;
            u16Height = 2160;
            break;
        case E_MI_DISP_OUTPUT_USER:
            u16Width = pstSyncInfo->u16Hact;
            u16Height = pstSyncInfo->u16Vact;
            break;
        default:
            u16Width = 0;
            u16Height = 0;
            break;
    }
    *pu16Width = u16Width;
    *pu16Height = u16Height;
    DBG_INFO(886, "\neOutputTiming = %u, u16Width = %u, u16Height = %u\n", eOutputTiming, *pu16Width, *pu16Height);
    return s32Ret;
}

static MI_U64 _MI_DISP_ResetPts(MI_U64 u64FiredTimeStamp, MI_U64 u64FramePts, MI_BOOL *bBefore)
{
    MI_U64 u64Diff = 0;

    if (!bBefore)
    {
        DBG_ERR(910, "NULL Pointer, mi_display_CalDiffPts!!!\n");
        return 0;
    }
    if (u64FiredTimeStamp > u64FramePts)
    {
        u64Diff = u64FiredTimeStamp - u64FramePts;
        *bBefore = TRUE;
    }
    else
    {
        u64Diff = u64FramePts - u64FiredTimeStamp;
        *bBefore = FALSE;
    }
    DISP_TRACE(924, "Expect Fired pts: %llu, Cur frame pts: %lld, u64Diff: %lld, expect before: %d!!!\n", u64FiredTimeStamp, u64FramePts, u64Diff, *bBefore);
    return u64Diff;
}

static MI_DISP_HandleFrame_e _MI_DISP_SyncFramePts(MI_SYS_BufInfo_t *pstFrameBuf, MI_DISP_PortRes_t *pstPortRes, MI_DISP_DevRes_t *pstDevRes, MI_U32 TolerationMs)
{
    MI_U64 u64ExpectFramePts = 0;
    MI_U64 Tolerationus = 0;
    MI_DISP_HandleFrame_e eHandleFrame = E_MI_DISP_FRAME_NORMAL;

    Tolerationus = TolerationMs * 1000;
    if (Tolerationus == 0)
    {
        Tolerationus = pstDevRes->u32VsyncInterval / 2;
    }
    if (pstPortRes->u64LastFiredTimeStamp == 0)
    {
        return E_MI_DISP_FRAME_NORMAL;
    }

    pstDevRes->u32AccumInterruptTimeStamp += pstDevRes->u64CurrentIntTimeStamp - pstDevRes->u64LastIntTimeStamp;
    pstDevRes->u32AccumInterruptCnt++;
    if (pstDevRes->u32AccumInterruptCnt >= 200)
    {
        if (DISP_ABS_DIFF(pstDevRes->u32AccumInterruptTimeStamp / pstDevRes->u32AccumInterruptCnt, pstDevRes->u32VsyncInterval) >= pstDevRes->u32VsyncInterval / 10)
        {
            DBG_ERR(957, "real interrupt interval is %dus, but setted timing is %dus!!\n",
                    pstDevRes->u32AccumInterruptTimeStamp / pstDevRes->u32AccumInterruptCnt, pstDevRes->u32VsyncInterval);
        }
        pstDevRes->u32AccumInterruptTimeStamp = 0;
        pstDevRes->u32AccumInterruptCnt = 0;
    }
    if (pstPortRes->bFramePtsBefore == TRUE)
    {
        u64ExpectFramePts = pstDevRes->u64CurrentIntTimeStamp - pstPortRes->u64FiredDiff + pstDevRes->u32VsyncInterval;
    }
    else
    {
        u64ExpectFramePts = pstPortRes->u64FiredDiff + pstDevRes->u64CurrentIntTimeStamp + pstDevRes->u32VsyncInterval;
    }
    DISP_TRACE(974, "FramePts:%lld ExpectFramePts:%lld Toleration:%lld\n", pstFrameBuf->u64Pts, u64ExpectFramePts, Tolerationus);
    if (pstFrameBuf->u64Pts > u64ExpectFramePts + Tolerationus)
    {
        pstPortRes->u64FiredDiff = _MI_DISP_ResetPts(pstDevRes->u64CurrentIntTimeStamp + pstDevRes->u32VsyncInterval, pstFrameBuf->u64Pts, &pstPortRes->bFramePtsBefore);
        pstPortRes->u64PtsResetCnt++;
        eHandleFrame = E_MI_DISP_FRAME_NORMAL;
    }
    else if (pstFrameBuf->u64Pts < u64ExpectFramePts - Tolerationus)
    {
        pstPortRes->u64FiredDiff = _MI_DISP_ResetPts(pstDevRes->u64CurrentIntTimeStamp + pstDevRes->u32VsyncInterval, pstFrameBuf->u64Pts, &pstPortRes->bFramePtsBefore);
        pstPortRes->u64PtsResetCnt++;
        eHandleFrame = E_MI_DISP_FRAME_DROP;
    }
    else if (pstFrameBuf->u64Pts < u64ExpectFramePts)
    {
        if ((u64ExpectFramePts - pstFrameBuf->u64Pts) * 4 > pstDevRes->u32VsyncInterval)
        {
            eHandleFrame = E_MI_DISP_FRAME_DROP;
        }
    }
    return eHandleFrame;
}

static MS_S32 _MI_DISP_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, unsigned long long *phyAddr)
{
    MI_SYS_BUG_ON(1017, NULL == phyAddr);
    if (!pu8Name)
    {
        return mi_sys_MMA_Alloc(NULL, "disp-mhal", u32Size, phyAddr);
    }
    return mi_sys_MMA_Alloc(NULL, pu8Name, u32Size, phyAddr);
}

static MS_S32 _MI_DISP_IMPL_MiSysFree(unsigned long long phyAddr)
{
    return mi_sys_MMA_Free(phyAddr);
}

static mi_sys_TaskPrepareRes_e _MI_DISP_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pUsrData;
    MI_DISP_DmaRes_t *pstDmaRes = NULL;

    if (!pstDevRes)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    if (pstInputTask->u32ChnId >= MI_DISP_DEV_CHN_NUM)
    {
        return E_MI_SYS_TASK_PREPARE_SUCCESS;
    }
    pstDmaRes = &pstDevRes->stDmaRes;
    if (pstDmaRes->u32BindMode & (E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_HW_RING))
    {
        pstBufConfig->u32ChnId = 0;
        pstBufConfig->bNeedAllocOutputBuf[0] = TRUE;
        pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = pstDmaRes->u32OutputWidth;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = pstDmaRes->u32OutputHeight;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    }
    else
    {
        pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
    }
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

static void _MI_DISP_TransFrameInfoToHal(MI_SYS_BufInfo_t *pstSysBuffInfo, MHAL_DISP_VideoFrameData_t *pstHalFrameData)
{
    memset(pstHalFrameData, 0, sizeof(MHAL_DISP_VideoFrameData_t));
    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstHalFrameData->ePixelFormat = (MHalPixelFormat_e)pstSysBuffInfo->stFrameData.ePixelFormat;
        pstHalFrameData->eCompressMode = (MHAL_DISP_PixelCompressMode_e)pstSysBuffInfo->stFrameData.eCompressMode;
        pstHalFrameData->eTileMode = (MHAL_DISP_TileMode_e)pstSysBuffInfo->stFrameData.eTileMode;
        pstHalFrameData->aPhyAddr[0] = pstSysBuffInfo->stFrameData.phyAddr[0];
        pstHalFrameData->aPhyAddr[1] = pstSysBuffInfo->stFrameData.phyAddr[1];
        pstHalFrameData->aPhyAddr[2] = pstSysBuffInfo->stFrameData.phyAddr[2];
        pstHalFrameData->au32Stride[0] = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstHalFrameData->au32Stride[1] = pstSysBuffInfo->stFrameData.u32Stride[1];
        pstHalFrameData->au32Stride[2] = pstSysBuffInfo->stFrameData.u32Stride[2];
    }
}

static void _MI_DISP_TransCropInfoToHal(MI_DISP_PortRes_t *pstPortRes, MI_SYS_BufInfo_t *pstSysBuffInfo, MHAL_DISP_VidWinRect_t *pstHalVidWinRect)
{
    MI_U16 u16ContentCrop_x = 0;
    MI_U16 u16ContentCrop_y = 0;
    MI_U16 u16ContentCrop_w = 0;
    MI_U16 u16ContentCrop_h = 0;
    MI_U16 u16FrameWidth = 0;
    MI_U16 u16FrameHeight = 0;

    memset(pstHalVidWinRect, 0, sizeof(MHAL_DISP_VidWinRect_t));
    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u16ContentCrop_x = pstSysBuffInfo->stFrameData.stContentCropWindow.u16X;
        u16ContentCrop_y = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Y;
        u16ContentCrop_w = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width;
        u16ContentCrop_h = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height;
        u16FrameWidth = pstSysBuffInfo->stFrameData.u16Width;
        u16FrameHeight = pstSysBuffInfo->stFrameData.u16Height;
        if (u16ContentCrop_w == 0 || u16ContentCrop_h == 0
            || u16ContentCrop_x + u16ContentCrop_w > u16FrameWidth
            || u16ContentCrop_y + u16ContentCrop_h > u16FrameHeight)
        {
            u16ContentCrop_x = 0;
            u16ContentCrop_y = 0;
            u16ContentCrop_w = u16FrameWidth;
            u16ContentCrop_h = u16FrameHeight;
        }
    }
    if (pstPortRes->bCrop || u16ContentCrop_w != u16FrameWidth || u16ContentCrop_h != u16FrameHeight)
    {
        MI_U16 u16Start_x = DISP_ALIGN2_UP(u16ContentCrop_x);
        MI_U16 u16Start_y = DISP_ALIGN2_UP(u16ContentCrop_y);
        MI_U16 u16End_x = DISP_ALIGN2_DOWN(u16Start_x + u16ContentCrop_w);
        MI_U16 u16End_y = DISP_ALIGN2_DOWN(u16Start_y + u16ContentCrop_h);

        pstHalVidWinRect->u16X = u16Start_x;
        pstHalVidWinRect->u16Y = u16Start_y;
        pstHalVidWinRect->u16Width = u16End_x - u16Start_x;
        pstHalVidWinRect->u16Height = u16End_y - u16Start_y;
        if (pstPortRes->bCrop)
        {
            pstHalVidWinRect->u16X = DISP_ALIGN2_UP(DISP_MAX(u16Start_x, pstPortRes->stCropWin.u16X));
            pstHalVidWinRect->u16Y = DISP_ALIGN2_UP(DISP_MAX(u16Start_y, pstPortRes->stCropWin.u16Y));
            pstHalVidWinRect->u16Width = (DISP_MIN(u16End_x, pstPortRes->stCropWin.u16X + pstPortRes->stCropWin.u16Width) - pstHalVidWinRect->u16X) / 2 * 2;
            pstHalVidWinRect->u16Height = (DISP_MIN(u16End_y, pstPortRes->stCropWin.u16Y + pstPortRes->stCropWin.u16Height) - pstHalVidWinRect->u16Y) / 2 * 2;
        }
    }
    else
    {
        pstHalVidWinRect->u16X = 0;
        pstHalVidWinRect->u16Y = 0;
        pstHalVidWinRect->u16Width = u16ContentCrop_w;
        pstHalVidWinRect->u16Height = u16ContentCrop_h;
    }
}

static void _MI_DISP_DebugFrame(MI_SYS_BufInfo_t *pstSysBuffInfo, MI_U8 LayerID, MI_U8 InPortID)
{
    MI_DISP_PortRes_t *pstPortRes = DISP_GET_PORTRES(1213, LayerID, InPortID);

    if (pstPortRes)
    {
        if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pstPortRes->stDispCheckBuffInfo.u32RecvBufWidth = pstSysBuffInfo->stFrameData.u16Width;
            pstPortRes->stDispCheckBuffInfo.u32RecvBufHeight = pstSysBuffInfo->stFrameData.u16Height;
            pstPortRes->stDispCheckBuffInfo.u32ContentWidth = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width;
            pstPortRes->stDispCheckBuffInfo.u32ContentHeight = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height;
            pstPortRes->stDispCheckBuffInfo.u32RecvBufStride = pstSysBuffInfo->stFrameData.u32Stride[0];
            pstPortRes->stDispCheckBuffInfo.ePixFormat = pstSysBuffInfo->stFrameData.ePixelFormat;
        }
        pstPortRes->stDispCheckBuffInfo.u32InportRecvBufCnt++;
    }
}

static MI_BOOL _MI_DISP_IsSafeTimeZone(MI_DISP_DEV DispDev, MI_DISP_LAYER DispLayer)
{
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MHAL_DISP_TimeZone_t stHalTimeZone;

    pstDevRes = DISP_GET_DEVRES(1256, DispDev);
    if (!pstDevRes)
    {
        return FALSE;
    }
    pstLayerRes = DISP_GET_LAYERRES(1260, DispLayer);
    if (!pstLayerRes)
    {
        return FALSE;
    }
    MHAL_DISP_DeviceGetTimeZone(pstDevRes->pDispDevObj, &stHalTimeZone);
    if (pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_NONE)
    {
        if (stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_BACKPORCH && stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_ACTIVE)
        {
            return FALSE;
        }
    }
    else if (pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_90 || pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_270)
    {
        if (stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_BACKPORCH)
        {
            return FALSE;
        }
    }
    return TRUE;
}

static void _MI_DISP_CheckFramePts(MI_SYS_BufInfo_t *pstBufInfo, MI_U8 LayerID, MI_U8 InPortID);
static void _MI_DISP_DumpFrame(MI_SYS_BufInfo_t *pstBufInfo, MI_U8 LayerID, MI_U8 InPortID);

static mi_sys_TaskStatus_e _MI_DISP_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U8 u8DevId = 0;
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pUsrData;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_SYS_BufInfo_t *pstInFrameBufInfo = NULL;
    MI_SYS_BufInfo_t *pstOutFrameBufInfo = NULL;
    MI_DISP_HandleFrame_e eHandleFrame = E_MI_DISP_FRAME_NORMAL;
    MHAL_DISP_VidWinRect_t stHalVidWinRect;
    MHAL_DISP_VideoFrameData_t stHalFrameData;
    MHAL_DISP_RegFlipConfig_t stRegFlipCfg;

    if (!pstDevRes || !pstDevRes->bInit)
    {
        DBG_ERR(1470, "invalid dev\n");
        return E_MI_SYS_TASK_DROP;
    }
    u8DevId = pstDevRes->u8DevId;
    u32ChnId = pstInputTask->u32ChnId;
    pstInFrameBufInfo = pstInputTask->pastInputPortBufInfo[0];
    if (pstOutputTask)
    {
        pstOutFrameBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    }
    MI_SYS_BUG_ON(1479, u32ChnId >= MI_DISP_DEV_CHN_NUM);
    MI_SYS_BUG_ON(1480, !pstInFrameBufInfo);
    u8LayerId = DISP_DEVCHN_TO_LAYER(1482, u8DevId, u32ChnId);
    u32PortId = DISP_CHN_TO_PORT(1483, u32ChnId);
    pstLayerRes = DISP_GET_LAYERRES(1484, u8LayerId);
    pstPortRes = DISP_GET_PORTRES(1485, u8LayerId, u32PortId);
    if (!pstLayerRes || !pstPortRes)
    {
        return E_MI_SYS_TASK_DROP;
    }
    _MI_DISP_CheckFramePts(pstInFrameBufInfo, u8LayerId, u32PortId);
    _MI_DISP_DebugFrame(pstInFrameBufInfo, u8LayerId, u32PortId);
    _MI_DISP_DumpFrame(pstInFrameBufInfo, u8LayerId, u32PortId);
    if (pstPortRes->bStopGetInBuf == TRUE)
    {
        return E_MI_SYS_TASK_DROP;
    }
    if (pstInFrameBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME && pstInFrameBufInfo->eBufType != E_MI_SYS_BUFDATA_META)
    {
        DBG_ERR(1499, "[layer:%d port:%d]Unsupport BuffType:%d\n", u8LayerId, u32PortId, pstInFrameBufInfo->eBufType);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstInFrameBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        if (pstInFrameBufInfo->stFrameData.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            DBG_ERR(1506, "[layer:%d port:%d]Unsupport PixelFormat:%d\n", u8LayerId, u32PortId, pstInFrameBufInfo->stFrameData.ePixelFormat);
            return E_MI_SYS_TASK_DROP;
        }
    }
    else
    {
        if (!pstInFrameBufInfo->stMetaData.pVirAddr)
        {
            DBG_ERR(1513, "[layer:%d port:%d]Invaild meta data\n", u8LayerId, u32PortId);
            return E_MI_SYS_TASK_DROP;
        }
    }
    DISP_LOCK_PORT(1517, u8LayerId, u32PortId);
    if (!pstPortRes->bEnable)
    {
        DBG_WRN(1520, "[layer:%d port:%d]drop inputtask, portstatus:%d\n", u8LayerId, u32PortId, pstPortRes->bEnable);
        DISP_UNLOCK_PORT(1522, u8LayerId, u32PortId);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstPortRes->bClrAllBuff)
    {
        if (pstPortRes->pstOnScreenTask || pstPortRes->pstFiredTask)
        {
            DISP_UNLOCK_PORT(1530, u8LayerId, u32PortId);
            return E_MI_SYS_TASK_RETRY_LATER;
        }
        pstPortRes->bClrAllBuff = FALSE;
        CAM_OS_CLEAR_BIT(u32ChnId, chn_release);
    }
    switch (pstPortRes->eCurrentStatus)
    {
        case E_MI_LAYER_INPUTPORT_STATUS_PAUSE:
            DISP_UNLOCK_PORT(1540, u8LayerId, u32PortId);
            return E_MI_SYS_TASK_RETRY_LATER;
        case E_MI_LAYER_INPUTPORT_STATUS_HIDE:
            MHAL_DISP_InputPortEnable(pstPortRes->pInputPortObj, FALSE);
            pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_INVALID;
            break;
        case E_MI_LAYER_INPUTPORT_STATUS_SHOW:
            if (pstPortRes->pstOnScreenTask)
            {
                MHAL_DISP_InputPortEnable(pstPortRes->pInputPortObj, TRUE);
                pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_INVALID;
            }
            break;
        case E_MI_LAYER_INPUTPORT_STATUS_STEP:
            pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_PAUSE;
            pstPortRes->u32StepTaskCnt++;
            break;
        default:
            break;
    }
    if (pstPortRes->eSyncMode == E_MI_DISP_SYNC_MODE_CHECK_PTS)
    {
        eHandleFrame = _MI_DISP_SyncFramePts(pstInFrameBufInfo, pstPortRes, pstDevRes, pstLayerRes->u32Toleration);
        if (eHandleFrame == E_MI_DISP_FRAME_DROP)
        {
            DISP_UNLOCK_PORT(1581, u8LayerId, u32PortId);
            return E_MI_SYS_TASK_DROP;
        }
        else if (eHandleFrame == E_MI_DISP_FRAME_WAIT)
        {
            DISP_UNLOCK_PORT(1584, u8LayerId, u32PortId);
            return E_MI_SYS_TASK_RETRY_LATER;
        }
    }
    if (pstPortRes->pstFiredTask || !_MI_DISP_IsSafeTimeZone(u8DevId, u8LayerId))
    {
        DISP_UNLOCK_PORT(1593, u8LayerId, u32PortId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }
    if (pstInFrameBufInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
    {
        _MI_DISP_TransCropInfoToHal(pstPortRes, pstInFrameBufInfo, &stHalVidWinRect);
        MHAL_DISP_InputPortSetCropAttr(pstPortRes->pInputPortObj, &stHalVidWinRect);
    }
    _MI_DISP_TransFrameInfoToHal(pstInFrameBufInfo, &stHalFrameData);
    if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE && pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_180
        && pstPortRes->pstBindChnPortInfo)
    {
        MI_U64 u64Ack = (pstInFrameBufInfo->u64SidebandMsg >> 60) & 1;

        if (!u64Ack)
        {
            goto NO_ACK;
        }
        if ((pstInFrameBufInfo->u64SidebandMsg >> 61) != DISP_SIDEBAND_TYPE_ROTATE)
        {
            goto NO_ACK;
        }
    }
    DISP_TRACE(1642, "[layer:%d port:%d] FrameData aPhyAddr[%llx,%llx,%llx] au32Stride[%d,%d,%d]\n", u8LayerId, u32PortId,
               stHalFrameData.aPhyAddr[0], stHalFrameData.aPhyAddr[1], stHalFrameData.aPhyAddr[2],
               stHalFrameData.au32Stride[0], stHalFrameData.au32Stride[1], stHalFrameData.au32Stride[2]);
    if (MHAL_DISP_InputPortFlip(pstPortRes->pInputPortObj, &stHalFrameData) != TRUE)
    {
        DBG_INFO(1650, "[layer:%d port:%d]frame flip falied\n", u8LayerId, u32PortId);
        DISP_UNLOCK_PORT(1651, u8LayerId, u32PortId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }
    if (pstInFrameBufInfo->stFrameData.ePhylayoutType == RINGBUF_FRAME_DATA)
    {
        MHAL_DISP_RingBufferAttr_t stHalRingBuffAttr;

        stHalRingBuffAttr.bEn = TRUE;
        stHalRingBuffAttr.u16BuffHeight = pstInFrameBufInfo->stFrameData.u16Height;
        stHalRingBuffAttr.u16BuffStartLine = pstInFrameBufInfo->stFrameData.u16RingBufStartLine;
        stHalRingBuffAttr.eAccessType = E_MHAL_DISP_DMA_ACCESS_TYPE_EMI;
        MHAL_DISP_InputPortSetRingBuffAttr(pstPortRes->pInputPortObj, &stHalRingBuffAttr);
        DISP_TRACE(1664, "ringbuff height:%d startline:%d\n", stHalRingBuffAttr.u16BuffHeight, stHalRingBuffAttr.u16BuffStartLine);
    }
    if (pstOutFrameBufInfo)
    {
        MHAL_DISP_DmaAttrConfig_t stHalDmaAttrCfg;
        MHAL_DISP_DmaBufferAttrConfig_t stHalDmaBufferAttrCfg;

        stHalDmaAttrCfg.stInputCfg.eType = E_MHAL_DISP_DMA_INPUT_DEVICE_BACK;
        stHalDmaAttrCfg.stInputCfg.ePixelFormat = (MHalPixelFormat_e)0x34;
        stHalDmaAttrCfg.stInputCfg.eCompressMode = E_MHAL_DISP_COMPRESS_MODE_NONE;
        stHalDmaAttrCfg.stInputCfg.u16Width = pstDevRes->stDmaRes.u32InputWidth;
        stHalDmaAttrCfg.stInputCfg.u16Height = pstDevRes->stDmaRes.u32InputHeight;
        stHalDmaAttrCfg.stOutputCfg.eAccessType = E_MHAL_DISP_DMA_ACCESS_TYPE_EMI;
        stHalDmaAttrCfg.stOutputCfg.eMode = E_MHAL_DISP_DMA_OUTPUT_MODE_RING;
        stHalDmaAttrCfg.stOutputCfg.ePixelFormat = (MHalPixelFormat_e)0xd;
        stHalDmaAttrCfg.stOutputCfg.eCompressMode = E_MHAL_DISP_COMPRESS_MODE_NONE;
        stHalDmaAttrCfg.stOutputCfg.u16Width = pstDevRes->stDmaRes.u32OutputWidth;
        stHalDmaAttrCfg.stOutputCfg.u16Height = pstDevRes->stDmaRes.u32OutputHeight;
        MHAL_DISP_DmaSetAttr(pstDevRes->stDmaRes.pDmaObj, &stHalDmaAttrCfg);
        DISP_TRACE(1686, "dma in eType:%d ePixelFormat:%d eCompressMode:%d u16Width:%d u16Height:%d\n",
                   stHalDmaAttrCfg.stInputCfg.eType, stHalDmaAttrCfg.stInputCfg.ePixelFormat, stHalDmaAttrCfg.stInputCfg.eCompressMode,
                   stHalDmaAttrCfg.stInputCfg.u16Width, stHalDmaAttrCfg.stInputCfg.u16Height);
        DISP_TRACE(1692, "dma out eAccessType:%d eMode:%d ePixelFormat:%d eCompressMode:%d u16Width:%d u16Height:%d\n",
                   stHalDmaAttrCfg.stOutputCfg.eAccessType, stHalDmaAttrCfg.stOutputCfg.eMode, stHalDmaAttrCfg.stOutputCfg.ePixelFormat,
                   stHalDmaAttrCfg.stOutputCfg.eCompressMode, stHalDmaAttrCfg.stOutputCfg.u16Width, stHalDmaAttrCfg.stOutputCfg.u16Height);
        stHalDmaBufferAttrCfg.bEn = TRUE;
        stHalDmaBufferAttrCfg.u64PhyAddr[0] = pstOutFrameBufInfo->stFrameData.phyAddr[0];
        stHalDmaBufferAttrCfg.u64PhyAddr[1] = pstOutFrameBufInfo->stFrameData.phyAddr[1];
        stHalDmaBufferAttrCfg.u64PhyAddr[2] = 0;
        stHalDmaBufferAttrCfg.u32Stride[0] = pstOutFrameBufInfo->stFrameData.u32Stride[0];
        stHalDmaBufferAttrCfg.u32Stride[1] = pstOutFrameBufInfo->stFrameData.u32Stride[1];
        stHalDmaBufferAttrCfg.u32Stride[2] = 0;
        stHalDmaBufferAttrCfg.u16RingBuffHeight = pstOutFrameBufInfo->stFrameData.u16Height;
        stHalDmaBufferAttrCfg.u16RingStartLine = pstOutFrameBufInfo->stFrameData.u16RingBufStartLine;
        stHalDmaBufferAttrCfg.u16FrameIdx = 0;
        MHAL_DISP_DmaSetBufferAttr(pstDevRes->stDmaRes.pDmaObj, &stHalDmaBufferAttrCfg);
        DISP_TRACE(1711, "dma buff addr:[%llx,%llx,%llx] stride:[%d,%d,%d] u16RingBuffHeight:%d u16RingStartLine:%d u16FrameIdx:%d\n",
                   stHalDmaBufferAttrCfg.u64PhyAddr[0], stHalDmaBufferAttrCfg.u64PhyAddr[1], stHalDmaBufferAttrCfg.u64PhyAddr[2],
                   stHalDmaBufferAttrCfg.u32Stride[0], stHalDmaBufferAttrCfg.u32Stride[1], stHalDmaBufferAttrCfg.u32Stride[2],
                   stHalDmaBufferAttrCfg.u16RingBuffHeight, stHalDmaBufferAttrCfg.u16RingStartLine, stHalDmaBufferAttrCfg.u16FrameIdx);
    }
    if (!pstPortRes->bFirstShowFrame)
    {
        MHAL_DISP_InputPortEnable(pstPortRes->pInputPortObj, TRUE);
    }
    if (pstMHALCMDQ)
    {
        stRegFlipCfg.bEnable = TRUE;
        stRegFlipCfg.pCmdqInf = pstMHALCMDQ;
        MHAL_DISP_SetRegFlipConfig(pstDevRes->pDispDevObj, &stRegFlipCfg);
    }
    pstPortRes->pstFiredTask = pstInputTask;
    pstInputTask->pInputTaskDrvPrivData = (void *)pstDevRes->u32ISRNum;
    {
        CamOsTimespec_t stTimeSpec = {0};

        CamOsGetTimeOfDay(&stTimeSpec);
        pstPortRes->u64LastFiredTimeStamp = stTimeSpec.nSec * 1000000 + stTimeSpec.nNanoSec / 1000;
    }
    if (pstPortRes->u64FiredDiff == 0)
    {
        if (pstDevRes->u64CurrentIntTimeStamp > pstInFrameBufInfo->u64Pts)
        {
            pstPortRes->bFramePtsBefore = TRUE;
            pstPortRes->u64FiredDiff = pstDevRes->u64CurrentIntTimeStamp - pstInFrameBufInfo->u64Pts;
        }
        else
        {
            pstPortRes->bFramePtsBefore = FALSE;
            pstPortRes->u64FiredDiff = pstInFrameBufInfo->u64Pts - pstDevRes->u64CurrentIntTimeStamp;
        }
    }
    DISP_TRACE(1762, "[layer:%d port:%d] FiredTask[%p,priv:%d]\n", u8LayerId, u32PortId, pstPortRes->pstFiredTask, (MI_U32)pstPortRes->pstFiredTask->pInputTaskDrvPrivData);
    DISP_UNLOCK_PORT(1770, u8LayerId, u32PortId);
    return E_MI_SYS_TASK_RUNING;

NO_ACK:
    DBG_ERR(1769, "[layer:%d port:%d]rotate sideband msg no ack\n", u8LayerId, u32PortId);
    DISP_UNLOCK_PORT(1774, u8LayerId, u32PortId);
    return E_MI_SYS_TASK_DROP;
}

static MI_S32 _MI_DISP_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pUsrData;

    if (pstDevRes && pstMHALCMDQ)
    {
        MHAL_DISP_RegWaitDoneConfig_t stHalRegWaitDoneCfg;

        stHalRegWaitDoneCfg.u32WaitType = 0;
        stHalRegWaitDoneCfg.pCmdqInf = pstMHALCMDQ;
        MHAL_DISP_SetRegWaitDoneConfig(pstDevRes->pDispDevObj, &stHalRegWaitDoneCfg);
    }
    return MI_SUCCESS;
}

static void _MI_DISP_DebugFinishTaskCntPerSec(MI_DISP_PortRes_t *pstPortRes)
{
    pstPortRes->u32FinishTaskCnt++;
    if (jiffies - pstPortRes->u32FrameCntJiffies > SSTAR_CONFIG_HZ)
    {
        pstPortRes->u8PortFps = pstPortRes->u32FinishTaskCnt;
        pstPortRes->u32FinishTaskCnt = 0;
        pstPortRes->u32FrameCntJiffies = jiffies;
    }
}

static MI_BOOL _MI_DISP_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    return ((u16ReadFence >= u16SwFence) ? (u16ReadFence - u16SwFence) : (u16ReadFence + 0x10000U - u16SwFence)) <= 0x7FFF;
}

static mi_sys_TaskStatus_e _MI_DISP_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U8 u8DevId = 0;
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pUsrData;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    if (!pstDevRes)
    {
        DBG_ERR(1825, "invalid dev\n");
        return E_MI_SYS_TASK_DROP;
    }
    u8DevId = pstDevRes->u8DevId;
    u32ChnId = pstInputTask->u32ChnId;
    u8LayerId = DISP_DEVCHN_TO_LAYER(1831, u8DevId, u32ChnId);
    u32PortId = DISP_CHN_TO_PORT(1832, u32ChnId);
    pstLayerRes = DISP_GET_LAYERRES(1833, u8LayerId);
    pstPortRes = DISP_GET_PORTRES(1834, u8LayerId, u32PortId);
    if (!pstLayerRes || !pstPortRes)
    {
        return E_MI_SYS_TASK_DROP;
    }
    DISP_TRACE(1838, "[chn:%d] FiredTask[%p] OnScreenTask[%p]\n", u32ChnId, pstPortRes->pstFiredTask, pstPortRes->pstOnScreenTask);
    DISP_TRACE(1841, "[chn:%d] [CurIsrNum:%d] Checktask[%p,priv:%d]\n", u32ChnId, pstDevRes->u32ISRNum, pstInputTask, (MI_U32)pstInputTask->pInputTaskDrvPrivData);
    DISP_LOCK_PORT(1844, u8LayerId, u32PortId);
    if (!pstDevRes->bInit || !pstPortRes->bEnable || pstPortRes->bClrAllBuff)
    {
        if (!CAM_OS_TEST_BIT(u32ChnId, chn_release) && pstLayerRes->bLayerEnabled)
        {
            _MI_DISP_WaitDoubleBufFired(u8DevId);
            CAM_OS_SET_BIT(u32ChnId, chn_release);
        }
        if (pstPortRes->pstFiredTask == pstInputTask)
        {
            pstPortRes->pstFiredTask = NULL;
        }
        if (pstPortRes->pstOnScreenTask == pstInputTask)
        {
            pstPortRes->pstOnScreenTask = NULL;
        }
        pstPortRes->u32DropTaskCnt++;
        pstPortRes->LastDropTask = pstInputTask;
        DISP_TRACE(1872, "[chn:%d] release inputtask:%p\n", u32ChnId, pstInputTask);
        DISP_UNLOCK_PORT(1873, u8LayerId, u32PortId);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstPortRes->pstFiredTask)
    {
        MI_BOOL bOnScreenChanged = FALSE;

        if (pstMHALCMDQ)
        {
            MS_U16 u16HwDummyRegVal = 0;

            pstMHALCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstMHALCMDQ, &u16HwDummyRegVal);
            if (_MI_DISP_CheckFenceDone(u16HwDummyRegVal, pstPortRes->pstFiredTask->u16TaskFence))
            {
                bOnScreenChanged = TRUE;
            }
        }
        else if ((MI_U32)pstPortRes->pstFiredTask->pInputTaskDrvPrivData < pstDevRes->u32ISRNum)
        {
            bOnScreenChanged = TRUE;
        }
        if (bOnScreenChanged)
        {
            pstPortRes->pstOnScreenTask = pstPortRes->pstFiredTask;
            pstPortRes->pstFiredTask = NULL;
            if (!pstPortRes->bFirstShowFrame)
            {
                pstPortRes->bFirstShowFrame = TRUE;
                mi_sys_RecodeTimeStamp(0x76c, "DISP_FirstFrameDone");
            }
        }
    }
    if (pstPortRes->pstOnScreenTask != pstInputTask && pstPortRes->pstFiredTask != pstInputTask)
    {
        _MI_DISP_DebugFinishTaskCntPerSec(pstPortRes);
        DISP_TRACE(1911, "[chn:%d] release inputtask:%p\n", u32ChnId, pstInputTask);
        DISP_UNLOCK_PORT(1912, u8LayerId, u32PortId);
        return E_MI_SYS_TASK_DONE;
    }
    if (pstPortRes->eCurrentStatus == E_MI_LAYER_INPUTPORT_STATUS_REFRESH)
    {
        DISP_TRACE(1917, "refresh layer%d input port%d task:%p\n", u8LayerId, u32PortId, pstInputTask);
        DISP_UNLOCK_PORT(1918, u8LayerId, u32PortId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }
    DISP_UNLOCK_PORT(1922, u8LayerId, u32PortId);
    return E_MI_SYS_TASK_RUNING;
}

static mi_sys_TaskStatus_e _MI_DISP_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_DISP_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_DISP_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static MI_S32 _MI_DISP_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(1946, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(1954, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U8 u8DevId = 0;
    MI_U32 u32ChnId = 0;
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pUsrData;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    if (!pstDevRes)
    {
        DBG_ERR(1971, "invalid dev\n");
        return E_MI_ERR_FAILED;
    }
    u8DevId = pstDevRes->u8DevId;
    u32ChnId = pstChnCurInputPort->u32ChnId;
    u8LayerId = DISP_DEVCHN_TO_LAYER(1976, u8DevId, u32ChnId);
    u32PortId = DISP_CHN_TO_PORT(1977, u32ChnId);
    pstPortRes = DISP_GET_PORTRES(1978, u8LayerId, u32PortId);
    if (pstPortRes)
    {
        pstPortRes->pstBindChnPortInfo = pstChnPeerOutputPort;
    }
    else
    {
        DBG_ERR(1983, "LayerId:%d PortId:%d is Invaild\n", u8LayerId, u32PortId);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_DISP_DevRes_t *pstSrcDevRes = DISP_GET_DEVRES(1998, pstChnCurOutputPort->u32DevId);
    MI_DISP_DevRes_t *pstDstDevRes = DISP_GET_DEVRES(1999, pstChnPeerInputPort->u32DevId);
    MI_DISP_PortRes_t *pstPeerInputPortRes = NULL;
    MI_DISP_DmaRes_t *pstDmaRes = NULL;

    if (!pstSrcDevRes || !pstDstDevRes)
    {
        DBG_ERR(2005, "invalid dev\n");
        return E_MI_ERR_FAILED;
    }
    pstDmaRes = &pstSrcDevRes->stDmaRes;
    u8LayerId = DISP_DEVCHN_TO_LAYER(2010, pstChnPeerInputPort->u32DevId, pstChnPeerInputPort->u32ChnId);
    u32PortId = DISP_CHN_TO_PORT(2011, pstChnPeerInputPort->u32ChnId);
    pstPeerInputPortRes = DISP_GET_PORTRES(2012, u8LayerId, u32PortId);
    if (pstPeerInputPortRes && pstChnCurOutputPort->u32DevId == 0 && pstChnCurOutputPort->u32ChnId == 0 && pstChnPeerInputPort->u32DevId == 1)
    {
        if ((pstBindSetting->u32BindMode & E_MI_SYS_BIND_TYPE_HW_RING) && pstChnPeerInputPort->u32ChnId == MI_DISP_SUBLAYER_CHN)
        {
            pstDmaRes->u32BindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
            DBG_INFO(2027, "ring mode bind\n");
        }
        else if ((pstBindSetting->u32BindMode & E_MI_SYS_BIND_TYPE_FRAME_BASE) && pstChnPeerInputPort->u32ChnId < MI_DISP_SUBLAYER_CHN)
        {
            pstDmaRes->u32BindMode |= E_MI_SYS_BIND_TYPE_FRAME_BASE;
            DBG_INFO(2034, "frame mode bind\n");
        }
        else
        {
            pstDmaRes->u32BindMode = 0;
            return E_MI_ERR_FAILED;
        }
        if (pstDmaRes->u32BindMode)
        {
            MHAL_DISP_DmaBindConfig_t stHalDmaBindCfg;

            pstDmaRes->u32OutputWidth = pstPeerInputPortRes->stInputPortAttr.u16SrcWidth;
            pstDmaRes->u32OutputHeight = pstPeerInputPortRes->stInputPortAttr.u16SrcHeight;
            MHAL_DISP_DmaCreateInstance(&gstDispHalAlloc, 0, &pstDmaRes->pDmaObj);
            stHalDmaBindCfg.pSrcDevCtx = pstSrcDevRes->pDispDevObj;
            stHalDmaBindCfg.pDestDevCtx = pstDstDevRes->pDispDevObj;
            MHAL_DISP_DmaBind(pstDmaRes->pDmaObj, &stHalDmaBindCfg);
            mi_sys_EnableOutputPort(pstSrcDevRes->hDevSysHandle, 0, 0, 0);
        }
        return MI_SUCCESS;
    }
    return E_MI_ERR_FAILED;
}

static MI_S32 _MI_DISP_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_DISP_DevRes_t *pstDevRes = NULL;

    pstDevRes = DISP_GET_DEVRES(2069, u32DevId);
    if (!pstDevRes)
    {
        return E_MI_ERR_FAILED;
    }
    handle.OnPrintOut(handle, "============================== disp dev info ============================\n");
    handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "DevStatus", "IrqNum", "IrqCnt", "BgColor");
    handle.OnPrintOut(handle, "%10d", pstDevRes->bDISPEnabled);
    handle.OnPrintOut(handle, "%15d", pstDevRes->u32DevIrq);
    handle.OnPrintOut(handle, "%15d", pstDevRes->u32ISRNum);
    handle.OnPrintOut(handle, "%15x\n", pstDevRes->u32BgColor);
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI))
    {
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s\n", "Interface", "DevTiming", "CscMatrix", "Luma", "Contrast", "Hue", "Saturation", "Sharpness");
        handle.OnPrintOut(handle, "%10s", "HDMI");
        handle.OnPrintOut(handle, "%15s", DISP_TIMING_NAME(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_HDMI]));
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.eCscMatrix);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.u32Luma);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.u32Contrast);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.u32Hue);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.u32Saturation);
        handle.OnPrintOut(handle, "%15d\n", pstDevRes->stHdmiParam.u32Sharpness);
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD))
    {
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s\n", "Interface", "DevTiming", "CscMatrix", "Luma", "Contrast", "Hue", "Saturation", "Sharpness");
        handle.OnPrintOut(handle, "%10s", "LCD");
        handle.OnPrintOut(handle, "%15s", DISP_TIMING_NAME(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_LCD]));
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.eCscMatrix);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.u32Luma);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.u32Contrast);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.u32Hue);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.u32Saturation);
        handle.OnPrintOut(handle, "%15d\n", pstDevRes->stLcdParam.u32Sharpness);
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA))
    {
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "Interface", "DevTiming", "CscMatrix", "Luma", "Contrast", "Hue", "Saturation", "Sharpness", "Gain");
        handle.OnPrintOut(handle, "%10s", "VGA");
        handle.OnPrintOut(handle, "%15s", DISP_TIMING_NAME(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_VGA]));
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.eCscMatrix);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.u32Luma);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.u32Contrast);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.u32Hue);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.u32Saturation);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.u32Sharpness);
        handle.OnPrintOut(handle, "%15d\n", pstDevRes->stVgaParam.u32Gain);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 u8LayerId = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    pstDevRes = DISP_GET_DEVRES(2127, u32DevId);
    if (!pstDevRes)
    {
        return E_MI_ERR_FAILED;
    }
    if (!CAM_OS_LIST_EMPTY(&pstDevRes->stBindedLayer))
    {
        struct CamOsListHead_t *pstPos = NULL;
        struct CamOsListHead_t *n = NULL;

        handle.OnPrintOut(handle, "================================ disp layer info ===========================\n");
        handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "LayerId", "BindedDevID", "LayerWidth", "LayerHeight");
        CAM_OS_LIST_FOR_EACH_SAFE(pstPos, n, &pstDevRes->stBindedLayer)
        {
            pstLayerRes = CAM_OS_LIST_ENTRY(pstPos, MI_DISP_LayerRes_t, stLayerNode);
            if (pstLayerRes->bLayerEnabled)
            {
                u8LayerId = pstLayerRes->u8LayerID;
                handle.OnPrintOut(handle, "%10d", u8LayerId);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->u8BindedDevID);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width);
                handle.OnPrintOut(handle, "%15d\n", pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Height);
            }
        }
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s\n", "LayerId", "LayDispWidth", "LayDispHeight", "Toleration", "rotatemode");
        CAM_OS_LIST_FOR_EACH_SAFE(pstPos, n, &pstDevRes->stBindedLayer)
        {
            pstLayerRes = CAM_OS_LIST_ENTRY(pstPos, MI_DISP_LayerRes_t, stLayerNode);
            if (pstLayerRes->bLayerEnabled)
            {
                u8LayerId = pstLayerRes->u8LayerID;
                handle.OnPrintOut(handle, "%10d", u8LayerId);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Width);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Height);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->u32Toleration);
                handle.OnPrintOut(handle, "%15s\n", DISP_ROTATE_NAME(pstLayerRes->stRotateConfig.eRotateMode));
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 u8LayerId = 0, u32InPortId = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    pstDevRes = DISP_GET_DEVRES(2173, u32DevId);
    if (!pstDevRes)
    {
        return E_MI_ERR_FAILED;
    }
    if (!CAM_OS_LIST_EMPTY(&pstDevRes->stBindedLayer))
    {
        struct CamOsListHead_t *pstPos = NULL;
        struct CamOsListHead_t *n = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pstPos, n, &pstDevRes->stBindedLayer)
        {
            pstLayerRes = CAM_OS_LIST_ENTRY(pstPos, MI_DISP_LayerRes_t, stLayerNode);
            u8LayerId = pstLayerRes->u8LayerID;
            handle.OnPrintOut(handle, "--------------------------------- disp layer[%d] port Info ---------------------------------\n", u8LayerId);
            handle.OnPrintOut(handle, "%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s\n", "PortId", "enable", "CurStatus", "src_w", "src_h", "crop_x", "crop_y", "crop_w", "crop_h", "show_x", "show_y", "show_w", "show_h");
            for (u32InPortId = 0; u32InPortId < MI_DISP_INPUTPORT_NUM; u32InPortId++)
            {
                pstPortRes = DISP_GET_PORTRES(2188, u8LayerId, u32InPortId);
                if (pstPortRes->pInputPortObj)
                {
                    handle.OnPrintOut(handle, "%10d", u32InPortId);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->bEnable);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->eCurrentStatus);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.u16SrcWidth);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.u16SrcHeight);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stCropWin.u16X);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stCropWin.u16Y);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stCropWin.u16Width);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stCropWin.u16Height);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.stDispWin.u16X);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.stDispWin.u16Y);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.stDispWin.u16Width);
                    handle.OnPrintOut(handle, "%10d\n", pstPortRes->stInputPortAttr.stDispWin.u16Height);
                }
            }
            handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "PortId", "RecvBufCnt", "RecvBuf_W", "RecvBuf_H", "Content_W", "Content_H", "RecvBufStride", "PixFmt", "syncmode");
            for (u32InPortId = 0; u32InPortId < MI_DISP_INPUTPORT_NUM; u32InPortId++)
            {
                pstPortRes = DISP_GET_PORTRES(2209, u8LayerId, u32InPortId);
                if (pstPortRes->pInputPortObj)
                {
                    handle.OnPrintOut(handle, "%10d", u32InPortId);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32InportRecvBufCnt);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32RecvBufWidth);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32RecvBufHeight);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32ContentWidth);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32ContentHeight);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32RecvBufStride);
                    handle.OnPrintOut(handle, "%15s", DISP_PIXEL_NAME(pstPortRes->stDispCheckBuffInfo.ePixFormat));
                    handle.OnPrintOut(handle, "%15s\n", DISP_SYNCMODE_NAME(pstPortRes->eSyncMode));
                }
            }
            handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s\n", "PortId", "OnScreenTask", "FiredTask", "LastDropTask", "DropTaskCnt", "StepTaskCnt", "bClearAllTask", "fps");
            for (u32InPortId = 0; u32InPortId < MI_DISP_INPUTPORT_NUM; u32InPortId++)
            {
                pstPortRes = DISP_GET_PORTRES(2226, u8LayerId, u32InPortId);
                if (pstPortRes->pInputPortObj)
                {
                    handle.OnPrintOut(handle, "%10d", u32InPortId);
                    handle.OnPrintOut(handle, "%15p", pstPortRes->pstOnScreenTask);
                    handle.OnPrintOut(handle, "%15p", pstPortRes->pstFiredTask);
                    handle.OnPrintOut(handle, "%15p", pstPortRes->LastDropTask);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->u32DropTaskCnt);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->u32StepTaskCnt);
                    handle.OnPrintOut(handle, "%15d", pstPortRes->bClrAllBuff);
                    handle.OnPrintOut(handle, "%15d\n", pstPortRes->u8PortFps);
                }
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DebugGetScreenFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U8 u8DeviceId = 0;
    MI_U8 u8LayerId = 0;
    char *FilePath = NULL;
    MI_DISP_VideoFrame_t stScreenVideoFrame;
    MI_U32 u32Size = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;

    if (argc < 4)
    {
        DBG_ERR(2261, "1.DeviceID 2.LAYERID 3.SCREEN FILE PATH\n");
        return s32Ret;
    }
    u8DeviceId = CamOsStrtoul(argv[1], NULL, 10);
    u8LayerId = CamOsStrtoul(argv[2], NULL, 10);
    FilePath = argv[3];
    pstLayerRes = DISP_GET_LAYERRES(2269, u8LayerId);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    handle.OnPrintOut(handle, "DeviceID(%d), LayerID(%d), FilePath(%s)\r\n", u8DeviceId, u8LayerId, FilePath);
    u32Size = pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width * pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Height * 2;
    stScreenVideoFrame.u32Width = pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width;
    stScreenVideoFrame.u32Height = pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Height;
    stScreenVideoFrame.u32Size = u32Size;
    stScreenVideoFrame.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
    stScreenVideoFrame.u32Stride = pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width * 2;
    if (mi_sys_MMA_Alloc(NULL, "disp-screenLayer", u32Size, &stScreenVideoFrame.aphyAddr) != MI_SUCCESS)
    {
        DBG_ERR(2283, "[BUF_ERROR]Error!! DISP SCREEN LAYER BUFFER NULL!\n");
        return s32Ret;
    }
    stScreenVideoFrame.pavirAddr = mi_sys_Vmap(stScreenVideoFrame.aphyAddr, u32Size, FALSE);
    if (!stScreenVideoFrame.pavirAddr)
    {
        DBG_ERR(2290, "[BUF_ERROR]Error!! map DISP SCREEN LAYER BUFFER!\n");
        mi_sys_MMA_Free(stScreenVideoFrame.aphyAddr);
        return s32Ret;
    }
    {
        struct file *pFile = NULL;
        mm_segment_t tFs;
        loff_t pos = 0;
        ssize_t writeBytes;

        pFile = filp_open(FilePath, O_CREAT | O_RDWR, 0644);
        if (IS_ERR(pFile))
        {
            DBG_ERR(2308, "Create file:%s error.\n", FilePath);
            return s32Ret;
        }
        tFs = get_fs();
        set_fs(KERNEL_DS);
        writeBytes = vfs_write(pFile, stScreenVideoFrame.pavirAddr, stScreenVideoFrame.u32Size, &pos);
        filp_close(pFile, NULL);
        set_fs(tFs);
    }
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetCsc(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_HdmiParam_t stHdmiParam;
    MI_DISP_LcdParam_t stLcdParam;
    MI_DISP_VgaParam_t stVgaParam;

    MI_SYS_BUG_ON(2335, handle.OnPrintOut == NULL);
    if (argc < 9)
    {
        DBG_ERR(2339, "1.DeviceID 2.CscMatrix 3.Contrast 4.Hue 5.Luma 6.Saturation 7.Sharpness 8.Gain\n");
        return s32Ret;
    }
    DispDev = CamOsStrtoul(argv[1], NULL, 10);
    pstDevRes = DISP_GET_DEVRES(2344, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI))
    {
        if (MI_DISP_IMPL_GetHdmiParam(DispDev, &stHdmiParam) != MI_SUCCESS)
        {
            DBG_ERR(2353, "MI_DISP_IMPL_GetHdmiParam Fail !!!\n");
            return s32Ret;
        }
        stHdmiParam.stCsc.eCscMatrix = CamOsStrtoul(argv[2], NULL, 10);
        stHdmiParam.stCsc.u32Contrast = CamOsStrtoul(argv[3], NULL, 10);
        stHdmiParam.stCsc.u32Hue = CamOsStrtoul(argv[4], NULL, 10);
        stHdmiParam.stCsc.u32Luma = CamOsStrtoul(argv[5], NULL, 10);
        stHdmiParam.stCsc.u32Saturation = CamOsStrtoul(argv[6], NULL, 10);
        stHdmiParam.u32Sharpness = CamOsStrtoul(argv[7], NULL, 10);
        if (MI_DISP_IMPL_SetHdmiParam(DispDev, &stHdmiParam) != MI_SUCCESS)
        {
            DBG_ERR(2366, "MI_DISP_IMPL_SetHdmiParam Fail !!!\n");
            return s32Ret;
        }
        handle.OnPrintOut(handle, "set csc eCscMatrix:%d u32Contrast:%d u32Hue:%d u32Luma:%d u32Saturation:%d u32Sharpness:%d\n",
                          stHdmiParam.stCsc.eCscMatrix, stHdmiParam.stCsc.u32Contrast, stHdmiParam.stCsc.u32Hue,
                          stHdmiParam.stCsc.u32Luma, stHdmiParam.stCsc.u32Saturation, stHdmiParam.u32Sharpness);
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD))
    {
        if (MI_DISP_IMPL_GetLcdParam(DispDev, &stLcdParam) != MI_SUCCESS)
        {
            DBG_ERR(2382, "MI_DISP_IMPL_GetLcdParam Fail !!!\n");
            return s32Ret;
        }
        stLcdParam.stCsc.eCscMatrix = CamOsStrtoul(argv[2], NULL, 10);
        stLcdParam.stCsc.u32Contrast = CamOsStrtoul(argv[3], NULL, 10);
        stLcdParam.stCsc.u32Hue = CamOsStrtoul(argv[4], NULL, 10);
        stLcdParam.stCsc.u32Luma = CamOsStrtoul(argv[5], NULL, 10);
        stLcdParam.stCsc.u32Saturation = CamOsStrtoul(argv[6], NULL, 10);
        stLcdParam.u32Sharpness = CamOsStrtoul(argv[7], NULL, 10);
        if (MI_DISP_IMPL_SetLcdParam(DispDev, &stLcdParam) != MI_SUCCESS)
        {
            DBG_ERR(2395, "MI_DISP_IMPL_SetLcdParam Fail !!!\n");
            return s32Ret;
        }
        handle.OnPrintOut(handle, "set csc eCscMatrix:%d u32Contrast:%d u32Hue:%d u32Luma:%d u32Saturation:%d u32Sharpness:%d\n",
                          stLcdParam.stCsc.eCscMatrix, stLcdParam.stCsc.u32Contrast, stLcdParam.stCsc.u32Hue,
                          stLcdParam.stCsc.u32Luma, stLcdParam.stCsc.u32Saturation, stLcdParam.u32Sharpness);
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA))
    {
        if (MI_DISP_IMPL_GetVgaParam(DispDev, &stVgaParam) != MI_SUCCESS)
        {
            DBG_ERR(2411, "MI_DISP_IMPL_GetVgaParam Fail !!!\n");
            return s32Ret;
        }
        stVgaParam.stCsc.eCscMatrix = CamOsStrtoul(argv[2], NULL, 10);
        stVgaParam.stCsc.u32Contrast = CamOsStrtoul(argv[3], NULL, 10);
        stVgaParam.stCsc.u32Hue = CamOsStrtoul(argv[4], NULL, 10);
        stVgaParam.stCsc.u32Luma = CamOsStrtoul(argv[5], NULL, 10);
        stVgaParam.stCsc.u32Saturation = CamOsStrtoul(argv[6], NULL, 10);
        stVgaParam.u32Sharpness = CamOsStrtoul(argv[7], NULL, 10);
        stVgaParam.u32Gain = CamOsStrtoul(argv[8], NULL, 10);
        if (MI_DISP_IMPL_SetVgaParam(DispDev, &stVgaParam) != MI_SUCCESS)
        {
            DBG_ERR(2425, "MI_DISP_IMPL_SetVgaParam Fail !!!\n");
            return s32Ret;
        }
        handle.OnPrintOut(handle, "set csc eCscMatrix:%d u32Contrast:%d u32Hue:%d u32Luma:%d u32Saturation:%d u32Sharpness:%d u32Gain:%d\n",
                          stVgaParam.stCsc.eCscMatrix, stVgaParam.stCsc.u32Contrast, stVgaParam.stCsc.u32Hue,
                          stVgaParam.stCsc.u32Luma, stVgaParam.stCsc.u32Saturation, stVgaParam.u32Sharpness, stVgaParam.u32Gain);
    }
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetColorTempInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8DevId = 0;
    MI_DISP_ColorTemperature_t stColortTempInfo;

    memset(&stColortTempInfo, 0, sizeof(MI_DISP_ColorTemperature_t));
    MI_SYS_BUG_ON(2450, handle.OnPrintOut == NULL);
    if (argc >= 8)
    {
        u8DevId = CamOsStrtoul(argv[1], NULL, 10);
        if (DISP_CHECK_DEVID(2455, u8DevId))
        {
            return E_MI_ERR_FAILED;
        }
        stColortTempInfo.u16BlueOffset = CamOsStrtoul(argv[2], NULL, 10);
        stColortTempInfo.u16GreenOffset = CamOsStrtoul(argv[3], NULL, 10);
        stColortTempInfo.u16RedOffset = CamOsStrtoul(argv[4], NULL, 10);
        stColortTempInfo.u16BlueColor = CamOsStrtoul(argv[5], NULL, 10);
        stColortTempInfo.u16GreenColor = CamOsStrtoul(argv[6], NULL, 10);
        stColortTempInfo.u16RedColor = CamOsStrtoul(argv[7], NULL, 10);
        handle.OnPrintOut(handle, "Dev %d, BGR offset(%d,%d,%d), BGR Color(%d,%d,%d)!!!\n", u8DevId,
                          stColortTempInfo.u16BlueOffset, stColortTempInfo.u16GreenOffset, stColortTempInfo.u16RedOffset,
                          stColortTempInfo.u16BlueColor, stColortTempInfo.u16GreenColor, stColortTempInfo.u16RedColor);
        MI_DISP_IMPL_DeviceSetColorTempeture(u8DevId, &stColortTempInfo);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "please set dev[0], BGR-offset[1,2,3], BGR-Color[4,5,6]\n");
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetBgColor(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_U32 u32BgColor = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    if (argc < 3)
    {
        DBG_ERR(2490, "1.DeviceID 2.Bgcolor\n");
        return s32Ret;
    }
    DispDev = CamOsStrtoul(argv[1], NULL, 10);
    u32BgColor = CamOsStrtoul(argv[2], NULL, 10);
    pstDevRes = DISP_GET_DEVRES(2496, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    if (MHAL_DISP_DeviceSetBackGroundColor(pstDevRes->pDispDevObj, u32BgColor) != TRUE)
    {
        DBG_ERR(2502, "Hal Set backcolor fail!!!\n");
        return s32Ret;
    }
    pstDevRes->u32BgColor = u32BgColor;
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugStopGetInBuff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2519, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        pstPortRes = DISP_GET_PORTRES(2525, u8LayerId, u8PortId);
        if (!pstPortRes)
        {
            return E_MI_ERR_FAILED;
        }
        if (!strcmp(argv[3], "ON") || !strcmp(argv[3], "on") || !strcmp(argv[3], "1"))
        {
            if (pstPortRes->bStopGetInBuf == FALSE)
            {
                pstPortRes->bStopGetInBuf = TRUE;
                handle.OnPrintOut(handle, "layerid:%d portid:%d bStopGetInBuf:%d\n", u8LayerId, u8PortId, pstPortRes->bStopGetInBuf);
            }
        }
        if (!strcmp(argv[3], "OFF") || !strcmp(argv[3], "off") || !strcmp(argv[3], "0"))
        {
            if (pstPortRes->bStopGetInBuf == TRUE)
            {
                pstPortRes->bStopGetInBuf = FALSE;
                handle.OnPrintOut(handle, "layerid:%d portid:%d bStopGetInBuf:%d\n", u8LayerId, u8PortId, pstPortRes->bStopGetInBuf);
            }
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static void _MI_DISP_CheckFramePts(MI_SYS_BufInfo_t *pstBufInfo, MI_U8 LayerID, MI_U8 InPortID)
{
    MI_DISP_PortRes_t *pstPortRes = DISP_GET_PORTRES(2558, LayerID, InPortID);
    stDispCheckFramePts_t *pstCheckFramePts = NULL;

    if (pstPortRes)
    {
        pstCheckFramePts = &pstPortRes->stDispCheckFramePts;
        if (pstCheckFramePts->bCheckFramePts == TRUE)
        {
            pstCheckFramePts->u32CheckFramePtsBufCnt++;
            pstCheckFramePts->u64Pts = pstBufInfo->u64Pts;
            CamOsPrintf("\033[1;31m[MI DISP PROCFS]:LayerID %d, PortID %d, receive buffer ID = %u, PTS = %lld\n\033[0m", LayerID, InPortID, pstCheckFramePts->u32CheckFramePtsBufCnt, pstCheckFramePts->u64Pts);
        }
    }
}

static MI_S32 _MI_DISP_DebugCheckFramePts(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerID = 0;
    MI_U8 u8PortID = 0;
    stDispCheckFramePts_t *pstCheckFramePts = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2583, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        u8LayerID = CamOsStrtoul(argv[1], NULL, 10);
        u8PortID = CamOsStrtoul(argv[2], NULL, 10);
        pstPortRes = DISP_GET_PORTRES(2589, u8LayerID, u8PortID);
        if (!pstPortRes || pstPortRes->bEnable != TRUE)
        {
            return E_MI_ERR_FAILED;
        }
        pstCheckFramePts = &pstPortRes->stDispCheckFramePts;
        if (!strcmp(argv[3], "ON") && pstCheckFramePts->bCheckFramePts == FALSE)
        {
            pstCheckFramePts->u32CheckFramePtsBufCnt = 0;
            pstCheckFramePts->bCheckFramePts = TRUE;
            handle.OnPrintOut(handle, "LayerID %d PortID %d bCheckFramePts %d \r\n", u8LayerID, u8PortID, pstCheckFramePts->bCheckFramePts);
        }
        else if (!strcmp(argv[3], "OFF") && pstCheckFramePts->bCheckFramePts == TRUE)
        {
            pstCheckFramePts->bCheckFramePts = FALSE;
            handle.OnPrintOut(handle, "LayerID %d PortID %d bCheckFramePts %d \r\n", u8LayerID, u8PortID, pstCheckFramePts->bCheckFramePts);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static struct file *_MI_DISP_OpenFile(const char *pathname, int open_for_write)
{
    struct file *fp = NULL;

    fp = filp_open(pathname, open_for_write ? (O_WRONLY | O_CREAT | O_TRUNC) : O_RDONLY, 0644);
    if (IS_ERR(fp))
    {
        DBG_ERR(2627, "Open File Faild,PTR_ERR_fp=%d\n", (int)PTR_ERR(fp));
        return NULL;
    }
    fp->f_op->llseek(fp, 0, SEEK_SET);
    return fp;
}

static void _MI_DISP_CloseFile(struct file *filehandle)
{
    filp_close(filehandle, NULL);
}

static void _MI_DISP_DumpFrame(MI_SYS_BufInfo_t *pstBufInfo, MI_U8 LayerID, MI_U8 InPortID)
{
    char *dst_buf = NULL;
    MI_S8 s8FilePath[128];
    MI_U8 *pu8DumpRootPath = NULL;
    MI_U32 u32BufSize = 0;
    struct file *hFileHandle = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    pstPortRes = DISP_GET_PORTRES(2656, LayerID, InPortID);
    if (pstPortRes && pstPortRes->bDumpFrame)
    {
        pstPortRes->bDumpFrame = FALSE;
        pu8DumpRootPath = pstPortRes->pu8DumpFramePath;
        sprintf(s8FilePath, "%s/dump_disp_layer%d_inport%d_frame.yuv", pu8DumpRootPath, LayerID, InPortID);
        hFileHandle = _MI_DISP_OpenFile(s8FilePath, 1);
        if (!hFileHandle)
        {
            DISP_TRACE(2666, "disp dumpframe open file failed\n");
            return;
        }
        DISP_TRACE(2671, "dumpframe(width:%d height:%d stride:%d) to %s\n", pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32Stride[0], s8FilePath);
        if (pstBufInfo->stFrameData.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && pstBufInfo->stFrameData.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            DISP_TRACE(2676, "%s:%d ePixelFormat %d not support!\n", __FUNCTION__, 0xa74, pstBufInfo->stFrameData.ePixelFormat);
            return;
        }
        if (!pstBufInfo->stFrameData.pVirAddr[0])
        {
            pstBufInfo->stFrameData.pVirAddr[0] = mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0], pstBufInfo->stFrameData.u32BufSize, FALSE);
        }
        dst_buf = pstBufInfo->stFrameData.pVirAddr[0];
        if (dst_buf)
        {
            mm_segment_t fs = get_fs();

            set_fs(KERNEL_DS);
            u32BufSize = pstBufInfo->stFrameData.u32BufSize;
            if (u32BufSize != vfs_write(hFileHandle, pstBufInfo->stFrameData.pVirAddr[0], u32BufSize, &hFileHandle->f_pos))
            {
                DISP_TRACE(2693, "write file failed\n");
                set_fs(fs);
                return;
            }
            DISP_TRACE(2699, "dump frame buff(width:%d height:%d stride:%d) success\n", pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32Stride[0]);
            set_fs(fs);
            _MI_DISP_CloseFile(hFileHandle);
            mi_sys_UnVmap(pstBufInfo->stFrameData.pVirAddr[0]);
            pstBufInfo->stFrameData.pVirAddr[0] = NULL;
        }
    }
}

static MI_S32 _MI_DISP_DebugDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2716, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        pstPortRes = DISP_GET_PORTRES(2721, u8LayerId, u8PortId);
        if (!pstPortRes)
        {
            return E_MI_ERR_FAILED;
        }
        strcpy(pstPortRes->pu8DumpFramePath, argv[3]);
        pstPortRes->bDumpFrame = TRUE;
        handle.OnPrintOut(handle, "dumpframe layerid:%d portid:%d\n", u8LayerId, u8PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetRotateMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_DISP_RotateConfig_t stRotateConfig;

    MI_SYS_BUG_ON(2745, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        if (DISP_CHECK_LAYERID(2749, u8LayerId))
        {
            return E_MI_ERR_FAILED;
        }
        switch (CamOsStrtoul(argv[2], NULL, 10))
        {
            case 0:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
                break;
            case 1:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_90;
                break;
            case 2:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_270;
                break;
            default:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
                break;
        }
        if (MI_DISP_IMPL_SetVideoLayerRotateMode(u8LayerId, &stRotateConfig) != MI_SUCCESS)
        {
            handle.OnPrintOut(handle, "layer:%d setrotatemode failed\n", u8LayerId);
            s32Ret = E_MI_ERR_FAILED;
        }
        else
        {
            handle.OnPrintOut(handle, "layer:%d setrotatemode:%d\n", u8LayerId, stRotateConfig.eRotateMode);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetInputPortCrop(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;
    MI_DISP_VidWinRect_t stCropWin;

    MI_SYS_BUG_ON(2793, handle.OnPrintOut == NULL);
    if (argc >= 7)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        if (DISP_CHECK_LAYERID(2798, u8LayerId))
        {
            return E_MI_ERR_FAILED;
        }
        if (DISP_CHECK_PORTID(2799, u8PortId))
        {
            return E_MI_ERR_FAILED;
        }
        stCropWin.u16X = CamOsStrtoul(argv[3], NULL, 10);
        stCropWin.u16Y = CamOsStrtoul(argv[4], NULL, 10);
        stCropWin.u16Width = CamOsStrtoul(argv[5], NULL, 10);
        stCropWin.u16Height = CamOsStrtoul(argv[6], NULL, 10);
        if (MI_DISP_IMPL_SetZoomInWindow(u8LayerId, u8PortId, &stCropWin) != MI_SUCCESS)
        {
            handle.OnPrintOut(handle, "layer:%d port:%d setcropwin failed\n", u8LayerId, u8PortId);
            s32Ret = E_MI_ERR_FAILED;
        }
        else
        {
            handle.OnPrintOut(handle, "layer:%d port:%d setcropwin:(%d,%d,%d,%d)\n", u8LayerId, u8PortId, stCropWin.u16X, stCropWin.u16Y, stCropWin.u16Width, stCropWin.u16Height);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugHideInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;

    MI_SYS_BUG_ON(2832, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        if (DISP_CHECK_LAYERID(2837, u8LayerId))
        {
            return E_MI_ERR_FAILED;
        }
        if (DISP_CHECK_PORTID(2838, u8PortId))
        {
            return E_MI_ERR_FAILED;
        }
        MI_DISP_IMPL_HideInputPort(u8LayerId, u8PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugShowInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;

    MI_SYS_BUG_ON(2861, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        if (DISP_CHECK_LAYERID(2866, u8LayerId))
        {
            return E_MI_ERR_FAILED;
        }
        if (DISP_CHECK_PORTID(2867, u8PortId))
        {
            return E_MI_ERR_FAILED;
        }
        MI_DISP_IMPL_ShowInputPort(u8LayerId, u8PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugPauseInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;

    MI_SYS_BUG_ON(2890, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        if (DISP_CHECK_LAYERID(2895, u8LayerId))
        {
            return E_MI_ERR_FAILED;
        }
        if (DISP_CHECK_PORTID(2896, u8PortId))
        {
            return E_MI_ERR_FAILED;
        }
        MI_DISP_IMPL_PauseInputPort(u8LayerId, u8PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugResumeInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;

    MI_SYS_BUG_ON(2919, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        if (DISP_CHECK_LAYERID(2924, u8LayerId))
        {
            return E_MI_ERR_FAILED;
        }
        if (DISP_CHECK_PORTID(2925, u8PortId))
        {
            return E_MI_ERR_FAILED;
        }
        MI_DISP_IMPL_ResumeInputPort(u8LayerId, u8PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugStepInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;

    MI_SYS_BUG_ON(2948, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        if (DISP_CHECK_LAYERID(2953, u8LayerId))
        {
            return E_MI_ERR_FAILED;
        }
        if (DISP_CHECK_PORTID(2954, u8PortId))
        {
            return E_MI_ERR_FAILED;
        }
        MI_DISP_IMPL_StepInputPort(u8LayerId, u8PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugClearInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;

    MI_SYS_BUG_ON(2977, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        if (DISP_CHECK_LAYERID(2982, u8LayerId))
        {
            return E_MI_ERR_FAILED;
        }
        if (DISP_CHECK_PORTID(2983, u8PortId))
        {
            return E_MI_ERR_FAILED;
        }
        handle.OnPrintOut(handle, "clear buff layerid:%d portid:%d\n", u8LayerId, u8PortId);
        MI_DISP_IMPL_ClearInputPortBuffer(u8LayerId, u8PortId, FALSE);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetInputPortSyncMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(3009, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        u8LayerId = CamOsStrtoul(argv[1], NULL, 10);
        u8PortId = CamOsStrtoul(argv[2], NULL, 10);
        pstPortRes = DISP_GET_PORTRES(3014, u8LayerId, u8PortId);
        if (!pstPortRes)
        {
            return E_MI_ERR_FAILED;
        }
        if (!strcmp(argv[3], "0"))
        {
            pstPortRes->eSyncMode = E_MI_DISP_SYNC_MODE_FREE_RUN;
        }
        else if (!strcmp(argv[3], "1"))
        {
            pstPortRes->eSyncMode = E_MI_DISP_SYNC_MODE_CHECK_PTS;
        }
        else
        {
            pstPortRes->eSyncMode = E_MI_DISP_SYNC_MODE_INVALID;
        }
        handle.OnPrintOut(handle, "layer[%d] port[%d] sync mode[%s]\n", u8LayerId, u8PortId, DISP_SYNCMODE_NAME(pstPortRes->eSyncMode));
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugTraceOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(3041, handle.OnPrintOut == NULL);
    if (argc >= 2)
    {
        if (!strcmp(argv[1], "on") || !strcmp(argv[1], "ON") || !strcmp(argv[1], "1"))
        {
            gbDispDebugOn = TRUE;
        }
        else if (!strcmp(argv[1], "off") || !strcmp(argv[1], "OFF") || !strcmp(argv[1], "0"))
        {
            gbDispDebugOn = FALSE;
        }
        else
        {
            handle.OnPrintOut(handle, "Invaild command param\n");
            gbDispDebugOn = FALSE;
        }
        handle.OnPrintOut(handle, "disp debug:%s\n", gbDispDebugOn ? "on" : "off");
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    handle.OnPrintOut(handle, "CatModuleInfo: cat /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "GetCapFrame: echo getcapframe [devid] [layerid] [path] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "CheckFramePts: echo checkframepts [layeid] [portid] [ON/OFF] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "Dumpframe: echo dumpframe [layerid] [portid] [path] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "StopGetBuff: echo stopgetbuff [layerid] [portid] [ON/OFF] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "SetBgcolor: echo bgcolor [devid] [value] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "SetCsc: echo csc [devid] [CscMatrix] [Contrast] [Hue] [Luma] [Saturation] [Sharpness] [Gain] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "setcolortemp: echo colortemp [devid] [BlueOffset] [GreenOffset] [RedOffset] [BlueColor] [GreenColor] [RedColor] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "setrotatemode: echo rotate [layerid] [0/1/2] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "setcrop: echo crop [layerid] [portid] [x] [y] [width] [height] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "hideport: echo hide [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "showport: echo show [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "pauseport: echo pause [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "resumeport: echo resume [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "stepport: echo step [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "clearport: echo clear [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    return MI_SUCCESS;
}

static void _MI_DISP_DevISR(u32 eIntNum, void *pstDevParam)
{
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pstDevParam;
    MHAL_DISP_IRQFlag_t stDevIrqFlag;

    if (!pstDevRes)
    {
        DBG_ERR(3104, "NULL Pointer: dev_id!!!\n");
        return;
    }
    if (pstDevRes->pDispDevObj)
    {
        MHAL_DISP_GetDevIrqFlag(pstDevRes->pDispDevObj, &stDevIrqFlag);
        if (stDevIrqFlag.u32IrqFlag & stDevIrqFlag.u32IrqMask)
        {
            if (!MHAL_DISP_ClearDevInterrupt(pstDevRes->pDispDevObj, &stDevIrqFlag))
            {
                DBG_ERR(3117, "[%s %d] Clear Dev Int Fail!!!!\n", __FUNCTION__, 0xc2d);
                return;
            }
            pstDevRes->u32ISRNum++;
            if (pstDevRes->hDevSysHandle)
            {
                mi_sys_NotifyWakeupISREvent(pstDevRes->hDevSysHandle, pstDevRes->stDevPassRes.u8PassId);
            }
            pstDevRes->u64LastIntTimeStamp = pstDevRes->u64CurrentIntTimeStamp;
            {
                CamOsTimespec_t stTimeSpec = {0};

                CamOsGetTimeOfDay(&stTimeSpec);
                pstDevRes->u64CurrentIntTimeStamp = stTimeSpec.nSec * 1000000 + stTimeSpec.nNanoSec / 1000;
            }
        }
    }
}

MI_S32 MI_DISP_IMPL_Init(void)
{
    MI_S32 s32IrqRet = 0;
    MI_U8 u8DevId = 0;
    MI_U32 u32LayerID = 0;
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_DevPassRes_t *pstDevPassRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (_stModRes.u8InitCnt > 0)
    {
        DBG_INFO(3146, "Already Initialized.\n");
        _stModRes.u8InitCnt++;
        return s32Ret;
    }

    gstDispHalAlloc.free = _MI_DISP_IMPL_MiSysFree;
    gstDispHalAlloc.alloc = _MI_DISP_IMPL_MiSysAlloc;
    for (u8DevId = 0; u8DevId < MI_DISP_DEV_NUM; u8DevId++)
    {
        mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

        DISP_FUNC_ENTRY(3163, "create disp dev:%d\n", u8DevId);
        pstDevRes = DISP_GET_DEVRES(3165, u8DevId);
        if (pstDevRes->bInit)
        {
            DBG_WRN(3173, "Already Initialized\n");
            return s32Ret;
        }
        memset(pstDevRes, 0, sizeof(MI_DISP_DevRes_t));
        _MI_DISP_InitVar(u8DevId);
        CamOsTsemInit(&pstDevRes->stDevResSem, 1);
        pstDevRes->u8DevId = u8DevId;
        CAM_OS_INIT_LIST_HEAD(&pstDevRes->stBindedLayer);
        pstDevPassRes = &pstDevRes->stDevPassRes;
        pstDevPassRes->u8PassId = 0;
        pstDevPassRes->stDevPassOpsInfo.reject_cmdq = TRUE;
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = 3;
        pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask = _MI_DISP_OnPreProcessInputTask;
        pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask = _MI_DISP_EnqueueInputTask;
        pstDevPassRes->stDevPassOpsInfo.BarrierInputTask = _MI_DISP_BarrierInputTask;
        pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus = _MI_DISP_CheckInputTaskStatus;
        pstDevPassRes->stDevPassOpsInfo.DequeueInputTask = _MI_DISP_DequeueInputTask;
        pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus = _MI_DISP_CheckOutputTaskStatus;
        pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask = _MI_DISP_DequeueOutputTask;
        pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability = _MI_DISP_OnGetInputPortBindCapability;
        pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = _MI_DISP_OnGetOutputPortBindCapability;
        pstDevPassRes->stDevPassOpsInfo.OnBindInputPort = _MI_DISP_OnBindInputPort;
        pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPort = _MI_DISP_OnUnBindInputPort;
        pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort = _MI_DISP_OnBindOutputPort;
        pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort = _MI_DISP_OnUnBindOutputPort;
        memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
        stModInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stModInfo.u32DevId = u8DevId;
        stModInfo.u32DevInputPortNum = 1;
        stModInfo.u32DevOutputPortNum = 0;
        stModInfo.u32DevChnNum = MI_DISP_DEV_CHN_NUM;
        stModInfo.u32DevPassNum = MI_DISP_DEV_PASS_NUM;
        memcpy(&stModInfo.astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));
        stModuleProcfsOps.OnDumpDevAttr = _MI_DISP_OnDumpDevAttr;
        stModuleProcfsOps.OnDumpChannelAttr = _MI_DISP_OnDumpChannelAttr;
        stModuleProcfsOps.OnDumpInputPortAttr = _MI_DISP_OnDumpInputPortAttr;
        stModuleProcfsOps.OnDumpOutPortAttr = _MI_DISP_OnDumpOutPortAttr;
        stModuleProcfsOps.OnHelp = _MI_DISP_OnHelp;
        pstDevRes->hDevSysHandle = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
        if (!pstDevRes->hDevSysHandle)
        {
            DBG_ERR(3235, "Fail to register dev[%d].", u8DevId);
            return E_MI_ERR_INVALID_DEVID;
        }
        mi_sys_RegistCommand("getcapframe", 3, _MI_DISP_DebugGetScreenFrame, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("checkframepts", 3, _MI_DISP_DebugCheckFramePts, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("dumpframe", 3, _MI_DISP_DebugDumpFrame, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("stopgetbuff", 3, _MI_DISP_DebugStopGetInBuff, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("bgcolor", 2, _MI_DISP_DebugSetBgColor, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("csc", 8, _MI_DISP_DebugSetCsc, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("colortemp", 7, _MI_DISP_DebugSetColorTempInfo, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("rotate", 2, _MI_DISP_DebugSetRotateMode, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("crop", 6, _MI_DISP_DebugSetInputPortCrop, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("hide", 2, _MI_DISP_DebugHideInputPort, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("show", 2, _MI_DISP_DebugShowInputPort, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("pause", 2, _MI_DISP_DebugPauseInputPort, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("resume", 2, _MI_DISP_DebugResumeInputPort, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("step", 2, _MI_DISP_DebugStepInputPort, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("clear", 2, _MI_DISP_DebugClearInputPort, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("syncmode", 3, _MI_DISP_DebugSetInputPortSyncMode, pstDevRes->hDevSysHandle);
        mi_sys_RegistCommand("debug", 2, _MI_DISP_DebugTraceOnOff, pstDevRes->hDevSysHandle);
        if (MHAL_DISP_DeviceCreateInstance(&gstDispHalAlloc, u8DevId, &pstDevRes->pDispDevObj) != TRUE)
        {
            DBG_ERR(3263, "Dev%d Create Instance fail!!!\n", u8DevId);
            return E_MI_ERR_INVALID_DEVID;
        }
        if (pstDevPassRes->stDevPassOpsInfo.reject_cmdq == TRUE)
        {
            MHAL_DISP_RegAccessConfig_t stRegAccessCfg;

            stRegAccessCfg.enType = E_MHAL_DISP_REG_ACCESS_CPU;
            stRegAccessCfg.pCmdqInf = NULL;
            MHAL_DISP_SetRegAccessConfig(pstDevRes->pDispDevObj, &stRegAccessCfg);
        }
        if (MHAL_DISP_GetDevIrq(pstDevRes->pDispDevObj, &pstDevRes->u32DevIrq) == TRUE)
        {
            s32IrqRet = CamOsIrqRequest(pstDevRes->u32DevIrq, _MI_DISP_DevISR, "mi_disp_isr", pstDevRes);
            if (s32IrqRet != 0)
            {
                DBG_ERR(3279, "request_irq failed. u32DevIrq = %u, s32IrqRet = %d.\n\n ", pstDevRes->u32DevIrq, s32IrqRet);
            }
            else
            {
                if (MHAL_DISP_EnableDevIrq(pstDevRes->pDispDevObj, pstDevRes->u32DevIrq, TRUE) == TRUE)
                {
                    pstDevRes->bIrqEnabled = TRUE;
                }
                else
                {
                    DBG_ERR(3289, "MHAL_DISP_EnableDevIrq Fail! u32DevIrq = %u.\n", pstDevRes->u32DevIrq);
                    CamOsIrqFree(pstDevRes->u32DevIrq, pstDevRes);
                }
            }
            DBG_INFO(3293, "[%s %d] Irq = %d \n", __FUNCTION__, 0xcdd, pstDevRes->u32DevIrq);
        }
        else
        {
            DBG_ERR(3297, "DISP GET IQR FAIL\n");
        }
        pstDevRes->bInit = TRUE;
    }
    for (u32LayerID = 0; u32LayerID < MI_DISP_LAYER_NUM; u32LayerID++)
    {
        pstLayerRes = DISP_GET_LAYERRES(3305, u32LayerID);
        memset(pstLayerRes, 0, sizeof(MI_DISP_LayerRes_t));
        CamOsTsemInit(&pstLayerRes->stLayerResSem, 1);
        if (pstLayerRes->bCreate)
        {
            DBG_INFO(3328, "Layer%d alreday Created\n", u32LayerID);
        }
        else
        {
            if (MHAL_DISP_VideoLayerCreateInstance(&gstDispHalAlloc, u32LayerID, &pstLayerRes->pVideoLayerObj) != TRUE)
            {
                DBG_ERR(3318, "Layer%d Create Instance fail!!!\n", u32LayerID);
                return E_MI_ERR_INVALID_DEVID;
            }
            pstLayerRes->u8LayerID = u32LayerID;
            pstLayerRes->bCreate = TRUE;
            DBG_INFO(3324, "layer%d create success\n", u32LayerID);
        }
    }
    _stModRes.u8InitCnt++;
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeInit(void)
{
    MI_U8 u8DevId = 0;
    MI_U32 u32LayerID = 0;
    MI_U8 u8PortCount = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    DISP_FUNC_ENTRY(3347, "");
    if (_stModRes.u8InitCnt > 1)
    {
        _stModRes.u8InitCnt--;
        return s32Ret;
    }
    for (u32LayerID = 0; u32LayerID < MI_DISP_LAYER_NUM; u32LayerID++)
    {
        for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
        {
            MI_DISP_IMPL_DisableInputPort(u32LayerID, u8PortCount);
        }
        MI_DISP_IMPL_DisableVideoLayer(u32LayerID);
    }
    for (u8DevId = 0; u8DevId < MI_DISP_DEV_NUM; u8DevId++)
    {
        pstDevRes = DISP_GET_DEVRES(3368, u8DevId);
        if (pstDevRes->bIrqEnabled == TRUE)
        {
            CamOsIrqFree(pstDevRes->u32DevIrq, pstDevRes);
            if (MHAL_DISP_EnableDevIrq(pstDevRes->pDispDevObj, pstDevRes->u32DevIrq, FALSE) != TRUE)
            {
                DBG_ERR(3378, "MHAL_DISP_DisableDevIrq Fail!u32DevIrq = %u.\n", pstDevRes->u32DevIrq);
                s32Ret = E_MI_ERR_INVALID_DEVID;
            }
            else
            {
                pstDevRes->bIrqEnabled = FALSE;
            }
        }
        MI_DISP_IMPL_Disable(u8DevId);
    }
    for (u8DevId = 0; u8DevId < MI_DISP_DEV_NUM; u8DevId++)
    {
        pstDevRes = DISP_GET_DEVRES(3391, u8DevId);
        if (pstDevRes->hDevSysHandle)
        {
            s32Ret = mi_sys_UnRegisterDev(pstDevRes->hDevSysHandle);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3399, "mi_sys_UnRegisterDev:%d %x\n", u8DevId, s32Ret);
                s32Ret = MI_ERR_DISP_INVALID_DEVID;
            }
            else
            {
                pstDevRes->bInit = FALSE;
                pstDevRes->hDevSysHandle = NULL;
                DBG_INFO(3406, "mi_sys_UnRegisterDev:%d success\n", u8DevId);
            }
        }
        if (pstDevRes->pDispDevObj)
        {
            if (MHAL_DISP_DeviceDestroyInstance(pstDevRes->pDispDevObj) != TRUE)
            {
                DBG_ERR(3418, "destroy disp device:%d failed\n", u8DevId);
                s32Ret = E_MI_ERR_INVALID_DEVID;
            }
            else
            {
                CamOsTsemDeinit(&pstDevRes->stDevResSem);
                pstDevRes->pDispDevObj = NULL;
                DBG_INFO(3425, "destroy disp device:%d success\n", u8DevId);
            }
        }
    }
    for (u32LayerID = 0; u32LayerID < MI_DISP_LAYER_NUM; u32LayerID++)
    {
        pstLayerRes = DISP_GET_LAYERRES(3433, u32LayerID);
        for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
        {
            pstPortRes = DISP_GET_PORTRES(3438, u32LayerID, u8PortCount);
            if (pstPortRes->pInputPortObj)
            {
                if (MHAL_DISP_InputPortDestroyInstance(pstPortRes->pInputPortObj) != TRUE)
                {
                    DBG_ERR(3443, "destroy input port:%d failed\n", u8PortCount);
                    s32Ret = E_MI_ERR_INVALID_DEVID;
                }
                else
                {
                    CamOsTsemDeinit(&pstPortRes->stPortResSem);
                    pstPortRes->pInputPortObj = NULL;
                    DBG_INFO(3450, "destroy input port:%d success\n", u8PortCount);
                }
            }
        }
        if (pstLayerRes->pVideoLayerObj)
        {
            if (MHAL_DISP_VideoLayerDestoryInstance(pstLayerRes->pVideoLayerObj) != TRUE)
            {
                DBG_ERR(3458, "MHAL_DISP_DeviceDestroyInstance:%d failed\n", u32LayerID);
                s32Ret = E_MI_ERR_INVALID_DEVID;
            }
            else
            {
                CamOsTsemDeinit(&pstLayerRes->stLayerResSem);
                pstLayerRes->pVideoLayerObj = NULL;
                DBG_INFO(3465, "destroy video layer:%d success\n", u32LayerID);
            }
        }
    }
    if (s32Ret == MI_SUCCESS)
    {
        /* 0 after an Init that failed */
        if (_stModRes.u8InitCnt)
            _stModRes.u8InitCnt--;
        DISP_FUNC_EXIT(3490);
    }
    else
    {
        DISP_FUNC_EXIT_ERR(3493, s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_Enable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(3504, "Enable Display Dev %d !\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(3505, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(3509, DispDev);
    if (MHAL_DISP_DeviceEnable(pstDevRes->pDispDevObj, TRUE) != TRUE)
    {
        DBG_ERR(3512, "Hal Enable Display Dev Fail!!!\n");
        goto EXIT;
    }
    pstDevRes->bDISPEnabled = TRUE;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(3518);

EXIT:
    DISP_UNLOCK_DEV(3521, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_Disable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(3531, "Disable Display Dev %d !\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(3532, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(3538, DispDev);
    if (MHAL_DISP_DeviceEnable(pstDevRes->pDispDevObj, FALSE) != TRUE)
    {
        DBG_ERR(3541, "Hal Disable Display Dev Fail!!!\n");
        goto EXIT;
    }
    pstDevRes->bDISPEnabled = FALSE;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(3546);

EXIT:
    DISP_UNLOCK_DEV(3549, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetPubAttr(MI_DISP_DEV DispDev, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_SyncInfo_t stSyncInfo;
    MHAL_DISP_DeviceTimingInfo_t stHalDevTimingInfo;
    MHAL_DISP_SyncInfo_t stHalDispSyncInfo;
    MHAL_DISP_TimeZoneConfig_t stHalTimeZoneCfg;
    MHAL_DISP_RegAccessConfig_t stRegAccessCfg;
    MI_U32 u32HalInterface = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_DmaRes_t *pstDmaRes = NULL;
    MI_U16 u16DisplayWidth = 0;
    MI_U16 u16DisplayHeight = 0;

    DISP_FUNC_ENTRY(3570, "disp set pubattr dev[%d]\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(3572, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(3577, DispDev);
    if (pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq == FALSE)
    {
        stRegAccessCfg.enType = E_MHAL_DISP_REG_ACCESS_CPU;
        stRegAccessCfg.pCmdqInf = NULL;
        MHAL_DISP_SetRegAccessConfig(pstDevRes->pDispDevObj, &stRegAccessCfg);
    }
    if (MHAL_DISP_DeviceSetBackGroundColor(pstDevRes->pDispDevObj, pstPubAttr->u32BgColor) != TRUE)
    {
        DBG_ERR(3586, "Hal Set backcolor fail!!!\n");
        goto EXIT;
    }
    u32HalInterface = DISP_CONV_INTF(3590, pstPubAttr->eIntfType);
    if (MHAL_DISP_DeviceAddOutInterface(pstDevRes->pDispDevObj, u32HalInterface) != TRUE)
    {
        DBG_ERR(3593, "Hal Add Output device fail!!!\n");
        goto EXIT;
    }
    memset(&stSyncInfo, 0, sizeof(MI_DISP_SyncInfo_t));
    if (pstPubAttr->eIntfType == E_MI_DISP_INTF_TTL || pstPubAttr->eIntfType == E_MI_DISP_INTF_MIPIDSI
        || pstPubAttr->eIntfType == E_MI_DISP_INTF_TTL_SPI_IF || pstPubAttr->eIntfType == E_MI_DISP_INTF_LCD)
    {
        PanelInfo_t *pstPanelInfo = NULL;
        MAPI_PNL_INTF_TYPE eMapiIntfType = DISP_CONV_PANEL_INTF(3604, pstPubAttr->eIntfType);

        pstPanelInfo = MI_SYSCFG_GetPanelInfo(eMapiIntfType, 0x32);
        if (pstPanelInfo)
        {
            stSyncInfo.u16Vact = pstPanelInfo->stTgnTimingCfg.wPanelHeight;
            stSyncInfo.u16Vbb = pstPanelInfo->stTgnTimingCfg.wPanelVBackPorch;
            stSyncInfo.u16Vfb = pstPanelInfo->stTgnTimingCfg.wPanelVTotal - (pstPanelInfo->stTgnTimingCfg.wPanelVSyncWidth
                                + pstPanelInfo->stTgnTimingCfg.wPanelHeight + pstPanelInfo->stTgnTimingCfg.wPanelVBackPorch);
            stSyncInfo.u16Hact = pstPanelInfo->stTgnTimingCfg.wPanelWidth;
            stSyncInfo.u16Hbb = pstPanelInfo->stTgnTimingCfg.wPanelHSyncBackPorch;
            stSyncInfo.u16Hfb = pstPanelInfo->stTgnTimingCfg.wPanelHTotal - (pstPanelInfo->stTgnTimingCfg.wPanelHSyncWidth
                                + pstPanelInfo->stTgnTimingCfg.wPanelWidth + pstPanelInfo->stTgnTimingCfg.wPanelHSyncBackPorch);
            stSyncInfo.u16Hpw = pstPanelInfo->stTgnTimingCfg.wPanelHSyncWidth;
            stSyncInfo.u16Vpw = pstPanelInfo->stTgnTimingCfg.wPanelVSyncWidth;
            stSyncInfo.u32FrameRate = pstPanelInfo->stTgnTimingCfg.wPanelDCLK / (pstPanelInfo->stTgnTimingCfg.wPanelHTotal * pstPanelInfo->stTgnTimingCfg.wPanelVTotal);
        }
        else
        {
            DBG_WRN(3622, "get panel param failed\n");
        }
    }
    else
    {
        memcpy(&stSyncInfo, &pstPubAttr->stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
    }
    DBG_INFO(3630, "SyncInfo u16Vact:%d u16Vbb:%d u16Vfb:%d u16Hact:%d u16Hbb:%d u16Hfb:%d 16Hpw:%d u16Vpw:%d u32FrameRate:%d\n",
             stSyncInfo.u16Vact, stSyncInfo.u16Vbb, stSyncInfo.u16Vfb, stSyncInfo.u16Hact, stSyncInfo.u16Hbb, stSyncInfo.u16Hfb,
             stSyncInfo.u16Hpw, stSyncInfo.u16Vpw, stSyncInfo.u32FrameRate);
    stHalDevTimingInfo.eTimeType = E_MHAL_DISP_OUTPUT_PAL;
    memset(&stHalDispSyncInfo, 0, sizeof(MHAL_DISP_SyncInfo_t));
    stHalDevTimingInfo.pstSyncInfo = &stHalDispSyncInfo;
    stHalDispSyncInfo.bSynm = stSyncInfo.bSynm;
    stHalDispSyncInfo.bIop = stSyncInfo.bIop;
    stHalDispSyncInfo.u8Intfb = stSyncInfo.u8Intfb;
    stHalDispSyncInfo.u16Vact = stSyncInfo.u16Vact;
    stHalDispSyncInfo.u16Vbb = stSyncInfo.u16Vbb;
    stHalDispSyncInfo.u16Vfb = stSyncInfo.u16Vfb;
    stHalDispSyncInfo.u16Hact = stSyncInfo.u16Hact;
    stHalDispSyncInfo.u16Hbb = stSyncInfo.u16Hbb;
    stHalDispSyncInfo.u16Hfb = stSyncInfo.u16Hfb;
    stHalDispSyncInfo.u16Hmid = stSyncInfo.u16Hmid;
    stHalDispSyncInfo.u16Bvact = stSyncInfo.u16Bvact;
    stHalDispSyncInfo.u16Bvbb = stSyncInfo.u16Bvbb;
    stHalDispSyncInfo.u16Bvfb = stSyncInfo.u16Bvfb;
    stHalDispSyncInfo.u16Hpw = stSyncInfo.u16Hpw;
    stHalDispSyncInfo.u16Vpw = stSyncInfo.u16Vpw;
    stHalDispSyncInfo.bIdv = stSyncInfo.bIdv;
    stHalDispSyncInfo.bIhs = stSyncInfo.bIhs;
    stHalDispSyncInfo.bIvs = stSyncInfo.bIvs;
    stHalDispSyncInfo.u32FrameRate = stSyncInfo.u32FrameRate;
    stHalDevTimingInfo.eTimeType = DISP_CONV_TIMING(3646, pstPubAttr->eIntfSync);
    if (MHAL_DISP_DeviceSetOutputTiming(pstDevRes->pDispDevObj, u32HalInterface, &stHalDevTimingInfo) != TRUE)
    {
        DBG_ERR(3649, "Hal Set Output Timing fail!!!\n");
        goto EXIT;
    }
    pstDmaRes = &pstDevRes->stDmaRes;
    _MI_DISP_ConvertTimingToRes(pstPubAttr->eIntfSync, &stSyncInfo, &u16DisplayWidth, &u16DisplayHeight);
    pstDmaRes->u32InputWidth = u16DisplayWidth;
    pstDmaRes->u32InputHeight = u16DisplayHeight;
    memset(&stHalTimeZoneCfg, 0, sizeof(MHAL_DISP_TimeZoneConfig_t));
    if (stHalDevTimingInfo.eTimeType == E_MHAL_DISP_OUTPUT_1280x1024_60 || stHalDevTimingInfo.eTimeType == E_MHAL_DISP_OUTPUT_1600x1200_60)
    {
        stHalTimeZoneCfg.u16InvalidArea[3] = 10;
    }
    MHAL_DISP_DeviceSetTimeZoneConfig(pstDevRes->pDispDevObj, &stHalTimeZoneCfg);
    if (pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq == FALSE)
    {
        stRegAccessCfg.enType = E_MHAL_DISP_REG_ACCESS_CMDQ;
        stRegAccessCfg.pCmdqInf = NULL;
        MHAL_DISP_SetRegAccessConfig(pstDevRes->pDispDevObj, &stRegAccessCfg);
    }
    pstDevRes->u32BgColor = pstPubAttr->u32BgColor;
    pstDevRes->u32Interface |= 1 << pstPubAttr->eIntfType;
    pstDevRes->u32VsyncInterval = _MI_DISP_GetVsyncInterval(pstPubAttr->eIntfSync);
    pstDevRes->eDeviceTiming[pstPubAttr->eIntfType] = pstPubAttr->eIntfSync;
    memcpy(&pstDevRes->stSyncInfo, &stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
    DBG_INFO(3683, "u32BgColor:%d Interface:%d OutputTiming:%d\n", pstDevRes->u32BgColor, pstDevRes->u32Interface, pstDevRes->eDeviceTiming[pstPubAttr->eIntfType]);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(3688);

EXIT:
    DISP_UNLOCK_DEV(3691, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetPubAttr(MI_DISP_DEV DispDev, MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(3701, "Get disp dev %d Public Attrs !\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(3703, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(3707, DispDev);
    if (pstDevRes->bDISPEnabled == TRUE)
    {
        int index = pstPubAttr->eIntfType;

        pstPubAttr->u32BgColor = pstDevRes->u32BgColor;
        if (_MI_DISP_CheckInvaildIntfType(index) == MI_SUCCESS)
        {
            pstPubAttr->eIntfSync = pstDevRes->eDeviceTiming[index];
        }
        memcpy(&pstPubAttr->stSyncInfo, &pstDevRes->stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
    }
    else
    {
        DBG_WRN(3720, "disp %d is disalbe !!!\n", DispDev);
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(3724);

EXIT:
    DISP_UNLOCK_DEV(3727, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceAttach(MI_DISP_DEV DispSrcDev, MI_DISP_DEV DispDstDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstSrcDevRes = NULL;
    MI_DISP_DevRes_t *pstDstDevRes = NULL;

    DISP_FUNC_ENTRY(3739, "Attach Dev %d to Dest Dev %d !\n", DispSrcDev, DispDstDev);
    pstSrcDevRes = DISP_GET_DEVRES(3740, DispSrcDev);
    pstDstDevRes = DISP_GET_DEVRES(3741, DispDstDev);
    if (!pstSrcDevRes || !pstDstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(3747, DispSrcDev);
    DISP_LOCK_DEV(3748, DispDstDev);
    if (!pstSrcDevRes->bDISPEnabled || !pstDstDevRes->bDISPEnabled)
    {
        DBG_ERR(3752, "Dest or Src Dev not Enabled!!!\n!!!");
        goto EXIT;
    }
    if (!CAM_OS_LIST_EMPTY(&pstDstDevRes->stBindedLayer))
    {
        DBG_ERR(3758, "Layer binded DstDev already!!!\n!!!");
        goto EXIT;
    }
    if (!MHAL_DISP_DeviceAttach(pstSrcDevRes->pDispDevObj, pstDstDevRes->pDispDevObj))
    {
        DBG_ERR(3763, "Hal Attach fail!!!\n");
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(3768);

EXIT:
    DISP_UNLOCK_DEV(3771, DispDstDev);
    DISP_UNLOCK_DEV(3772, DispSrcDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceDetach(MI_DISP_DEV DispSrcDev, MI_DISP_DEV DispDstDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstSrcDevRes = NULL;
    MI_DISP_DevRes_t *pstDstDevRes = NULL;

    DISP_FUNC_ENTRY(3783, "Detach Dev %d to Dest Dev %d !\n", DispSrcDev, DispDstDev);
    pstSrcDevRes = DISP_GET_DEVRES(3784, DispSrcDev);
    pstDstDevRes = DISP_GET_DEVRES(3785, DispDstDev);
    if (!pstSrcDevRes || !pstDstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(3791, DispSrcDev);
    DISP_LOCK_DEV(3792, DispDstDev);
    if (!pstSrcDevRes->bDISPEnabled || !pstDstDevRes->bDISPEnabled)
    {
        DBG_ERR(3796, "Dest or Src Dev not Enabled!!!\n!!!");
        goto EXIT;
    }
    if (!MHAL_DISP_DeviceDetach(pstSrcDevRes->pDispDevObj, pstDstDevRes->pDispDevObj))
    {
        DBG_ERR(3807, "Hal Attach fail!!!\n");
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(3811);

EXIT:
    DISP_UNLOCK_DEV(3814, DispDstDev);
    DISP_UNLOCK_DEV(3815, DispSrcDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_EnableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U8 u8PortCount = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(3827, "VideoLayer = %d !\n", DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(3828, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(3832, DispLayer);
    if (pstLayerRes->bLayerEnabled == TRUE)
    {
        DBG_WRN(3835, "VideoLayer:%d is enabled\n", DispLayer);
        goto EXIT;
    }
    for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
    {
        pstPortRes = DISP_GET_PORTRES(3841, DispLayer, u8PortCount);
        if (!pstPortRes->pInputPortObj)
        {
            if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->pVideoLayerObj, u8PortCount, &pstPortRes->pInputPortObj))
            {
                DBG_WRN(3846, "InputPort:%d Create Instance fail!!!\n", u8PortCount);
                goto EXIT;
            }
        }
        DBG_INFO(3849, "InputPort:%d Instance:%p create sucess\n", u8PortCount, pstPortRes->pInputPortObj);
        pstPortRes->pstLayerRes = pstLayerRes;
        CamOsTsemInit(&pstPortRes->stPortResSem, 1);
    }
    if (!MHAL_DISP_VideoLayerEnable(pstLayerRes->pVideoLayerObj, TRUE))
    {
        DBG_ERR(3859, "Enable Video Layer Fail!!!\n");
        goto EXIT;
    }
    pstLayerRes->u8LayerID = DispLayer;
    pstLayerRes->bLayerEnabled = TRUE;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(3867);

EXIT:
    DISP_UNLOCK_LAYER(3870, DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DisableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_U8 u8PortCount = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(3883, "VideoLayer = %d !\n", DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(3884, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(3889, DispLayer);
    if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
    {
        MHAL_DISP_RotateConfig_t stMhalRotateConfig;

        for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
        {
            pstPortRes = DISP_GET_PORTRES(3899, DispLayer, u8PortCount);
            stMhalRotateConfig.enRotate = DISP_CONV_ROTATE(E_MI_DISP_ROTATE_NONE);
            if (pstPortRes->pInputPortObj)
            {
                if (MHAL_DISP_InputPortRotate(pstPortRes->pInputPortObj, &stMhalRotateConfig) == TRUE)
                {
                    pstLayerRes->stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
                }
            }
        }
    }
    for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
    {
        pstPortRes = DISP_GET_PORTRES(3915, DispLayer, u8PortCount);
        DBG_INFO(3918, "InputPort:%d Instance:%p\n", u8PortCount, pstPortRes->pInputPortObj);
        if (pstPortRes->pInputPortObj && pstPortRes->bEnable == FALSE)
        {
            if (!MHAL_DISP_InputPortDestroyInstance(pstPortRes->pInputPortObj))
            {
                DBG_ERR(3923, "InputPort Destory Instance fail!!!\n");
                goto EXIT;
            }
            pstPortRes->pInputPortObj = NULL;
            CamOsTsemDeinit(&pstPortRes->stPortResSem);
            DBG_INFO(3928, "inputport:%d instance destroy sucess\n", u8PortCount);
        }
        else if (pstPortRes->bEnable == TRUE)
        {
            DBG_WRN(3932, "Disable layer but inputport %d not disable", u8PortCount);
            goto EXIT;
        }
    }
    DispDev = pstLayerRes->u8BindedDevID;
    _MI_DISP_WaitDoubleBufFired(DispDev);
    if (!MHAL_DISP_VideoLayerEnable(pstLayerRes->pVideoLayerObj, FALSE))
    {
        DBG_ERR(3938, "Disable Video Layer Fail!!!\n");
        goto EXIT;
    }
    pstLayerRes->bLayerEnabled = FALSE;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(3945);

EXIT:
    DISP_UNLOCK_LAYER(3948, DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerRotateMode(MI_DISP_LAYER DispLayer, MI_DISP_RotateConfig_t *pstRotateConfig)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U8 u8DevId = 0;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MHAL_DISP_RotateConfig_t stMhalRotateConfig;

    DISP_FUNC_ENTRY(3963, "layer%d rotate %d\n", DispLayer, pstRotateConfig->eRotateMode);
    pstLayerRes = DISP_GET_LAYERRES(3964, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    u8DevId = pstLayerRes->u8BindedDevID;
    pstDevRes = DISP_GET_DEVRES(3968, u8DevId);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(3972, DispLayer);
    if (pstRotateConfig->eRotateMode == E_MI_DISP_ROTATE_NONE)
    {
        if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
        {
            pstPortRes = DISP_GET_PORTRES(3980, DispLayer, 0);
            if (!pstPortRes->pInputPortObj)
            {
                goto EXIT;
            }
            stMhalRotateConfig.enRotate = DISP_CONV_ROTATE(E_MI_DISP_ROTATE_NONE);
            MHAL_DISP_InputPortRotate(pstPortRes->pInputPortObj, &stMhalRotateConfig);
            pstLayerRes->stRotateConfig.eRotateMode = pstRotateConfig->eRotateMode;
            pstPortRes->pstLayerRes = pstLayerRes;
            u32ChnId = DISP_LAYERPORT_TO_CHN(3993, DispLayer, 0);
            mi_sys_SetInputPortSidebandMsg(pstDevRes->hDevSysHandle, u32ChnId, 0, 0, 0);
        }
    }
    else
    {
        pstPortRes = DISP_GET_PORTRES(3997, DispLayer, 0);
        if (!pstPortRes->pInputPortObj)
        {
            if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->pVideoLayerObj, 0, &pstPortRes->pInputPortObj))
            {
                DBG_WRN(4002, "InputPort Create Instance fail!!!\n");
                goto EXIT;
            }
        }
        pstPortRes->pstLayerRes = pstLayerRes;
        if (pstRotateConfig->eRotateMode != E_MI_DISP_ROTATE_180)
        {
            stMhalRotateConfig.enRotate = DISP_CONV_ROTATE(pstRotateConfig->eRotateMode);
            if (!MHAL_DISP_InputPortRotate(pstPortRes->pInputPortObj, &stMhalRotateConfig))
            {
                DBG_ERR(4012, "MHAL_DISP_InputPortSetRotateMode failed !!!\n");
                goto EXIT;
            }
            u32ChnId = DISP_LAYERPORT_TO_CHN(4017, DispLayer, 0);
            mi_sys_SetInputPortSidebandMsg(pstDevRes->hDevSysHandle, u32ChnId, 0, 0, ((MI_U64)DISP_SIDEBAND_TYPE_ROTATE << 61) | (pstRotateConfig->eRotateMode & 0x3FF));
            pstLayerRes->stRotateConfig.eRotateMode = pstRotateConfig->eRotateMode;
        }
        else
        {
            DBG_ERR(4039, "unsupport rotatemode:%d\n", pstRotateConfig->eRotateMode);
            goto EXIT;
        }
    }
    s32Ret = MI_SUCCESS;

EXIT:
    DISP_UNLOCK_LAYER(4052, DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttr(MI_DISP_LAYER DispLayer, const MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MHAL_DISP_VideoLayerAttr_t stHalLayerAttr;

    DISP_FUNC_ENTRY(4063, "layer%d, layersize (%dx%d), layerdispwin(%dx%d), pixel %d!\n", DispLayer,
                    pstLayerAttr->stVidLayerSize.u16Width, pstLayerAttr->stVidLayerSize.u16Height,
                    pstLayerAttr->stVidLayerDispWin.u16Width, pstLayerAttr->stVidLayerDispWin.u16Height, pstLayerAttr->ePixFormat);
    pstLayerRes = DISP_GET_LAYERRES(4070, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(4074, DispLayer);
    memset(&stHalLayerAttr, 0, sizeof(MHAL_DISP_VideoLayerAttr_t));
    stHalLayerAttr.ePixFormat = DISP_CONV_PIXEL(4077, pstLayerAttr->ePixFormat);
    stHalLayerAttr.stVidLayerSize.u32Width = pstLayerAttr->stVidLayerSize.u16Width;
    stHalLayerAttr.stVidLayerSize.u32Height = pstLayerAttr->stVidLayerSize.u16Height;
    stHalLayerAttr.stVidLayerDispWin.u16X = pstLayerAttr->stVidLayerDispWin.u16X;
    stHalLayerAttr.stVidLayerDispWin.u16Y = pstLayerAttr->stVidLayerDispWin.u16Y;
    stHalLayerAttr.stVidLayerDispWin.u16Width = pstLayerAttr->stVidLayerDispWin.u16Width;
    stHalLayerAttr.stVidLayerDispWin.u16Height = pstLayerAttr->stVidLayerDispWin.u16Height;
    if (!MHAL_DISP_VideoLayerSetAttr(pstLayerRes->pVideoLayerObj, &stHalLayerAttr))
    {
        DBG_ERR(4087, "MHAL_DISP_VideoLayerSetAttr Fail!!!\n");
        goto EXIT;
    }
    memcpy(&pstLayerRes->stVideoLayerAttr, pstLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4093);

EXIT:
    DISP_UNLOCK_LAYER(4096, DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetVideoLayerAttr(MI_DISP_LAYER DispLayer, MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;

    DISP_FUNC_ENTRY(4106, "get layer%d attr\n", DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(4107, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(4111, DispLayer);
    memcpy(pstLayerAttr, &pstLayerRes->stVideoLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    DISP_UNLOCK_LAYER(4113, DispLayer);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4117);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrBegin(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32PortId = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4129, "DispLayer = %d.\n", DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(4130, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(4134, DispLayer);
    if (!MHAL_DISP_InputPortAttrBegin(pstLayerRes->pVideoLayerObj))
    {
        DBG_ERR(4137, "MHAL_DISP_InputPortAttrBegin Fail!!!\n");
    }
    else
    {
        for (u32PortId = 0; u32PortId < MI_DISP_INPUTPORT_NUM; u32PortId++)
        {
            pstPortRes = DISP_GET_PORTRES(4143, DispLayer, u32PortId);
            if (pstPortRes->bEnable)
            {
                if (_MI_DISP_DisableInputPort(DispLayer, u32PortId) == MI_SUCCESS)
                {
                    pstPortRes->bDisabledInside = TRUE;
                }
                else
                {
                    DBG_ERR(4152, "_MI_DISP_DisableInputPort Fail!!!\n");
                    goto EXIT;
                }
            }
        }
    }
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4159);

EXIT:
    DISP_UNLOCK_LAYER(4163, DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrEnd(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32PortId = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4175, "DispLayer = %d.\n", DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(4176, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(4180, DispLayer);
    if (!MHAL_DISP_InputPortAttrEnd(pstLayerRes->pVideoLayerObj))
    {
        DBG_ERR(4183, "MHAL_DISP_InputPortAttrEnd Fail!!!\n");
    }
    else
    {
        for (u32PortId = 0; u32PortId < MI_DISP_INPUTPORT_NUM; u32PortId++)
        {
            pstPortRes = DISP_GET_PORTRES(4189, DispLayer, u32PortId);
            if (pstPortRes->bDisabledInside)
            {
                if (_MI_DISP_EnableInputPort(DispLayer, u32PortId) == MI_SUCCESS)
                {
                    pstPortRes->bDisabledInside = FALSE;
                }
                else
                {
                    DBG_ERR(4198, "_MI_DISP_EnableInputPort Fail!!!\n");
                    goto EXIT;
                }
            }
        }
    }
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4205);

EXIT:
    DISP_UNLOCK_LAYER(4209, DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_BindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_LayerRes_t *pstTmpLayer = NULL;

    DISP_FUNC_ENTRY(4221, "DispLayer = %u, DispDev= %u!\n", DispLayer, DispDev);
    pstDevRes = DISP_GET_DEVRES(4223, DispDev);
    pstLayerRes = DISP_GET_LAYERRES(4224, DispLayer);
    if (!pstDevRes || !pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(4228, DispLayer);
    if (!MHAL_DISP_VideoLayerBind(pstLayerRes->pVideoLayerObj, pstDevRes->pDispDevObj))
    {
        DBG_ERR(4232, "Bind Video Layer %d Fail!!!\n", DispLayer);
        goto EXIT;
    }
    if (!CAM_OS_LIST_EMPTY(&pstDevRes->stBindedLayer))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstTmpLayer, &pstDevRes->stBindedLayer, stLayerNode)
        {
            if (pstTmpLayer->u8LayerID == DispLayer)
            {
                DBG_WRN(4241, "VideoLayer:%d is binded\n", DispLayer);
                goto EXIT;
            }
        }
    }
    pstLayerRes->u8BindedDevID = DispDev;
    pstLayerRes->pstDevRes = pstDevRes;
    CAM_OS_LIST_ADD_TAIL(&pstLayerRes->stLayerNode, &pstDevRes->stBindedLayer);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4251);

EXIT:
    DISP_UNLOCK_LAYER(4254, DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_UnBindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    struct CamOsListHead_t *pstPos = NULL;
    struct CamOsListHead_t *pTemp = NULL;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_LayerRes_t *pstTmpLayer = NULL;

    DISP_FUNC_ENTRY(4267, "layer %d, dev %d!\n", DispLayer, DispDev);
    pstDevRes = DISP_GET_DEVRES(4268, DispDev);
    pstLayerRes = DISP_GET_LAYERRES(4269, DispLayer);
    if (!pstDevRes || !pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(4273, DispLayer);
    if (!MHAL_DISP_VideoLayerUnBind(pstLayerRes->pVideoLayerObj, pstDevRes->pDispDevObj))
    {
        DBG_ERR(4277, "Unbind Video Layer %d Fail!!!\n", DispLayer);
        goto EXIT;
    }
    if (!CAM_OS_LIST_EMPTY(&pstDevRes->stBindedLayer))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pTemp, &pstDevRes->stBindedLayer)
        {
            pstTmpLayer = CAM_OS_LIST_ENTRY(pstPos, MI_DISP_LayerRes_t, stLayerNode);
            if (pstTmpLayer->u8LayerID == DispLayer)
            {
                CAM_OS_LIST_DEL(pstPos);
                pstTmpLayer->pstDevRes = NULL;
            }
        }
    }
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4294);

EXIT:
    DISP_UNLOCK_LAYER(4297, DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 u32Toleration)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;

    DISP_FUNC_ENTRY(4307, "layer%d, toleration %d\n", DispLayer, u32Toleration);
    pstLayerRes = DISP_GET_LAYERRES(4308, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(4312, DispLayer);
    pstLayerRes->u32Toleration = u32Toleration;
    DISP_UNLOCK_LAYER(4314, DispLayer);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4318);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 *pu32Toleration)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;

    DISP_FUNC_ENTRY(4328, "layer%d\n", DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(4330, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DISP_LOCK_LAYER(4334, DispLayer);
    *pu32Toleration = pstLayerRes->u32Toleration;
    DISP_UNLOCK_LAYER(4336, DispLayer);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4340);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetOutputTiming(MI_DISP_LAYER DispLayer, MI_DISP_OutputTiming_e *pOutputTiming, MI_DISP_SyncInfo_t *pstSyncInfo)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(4352, "layer%d get output timing\n", DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(4354, DispLayer);
    if (!pstLayerRes)
    {
        return s32Ret;
    }
    DispDev = pstLayerRes->u8BindedDevID;
    pstDevRes = DISP_GET_DEVRES(4358, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(4362, DispDev);
    if (pstDevRes->bDISPEnabled == TRUE)
    {
        *pOutputTiming = pstDevRes->eDeviceTiming[E_MI_DISP_INTF_HDMI];
        *pstSyncInfo = pstDevRes->stSyncInfo;
    }
    else
    {
        DBG_WRN(4370, "disp %d is disable !!!\n", DispDev);
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;

EXIT:
    DISP_UNLOCK_DEV(4376, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ReleaseScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    DISP_FUNC_ENTRY(4446, "layer %d!\n", DispLayer);
    if (DISP_CHECK_LAYERID(4447, DispLayer))
    {
        return E_MI_ERR_FAILED;
    }
    if (DISP_CHECK_POINTER(4448, pstVFrame))
    {
        return E_MI_ERR_FAILED;
    }
    DISP_FUNC_EXIT(4452);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MHAL_DISP_InputPortAttr_t stHalInputPortAttr;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4465, "layer%d, port%d, src(%d,%d) show(%d,%d,%d,%d)\n", DispLayer, LayerInputPort,
                    pstInputPortAttr->u16SrcWidth, pstInputPortAttr->u16SrcHeight, pstInputPortAttr->stDispWin.u16X,
                    pstInputPortAttr->stDispWin.u16Y, pstInputPortAttr->stDispWin.u16Width, pstInputPortAttr->stDispWin.u16Height);
    pstLayerRes = DISP_GET_LAYERRES(4474, DispLayer);
    pstPortRes = DISP_GET_PORTRES(4475, DispLayer, LayerInputPort);
    if (!pstLayerRes || !pstPortRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4479, DispLayer, LayerInputPort);
    stHalInputPortAttr.u16SrcWidth = DISP_ALIGN2_UP(pstInputPortAttr->u16SrcWidth);
    stHalInputPortAttr.u16SrcHeight = pstInputPortAttr->u16SrcHeight;
    stHalInputPortAttr.stDispWin.u16X = pstInputPortAttr->stDispWin.u16X;
    stHalInputPortAttr.stDispWin.u16Y = pstInputPortAttr->stDispWin.u16Y;
    stHalInputPortAttr.stDispWin.u16Height = pstInputPortAttr->stDispWin.u16Height;
    stHalInputPortAttr.stDispWin.u16Width = pstInputPortAttr->stDispWin.u16Width;
    if (!pstPortRes->pInputPortObj)
    {
        if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->pVideoLayerObj, LayerInputPort, &pstPortRes->pInputPortObj))
        {
            DBG_WRN(4490, "InputPort Create Instance fail!!!\n");
            goto EXIT;
        }
    }
    if (!MHAL_DISP_InputPortSetAttr(pstPortRes->pInputPortObj, &stHalInputPortAttr))
    {
        DBG_ERR(4497, "MHAL_DISP_InputPortSetAttr!!!\n");
        goto EXIT;
    }
    memcpy(&pstPortRes->stInputPortAttr, pstInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4504);

EXIT:
    DISP_UNLOCK_PORT(4507, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4517, "layer%d, port %d!\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4518, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4522, DispLayer, LayerInputPort);
    memcpy(pstInputPortAttr, &pstPortRes->stInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    DISP_UNLOCK_PORT(4524, DispLayer, LayerInputPort);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4527);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4539, "layer%d, port%d !\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4540, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4544, DispLayer, LayerInputPort);
    if (pstPortRes->bEnable)
    {
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }
    s32Ret = _MI_DISP_EnableInputPort(DispLayer, LayerInputPort);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4553, "disp enable input port %d failed !!!\n", LayerInputPort);
        goto EXIT;
    }
    if (pstPortRes->bDisabledInside)
    {
        pstPortRes->bDisabledInside = FALSE;
    }
    DISP_FUNC_EXIT(4560);

EXIT:
    DISP_UNLOCK_PORT(4563, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4573, "layer%d, port%d\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4574, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4578, DispLayer, LayerInputPort);
    if (!pstPortRes->bEnable)
    {
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }
    s32Ret = _MI_DISP_DisableInputPort(DispLayer, LayerInputPort);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4586, "disp disable input port %d failed !!!\n", LayerInputPort);
        goto EXIT;
    }
    if (pstPortRes->bDisabledInside)
    {
        pstPortRes->bDisabledInside = FALSE;
    }
    DISP_FUNC_EXIT(4594);

EXIT:
    DISP_UNLOCK_PORT(4597, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U16 u16DisplayWidth = 0;
    MI_U16 u16DisplayHeight = 0;
    MHAL_DISP_InputPortAttr_t stHalInputPortAttr;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4612, "layer%d, port%d, port(x:%d,y:%d)!\n", DispLayer, LayerInputPort, pstDispPos->u16X, pstDispPos->u16Y);
    pstLayerRes = DISP_GET_LAYERRES(4618, DispLayer);
    pstPortRes = DISP_GET_PORTRES(4619, DispLayer, LayerInputPort);
    if (!pstLayerRes || !pstPortRes)
    {
        return s32Ret;
    }
    pstDevRes = DISP_GET_DEVRES(4622, pstLayerRes->u8BindedDevID);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4626, DispLayer, LayerInputPort);
    stHalInputPortAttr.u16SrcWidth = pstPortRes->stInputPortAttr.u16SrcWidth;
    stHalInputPortAttr.u16SrcHeight = pstPortRes->stInputPortAttr.u16SrcHeight;
    stHalInputPortAttr.stDispWin.u16X = pstPortRes->stInputPortAttr.stDispWin.u16X;
    stHalInputPortAttr.stDispWin.u16Y = pstPortRes->stInputPortAttr.stDispWin.u16Y;
    stHalInputPortAttr.stDispWin.u16Width = pstPortRes->stInputPortAttr.stDispWin.u16Width;
    stHalInputPortAttr.stDispWin.u16Height = pstPortRes->stInputPortAttr.stDispWin.u16Height;
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD))
    {
        _MI_DISP_ConvertTimingToRes(E_MI_DISP_OUTPUT_USER, &pstDevRes->stSyncInfo, &u16DisplayWidth, &u16DisplayHeight);
    }
    else if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI))
    {
        _MI_DISP_ConvertTimingToRes(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_HDMI], &pstDevRes->stSyncInfo, &u16DisplayWidth, &u16DisplayHeight);
    }
    else if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA))
    {
        _MI_DISP_ConvertTimingToRes(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_VGA], &pstDevRes->stSyncInfo, &u16DisplayWidth, &u16DisplayHeight);
    }
    else
    {
        DBG_ERR(4650, "interface no support\n");
        goto EXIT;
    }
    if (pstDispPos->u16X + pstPortRes->stInputPortAttr.stDispWin.u16Width < u16DisplayWidth
        && pstDispPos->u16Y + pstPortRes->stInputPortAttr.stDispWin.u16Height < u16DisplayHeight)
    {
        stHalInputPortAttr.stDispWin.u16X = pstDispPos->u16X;
        stHalInputPortAttr.stDispWin.u16Y = pstDispPos->u16Y;
        if (!MHAL_DISP_InputPortSetAttr(pstPortRes->pInputPortObj, &stHalInputPortAttr))
        {
            DBG_ERR(4661, "MHAL_DISP_InputPortSetAttr Fail!!!\n");
            goto EXIT;
        }
        pstPortRes->stInputPortAttr.stDispWin.u16X = pstDispPos->u16X;
        pstPortRes->stInputPortAttr.stDispWin.u16Y = pstDispPos->u16Y;
    }
    else
    {
        DBG_ERR(4669, "input port position param is invalid x:%d y:%d disp_w:%d disp_h:%d timing:%dx%d\n", pstDispPos->u16X, pstDispPos->u16Y,
                pstPortRes->stInputPortAttr.stDispWin.u16Width, pstPortRes->stInputPortAttr.stDispWin.u16Height, u16DisplayWidth, u16DisplayHeight);
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4677);

EXIT:
    DISP_UNLOCK_PORT(4680, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4690, "layer%d, port%d!\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4691, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4695, DispLayer, LayerInputPort);
    pstDispPos->u16X = pstPortRes->stInputPortAttr.stDispWin.u16X;
    pstDispPos->u16Y = pstPortRes->stInputPortAttr.stDispWin.u16Y;
    DISP_UNLOCK_PORT(4698, DispLayer, LayerInputPort);
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_PauseInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4710, "layer%d, port %d!\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4711, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }

    DISP_LOCK_PORT(4715, DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4718, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_PAUSE;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_PAUSE;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4725);

EXIT:
    DISP_UNLOCK_PORT(4728, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ResumeInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4738, "Layer%d, port%d!\n", LayerInputPort, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4739, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }

    DISP_LOCK_PORT(4743, DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4746, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_RESUME;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_RESUME;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4753);

EXIT:
    DISP_UNLOCK_PORT(4756, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_StepInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4766, "layer%d, port%d!\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4767, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }

    DISP_LOCK_PORT(4771, DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4774, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_STEP;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_STEP;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4781);

EXIT:
    DISP_UNLOCK_PORT(4784, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ShowInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4794, "layer%d port %d!\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4795, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }

    DISP_LOCK_PORT(4799, DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4802, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_SHOW;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_SHOW;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4809);

EXIT:
    DISP_UNLOCK_PORT(4812, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_HideInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4822, "layer%d, port%d!\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4823, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }

    DISP_LOCK_PORT(4827, DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4831, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_HIDE;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_HIDE;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4838);

EXIT:
    DISP_UNLOCK_PORT(4841, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ClearInputPortBuffer(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_BOOL bClrAll)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4854, "layer %d, port %d, bClrAll:%d\n", DispLayer, LayerInputPort, bClrAll);
    DISP_LOCK_PORT(4857, DispLayer, LayerInputPort);
    pstLayerRes = DISP_GET_LAYERRES(4858, DispLayer);
    pstPortRes = DISP_GET_PORTRES(4859, DispLayer, LayerInputPort);
    if (!pstLayerRes || !pstPortRes)
    {
        return s32Ret;
    }
    pstDevRes = DISP_GET_DEVRES(4862, pstLayerRes->u8BindedDevID);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    u32ChnId = DISP_LAYERPORT_TO_CHN(4865, DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4870, "Input port Not enable!!!\n");
        goto EXIT;
    }
    if (pstDevRes->hDevSysHandle)
    {
        mi_sys_DisableInputPort(pstDevRes->hDevSysHandle, u32ChnId, 0, 0);
        if (mi_sys_EnableInputPort(pstDevRes->hDevSysHandle, u32ChnId, 0, 0) != MI_SUCCESS)
        {
            DBG_ERR(4877, "mi_sys_EnableInputPort Fail!!!\n");
        }
    }
    if (bClrAll == TRUE)
    {
        MHAL_DISP_InputPortEnable(pstPortRes->pInputPortObj, FALSE);
        pstPortRes->bClrAllBuff = TRUE;
    }
    else
    {
        pstPortRes->bClrPendingBuff = TRUE;
    }
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4891);

EXIT:
    DISP_UNLOCK_PORT(4894, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortSyncMode(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_SyncMode_e eMode)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4905, "layer%d, port%d mode %d!\n", DispLayer, LayerInputPort, eMode);
    pstPortRes = DISP_GET_PORTRES(4907, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4911, DispLayer, LayerInputPort);
    if (eMode != E_MI_DISP_SYNC_MODE_CHECK_PTS && eMode != E_MI_DISP_SYNC_MODE_FREE_RUN)
    {
        DBG_ERR(4914, "Invaild sync mode!!!\n");
        goto EXIT;
    }
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4919, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eSyncMode = eMode;
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4925);

EXIT:
    DISP_UNLOCK_PORT(4928, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_QueryInputPortStat(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_QueryChannelStatus_t *pstStatus)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4938, "layer%d, port%d!\n", DispLayer, LayerInputPort);
    pstPortRes = DISP_GET_PORTRES(4939, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4943, DispLayer, LayerInputPort);
    pstStatus->bEnable = pstPortRes->bEnable;
    pstStatus->eStatus = pstPortRes->eStatus;
    DISP_UNLOCK_PORT(4946, DispLayer, LayerInputPort);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(4949);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetZoomInWindow(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_VidWinRect_t *pstCropWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_FUNC_ENTRY(4960, "Layer = %d, port = %d, CropWin[%d, %d, %d, %d]\n", DispLayer, LayerInputPort, pstCropWin->u16X, pstCropWin->u16Y, pstCropWin->u16Width, pstCropWin->u16Height);
    pstPortRes = DISP_GET_PORTRES(4967, DispLayer, LayerInputPort);
    if (!pstPortRes)
    {
        return s32Ret;
    }
    DISP_LOCK_PORT(4971, DispLayer, LayerInputPort);
    if (!_MI_DISP_CheckCropInfo(pstCropWin, &pstPortRes->stInputPortAttr))
    {
        DBG_INFO(4975, "DispLayer:%d LayerInputPort:%d crop param is illegal\n", DispLayer, LayerInputPort);
        DBG_INFO(4976, "crop_x:%d crop_y:%d crop_width:%d crop_height:%d\n", pstCropWin->u16X, pstCropWin->u16Y, pstCropWin->u16Width, pstCropWin->u16Height);
        memset(&pstPortRes->stCropWin, 0, sizeof(MI_DISP_VidWinRect_t));
        pstPortRes->bCrop = FALSE;
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    if (_MI_DISP_IsCropChange(&pstPortRes->stCropWin, pstCropWin))
    {
        memcpy(&pstPortRes->stCropWin, pstCropWin, sizeof(MI_DISP_VidWinRect_t));
        pstPortRes->bCrop = TRUE;
    }
    else
    {
        pstPortRes->bCrop = FALSE;
    }
    DISP_FUNC_EXIT(4995);

EXIT:
    DISP_UNLOCK_PORT(4998, DispLayer, LayerInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(5008, "DEV%d !!!\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(5009, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5013, DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA)))
    {
        DBG_ERR(5015, "Not Support Vga output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    memcpy(pstVgaParam, &pstDevRes->stVgaParam, sizeof(MI_DISP_VgaParam_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5021);

EXIT:
    DISP_UNLOCK_DEV(5024, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MHAL_DISP_VgaParam_t stHalVgaParams;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(5035, "Dev%d CscMatrix %d, Contrast %d, Hue %d, Luma %d, Saturation %d, Gain %d, Sharpness %d\n", DispDev,
                    pstVgaParam->stCsc.eCscMatrix, pstVgaParam->stCsc.u32Contrast, pstVgaParam->stCsc.u32Hue, pstVgaParam->stCsc.u32Luma,
                    pstVgaParam->stCsc.u32Saturation, pstVgaParam->u32Gain, pstVgaParam->u32Sharpness);
    pstDevRes = DISP_GET_DEVRES(5044, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5048, DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA)))
    {
        DBG_ERR(5050, "Not Support Vga output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    if (pstVgaParam->stCsc.u32Contrast > 100 || pstVgaParam->stCsc.u32Hue > 100 || pstVgaParam->stCsc.u32Saturation > 100
        || pstVgaParam->stCsc.u32Luma > 100 || pstVgaParam->u32Gain > 256 || pstVgaParam->u32Sharpness > 256)
    {
        DBG_WRN(5060, "vga param is out of scope\n");
        goto EXIT;
    }
    stHalVgaParams.stCsc.eCscMatrix = (MHAL_DISP_CscMattrix_e)pstVgaParam->stCsc.eCscMatrix;
    stHalVgaParams.stCsc.u32Contrast = pstVgaParam->stCsc.u32Contrast;
    stHalVgaParams.stCsc.u32Hue = pstVgaParam->stCsc.u32Hue;
    stHalVgaParams.stCsc.u32Luma = pstVgaParam->stCsc.u32Luma;
    stHalVgaParams.stCsc.u32Saturation = pstVgaParam->stCsc.u32Saturation;
    stHalVgaParams.u32Gain = pstVgaParam->u32Gain;
    stHalVgaParams.u32Sharpness = pstVgaParam->u32Sharpness;
    if (!MHAL_DISP_DeviceSetVgaParam(pstDevRes->pDispDevObj, &stHalVgaParams))
    {
        DBG_ERR(5074, "MHAL_DISP_DeviceSetVgaParam Fail!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stVgaParam, pstVgaParam, sizeof(MI_DISP_VgaParam_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5081);

EXIT:
    DISP_UNLOCK_DEV(5084, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(5094, "Dev %d !!!\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(5095, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5099, DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI)))
    {
        DBG_ERR(5101, "Not Support HDMI output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    memcpy(pstHdmiParam, &pstDevRes->stHdmiParam, sizeof(MI_DISP_HdmiParam_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5108);

EXIT:
    DISP_UNLOCK_DEV(5111, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MHAL_DISP_HdmiParam_t stHalHdmiParams;

    DISP_FUNC_ENTRY(5122, "Dev%d CscMatrix %d, Contrast %d, Hue %d, Luma %d, Saturation %d\n", DispDev,
                    pstHdmiParam->stCsc.eCscMatrix, pstHdmiParam->stCsc.u32Contrast, pstHdmiParam->stCsc.u32Hue,
                    pstHdmiParam->stCsc.u32Luma, pstHdmiParam->stCsc.u32Saturation);
    pstDevRes = DISP_GET_DEVRES(5129, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5133, DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI)))
    {
        DBG_ERR(5135, "Not Support HDMI output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    if (pstHdmiParam->stCsc.u32Contrast > 100 || pstHdmiParam->stCsc.u32Hue > 100
        || pstHdmiParam->stCsc.u32Saturation > 100 || pstHdmiParam->stCsc.u32Luma > 100)
    {
        DBG_WRN(5143, "hdmi param is out of scope\n");
        goto EXIT;
    }
    stHalHdmiParams.stCsc.eCscMatrix = (MHAL_DISP_CscMattrix_e)pstHdmiParam->stCsc.eCscMatrix;
    stHalHdmiParams.stCsc.u32Contrast = pstHdmiParam->stCsc.u32Contrast;
    stHalHdmiParams.stCsc.u32Hue = pstHdmiParam->stCsc.u32Hue;
    stHalHdmiParams.stCsc.u32Luma = pstHdmiParam->stCsc.u32Luma;
    stHalHdmiParams.stCsc.u32Saturation = pstHdmiParam->stCsc.u32Saturation;
    stHalHdmiParams.u32Sharpness = pstHdmiParam->u32Sharpness;
    if (!MHAL_DISP_DeviceSetHdmiParam(pstDevRes->pDispDevObj, &stHalHdmiParams))
    {
        DBG_ERR(5156, "MHAL_DISP_DeviceSetHdmiParam!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stHdmiParam, pstHdmiParam, sizeof(MI_DISP_HdmiParam_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5163);

EXIT:
    DISP_UNLOCK_DEV(5166, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(5176, "Dev %d !!!\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(5177, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5181, DispDev);
    memcpy(pstCvbsParam, &pstDevRes->stCvbsParam, sizeof(MI_DISP_CvbsParam_t));
    DISP_UNLOCK_DEV(5183, DispDev);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5186);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MHAL_DISP_CvbsParam_t stHalCvbsParams;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(5198, "Dev %d !!!\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(5199, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5203, DispDev);
    stHalCvbsParams.bEnable = pstCvbsParam->bEnable;
    if (!MHAL_DISP_DeviceSetCvbsParam(pstDevRes->pDispDevObj, &stHalCvbsParams))
    {
        DBG_ERR(5207, "MHAL_DISP_DeviceSetCvbsParam Fail!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stCvbsParam, pstCvbsParam, sizeof(MI_DISP_CvbsParam_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5214);

EXIT:
    DISP_UNLOCK_DEV(5217, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(5227, "Dev %d !!!\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(5228, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5232, DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD)))
    {
        DBG_ERR(5234, "Not Support HDMI output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    memcpy(pstLcdParam, &pstDevRes->stLcdParam, sizeof(MI_DISP_LcdParam_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5241);

EXIT:
    DISP_UNLOCK_DEV(5244, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MHAL_DISP_LcdParam_t stHalLcdParams;

    DISP_FUNC_ENTRY(5255, "Dev%d CscMatrix %d, Contrast %d, Hue %d, Luma %d, Saturation %d\n", DispDev,
                    pstLcdParam->stCsc.eCscMatrix, pstLcdParam->stCsc.u32Contrast, pstLcdParam->stCsc.u32Hue,
                    pstLcdParam->stCsc.u32Luma, pstLcdParam->stCsc.u32Saturation);
    pstDevRes = DISP_GET_DEVRES(5262, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5266, DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD)))
    {
        DBG_ERR(5269, "Not Support HDMI output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    if (pstLcdParam->stCsc.u32Contrast > 100 || pstLcdParam->stCsc.u32Hue > 100 || pstLcdParam->stCsc.u32Saturation > 100
        || pstLcdParam->stCsc.u32Luma > 100 || pstLcdParam->u32Sharpness > 256)
    {
        DBG_WRN(5278, "lcd param is out of scope\n");
        goto EXIT;
    }
    stHalLcdParams.stCsc.eCscMatrix = (MHAL_DISP_CscMattrix_e)pstLcdParam->stCsc.eCscMatrix;
    stHalLcdParams.stCsc.u32Contrast = pstLcdParam->stCsc.u32Contrast;
    stHalLcdParams.stCsc.u32Hue = pstLcdParam->stCsc.u32Hue;
    stHalLcdParams.stCsc.u32Luma = pstLcdParam->stCsc.u32Luma;
    stHalLcdParams.stCsc.u32Saturation = pstLcdParam->stCsc.u32Saturation;
    stHalLcdParams.u32Sharpness = pstLcdParam->u32Sharpness;
    if (!MHAL_DISP_DeviceSetLcdParam(pstDevRes->pDispDevObj, &stHalLcdParams))
    {
        DBG_ERR(5291, "MHAL_DISP_DeviceSetHdmiParam!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stLcdParam, pstLcdParam, sizeof(MI_DISP_LcdParam_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5298);

EXIT:
    DISP_UNLOCK_DEV(5301, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceGetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DISP_FUNC_ENTRY(5311, "Dev %d !!!\n", DispDev);
    pstDevRes = DISP_GET_DEVRES(5313, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5317, DispDev);
    memcpy(pstColorTempInfo, &pstDevRes->stColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    DISP_UNLOCK_DEV(5320, DispDev);
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT_MSG(5322, "Dev %d, BGR offset(%d,%d,%d), BGR Color(%d,%d,%d)!!!\n", DispDev,
                       pstColorTempInfo->u16BlueOffset, pstColorTempInfo->u16GreenOffset, pstColorTempInfo->u16RedOffset,
                       pstColorTempInfo->u16BlueColor, pstColorTempInfo->u16GreenColor, pstColorTempInfo->u16RedColor);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceSetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MHAL_DISP_ColorTempeture_t stHalColorTempInfo;

    DISP_FUNC_ENTRY(5334, "Dev %d, BGR offset(%d,%d,%d), BGR Color(%d,%d,%d)!!!\n", DispDev,
                    pstColorTempInfo->u16BlueOffset, pstColorTempInfo->u16GreenOffset, pstColorTempInfo->u16RedOffset,
                    pstColorTempInfo->u16BlueColor, pstColorTempInfo->u16GreenColor, pstColorTempInfo->u16RedColor);
    pstDevRes = DISP_GET_DEVRES(5343, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5347, DispDev);
    stHalColorTempInfo.u16BlueColor = pstColorTempInfo->u16BlueColor;
    stHalColorTempInfo.u16GreenColor = pstColorTempInfo->u16GreenColor;
    stHalColorTempInfo.u16RedColor = pstColorTempInfo->u16RedColor;
    stHalColorTempInfo.u16BlueOffset = pstColorTempInfo->u16BlueOffset;
    stHalColorTempInfo.u16GreenOffset = pstColorTempInfo->u16GreenOffset;
    stHalColorTempInfo.u16RedOffset = pstColorTempInfo->u16RedOffset;
    if (!MHAL_DISP_DeviceSetColorTempeture(pstDevRes->pDispDevObj, &stHalColorTempInfo))
    {
        DBG_ERR(5358, "MHAL_DISP_DeviceSetColorTempeture Fail!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stColorTempInfo, pstColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5366);

EXIT:
    DISP_UNLOCK_DEV(5369, DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceSetGammaParam(MI_DISP_DEV DispDev, MI_DISP_GammaParam_t *pstGammaParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_U8 *pu8ColorR = NULL;
    MI_U8 *pu8ColorG = NULL;
    MI_U8 *pu8ColorB = NULL;
    MHAL_DISP_GammaParam_t stHalGammaInfo;

    DISP_FUNC_ENTRY(5383, "");
    pstDevRes = DISP_GET_DEVRES(5384, DispDev);
    if (!pstDevRes)
    {
        return s32Ret;
    }
    DISP_LOCK_DEV(5388, DispDev);
    pu8ColorR = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    pu8ColorG = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    pu8ColorB = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    memset(&stHalGammaInfo, 0, sizeof(MHAL_DISP_GammaParam_t));
    if (pu8ColorR && pu8ColorG && pu8ColorB)
    {
        CamOsCopyFromUpperLayer(pu8ColorR, pstGammaParam->pu8ColorR, pstGammaParam->u16EntryNum);
        CamOsCopyFromUpperLayer(pu8ColorG, pstGammaParam->pu8ColorG, pstGammaParam->u16EntryNum);
        CamOsCopyFromUpperLayer(pu8ColorB, pstGammaParam->pu8ColorB, pstGammaParam->u16EntryNum);
        stHalGammaInfo.pu8ColorR = pu8ColorR;
        stHalGammaInfo.pu8ColorG = pu8ColorG;
        stHalGammaInfo.pu8ColorB = pu8ColorB;
        stHalGammaInfo.u16EntryNum = pstGammaParam->u16EntryNum;
        stHalGammaInfo.bEn = pstGammaParam->bEn;
    }
    else
    {
        DBG_ERR(5410, "copy colorR/G/B from user failed\n");
        goto EXIT;
    }
    if (MHAL_DISP_DeviceSetGammaParam(pstDevRes->pDispDevObj, &stHalGammaInfo) != TRUE)
    {
        DBG_ERR(5416, "MHAL_DISP_DeviceSetGammaParam failed\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stGammaParam, pstGammaParam, sizeof(MI_DISP_GammaParam_t));
    s32Ret = MI_SUCCESS;
    DISP_FUNC_EXIT(5423);

EXIT:
    DISP_UNLOCK_DEV(5426, DispDev);
    if (pu8ColorR)
    {
        CamOsMemRelease(pu8ColorR);
    }
    if (pu8ColorG)
    {
        CamOsMemRelease(pu8ColorG);
    }
    if (pu8ColorB)
    {
        CamOsMemRelease(pu8ColorB);
    }
    return s32Ret;
}
