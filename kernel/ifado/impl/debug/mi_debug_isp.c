#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "mi_isp_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/isp/mhal_vpe_isp.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "../common/hal_common/hal_isp_cmdq_if.h"
#include "../isp/hal_common/mload_common.h"
#include "../isp/hal_common/ifado/hal_mload.h"
#include "../isp/hal_common/drv_mload.h"
#include "../isp/hal_common/ifado/hal_isp_af.h"
#include "../isp/hal_common/drv_ms_isp_general.h"
#include "../isp/hal_common/drv_ms_rwcfg.h"
#include "../isp/hal_common/ifado/ifado_reg_isp0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp2.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_af1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_af.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_alsc.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_ci.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_ct_spk.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_decomp.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr00.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr01.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr02.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr03.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr04.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr05.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr06.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr07.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dobc.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dpc.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_ee.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_fbcd.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_gain1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_hdr1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_hdr.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_tnr.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_log.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_lsc.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_mlnr0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_mlnr1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_mload.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_patgen.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_pxl0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_pxl1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_rgbir.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_rot.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_shp0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_sta.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_tnr_log.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr2.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr3.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr4.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr5.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr6.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_xnr.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_xvr2.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_xvr.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee10.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee11.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee12.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee2.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yuv0.h"
#include "../isp/hal_common/ifado/hal_isp.h"
#include "../isp/hal_common/ifado/hal_isp_shadow.h"
#include "../isp/hal_common/drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../isp/hal_common/ifado/iq_apiset.h"
#include "mi_isp_ae_datatype.h"
#include "../isp/hal_common/isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../interface/include/sensor/mi_sensor_internal.h"
#include "../isp/hal_common/drv_isp.h"
#include "../isp/hal_common/drv_isp_private.h"
#include "../isp/hal_common/libcamera.h"
#include "../isp/hal_common/isp_utility.h"
#include "../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_internal.h"
#include "../../interface/include/vif/mi_vif_internal.h"
#include "../isp/hal_common/libcamera_private.h"
#include "../isp/hal_common/ifado/hal_interrupt_handler.h"
#include "../isp/mi_isp_impl_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define ISP_DEV_ID      0
#define ISP_CHN_NUM     3
#define ISP_PORT_NUM    2
#define ISP_SUB_CHN_NUM 8
#define ISP_CHN_MAX     (ISP_CHN_NUM - 1)
#define ISP_PORT_MAX    (ISP_PORT_NUM - 1)
#define ISP_ALL_PORTS   0xff

MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

static MI_ISP_ProcfsOps_t *_MI_ISP_DEBUG_GetOps(void)
{
    return (*g_pstIspModDbgParam)->pstIspProcfsOps;
}

static MI_ISP_IMPL_ChnRes_t *_MI_ISP_DEBUG_GetChn(MI_U32 u32Chn)
{
    MI_ISP_IMPL_ChnRes_t *pstChn = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[ISP_DEV_ID].pstChnRes[u32Chn];

    return pstChn && pstChn->bCreate == TRUE ? pstChn : NULL;
}

static MI_ISP_IMPL_ChnRes_t *_MI_ISP_DEBUG_FindChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Chn)
{
    MI_ISP_IMPL_ChnRes_t *pstChn = u32Chn < ISP_CHN_NUM ? _MI_ISP_DEBUG_GetChn(u32Chn) : NULL;

    if (!pstChn)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Chn);
    }
    return pstChn;
}

static MI_ISP_IMPL_PassCommonRes_t *_MI_ISP_DEBUG_FindPass(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Chn)
{
    MI_ISP_IMPL_ChnRes_t *pstChn = _MI_ISP_DEBUG_FindChn(handle, u32Chn);

    return pstChn ? _MI_ISP_DEBUG_GetOps()->OnISP_PASS_GetPassCommonRes(pstChn, E_MI_ISP_PRE_PASSID) : NULL;
}

static MI_ISP_IMPL_PortDebugInfo_t *_MI_ISP_DEBUG_FindPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Chn, MI_U32 u32Port)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPass = _MI_ISP_DEBUG_FindPass(handle, u32Chn);

    return pstPass ? &pstPass->stOutputPortRes[u32Port].stPortDebugInfo : NULL;
}

