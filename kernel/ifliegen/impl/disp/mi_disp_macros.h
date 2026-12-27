#ifndef _MI_DISP_MACROS_H_
#define _MI_DISP_MACROS_H_

#include "mi_common_datatype.h"
#include "mi_module_define.h"

#define DBG_TASK(line, fmt, args...) MI_PRINT(7, 7, "", "\x1b[1;32m", line, fmt, ##args)

#define MI_DISP_BUG_ON(line, cond)    \
    do                                \
    {                                 \
        if (cond)                     \
        {                             \
            MI_SYS_PROC_BugOn(line);  \
        }                             \
    } while (0)

#define MI_DISP_PIXEL_FORMAT_NAME(x) \
    ((x) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV ? "yuv422yuyv" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU ? "yuv422yvyu" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY ? "yuv422uyvy" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY ? "yuv422vyuy" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ARGB8888 ? "argb8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ABGR8888 ? "abgr8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_BGRA8888 ? "bgra8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_RGB565 ? "rgb565" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ARGB1555 ? "argb1555" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 ? "yuv422sp" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 ? "yuv420sp" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 ? "yuv420nv21" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR ? "yuv422p" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR ? "yuv420p" \
     : "UNKNOWN")

#define MI_DISP_IS_SUPPORT_PIXEL_FORMAT(x) \
    ({ \
        MI_BOOL _bRet = FALSE; \
        if ((x) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV \
            || (x) == E_MI_SYS_PIXEL_FRAME_ARGB8888 \
            || (x) == E_MI_SYS_PIXEL_FRAME_ABGR8888 \
            || (x) == E_MI_SYS_PIXEL_FRAME_BGRA8888 \
            || (x) == E_MI_SYS_PIXEL_FRAME_RGB565 \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR) \
        { \
            _bRet = TRUE; \
        } \
        else \
        { \
            _bRet = FALSE; \
        } \
        _bRet; \
    })

#define MI_DISP_COMMON_CONVERT_RGB_DATA_TYPE(line, x) \
    ({ \
        MI_DISP_IMPL_MhalPnlRgbDataType_e eHalRgbDataType; \
        switch (x) \
        { \
            case 0: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_RGB888; \
                break; \
            case 1: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_RGB666; \
                break; \
            case 2: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_RGB565; \
                break; \
            case 3: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_RGB444; \
                break; \
            case 4: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_RGB333; \
                break; \
            case 5: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_RGB332; \
                break; \
            case 6: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_BGR888; \
                break; \
            case 7: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_BGR666; \
                break; \
            case 8: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_BGR565; \
                break; \
            case 9: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_BGR444; \
                break; \
            case 10: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_BGR333; \
                break; \
            case 11: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_BGR332; \
                break; \
            case 12: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_UY0VY1; \
                break; \
            case 13: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_VY0UY1; \
                break; \
            case 14: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_UY1VY0; \
                break; \
            case 15: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_VY1UY0; \
                break; \
            case 16: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_Y0UY1V; \
                break; \
            case 17: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_Y0VY1U; \
                break; \
            case 18: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_Y1UY0V; \
                break; \
            case 19: \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_Y1VY0U; \
                break; \
            default: \
                DBG_ERR(line, "invalid rgb data type:%d\n", x); \
                eHalRgbDataType = E_MI_DISP_MHALPNL_RGB_DTYPE_RGB888; \
                break; \
        } \
        eHalRgbDataType; \
    })

#define MI_DISP_INTERFACE_NAME(x) \
    ((x) == E_MI_DISP_INTF_CVBS ? "CVBS" \
     : (x) == E_MI_DISP_INTF_VGA ? "VGA" \
     : (x) == E_MI_DISP_INTF_BT656 ? "BT656" \
     : (x) == E_MI_DISP_INTF_BT601 ? "BT601" \
     : (x) == E_MI_DISP_INTF_BT1120 ? "BT1120" \
     : (x) == E_MI_DISP_INTF_BT1120_DDR ? "BT1120_DDR" \
     : (x) == E_MI_DISP_INTF_MCU ? "MCU" \
     : (x) == E_MI_DISP_INTF_MCU_NOFLM ? "MCU_NOFLM" \
     : (x) == E_MI_DISP_INTF_HDMI ? "HDMI" \
     : (x) == E_MI_DISP_INTF_LCD ? "LCD" \
     : (x) == E_MI_DISP_INTF_TTL ? "TTL" \
     : (x) == E_MI_DISP_INTF_MIPIDSI ? "MIPI_DSI" \
     : (x) == E_MI_DISP_INTF_MIPIDSI1 ? "MIPI_DSI1" \
     : (x) == E_MI_DISP_INTF_TTL_SPI_IF ? "TTL_SPI" \
     : (x) == E_MI_DISP_INTF_SRGB ? "SRGB" \
     : (x) == E_MI_DISP_INTF_LVDS ? "LVDS" \
     : (x) == E_MI_DISP_INTF_LVDS1 ? "LVDS1" \
     : (x) == E_MI_DISP_INTF_DUAL_LVDS ? "DUAL_LVDS" \
     : "UNKNOWN")

#define MI_DISP_TIMING_NAME(x) \
    ((x) == E_MI_DISP_OUTPUT_PAL ? "PAL" \
     : (x) == E_MI_DISP_OUTPUT_NTSC ? "NTSC" \
     : (x) == E_MI_DISP_OUTPUT_480i60 ? "480I60" \
     : (x) == E_MI_DISP_OUTPUT_576i50 ? "576I50" \
     : (x) == E_MI_DISP_OUTPUT_480P60 ? "480P60" \
     : (x) == E_MI_DISP_OUTPUT_576P50 ? "576P50" \
     : (x) == E_MI_DISP_OUTPUT_720P50 ? "720P50" \
     : (x) == E_MI_DISP_OUTPUT_720I50 ? "720I50" \
     : (x) == E_MI_DISP_OUTPUT_720P60 ? "720P60" \
     : (x) == E_MI_DISP_OUTPUT_720I60 ? "720I60" \
     : (x) == E_MI_DISP_OUTPUT_1080P24 ? "1080P24" \
     : (x) == E_MI_DISP_OUTPUT_1080P25 ? "1080P25" \
     : (x) == E_MI_DISP_OUTPUT_1080P30 ? "1080P30" \
     : (x) == E_MI_DISP_OUTPUT_1080I25 ? "1080I25" \
     : (x) == E_MI_DISP_OUTPUT_1080I30 ? "1080I30" \
     : (x) == E_MI_DISP_OUTPUT_1080I50 ? "1080I50" \
     : (x) == E_MI_DISP_OUTPUT_1080I60 ? "1080I60" \
     : (x) == E_MI_DISP_OUTPUT_1080P50 ? "1080P50" \
     : (x) == E_MI_DISP_OUTPUT_1080P60 ? "1080P60" \
     : (x) == E_MI_DISP_OUTPUT_640x480_60 ? "640x480P60" \
     : (x) == E_MI_DISP_OUTPUT_800x600_60 ? "800x600P60" \
     : (x) == E_MI_DISP_OUTPUT_1024x768_60 ? "1024x768P60" \
     : (x) == E_MI_DISP_OUTPUT_1280x1024_60 ? "1280x1024P60" \
     : (x) == E_MI_DISP_OUTPUT_1366x768_60 ? "1366x768P60" \
     : (x) == E_MI_DISP_OUTPUT_1440x900_60 ? "1440x900P60" \
     : (x) == E_MI_DISP_OUTPUT_1280x800_60 ? "1280x800P60" \
     : (x) == E_MI_DISP_OUTPUT_1680x1050_60 ? "1680x1050P60" \
     : (x) == E_MI_DISP_OUTPUT_1920x2160_30 ? "1920x2160P30" \
     : (x) == E_MI_DISP_OUTPUT_1600x1200_60 ? "1600x1200P60" \
     : (x) == E_MI_DISP_OUTPUT_1920x1200_60 ? "1920x1200P60" \
     : (x) == E_MI_DISP_OUTPUT_2560x1440_30 ? "2560x1440P30" \
     : (x) == E_MI_DISP_OUTPUT_2560x1600_60 ? "2560x1600P60" \
     : (x) == E_MI_DISP_OUTPUT_3840x2160_30 ? "3840x2160P30" \
     : (x) == E_MI_DISP_OUTPUT_3840x2160_60 ? "3840x2160P60" \
     : (x) == E_MI_DISP_OUTPUT_1920x1080_5994 ? "1920x1080P59.94" \
     : (x) == E_MI_DISP_OUTPUT_1920x1080_2997 ? "1920x1080P29.97" \
     : (x) == E_MI_DISP_OUTPUT_1280x720_5994 ? "1280x720P59.94" \
     : (x) == E_MI_DISP_OUTPUT_1280x720_2997 ? "1280x720P29.97" \
     : (x) == E_MI_DISP_OUTPUT_720P24 ? "720P24" \
     : (x) == E_MI_DISP_OUTPUT_720P25 ? "720P25" \
     : (x) == E_MI_DISP_OUTPUT_720I25 ? "720I25" \
     : (x) == E_MI_DISP_OUTPUT_720P30 ? "720P30" \
     : (x) == E_MI_DISP_OUTPUT_720I30 ? "720I30" \
     : (x) == E_MI_DISP_OUTPUT_1920x1080_2398 ? "1920x1080@23.98" \
     : (x) == E_MI_DISP_OUTPUT_2560x1440_50 ? "2560x1440@50" \
     : (x) == E_MI_DISP_OUTPUT_2560x1440_60 ? "2560x1440@60" \
     : (x) == E_MI_DISP_OUTPUt_3840x2160_24 ? "3840x2160@24" \
     : (x) == E_MI_DISP_OUTPUT_3840x2160_25 ? "3840x2160@25" \
     : (x) == E_MI_DISP_OUTPUT_3840x2160_2997 ? "3840x2160@29.97" \
     : (x) == E_MI_DISP_OUTPUT_848x480_60 ? "848x480@60" \
     : (x) == E_MI_DISP_OUTPUT_1280x768_60 ? "1280x768@60" \
     : (x) == E_MI_DISP_OUTPUT_1280x960_60 ? "1280x960@60" \
     : (x) == E_MI_DISP_OUTPUT_1360x768_60 ? "1360x768@60" \
     : (x) == E_MI_DISP_OUTPUT_1400x1050_60 ? "1400x1050@60" \
     : (x) == E_MI_DISP_OUTPUT_1600x900_60 ? "1600x900@60" \
     : (x) == E_MI_DISP_OUTPUT_1920x1440_60 ? "1920x1440@60" \
     : (x) == E_MI_DISP_OUTPUT_USER ? "user" \
     : "UNKNOWN")

#define MI_DISP_COMPRESS_MODE_NAME(x) \
    ((x) == E_MI_SYS_COMPRESS_MODE_NONE ? "none" \
     : (x) == E_MI_SYS_COMPRESS_MODE_TO_6BIT ? "to6bit" \
     : "UNKNOWN")

#define MI_DISP_CHECK_DEV_RES(line, res, dev, ret, label) \
    do \
    { \
        if (res == NULL || res->pDispDevObj == NULL) \
        { \
            DBG_ERR(line, "DevRes %d is null\n", dev); \
            ret = MI_ERR_DISP_ILLEGAL_PARAM; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_DEV_ENABLE(line, res, dev, ret, label) \
    do \
    { \
        if (res == NULL || res->pDispDevObj == NULL) \
        { \
            DBG_ERR(line, "DevRes %d is null\n", dev); \
            ret = MI_ERR_DISP_ILLEGAL_PARAM; \
            goto label; \
        } \
        if (res->s32EnableCnt == 0) \
        { \
            DBG_ERR(line, "Dev %d is disabled\n", res->u8DevId); \
            ret = MI_ERR_DISP_DEV_NOT_ENABLE; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_DEV_PUBATTR(line, res, dev, ret, label) \
    do \
    { \
        if (res == NULL || res->pDispDevObj == NULL) \
        { \
            DBG_ERR(line, "DevRes %d is null\n", dev); \
            ret = MI_ERR_DISP_ILLEGAL_PARAM; \
            goto label; \
        } \
        if (res->u32Interface == 0) \
        { \
            DBG_ERR(line, "Dev %d PubAttr not set\n", dev); \
            ret = MI_ERR_DISP_NOT_PERMIT; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_DEV_WBC(line, res, ret, label) \
    do \
    { \
        if (res->pstWbcRes && res->pstWbcRes->s32EnableCnt) \
        { \
            DBG_ERR(line, "Wbc %d is enabled\n", res->pstWbcRes->u32WbcId); \
            ret = MI_ERR_DISP_NOT_PERMIT; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_LAYER_RES(line, res, layer, ret, label) \
    do \
    { \
        if (res == NULL || res->pVideoLayerObj == NULL) \
        { \
            DBG_ERR(line, "LayerRes is null\n", layer); \
            ret = MI_ERR_DISP_ILLEGAL_PARAM; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_LAYER_BIND(line, res, ret, label) \
    do \
    { \
        if (res->pstDevRes == NULL) \
        { \
            DBG_ERR(line, "Layer %d no bind dev\n", res->u32LayerId); \
            ret = MI_ERR_DISP_LAYER_NOT_BIND; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_LAYER_ENABLE(line, res, layer, ret, label) \
    do \
    { \
        if (res == NULL || res->pVideoLayerObj == NULL) \
        { \
            DBG_ERR(line, "LayerRes is null\n", layer); \
            ret = MI_ERR_DISP_ILLEGAL_PARAM; \
            goto label; \
        } \
        if (res->pstDevRes == NULL) \
        { \
            DBG_ERR(line, "Layer %d no bind dev\n", res->u32LayerId); \
            ret = MI_ERR_DISP_LAYER_NOT_BIND; \
            goto label; \
        } \
        if (res->s32EnableCnt == 0) \
        { \
            DBG_ERR(line, "Layer %d is disabled\n", res->u32LayerId); \
            ret = MI_ERR_DISP_LAYER_NOT_ENABLE; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_LAYER_PORT_DISABLE(line, res, ret, label) \
    do \
    { \
        MI_DISP_IMPL_InputChnRes_t *_pstChnResPos; \
        CAM_OS_LIST_FOR_EACH_ENTRY(_pstChnResPos, &res->stLayerChnRefer, stLayerChnRefer) \
        { \
            MI_DISP_BUG_ON(line, _pstChnResPos->pstLayerRes != res); \
            if (_pstChnResPos->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE) \
            { \
                DBG_ERR(line, "Layer %d Port %d is enabled\n", res->u32LayerId, _pstChnResPos->u8PortId); \
                ret = MI_ERR_DISP_INPUTPORT_NOT_DISABLE; \
                goto label; \
            } \
        } \
    } while (0)

#define MI_DISP_CHECK_PORT_RES(line, res, layer, port, ret, label) \
    do \
    { \
        if (res == NULL || res->pInputPortObj == NULL) \
        { \
            DBG_ERR(line, "Layer %d Port %d Res is null\n", layer, port); \
            ret = MI_ERR_DISP_ILLEGAL_PARAM; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_PORT_ENABLE(line, res, layer, port, ret, label) \
    do \
    { \
        if (res == NULL || res->pInputPortObj == NULL) \
        { \
            DBG_ERR(line, "Layer %d Port %d Res is null\n", layer, port); \
            ret = MI_ERR_DISP_ILLEGAL_PARAM; \
            goto label; \
        } \
        if (!(res->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE)) \
        { \
            DBG_ERR(line, "Layer %d Port %d is disabled\n", layer, port); \
            ret = MI_ERR_DISP_INPUTPORT_NOT_ENABLE; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_CHECK_PORT_ATTR(line, res, layer, port, ret, label) \
    do \
    { \
        if (res == NULL || res->pInputPortObj == NULL) \
        { \
            DBG_ERR(line, "Layer %d Port %d Res is null\n", layer, port); \
            ret = MI_ERR_DISP_ILLEGAL_PARAM; \
            goto label; \
        } \
        if (!(res->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ATTRSET)) \
        { \
            DBG_ERR(line, "Layer %d Port %d Attr not set\n", layer, port); \
            ret = MI_ERR_DISP_NOT_PERMIT; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_IS_VALID_DEV(line, dev) \
    ({ \
        int __ret = 1; \
        if ((dev) < 0 || (dev) >= g_stDispModRes.stCapabilityCfg.u32DeviceCnt) \
        { \
            DBG_ERR(line, "Invalid Dev:%d\n", dev); \
            __ret = 0; \
        } \
        __ret; \
    })

#define MI_DISP_IS_VALID_WBC(line, dev) \
    ({ \
        int __ret = 1; \
        if ((dev) < 0 || (dev) >= g_stDispModRes.stCapabilityCfg.u32WbcDeviceCnt) \
        { \
            DBG_ERR(line, "Invalid Wbc:%d\n", dev); \
            __ret = 0; \
        } \
        __ret; \
    })

#define MI_DISP_IS_VALID_PORT(line, layer, port) \
    ({ \
        int __ret = 1; \
        if ((port) >= MI_DISP_COMMON_GetLayerPortCnt(layer)) \
        { \
            DBG_ERR(line, "Invalid Port:%d\n", port); \
            __ret = 0; \
        } \
        __ret; \
    })

#define MI_DISP_GET_DEV_RES(line, dev) \
    ({ \
        MI_DISP_IMPL_DevRes_t *__pstDevRes = NULL; \
        if (MI_DISP_IS_VALID_DEV(line, dev) && g_stDispModRes.apstDevRes) \
        { \
            __pstDevRes = g_stDispModRes.apstDevRes[dev]; \
        } \
        __pstDevRes; \
    })

#define MI_DISP_GET_CHN_RES(layer, port) \
    ({ \
        MI_DISP_IMPL_LayerRes_t *_pstLayerRes; \
        MI_DISP_IMPL_InputChnRes_t *_pstChnResPos; \
        MI_DISP_IMPL_InputChnRes_t *_pstGetChnRes = NULL; \
        if (MI_DISP_COMMON_IsValidLayerId(layer)) \
        { \
            _pstLayerRes = MI_DISP_COMMON_GetLayerRes(layer); \
            if (_pstLayerRes) \
            { \
                CAM_OS_LIST_FOR_EACH_ENTRY(_pstChnResPos, &_pstLayerRes->stLayerChnRefer, stLayerChnRefer) \
                { \
                    if (_pstChnResPos->u8PortId == (port)) \
                    { \
                        _pstGetChnRes = _pstChnResPos; \
                        break; \
                    } \
                } \
            } \
        } \
        _pstGetChnRes; \
    })

#define MI_DISP_PQ_FLAGS_BIN    0x1
#define MI_DISP_PQ_FLAGS_FREE   0x4
#define MI_DISP_PQ_FLAGS_BYPASS 0x6

#define MI_DISP_MIN(a, b) ((a) < (b) ? (a) : (b))
#define MI_DISP_MAX(a, b) ((a) > (b) ? (a) : (b))

#define MI_DISP_LCD_INTF_MASK \
    ((1 << E_MI_DISP_INTF_LCD) \
     | (1 << E_MI_DISP_INTF_TTL) \
     | (1 << E_MI_DISP_INTF_TTL_SPI_IF) \
     | (1 << E_MI_DISP_INTF_MIPIDSI) \
     | (1 << E_MI_DISP_INTF_MIPIDSI1) \
     | (1 << E_MI_DISP_INTF_BT656) \
     | (1 << E_MI_DISP_INTF_BT601) \
     | (1 << E_MI_DISP_INTF_BT1120) \
     | (1 << E_MI_DISP_INTF_BT1120_DDR) \
     | (1 << E_MI_DISP_INTF_MCU) \
     | (1 << E_MI_DISP_INTF_MCU_NOFLM) \
     | (1 << E_MI_DISP_INTF_SRGB) \
     | (1 << E_MI_DISP_INTF_LVDS) \
     | (1 << E_MI_DISP_INTF_LVDS1) \
     | (1 << E_MI_DISP_INTF_DUAL_LVDS))

#define MI_DISP_CHECK_LCD_INTERFACE(line, res, dev, ret, label) \
    do \
    { \
        MI_U32 _u32Interface = res->u32Interface; \
        if (!(_u32Interface & MI_DISP_LCD_INTF_MASK)) \
        { \
            DBG_ERR(line, "dev%d interface is't match\n", dev); \
            ret = MI_ERR_DISP_NOT_PERMIT; \
            goto label; \
        } \
    } while (0)

#define MI_DISP_ALIGN_UP(x, a)       (((x) + (a)-1) & ~((a)-1))
#define MI_DISP_ALIGN_DOWN(x, a)     ((x) & ~((a)-1))
#define MI_DISP_ALIGN_UP_DIV(x, a)   (((x) + (a)-1) / (a) * (a))
#define MI_DISP_ALIGN_DOWN_DIV(x, a) ((x) / (a) * (a))

#define DBG_CHN_TRACE(line, res, fmt, args...) \
    do \
    { \
        if (g_stModuleParam.au32LayerTraceLevel[(res)->pstLayerRes->u32LayerId] & (1 << (res)->u8PortId)) \
        { \
            MI_SYS_PROC_Print(1, 0, "\0017", "\x1b[1;37m", "[%s:%d]" fmt, IS_PRINT_MATCH_disp, "", "", "", __FUNCTION__, line, ##args); \
        } \
    } while (0)

#define MI_DISP_CHN_STATUS_IS_ENABLE(status) (((status)&E_MI_DISP_IMPL_CHNSTATUS_ENABLE) ? TRUE : FALSE)
#define MI_DISP_CHN_IS_ENABLE(res) MI_DISP_CHN_STATUS_IS_ENABLE((res)->eChnStatus)
#define MI_DISP_CHN_IS_SUSPEND(res) (((res)->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_SUSPEND) ? TRUE : FALSE)
#define MI_DISP_CHN_IS_PAUSE(res) (((res)->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_PAUSE) ? TRUE : FALSE)

#endif
