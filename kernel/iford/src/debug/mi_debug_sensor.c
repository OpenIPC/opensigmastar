#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_sensor_datatype.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/iford/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "sensor/mi_sensor_internal.h"
#include "../sensor/mi/inc/mi_sensor_impl_datatype.h"
#include "hal_debug.h"

static MI_S32 _MI_SENSOR_DEBUG_ProcSetIr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SENSOR_DEBUG_ProcSetMirrorFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SENSOR_DEBUG_ProcSetFps(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SNR_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_SENSOR_IMPL_ModDbgParams_t **g_pstSnrModDbgParam;

MI_SYS_DRV_HANDLE g_miSensorDeBugHandle;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astSnrDbgFsCmds[3] = {
    {.pu8Cmd = "setmirrorflip", .fpExecCmd = _MI_SENSOR_DEBUG_ProcSetMirrorFlip},
    {.pu8Cmd = "setfps", .fpExecCmd = _MI_SENSOR_DEBUG_ProcSetFps},
    {.pu8Cmd = "setir", .fpExecCmd = _MI_SENSOR_DEBUG_ProcSetIr},
};

static __always_inline const char *_MI_SENSOR_DEBUG_BayerIdName(MI_SYS_BayerId_e eBayerId)
{
    switch (eBayerId)
    {
        case E_MI_SYS_PIXEL_BAYERID_RG:
            return "RG";
        case E_MI_SYS_PIXEL_BAYERID_GR:
            return "GR";
        case E_MI_SYS_PIXEL_BAYERID_BG:
            return "BG";
        case E_MI_SYS_PIXEL_BAYERID_GB:
            return "GB";
        case E_MI_SYS_PIXEL_RGBIR_R0:
            return "R0";
        case E_MI_SYS_PIXEL_RGBIR_G0:
            return "G0";
        case E_MI_SYS_PIXEL_RGBIR_B0:
            return "B0";
        case E_MI_SYS_PIXEL_RGBIR_G1:
            return "G1";
        case E_MI_SYS_PIXEL_RGBIR_G2:
            return "G2";
        case E_MI_SYS_PIXEL_RGBIR_I0:
            return "I0";
        case E_MI_SYS_PIXEL_RGBIR_G3:
            return "G3";
        case E_MI_SYS_PIXEL_RGBIR_I1:
            return "I1";
        case E_MI_SYS_PIXEL_BAYERID_MAX:
            return "MAX";
        default:
            return "ERROR";
    }
}

static __always_inline const char *_MI_SENSOR_DEBUG_PrecisionName(MI_SYS_DataPrecision_e ePrecision)
{
    switch (ePrecision)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
            return "8BPP";
        case E_MI_SYS_DATA_PRECISION_10BPP:
            return "10BPP";
        case E_MI_SYS_DATA_PRECISION_12BPP:
            return "12BPP";
        case E_MI_SYS_DATA_PRECISION_14BPP:
            return "14BPP";
        case E_MI_SYS_DATA_PRECISION_16BPP:
            return "16BPP";
        case E_MI_SYS_DATA_PRECISION_MAX:
            return "MAX";
        default:
            return "ERROR";
    }
}

static __always_inline char *_MI_SENSOR_DEBUG_IntfModeToStr(MI_SNR_IntfMode_e eType)
{
    switch (eType)
    {
        case E_MI_SNR_MODE_BT656:
            return "BT656";
        case E_MI_SNR_MODE_DIGITAL_CAMERA:
            return "DIG_CAM";
        case E_MI_SNR_MODE_BT1120_STANDARD:
            return "BT1120_ST";
        case E_MI_SNR_MODE_BT1120_INTERLEAVED:
            return "BT1120_INTE";
        case E_MI_SNR_MODE_MIPI:
            return "MIPI";
        case E_MI_SNR_MODE_LVDS:
            return "LVDS";
        case E_MI_SNR_MODE_MAX:
            return "MAX";
        default:
            return "ERROR";
    }
}