static MI_S32 _MI_ISP_DEBUG_DumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModRes = (*g_pstIspModDbgParam)->pstIspModRes;
    MI_ISP_IMPL_DevRes_t *pstDev       = &pstModRes->stDevRes[ISP_DEV_ID];
    MI_ISP_IMPL_IsrAttr_t *pstIsr      = &pstDev->stIspIsrAttr;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s\n", "InitCnt", "chip", "version");
    handle.OnPrintOut(handle, "%9d%6d%9d\n", pstModRes->u32InitCnt, pstModRes->eCurrChipIdx, pstModRes->u32ChipRevision);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%11s%9s%8s%4s%6s%5s%10s%14s%9s%12s%15s%15s%13s%8s\n", "DevId", "CreChnNum", "Devmask", "cmdq", "En",
                      "Mode", "num", "VsyncCnt", "FrameDoneCnt", "DropCnt", "CrcFailCnt", "RdmaVfcFailCnt", "3dnrVfcFailCnt",
                      "fifofullcnt", "rstcnt");
    if (pstDev->bCreate == TRUE)
    {
        handle.OnPrintOut(handle, "%7d%11d%9d%8s%4d%6d%5d", u8DevId, pstDev->u8CreateChnlNum, pstDev->stIspDevAttr.u32DevStitchMask,
                          pstDev->pstCmdQInf ? "yes" : "no", pstIsr->bEnIrq, pstIsr->u32IrqEnMode, pstIsr->u32IrqNum);
        handle.OnPrintOut(handle, "%10d%14d%9d%12d%15d%15d%13d%8d\n", pstIsr->u32VsyncCnt, pstIsr->u32FrameDoneCnt, pstIsr->u32FrameDropCnt,
                          pstIsr->u32CrcFailCnt, pstIsr->u32RDMAVFCFailCnt, pstIsr->u323DNRVFCFailCnt, pstIsr->u32FifoFullCnt,
                          pstModRes->pstModuleDbgAttr->stDevDbgAttr[ISP_DEV_ID].u32DevResetCnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP dev %d info --------------------------------\n", u8DevId);
    return MI_SUCCESS;
}

static void _MI_ISP_DEBUG_PrintInterval(MI_SYS_DEBUG_HANDLE_t handle, char *szFmt, const MI_ISP_IMPL_DbgCBFunc_t *pstDbg)
{
    handle.OnPrintOut(handle, szFmt, pstDbg->u64Cnt, pstDbg->u64MaxIntervalEnterTime[0], pstDbg->u64MinIntervalEnterTime[0]);
}

static MI_S32 _MI_ISP_DEBUG_DumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_ProcfsOps_t *pstOps = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    MI_ISP_IMPL_ModuleRes_t *pstModRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_ISP_IMPL_SubChnRes_t *pstSubChn;
    char szPixel[MI_DEBUG_PIXEL_NAME_LEN];
    int i;

    pstModRes = (*g_pstIspModDbgParam)->pstIspModRes;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%7s%7s%8s%8s%21s%11s%10s%10s%8s%6s%7s\n", "DevId", "ChnId", "PassId", "start", "SnrId", "sync3A", "chnNum", "Crop", "InSize", "pixel", "Compress", "Stride", "Atom", "Atom0");
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < ISP_CHN_NUM; i++)
    {
        pstChn = _MI_ISP_DEBUG_GetChn(i);
        if (!pstChn || pstOps->OnISP_PASS_IsSkip(pstChn, E_MI_ISP_PRE_PASSID))
        {
            continue;
        }
        pstPass = pstOps->OnISP_PASS_GetPassCommonRes(pstChn, E_MI_ISP_PRE_PASSID);
        handle.OnPrintOut(handle, "%7d", 0);
        handle.OnPrintOut(handle, "%7d", i);
        handle.OnPrintOut(handle, "%9d", E_MI_ISP_PRE_PASSID);
        handle.OnPrintOut(handle, "%7d", pstChn->bStart);
        handle.OnPrintOut(handle, "%7d", pstChn->stIspChnAttr.u32SensorBindId);
        handle.OnPrintOut(handle, "%8d", pstChn->stIspChnAttr.u32Sync3AType);
        handle.OnPrintOut(handle, "%8d", pstChn->u32TotalMultiChnNum);
        handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstPass->stInputPortRes[0].stInputRect.u16X, pstPass->stInputPortRes[0].stInputRect.u16Y, pstPass->stInputPortRes[0].stInputRect.u16Width, pstPass->stInputPortRes[0].stInputRect.u16Height);
        handle.OnPrintOut(handle, "(%4d,%4d)", pstChn->stSubChnRes[0].stMhalIspInputCfg.u32Width, pstChn->stSubChnRes[0].stMhalIspInputCfg.u32Height);
        MI_DEBUG_PixelName(pstPass->stInputPortRes[0].eInputPixel, szPixel);
        handle.OnPrintOut(handle, "%10s", szPixel);
        handle.OnPrintOut(handle, "%10d", pstPass->stInputPortRes[0].stInputBuffInfo.eCompressMode);
        handle.OnPrintOut(handle, "%8d", pstPass->stInputPortRes[0].stInputBuffInfo.stPlaneBuffInfo[0].u32Stride[0]);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstPass->stAtomTask));
        handle.OnPrintOut(handle, "%7d\n", pstPass->stPassDbgInfo.u32Atom0Cnt);
    }
    handle.OnPrintOut(handle, "\r\n%7s%7s%5s%12s%11s%9s%11s%13s%17s%10s%10s%8s\n", "DevId", "ChnId", "Rot", "bMirr/flip", "3DNRLevel", "HdrMode", "HdrFusion", "HdrExposure", "Ldc(alpha/beta)", "CustMode", "CustFrom", "CustTo");
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < ISP_CHN_NUM; i++)
    {
        pstChn = _MI_ISP_DEBUG_GetChn(i);
        if (!pstChn)
        {
            continue;
        }
        pstSubChn = &pstChn->stSubChnRes[0];
        handle.OnPrintOut(handle, "%7d", 0);
        handle.OnPrintOut(handle, "%7d", i);
        handle.OnPrintOut(handle, "%5d", pstSubChn->stIspChnParam.eRot);
        handle.OnPrintOut(handle, "(%4d,%5d)", pstSubChn->stIspChnParam.bMirror, pstSubChn->stIspChnParam.bFlip);
        handle.OnPrintOut(handle, "%11d", pstSubChn->stIspChnParam.e3DNRLevel);
        handle.OnPrintOut(handle, "%9d", pstSubChn->stIspChnParam.eHDRType);
        handle.OnPrintOut(handle, "%11d", pstSubChn->stIspChnParam.eHDRFusionType);
        handle.OnPrintOut(handle, "%13d", pstSubChn->stIspChnParam.u16HDRExposureMask);
        handle.OnPrintOut(handle, "%4d(%5d,%5d)", pstSubChn->stIspChnParam.bLdcEnable, pstSubChn->stLdcAttr.s32Alpha, pstSubChn->stLdcAttr.s32Beta);
        handle.OnPrintOut(handle, "%10d", pstChn->stCustSegAttr.eMode);
        handle.OnPrintOut(handle, "%10d", pstChn->stCustSegAttr.eFrom);
        handle.OnPrintOut(handle, "%8d\n", pstChn->stCustSegAttr.eTo);
    }
    handle.OnPrintOut(handle, "\r\n %7s%7s%9s%10s%20s%20s%20s%21s%22s%20s%9s%11s\n", "DevId", "ChnId", "PassId", "PTMax/Cur", "PreCnt/MaxIv/MinIv", "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv", "checkout/MaxIv/MinIv", "DeqCnt/MaxIv/MinIv", "DropCnt", "EnqOTNull");
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < ISP_CHN_NUM; i++)
    {
        pstChn = _MI_ISP_DEBUG_GetChn(i);
        if (!pstChn || pstOps->OnISP_PASS_IsSkip(pstChn, E_MI_ISP_PRE_PASSID))
        {
            continue;
        }
        pstPass = pstOps->OnISP_PASS_GetPassCommonRes(pstChn, E_MI_ISP_PRE_PASSID);
        handle.OnPrintOut(handle, "%7d", 0);
        handle.OnPrintOut(handle, "%7d", i);
        handle.OnPrintOut(handle, "%9d", E_MI_ISP_PRE_PASSID);
        handle.OnPrintOut(handle, "%5llu/%4llu", pstPass->stPassDbgInfo.u64IspProcessMaxTime, pstPass->stPassDbgInfo.u64IspProcessCurTime);
        _MI_ISP_DEBUG_PrintInterval(handle, "%6llu/%6llu/%6llu", &pstPass->stPassDbgInfo.stPrePareFuncDbg);
        _MI_ISP_DEBUG_PrintInterval(handle, "%6llu/%6llu/%6llu", &pstPass->stPassDbgInfo.stEnqueFuncDbg);
        _MI_ISP_DEBUG_PrintInterval(handle, "%6llu/%6llu/%6llu", &pstPass->stPassDbgInfo.stBarierFuncDbg);
        _MI_ISP_DEBUG_PrintInterval(handle, "%7llu/%6llu/%6llu", &pstPass->stPassDbgInfo.stCheckInFuncDbg);
        _MI_ISP_DEBUG_PrintInterval(handle, "%8llu/%6llu/%6llu", &pstPass->stPassDbgInfo.stCheckOutFuncDbg);
        _MI_ISP_DEBUG_PrintInterval(handle, "%6llu/%6llu/%6llu", &pstPass->stPassDbgInfo.stDequeFuncDbg);
        handle.OnPrintOut(handle, "%9llu", pstPass->stPassDbgInfo.u64DropTaskCnt);
        handle.OnPrintOut(handle, "%11d\n", pstPass->stPassDbgInfo.u32EnqueOutTaskNullCnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP CHN info -------------------------------\n");
    return MI_SUCCESS;
}

static void _MI_ISP_DEBUG_DumpOutPixel(MI_SYS_DEBUG_HANDLE_t handle, MI_ISP_IMPL_PassOutputRes_t *pstPort, MI_ISP_IMPL_ChnRes_t *pstChn)
{
    char szPixel[MI_DEBUG_PIXEL_NAME_LEN];
    MI_U32 i;

    if (pstPort->bEnable != TRUE)
    {
        handle.OnPrintOut(handle, "%15s\n", "NULL");
        return;
    }
    for (i = 0; i < pstChn->u32TotalMultiChnNum && i < ARRAY_SIZE(pstPort->stOutputBuffInfo.stPlaneBuffInfo); i++)
    {
        MI_DEBUG_PixelName(pstPort->stOutputBuffInfo.stPlaneBuffInfo[i].ePixelFormat, szPixel);
        handle.OnPrintOut(handle, "%*s ", i ? 0 : 14, szPixel);
    }
    handle.OnPrintOut(handle, "\n");
}

static MI_S32 _MI_ISP_DEBUG_DumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_ProcfsOps_t *pstOps = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    MI_ISP_IMPL_ModuleRes_t *pstModRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_PassOutputRes_t *pstPort;
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_ISP_PORT portId;
    int i;

    pstModRes = (*g_pstIspModDbgParam)->pstIspModRes;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%8s%10s%8s%10s%21s%8s%8s%9s%11s%9s%15s\n", "DevId", "ChnId", "PassId", "PortId", "bindtype", "Enable", "Compress", "PortCrop", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps", "Pixel");
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < ISP_CHN_NUM; i++)
    {
        pstChn = _MI_ISP_DEBUG_GetChn(i);
        if (!pstChn || pstOps->OnISP_PASS_IsSkip(pstChn, E_MI_ISP_PRE_PASSID))
        {
            continue;
        }
        pstPass = pstOps->OnISP_PASS_GetPassCommonRes(pstChn, E_MI_ISP_PRE_PASSID);
        for (portId = 0; portId < ISP_PORT_NUM; portId++)
        {
            pstPort = &pstPass->stOutputPortRes[portId];
            handle.OnPrintOut(handle, "%7d", 0);
            handle.OnPrintOut(handle, "%7d", i);
            handle.OnPrintOut(handle, "%9d", E_MI_ISP_PRE_PASSID);
            handle.OnPrintOut(handle, "%8d", portId);
            handle.OnPrintOut(handle, "%10s", MI_DEBUG_BindTypeName(pstPort->stBindSetting.u16BindMode));
            handle.OnPrintOut(handle, "%8d", pstPort->bEnable);
            handle.OnPrintOut(handle, "%10d", pstPort->stOutPutParam.eCompressMode);
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstPort->stOutPutParam.stCropRect.u16X, pstPort->stOutPutParam.stCropRect.u16Y, pstPort->stOutPutParam.stCropRect.u16Width, pstPort->stOutPutParam.stCropRect.u16Height);
            handle.OnPrintOut(handle, "%8d", pstPort->stOutputBuffInfo.stPlaneBuffInfo[0].u32Stride[0]);
            handle.OnPrintOut(handle, "%8llu", pstPort->stPortDebugInfo.u64GetOutputBufferCnt);
            handle.OnPrintOut(handle, "%9llu", pstPort->stPortDebugInfo.u64GetOutputBuffFailCnt);
            handle.OnPrintOut(handle, "%11llu", pstPort->stPortDebugInfo.u64FinishOutputBufferCnt);
            handle.OnPrintOut(handle, "%6d.%02d", pstPort->stPortDebugInfo.u16PortFps, pstPort->stPortDebugInfo.u16FloatFps);
            _MI_ISP_DEBUG_DumpOutPixel(handle, pstPort, pstChn);
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP OUTPUT PORT info -------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdStopChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bOff = !strcmp((char *)argv[2], "OFF");
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseNum((char *)argv[1], ISP_CHN_MAX, &u32Chn) || (!bOff && strcmp((char *)argv[2], "ON")))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_FindChn(handle, u32Chn))
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    handle.OnPrintOut(handle, "Chn %d set stop %s \r\n", u32Chn, argv[2]);
    return bOff ? _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_StartChannel(ISP_DEV_ID, u32Chn)
                : _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_StopChannel(ISP_DEV_ID, u32Chn);
}

