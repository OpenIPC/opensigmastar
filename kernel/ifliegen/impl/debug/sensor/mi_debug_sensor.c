#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "drv_ss_cus_sensor.h"
#include "hal_debug.h"
#include "mi_common_datatype.h"
#include "mi_debug.h"
#include "mi_debug_sensor.h"
#include "mi_debug_util.h"
#include "mi_sensor_datatype.h"
#include "mi_sensor_impl_datatype.h"
#include "mi_sensor_internal.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define SNR_PAD_NUM   3
#define SNR_PLANE_NUM 4
#define SNR_RES_MAX   32
#define SNR_FPS_MAX   240000

MI_SENSOR_IMPL_ModDbgParams_t **g_pstSnrModDbgParam;

static const char *const g_apcIntfName[] = {
    [E_MI_SNR_MODE_BT656]              = "BT656",
    [E_MI_SNR_MODE_DIGITAL_CAMERA]     = "DIG_CAM",
    [E_MI_SNR_MODE_BT1120_STANDARD]    = "BT1120_ST",
    [E_MI_SNR_MODE_BT1120_INTERLEAVED] = "BT1120_INTE",
    [E_MI_SNR_MODE_MIPI]               = "MIPI",
    [E_MI_SNR_MODE_LVDS]               = "LVDS",
    [E_MI_SNR_MODE_MAX]                = "MAX",
};

static const char *const g_apcHdrName[] = {
    [E_MI_SNR_HDR_TYPE_OFF]    = "OFF",
    [E_MI_SNR_HDR_TYPE_VC]     = "VC",
    [E_MI_SNR_HDR_TYPE_DOL]    = "DOL",
    [E_MI_SNR_HDR_TYPE_COMP]   = "COMP",
    [E_MI_SNR_HDR_TYPE_LI]     = "LI",
    [E_MI_SNR_HDR_TYPE_COMPVS] = "COMP_VS",
    [E_MI_SNR_HDR_TYPE_DCG]    = "DCG",
    [E_MI_SNR_HDR_TYPE_MAX]    = "MAX",
};

static const char *const g_apcFusionName[] = {
    [E_MI_SNR_HDR_FUSION_TYPE_NONE] = "NONE",
    [E_MI_SNR_HDR_FUSION_TYPE_2T1]  = "2T1",
    [E_MI_SNR_HDR_FUSION_TYPE_3T1]  = "3T1",
    [E_MI_SNR_HDR_FUSION_TYPE_MAX]  = "MAX",
};

static const char *const g_apcBayerName[] = {
    [E_MI_SYS_PIXEL_BAYERID_RG] = "RG", [E_MI_SYS_PIXEL_BAYERID_GR] = "GR", [E_MI_SYS_PIXEL_BAYERID_BG] = "BG",
    [E_MI_SYS_PIXEL_BAYERID_GB] = "GB", [E_MI_SYS_PIXEL_RGBIR_R0] = "R0",   [E_MI_SYS_PIXEL_RGBIR_G0] = "G0",
    [E_MI_SYS_PIXEL_RGBIR_B0] = "B0",   [E_MI_SYS_PIXEL_RGBIR_G1] = "G1",   [E_MI_SYS_PIXEL_RGBIR_G2] = "G2",
    [E_MI_SYS_PIXEL_RGBIR_I0] = "I0",   [E_MI_SYS_PIXEL_RGBIR_G3] = "G3",   [E_MI_SYS_PIXEL_RGBIR_I1] = "I1",
    [E_MI_SYS_PIXEL_BAYERID_MAX] = "MAX",
};

static const char *const g_apcPrecisionName[] = {
    [E_MI_SYS_DATA_PRECISION_8BPP]  = "8BPP",  [E_MI_SYS_DATA_PRECISION_10BPP] = "10BPP", [E_MI_SYS_DATA_PRECISION_12BPP] = "12BPP",
    [E_MI_SYS_DATA_PRECISION_14BPP] = "14BPP", [E_MI_SYS_DATA_PRECISION_16BPP] = "16BPP", [E_MI_SYS_DATA_PRECISION_MAX] = "MAX",
};

