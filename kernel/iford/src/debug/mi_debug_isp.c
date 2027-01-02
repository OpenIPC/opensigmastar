#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_isp_datatype.h"
#include "isp/mhal_vpe_isp.h"
#include "isp/mi_isp_internal.h"
#include "../common/hal_common/hal_isp_cmdq_if.h"
#include "../isp/hal_common/iford/hal_mload.h"
#include "../isp/hal_common/drv_mload.h"
#include "../isp/hal_common/iford/hal_isp_af.h"
#include "../isp/hal_common/drv_ms_isp_general.h"
#include "../isp/hal_common/drv_ms_rwcfg.h"
#include "../isp/hal_common/iford/iford_reg_isp0.h"
#include "../isp/hal_common/iford/iford_reg_isp1.h"
#include "../isp/hal_common/iford/iford_reg_isp2.h"
#include "../isp/hal_common/iford/iford_reg_isp_af1.h"
#include "../isp/hal_common/iford/iford_reg_isp_af.h"
#include "../isp/hal_common/iford/iford_reg_isp_alsc.h"
#include "../isp/hal_common/iford/iford_reg_isp_ci.h"
#include "../isp/hal_common/iford/iford_reg_isp_ct_spk.h"
#include "../isp/hal_common/iford/iford_reg_isp_decomp.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr00.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr01.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr02.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr03.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr04.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr05.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr06.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr07.h"
#include "../isp/hal_common/iford/iford_reg_isp_dobc.h"
#include "../isp/hal_common/iford/iford_reg_isp_dpc.h"
#include "../isp/hal_common/iford/iford_reg_isp_ee.h"
#include "../isp/hal_common/iford/iford_reg_isp_fbcd.h"
#include "../isp/hal_common/iford/iford_reg_isp_gain1.h"
#include "../isp/hal_common/iford/iford_reg_isp_hdr1.h"
#include "../isp/hal_common/iford/iford_reg_isp_hdr.h"
#include "../isp/hal_common/iford/iford_reg_isp_tnr.h"
#include "../isp/hal_common/iford/iford_reg_isp_log.h"
#include "../isp/hal_common/iford/iford_reg_isp_lsc.h"
#include "../isp/hal_common/iford/iford_reg_isp_mlnr0.h"
#include "../isp/hal_common/iford/iford_reg_isp_mlnr1.h"
#include "../isp/hal_common/iford/iford_reg_isp_mload.h"
#include "../isp/hal_common/iford/iford_reg_isp_patgen.h"
#include "../isp/hal_common/iford/iford_reg_isp_pxl0.h"
#include "../isp/hal_common/iford/iford_reg_isp_pxl1.h"
#include "../isp/hal_common/iford/iford_reg_isp_rgbir.h"
#include "../isp/hal_common/iford/iford_reg_isp_rot.h"
#include "../isp/hal_common/iford/iford_reg_isp_shp0.h"
#include "../isp/hal_common/iford/iford_reg_isp_sta.h"
#include "../isp/hal_common/iford/iford_reg_isp_tnr_log.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr0.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr1.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr2.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr3.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr4.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr5.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr6.h"
#include "../isp/hal_common/iford/iford_reg_isp_xnr.h"
#include "../isp/hal_common/iford/iford_reg_isp_xvr2.h"
#include "../isp/hal_common/iford/iford_reg_isp_xvr.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee0.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee10.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee11.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee12.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee1.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee2.h"
#include "../isp/hal_common/iford/iford_reg_isp_yuv0.h"
#include "../isp/hal_common/iford/hal_isp.h"
#include "../isp/hal_common/iford/hal_isp_shadow.h"
#include "../isp/hal_common/drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../isp/hal_common/iford/iq_apiset.h"
#include "mi_isp_ae_datatype.h"
#include "../isp/hal_common/isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/iford/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "sensor/mi_sensor_internal.h"
#include "../isp/hal_common/drv_isp.h"
#include "../isp/hal_common/drv_isp_private.h"
#include "../isp/hal_common/libcamera.h"
#include "../isp/hal_common/isp_utility.h"
#include "../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_internal.h"
#include "vif/mi_vif_internal.h"
#include "../isp/hal_common/libcamera_private.h"
#include "../isp/hal_common/iford/hal_interrupt_handler.h"
#include "../isp/mi_isp_impl_datatype.h"
#include "hal_debug.h"

#define ISP_DBG_OPS ((*g_pstIspModDbgParam)->pstIspProcfsOps)
#define ISP_DBG_RES ((*g_pstIspModDbgParam)->pstIspModRes)

#define ISP_DBG_MAX_CHN_NUM  4
#define ISP_DBG_MAX_PORT_NUM 3
#define ISP_DBG_SUB_CHN_NUM  8
#define ISP_DBG_PASS_NUM     1

void MI_ISP_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel);
MI_S32 MI_ISP_DEBUG_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugSendOneFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugSkipFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugSet3DNROnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugOutputParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_ProcSetOutputCRCEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_SetCmdqTimeOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugSetChnParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_DebugSetModuleTotalPlaneNum(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_DEBUG_SetSensorPadSort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

MI_SYS_DRV_HANDLE g_miIspDeBugHandle;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astIspDbgFsCmds[20] = {
    {.pu8Cmd = "stopchnl", .fpExecCmd = MI_ISP_DEBUG_DebugStopChnl},
    {.pu8Cmd = "dumptaskfile", .fpExecCmd = MI_ISP_DEBUG_DumpTaskFile},
    {.pu8Cmd = "setatom", .fpExecCmd = MI_ISP_DEBUG_SetInitAtom},
    {.pu8Cmd = "clearbuf", .fpExecCmd = MI_ISP_DEBUG_DebugClearBuf},
    {.pu8Cmd = "debuglv", .fpExecCmd = MI_ISP_DEBUG_DebugLv},
    {.pu8Cmd = "skipframe", .fpExecCmd = MI_ISP_DEBUG_DebugSkipFrame},
    {.pu8Cmd = "clearbindq", .fpExecCmd = MI_ISP_DEBUG_ProcClearBindQ},
    {.pu8Cmd = "fpsth", .fpExecCmd = MI_ISP_DEBUG_ProcSetFpsThreshold},
    {.pu8Cmd = "ptsth", .fpExecCmd = MI_ISP_DEBUG_ProcSetPtsThreshold},
    {.pu8Cmd = "enableport", .fpExecCmd = MI_ISP_DEBUG_DebugEnablePort},
    {.pu8Cmd = "sendoneframe", .fpExecCmd = MI_ISP_DEBUG_DebugSendOneFrame},
    {.pu8Cmd = "dnrlevel", .fpExecCmd = MI_ISP_DEBUG_DebugSet3DNROnOff},
    {.pu8Cmd = "resethw", .fpExecCmd = MI_ISP_DEBUG_DebugResetDev},
    {.pu8Cmd = "outputparam", .fpExecCmd = MI_ISP_DEBUG_DebugOutputParam},
    {.pu8Cmd = "crcmode", .fpExecCmd = MI_ISP_DEBUG_ProcSetOutputCRCEn},
    {.pu8Cmd = "datagen", .fpExecCmd = MI_ISP_DEBUG_DebugDataGen},
    {.pu8Cmd = "cmdqtimeout", .fpExecCmd = MI_ISP_DEBUG_SetCmdqTimeOutInfo},
    {.pu8Cmd = "chnparam", .fpExecCmd = MI_ISP_DEBUG_DebugSetChnParam},
    {.pu8Cmd = "planenum", .fpExecCmd = MI_ISP_DEBUG_DebugSetModuleTotalPlaneNum},
    {.pu8Cmd = "setsnrpadsort", .fpExecCmd = MI_ISP_DEBUG_SetSensorPadSort},
};

static __always_inline MI_ISP_IMPL_ChnRes_t *_MI_ISP_DEBUG_GetChnRes(MI_ISP_DEV devId, MI_U32 u32ChnId)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    if (u32ChnId >= ISP_DBG_MAX_CHN_NUM)
    {
        return NULL;
    }
    pstChnRes = ISP_DBG_RES->stDevRes[devId].pstChnRes[u32ChnId];
    return pstChnRes && pstChnRes->bCreate == TRUE ? pstChnRes : NULL;
}

