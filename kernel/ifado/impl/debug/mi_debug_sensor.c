#include "../sensor/mi/inc/mi_sensor_impl_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"

#define SNR_PAD_NUM   3
#define SNR_PLANE_NUM 3

static MI_SENSOR_IMPL_ModDbgParams_t **g_pstSnrModDbgParam;

static const char *const g_apszIntfMode[] = {"BT656", "DIG_CAM", "BT1120_ST", "BT1120_INTE", "MIPI", "LVDS", "MAX"};

static const char *const g_apszHdrMode[] = {"OFF", "VC", "DOL", NULL, "LI", "COMP_VS", "DCG", "MAX"};

static const char *const g_apszHdrFusion[] = {"NONE", "2T1", "3T1", "MAX"};

static void MI_SENSOR_DEBUG_DumpRes(MI_SYS_DEBUG_HANDLE_t handle, const char *pszName, MI_SNR_Res_t *pstRes)
{
    DBG_OUT("%10s%18s%7d%7d%7d%7d%6d%6d%8d%8d\n", pszName, pstRes->strResDesc, pstRes->stCropRect.u16X,
            pstRes->stCropRect.u16Y, pstRes->stCropRect.u16Width, pstRes->stCropRect.u16Height,
            pstRes->stOutputSize.u16Width, pstRes->stOutputSize.u16Height, pstRes->u32MaxFps, pstRes->u32MinFps);
}

static void MI_SENSOR_DEBUG_DumpIntf(MI_SYS_DEBUG_HANDLE_t handle, MI_SENSOR_IMPL_PadInfo_t *pstPad,
                                     MI_SNR_IntfMode_e eIntfMode)
{
    MI_SENSOR_IMPL_AttrLvds_t *pstLvds     = &pstPad->stPadInfoImpl.unIntfAttr.stLvdsAttr;
    MI_SNR_AttrBt656_t *       pstBt656    = &pstPad->stPadInfo.unIntfAttr.stBt656Attr;
    MI_SNR_AttrParallel_t *    pstParallel = &pstPad->stPadInfo.unIntfAttr.stParallelAttr;
    MI_SNR_MipiAttr_t *        pstMipi     = &pstPad->stPadInfo.unIntfAttr.stMipiAttr;

    switch (eIntfMode)
    {
        case E_MI_SNR_MODE_MIPI:
            DBG_OUT("%15s%9s%11s%9s%10s\n", "MipiAttr", "DataFmt", "HsyncMode", "LaneNum", "samDelay");
            DBG_OUT("%24d%11d%9d%10d\n", pstMipi->u32DataFormat, pstMipi->u32HsyncMode, pstMipi->u32LaneNum,
                    pstMipi->u32Sampling_delay);
            break;
        case E_MI_SNR_MODE_BT656:
            DBG_OUT("%16s%9s%9s%10s%6s%7s%6s%8s%8s%9s\n", "BT656Attr", "BitSwap", "ClkEdge", "Multinum", "HPol", "PcPol",
                    "VPol", "HDelay", "VDelay", "PcDelay");
            DBG_OUT("%25d%9d%10d%6d%7d%6d%8d%8d%9d\n", pstBt656->eBitSwap, pstBt656->eClkEdge,
                    pstBt656->u32Multiplex_num, pstBt656->stSyncAttr.eHsyncPolarity,
                    pstBt656->stSyncAttr.ePclkPolarity, pstBt656->stSyncAttr.eVsyncPolarity,
                    pstBt656->stSyncAttr.HsyncDelay, pstBt656->stSyncAttr.VsyncDelay,
                    pstBt656->stSyncAttr.PclkDelay);
            break;
        case E_MI_SNR_MODE_LVDS:
            DBG_OUT("%15s%9s%11s%11s%9s%10s\n", "LvdsAttr", "DataFmt", "HdrVchNum", "HsyncMode", "LaneNum", "SamDelay");
            DBG_OUT("%24d%11d%11d%9d%10d\n", pstLvds->u32DataFormat, pstLvds->u32HdrVirChnNum, pstLvds->u32HsyncMode,
                    pstLvds->u32LaneNum, pstLvds->u32SamplingDelay);
            break;
        default:
            DBG_OUT("%19s%6s%7s%6s%8s%8s%9s\n", "ParallelAttr", "HPol", "PcPol", "VPol", "HDelay", "VDelay", "PcDelay");
            DBG_OUT("%25d%7d%6d%8d%8d%9d\n", pstParallel->stSyncAttr.eHsyncPolarity,
                    pstParallel->stSyncAttr.ePclkPolarity, pstParallel->stSyncAttr.eVsyncPolarity,
                    pstParallel->stSyncAttr.HsyncDelay, pstParallel->stSyncAttr.VsyncDelay,
                    pstParallel->stSyncAttr.PclkDelay);
            break;
    }
}

