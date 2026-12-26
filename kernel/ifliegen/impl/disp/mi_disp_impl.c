#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_util_bitmap.h"
#include "disp_macros.h"
#include "drv_disp_debug.h"
#include "drv_disp_if.h"
#include "drv_disp_irq.h"
#include "mhal_cmdq.h"
#include "mi_common_cjson.h"
#include "mi_common_datatype.h"
#include "mi_device.h"
#include "mi_disp_common.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_macros.h"
#include "mi_disp_modparam.h"
#include "mi_disp_pass.h"
#include "mi_disp_platform.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_wbc_impl.h"

cJSON *MI_COMMON_CJSON_GetCustomerCjson(const char *path);

MI_DISP_IMPL_ModRes_t g_stDispModRes;
MI_DISP_IMPL_MhalMemAllocConfig_t g_stDispHalAlloc;
static CamOsTsem_t g_miDispInit;
MI_DISP_IMPL_ModRefOpsParam_t *gp_pstDispModRefOpsParam = NULL;
static MI_DISP_COMMON_ParamInfo_t g_stParamInfo;
static const char *g_aszPnlNameList[] = {"m_pnlList", "m_hdmiList", "m_btList", "m_mipidsiList", "m_lvdsList"};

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
    MI_U32 u32LayerId = 0xFF;

    if (u8DevId == 0)
    {
        if (u32LayerType == E_MI_DISP_VIDEOLAYER_SINGLEWIN)
        {
            u32LayerId = 0;
        }
        else if (u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
        {
            u32LayerId = 10;
        }
    }
    DBG_INFO(184, "u32LayerId: %u\n", u32LayerId);
    return u32LayerId;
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
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapability =
        MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg, u32LayerId);

    if (pstLayerCapability)
    {
        return pstLayerCapability->u32DefaultPriority;
    }
    CamOsPrintf("\x1b[1;31m%s %d, Null LayerCapability\n\x1b[m", __FUNCTION__, 224);
    return 0;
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
    DBG_INFO(249, "u32DeviceCnt: %u\n", pstCapabilityCfg->u32DeviceCnt);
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
                DBG_INFO(264, "layer type: %d,  cnt: %d\n", j, au32LayerTpyeCnt[j]);
            }
            if (astVidLayerCapCfg[j].u32LayerTypeHwCnt)
            {
                pstCapabilityCfg->u32LayerCnt++;
            }
            if (astVidLayerCapCfg[j].u32InputPortHwCnt && (j == E_MI_DISP_VIDEOLAYER_SINGLEWIN || j == E_MI_DISP_VIDEOLAYER_MULTIWIN))
            {
                u32TotalInputPortCnt += astVidLayerCapCfg[j].u32InputPortHwCnt;
            }
            DBG_INFO(275, "layer type: %d\n", j);
            DBG_INFO(276, "u8DevId: %u\n", astVidLayerCapCfg[j].u8DevId);
            DBG_INFO(277, "bRotateSupport: %u\n", astVidLayerCapCfg[j].bRotateSupport);
            DBG_INFO(278, "u32InputPortHwCnt: %u\n", astVidLayerCapCfg[j].u32InputPortHwCnt);
            DBG_INFO(279, "bCompressFmtSupport: %u\n", astVidLayerCapCfg[j].bCompressFmtSupport);
            DBG_INFO(280, "u32InputPortPitchAlignment: %u\n", astVidLayerCapCfg[j].u32InputPortPitchAlignment);
            DBG_INFO(281, "u32RotateHeightAlighment: %u\n", astVidLayerCapCfg[j].u32RotateHeightAlighment);
            DBG_INFO(282, "u32LayerTypeHwCnt: %u\n", astVidLayerCapCfg[j].u32LayerTypeHwCnt);
            DBG_INFO(283, "----------\n");
        }
    }
    DBG_INFO(286, "u32LayerCnt: %u\n", pstCapabilityCfg->u32LayerCnt);
    DBG_INFO(287, "u32TotalInputPortCnt: %u\n", u32TotalInputPortCnt);
    DRV_DISP_IF_DmaGetHwCount(&pstCapabilityCfg->u32WbcDeviceCnt);
    DBG_INFO(291, "u32WbcDeviceCnt: %u\n", pstCapabilityCfg->u32WbcDeviceCnt);
    s32Size = sizeof(MI_DISP_IMPL_DevCapability_t) * pstCapabilityCfg->u32DeviceCnt
              + sizeof(MI_DISP_IMPL_LayerCapability_t) * pstCapabilityCfg->u32LayerCnt
              + sizeof(MI_DISP_IMPL_WbcCapabiliyt_t) * pstCapabilityCfg->u32WbcDeviceCnt
              + sizeof(MI_DISP_IMPL_PortCapability_t) * u32TotalInputPortCnt;
    pBase = CamOsMemAlloc(s32Size);
    MI_DISP_BUG_ON(300, pBase == NULL);
    CamOsMemset(pBase, 0, s32Size);
    s32Offset = 0;
    pstCapabilityCfg->astDevCapability = (MI_DISP_IMPL_DevCapability_t *)(pBase + s32Offset);
    s32Offset += sizeof(MI_DISP_IMPL_DevCapability_t) * pstCapabilityCfg->u32DeviceCnt;
    pstCapabilityCfg->astLayerCapability = (MI_DISP_IMPL_LayerCapability_t *)(pBase + s32Offset);
    s32Offset += sizeof(MI_DISP_IMPL_LayerCapability_t) * pstCapabilityCfg->u32LayerCnt;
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
            DBG_INFO(317, "DevId: %d, LayerType: %d, BindLayerTypeCnt: %d\n", i, j, pstDevCapability->au32BindLayerTypeCnt[j]);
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
                DBG_INFO(352, "u32LayerId: %d\n", pstLayerCapability->u32LayerId);
                DBG_INFO(353, "u32LayerType: %d\n", pstLayerCapability->u32LayerType);
                DBG_INFO(354, "u32DefaultPriority: %d\n", pstLayerCapability->u32DefaultPriority);
                DBG_INFO(355, "u32PortCnt: %d\n", pstLayerCapability->u32PortCnt);
                DBG_INFO(356, "bRotateSupport: %d\n", pstLayerCapability->bRotateSupport);
                DBG_INFO(357, "bCompressFmtSupport: %d\n", pstLayerCapability->bCompressFmtSupport);
                DBG_INFO(358, "u32InputPortPitchAlignment: %d\n", pstLayerCapability->u32InputPortPitchAlignment);
                DBG_INFO(359, "u32RotateHeightAlighment: %d\n", pstLayerCapability->u32RotateHeightAlighment);
                DBG_INFO(360, "u32RotateStrideAlighment: %d\n", pstLayerCapability->u32RotateStrideAlighment);
                for (l = 0; l < E_MI_SYS_COMPRESS_MODE_BUTT; l++)
                {
                    if (pstLayerCapability->abCompressModeSupport[l])
                    {
                        DBG_INFO(366, "CompressMode: %s support\n", MI_DISP_COMPRESS_MODE_NAME(l));
                    }
                }
                DBG_INFO(369, "-------------\n");
            }
        }
        pstDevCapability->u32PqType = stDevCapCfg.ePqType;
        pstDevCapability->bWdmaSupport = stDevCapCfg.bWdmaSupport;
        DBG_INFO(374, "DevId: %d, u32MaxSupportPortCnt: %d, \n", i, pstDevCapability->u32MaxSupportPortCnt);
        DBG_INFO(375, "ePqType: %d, bWdmaSupport: %d\n", pstDevCapability->u32PqType, pstDevCapability->bWdmaSupport);
        DBG_INFO(376, "-------------\n");
    }
    s32Offset = sizeof(MI_DISP_IMPL_DevCapability_t) * pstCapabilityCfg->u32DeviceCnt
                + sizeof(MI_DISP_IMPL_LayerCapability_t) * pstCapabilityCfg->u32LayerCnt;
    pstCapabilityCfg->astWbcCapabiliyt = (MI_DISP_IMPL_WbcCapabiliyt_t *)(pBase + s32Offset);
    for (i = 0; i < pstCapabilityCfg->u32WbcDeviceCnt; i++)
    {
        CamOsMemset(&stDmaCapCfg, 0, sizeof(MI_DISP_IMPL_MhalDmaCapabiliytConfig_t));
        DRV_DISP_IF_DmaGetCapabilityConfig(i, &stDmaCapCfg);
        pstWbcCapabiliyt = &pstCapabilityCfg->astWbcCapabiliyt[i];
        pstWbcCapabiliyt->bCompressSupport = stDmaCapCfg.bCompressSupport;
        DBG_INFO(392, "u32WbcId: %d\n", i);
        DBG_INFO(393, "bCompressSupport: %d\n", pstWbcCapabiliyt->bCompressSupport);
        for (j = 0; j < E_MI_SYS_COMPRESS_MODE_BUTT; j++)
        {
            pstWbcCapabiliyt->abCompressModeSupport[j] = stDmaCapCfg.bSupportCompress[j];
            if (pstWbcCapabiliyt->abCompressModeSupport[j])
            {
                DBG_INFO(399, "CompressMode: %s support\n", MI_DISP_COMPRESS_MODE_NAME(j));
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
        DBG_INFO(415, "Interface: %s u32HwCount: %d\n", MI_DISP_INTERFACE_NAME(i), pstInterfaceCapability->u32HwCount);
        for (j = 0; j < E_MI_DISP_OUTPUT_MAX; j++)
        {
            pstInterfaceCapability->abSupportTiming[j] =
                (j == E_MI_DISP_OUTPUT_480i60 || j == E_MI_DISP_OUTPUT_576i50) ? FALSE : stInterfaceCapCfg.bSupportTiming[j];
        }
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

static MI_S32 _MI_DISP_IMPL_CheckPubAttr(MI_DISP_DEV DispDev, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U32 i;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_InterfaceCapability_t *pastInterfaceCapability = pstCapabilityCfg->astInterfaceCapability;
    MI_U32 u32IntfSupportCnt;
    MI_U32 u32CurUsedIntfCnt = 0;
    MI_U32 u32IntfType = pstPubAttr->eIntfType;
    MI_U32 u32IntfTiming = pstPubAttr->eIntfSync;

    if (u32IntfType >= E_MI_DISP_INTF_MAX || u32IntfTiming >= E_MI_DISP_OUTPUT_MAX)
    {
        DBG_ERR(531, "out of range.Intf: %d, Timing: %d\n", u32IntfType, u32IntfTiming);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (!pastInterfaceCapability[u32IntfType].abSupportTiming[u32IntfTiming])
    {
        DBG_ERR(538, "Not support. Intf: %d Timing: %d\n", u32IntfType, u32IntfTiming);
        s32Ret = MI_ERR_DISP_NOT_SUPPORT;
        goto EXIT;
    }
    pstDevRes = MI_DISP_GET_DEV_RES(543, DispDev);
    if (pstDevRes == NULL)
    {
        u32IntfSupportCnt = pastInterfaceCapability[u32IntfType].u32HwCount;
        for (i = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
        {
            pstDevRes = MI_DISP_GET_DEV_RES(549, i);
            if (pstDevRes && (pstDevRes->u32Interface & (1 << u32IntfType)))
            {
                u32CurUsedIntfCnt++;
            }
        }
        if (u32CurUsedIntfCnt >= u32IntfSupportCnt)
        {
            DBG_ERR(557, "Intf: %d, Used: %d, Max: %d\n", u32IntfType, u32CurUsedIntfCnt, u32IntfSupportCnt);
            s32Ret = MI_ERR_DISP_NOT_SUPPORT;
            goto EXIT;
        }
    }
EXIT:
    return s32Ret;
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
        DBG_ERR(591, "dev%d can not bind layer%d\n", u8DevId, u32LayerId);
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
            DBG_ERR(607, "layer %d %d must bind same dev\n", u32MopgLayerId, u32MopsLayerId);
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
        DBG_ERR(655, "convert fail\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    if (pstLayerAttr->stVidLayerSize.u16Width == 0 || pstLayerAttr->stVidLayerSize.u16Height == 0)
    {
        DBG_ERR(661, "layer size is 0\n");
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstLayerAttr->stVidLayerDispWin.u16Width == 0 || pstLayerAttr->stVidLayerDispWin.u16Height == 0)
    {
        DBG_ERR(667, "layer disp win size is 0\n");
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstLayerAttr->stVidLayerSize.u16Width > u16TimingWidth || pstLayerAttr->stVidLayerSize.u16Height > u16TimingHeight)
    {
        DBG_ERR(674, "layer size must <= timing\nlayer wh(%hu %hu), timing wh(%hu %hu)\n", pstLayerAttr->stVidLayerSize.u16Width,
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
        DBG_ERR(689, "layer disp size must <= timing\nlayer disp xywh(%hu %hu %hu %hu), timing wh(%hu %hu)\n", u16LayerX, u16LayerY,
                u16LayerWidth, u16LayerHeight, u16TimingWidth, u16TimingHeight);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_CheckRotateParam(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_RotateConfig_t *pstRotateConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 i;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapability;
    MI_DISP_IMPL_DevRes_t *pstDevRes = pstLayerRes->pstDevRes;
    MI_U32 u32LayerId = pstLayerRes->u32LayerId;

    pstLayerCapability = MI_DISP_COMMON_GetLayerCapability(pstCapabilityCfg, u32LayerId);
    if (pstLayerCapability == NULL)
    {
        CamOsPrintf("\x1b[1;31m%s %d, Null LayerCapability\n\x1b[m", __FUNCTION__, 714);
        s32Ret = MI_ERR_DISP_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstRotateConfig->eRotateMode != E_MI_DISP_ROTATE_NONE && !pstLayerCapability->bRotateSupport)
    {
        DBG_ERR(720, "Not support rot\n");
        s32Ret = MI_ERR_DISP_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstRotateConfig->eRotateMode != E_MI_DISP_ROTATE_NONE && pstRotateConfig->eRotateMode != E_MI_DISP_ROTATE_90
        && pstRotateConfig->eRotateMode != E_MI_DISP_ROTATE_270)
    {
        DBG_ERR(729, "Not support.rot mode: %d\n", pstRotateConfig->eRotateMode);
        s32Ret = MI_ERR_DISP_NOT_SUPPORT;
        goto EXIT;
    }
    for (i = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
    {
        MI_DISP_IMPL_DevRes_t *pstDevResPos = MI_DISP_GET_DEV_RES(736, i);

        if (pstDevResPos && pstDevResPos != pstDevRes && pstDevResPos->stSramInfo.bNeedSram)
        {
            DBG_ERR(739, "only one dev support rotate\n");
            s32Ret = MI_ERR_DISP_NOT_SUPPORT;
            goto EXIT;
        }
    }
EXIT:
    return s32Ret;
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
        DBG_ERR(764, "rect1 xywh(%hu,%hu,%hu,%hu)\n", pstInputPortAttr1->stDispWin.u16X, pstInputPortAttr1->stDispWin.u16Y,
                pstInputPortAttr1->stDispWin.u16Width, pstInputPortAttr1->stDispWin.u16Height);
        DBG_ERR(766, "rect2 xywh(%hu,%hu,%hu,%hu)\n", pstInputPortAttr2->stDispWin.u16X, pstInputPortAttr2->stDispWin.u16Y,
                pstInputPortAttr2->stDispWin.u16Width, pstInputPortAttr2->stDispWin.u16Height);
        bRet = TRUE;
    }
    return bRet;
}

static MI_S32 _MI_DISP_IMPL_CheckInputPortParam(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes,
                                                const MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapability;
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapabilityPos;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnResPos;
    MI_DISP_IMPL_InputChnRes_t *pstChnResPosN;
    MI_DISP_IMPL_LayerRes_t *pstLayerResPos;
    MI_DISP_IMPL_LayerRes_t *pstLayerResPosN;
    MI_U16 u16TimingWidth = 0;
    MI_U16 u16TimingHeight = 0;
    MI_U32 u32LayerType = MI_DISP_COMMON_GetVideoLayerType(pstLayerRes->u32LayerId);

    if (u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        goto EXIT;
    }
    pstLayerCapability = MI_DISP_COMMON_GetLayerCapability(pstCapabilityCfg, pstLayerRes->u32LayerId);
    if (pstLayerCapability == NULL)
    {
        CamOsPrintf("\x1b[1;31m%s %d, Null LayerCapability\n\x1b[m", __FUNCTION__, 798);
        s32Ret = MI_ERR_DISP_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstInputPortAttr->eDecompressMode >= E_MI_SYS_COMPRESS_MODE_BUTT)
    {
        DBG_ERR(805, "out of range. ComMode: %d\n", pstInputPortAttr->eDecompressMode);
        s32Ret = MI_ERR_DISP_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstInputPortAttr->eDecompressMode != E_MI_SYS_COMPRESS_MODE_NONE
        && (!pstLayerCapability->bCompressFmtSupport || !pstLayerCapability->abCompressModeSupport[pstInputPortAttr->eDecompressMode]))
    {
        DBG_ERR(814, "Not Support.DecompressMode: %d\n", pstInputPortAttr->eDecompressMode);
        s32Ret = MI_ERR_DISP_NOT_SUPPORT;
        goto EXIT;
    }
    MI_DISP_COMMON_ConvertTimingToRes(pstLayerRes->pstDevRes, &u16TimingWidth, &u16TimingHeight);
    if (u16TimingWidth == 0 || u16TimingHeight == 0)
    {
        DBG_ERR(823, "convert fail\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    if (pstInputPortAttr->u16SrcWidth == 0 || pstInputPortAttr->u16SrcHeight == 0)
    {
        DBG_ERR(830, "src size is 0\n");
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstInputPortAttr->stDispWin.u16Width == 0 || pstInputPortAttr->stDispWin.u16Height == 0)
    {
        DBG_ERR(837, "show pos is 0\n");
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstInputPortAttr->stDispWin.u16X + pstInputPortAttr->stDispWin.u16Width > u16TimingWidth
        || pstInputPortAttr->stDispWin.u16Y + pstInputPortAttr->stDispWin.u16Height > u16TimingHeight)
    {
        DBG_ERR(845, "show pos out of timing range\nshow xywh(%hu %hu %hu %hu) timing wh(%hu %hu)\n", pstInputPortAttr->stDispWin.u16X,
                pstInputPortAttr->stDispWin.u16Y, pstInputPortAttr->stDispWin.u16Width, pstInputPortAttr->stDispWin.u16Height,
                u16TimingWidth, u16TimingHeight);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstDevRes = pstLayerRes->pstDevRes;
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstLayerResPos, pstLayerResPosN, &pstDevRes->stBindedLayer, stLayerNode)
    {
        pstLayerCapabilityPos = MI_DISP_COMMON_GetLayerCapability(pstCapabilityCfg, pstLayerRes->u32LayerId);
        if (pstLayerCapabilityPos == NULL)
        {
            CamOsPrintf("\x1b[1;31m%s %d, Null LayerCapabilityPos\n\x1b[m", __FUNCTION__, 860);
            s32Ret = MI_ERR_DISP_NOT_SUPPORT;
            goto EXIT;
        }
        if (pstLayerCapability->u32PortCnt > 1 && pstLayerCapabilityPos->u32PortCnt > 1 && pstLayerResPos->u32LayerId == pstLayerRes->u32LayerId)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnResPos, pstChnResPosN, &pstLayerResPos->stLayerChnRefer, stLayerChnRefer)
            {
                if (((pstChnResPos->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE)
                     || (pstChnResPos->eChnStatusBatch & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
                    && pstChnResPos != pstChnRes)
                {
                    if (_MI_DISP_IMPL_IsOverlap(&pstChnResPos->stInputPortAttr, pstInputPortAttr))
                    {
                        DBG_ERR(875, "show area is overlap\n");
                        s32Ret = MI_ERR_DISP_INPUTPORT_SHOW_AREA_OVERLAP;
                        goto EXIT;
                    }
                }
            }
        }
    }
EXIT:
    return s32Ret;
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
        DBG_ERR(902, "crop size must 2 align\nxywh(%hu,%hu,%hu,%hu)\n", pstCropWin->u16X, pstCropWin->u16Y, pstCropWin->u16Width,
                pstCropWin->u16Height);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstCropWin->u16X + pstCropWin->u16Width > pstInputPortAttr->u16SrcWidth
        || pstCropWin->u16Y + pstCropWin->u16Height > pstInputPortAttr->u16SrcHeight || pstCropWin->u16Width == 0
        || pstCropWin->u16Height == 0)
    {
        DBG_ERR(914, "crop size out of range\nxywh(%hu %hu %hu %hu) src size wh(%hu %hu)\n", pstCropWin->u16X, pstCropWin->u16Y,
                pstCropWin->u16Width, pstCropWin->u16Height, pstInputPortAttr->u16SrcWidth, pstInputPortAttr->u16SrcHeight);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
EXIT:
    return s32Ret;
}

static void _MI_DISP_IMPL_GetPanelAttr(MI_DISP_OutputTiming_e eOutputTiming, MI_DISP_IMPL_MhalPanelConfig_t *pstPanelConfig)
{
    MI_DISP_OutputTiming_e eRes = eOutputTiming;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelParam;
    MI_DISP_Interface_e eIntfType = E_MI_DISP_INTF_HDMI;
    MI_DISP_COMMON_ParamInfo_t *pstParamInfo = &g_stParamInfo;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_InterfaceCapability_t *pastInterfaceCapability = pstCapabilityCfg->astInterfaceCapability;

    if (pastInterfaceCapability[E_MI_DISP_INTF_HDMI].abSupportTiming[eRes] || pastInterfaceCapability[E_MI_DISP_INTF_VGA].abSupportTiming[eRes])
    {
        pstPanelParam = MI_DISP_COMMON_GetPanelInfo(pstParamInfo, eIntfType, eRes);
        if (pstPanelParam)
        {
            CamOsMemcpy(&pstPanelConfig->stPnlUniParamCfg, pstPanelParam, sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t));
            pstPanelConfig->bValid = TRUE;
        }
    }
}

static MI_S32 _MI_DISP_IMPL_SetPanelConfig(void)
{
    MI_DISP_IMPL_MhalPanelConfig_t *pastPanelConfig;
    MI_DISP_IMPL_MhalPanelConfig_t *pstPanelConfig;
    MI_DISP_OutputTiming_e eOutputTiming;

    pastPanelConfig = CamOsMemAlloc(sizeof(MI_DISP_IMPL_MhalPanelConfig_t) * E_MI_DISP_OUTPUT_MAX);
    MI_DISP_BUG_ON(958, pastPanelConfig == NULL);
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
    MI_DISP_COMMON_ParamInfo_t *pstParamInfo = &g_stParamInfo;
    MI_DISP_COMMON_PqInfo_t *pstPqInfo = &pstParamInfo->stPqInfo;

    CamOsMemset(&stMhalPqCfg, 0, sizeof(MI_DISP_IMPL_MhalPqConfig_t));
    if (pstPqInfo->bEnable)
    {
        stMhalPqCfg.u32PqFlags = MI_DISP_PQ_FLAGS_BIN;
        stMhalPqCfg.u32DataSize = pstPqInfo->s32Size;
        stMhalPqCfg.pData = pstPqInfo->pu8Data;
        if (stMhalPqCfg.u32DataSize && stMhalPqCfg.pData)
        {
            DBG_INFO(986, "%px, %d\n", stMhalPqCfg.pData, stMhalPqCfg.u32DataSize);
            DRV_DISP_IF_DeviceSetPqConfig(NULL, &stMhalPqCfg);
        }
    }
}

static void _MI_DISP_IMPL_PqDataDeInit(MI_U8 u8DevId, MI_U32 u32PqFlags)
{
    MI_U32 u32SetSrcId = 0;
    MI_DISP_IMPL_MhalPqConfig_t stMhalPqCfg;
    MI_DISP_COMMON_ParamInfo_t *pstParamInfo = &g_stParamInfo;
    MI_DISP_COMMON_PqInfo_t *pstPqInfo = &pstParamInfo->stPqInfo;
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;

    if (pstPqInfo->bEnable)
    {
        if (u32PqFlags == MI_DISP_PQ_FLAGS_BYPASS)
        {
            MI_DISP_IMPL_DevRes_t *pstDevRes = MI_DISP_GET_DEV_RES(1004, u8DevId);

            if (pstDevRes && pstDevRes->pDispDevObj)
            {
                CamOsMemset(&stMhalPqCfg, 0, sizeof(MI_DISP_IMPL_MhalPqConfig_t));
                stMhalPqCfg.u32PqFlags = u32PqFlags;
                stMhalPqCfg.u32DataSize = sizeof(u32SetSrcId);
                stMhalPqCfg.pData = &u32SetSrcId;
                DRV_DISP_IF_DeviceSetPqConfig(pstDevRes->pDispDevObj, &stMhalPqCfg);
                DBG_INFO(1013, "PQ bypass. DevId: %d\n", u8DevId);
                CamOsMemset(&stRegFlipCfg, 0, sizeof(MI_DISP_IMPL_MhalRegFlipConfig_t));
                stRegFlipCfg.bEnable = TRUE;
                stRegFlipCfg.pCmdqInf = NULL;
                DRV_DISP_IF_SetRegFlipConfig(pstDevRes->pDispDevObj, &stRegFlipCfg);
            }
        }
        else
        {
            CamOsMemset(&stMhalPqCfg, 0, sizeof(MI_DISP_IMPL_MhalPqConfig_t));
            stMhalPqCfg.u32PqFlags = u32PqFlags;
            stMhalPqCfg.u32DataSize = pstPqInfo->s32Size;
            stMhalPqCfg.pData = pstPqInfo->pu8Data;
            DRV_DISP_IF_DeviceSetPqConfig(NULL, &stMhalPqCfg);
            DBG_INFO(1028, "PQ free bin.\n");
        }
    }
}

static MI_S32 _MI_DISP_IMPL_SetMiscCfgInfo(MI_U8 u8DevId)
{
    MI_DISP_IMPL_MhalDeviceConfig_t stDevCfg;
    MI_DISP_COMMON_ParamInfo_t *pstParamInfo = &g_stParamInfo;
    MI_DISP_COMMON_MiscInfo_t *pstMiscCfgInfo = pstParamInfo->apstMiscCfgInfo;

    if (pstParamInfo->s32MiscInfoCnt > 0 && u8DevId < pstParamInfo->s32MiscInfoCnt)
    {
        CamOsMemset(&stDevCfg, 0, sizeof(MI_DISP_IMPL_MhalDeviceConfig_t));
        if (pstMiscCfgInfo[u8DevId].bColorMetrixIdValid)
        {
            stDevCfg.eType |= E_MI_DISP_DEV_CFG_COLORID;
            stDevCfg.u8ColorId = pstMiscCfgInfo[u8DevId].u32ColorMetrixId;
        }
        if (pstMiscCfgInfo[u8DevId].bGopDstIdValid)
        {
            stDevCfg.eType |= E_MI_DISP_DEV_CFG_GOPBLENDID;
            stDevCfg.u8GopBlendId = pstMiscCfgInfo[u8DevId].u32GopDstId;
        }
        if (stDevCfg.eType)
        {
            DBG_INFO(1058, "stDevCfg.eType: %d\n", stDevCfg.eType);
            DBG_INFO(1059, "stDevCfg.u8ColorId: %d\n", stDevCfg.u8ColorId);
            DBG_INFO(1060, "stDevCfg.u8GopBlendId: %d\n", stDevCfg.u8GopBlendId);
            DRV_DISP_IF_SetDeviceConfig(u8DevId, &stDevCfg);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_IMPL_DestroyVideoLayerRes(MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstLayerRes->s32EnableCnt)
    {
        DRV_DISP_IF_VideoLayerEnable(pstLayerRes->pVideoLayerObj, FALSE);
    }
    if (pstLayerRes->pVideoLayerObj)
    {
        if (pstLayerRes->pstDevRes)
        {
            DRV_DISP_IF_VideoLayerUnBind(pstLayerRes->pVideoLayerObj, pstLayerRes->pstDevRes->pDispDevObj);
        }
        DRV_DISP_IF_VideoLayerDestoryInstance(pstLayerRes->pVideoLayerObj);
        pstLayerRes->pVideoLayerObj = NULL;
    }
    CamOsTsemDeinit(&pstLayerRes->stLayerResSem);
    CamOsMemRelease(pstLayerRes);
    return s32Ret;
}

static void _MI_DISP_IMPL_CloseRegion(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    pstDevRes->bCloseRgn = TRUE;
    g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    if (pstDevRes->bCloseRgn)
    {
        DBG_ERR(1098, "Dev %d: the regions were not closed\n", pstDevRes->u8DevId);
        pstDevRes->bCloseRgn = FALSE;
    }
}

static MI_S32 _MI_DISP_IMPL_CleanBatchFuncList(MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfo;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfoNext;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_S32 eFuncType;

    for (eFuncType = 0; eFuncType < E_MI_DISP_IMPL_FUNC_TYPE_MAX; eFuncType++)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
        {
            CAM_OS_LIST_DEL(&pstFuncInfo->stFuncInfoNode);
            CamOsMemRelease(pstFuncInfo);
        }
        CAM_OS_INIT_LIST_HEAD(&pstLayerRes->astFuncInfoHead[eFuncType]);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnRes, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
    {
        pstChnRes->eChnStatusBatch = 0;
    }
    return s32Ret;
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
        g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0, &stInputAlignment);
        g_miSysInternalApis.mi_sys_EnableChannel(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId);
        g_miSysInternalApis.mi_sys_EnableInputPort(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0);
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
    g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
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
    g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_DisableInputPortBatch(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_LayerRes_t *pstLayerRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfo;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfoNext;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_FuncType_e eFuncType = E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_DISABLE;
    MI_DISP_RotateConfig_t stMhalRotateConfig;

    if (CAM_OS_LIST_EMPTY(&pstLayerRes->astFuncInfoHead[eFuncType]))
    {
        return s32Ret;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pstFuncInfo->pstChnRes;
        CamOsTsemDown(&pstChnRes->stChnResSem);
        pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_STOP;
        CamOsTsemUp(&pstChnRes->stChnResSem);
        DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj, FALSE);
        if (pstChnRes->u8PortId == 0 && pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
        {
            CamOsMemset(&stMhalRotateConfig, 0, sizeof(MI_DISP_RotateConfig_t));
            stMhalRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
            DRV_DISP_IF_InputPortRotate(pstChnRes->pInputPortObj, &stMhalRotateConfig);
        }
    }
    g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pstFuncInfo->pstChnRes;
        if (pstChnRes->u8PortId == 0 && pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
        {
            MI_DISP_COMMON_SetChnRotateMode(pstChnRes, E_MI_DISP_ROTATE_NONE);
        }
        g_miSysInternalApis.mi_sys_DisableInputPort(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0, 0);
        g_miSysInternalApis.mi_sys_DisableChannel(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pstFuncInfo->pstChnRes;
        CamOsTsemDown(&pstChnRes->stChnResSem);
        pstChnRes->eChnStatus &= ~(E_MI_DISP_IMPL_CHNSTATUS_ENABLE | E_MI_DISP_IMPL_CHNSTATUS_CROP);
        pstChnRes->eSyncMode = E_MI_DISP_SYNC_MODE_FREE_RUN;
        CamOsMemset(&pstChnRes->stDispCheckBuffInfo, 0, sizeof(MI_DISP_IMPL_CheckBuffInfo_t));
        CamOsTsemUp(&pstChnRes->stChnResSem);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        pstChnRes = (MI_DISP_IMPL_InputChnRes_t *)pstFuncInfo->pstChnRes;
        MI_DISP_COMMON_WaitCleanInputPortTaskDone(pstDevRes, pstChnRes);
    }
    return s32Ret;
}

static void _MI_DISP_IMPL_SetStatusBatch(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_DISP_IMPL_FuncType_e eFuncType)
{
    switch (eFuncType)
    {
        case E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_DISABLE:
        default:
            pstChnRes->eChnStatusBatch &= ~E_MI_DISP_IMPL_CHNSTATUS_ENABLE;
            break;
        case E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_ENABLE:
            pstChnRes->eChnStatusBatch |= E_MI_DISP_IMPL_CHNSTATUS_ENABLE;
            break;
        case E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_HIDE:
            pstChnRes->eChnStatusBatch |= E_MI_DISP_IMPL_CHNSTATUS_HIDE;
            break;
        case E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_SHOW:
            pstChnRes->eChnStatusBatch &= ~E_MI_DISP_IMPL_CHNSTATUS_HIDE;
            break;
    }
}

static MI_S32 _MI_DISP_IMPL_AddBatchEntry(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_DISP_IMPL_FuncType_e eFuncType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfo;
    MI_S32 s32Bit = MI_DISP_COMMON_GetLayerPortCnt(pstChnRes->pstLayerRes->u32LayerId) * eFuncType + pstChnRes->u8PortId;

    if (CAM_OS_TEST_BIT(s32Bit, pstChnRes->pstLayerRes->pBatchBitMap))
    {
        DBG_ERR(1315, "Repeat. Layer %d Port %d Type: %d\n", pstChnRes->pstLayerRes->u32LayerId, pstChnRes->u8PortId, eFuncType);
        s32Ret = MI_ERR_DISP_NOT_PERMIT;
        goto EXIT;
    }
    pstFuncInfo = CamOsMemAlloc(sizeof(MI_DISP_IMPL_FuncInfo_t));
    MI_DISP_BUG_ON(1322, pstFuncInfo == NULL);
    CamOsMemset(pstFuncInfo, 0, sizeof(MI_DISP_IMPL_FuncInfo_t));
    pstFuncInfo->u32LayerId = pstChnRes->pstLayerRes->u32LayerId;
    pstFuncInfo->u8PortId = pstChnRes->u8PortId;
    pstFuncInfo->pstChnRes = pstChnRes;
    CAM_OS_LIST_ADD_TAIL(&pstFuncInfo->stFuncInfoNode, &pstChnRes->pstLayerRes->astFuncInfoHead[eFuncType]);
    CAM_OS_SET_BIT(s32Bit, pstChnRes->pstLayerRes->pBatchBitMap);
    _MI_DISP_IMPL_SetStatusBatch(pstChnRes, eFuncType);
EXIT:
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_DelBatchEntry(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_DISP_IMPL_FuncType_e eFuncType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfo;
    MI_DISP_IMPL_FuncInfo_t *pstFuncInfoNext;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes = pstChnRes->pstLayerRes;
    MI_S32 s32Bit = MI_DISP_COMMON_GetLayerPortCnt(pstLayerRes->u32LayerId) * eFuncType + pstChnRes->u8PortId;

    if (!CAM_OS_TEST_BIT(s32Bit, pstChnRes->pstLayerRes->pBatchBitMap))
    {
        DBG_ERR(1348, "Entry does not exist. Layer %d Port %d Type: %d\n", pstChnRes->pstLayerRes->u32LayerId, pstChnRes->u8PortId,
                eFuncType);
        s32Ret = MI_ERR_DISP_NOT_PERMIT;
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFuncInfo, pstFuncInfoNext, &pstLayerRes->astFuncInfoHead[eFuncType], stFuncInfoNode)
    {
        if (pstFuncInfo->u32LayerId == pstChnRes->pstLayerRes->u32LayerId && pstFuncInfo->u8PortId == pstChnRes->u8PortId)
        {
            CAM_OS_LIST_DEL(&pstFuncInfo->stFuncInfoNode);
            CamOsMemRelease(pstFuncInfo);
            break;
        }
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_BatchMerge(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_DISP_IMPL_FuncType_e eFuncType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ReversetBit;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes = pstChnRes->pstLayerRes;

    if (!(pstChnRes->eChnStatusBatch & E_MI_DISP_IMPL_CHNSTATUS_BATCHDEF))
    {
        pstChnRes->eChnStatusBatch = pstChnRes->eChnStatus;
        pstChnRes->eChnStatusBatch |= E_MI_DISP_IMPL_CHNSTATUS_BATCHDEF;
    }
    switch (eFuncType)
    {
        case E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_DISABLE:
        {
            if (!MI_DISP_CHN_STATUS_IS_ENABLE(pstChnRes->eChnStatusBatch))
            {
                DBG_WRN(1388, "layer:%d port:%d is disabled\n", pstLayerRes->u32LayerId, pstChnRes->u8PortId);
                s32Ret = MI_ERR_DISP_NOT_PERMIT;
                goto EXIT;
            }
            s32ReversetBit = MI_DISP_COMMON_GetLayerPortCnt(pstLayerRes->u32LayerId) * E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_ENABLE + pstChnRes->u8PortId;
            if (CAM_OS_TEST_BIT(s32ReversetBit, pstChnRes->pstLayerRes->pBatchBitMap))
            {
                if (_MI_DISP_IMPL_DelBatchEntry(pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_ENABLE) == MI_SUCCESS)
                {
                    _MI_DISP_IMPL_SetStatusBatch(pstChnRes, eFuncType);
                    CAM_OS_CLEAR_BIT(s32ReversetBit, pstChnRes->pstLayerRes->pBatchBitMap);
                    DBG_INFO(1402, "Merge. Layer %d Port %d Type: %d\n", pstChnRes->pstLayerRes->u32LayerId, pstChnRes->u8PortId, eFuncType);
                    goto EXIT;
                }
            }
        }
        break;
        case E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_ENABLE:
        {
            if (MI_DISP_CHN_STATUS_IS_ENABLE(pstChnRes->eChnStatusBatch))
            {
                DBG_WRN(1413, "layer:%d port:%d is enabled\n", pstLayerRes->u32LayerId, pstChnRes->u8PortId);
                s32Ret = MI_ERR_DISP_NOT_PERMIT;
                goto EXIT;
            }
            s32ReversetBit = MI_DISP_COMMON_GetLayerPortCnt(pstLayerRes->u32LayerId) * E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_DISABLE + pstChnRes->u8PortId;
            if (CAM_OS_TEST_BIT(s32ReversetBit, pstChnRes->pstLayerRes->pBatchBitMap))
            {
                if (_MI_DISP_IMPL_DelBatchEntry(pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_DISABLE) == MI_SUCCESS)
                {
                    _MI_DISP_IMPL_SetStatusBatch(pstChnRes, eFuncType);
                    CAM_OS_CLEAR_BIT(s32ReversetBit, pstChnRes->pstLayerRes->pBatchBitMap);
                    DBG_INFO(1427, "Merge. Layer %d Port %d Type: %d\n", pstChnRes->pstLayerRes->u32LayerId, pstChnRes->u8PortId, eFuncType);
                    goto EXIT;
                }
            }
        }
        break;
        case E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_HIDE:
        {
            if (!MI_DISP_CHN_STATUS_IS_ENABLE(pstChnRes->eChnStatusBatch))
            {
                DBG_WRN(1439, "layer:%d port:%d is disabled\n", pstLayerRes->u32LayerId, pstChnRes->u8PortId);
                s32Ret = MI_ERR_DISP_NOT_PERMIT;
                goto EXIT;
            }
            s32ReversetBit = MI_DISP_COMMON_GetLayerPortCnt(pstLayerRes->u32LayerId) * E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_SHOW + pstChnRes->u8PortId;
            if (CAM_OS_TEST_BIT(s32ReversetBit, pstChnRes->pstLayerRes->pBatchBitMap))
            {
                if (_MI_DISP_IMPL_DelBatchEntry(pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_SHOW) == MI_SUCCESS)
                {
                    _MI_DISP_IMPL_SetStatusBatch(pstChnRes, eFuncType);
                    CAM_OS_CLEAR_BIT(s32ReversetBit, pstChnRes->pstLayerRes->pBatchBitMap);
                    DBG_INFO(1453, "Merge. Layer %d Port %d Type: %d\n", pstChnRes->pstLayerRes->u32LayerId, pstChnRes->u8PortId, eFuncType);
                    goto EXIT;
                }
            }
        }
        break;
        case E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_SHOW:
        {
            if (!MI_DISP_CHN_STATUS_IS_ENABLE(pstChnRes->eChnStatusBatch))
            {
                DBG_WRN(1465, "layer:%d port:%d is disabled\n", pstLayerRes->u32LayerId, pstChnRes->u8PortId);
                s32Ret = MI_ERR_DISP_NOT_PERMIT;
                goto EXIT;
            }
            s32ReversetBit = MI_DISP_COMMON_GetLayerPortCnt(pstLayerRes->u32LayerId) * E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_HIDE + pstChnRes->u8PortId;
            if (CAM_OS_TEST_BIT(s32ReversetBit, pstChnRes->pstLayerRes->pBatchBitMap))
            {
                if (_MI_DISP_IMPL_DelBatchEntry(pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_HIDE) == MI_SUCCESS)
                {
                    _MI_DISP_IMPL_SetStatusBatch(pstChnRes, eFuncType);
                    CAM_OS_CLEAR_BIT(s32ReversetBit, pstChnRes->pstLayerRes->pBatchBitMap);
                    DBG_INFO(1479, "Merge. Layer %d Port %d Type: %d\n", pstChnRes->pstLayerRes->u32LayerId, pstChnRes->u8PortId, eFuncType);
                    goto EXIT;
                }
            }
        }
        break;
        default:
            break;
    }
    s32Ret = _MI_DISP_IMPL_AddBatchEntry(pstChnRes, eFuncType);
EXIT:
    return s32Ret;
}

static MS_S32 _MI_DISP_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, unsigned long long *phyAddr)
{
    MI_DISP_BUG_ON(1500, phyAddr == NULL);
    if (pu8Name == NULL)
    {
        return g_miSysInternalApis.mi_sys_MmaAlloc(NULL, (MS_U8 *)"disp-mhal", u32Size, phyAddr);
    }
    return g_miSysInternalApis.mi_sys_MmaAlloc(NULL, pu8Name, u32Size, phyAddr);
}

static MS_S32 _MI_DISP_IMPL_MiSysFree(unsigned long long phyAddr)
{
    return g_miSysInternalApis.mi_sys_MmaFree(phyAddr);
}

static void _MI_DISP_IMPL_SetRegFlipConfigRiu(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;

    CamOsMemset(&stRegFlipCfg, 0, sizeof(MI_DISP_IMPL_MhalRegFlipConfig_t));
    stRegFlipCfg.bEnable = TRUE;
    stRegFlipCfg.pCmdqInf = NULL;
    DRV_DISP_IF_SetRegFlipConfig(pstDevRes->pDispDevObj, &stRegFlipCfg);
}

static MI_BOOL _MI_DISP_IMPL_IsRefLcdInterrupt(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    MI_BOOL bRet = FALSE;

    if (pstDevRes->u32Interface & ((1 << E_MI_DISP_INTF_MCU) | (1 << E_MI_DISP_INTF_MCU_NOFLM)))
    {
        bRet = TRUE;
    }
    return bRet;
}

static void _MI_DISP_IMPL_DevISR(MI_U32 eIntNum, void *pstDevParam)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pstDevParam;
    MI_DISP_IMPL_MhalIRQFlag_t stDevIrqFlag;
    MI_BOOL bIrqValid = FALSE;

    CamOsMemset(&stDevIrqFlag, 0, sizeof(MI_DISP_IMPL_MhalIRQFlag_t));
    DRV_DISP_IRQ_GetFlag(pstDevRes->pDispDevObj, &stDevIrqFlag);
    if (stDevIrqFlag.u32IrqFlag & stDevIrqFlag.u32IrqMask)
    {
        DRV_DISP_IRQ_Clear(pstDevRes->pDispDevObj, &stDevIrqFlag);
        bIrqValid = TRUE;
    }
    if (bIrqValid && !_MI_DISP_IMPL_IsRefLcdInterrupt(pstDevRes))
    {
        MI_DISP_COMMON_PerfStatistics(&pstDevRes->stPerfStatInfo);
        pstDevRes->stDevIrqInfo.u64IrqCnt++;
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hDevSysHandle, pstDevRes->stDevPassRes.u8PassId, -1, FALSE);
        if (pstDevRes->pstWbcRes && pstDevRes->pstWbcRes->s32EnableCnt)
        {
            g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->pstWbcRes->hDevSysHandle, 0, -1, FALSE);
        }
        CamOsConditionWakeUpAll(&pstDevRes->stWaitIsrTcond);
        pstDevRes->u64LastIntTimeStamp = pstDevRes->u64CurrentIntTimeStamp;
        pstDevRes->u64CurrentIntTimeStamp = MI_DISP_COMMON_GetTimestamp();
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
            DBG_INFO(1643, "eCscMatrix:%d u32Contrast:%d u32Hue:%d u32Luma:%d u32Saturation:%d u32Sharpness:%d\n",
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
            DBG_ERR(1674, "Unknow eIntf: %d\n", pstPubAttr->eIntfType);
            s32Ret = MI_ERR_DISP_FAILED;
            break;
    }
    return s32Ret;
}

static MI_DISP_IMPL_DevRes_t *_MI_DISP_IMPL_CreateDeviceRes(MI_DISP_DEV DispDev)
{
    MI_U8 u8DevId = DispDev;
    mi_sys_ModuleDevInfo_t *pstModInfo;
    MI_DISP_IMPL_DevPassRes_t *pstDevPassRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_DISP_IMPL_MhalRegAccessConfig_t stRegAccessCfg;

    if (!MI_DISP_IS_VALID_DEV(1689, DispDev))
    {
        return NULL;
    }
    if (gp_pstDispModRefOpsParam == NULL)
    {
        DBG_ERR(1697, "debug info NULL!\n");
        return NULL;
    }
    pstDevRes = g_stDispModRes.apstDevRes[u8DevId];
    if (pstDevRes)
    {
        return pstDevRes;
    }
    DBG_ENTER(1707, "DevId: %u\n", u8DevId);
    pstDevRes = CamOsMemAlloc(sizeof(MI_DISP_IMPL_DevRes_t));
    MI_DISP_BUG_ON(1709, pstDevRes == NULL);
    CamOsMemset(pstDevRes, 0, sizeof(MI_DISP_IMPL_DevRes_t));
    CamOsConditionInit(&pstDevRes->stWaitIsrTcond);
    CAM_OS_INIT_LIST_HEAD(&pstDevRes->stBindedLayer);
    _MI_DISP_IMPL_SetMiscCfgInfo(u8DevId);
    pstDevRes->u8DevId = u8DevId;
    pstDevPassRes = &pstDevRes->stDevPassRes;
    pstDevPassRes->u8PassId = 0;
    pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = MI_DISP_PASS_GetDevMaxPortCnt(u8DevId) * 3;
    pstDevPassRes->stDevPassOpsInfo.NeedIndividualWorkThread = MI_DISP_PASS_NeedIndividualWorkThread;
    pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask = MI_DISP_PASS_OnPreProcessInputTask;
    pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask = MI_DISP_PASS_EnqueueInputTask;
    pstDevPassRes->stDevPassOpsInfo.BarrierInputTask = MI_DISP_PASS_BarrierInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus = MI_DISP_PASS_CheckInputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueInputTask = MI_DISP_PASS_DequeueInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus = MI_DISP_PASS_CheckOutputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask = MI_DISP_PASS_DequeueOutputTask;
    pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability = MI_DISP_PASS_OnGetInputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = MI_DISP_PASS_OnGetOutputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPort = MI_DISP_PASS_OnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPort = MI_DISP_PASS_OnUnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort = MI_DISP_PASS_OnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort = MI_DISP_PASS_OnUnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.RejectCmdq = MI_DISP_PASS_RejectCmdq;
    pstDevPassRes->stDevPassOpsInfo.BarrierByPass = MI_DISP_PASS_BarrierByPass;
    pstDevPassRes->stDevPassOpsInfo.OnSyncDevConfig = MI_DISP_PASS_OnSyncDevConfig;
    pstDevPassRes->stDevPassOpsInfo.WakeUpBySelf = MI_DISP_PASS_WakeUpBySelf;
    pstDevPassRes->stDevPassOpsInfo.OnCusFrcChanged = MI_DISP_PASS_OnCusFrcChanged;
    if (!g_stDispModRes.pbRegisterStr[u8DevId])
    {
        pstDevPassRes->stDevPassOpsInfo.OnPmSuspendNotify = MI_DISP_PASS_SuspendNotify;
        pstDevPassRes->stDevPassOpsInfo.OnSuspend = MI_DISP_PASS_Suspend;
        pstDevPassRes->stDevPassOpsInfo.OnResume = MI_DISP_PASS_Resume;
        pstDevPassRes->stDevPassOpsInfo.OnPmResumeNotify = MI_DISP_PASS_ResumeNotify;
        g_stDispModRes.pbRegisterStr[u8DevId] = TRUE;
    }
    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    MI_DISP_BUG_ON(1754, pstModInfo == NULL);
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId = E_MI_MODULE_ID_DISP;
    pstModInfo->u8DevId = u8DevId;
    pstModInfo->u8DevInputPortNum = 1;
    pstModInfo->u8DevOutputPortNum = 0;
    pstModInfo->u16DevChnNum = MI_DISP_PASS_GetDevMaxPortCnt(u8DevId);
    pstModInfo->u8DevPassNum = 1;
    pstModInfo->u8ThreadPriority = g_stModuleParam.s32ThreadPriority;
    pstModInfo->u16CpuMaskAffinity = (g_stModuleParam.u64CpuMaskAffinity >> (u8DevId * 4)) & 0xF;
    CamOsMemcpy(&pstModInfo->astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));
    pstDevRes->hDevSysHandle =
        g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, pstDevRes, gp_pstDispModRefOpsParam, MI_DEVICE_GetSelfDir_disp());
    MI_DISP_BUG_ON(1772, pstDevRes->hDevSysHandle == NULL);
    DRV_DISP_IF_DeviceCreateInstance(&g_stDispHalAlloc, u8DevId, &pstDevRes->pDispDevObj);
    DRV_DISP_IRQ_GetIsrNum(pstDevRes->pDispDevObj, &pstDevRes->stDevIrqInfo.u32IrqNum);
    DBG_INFO(1790, "IrqNum: %u\n", pstDevRes->stDevIrqInfo.u32IrqNum);
    CamOsSprintf((char *)pstDevRes->stDevIrqInfo.au8IrqName, "mi_disp%d_isr", u8DevId);
    CamOsIrqRequest(pstDevRes->stDevIrqInfo.u32IrqNum, (CamOsIrqHandler)_MI_DISP_IMPL_DevISR,
                    (char *)pstDevRes->stDevIrqInfo.au8IrqName, pstDevRes);
    pstDevRes->pIrqHandleParamDevId = pstDevRes;
    DRV_DISP_IRQ_Enable(pstDevRes->pDispDevObj, pstDevRes->stDevIrqInfo.u32IrqNum, TRUE);
    pstDevRes->stDevIrqInfo.bEnabled = TRUE;
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstDevRes);
    if (MI_DISP_PLATFORM_SupportCmdq())
    {
        CamOsMemset(&stRegAccessCfg, 0, sizeof(MI_DISP_IMPL_MhalRegAccessConfig_t));
        stRegAccessCfg.enType = E_MI_DISP_REG_ACCESS_CMDQ;
        DRV_DISP_IF_SetRegAccessConfig(pstDevRes->pDispDevObj, &stRegAccessCfg);
    }
    pstDevRes->bInit = TRUE;
    g_stDispModRes.apstDevRes[u8DevId] = pstDevRes;
    CamOsMemRelease(pstModInfo);
    DBG_EXIT_OK(1810, "");
    return pstDevRes;
}

static void _MI_DISP_IMPL_DetachDevice(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    if (pstDevRes->stDevIrqInfo.bEnabled)
    {
        DRV_DISP_IRQ_Enable(pstDevRes->pDispDevObj, pstDevRes->stDevIrqInfo.u32IrqNum, FALSE);
    }
    if (pstDevRes->pIrqHandleParamDevId)
    {
        CamOsIrqFree(pstDevRes->stDevIrqInfo.u32IrqNum, pstDevRes->pIrqHandleParamDevId);
    }
    if (pstDevRes->stLcdIrqInfo.bEnabled)
    {
        DRV_DISP_IRQ_EnableLcd(pstDevRes->pDispDevObj, pstDevRes->stLcdIrqInfo.u32IrqNum, FALSE);
    }
    if (pstDevRes->pIrqHandleParamLcd)
    {
        CamOsIrqFree(pstDevRes->stLcdIrqInfo.u32IrqNum, pstDevRes->pIrqHandleParamLcd);
    }
    if (pstDevRes->hDevSysHandle)
    {
        g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hDevSysHandle);
        pstDevRes->hDevSysHandle = NULL;
    }
}

static MI_S32 _MI_DISP_IMPL_DestroyDeviceRes(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    if (pstDevRes->s32EnableCnt)
    {
        DRV_DISP_IF_DeviceEnable(pstDevRes->pDispDevObj, FALSE);
    }
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstDevRes);
    pstDevRes->s32EnableCnt = 0;
    pstDevRes->u32Interface = 0;
    if (pstDevRes->pDispDevObj)
    {
        DRV_DISP_IF_DeviceDestroyInstance(pstDevRes->pDispDevObj);
    }
    CamOsConditionDeinit(&pstDevRes->stWaitIsrTcond);
    CamOsMemRelease(pstDevRes);
    return MI_SUCCESS;
}

static MI_U32 _MI_DISP_IMPL_DevPortToChn(MI_U8 u8DevId, MI_U32 u32LayerID, MI_U8 u8PortId)
{
    MI_U32 i;
    MI_U32 u32Temp;
    MI_BOOL bMuxLayerType;
    MI_U32 u32VideoLayerStartOffset = 0xFF;
    MI_U16 u16ChnId = 0;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapability;

    for (i = E_MI_DISP_VIDEOLAYER_SINGLEWIN; i <= E_MI_DISP_VIDEOLAYER_MULTIWIN; i++)
    {
        u32Temp = _MI_DISP_IMPL_GetVideoLayerId(u8DevId, i);
        if (u32Temp < u32VideoLayerStartOffset)
        {
            u32VideoLayerStartOffset = u32Temp;
        }
    }
    i = u32VideoLayerStartOffset;
    while (1)
    {
        if (MI_DISP_COMMON_GetVideoLayerType(i) == E_MI_DISP_VIDEOLAYER_SINGLEWIN && MI_DISP_COMMON_GetVideoLayerType(u32LayerID) == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
        {
            break;
        }
        if (MI_DISP_COMMON_GetVideoLayerType(i) == E_MI_DISP_VIDEOLAYER_SINGLEWIN && MI_DISP_COMMON_GetVideoLayerType(u32LayerID) == E_MI_DISP_VIDEOLAYER_LOWLATENCY)
        {
            break;
        }
        if (i == u32LayerID)
        {
            break;
        }
        pstLayerCapability = MI_DISP_COMMON_GetLayerCapability(pstCapabilityCfg, i++);
        if (pstLayerCapability == NULL)
        {
            CamOsPrintf("\x1b[1;31m%s %d, Null LayerCapability\n\x1b[m", __FUNCTION__, 1901);
            return u16ChnId;
        }
        u16ChnId += pstLayerCapability->u32PortCnt;
    }
    u16ChnId += u8PortId;
    DBG_INFO(1906, "u8DevId: %d, u32LayerID: %d, u8PortId: %d, u16ChnId: %d\n", u8DevId, u32LayerID, u8PortId, u16ChnId);
    return u16ChnId;
}

static MI_DISP_IMPL_InputChnRes_t *_MI_DISP_IMPL_CreateInputChnRes(MI_U32 u32LayerId, MI_U32 u32PortId)
{
    MI_U8 u8PortId = u32PortId;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes = NULL;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnResPos;
    MI_U16 u16ChnId;

    if (!MI_DISP_COMMON_IsValidLayerId(u32LayerId) || !MI_DISP_IS_VALID_PORT(1918, u32LayerId, u32PortId))
    {
        return NULL;
    }
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(u32LayerId);
    if (pstLayerRes == NULL || pstLayerRes->pstDevRes == NULL)
    {
        return NULL;
    }
    pstDevRes = pstLayerRes->pstDevRes;
    u16ChnId = _MI_DISP_IMPL_DevPortToChn(pstDevRes->u8DevId, pstLayerRes->u32LayerId, u8PortId);
    if (u16ChnId >= 66)
    {
        return NULL;
    }
    pstChnRes = pstDevRes->apstInputChnRes[u16ChnId];
    if (pstChnRes)
    {
        DBG_INFO(1940, "layer: %d, port: %d has been created!\n", pstLayerRes->u32LayerId, u8PortId);
        return pstChnRes;
    }
    DBG_ENTER(1945, "u32LayerId: %d, u8PortId: %d\n", u32LayerId, u8PortId);
    pstChnRes = CamOsMemAlloc(sizeof(MI_DISP_IMPL_InputChnRes_t));
    MI_DISP_BUG_ON(1947, pstChnRes == NULL);
    CamOsMemset(pstChnRes, 0, sizeof(MI_DISP_IMPL_InputChnRes_t));
    CamOsTsemInit(&pstChnRes->stChnResSem, 1);
    pstChnRes->pstLayerRes = pstLayerRes;
    pstChnRes->u16ChnId = u16ChnId;
    pstChnRes->u8PortId = u8PortId;
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_SHOW;
    pstChnRes->stDispCheckBuffInfo.ePixFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    pstChnRes->eSyncMode = E_MI_DISP_SYNC_MODE_FREE_RUN;
    DRV_DISP_IF_InputPortCreateInstance(pstLayerRes->pVideoLayerObj, u8PortId, &pstChnRes->pInputPortObj);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnResPos, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
    {
        if (pstChnResPos->u8PortId > u8PortId)
        {
            break;
        }
    }
    CAM_OS_LIST_ADD_TAIL(&pstChnRes->stLayerChnRefer, &pstChnResPos->stLayerChnRefer);
    pstDevRes->apstInputChnRes[u16ChnId] = pstChnRes;
    DBG_EXIT_OK(1972, "");
    return pstChnRes;
}

static MI_S32 _MI_DISP_IMPL_DestroyInputChnRes(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    if (pstChnRes)
    {
        if (pstChnRes->pInputPortObj)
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
    }
    return MI_SUCCESS;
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
    DBG_INFO(2012, "add interface:%#x\n", u32HalInterface);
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
    MI_BOOL bRet = FALSE;

    if (eIntfType == E_MI_DISP_INTF_BT656 || eIntfType == E_MI_DISP_INTF_BT1120 || eIntfType == E_MI_DISP_INTF_TTL
        || eIntfType == E_MI_DISP_INTF_MIPIDSI || eIntfType == E_MI_DISP_INTF_TTL_SPI_IF || eIntfType == E_MI_DISP_INTF_SRGB
        || eIntfType == E_MI_DISP_INTF_MCU || eIntfType == E_MI_DISP_INTF_MCU_NOFLM || eIntfType == E_MI_DISP_INTF_BT601
        || eIntfType == E_MI_DISP_INTF_BT1120_DDR || eIntfType == E_MI_DISP_INTF_LVDS || eIntfType == E_MI_DISP_INTF_LVDS1
        || eIntfType == E_MI_DISP_INTF_DUAL_LVDS || eIntfType == E_MI_DISP_INTF_MIPIDSI1)
    {
        bRet = TRUE;
    }
    return bRet;
}

void MI_DISP_IMPL_SetPqConfig(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_MhalPqConfig_t *pstPqCfg)
{
    MI_U8 bRet;

    if (pstDevRes)
    {
        bRet = DRV_DISP_IF_DeviceSetPqConfig(pstDevRes->pDispDevObj, pstPqCfg);
    }
    else
    {
        bRet = DRV_DISP_IF_DeviceSetPqConfig(NULL, pstPqCfg);
    }
    if (!bRet)
    {
        DBG_ERR(2075, "DRV_DISP_IF_DeviceSetPqConfig error!\n");
    }
}

static MI_S32 _MI_DISP_IMPL_GetSyncInfo(MI_DISP_IMPL_DevRes_t *pstDevRes, const MI_DISP_PubAttr_t *pstPubAttr, MI_DISP_SyncInfo_t *pstSyncInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_COMMON_ParamInfo_t *pstParamInfo = &g_stParamInfo;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo;
    MI_DISP_Interface_e eIntf;

    pstDevRes->pstPanelInfo = NULL;
    eIntf = pstPubAttr->eIntfType;
    if (_MI_DISP_IMPL_IsValidPnlIntfType(eIntf))
    {
        pstPanelInfo = MI_DISP_COMMON_GetPanelInfo(pstParamInfo, eIntf, pstPubAttr->eIntfSync);
        if (pstPanelInfo == NULL)
        {
            DBG_ERR(2100, "get param failed\n");
            s32Ret = MI_ERR_DISP_FAILED;
            goto EXIT;
        }
        pstSyncInfo->u16VStart = pstPanelInfo->stTgnTimingInfo.u16VStart;
        pstSyncInfo->u16Vact = pstPanelInfo->stTgnTimingInfo.u16VActive;
        pstSyncInfo->u16Vbb = pstPanelInfo->stTgnTimingInfo.u16VSyncBackPorch;
        pstSyncInfo->u16Vfb = pstPanelInfo->stTgnTimingInfo.u16VTotal - pstPanelInfo->stTgnTimingInfo.u16VSyncBackPorch - (pstPanelInfo->stTgnTimingInfo.u16VActive + pstPanelInfo->stTgnTimingInfo.u16VSyncWidth);
        pstSyncInfo->u16HStart = pstPanelInfo->stTgnTimingInfo.u16HStart;
        pstSyncInfo->u16Hact = pstPanelInfo->stTgnTimingInfo.u16HActive;
        pstSyncInfo->u16Hbb = pstPanelInfo->stTgnTimingInfo.u16HSyncBackPorch;
        pstSyncInfo->u16Hfb = pstPanelInfo->stTgnTimingInfo.u16HTotal - (pstPanelInfo->stTgnTimingInfo.u16HActive + pstPanelInfo->stTgnTimingInfo.u16HSyncWidth) - pstPanelInfo->stTgnTimingInfo.u16HSyncBackPorch;
        pstSyncInfo->u16Hpw = pstPanelInfo->stTgnTimingInfo.u16HSyncWidth;
        pstSyncInfo->u16Vpw = pstPanelInfo->stTgnTimingInfo.u16VSyncWidth;
        pstSyncInfo->u32FrameRate = _MI_DISP_IMPL_GetFrameRate(pstPubAttr, pstPanelInfo);
        pstDevRes->pstPanelInfo = pstPanelInfo;
        MI_DISP_COMMON_PrintPnlInfo(pstPanelInfo);
        DBG_INFO(2125,
                 "SyncInfo u16VStart:%d u16Vact:%d u16Vbb:%d u16Vfb:%d u16HStart:%d u16Hact:%d u16Hbb:%d u16Hfb:%d 16Hpw:%d "
                 "u16Vpw:%d u32FrameRate:%d\n",
                 pstSyncInfo->u16VStart, pstSyncInfo->u16Vact, pstSyncInfo->u16Vbb, pstSyncInfo->u16Vfb, pstSyncInfo->u16HStart,
                 pstSyncInfo->u16Hact, pstSyncInfo->u16Hbb, pstSyncInfo->u16Hfb, pstSyncInfo->u16Hpw, pstSyncInfo->u16Vpw,
                 pstSyncInfo->u32FrameRate);
    }
EXIT:
    if ((pstPubAttr->eIntfType == E_MI_DISP_INTF_HDMI || pstPubAttr->eIntfType == E_MI_DISP_INTF_VGA)
        && pstPubAttr->eIntfSync == E_MI_DISP_OUTPUT_USER)
    {
        CamOsMemcpy(pstSyncInfo, &pstPubAttr->stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
        DBG_INFO(2138,
                 "SyncInfo u16VStart:%d u16Vact:%d u16Vbb:%d u16Vfb:%d u16HStart:%d u16Hact:%d u16Hbb:%d u16Hfb:%d 16Hpw:%d "
                 "u16Vpw:%d u32FrameRate:%d\n",
                 pstSyncInfo->u16VStart, pstSyncInfo->u16Vact, pstSyncInfo->u16Vbb, pstSyncInfo->u16Vfb, pstSyncInfo->u16HStart,
                 pstSyncInfo->u16Hact, pstSyncInfo->u16Hbb, pstSyncInfo->u16Hfb, pstSyncInfo->u16Hpw, pstSyncInfo->u16Vpw,
                 pstSyncInfo->u32FrameRate);
        s32Ret = MI_SUCCESS;
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_ConfigInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_COMMON_ParamInfo_t *pstParamInfo = &g_stParamInfo;
    MI_S32 s32PnlListCnt = sizeof(g_aszPnlNameList) / sizeof(g_aszPnlNameList[0]);

    DBG_ENTER(2157, "");
    CamOsMemset(pstParamInfo, 0, sizeof(MI_DISP_COMMON_ParamInfo_t));
    if (CamOsStrlen(g_stModuleParam.szDebugFilePath))
    {
        pstParamInfo->pstRoot = MI_COMMON_CJSON_Load(g_stModuleParam.szDebugFilePath);
    }
    else
    {
        pstParamInfo->pstRoot = MI_COMMON_CJSON_GetCustomerCjson(NULL);
    }
    if (pstParamInfo->pstRoot == NULL)
    {
        DBG_ERR(2169, "root node is null\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    pstParamInfo->pstDispNode = MI_COMMON_CJSON_GetObjectItem(pstParamInfo->pstRoot, "mi_disp");
    if (pstParamInfo->pstDispNode == NULL)
    {
        DBG_ERR(2175, "disp node is null\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    pstParamInfo->bMiscInfoEnable = TRUE;
    pstParamInfo->bPanelInfoEnable = TRUE;
    pstParamInfo->bPqInfoEnable = TRUE;
    MI_DISP_COMMON_Init(pstParamInfo, g_aszPnlNameList, s32PnlListCnt);
    MI_DISP_COMMON_LoadMiscInfo(pstParamInfo);
    MI_DISP_COMMON_LoadPQInfo(pstParamInfo);
    MI_DISP_COMMON_LoadPanelInfo(pstParamInfo, g_aszPnlNameList, s32PnlListCnt);
EXIT:
    DBG_EXIT_OK(2189, "");
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_DevParamInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32DevCnt = g_stDispModRes.stCapabilityCfg.u32DeviceCnt;

    if (u32DevCnt)
    {
        g_stDispModRes.pbRegisterStr = CamOsMemAlloc(sizeof(MI_BOOL) * u32DevCnt);
        MI_DISP_BUG_ON(2201, g_stDispModRes.pbRegisterStr == NULL);
        CamOsMemset(g_stDispModRes.pbRegisterStr, 0, sizeof(MI_BOOL) * u32DevCnt);
        g_stDispModRes.pbEnqueueTask = CamOsMemAlloc(sizeof(MI_BOOL) * u32DevCnt);
        MI_DISP_BUG_ON(2205, g_stDispModRes.pbEnqueueTask == NULL);
        CamOsMemset(g_stDispModRes.pbEnqueueTask, 0, sizeof(MI_BOOL) * u32DevCnt);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IMPL_DevParamDeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (g_stDispModRes.pbRegisterStr)
    {
        CamOsMemRelease(g_stDispModRes.pbRegisterStr);
    }
    if (g_stDispModRes.pbEnqueueTask)
    {
        CamOsMemRelease(g_stDispModRes.pbEnqueueTask);
    }
    return s32Ret;
}

static MI_BOOL _MI_DISP_IMPL_SetDispDbgInfoInit(void)
{
    gp_pstDispModRefOpsParam = CamOsMemAlloc(sizeof(MI_DISP_IMPL_ModRefOpsParam_t));
    if (gp_pstDispModRefOpsParam == NULL)
    {
        DBG_ERR(2235, "fail to alloc mem\n");
        return FALSE;
    }
    CamOsMemset(gp_pstDispModRefOpsParam, 0, sizeof(MI_DISP_IMPL_ModRefOpsParam_t));
    gp_pstDispModRefOpsParam->pstModRes = &g_stDispModRes;
    gp_pstDispModRefOpsParam->pstModuleParam = &g_stModuleParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.DumpFrame = MI_DISP_COMMON_DumpFrameToFile;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortClear = MI_DISP_IMPL_ClearInputPortBuffer;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortDisable = MI_DISP_COMMON_DisableInputPort;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortEnable = MI_DISP_COMMON_EnableInputPort;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortHide = MI_DISP_IMPL_HideInputPort;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortPause = MI_DISP_IMPL_PauseInputPort;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortResume = MI_DISP_IMPL_ResumeInputPort;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortShow = MI_DISP_IMPL_ShowInputPort;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortStep = MI_DISP_IMPL_StepInputPort;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetInputPortCrop = MI_DISP_IMPL_SetZoomInWindow;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetBackGroundColor = MI_DISP_COMMON_DeviceSetBackGroundColor;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetBindVideoLayer = MI_DISP_IMPL_BindVideoLayer;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetVideoLayerPriority = MI_DISP_COMMON_VideoLayerSetPriority;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetVideoLayerRotateMode = MI_DISP_IMPL_SetVideoLayerRotateMode;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetHdmiParam = MI_DISP_IMPL_SetHdmiParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetLcdParam = MI_DISP_IMPL_SetLcdParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetVgaParam = MI_DISP_IMPL_SetVgaParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetCvbsParam = MI_DISP_IMPL_SetCvbsParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetHdmiParam = MI_DISP_IMPL_GetHdmiParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetLcdParam = MI_DISP_IMPL_GetLcdParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetVgaParam = MI_DISP_IMPL_GetVgaParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetCvbsParam = MI_DISP_IMPL_GetCvbsParam;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetDeviceColorTempeture = MI_DISP_IMPL_DeviceSetColorTempeture;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetChnRes = MI_DISP_COMMON_GetChnRes;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetDevRes = MI_DISP_COMMON_GetDevRes;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetLayerRes = MI_DISP_COMMON_GetLayerRes;
    gp_pstDispModRefOpsParam->stDispProcfsOps.CreatLayerRes = MI_DISP_COMMON_CreateVideoLayerRes;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetInputPortBufConfig = MI_DISP_COMMON_GetInputPortBufConfig;
    gp_pstDispModRefOpsParam->stDispProcfsOps.ShowPanelInfo = MI_DISP_COMMON_PrintPnlInfo;
    gp_pstDispModRefOpsParam->stDispProcfsOps.GetHalProcfsOps = DRV_DISP_DEBUG_GetHalProcfsOps;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetPqConfig = MI_DISP_IMPL_SetPqConfig;
    gp_pstDispModRefOpsParam->stDispProcfsOps.SetWakeUpMcu = MI_DISP_PASS_WakeUpMcu;
    g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_DISP, gp_pstDispModRefOpsParam);
    return TRUE;
}

static void _MI_DISP_IMPL_SetDispDbgInfoDeinit(void)
{
    if (gp_pstDispModRefOpsParam)
    {
        CamOsMemRelease(gp_pstDispModRefOpsParam);
        gp_pstDispModRefOpsParam = NULL;
    }
}

static void _MI_DISP_IMPL_DeviceEnable(void)
{
    MI_S32 s32Size;
    MI_U8 *pBase;
    MI_S32 s32Offset = 0;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;

    CamOsTsemDown(&g_miDispInit);
    DBG_ENTER(2803, "");
    if (g_stDispModRes.u32EnableCnt)
    {
        goto exit;
    }
    MI_DISP_MODPARAM_Init();
    s32Size = sizeof(MI_DISP_IMPL_DevRes_t *) * pstCapabilityCfg->u32DeviceCnt
              + sizeof(MI_DISP_IMPL_LayerRes_t *) * pstCapabilityCfg->u32LayerCnt
              + sizeof(MI_DISP_IMPL_WbcRes_t *) * pstCapabilityCfg->u32WbcDeviceCnt;
    pBase = CamOsMemAlloc(s32Size);
    MI_DISP_BUG_ON(2816, pBase == NULL);
    CamOsMemset(pBase, 0, s32Size);
    g_stDispModRes.apstDevRes = (MI_DISP_IMPL_DevRes_t **)(pBase + s32Offset);
    s32Offset += sizeof(MI_DISP_IMPL_DevRes_t *) * pstCapabilityCfg->u32DeviceCnt;
    g_stDispModRes.apstLayerRes = (MI_DISP_IMPL_LayerRes_t **)(pBase + s32Offset);
    s32Offset += sizeof(MI_DISP_IMPL_LayerRes_t *) * pstCapabilityCfg->u32LayerCnt;
    g_stDispModRes.apstWbcRes = (MI_DISP_IMPL_WbcRes_t **)(pBase + s32Offset);
    g_stDispHalAlloc.free = (P_DISP_MEM_FREE)_MI_DISP_IMPL_MiSysFree;
    g_stDispHalAlloc.alloc = (P_DISP_MEM_ALLOC)_MI_DISP_IMPL_MiSysAlloc;
    g_stDispModRes.u32EnableCnt++;
exit:
    DBG_EXIT_OK(2833, "");
    CamOsTsemUp(&g_miDispInit);
}

static void _MI_DISP_IMPL_DeviceDisable(void)
{
    MI_U32 i;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;

    if (g_stDispModRes.apstDevRes == NULL)
    {
        return;
    }
    for (i = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
    {
        if (g_stDispModRes.apstDevRes[i])
        {
            return;
        }
    }
    for (i = 0; i < pstCapabilityCfg->u32LayerCnt; i++)
    {
        if (g_stDispModRes.apstLayerRes[i])
        {
            _MI_DISP_IMPL_DestroyVideoLayerRes(g_stDispModRes.apstLayerRes[i]);
        }
    }
    CamOsMemRelease(g_stDispModRes.apstDevRes);
    g_stDispModRes.apstDevRes = NULL;
    g_stDispModRes.apstLayerRes = NULL;
    g_stDispModRes.apstWbcRes = NULL;
    g_stDispModRes.u32EnableCnt--;
}

static void _MI_DISP_IMPL_UnbindChn(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_SYS_ChnPort_t stDstChnPort;

    DBG_ENTER(2842, "");
    if (pstChnRes)
    {
        CamOsMemset(&stDstChnPort, 0, sizeof(MI_SYS_ChnPort_t));
        stDstChnPort.eModId = E_MI_MODULE_ID_DISP;
        stDstChnPort.u32DevId = pstChnRes->pstLayerRes->pstDevRes->u8DevId;
        stDstChnPort.u32ChnId = pstChnRes->u16ChnId;
        stDstChnPort.u32PortId = 0;
        g_miSysInternalApis.mi_sys_UnBindChnPort(NULL, &stDstChnPort);
        DBG_EXIT_OK(2854, "chnId: %d, devId: %d\n", stDstChnPort.u32ChnId, stDstChnPort.u32DevId);
    }
}

void MI_DISP_IMPL_Insmod(void)
{
    CamOsMemset(&g_stDispModRes, 0, sizeof(MI_DISP_IMPL_ModRes_t));
    _MI_DISP_IMPL_SetDispDbgInfoInit();
    MI_WBC_IMPL_SetWbcDbgInfoInit();
}

void MI_DISP_IMPL_Rmmod(void)
{
    _MI_DISP_IMPL_SetDispDbgInfoDeinit();
    MI_WBC_IMPL_SetWbcDbgInfoDeinit();
}

MI_S32 MI_DISP_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(2878, "");
    if (g_stDispModRes.u32InitCnt)
    {
        g_stDispModRes.u32InitCnt++;
        DBG_EXIT_OK(2882, "Inited. Cnt: %d\n", g_stDispModRes.u32InitCnt);
        return s32Ret;
    }
    CamOsMemset(&g_miDispInit, 0, sizeof(CamOsTsem_t));
    CamOsTsemInit(&g_miDispInit, 1);
    _MI_DISP_IMPL_CapabilityCfgInit();
    _MI_DISP_IMPL_DevParamInit();
    _MI_DISP_IMPL_ConfigInit();
    _MI_DISP_IMPL_SetPanelConfig();
    _MI_DISP_IMPL_PqDataInit();
    g_stDispModRes.u32InitCnt++;
    DBG_EXIT_OK(2897, "");
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_DEV DispDev;
    MI_DISP_COMMON_ParamInfo_t *pstParamInfo = &g_stParamInfo;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;

    DBG_ENTER(2907, "");
    if (g_stDispModRes.u32InitCnt > 1)
    {
        g_stDispModRes.u32InitCnt--;
        DBG_EXIT_OK(2911, "Inited. Cnt: %d\n", g_stDispModRes.u32InitCnt);
        return s32Ret;
    }
    g_stDispModRes.u32InitCnt--;
    for (DispDev = 0; g_stDispModRes.apstDevRes && DispDev < pstCapabilityCfg->u32DeviceCnt; DispDev++)
    {
        if (g_stDispModRes.apstDevRes[DispDev])
        {
            g_stDispModRes.apstDevRes[DispDev]->s32EnableCnt = g_stDispModRes.apstDevRes[DispDev]->s32EnableCnt ? 1 : 0;
            MI_DISP_IMPL_Disable(DispDev);
        }
    }
    _MI_DISP_IMPL_DeviceDisable();
    _MI_DISP_IMPL_PqDataDeInit(0, MI_DISP_PQ_FLAGS_BIN | MI_DISP_PQ_FLAGS_FREE);
    MI_DISP_COMMON_DeInit(pstParamInfo);
    if (pstParamInfo->pstRoot && CamOsStrlen(g_stModuleParam.szDebugFilePath))
    {
        MI_COMMON_CJSON_Delete(pstParamInfo->pstRoot);
        pstParamInfo->pstRoot = NULL;
    }
    _MI_DISP_IMPL_DevParamDeInit();
    if (pstCapabilityCfg->astDevCapability)
    {
        CamOsMemRelease(pstCapabilityCfg->astDevCapability);
        CamOsMemset(pstCapabilityCfg, 0, sizeof(MI_DISP_IMPL_CapabilityConfig_t));
    }
    CamOsTsemDeinit(&g_miDispInit);
    CamOsMemset(&g_miDispInit, 0, sizeof(CamOsTsem_t));
    CamOsMemset(&g_stDispModRes, 0, sizeof(MI_DISP_IMPL_ModRes_t));
    DBG_EXIT_OK(2935, "");
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_Enable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(2944, "Dev %d\n", DispDev);
    _MI_DISP_IMPL_DeviceEnable();
    pstDevRes = _MI_DISP_IMPL_CreateDeviceRes(DispDev);
    MI_DISP_CHECK_DEV_PUBATTR(2949, pstDevRes, DispDev, s32Ret, EXIT);
    if (pstDevRes->s32EnableCnt)
    {
        pstDevRes->s32EnableCnt++;
        DBG_EXIT_OK(2954, "Dev %d is enabled. Cnt: %d\n", DispDev, pstDevRes->s32EnableCnt);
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
        DBG_INFO(2969, "set pnl unified param done.\n");
    }
    g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    pstDevRes->s32EnableCnt = 1;
    DBG_EXIT_OK(2974, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_Disable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U32 i;
    MI_U8 u8DevId;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnResPosN;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;

    DBG_ENTER(2991, "Dev %d\n", DispDev);
    pstDevRes = MI_DISP_GET_DEV_RES(2992, DispDev);
    MI_DISP_CHECK_DEV_RES(2993, pstDevRes, DispDev, s32Ret, EXIT);
    MI_DISP_CHECK_DEV_WBC(2994, pstDevRes, s32Ret, EXIT);
    if (pstDevRes->s32EnableCnt > 1)
    {
        pstDevRes->s32EnableCnt--;
        DBG_EXIT_OK(2998, "Dev %d is enabled. Cnt: %d\n", DispDev, pstDevRes->s32EnableCnt);
        goto EXIT;
    }
    for (i = 0; i < pstCapabilityCfg->u32LayerCnt; i++)
    {
        pstLayerRes = g_stDispModRes.apstLayerRes[i];
        if (pstLayerRes == NULL || pstLayerRes->u32BindDispId != DispDev)
        {
            continue;
        }
        if (_MI_DISP_IMPL_CheckBindLayerParam(DispDev, pstLayerRes->u32LayerId) != MI_SUCCESS)
        {
            continue;
        }
        MI_DISP_CHECK_LAYER_PORT_DISABLE(3027, pstLayerRes, s32Ret, EXIT);
        _MI_DISP_IMPL_CleanBatchFuncList(pstLayerRes);
    }
    if (pstDevRes->s32EnableCnt)
    {
        _MI_DISP_IMPL_CloseRegion(pstDevRes);
    }
    _MI_DISP_IMPL_DetachDevice(pstDevRes);
    for (i = 0; i < pstCapabilityCfg->u32LayerCnt; i++)
    {
        pstLayerRes = g_stDispModRes.apstLayerRes[i];
        if (pstLayerRes == NULL || pstLayerRes->u32BindDispId != DispDev)
        {
            continue;
        }
        if (_MI_DISP_IMPL_CheckBindLayerParam(DispDev, pstLayerRes->u32LayerId) != MI_SUCCESS)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnRes, pstChnResPosN, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
        {
            _MI_DISP_IMPL_DestroyInputChnRes(pstChnRes);
        }
        _MI_DISP_IMPL_DestroyVideoLayerRes(pstLayerRes);
        g_stDispModRes.apstLayerRes[i] = NULL;
    }
    _MI_DISP_IMPL_PqDataDeInit(0, MI_DISP_PQ_FLAGS_BYPASS);
    for (u8DevId = 0; u8DevId < pstCapabilityCfg->u32DeviceCnt; u8DevId++)
    {
        pstDevRes = g_stDispModRes.apstDevRes[u8DevId];
        if (pstDevRes == NULL || pstDevRes->u8DevId != DispDev)
        {
            continue;
        }
        _MI_DISP_IMPL_DestroyDeviceRes(pstDevRes);
        g_stDispModRes.apstDevRes[DispDev] = NULL;
        g_stDispModRes.pbRegisterStr[DispDev] = FALSE;
        g_stDispModRes.pbEnqueueTask[DispDev] = FALSE;
    }
    _MI_DISP_IMPL_DeviceDisable();
    DBG_EXIT_OK(3095, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetPubAttr(MI_DISP_DEV DispDev, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32HalInterface = 0;
    MI_DISP_SyncInfo_t stSyncInfo;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_MhalDeviceTimingInfo_t stHalDevTimingInfo;

    _MI_DISP_IMPL_DeviceEnable();
    DBG_ENTER(3111, "Dev: %d, BgColor: %#x, IntfType: %s, IntfSync: %s\n", DispDev, pstPubAttr->u32BgColor,
              MI_DISP_INTERFACE_NAME(pstPubAttr->eIntfType), MI_DISP_TIMING_NAME(pstPubAttr->eIntfSync));
    s32Ret = _MI_DISP_IMPL_CheckPubAttr(DispDev, pstPubAttr);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    pstDevRes = _MI_DISP_IMPL_CreateDeviceRes(DispDev);
    MI_DISP_CHECK_DEV_RES(3120, pstDevRes, DispDev, s32Ret, EXIT);
    MI_DISP_CHECK_DEV_WBC(3121, pstDevRes, s32Ret, EXIT);
    DRV_DISP_IF_DeviceSetBackGroundColor(pstDevRes->pDispDevObj, pstPubAttr->u32BgColor);
    pstDevRes->stPubAttr.u32BgColor = pstPubAttr->u32BgColor;
    if (pstDevRes->u32Interface && pstPubAttr->eIntfType == pstDevRes->stPubAttr.eIntfType
        && pstPubAttr->eIntfSync == pstDevRes->stPubAttr.eIntfSync)
    {
        goto EXIT;
    }
    s32Ret = _MI_DISP_IMPL_AddOutInterface(pstDevRes, pstPubAttr, &u32HalInterface);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    CamOsMemset(&stSyncInfo, 0, sizeof(MI_DISP_SyncInfo_t));
    s32Ret = _MI_DISP_IMPL_GetSyncInfo(pstDevRes, pstPubAttr, &stSyncInfo);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    CamOsMemset(&stHalDevTimingInfo, 0, sizeof(MI_DISP_IMPL_MhalDeviceTimingInfo_t));
    stHalDevTimingInfo.pstSyncInfo = &stSyncInfo;
    stHalDevTimingInfo.eTimeType = pstPubAttr->eIntfSync;
    if (pstDevRes->pstPanelInfo)
    {
        stHalDevTimingInfo.eTimeType = E_MI_DISP_OUTPUT_USER;
    }
    DRV_DISP_IF_DeviceSetOutputTiming(pstDevRes->pDispDevObj, u32HalInterface, &stHalDevTimingInfo);
    pstDevRes->u32Interface |= 1 << pstPubAttr->eIntfType;
    pstDevRes->u32VsyncInterval = _MI_DISP_IMPL_GetVsyncInterval(pstPubAttr->eIntfSync);
    CamOsMemcpy(&pstDevRes->stPubAttr, pstPubAttr, sizeof(MI_DISP_PubAttr_t));
    CamOsMemcpy(&pstDevRes->stPubAttr.stSyncInfo, &stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
    if (pstDevRes->pstPanelInfo && MI_DISP_COMMON_IsFrameSyncMode(pstDevRes))
    {
        DRV_DISP_IF_DeviceSetBackGroundColor(pstDevRes->pDispDevObj, 0);
    }
    _MI_DISP_IMPL_InitInterfaceParam(pstDevRes, pstPubAttr);
    DBG_EXIT_OK(3165, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetPubAttr(MI_DISP_DEV DispDev, MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(3176, "Dev: %d\n", DispDev);
    _MI_DISP_IMPL_DeviceEnable();
    pstDevRes = _MI_DISP_IMPL_CreateDeviceRes(DispDev);
    MI_DISP_CHECK_DEV_RES(3179, pstDevRes, DispDev, s32Ret, EXIT);
    CamOsMemcpy(pstPubAttr, &pstDevRes->stPubAttr, sizeof(MI_DISP_PubAttr_t));
    DBG_EXIT_OK(3186, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_EnableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3200, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_CreateVideoLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(3202, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_BIND(3203, pstLayerRes, s32Ret, EXIT);
    if (pstLayerRes->s32EnableCnt)
    {
        pstLayerRes->s32EnableCnt++;
        DBG_EXIT_OK(3207, "Layer %d is enabled. Cnt: %d\n", DispLayer, pstLayerRes->s32EnableCnt);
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
    DBG_EXIT_OK(3243, "");
UP_LAYER_MUTEX:
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DisableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3256, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3258, pstLayerRes, DispLayer, s32Ret, EXIT);
    if (pstLayerRes->s32EnableCnt > 1)
    {
        pstLayerRes->s32EnableCnt--;
        DBG_EXIT_OK(3262, "Layer %d is enabled. Cnt: %d\n", DispLayer, pstLayerRes->s32EnableCnt);
        goto EXIT;
    }
    MI_DISP_CHECK_LAYER_PORT_DISABLE(3265, pstLayerRes, s32Ret, EXIT);
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    if (!DRV_DISP_IF_VideoLayerEnable(pstLayerRes->pVideoLayerObj, FALSE))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto UP_LAYER_MUTEX;
    }
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
    pstLayerRes->s32EnableCnt = 0;
    DBG_EXIT_OK(3282, "");
UP_LAYER_MUTEX:
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerRotateMode(MI_DISP_LAYER DispLayer, MI_DISP_RotateConfig_t *pstRotateConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3295, "Layer %d , rotate %d\n", DispLayer, pstRotateConfig->eRotateMode);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    if (pstLayerRes && pstLayerRes->stRotateConfig.eRotateMode == pstRotateConfig->eRotateMode)
    {
        DBG_EXIT_OK(3299, "");
        goto EXIT;
    }
    MI_DISP_CHECK_LAYER_ENABLE(3302, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_PORT_DISABLE(3303, pstLayerRes, s32Ret, EXIT);
    s32Ret = _MI_DISP_IMPL_CheckRotateParam(pstLayerRes, pstRotateConfig);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    CamOsMemcpy(&pstLayerRes->stRotateConfig, pstRotateConfig, sizeof(MI_DISP_RotateConfig_t));
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
    DBG_EXIT_OK(3314, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttr(MI_DISP_LAYER DispLayer, const MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3325, "Layer %d, size wh(%hu %hu), disp win xywh(%hu %hu %hu %hu), pixel %d\n", DispLayer,
              pstLayerAttr->stVidLayerSize.u16Width, pstLayerAttr->stVidLayerSize.u16Height, pstLayerAttr->stVidLayerDispWin.u16X,
              pstLayerAttr->stVidLayerDispWin.u16Y, pstLayerAttr->stVidLayerDispWin.u16Width, pstLayerAttr->stVidLayerDispWin.u16Height,
              pstLayerAttr->ePixFormat);
    pstLayerRes = MI_DISP_COMMON_CreateVideoLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(3331, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_BIND(3332, pstLayerRes, s32Ret, EXIT);
    s32Ret = _MI_DISP_IMPL_CheckLayerAttrParam(pstLayerRes->pstDevRes, pstLayerRes, pstLayerAttr);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    if (!DRV_DISP_IF_VideoLayerSetAttr(pstLayerRes->pVideoLayerObj, (MI_DISP_VideoLayerAttr_t *)pstLayerAttr))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto UP_DEV_LAYER_MUTEX;
    }
    CamOsMemcpy(&pstLayerRes->stVideoLayerAttr, pstLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
    DBG_EXIT_OK(3346, "");
UP_DEV_LAYER_MUTEX:
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetVideoLayerAttr(MI_DISP_LAYER DispLayer, MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3359, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_CreateVideoLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(3361, pstLayerRes, DispLayer, s32Ret, EXIT);
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    CamOsMemcpy(pstLayerAttr, &pstLayerRes->stVideoLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
    DBG_EXIT_OK(3366, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrBatchBegin(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3376, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3378, pstLayerRes, DispLayer, s32Ret, EXIT);
    if (pstLayerRes->s32BatchProcBeginCnt)
    {
        pstLayerRes->s32BatchProcBeginCnt++;
        DBG_EXIT_OK(3382, "Layer %d batch is began. Cnt: %d\n", DispLayer, pstLayerRes->s32BatchProcBeginCnt);
        goto EXIT;
    }
    pstLayerRes->s32BatchProcBeginCnt++;
    DBG_EXIT_OK(3386, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrBatchEnd(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_S32 s32Size;

    DBG_ENTER(3399, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3401, pstLayerRes, DispLayer, s32Ret, EXIT);
    if (pstLayerRes->s32BatchProcBeginCnt == 0)
    {
        DBG_ERR(3404, "batch process not began\n");
        s32Ret = MI_ERR_DISP_NOT_PERMIT;
        goto EXIT;
    }
    if (pstLayerRes->s32BatchProcBeginCnt > 1)
    {
        pstLayerRes->s32BatchProcBeginCnt--;
        DBG_EXIT_OK(3411, "already began. Cnt: %d\n", pstLayerRes->s32BatchProcBeginCnt);
        goto EXIT;
    }
    pstDevRes = pstLayerRes->pstDevRes;
    _MI_DISP_IMPL_EnableInputPortBatch(pstDevRes, pstLayerRes);
    _MI_DISP_IMPL_DisableInputPortBatch(pstDevRes, pstLayerRes);
    _MI_DISP_IMPL_HideInputPortBatch(pstLayerRes);
    _MI_DISP_IMPL_ShowInputPortBatch(pstLayerRes);
    _MI_DISP_IMPL_CleanBatchFuncList(pstLayerRes);
    s32Size = (MI_DISP_COMMON_GetLayerPortCnt(DispLayer) * E_MI_DISP_IMPL_FUNC_TYPE_MAX + 31) / 32 * sizeof(long unsigned int);
    CamOsMemset(pstLayerRes->pBatchBitMap, 0, s32Size);
    pstLayerRes->s32BatchProcBeginCnt = 0;
    DBG_EXIT_OK(3430, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_BindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnResPos, *pstChnResPosN;
    MI_U32 u32Priority;
    MI_S32 s32Index;

    DBG_ENTER(3445, "Layer %d, Dev %d\n", DispLayer, DispDev);
    pstDevRes = MI_DISP_GET_DEV_RES(3446, DispDev);
    MI_DISP_CHECK_DEV_ENABLE(3447, pstDevRes, DispDev, s32Ret, EXIT);
    pstLayerRes = _MI_DISP_IMPL_FindMuxLayerTypeRes(DispLayer, &s32Index);
    if (pstLayerRes)
    {
        DBG_ERR(3466, "Already bound layer%d \n", DispLayer);
        s32Ret = MI_ERR_DISP_LAYER_ALREADY_BOUND;
        goto EXIT;
    }
    pstLayerRes = MI_DISP_COMMON_CreateVideoLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(3471, pstLayerRes, DispLayer, s32Ret, EXIT);
    if (pstLayerRes->pstDevRes && pstLayerRes->pstDevRes != pstDevRes)
    {
        DBG_ERR(3474, "Layer %d is Bound Dev: %d\n", DispLayer, pstLayerRes->pstDevRes->u8DevId);
        s32Ret = MI_ERR_DISP_LAYER_ALREADY_BOUND;
        goto EXIT;
    }
    s32Ret = _MI_DISP_IMPL_CheckBindLayerParam(DispDev, DispLayer);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    if (pstLayerRes->s32BindCnt)
    {
        pstLayerRes->s32BindCnt++;
        DBG_EXIT_OK(3486, "DispLayer: %d Bound Dev: %d. Cnt: %d\n", DispLayer, pstLayerRes->pstDevRes->u8DevId, pstLayerRes->s32BindCnt);
        goto EXIT;
    }
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    if (!DRV_DISP_IF_VideoLayerBind(pstLayerRes->pVideoLayerObj, pstDevRes->pDispDevObj))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto UP_DEV_LAYER_MUTEX;
    }
    u32Priority = _MI_DISP_IMPL_GetVideoLayerDefaultPriority(DispLayer);
    DRV_DISP_IF_VideoLayerSetPriority(pstLayerRes->pVideoLayerObj, u32Priority);
    DBG_INFO(3500, "set Priority: %u\n", u32Priority);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnResPos, pstChnResPosN, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
    {
        pstChnResPos->u16ChnId = _MI_DISP_IMPL_DevPortToChn(DispDev, DispLayer, pstChnResPos->u8PortId);
        MI_DISP_BUG_ON(3505, pstDevRes->apstInputChnRes[pstChnResPos->u16ChnId]);
        pstDevRes->apstInputChnRes[pstChnResPos->u16ChnId] = pstChnResPos;
    }
    pstLayerRes->pstDevRes = pstDevRes;
    pstLayerRes->u32BindDispId = DispDev;
    pstLayerRes->s32BindCnt = 1;
    CAM_OS_LIST_ADD_TAIL(&pstLayerRes->stLayerNode, &pstDevRes->stBindedLayer);
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
    DBG_EXIT_OK(3514, "");
UP_DEV_LAYER_MUTEX:
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_UnBindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnResPos, *pstChnResPosN;

    DBG_ENTER(3529, "Layer %d, Dev %d\n", DispLayer, DispDev);
    pstDevRes = MI_DISP_GET_DEV_RES(3530, DispDev);
    MI_DISP_CHECK_DEV_RES(3531, pstDevRes, DispDev, s32Ret, EXIT);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(3533, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_BIND(3534, pstLayerRes, s32Ret, EXIT);
    if (pstLayerRes->s32BindCnt > 1)
    {
        pstLayerRes->s32BindCnt--;
        DBG_EXIT_OK(3538, "Bound Dev: %d. Cnt: %d\n", DispLayer, pstLayerRes->pstDevRes->u8DevId, pstLayerRes->s32BindCnt);
        goto EXIT;
    }
    MI_DISP_CHECK_LAYER_PORT_DISABLE(3541, pstLayerRes, s32Ret, EXIT);
    if (pstLayerRes->s32EnableCnt)
    {
        DBG_ERR(3544, "Layer %d is enabled\n", DispLayer);
        s32Ret = MI_ERR_DISP_LAYER_NOT_DISABLE;
        goto EXIT;
    }
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnResPos, pstChnResPosN, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
    {
        MI_DISP_BUG_ON(3552, pstChnResPos->pstLayerRes != pstLayerRes);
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
    DBG_EXIT_OK(3566, "");
UP_DEV_LAYER_MUTEX:
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 u32Toleration)
{
    return MI_SUCCESS;
}

MI_S32 MI_DISP_IMPL_GetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 *pu32Toleration)
{
    return MI_SUCCESS;
}

MI_S32 MI_DISP_IMPL_GetOutputTiming(MI_DISP_LAYER DispLayer, MI_DISP_OutputTiming_e *pOutputTiming, MI_DISP_SyncInfo_t *pstSyncInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(3595, "Layer %d\n", DispLayer);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_RES(3597, pstLayerRes, DispLayer, s32Ret, EXIT);
    MI_DISP_CHECK_LAYER_BIND(3598, pstLayerRes, s32Ret, EXIT);
    pstDevRes = pstLayerRes->pstDevRes;
    if (pstDevRes->s32EnableCnt == 0)
    {
        DBG_ERR(3602, "Dev %d is disabled\n", pstDevRes->u8DevId);
        s32Ret = MI_ERR_DISP_DEV_NOT_ENABLE;
        goto EXIT;
    }
    *pOutputTiming = pstDevRes->stPubAttr.eIntfSync;
    CamOsMemcpy(pstSyncInfo, &pstDevRes->stPubAttr.stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
    DBG_EXIT_OK(3610, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort,
                                     const MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(3623, "Layer %d, Port %d, src(%d,%d) show(%d,%d,%d,%d)\n", DispLayer, LayerInputPort, pstInputPortAttr->u16SrcWidth,
              pstInputPortAttr->u16SrcHeight, pstInputPortAttr->stDispWin.u16X, pstInputPortAttr->stDispWin.u16Y,
              pstInputPortAttr->stDispWin.u16Width, pstInputPortAttr->stDispWin.u16Height);
    pstChnRes = _MI_DISP_IMPL_CreateInputChnRes(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(3628, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3630, pstLayerRes, DispLayer, s32Ret, EXIT);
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
        g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    }
    DBG_EXIT_OK(3660, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(3672, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstChnRes = _MI_DISP_IMPL_CreateInputChnRes(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(3674, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    CamOsMemcpy(pstInputPortAttr, &pstChnRes->stInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(3679, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_U16 u16RealSrcWidth;
    MI_U16 u16RealSrcHeight;

    DBG_ENTER(3694, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3696, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstDevRes = pstLayerRes->pstDevRes;
    pstChnRes = _MI_DISP_IMPL_CreateInputChnRes(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ATTR(3699, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    s32Ret = _MI_DISP_IMPL_CheckInputPortParam(pstLayerRes, pstChnRes, &pstChnRes->stInputPortAttr);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    if (pstLayerRes->s32BatchProcBeginCnt == 0 && (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
    {
        DBG_WRN(3719, "layer:%d port:%d is enabled\n", pstLayerRes->u32LayerId, pstChnRes->u8PortId);
        s32Ret = MI_ERR_DISP_NOT_PERMIT;
        goto EXIT;
    }
    if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
    {
        if (pstChnRes->u8PortId != 0)
        {
            DBG_ERR(3728, "Layer %d. Only port0 support rot\n", pstChnRes->pstLayerRes->u32LayerId);
            s32Ret = MI_ERR_DISP_NOT_SUPPORT;
            goto EXIT;
        }
        MI_DISP_COMMON_SetChnRotateMode(pstChnRes, pstChnRes->pstLayerRes->stRotateConfig.eRotateMode);
    }
    u16RealSrcWidth = pstChnRes->stInputPortAttr.u16SrcWidth;
    u16RealSrcHeight = pstChnRes->stInputPortAttr.u16SrcHeight;
    if (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_CROP)
    {
        u16RealSrcWidth = pstChnRes->stCropWin.u16Width;
        u16RealSrcHeight = pstChnRes->stCropWin.u16Height;
    }
    if (pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_90 || pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_270)
    {
        MI_U16 u16Swap = u16RealSrcWidth;

        u16RealSrcWidth = u16RealSrcHeight;
        u16RealSrcHeight = u16Swap;
    }
    if (u16RealSrcWidth > pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Width
        || u16RealSrcHeight > pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Height)
    {
        DBG_ERR(3752,
                "Layer: %d Port: %d\nreal src size must <= layer disp size.\nsrc size wh(%hu, %hu) \ncrop en(%d) xywh(%hu %hu %hu "
                "%hu)\nlayer disp size xywh(%hu %hu %hu %hu)\n",
                DispLayer, LayerInputPort, pstChnRes->stInputPortAttr.u16SrcWidth, pstChnRes->stInputPortAttr.u16SrcHeight,
                (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_CROP) ? 1 : 0, pstChnRes->stCropWin.u16X, pstChnRes->stCropWin.u16Y,
                pstChnRes->stCropWin.u16Width, pstChnRes->stCropWin.u16Height, pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16X,
                pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Y, pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Width,
                pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Height);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstLayerRes->s32BatchProcBeginCnt)
    {
        s32Ret = _MI_DISP_IMPL_BatchMerge(pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_ENABLE);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        DBG_EXIT_OK(3782, "");
        goto EXIT;
    }
    s32Ret = MI_DISP_COMMON_EnableInputPort(pstDevRes, pstChnRes);
    DBG_EXIT_OK(3790, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(3803, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3805, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstDevRes = pstLayerRes->pstDevRes;
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(__LINE__, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    if (pstLayerRes->s32BatchProcBeginCnt)
    {
        s32Ret = _MI_DISP_IMPL_BatchMerge(pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_DISABLE);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        DBG_EXIT_OK(3822, "");
        goto EXIT;
    }
    MI_DISP_CHECK_PORT_ENABLE(3826, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    s32Ret = MI_DISP_COMMON_DisableInputPort(pstDevRes, pstChnRes);
    DBG_EXIT_OK(3832, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_InputPortAttr_t stInputPortAttr;

    DBG_ENTER(3845, "Layer %d, Port %d, xy(%hu %hu)\n", DispLayer, LayerInputPort, pstDispPos->u16X, pstDispPos->u16Y);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3847, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ATTR(3849, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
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
        g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    }
    DBG_EXIT_OK(3870, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3883, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3885, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(3887, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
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

    DBG_ENTER(3904, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3906, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(3908, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_PAUSE;
    MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(3915, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ResumeInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3927, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3929, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(3931, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_RESUME;
    MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(3938, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_StepInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3950, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3952, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(3954, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_STEP;
    MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(3961, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ShowInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(3973, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(3975, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(__LINE__, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    if (pstLayerRes->s32BatchProcBeginCnt)
    {
        s32Ret = _MI_DISP_IMPL_BatchMerge(pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_SHOW);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        DBG_EXIT_OK(3986, "");
        goto EXIT;
    }
    MI_DISP_CHECK_PORT_ENABLE(3990, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_SHOW;
    MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj, TRUE);
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(3997, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_HideInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(4009, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(4011, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(__LINE__, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    if (pstLayerRes->s32BatchProcBeginCnt)
    {
        s32Ret = _MI_DISP_IMPL_BatchMerge(pstChnRes, E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_HIDE);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        DBG_EXIT_OK(4022, "");
        goto EXIT;
    }
    MI_DISP_CHECK_PORT_ENABLE(4026, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj, FALSE);
    pstChnRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_HIDE;
    MI_DISP_COMMON_PortStatusToChnStatus(pstChnRes->eStatus, pstChnRes);
    _MI_DISP_IMPL_SetRegFlipConfigRiu(pstLayerRes->pstDevRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(4033, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ClearInputPortBuffer(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_BOOL bClrAll)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(4046, "Layer %d, Port %d, bClrAll: %d\n", DispLayer, LayerInputPort, bClrAll);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(4048, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstDevRes = pstLayerRes->pstDevRes;
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(4051, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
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
    DBG_EXIT_OK(4067, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortSyncMode(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_SyncMode_e eMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    DBG_ENTER(4080, "Layer %d, Port %d, eMode: %d\n", DispLayer, LayerInputPort, eMode);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(4082, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(4084, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    if (eMode != E_MI_DISP_SYNC_MODE_CHECK_PTS && eMode != E_MI_DISP_SYNC_MODE_FREE_RUN)
    {
        DBG_ERR(4087, "out of range. mode: %d\n", eMode);
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eSyncMode = eMode;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(4095, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_QueryInputPortStat(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_QueryChannelStatus_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(4108, "Layer %d, Port %d\n", DispLayer, LayerInputPort);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(4110, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_RES(4112, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstStatus->bEnable = (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE) ? TRUE : FALSE;
    pstStatus->eStatus = pstChnRes->eStatus;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    DBG_EXIT_OK(4118, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetZoomInWindow(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_VidWinRect_t *pstCropWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    DBG_ENTER(4131, "Layer %d, Port %d, xywh(%hu %hu %hu %hu)\n", DispLayer, LayerInputPort, pstCropWin->u16X, pstCropWin->u16Y,
              pstCropWin->u16Width, pstCropWin->u16Height);
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(DispLayer);
    MI_DISP_CHECK_LAYER_ENABLE(4134, pstLayerRes, DispLayer, s32Ret, EXIT);
    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ATTR(4136, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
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
        g_miSysInternalApis.mi_sys_NotifySyncDevConfig(pstLayerRes->pstDevRes->hDevSysHandle, 0, TRUE, 2000);
    }
    DBG_EXIT_OK(4154, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetCurrentPts(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_U64 *pu64Pts)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    pstChnRes = MI_DISP_GET_CHN_RES(DispLayer, LayerInputPort);
    MI_DISP_CHECK_PORT_ENABLE(4165, pstChnRes, DispLayer, LayerInputPort, s32Ret, EXIT);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    if (pstChnRes->pstOnScreenTask == NULL || pstChnRes->pstOnScreenTask->pastInputPortBufInfo[0] == NULL)
    {
        CamOsTsemUp(&pstChnRes->stChnResSem);
        DBG_ERR(4168, "No task\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    *pu64Pts = pstChnRes->pstOnScreenTask->pastInputPortBufInfo[0]->u64Pts;
    CamOsTsemUp(&pstChnRes->stChnResSem);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}

MI_S32 MI_DISP_IMPL_SetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}

MI_S32 MI_DISP_IMPL_GetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}

MI_S32 MI_DISP_IMPL_SetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}

MI_S32 MI_DISP_IMPL_GetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}

MI_S32 MI_DISP_IMPL_SetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}

MI_S32 MI_DISP_IMPL_GetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(4389, "Dev %d\n", DispDev);
    pstDevRes = MI_DISP_GET_DEV_RES(4390, DispDev);
    MI_DISP_CHECK_DEV_PUBATTR(4391, pstDevRes, DispDev, s32Ret, EXIT);
    MI_DISP_CHECK_LCD_INTERFACE(4392, pstDevRes, DispDev, s32Ret, EXIT);
    if (!DRV_DISP_IF_DeviceGetLcdParam(pstDevRes->pDispDevObj, pstLcdParam))
    {
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    DBG_EXIT_OK(4399, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_Interface_e eIntfType;

    DBG_ENTER(4411, "Dev %d CscMatrix %d, Contrast %d, Hue %d, Luma %d, Saturation %d\n", DispDev, pstLcdParam->stCsc.eCscMatrix,
              pstLcdParam->stCsc.u32Contrast, pstLcdParam->stCsc.u32Hue, pstLcdParam->stCsc.u32Luma, pstLcdParam->stCsc.u32Saturation);
    pstDevRes = MI_DISP_GET_DEV_RES(4414, DispDev);
    MI_DISP_CHECK_DEV_PUBATTR(4415, pstDevRes, DispDev, s32Ret, EXIT);
    MI_DISP_CHECK_LCD_INTERFACE(4416, pstDevRes, DispDev, s32Ret, EXIT);
    if (pstLcdParam->stCsc.u32Contrast > 100 || pstLcdParam->stCsc.u32Hue > 100 || pstLcdParam->stCsc.u32Saturation > 100
        || pstLcdParam->stCsc.u32Luma > 100 || pstLcdParam->u32Sharpness > 256)
    {
        DBG_ERR(4422, "param out of scope\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    if (!DRV_DISP_IF_DeviceSetLcdParam(pstDevRes->pDispDevObj, pstLcdParam))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    eIntfType = pstDevRes->stPubAttr.eIntfType;
    CamOsMemcpy(&pstDevRes->astCscParam[eIntfType], &pstLcdParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstDevRes->au32Sharpness[eIntfType] = pstLcdParam->u32Sharpness;
    DBG_EXIT_OK(4435, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceGetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(4446, "Dev %d\n", DispDev);
    pstDevRes = MI_DISP_GET_DEV_RES(4447, DispDev);
    MI_DISP_CHECK_DEV_RES(4448, pstDevRes, DispDev, s32Ret, EXIT);
    CamOsMemcpy(pstColorTempInfo, &pstDevRes->stColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    DBG_EXIT_OK(4452, "BGR offset(%hu,%hu,%hu), BGR Color(%hu,%hu,%hu)\n", pstColorTempInfo->u16BlueOffset, pstColorTempInfo->u16GreenOffset,
                pstColorTempInfo->u16RedOffset, pstColorTempInfo->u16BlueColor, pstColorTempInfo->u16GreenColor, pstColorTempInfo->u16RedColor);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceSetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(4464, "Dev %d, BGR offset(%hu,%hu,%hu), BGR Color(%hu,%hu,%hu)\n", DispDev, pstColorTempInfo->u16BlueOffset,
              pstColorTempInfo->u16GreenOffset, pstColorTempInfo->u16RedOffset, pstColorTempInfo->u16BlueColor,
              pstColorTempInfo->u16GreenColor, pstColorTempInfo->u16RedColor);
    pstDevRes = MI_DISP_GET_DEV_RES(4467, DispDev);
    MI_DISP_CHECK_DEV_RES(4468, pstDevRes, DispDev, s32Ret, EXIT);
    if (!DRV_DISP_IF_DeviceSetColortemp(pstDevRes->pDispDevObj, pstColorTempInfo))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    CamOsMemcpy(&pstDevRes->stColorTempInfo, pstColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    DBG_EXIT_OK(4476, "");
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

    DBG_ENTER(4491, "Dev %d\n", DispDev);
    if (pstGammaParam->u16EntryNum == 0)
    {
        DBG_ERR(4494, "EntryNum == 0!!!\n");
        s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstDevRes = MI_DISP_GET_DEV_RES(4498, DispDev);
    MI_DISP_CHECK_DEV_RES(4499, pstDevRes, DispDev, s32Ret, EXIT);
    pu8ColorR = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    pu8ColorG = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    pu8ColorB = CamOsMemAlloc(pstGammaParam->u16EntryNum);
    CamOsMemset(&stGammaInfo, 0, sizeof(MI_DISP_GammaParam_t));
    if (pu8ColorR && pu8ColorG && pu8ColorB)
    {
        CamOsCopyFromUpperLayer(pu8ColorR, pstGammaParam->pu8ColorR, pstGammaParam->u16EntryNum);
        CamOsCopyFromUpperLayer(pu8ColorG, pstGammaParam->pu8ColorG, pstGammaParam->u16EntryNum);
        CamOsCopyFromUpperLayer(pu8ColorB, pstGammaParam->pu8ColorB, pstGammaParam->u16EntryNum);
        DBG_INFO(4510, "ColorR[0x%x]::GammaColorRAddr[0x%llx]::GammaColorRLen[%d]\n", *pu8ColorR, pstGammaParam->pu8ColorR,
                 pstGammaParam->u16EntryNum);
        DBG_INFO(4512, "ColorG[0x%x]::GammaColorGAddr[0x%llx]::GammaColorGLen[%d]\n", *pu8ColorG, pstGammaParam->pu8ColorG,
                 pstGammaParam->u16EntryNum);
        DBG_INFO(4514, "ColorB[0x%x]::GammaColorBAddr[0x%llx]::GammaColorBLen[%d]\n", *pu8ColorB, pstGammaParam->pu8ColorB,
                 pstGammaParam->u16EntryNum);
        stGammaInfo.u16EntryNum = pstGammaParam->u16EntryNum;
        stGammaInfo.bEn = pstGammaParam->bEn;
        stGammaInfo.pu8ColorR = pu8ColorR;
        stGammaInfo.pu8ColorG = pu8ColorG;
        stGammaInfo.pu8ColorB = pu8ColorB;
    }
    else
    {
        DBG_ERR(4526, "copy colorR/G/B from user failed\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    if (DRV_DISP_IF_DeviceSetGammaParam(pstDevRes->pDispDevObj, &stGammaInfo) != TRUE)
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    CamOsMemcpy(&pstDevRes->stGammaParam, pstGammaParam, sizeof(MI_DISP_GammaParam_t));
    DBG_EXIT_OK(4535, "");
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
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_MhalPnlPowerConfig_t stPowerCfg;

    DBG_ENTER(4559, "Dev %d, bEn: %d\n", DispDev, pstPowerConfig->bEnable);
    pstDevRes = MI_DISP_GET_DEV_RES(4560, DispDev);
    MI_DISP_CHECK_DEV_PUBATTR(4561, pstDevRes, DispDev, s32Ret, EXIT);
    CamOsMemset(&stPowerCfg, 0, sizeof(MI_DISP_IMPL_MhalPnlPowerConfig_t));
    stPowerCfg.bEn = pstPowerConfig->bEnable;
    if (!DRV_DISP_IF_SetPnlPowerConfig(pstDevRes->pDispDevObj, &stPowerCfg))
    {
        s32Ret = MI_ERR_DISP_FAILED;
        goto EXIT;
    }
    DBG_EXIT_OK(4571, "");
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_WriteMipiDsiCmd(MI_DISP_DEV DispDev, MI_DISP_WriteMipiDsiCmd_t *pstWriteMipiDsiCmd)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}

MI_S32 MI_DISP_IMPL_ReadMipiDsiCmd(MI_DISP_DEV DispDev, MI_DISP_ReadMipiDsiCmd_t *pstReadMipiDsiCmd)
{
    return MI_ERR_DISP_NOT_SUPPORT;
}