static MI_SENSOR_IMPL_ProcfsOps_t *_MI_SENSOR_DEBUG_GetOps(void)
{
    return *g_pstSnrModDbgParam ? (*g_pstSnrModDbgParam)->pstSensorProcfsOps : NULL;
}

static MI_SENSOR_IMPL_PadInfo_t *_MI_SENSOR_DEBUG_GetPad(MI_U32 u32Pad)
{
    MI_SENSOR_IMPL_PadInfo_t *pstPad = &(*(*g_pstSnrModDbgParam)->pstSensorPadInfo)[u32Pad];

    return pstPad->bEnable ? pstPad : NULL;
}

static void _MI_SENSOR_DEBUG_DumpIntf(mi_sys_DebugHandle_t handle, MI_SENSOR_IMPL_PadInfo_t *pstPad, MI_SNR_IntfMode_e eIntfMode)
{
    MI_SENSOR_IMPL_LVDSPadInfo_t *pstLvds = &pstPad->stPadInfoImpl;
    MI_SNR_MipiAttr_t *pstMipi            = &pstPad->stPadInfo.unIntfAttr.stMipiAttr;
    MI_SNR_AttrBt656_t *pstBt656          = &pstPad->stPadInfo.unIntfAttr.stBt656Attr;
    MI_SNR_SyncAttr_t *pstSync            = &pstPad->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr;

    switch (eIntfMode)
    {
        case E_MI_SNR_MODE_MIPI:
            handle.OnPrintOut(handle, "%15s%9s%11s%9s%10s\n", "MipiAttr", "DataFmt", "HsyncMode", "LaneNum", "samDelay");
            handle.OnPrintOut(handle, "%24d%11d%9d%10d\n", pstMipi->u32DataFormat, pstMipi->u32HsyncMode, pstMipi->u32LaneNum,
                              pstMipi->u32Sampling_delay);
            break;
        case E_MI_SNR_MODE_BT656:
            pstSync = &pstBt656->stSyncAttr;
            handle.OnPrintOut(handle, "%16s%9s%9s%10s%6s%7s%6s%8s%8s%9s\n", "BT656Attr", "BitSwap", "ClkEdge", "Multinum", "HPol", "PcPol",
                              "VPol", "HDelay", "VDelay", "PcDelay");
            handle.OnPrintOut(handle, "%25d%9d%10d%6d%7d%6d%8d%8d%9d\n", pstBt656->eBitSwap, pstBt656->eClkEdge, pstBt656->u32Multiplex_num,
                              pstSync->eHsyncPolarity, pstSync->ePclkPolarity, pstSync->eVsyncPolarity, pstSync->HsyncDelay,
                              pstSync->VsyncDelay, pstSync->PclkDelay);
            break;
        case E_MI_SNR_MODE_LVDS:
            handle.OnPrintOut(handle, "%15s%9s%11s%11s%9s%10s\n", "LvdsAttr", "DataFmt", "HdrVchNum", "HsyncMode", "LaneNum", "SamDelay");
            handle.OnPrintOut(handle, "%24d%11d%11d%9d%10d\n", pstLvds->unIntfAttr.stLvdsAttr.u32DataFormat,
                              pstLvds->unIntfAttr.stLvdsAttr.u32HdrVirChnNum, pstLvds->unIntfAttr.stLvdsAttr.u32HsyncMode,
                              pstLvds->unIntfAttr.stLvdsAttr.u32LaneNum, pstLvds->unIntfAttr.stLvdsAttr.u32SamplingDelay);
            break;
        default:
            handle.OnPrintOut(handle, "%19s%6s%7s%6s%8s%8s%9s\n", "ParallelAttr", "HPol", "PcPol", "VPol", "HDelay", "VDelay", "PcDelay");
            handle.OnPrintOut(handle, "%25d%7d%6d%8d%8d%9d\n", pstSync->eHsyncPolarity, pstSync->ePclkPolarity, pstSync->eVsyncPolarity,
                              pstSync->HsyncDelay, pstSync->VsyncDelay, pstSync->PclkDelay);
            break;
    }
}