static MI_S32 MI_SENSOR_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = (*g_pstSnrModDbgParam)->pstSensorProcfsOps;
    MI_SENSOR_IMPL_PadInfo_t *  pstPad;
    MI_SNR_PlaneInfo_t          stPlane;
    MI_SNR_PADInfo_t            stPadInfo;
    MI_SNR_Res_t                stRes;
    MI_BOOL                     bMirror;
    MI_BOOL                     bFlip;
    MI_U32                      u32ResCount;
    MI_U32                      u32Fps;
    MI_U8                       u8Res;
    MI_U32                      i;
    MI_U32                      j;

    DBG_OUT("\r\n-------------------------- start dump Pad info --------------------------------\n");
    for (i = 0; i < SNR_PAD_NUM; i++)
    {
        pstPad = &(*(*g_pstSnrModDbgParam)->pstSensorPadInfo)[i];
        if (pstPad->bEnable != TRUE)
        {
            continue;
        }
        CamOsMemset(&stPadInfo, 0, sizeof(stPadInfo));
        u32Fps      = 0;
        u32ResCount = 0;
        bMirror     = FALSE;
        bFlip       = FALSE;
        pstOps->OnSENSOR_IMPL_GetPadInfo(i, &stPadInfo);
        pstOps->OnSENSOR_IMPL_GetFps(i, &u32Fps);
        pstOps->OnSENSOR_IMPL_QueryResCount(i, &u32ResCount);
        pstOps->OnSENSOR_IMPL_GetOrien(i, &bMirror, &bFlip);

        DBG_OUT("%7s%11s%9s%9s%7s%5s%8s%10s%9s%11s%10s\n", "PadId", "PlaneMode", "bEnable", "bmirror", "bflip", "fps",
                "ResCnt", "intfmode", "hdrmode", "hdrFusion", "planecnt");
        DBG_OUT("%7d%11d%9d%9d%7d%5d%8d%10s%9s%11s%10d\n", i, pstPad->bPlaneMode, pstPad->bEnable, bMirror, bFlip,
                u32Fps, u32ResCount, DBG_NAME(g_apszIntfMode, stPadInfo.eIntfMode),
                DBG_NAME(g_apszHdrMode, stPadInfo.eHDRMode), DBG_NAME(g_apszHdrFusion, stPadInfo.eHDRFusionType),
                stPadInfo.u32PlaneCount);
        MI_SENSOR_DEBUG_DumpIntf(handle, pstPad, stPadInfo.eIntfMode);

        DBG_OUT("%10s%18s%7s%7s%7s%7s%6s%6s%8s%8s\n", "Res", "strResDesc", "CropX", "CropY", "CropW", "CropH", "OutW",
                "OutH", "MaxFps", "MinFps");
        for (u8Res = 0; u8Res < u32ResCount; u8Res++)
        {
            CamOsMemset(&stRes, 0, sizeof(stRes));
            pstOps->OnSENSOR_IMPL_GetRes(i, u8Res, &stRes);
            MI_SENSOR_DEBUG_DumpRes(handle, "", &stRes);
        }
        CamOsMemset(&stRes, 0, sizeof(stRes));
        pstOps->OnSENSOR_IMPL_GetCurRes(i, &u8Res, &stRes);
        MI_SENSOR_DEBUG_DumpRes(handle, "Cur", &stRes);
    }
    DBG_OUT("-------------------------- End dump Pad  info --------------------------------\n");

    DBG_OUT("\r\n-------------------------- start dump plane info --------------------------------\n");
    DBG_OUT("%7s%9s%20s%9s%10s%9s%7s%7s%7s%7s\n", "Padid", "Planeid", "SnrName", "BayerId", "ePixPrec", "eHdrSrc",
            "CropX", "CropY", "CropW", "CropH");
    for (i = 0; i < SNR_PAD_NUM; i++)
    {
        pstPad = &(*(*g_pstSnrModDbgParam)->pstSensorPadInfo)[i];
        for (j = 0; pstPad->bEnable == TRUE && j < SNR_PLANE_NUM; j++)
        {
            CamOsMemset(&stPlane, 0, sizeof(stPlane));
            pstOps->OnSENSOR_IMPL_GetPlaneInfo(i, j, &stPlane);
            DBG_OUT("%7d%9d%20s%9s%10s%9d%7d%7d%7d%7d\n", i, stPlane.u32PlaneID, stPlane.s8SensorName,
                    MI_SYS_Proc_BayerName(stPlane.eBayerId), MI_SYS_Proc_PrecisionName(stPlane.ePixPrecision),
                    stPlane.eHdrSrc, stPlane.stCapRect.u16X, stPlane.stCapRect.u16Y, stPlane.stCapRect.u16Width,
                    stPlane.stCapRect.u16Height);
        }
    }
    return MI_SUCCESS;
}

static mi_sys_ModuleDevProcfsOps_t g_stSnrDbgOps = {
    .OnDumpDevAttr = MI_SENSOR_DEBUG_OnDumpDevAttr,
};

void MI_DEBUG_Sensor_Init(void)
{
    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SNR, &g_stSnrDbgOps, (void ***)&g_pstSnrModDbgParam);
}

void MI_DEBUG_Sensor_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SNR);
}