static __always_inline char *_MI_SENSOR_DEBUG_HdrTypeToStr(MI_SNR_HDRType_e eType)
{
    switch (eType)
    {
        case E_MI_SNR_HDR_TYPE_OFF:
            return "OFF";
        case E_MI_SNR_HDR_TYPE_VC:
            return "VC";
        case E_MI_SNR_HDR_TYPE_DOL:
            return "DOL";
        case E_MI_SNR_HDR_TYPE_LI:
            return "LI";
        case E_MI_SNR_HDR_TYPE_COMPVS:
            return "COMP_VS";
        case E_MI_SNR_HDR_TYPE_DCG:
            return "DCG";
        case E_MI_SNR_HDR_TYPE_MAX:
            return "MAX";
        default:
            return "ERROR";
    }
}

static __always_inline char *_MI_SENSOR_DEBUG_HdrFusionToStr(MI_SNR_HDRFusionType_e eType)
{
    switch (eType)
    {
        case E_MI_SNR_HDR_FUSION_TYPE_NONE:
            return "NONE";
        case E_MI_SNR_HDR_FUSION_TYPE_2T1:
            return "2T1";
        case E_MI_SNR_HDR_FUSION_TYPE_3T1:
            return "3T1";
        case E_MI_SNR_HDR_FUSION_TYPE_MAX:
            return "MAX";
        default:
            return "ERROR";
    }
}

