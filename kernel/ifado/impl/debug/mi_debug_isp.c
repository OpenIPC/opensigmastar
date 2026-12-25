#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_isp_datatype.h"
#include "../../interface/include/isp/mhal_vpe_isp.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "../common/hal_common/hal_isp_cmdq_if.h"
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
#include "hal_debug.h"

void MI_ISP_TRANS_BayerIdToString(MI_SYS_BayerId_e eBayerId, char *sBayerId);
void MI_ISP_TRANS_PixelDataPrecToString(MI_SYS_DataPrecision_e eDataPre, char *sDataPre);
void MI_ISP_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel);
void MI_ISP_TRANS_BindTypeToString(MI_SYS_BindType_e eBindType, char *sBindType);
MI_S32 MI_ISP_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
MI_S32 MI_ISP_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
MI_S32 MI_ISP_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_ISP_DEBUG_PrintOutputPixelFormat(MI_SYS_DEBUG_HANDLE_t handle, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_PORT portId, MI_ISP_IMPL_ChnRes_t *pstChnInfo);
MI_S32 MI_ISP_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
MI_S32 MI_ISP_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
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
MI_S32 MI_ISP_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_DEBUG_Isp_Init(void);
void MI_DEBUG_Isp_DeInit(void);
static void _MI_ISP_DEBUG_PrintInterval(MI_SYS_DEBUG_HANDLE_t handle, const char *szFmt, const MI_ISP_IMPL_DbgCBFunc_t *pstDbg);

MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

MI_SYS_DRV_HANDLE g_miIspDeBugHandle;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astIspDbgFsCmds[] = {
    {"stopchnl", MI_ISP_DEBUG_DebugStopChnl},
    {"dumptaskfile", MI_ISP_DEBUG_DumpTaskFile},
    {"setatom", MI_ISP_DEBUG_SetInitAtom},
    {"clearbuf", MI_ISP_DEBUG_DebugClearBuf},
    {"debuglv", MI_ISP_DEBUG_DebugLv},
    {"skipframe", MI_ISP_DEBUG_DebugSkipFrame},
    {"clearbindq", MI_ISP_DEBUG_ProcClearBindQ},
    {"fpsth", MI_ISP_DEBUG_ProcSetFpsThreshold},
    {"ptsth", MI_ISP_DEBUG_ProcSetPtsThreshold},
    {"enableport", MI_ISP_DEBUG_DebugEnablePort},
    {"sendoneframe", MI_ISP_DEBUG_DebugSendOneFrame},
    {"dnrlevel", MI_ISP_DEBUG_DebugSet3DNROnOff},
    {"resethw", MI_ISP_DEBUG_DebugResetDev},
    {"outputparam", MI_ISP_DEBUG_DebugOutputParam},
    {"crcmode", MI_ISP_DEBUG_ProcSetOutputCRCEn},
    {"datagen", MI_ISP_DEBUG_DebugDataGen},
    {"cmdqtimeout", MI_ISP_DEBUG_SetCmdqTimeOutInfo},
    {"chnparam", MI_ISP_DEBUG_DebugSetChnParam},
    {"planenum", MI_ISP_DEBUG_DebugSetModuleTotalPlaneNum},
    {"setsnrpadsort", MI_ISP_DEBUG_SetSensorPadSort},
};

MI_S32 MI_ISP_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return 0;
}

