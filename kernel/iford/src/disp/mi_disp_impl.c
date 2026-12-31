#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_disp_datatype.h"
#include "disp/mi_disp_impl_datatype.h"
#include "common/cjson.h"
#include "mi_disp_modparam.h"
#include "hal_common/disp_debug.h"
#include "mi_disp_common.h"
#include "mi_rgn_datatype.h"
#include "hal_common/iford/hal_disp_chip.h"
#include "hal_common/hal_disp_irq.h"
#include "hal_common/iford/hal_disp_picture.h"
#include "hal_common/drv_disp_if.h"
#include "common/mi_common_cjson.h"
#include "hal_common/drv_disp_irq.h"
#include "mi_disp_pass.h"
#include "mi_disp_platform.h"
#include "mi_disp_log.h"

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
#define MI_DISP_COMPRESS_MODE_NAME(x) \
    ((x) == E_MI_SYS_COMPRESS_MODE_NONE ? "none" \
     : (x) == E_MI_SYS_COMPRESS_MODE_TO_6BIT ? "to6bit" \
     : "UNKNOWN")
#define MI_DISP_BUG_ON(line, cond)    \
    do                                \
    {                                 \
        if (cond)                     \
        {                             \
            MI_SYS_Proc_BugOn(line);  \
        }                             \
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
#define MI_DISP_GET_DEV_RES(line, dev) \
    ({ \
        MI_DISP_IMPL_DevRes_t *__pstDevRes = NULL; \
        if (MI_DISP_IS_VALID_DEV(line, dev) && g_stDispModRes.apstDevRes) \
        { \
            __pstDevRes = g_stDispModRes.apstDevRes[dev]; \
        } \
        __pstDevRes; \
    })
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

#define MI_DISP_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MI_DISP_MIN(a, b) ((a) < (b) ? (a) : (b))

#define MHAL_DISP_INTF_DUAL_LVDS  (0x01L << 27)
#define MHAL_DISP_INTF_LVDS1      (0x01L << 26)
#define MHAL_DISP_INTF_LVDS       (0x01L << 25)
#define MHAL_DISP_INTF_SRGB       (0x01L << 22)
#define MHAL_DISP_INTF_MCU_NOFLM  (0x01L << 23)
#define MHAL_DISP_INTF_MCU        (0x01L << 21)
#define MHAL_DISP_INTF_BT1120     (0x01L << 20)
#define MHAL_DISP_INTF_BT601      (0x01L << 19)
#define MHAL_DISP_INTF_BT656      (0x01L << 18)
#define MHAL_DISP_INTF_MIPIDSI1   (0x01L << 28)
#define MHAL_DISP_INTF_MIPIDSI    (0x01L << 17)
#define MHAL_DISP_INTF_TTL        (0x01L << 16)
#define MHAL_DISP_INTF_YPBPR      (0x01L << 3)
#define MHAL_DISP_INTF_LCD        (0x01L << 4)
#define MHAL_DISP_INTF_VGA        (0x01L << 2)
#define MHAL_DISP_INTF_CVBS       (0x01L << 1)
#define MHAL_DISP_INTF_HDMI       (0x01L << 0)

cJSON *mi_common_CjsonGetCustomerCjson(const char *path);
MI_S32 MI_DISP_IMPL_StepInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);
MI_S32 MI_DISP_IMPL_ShowInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);
MI_S32 MI_DISP_IMPL_SetZoomInWindow(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_VidWinRect_t *pstCropWin);
MI_S32 MI_DISP_IMPL_SetVideoLayerRotateMode(MI_DISP_LAYER DispLayer, MI_DISP_RotateConfig_t *pstRotateConfig);
MI_S32 MI_DISP_IMPL_SetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam);
MI_S32 MI_DISP_IMPL_SetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam);
MI_S32 MI_DISP_IMPL_SetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam);
MI_S32 MI_DISP_IMPL_SetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam);
MI_S32 MI_DISP_IMPL_ResumeInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);
MI_S32 MI_DISP_IMPL_PauseInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);
MI_S32 MI_DISP_IMPL_HideInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);
MI_S32 MI_DISP_IMPL_GetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam);
MI_S32 MI_DISP_IMPL_GetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam);
MI_S32 MI_DISP_IMPL_GetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam);
MI_S32 MI_DISP_IMPL_GetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam);
MI_S32 MI_DISP_IMPL_DeviceSetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo);
MI_S32 MI_DISP_IMPL_ClearInputPortBuffer(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_BOOL bClrAll);
MI_S32 MI_DISP_IMPL_BindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev);
CamProcEntry_t *MI_DEVICE_GetSelfDir_disp(void);

static MI_S32 _MI_DISP_IMPL_CheckLayerAttrParam(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_LayerRes_t *pstLayerRes, const MI_DISP_VideoLayerAttr_t *pstLayerAttr);
static MI_S32 _MI_DISP_IMPL_CheckRotateParam(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_RotateConfig_t *pstRotateConfig);
static MI_S32 _MI_DISP_IMPL_CheckInputPortParam(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes, const MI_DISP_InputPortAttr_t *pstInputPortAttr);
MI_BOOL DRV_DISP_DEBUG_GetHalProcfsOps(DRV_DISP_DEBUG_ProcfsOps_t **ppProcfsOps);




MI_DISP_IMPL_ModRes_t g_stDispModRes;


MI_DISP_IMPL_MhalMemAllocConfig_t g_stDispHalAlloc;


static CamOsTsem_t g_miDispInit;


MI_DISP_IMPL_ModRefOpsParam_t *g_pstDispModRefOpsParam;


static MI_DISP_COMMON_ParamInfo_t g_stParamInfo;


static const char *g_aszPnlNameList[5] = {"m_pnlList", "m_hdmiList", "m_btList", "m_mipidsiList", "m_lvdsList"};

static MI_U32 _MI_DISP_IMPL_MiToMhalIntf(MI_DISP_Interface_e eIntfType)
{
    MI_U32 u32HalInterface = MHAL_DISP_INTF_HDMI;

    switch (eIntfType)
    {
        case E_MI_DISP_INTF_HDMI:
            u32HalInterface = MHAL_DISP_INTF_HDMI;
            break;
        case E_MI_DISP_INTF_CVBS:
            u32HalInterface = MHAL_DISP_INTF_CVBS;
            break;
        case E_MI_DISP_INTF_VGA:
            u32HalInterface = MHAL_DISP_INTF_VGA;
            break;
        case E_MI_DISP_INTF_LCD:
            u32HalInterface = MHAL_DISP_INTF_LCD;
            break;
        case E_MI_DISP_INTF_YPBPR:
            u32HalInterface = MHAL_DISP_INTF_YPBPR;
            break;
        case E_MI_DISP_INTF_TTL:
        case E_MI_DISP_INTF_TTL_SPI_IF:
            u32HalInterface = MHAL_DISP_INTF_TTL;
            break;
        case E_MI_DISP_INTF_MIPIDSI:
            u32HalInterface = MHAL_DISP_INTF_MIPIDSI;
            break;
        case E_MI_DISP_INTF_MIPIDSI1:
            u32HalInterface = MHAL_DISP_INTF_MIPIDSI1;
            break;
        case E_MI_DISP_INTF_BT656:
            u32HalInterface = MHAL_DISP_INTF_BT656;
            break;
        case E_MI_DISP_INTF_BT601:
            u32HalInterface = MHAL_DISP_INTF_BT601;
            break;
        case E_MI_DISP_INTF_BT1120:
            u32HalInterface = MHAL_DISP_INTF_BT1120;
            break;
        case E_MI_DISP_INTF_MCU:
            u32HalInterface = MHAL_DISP_INTF_MCU;
            break;
        case E_MI_DISP_INTF_MCU_NOFLM:
            u32HalInterface = MHAL_DISP_INTF_MCU_NOFLM;
            break;
        case E_MI_DISP_INTF_SRGB:
            u32HalInterface = MHAL_DISP_INTF_SRGB;
            break;
        case E_MI_DISP_INTF_LVDS:
            u32HalInterface = MHAL_DISP_INTF_LVDS;
            break;
        case E_MI_DISP_INTF_LVDS1:
            u32HalInterface = MHAL_DISP_INTF_LVDS1;
            break;
        case E_MI_DISP_INTF_DUAL_LVDS:
            u32HalInterface = MHAL_DISP_INTF_DUAL_LVDS;
            break;
        default:
            DBG_ERR(116, "invalid intf:%d\n", eIntfType);
            break;
    }
    return u32HalInterface;
}

static MI_U32 _MI_DISP_IMPL_GetVideoLayerId(MI_U8 u8DevId, MI_U32 u32LayerType)
{
    u32 v2;

    if (u8DevId == 0)
    {
        if (u32LayerType == 0)
            return 0;
        if (u32LayerType == 1)
        {
            v2 = 0;
        }
        else if (u32LayerType == 2)
        {
            v2 = 8;
        }
        else if (u32LayerType == 3)
        {
            v2 = 0xc;
        }
        else if (u32LayerType == 4)
        {
            v2 = 0xd;
        }
        else
            v2 = 0xff;
    }
    else if (u8DevId == 1)
    {
        if (u32LayerType == 1)
        {
            v2 = 2;
        }
        else if (u32LayerType == 0)
        {
            v2 = 3;
        }
        else if (u32LayerType == 2)
        {
            v2 = 9;
        }
        else if (u32LayerType == 3)
        {
            v2 = 0xe;
        }
        else if (u32LayerType == 4)
        {
            v2 = 0xf;
        }
        else
            v2 = 0xff;
    }
    else
        v2 = 0xff;
    DBG_INFO(173, "u32LayerId: %u\n", v2);
    return v2;
}

static MI_DISP_IMPL_LayerRes_t *_MI_DISP_IMPL_FindMuxLayerTypeRes(MI_U32 u32LayerId, MI_S32 *ps32Index)
{
    MI_S32 i;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    for (i = 0; i < pstCapabilityCfg->u32LayerCnt; i++)
    {
        pstLayerRes = g_stDispModRes.apstLayerRes[i];
        if (pstLayerRes == NULL || pstLayerRes->u32LayerId == u32LayerId)
        {
            continue;
        }
        if ((pstLayerRes->u32LayerId == 8 && u32LayerId == 1) || (pstLayerRes->u32LayerId == 1 && u32LayerId == 8)
            || (pstLayerRes->u32LayerId == 9 && u32LayerId == 3) || (pstLayerRes->u32LayerId == 3 && u32LayerId == 9)
            || (pstLayerRes->u32LayerId == 21 && u32LayerId == 1) || (pstLayerRes->u32LayerId == 1 && u32LayerId == 21)
            || (pstLayerRes->u32LayerId == 22 && u32LayerId == 3) || (pstLayerRes->u32LayerId == 3 && u32LayerId == 22))
        {
            *ps32Index = i;
            return pstLayerRes;
        }
    }
    return NULL;
}

static MI_U32 _MI_DISP_IMPL_GetVideoLayerDefaultPriority(MI_U32 u32LayerId)
{
    MI_DISP_IMPL_LayerCapability_t *pMVar1;

    pMVar1 = MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg,u32LayerId);
    return pMVar1->u32DefaultPriority;
}