static MI_S32 _MI_ISP_DEBUG_CmdDumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, U16_MAX - 1};
    MI_U32 u32Port                = ISP_ALL_PORTS;
    MI_U32 u32OnlyChange          = 0;
    MI_ISP_IMPL_PassDbgInfo_t *pstDbg;
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val) || !au32Val[1]
        || (argc > 4 && !MI_DEBUG_ParseNum((char *)argv[4], 1, &u32OnlyChange))
        || (argc > 5 && !MI_DEBUG_ParseNum((char *)argv[5], ISP_ALL_PORTS, &u32Port)))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0]);
    if (!pstPass)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstDbg = &pstPass->stPassDbgInfo;
    if (!MI_DEBUG_CopyPath((char *)pstDbg->s8DumpFilePath, sizeof(pstDbg->s8DumpFilePath), (char *)argv[3]))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstDbg->bOnlyDumpResChange = u32OnlyChange;
    pstDbg->bDumpPort          = u32Port;
    pstDbg->u16DumpTaskFileNum = au32Val[1];
    handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s bOnlyDumpResChange %d bDumpPort %d\r\n", au32Val[0], au32Val[1],
                      pstDbg->s8DumpFilePath, u32OnlyChange, u32Port);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdSetAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, U8_MAX};
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val) || !au32Val[1])
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0]);
    if (!pstPass)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstPass->u8InitAtomValue = au32Val[1];
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, ISP_PORT_MAX, 1, 1, 1};
    MI_ISP_IMPL_DevRes_t *pstDev  = &(*g_pstIspModDbgParam)->pstIspModRes->stDevRes[ISP_DEV_ID];
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0]);
    if (!pstPass)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstPass->stPassDbgInfo.bClearInputBuffer = au32Val[2];
    pstPass->stPassDbgInfo.bClearDoneBuffer  = au32Val[4];
    return g_mi_sys_internal_apis.mi_sys_SetOutputPortBufClearConf(pstDev->hMiDev, au32Val[0], 0, au32Val[1], au32Val[3]);
}