MI_S32 MI_ISP_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return 0;
}

MI_S32 MI_ISP_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = (*g_pstIspModDbgParam)->pstIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_DevRes_t *pstDev;

    MI_BUG_ON(124, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s\n", "InitCnt", "chip", "version");
    handle.OnPrintOut(handle, "%9d", pstModuRes->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pstModuRes->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d\n", pstModuRes->u32ChipRevision);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%11s%9s%8s%4s%6s%5s%10s%14s%9s%12s%15s%15s%13s%8s\n", "DevId", "CreChnNum", "Devmask", "cmdq", "En", "Mode", "num", "VsyncCnt",
                      "FrameDoneCnt", "DropCnt", "CrcFailCnt", "RdmaVfcFailCnt", "3dnrVfcFailCnt", "fifofullcnt", "rstcnt");
    pstModuRes = (*g_pstIspModDbgParam)->pstIspModRes;
    pstDev = &pstModuRes->stDevRes[0];
    pstDevDbgAttr = &pstModuRes->pstModuleDbgAttr->stDevDbgAttr[pstDev->devId];
    if (pstDev->bCreate == TRUE)
    {
        handle.OnPrintOut(handle, "%7d", u8DevId);
        handle.OnPrintOut(handle, "%11d", pstDev->u8CreateChnlNum);
        handle.OnPrintOut(handle, "%9d", pstDev->stIspDevAttr.u32DevStitchMask);
        handle.OnPrintOut(handle, "%px", pstDev->pstCmdQInf);
        handle.OnPrintOut(handle, "%4d", pstDev->stIspIsrAttr.bEnIrq);
        handle.OnPrintOut(handle, "%6d", pstDev->stIspIsrAttr.u32IrqEnMode);
        handle.OnPrintOut(handle, "%5d", pstDev->stIspIsrAttr.u32IrqNum);
        handle.OnPrintOut(handle, "%10d", pstDev->stIspIsrAttr.u32VsyncCnt);
        handle.OnPrintOut(handle, "%14d", pstDev->stIspIsrAttr.u32FrameDoneCnt);
        handle.OnPrintOut(handle, "%9d", pstDev->stIspIsrAttr.u32FrameDropCnt);
        handle.OnPrintOut(handle, "%12d", pstDev->stIspIsrAttr.u32CrcFailCnt);
        handle.OnPrintOut(handle, "%15d", pstDev->stIspIsrAttr.u32RDMAVFCFailCnt);
        handle.OnPrintOut(handle, "%15d", pstDev->stIspIsrAttr.u323DNRVFCFailCnt);
        handle.OnPrintOut(handle, "%13d", pstDev->stIspIsrAttr.u32FifoFullCnt);
        handle.OnPrintOut(handle, "%8d\n", pstDevDbgAttr->u32DevResetCnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP dev %d info --------------------------------\n", u8DevId);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *        pstDevInfo = pUsrData;
    MI_ISP_DEV                    devId = pstDevInfo->devId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = ISP_DBG_RES->pstModuleDbgAttr;
    MI_ISP_IMPL_ChnRes_t *        pstChnRes;
    MI_ISP_CHANNEL                chnId;
    MI_U32                        u32SubChnId;

    if (!ISP_DBG_OPS->OnISP_IMPL_LockChn || !ISP_DBG_OPS->OnCOMMON_ISP_Close || !ISP_DBG_OPS->OnISP_IMPL_UnLockChn)
    {
        DBG_ERR(1167, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    handle.OnPrintOut(handle, "isp dev %d resethw.\n", devId);
    for (chnId = 0; chnId < ISP_DBG_MAX_CHN_NUM; chnId++)
    {
        pstChnRes = ISP_DBG_RES->stDevRes[pstDevInfo->devId].pstChnRes[chnId];
        if (!pstChnRes || pstChnRes->bCreate != TRUE)
        {
            continue;
        }
        ISP_DBG_OPS->OnISP_IMPL_LockChn(pstChnRes);
        for (u32SubChnId = 0; u32SubChnId < ISP_DBG_SUB_CHN_NUM; u32SubChnId++)
        {
            ISP_DBG_OPS->OnCOMMON_ISP_Close(pstDevInfo->devId, chnId);
            pstChnRes->stSubChnRes[u32SubChnId].bHwReset                    = TRUE;
            pstChnRes->stSubChnRes[u32SubChnId].stMhalIspInputCfg.u32Width  = 0;
            pstChnRes->stSubChnRes[u32SubChnId].stMhalIspInputCfg.u32Height = 0;
        }
        ISP_DBG_OPS->OnISP_IMPL_UnLockChn(pstChnRes);
    }
    pstModuleDbgAttr->stDevDbgAttr[devId].u32DevResetCnt++;
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_U8 chnId,                 u8InitAtom;
    MI_U8                        u8PassId = 0;

    MI_BUG_ON(666, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(670, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    u8InitAtom = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (argc > 3)
    {
        u8PassId = CamOsStrtoul((char *)argv[3], NULL, 10);
        if (u8PassId >= ISP_DBG_PASS_NUM)
        {
            handle.OnPrintOut(handle, "argv[2] is %d error[0~2].\n", u8PassId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }
    }
    pstPassCommonRes = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
    pstPassCommonRes->u8InitAtomValue = u8InitAtom;
    g_mi_sys_internal_apis.mi_sys_SetMaxEnqueueTasks(pstDevInfo->hMiDev, 0, chnId, u8InitAtom);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_U8 chnId, portId,         u8UserHoldBuffer;
    MI_BOOL bClearInputBuffer,   bClearDoneBuffer;
    MI_U8                        u8PassId = 0;

    MI_BUG_ON(728, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(732, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 6)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    portId = CamOsStrtoul((char *)argv[2], NULL, 10);
    bClearInputBuffer = CamOsStrtoul((char *)argv[3], NULL, 10);
    u8UserHoldBuffer = CamOsStrtoul((char *)argv[4], NULL, 10);
    bClearDoneBuffer = CamOsStrtoul((char *)argv[5], NULL, 10);
    if (argc > 6)
    {
        u8PassId = CamOsStrtoul((char *)argv[6], NULL, 10);
    }
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes || portId >= ISP_DBG_MAX_PORT_NUM || u8PassId >= ISP_DBG_PASS_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] passID[%d] is not Supported or not Create.\n", chnId, u8PassId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstPassCommonRes = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChnRes, u8PassId);
    pstPassCommonRes->stPassDbgInfo.bClearInputBuffer = bClearInputBuffer;
    pstPassCommonRes->stPassDbgInfo.bClearDoneBuffer  = bClearDoneBuffer;
    g_mi_sys_internal_apis.mi_sys_SetOutputPortBufClearConf(pstDevInfo->hMiDev, chnId, 0, portId, u8UserHoldBuffer);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_CHANNEL               chnId;
    MI_U32                       u32DbgLv;

    MI_BUG_ON(784, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(788, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc == 2)
    {
        ISP_DBG_RES->pstModuleDbgAttr->stDevDbgAttr[pstDevInfo->devId].u32Dbglev = CamOsStrtoul((char *)argv[1], NULL, 10);
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", ISP_DBG_RES->pstModuleDbgAttr->stDevDbgAttr[pstDevInfo->devId].u32Dbglev);
        return MI_SUCCESS;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "isp set loglevel: chn, loglevel \n");
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32DbgLv = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstPassCommonRes = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
    pstPassCommonRes->stPassDbgInfo.u32Dbglev = u32DbgLv;
    handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %u \r\n", chnId, u32DbgLv);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_U8 chnId,          portId;
    MI_U16                u16Enable;

    MI_BUG_ON(841, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_IMPL_EnableOutputPort || !ISP_DBG_OPS->OnISP_IMPL_DisableOutputPort)
    {
        DBG_ERR(846, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set portenable, channel port bEnable\n");
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    portId = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16Enable = CamOsStrtoul((char *)argv[3], NULL, 10);
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes || portId >= ISP_DBG_MAX_PORT_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (u16Enable == 1)
    {
        ISP_DBG_OPS->OnISP_IMPL_EnableOutputPort(pstDevInfo->devId, chnId, portId);
    }
    else
    {
        ISP_DBG_OPS->OnISP_IMPL_DisableOutputPort(pstDevInfo->devId, chnId, portId);
    }
    handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", chnId, portId, u16Enable);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugSendOneFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_U8                        chnId;
    MI_U8                        bSendOneFrame;

    MI_BUG_ON(895, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(899, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set send oneframe, channel bsend\n");
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    bSendOneFrame = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstPassCommonRes = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
    pstPassCommonRes->stPassDbgInfo.bSendOneFrame = bSendOneFrame;
    handle.OnPrintOut(handle, "ChanID %d, bSendOneFrame %d \r\n", chnId, bSendOneFrame);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugSkipFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_U8 chnId,          u8SkipCnt;

    MI_BUG_ON(941, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_IMPL_SkipFrame)
    {
        DBG_ERR(945, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "Isp set skipframe, channel skipcnt\n");
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8SkipCnt = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    ISP_DBG_OPS->OnISP_IMPL_SkipFrame(pstDevInfo->devId, chnId, u8SkipCnt);
    handle.OnPrintOut(handle, "ChanID %d skip Frame %d \r\n", chnId, u8SkipCnt);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_CHANNEL               chnId;
    MI_BOOL                      bClearBindQ;
    MI_U8                        u8PassId = 0;

    MI_BUG_ON(982, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(986, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    bClearBindQ = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (argc > 3)
    {
        u8PassId = CamOsStrtoul((char *)argv[3], NULL, 10);
    }
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes || u8PassId >= ISP_DBG_PASS_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] pass[%d] is not Supported or not Create.\n", chnId, u8PassId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstPassCommonRes = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChnRes, u8PassId);
    pstPassCommonRes->stPassDbgInfo.bClearBindQ = bClearBindQ;
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_CHANNEL               chnId;
    MI_ISP_PORT                  portId;
    MI_U16 u16FpsTh,             u16FpsFloatTh;
    MI_U32                       u32PassId = 0;

    MI_BUG_ON(1029, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(1033, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 5)
    {
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    portId = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16FpsTh = CamOsStrtoul((char *)argv[3], NULL, 10);
    u16FpsFloatTh = CamOsStrtoul((char *)argv[4], NULL, 10);
    if (argc > 5)
    {
        u32PassId = CamOsStrtoul((char *)argv[5], NULL, 10);
    }
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes || portId >= ISP_DBG_MAX_PORT_NUM || u32PassId >= ISP_DBG_PASS_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] passId[%d] port[%d] is not Supported or not Create.\n", chnId, u32PassId, portId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstPassCommonRes = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->stOutPortRes[portId].ePassId);
    pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u16FpsTh      = u16FpsTh;
    pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u16FpsFloatTh = u16FpsFloatTh;
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_CHANNEL               chnId;
    MI_ISP_PORT                  portId;
    MI_U32 u32MinUs,             u32MaxUs;
    MI_U32                       u32PassId = 0;

    MI_BUG_ON(1082, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(1086, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 5)
    {
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    portId = CamOsStrtoul((char *)argv[2], NULL, 10);
    u32MinUs = CamOsStrtoul((char *)argv[3], NULL, 10);
    u32MaxUs = CamOsStrtoul((char *)argv[4], NULL, 10);
    if (argc > 5)
    {
        u32PassId = CamOsStrtoul((char *)argv[5], NULL, 10);
    }
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes || portId >= ISP_DBG_MAX_PORT_NUM || u32PassId >= ISP_DBG_PASS_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] passId[%d] port[%d] is not Supported or not Create.\n", chnId, u32PassId, portId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstPassCommonRes = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->stOutPortRes[portId].ePassId);
    pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u64PtsIntervalMaxUs = u32MaxUs;
    pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u64PtsIntervalMinUs = u32MinUs;
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugSet3DNROnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevInfo = pUsrData;
    MI_ISP_ChnParam_t     stChnParam;
    MI_ISP_CHANNEL        chnId;
    MI_U8                 u8Level;

    CamOsMemset(&stChnParam, 0, sizeof(stChnParam));
    if (!ISP_DBG_OPS->OnISP_IMPL_GetChnParam || !ISP_DBG_OPS->OnISP_IMPL_StopChannel || !ISP_DBG_OPS->OnISP_IMPL_SetChnParam || !ISP_DBG_OPS->OnISP_IMPL_StartChannel)
    {
        DBG_ERR(1136, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8Level = CamOsStrtoul((char *)argv[2], NULL, 10);
    ISP_DBG_OPS->OnISP_IMPL_GetChnParam(pstDevInfo->devId, chnId, &stChnParam);
    stChnParam.e3DNRLevel = u8Level;
    ISP_DBG_OPS->OnISP_IMPL_StopChannel(pstDevInfo->devId, chnId);
    ISP_DBG_OPS->OnISP_IMPL_SetChnParam(pstDevInfo->devId, chnId, &stChnParam);
    ISP_DBG_OPS->OnISP_IMPL_StartChannel(pstDevInfo->devId, chnId);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_ProcSetOutputCRCEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_ChnRes_t *pstChn = NULL;
    MI_ISP_IMPL_PassId_e ePassId = E_MI_ISP_PRE_PASSID;
    MI_U32 u32Chn;
    MI_BOOL bEnable;

    MI_BUG_ON(1286, !handle.OnPrintOut);
    MI_BUG_ON(1287, !pUsrData);
    if (!ISP_DBG_OPS->OnISP_TRANS_FuncToPassId || !ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(1291, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    u32Chn = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (u32Chn < ISP_DBG_MAX_CHN_NUM)
    {
        pstChn = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[pstDevRes->devId].pstChnRes[u32Chn];
    }
    if (!pstChn || pstChn->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Chn);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    ISP_DBG_OPS->OnISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_DMA420, pstChn, &ePassId);
    pstPass = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChn, ePassId);
    bEnable = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstPass->stOutputPortRes[1].stPortDebugInfo.bCrcCheck = bEnable;
    handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", u32Chn, 1, bEnable);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *    pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *    pstChnRes;
    MI_ISP_IMPL_SubChnRes_t * pstSubChnRes;
    MHalVpeIspDatagenConfig_t stDatagenCfg;
    MI_BOOL                   bDataGenEnable;
    MI_U8                     chnId;
    MI_U32                    u32SubChnId;

    MI_BUG_ON(1331, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnCOMMON_ISP_PROC_ConfigDataGen)
    {
        DBG_ERR(1335, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    bDataGenEnable = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "dev[%d],channelID[%d] is not Supported or not Create.\n", pstDevInfo->devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    for (u32SubChnId = 0; u32SubChnId < ISP_DBG_SUB_CHN_NUM; u32SubChnId++)
    {
        pstSubChnRes = &pstChnRes->stSubChnRes[u32SubChnId];
        CamOsMemset(&stDatagenCfg, 0, sizeof(stDatagenCfg));
        stDatagenCfg.u32DevId   = pstDevInfo->devId;
        stDatagenCfg.u32Channel = pstSubChnRes->u32SubChnId;
        stDatagenCfg.u32Width   = pstSubChnRes->stMhalIspInputCfg.u32Width;
        stDatagenCfg.u32Height  = pstSubChnRes->stMhalIspInputCfg.u32Height;
        stDatagenCfg.ePixelFmt  = pstSubChnRes->stMhalIspInputCfg.ePixelFormat;
        stDatagenCfg.bEnable    = bDataGenEnable;
        ISP_DBG_OPS->OnCOMMON_ISP_PROC_ConfigDataGen(pstDevInfo->devId, chnId, bDataGenEnable);
    }
    handle.OnPrintOut(handle, "Dev %d ChanID %d DataGen Set %d \r\n", pstDevInfo->devId, chnId, bDataGenEnable);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugSetModuleTotalPlaneNum(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char *pcVal;
    MI_ISP_IMPL_ModuleDbglAttr_t *pVal;

    MI_BUG_ON(1522, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", (u32)argc);
        handle.OnPrintOut(handle, "VPE set portenable, channel port bEnable\n");
    }
    else
    {
        pVal = (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr;
        pcVal = (char *)CamOsStrtoul((char *)argv[1], NULL, 10);
        pVal->s32ModuleTotalPlanenum = (MI_S32)pcVal;
        handle.OnPrintOut(handle, "ModuleTotalPlanenum %d \r\n", pcVal);
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_DebugOutputParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevInfo = pUsrData;
    MI_ISP_OutPortParam_t stIspOutputParam;
    MI_ISP_CHANNEL        chnId;
    MI_ISP_PORT           portId;

    MI_BUG_ON(1204, !handle.OnPrintOut);
    MI_BUG_ON(1205, !pstDevInfo);
    if (!ISP_DBG_OPS->OnISP_IMPL_GetOutputPortParam || !ISP_DBG_OPS->OnISP_IMPL_DisableOutputPort || !ISP_DBG_OPS->OnISP_IMPL_SetOutputPortParam || !ISP_DBG_OPS->OnISP_IMPL_EnableOutputPort)
    {
        DBG_ERR(1209, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d,need count: %d.\n", argc, 3);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    CamOsMemset(&stIspOutputParam, 0, sizeof(stIspOutputParam));
    chnId = CamOsStrtoul((char *)argv[2], NULL, 10);
    portId = CamOsStrtoul((char *)argv[3], NULL, 10);
    ISP_DBG_OPS->OnISP_IMPL_GetOutputPortParam(pstDevInfo->devId, chnId, portId, &stIspOutputParam);
    if (!CamOsStrncmp("pixel", (char *)argv[1], 5) && argc > 4)
    {
        stIspOutputParam.ePixelFormat = CamOsStrtoul((char *)argv[4], NULL, 10);
    }
    else if (!CamOsStrncmp("compress", (char *)argv[1], 8) && argc > 4)
    {
        stIspOutputParam.eCompressMode = CamOsStrtoul((char *)argv[4], NULL, 10);
    }
    else if (!CamOsStrncmp("crop", (char *)argv[1], 4) && argc > 7)
    {
        stIspOutputParam.stCropRect.u16X      = CamOsStrtoul((char *)argv[4], NULL, 10);
        stIspOutputParam.stCropRect.u16Y      = CamOsStrtoul((char *)argv[5], NULL, 10);
        stIspOutputParam.stCropRect.u16Width  = CamOsStrtoul((char *)argv[6], NULL, 10);
        stIspOutputParam.stCropRect.u16Height = CamOsStrtoul((char *)argv[7], NULL, 10);
    }
    else if (!CamOsStrncmp("all", (char *)argv[1], 3) && argc > 9)
    {
        stIspOutputParam.ePixelFormat         = CamOsStrtoul((char *)argv[4], NULL, 10);
        stIspOutputParam.eCompressMode        = CamOsStrtoul((char *)argv[5], NULL, 10);
        stIspOutputParam.stCropRect.u16X      = CamOsStrtoul((char *)argv[6], NULL, 10);
        stIspOutputParam.stCropRect.u16Y      = CamOsStrtoul((char *)argv[7], NULL, 10);
        stIspOutputParam.stCropRect.u16Width  = CamOsStrtoul((char *)argv[8], NULL, 10);
        stIspOutputParam.stCropRect.u16Height = CamOsStrtoul((char *)argv[9], NULL, 10);
    }
    else
    {
        handle.OnPrintOut(handle, "cmd count: %d,function cmd : %s,unsupprot,only support pixel/compress/crop/all.\n", argc, argv[1]);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    ISP_DBG_OPS->OnISP_IMPL_DisableOutputPort(pstDevInfo->devId, chnId, portId);
    ISP_DBG_OPS->OnISP_IMPL_SetOutputPortParam(pstDevInfo->devId, chnId, portId, &stIspOutputParam);
    ISP_DBG_OPS->OnISP_IMPL_EnableOutputPort(pstDevInfo->devId, chnId, portId);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugSetChnParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevInfo = pUsrData;
    MI_ISP_ChnParam_t     stChnParam;
    MI_ISP_CHANNEL        chnId;

    if (!ISP_DBG_OPS->OnISP_IMPL_GetChnParam || !ISP_DBG_OPS->OnISP_IMPL_StopChannel || !ISP_DBG_OPS->OnISP_IMPL_SetChnParam || !ISP_DBG_OPS->OnISP_IMPL_StartChannel)
    {
        DBG_ERR(1440, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    CamOsMemset(&stChnParam, 0, sizeof(stChnParam));
    chnId = CamOsStrtoul((char *)argv[2], NULL, 10);
    ISP_DBG_OPS->OnISP_IMPL_GetChnParam(pstDevInfo->devId, chnId, &stChnParam);
    if (!CamOsStrncmp("3dnr", (char *)argv[1], 4))
    {
        stChnParam.e3DNRLevel = CamOsStrtoul((char *)argv[3], NULL, 10);
    }
    else if (!CamOsStrncmp("hdr", (char *)argv[1], 3) && argc > 5)
    {
        stChnParam.eHDRType           = CamOsStrtoul((char *)argv[3], NULL, 10);
        stChnParam.eHDRFusionType     = CamOsStrtoul((char *)argv[4], NULL, 10);
        stChnParam.u16HDRExposureMask = CamOsStrtoul((char *)argv[5], NULL, 10);
    }
    else if (!CamOsStrncmp("rot", (char *)argv[1], 3) && argc > 5)
    {
        stChnParam.eRot    = CamOsStrtoul((char *)argv[3], NULL, 10);
        stChnParam.bMirror = CamOsStrtoul((char *)argv[4], NULL, 10);
        stChnParam.bFlip   = CamOsStrtoul((char *)argv[5], NULL, 10);
    }
    else if (!CamOsStrncmp("y2b", (char *)argv[1], 3))
    {
        stChnParam.bY2bEnable = CamOsStrtoul((char *)argv[3], NULL, 10);
    }
    else if (!CamOsStrncmp("all", (char *)argv[1], 3) && argc > 10)
    {
        stChnParam.e3DNRLevel         = CamOsStrtoul((char *)argv[3], NULL, 10);
        stChnParam.eHDRType           = CamOsStrtoul((char *)argv[4], NULL, 10);
        stChnParam.eRot               = CamOsStrtoul((char *)argv[5], NULL, 10);
        stChnParam.bMirror            = CamOsStrtoul((char *)argv[6], NULL, 10);
        stChnParam.bFlip              = CamOsStrtoul((char *)argv[7], NULL, 10);
        stChnParam.bY2bEnable         = CamOsStrtoul((char *)argv[8], NULL, 10);
        stChnParam.eHDRFusionType     = CamOsStrtoul((char *)argv[9], NULL, 10);
        stChnParam.u16HDRExposureMask = CamOsStrtoul((char *)argv[10], NULL, 10);
    }
    else
    {
        handle.OnPrintOut(handle, "cmd count: %d,function cmd : %s,unsupprot,only support 3dnr/hdr/rot/y2b/all.\n", argc, argv[1]);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    handle.OnPrintOut(handle, "chn %d, 3dnrlevel %d, hdr %d, rot %d, bmirror %d, bflip %d, by2bEn %d, HDRFusionType %d, HDRExposureMask %d\n", chnId,
                      stChnParam.e3DNRLevel, stChnParam.eHDRType, stChnParam.eRot, stChnParam.bMirror, stChnParam.bFlip, stChnParam.bY2bEnable,
                      stChnParam.eHDRFusionType, stChnParam.u16HDRExposureMask);
    ISP_DBG_OPS->OnISP_IMPL_StopChannel(pstDevInfo->devId, chnId);
    ISP_DBG_OPS->OnISP_IMPL_SetChnParam(pstDevInfo->devId, chnId, &stChnParam);
    ISP_DBG_OPS->OnISP_IMPL_StartChannel(pstDevInfo->devId, chnId);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevInfo = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDbgInfo;
    MI_U8                        chnId;
    MI_U8                        u8PassId = 0;
    MI_U16                       u16DumpTaskFileNum;

    MI_BUG_ON(569, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(573, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE DumpTaskFile chnid  num filepath.\n");
        return MI_SUCCESS;
    }
    chnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnRes = _MI_ISP_DEBUG_GetChnRes(pstDevInfo->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc > 4)
    {
        u8PassId = CamOsStrtoul((char *)argv[4], NULL, 10);
        if (u8PassId >= ISP_DBG_PASS_NUM)
        {
            handle.OnPrintOut(handle, "argv[2] is %d error[0~2].\n", u8PassId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }
    }
    pstPassCommonRes = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
    pstPassDbgInfo   = &pstPassCommonRes->stPassDbgInfo;
    u16DumpTaskFileNum = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (u16DumpTaskFileNum == 0 || u16DumpTaskFileNum == 0xffff)
    {
        handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16DumpTaskFileNum);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstPassDbgInfo->u16DumpTaskFileNum = u16DumpTaskFileNum;
    if (CamOsStrlen((char *)argv[3]) <= sizeof(pstPassDbgInfo->s8DumpFilePath))
    {
        CamOsStrncpy((char *)pstPassDbgInfo->s8DumpFilePath, (char *)argv[3], CamOsStrlen((char *)argv[3]) + 1);
    }
    else
    {
        handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[3], sizeof(pstPassDbgInfo->s8DumpFilePath));
    }
    if (argc > 5)
    {
        pstPassDbgInfo->bOnlyDumpResChange = (MI_U16)CamOsStrtoul((char *)argv[5], NULL, 10) != 0;
        handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstPassDbgInfo->bOnlyDumpResChange);
    }
    if (argc > 6)
    {
        pstPassDbgInfo->bDumpPort = (MI_S16)CamOsStrtoul((char *)argv[6], NULL, 10);
        handle.OnPrintOut(handle, "bDumpPort = %d\n", pstPassDbgInfo->bDumpPort);
    }
    handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", chnId, u16DumpTaskFileNum, pstPassDbgInfo->s8DumpFilePath);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_SetCmdqTimeOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *         pstDevInfo = pUsrData;
    MI_ISP_IMPL_ModuleDbglAttr_t * pstModuleDbgAttr = ISP_DBG_RES->pstModuleDbgAttr;
    MI_ISP_IMPL_CallusermodeCfg_t *pstCfg = &pstModuleDbgAttr->stDevDbgAttr[pstDevInfo->devId].stCmdqTimeoutDbgCfg[0];

    MI_BUG_ON(1396, !handle.OnPrintOut);
    MI_BUG_ON(1397, !pstDevInfo);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (pstDevInfo->devId != 0 || ISP_DBG_RES->stDevRes[pstDevInfo->devId].bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "devID[%d] is not Supported or not Create.\n", pstDevInfo->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstCfg->bEnable = CamOsStrtoul((char *)argv[1], NULL, 10);
    CamOsSnprintf(pstCfg->s8KeyWord, sizeof(pstCfg->s8KeyWord), "%s", argv[2]);
    CamOsSnprintf(pstCfg->s8CmdLine, sizeof(pstCfg->s8CmdLine), "%s", argv[3]);
    CamOsSnprintf(pstCfg->s8DumpInfoPath, sizeof(pstCfg->s8DumpInfoPath), "%s", argv[4]);
    handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable [%d], cmd([%s]\t[%s]\t[%s]). \n", pstDevInfo->devId, pstCfg->bEnable, pstCfg->s8KeyWord,
                      pstCfg->s8CmdLine, pstCfg->s8DumpInfoPath);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_SetSensorPadSort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_U8 au8SensorPadSort[8] = {0};
    MI_U32 u32ChnId;
    MI_U8 u8Index;

    MI_BUG_ON(1550, !handle.OnPrintOut);
    if ((MI_U8)(argc - 2) >= ARRAY_SIZE(au8SensorPadSort))
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_SUCCESS;
    }
    u32ChnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnRes = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[u8DevId].pstChnRes[u32ChnId];
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "Can'T get chnRes!\n");
        return MI_SUCCESS;
    }
    for (u8Index = 0; u8Index < argc - 2; u8Index++)
    {
        au8SensorPadSort[u8Index] = CamOsStrtoul((char *)argv[u8Index + 2], NULL, 10);
        handle.OnPrintOut(handle, "%d : sensorpad_%d \r\n", u8Index, au8SensorPadSort[u8Index]);
    }
    CamOsMemcpy(pstChnRes->u8SensorPadMap, au8SensorPadSort, sizeof(au8SensorPadSort));
    return MI_SUCCESS;
}

void MI_ISP_TRANS_BayerIdToString(MI_SYS_BayerId_e eBayerId, char *sBayerId)
{
    static const char *const apcBayer[] = {"RG", "GR", "BG", "GB", "R0", "G0", "B0", "G1", "G2", "I0", "G3", "I1", "MAX"};

    CamOsSprintf(sBayerId, "%s", (MI_U32)eBayerId <= E_MI_SYS_PIXEL_BAYERID_MAX ? apcBayer[eBayerId] : "ERROR");
}

void MI_ISP_TRANS_PixelDataPrecToString(MI_SYS_DataPrecision_e eDataPre, char *sDataPre)
{
    static const char *const apcPrec[] = {"8BPP", "10BPP", "12BPP", "14BPP", "16BPP", "MAX"};

    CamOsSprintf(sDataPre, "%s", (MI_U32)eDataPre <= E_MI_SYS_DATA_PRECISION_MAX ? apcPrec[eDataPre] : "ERROR");
}

MI_S32 MI_ISP_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_S32 s32Val;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    int v0_00;
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    int s32Val2;
    MI_S8 s8Pixel[128];

    CamOsMemset(s8Pixel, 0, 0x80);
    MI_BUG_ON(184, !handle.OnPrintOut);
    if (((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_IsSkip == NULL) || ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == NULL))
    {
        DBG_ERR(187, "isp func pointer no register\n");
        s32Val = MI_ERR_ISP_NOT_SUPPORT;
    }
    else
    {
        handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP CHN info --------------------------------\n" );
        handle.OnPrintOut(handle, "%7s%7s%9s%7s%7s%8s%8s%21s%11s%10s%10s%8s%6s%7s\n", "DevId", "ChnId", "PassId", "start", "SnrId", "sync3A", "chnNum", "Crop", "InSize", "pixel", "Compress", "Stride", "Atom", "Atom0");
        pstModuleRes = (*g_pstIspModDbgParam)->pstIspModRes;
        if (pstModuleRes->stDevRes[0].bCreate == 1)
        {
            s32Val2 = 0;
            do
            {
                pstChnRes = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[pstModuleRes->stDevRes[0].devId].pstChnRes [s32Val2];
                if (((pstChnRes) && (pstChnRes->bCreate == 1)) && ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_IsSkip(pstChnRes, E_MI_ISP_PRE_PASSID) == 0))
                {
                    pstPassCommonRes = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
                    handle.OnPrintOut(handle, "%7d", 0);
                    handle.OnPrintOut(handle, "%7d", s32Val2);
                    handle.OnPrintOut(handle, "%9d", 0);
                    handle.OnPrintOut(handle, "%7d", pstChnRes->bStart);
                    handle.OnPrintOut(handle, "%7d", pstChnRes->stIspChnAttr.u32SensorBindId);
                    handle.OnPrintOut(handle, "%8d", pstChnRes->stIspChnAttr.u32Sync3AType);
                    handle.OnPrintOut(handle, "%8d", pstChnRes->u32TotalMultiChnNum);
                    handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", (u32)pstPassCommonRes->stInputPortRes[0].stInputRect.u16X, (u32)pstPassCommonRes->stInputPortRes[0].stInputRect.u16Y, (u32)pstPassCommonRes->stInputPortRes[0].stInputRect.u16Width, (u32)pstPassCommonRes->stInputPortRes[0].stInputRect.u16Height);
                    handle.OnPrintOut(handle, "(%4d,%4d)", pstChnRes->stSubChnRes[0].stMhalIspInputCfg.u32Width, pstChnRes->stSubChnRes[0].stMhalIspInputCfg.u32Height);
                    MI_ISP_TRANS_PixelToString(pstPassCommonRes->stInputPortRes[0].eInputPixel, (char *)s8Pixel);
                    handle.OnPrintOut(handle, "%10s", s8Pixel);
                    handle.OnPrintOut(handle, "%10d", pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.eCompressMode);
                    handle.OnPrintOut(handle, "%8d", pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.stPlaneBuffInfo[0].u32Stride[0]);
                    v0_00 = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
                    handle.OnPrintOut(handle, "%6d", v0_00);
                    handle.OnPrintOut(handle, "%7d\n", pstPassCommonRes->stPassDbgInfo.u32Atom0Cnt);
                }
                s32Val2++;
            } while (s32Val2 != 4);
        }
        handle.OnPrintOut(handle, "\r\n%7s%7s%5s%12s%11s%9s%11s%13s%10s%10s%8s\n", "DevId", "ChnId", "Rot", "bMirr/flip", "3DNRLevel", "HdrMode", "HdrFusion", "HdrExposure", "CustMode", "CustFrom", "CustTo");
        pstModuleRes = (*g_pstIspModDbgParam)->pstIspModRes;
        if (pstModuleRes->stDevRes[0].bCreate == 1)
        {
            s32Val2 = 0;
            do
            {
                pstChnRes = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[pstModuleRes->stDevRes[0].devId].pstChnRes [s32Val2];
                if ((pstChnRes) && (pstChnRes->bCreate == 1))
                {
                    handle.OnPrintOut(handle, "%7d", 0);
                    handle.OnPrintOut(handle, "%7d", s32Val2);
                    handle.OnPrintOut(handle, "%5d", pstChnRes->stSubChnRes[0].stIspChnParam.eRot);
                    handle.OnPrintOut(handle, "(%4d,%5d)", (u32)pstChnRes->stSubChnRes[0].stIspChnParam.bMirror, (u32)pstChnRes->stSubChnRes[0].stIspChnParam.bFlip);
                    handle.OnPrintOut(handle, "%11d", pstChnRes->stSubChnRes[0].stIspChnParam.e3DNRLevel);
                    handle.OnPrintOut(handle, "%9d", pstChnRes->stSubChnRes[0].stIspChnParam.eHDRType);
                    handle.OnPrintOut(handle, "%11d", pstChnRes->stSubChnRes[0].stIspChnParam.eHDRFusionType);
                    handle.OnPrintOut(handle, "%13d", (u32)pstChnRes->stSubChnRes[0].stIspChnParam.u16HDRExposureMask);
                    handle.OnPrintOut(handle, "%10d", pstChnRes->stCustSegAttr.eMode);
                    handle.OnPrintOut(handle, "%10d", pstChnRes->stCustSegAttr.eFrom);
                    handle.OnPrintOut(handle, "%8d\n", pstChnRes->stCustSegAttr.eTo);
                }
                s32Val2++;
            } while (s32Val2 != 4);
        }
        handle.OnPrintOut(handle, "\r\n %7s%7s%9s%10s%20s%20s%20s%21s%22s%20s%9s%11s\n", "DevId", "ChnId", "PassId", "PTMax/Cur", "PreCnt/MaxIv/MinIv", "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv", "checkout/MaxIv/MinIv", "DeqCnt/MaxIv/MinIv", "DropCnt", "EnqOTNull");
        pstModuleRes = (*g_pstIspModDbgParam)->pstIspModRes;
        if (pstModuleRes->stDevRes[0].bCreate == 1)
        {
            s32Val2 = 0;
            do
            {
                pstChnRes = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[pstModuleRes->stDevRes[0].devId].pstChnRes [s32Val2];
                if (((pstChnRes) && (pstChnRes->bCreate == 1)) && ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_IsSkip(pstChnRes, E_MI_ISP_PRE_PASSID) == 0))
                {
                    pstPassCommonRes = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
                    handle.OnPrintOut(handle, "%7d", 0);
                    handle.OnPrintOut(handle, "%7d", s32Val2);
                    handle.OnPrintOut(handle, "%9d", 0);
                    handle.OnPrintOut(handle, "%5llu/%4llu", pstPassCommonRes->stPassDbgInfo.u64IspProcessMaxTime, pstPassCommonRes->stPassDbgInfo.u64IspProcessCurTime);
                    handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstPassCommonRes->stPassDbgInfo.stPrePareFuncDbg.u64Cnt, pstPassCommonRes->stPassDbgInfo.stPrePareFuncDbg.u64MaxIntervalEnterTime[0], pstPassCommonRes->stPassDbgInfo.stPrePareFuncDbg.u64MinIntervalEnterTime[0]);
                    handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstPassCommonRes->stPassDbgInfo.stEnqueFuncDbg.u64Cnt, pstPassCommonRes->stPassDbgInfo.stEnqueFuncDbg.u64MaxIntervalEnterTime[0], pstPassCommonRes->stPassDbgInfo.stEnqueFuncDbg.u64MinIntervalEnterTime[0]);
                    handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstPassCommonRes->stPassDbgInfo.stBarierFuncDbg.u64Cnt, pstPassCommonRes->stPassDbgInfo.stBarierFuncDbg.u64MaxIntervalEnterTime[0], pstPassCommonRes->stPassDbgInfo.stBarierFuncDbg.u64MinIntervalEnterTime[0]);
                    handle.OnPrintOut(handle, "%7llu/%6llu/%6llu", pstPassCommonRes->stPassDbgInfo.stCheckInFuncDbg.u64Cnt, pstPassCommonRes->stPassDbgInfo.stCheckInFuncDbg.u64MaxIntervalEnterTime[0], pstPassCommonRes->stPassDbgInfo.stCheckInFuncDbg.u64MinIntervalEnterTime[0]);
                    handle.OnPrintOut(handle, "%8llu/%6llu/%6llu", pstPassCommonRes->stPassDbgInfo.stCheckOutFuncDbg.u64Cnt, pstPassCommonRes->stPassDbgInfo.stCheckOutFuncDbg.u64MaxIntervalEnterTime[0], pstPassCommonRes->stPassDbgInfo.stCheckOutFuncDbg.u64MinIntervalEnterTime[0]);
                    handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg.u64Cnt, pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg.u64MaxIntervalEnterTime[0], pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg.u64MinIntervalEnterTime[0]);
                    handle.OnPrintOut(handle, "%9llu", pstPassCommonRes->stPassDbgInfo.u64DropTaskCnt);
                    handle.OnPrintOut(handle, "%11d\n", pstPassCommonRes->stPassDbgInfo.u32EnqueOutTaskNullCnt);
                }
                s32Val2++;
            } while (s32Val2 != 4);
        }
        handle.OnPrintOut(handle, "-------------------------- End dump ISP CHN info -------------------------------\n");
        s32Val = 0;
    }
    return s32Val;
}

static MI_S32 _MI_ISP_DEBUG_PrintOutputPixelFormat(MI_SYS_DEBUG_HANDLE_t handle, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_PORT portId, MI_ISP_IMPL_ChnRes_t *pstChnInfo)
{
    char szPixel[128];
    char szList[128];
    MI_U8 i;

    CamOsMemset(szPixel, 0, sizeof(szPixel));
    CamOsMemset(szList, 0, sizeof(szList));
    if (pstPassCommonRes->stOutputPortRes[portId].bEnable != TRUE)
    {
        handle.OnPrintOut(handle, "%15s\n", "NULL");
        return MI_SUCCESS;
    }
    for (i = 0; i < pstChnInfo->u32TotalMultiChnNum; i++)
    {
        MI_ISP_TRANS_PixelToString(pstPassCommonRes->stOutputPortRes[portId].stOutputBuffInfo.stPlaneBuffInfo[i].ePixelFormat, szPixel);
        CamOsStrcat(szList, szPixel);
        CamOsStrcat(szList, " ");
    }
    handle.OnPrintOut(handle, "%15s\n", szList);
    return MI_SUCCESS;
}

void MI_ISP_TRANS_BindTypeToString(MI_SYS_BindType_e eBindType, char *sBindType)
{
    char *pcName;

    switch (eBindType)
    {
        case E_MI_SYS_BIND_TYPE_REALTIME:
            pcName = "Real";
            break;
        case E_MI_SYS_BIND_TYPE_HW_RING:
            pcName = "Ring";
            break;
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            pcName = "Frame";
            break;
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            pcName = "HWASYNC";
            break;
        default:
            pcName = "ERROR";
            break;
    }
    CamOsSprintf(sBindType, "%s", pcName);
}

MI_S32 MI_ISP_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_PassOutputRes_t *pstPort;
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_ISP_PORT portId;
    char szBindType[128];
    int i;

    CamOsMemset(szBindType, 0, sizeof(szBindType));
    MI_BUG_ON(397, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_PASS_IsSkip || !ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(400, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstModRes = (*g_pstIspModDbgParam)->pstIspModRes;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%8s%10s%8s%10s%21s%8s%8s%9s%11s%9s%15s\n", "DevId", "ChnId", "PassId", "PortId", "bindtype", "Enable", "Compress", "PortCrop", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps", "Pixel");
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < ISP_DBG_MAX_CHN_NUM; i++)
    {
        pstChn = pstModRes->stDevRes[pstModRes->stDevRes[0].devId].pstChnRes[i];
        if (!pstChn || pstChn->bCreate != TRUE || ISP_DBG_OPS->OnISP_PASS_IsSkip(pstChn, E_MI_ISP_PRE_PASSID))
        {
            continue;
        }
        pstPass = ISP_DBG_OPS->OnISP_PASS_GetPassCommonRes(pstChn, E_MI_ISP_PRE_PASSID);
        for (portId = 0; portId < ISP_DBG_MAX_PORT_NUM; portId++)
        {
            pstPort = &pstPass->stOutputPortRes[portId];
            handle.OnPrintOut(handle, "%7d", 0);
            handle.OnPrintOut(handle, "%7d", i);
            handle.OnPrintOut(handle, "%9d", E_MI_ISP_PRE_PASSID);
            handle.OnPrintOut(handle, "%8d", portId);
            MI_ISP_TRANS_BindTypeToString(pstPort->stBindSetting.u16BindMode, szBindType);
            handle.OnPrintOut(handle, "%10s", szBindType);
            handle.OnPrintOut(handle, "%8d", pstPort->bEnable);
            handle.OnPrintOut(handle, "%10d", pstPort->stOutPutParam.eCompressMode);
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstPort->stOutPutParam.stCropRect.u16X, pstPort->stOutPutParam.stCropRect.u16Y, pstPort->stOutPutParam.stCropRect.u16Width, pstPort->stOutPutParam.stCropRect.u16Height);
            handle.OnPrintOut(handle, "%8d", pstPort->stOutputBuffInfo.stPlaneBuffInfo[0].u32Stride[0]);
            handle.OnPrintOut(handle, "%8llu", pstPort->stPortDebugInfo.u64GetOutputBufferCnt);
            handle.OnPrintOut(handle, "%9llu", pstPort->stPortDebugInfo.u64GetOutputBuffFailCnt);
            handle.OnPrintOut(handle, "%11llu", pstPort->stPortDebugInfo.u64FinishOutputBufferCnt);
            handle.OnPrintOut(handle, "%6d.%02d", pstPort->stPortDebugInfo.u16PortFps, pstPort->stPortDebugInfo.u16FloatFps);
            _MI_ISP_DEBUG_PrintOutputPixelFormat(handle, pstPass, portId, pstChn);
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP OUTPUT PORT info -------------------------\n");
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_BUG_ON(472, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n stopchnl         [chnid ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n dumptaskfile     [chnid Cnt /path/ passid bOnlyDumpResChange bdumpport];\n");
    handle.OnPrintOut(handle, "\r\n setatom          [chnid AtomValue];\n");
    handle.OnPrintOut(handle, "\r\n clearbuf         [chnid portid bClearInput bclearoutput bcleardonebuff passid];\n");
    handle.OnPrintOut(handle, "\r\n debuglv          [level](1:isp api,2:flow,4:check irq done) \n");
    handle.OnPrintOut(handle, "                      [chnid][level] (1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check func time,32:check sidebandmsg)\n");
    handle.OnPrintOut(handle, "\r\n enableport       [chnid portid bEn];\n");
    handle.OnPrintOut(handle, "\r\n skipframe        [chnid skipnum];\n");
    handle.OnPrintOut(handle, "\r\n clearbindq       [chnid bclear passid];\n");
    handle.OnPrintOut(handle, "\r\n fpsth            [chnid portid fpsint fpsfloat passid];\n");
    handle.OnPrintOut(handle, "\r\n ptsth            [chnid portid minptsinv maxptsinv passid];\n");
    handle.OnPrintOut(handle, "\r\n sendoneframe     [chnid bEn];\n");
    handle.OnPrintOut(handle, "\r\n dnrlevel         [chnid e3DNRLevel];\n");
    handle.OnPrintOut(handle, "\r\n resethw          ;\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [pixel chnid portid pixelmode];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [compress chnid portid compressmode];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [crop chnid portid cropX cropY cropW cropH];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [all chnid portid pixelmode compressmode cropX cropY cropW cropH];\n");
    handle.OnPrintOut(handle, "\r\n crcmode          [chnid crcmode](0:not used, 1: used);\n");
    handle.OnPrintOut(handle, "\r\n cmdqtimeout      [bEn keyword cmdline dumppath];\n");
    handle.OnPrintOut(handle, "\r\n datagen          [chnid, bEn];\n");
    handle.OnPrintOut(handle, "\r\n chnparam         [chnid 3dnrlevel hdr rot mirror flip y2bEn];\n");
    handle.OnPrintOut(handle, "\r\n chnparam         [3dnr chnid 3dnrlevel];\n");
    handle.OnPrintOut(handle, "\r\n chnparam         [hdr chnid hdrmode HDRFusionType HDRExposureMask];\n");
    handle.OnPrintOut(handle, "\r\n chnparam         [rot chnid rot mirror flip];\n");
    handle.OnPrintOut(handle, "\r\n chnparam         [y2b chnid y2bEn];\n");
    handle.OnPrintOut(handle, "\r\n chnparam         [all chnid 3dnrlevel hdrmode rot mirror flip y2bEn HDRFusionType HDRExposureMask];\n");
    handle.OnPrintOut(handle, "\r\n planenum      [module total plane num];\n");
    handle.OnPrintOut(handle, "\r\n setsnrpadsort      [chnid firstShowSnrPadId SecondShowSnrPadId ...];\n");
    return 0;
}

MI_S32 MI_ISP_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int i;

    for (i = 0; i < 20; i++)
    {
        if (g_astIspDbgFsCmds[i].fpExecCmd
            && !CamOsStrncmp((char *)argv[0], g_astIspDbgFsCmds[i].pu8Cmd, CamOsStrlen(g_astIspDbgFsCmds[i].pu8Cmd) + 1))
        {
            g_astIspDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            return MI_SUCCESS;
        }
    }
    DBG_ERR(1617, "no parsed cmd\n");
    MI_ISP_DEBUG_OnHelp(handle, u8DevId, pUsrData);
    return MI_SUCCESS;
}

void MI_DEBUG_Isp_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 s32Res;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(1631, "fail to alloc mem\n");
    }
    else
    {
        CamOsMemset(pRegFunc, 0, 0x20);
        pRegFunc->OnDumpDevAttr = MI_ISP_DEBUG_OnDumpDevAttr;
        pRegFunc->OnDumpChannelAttr = MI_ISP_DEBUG_OnDumpChannelAttr;
        pRegFunc->OnDumpInputPortAttr = MI_ISP_DEBUG_OnDumpInputPortAttr;
        pRegFunc->OnDumpOutPortAttr = MI_ISP_DEBUG_OnDumpOutPortAttr;
        pRegFunc->OnExecCmd = MI_ISP_DEBUG_ProcOnExecCmd;
        pRegFunc->OnDbgHalInit = HalIspProcInit;
        pRegFunc->OnDbgHalDeInit = HalIspProcDeInit;
        s32Res = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_ISP, pRegFunc, (void ***)&g_pstIspModDbgParam);
        if (s32Res == 0)
        {
            if (g_pstIspModDbgParam != (MI_ISP_ModDbgParams_t **)0)
            {
                CamOsMemRelease(pRegFunc);
                CamOsPrintf("mi isp debug init success\n");
                return;
            }
            CamOsMemRelease(pRegFunc);
            DBG_ERR(1667, "isp debug param set fail\n");
        }
        else
        {
            CamOsMemRelease(pRegFunc);
            DBG_ERR(1661, "isp debug ops register fail\n");
        }
    }
}

void MI_DEBUG_Isp_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_ISP);
    CamOsPrintf("mi isp debug deinit success\n");
}

MI_S32 MI_ISP_DEBUG_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChn = NULL;
    MI_U8 u8Chn;

    MI_BUG_ON(520, !handle.OnPrintOut);
    if (!ISP_DBG_OPS->OnISP_IMPL_StopChannel || !ISP_DBG_OPS->OnISP_IMPL_StartChannel)
    {
        DBG_ERR(524, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE stop chn ON/OFF \n");
        return MI_SUCCESS;
    }
    u8Chn = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (u8Chn < ISP_DBG_MAX_CHN_NUM)
    {
        pstChn = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[pstDevRes->devId].pstChnRes[u8Chn];
    }
    if (!pstChn || pstChn->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "chn %d, not created \n", u8Chn);
        return MI_SUCCESS;
    }
    if (CamOsStrncmp((char *)argv[2], "ON", 3) == 0)
    {
        ISP_DBG_OPS->OnISP_IMPL_StopChannel(pstDevRes->devId, u8Chn);
    }
    else if (CamOsStrncmp((char *)argv[2], "OFF", 4) == 0)
    {
        ISP_DBG_OPS->OnISP_IMPL_StartChannel(pstDevRes->devId, u8Chn);
    }
    handle.OnPrintOut(handle, "Chn %d set stop %s \r\n", u8Chn, argv[2]);
    return MI_SUCCESS;
}

void MI_ISP_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    MI_U32 u32Bayer = ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE;
    char szBayer[128];
    char szPrec[128];
    const char *pcName;

    CamOsMemset(szBayer, 0, sizeof(szBayer));
    CamOsMemset(szPrec, 0, sizeof(szPrec));
    if (u32Bayer < 60)
    {
        MI_ISP_TRANS_BayerIdToString(u32Bayer % 12, szBayer);
        MI_ISP_TRANS_PixelDataPrecToString(u32Bayer / 12, szPrec);
        CamOsSprintf(sPixel, "%s_%s", szBayer, szPrec);
        return;
    }
    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            pcName = "YUV422YUYV";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            pcName = "YUV422UYVY";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            pcName = "YUV422YVYU";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            pcName = "YUV422VYUY";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            pcName = "ARGB8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            pcName = "ABGR8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            pcName = "BGRA8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            pcName = "RGB565";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            pcName = "ARGB1555";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            pcName = "ARGB4444";
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB101010:
            pcName = "RGB101010";
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            pcName = "I2";
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            pcName = "I4";
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            pcName = "I8";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            pcName = "YUV422SP";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            pcName = "YUV420SP";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            pcName = "NV21";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
            pcName = "TILE420";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            pcName = "YUV422P";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            pcName = "YUV420P";
            break;
        case E_MI_SYS_PIXEL_FRAME_GRAY8:
            pcName = "GRAY8";
            break;
        case E_MI_SYS_PIXEL_FRAME_FORMAT_MAX:
            pcName = "MAX";
            break;
        default:
            CamOsSprintf(sPixel, "%s_%s", szBayer, szPrec);
            return;
    }
    CamOsSprintf(sPixel, "%s", pcName);
}