MI_S32 MI_ISP_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pVal;
    MI_ISP_DEV stISPDEV;
    MI_ISP_IMPL_ModuleDbglAttr_t *pVal2;
    char *pcVal;
    char *pcVal2;
    u8 *pu8Val;
    u8 *pu8Val2;
    u8 *pu8Val3;
    u8 *pu8Val4;
    char *pcVal3;
    char *pcVal4;
    char *pcVal5;
    char *pcVal6;
    char *pcVal7;
    char *pcVal8;
    char *pcVal9;
    char *pcVal10;

    pVal = (*g_pstIspModDbgParam)->pstIspModRes;
    MI_BUG_ON(124, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s\n", "InitCnt", "chip", "version");
    handle.OnPrintOut(handle, "%9d", pVal->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pVal->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d\n", pVal->u32ChipRevision);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP Dev info --------------------------------\n");
    pcVal10 = "rstcnt";
    pcVal9 = "fifofullcnt";
    pcVal8 = "3dnrVfcFailCnt";
    pcVal7 = "RdmaVfcFailCnt";
    pcVal6 = "CrcFailCnt";
    pcVal5 = "DropCnt";
    pcVal4 = "FrameDoneCnt";
    pcVal3 = "VsyncCnt";
    pu8Val4 = "num";
    pu8Val3 = "Mode";
    pu8Val2 = "En";
    pu8Val = "cmdq";
    pcVal2 = "Devmask";
    pcVal = "CreChnNum";
    handle.OnPrintOut(handle, "%7s%11s%9s%8s%4s%6s%5s%10s%14s%9s%12s%15s%15s%13s%8s\n", "DevId", "CreChnNum", "Devmask", "cmdq", "En", "Mode", "num", "VsyncCnt", "FrameDoneCnt", "DropCnt", "CrcFailCnt", "RdmaVfcFailCnt", "3dnrVfcFailCnt", "fifofullcnt", "rstcnt");
    pVal = (*g_pstIspModDbgParam)->pstIspModRes;
    pVal2 = pVal->pstModuleDbgAttr;
    stISPDEV = pVal->stDevRes[0].devId;
    if (pVal->stDevRes[0].bCreate == 0x01)
    {
        handle.OnPrintOut(handle, "%7d", (u32)u8DevId);
        handle.OnPrintOut(handle, "%11d", (u32)pVal->stDevRes[0].u8CreateChnlNum);
        handle.OnPrintOut(handle, "%9d", pVal->stDevRes[0].stIspDevAttr.u32DevStitchMask);
        handle.OnPrintOut(handle, "%px", pVal->stDevRes[0].pstCmdQInf);
        handle.OnPrintOut(handle, "%4d", (u32)pVal->stDevRes[0].stIspIsrAttr.bEnIrq);
        handle.OnPrintOut(handle, "%6d", pVal->stDevRes[0].stIspIsrAttr.u32IrqEnMode);
        handle.OnPrintOut(handle, "%5d", pVal->stDevRes[0].stIspIsrAttr.u32IrqNum);
        handle.OnPrintOut(handle, "%10d", pVal->stDevRes[0].stIspIsrAttr.u32VsyncCnt);
        handle.OnPrintOut(handle, "%14d", pVal->stDevRes[0].stIspIsrAttr.u32FrameDoneCnt);
        handle.OnPrintOut(handle, "%9d", pVal->stDevRes[0].stIspIsrAttr.u32FrameDropCnt);
        handle.OnPrintOut(handle, "%12d", pVal->stDevRes[0].stIspIsrAttr.u32CrcFailCnt);
        handle.OnPrintOut(handle, "%15d", pVal->stDevRes[0].stIspIsrAttr.u32RDMAVFCFailCnt);
        handle.OnPrintOut(handle, "%15d", pVal->stDevRes[0].stIspIsrAttr.u323DNRVFCFailCnt);
        handle.OnPrintOut(handle, "%13d", pVal->stDevRes[0].stIspIsrAttr.u32FifoFullCnt);
        handle.OnPrintOut(handle, "%8d\n", pVal2->stDevDbgAttr[stISPDEV].u32DevResetCnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP dev %d info --------------------------------\n", (u32)u8DevId);
    return 0;
}

MI_S32 MI_ISP_DEBUG_DebugResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 stS32;
    MI_ISP_ProcfsOps_t *pVal;
    MI_ISP_IMPL_ChnRes_t *pVal2;
    MI_ISP_IMPL_ChnRes_t *pVal3;
    int s32Val;
    MI_ISP_IMPL_ModuleDbglAttr_t *pVal4;
    MI_ISP_CHANNEL stISPCHANNEL;

    s32Val = *(int *)((int)pUsrData + 0x8c);
    pVal = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    pVal4 = (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr;
    if (((pVal->OnISP_IMPL_LockChn == (void *)0) || (pVal->OnCOMMON_ISP_Close == (void *)0)) || (pVal->OnISP_IMPL_UnLockChn == (void *)0))
    {
        DBG_ERR(1168, "isp func pointer no register\n");
        stS32 = -0x5ff87ff8;
    }
    else
    {
        stISPCHANNEL = 0;
        handle.OnPrintOut(handle, "isp dev %d resethw.\n", s32Val);
        do
        {
            pVal2 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[stISPCHANNEL];
            if ((pVal2 != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal2->bCreate == 0x01))
            {
                (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_LockChn(pVal2);
                pVal3 = pVal2;
                do
                {
                    (*g_pstIspModDbgParam)->pstIspProcfsOps->OnCOMMON_ISP_Close(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), stISPCHANNEL);
                    pVal3->stSubChnRes[0].bHwReset = 0x01;
                    pVal3->stSubChnRes[0].stMhalIspInputCfg.u32Width = 0;
                    pVal3->stSubChnRes[0].stMhalIspInputCfg.u32Height = 0;
                    pVal3 = (MI_ISP_IMPL_ChnRes_t *)&pVal3->stSubChnRes[0].stMhalIspInputCfg.bForceIspSclAckEnable;
                } while ((MI_ISP_IMPL_ChnRes_t *)&pVal2->stSubChnRes[7].stMhalIspInputCfg.bForceIspSclAckEnable != pVal3);
                (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_UnLockChn(pVal2);
            }
            stISPCHANNEL++;
        } while (stISPCHANNEL != 3);
        stS32 = 0;
        pVal4->stDevDbgAttr[s32Val].u32DevResetCnt = pVal4->stDevDbgAttr[s32Val].u32DevResetCnt + 1;
    }
    return stS32;
}

MI_S32 MI_ISP_DEBUG_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 stS32;
    char *pcVal;
    u32 u32Val;
    MI_ISP_IMPL_PassCommonRes_t *pVal;
    char *pcVal2;
    u32 u32Val2;
    MI_ISP_IMPL_ChnRes_t *pVal2;

    u32Val2 = (u32)argc;
    MI_BUG_ON(667, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == (void *)0)
    {
        DBG_ERR(671, "isp func pointer no register\n");
        stS32 = -0x5ff87ff8;
    }
    else
    {
        if (u32Val2 < 3)
        {
            handle.OnPrintOut(handle, "Unsupport command count: %d.\n", u32Val2);
        }
        else
        {
            pcVal = (char *)CamOsStrtoul((char *)argv[1], (char **)0, 10);
            if (((2 < ((u32)pcVal & 0xff)) || (pVal2 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[(u32)pcVal & 0xff], pVal2 == (MI_ISP_IMPL_ChnRes_t *)0)) || (pVal2->bCreate != 0x01))
            {
                pcVal2 = "channelID[%d] is not Supported or not Create.\n";
                handle.OnPrintOut(handle, pcVal2);
                return -0x5ff87ff8;
            }
            u32Val = CamOsStrtoul((char *)argv[2], (char **)0, 10);
            if (u32Val2 != 3)
            {
                pcVal = (char *)CamOsStrtoul((char *)argv[3], (char **)0, 10);
                if (((u32)pcVal & 0xff) != 0)
                {
                    pcVal2 = "argv[2] is %d error[0~2].\n";
                    handle.OnPrintOut(handle, pcVal2);
                    return -0x5ff87ff8;
                }
            }
            pVal = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pVal2, E_MI_ISP_PRE_PASSID);
            pVal->u8InitAtomValue = (MI_U8)u32Val;
        }
        stS32 = 0;
    }
    return stS32;
}

MI_S32 MI_ISP_DEBUG_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL stBOOL;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_ISP_IMPL_ChnRes_t *pVal;
    MI_ISP_IMPL_PassCommonRes_t *pVal2;
    u32 u32Val4;
    u32 u32Val5;

    u32Val4 = (u32)argc;
    MI_BUG_ON(728, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == (void *)0)
    {
        DBG_ERR(732, "isp func pointer no register\n");
    }
    else
    {
        if (u32Val4 < 6)
        {
            handle.OnPrintOut(handle, "Unsupport command count: %d.\n", u32Val4);
            return 0;
        }
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val5 = u32Val & 0xff;
        u32Val = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        u32Val3 = CamOsStrtoul((char *)argv[4], (char **)0, 10);
        pVal = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[5], (char **)0, 10);
        stBOOL = (MI_BOOL)pVal;
        if (u32Val4 == 6)
        {
            u32Val4 = 0;
        }
        else
        {
            pVal = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[6], (char **)0, 10);
            u32Val4 = (u32)pVal & 0xff;
        }
        if (u32Val5 < 3)
        {
            pVal = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[u32Val5];
            if (((pVal != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal->bCreate == 0x01)) && ((u32Val & 0xfe) == 0 && u32Val4 == 0))
            {
                pVal2 = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pVal, E_MI_ISP_PRE_PASSID);
                (pVal2->stPassDbgInfo).bClearInputBuffer = (MI_BOOL)u32Val2;
                (pVal2->stPassDbgInfo).bClearDoneBuffer = stBOOL;
                g_mi_sys_internal_apis.mi_sys_SetOutputPortBufClearConf(*(u32 *)((int)pUsrData + 0x90), u32Val5, 0, u32Val & 0xff, u32Val3 & 0xff);
                return 0;
            }
        }
        handle.OnPrintOut(handle, "channelID[%d] passID[%d] is not Supported or not Create.\n", u32Val5, u32Val4);
    }
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    u32 u32Val;
    MI_ISP_IMPL_ChnRes_t *pVal2;
    MI_ISP_IMPL_ChnRes_t *pVal3;
    MI_ISP_IMPL_PassCommonRes_t *pVal4;
    char *pcVal;
    u32 u32Val2;
    int s32Val;
    MI_ISP_IMPL_ModuleDbglAttr_t *pVal5;

    pVal = handle.file;
    u32Val2 = (u32)argc;
    MI_BUG_ON(784, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == (void *)0)
    {
        DBG_ERR(788, "isp func pointer no register\n");
    }
    else
    {
        if (u32Val2 < 3)
        {
            if (u32Val2 == 2)
            {
                s32Val = *(int *)((int)pUsrData + 0x8c);
                pVal5 = (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr;
                pcVal = (char *)CamOsStrtoul((char *)argv[1], (char **)0, 10);
                pVal5->stDevDbgAttr[s32Val].u32Dbglev = (MI_U32)pcVal;
                handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", pcVal);
            }
            else
            {
                handle.OnPrintOut(handle, "Unsupport command count: %d.\n", u32Val2);
                handle.OnPrintOut(handle, "isp set loglevel: chn, loglevel \n");
            }
            return 0;
        }
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        pVal2 = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
        pVal3 = pVal2;
        if (u32Val < 3)
        {
            pVal3 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[u32Val];
            if ((pVal3 != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal3->bCreate == 0x01))
            {
                pVal4 = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pVal3, E_MI_ISP_PRE_PASSID);
                (pVal4->stPassDbgInfo).u32Dbglev = (MI_U32)pVal2;
                handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %u \r\n", u32Val, pVal2);
                return 0;
            }
        }
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Val);
    }
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    u32 u32Val;
    char *pcVal;
    char *pcVal2;
    MI_ISP_IMPL_ChnRes_t *pVal2;
    MI_ISP_ProcfsOps_t *pVal3;
    u32 u32Val2;

    pVal = handle.file;
    MI_BUG_ON(841, !handle.OnPrintOut);
    if (((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_EnableOutputPort == (void *)0) || ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_DisableOutputPort == (void *)0))
    {
        DBG_ERR(846, "isp func pointer no register\n");
    }
    else
    {
        if (argc < 4)
        {
            handle.OnPrintOut(handle, "Unsupport command count: %d.\n", (u32)argc);
            handle.OnPrintOut(handle, "VPE set portenable, channel port bEnable\n");
            return 0;
        }
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = u32Val & 0xff;
        u32Val = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        pcVal = (char *)CamOsStrtoul((char *)argv[3], (char **)0, 10);
        pcVal2 = pcVal;
        if (u32Val2 < 3)
        {
            pcVal2 = *(char **)((int)pUsrData + 0x8c);
            pVal2 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[(int)pcVal2].pstChnRes[u32Val2];
            if (((pVal2 != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal2->bCreate == 0x01)) && ((u32Val & 0xfe) == 0))
            {
                pVal3 = (*g_pstIspModDbgParam)->pstIspProcfsOps;
                if (((u32)pcVal & 0xffff) == 1)
                {
                }
                else
                {
                }
                pVal3->OnISP_IMPL_DisableOutputPort((MI_ISP_DEV)pcVal2, u32Val2, u32Val & 0xff);
                handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", u32Val2, u32Val & 0xff, (u32)pcVal & 0xffff);
                return 0;
            }
        }
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Val2);
    }
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_DebugSendOneFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    u32 u32Val;
    MI_ISP_IMPL_ChnRes_t *pVal2;
    MI_ISP_IMPL_ChnRes_t *pVal3;
    MI_ISP_IMPL_PassCommonRes_t *pVal4;
    u32 u32Val2;

    pVal = handle.file;
    MI_BUG_ON(895, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == (void *)0)
    {
        DBG_ERR(899, "isp func pointer no register\n");
    }
    else
    {
        if (argc < 3)
        {
            handle.OnPrintOut(handle, "Unsupport command count: %d.\n", (u32)argc);
            handle.OnPrintOut(handle, "VPE set send oneframe, channel bsend\n");
            return 0;
        }
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = u32Val & 0xff;
        pVal2 = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
        pVal3 = pVal2;
        if (u32Val2 < 3)
        {
            pVal3 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[u32Val2];
            if ((pVal3 != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal3->bCreate == 0x01))
            {
                pVal4 = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pVal3, E_MI_ISP_PRE_PASSID);
                (pVal4->stPassDbgInfo).bSendOneFrame = (MI_BOOL)pVal2;
                handle.OnPrintOut(handle, "ChanID %d, bSendOneFrame %d \r\n", u32Val2, (u32)pVal2 & 0xff);
                return 0;
            }
        }
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Val2);
    }
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_DebugSkipFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    u32 u32Val;
    char *pcVal;
    MI_ISP_IMPL_ChnRes_t *pVal2;
    u32 u32Val2;
    u32 u32Val3;

    pVal = handle.file;
    MI_BUG_ON(941, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_SkipFrame == (void *)0)
    {
        DBG_ERR(945, "isp func pointer no register\n");
    }
    else
    {
        if (argc < 3)
        {
            handle.OnPrintOut(handle, "Unsupport command count: %d.\n", (u32)argc);
            handle.OnPrintOut(handle, "Isp set skipframe, channel skipcnt\n");
            return 0;
        }
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = u32Val & 0xff;
        pcVal = (char *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val3 = (u32)pcVal & 0xff;
        if (u32Val2 < 3)
        {
            pcVal = *(char **)((int)pUsrData + 0x8c);
            pVal2 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[(int)pcVal].pstChnRes[u32Val2];
            if ((pVal2 != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal2->bCreate == 0x01))
            {
                (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_SkipFrame((MI_ISP_DEV)pcVal, u32Val2, u32Val3);
                handle.OnPrintOut(handle, "ChanID %d skip Frame %d \r\n", u32Val2, u32Val3);
                return 0;
            }
        }
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Val2);
    }
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL stBOOL;
    u32 u32Val;
    MI_ISP_IMPL_ChnRes_t *pVal;
    MI_ISP_IMPL_PassCommonRes_t *pVal2;
    u32 u32Val2;

    MI_BUG_ON(982, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == (void *)0)
    {
        DBG_ERR(986, "isp func pointer no register\n");
    }
    else
    {
        if (argc < 3)
        {
            return 0;
        }
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        pVal = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
        stBOOL = (MI_BOOL)pVal;
        if (argc == 0x03)
        {
            u32Val2 = 0;
        }
        else
        {
            pVal = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[3], (char **)0, 10);
            u32Val2 = (u32)pVal & 0xff;
        }
        if (u32Val < 3)
        {
            pVal = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[u32Val];
            if (((pVal != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal->bCreate == 0x01)) && (u32Val2 == 0))
            {
                pVal2 = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pVal, E_MI_ISP_PRE_PASSID);
                (pVal2->stPassDbgInfo).bClearBindQ = stBOOL;
                return 0;
            }
        }
        handle.OnPrintOut(handle, "channelID[%d] pass[%d] is not Supported or not Create.\n", u32Val, u32Val2);
    }
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_ISP_IMPL_ChnRes_t *pVal;
    MI_ISP_IMPL_ChnRes_t *pVal2;
    MI_ISP_IMPL_ChnRes_t *pVal3;
    MI_ISP_IMPL_PassCommonRes_t *pVal4;

    MI_BUG_ON(1029, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == (void *)0)
    {
        DBG_ERR(1033, "isp func pointer no register\n");
    }
    else
    {
        if (argc < 5)
        {
            return 0;
        }
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val3 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        pVal = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[4], (char **)0, 10);
        if (argc == 0x05)
        {
            pVal2 = (MI_ISP_IMPL_ChnRes_t *)0;
            pVal3 = pVal;
        }
        else
        {
            pVal2 = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[5], (char **)0, 10);
            pVal3 = pVal2;
        }
        if (u32Val < 3)
        {
            pVal3 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[u32Val];
            if ((((pVal3 != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal3->bCreate == 0x01)) && (u32Val2 < 2)) && (pVal2 == (MI_ISP_IMPL_ChnRes_t *)0))
            {
                pVal4 = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pVal3, pVal3->stOutPortRes[u32Val2].ePassId);
                pVal4->stOutputPortRes[u32Val2].stPortDebugInfo.u16FpsTh = (MI_U16)u32Val3;
                pVal4->stOutputPortRes[u32Val2].stPortDebugInfo.u16FpsFloatTh = (MI_U16)pVal;
                return 0;
            }
        }
        handle.OnPrintOut(handle, "channelID[%d] passId[%d] port[%d] is not Supported or not Create.\n", u32Val, pVal2, u32Val2);
    }
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_ISP_IMPL_ChnRes_t *pVal;
    MI_ISP_IMPL_ChnRes_t *pVal2;
    MI_ISP_IMPL_ChnRes_t *pVal3;
    MI_ISP_IMPL_PassCommonRes_t *pVal4;

    MI_BUG_ON(1082, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == (void *)0)
    {
        DBG_ERR(1086, "isp func pointer no register\n");
    }
    else
    {
        if (argc < 5)
        {
            return 0;
        }
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val3 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        pVal = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[4], (char **)0, 10);
        if (argc == 0x05)
        {
            pVal2 = (MI_ISP_IMPL_ChnRes_t *)0;
            pVal3 = pVal;
        }
        else
        {
            pVal2 = (MI_ISP_IMPL_ChnRes_t *)CamOsStrtoul((char *)argv[5], (char **)0, 10);
            pVal3 = pVal2;
        }
        if (u32Val < 3)
        {
            pVal3 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[u32Val];
            if ((((pVal3 != (MI_ISP_IMPL_ChnRes_t *)0) && (pVal3->bCreate == 0x01)) && (u32Val2 < 2)) && (pVal2 == (MI_ISP_IMPL_ChnRes_t *)0))
            {
                pVal4 = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pVal3, pVal3->stOutPortRes[u32Val2].ePassId);
                *(MI_ISP_IMPL_ChnRes_t **)&pVal4->stOutputPortRes[u32Val2].stPortDebugInfo.u64PtsIntervalMaxUs = pVal;
                *(u32 *)((int)&pVal4->stOutputPortRes[u32Val2].stPortDebugInfo.u64PtsIntervalMaxUs + 4) = 0;
                *(u32 *)&pVal4->stOutputPortRes[u32Val2].stPortDebugInfo.u64PtsIntervalMinUs = u32Val3;
                *(u32 *)((int)&pVal4->stOutputPortRes[u32Val2].stPortDebugInfo.u64PtsIntervalMinUs + 4) = 0;
                return 0;
            }
        }
        handle.OnPrintOut(handle, "channelID[%d] passId[%d] port[%d] is not Supported or not Create.\n", u32Val, pVal2, u32Val2);
    }
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_DebugSet3DNROnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 stS32;
    u32 u32Val;
    MI_ISP_3DNR_Level_e stISP3DNRLevele;
    MI_ISP_ProcfsOps_t *pVal;
    MI_ISP_ChnParam_t stISPChnParam;

    CamOsMemset(&stISPChnParam, 0, 0x1c);
    pVal = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    if ((((pVal->OnISP_IMPL_GetChnParam == (void *)0) || (pVal->OnISP_IMPL_StopChannel == (void *)0)) || (pVal->OnISP_IMPL_SetChnParam == (void *)0)) || (pVal->OnISP_IMPL_StartChannel == (void *)0))
    {
        DBG_ERR(1136, "isp func pointer no register\n");
        stS32 = -0x5ff87ff8;
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        stISP3DNRLevele = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_GetChnParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, &stISPChnParam);
        stISPChnParam.e3DNRLevel = stISP3DNRLevele & 0xff;
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StopChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_SetChnParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, &stISPChnParam);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StartChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
        stS32 = 0;
    }
    return stS32;
}