static MI_S32 _MI_ISP_DEBUG_CmdDebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_U32 u32Level;
    MI_U32 u32Chn;

    if (argc == 2)
    {
        if (!MI_DEBUG_ParseNum((char *)argv[1], U32_MAX, &u32Level))
        {
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
        (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr->stDevDbgAttr[ISP_DEV_ID].u32Dbglev = u32Level;
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", u32Level);
        return MI_SUCCESS;
    }
    if (!MI_DEBUG_ParseNum((char *)argv[1], ISP_CHN_MAX, &u32Chn) || !MI_DEBUG_ParseNum((char *)argv[2], U32_MAX, &u32Level))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, u32Chn);
    if (!pstPass)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstPass->stPassDbgInfo.u32Dbglev = u32Level;
    handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %u \r\n", u32Chn, u32Level);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdSkipFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, U8_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_FindChn(handle, au32Val[0]))
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    handle.OnPrintOut(handle, "ChanID %d skip Frame %d \r\n", au32Val[0], au32Val[1]);
    return _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_SkipFrame(ISP_DEV_ID, au32Val[0], au32Val[1]);
}

static MI_S32 _MI_ISP_DEBUG_CmdClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, 1};
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0]);
    if (!pstPass)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstPass->stPassDbgInfo.bClearBindQ = au32Val[1];
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdFpsTh(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, ISP_PORT_MAX, U16_MAX, U16_MAX};
    MI_ISP_IMPL_PortDebugInfo_t *pstPort;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPort = _MI_ISP_DEBUG_FindPort(handle, au32Val[0], au32Val[1]);
    if (!pstPort)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstPort->u16FpsTh      = au32Val[2];
    pstPort->u16FpsFloatTh = au32Val[3];
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdPtsTh(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, ISP_PORT_MAX, U32_MAX, U32_MAX};
    MI_ISP_IMPL_PortDebugInfo_t *pstPort;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPort = _MI_ISP_DEBUG_FindPort(handle, au32Val[0], au32Val[1]);
    if (!pstPort)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstPort->u64PtsIntervalMinUs = au32Val[2];
    pstPort->u64PtsIntervalMaxUs = au32Val[3];
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, ISP_PORT_MAX, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_FindChn(handle, au32Val[0]))
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", au32Val[0], au32Val[1], au32Val[2]);
    return au32Val[2] ? _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_EnableOutputPort(ISP_DEV_ID, au32Val[0], au32Val[1])
                      : _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_DisableOutputPort(ISP_DEV_ID, au32Val[0], au32Val[1]);
}