static MI_S32 _MI_DISP_IMPL_CapabilityCfgInit(void)
{
    MI_U32 i, j, k, l;
    MI_U32 u32TotalInputPortCnt = 0;
    MI_S32 s32Size;
    MI_S32 s32Offset;
    MI_U8 *pBase;
    MI_U32 au32LayerTpyeCnt[E_MI_DISP_VIDEOLAYER_TYPE];
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_DevCapability_t *pstDevCapability;
    MI_DISP_IMPL_WbcCapabiliyt_t *pstWbcCapabiliyt;
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapability;
    MI_DISP_IMPL_InterfaceCapability_t *pstInterfaceCapability;
    MI_U32 u32HalInterface;
    MI_DISP_IMPL_MhalDeviceCapabilityConfig_t stDevCapCfg;
    MI_DISP_IMPL_MhalVideoLayerCapabilityConfig_t astVidLayerCapCfg[E_MI_DISP_VIDEOLAYER_TYPE];
    MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t stInterfaceCapCfg;
    MI_DISP_IMPL_MhalDmaCapabiliytConfig_t stDmaCapCfg;

    DRV_DISP_IF_DeviceGetHwCount(&pstCapabilityCfg->u32DeviceCnt);
    DBG_INFO(228, "u32DeviceCnt: %u\n", pstCapabilityCfg->u32DeviceCnt);
    CamOsMemset(au32LayerTpyeCnt, 0, sizeof(au32LayerTpyeCnt));
    for (i = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
    {
        CamOsMemset(astVidLayerCapCfg, 0, sizeof(astVidLayerCapCfg));
        for (j = 0; j < E_MI_DISP_VIDEOLAYER_TYPE; j++)
        {
            astVidLayerCapCfg[j].u8DevId = i;
            DRV_DISP_IF_VideoLayerGetCapabilityConfig(j, &astVidLayerCapCfg[j]);
            if (au32LayerTpyeCnt[j] < astVidLayerCapCfg[j].u32LayerTypeHwCnt)
            {
                au32LayerTpyeCnt[j] = astVidLayerCapCfg[j].u32LayerTypeHwCnt;
                DBG_INFO(243, "layer type: %d,  cnt: %d\n", j, au32LayerTpyeCnt[j]);
            }
            if (astVidLayerCapCfg[j].u32LayerTypeHwCnt)
            {
                pstCapabilityCfg->u32LayerCnt++;
            }
            if (astVidLayerCapCfg[j].u32InputPortHwCnt && (j == E_MI_DISP_VIDEOLAYER_SINGLEWIN || j == E_MI_DISP_VIDEOLAYER_MULTIWIN))
            {
                u32TotalInputPortCnt += astVidLayerCapCfg[j].u32InputPortHwCnt;
            }
            DBG_INFO(254, "layer type: %d\n", j);
            DBG_INFO(255, "u8DevId: %u\n", astVidLayerCapCfg[j].u8DevId);
            DBG_INFO(256, "bRotateSupport: %u\n", astVidLayerCapCfg[j].bRotateSupport);
            DBG_INFO(257, "u32InputPortHwCnt: %u\n", astVidLayerCapCfg[j].u32InputPortHwCnt);
            DBG_INFO(258, "bCompressFmtSupport: %u\n", astVidLayerCapCfg[j].bCompressFmtSupport);
            DBG_INFO(259, "u32InputPortPitchAlignment: %u\n", astVidLayerCapCfg[j].u32InputPortPitchAlignment);
            DBG_INFO(260, "u32RotateHeightAlighment: %u\n", astVidLayerCapCfg[j].u32RotateHeightAlighment);
            DBG_INFO(261, "u32LayerTypeHwCnt: %u\n", astVidLayerCapCfg[j].u32LayerTypeHwCnt);
            DBG_INFO(262, "----------\n");
        }
    }
    DBG_INFO(265, "u32LayerCnt: %u\n", pstCapabilityCfg->u32LayerCnt);
    DBG_INFO(266, "u32TotalInputPortCnt: %u\n", u32TotalInputPortCnt);
    DRV_DISP_IF_DmaGetHwCount(&pstCapabilityCfg->u32WbcDeviceCnt);
    DBG_INFO(270, "u32WbcDeviceCnt: %u\n", pstCapabilityCfg->u32WbcDeviceCnt);
    s32Size = sizeof(MI_DISP_IMPL_DevCapability_t) * pstCapabilityCfg->u32DeviceCnt
              + sizeof(MI_DISP_IMPL_LayerCapability_t) * pstCapabilityCfg->u32LayerCnt
              + sizeof(MI_DISP_IMPL_WbcCapabiliyt_t) * pstCapabilityCfg->u32WbcDeviceCnt
              + sizeof(MI_DISP_IMPL_PortCapability_t) * u32TotalInputPortCnt;
    pBase = CamOsMemAlloc(s32Size);
    MI_DISP_BUG_ON(279, pBase == NULL);
    CamOsMemset(pBase, 0, s32Size);
    pstCapabilityCfg->astDevCapability = (MI_DISP_IMPL_DevCapability_t *)pBase;
    pstCapabilityCfg->astLayerCapability = (MI_DISP_IMPL_LayerCapability_t *)(pBase + sizeof(MI_DISP_IMPL_DevCapability_t) * pstCapabilityCfg->u32DeviceCnt);
    s32Offset = sizeof(MI_DISP_IMPL_DevCapability_t) * pstCapabilityCfg->u32DeviceCnt
                + sizeof(MI_DISP_IMPL_LayerCapability_t) * pstCapabilityCfg->u32LayerCnt;
    for (i = 0, k = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
    {
        CamOsMemset(&stDevCapCfg, 0, sizeof(MI_DISP_IMPL_MhalDeviceCapabilityConfig_t));
        CamOsMemset(astVidLayerCapCfg, 0, sizeof(astVidLayerCapCfg));
        DRV_DISP_IF_DeviceGetCapabilityConfig(i, &stDevCapCfg);
        pstDevCapability = &pstCapabilityCfg->astDevCapability[i];
        for (j = 0; j < E_MI_DISP_VIDEOLAYER_TYPE; j++)
        {
            astVidLayerCapCfg[j].u8DevId = i;
            DRV_DISP_IF_VideoLayerGetCapabilityConfig(j, &astVidLayerCapCfg[j]);
            pstDevCapability->au32BindLayerTypeCnt[j] = astVidLayerCapCfg[j].u32LayerTypeHwCnt;
            DBG_INFO(296, "DevId: %d, LayerType: %d, BindLayerTypeCnt: %d\n", i, j, pstDevCapability->au32BindLayerTypeCnt[j]);
            if (j == E_MI_DISP_VIDEOLAYER_SINGLEWIN || j == E_MI_DISP_VIDEOLAYER_MULTIWIN)
            {
                pstDevCapability->u32MaxSupportPortCnt += astVidLayerCapCfg[j].u32InputPortHwCnt * astVidLayerCapCfg[j].u32LayerTypeHwCnt;
            }
            if (astVidLayerCapCfg[j].u32LayerTypeHwCnt)
            {
                pstLayerCapability = &pstCapabilityCfg->astLayerCapability[k++];
                pstLayerCapability->u32LayerId = _MI_DISP_IMPL_GetVideoLayerId(i, j);
                pstLayerCapability->u32DefaultPriority = pstLayerCapability->u32LayerId;
                pstLayerCapability->u32LayerType = j;
                if (astVidLayerCapCfg[j].u32InputPortHwCnt)
                {
                    pstLayerCapability->u32PortCnt = astVidLayerCapCfg[j].u32InputPortHwCnt;
                    pstLayerCapability->astPortCapability = (MI_DISP_IMPL_PortCapability_t *)(pBase + s32Offset);
                    s32Offset += sizeof(MI_DISP_IMPL_PortCapability_t) * pstLayerCapability->u32PortCnt;
                    for (l = 0; l < pstLayerCapability->u32PortCnt; l++)
                    {
                        pstLayerCapability->astPortCapability[l].u8PortId = l;
                    }
                }
                pstLayerCapability->bRotateSupport = astVidLayerCapCfg[j].bRotateSupport;
                pstLayerCapability->u32InputPortPitchAlignment = astVidLayerCapCfg[j].u32InputPortPitchAlignment;
                pstLayerCapability->u32RotateHeightAlighment = astVidLayerCapCfg[j].u32RotateHeightAlighment;
                pstLayerCapability->u32RotateStrideAlighment = astVidLayerCapCfg[j].u32RotateStrideAlighment;
                pstLayerCapability->bCompressFmtSupport = astVidLayerCapCfg[j].bCompressFmtSupport;
                pstLayerCapability->abCompressModeSupport[E_MI_SYS_COMPRESS_MODE_NONE] = TRUE;
                if (pstLayerCapability->bCompressFmtSupport)
                {
                    pstLayerCapability->abCompressModeSupport[E_MI_SYS_COMPRESS_MODE_TO_6BIT] = TRUE;
                }
                DBG_INFO(331, "u32LayerId: %d\n", pstLayerCapability->u32LayerId);
                DBG_INFO(332, "u32LayerType: %d\n", pstLayerCapability->u32LayerType);
                DBG_INFO(333, "u32DefaultPriority: %d\n", pstLayerCapability->u32DefaultPriority);
                DBG_INFO(334, "u32PortCnt: %d\n", pstLayerCapability->u32PortCnt);
                DBG_INFO(335, "bRotateSupport: %d\n", pstLayerCapability->bRotateSupport);
                DBG_INFO(336, "bCompressFmtSupport: %d\n", pstLayerCapability->bCompressFmtSupport);
                DBG_INFO(337, "u32InputPortPitchAlignment: %d\n", pstLayerCapability->u32InputPortPitchAlignment);
                DBG_INFO(338, "u32RotateHeightAlighment: %d\n", pstLayerCapability->u32RotateHeightAlighment);
                DBG_INFO(339, "u32RotateStrideAlighment: %d\n", pstLayerCapability->u32RotateStrideAlighment);
                for (l = 0; l < E_MI_SYS_COMPRESS_MODE_BUTT; l++)
                {
                    if (pstLayerCapability->abCompressModeSupport[l])
                    {
                        DBG_INFO(345, "CompressMode: %s support\n", MI_DISP_COMPRESS_MODE_NAME(l));
                    }
                }
                DBG_INFO(348, "-------------\n");
            }
        }
        pstDevCapability->u32PqType = stDevCapCfg.ePqType;
        pstDevCapability->bWdmaSupport = stDevCapCfg.bWdmaSupport;
        DBG_INFO(353, "DevId: %d, u32MaxSupportPortCnt: %d, \n", i, pstDevCapability->u32MaxSupportPortCnt);
        DBG_INFO(354, "ePqType: %d, bWdmaSupport: %d\n", pstDevCapability->u32PqType, pstDevCapability->bWdmaSupport);
        DBG_INFO(355, "-------------\n");
    }
    pstCapabilityCfg->astWbcCapabiliyt = (MI_DISP_IMPL_WbcCapabiliyt_t *)(pBase + s32Offset);
    for (i = 0; i < pstCapabilityCfg->u32WbcDeviceCnt; i++)
    {
        CamOsMemset(&stDmaCapCfg, 0, sizeof(MI_DISP_IMPL_MhalDmaCapabiliytConfig_t));
        DRV_DISP_IF_DmaGetCapabilityConfig(i, &stDmaCapCfg);
        pstWbcCapabiliyt = &pstCapabilityCfg->astWbcCapabiliyt[i];
        pstWbcCapabiliyt->bCompressSupport = stDmaCapCfg.bCompressSupport;
        DBG_INFO(366, "u32WbcId: %d\n", i);
        DBG_INFO(367, "bCompressSupport: %d\n", pstWbcCapabiliyt->bCompressSupport);
        for (j = 0; j < E_MI_SYS_COMPRESS_MODE_BUTT; j++)
        {
            pstWbcCapabiliyt->abCompressModeSupport[j] = stDmaCapCfg.bSupportCompress[j];
            if (pstWbcCapabiliyt->abCompressModeSupport[j])
            {
                DBG_INFO(373, "CompressMode: %s support\n", MI_DISP_COMPRESS_MODE_NAME(j));
            }
        }
    }
    for (i = 0; i < E_MI_DISP_INTF_MAX; i++)
    {
        if (!MI_DISP_PLATFORM_SupportInterface(i))
        {
            continue;
        }
        u32HalInterface = _MI_DISP_IMPL_MiToMhalIntf(i);
        CamOsMemset(&stInterfaceCapCfg, 0, sizeof(MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t));
        DRV_DISP_IF_DeviceGetInterfaceCapabilityConfig(u32HalInterface, &stInterfaceCapCfg);
        pstInterfaceCapability = &pstCapabilityCfg->astInterfaceCapability[i];
        pstInterfaceCapability->u32HwCount = stInterfaceCapCfg.u32HwCount;
        DBG_INFO(389, "Interface: %s u32HwCount: %d\n", MI_DISP_INTERFACE_NAME(i), pstInterfaceCapability->u32HwCount);
        MI_DISP_PLATFORM_SetSupportTiming(i, pstInterfaceCapability);
    }
    return MI_SUCCESS;
}

static MI_U32 _MI_DISP_IMPL_GetVsyncInterval(MI_DISP_OutputTiming_e eOutputTiming)
{
    MI_U32 u32HZ;
    MI_U32 u32VsyncInterval;

    switch (eOutputTiming)
    {
        case E_MI_DISP_OUTPUT_1080P24:
        case E_MI_DISP_OUTPUT_720P24:
        case E_MI_DISP_OUTPUT_1920x1080_2398:
        case E_MI_DISP_OUTPUt_3840x2160_24:
            u32HZ = 24;
            break;
        case E_MI_DISP_OUTPUT_PAL:
        case E_MI_DISP_OUTPUT_960H_PAL:
        case E_MI_DISP_OUTPUT_1080P25:
        case E_MI_DISP_OUTPUT_3840x2160_25:
        case E_MI_DISP_OUTPUT_720P25:
            u32HZ = 25;
            break;
        case E_MI_DISP_OUTPUT_NTSC:
        case E_MI_DISP_OUTPUT_960H_NTSC:
        case E_MI_DISP_OUTPUT_1080P30:
        case E_MI_DISP_OUTPUT_1920x2160_30:
        case E_MI_DISP_OUTPUT_2560x1440_30:
        case E_MI_DISP_OUTPUT_3840x2160_30:
        case E_MI_DISP_OUTPUT_1920x1080_2997:
        case E_MI_DISP_OUTPUT_1280x720_2997:
        case E_MI_DISP_OUTPUT_3840x2160_2997:
        case E_MI_DISP_OUTPUT_720P30:
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_576i50:
        case E_MI_DISP_OUTPUT_576P50:
        case E_MI_DISP_OUTPUT_720P50:
        case E_MI_DISP_OUTPUT_1080I50:
        case E_MI_DISP_OUTPUT_1080P50:
        case E_MI_DISP_OUTPUT_2560x1440_50:
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_480i60:
        case E_MI_DISP_OUTPUT_480P60:
        case E_MI_DISP_OUTPUT_720P60:
        case E_MI_DISP_OUTPUT_1080I60:
        case E_MI_DISP_OUTPUT_1080P60:
        case E_MI_DISP_OUTPUT_640x480_60:
        case E_MI_DISP_OUTPUT_800x600_60:
        case E_MI_DISP_OUTPUT_1024x768_60:
        case E_MI_DISP_OUTPUT_1280x1024_60:
        case E_MI_DISP_OUTPUT_1366x768_60:
        case E_MI_DISP_OUTPUT_1440x900_60:
        case E_MI_DISP_OUTPUT_1280x800_60:
        case E_MI_DISP_OUTPUT_1680x1050_60:
        case E_MI_DISP_OUTPUT_1600x1200_60:
        case E_MI_DISP_OUTPUT_1920x1200_60:
        case E_MI_DISP_OUTPUT_2560x1440_60:
        case E_MI_DISP_OUTPUT_2560x1600_60:
        case E_MI_DISP_OUTPUT_3840x2160_60:
        case E_MI_DISP_OUTPUT_1920x1080_5994:
        case E_MI_DISP_OUTPUT_1280x720_5994:
        case E_MI_DISP_OUTPUT_848x480_60:
        case E_MI_DISP_OUTPUT_1280x768_60:
        case E_MI_DISP_OUTPUT_1280x960_60:
        case E_MI_DISP_OUTPUT_1360x768_60:
        case E_MI_DISP_OUTPUT_1400x1050_60:
        case E_MI_DISP_OUTPUT_1600x900_60:
        case E_MI_DISP_OUTPUT_1920x1440_60:
            u32HZ = 60;
            break;
        default:
            u32HZ = 60;
            break;
    }
    u32VsyncInterval = 1000000 / u32HZ;
    return u32VsyncInterval;
}

static MI_S32 _MI_DISP_IMPL_CheckPubAttr(MI_U8 u8DevId, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 MVar2;
    MI_U32 MVar3;
    MI_DISP_Interface_e v2;
    u32 uVar4;
    u32 v4;
    MI_DISP_OutputTiming_e v3;

    uVar4 = (u32)u8DevId;
    v2 = pstPubAttr->eIntfType;
    v3 = pstPubAttr->eIntfSync;
    if ((E_MI_DISP_INTF_MIPIDSI1 < v2) || (E_MI_DISP_OUTPUT_1080I30 < v3))
    {
        DBG_ERR(495, "out of range.Intf: %d, Timing: %d\n", v2, v3);
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    if (g_stDispModRes.stCapabilityCfg.astInterfaceCapability[v2].abSupportTiming[v3] == 0)
    {
        DBG_ERR(502, "Not support. Intf: %d Timing: %d\n", v2, v3);
    LAB_60002fb0:
        MVar2 = MI_ERR_DISP_NOT_SUPPORT;
    }
    else
    {
        if (uVar4 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt)
        {
            if (g_stDispModRes.apstDevRes[uVar4] == NULL)
                goto LAB_60002fee;
        }
        else
        {
            DBG_ERR(507, "Invalid Dev:%d\n", uVar4);
        LAB_60002fee:
            v4 = g_stDispModRes.stCapabilityCfg.astInterfaceCapability[v2].u32HwCount;
            uVar4 = 0;
            for (MVar3 = 0; g_stDispModRes.stCapabilityCfg.u32DeviceCnt != MVar3; MVar3 = MVar3 + 1)
            {
                if ((g_stDispModRes.apstDevRes[MVar3] != NULL) && ((1 << (v2 & 0xff) & g_stDispModRes.apstDevRes[MVar3]->u32Interface) != 0))
                    uVar4 = uVar4 + 1;
            }
            if (v4 <= uVar4)
            {
                DBG_ERR(521, "Intf: %d, Used: %d, Max: %d\n", v2, uVar4, v4);
                goto LAB_60002fb0;
            }
        }
        MVar2 = 0;
    }
    return MVar2;
}

static MI_S32 _MI_DISP_IMPL_CheckBindLayerParam(MI_U8 u8DevId, MI_U32 u32LayerId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_DevCapability_t *pstDevCapability;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_U32 u32MopgLayerId;
    MI_U32 u32MopsLayerId;
    MI_U32 u32AnotherLayerId;
    MI_U32 u32LayerType = MI_DISP_COMMON_GetVideoLayerType(u32LayerId);

    if (u32LayerType == 0xFF)
    {
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstDevCapability = &pstCapabilityCfg->astDevCapability[u8DevId];
    if (pstCapabilityCfg->u32LayerCnt == 1)
    {
        goto EXIT;
    }
    if (pstDevCapability->au32BindLayerTypeCnt[u32LayerType] == 0)
    {
        DBG_ERR(555, "dev%d can not bind layer%d\n", u8DevId, u32LayerId);
        s32Ret = MI_ERR_DISP_NOT_SUPPORT;
        goto EXIT;
    }
    if (u32LayerType == E_MI_DISP_VIDEOLAYER_SINGLEWIN || u32LayerType == E_MI_DISP_VIDEOLAYER_MULTIWIN)
    {
        u32MopgLayerId = (u32LayerId % 2) ? u32LayerId - 1 : u32LayerId;
        u32MopsLayerId = u32MopgLayerId + 1;
        u32AnotherLayerId = (u32LayerId == u32MopgLayerId) ? u32MopsLayerId : u32MopgLayerId;
        pstLayerRes = MI_DISP_COMMON_GetLayerRes(u32AnotherLayerId);
        if (pstLayerRes && pstLayerRes->pstDevRes && pstLayerRes->u32BindDispId != u8DevId)
        {
            DBG_ERR(571, "layer %d %d must bind same dev\n", u32MopgLayerId, u32MopsLayerId);
            s32Ret = MI_ERR_DISP_NOT_PERMIT;
            goto EXIT;
        }
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_CheckLayerAttrParam(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_LayerRes_t *pstLayerRes,
                                                const MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerResPos;
    MI_DISP_IMPL_LayerRes_t *pstLayerResPosN;
    MI_U16 u16TimingWidth = 0;
    MI_U16 u16TimingHeight = 0;
    MI_U16 u16LayerX;
    MI_U16 u16LayerY;
    MI_U16 u16LayerWidth;
    MI_U16 u16LayerHeight;
    MI_U32 u32LayerType = MI_DISP_COMMON_GetVideoLayerType(pstLayerRes->u32LayerId);

    if (u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        goto EXIT;
    }
    if (pstLayerRes->u32LayerId != pstDevRes->u8DevId * 2 && pstLayerRes->u32LayerId != pstDevRes->u8DevId * 2 + 1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstLayerResPos, pstLayerResPosN, &pstDevRes->stBindedLayer, stLayerNode)
        {
            if (pstLayerAttr->stVidLayerSize.u16Width != pstLayerResPos->stVideoLayerAttr.stVidLayerSize.u16Width
                || pstLayerAttr->stVidLayerSize.u16Height != pstLayerResPos->stVideoLayerAttr.stVidLayerSize.u16Height)
            {
                goto EXIT;
            }
        }
    }
    MI_DISP_COMMON_ConvertTimingToRes(pstLayerRes->pstDevRes, &u16TimingWidth, &u16TimingHeight);
    if (u16TimingWidth == 0 || u16TimingHeight == 0)
    {
        DBG_ERR(619, "convert fail\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    if (pstLayerAttr->stVidLayerSize.u16Width == 0 || pstLayerAttr->stVidLayerSize.u16Height == 0)
    {
        DBG_ERR(625, "layer size is 0\n");
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstLayerAttr->stVidLayerDispWin.u16Width == 0 || pstLayerAttr->stVidLayerDispWin.u16Height == 0)
    {
        DBG_ERR(631, "layer disp win size is 0\n");
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstLayerAttr->stVidLayerSize.u16Width > u16TimingWidth || pstLayerAttr->stVidLayerSize.u16Height > u16TimingHeight)
    {
        DBG_ERR(638, "layer size must <= timing\nlayer wh(%hu %hu), timing wh(%hu %hu)\n", pstLayerAttr->stVidLayerSize.u16Width,
                pstLayerAttr->stVidLayerSize.u16Height, u16TimingWidth, u16TimingHeight);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    u16LayerX = pstLayerAttr->stVidLayerDispWin.u16X;
    u16LayerY = pstLayerAttr->stVidLayerDispWin.u16Y;
    u16LayerWidth = pstLayerAttr->stVidLayerDispWin.u16Width;
    u16LayerHeight = pstLayerAttr->stVidLayerDispWin.u16Height;
    if (u16LayerX + u16LayerWidth > u16TimingWidth || u16LayerY + u16LayerHeight > u16TimingHeight)
    {
        DBG_ERR(653, "layer disp size must <= timing\nlayer disp xywh(%hu %hu %hu %hu), timing wh(%hu %hu)\n", u16LayerX, u16LayerY,
                u16LayerWidth, u16LayerHeight, u16TimingWidth, u16TimingHeight);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_CheckRotateParam(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_RotateConfig_t *pstRotateConfig)
{
    MI_DISP_IMPL_LayerCapability_t *pMVar1;
    MI_S32 MVar3;
    MI_DISP_IMPL_DevRes_t *pMVar5;
    MI_DISP_RotateMode_e MVar6;
    u32 v2;
    MI_DISP_IMPL_DevRes_t *pMVar7;

    pMVar7 = pstLayerRes->pstDevRes;
    pMVar1 = MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg,pstLayerRes->u32LayerId);
    MVar6 = pstRotateConfig->eRotateMode;
    if (MVar6 == E_MI_DISP_ROTATE_NONE)
    {
    LAB_60004dc2:
        for (v2 = 0; v2 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt; v2 = v2 + 1)
        {
            if ((int)v2 < 0)
            {
                DBG_ERR(694, "Invalid Dev:%d\n", v2);
            }
            else
            {
                pMVar5 = g_stDispModRes.apstDevRes[v2];
                if (((pMVar5 != NULL) && (pMVar7 != pMVar5)) && (pMVar5->stSramInfo.bNeedSram != 0))
                {
                    DBG_ERR(697, "only one dev support rotate\n");
                    goto LAB_p2;
                }
            }
        }
        MVar3 = 0;
    }
    else
    {
        if (pMVar1->bRotateSupport == 0)
        {
            DBG_ERR(678, "Not support rot\n");
        LAB_p2: ;
        }
        else
        {
            if ((MVar6 < E_MI_DISP_ROTATE_180) || (MVar6 == E_MI_DISP_ROTATE_270))
                goto LAB_60004dc2;
            DBG_ERR(687, "Not support.rot mode: %d\n", pstRotateConfig->eRotateMode);
        }
        MVar3 = MI_ERR_DISP_NOT_SUPPORT;
    }
    return MVar3;
}

static MI_BOOL _MI_DISP_IMPL_IsOverlap(const MI_DISP_InputPortAttr_t *pstInputPortAttr1, const MI_DISP_InputPortAttr_t *pstInputPortAttr2)
{
    MI_BOOL bRet = FALSE;
    MI_S32 s32X1 = MI_DISP_MIN(pstInputPortAttr1->stDispWin.u16X, pstInputPortAttr2->stDispWin.u16X);
    MI_S32 s32X2 = MI_DISP_MAX(pstInputPortAttr1->stDispWin.u16X + pstInputPortAttr1->stDispWin.u16Width,
                               pstInputPortAttr2->stDispWin.u16X + pstInputPortAttr2->stDispWin.u16Width);
    MI_S32 s32Y1 = MI_DISP_MIN(pstInputPortAttr1->stDispWin.u16Y, pstInputPortAttr2->stDispWin.u16Y);
    MI_S32 s32Y2 = MI_DISP_MAX(pstInputPortAttr1->stDispWin.u16Y + pstInputPortAttr1->stDispWin.u16Height,
                               pstInputPortAttr2->stDispWin.u16Y + pstInputPortAttr2->stDispWin.u16Height);

    if (s32X2 - s32X1 < pstInputPortAttr1->stDispWin.u16Width + pstInputPortAttr2->stDispWin.u16Width
        && s32Y2 - s32Y1 < pstInputPortAttr1->stDispWin.u16Height + pstInputPortAttr2->stDispWin.u16Height)
    {
        DBG_ERR(722, "rect1 xywh(%hu,%hu,%hu,%hu)\n", pstInputPortAttr1->stDispWin.u16X, pstInputPortAttr1->stDispWin.u16Y,
                pstInputPortAttr1->stDispWin.u16Width, pstInputPortAttr1->stDispWin.u16Height);
        DBG_ERR(724, "rect2 xywh(%hu,%hu,%hu,%hu)\n", pstInputPortAttr2->stDispWin.u16X, pstInputPortAttr2->stDispWin.u16Y,
                pstInputPortAttr2->stDispWin.u16Width, pstInputPortAttr2->stDispWin.u16Height);
        bRet = TRUE;
    }
    return bRet;
}

static MI_S32 _MI_DISP_IMPL_CheckInputPortParam(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes, const MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t *pCVar3;
    MI_BOOL MVar4;
    MI_U32 MVar5;
    MI_S32 MVar6;
    MI_DISP_IMPL_LayerCapability_t *pMVar7;
    u32 uVar9;
    MI_DISP_IMPL_LayerCapability_t *pMVar10;
    struct CamOsListHead_t *pCVar11;
    MI_SYS_CompressMode_e MVar12;
    struct MI_DISP_IMPL_DevRes_s *pMVar14;
    u32 uVar15;
    struct CamOsListHead_t *pCVar16;
    MI_U16 u16TimingWidth;
    MI_U16 u16TimingHeight;

    u16TimingWidth = 0;
    u16TimingHeight = 0;
    MVar5 = MI_DISP_COMMON_GetVideoLayerType(pstLayerRes->u32LayerId);
    if (MVar5 == 2)
    {
    LAB_60005446:
        MVar6 = 0;
        goto LAB_60005448;
    }
    pMVar7 = MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg,pstLayerRes->u32LayerId);
    MVar12 = pstInputPortAttr->eDecompressMode;
    if (MVar12 < E_MI_SYS_COMPRESS_MODE_BUTT)
    {
        if ((MVar12 == E_MI_SYS_COMPRESS_MODE_NONE) || ((pMVar7->bCompressFmtSupport != 0 && (pMVar7->abCompressModeSupport[MVar12] != 0))))
        {
            MI_DISP_COMMON_ConvertTimingToRes(pstLayerRes->pstDevRes,&u16TimingWidth,&u16TimingHeight);
            if ((u16TimingWidth == 0) || (u16TimingHeight == 0))
            {
                DBG_ERR(775, "convert fail\n");
                MVar6 = MI_ERR_DISP_FAILED;
                goto LAB_60005448;
            }
            if ((pstInputPortAttr->u16SrcWidth == 0) || (pstInputPortAttr->u16SrcHeight == 0))
            {
                DBG_ERR(782, "src size is 0\n");
            LAB_p1: ;
            }
            else
            {
                uVar15 = (u32)pstInputPortAttr->stDispWin.u16Width;
                if ((uVar15 == 0) || (uVar9 = (u32)pstInputPortAttr->stDispWin.u16Height, uVar9 == 0))
                {
                    DBG_ERR(789, "show pos is 0\n");
                    goto LAB_p1;
                }
                if ((pstInputPortAttr->stDispWin.u16X + uVar15 <= (u32)u16TimingWidth) && (pstInputPortAttr->stDispWin.u16Y + uVar9 <= (u32)u16TimingHeight))
                {
                    pMVar14 = pstLayerRes->pstDevRes;
                    pCVar16 = pMVar14->stBindedLayer.pNext;
                    pCVar11 = pCVar16->pNext;
                    while (pCVar2 = pCVar11, pCVar16 != &pMVar14->stBindedLayer)
                    {
                        pMVar10 = MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg,pstLayerRes->u32LayerId);
                        if (((1 < pMVar7->u32PortCnt) && (1 < pMVar10->u32PortCnt)) && (pCVar16[-4].pPrev == (struct CamOsListHead_t *)pstLayerRes->u32LayerId))
                        {
                            pCVar11 = pCVar16[1].pNext;
                            pCVar3 = pCVar11->pNext;
                            while (pCVar1 = pCVar3, pCVar11 != pCVar16 + 1)
                            {
                                if (((int)pCVar11[2].pNext << 3 < 0) && ((MI_DISP_IMPL_InputChnRes_t *)&pCVar11[-1].pPrev != pstChnRes))
                                {
                                    MVar4 = _MI_DISP_IMPL_IsOverlap((MI_DISP_InputPortAttr_t *)&pCVar11[9].pPrev,pstInputPortAttr);
                                    if (MVar4 != 0)
                                    {
                                        DBG_ERR(820, "show area is overlap\n");
                                        MVar6 = MI_ERR_DISP_INPUTPORT_SHOW_AREA_OVERLAP;
                                        goto LAB_60005448;
                                    }
                                }
                                pCVar3 = pCVar1->pNext;
                                pCVar11 = pCVar1;
                            }
                        }
                        pCVar11 = pCVar2->pNext;
                        pCVar16 = pCVar2;
                    }
                    goto LAB_60005446;
                }
                DBG_ERR(797, "show pos out of timing range\nshow xywh(%hu %hu %hu %hu) timing wh(%hu %hu)\n", (u32)pstInputPortAttr->stDispWin.u16X, (u32)pstInputPortAttr->stDispWin.u16Y, (u32)pstInputPortAttr->stDispWin.u16Width, (u32)pstInputPortAttr->stDispWin.u16Height, (u32)u16TimingWidth, (u32)u16TimingHeight);
            }
            MVar6 = MI_ERR_DISP_ILLEGAL_PARAM;
            goto LAB_60005448;
        }
        MVar12 = pstInputPortAttr->eDecompressMode;
        DBG_ERR(766, "Not Support.DecompressMode: %d\n", pstInputPortAttr->eDecompressMode);
    }
    else
    {
        MVar12 = pstInputPortAttr->eDecompressMode;
        DBG_ERR(757, "out of range. ComMode: %d\n", pstInputPortAttr->eDecompressMode);
    }
    MVar6 = MI_ERR_DISP_NOT_SUPPORT;
LAB_60005448:
    return MVar6;
}

static MI_S32 _MI_DISP_IMPL_CheckCropParam(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_VidWinRect_t *pstCropWin,
                                           MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32LayerType = MI_DISP_COMMON_GetVideoLayerType(pstLayerRes->u32LayerId);

    if (u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        goto EXIT;
    }
    if (pstCropWin->u16X % 2 || pstCropWin->u16Y % 2 || pstCropWin->u16Width % 2 || pstCropWin->u16Height % 2)
    {
        DBG_ERR(847, "crop size must 2 align\nxywh(%hu,%hu,%hu,%hu)\n", pstCropWin->u16X, pstCropWin->u16Y, pstCropWin->u16Width,
                pstCropWin->u16Height);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstCropWin->u16X + pstCropWin->u16Width > pstInputPortAttr->u16SrcWidth
        || pstCropWin->u16Y + pstCropWin->u16Height > pstInputPortAttr->u16SrcHeight || pstCropWin->u16Width == 0
        || pstCropWin->u16Height == 0)
    {
        DBG_ERR(859, "crop size out of range\nxywh(%hu %hu %hu %hu) src size wh(%hu %hu)\n", pstCropWin->u16X, pstCropWin->u16Y,
                pstCropWin->u16Width, pstCropWin->u16Height, pstInputPortAttr->u16SrcWidth, pstInputPortAttr->u16SrcHeight);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
EXIT:
    return s32Ret;
}

static void _MI_DISP_IMPL_GetPanelAttr(MI_DISP_OutputTiming_e eOutputTiming, MI_DISP_IMPL_MhalPanelConfig_t *pstPanelConfig)
{
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *p1;

    if (((eOutputTiming < E_MI_DISP_OUTPUT_MAX) && (((g_stDispModRes.stCapabilityCfg.astInterfaceCapability[5].abSupportTiming[eOutputTiming] != 0 || (g_stDispModRes.stCapabilityCfg.astInterfaceCapability[2].abSupportTiming [eOutputTiming] != 0)) || (g_stDispModRes.stCapabilityCfg.astInterfaceCapability[0].abSupportTiming[eOutputTiming] != 0)))) && (p1 = MI_DISP_COMMON_GetPanelInfo(&g_stParamInfo,E_MI_DISP_INTF_HDMI,eOutputTiming), p1 != NULL))
    {
        CamOsMemcpy(pstPanelConfig,p1,0x1a8);
        pstPanelConfig->bValid = 1;
    }
}

static MI_S32 _MI_DISP_IMPL_SetPanelConfig(void)
{
    MI_DISP_IMPL_MhalPanelConfig_t *pastPanelConfig;
    MI_DISP_IMPL_MhalPanelConfig_t *pstPanelConfig;
    MI_DISP_OutputTiming_e eOutputTiming;

    pastPanelConfig = CamOsMemAlloc(sizeof(MI_DISP_IMPL_MhalPanelConfig_t) * E_MI_DISP_OUTPUT_MAX);
    MI_DISP_BUG_ON(904, pastPanelConfig == NULL);
    CamOsMemset(pastPanelConfig, 0, sizeof(MI_DISP_IMPL_MhalPanelConfig_t) * E_MI_DISP_OUTPUT_MAX);
    for (eOutputTiming = E_MI_DISP_OUTPUT_PAL; eOutputTiming < E_MI_DISP_OUTPUT_MAX; eOutputTiming++)
    {
        pstPanelConfig = &pastPanelConfig[eOutputTiming];
        _MI_DISP_IMPL_GetPanelAttr(eOutputTiming, pstPanelConfig);
    }
    DRV_DISP_IF_InitPanelConfig(pastPanelConfig, E_MI_DISP_OUTPUT_MAX);
    CamOsMemRelease(pastPanelConfig);
    return MI_SUCCESS;
}

static void _MI_DISP_IMPL_PqDataInit(void)
{
    MI_DISP_IMPL_MhalPqConfig_t stMhalPqCfg;

    CamOsMemset(&stMhalPqCfg,0,0xc);
    if (g_stParamInfo.stPqInfo.bEnable != 0)
    {
        stMhalPqCfg.u32PqFlags = 1;
        stMhalPqCfg.u32DataSize = g_stParamInfo.stPqInfo.u32Size;
        stMhalPqCfg.pData = g_stParamInfo.stPqInfo.pu8Data;
        if ((g_stParamInfo.stPqInfo.u32Size != 0) && (g_stParamInfo.stPqInfo.pu8Data != NULL))
        {
            DBG_INFO(932, "%px, %d\n", stMhalPqCfg.pData, stMhalPqCfg.u32DataSize);
            DRV_DISP_IF_DeviceSetPqConfig(NULL,&stMhalPqCfg);
        }
    }
}

static void _MI_DISP_IMPL_PqDataDeInit(void)
{
    u32 uVar2;
    u32 v2;
    MI_DISP_IMPL_DevRes_t *pMVar3;
    MI_U32 u32SetSrcId;
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;
    MI_DISP_IMPL_MhalPqConfig_t stMhalPqCfg;

    uVar2 = 0;
    u32SetSrcId = 0;
    if (g_stParamInfo.stPqInfo.bEnable != 0)
    {
        for (; v2 = uVar2 & 0xff, v2 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt; uVar2 = uVar2 + 1)
        {
            pMVar3 = g_stDispModRes.apstDevRes[v2];
            if ((pMVar3 != NULL) && (pMVar3->pDispDevObj != NULL))
            {
                u32SetSrcId = v2;
                CamOsMemset(&stMhalPqCfg,0,0xc);
                stMhalPqCfg.u32PqFlags = 6;
                stMhalPqCfg.u32DataSize = 4;
                stMhalPqCfg.pData = &u32SetSrcId;
                DRV_DISP_IF_DeviceSetPqConfig(pMVar3->pDispDevObj,&stMhalPqCfg);
                DBG_INFO(961, "PQ bypass. DevId: %d\n", v2);
                CamOsMemset(&stRegFlipCfg,0,8);
                stRegFlipCfg.bEnable = 1;
                stRegFlipCfg.pCmdqInf = NULL;
                DRV_DISP_IF_SetRegFlipConfig(pMVar3->pDispDevObj,&stRegFlipCfg);
            }
        }
        CamOsMemset(&stMhalPqCfg,0,0xc);
        stMhalPqCfg.u32PqFlags = 5;
        stMhalPqCfg.u32DataSize = g_stParamInfo.stPqInfo.u32Size;
        stMhalPqCfg.pData = g_stParamInfo.stPqInfo.pu8Data;
        DRV_DISP_IF_DeviceSetPqConfig(NULL,&stMhalPqCfg);
        DBG_INFO(974, "PQ free bin.\n");
    }
}

static MI_S32 _MI_DISP_IMPL_SetMiscCfgInfo(MI_U8 u8DevId)
{
    MI_DISP_COMMON_MiscInfo_t *pMVar1;
    u32 u32DevId;
    MI_S32 MVar3;
    MI_DISP_IMPL_MhalDeviceConfig_t stDevCfg;

    pMVar1 = g_stParamInfo.apstMiscCfgInfo;
    u32DevId = (u32)u8DevId;
    if ((g_stParamInfo.s32MiscInfoCnt < 1) || (g_stParamInfo.s32MiscInfoCnt <= (int)u32DevId))
    {
        MVar3 = 0x1f;
    }
    else
    {
        CamOsMemset(&stDevCfg,0,0x1c);
        if (pMVar1[u32DevId].bColorMetrixIdValid != 0)
        {
            stDevCfg.eType = stDevCfg.eType | E_MI_DISP_DEV_CFG_COLORID;
            stDevCfg.u8ColorId = (MI_U8)pMVar1[u32DevId].u32ColorMetrixId;
        }
        if (pMVar1[u32DevId].bGopDstIdValid == 0)
        {
            if (stDevCfg.eType == E_MI_DISP_DEV_CFG_NONE)
                return 0;
        }
        else
        {
            stDevCfg.eType = stDevCfg.eType | E_MI_DISP_DEV_CFG_GOPBLENDID;
            stDevCfg.u8GopBlendId = (MI_U8)pMVar1[u32DevId].u32GopDstId;
        }
        DBG_INFO(1003, "stDevCfg.eType: %d\n", stDevCfg.eType);
        DBG_INFO(1004, "stDevCfg.u8ColorId: %d\n", (u32)stDevCfg.u8ColorId);
        DBG_INFO(1005, "stDevCfg.u8GopBlendId: %d\n", (u32)stDevCfg.u8GopBlendId);
        DRV_DISP_IF_SetDeviceConfig(u32DevId,&stDevCfg);
        MVar3 = 0;
    }
    return MVar3;
}

static MI_S32 _MI_DISP_IMPL_DestroyVideoLayerRes(MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    if (pstLayerRes != NULL)
    {
        if (pstLayerRes->s32EnableCnt != 0)
            DRV_DISP_IF_VideoLayerEnable(pstLayerRes->pVideoLayerObj,0);
        if (pstLayerRes->pVideoLayerObj != NULL)
        {
            DRV_DISP_IF_VideoLayerDestoryInstance(pstLayerRes->pVideoLayerObj);
            pstLayerRes->pVideoLayerObj = NULL;
        }
        CamOsTsemDeinit(&pstLayerRes->stLayerResSem);
        CamOsMemRelease(pstLayerRes);
    }
    return 0;
}

static void _MI_DISP_IMPL_CloseRegion(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    pstDevRes->bCloseRgn = 1;
    g_mi_sys_internal_apis.mi_sys_NotifySyncDevConfig(pstDevRes->hDevSysHandle,0,1,2000);
    if (pstDevRes->bCloseRgn != 0)
    {
        MI_SYS_Proc_BugOn(0x413);
        return;
    }
}

static MI_S32 _MI_DISP_IMPL_CleanBatchFuncList(MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pEntry;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t *pList;

    pList = pstLayerRes->astFuncInfoHead;
    do
    {
        pCVar2 = pList->pNext->pNext;
        pEntry = pList->pNext;
        while (pCVar1 = pCVar2, pEntry != pList)
        {
            CAM_OS_LIST_DEL(pEntry);
            CamOsMemRelease(pEntry + -2);
            pCVar2 = pCVar1->pNext;
            pEntry = pCVar1;
        }
        CAM_OS_INIT_LIST_HEAD(pList);
        pList = pEntry + 1;
    } while (pEntry + 1 != (struct CamOsListHead_t *)&pstLayerRes->pBatchBitMap);
    return 0;
}

static MI_S32 _MI_DISP_IMPL_EnableInputPortBatch(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfo;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfoNext;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_SYS_FrameBufExtraConfig_t stInputAlignment;
    MI_DISP_IMPL_FuncType_e eFuncType = E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_ENABLE;

    if (CAM_OS_LIST_EMPTY(&pstLayerRes->astFuncInfoHead[eFuncType]))
    {
        return s32Ret;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pstFuncInfo->pstChnRes;
        MI_DISP_COMMON_GetInputPortBufConfig(pstChnRes, &stInputAlignment);
        g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0, &stInputAlignment);
        g_mi_sys_internal_apis.mi_sys_EnableChannel(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId);
        g_mi_sys_internal_apis.mi_sys_EnableInputPort(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pstFuncInfo->pstChnRes;
        CamOsTsemDown(&pstChnRes->stChnResSem);
        pstChnRes->eChnStatus &= ~E_MI_DISP_IMPL_CHNSTATUS_STOP;
        pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_ENABLE;
        pstChnRes->bFirstShowFrame = TRUE;
        CamOsTsemUp(&pstChnRes->stChnResSem);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_HideInputPortBatch(MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfo;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfoNext;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_FuncType_e eFuncType = E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_HIDE;

    if (CAM_OS_LIST_EMPTY(&pstLayerRes->astFuncInfoHead[eFuncType]))
    {
        return s32Ret;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pstFuncInfo->pstChnRes;
        DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj, FALSE);
        pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_HIDE;
        MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    }
    g_mi_sys_internal_apis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_ShowInputPortBatch(MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfo;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfoNext;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_FuncType_e eFuncType = E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_SHOW;

    if (CAM_OS_LIST_EMPTY(&pstLayerRes->astFuncInfoHead[eFuncType]))
    {
        return s32Ret;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pstFuncInfo->pstChnRes;
        DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj, TRUE);
        pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_SHOW;
        MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    }
    g_mi_sys_internal_apis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_DisableInputPort(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    struct CamOsListHead_t *pCVar1;
    int iVar2;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;
    struct CamOsListHead_t *head;
    MI_DISP_RotateMode_e MVar5;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_RotateConfig_t stMhalRotateConfig;

    head = pstLayerRes->astFuncInfoHead;
    iVar2 = CAM_OS_LIST_EMPTY(head);
    if (iVar2 == 0)
    {
        pCVar4 = pstLayerRes->astFuncInfoHead[0].pNext;
        pCVar1 = pCVar4->pNext;
        while (pCVar3 = pCVar1, head != pCVar4)
        {
            pCVar4 = pCVar4[-1].pNext;
            CamOsTsemDown((void **)(pCVar4 + 0xe));
            pCVar4[2].pPrev = (struct CamOsListHead_t *)((u32)pCVar4[2].pPrev | 1);
            CamOsTsemUp((void **)(pCVar4 + 0xe));
            DRV_DISP_IF_InputPortEnable(pCVar4->pNext,0);
            MVar5 = (MI_DISP_RotateMode_e)*(u8 *)((int)&pCVar4[2].pNext + 2);
            if ((MVar5 == E_MI_DISP_ROTATE_NONE) && (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE))
            {
                CamOsMemset(&stMhalRotateConfig,0,4);
                stMhalRotateConfig.eRotateMode = MVar5;
                DRV_DISP_IF_InputPortRotate(pCVar4->pNext,&stMhalRotateConfig);
            }
            pCVar1 = pCVar3->pNext;
            pCVar4 = pCVar3;
        }
        g_mi_sys_internal_apis.mi_sys_NotifySyncDevConfig(pstDevRes->hDevSysHandle,0,1,2000);
        pCVar4 = pstLayerRes->astFuncInfoHead[0].pNext;
        pCVar1 = pCVar4->pNext;
        while (pCVar3 = pCVar1, head != pCVar4)
        {
            pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pCVar4[-1].pNext;
            if ((pstChnRes->u8PortId == 0) && (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE))
                MI_DISP_COMMON_SetChnRotateMode(pstChnRes,E_MI_DISP_ROTATE_NONE);
            g_mi_sys_internal_apis.mi_sys_DisableInputPort (pstDevRes->hDevSysHandle,pstChnRes->u16ChnId,0,0,0);
            g_mi_sys_internal_apis.mi_sys_DisableChannel(pstDevRes->hDevSysHandle,pstChnRes->u16ChnId);
            pCVar1 = pCVar3->pNext;
            pCVar4 = pCVar3;
        }
        pCVar4 = pstLayerRes->astFuncInfoHead[0].pNext;
        pCVar1 = pCVar4->pNext;
        while (pCVar3 = pCVar1, head != pCVar4)
        {
            pCVar4 = pCVar4[-1].pNext;
            CamOsTsemDown((void **)(pCVar4 + 0xe));
            pCVar4[2].pPrev = (struct CamOsListHead_t *)((u32)pCVar4[2].pPrev & 0xeffffffb);
            pCVar4[7].pNext = (struct CamOsListHead_t *)0x2;
            CamOsMemset(pCVar4 + 0x24,0,0x20);
            CamOsTsemUp((void **)(pCVar4 + 0xe));
            pCVar1 = pCVar3->pNext;
            pCVar4 = pCVar3;
        }
        pCVar4 = pstLayerRes->astFuncInfoHead[0].pNext;
        pCVar1 = pCVar4->pNext;
        while (pCVar3 = pCVar1, head != pCVar4)
        {
            MI_DISP_COMMON_WaitCleanInputPortTaskDone(pstDevRes,(MI_DISP_IMPL_InputChnRes_t *)pCVar4[-1].pNext);
            pCVar1 = pCVar3->pNext;
            pCVar4 = pCVar3;
        }
    }
    return 0;
}

static MI_S32 _MI_DISP_IMPL_BatchEntry(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_DISP_IMPL_FuncType_e eFuncType)
{
    MI_U8 MVar1;
    MI_U32 MVar2;
    s32 sVar3;
    MI_U32 *p0;
    MI_S32 MVar4;
    int nr;

    MVar2 = MI_DISP_COMMON_GetLayerPortCnt(pstChnRes->pstLayerRes->u32LayerId);
    nr = eFuncType * MVar2 + (u32)pstChnRes->u8PortId;
    sVar3 = CAM_OS_TEST_BIT(nr,pstChnRes->pstLayerRes->pBatchBitMap);
    if (sVar3 == 0)
    {
        p0 = CamOsMemAlloc(0x18);
        if (p0 == NULL)
            MI_SYS_Proc_BugOn(0x4d2);
        CamOsMemset(p0,0,0x18);
        *p0 = pstChnRes->pstLayerRes->u32LayerId;
        MVar1 = pstChnRes->u8PortId;
        p0[2] = (MI_U32)pstChnRes;
        *(MI_U8 *)(p0 + 1) = MVar1;
        CAM_OS_LIST_ADD_TAIL((struct CamOsListHead_t *)(p0 + 4),pstChnRes->pstLayerRes->astFuncInfoHead + eFuncType);
        CAM_OS_SET_BIT(nr,pstChnRes->pstLayerRes->pBatchBitMap);
        MVar4 = 0;
    }
    else
    {
        MVar4 = MI_ERR_DISP_NOT_PERMIT;
        DBG_ERR(1227, "Repeat. Layer %d Port %d Type: %d\n", pstChnRes->pstLayerRes->u32LayerId, (u32)pstChnRes->u8PortId, eFuncType);
    }
    return MVar4;
}

static MS_S32 _MI_DISP_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, long long unsigned int *phyAddr)
{
    MI_S32 MVar1;
    char *pcVar2;

    if (phyAddr == NULL)
        MI_SYS_Proc_BugOn(0x4e1);
    pcVar2 = (char *)pu8Name;
    if (pu8Name == NULL)
        pcVar2 = "disp-mhal";
    MVar1 = g_mi_sys_internal_apis.mi_sys_MMA_Alloc(NULL,(MI_U8 *)pcVar2,u32Size,phyAddr);
    return MVar1;
}

static MS_S32 _MI_DISP_IMPL_MiSysFree(long long unsigned int phyAddr)
{
    MI_S32 MVar1;

    MVar1 = g_mi_sys_internal_apis.mi_sys_MMA_Free(phyAddr);
    return MVar1;
}

static void _MI_DISP_IMPL_SetRegFlipConfigRiu(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;

    CamOsMemset(&stRegFlipCfg,0,8);
    stRegFlipCfg.bEnable = 1;
    stRegFlipCfg.pCmdqInf = NULL;
    DRV_DISP_IF_SetRegFlipConfig(pstDevRes->pDispDevObj,&stRegFlipCfg);
}

static MI_BOOL _MI_DISP_IMPL_IsRefLcdInterrupt(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    return (pstDevRes->u32Interface & 0x6000) != 0;
}

static void _MI_DISP_IMPL_DevISR(u32 eIntNum, void *pstDevParam)
{
    MI_U8 MVar1;
    MI_BOOL MVar2;
    MI_SYS_DRV_HANDLE pvVar3;
    struct MI_DISP_IMPL_WbcRes_s *pMVar4;
    int iVar5;
    u32 uVar6;
    u32 uVar7;
    MI_U64 MVar8;
    MI_DISP_IMPL_MhalIRQFlag_t stDevIrqFlag;
    MI_DISP_IMPL_DevRes_t *pstDevRes = pstDevParam;

    CamOsMemset(&stDevIrqFlag,0,8);
    DRV_DISP_IRQ_GetFlag(pstDevRes->pDispDevObj,&stDevIrqFlag);
    if ((stDevIrqFlag.u32IrqFlag & stDevIrqFlag.u32IrqMask) != 0)
    {
        DRV_DISP_IRQ_Clear(pstDevRes->pDispDevObj,&stDevIrqFlag);
        MVar2 = _MI_DISP_IMPL_IsRefLcdInterrupt(pstDevRes);
        if (MVar2 == 0)
        {
            MI_DISP_COMMON_PerfStatistics(&pstDevRes->stPerfStatInfo);
            uVar6 = (u32)pstDevRes->stDevIrqInfo.u64IrqCnt;
            iVar5 = *(int *)((int)&pstDevRes->stDevIrqInfo.u64IrqCnt + 4);
            pvVar3 = pstDevRes->hDevSysHandle;
            MVar1 = pstDevRes->stDevPassRes.u8PassId;
            *(u32 *)&pstDevRes->stDevIrqInfo.u64IrqCnt = uVar6 + 1;
            *(u32 *)((int)&pstDevRes->stDevIrqInfo.u64IrqCnt + 4) = iVar5 + (u32)(0xfffffffe < uVar6);
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pvVar3,MVar1,-1,0);
            pMVar4 = pstDevRes->pstWbcRes;
            if ((pMVar4 != NULL) && (pMVar4->s32EnableCnt != 0))
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pMVar4->hDevSysHandle,0,-1,0);
            CamOsConditionWakeUpAll(&pstDevRes->stWaitIsrTcond);
            uVar7 = *(u32 *)((int)&pstDevRes->u64CurrentIntTimeStamp + 4);
            *(int *)&pstDevRes->u64LastIntTimeStamp = (int)pstDevRes->u64CurrentIntTimeStamp;
            *(u32 *)((int)&pstDevRes->u64LastIntTimeStamp + 4) = uVar7;
            MVar8 = MI_DISP_COMMON_GetTimestamp();
            pstDevRes->u64CurrentIntTimeStamp = MVar8;
        }
    }
}

static MI_S32 _MI_DISP_IMPL_InitInterfaceParam(MI_DISP_IMPL_DevRes_t *pstDevRes, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (pstPubAttr->eIntfType)
    {
        case E_MI_DISP_INTF_VGA:
        {
            MI_DISP_VgaParam_t stHalVgaParams;

            CamOsMemset(&stHalVgaParams, 0, sizeof(MI_DISP_VgaParam_t));
            DRV_DISP_IF_DeviceGetVgaParam(pstDevRes->pDispDevObj, &stHalVgaParams);
            pstDevRes->astCscParam[pstPubAttr->eIntfType] = stHalVgaParams.stCsc;
            pstDevRes->au32Gain[pstPubAttr->eIntfType] = stHalVgaParams.u32Gain;
            pstDevRes->au32Sharpness[pstPubAttr->eIntfType] = stHalVgaParams.u32Sharpness;
            break;
        }
        case E_MI_DISP_INTF_HDMI:
        {
            MI_DISP_HdmiParam_t stHalHdmiParams;

            CamOsMemset(&stHalHdmiParams, 0, sizeof(MI_DISP_HdmiParam_t));
            DRV_DISP_IF_DeviceGetHdmiParam(pstDevRes->pDispDevObj, &stHalHdmiParams);
            pstDevRes->astCscParam[pstPubAttr->eIntfType] = stHalHdmiParams.stCsc;
            pstDevRes->au32Sharpness[pstPubAttr->eIntfType] = stHalHdmiParams.u32Sharpness;
            break;
        }
        case E_MI_DISP_INTF_CVBS:
        {
            MI_DISP_CvbsParam_t stHalCvbsParams;

            CamOsMemset(&stHalCvbsParams, 0, sizeof(MI_DISP_CvbsParam_t));
            DRV_DISP_IF_DeviceGetCvbsParam(pstDevRes->pDispDevObj, &stHalCvbsParams);
            pstDevRes->astCscParam[pstPubAttr->eIntfType] = stHalCvbsParams.stCsc;
            pstDevRes->au32Sharpness[pstPubAttr->eIntfType] = stHalCvbsParams.u32Sharpness;
            DBG_INFO(1352, "eCscMatrix:%d u32Contrast:%d u32Hue:%d u32Luma:%d u32Saturation:%d u32Sharpness:%d\n",
                     stHalCvbsParams.stCsc.eCscMatrix, stHalCvbsParams.stCsc.u32Contrast, stHalCvbsParams.stCsc.u32Hue,
                     stHalCvbsParams.stCsc.u32Luma, stHalCvbsParams.stCsc.u32Saturation, stHalCvbsParams.u32Sharpness);
            break;
        }
        case E_MI_DISP_INTF_LCD:
        case E_MI_DISP_INTF_TTL:
        case E_MI_DISP_INTF_TTL_SPI_IF:
        case E_MI_DISP_INTF_MIPIDSI:
        case E_MI_DISP_INTF_MIPIDSI1:
        case E_MI_DISP_INTF_BT656:
        case E_MI_DISP_INTF_BT601:
        case E_MI_DISP_INTF_BT1120:
        case E_MI_DISP_INTF_BT1120_DDR:
        case E_MI_DISP_INTF_MCU:
        case E_MI_DISP_INTF_MCU_NOFLM:
        case E_MI_DISP_INTF_SRGB:
        case E_MI_DISP_INTF_LVDS:
        case E_MI_DISP_INTF_LVDS1:
        case E_MI_DISP_INTF_DUAL_LVDS:
        {
            MI_DISP_LcdParam_t stHalLcdParams;

            CamOsMemset(&stHalLcdParams, 0, sizeof(MI_DISP_LcdParam_t));
            DRV_DISP_IF_DeviceGetLcdParam(pstDevRes->pDispDevObj, &stHalLcdParams);
            pstDevRes->astCscParam[pstPubAttr->eIntfType] = stHalLcdParams.stCsc;
            pstDevRes->au32Sharpness[pstPubAttr->eIntfType] = stHalLcdParams.u32Sharpness;
            break;
        }
        default:
            DBG_ERR(1383, "Unknow eIntf: %d\n", pstPubAttr->eIntfType);
            s32Ret = MI_ERR_DISP_FAILED;
            break;
    }
    return s32Ret;
}

static MI_DISP_IMPL_DevRes_t *_MI_DISP_IMPL_CreateDeviceRes(MI_U8 u8DevId)
{
    MI_DISP_IMPL_ModRefOpsParam_t *pMVar1;
    void * (*p_Var2)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    MI_BOOL MVar3;
    u32 v2;
    int iVar5;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U32 MVar6;
    mi_sys_ModuleDevInfo_t *p0;
    CamProcEntry_t *pCVar7;
    MI_SYS_DRV_HANDLE pvVar8;
    MI_U8 *p0_00;
    MI_DISP_IMPL_MhalRegAccessConfig_t stRegAccessCfg;

    v2 = (u32)u8DevId;
    if (v2 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt)
    {
        if (g_pstDispModRefOpsParam == NULL)
        {
            iVar5 = 1;
            pstDevRes = NULL;
            DBG_ERR(1406, "debug info NULL!\n");
        }
        else
        {
            iVar5 = (int)(short)(u16)u8DevId;
            if (g_stDispModRes.apstDevRes[iVar5] != NULL)
                return g_stDispModRes.apstDevRes[iVar5];
            DBG_ENTER(1416, "DevId: %u\n", v2);
            pstDevRes = CamOsMemAlloc(0x680);
            if (pstDevRes == NULL)
                MI_SYS_Proc_BugOn(0x58a);
            CamOsMemset(pstDevRes,0,0x680);
            CamOsConditionInit(&pstDevRes->stWaitIsrTcond);
            CAM_OS_INIT_LIST_HEAD(&pstDevRes->stBindedLayer);
            _MI_DISP_IMPL_SetMiscCfgInfo(u8DevId);
            pstDevRes->stDevPassRes.u8PassId = 0;
            pstDevRes->u8DevId = u8DevId;
            MVar6 = MI_DISP_PASS_GetDevMaxPortCnt(u8DevId);
            pstDevRes->stDevPassRes.stDevPassOpsInfo.NeedIndividualWorkThread = MI_DISP_PASS_NeedIndividualWorkThread;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnPreProcessInputTask = MI_DISP_PASS_OnPreProcessInputTask;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.EnqueueInputTask = MI_DISP_PASS_EnqueueInputTask;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.BarrierInputTask = MI_DISP_PASS_BarrierInputTask;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.CheckInputTaskStatus = MI_DISP_PASS_CheckInputTaskStatus;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.DequeueInputTask = MI_DISP_PASS_DequeueInputTask;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.CheckOutputTaskStatus = MI_DISP_PASS_CheckOutputTaskStatus;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.DequeueOutputTask = MI_DISP_PASS_DequeueOutputTask;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.force_accept_multi_inputtsk_count = MVar6 * 3;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnGetInputPortBindCapability = MI_DISP_PASS_OnGetInputPortBindCapability;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnGetOutputPortBindCapability = MI_DISP_PASS_OnGetOutputPortBindCapability;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnBindInputPort = MI_DISP_PASS_OnBindInputPort;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnUnBindInputPort = MI_DISP_PASS_OnUnBindInputPort;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnBindOutputPort = MI_DISP_PASS_OnBindOutputPort;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnUnBindOutputPort = MI_DISP_PASS_OnUnBindOutputPort;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.RejectCmdq = MI_DISP_PASS_RejectCmdq;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.BarrierByPass = MI_DISP_PASS_BarrierByPass;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnSyncDevConfig = MI_DISP_PASS_OnSyncDevConfig;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.WakeUpBySelf = MI_DISP_PASS_WakeUpBySelf;
            pstDevRes->stDevPassRes.stDevPassOpsInfo.OnCusFrcChanged = MI_DISP_PASS_OnCusFrcChanged;
            if (g_stDispModRes.bRegisterStr == 0)
            {
                pstDevRes->stDevPassRes.stDevPassOpsInfo.OnPmSuspendNotify = MI_DISP_PASS_SuspendNotify;
                pstDevRes->stDevPassRes.stDevPassOpsInfo.OnSuspend = MI_DISP_PASS_Suspend;
                pstDevRes->stDevPassRes.stDevPassOpsInfo.OnResume = MI_DISP_PASS_Resume;
                pstDevRes->stDevPassRes.stDevPassOpsInfo.OnPmResumeNotify = MI_DISP_PASS_ResumeNotify;
                g_stDispModRes.bRegisterStr = 1;
            }
            p0 = CamOsMemAlloc(0x3a8);
            if (p0 == NULL)
                MI_SYS_Proc_BugOn(0x5b7);
            CamOsMemset(p0,0,0x3a8);
            p0->u8DevInputPortNum = 1;
            p0->eModuleId = E_MI_MODULE_ID_DISP;
            p0->u8DevId = u8DevId;
            p0->u8DevOutputPortNum = 0;
            MVar6 = MI_DISP_PASS_GetDevMaxPortCnt(u8DevId);
            p0->u8DevPassNum = 1;
            p0->u8ThreadPriority = (MI_U8)g_stModuleParam.s32ThreadPriority;
            p0->u16DevChnNum = (MI_U16)MVar6;
            p0->u16CpuMaskAffinity = ((u16)((u32)g_stModuleParam.u64CpuMaskAffinity >> (iVar5 * 4 & 0xffU)) | (u16)(*(u32 *)((char *)&g_stModuleParam.u64CpuMaskAffinity + 4) << ((iVar5 * -4 + 0x20U) & 0xff)) | (u16)(*(u32 *)((char *)&g_stModuleParam.u64CpuMaskAffinity + 4) >> ((iVar5 * 4 - 0x20U) & 0xff))) & 0xf;
            CamOsMemcpy(p0->astDevPassOps,&pstDevRes->stDevPassRes.stDevPassOpsInfo,0xe0);
            p_Var2 = g_mi_sys_internal_apis.mi_sys_RegisterDev;
            pMVar1 = g_pstDispModRefOpsParam;
            pCVar7 = MI_DEVICE_GetSelfDir_disp();
            pvVar8 = (*p_Var2)(p0,pstDevRes,pMVar1,pCVar7);
            pstDevRes->hDevSysHandle = pvVar8;
            if (pvVar8 == (MI_SYS_DRV_HANDLE)0x0)
                MI_SYS_Proc_BugOn(0x5ca);
            DRV_DISP_IF_DeviceCreateInstance(&g_stDispHalAlloc,v2,&pstDevRes->pDispDevObj);
            DRV_DISP_IRQ_GetIsrNum(pstDevRes->pDispDevObj,&pstDevRes->stDevIrqInfo.u32IrqNum);
            DBG_INFO(1487, "IrqNum: %u\n", pstDevRes->stDevIrqInfo.u32IrqNum);
            p0_00 = pstDevRes->stDevIrqInfo.au8IrqName;
            CamOsSprintf((char *)p0_00,"mi_disp%d_isr",v2);
            CamOsIrqRequest(pstDevRes->stDevIrqInfo.u32IrqNum,_MI_DISP_IMPL_DevISR,(char *)p0_00, pstDevRes);
            MVar6 = pstDevRes->stDevIrqInfo.u32IrqNum;
            pstDevRes->pIrqHandleParamDevId = pstDevRes;
            DRV_DISP_IRQ_Enable(pstDevRes->pDispDevObj,MVar6,1);
            pstDevRes->stDevIrqInfo.bEnabled = 1;
            _MI_DISP_IMPL_SetRegFlipConfigRiu(pstDevRes);
            MVar3 = MI_DISP_PLATFORM_SupportCmdq();
            if (MVar3 != 0)
            {
                CamOsMemset(&stRegAccessCfg,0,8);
                stRegAccessCfg.enType = E_MI_DISP_REG_ACCESS_CMDQ;
                DRV_DISP_IF_SetRegAccessConfig(pstDevRes->pDispDevObj,&stRegAccessCfg);
            }
            pstDevRes->bInit = 1;
            g_stDispModRes.apstDevRes[iVar5] = pstDevRes;
            CamOsMemRelease(p0);
            iVar5 = 3;
            DBG_EXIT_OK(1507, "");
        }
    }
    else
    {
        pstDevRes = NULL;
        DBG_ERR(1398, "Invalid Dev:%d\n", v2);
    }
    return pstDevRes;
}

static MI_S32 _MI_DISP_IMPL_DestroyDeviceRes(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    if (pstDevRes != NULL)
    {
        if (pstDevRes->stDevIrqInfo.bEnabled != 0)
            DRV_DISP_IRQ_Enable(pstDevRes->pDispDevObj,pstDevRes->stDevIrqInfo.u32IrqNum,0);
        if (pstDevRes->pIrqHandleParamDevId != NULL)
            CamOsIrqFree(pstDevRes->stDevIrqInfo.u32IrqNum,pstDevRes->pIrqHandleParamDevId);
        if (pstDevRes->s32EnableCnt != 0)
            DRV_DISP_IF_DeviceEnable(pstDevRes->pDispDevObj,0);
        _MI_DISP_IMPL_SetRegFlipConfigRiu(pstDevRes);
        pstDevRes->s32EnableCnt = 0;
        pstDevRes->u32Interface = 0;
        if (pstDevRes->pDispDevObj != NULL)
            DRV_DISP_IF_DeviceDestroyInstance(pstDevRes->pDispDevObj);
        if (pstDevRes->hDevSysHandle != (MI_SYS_DRV_HANDLE)0x0)
            g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevRes->hDevSysHandle);
        CamOsConditionDeinit(&pstDevRes->stWaitIsrTcond);
        CamOsMemRelease(pstDevRes);
    }
    return 0;
}

static MI_U32 _MI_DISP_IMPL_DevPortToChn(MI_U8 u8DevId, MI_U32 u32LayerID, MI_U8 u8PortId)
{
    MI_U32 u32LayerId;
    MI_U32 MVar1;
    MI_DISP_IMPL_LayerCapability_t *pMVar2;
    u32 uVar3;

    u32LayerId = _MI_DISP_IMPL_GetVideoLayerId(u8DevId,0);
    uVar3 = 0;
    MVar1 = _MI_DISP_IMPL_GetVideoLayerId(u8DevId,1);
    if (MVar1 <= u32LayerId)
        u32LayerId = MVar1;
    if (0xfe < u32LayerId)
        u32LayerId = 0xff;
    for (; ((MVar1 = MI_DISP_COMMON_GetVideoLayerType(u32LayerId), MVar1 != 0 || (MVar1 = MI_DISP_COMMON_GetVideoLayerType(u32LayerID), MVar1 != 2)) && (u32LayerId != u32LayerID)); u32LayerId = u32LayerId + 1)
    {
        pMVar2 = MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg,u32LayerId);
        uVar3 = (uVar3 + pMVar2->u32PortCnt) & 0xffff;
    }
    uVar3 = (uVar3 + u8PortId) & 0xffff;
    DBG_INFO(1587, "u8DevId: %d, u32LayerID: %d, u8PortId: %d, u16ChnId: %d\n", (u32)u8DevId, u32LayerID, (u32)u8PortId, uVar3);
    return uVar3;
}

static MI_DISP_IMPL_InputChnRes_t *_MI_DISP_IMPL_CreateInputChnRes(MI_U32 u32LayerId, MI_U8 u8PortId)
{
    MI_BOOL MVar1;
    MI_U32 MVar2;
    MI_DISP_IMPL_LayerRes_t *pMVar4;
    u32 u32PortId;
    struct CamOsListHead_t *head;
    MI_DISP_IMPL_InputChnRes_t *pMVar5;
    struct MI_DISP_IMPL_DevRes_s *pMVar6;
    u32 uVar7;

    u32PortId = (u32)u8PortId;
    MVar1 = MI_DISP_COMMON_IsValidLayerId(u32LayerId);
    if (MVar1 != 0)
    {
        MVar2 = MI_DISP_COMMON_GetLayerPortCnt(u32LayerId);
        if (u32PortId < MVar2)
        {
            pMVar4 = MI_DISP_COMMON_GetLayerRes(u32LayerId);
            if ((pMVar4 != NULL) && (pMVar6 = pMVar4->pstDevRes, pMVar6 != NULL))
            {
                MVar2 = _MI_DISP_IMPL_DevPortToChn(pMVar6->u8DevId,pMVar4->u32LayerId,u8PortId);
                uVar7 = MVar2 & 0xffff;
                if (uVar7 < 0x42)
                {
                    pMVar5 = pMVar6->apstInputChnRes[uVar7];
                    if (pMVar5 != NULL)
                    {
                        DBG_INFO(1621, "layer: %d, port: %d has been created!\n", pMVar4->u32LayerId, u32PortId);
                        return pMVar5;
                    }
                    DBG_ENTER(1626, "u32LayerId: %d, u8PortId: %d\n", u32LayerId, u32PortId);
                    pMVar5 = CamOsMemAlloc(400);
                    if (pMVar5 == NULL)
                        MI_SYS_Proc_BugOn(0x65c);
                    CamOsMemset(pMVar5,0,400);
                    CamOsTsemInit(&pMVar5->stChnResSem,1);
                    pMVar5->pstLayerRes = pMVar4;
                    pMVar5->u16ChnId = (MI_U16)MVar2;
                    pMVar5->eStatus = E_MI_LAYER_INPUTPORT_STATUS_SHOW;
                    pMVar5->u8PortId = u8PortId;
                    pMVar5->stDispCheckBuffInfo.ePixFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
                    pMVar5->eSyncMode = E_MI_DISP_SYNC_MODE_FREE_RUN;
                    DRV_DISP_IF_InputPortCreateInstance(&g_stDispHalAlloc,pMVar4->pVideoLayerObj,u32PortId,&pMVar5->pInputPortObj);
                    head = pMVar4->stLayerChnRefer.pNext;
                    while ((head != &pMVar4->stLayerChnRefer && (*(u8 *)((int)&head[1].pPrev + 2) <= u32PortId)))
                        head = head->pNext;
                    CAM_OS_LIST_ADD_TAIL(&pMVar5->stLayerChnRefer,head);
                    pMVar6->apstInputChnRes[uVar7] = pMVar5;
                    MI_DISP_COMMON_InputVideoMute(pMVar5);
                    DBG_EXIT_OK(1654, "");
                    return pMVar5;
                }
            }
        }
        else
            DBG_ERR(1599, "Invalid Port:%d\n", u32PortId);
    }
    return NULL;
}

static MI_S32 _MI_DISP_IMPL_DestroyInputChnRes(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_S32 MVar1;

    if (pstChnRes == NULL)
    {
        MVar1 = -0x5ff0dfe1;
    }
    else
    {
        if (pstChnRes->pInputPortObj != NULL)
        {
            DRV_DISP_IF_InputPortDestroyInstance(pstChnRes->pInputPortObj);
            pstChnRes->pInputPortObj = NULL;
        }
        pstChnRes->u8PortId = 0;
        pstChnRes->u16ChnId = 0;
        pstChnRes->pstLayerRes = NULL;
        CAM_OS_LIST_DEL(&pstChnRes->stLayerChnRefer);
        CamOsTsemDeinit(&pstChnRes->stChnResSem);
        CamOsMemRelease(pstChnRes);
        MVar1 = 0;
    }
    return MVar1;
}

static MI_S32 _MI_DISP_IMPL_AddOutInterface(MI_DISP_IMPL_DevRes_t *pstDevRes, const MI_DISP_PubAttr_t *pstPubAttr, MI_U32 *pu32HalInterface)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8IntfIdx;
    MI_U32 u32HalInterface = 0;

    for (u8IntfIdx = 0; u8IntfIdx < E_MI_DISP_INTF_MAX; u8IntfIdx++)
    {
        if (pstDevRes->u32Interface & (1 << u8IntfIdx))
        {
            u32HalInterface |= _MI_DISP_IMPL_MiToMhalIntf(u8IntfIdx);
        }
    }
    u32HalInterface |= _MI_DISP_IMPL_MiToMhalIntf(pstPubAttr->eIntfType);
    DBG_INFO(1694, "add interface:%#x\n", u32HalInterface);
    if (DRV_DISP_IF_DeviceAddOutInterface(pstDevRes->pDispDevObj, u32HalInterface) != TRUE)
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    *pu32HalInterface = u32HalInterface;
EXIT:
    return s32Ret;
}

static MI_U32 _MI_DISP_IMPL_GetFrameRate(const MI_DISP_PubAttr_t *pstPubAttr, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo)
{
    MI_U32 u32FrameRate;
    MI_U32 u32FramePixelNum = pstPanelInfo->stTgnTimingInfo.u16HTotal * pstPanelInfo->stTgnTimingInfo.u16VTotal;

    if (pstPubAttr->eIntfType == E_MI_DISP_INTF_BT656 || pstPubAttr->eIntfType == E_MI_DISP_INTF_BT601)
    {
        u32FrameRate = pstPanelInfo->stTgnTimingInfo.u32Dclk / u32FramePixelNum / 2;
    }
    else if (pstPubAttr->eIntfType == E_MI_DISP_INTF_MIPIDSI || pstPubAttr->eIntfType == E_MI_DISP_INTF_MIPIDSI1)
    {
        u32FrameRate = pstPanelInfo->stMpdInfo.u16Fps;
    }
    else
    {
        u32FrameRate = pstPanelInfo->stTgnTimingInfo.u32Dclk / u32FramePixelNum;
    }
    return u32FrameRate;
}

static MI_BOOL _MI_DISP_IMPL_IsValidPnlIntfType(MI_DISP_Interface_e eIntfType)
{
    if (eIntfType - E_MI_DISP_INTF_BT656 < 2)
        return 1;
    return eIntfType - E_MI_DISP_INTF_TTL < 0xc;
}

static MI_S32 _MI_DISP_IMPL_GetSyncInfo(MI_DISP_IMPL_DevRes_t *pstDevRes, const MI_DISP_PubAttr_t *pstPubAttr, MI_DISP_SyncInfo_t *pstSyncInfo)
{
    MI_U16 MVar1;
    MI_BOOL MVar2;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo;
    MI_S32 MVar4;
    MI_U32 MVar5;
    MI_DISP_Interface_e eIntfType;

    pstDevRes->pstPanelInfo = NULL;
    eIntfType = pstPubAttr->eIntfType;
    MVar2 = _MI_DISP_IMPL_IsValidPnlIntfType(eIntfType);
    MVar4 = 0;
    if (MVar2 != 0)
    {
        pstPanelInfo = MI_DISP_COMMON_GetPanelInfo(&g_stParamInfo,eIntfType,pstPubAttr->eIntfSync);
        if (pstPanelInfo == NULL)
        {
            DBG_ERR(1758, "get param failed\n");
            MVar4 = MI_ERR_DISP_FAILED;
        }
        else
        {
            pstSyncInfo->u16VStart = pstPanelInfo->stTgnTimingInfo.u16VStart;
            pstSyncInfo->u16Vact = pstPanelInfo->stTgnTimingInfo.u16VActive;
            MVar1 = pstPanelInfo->stTgnTimingInfo.u16VSyncBackPorch;
            pstSyncInfo->u16Vbb = MVar1;
            pstSyncInfo->u16Vfb = (pstPanelInfo->stTgnTimingInfo.u16VTotal - MVar1) - (pstPanelInfo->stTgnTimingInfo.u16VSyncWidth + pstPanelInfo->stTgnTimingInfo.u16VActive);
            pstSyncInfo->u16HStart = pstPanelInfo->stTgnTimingInfo.u16HStart;
            pstSyncInfo->u16Hact = pstPanelInfo->stTgnTimingInfo.u16HActive;
            MVar1 = pstPanelInfo->stTgnTimingInfo.u16HSyncBackPorch;
            pstSyncInfo->u16Hbb = MVar1;
            pstSyncInfo->u16Hfb = (pstPanelInfo->stTgnTimingInfo.u16HTotal - MVar1) - (pstPanelInfo->stTgnTimingInfo.u16HSyncWidth + pstPanelInfo->stTgnTimingInfo.u16HActive);
            pstSyncInfo->u16Hpw = pstPanelInfo->stTgnTimingInfo.u16HSyncWidth;
            pstSyncInfo->u16Vpw = pstPanelInfo->stTgnTimingInfo.u16VSyncWidth;
            MVar5 = _MI_DISP_IMPL_GetFrameRate(pstPubAttr,pstPanelInfo);
            pstSyncInfo->u32FrameRate = MVar5;
            pstDevRes->pstPanelInfo = pstPanelInfo;
            MI_DISP_COMMON_PrintPnlInfo(pstPanelInfo);
            DBG_INFO(1783, "SyncInfo u16VStart:%d u16Vact:%d u16Vbb:%d u16Vfb:%d u16HStart:%d u16Hact:%d u16Hbb:%d u16Hfb:%d 16Hpw:%d u16Vpw:%d u32FrameRate:%d\n", (u32)pstSyncInfo->u16VStart, (u32)pstSyncInfo->u16Vact, (u32)pstSyncInfo->u16Vbb, (u32)pstSyncInfo->u16Vfb, (u32)pstSyncInfo->u16HStart, (u32)pstSyncInfo->u16Hact, (u32)pstSyncInfo->u16Hbb, (u32)pstSyncInfo->u16Hfb, (u32)pstSyncInfo->u16Hpw, (u32)pstSyncInfo->u16Vpw, pstSyncInfo->u32FrameRate);
            MVar4 = 0;
        }
    }
    return MVar4;
}

static MI_S32 _MI_DISP_IMPL_ConfigInit(void)
{
    int iVar2;

    DBG_ENTER(1801, "");
    CamOsMemset(&g_stParamInfo,0,0x140c);
    iVar2 = CamOsStrlen(g_stModuleParam.szDebugFilePath);
    if (iVar2 < 1)
    {
        g_stParamInfo.pstRoot = mi_common_CjsonGetCustomerCjson(NULL);
    }
    else
        g_stParamInfo.pstRoot = mi_common_CjsonLoad(g_stModuleParam.szDebugFilePath);
    if (g_stParamInfo.pstRoot == NULL)
    {
        DBG_ERR(1813, "root node is null\n");
    }
    else
    {
        g_stParamInfo.pstDispNode = mi_common_CjsonGetObjectItem(g_stParamInfo.pstRoot,"mi_disp");
        if (g_stParamInfo.pstDispNode != NULL)
        {
            g_stParamInfo.bMiscInfoEnable = 1;
            g_stParamInfo.bPqInfoEnable = 1;
            g_stParamInfo.bPanelInfoEnable = 1;
            MI_DISP_COMMON_Init(&g_stParamInfo,g_aszPnlNameList,5);
            MI_DISP_COMMON_LoadMiscInfo(&g_stParamInfo);
            MI_DISP_COMMON_LoadPQInfo(&g_stParamInfo);
            MI_DISP_COMMON_LoadPanelInfo(&g_stParamInfo,g_aszPnlNameList,5);
            goto LAB_600035a8;
        }
        DBG_ERR(1819, "disp node is null\n");
    }
LAB_600035a8:
    DBG_EXIT_OK(1833, "");
    return 0;
}

static MI_BOOL _MI_DISP_IMPL_SetDispDbgInfoInit(void)
{
    MI_BOOL bVar1;
    MI_DISP_IMPL_ModRefOpsParam_t *pMVar2;

    g_pstDispModRefOpsParam = CamOsMemAlloc(0x7c);
    bVar1 = g_pstDispModRefOpsParam != NULL;
    if (bVar1)
    {
        CamOsMemset(g_pstDispModRefOpsParam,0,0x7c);
        g_pstDispModRefOpsParam->pstModRes = &g_stDispModRes;
        pMVar2 = g_pstDispModRefOpsParam;
        g_pstDispModRefOpsParam->pstModuleParam = &g_stModuleParam;
        pMVar2->stDispProcfsOps.DumpFrame = MI_DISP_COMMON_DumpFrameToFile;
        pMVar2->stDispProcfsOps.SetInputPortClear = MI_DISP_IMPL_ClearInputPortBuffer;
        pMVar2->stDispProcfsOps.SetInputPortDisable = MI_DISP_COMMON_DisableInputPort;
        pMVar2->stDispProcfsOps.SetInputPortEnable = MI_DISP_COMMON_EnableInputPort;
        pMVar2->stDispProcfsOps.SetInputPortHide = MI_DISP_IMPL_HideInputPort;
        pMVar2->stDispProcfsOps.SetInputPortPause = MI_DISP_IMPL_PauseInputPort;
        pMVar2->stDispProcfsOps.SetInputPortResume = MI_DISP_IMPL_ResumeInputPort;
        pMVar2->stDispProcfsOps.SetInputPortShow = MI_DISP_IMPL_ShowInputPort;
        pMVar2->stDispProcfsOps.SetInputPortStep = MI_DISP_IMPL_StepInputPort;
        pMVar2->stDispProcfsOps.SetInputPortCrop = MI_DISP_IMPL_SetZoomInWindow;
        pMVar2->stDispProcfsOps.SetBackGroundColor = MI_DISP_COMMON_DeviceSetBackGroundColor;
        pMVar2->stDispProcfsOps.SetBindVideoLayer = MI_DISP_IMPL_BindVideoLayer;
        pMVar2->stDispProcfsOps.SetVideoLayerPriority = MI_DISP_COMMON_VideoLayerSetPriority;
        pMVar2->stDispProcfsOps.SetVideoLayerRotateMode = MI_DISP_IMPL_SetVideoLayerRotateMode;
        pMVar2->stDispProcfsOps.SetHdmiParam = MI_DISP_IMPL_SetHdmiParam;
        pMVar2->stDispProcfsOps.SetLcdParam = MI_DISP_IMPL_SetLcdParam;
        pMVar2->stDispProcfsOps.SetVgaParam = MI_DISP_IMPL_SetVgaParam;
        pMVar2->stDispProcfsOps.SetCvbsParam = MI_DISP_IMPL_SetCvbsParam;
        pMVar2->stDispProcfsOps.GetHdmiParam = MI_DISP_IMPL_GetHdmiParam;
        pMVar2->stDispProcfsOps.GetLcdParam = MI_DISP_IMPL_GetLcdParam;
        pMVar2->stDispProcfsOps.GetVgaParam = MI_DISP_IMPL_GetVgaParam;
        pMVar2->stDispProcfsOps.GetCvbsParam = MI_DISP_IMPL_GetCvbsParam;
        pMVar2->stDispProcfsOps.SetDeviceColorTempeture = MI_DISP_IMPL_DeviceSetColorTempeture;
        pMVar2->stDispProcfsOps.GetChnRes = MI_DISP_COMMON_GetChnRes;
        pMVar2->stDispProcfsOps.GetDevRes = MI_DISP_COMMON_GetDevRes;
        pMVar2->stDispProcfsOps.GetLayerRes = MI_DISP_COMMON_GetLayerRes;
        pMVar2->stDispProcfsOps.GetInputPortBufConfig = MI_DISP_COMMON_GetInputPortBufConfig;
        pMVar2->stDispProcfsOps.ShowPanelInfo = MI_DISP_COMMON_PrintPnlInfo;
        pMVar2->stDispProcfsOps.GetHalProcfsOps = DRV_DISP_DEBUG_GetHalProcfsOps;
        g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_DISP,pMVar2);
    }
    else
        DBG_ERR(1843, "fail to alloc mem\n");
    return bVar1;
}

static void _MI_DISP_IMPL_SetDispDbgInfoDeinit(void)
{
    if (g_pstDispModRefOpsParam != NULL)
    {
        CamOsMemRelease(g_pstDispModRefOpsParam);
        g_pstDispModRefOpsParam = NULL;
    }
}

static void _MI_DISP_IMPL_DeviceEnable(void)
{
    MI_DISP_IMPL_DevRes_t **p0;
    u32 p0_00;

    CamOsTsemDown(&g_miDispInit);
    DBG_ENTER(1902, "");
    if (g_stDispModRes.u32EnableCnt == 0)
    {
        MI_DISP_MODPARAM_Init();
        _MI_DISP_IMPL_CapabilityCfgInit();
        p0_00 = (g_stDispModRes.stCapabilityCfg.u32DeviceCnt + g_stDispModRes.stCapabilityCfg.u32LayerCnt + g_stDispModRes.stCapabilityCfg.u32WbcDeviceCnt) * 4;
        p0 = CamOsMemAlloc(p0_00);
        if (p0 == NULL)
            MI_SYS_Proc_BugOn(0x77c);
        CamOsMemset(p0,0,p0_00);
        g_stDispModRes.apstLayerRes = (MI_DISP_IMPL_LayerRes_t **)(p0 + g_stDispModRes.stCapabilityCfg.u32DeviceCnt);
        g_stDispModRes.apstWbcRes = (MI_DISP_IMPL_WbcRes_t **) (p0 + g_stDispModRes.stCapabilityCfg.u32DeviceCnt + g_stDispModRes.stCapabilityCfg.u32LayerCnt);
        g_stDispHalAlloc.free = _MI_DISP_IMPL_MiSysFree;
        g_stDispHalAlloc.alloc = _MI_DISP_IMPL_MiSysAlloc;
        g_stDispModRes.u32EnableCnt = g_stDispModRes.u32EnableCnt + 1;
        g_stDispModRes.apstDevRes = p0;
    }
    DBG_EXIT_OK(1933, "");
    CamOsTsemUp(&g_miDispInit);
}

static void _MI_DISP_IMPL_UnbindChn(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_SYS_ChnPort_t stDstChnPort;

    DBG_ENTER(1942, "");
    if (pstChnRes != NULL)
    {
        CamOsMemset(&stDstChnPort,0,0x10);
        stDstChnPort.eModId = E_MI_MODULE_ID_DISP;
        stDstChnPort.u32PortId = 0;
        stDstChnPort.u32DevId = (MI_U32)pstChnRes->pstLayerRes->pstDevRes->u8DevId;
        stDstChnPort.u32ChnId = (MI_U32)pstChnRes->u16ChnId;
        g_mi_sys_internal_apis.mi_sys_UnBindChnPort(NULL,&stDstChnPort);
        DBG_EXIT_OK(1954, "chnId: %d, devId: %d\n", stDstChnPort.u32ChnId, stDstChnPort.u32DevId);
    }
}

void MI_DISP_IMPL_Insmod(void)
{
    CamOsMemset(&g_stDispModRes,0,0x570);
    _MI_DISP_IMPL_SetDispDbgInfoInit();
}

void MI_DISP_IMPL_Rmmod(void)
{
    _MI_DISP_IMPL_SetDispDbgInfoDeinit();
}

MI_S32 MI_DISP_IMPL_Init(void)
{
    DBG_ENTER(1978, "");
    if (g_stDispModRes.u32InitCnt == 0)
    {
        CamOsMemset(&g_miDispInit,0,4);
        CamOsTsemInit(&g_miDispInit,1);
        _MI_DISP_IMPL_SetPanelConfig();
        _MI_DISP_IMPL_PqDataInit();
        _MI_DISP_IMPL_ConfigInit();
        g_stDispModRes.u32InitCnt = g_stDispModRes.u32InitCnt + 1;
        DBG_EXIT_OK(1994, "");
    }
    else
    {
        g_stDispModRes.u32InitCnt = g_stDispModRes.u32InitCnt + 1;
        DBG_EXIT_OK(1982, "Inited. Cnt: %d\n", g_stDispModRes.u32InitCnt);
    }
    return 0;
}

MI_S32 MI_DISP_IMPL_DeInit(void)
{
    int iVar2;

    DBG_ENTER(2003, "");
    if (g_stDispModRes.u32InitCnt < 2)
    {
        g_stDispModRes.u32InitCnt = g_stDispModRes.u32InitCnt - 1;
        _MI_DISP_IMPL_PqDataDeInit();
        MI_DISP_COMMON_DeInit(&g_stParamInfo);
        if ((g_stParamInfo.pstRoot != NULL) && (iVar2 = CamOsStrlen(g_stModuleParam.szDebugFilePath), 0 < iVar2))
        {
            mi_common_CjsonDelete(g_stParamInfo.pstRoot);
            g_stParamInfo.pstRoot = NULL;
        }
        CamOsTsemDeinit(&g_miDispInit);
        CamOsMemset(&g_miDispInit,0,4);
        CamOsMemset(&g_stDispModRes,0,0x570);
        DBG_EXIT_OK(2023, "");
    }
    else
    {
        g_stDispModRes.u32InitCnt = g_stDispModRes.u32InitCnt - 1;
        DBG_EXIT_OK(2007, "Inited. Cnt: %d\n", g_stDispModRes.u32InitCnt);
    }
    return 0;
}

MI_S32 MI_DISP_IMPL_Enable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(2032, "Dev %d\n", DispDev);
    _MI_DISP_IMPL_DeviceEnable();
    pstDevRes = _MI_DISP_IMPL_CreateDeviceRes(DispDev);
    MI_DISP_CHECK_DEV_PUBATTR(2037, pstDevRes, DispDev, s32Ret, EXIT);
    if (pstDevRes->s32EnableCnt)
    {
        pstDevRes->s32EnableCnt++;
        DBG_EXIT_OK(2042, "Dev %d is enabled. Cnt: %d\n", DispDev, pstDevRes->s32EnableCnt);
        goto EXIT;
    }
    if (DRV_DISP_IF_DeviceEnable(pstDevRes->pDispDevObj, TRUE) != TRUE)
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstDevRes);
    if (pstDevRes->pstPanelInfo)
    {
        DRV_DISP_IF_SetPnlUnifiedParamConfig(pstDevRes->pDispDevObj, pstDevRes->pstPanelInfo);
        DBG_INFO(2057, "set pnl unified param done.\n");
    }
    g_mi_sys_internal_apis.mi_sys_NotifySyncDevConfig(pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    pstDevRes->s32EnableCnt = 1;
    DBG_EXIT_OK(2062, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_Disable(MI_DISP_DEV DispDev)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;
    int iVar5;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    u32 uVar6;
    MI_DISP_IMPL_DevRes_t *pMVar7;
    u32 uVar8;

    DBG_ENTER(2079, "Dev %d\n", DispDev);
    if ((DispDev < 0) || (g_stDispModRes.stCapabilityCfg.u32DeviceCnt <= (u32)DispDev))
    {
        DBG_ERR(2080, "Invalid Dev:%d\n", DispDev);
    }
    else
    {
        pMVar7 = g_stDispModRes.apstDevRes[DispDev];
        if ((pMVar7 != NULL) && (pMVar7->pDispDevObj != NULL))
        {
            iVar5 = pMVar7->s32EnableCnt;
            if (iVar5 == 0)
            {
                DBG_ERR(2081, "Dev %d is disabled\n", (u32)pMVar7->u8DevId);
                return MI_ERR_DISP_DEV_NOT_ENABLE;
            }
            if ((pMVar7->pstWbcRes != NULL) && (pMVar7->pstWbcRes->s32EnableCnt != 0))
            {
                DBG_ERR(2082, "Wbc %d is enabled\n", pMVar7->pstWbcRes->u32WbcId);
                return MI_ERR_DISP_NOT_PERMIT;
            }
            if (1 < iVar5)
            {
                pMVar7->s32EnableCnt = iVar5 + -1;
                DBG_EXIT_OK(2086, "Dev %d is enabled. Cnt: %d\n", DispDev, pMVar7->s32EnableCnt);
                return 0;
            }
            for (uVar6 = 0; uVar6 < g_stDispModRes.stCapabilityCfg.u32LayerCnt; uVar6 = uVar6 + 1)
            {
                if (g_stDispModRes.apstLayerRes[uVar6] != NULL)
                    _MI_DISP_IMPL_CleanBatchFuncList(g_stDispModRes.apstLayerRes[uVar6]);
            }
            for (uVar6 = 0; uVar6 < g_stDispModRes.stCapabilityCfg.u32LayerCnt; uVar6 = uVar6 + 1)
            {
                pstLayerRes = g_stDispModRes.apstLayerRes[uVar6];
                if (pstLayerRes != NULL)
                {
                    pCVar3 = pstLayerRes->stLayerChnRefer.pNext;
                    pCVar1 = pCVar3->pNext;
                    while (pCVar4 = pCVar1, pCVar3 != &pstLayerRes->stLayerChnRefer)
                    {
                        _MI_DISP_IMPL_DestroyInputChnRes((MI_DISP_IMPL_InputChnRes_t *)&pCVar3[-1].pPrev);
                        pCVar1 = pCVar4->pNext;
                        pCVar3 = pCVar4;
                    }
                    _MI_DISP_IMPL_DestroyVideoLayerRes(pstLayerRes);
                    g_stDispModRes.apstLayerRes[uVar6] = NULL;
                }
            }
            for (uVar6 = 0; uVar8 = uVar6 & 0xff, uVar8 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt; uVar6 = uVar6 + 1)
            {
                pMVar7 = g_stDispModRes.apstDevRes[uVar8];
                if (pMVar7 != NULL)
                {
                    if (pMVar7->s32EnableCnt != 0)
                        _MI_DISP_IMPL_CloseRegion(pMVar7);
                    _MI_DISP_IMPL_DestroyDeviceRes(pMVar7);
                    g_stDispModRes.apstDevRes[uVar8] = NULL;
                }
            }
            if (g_stDispModRes.apstDevRes != NULL)
            {
                CamOsMemRelease(g_stDispModRes.apstDevRes);
                g_stDispModRes.apstDevRes = NULL;
                g_stDispModRes.bRegisterStr = 0;
            }
            if (g_stDispModRes.stCapabilityCfg.astDevCapability != NULL)
            {
                CamOsMemRelease(g_stDispModRes.stCapabilityCfg.astDevCapability);
                CamOsMemset(&g_stDispModRes.stCapabilityCfg,0,0x558);
            }
            g_stDispModRes.u32EnableCnt = 0;
            DBG_EXIT_OK(2160, "");
            return 0;
        }
    }
    DBG_ERR(2081, "DevRes %d is null\n", DispDev);
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_SetPubAttr(MI_DISP_DEV DispDev, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_BOOL MVar1;
    char *pcVar2;
    MI_S32 MVar3;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U32 MVar4;
    char *v4;
    MI_DISP_OutputTiming_e MVar5;
    MI_DISP_Interface_e MVar6;
    char *v5;
    MI_U32 u32HalInterface;
    MI_DISP_IMPL_MhalDeviceTimingInfo_t stHalDevTimingInfo;
    MI_DISP_SyncInfo_t stSyncInfo;

    u32HalInterface = 0;
    _MI_DISP_IMPL_DeviceEnable();
    pcVar2 = MI_SYS_Proc_FuncName();
    MVar6 = pstPubAttr->eIntfType;
    if (MVar6 == E_MI_DISP_INTF_CVBS)
    {
        v4 = "CVBS";
    }
    else if (MVar6 == E_MI_DISP_INTF_VGA)
    {
        v4 = "VGA";
    }
    else if (MVar6 == E_MI_DISP_INTF_BT656)
    {
        v4 = "BT656";
    }
    else if (MVar6 == E_MI_DISP_INTF_BT601)
    {
        v4 = "BT601";
    }
    else if (MVar6 == E_MI_DISP_INTF_BT1120)
    {
        v4 = "BT1120";
    }
    else if (MVar6 == E_MI_DISP_INTF_BT1120_DDR)
    {
        v4 = "BT1120_DDR";
    }
    else if (MVar6 == E_MI_DISP_INTF_MCU)
    {
        v4 = "MCU";
    }
    else if (MVar6 == E_MI_DISP_INTF_MCU_NOFLM)
    {
        v4 = "MCU_NOFLM";
    }
    else if (MVar6 == E_MI_DISP_INTF_HDMI)
    {
        v4 = "HDMI";
    }
    else if (MVar6 == E_MI_DISP_INTF_LCD)
    {
        v4 = "LCD";
    }
    else if (MVar6 == E_MI_DISP_INTF_TTL)
    {
        v4 = "TTL";
    }
    else if (MVar6 == E_MI_DISP_INTF_MIPIDSI)
    {
        v4 = "MIPI_DSI";
    }
    else if (MVar6 == E_MI_DISP_INTF_MIPIDSI1)
    {
        v4 = "MIPI_DSI1";
    }
    else if (MVar6 == E_MI_DISP_INTF_TTL_SPI_IF)
    {
        v4 = "TTL_SPI";
    }
    else if (MVar6 == E_MI_DISP_INTF_SRGB)
    {
        v4 = "SRGB";
    }
    else if (MVar6 == E_MI_DISP_INTF_LVDS)
    {
        v4 = "LVDS";
    }
    else if (MVar6 == E_MI_DISP_INTF_LVDS1)
    {
        v4 = "LVDS1";
    }
    else
    {
        v4 = "DUAL_LVDS";
        if (MVar6 != E_MI_DISP_INTF_DUAL_LVDS)
            v4 = "UNKNOWN";
    }
    MVar5 = pstPubAttr->eIntfSync;
    if (MVar5 == E_MI_DISP_OUTPUT_PAL)
    {
        v5 = "PAL";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "PAL");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_NTSC)
    {
        v5 = "NTSC";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "NTSC");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_480i60)
    {
        v5 = "480I60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "480I60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_576i50)
    {
        v5 = "576I50";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "576I50");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_480P60)
    {
        v5 = "480P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "480P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_576P50)
    {
        v5 = "576P50";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "576P50");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720P50)
    {
        v5 = "720P50";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720P50");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720I50)
    {
        v5 = "720I50";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720I50");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720P60)
    {
        v5 = "720P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720I60)
    {
        v5 = "720I60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720I60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080P24)
    {
        v5 = "1080P24";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080P24");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080P25)
    {
        v5 = "1080P25";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080P25");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080P30)
    {
        v5 = "1080P30";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080P30");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080I25)
    {
        v5 = "1080I25";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080I25");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080I30)
    {
        v5 = "1080I30";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080I30");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080I50)
    {
        v5 = "1080I50";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080I50");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080I60)
    {
        v5 = "1080I60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080I60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080P50)
    {
        v5 = "1080P50";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080P50");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1080P60)
    {
        v5 = "1080P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1080P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_640x480_60)
    {
        v5 = "640x480P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "640x480P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_800x600_60)
    {
        v5 = "800x600P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "800x600P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1024x768_60)
    {
        v5 = "1024x768P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1024x768P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1280x1024_60)
    {
        v5 = "1280x1024P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1280x1024P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1366x768_60)
    {
        v5 = "1366x768P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1366x768P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1440x900_60)
    {
        v5 = "1440x900P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1440x900P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1280x800_60)
    {
        v5 = "1280x800P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1280x800P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1680x1050_60)
    {
        v5 = "1680x1050P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1680x1050P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1920x2160_30)
    {
        v5 = "1920x2160P30";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1920x2160P30");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1600x1200_60)
    {
        v5 = "1600x1200P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1600x1200P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1920x1200_60)
    {
        v5 = "1920x1200P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1920x1200P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_2560x1440_30)
    {
        v5 = "2560x1440P30";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "2560x1440P30");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_2560x1600_60)
    {
        v5 = "2560x1600P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "2560x1600P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_3840x2160_30)
    {
        v5 = "3840x2160P30";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "3840x2160P30");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_3840x2160_60)
    {
        v5 = "3840x2160P60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "3840x2160P60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1920x1080_5994)
    {
        v5 = "1920x1080P59.94";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1920x1080P59.94");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1920x1080_2997)
    {
        v5 = "1920x1080P29.97";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1920x1080P29.97");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1280x720_5994)
    {
        v5 = "1280x720P59.94";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1280x720P59.94");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1280x720_2997)
    {
        v5 = "1280x720P29.97";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1280x720P29.97");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720P24)
    {
        v5 = "720P24";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720P24");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720P25)
    {
        v5 = "720P25";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720P25");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720I25)
    {
        v5 = "720I25";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720I25");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720P30)
    {
        v5 = "720P30";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720P30");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_720I30)
    {
        v5 = "720I30";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "720I30");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1920x1080_2398)
    {
        v5 = "1920x1080@23.98";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1920x1080@23.98");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_2560x1440_50)
    {
        v5 = "2560x1440@50";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "2560x1440@50");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_2560x1440_60)
    {
        v5 = "2560x1440@60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "2560x1440@60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUt_3840x2160_24)
    {
        v5 = "3840x2160@24";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "3840x2160@24");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_3840x2160_25)
    {
        v5 = "3840x2160@25";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "3840x2160@25");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_3840x2160_2997)
    {
        v5 = "3840x2160@29.97";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "3840x2160@29.97");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_848x480_60)
    {
        v5 = "848x480@60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "848x480@60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1280x768_60)
    {
        v5 = "1280x768@60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1280x768@60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1280x960_60)
    {
        v5 = "1280x960@60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1280x960@60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1360x768_60)
    {
        v5 = "1360x768@60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1360x768@60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1400x1050_60)
    {
        v5 = "1400x1050@60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1400x1050@60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1600x900_60)
    {
        v5 = "1600x900@60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1600x900@60");
    }
    else if (MVar5 == E_MI_DISP_OUTPUT_1920x1440_60)
    {
        v5 = "1920x1440@60";
        MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "1920x1440@60");
    }
    else
    {
        v5 = "user";
        if (MVar5 != E_MI_DISP_OUTPUT_USER)
        {
            v5 = "UNKNOWN";
            MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__, pcVar2, 0x880, DispDev, pstPubAttr->u32BgColor, v4, "UNKNOWN");
        }
        else
            MI_SYS_Proc_Print(3,8,"","\x1b[1;36m","Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", IS_PRINT_MATCH_disp, __FILE__ ,pcVar2,0x880,DispDev,pstPubAttr->u32BgColor,v4,v5);
    }
    MVar3 = _MI_DISP_IMPL_CheckPubAttr((MI_U8)DispDev,pstPubAttr);
    if (MVar3 == 0)
    {
        pstDevRes = _MI_DISP_IMPL_CreateDeviceRes((MI_U8)DispDev);
        if ((pstDevRes == NULL) || (pstDevRes->pDispDevObj == NULL))
        {
            MVar3 = MI_ERR_DISP_ILLEGAL_PARAM;
            DBG_ERR(2185, "DevRes %d is null\n", DispDev);
        }
        else if ((pstDevRes->pstWbcRes == NULL) || (pstDevRes->pstWbcRes->s32EnableCnt == 0))
        {
            DRV_DISP_IF_DeviceSetBackGroundColor(pstDevRes->pDispDevObj,pstPubAttr->u32BgColor);
            if (((pstDevRes->u32Interface == 0) || ((pstPubAttr->eIntfType != pstDevRes->stPubAttr.eIntfType || (pstPubAttr->eIntfSync != pstDevRes->stPubAttr.eIntfSync)))) && (MVar3 = _MI_DISP_IMPL_AddOutInterface(pstDevRes,pstPubAttr,&u32HalInterface), MVar3 == 0))
            {
                CamOsMemset(&stSyncInfo,0,0x28);
                MVar3 = _MI_DISP_IMPL_GetSyncInfo(pstDevRes,pstPubAttr,&stSyncInfo);
                if (MVar3 == 0)
                {
                    CamOsMemset(&stHalDevTimingInfo,0,8);
                    stHalDevTimingInfo.eTimeType = pstPubAttr->eIntfSync;
                    if (pstDevRes->pstPanelInfo != NULL)
                        stHalDevTimingInfo.eTimeType = E_MI_DISP_OUTPUT_USER;
                    stHalDevTimingInfo.pstSyncInfo = &stSyncInfo;
                    DRV_DISP_IF_DeviceSetOutputTiming(pstDevRes->pDispDevObj,u32HalInterface,&stHalDevTimingInfo);
                    pstDevRes->u32Interface = pstDevRes->u32Interface | 1 << (pstPubAttr->eIntfType & 0xff);
                    MVar4 = _MI_DISP_IMPL_GetVsyncInterval(pstPubAttr->eIntfSync);
                    pstDevRes->u32VsyncInterval = MVar4;
                    CamOsMemcpy(&pstDevRes->stPubAttr,pstPubAttr,0x34);
                    CamOsMemcpy(&pstDevRes->stPubAttr.stSyncInfo,&stSyncInfo,0x28);
                    if ((pstDevRes->pstPanelInfo != NULL) && (MVar1 = MI_DISP_COMMON_IsFrameSyncMode(pstDevRes), MVar1 != 0))
                        DRV_DISP_IF_DeviceSetBackGroundColor(pstDevRes->pDispDevObj,0);
                    _MI_DISP_IMPL_InitInterfaceParam(pstDevRes,pstPubAttr);
                    DBG_EXIT_OK(2230, "");
                }
            }
        }
        else
        {
            MVar3 = MI_ERR_DISP_NOT_PERMIT;
            DBG_ERR(2186, "Wbc %d is enabled\n", pstDevRes->pstWbcRes->u32WbcId);
        }
    }
    return MVar3;
}

MI_S32 MI_DISP_IMPL_GetPubAttr(MI_DISP_DEV DispDev, MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_DISP_IMPL_DevRes_t *pMVar2;
    MI_S32 MVar3;

    DBG_ENTER(2241, "Dev: %d\n", DispDev);
    _MI_DISP_IMPL_DeviceEnable();
    pMVar2 = _MI_DISP_IMPL_CreateDeviceRes((MI_U8)DispDev);
    if ((pMVar2 == NULL) || (pMVar2->pDispDevObj == NULL))
    {
        DBG_ERR(2244, "DevRes %d is null\n", DispDev);
        MVar3 = -0x5ff0dffd;
    }
    else
    {
        if (pMVar2->s32EnableCnt != 0)
            CamOsMemcpy(pstPubAttr,&pMVar2->stPubAttr,0x34);
        DBG_EXIT_OK(2251, "");
        MVar3 = 0;
    }
    return MVar3;
}

MI_S32 MI_DISP_IMPL_EnableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2262, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_CreateVideoLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(2264, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_BIND(2265, pstLayerRes, s32Ret, EXIT);
    if (pstLayerRes->s32EnableCnt)
    {
        pstLayerRes->s32EnableCnt++;
        DBG_EXIT_OK(2269, "Layer %d is enabled. Cnt: %d\n", DispLayer, pstLayerRes->s32EnableCnt);
        goto EXIT;
    }
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    if (!DRV_DISP_IF_VideoLayerEnable(pstLayerRes->pVideoLayerObj, TRUE))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto UP_LAYER_MUTEX;
    }
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
    pstLayerRes->s32EnableCnt = 1;
    pstLayerRes->u32LayerId = DispLayer;
    DBG_EXIT_OK(2282, "");
UP_LAYER_MUTEX:
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DisableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2295, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2297, pstLayerRes, DispLayer, s32Ret, EXIT);
    if (pstLayerRes->s32EnableCnt > 1)
    {
        pstLayerRes->s32EnableCnt--;
        DBG_EXIT_OK(2301, "Layer %d is enabled. Cnt: %d\n", DispLayer, pstLayerRes->s32EnableCnt);
        goto EXIT;
    }
    MI_DISP_CHECK_LAYER_PORT_DISABLE(2304, pstLayerRes, s32Ret, EXIT);
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    if (!DRV_DISP_IF_VideoLayerEnable(pstLayerRes->pVideoLayerObj, FALSE))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto UP_LAYER_MUTEX;
    }
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
    pstLayerRes->s32EnableCnt = 0;
    DBG_EXIT_OK(2314, "");
UP_LAYER_MUTEX:
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerRotateMode(MI_DISP_LAYER DispLayer, MI_DISP_RotateConfig_t *pstRotateConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2327, "Layer %d , rotate %d\n", DispLayer, pstRotateConfig->eRotateMode);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    if (pstLayerRes && pstLayerRes->stRotateConfig.eRotateMode == pstRotateConfig->eRotateMode)
    {
        DBG_EXIT_OK(2331, "");
        goto EXIT;
    }
    MI_DISP_CHECK_LAYER_ENABLE(2334, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_PORT_DISABLE(2335, pstLayerRes, s32Ret, EXIT);
    s32Ret = _MI_DISP_IMPL_CheckRotateParam(pstLayerRes, pstRotateConfig);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    CamOsMemcpy(&pstLayerRes->stRotateConfig, pstRotateConfig, sizeof(MI_DISP_RotateConfig_t));
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
    DBG_EXIT_OK(2346, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttr(MI_DISP_LAYER DispLayer, const MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_U8 MVar1;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_S32 MVar3;

    DBG_ENTER(2357, "Layer %d, size wh(%hu %hu), disp win xywh(%hu %hu %hu %hu), pixel %d\n", DispLayer, pstLayerAttr->stVidLayerSize.u16Width, pstLayerAttr->stVidLayerSize.u16Height, (u32)pstLayerAttr->stVidLayerDispWin.u16X, (u32)pstLayerAttr->stVidLayerDispWin.u16Y, (u32)pstLayerAttr->stVidLayerDispWin.u16Width, (u32)pstLayerAttr->stVidLayerDispWin.u16Height, pstLayerAttr->ePixFormat);
    pstLayerRes = MI_DISP_COMMON_CreateVideoLayerRes(DispLayer);
    if ((pstLayerRes == NULL) || (pstLayerRes->pVideoLayerObj == NULL))
    {
        MVar3 = MI_ERR_DISP_ILLEGAL_PARAM;
        DBG_ERR(2363, "LayerRes is null\n");
    }
    else if (pstLayerRes->pstDevRes == NULL)
    {
        MVar3 = MI_ERR_DISP_LAYER_NOT_BIND;
        DBG_ERR(2364, "Layer %d no bind dev\n", pstLayerRes->u32LayerId);
    }
    else
    {
        MVar3 = _MI_DISP_IMPL_CheckLayerAttrParam(pstLayerRes->pstDevRes,pstLayerRes,pstLayerAttr);
        if (MVar3 == 0)
        {
            CamOsTsemDown(&pstLayerRes->stLayerResSem);
            MVar1 = DRV_DISP_IF_VideoLayerSetAttr(pstLayerRes->pVideoLayerObj,(void *)pstLayerAttr);
            if (MVar1 != 0)
            {
                CamOsMemcpy(&pstLayerRes->stVideoLayerAttr,pstLayerAttr,0x14);
                _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
                DBG_EXIT_OK(2378, "");
            }
            CamOsTsemUp(&pstLayerRes->stLayerResSem);
        }
    }
    return MVar3;
}

MI_S32 MI_DISP_IMPL_GetVideoLayerAttr(MI_DISP_LAYER DispLayer, MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2391, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_CreateVideoLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(2393, pstLayerRes, DispLayer, s32Ret, EXIT);
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    CamOsMemcpy(pstLayerAttr, &pstLayerRes->stVideoLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
    DBG_EXIT_OK(2398, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrBatchBegin(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2408, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2410, pstLayerRes, DispLayer, s32Ret, EXIT);
    if (pstLayerRes->s32BatchProcBeginCnt)
    {
        pstLayerRes->s32BatchProcBeginCnt++;
        DBG_EXIT_OK(2414, "Layer %d batch is began. Cnt: %d\n", DispLayer, pstLayerRes->s32BatchProcBeginCnt);
        goto EXIT;
    }
    pstLayerRes->s32BatchProcBeginCnt++;
    DBG_EXIT_OK(2418, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrBatchEnd(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_S32 s32Size;

    DBG_ENTER(2431, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2433, pstLayerRes, DispLayer, s32Ret, EXIT);
    if (pstLayerRes->s32BatchProcBeginCnt == 0)
    {
        DBG_ERR(2436, "batch process not began\n");
        s32Ret = MI_ERR_DISP_NOT_PERMIT;
        goto EXIT;
    }
    if (pstLayerRes->s32BatchProcBeginCnt > 1)
    {
        pstLayerRes->s32BatchProcBeginCnt--;
        DBG_EXIT_OK(2443, "already began. Cnt: %d\n", pstLayerRes->s32BatchProcBeginCnt);
        goto EXIT;
    }
    pstDevRes = pstLayerRes->pstDevRes;
    _MI_DISP_IMPL_EnableInputPortBatch(pstDevRes, pstLayerRes);
    _MI_DISP_IMPL_DisableInputPort(pstDevRes, pstLayerRes);
    _MI_DISP_IMPL_HideInputPortBatch(pstLayerRes);
    _MI_DISP_IMPL_ShowInputPortBatch(pstLayerRes);
    _MI_DISP_IMPL_CleanBatchFuncList(pstLayerRes);
    s32Size = (MI_DISP_COMMON_GetLayerPortCnt(DispLayer) * E_MI_DISP_IMPL_FUNC_TYPE_MAX + 31) / 32 * sizeof(long unsigned int);
    CamOsMemset(pstLayerRes->pBatchBitMap, 0, s32Size);
    pstLayerRes->s32BatchProcBeginCnt = 0;
    DBG_EXIT_OK(2458, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_BindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    struct CamOsListHead_t *pCVar1;
    MI_U8 MVar2;
    MI_DISP_IMPL_LayerRes_t *pMVar5;
    struct CamOsListHead_t *pCVar6;
    MI_U32 MVar7;
    struct CamOsListHead_t *pCVar8;
    MI_DISP_IMPL_DevRes_t *pMVar9;
    MI_S32 local_40;
    MI_S32 s32Index;

    s32Index = -1;
    DBG_ENTER(2473, "Layer %d, Dev %d\n", DispLayer, DispDev);
    if ((DispDev < 0) || (g_stDispModRes.stCapabilityCfg.u32DeviceCnt <= (u32)DispDev))
    {
        DBG_ERR(2474, "Invalid Dev:%d\n", DispDev);
    LAB_6000593e:
        DBG_ERR(2475, "DevRes %d is null\n", DispDev);
    }
    else
    {
        pMVar9 = g_stDispModRes.apstDevRes[DispDev];
        if ((pMVar9 == NULL) || (pMVar9->pDispDevObj == NULL))
            goto LAB_6000593e;
        if (pMVar9->s32EnableCnt == 0)
        {
            local_40 = MI_ERR_DISP_DEV_NOT_ENABLE;
            DBG_ERR(2475, "Dev %d is disabled\n", (u32)pMVar9->u8DevId);
            goto LAB_600059bc;
        }
        pMVar5 = _MI_DISP_IMPL_FindMuxLayerTypeRes(DispLayer,&s32Index);
        if (pMVar5 != NULL)
        {
            if (pMVar5->pstDevRes != NULL)
            {
                local_40 = MI_ERR_DISP_NOT_SUPPORT;
                DBG_ERR(2481, "layer%d is mux\n", DispLayer);
                goto LAB_600059bc;
            }
            pCVar6 = pMVar5->stLayerChnRefer.pNext;
            pCVar1 = pCVar6->pNext;
            while (pCVar8 = pCVar1, pCVar6 != &pMVar5->stLayerChnRefer)
            {
                _MI_DISP_IMPL_DestroyInputChnRes((MI_DISP_IMPL_InputChnRes_t *)&pCVar6[-1].pPrev);
                pCVar1 = pCVar8->pNext;
                pCVar6 = pCVar8;
            }
            _MI_DISP_IMPL_DestroyVideoLayerRes(pMVar5);
            g_stDispModRes.apstLayerRes[s32Index] = NULL;
        }
        pMVar5 = MI_DISP_COMMON_CreateVideoLayerRes(DispLayer);
        if ((pMVar5 != NULL) && (pMVar5->pVideoLayerObj != NULL))
        {
            if ((pMVar5->pstDevRes == NULL) || (pMVar5->pstDevRes == pMVar9))
            {
                local_40 = _MI_DISP_IMPL_CheckBindLayerParam((MI_U8)DispDev,DispLayer);
                if (local_40 == 0)
                {
                    if (pMVar5->s32BindCnt == 0)
                    {
                        CamOsTsemDown(&pMVar5->stLayerResSem);
                        MVar2 = DRV_DISP_IF_VideoLayerBind(pMVar5->pVideoLayerObj,pMVar9->pDispDevObj);
                        if (MVar2 == 0)
                        {
                            local_40 = MI_ERR_DISP_FAILED;
                        }
                        else
                        {
                            MVar7 = _MI_DISP_IMPL_GetVideoLayerDefaultPriority(DispLayer);
                            DRV_DISP_IF_VideoLayerSetPriority(pMVar5->pVideoLayerObj,MVar7);
                            DBG_INFO(2523, "set Priority: %u\n", MVar7);
                            pCVar6 = pMVar5->stLayerChnRefer.pNext;
                            pCVar1 = pCVar6->pNext;
                            while (pCVar8 = pCVar1, pCVar6 != &pMVar5->stLayerChnRefer)
                            {
                                MVar7 = _MI_DISP_IMPL_DevPortToChn((MI_U8)DispDev,DispLayer,*(MI_U8 *)((int)&pCVar6[1].pPrev + 2));
                                *(short *)&pCVar6[1].pPrev = (short)MVar7;
                                if (pMVar9->apstInputChnRes[MVar7 & 0xffff] != NULL)
                                    MI_SYS_Proc_BugOn(0x9e0);
                                pMVar9->apstInputChnRes[*(u16 *)&pCVar6[1].pPrev] = (MI_DISP_IMPL_InputChnRes_t *)&pCVar6[-1].pPrev;
                                pCVar1 = pCVar8->pNext;
                                pCVar6 = pCVar8;
                            }
                            pMVar5->s32BindCnt = 1;
                            pMVar5->u32BindDispId = DispDev;
                            pMVar5->pstDevRes = pMVar9;
                            CAM_OS_LIST_ADD_TAIL(&pMVar5->stLayerNode,&pMVar9->stBindedLayer);
                            _MI_DISP_IMPL_SetRegFlipConfigRiu(pMVar5->pstDevRes);
                            DBG_EXIT_OK(2537, "");
                            local_40 = 0;
                        }
                        CamOsTsemUp(&pMVar5->stLayerResSem);
                    }
                    else
                    {
                        pMVar5->s32BindCnt = pMVar5->s32BindCnt + 1;
                        DBG_EXIT_OK(2509, "DispLayer: %d Bound Dev: %d. Cnt: %d\n", DispLayer, (u32)pMVar5->pstDevRes->u8DevId, pMVar5->s32BindCnt);
                    }
                }
            }
            else
            {
                local_40 = MI_ERR_DISP_LAYER_ALREADY_BOUND;
                DBG_ERR(2497, "Layer %d is Bound Dev: %d\n", DispLayer, (u32)pMVar5->pstDevRes->u8DevId);
            }
            goto LAB_600059bc;
        }
        DispDev = DispLayer;
        DBG_ERR(2494, "LayerRes is null\n");
    }
    local_40 = MI_ERR_DISP_ILLEGAL_PARAM;
LAB_600059bc:
    return local_40;
}

MI_S32 MI_DISP_IMPL_UnBindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnResPos, *pstChnResPosN;

    DBG_ENTER(2552, "Layer %d, Dev %d\n", DispLayer, DispDev);
    pstDevRes = MI_DISP_GET_DEV_RES(2553, DispDev);
    MI_DISP_CHECK_DEV_RES(2554, pstDevRes, DispDev, s32Ret, EXIT);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(2556, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_BIND(2557, pstLayerRes, s32Ret, EXIT);
    if (pstLayerRes->s32BindCnt > 1)
    {
        pstLayerRes->s32BindCnt--;
        DBG_EXIT_OK(2561, "Bound Dev: %d. Cnt: %d\n", DispLayer, pstLayerRes->pstDevRes->u8DevId, pstLayerRes->s32BindCnt);
        goto EXIT;
    }
    MI_DISP_CHECK_LAYER_PORT_DISABLE(2564, pstLayerRes, s32Ret, EXIT);
    if (pstLayerRes->s32EnableCnt)
    {
        DBG_ERR(2567, "Layer %d is enabled\n", DispLayer);
        s32Ret = MI_ERR_DISP_LAYER_NOT_DISABLE;
        goto EXIT;
    }
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnResPos, pstChnResPosN, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
    {
        MI_DISP_BUG_ON(2575, pstChnResPos->pstLayerRes != pstLayerRes);
        _MI_DISP_IMPL_UnbindChn(pstChnResPos);
        pstDevRes->apstInputChnRes[pstChnResPos->u16ChnId] = NULL;
    }
    if (!DRV_DISP_IF_VideoLayerUnBind(pstLayerRes->pVideoLayerObj, pstDevRes->pDispDevObj))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto UP_DEV_LAYER_MUTEX;
    }
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
    CAM_OS_LIST_DEL(&pstLayerRes->stLayerNode);
    pstLayerRes->pstDevRes = NULL;
    pstLayerRes->s32BindCnt = 0;
    DBG_EXIT_OK(2589, "");
UP_DEV_LAYER_MUTEX:
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 u32Toleration)
{
    return 0;
}

MI_S32 MI_DISP_IMPL_GetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 *pu32Toleration)
{
    return 0;
}

MI_S32 MI_DISP_IMPL_GetOutputTiming(MI_DISP_LAYER DispLayer, MI_DISP_OutputTiming_e *pOutputTiming, MI_DISP_SyncInfo_t *pstSyncInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(2618, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(2620, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_BIND(2621, pstLayerRes, s32Ret, EXIT);
    pstDevRes = pstLayerRes->pstDevRes;
    if (pstDevRes->s32EnableCnt == 0)
    {
        DBG_ERR(2625, "Dev %d is disabled\n", pstDevRes->u8DevId);
        s32Ret = MI_ERR_DISP_DEV_NOT_ENABLE;
        goto EXIT;
    }
    *pOutputTiming = pstDevRes->stPubAttr.eIntfSync;
    CamOsMemcpy(pstSyncInfo, &pstDevRes->stPubAttr.stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
    DBG_EXIT_OK(2633, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort,
                                     const MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(2646, "Layer %d, Port %d, src(%d,%d) show(%d,%d,%d,%d)\n", DispLayer, LayerInputPort, pstInputPortAttr->u16SrcWidth,
              pstInputPortAttr->u16SrcHeight, pstInputPortAttr->stDispWin.u16X, pstInputPortAttr->stDispWin.u16Y,
              pstInputPortAttr->stDispWin.u16Width, pstInputPortAttr->stDispWin.u16Height);
    pstChnRes = _MI_DISP_IMPL_CreateInputChnRes(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(2651, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2653, pstLayerRes, DispLayer, s32Ret, EXIT);
    s32Ret = _MI_DISP_IMPL_CheckInputPortParam(pstLayerRes, pstChnRes, pstInputPortAttr);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    CamOsTsemDown(&pstChnRes->stChnResSem);
    CamOsMemcpy(&pstChnRes->stInputPortAttr, pstInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_ATTRSET;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    if (MI_DISP_COMMON_CheckPreStreamStop(pstLayerRes->pstDevRes, pstChnRes) == MI_SUCCESS)
    {
        pstLayerRes->pstDevRes->pstSyncInputChnRes = pstChnRes;
        g_mi_sys_internal_apis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    }
    DBG_EXIT_OK(2669, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(2681, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstChnRes = _MI_DISP_IMPL_CreateInputChnRes(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(2683, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    CamOsMemcpy(pstInputPortAttr, &pstChnRes->stInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(2688, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    u16 uVar1;
    u16 uVar2;
    MI_DISP_IMPL_LayerRes_t *pMVar4;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_S32 MVar6;
    u16 uVar7;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_BOOL bVar9;
    MI_U8 local_30;

    DBG_ENTER(2703, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pMVar4 = MI_DISP_COMMON_GetLayerRes(DispLayer);
    if ((pMVar4 == NULL) || (pMVar4->pVideoLayerObj == NULL))
    {
        DBG_ERR(2705, "LayerRes is null\n");
    }
    else
    {
        pstDevRes = pMVar4->pstDevRes;
        if (pstDevRes == NULL)
        {
            DBG_ERR(2705, "Layer %d no bind dev\n", pMVar4->u32LayerId);
            return MI_ERR_DISP_LAYER_NOT_BIND;
        }
        if (pMVar4->s32EnableCnt == 0)
        {
            DBG_ERR(2705, "Layer %d is disabled\n", pMVar4->u32LayerId);
            return MI_ERR_DISP_LAYER_NOT_ENABLE;
        }
        local_30 = (MI_U8)LayerInputPort;
        pstChnRes = _MI_DISP_IMPL_CreateInputChnRes(DispLayer,local_30);
        if ((pstChnRes != NULL) && (pstChnRes->pInputPortObj != NULL))
        {
            if ((int)(pstChnRes->eChnStatus << 0x1c) < 0)
            {
                if (-1 < (int)(pstChnRes->eChnStatus << 3))
                {
                    if (pMVar4->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
                    {
                        if (pstChnRes->u8PortId != 0)
                        {
                            DBG_ERR(2719, "Layer %d. Only port0 support rot\n", pstChnRes->pstLayerRes->u32LayerId);
                            return MI_ERR_DISP_NOT_SUPPORT;
                        }
                        MI_DISP_COMMON_SetChnRotateMode(pstChnRes,pstChnRes->pstLayerRes->stRotateConfig.eRotateMode);
                    }
                    uVar1 = pstChnRes->stInputPortAttr.u16SrcWidth;
                    bVar9 = (int)(pstChnRes->eChnStatus << 0x1d) < 0;
                    uVar7 = pstChnRes->stInputPortAttr.u16SrcHeight;
                    if (bVar9)
                        uVar1 = pstChnRes->stCropWin.u16Width;
                    if (bVar9)
                        uVar7 = pstChnRes->stCropWin.u16Height;
                    uVar2 = uVar1;
                    if ((pMVar4->stRotateConfig.eRotateMode & ~E_MI_DISP_ROTATE_180) == E_MI_DISP_ROTATE_90)
                    {
                        uVar2 = uVar7;
                        uVar7 = uVar1;
                    }
                    if ((uVar2 <= pMVar4->stVideoLayerAttr.stVidLayerDispWin.u16Width) && (uVar7 <= pMVar4->stVideoLayerAttr.stVidLayerDispWin.u16Height))
                    {
                        if (pMVar4->s32BatchProcBeginCnt == 0)
                        {
                            MVar6 = MI_DISP_COMMON_EnableInputPort(pstDevRes,pstChnRes);
                            DBG_EXIT_OK(2773, "");
                        }
                        else
                        {
                            MVar6 = _MI_DISP_IMPL_BatchEntry(pstChnRes,E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_ENABLE);
                            if (MVar6 != 0)
                                return MVar6;
                            MVar6 = 0;
                            DBG_EXIT_OK(2768, "");
                        }
                        return MVar6;
                    }
                    DBG_ERR(2743, "Layer: %d Port: %d\nreal src size must <= layer disp size.\nsrc size wh(%hu, %hu) \ncrop en(%d) xywh(%hu %hu %hu %hu)\nlayer disp size xywh(%hu %hu %hu %hu)\n", DispLayer, LayerInputPort, (u32)pstChnRes->stInputPortAttr.u16SrcWidth, (u32)pstChnRes->stInputPortAttr.u16SrcHeight, (pstChnRes->eChnStatus & (E_MI_DISP_IMPL_CHNSTATUS_CROP|E_MI_DISP_IMPL_CHNSTATUS_STEP| E_MI_DISP_IMPL_CHNSTATUS_STOP)) >> 2, (u32)pstChnRes->stCropWin.u16X, (u32)pstChnRes->stCropWin.u16Y, (u32)pstChnRes->stCropWin.u16Width, (u32)pstChnRes->stCropWin.u16Height, (u32)pMVar4->stVideoLayerAttr.stVidLayerDispWin.u16X, (u32)pMVar4->stVideoLayerAttr.stVidLayerDispWin.u16Y, (u32)pMVar4->stVideoLayerAttr.stVidLayerDispWin.u16Width, (u32)pMVar4->stVideoLayerAttr.stVidLayerDispWin.u16Height);
                    return MI_ERR_DISP_ILLEGAL_PARAM;
                }
                LayerInputPort = (MI_DISP_INPUTPORT)pstChnRes->u8PortId;
                DispLayer = pMVar4->u32LayerId;
                DBG_WRN(2711, "layer:%d port:%d is enabled\n", DispLayer, LayerInputPort);
            }
            else
                DBG_ERR(2708, "Layer %d Port %d Attr not set\n", DispLayer, LayerInputPort);
            return MI_ERR_DISP_NOT_PERMIT;
        }
        DBG_ERR(2708, "Layer %d Port %d Res is null\n", DispLayer, LayerInputPort);
    }
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_BOOL MVar1;
    MI_DISP_IMPL_LayerRes_t *pMVar3;
    MI_DISP_IMPL_LayerRes_t *pMVar4;
    struct CamOsListHead_t *pCVar5;
    struct CamOsListHead_t **pstChnRes;
    MI_S32 MVar6;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(2786, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pMVar3 = MI_DISP_COMMON_GetLayerRes(DispLayer);
    if ((pMVar3 == NULL) || (pMVar3->pVideoLayerObj == NULL))
    {
        DBG_ERR(2788, "LayerRes is null\n");
    }
    else
    {
        pstDevRes = pMVar3->pstDevRes;
        if (pstDevRes == NULL)
        {
            DBG_ERR(2788, "Layer %d no bind dev\n", pMVar3->u32LayerId);
            return MI_ERR_DISP_LAYER_NOT_BIND;
        }
        if (pMVar3->s32EnableCnt == 0)
        {
            DBG_ERR(2788, "Layer %d is disabled\n", pMVar3->u32LayerId);
            return MI_ERR_DISP_LAYER_NOT_ENABLE;
        }
        MVar1 = MI_DISP_COMMON_IsValidLayerId(DispLayer);
        if ((MVar1 != 0) && (pMVar4 = MI_DISP_COMMON_GetLayerRes(DispLayer), pMVar4 != NULL))
        {
            for (pCVar5 = pMVar4->stLayerChnRefer.pNext; pstChnRes = &pCVar5[-1].pPrev, pCVar5 != &pMVar4->stLayerChnRefer; pCVar5 = pCVar5->pNext)
            {
                if (*(u8 *)((int)&pCVar5[1].pPrev + 2) == LayerInputPort)
                {
                    if ((pstChnRes != NULL) && (*pstChnRes != NULL))
                    {
                        if (-1 < (int)pCVar5[2].pNext << 3)
                        {
                            DBG_ERR(2791, "Layer %d Port %d is disabled\n", DispLayer, LayerInputPort);
                            return MI_ERR_DISP_INPUTPORT_NOT_ENABLE;
                        }
                        if (pMVar3->s32BatchProcBeginCnt == 0)
                        {
                            MVar6 = MI_DISP_COMMON_DisableInputPort(pstDevRes,(MI_DISP_IMPL_InputChnRes_t *)pstChnRes);
                            DBG_EXIT_OK(2806, "");
                        }
                        else
                        {
                            MVar6 = _MI_DISP_IMPL_BatchEntry((MI_DISP_IMPL_InputChnRes_t *)pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_DISABLE);
                            if (MVar6 != 0)
                                return MVar6;
                            MVar6 = 0;
                            DBG_EXIT_OK(2801, "");
                        }
                        return MVar6;
                    }
                    break;
                }
            }
        }
        DBG_ERR(2791, "Layer %d Port %d Res is null\n", DispLayer, LayerInputPort);
    }
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_SetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_InputPortAttr_t stInputPortAttr;

    DBG_ENTER(2819, "Layer %d, Port %d, xy(%hu %hu)\n", DispLayer, LayerInputPort, pstDispPos->u16X, pstDispPos->u16Y);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2821, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ATTR(2823, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsMemcpy(&stInputPortAttr, &pstChnRes->stInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    stInputPortAttr.stDispWin.u16X = pstDispPos->u16X;
    stInputPortAttr.stDispWin.u16Y = pstDispPos->u16Y;
    s32Ret = _MI_DISP_IMPL_CheckInputPortParam(pstLayerRes, pstChnRes, &stInputPortAttr);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->stInputPortAttr.stDispWin.u16X = pstDispPos->u16X;
    pstChnRes->stInputPortAttr.stDispWin.u16Y = pstDispPos->u16Y;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    if (MI_DISP_COMMON_CheckPreStreamStop(pstLayerRes->pstDevRes, pstChnRes) == MI_SUCCESS)
    {
        pstLayerRes->pstDevRes->pstSyncInputChnRes = pstChnRes;
        g_mi_sys_internal_apis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    }
    DBG_EXIT_OK(2844, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2857, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2859, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(2861, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstDispPos->u16X = pstChnRes->stInputPortAttr.stDispWin.u16X;
    pstDispPos->u16Y = pstChnRes->stInputPortAttr.stDispWin.u16Y;
    CamOsTsemUp(&pstChnRes->stChnResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_PauseInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2878, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2880, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(2882, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_PAUSE;
    MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(2889, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ResumeInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2901, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2903, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(2905, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_RESUME;
    MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(2912, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_StepInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(2924, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(2926, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(2928, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_STEP;
    MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(2935, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ShowInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_BOOL MVar1;
    MI_DISP_IMPL_LayerRes_t *pMVar3;
    MI_DISP_IMPL_LayerRes_t *pMVar4;
    MI_S32 MVar5;
    struct CamOsListHead_t *pCVar6;
    struct CamOsListHead_t **pstChnRes;

    DBG_ENTER(2947, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pMVar3 = MI_DISP_COMMON_GetLayerRes(DispLayer);
    if ((pMVar3 == NULL) || (pMVar3->pVideoLayerObj == NULL))
    {
        DBG_ERR(2949, "LayerRes is null\n");
    }
    else
    {
        if (pMVar3->pstDevRes == NULL)
        {
            DBG_ERR(2949, "Layer %d no bind dev\n", pMVar3->u32LayerId);
            return MI_ERR_DISP_LAYER_NOT_BIND;
        }
        if (pMVar3->s32EnableCnt == 0)
        {
            DBG_ERR(2949, "Layer %d is disabled\n", pMVar3->u32LayerId);
            return MI_ERR_DISP_LAYER_NOT_ENABLE;
        }
        MVar1 = MI_DISP_COMMON_IsValidLayerId(DispLayer);
        if ((MVar1 != 0) && (pMVar4 = MI_DISP_COMMON_GetLayerRes(DispLayer), pMVar4 != NULL))
        {
            for (pCVar6 = pMVar4->stLayerChnRefer.pNext; pstChnRes = &pCVar6[-1].pPrev, pCVar6 != &pMVar4->stLayerChnRefer; pCVar6 = pCVar6->pNext)
            {
                if (*(u8 *)((int)&pCVar6[1].pPrev + 2) == LayerInputPort)
                {
                    if ((pstChnRes != NULL) && (*pstChnRes != NULL))
                    {
                        if (-1 < (int)pCVar6[2].pNext << 3)
                        {
                            DBG_ERR(2951, "Layer %d Port %d is disabled\n", DispLayer, LayerInputPort);
                            return MI_ERR_DISP_INPUTPORT_NOT_ENABLE;
                        }
                        if (pMVar3->s32BatchProcBeginCnt == 0)
                        {
                            CamOsTsemDown((void **)&pCVar6[0xd].pPrev);
                            pCVar6[7].pNext = (struct CamOsListHead_t *)0x5;
                            MI_DISP_COMMON_PortStatusToChnStatus(E_MI_LAYER_INPUTPORT_STATUS_SHOW,(MI_DISP_IMPL_InputChnRes_t *)pstChnRes);
                            DRV_DISP_IF_InputPortEnable(*pstChnRes,1);
                            _MI_DISP_IMPL_SetRegFlipConfigRiu(pMVar3->pstDevRes);
                            CamOsTsemUp((void **)&pCVar6[0xd].pPrev);
                            DBG_EXIT_OK(2971, "");
                        }
                        else
                        {
                            MVar5 = _MI_DISP_IMPL_BatchEntry((MI_DISP_IMPL_InputChnRes_t *)pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_SHOW);
                            if (MVar5 != 0)
                                return MVar5;
                            DBG_EXIT_OK(2961, "");
                        }
                        return 0;
                    }
                    break;
                }
            }
        }
        DBG_ERR(2951, "Layer %d Port %d Res is null\n", DispLayer, LayerInputPort);
    }
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_HideInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_BOOL MVar1;
    MI_DISP_IMPL_LayerRes_t *pMVar3;
    MI_DISP_IMPL_LayerRes_t *pMVar4;
    MI_S32 MVar5;
    struct CamOsListHead_t *pCVar6;
    struct CamOsListHead_t **pstChnRes;

    DBG_ENTER(2983, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pMVar3 = MI_DISP_COMMON_GetLayerRes(DispLayer);
    if ((pMVar3 == NULL) || (pMVar3->pVideoLayerObj == NULL))
    {
        DBG_ERR(2985, "LayerRes is null\n");
    }
    else
    {
        if (pMVar3->pstDevRes == NULL)
        {
            DBG_ERR(2985, "Layer %d no bind dev\n", pMVar3->u32LayerId);
            return MI_ERR_DISP_LAYER_NOT_BIND;
        }
        if (pMVar3->s32EnableCnt == 0)
        {
            DBG_ERR(2985, "Layer %d is disabled\n", pMVar3->u32LayerId);
            return MI_ERR_DISP_LAYER_NOT_ENABLE;
        }
        MVar1 = MI_DISP_COMMON_IsValidLayerId(DispLayer);
        if ((MVar1 != 0) && (pMVar4 = MI_DISP_COMMON_GetLayerRes(DispLayer), pMVar4 != NULL))
        {
            for (pCVar6 = pMVar4->stLayerChnRefer.pNext; pstChnRes = &pCVar6[-1].pPrev, pCVar6 != &pMVar4->stLayerChnRefer; pCVar6 = pCVar6->pNext)
            {
                if (*(u8 *)((int)&pCVar6[1].pPrev + 2) == LayerInputPort)
                {
                    if ((pstChnRes != NULL) && (*pstChnRes != NULL))
                    {
                        if (-1 < (int)pCVar6[2].pNext << 3)
                        {
                            DBG_ERR(2987, "Layer %d Port %d is disabled\n", DispLayer, LayerInputPort);
                            return MI_ERR_DISP_INPUTPORT_NOT_ENABLE;
                        }
                        if (pMVar3->s32BatchProcBeginCnt == 0)
                        {
                            CamOsTsemDown((void **)&pCVar6[0xd].pPrev);
                            DRV_DISP_IF_InputPortEnable(*pstChnRes,0);
                            pCVar6[7].pNext = (struct CamOsListHead_t *)0x6;
                            MI_DISP_COMMON_PortStatusToChnStatus(E_MI_LAYER_INPUTPORT_STATUS_HIDE,(MI_DISP_IMPL_InputChnRes_t *)pstChnRes);
                            _MI_DISP_IMPL_SetRegFlipConfigRiu(pMVar3->pstDevRes);
                            CamOsTsemUp((void **)&pCVar6[0xd].pPrev);
                            DBG_EXIT_OK(3007, "");
                        }
                        else
                        {
                            MVar5 = _MI_DISP_IMPL_BatchEntry((MI_DISP_IMPL_InputChnRes_t *)pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_HIDE);
                            if (MVar5 != 0)
                                return MVar5;
                            DBG_EXIT_OK(2997, "");
                        }
                        return 0;
                    }
                    break;
                }
            }
        }
        DBG_ERR(2987, "Layer %d Port %d Res is null\n", DispLayer, LayerInputPort);
    }
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_ClearInputPortBuffer(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_BOOL bClrAll)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(3020, "Layer %d, Port %d, bClrAll: %d\n", DispLayer, LayerInputPort, bClrAll);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3022, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstDevRes = pstLayerRes->pstDevRes;
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(3025, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    if (bClrAll)
    {
        s32Ret = MI_DISP_COMMON_DisableInputPort(pstDevRes, pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        s32Ret = MI_DISP_COMMON_EnableInputPort(pstDevRes, pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
    }
    DBG_EXIT_OK(3041, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortSyncMode(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_SyncMode_e eMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(3054, "Layer %d, Port %d, eMode: %d\n", DispLayer, LayerInputPort, eMode);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3056, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(3058, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    if (eMode != E_MI_DISP_SYNC_MODE_CHECK_PTS && eMode != E_MI_DISP_SYNC_MODE_FREE_RUN)
    {
        DBG_ERR(3061, "out of range. mode: %d\n", eMode);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eSyncMode = eMode;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(3069, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_QueryInputPortStat(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_QueryChannelStatus_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3082, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3084, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(3086, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstStatus->bEnable = (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE) ? TRUE : FALSE;
    pstStatus->eStatus = pstChnRes->eStatus;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(3092, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetZoomInWindow(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_VidWinRect_t *pstCropWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3105, "Layer %d, Port %d, xywh(%hu %hu %hu %hu)\n", DispLayer, LayerInputPort, pstCropWin->u16X, pstCropWin->u16Y,
              pstCropWin->u16Width, pstCropWin->u16Height);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3108, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ATTR(3110, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    s32Ret = _MI_DISP_IMPL_CheckCropParam(pstLayerRes, pstCropWin, &pstChnRes->stInputPortAttr);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    CamOsTsemDown(&pstChnRes->stChnResSem);
    CamOsMemcpy(&pstChnRes->stCropWin, pstCropWin, sizeof(MI_DISP_VidWinRect_t));
    pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_CROP;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    if (MI_DISP_COMMON_CheckPreStreamStop(pstLayerRes->pstDevRes, pstChnRes) == MI_SUCCESS)
    {
        pstLayerRes->pstDevRes->pstSyncInputChnRes = pstChnRes;
        g_mi_sys_internal_apis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    }
    DBG_EXIT_OK(3128, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetCurrentPts(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_U64 *pu64Pts)
{
    MI_BOOL MVar1;
    MI_DISP_IMPL_LayerRes_t *pMVar3;
    struct CamOsListHead_t *pCVar4;
    struct CamOsListHead_t *pCVar5;
    struct CamOsListHead_t *pCVar6;

    MVar1 = MI_DISP_COMMON_IsValidLayerId(DispLayer);
    if ((MVar1 != 0) && (pMVar3 = MI_DISP_COMMON_GetLayerRes(DispLayer), pMVar3 != NULL))
    {
        for (pCVar6 = pMVar3->stLayerChnRefer.pNext; pCVar6 != &pMVar3->stLayerChnRefer; pCVar6 = pCVar6->pNext)
        {
            if (*(u8 *)((int)&pCVar6[1].pPrev + 2) == LayerInputPort)
            {
                if ((&pCVar6[-1].pPrev != NULL) && (pCVar6[-1].pPrev != NULL))
                {
                    if (-1 < (int)pCVar6[2].pNext << 3)
                    {
                        DBG_ERR(3139, "Layer %d Port %d is disabled\n", DispLayer, LayerInputPort);
                        return MI_ERR_DISP_INPUTPORT_NOT_ENABLE;
                    }
                    if ((pCVar6[0xd].pNext != NULL) && (pCVar6[0xd].pNext[1].pPrev != NULL))
                    {
                        CamOsTsemDown((void **)&pCVar6[0xd].pPrev);
                        pCVar4 = pCVar6[0xd].pNext[1].pPrev;
                        pCVar5 = pCVar4->pPrev;
                        *(struct CamOsListHead_t **)pu64Pts = pCVar4->pNext;
                        *(struct CamOsListHead_t **)((int)pu64Pts + 4) = pCVar5;
                        CamOsTsemUp((void **)&pCVar6[0xd].pPrev);
                        return 0;
                    }
                    DBG_ERR(3142, "No task\n");
                    return MI_ERR_DISP_FAILED;
                }
                break;
            }
        }
    }
    DBG_ERR(3139, "Layer %d Port %d Res is null\n", DispLayer, LayerInputPort);
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_GetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}

MI_S32 MI_DISP_IMPL_SetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    return MI_DISP_IMPL_GetVgaParam(DispDev, pstVgaParam);
}


MI_S32 MI_DISP_IMPL_GetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    return MI_DISP_IMPL_GetVgaParam(DispDev, (MI_DISP_VgaParam_t *)pstHdmiParam);
}


MI_S32 MI_DISP_IMPL_SetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    return MI_DISP_IMPL_GetVgaParam(DispDev, (MI_DISP_VgaParam_t *)pstHdmiParam);
}


MI_S32 MI_DISP_IMPL_GetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    return MI_DISP_IMPL_GetVgaParam(DispDev, (MI_DISP_VgaParam_t *)pstCvbsParam);
}


MI_S32 MI_DISP_IMPL_SetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    return MI_DISP_IMPL_GetVgaParam(DispDev, (MI_DISP_VgaParam_t *)pstCvbsParam);
}


MI_S32 MI_DISP_IMPL_GetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_U8 MVar1;
    MI_DISP_IMPL_DevRes_t *pMVar4;

    DBG_ENTER(3363, "Dev %d\n", DispDev);
    if ((DispDev < 0) || (g_stDispModRes.stCapabilityCfg.u32DeviceCnt <= (u32)DispDev))
    {
        DBG_ERR(3364, "Invalid Dev:%d\n", DispDev);
    }
    else
    {
        pMVar4 = g_stDispModRes.apstDevRes[DispDev];
        if ((pMVar4 != NULL) && (pMVar4->pDispDevObj != NULL))
        {
            if (pMVar4->u32Interface == 0)
            {
                DBG_ERR(3365, "Dev %d PubAttr not set\n", DispDev);
            }
            else
            {
                if ((pMVar4->u32Interface & 0x1ffe58) != 0)
                {
                    MVar1 = DRV_DISP_IF_DeviceGetLcdParam(pMVar4->pDispDevObj,pstLcdParam);
                    if (MVar1 != 0)
                    {
                        DBG_EXIT_OK(3373, "");
                        return 0;
                    }
                    return 0x1f;
                }
                DBG_ERR(3366, "dev%d interface is\'t match\n", DispDev);
            }
            return MI_ERR_DISP_NOT_PERMIT;
        }
    }
    DBG_ERR(3365, "DevRes %d is null\n", DispDev);
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_SetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_U8 MVar1;
    MI_U32 v7;
    MI_U32 v6;
    MI_U32 v5;
    MI_U32 v4;
    MI_DISP_CscMatrix_e v3;
    MI_DISP_Interface_e MVar4;
    MI_DISP_IMPL_DevRes_t *pMVar5;

    v7 = pstLcdParam->stCsc.u32Saturation;
    v6 = pstLcdParam->stCsc.u32Luma;
    v5 = pstLcdParam->stCsc.u32Hue;
    v4 = pstLcdParam->stCsc.u32Contrast;
    v3 = pstLcdParam->stCsc.eCscMatrix;
    DBG_ENTER(3385, "Dev %d CscMatrix %d, Contrast %d, Hue %d, Luma %d, Saturation %d\n", DispDev, v3, v4, v5, v6, v7);
    if ((DispDev < 0) || (g_stDispModRes.stCapabilityCfg.u32DeviceCnt <= (u32)DispDev))
    {
        DBG_ERR(3388, "Invalid Dev:%d\n", DispDev);
    }
    else
    {
        pMVar5 = g_stDispModRes.apstDevRes[DispDev];
        if ((pMVar5 != NULL) && (pMVar5->pDispDevObj != NULL))
        {
            if (pMVar5->u32Interface == 0)
            {
                DBG_ERR(3389, "Dev %d PubAttr not set\n", DispDev);
            }
            else
            {
                if ((pMVar5->u32Interface & 0x1ffe58) != 0)
                {
                    if ((((pstLcdParam->stCsc.u32Contrast < 0x65) && (pstLcdParam->stCsc.u32Hue < 0x65)) && (pstLcdParam->stCsc.u32Saturation < 0x65)) && ((pstLcdParam->stCsc.u32Luma < 0x65 && (pstLcdParam->u32Sharpness < 0x101))))
                    {
                        MVar1 = DRV_DISP_IF_DeviceSetLcdParam(pMVar5->pDispDevObj,pstLcdParam);
                        if (MVar1 != 0)
                        {
                            MVar4 = pMVar5->stPubAttr.eIntfType;
                            CamOsMemcpy(pMVar5->astCscParam + MVar4,pstLcdParam,0x14);
                            pMVar5->au32Sharpness[MVar4] = pstLcdParam->u32Sharpness;
                            DBG_EXIT_OK(3409, "");
                            return 0;
                        }
                    }
                    else
                        DBG_ERR(3396, "param out of scope\n");
                    return MI_ERR_DISP_FAILED;
                }
                DBG_ERR(3390, "dev%d interface is\'t match\n", DispDev);
            }
            return MI_ERR_DISP_NOT_PERMIT;
        }
    }
    DBG_ERR(3389, "DevRes %d is null\n", DispDev);
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_DeviceGetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(3420, "Dev %d\n", DispDev);
    pstDevRes = MI_DISP_GET_DEV_RES(3421, DispDev);
    MI_DISP_CHECK_DEV_RES(3422, pstDevRes, DispDev, s32Ret, EXIT);
    CamOsMemcpy(pstColorTempInfo, &pstDevRes->stColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    DBG_EXIT_OK(3426, "BGR offset(%hu,%hu,%hu), BGR Color(%hu,%hu,%hu)\n", pstColorTempInfo->u16BlueOffset, pstColorTempInfo->u16GreenOffset,
                pstColorTempInfo->u16RedOffset, pstColorTempInfo->u16BlueColor, pstColorTempInfo->u16GreenColor, pstColorTempInfo->u16RedColor);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceSetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(3438, "Dev %d, BGR offset(%hu,%hu,%hu), BGR Color(%hu,%hu,%hu)\n", DispDev, pstColorTempInfo->u16BlueOffset,
              pstColorTempInfo->u16GreenOffset, pstColorTempInfo->u16RedOffset, pstColorTempInfo->u16BlueColor,
              pstColorTempInfo->u16GreenColor, pstColorTempInfo->u16RedColor);
    pstDevRes = MI_DISP_GET_DEV_RES(3441, DispDev);
    MI_DISP_CHECK_DEV_RES(3442, pstDevRes, DispDev, s32Ret, EXIT);
    if (!DRV_DISP_IF_DeviceSetColortemp(pstDevRes->pDispDevObj, pstColorTempInfo))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    CamOsMemcpy(&pstDevRes->stColorTempInfo, pstColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    DBG_EXIT_OK(3450, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceSetGammaParam(MI_DISP_DEV DispDev, MI_DISP_GammaParam_t *pstGammaParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U8 *pu8ColorR = NULL;
    MI_U8 *pu8ColorG = NULL;
    MI_U8 *pu8ColorB = NULL;
    MI_DISP_GammaParam_t stGammaInfo;

    DBG_ENTER(3465, "Dev %d\n", DispDev);
    if (pstGammaParam->u16EntryNum == 0)
    {
        DBG_ERR(3468, "EntryNum == 0!!!\n");
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstDevRes = MI_DISP_GET_DEV_RES(3472, DispDev);
    MI_DISP_CHECK_DEV_RES(3473, pstDevRes, DispDev, s32Ret, EXIT);
    pu8ColorR = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    pu8ColorG = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    pu8ColorB = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    CamOsMemset(&stGammaInfo, 0, sizeof(MI_DISP_GammaParam_t));
    if (pu8ColorR && pu8ColorG && pu8ColorB)
    {
        CamOsCopyFromUpperLayer(pu8ColorR, pstGammaParam->pu8ColorR, pstGammaParam->u16EntryNum);
        CamOsCopyFromUpperLayer(pu8ColorG, pstGammaParam->pu8ColorG, pstGammaParam->u16EntryNum);
        CamOsCopyFromUpperLayer(pu8ColorB, pstGammaParam->pu8ColorB, pstGammaParam->u16EntryNum);
        DBG_INFO(3484, "ColorR[0x%x]::GammaColorRAddr[0x%llx]::GammaColorRLen[%d]\n", *pu8ColorR, pstGammaParam->pu8ColorR,
                 pstGammaParam->u16EntryNum);
        DBG_INFO(3486, "ColorG[0x%x]::GammaColorGAddr[0x%llx]::GammaColorGLen[%d]\n", *pu8ColorG, pstGammaParam->pu8ColorG,
                 pstGammaParam->u16EntryNum);
        DBG_INFO(3488, "ColorB[0x%x]::GammaColorBAddr[0x%llx]::GammaColorBLen[%d]\n", *pu8ColorB, pstGammaParam->pu8ColorB,
                 pstGammaParam->u16EntryNum);
        stGammaInfo.u16EntryNum = pstGammaParam->u16EntryNum;
        stGammaInfo.bEn = pstGammaParam->bEn;
        stGammaInfo.pu8ColorR = pu8ColorR;
        stGammaInfo.pu8ColorG = pu8ColorG;
        stGammaInfo.pu8ColorB = pu8ColorB;
    }
    else
    {
        DBG_ERR(3500, "copy colorR/G/B from user failed\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    if (DRV_DISP_IF_DeviceSetGammaParam(pstDevRes->pDispDevObj, &stGammaInfo) != TRUE)
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    CamOsMemcpy(&pstDevRes->stGammaParam, pstGammaParam, sizeof(MI_DISP_GammaParam_t));
    DBG_EXIT_OK(3509, "");
EXIT:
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

MI_S32 MI_DISP_IMPL_SetPowerConfig(MI_DISP_DEV DispDev, MI_DISP_PowerConfig_t *pstPowerConfig)
{
    MI_U8 MVar1;
    MI_DISP_IMPL_DevRes_t *pMVar3;
    MI_DISP_IMPL_MhalPnlPowerConfig_t stPowerCfg;

    DBG_ENTER(3533, "Dev %d, bEn: %d\n", DispDev, (u32)pstPowerConfig->bEnable);
    if ((DispDev < 0) || (g_stDispModRes.stCapabilityCfg.u32DeviceCnt <= (u32)DispDev))
    {
        DBG_ERR(3534, "Invalid Dev:%d\n", DispDev);
    }
    else
    {
        pMVar3 = g_stDispModRes.apstDevRes[DispDev];
        if ((pMVar3 != NULL) && (pMVar3->pDispDevObj != NULL))
        {
            if (pMVar3->u32Interface == 0)
            {
                DBG_ERR(3535, "Dev %d PubAttr not set\n", DispDev);
                return MI_ERR_DISP_NOT_PERMIT;
            }
            CamOsMemset(&stPowerCfg,0,1);
            stPowerCfg.bEn = pstPowerConfig->bEnable;
            MVar1 = DRV_DISP_IF_SetPnlPowerConfig(pMVar3->pDispDevObj,&stPowerCfg);
            if (MVar1 != 0)
            {
                DBG_EXIT_OK(3545, "");
                return 0;
            }
            return MI_ERR_DISP_FAILED;
        }
    }
    DBG_ERR(3535, "DevRes %d is null\n", DispDev);
    return MI_ERR_DISP_ILLEGAL_PARAM;
}

MI_S32 MI_DISP_IMPL_WriteMipiDsiCmd(MI_DISP_DEV DispDev, MI_DISP_WriteMipiDsiCmd_t *pstWriteMipiDsiCmd)
{
    return MI_DISP_IMPL_GetVgaParam(DispDev, (MI_DISP_VgaParam_t *)pstWriteMipiDsiCmd);
}


MI_S32 MI_DISP_IMPL_ReadMipiDsiCmd(MI_DISP_DEV DispDev, MI_DISP_ReadMipiDsiCmd_t *pstReadMipiDsiCmd)
{
    return MI_DISP_IMPL_GetVgaParam(DispDev, (MI_DISP_VgaParam_t *)pstReadMipiDsiCmd);
}