MI_S32 MI_ISP_DEBUG_ProcSetOutputCRCEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_ProcfsOps_t *pstOps = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_ChnRes_t *pstChn = NULL;
    MI_ISP_IMPL_PassId_e ePassId = E_MI_ISP_PRE_PASSID;
    MI_U32 u32Chn;
    MI_BOOL bEnable;

    MI_BUG_ON(1287, !handle.OnPrintOut);
    MI_BUG_ON(1288, !pUsrData);
    if (!pstOps->OnISP_TRANS_FuncToPassId || !pstOps->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(1292, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    u32Chn = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (u32Chn < 3)
    {
        pstChn = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[pstDevRes->devId].pstChnRes[u32Chn];
    }
    if (!pstChn || pstChn->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Chn);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstOps->OnISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_DMA420, pstChn, &ePassId);
    pstPass = pstOps->OnISP_PASS_GetPassCommonRes(pstChn, ePassId);
    bEnable = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstPass->stOutputPortRes[1].stPortDebugInfo.bCrcCheck = bEnable;
    handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", u32Chn, 1, bEnable);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    MI_S32 stS32;
    u32 u32Val;
    char *pcVal;
    char *pcVal2;
    MI_ISP_IMPL_ChnRes_t *pVal2;
    MI_ISP_IMPL_ChnRes_t *pVal3;
    MS_BOOL *pbVal;
    u32 u32Val2;
    char *pcVal3;
    MI_U32 stU32;
    MS_S32 stMSS32;
    MS_S32 stMSS322;
    MI_SYS_PixelFormat_e stSYSPixelFormate;
    MS_BOOL bVal;

    pVal = handle.file;
    MI_BUG_ON(1332, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnCOMMON_ISP_PROC_ConfigDataGen == (void *)0)
    {
        DBG_ERR(1336, "isp func pointer no register\n");
        stS32 = -0x5ff87ff8;
    }
    else
    {
        if (argc < 3)
        {
            handle.OnPrintOut(handle, "Unsupport command count: %d.\n", (u32)argc);
        }
        else
        {
            u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
            u32Val2 = u32Val & 0xff;
            pcVal = (char *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
            if (((u32Val2 > 2) || (pVal2 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[u32Val2], pVal2 == (MI_ISP_IMPL_ChnRes_t *)0)) || (pVal2->bCreate != 0x01))
            {
                handle.OnPrintOut(handle, "dev[%d],channelID[%d] is not Supported or not Create.\n", *(u32 *)((int)pUsrData + 0x8c), u32Val2);
                return -0x5ff87ff8;
            }
            pVal3 = pVal2;
            do
            {
                pbVal = &pVal3->stSubChnRes[0].stMhalIspInputCfg.bForceIspSclAckEnable;
                CamOsMemset(&pcVal3, 0, 0x18);
                pcVal2 = *(char **)((int)pUsrData + 0x8c);
                bVal = (MS_BOOL)pcVal;
                stU32 = pVal3->stSubChnRes[0].u32SubChnId;
                stMSS32 = pVal3->stSubChnRes[0].stMhalIspInputCfg.u32Width;
                stMSS322 = pVal3->stSubChnRes[0].stMhalIspInputCfg.u32Height;
                stSYSPixelFormate = pVal3->stSubChnRes[0].stMhalIspInputCfg.ePixelFormat;
                pcVal3 = pcVal2;
                (*g_pstIspModDbgParam)->pstIspProcfsOps->OnCOMMON_ISP_PROC_ConfigDataGen((MI_ISP_DEV)pcVal2, u32Val2, bVal);
                pVal3 = (MI_ISP_IMPL_ChnRes_t *)pbVal;
            } while (pbVal != &pVal2->stSubChnRes[7].stMhalIspInputCfg.bForceIspSclAckEnable);
            handle.OnPrintOut(handle, "Dev %d ChanID %d DataGen Set %d \r\n", *(u32 *)((int)pUsrData + 0x8c), u32Val2, (u32)pcVal & 0xff);
        }
        stS32 = 0;
    }
    return stS32;
}

MI_S32 MI_ISP_DEBUG_DebugSetModuleTotalPlaneNum(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char *pcVal;
    MI_ISP_IMPL_ModuleDbglAttr_t *pVal;

    MI_BUG_ON(1523, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", (u32)argc);
        handle.OnPrintOut(handle, "VPE set portenable, channel port bEnable\n");
    }
    else
    {
        pVal = (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr;
        pcVal = (char *)CamOsStrtoul((char *)argv[1], (char **)0, 10);
        pVal->s32ModuleTotalPlanenum = (MI_S32)pcVal;
        handle.OnPrintOut(handle, "ModuleTotalPlanenum %d \r\n", pcVal);
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_DebugOutputParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    s32 sts32;
    u32 u32Val3;
    MI_U8 *pVal;
    char *pcVal;
    u32 u32Val4;
    MI_ISP_ProcfsOps_t *pVal2;
    MI_ISP_OutPortParam_t stISPOutPortParam;

    u32Val4 = (u32)argc;
    MI_BUG_ON(1205, !handle.OnPrintOut);
    if (pUsrData == (void *)0)
    {
        MI_SYS_Proc_BugOn(0x4b6);
    }
    pVal2 = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    if ((((pVal2->OnISP_IMPL_GetOutputPortParam == (void *)0) || (pVal2->OnISP_IMPL_DisableOutputPort == (void *)0)) || (pVal2->OnISP_IMPL_SetOutputPortParam == (void *)0)) || (pVal2->OnISP_IMPL_EnableOutputPort == (void *)0))
    {
        DBG_ERR(1210, "isp func pointer no register\n");
        return -0x5ff87ff8;
    }
    if (u32Val4 > 3)
    {
        CamOsMemset(&stISPOutPortParam, 0, 0x14);
        u32Val = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_GetOutputPortParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, u32Val2, &stISPOutPortParam);
        sts32 = CamOsStrncmp("pixel", (char *)argv[1], 5);
        if ((sts32 == 0) && (u32Val4 != 4))
        {
            stISPOutPortParam.ePixelFormat = CamOsStrtoul((char *)argv[4], (char **)0, 10);
        }
        else
        {
            sts32 = CamOsStrncmp("compress", (char *)argv[1], 8);
            if ((sts32 == 0) && (u32Val4 != 4))
            {
                stISPOutPortParam.eCompressMode = CamOsStrtoul((char *)argv[4], (char **)0, 10);
            }
            else
            {
                sts32 = CamOsStrncmp("crop", (char *)argv[1], 4);
                if ((sts32 == 0) && (u32Val4 > 7))
                {
                    u32Val3 = CamOsStrtoul((char *)argv[4], (char **)0, 10);
                    stISPOutPortParam.stCropRect.u16X = (MI_U16)u32Val3;
                    u32Val3 = CamOsStrtoul((char *)argv[5], (char **)0, 10);
                    stISPOutPortParam.stCropRect.u16Y = (MI_U16)u32Val3;
                    u32Val3 = CamOsStrtoul((char *)argv[6], (char **)0, 10);
                    stISPOutPortParam.stCropRect.u16Width = (MI_U16)u32Val3;
                    pVal = argv[7];
                }
                else
                {
                    if (((void *)
                             CamOsStrncmp("all", (char *)argv[1], 3) != (void *)0) ||
                        (u32Val4 < 10))
                    {
                        pVal = argv[1];
                        pcVal = "cmd count: %d,function cmd : %s,unsupprot,only support pixel/compress/crop/all.\n";
                        handle.OnPrintOut(handle, pcVal, u32Val4, pVal);
                        return -0x5ff87ff8;
                    }
                    stISPOutPortParam.ePixelFormat = CamOsStrtoul((char *)argv[4], (char **)0, 10);
                    stISPOutPortParam.eCompressMode = CamOsStrtoul((char *)argv[5], (char **)0, 10);
                    u32Val3 = CamOsStrtoul((char *)argv[6], (char **)0, 10);
                    stISPOutPortParam.stCropRect.u16X = (MI_U16)u32Val3;
                    u32Val3 = CamOsStrtoul((char *)argv[7], (char **)0, 10);
                    stISPOutPortParam.stCropRect.u16Y = (MI_U16)u32Val3;
                    u32Val3 = CamOsStrtoul((char *)argv[8], (char **)0, 10);
                    stISPOutPortParam.stCropRect.u16Width = (MI_U16)u32Val3;
                    pVal = argv[9];
                }
                u32Val3 = CamOsStrtoul((char *)pVal, (char **)0, 10);
                stISPOutPortParam.stCropRect.u16Height = (MI_U16)u32Val3;
            }
        }
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_DisableOutputPort(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, u32Val2);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_SetOutputPortParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, u32Val2, &stISPOutPortParam);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_EnableOutputPort(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, u32Val2);
        return 0;
    }
    pcVal = "Unsupport command count: %d,need count: %d.\n";
    pVal = (MI_U8 *)3;
    handle.OnPrintOut(handle, pcVal, u32Val4, pVal);
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_DebugSetChnParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    u32 u32Val;
    s32 sts32;
    MI_U8 *szStr;
    char *pcVal;
    u32 u32Val2;
    MI_ISP_ProcfsOps_t *pVal2;
    u32 u32Val3;
    MI_ISP_ChnParam_t stISPChnParam;

    pVal = handle.file;
    u32Val3 = (u32)argc;
    pVal2 = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    if ((((pVal2->OnISP_IMPL_GetChnParam == (void *)0) || (pVal2->OnISP_IMPL_StopChannel == (void *)0)) || (pVal2->OnISP_IMPL_SetChnParam == (void *)0)) || (pVal2->OnISP_IMPL_StartChannel == (void *)0))
    {
        DBG_ERR(1441, "isp func pointer no register\n");
        return -0x5ff87ff8;
    }
    if (u32Val3 < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return -0x5ff87ff8;
    }
    CamOsMemset(&stISPChnParam, 0, 0x1c);
    u32Val = CamOsStrtoul((char *)argv[2], (char **)0, 10);
    (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_GetChnParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, &stISPChnParam);
    sts32 = CamOsStrncmp("3dnr", (char *)argv[1], 4);
    if (sts32 == 0)
    {
        stISPChnParam.e3DNRLevel = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        pcVal = (char *)stISPChnParam.e3DNRLevel;
        handle.OnPrintOut(handle, "chn %d, 3dnrlevel %d, hdr %d, rot %d, bmirror %d, bflip %d, by2bEn %d, HDRFusionType %d, HDRExposureMask %d\n", u32Val, stISPChnParam.e3DNRLevel, stISPChnParam.eHDRType, stISPChnParam.eRot, (u32)stISPChnParam.bMirror, (u32)stISPChnParam.bFlip, (u32)stISPChnParam.bY2bEnable, stISPChnParam.eHDRFusionType, (u32)stISPChnParam.u16HDRExposureMask);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StopChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_SetChnParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, &stISPChnParam);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StartChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
        return 0;
    }
    sts32 = CamOsStrncmp("hdr", (char *)argv[1], 3);
    if ((sts32 == 0) && (u32Val3 > 5))
    {
        stISPChnParam.eHDRType = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        stISPChnParam.eHDRFusionType = CamOsStrtoul((char *)argv[4], (char **)0, 10);
        szStr = argv[5];
    }
    else
    {
        sts32 = CamOsStrncmp("rot", (char *)argv[1], 3);
        if ((sts32 == 0) && (u32Val3 > 5))
        {
            stISPChnParam.eRot = CamOsStrtoul((char *)argv[3], (char **)0, 10);
            u32Val2 = CamOsStrtoul((char *)argv[4], (char **)0, 10);
            stISPChnParam.bMirror = (MI_BOOL)u32Val2;
            pcVal = (char *)CamOsStrtoul((char *)argv[5], (char **)0, 10);
            stISPChnParam.bFlip = (MI_BOOL)pcVal;
            handle.OnPrintOut(handle, "chn %d, 3dnrlevel %d, hdr %d, rot %d, bmirror %d, bflip %d, by2bEn %d, HDRFusionType %d, HDRExposureMask %d\n", u32Val, stISPChnParam.e3DNRLevel, stISPChnParam.eHDRType, stISPChnParam.eRot, (u32)stISPChnParam.bMirror, (u32)stISPChnParam.bFlip, (u32)stISPChnParam.bY2bEnable, stISPChnParam.eHDRFusionType, (u32)stISPChnParam.u16HDRExposureMask);
            (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StopChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
            (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_SetChnParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, &stISPChnParam);
            (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StartChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
            return 0;
        }
        sts32 = CamOsStrncmp("y2b", (char *)argv[1], 3);
        if (sts32 == 0)
        {
            pcVal = (char *)CamOsStrtoul((char *)argv[3], (char **)0, 10);
            stISPChnParam.bY2bEnable = (MI_BOOL)pcVal;
            handle.OnPrintOut(handle, "chn %d, 3dnrlevel %d, hdr %d, rot %d, bmirror %d, bflip %d, by2bEn %d, HDRFusionType %d, HDRExposureMask %d\n", u32Val, stISPChnParam.e3DNRLevel, stISPChnParam.eHDRType, stISPChnParam.eRot, (u32)stISPChnParam.bMirror, (u32)stISPChnParam.bFlip, (u32)stISPChnParam.bY2bEnable, stISPChnParam.eHDRFusionType, (u32)stISPChnParam.u16HDRExposureMask);
            (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StopChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
            (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_SetChnParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, &stISPChnParam);
            (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StartChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
            return 0;
        }
        pcVal = (char *)CamOsStrncmp("all", (char *)argv[1], 3);
        if ((pcVal != (char *)0) || (u32Val3 < 11))
        {
            handle.OnPrintOut(handle, "cmd count: %d,function cmd : %s,unsupprot,only support 3dnr/hdr/rot/y2b/all.\n", u32Val3, argv[1]);
            return -0x5ff87ff8;
        }
        stISPChnParam.e3DNRLevel = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        stISPChnParam.eHDRType = CamOsStrtoul((char *)argv[4], (char **)0, 10);
        stISPChnParam.eRot = CamOsStrtoul((char *)argv[5], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[6], (char **)0, 10);
        stISPChnParam.bMirror = (MI_BOOL)u32Val2;
        u32Val2 = CamOsStrtoul((char *)argv[7], (char **)0, 10);
        stISPChnParam.bFlip = (MI_BOOL)u32Val2;
        u32Val2 = CamOsStrtoul((char *)argv[8], (char **)0, 10);
        stISPChnParam.bY2bEnable = (MI_BOOL)u32Val2;
        stISPChnParam.eHDRFusionType = CamOsStrtoul((char *)argv[9], (char **)0, 10);
        szStr = argv[10];
    }
    pcVal = (char *)CamOsStrtoul((char *)szStr, (char **)0, 10);
    stISPChnParam.u16HDRExposureMask = (MI_U16)pcVal;
    handle.OnPrintOut(handle, "chn %d, 3dnrlevel %d, hdr %d, rot %d, bmirror %d, bflip %d, by2bEn %d, HDRFusionType %d, HDRExposureMask %d\n", u32Val, stISPChnParam.e3DNRLevel, stISPChnParam.eHDRType, stISPChnParam.eRot, (u32)stISPChnParam.bMirror, (u32)stISPChnParam.bFlip, (u32)stISPChnParam.bY2bEnable, stISPChnParam.eHDRFusionType, (u32)stISPChnParam.u16HDRExposureMask);
    (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StopChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
    (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_SetChnParam(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val, &stISPChnParam);
    (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_IMPL_StartChannel(*(MI_ISP_DEV *)((int)pUsrData + 0x8c), u32Val);
    return 0;
}

MI_S32 MI_ISP_DEBUG_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    char *pcVal;
    MI_ISP_IMPL_PassCommonRes_t *pVal2;
    MI_U8 *str;
    u32 u32Val;
    char *pcVal2;
    u32 u32Val2;
    u32 u32Val3;
    MI_ISP_IMPL_ChnRes_t *pVal3;
    MI_S8 *dest;

    pVal = handle.file;
    u32Val2 = (u32)argc;
    MI_BUG_ON(570, !handle.OnPrintOut);
    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes == (void *)0)
    {
        DBG_ERR(574, "isp func pointer no register\n");
        return -0x5ff87ff8;
    }
    if (u32Val2 < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", u32Val2);
        handle.OnPrintOut(handle, "VPE DumpTaskFile chnid  num filepath.\n");
        return 0;
    }
    pcVal = (char *)CamOsStrtoul((char *)argv[1], (char **)0, 10);
    u32Val3 = (u32)pcVal & 0xff;
    if (((u32Val3 < 3) && (pVal3 = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[*(int *)((int)pUsrData + 0x8c)].pstChnRes[u32Val3], pVal3 != (MI_ISP_IMPL_ChnRes_t *)0)) && (pVal3->bCreate == 0x01))
    {
        if (u32Val2 != 4)
        {
            pcVal = (char *)CamOsStrtoul((char *)argv[4], (char **)0, 10);
            if (((u32)pcVal & 0xff) != 0)
            {
                pcVal2 = "argv[2] is %d error[0~2].\n";
                u32Val3 = (u32)pcVal & 0xff;
                handle.OnPrintOut(handle, pcVal2, u32Val3);
                return -0x5ff87ff8;
            }
        }
        pVal2 = (*g_pstIspModDbgParam)->pstIspProcfsOps->OnISP_PASS_GetPassCommonRes(pVal3, E_MI_ISP_PRE_PASSID);
        pcVal = (char *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val = (u32)pcVal & 0xffff;
        if ((u32Val - 1 & 0xffff) < 0xfffe)
        {
            (pVal2->stPassDbgInfo).u16DumpTaskFileNum = (MI_U16)pcVal;
            dest = (pVal2->stPassDbgInfo).s8DumpFilePath;
            pcVal = (char *)CamOsStrlen((char *)argv[3]);
            if (pcVal < (char *)0x21)
            {
                str = argv[3];
                pcVal = (char *)CamOsStrlen((char *)str);
                CamOsStrncpy(dest, (char *)str, (u32)(pcVal + 1));
            }
            else
            {
                handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[3], 0x20);
            }
            if (u32Val2 > 5)
            {
                pcVal = (char *)CamOsStrtoul((char *)argv[5], (char **)0, 10);
                (pVal2->stPassDbgInfo).bOnlyDumpResChange = ((u32)pcVal & 0xffff) != 0;
                handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", argc);
            }
            if (u32Val2 > 6)
            {
                pcVal = (char *)CamOsStrtoul((char *)argv[6], (char **)0, 10);
                (pVal2->stPassDbgInfo).bDumpPort = (int)(s16)pcVal;
                handle.OnPrintOut(handle, "bDumpPort = %d\n", argc);
            }
            handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", u32Val3, u32Val, dest);
            return 0;
        }
        pcVal2 = "argv[2] is %d error[0~65535].\n";
        u32Val3 = u32Val;
    }
    else
    {
        pcVal2 = "channelID[%d] is not Supported or not Create.\n";
    }
    handle.OnPrintOut(handle, pcVal2, u32Val3);
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_SetCmdqTimeOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char *pcVal;
    int s32Val;
    char *szBuf;
    u32 u32Val;
    char *szBuf_00;
    char *szBuf_01;
    MI_ISP_IMPL_ModuleDbglAttr_t *pVal;

    u32Val = (u32)argc;
    pVal = (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr;
    s32Val = *(int *)((int)pUsrData + 0x8c);
    MI_BUG_ON(1397, !handle.OnPrintOut);
    if (pUsrData == (void *)0)
    {
        MI_SYS_Proc_BugOn(0x576);
    }
    if (u32Val < 5)
    {
        pcVal = "Unsupport command count: %d.\n";
    }
    else
    {
        u32Val = *(u32 *)((int)pUsrData + 0x8c);
        if ((u32Val == 0) && ((*g_pstIspModDbgParam)->pstIspModRes->stDevRes[0].bCreate == 0x01))
        {
            pcVal = (char *)CamOsStrtoul((char *)argv[1], (char **)0, 10);
            szBuf_00 = pVal->stDevDbgAttr[s32Val].stCmdqTimeoutDbgCfg[0].s8KeyWord;
            szBuf_01 = pVal->stDevDbgAttr[s32Val].stCmdqTimeoutDbgCfg[0].s8CmdLine;
            szBuf = pVal->stDevDbgAttr[s32Val].stCmdqTimeoutDbgCfg[0].s8DumpInfoPath;
            pVal->stDevDbgAttr[s32Val].stCmdqTimeoutDbgCfg[0].bEnable = (MI_BOOL)pcVal;
            CamOsSnprintf(szBuf_00, 0x80, "%s", argv[2]);
            CamOsSnprintf(szBuf_01, 0x80, "%s", argv[3]);
            CamOsSnprintf(szBuf, 0x80, "%s", argv[4]);
            handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable [%d], cmd([%s]\t[%s]\t[%s]). \n", *(u32 *)((int)pUsrData + 0x8c), (u32)pVal->stDevDbgAttr[s32Val].stCmdqTimeoutDbgCfg[0].bEnable, szBuf_00, szBuf_01, szBuf);
            return 0;
        }
        pcVal = "devID[%d] is not Supported or not Create.\n";
    }
    handle.OnPrintOut(handle, pcVal, u32Val);
    return -0x5ff87ff8;
}

MI_S32 MI_ISP_DEBUG_SetSensorPadSort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char *pcVal;
    u32 u32Val;
    u8 u8Val;
    MI_ISP_IMPL_ChnRes_t *pVal;
    u32 u32Val2;
    u32 u32Val3;
    u8 u8Vals[8];

    MI_BUG_ON(1551, !handle.OnPrintOut);
    u32Val2 = argc - 2;
    CamOsMemset(u8Vals, 0, 8);
    if ((u32Val2 & 0xff) < 8)
    {
        pcVal = (char *)CamOsStrtoul((char *)argv[1], (char **)0, 10);
        pVal = (*g_pstIspModDbgParam)->pstIspModRes->stDevRes[0].pstChnRes[(int)(pcVal + (u32)u8DevId * 0x68)];
        if (pVal == (MI_ISP_IMPL_ChnRes_t *)0)
        {
            handle.OnPrintOut(handle, "Can'T get chnRes!\n");
        }
        else
        {
            u8Val = 0;
            while (true)
            {
                u32Val3 = (u32)u8Val;
                u8Val++;
                if ((int)u32Val2 <= (int)u32Val3)
                    break;
                u32Val = CamOsStrtoul((char *)argv[u32Val3 + 2], (char **)0, 10);
                u8Vals[u32Val3] = (char)u32Val;
                handle.OnPrintOut(handle, "%d : sensorpad_%d \r\n", u32Val3, (char *)(u32Val & 0xff));
            }
            CamOsMemcpy(pVal->u8SensorPadMap, u8Vals, 8);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", (u32)argc);
    }
    return 0;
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
    MI_ISP_ProcfsOps_t *pstOps = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    MI_ISP_IMPL_ModuleRes_t *pstModRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_ISP_IMPL_SubChnRes_t *pstSubChn;
    char szPixel[128];
    int i;

    CamOsMemset(szPixel, 0, sizeof(szPixel));
    MI_BUG_ON(184, !handle.OnPrintOut);
    if (!pstOps->OnISP_PASS_IsSkip || !pstOps->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(187, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstModRes = (*g_pstIspModDbgParam)->pstIspModRes;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%7s%7s%8s%8s%21s%11s%10s%10s%8s%6s%7s\n", "DevId", "ChnId", "PassId", "start", "SnrId", "sync3A", "chnNum", "Crop", "InSize", "pixel", "Compress", "Stride", "Atom", "Atom0");
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < 3; i++)
    {
        pstChn = pstModRes->stDevRes[pstModRes->stDevRes[0].devId].pstChnRes[i];
        if (!pstChn || pstChn->bCreate != TRUE || pstOps->OnISP_PASS_IsSkip(pstChn, E_MI_ISP_PRE_PASSID))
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
        MI_ISP_TRANS_PixelToString(pstPass->stInputPortRes[0].eInputPixel, szPixel);
        handle.OnPrintOut(handle, "%10s", szPixel);
        handle.OnPrintOut(handle, "%10d", pstPass->stInputPortRes[0].stInputBuffInfo.eCompressMode);
        handle.OnPrintOut(handle, "%8d", pstPass->stInputPortRes[0].stInputBuffInfo.stPlaneBuffInfo[0].u32Stride[0]);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstPass->stAtomTask));
        handle.OnPrintOut(handle, "%7d\n", pstPass->stPassDbgInfo.u32Atom0Cnt);
    }
    handle.OnPrintOut(handle, "\r\n%7s%7s%5s%12s%11s%9s%11s%13s%17s%10s%10s%8s\n", "DevId", "ChnId", "Rot", "bMirr/flip", "3DNRLevel", "HdrMode", "HdrFusion", "HdrExposure", "Ldc(alpha/beta)", "CustMode", "CustFrom", "CustTo");
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < 3; i++)
    {
        pstChn = pstModRes->stDevRes[pstModRes->stDevRes[0].devId].pstChnRes[i];
        if (!pstChn || pstChn->bCreate != TRUE)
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
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < 3; i++)
    {
        pstChn = pstModRes->stDevRes[pstModRes->stDevRes[0].devId].pstChnRes[i];
        if (!pstChn || pstChn->bCreate != TRUE || pstOps->OnISP_PASS_IsSkip(pstChn, E_MI_ISP_PRE_PASSID))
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
    const char *pcName;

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
    MI_ISP_ProcfsOps_t *pstOps = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    MI_ISP_IMPL_ModuleRes_t *pstModRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_PassOutputRes_t *pstPort;
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_ISP_PORT portId;
    char szBindType[128];
    int i;

    CamOsMemset(szBindType, 0, sizeof(szBindType));
    MI_BUG_ON(398, !handle.OnPrintOut);
    if (!pstOps->OnISP_PASS_IsSkip || !pstOps->OnISP_PASS_GetPassCommonRes)
    {
        DBG_ERR(401, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstModRes = (*g_pstIspModDbgParam)->pstIspModRes;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%8s%10s%8s%10s%21s%8s%8s%9s%11s%9s%15s\n", "DevId", "ChnId", "PassId", "PortId", "bindtype", "Enable", "Compress", "PortCrop", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps", "Pixel");
    for (i = 0; pstModRes->stDevRes[0].bCreate == TRUE && i < 3; i++)
    {
        pstChn = pstModRes->stDevRes[pstModRes->stDevRes[0].devId].pstChnRes[i];
        if (!pstChn || pstChn->bCreate != TRUE || pstOps->OnISP_PASS_IsSkip(pstChn, E_MI_ISP_PRE_PASSID))
        {
            continue;
        }
        pstPass = pstOps->OnISP_PASS_GetPassCommonRes(pstChn, E_MI_ISP_PRE_PASSID);
        for (portId = 0; portId < 2; portId++)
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
    MI_BUG_ON(473, !handle.OnPrintOut);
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
    s32 sts32;
    char *str;
    mi_sys_ModuleDevProcDbgFsCmd_t *pVal;
    int s32Val;
    MI_U8 *str1;

    pVal = g_astIspDbgFsCmds;
    s32Val = 0;
    do
    {
        if (pVal->fpExecCmd != (void *)0)
        {
            str = pVal->pu8Cmd;
            str1 = *argv;
            sts32 = CamOsStrlen(str);
            sts32 = CamOsStrncmp((char *)str1, str, sts32 + 1);
            if (sts32 == 0)
            {
                pVal->fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
                return 0;
            }
        }
        s32Val++;
        pVal++;
    } while (s32Val != 0x14);
    DBG_ERR(1618, "no parsed cmd\n");
    MI_ISP_DEBUG_OnHelp(handle, (u32)u8DevId, pUsrData);
    return 0;
}

void MI_DEBUG_Isp_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 stS32;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(1632, "fail to alloc mem\n");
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
        stS32 = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_ISP, pRegFunc, (void ***)&g_pstIspModDbgParam);
        if (stS32 == 0)
        {
            if (g_pstIspModDbgParam != (MI_ISP_ModDbgParams_t **)0)
            {
                CamOsMemRelease(pRegFunc);
                CamOsPrintf("mi isp debug init success\n");
                return;
            }
            CamOsMemRelease(pRegFunc);
            DBG_ERR(1668, "isp debug param set fail\n");
        }
        else
        {
            CamOsMemRelease(pRegFunc);
            DBG_ERR(1662, "isp debug ops register fail\n");
        }
    }
    return;
}

void MI_DEBUG_Isp_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_ISP);
    CamOsPrintf("mi isp debug deinit success\n");
    return;
}

MI_S32 MI_ISP_DEBUG_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_ProcfsOps_t *pstOps = (*g_pstIspModDbgParam)->pstIspProcfsOps;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChn = NULL;
    MI_U8 u8Chn;

    MI_BUG_ON(521, !handle.OnPrintOut);
    if (!pstOps->OnISP_IMPL_StopChannel || !pstOps->OnISP_IMPL_StartChannel)
    {
        DBG_ERR(525, "isp func pointer no register\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE stop chn ON/OFF \n");
        return MI_SUCCESS;
    }
    u8Chn = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (u8Chn < 3)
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
        pstOps->OnISP_IMPL_StopChannel(pstDevRes->devId, u8Chn);
    }
    else if (CamOsStrncmp((char *)argv[2], "OFF", 4) == 0)
    {
        pstOps->OnISP_IMPL_StartChannel(pstDevRes->devId, u8Chn);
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

static void _MI_ISP_DEBUG_PrintInterval(MI_SYS_DEBUG_HANDLE_t handle, const char *szFmt, const MI_ISP_IMPL_DbgCBFunc_t *pstDbg)
{
    handle.OnPrintOut(handle, szFmt, pstDbg->u64Cnt, pstDbg->u64MaxIntervalEnterTime[0], pstDbg->u64MinIntervalEnterTime[0]);
}