static MI_S32 _MI_ISP_DEBUG_CmdSendOneFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, 1};
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0]);
    if (!pstPass)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstPass->stPassDbgInfo.bSendOneFrame = au32Val[1];
    handle.OnPrintOut(handle, "ChanID %d, bSendOneFrame %d \r\n", au32Val[0], au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_ApplyChnParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Chn, MI_ISP_ChnParam_t *pstParam)
{
    MI_ISP_ProcfsOps_t *pstOps = _MI_ISP_DEBUG_GetOps();
    MI_S32 s32Ret;

    handle.OnPrintOut(handle,
                      "chn %d, 3dnrlevel %d, hdr %d, rot %d, bmirror %d, bflip %d, by2bEn %d, HDRFusionType %d, HDRExposureMask %d\n", u32Chn,
                      pstParam->e3DNRLevel, pstParam->eHDRType, pstParam->eRot, pstParam->bMirror, pstParam->bFlip, pstParam->bY2bEnable,
                      pstParam->eHDRFusionType, pstParam->u16HDRExposureMask);
    pstOps->OnISP_IMPL_StopChannel(ISP_DEV_ID, u32Chn);
    s32Ret = pstOps->OnISP_IMPL_SetChnParam(ISP_DEV_ID, u32Chn, pstParam);
    pstOps->OnISP_IMPL_StartChannel(ISP_DEV_ID, u32Chn);
    return s32Ret;
}

static MI_S32 _MI_ISP_DEBUG_GetChnParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Chn, MI_ISP_ChnParam_t *pstParam)
{
    if (!_MI_ISP_DEBUG_FindChn(handle, u32Chn))
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    CamOsMemset(pstParam, 0, sizeof(*pstParam));
    return _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_GetChnParam(ISP_DEV_ID, u32Chn, pstParam);
}

static MI_S32 _MI_ISP_DEBUG_CmdDnrLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, U8_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_ISP_ChnParam_t stParam;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_DEBUG_GetChnParam(handle, au32Val[0], &stParam) != MI_SUCCESS)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    stParam.e3DNRLevel = au32Val[1];
    return _MI_ISP_DEBUG_ApplyChnParam(handle, au32Val[0], &stParam);
}