static void _MI_SENSOR_DEBUG_DumpRes(mi_sys_DebugHandle_t handle, const MI_SNR_Res_t *pstRes)
{
    handle.OnPrintOut(handle, "%7d%7d%7d%7d%6d%6d%8d%8d\n", pstRes->stCropRect.u16X, pstRes->stCropRect.u16Y, pstRes->stCropRect.u16Width,
                      pstRes->stCropRect.u16Height, pstRes->stOutputSize.u16Width, pstRes->stOutputSize.u16Height, pstRes->u32MaxFps,
                      pstRes->u32MinFps);
}

static void _MI_SENSOR_DEBUG_DumpResList(mi_sys_DebugHandle_t handle, MI_SENSOR_IMPL_ProcfsOps_t *pstOps, MI_U32 u32Pad)
{
    MI_U32 u32Count = 0;
    MI_SNR_Res_t stRes;
    MI_U8 u8Cur;
    MI_U32 i;

    pstOps->OnSENSOR_IMPL_QueryResCount(u32Pad, &u32Count);
    handle.OnPrintOut(handle, "%10s%18s%7s%7s%7s%7s%6s%6s%8s%8s\n", "Res", "strResDesc", "CropX", "CropY", "CropW", "CropH", "OutW", "OutH",
                      "MaxFps", "MinFps");
    for (i = 0; i < u32Count && i < SNR_RES_MAX; i++)
    {
        CamOsMemset(&stRes, 0, sizeof(stRes));
        pstOps->OnSENSOR_IMPL_GetRes(u32Pad, i, &stRes);
        handle.OnPrintOut(handle, "%28.*s", (int)sizeof(stRes.strResDesc), stRes.strResDesc);
        _MI_SENSOR_DEBUG_DumpRes(handle, &stRes);
    }
    CamOsMemset(&stRes, 0, sizeof(stRes));
    pstOps->OnSENSOR_IMPL_GetCurRes(u32Pad, &u8Cur, &stRes);
    handle.OnPrintOut(handle, "%10s%18.*s", "Cur", (int)sizeof(stRes.strResDesc), stRes.strResDesc);
    _MI_SENSOR_DEBUG_DumpRes(handle, &stRes);
}