static MI_S32 _MI_SENSOR_DEBUG_ProcSetFps(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo;
    MI_SNR_PADID eSnrPadId = CamOsStrtoul((char *)argv[1], NULL, 10);
    MI_U32 u32Fps          = CamOsStrtoul((char *)argv[2], NULL, 10);

    if (eSnrPadId >= 3)
    {
        handle.OnPrintOut(handle, "not support Padid %d\n", eSnrPadId);
        return MI_ERR_SNR_NOT_SUPPORT;
    }
    pstSnrPadInfo = (*g_pstSnrModDbgParam)->pstSensorPadInfo[eSnrPadId];
    if (!pstSnrPadInfo->bEnable)
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, not enable\n", eSnrPadId);
        return MI_ERR_SNR_INVALID_DEVID;
    }
    if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_SetFps)
    {
        DBG_ERR(419, "GET_SNR_CallBack()->OnSENSOR_IMPL_SetFps has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_SetFps(eSnrPadId, u32Fps))
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, setfps %d fail\n", eSnrPadId, u32Fps);
        return MI_ERR_SNR_FAIL;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcSetMirrorFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo;
    MI_BOOL bRedMirror     = FALSE;
    MI_BOOL bRedFlip       = FALSE;
    MI_SNR_PADID eSnrPadId = CamOsStrtoul((char *)argv[1], NULL, 10);
    MI_U32 bMirror         = CamOsStrtoul((char *)argv[2], NULL, 10);
    MI_U32 bFlip           = CamOsStrtoul((char *)argv[3], NULL, 10);

    if (eSnrPadId >= 3)
    {
        handle.OnPrintOut(handle, "not support Padid %d\n", eSnrPadId);
        return MI_ERR_SNR_NOT_SUPPORT;
    }
    pstSnrPadInfo = (*g_pstSnrModDbgParam)->pstSensorPadInfo[eSnrPadId];
    if (!pstSnrPadInfo->bEnable)
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, not enable\n", eSnrPadId);
        return MI_ERR_SNR_INVALID_DEVID;
    }
    if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_SetOrien)
    {
        DBG_ERR(366, "GET_SNR_CallBack()->OnSENSOR_IMPL_SetOrien has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_SetOrien(eSnrPadId, bMirror, bFlip))
    {
        DBG_ERR(372, "Dev %d, Set Mirror %d, Flip %d, Fail\n", eSnrPadId, bMirror, bFlip);
    }
    if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien)
    {
        DBG_ERR(376, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetOrien has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien(eSnrPadId, &bRedMirror, &bRedFlip))
    {
        DBG_ERR(382, "Dev %d. getMirror Fail \n", eSnrPadId);
    }
    pstSnrPadInfo->bMirror = bRedMirror;
    pstSnrPadInfo->bFlip   = bRedFlip;
    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcOnDumpPlaneAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo;
    MI_SNR_PlaneInfo_t stPlaneInfo;
    MI_SNR_PADID eSnrPadId;
    MI_U32 u32PlaneId;

    MI_BUG_ON(222, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump plane info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%9s%20s%9s%10s%9s%7s%7s%7s%7s\n", "Padid", "Planeid", "SnrName", "BayerId", "ePixPrec", "eHdrSrc", "CropX", "CropY", "CropW",
                      "CropH");
    for (eSnrPadId = 0; eSnrPadId < 3; eSnrPadId++)
    {
        pstSnrPadInfo = (*g_pstSnrModDbgParam)->pstSensorPadInfo[eSnrPadId];
        if (pstSnrPadInfo->bEnable != TRUE)
        {
            continue;
        }
        for (u32PlaneId = 0; u32PlaneId < 3; u32PlaneId++)
        {
            CamOsMemset(&stPlaneInfo, 0, sizeof(stPlaneInfo));
            if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetPlaneInfo)
            {
                DBG_ERR(244, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetPlaneInfo has not been registered\n");
                return E_MI_ERR_FAILED;
            }
            (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetPlaneInfo(eSnrPadId, u32PlaneId, &stPlaneInfo);
            handle.OnPrintOut(handle, "%7d", eSnrPadId);
            handle.OnPrintOut(handle, "%9d", stPlaneInfo.u32PlaneID);
            handle.OnPrintOut(handle, "%20s", stPlaneInfo.s8SensorName);
            handle.OnPrintOut(handle, "%9s", _MI_SENSOR_DEBUG_BayerIdName(stPlaneInfo.eBayerId));
            handle.OnPrintOut(handle, "%10s", _MI_SENSOR_DEBUG_PrecisionName(stPlaneInfo.ePixPrecision));
            handle.OnPrintOut(handle, "%9d", stPlaneInfo.eHdrSrc);
            handle.OnPrintOut(handle, "%7d", stPlaneInfo.stCapRect.u16X);
            handle.OnPrintOut(handle, "%7d", stPlaneInfo.stCapRect.u16Y);
            handle.OnPrintOut(handle, "%7d", stPlaneInfo.stCapRect.u16Width);
            handle.OnPrintOut(handle, "%7d\n", stPlaneInfo.stCapRect.u16Height);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcOnDumpPadAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SENSOR_IMPL_PadInfo_t *pstPadInfo;
    MI_SNR_PADID              ePadId;
    MI_SNR_PADInfo_t          stPadInfo;
    MI_SNR_Res_t              stRes;
    MI_SNR_Res_t              stCurRes;
    MI_U32                    u32Fps     = 0;
    MI_U32                    u32ResCnt  = 0;
    MI_U8                     u8ResIndex = 0;
    MI_BOOL                   bMirror    = FALSE;
    MI_BOOL                   bFlip      = FALSE;

    MI_BUG_ON(59, !handle.OnPrintOut);
    CamOsMemset(&stPadInfo, 0, sizeof(stPadInfo));
    CamOsMemset(&stRes, 0, sizeof(stRes));
    CamOsMemset(&stCurRes, 0, sizeof(stCurRes));
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump Pad info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%11s%9s%9s%7s%5s%8s%10s%9s%11s%10s\n", "PadId", "PlaneMode", "bEnable", "bmirror", "bflip", "fps", "ResCnt",
                      "intfmode", "hdrmode", "hdrFusion", "planecnt");
    for (ePadId = 0; ePadId < 3; ePadId++)
    {
        pstPadInfo = (*g_pstSnrModDbgParam)->pstSensorPadInfo[ePadId];
        if (pstPadInfo->bEnable != TRUE)
        {
            continue;
        }
        if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetPadInfo)
        {
            DBG_ERR(75, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetPadInfo has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetPadInfo(ePadId, &stPadInfo);
        if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetFps)
        {
            DBG_ERR(82, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetFps has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetFps(ePadId, &u32Fps);
        if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_QueryResCount)
        {
            DBG_ERR(89, "GET_SNR_CallBack()->OnSENSOR_IMPL_QueryResCount has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_QueryResCount(ePadId, &u32ResCnt);
        if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien)
        {
            DBG_ERR(96, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetOrien has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien(ePadId, &bMirror, &bFlip);
        handle.OnPrintOut(handle, "%7d", ePadId);
        handle.OnPrintOut(handle, "%11d", pstPadInfo->bPlaneMode);
        handle.OnPrintOut(handle, "%9d", pstPadInfo->bEnable);
        handle.OnPrintOut(handle, "%9d", pstPadInfo->bMirror);
        handle.OnPrintOut(handle, "%7d", pstPadInfo->bFlip);
        handle.OnPrintOut(handle, "%5d", pstPadInfo->u32Fps);
        handle.OnPrintOut(handle, "%8d", pstPadInfo->u32ResCount);
        handle.OnPrintOut(handle, "%10s", _MI_SENSOR_DEBUG_IntfModeToStr(pstPadInfo->stPadInfo.eIntfMode));
        handle.OnPrintOut(handle, "%9s", _MI_SENSOR_DEBUG_HdrTypeToStr(pstPadInfo->stPadInfo.eHDRMode));
        handle.OnPrintOut(handle, "%11s", _MI_SENSOR_DEBUG_HdrFusionToStr(pstPadInfo->stPadInfo.eHDRFusionType));
        handle.OnPrintOut(handle, "%10d\n", pstPadInfo->stPadInfo.u32PlaneCount);
        if (pstPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_MIPI)
        {
            handle.OnPrintOut(handle, "%15s%9s%11s%9s%10s\n", "MipiAttr", "DataFmt", "HsyncMode", "LaneNum", "samDelay");
            handle.OnPrintOut(handle, "%26d", pstPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32DataFormat);
            handle.OnPrintOut(handle, "%11d", pstPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32HsyncMode);
            handle.OnPrintOut(handle, "%9d", pstPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32LaneNum);
            handle.OnPrintOut(handle, "%10d\n", pstPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32Sampling_delay);
        }
        else if (pstPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_BT656)
        {
            handle.OnPrintOut(handle, "%16s%9s%9s%10s%6s%7s%6s%8s%8s%9s\n", "BT656Attr", "BitSwap", "ClkEdge", "Multinum", "HPol", "PcPol", "VPol",
                              "HDelay", "VDelay", "PcDelay");
            handle.OnPrintOut(handle, "%25d", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.eBitSwap);
            handle.OnPrintOut(handle, "%9d", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.eClkEdge);
            handle.OnPrintOut(handle, "%10d", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.u32Multiplex_num);
            handle.OnPrintOut(handle, "%6d", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.eHsyncPolarity);
            handle.OnPrintOut(handle, "%7d", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.ePclkPolarity);
            handle.OnPrintOut(handle, "%6d", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.eVsyncPolarity);
            handle.OnPrintOut(handle, "%8d", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.HsyncDelay);
            handle.OnPrintOut(handle, "%8d", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.VsyncDelay);
            handle.OnPrintOut(handle, "%9d\n", pstPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.PclkDelay);
        }
        else if (pstPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_LVDS)
        {
            handle.OnPrintOut(handle, "%15s%9s%11s%11s%9s%10s\n", "LvdsAttr", "DataFmt", "HdrVchNum", "HsyncMode", "LaneNum", "SamDelay");
            handle.OnPrintOut(handle, "%9d", pstPadInfo->stPadInfoImpl.unIntfAttr.stLvdsAttr.u32DataFormat);
            handle.OnPrintOut(handle, "%11d", pstPadInfo->stPadInfoImpl.unIntfAttr.stLvdsAttr.u32HdrVirChnNum);
            handle.OnPrintOut(handle, "%11d", pstPadInfo->stPadInfoImpl.unIntfAttr.stLvdsAttr.u32HsyncMode);
            handle.OnPrintOut(handle, "%9d", pstPadInfo->stPadInfoImpl.unIntfAttr.stLvdsAttr.u32LaneNum);
            handle.OnPrintOut(handle, "%10d\n", pstPadInfo->stPadInfoImpl.unIntfAttr.stLvdsAttr.u32SamplingDelay);
        }
        else
        {
            handle.OnPrintOut(handle, "%19s%6s%7s%6s%8s%8s%9s\n", "ParallelAttr", "HPol", "PcPol", "VPol", "HDelay", "VDelay", "PcDelay");
            handle.OnPrintOut(handle, "%25d", pstPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eHsyncPolarity);
            handle.OnPrintOut(handle, "%7d", pstPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.ePclkPolarity);
            handle.OnPrintOut(handle, "%6d", pstPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eVsyncPolarity);
            handle.OnPrintOut(handle, "%8d", pstPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.HsyncDelay);
            handle.OnPrintOut(handle, "%8d", pstPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.VsyncDelay);
            handle.OnPrintOut(handle, "%9d\n", pstPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.PclkDelay);
        }
        handle.OnPrintOut(handle, "%10s%18s%7s%7s%7s%7s%6s%6s%8s%8s\n", "Res", "strResDesc", "CropX", "CropY", "CropW", "CropH", "OutW", "OutH",
                          "MaxFps", "MinFps");
        for (u8ResIndex = 0; u8ResIndex < u32ResCnt; u8ResIndex++)
        {
            if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetRes)
            {
                DBG_ERR(177, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetRes has not been registered\n");
                return E_MI_ERR_FAILED;
            }
            (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetRes(ePadId, u8ResIndex, &stRes);
            handle.OnPrintOut(handle, "%28s", stRes.strResDesc);
            handle.OnPrintOut(handle, "%7d", stRes.stCropRect.u16X);
            handle.OnPrintOut(handle, "%7d", stRes.stCropRect.u16Y);
            handle.OnPrintOut(handle, "%7d", stRes.stCropRect.u16Width);
            handle.OnPrintOut(handle, "%7d", stRes.stCropRect.u16Height);
            handle.OnPrintOut(handle, "%6d", stRes.stOutputSize.u16Width);
            handle.OnPrintOut(handle, "%6d", stRes.stOutputSize.u16Height);
            handle.OnPrintOut(handle, "%8d", stRes.u32MaxFps);
            handle.OnPrintOut(handle, "%8d\n", stRes.u32MinFps);
        }
        if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetCurRes)
        {
            DBG_ERR(193, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetCurRes has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetCurRes(ePadId, &u8ResIndex, &stCurRes);
        handle.OnPrintOut(handle, "%10s%18s", "Cur", stCurRes.strResDesc);
        handle.OnPrintOut(handle, "%7d", stCurRes.stCropRect.u16X);
        handle.OnPrintOut(handle, "%7d", stCurRes.stCropRect.u16Y);
        handle.OnPrintOut(handle, "%7d", stCurRes.stCropRect.u16Width);
        handle.OnPrintOut(handle, "%7d", stCurRes.stCropRect.u16Height);
        handle.OnPrintOut(handle, "%6d", stCurRes.stOutputSize.u16Width);
        handle.OnPrintOut(handle, "%6d", stCurRes.stOutputSize.u16Height);
        handle.OnPrintOut(handle, "%8d", stCurRes.u32MaxFps);
        handle.OnPrintOut(handle, "%8d\n", stCurRes.u32MinFps);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump Pad  info --------------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_BUG_ON(276, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "\r\n setmirrorflip      [PadId, bMirror, bFlip];\n");
    handle.OnPrintOut(handle, "\r\n setfps             [Padid, fps];\n");
    handle.OnPrintOut(handle, "\r\n setIr              [Padid, shutterType, pwmid, onoff, inv, duty, period];\n");
    return 0;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcSetIr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    CUS_SNR_IR_WITH_SHUTTER_TYPE_e eShutterType;
    CUS_SNR_IR_Attr_t IrLedCfg;
    MI_U32 u32PadId;
    MI_U32 u32PwmId;
    MI_U32 u32OnOff;
    MI_U32 u32Inv;
    MI_U64 u64Duty;
    MI_U64 u64Period;

    if (argc < 7)
    {
        handle.OnPrintOut(handle, "setir [Padid, shutterType, pwmid, onoff, inv, duty, period]\n");
        return MI_ERR_SNR_NOT_SUPPORT;
    }
    u32PadId = CamOsStrtoul((char *)argv[1], NULL, 10);
    eShutterType = CamOsStrtoul((char *)argv[2], NULL, 10);
    u32PwmId = CamOsStrtoul((char *)argv[3], NULL, 10);
    u32OnOff = CamOsStrtoul((char *)argv[4], NULL, 10);
    u32Inv = CamOsStrtoul((char *)argv[5], NULL, 10);
    u64Duty = CamOsStrtoull((char *)argv[6], NULL, 10);
    u64Period = CamOsStrtoull((char *)argv[7], NULL, 10);
    if (u32PadId > 2)
    {
        handle.OnPrintOut(handle, "not support Padid %d\n", u32PadId);
        return MI_ERR_SNR_NOT_SUPPORT;
    }
    if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_IrControl)
    {
        DBG_ERR(315, "GET_SNR_CallBack()->OnSENSOR_DEBUG_IrControl has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    IrLedCfg.bLedEn = u32OnOff;
    IrLedCfg.nPwm_Inv = u32Inv;
    IrLedCfg.nPwm_Id = u32PwmId;
    IrLedCfg.eShutterType = eShutterType;
    IrLedCfg.nPwm_Duty = u64Duty;
    IrLedCfg.nPwm_period = u64Period;
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_IrControl(u32PadId, &IrLedCfg) != MI_SUCCESS)
    {
        DBG_ERR(327, "Dev %d. set IR fail \n", u32PadId);
    }
    DBG_ERR(330, "eSnrPadId:%u shutterType:%u Pwmid:%u onoff:%u inv:%u duty:%llu period:%llu\n", u32PadId, eShutterType, u32PwmId, u32OnOff, u32Inv, u64Duty, u64Period);
    return MI_SUCCESS;
}

void MI_DEBUG_Sensor_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 s32Res;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(471, "fail to alloc mem\n");
    }
    else
    {
        CamOsMemset(pRegFunc, 0, 0x20);
        pRegFunc->OnDumpDevAttr = _MI_SENSOR_DEBUG_ProcOnDumpPadAttr;
        pRegFunc->OnDumpChannelAttr = _MI_SENSOR_DEBUG_ProcOnDumpPlaneAttr;
        pRegFunc->OnDumpInputPortAttr = NULL;
        pRegFunc->OnDumpOutPortAttr = NULL;
        pRegFunc->OnExecCmd = MI_SNR_DEBUG_ProcOnExecCmd;
        pRegFunc->OnDbgHalInit = HalSensorProcInit;
        pRegFunc->OnDbgHalDeInit = HalSensorProcDeInit;
        s32Res = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SNR, pRegFunc, (void ***)&g_pstSnrModDbgParam);
        if (s32Res == 0)
        {
            CamOsMemRelease(pRegFunc);
            if (g_pstSnrModDbgParam != (MI_SENSOR_IMPL_ModDbgParams_t **)0)
            {
                CamOsPrintf("mi sensor debug init success\n");
                return;
            }
            DBG_ERR(509, "sensor debug param set fail\n");
        }
        else
        {
            CamOsMemRelease(pRegFunc);
            DBG_ERR(501, "sensor debug ops register fail\n");
        }
    }
}

void MI_DEBUG_Sensor_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SNR);
    CamOsPrintf("mi sensor debug deinit success\n");
}

MI_S32 MI_SNR_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int s32Val;
    mi_sys_ModuleDevProcDbgFsCmd_t *pstModuleDevProcDbgFsCmd;
    int s32Val2;
    MI_U8 *pu8Val;
    MI_S32 (*fpCb)(MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *);
    char *pcVal;

    pstModuleDevProcDbgFsCmd = g_astSnrDbgFsCmds;
    s32Val2 = 0;
    do
    {
        fpCb = pstModuleDevProcDbgFsCmd->fpExecCmd;
        if (fpCb)
        {
            pcVal = pstModuleDevProcDbgFsCmd->pu8Cmd;
            pu8Val = *argv;
            s32Val = CamOsStrlen(pcVal);
            s32Val = CamOsStrncmp((char *)pu8Val, pcVal, s32Val + 1);
            if (s32Val == 0)
            {
                (*fpCb)(handle, u8DevId, argc, argv, pUsrData);
                return 0;
            }
        }
        s32Val2++;
        pstModuleDevProcDbgFsCmd++;
    } while (s32Val2 != 3);
    DBG_ERR(456, "no parsed cmd\n");
    _MI_SENSOR_DEBUG_ProcOnHelp(handle);
    return 0;
}