static MI_S32 _MI_ISP_DEBUG_CmdChnParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32HdrMax[] = {E_MI_ISP_HDR_TYPE_MAX - 1, E_MI_ISP_HDR_FUSION_TYPE_MAX - 1, U16_MAX};
    static const MI_U32 au32RotMax[] = {E_MI_SYS_ROTATE_NUM - 1, 1, 1};
    static const MI_U32 au32AllMax[] = {
        U8_MAX, E_MI_ISP_HDR_TYPE_MAX - 1, E_MI_SYS_ROTATE_NUM - 1, 1, 1, 1, E_MI_ISP_HDR_FUSION_TYPE_MAX - 1, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32AllMax)];
    const char *szWhat = (char *)argv[1];
    MI_ISP_ChnParam_t stParam;
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseNum((char *)argv[2], ISP_CHN_MAX, &u32Chn))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_DEBUG_GetChnParam(handle, u32Chn, &stParam) != MI_SUCCESS)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    if (!strcmp(szWhat, "3dnr") && MI_DEBUG_ParseNum((char *)argv[3], U8_MAX, &au32Val[0]))
    {
        stParam.e3DNRLevel = au32Val[0];
    }
    else if (!strcmp(szWhat, "y2b") && MI_DEBUG_ParseNum((char *)argv[3], 1, &au32Val[0]))
    {
        stParam.bY2bEnable = au32Val[0];
    }
    else if (!strcmp(szWhat, "hdr") && argc > 5 && MI_DEBUG_ParseNums(&argv[3], ARRAY_SIZE(au32HdrMax), au32HdrMax, au32Val))
    {
        stParam.eHDRType           = au32Val[0];
        stParam.eHDRFusionType     = au32Val[1];
        stParam.u16HDRExposureMask = au32Val[2];
    }
    else if (!strcmp(szWhat, "rot") && argc > 5 && MI_DEBUG_ParseNums(&argv[3], ARRAY_SIZE(au32RotMax), au32RotMax, au32Val))
    {
        stParam.eRot    = au32Val[0];
        stParam.bMirror = au32Val[1];
        stParam.bFlip   = au32Val[2];
    }
    else if (!strcmp(szWhat, "all") && argc > 10 && MI_DEBUG_ParseNums(&argv[3], ARRAY_SIZE(au32AllMax), au32AllMax, au32Val))
    {
        stParam.e3DNRLevel         = au32Val[0];
        stParam.eHDRType           = au32Val[1];
        stParam.eRot               = au32Val[2];
        stParam.bMirror            = au32Val[3];
        stParam.bFlip              = au32Val[4];
        stParam.bY2bEnable         = au32Val[5];
        stParam.eHDRFusionType     = au32Val[6];
        stParam.u16HDRExposureMask = au32Val[7];
    }
    else
    {
        handle.OnPrintOut(handle, "cmd count: %d,function cmd : %s,unsupprot,only support 3dnr/hdr/rot/y2b/all.\n", argc, szWhat);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return _MI_ISP_DEBUG_ApplyChnParam(handle, u32Chn, &stParam);
}