static MI_S32 _MI_SENSOR_DEBUG_DumpPads(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _MI_SENSOR_DEBUG_GetOps();
    MI_SENSOR_IMPL_PadInfo_t *pstPad;
    MI_SNR_PADInfo_t stPadInfo;
    MI_U32 u32ResCount = 0;
    MI_U32 u32Fps = 0;
    MI_BOOL bMirror = FALSE;
    MI_BOOL bFlip = FALSE;
    MI_U32 i;

    if (!pstOps)
    {
        return MI_SUCCESS;
    }
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump Pad info --------------------------------\n");
    for (i = 0; i < SNR_PAD_NUM; i++)
    {
        pstPad = _MI_SENSOR_DEBUG_GetPad(i);
        if (!pstPad)
        {
            continue;
        }
        CamOsMemset(&stPadInfo, 0, sizeof(stPadInfo));
        pstOps->OnSENSOR_IMPL_GetPadInfo(i, &stPadInfo);
        pstOps->OnSENSOR_IMPL_QueryResCount(i, &u32ResCount);
        pstOps->OnSENSOR_IMPL_GetFps(i, &u32Fps);
        pstOps->OnSENSOR_IMPL_GetOrien(i, &bMirror, &bFlip);
        handle.OnPrintOut(handle, "%7s%11s%9s%9s%7s%5s%8s%10s%9s%11s%10s\n", "PadId", "PlaneMode", "bEnable", "bmirror", "bflip", "fps",
                          "ResCnt", "intfmode", "hdrmode", "hdrFusion", "planecnt");
        handle.OnPrintOut(handle, "%7d%11d%9d%9d%7d%5d%8d%10s%9s%11s%10d\n", i, pstPad->bPlaneMode, pstPad->bEnable, pstPad->bMirror,
                          pstPad->bFlip, pstPad->u32Fps, pstPad->u32ResCount, MI_DEBUG_NAME(g_apcIntfName, pstPad->stPadInfo.eIntfMode),
                          MI_DEBUG_NAME(g_apcHdrName, pstPad->stPadInfo.eHDRMode),
                          MI_DEBUG_NAME(g_apcFusionName, pstPad->stPadInfo.eHDRFusionType), pstPad->stPadInfo.u32PlaneCount);
        _MI_SENSOR_DEBUG_DumpIntf(handle, pstPad, pstPad->stPadInfo.eIntfMode);
        _MI_SENSOR_DEBUG_DumpResList(handle, pstOps, i);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump Pad  info --------------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_DEBUG_DumpPlanes(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _MI_SENSOR_DEBUG_GetOps();
    MI_SENSOR_IMPL_PadInfo_t *pstPad;
    MI_SNR_PADInfo_t stPadInfo;
    MI_SNR_PlaneInfo_t stPlane;
    MI_U32 u32PlaneNum;
    MI_U32 u32Pad;
    MI_U32 i;

    if (!pstOps)
    {
        return MI_SUCCESS;
    }
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump plane info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%9s%20s%9s%10s%9s%7s%7s%7s%7s\n", "Padid", "Planeid", "SnrName", "BayerId", "ePixPrec", "eHdrSrc", "CropX",
                      "CropY", "CropW", "CropH");
    for (u32Pad = 0; u32Pad < SNR_PAD_NUM; u32Pad++)
    {
        pstPad = _MI_SENSOR_DEBUG_GetPad(u32Pad);
        if (!pstPad)
        {
            continue;
        }
        CamOsMemset(&stPadInfo, 0, sizeof(stPadInfo));
        pstOps->OnSENSOR_IMPL_GetPadInfo(u32Pad, &stPadInfo);
        u32PlaneNum = pstPad->bPlaneMode ? min_t(MI_U32, stPadInfo.u32PlaneCount, SNR_PLANE_NUM) : 1;
        for (i = 0; i < u32PlaneNum; i++)
        {
            CamOsMemset(&stPlane, 0, sizeof(stPlane));
            pstOps->OnSENSOR_IMPL_GetPlaneInfo(u32Pad, i, &stPlane);
            handle.OnPrintOut(handle, "%7d%9d%20.*s%9s%10s%9d%7d%7d%7d%7d\n", u32Pad, stPlane.u32PlaneID, (int)sizeof(stPlane.s8SensorName),
                              stPlane.s8SensorName, MI_DEBUG_NAME(g_apcBayerName, stPlane.eBayerId),
                              MI_DEBUG_NAME(g_apcPrecisionName, stPlane.ePixPrecision), stPlane.eHdrSrc, stPlane.stCapRect.u16X,
                              stPlane.stCapRect.u16Y, stPlane.stCapRect.u16Width, stPlane.stCapRect.u16Height);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_DEBUG_SetMirrorFlip(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]      = {SNR_PAD_NUM - 1, 1, 1};
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _MI_SENSOR_DEBUG_GetOps();
    MI_SENSOR_IMPL_PadInfo_t *pstPad;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_BOOL bMirror = FALSE;
    MI_BOOL bFlip   = FALSE;
    MI_S32 s32Ret;

    if (!pstOps || !MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SNR_INVALID_PARA;
    }
    pstPad = _MI_SENSOR_DEBUG_GetPad(au32Val[0]);
    if (!pstPad)
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, not enable\n", au32Val[0]);
        return MI_ERR_SNR_INVALID_DEVID;
    }
    s32Ret = pstOps->OnSENSOR_IMPL_SetOrien(au32Val[0], au32Val[1], au32Val[2]);
    if (s32Ret)
    {
        handle.OnPrintOut(handle, "Dev %d, Set Mirror %d, Flip %d, Fail\n", au32Val[0], au32Val[1], au32Val[2]);
        return s32Ret;
    }
    s32Ret = pstOps->OnSENSOR_IMPL_GetOrien(au32Val[0], &bMirror, &bFlip);
    if (s32Ret)
    {
        handle.OnPrintOut(handle, "Dev %d. getMirror Fail \n", au32Val[0]);
        return s32Ret;
    }
    pstPad->bMirror = bMirror;
    pstPad->bFlip   = bFlip;
    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_DEBUG_SetFps(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]      = {SNR_PAD_NUM - 1, SNR_FPS_MAX};
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _MI_SENSOR_DEBUG_GetOps();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!pstOps || !MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SNR_INVALID_PARA;
    }
    if (!_MI_SENSOR_DEBUG_GetPad(au32Val[0]))
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, not enable\n", au32Val[0]);
        return MI_ERR_SNR_INVALID_DEVID;
    }
    if (pstOps->OnSENSOR_IMPL_SetFps(au32Val[0], au32Val[1]))
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, setfps %d fail\n", au32Val[0], au32Val[1]);
        return MI_ERR_SNR_FAIL;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_DEBUG_SetIr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {SNR_PAD_NUM - 1, U32_MAX, U8_MAX, 1, 1, U32_MAX, U32_MAX};
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _MI_SENSOR_DEBUG_GetOps();
    CUS_SNR_IR_Attr_t stIr;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!pstOps || !MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
        return MI_ERR_SNR_INVALID_PARA;
    if (!pstOps->OnSENSOR_DEBUG_IrControl)
    {
        handle.OnPrintOut(handle, "the driver has no IR control\n");
        return MI_ERR_SNR_NOT_SUPPORT;
    }
    CamOsMemset(&stIr, 0, sizeof(stIr));
    stIr.eShutterType = au32Val[1];
    stIr.nPwm_Id = au32Val[2];
    stIr.bLedEn = au32Val[3];
    stIr.nPwm_Inv = au32Val[4];
    stIr.nPwm_Duty = au32Val[5];
    stIr.nPwm_period = au32Val[6];
    if (pstOps->OnSENSOR_DEBUG_IrControl(au32Val[0], &stIr))
        handle.OnPrintOut(handle, "Dev %d. set IR fail \n", au32Val[0]);
    handle.OnPrintOut(handle, "eSnrPadId:%u shutterType:%u Pwmid:%u onoff:%u inv:%u duty:%u period:%u\n", au32Val[0], au32Val[1], au32Val[2], au32Val[3], au32Val[4], au32Val[5], au32Val[6]);
    return MI_SUCCESS;
}

static const MI_DEBUG_Cmd_t g_astSensorCmd[] = {
    {"setmirrorflip", "[PadId, bMirror, bFlip]", 3, _MI_SENSOR_DEBUG_SetMirrorFlip},
    {"setfps", "[Padid, fps]", 2, _MI_SENSOR_DEBUG_SetFps},
    {"setir", "[Padid, shutterType, pwmid, onoff, inv, duty, period]", 7, _MI_SENSOR_DEBUG_SetIr},
};

static MI_S32 _MI_SENSOR_DEBUG_ExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astSensorCmd, ARRAY_SIZE(g_astSensorCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stSensorOps = {
    .OnDumpDevAttr     = _MI_SENSOR_DEBUG_DumpPads,
    .OnDumpChannelAttr = _MI_SENSOR_DEBUG_DumpPlanes,
    .OnExecCmd         = _MI_SENSOR_DEBUG_ExecCmd,
    .OnDbgHalInit      = HalSensorProcInit,
    .OnDbgHalDeInit    = HalSensorProcDeInit,
};

void MI_DEBUG_Sensor_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_SNR, "sensor", &g_stSensorOps, (void ***)&g_pstSnrModDbgParam);
}

void MI_DEBUG_Sensor_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SNR);
}