static MI_S32 _MI_ISP_DEBUG_CmdResetHw(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_ProcfsOps_t *pstOps = _MI_ISP_DEBUG_GetOps();
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U32 u32Chn;
    MI_U32 i;

    handle.OnPrintOut(handle, "isp dev %d resethw.\n", ISP_DEV_ID);
    for (u32Chn = 0; u32Chn < ISP_CHN_NUM; u32Chn++)
    {
        pstChn = _MI_ISP_DEBUG_GetChn(u32Chn);
        if (!pstChn)
        {
            continue;
        }
        pstOps->OnISP_IMPL_LockChn(pstChn);
        pstOps->OnCOMMON_ISP_Close(ISP_DEV_ID, u32Chn);
        for (i = 0; i < ARRAY_SIZE(pstChn->stSubChnRes); i++)
        {
            pstChn->stSubChnRes[i].bHwReset                    = TRUE;
            pstChn->stSubChnRes[i].stMhalIspInputCfg.u32Width  = 0;
            pstChn->stSubChnRes[i].stMhalIspInputCfg.u32Height = 0;
        }
        pstOps->OnISP_IMPL_UnLockChn(pstChn);
    }
    (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr->stDevDbgAttr[ISP_DEV_ID].u32DevResetCnt++;
    return MI_SUCCESS;
}

static MI_BOOL _MI_ISP_DEBUG_ParseCrop(MI_U8 **argv, MI_SYS_WindowRect_t *pstCrop)
{
    static const MI_U32 au32Max[] = {U16_MAX, U16_MAX, U16_MAX, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(argv, ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return FALSE;
    }
    pstCrop->u16X      = au32Val[0];
    pstCrop->u16Y      = au32Val[1];
    pstCrop->u16Width  = au32Val[2];
    pstCrop->u16Height = au32Val[3];
    return TRUE;
}

static MI_S32 _MI_ISP_DEBUG_CmdOutputParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32IdMax[]  = {ISP_CHN_MAX, ISP_PORT_MAX};
    static const MI_U32 au32FmtMax[] = {E_MI_SYS_PIXEL_FRAME_FORMAT_MAX - 1, E_MI_SYS_COMPRESS_MODE_BUTT - 1};
    MI_ISP_ProcfsOps_t *pstOps       = _MI_ISP_DEBUG_GetOps();
    const char *szWhat               = (char *)argv[1];
    MI_ISP_OutPortParam_t stParam;
    MI_U32 au32Id[ARRAY_SIZE(au32IdMax)];
    MI_U32 au32Val[ARRAY_SIZE(au32FmtMax)];
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32IdMax), au32IdMax, au32Id))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_FindChn(handle, au32Id[0]))
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    CamOsMemset(&stParam, 0, sizeof(stParam));
    s32Ret = pstOps->OnISP_IMPL_GetOutputPortParam(ISP_DEV_ID, au32Id[0], au32Id[1], &stParam);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (!strcmp(szWhat, "pixel") && MI_DEBUG_ParseNum((char *)argv[4], au32FmtMax[0], &au32Val[0]))
    {
        stParam.ePixelFormat = au32Val[0];
    }
    else if (!strcmp(szWhat, "compress") && MI_DEBUG_ParseNum((char *)argv[4], au32FmtMax[1], &au32Val[1]))
    {
        stParam.eCompressMode = au32Val[1];
    }
    else if (!strcmp(szWhat, "all") && argc > 9 && MI_DEBUG_ParseNums(&argv[4], ARRAY_SIZE(au32FmtMax), au32FmtMax, au32Val)
             && _MI_ISP_DEBUG_ParseCrop(&argv[6], &stParam.stCropRect))
    {
        stParam.ePixelFormat  = au32Val[0];
        stParam.eCompressMode = au32Val[1];
    }
    else if (strcmp(szWhat, "crop") || argc < 8 || !_MI_ISP_DEBUG_ParseCrop(&argv[4], &stParam.stCropRect))
    {
        handle.OnPrintOut(handle, "cmd count: %d,function cmd : %s,unsupprot,only support pixel/compress/crop/all.\n", argc, szWhat);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstOps->OnISP_IMPL_DisableOutputPort(ISP_DEV_ID, au32Id[0], au32Id[1]);
    s32Ret = pstOps->OnISP_IMPL_SetOutputPortParam(ISP_DEV_ID, au32Id[0], au32Id[1], &stParam);
    pstOps->OnISP_IMPL_EnableOutputPort(ISP_DEV_ID, au32Id[0], au32Id[1]);
    return s32Ret;
}

static MI_S32 _MI_ISP_DEBUG_CmdCrcMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, 1};
    MI_ISP_IMPL_PortDebugInfo_t *pstPort;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstPort = _MI_ISP_DEBUG_FindPort(handle, au32Val[0], ISP_PORT_MAX);
    if (!pstPort)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    pstPort->bCrcCheck = au32Val[1];
    handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", au32Val[0], ISP_PORT_MAX, au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_FindChn(handle, au32Val[0]))
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    _MI_ISP_DEBUG_GetOps()->OnCOMMON_ISP_PROC_ConfigDataGen(ISP_DEV_ID, au32Val[0], au32Val[1]);
    handle.OnPrintOut(handle, "Dev %d ChanID %d DataGen Set %d \r\n", ISP_DEV_ID, au32Val[0], au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdCmdqTimeout(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModRes     = (*g_pstIspModDbgParam)->pstIspModRes;
    MI_ISP_IMPL_CallusermodeCfg_t *pstCfg = &pstModRes->pstModuleDbgAttr->stDevDbgAttr[ISP_DEV_ID].stCmdqTimeoutDbgCfg[0];
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable) || pstModRes->stDevRes[ISP_DEV_ID].bCreate != TRUE)
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstCfg->bEnable = FALSE;
    CamOsSnprintf(pstCfg->s8KeyWord, sizeof(pstCfg->s8KeyWord), "%s", argv[2]);
    CamOsSnprintf(pstCfg->s8CmdLine, sizeof(pstCfg->s8CmdLine), "%s", argv[3]);
    CamOsSnprintf(pstCfg->s8DumpInfoPath, sizeof(pstCfg->s8DumpInfoPath), "%s", argv[4]);
    pstCfg->bEnable = u32Enable;
    handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable [%d], cmd([%s]\t[%s]\t[%s]). \n", ISP_DEV_ID, pstCfg->bEnable,
                      pstCfg->s8KeyWord, pstCfg->s8CmdLine, pstCfg->s8DumpInfoPath);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdPlaneNum(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Num;

    if (!MI_DEBUG_ParseInt((char *)argv[1], -1, ISP_SUB_CHN_NUM, &s32Num))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr->s32ModuleTotalPlanenum = s32Num;
    handle.OnPrintOut(handle, "ModuleTotalPlanenum %d \r\n", s32Num);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdSetSnrPadSort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U8 au8Map[sizeof(pstChn->u8SensorPadMap)] = {0};
    MI_U32 u32Chn;
    MI_U32 u32Pad;
    MI_U32 i;

    if (argc > 2 + sizeof(au8Map) || !MI_DEBUG_ParseNum((char *)argv[1], ISP_CHN_MAX, &u32Chn))
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstChn = _MI_ISP_DEBUG_FindChn(handle, u32Chn);
    if (!pstChn)
    {
        return MI_ERR_ISP_INVALID_CHNID;
    }
    for (i = 0; i < argc - 2; i++)
    {
        if (!MI_DEBUG_ParseNum((char *)argv[i + 2], ISP_SUB_CHN_NUM - 1, &u32Pad))
        {
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
        au8Map[i] = u32Pad;
        handle.OnPrintOut(handle, "%d : sensorpad_%d \r\n", i, u32Pad);
    }
    CamOsMemcpy(pstChn->u8SensorPadMap, au8Map, sizeof(au8Map));
    return MI_SUCCESS;
}

static const MI_DEBUG_Cmd_t g_astIspCmd[] = {
    {"stopchnl", "[chnid ON/OFF]", 2, _MI_ISP_DEBUG_CmdStopChn},
    {"dumptaskfile", "[chnid Cnt /path bOnlyDumpResChange dumpport]", 3, _MI_ISP_DEBUG_CmdDumpTaskFile},
    {"setatom", "[chnid AtomValue](1 or more)", 2, _MI_ISP_DEBUG_CmdSetAtom},
    {"clearbuf", "[chnid portid bClearInput bclearoutput bcleardonebuff]", 5, _MI_ISP_DEBUG_CmdClearBuf},
    {"debuglv",
     "[level](1:isp api,2:flow,4:check irq done) or [chnid level](1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check "
     "func time,32:check sidebandmsg)",
     1, _MI_ISP_DEBUG_CmdDebugLv},
    {"skipframe", "[chnid skipnum]", 2, _MI_ISP_DEBUG_CmdSkipFrame},
    {"clearbindq", "[chnid bclear]", 2, _MI_ISP_DEBUG_CmdClearBindQ},
    {"fpsth", "[chnid portid fpsint fpsfloat]", 4, _MI_ISP_DEBUG_CmdFpsTh},
    {"ptsth", "[chnid portid minptsinv maxptsinv]", 4, _MI_ISP_DEBUG_CmdPtsTh},
    {"enableport", "[chnid portid bEn]", 3, _MI_ISP_DEBUG_CmdEnablePort},
    {"sendoneframe", "[chnid bEn]", 2, _MI_ISP_DEBUG_CmdSendOneFrame},
    {"dnrlevel", "[chnid e3DNRLevel]", 2, _MI_ISP_DEBUG_CmdDnrLevel},
    {"resethw", "", 0, _MI_ISP_DEBUG_CmdResetHw},
    {"outputparam",
     "[pixel chnid portid pixelmode] or [compress chnid portid compressmode] or [crop chnid portid cropX cropY cropW cropH] or [all chnid "
     "portid pixelmode compressmode cropX cropY cropW cropH]",
     4, _MI_ISP_DEBUG_CmdOutputParam},
    {"crcmode", "[chnid crcmode](0:not used, 1: used)", 2, _MI_ISP_DEBUG_CmdCrcMode},
    {"datagen", "[chnid bEn]", 2, _MI_ISP_DEBUG_CmdDataGen},
    {"cmdqtimeout", "[bEn keyword cmdline dumppath]", 4, _MI_ISP_DEBUG_CmdCmdqTimeout},
    {"chnparam",
     "[3dnr chnid 3dnrlevel] or [hdr chnid hdrmode HDRFusionType HDRExposureMask] or [rot chnid rot mirror flip] or [y2b chnid y2bEn] or "
     "[all chnid 3dnrlevel hdrmode rot mirror flip y2bEn HDRFusionType HDRExposureMask]",
     3, _MI_ISP_DEBUG_CmdChnParam},
    {"planenum", "[module total plane num, -1 for default]", 1, _MI_ISP_DEBUG_CmdPlaneNum},
    {"setsnrpadsort", "[chnid firstShowSnrPadId SecondShowSnrPadId ...]", 2, _MI_ISP_DEBUG_CmdSetSnrPadSort},
};

static MI_S32 _MI_ISP_DEBUG_ExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astIspCmd, ARRAY_SIZE(g_astIspCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stIspOps = {
    .OnDumpDevAttr     = _MI_ISP_DEBUG_DumpDevAttr,
    .OnDumpChannelAttr = _MI_ISP_DEBUG_DumpChannelAttr,
    .OnDumpOutPortAttr = _MI_ISP_DEBUG_DumpOutPortAttr,
    .OnExecCmd         = _MI_ISP_DEBUG_ExecCmd,
    .OnDbgHalInit      = HalIspProcInit,
    .OnDbgHalDeInit    = HalIspProcDeInit,
};

void MI_DEBUG_Isp_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_ISP, "isp", &g_stIspOps, (void ***)&g_pstIspModDbgParam);
}

void MI_DEBUG_Isp_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_ISP);
}
