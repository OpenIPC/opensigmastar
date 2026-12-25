#include "cam_os_wrapper.h"
#include "../../../common/hal_common/mhal_common.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "../common_isp_datatype.h"
#include "../libcamera_io.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "../../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../../../interface/include/isp/mhal_vpe_isp.h"
#include "../../../../interface/include/isp/mi_isp_internal.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../ifado/hal_mload.h"
#include "../drv_mload.h"
#include "../ifado/hal_isp_af.h"
#include "../drv_ms_isp_general.h"
#include "../drv_ms_rwcfg.h"
#include "../ifado/ifado_reg_isp0.h"
#include "../ifado/ifado_reg_isp1.h"
#include "../ifado/ifado_reg_isp2.h"
#include "../ifado/ifado_reg_isp_af1.h"
#include "../ifado/ifado_reg_isp_af.h"
#include "../ifado/ifado_reg_isp_alsc.h"
#include "../ifado/ifado_reg_isp_ci.h"
#include "../ifado/ifado_reg_isp_ct_spk.h"
#include "../ifado/ifado_reg_isp_decomp.h"
#include "../ifado/ifado_reg_isp_dnr00.h"
#include "../ifado/ifado_reg_isp_dnr01.h"
#include "../ifado/ifado_reg_isp_dnr02.h"
#include "../ifado/ifado_reg_isp_dnr03.h"
#include "../ifado/ifado_reg_isp_dnr04.h"
#include "../ifado/ifado_reg_isp_dnr05.h"
#include "../ifado/ifado_reg_isp_dnr06.h"
#include "../ifado/ifado_reg_isp_dnr07.h"
#include "../ifado/ifado_reg_isp_dobc.h"
#include "../ifado/ifado_reg_isp_dpc.h"
#include "../ifado/ifado_reg_isp_ee.h"
#include "../ifado/ifado_reg_isp_fbcd.h"
#include "../ifado/ifado_reg_isp_gain1.h"
#include "../ifado/ifado_reg_isp_hdr1.h"
#include "../ifado/ifado_reg_isp_hdr.h"
#include "../ifado/ifado_reg_isp_tnr.h"
#include "../ifado/ifado_reg_isp_log.h"
#include "../ifado/ifado_reg_isp_lsc.h"
#include "../ifado/ifado_reg_isp_mlnr0.h"
#include "../ifado/ifado_reg_isp_mlnr1.h"
#include "../ifado/ifado_reg_isp_mload.h"
#include "../ifado/ifado_reg_isp_patgen.h"
#include "../ifado/ifado_reg_isp_pxl0.h"
#include "../ifado/ifado_reg_isp_pxl1.h"
#include "../ifado/ifado_reg_isp_rgbir.h"
#include "../ifado/ifado_reg_isp_rot.h"
#include "../ifado/ifado_reg_isp_shp0.h"
#include "../ifado/ifado_reg_isp_sta.h"
#include "../ifado/ifado_reg_isp_tnr_log.h"
#include "../ifado/ifado_reg_isp_wdr0.h"
#include "../ifado/ifado_reg_isp_wdr1.h"
#include "../ifado/ifado_reg_isp_wdr2.h"
#include "../ifado/ifado_reg_isp_wdr3.h"
#include "../ifado/ifado_reg_isp_wdr4.h"
#include "../ifado/ifado_reg_isp_wdr5.h"
#include "../ifado/ifado_reg_isp_wdr6.h"
#include "../ifado/ifado_reg_isp_xnr.h"
#include "../ifado/ifado_reg_isp_xvr2.h"
#include "../ifado/ifado_reg_isp_xvr.h"
#include "../ifado/ifado_reg_isp_yee0.h"
#include "../ifado/ifado_reg_isp_yee10.h"
#include "../ifado/ifado_reg_isp_yee11.h"
#include "../ifado/ifado_reg_isp_yee12.h"
#include "../ifado/ifado_reg_isp_yee1.h"
#include "../ifado/ifado_reg_isp_yee2.h"
#include "../ifado/ifado_reg_isp_yuv0.h"
#include "../ifado/hal_isp.h"
#include "../ifado/hal_isp_shadow.h"
#include "../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../libcamera_iq_struct.h"
#include "../ifado/iq_apiset.h"
#include "../isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../../../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../../../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../../../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../../../interface/include/sensor/mi_sensor_internal.h"
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../isplog.h"
#include "../libcamera.h"
#include "../isp_utility.h"
#include "../drv_isrcb.h"
#include "../common_isp_private.h"
#include "../../../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../../../vif/drv/pub/drv_vif_internal.h"
#include "../../../../interface/include/vif/mi_vif_internal.h"
#include "../libcamera_private.h"
#include "../ifado/hal_interrupt_handler.h"
#include "../../mi_isp_impl_datatype.h"
#include "../common_isp.h"
#include "../../../../interface/include/cus3a/isp_cus3a_if.h"
#include "../drv_isp_work_pool.h"
#include "../mdrv_mload.h"
#include "../isp_cus3a_sync.h"

char *CameraIsp_GetInfoString(u32 framenum, u32 poc, u32 bitrate, u32 br1s, u32 ttff);
MS_S32 COMMON_ISP_PROC_FrameMetaDataGetInfo(u32 nIspDevId, u32 nIspCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
MS_S32 COMMON_ISP_PROC_FrameMetaDataInfoSaveToPool(CommonIspChData_t *pIspChData);
MS_BOOL COMMON_ISP_PROC_FrameMetaDataInfoSetNextPts(MS_U32 uDevId, MS_U32 uChnId, MI_U64 u64NextPts);
MS_BOOL COMMON_ISP_PROC_FrameMetaDataInfoAssignBuffer(MS_U32 uDevId, MS_U32 uChnId, CameraFrameMetaDataInfoBuffer_t *pstMetaBuffer);
void COMMON_ISP_PROC_Cus3aTriggerFrameEvent(CommonIspChData_t *pIspChData, u32 u3aMask);
void COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(CommonIspChData_t *pIspChData, CUS3A_ALGO_TYPE_e eType, u8 bEn);
void COMMON_ISP_PROC_Cus3aReopenEvent(CommonIspChData_t *pIspChData);
void COMMON_ISP_PROC_Cus3aResumeEvent(CommonIspChData_t *pIspChData);
void COMMON_ISP_PROC_FrameDoneIQ(CommonIspChData_t *pIspChData);
void COMMON_ISP_PROC_FrameDoneProc(void *pData, void *pParam);
void COMMON_ISP_PROC_FrameStartProc(void *pData, void *pParam);
int CameraIspContextSwitchSTA(MS_U32 uDevId, u32 uChnId, const MS_U32 *pphyMetaDataAddr, const MS_U32 *ptu32MetaDataSize);
MS_BOOL COMMON_ISP_PROC_ContextSwitch(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL COMMON_ISP_PROC_ContextSwitchDone(MS_U32 uDevId, MS_U32 uChnId);
void COMMON_ISP_PROC_SensorFrameDoneProc(void *pData, void *pParam);
void COMMON_ISP_PROC_SensorFrameDoneISR(void *pData, void *pDevId);
MS_BOOL COMMON_ISP_PROC_CheckDmaAlignment(const MHalVpeIspExtDmaBufferConfig_t *pstExtDmaCfg, u8 strideCheckAligment, u32 codeLine);
MS_BOOL COMMON_ISP_PROC_FillOutDmaConfigByExtDma(u32 nIspDevId, u32 nIspCh, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg, CameraRawStoreCfg_t *ptCfg);
MS_BOOL COMMON_ISP_PROC_FillOutDmaConfigByIrDma(u32 nIspDevId, u32 nIspCh, const MHalVpeIspIrDmaBufferConfig_t *pstIrDmaCfg, CameraRawStoreCfg_t *ptCfg);
MS_BOOL COMMON_ISP_PROC_ProcessOutDma(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
int CameraSetHdrRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchCfg_t *ptRawFetchCfg, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL COMMON_ISP_PROC_ProcessInDma(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL COMMON_ISP_PROC_ConfigAckTie1(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MS_U8 u8AckTieMask);
MS_BOOL COMMON_ISP_PROC_ConfigDataGen(MS_U32 uDevId, MS_U32 uChnId, MS_BOOL bEnable);
void COMMON_ISP_PROC_EarlyAwbDoneProc(void *pData, void *pParam);
MS_BOOL MHalVpeIspHdrConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalVpeIspHdrConfig_t *pstHdrCfg);
MS_BOOL MHalVpeIspSTAConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalVpeIspSTAConfig_t *pSTACfg);
inline MS_BOOL MHalVpeIspPdafConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspPdafConfig_t *pPDAFCfg);
MS_S32 COMMON_ISP_PROC_ApiSet(MS_U32 uDevId, MS_U32 uChnId, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_S32 COMMON_ISP_PROC_ApiGet(MS_U32 uDevId, MS_U32 uChnId, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_BOOL MHalVpeIspGetCus3AParams(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspCus3AParams_t *pstCus3AParams);
MS_BOOL MHalVpeIspGetSensorPad(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspGetSnrPadInfo_t *pSnrPadInfo, MS_U8 *pSensorPadId);

static IspFrameMetaData_t g_tIspFrameMetaDataPool[16];
static IspFramePtsData_t g_tIspFramePtsData[16];
static unsigned int g_nIspFramePtsDataIndex;
int ispinfo_output;
int ir_led;
int ir_cut;
int als_value;
int fw_ver;
int iq_ver;
int hdr_dbg;
u32 COMMON_ISP_PROC_FrameMetaDataInfoGet(int param_1, u32 param_2, int *param_3);

void COMMON_ISP_PROC_Cus3aTriggerFrameEvent(CommonIspChData_t *pIspChData, u32 u3aMask)
{
    if (((((pIspChData->_uIspCtrlFlag & 0x70) != 0) && ((pIspChData->_uIspCus3aFlag & 0x70) != 0)) &&
         (pIspChData->_uIspCus3aFlag & 0x100)) &&
        (pIspChData->_bIspInject3aProc == 0))
    {
        LIBCAMERA_POLL_IspmidFrameEvent(pIspChData->_uIspDevId, pIspChData->_uIspChnId, u3aMask);
        return;
    }
    return;
}

void COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(CommonIspChData_t *pIspChData, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    if (eType == E_ALGO_TYPE_AE)
    {
        if (!(pIspChData->_uIspCus3aFlag & 0x10))
        {
            return;
        }
    }
    else if (eType == E_ALGO_TYPE_AWB)
    {
        if (!(pIspChData->_uIspCus3aFlag & 0x20))
        {
            return;
        }
    }
    else if ((eType != E_ALGO_TYPE_AF) || (!(pIspChData->_uIspCus3aFlag & 0x40)))
    {
        return;
    }
    LIBCAMERA_POLL_IspmidAlgoEvent(pIspChData->_uIspDevId, pIspChData->_uIspChnId, eType, bEn);
    return;
}

void COMMON_ISP_PROC_Cus3aReopenEvent(CommonIspChData_t *pIspChData)
{
    if ((pIspChData->_uIspCtrlFlag & 0x70) != 0)
    {
        LIBCAMERA_POLL_IspmidReopenEvent(pIspChData->_uIspDevId, pIspChData->_uIspChnId);
        return;
    }
    return;
}

void COMMON_ISP_PROC_Cus3aResumeEvent(CommonIspChData_t *pIspChData)
{
    if ((pIspChData->_uIspCtrlFlag & 0x70) != 0)
    {
        LIBCAMERA_POLL_IspmidResumeEvent(pIspChData->_uIspDevId, pIspChData->_uIspChnId);
        return;
    }
    return;
}

void COMMON_ISP_PROC_FrameDoneIQ(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    HAL_ISP_HANDLE stHALISPHANDLE;
    u16 *pSrcNE;
    IQNoiseEst_t *pdnr_iq_noise_est;

    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if ((stDRVISPHANDLE != (DRV_ISP_HANDLE)0) &&
        (stHALISPHANDLE = COMMON_ISP_GetHalHnd(pIspChData->_uIspDevId), stHALISPHANDLE != (HAL_ISP_HANDLE)0))
    {
        pdnr_iq_noise_est = &pIspChData->IqNE0;
        HalIspHdrReadDynamicAlignEst(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 0,
                                     (pIspChData->stIspIqHdr).nalignGain);
        if (((pIspChData->_uIspCtrlFlag & 1) &&
             (pIspChData->_uIspCus3aFlag & 0x100)) &&
            (pSrcNE = (pIspChData->_pstIspAllStatsRefBuf).pNE, pSrcNE != (u16 *)0))
        {
            HalIspDnrReadIqNoiseEst(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 0, (u16 *)pdnr_iq_noise_est, pSrcNE);
        }
        HalIspDnrReadIqNoiseEst(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 0, (u16 *)pdnr_iq_noise_est,
                                (u16 *)pdnr_iq_noise_est);
        return;
    }
    return;
}

void COMMON_ISP_PROC_FrameDoneProc(void *pData, void *pParam)
{
    MS_BOOL bVal;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    HAL_ISP_HANDLE stHALISPHANDLE;
    void *pVirt;
    u32 u32Val;
    CommonIspChData_t *pIspChData;

    if (pData == (void *)0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(0);
        if (((((stDRVISPHANDLE != (DRV_ISP_HANDLE)0) &&
               (stHALISPHANDLE = COMMON_ISP_GetHalHnd(0), stHALISPHANDLE != (HAL_ISP_HANDLE)0)) &&
              (g_stCommonIspDev[0]._uIspCurSerialCh < 0x20)) &&
             ((pIspChData = g_stCommonIspDev[0]._pIspChDatas[g_stCommonIspDev[0]._uIspCurSerialCh],
               pIspChData != (CommonIspChData_t *)0 && (pIspChData->_bIspChnEn != 0)))) &&
            ((bVal = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID),
              bVal == 0 &&
                  ((!(g_nIspDbgSkipFuncFlag & 2) &&
                    (pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE))))))
        {
            bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if ((bVal != 0) && (pIspChData->hIspStatsBufFinishedHnd != (BufHandle)0))
            {
                u32Val = pIspChData->_uIspDevId;
                pVirt = BufGetVirtAddr(pIspChData->hIspStatsBufFinishedHnd);
                DRV_ISP_AssignAllStatsRefBuf(g_stDrvIspHnd + u32Val, pVirt, &pIspChData->_pstIspAllStatsRefBuf);
            }
            if ((pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE) &&
                (bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID), bVal != 0))
            {
                COMMON_ISP_PROC_Cus3aTriggerFrameEvent(pIspChData, 0);
            }
        }
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        return;
    }
    return;
}







void COMMON_ISP_PROC_FrameStartProc(void *pData, void *pParam)
{
    return;
}

int CameraIspContextSwitchSTA(MS_U32 uDevId, u32 uChnId, const MS_U32 *pphyMetaDataAddr, const MS_U32 *ptu32MetaDataSize)
{
    return 0;
}

MS_BOOL COMMON_ISP_PROC_ContextSwitch(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bVal;
    u32 u32Val;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    CommonIspChData_t *pIspChData;
    CommonIspProcFrameInfo_t tProcFrameInfo;

    if (pstCmdQInfo == (MHAL_CMDQ_CmdqInterface_t *)0)
    {
        ISPMID_ERR("%s, Cmdq is NULL!\n", __FUNCTION__);
        return 0;
    }
    if ((uDevId != 0) || (uChnId > 0x1f))
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return 0;
        }
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId,
                    uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(0);
    if ((stDRVISPHANDLE == (DRV_ISP_HANDLE)0) ||
        (pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId], pIspChData == (CommonIspChData_t *)0))
    {
        ISPMID_ERR("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", __FUNCTION__, 0, uChnId);
    }
    else
    {
        if (((pIspChData->_uIspDevId == 0) && (pIspChData->_uIspChnId == uChnId)) &&
            (pIspChData->_bIspChnEn != 0))
        {
            bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (bVal == 0)
            {
                if (g_stCommonIspDev[0].bIspSuspendStatus == 0)
                {
                    if (pIspChData->_bIspInject3aProc == 0)
                    {
                        pIspChData->_u64IspFrameCount++;
                    }
                    pIspChData->_u64IspMetaInfo = pstProcessCfg->stVidInfo.u64MetaInfo & 0xffffffffffffULL;
                    CamOsMemset(&tProcFrameInfo, 0, sizeof(tProcFrameInfo));
                    tProcFrameInfo.uProcFrmChn = pIspChData->_uIspChnId;
                    tProcFrameInfo.uProcFrmFrameId = pIspChData->_u64IspFrameCount;
                    tProcFrameInfo.uProcMetaInfo = pIspChData->_u64IspMetaInfo;
                    tProcFrameInfo.nProcFrmMloadBufId = -1;
                    tProcFrameInfo.bUpdateCusIQ = (u8)(pstProcessCfg->stVidInfo).u16CustomFlag & 3;
                    tProcFrameInfo.eProcFrmHistoSrcSel = pIspChData->_eIspHistoSrcSel;
                    tProcFrameInfo.eProcFrmAwbSrcSel = pIspChData->_eIspAwbSrcSel;
                    if (((pIspChData->_uIspCtrlFlag & 12) != 0) && ((pIspChData->IqNE0).dummy2 != 0xdb))
                    {
                        tProcFrameInfo.nProcFrmMloadBufId = IspMLoadNextFrame(pIspChData->_hIspMloadHnd);
                        if (tProcFrameInfo.nProcFrmMloadBufId < 0)
                        {
                            ISPMID_ERR("%s, ISP device/chn ID(%d, %d) mload out of memory\n", __FUNCTION__, pIspChData->_uIspDevId, pIspChData->_uIspChnId);
                        }
                        pIspChData->nIspMloadFireResult = -1;
                    }
                    COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, pstCmdQInfo, E_ISP_CMDQ_IF_CB_BUF);
                    COMMON_ISP_FullConfig(pIspChData, E_ISP_STATE_RUNTIME);
                    COMMON_ISP_CmdqBuffKick(pIspChData->_uIspDevId);
                    if ((((pIspChData->_uIspCtrlFlag & 12) != 0) && ((pIspChData->IqNE0).dummy2 != 0xdb)) &&
                        (pIspChData->nIspMloadFireResult == 0))
                    {
                        COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, pstCmdQInfo, E_ISP_CMDQ_IF_CB_CMDQ);
                        COMMON_ISP_CmdqAddWaitEvent(pIspChData->_uIspDevId, E_ISP_CMDQ_IRQ_MLOAD_DONE, 0, 0);
                    }
                    tProcFrameInfo.hProcFrmStatsBufWorkingHnd = pIspChData->hIspStatsBufWorkingHnd;
                    DRV_ISP_GetAllStatsRefBufFromLayout(g_stDrvIspHnd + pIspChData->_uIspDevId, &tProcFrameInfo._pstProcFrmAllStatsRefBuf);
                    s32Val = IspFrameCtxtRingBufPush(g_stCommonIspDev[0].hProcFrameQueueHnd, &tProcFrameInfo);
                    if (s32Val < 0)
                    {
                        u32Val = IspLogGetEn();
                        if (u32Val & 2)
                        {
                            CamOsPrintf("%s, ISP device ID(%d) Push frame data fail.\n", __FUNCTION__, pIspChData->_uIspDevId);
                            bVal = 0;
                            goto next2;
                        }
                        goto next;
                    }
                }
            }
            else
            {
                pIspChData->_u64IspFrameCount++;
                pIspChData->nIspMloadFireResult = -1;
                COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, pstCmdQInfo, E_ISP_CMDQ_IF_CB_BUF);
                COMMON_ISP_FullConfig(pIspChData, E_ISP_STATE_RUNTIME);
                LIBCAMERA_ConfigCaptureStart(pIspChData);
                COMMON_ISP_CmdqBuffKick(pIspChData->_uIspDevId);
                if ((((pIspChData->_uIspCtrlFlag & 12) != 0) && ((pIspChData->IqNE0).dummy2 != 0xdb)) &&
                    (pIspChData->nIspMloadFireResult == 0))
                {
                    COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, pstCmdQInfo, E_ISP_CMDQ_IF_CB_CMDQ);
                    COMMON_ISP_CmdqAddWaitEvent(pIspChData->_uIspDevId, E_ISP_CMDQ_IRQ_MLOAD_DONE, 0, 0);
                }
            }
            bVal = 0x01;
            goto next2;
        }
        ISPMID_DBG("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n", __FUNCTION__, pIspChData->_uIspDevId, 0, pIspChData->_uIspChnId, uChnId, (u32)pIspChData->_bIspChnEn);
    }
next:
    bVal = 0;
next2:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return bVal;
}

MS_BOOL COMMON_ISP_PROC_ContextSwitchDone(MS_U32 uDevId, MS_U32 uChnId)
{
    MS_BOOL bVal;
    MI_BOOL stBOOL;
    MS_BOOL bVal2;
    u32 u32Val;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    BufHandle hBuf;
    void *pVirt;
    MS_U32 stMSU32;
    int s32Val;
    u32 u32Val2;
    CommonIspChData_t *pIspChData;
    MI_VIF_INTL_MetaData_t stVIFINTLMetaData;
    CommonIspProcFrameInfo_t tProcFrameInfo;

    memset(&stVIFINTLMetaData, 0, 0x10);
    if ((uDevId != 0) || (uChnId > 0x1f))
    {
        u32Val = IspLogGetEn();
        if ((u32Val & 2) == 0)
        {
            return 0;
        }
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__,
                    uDevId, uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(0);
    if ((stDRVISPHANDLE == (DRV_ISP_HANDLE)0) ||
        (pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId], pIspChData == (CommonIspChData_t *)0))
    {
        ISPMID_ERR("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", __FUNCTION__, 0, uChnId);
    }
    else
    {
        if (((pIspChData->_uIspDevId == 0) && (pIspChData->_uIspChnId == uChnId)) &&
            (pIspChData->_bIspChnEn != 0))
        {
            bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (bVal == 0)
            {
                if (g_stCommonIspDev[0].bIspSuspendStatus == 0)
                {
                    CamOsMemset(&tProcFrameInfo, 0, sizeof(tProcFrameInfo));
                    s32Val = IspFrameCtxtRingBufPop(g_stCommonIspDev[0].hProcFrameQueueHnd, &tProcFrameInfo);
                    bVal = 0;
                    if (s32Val < 0)
                    {
                        u32Val = IspLogGetEn();
                        if (u32Val & 2)
                        {
                            CamOsPrintf("%s ISP device ID(%d) Pop frame data fail.\n", __FUNCTION__, 0);
                            goto next3;
                        }
                    }
                    else
                    {
                        if (tProcFrameInfo.uProcFrmChn == uChnId)
                        {
                            if (tProcFrameInfo.hProcFrmStatsBufWorkingHnd != (BufHandle)0)
                            {
                                bVal2 = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
                                if ((bVal2 == 0) ||
                                    (((bVal2 = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType), bVal2 == 0x01 && (bVal2 = HalIspIsModuleAfterRot(E_ISP_MODULE_STATS), bVal2 != 0)) &&
                                      (pIspChData->_u64IspFrameCount > 1))))
                                {
                                    bVal = 0x01;
                                    CamOsMemcpy(&pIspChData->_pstIspAllStatsRefBuf, &tProcFrameInfo._pstProcFrmAllStatsRefBuf,
                                                sizeof(tProcFrameInfo._pstProcFrmAllStatsRefBuf));
                                    pIspChData->_uIspCus3aFlag = pIspChData->_uIspCus3aFlag | 0x100;
                                }
                                COMMON_ISP_PROC_FrameDoneIQ(pIspChData);
                                stMSU32 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
                                stBOOL = (*g_mi_vif_internal_apis.mi_vif_GetUserSensorShutterGain)(stMSU32, &stVIFINTLMetaData);
                                if (stBOOL == 0x01)
                                {
                                    (pIspChData->tAe).tAeOutput.Shutter = stVIFINTLMetaData.u32SnrShutter;
                                    (pIspChData->tAe).tAeOutput.SensorGain = stVIFINTLMetaData.u32SnrGain;
                                    COMMON_ISP_PROC_Cus3aResumeEvent(pIspChData);
                                    ISPMID_INFO(KERN_WARNING "%s, set shut and gain from vif,us:%d,gain:%d\n", __FUNCTION__, stVIFINTLMetaData.u32SnrShutter, stVIFINTLMetaData.u32SnrGain);
                                }
                                if (((tProcFrameInfo.bUpdateCusIQ & 3) != 2) && (bVal != 0))
                                {
                                    COMMON_ISP_PROC_Cus3aTriggerFrameEvent(pIspChData, 0);
                                }
                                if ((((pIspChData->hIspStatsBufPoolHnd != (BufPoolHandle)0) &&
                                      (tProcFrameInfo.hProcFrmStatsBufWorkingHnd != (BufHandle)0)) &&
                                     (s32Val = BufPoolPut(pIspChData->hIspStatsBufPoolHnd, tProcFrameInfo.hProcFrmStatsBufWorkingHnd), s32Val != 0)) &&
                                    (u32Val = IspLogGetEn(), u32Val & 2))
                                {
                                    CamOsPrintf("%s, ISP device/chn ID(%d, %d) Put stats fail.\n", __FUNCTION__, pIspChData->_uIspDevId,
                                                tProcFrameInfo.uProcFrmChn);
                                }
                            }
                            if ((((pIspChData->_uIspCtrlFlag & 12) != 0) && ((pIspChData->IqNE0).dummy2 != 0xdb)) && (tProcFrameInfo.nProcFrmMloadBufId > -1))
                            {
                                IspMLoadFreeFrame(pIspChData->_hIspMloadHnd, tProcFrameInfo.nProcFrmMloadBufId);
                            }
                            goto next;
                        }
                        u32Val = IspLogGetEn();
                        if (u32Val & 2)
                        {
                            CamOsPrintf("%s ProcFrmChn:%d NOT equal to uChnId:%d ???\n", __FUNCTION__, tProcFrameInfo.uProcFrmChn, uChnId);
                            goto next3;
                        }
                    }
                    goto next2;
                }
            }
            else
            {
                LIBCAMERA_ConfigCaptureEnd(pIspChData);
                hBuf = pIspChData->hIspStatsBufWorkingHnd;
                pIspChData->hIspStatsBufFinishedHnd = hBuf;
                if (hBuf != (BufHandle)0)
                {
                    u32Val2 = pIspChData->_uIspDevId;
                    pVirt = BufGetVirtAddr(hBuf);
                    DRV_ISP_AssignAllStatsRefBuf(g_stDrvIspHnd + u32Val2, pVirt, &pIspChData->_pstIspAllStatsRefBuf);
                }
                bVal = HalIspIsRotEngineType(pIspChData->_eIspRotationType);
                if ((bVal == 0) ||
                    (((bVal = HalIspIsRotEngineType(pIspChData->_eIspRotationType), bVal == 0x01 &&
                                                                                        (bVal = HalIspIsModuleAfterRot(E_ISP_MODULE_STATS), bVal != 0)) &&
                      (pIspChData->_u64IspFrameCount > 2))))
                {
                    pIspChData->_uIspCus3aFlag = pIspChData->_uIspCus3aFlag | 0x100;
                }
                COMMON_ISP_PROC_FrameDoneIQ(pIspChData);
                stMSU32 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
                stBOOL = (*g_mi_vif_internal_apis.mi_vif_GetUserSensorShutterGain)(stMSU32, &stVIFINTLMetaData);
                if (stBOOL == 0x01)
                {
                    (pIspChData->tAe).tAeOutput.Shutter = stVIFINTLMetaData.u32SnrShutter;
                    (pIspChData->tAe).tAeOutput.SensorGain = stVIFINTLMetaData.u32SnrGain;
                    COMMON_ISP_PROC_Cus3aResumeEvent(pIspChData);
                    ISPMID_INFO(KERN_WARNING "%s, set shut and gain from vif,us:%d,gain:%d\n", __FUNCTION__, stVIFINTLMetaData.u32SnrShutter, stVIFINTLMetaData.u32SnrGain);
                }
                COMMON_ISP_PROC_Cus3aTriggerFrameEvent(pIspChData, 0);
            }
        next:
            bVal = 0x01;
            goto next3;
        }
        ISPMID_DBG("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n", __FUNCTION__, pIspChData->_uIspDevId, 0, pIspChData->_uIspChnId, uChnId, (u32)pIspChData->_bIspChnEn);
    }
next2:
    bVal = 0;
next3:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return bVal;
}




void COMMON_ISP_PROC_SensorFrameDoneISR(void *pData, void *pDevId)
{
    MI_U32 stU32;
    int s32Val;
    u32 u32Val;
    MI_U32 stU32s[2];
    u8 u8Vals[4];
    MS_U32 stMSU32s[2];

    u32Val = 0;
    stU32s[0] = 0;
    stU32s[1] = 0;
    if (pData < (void *)0x10)
    {
        (*g_mi_vif_internal_apis.DRV_VIF_GetDevIDByPipeID)((MI_U32)pData, stU32s);
        stU32 = (*g_mi_vif_internal_apis.DRV_VIF_COMMON_ChnId2DevId)(stU32s[0]);
        (*g_mi_vif_internal_apis.DRV_VIF_Dev2GroupId)((u8)stU32, stU32s + 1);
        (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId)((u8)stU32s[1], (u8)stU32, (u8 *)&u32Val, u8Vals);
        if ((u32Val < 9) && (stU32s[0] < 12))
        {
            stMSU32s[0] = 0;
            s32Val = COMMON_ISP_GetIspDeviceMapByWdmaId((MS_U32)pData, stMSU32s);
            if (s32Val != -1)
            {
                DRV_ISP_WORK_ThreadWqAddInIsr(stMSU32s[0], COMMON_ISP_PROC_SensorFrameDoneProc,
                                              g_stCommonIspDev + stMSU32s[0],
                                              (void *)((u32Val & 0xffff) | (int)pData << 0x10));
            }
        }
    }
    return;
}



MS_BOOL COMMON_ISP_PROC_ProcessOutDma(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    u32 u32Val;
    int s32Val;
    MS_BOOL bVal;
    CommonIspChData_t *pVal;
    CameraRawStoreCfg_t stCameraRawStoreCfg;

    if (pstCmdQInfo == (MHAL_CMDQ_CmdqInterface_t *)0)
    {
        ISPMID_ERR("%s, Cmdq is NULL!\n", __FUNCTION__);
        return 0;
    }
    if (pstProcessCfg == (MHalVpeIspProcessConfig_t *)0)
    {
        return 0x01;
    }
    if ((uDevId != 0) || (uChnId > 0x1f))
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return 0;
        }
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId,
                    uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pVal = g_stCommonIspDev[0]._pIspChDatas[uChnId];
    if (pVal == (CommonIspChData_t *)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", __FUNCTION__, 0, uChnId);
            bVal = 0;
            goto next2;
        }
    }
    else if (((pVal->_uIspDevId == 0) && (pVal->_uIspChnId == uChnId)) &&
             (pVal->_bIspChnEn != 0))
    {
        if ((pstProcessCfg->stExtDmaCfg).bDmaPortEn != 0x01)
        {
        next:
            bVal = 0x01;
            goto next2;
        }
        if (&pstProcessCfg->stExtDmaCfg != (MHalVpeIspExtDmaBufferConfig_t *)0)
        {
            CamOsMemset(&stCameraRawStoreCfg, 0, 0x80);
            COMMON_ISP_PROC_FillOutDmaConfigByExtDma(pVal->_uIspDevId, pVal->_uIspChnId, &pstProcessCfg->stExtDmaCfg, &stCameraRawStoreCfg);
            COMMON_ISP_CmdqPreSwitchMode(pVal->_uIspDevId, pstCmdQInfo, E_ISP_CMDQ_IF_CB_CMDQ);
            DRV_ISP_PollCmdqIrq(g_stDrvIspHnd, 0x10, 1000000000);
            s32Val = LIBCAMERA_CameraIspRawStore(pVal->_uIspDevId, pVal->_uIspChnId, eRawStoreNode_ISPOUT, &stCameraRawStoreCfg);
            if (s32Val != -1)
                goto next;
            u32Val = IspLogGetEn();
            if (u32Val & 2)
            {
                CamOsPrintf("[%s] LIBCAMERA_CameraIspRawStore error.\n", __FUNCTION__);
            }
        }
    }
    else
    {
        ISPMID_DBG("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n", __FUNCTION__, pVal->_uIspDevId, 0, pVal->_uIspChnId, uChnId, (u32)pVal->_bIspChnEn);
    }
    bVal = 0;
next2:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return bVal;
}

int CameraSetHdrRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchCfg_t *ptRawFetchCfg, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    return 0;
}



MS_BOOL COMMON_ISP_PROC_ProcessInDma(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bVal;
    u32 u32Val;
    CameraRawFetchNode_e eRawFetchNode;
    CommonIspChData_t *pIspChData;
    MS_BOOL bVal2;
    CameraRawFetchCfg_t stCameraRawFetchCfg;

    if (pstCmdQInfo == (MHAL_CMDQ_CmdqInterface_t *)0)
    {
        ISPMID_ERR("%s, Cmdq is NULL!\n", __FUNCTION__);
        return 0;
    }
    if (pstProcessCfg == (MHalVpeIspProcessConfig_t *)0)
    {
        return 0;
    }
    if (*(int *)((int)(pstProcessCfg->stVidInfo).u64PhyAddr + 4) == 0 &&
        (int)(pstProcessCfg->stVidInfo).u64PhyAddr[0] == 0)
    {
        return 0x01;
    }
    if ((uDevId != 0) || (uChnId > 0x1f))
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return 0;
        }
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId,
                    uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId];
    if (pIspChData == (CommonIspChData_t *)0)
    {
        ISPMID_ERR("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", __FUNCTION__, 0, uChnId);
    }
    else
    {
        if (((pIspChData->_uIspDevId == 0) && (pIspChData->_uIspChnId == uChnId)) &&
            (pIspChData->_bIspChnEn != 0))
        {
            bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (bVal == 0)
            {
                CamOsMemset(&stCameraRawFetchCfg, 0, 0x48);
                stCameraRawFetchCfg.ePixelFmt = pIspChData->_eIspOpenPixelFmtDomain;
                stCameraRawFetchCfg.nIsRawFetchAutoMode = 0;
                stCameraRawFetchCfg.nIsRawFetchRingMode = 0;
                stCameraRawFetchCfg.eBayerID = pIspChData->_eIspOpenBayerId;
                stCameraRawFetchCfg.eYuvOrder = pIspChData->_eIspOpenYuvOrder;
                stCameraRawFetchCfg.nPitch = (pstProcessCfg->stVidInfo).u32Stride[0];
                stCameraRawFetchCfg.nStartX = (u32)(pIspChData->_stIspCfgAttr).u16PdafMode;
                stCameraRawFetchCfg.nHeight = (pIspChData->_stIspCfgAttr).tCrop.h;
                stCameraRawFetchCfg.nWidth = (pIspChData->_stIspCfgAttr).tCrop.w + stCameraRawFetchCfg.nStartX;
                ISP_PART(stCameraRawFetchCfg.nPhysAddr, u32, 0) = (u32)(pstProcessCfg->stVidInfo).u64PhyAddr[0];
                ISP_PART(stCameraRawFetchCfg.nPhysAddr, u32, 4) = *(int *)((int)(pstProcessCfg->stVidInfo).u64PhyAddr + 4);
                stCameraRawFetchCfg.eHdrType = (pIspChData->stHdrCfg).eHDRMode;
                stCameraRawFetchCfg.eCompressMode = (pstProcessCfg->stVidInfo).eMHalCompressMode;
                stCameraRawFetchCfg.eCrcMode = (pstProcessCfg->stVidInfo).eCrcMode;
                COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, pstCmdQInfo, E_ISP_CMDQ_IF_CB_CMDQ);
                COMMON_ISP_MaskIspInput(pIspChData->_uIspDevId, pIspChData, 0, 0, 0x01);
                bVal = 0;
                switch ((pIspChData->stHdrCfg).eHDRMode)
                {
                case eIspHdrType_OFF:
                case eIspHdrType_EMB:
                    LIBCAMERA_CameraIspRawFetch(pIspChData->_uIspDevId, pIspChData->_uIspChnId, eRawFetchNode_P0HEAD, &stCameraRawFetchCfg);
                    eRawFetchNode = eRawFetchNode_P0HEAD;
                    break;
                case eIspHdrType_VC:
                case eIspHdrType_DOL:
                case eIspHdrType_DCG:
                    LIBCAMERA_CameraIspRawFetch(pIspChData->_uIspDevId, pIspChData->_uIspChnId, eRawFetchNode_P0HEAD, &stCameraRawFetchCfg);
                    LIBCAMERA_CameraIspRawFetchTrigger(pIspChData->_uIspDevId, pIspChData->_uIspChnId, eRawFetchNode_P0HEAD);
                    u32Val = stCameraRawFetchCfg.nHeight * (pstProcessCfg->stVidInfo).u32Stride[0];
                    bVal2 = ((u32)(((u32)stCameraRawFetchCfg.nPhysAddr) + (u32Val)) < (u32)((u32)stCameraRawFetchCfg.nPhysAddr));
                    ISP_PART(stCameraRawFetchCfg.nPhysAddr, u32, 0) = (u32)stCameraRawFetchCfg.nPhysAddr + u32Val;
                    ISP_PART(stCameraRawFetchCfg.nPhysAddr, u32, 4) = ISP_PART(stCameraRawFetchCfg.nPhysAddr, u32, 4) + (u32)bVal2;
                    LIBCAMERA_CameraIspRawFetch(pIspChData->_uIspDevId, pIspChData->_uIspChnId, eRawFetchNode_P1HEAD, &stCameraRawFetchCfg);
                    eRawFetchNode = eRawFetchNode_P1HEAD;
                    break;
                default:
                    goto next;
                }
                LIBCAMERA_CameraIspRawFetchTrigger(pIspChData->_uIspDevId, pIspChData->_uIspChnId, eRawFetchNode);
            }
            bVal = 0x01;
            goto next;
        }
        ISPMID_DBG("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n", __FUNCTION__, pIspChData->_uIspDevId, 0, pIspChData->_uIspChnId, uChnId, (u32)pIspChData->_bIspChnEn);
    }
    bVal = 0;
next:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return bVal;
}





MS_BOOL COMMON_ISP_PROC_ConfigAckTie1(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MS_U8 u8AckTieMask)
{
    u32 u32Val;
    u32 u32Val2;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_BOOL bVal;
    CommonIspChData_t *pIspChData;
    MS_U32 stMSU32;
    MS_U32 stMSU322;
    MHAL_CMDQ_CmdqInterface_t *pVal;

    u32Val2 = (u32)u8AckTieMask;
    if ((uDevId == 0) && (uChnId < 0x20))
    {
        if (pstCmdQInfo != (MHAL_CMDQ_CmdqInterface_t *)0)
        {
            stMSU32 = uChnId;
            pVal = pstCmdQInfo;
            CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
            stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(0);
            if (stDRVISPHANDLE == (DRV_ISP_HANDLE)0)
            {
                ISPMID_ERR("%s, ISP device/chn ID(%d, %d) NULL handle!\n", __FUNCTION__, 0, uChnId);
                bVal = 0xff;
            }
            else
            {
                pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId];
                if (pIspChData == (CommonIspChData_t *)0)
                {
                    u32Val = IspLogGetEn();
                    if (u32Val & 2)
                    {
                        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", __FUNCTION__, 0, uChnId);
                        bVal = 0;
                        goto next;
                    }
                }
                else
                {
                    if (((pIspChData->_uIspDevId == 0) && (pIspChData->_uIspChnId == uChnId)) &&
                        (pIspChData->_bIspChnEn != 0))
                    {
                        (pIspChData->_stIspCfgAttr).u8IspAckTie1Mask = u8AckTieMask;
                        COMMON_ISP_CmdqPreSwitchMode(0, pstCmdQInfo, E_ISP_CMDQ_IF_CB_CMDQ);
                        COMMON_ISP_AckTie1Cfg(pIspChData, 0, (pIspChData->_stIspCfgAttr).u8IspAckTie1Mask);
                        bVal = 0x01;
                        goto next;
                    }
                    ISPMID_DBG("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n", __FUNCTION__, pIspChData->_uIspDevId, 0, pIspChData->_uIspChnId, uChnId, (u32)pIspChData->_bIspChnEn);
                }
                bVal = 0;
            }
        next:
            CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
            return bVal;
        }
        ISPMID_ERR("%s, Cmdq is NULL!\n", __FUNCTION__);
    }
    else
    {
        stMSU32 = uDevId;
        stMSU322 = uChnId;
        ISPMID_ERR("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId, uChnId);
    }
    return 0;
}



















MS_BOOL COMMON_ISP_PROC_ConfigDataGen(MS_U32 uDevId, MS_U32 uChnId, MS_BOOL bEnable)
{
    u32 u32Val;
    u32 u32Val2;
    MS_BOOL bVal;
    CommonIspChData_t *pVal;
    MS_U32 stMSU32;
    MS_U32 stMSU322;

    u32Val2 = (u32)bEnable;
    if ((uDevId != 0) || (uChnId > 0x1f))
    {
        stMSU32 = uDevId;
        stMSU322 = uChnId;
        u32Val = IspLogGetEn();
        if ((u32Val & 2) != 0)
        {
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId, uChnId);
            return 0;
        }
        return 0;
    }
    stMSU32 = uChnId;
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pVal = g_stCommonIspDev[0]._pIspChDatas[uChnId];
    if (pVal == (CommonIspChData_t *)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", __FUNCTION__, 0, uChnId);
            bVal = 0;
            goto next;
        }
    }
    else
    {
        if (((pVal->_uIspDevId == 0) && (pVal->_uIspChnId == uChnId)) &&
            (pVal->_bIspChnEn != 0))
        {
            bVal = 0x01;
            goto next;
        }
        ISPMID_DBG("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n", __FUNCTION__, pVal->_uIspDevId, 0, pVal->_uIspChnId, uChnId, (u32)pVal->_bIspChnEn);
    }
    bVal = 0;
next:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return bVal;
}

MS_BOOL MHalVpeIspSTAConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalVpeIspSTAConfig_t *pSTACfg)
{
    return 0x01;
}

MS_BOOL MHalVpeIspPdafConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspPdafConfig_t *pPDAFCfg)
{
    return 0x01;
}

MS_S32 COMMON_ISP_PROC_ApiSet(MS_U32 uDevId, MS_U32 uChnId, MS_U32 nCtlID, MS_U32 nSize, void *pData)
{
    u32 u32Val;
    s32 sts32;

    if ((uDevId == 0) && (uChnId < 0x20))
    {
        sts32 = MS_CAM_IspApiSet(0, uChnId, nCtlID, nSize, pData);
        return sts32;
    }
    u32Val = IspLogGetEn();
    if (u32Val & 2)
    {
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId, uChnId);
    }
    return 0;
}

MS_S32 COMMON_ISP_PROC_ApiGet(MS_U32 uDevId, MS_U32 uChnId, MS_U32 nCtlID, MS_U32 nSize, void *pData)
{
    u32 u32Val;
    s32 sts32;

    if ((uDevId == 0) && (uChnId < 0x20))
    {
        sts32 = MS_CAM_IspApiGet(0, uChnId, nCtlID, nSize, pData);
        return sts32;
    }
    u32Val = IspLogGetEn();
    if (u32Val & 2)
    {
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId, uChnId);
    }
    return 0;
}











MS_BOOL MHalVpeIspGetCus3AParams(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspCus3AParams_t *pstCus3AParams)
{
    MS_BOOL bVal;
    int s32Val;
    MS_U32 stMSU32;
    CusAEInfo_t stCusAEInfo;

    stMSU32 = 0;
    CamOsMemset(&stCusAEInfo, 0, 0x5f);
    s32Val = LIBCAMERA_CameraIspGetAeCurStatus(uDevId, uChnId, &stCusAEInfo);
    if (s32Val == 0)
    {
        pstCus3AParams->u32Shutter = stCusAEInfo.Shutter;
        pstCus3AParams->u32SensorGain = stCusAEInfo.SensorGain;
        pstCus3AParams->u32CurFPS = stCusAEInfo.CurFPS;
        pstCus3AParams->u32IspGain = stCusAEInfo.IspGain;
        pstCus3AParams->u32IsoGain = (stCusAEInfo.SensorGain * stCusAEInfo.IspGain + 0x80000) >> 0x14;
        pstCus3AParams->u32Reserved = 0x5a;
        s32Val = LIBCAMERA_CameraIspGetHistDelayIndex(uDevId, uChnId, &stMSU32);
        if (s32Val != 0)
        {
            ISPMID_INFO(KERN_WARNING "[%s] hist delay index empty", __FUNCTION__);
        }
        bVal = 0x01;
        pstCus3AParams->u32HistDelayIdx = stMSU32;
    }
    else
    {
        ISPMID_ERR("[%s] can not get Cus3AParams by CameraGetAeCurStatus!!!", __FUNCTION__);
        bVal = 0;
    }
    return bVal;
}







MS_BOOL MHalVpeIspGetSensorPad(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspGetSnrPadInfo_t *pSnrPadInfo, MS_U8 *pSensorPadId)
{
    MI_U32 stU32;
    MI_U32 stU322;
    MHalIspTopInputMode_e stMHalIspTopInputModee;
    u8 u8Val;
    MI_U32 stU323;
    MI_U32 stU324;

    stMHalIspTopInputModee = pSnrPadInfo->eInput;
    stU323 = 0;
    u8Val = 0;
    stU324 = 0;
    if (stMHalIspTopInputModee == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
    {
        stU322 = 0;
        if (uDevId != 0)
        {
            if (uDevId != 1)
            {
                return 0;
            }
            stU322 = 0x10;
        }
    }
    else
    {
        if (E_MHAL_VPE_BIND_WDMA10 < pSnrPadInfo->eWdmaId)
        {
            return 0;
        }
        stU322 = pSnrPadInfo->eWdmaId - E_MHAL_VPE_BIND_WDMA0;
    }
    (*g_mi_vif_internal_apis.DRV_VIF_GetDevIDByPipeID)(stU322, &stU324);
    stU32 = (*g_mi_vif_internal_apis.DRV_VIF_COMMON_ChnId2DevId)(stU324);
    (*g_mi_vif_internal_apis.DRV_VIF_Dev2GroupId)(stU32 & 0xff, &stU323);
    (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId)((u8)stU323, (u8)stU32, pSensorPadId, &u8Val);
    ISPMID_INFO(KERN_WARNING "[%s] pipe id: %d  vif ch: %d  dev id:%d  group id: %d  snr pad: %d isframe %d", __FUNCTION__, stU322, stU324, stU32 & 0xff, stU323, (u32)*pSensorPadId, (u32)(stMHalIspTopInputModee != E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE));
    return 0x01;
}

void COMMON_ISP_PROC_SensorFrameDoneProc(void *pData, void *pParam)
{
    MS_BOOL bVal;
    MS_U32 nVifCh;
    IspMidWorkResult_e stIspMidWorkResulte;
    int s32Val;
    u32 u32Val;
    int *ps32Val;
    CommonIspChData_t *pIspChData;
    MS_U64 stMSU64;
    int *ps32Val2;

    CamOsMutexLock((CamOsMutex_t *)((int)pData + 4));
    ps32Val = (int *)((int)pData + 0x68);
    while (true)
    {
        ps32Val2 = ps32Val + 1;
        s32Val = *ps32Val;
        if ((((s32Val != 0) && (*(char *)(s32Val + 8) != 0)) &&
             (bVal = COMMON_ISP_IsRealtimeMode(*(CameraMode_e *)(s32Val + 0x14), ~E_MHAL_ISP_INPUT_MODE_INVALID),
              bVal == 0)) &&
            ((pIspChData = (CommonIspChData_t *)*ps32Val,
              pIspChData->_uIspSensorBindId == ((u32)pParam & 0xffff) &&
                  (pIspChData->_uIspWdmaBindId == (u32)pParam >> 0x10))))
            break;
        ps32Val = ps32Val2;
        if (ps32Val2 == (int *)((int)pData + 0xe8))
        {
        next:
            CamOsMutexUnlock((CamOsMutex_t *)((int)pData + 4));
            return;
        }
    }
    nVifCh = COMMON_ISP_GetVifChBySensorId((u32)pParam & 0xffff);
    if (pIspChData->_uIspCtrlFlag & 0x10)
    {
        stMSU64 = COMMON_ISP_GetSensorFrmCnt(pIspChData);
        pIspChData->_uIspCurSensorFID = stMSU64;
        while ((u32Val = (u32)pIspChData->_uIspCurSensorFID,
                stMSU64 != ((u64)(*(int *)((int)&pIspChData->_uIspCurSensorFID + 4) +
                                  (u32)(u32Val > 0xfffffffc))
                                << 32 |
                            (u32)(u32Val + 3)) &&
                    (stIspMidWorkResulte = IspMidWorkExecute(&pIspChData->_stIspIqWQ, pIspChData->_uIspCurSensorFID,
                                                             ISPMID_WORK_PARAM_TYPE_SENSOR, 1, 0),
                     stIspMidWorkResulte != ISPMID_WORK_FAIL)))
        {
            stMSU64++;
        }
        COMMON_ISP_SetSensorAeNotify(nVifCh, pIspChData);
    }
    goto next;
}

u32 COMMON_ISP_PROC_FrameMetaDataInfoGet(int param_1, u32 param_2, int *param_3)
{
    int s32Val;
    IspFramePtsData_t *pVal;
    MS_U32 stMSU32;
    MS_U32 stMSU322;

    if (((param_1 == 0) && (param_2 < 0x20)) && (param_3 != (int *)0))
    {
        pVal = g_tIspFramePtsData;
        s32Val = 0;
        do
        {
            if (param_3[1] == *(int *)((int)&pVal->u64FramePts + 4) &&
                *param_3 == (int)pVal->u64FramePts)
            {
                stMSU32 = g_tIspFramePtsData[s32Val].u32FenceID;
                param_3[2] = g_tIspFrameMetaDataPool[stMSU32].u32Shutter;
                stMSU322 = g_tIspFrameMetaDataPool[stMSU32].u32ColorTmp;
                param_3[3] = g_tIspFrameMetaDataPool[stMSU32].u32SensorGain;
                param_3[4] = stMSU322;
                return 0;
            }
            s32Val++;
            pVal++;
        } while (s32Val != 0x10);
    }
    else
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, param_2);
    }
    return -1;
}

MS_S32 COMMON_ISP_PROC_FrameMetaDataInfoSaveToPool(CommonIspChData_t *pIspChData)
{
    int s32Mod0;
    u32 u32Val;
    MS_S32 stMSS32;
    u32 u32Val2;

    if (pIspChData == (CommonIspChData_t *)0)
    {
        ISPMID_ERR("%s, data:NULL\n", __FUNCTION__);
        stMSS32 = -1;
    }
    else
    {
        u32Val2 = (u32)(u8)(pIspChData->tDbgInfo).nLastFrameIndex;
        u32Val = (u16)pIspChData->_u64IspFrameCount & 15;
        s32Mod0 = (int)(u32Val2 + 3) % (int)(6);
        stMSS32 = 0;
        g_tIspFrameMetaDataPool[u32Val].u32Shutter = (pIspChData->tDbgInfo).Shutter[s32Mod0];
        g_tIspFrameMetaDataPool[u32Val].u32SensorGain = (pIspChData->tDbgInfo).SensorGain[s32Mod0];
        g_tIspFrameMetaDataPool[u32Val].u32ColorTmp = (pIspChData->tDbgInfo).ColorTmp[u32Val2];
    }
    return stMSS32;
}

MS_BOOL COMMON_ISP_PROC_FrameMetaDataInfoSetNextPts(MS_U32 uDevId, MS_U32 uChnId, MI_U64 u64NextPts)
{
    u32 u32Val;
    u32 u32Val2;
    MS_U32 stMSU32;

    u32Val2 = (u32)(u64NextPts >> 0x20);
    if ((uDevId == 0) && (uChnId < 0x20))
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        if (g_stCommonIspDev[0]._pIspChDatas[uChnId] != (CommonIspChData_t *)0)
        {
            u32Val = (u16)g_stCommonIspDev[0]._pIspChDatas[uChnId]->_u64IspFrameCount & 15;
            if (u64NextPts == g_tIspFramePtsData[g_nIspFramePtsDataIndex].u64FramePts)
            {
                g_tIspFramePtsData[g_nIspFramePtsDataIndex].u32FenceID = u32Val;
            }
            else
            {
                stMSU32 = g_nIspFramePtsDataIndex + 1;
                g_tIspFramePtsData[g_nIspFramePtsDataIndex].u64FramePts = u64NextPts;
                if (stMSU32 > 15)
                {
                    stMSU32 = 0;
                }
                g_tIspFramePtsData[g_nIspFramePtsDataIndex].u32FenceID = u32Val;
                g_nIspFramePtsDataIndex = stMSU32;
            }
            CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
            return 0x01;
        }
        ISPMID_ERR("[%s] ISP device/chn ID(%d, %d) IspChData is NULL\n", __FUNCTION__, 0, uChnId);
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    }
    else
    {
        u32Val = IspLogGetEn();
        if ((u32Val & 2) == 0)
        {
            return 0;
        }
        CamOsPrintf("[%s] ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId, uChnId);
    }
    return 0;
}

MS_BOOL COMMON_ISP_PROC_CheckDmaAlignment(const MHalVpeIspExtDmaBufferConfig_t *pstExtDmaCfg, u8 strideCheckAligment, u32 codeLine)
{
    if ((pstExtDmaCfg->stCropInfo.bCropEn && (pstExtDmaCfg->stCropInfo.stCropWin.u16Width & 0x1)) || pstExtDmaCfg->u32Stride[0] % strideCheckAligment || pstExtDmaCfg->u32Stride[1] % strideCheckAligment)
    {
        ISPMID_ERR("[%s] %d, Pitch should be %d alignment. width = %d\n", __FUNCTION__, codeLine, strideCheckAligment, pstExtDmaCfg->stCropInfo.stCropWin.u16Width);
        return -1;
    }
    return 0;
}

MS_BOOL COMMON_ISP_PROC_FillOutDmaConfigByExtDma(u32 nIspDevId, u32 nIspCh, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg, CameraRawStoreCfg_t *ptCfg)
{
    MS_BOOL bVal;
    u32 u32Val;
    char *szFmt;
    MI_SYS_PixelFormat_e stSYSPixelFormate;
    CameraYuvOrder_e stCameraYuvOrdere;
    u32 u32Val2;
    MS_U32 stMSU32;
    CameraExtWdmaFmtDomainMode stCameraExtWdmaFmtDoma;
    CommonIspChData_t *pVal;
    MS_U32 stMSU322;
    MS_U32 stMSU323;

    if ((nIspDevId != 0) || (nIspCh > 0x1f))
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return 0xff;
        }
        szFmt = "[%s] ISP device/chn ID(%d, %d) Error!\n";
    next:
        CamOsPrintf(szFmt, __FUNCTION__, nIspDevId, nIspCh);
        return 0xff;
    }
    if (pstDmaCfg == (MHalVpeIspExtDmaBufferConfig_t *)0)
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return 0xff;
        }
        szFmt = "[%s] ISP device/chn ID(%d, %d) Dma buffer config is NULL!\n";
        nIspDevId = 0;
        goto next;
    }
    pVal = g_stCommonIspDev[0]._pIspChDatas[nIspCh];
    if (pVal == (CommonIspChData_t *)0)
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return 0xff;
        }
        szFmt = "[%s] ISP device/chn ID(%d, %d) Isp ChData is NULL!\n";
        nIspDevId = 0;
        goto next;
    }
    ptCfg->u16DmaEn = (u16)pstDmaCfg->bDmaPortEn;
    bVal = COMMON_ISP_IsRotMode((pVal->_stIspRotCfgAttr).eRotType);
    stMSU323 = (pVal->_stIspCfgAttr).tCrop.h;
    stMSU322 = (pVal->_stIspCfgAttr).tCrop.w;
    stMSU32 = stMSU322;
    if (bVal == 0)
    {
        stMSU32 = stMSU323;
        stMSU323 = stMSU322;
    }
    if ((pstDmaCfg->stCropInfo).bCropEn == 0)
    {
        ptCfg->nWidth = stMSU323;
        ptCfg->nHeight = stMSU32;
    }
    else
    {
        if (((stMSU323 < (u32)(pstDmaCfg->stCropInfo).stCropWin.u16X +
                             (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Width) ||
             (stMSU32 < (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Y +
                            (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Height)) &&
            (u32Val = IspLogGetEn(), u32Val & 2))
        {
            CamOsPrintf("[%s] DMA420 crop size is larger than ISP out max W/H(%d, %d), Crop: (%d, %d, %d, %d)\n", __FUNCTION__, stMSU323, stMSU32,
                        (u32)(pstDmaCfg->stCropInfo).stCropWin.u16X,
                        (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Y,
                        (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Width,
                        (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Height);
        }
        ptCfg->nWidth = (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Width;
        ptCfg->nHeight = (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Height;
    }
    stSYSPixelFormate = pstDmaCfg->enFormat;
    if (E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR < stSYSPixelFormate)
    {
        if (stSYSPixelFormate != E_MI_SYS_PIXEL_FRAME_GRAY8)
            goto next3;
        if ((((pstDmaCfg->stCropInfo).bCropEn != 0) &&
             ((u32)(pstDmaCfg->stCropInfo).stCropWin.u16Width & 1)) ||
            ((ptCfg->nWidth & 1 ||
              (((pstDmaCfg->u32Stride[0] & 15) != 0 || ((pstDmaCfg->u32Stride[1] & 15) != 0))))))
        {
            u32Val = IspLogGetEn();
            if ((u32Val & 2) != 0)
            {
                CamOsPrintf("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV422 SP format. width = %d\n", __FUNCTION__, 0x796,
                            (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Width);
                return 0;
            }
            return 0;
        }
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_GRAY8;
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_GRAY_8;
        goto next6;
    }
    switch (stSYSPixelFormate)
    {
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg, '\b', 0x71d);
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_YUYV;
        stSYSPixelFormate = pstDmaCfg->enFormat;
        stCameraYuvOrdere = E_CAMERA_YUV422_YUYV;
        if (stSYSPixelFormate == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        {
        next2:
            ptCfg->eYuvOrder = stCameraYuvOrdere;
        }
        else
        {
            if (stSYSPixelFormate == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
            {
                stCameraYuvOrdere = E_CAMERA_YUV422_UYVY;
                goto next2;
            }
            if (stSYSPixelFormate == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
            {
                stCameraYuvOrdere = E_CAMERA_YUV422_YVYU;
                goto next2;
            }
            if (stSYSPixelFormate == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
            {
                stCameraYuvOrdere = E_CAMERA_YUV422_VYUY;
                goto next2;
            }
        }
        if ((pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT) &&
            (ptCfg->eYuvOrder != E_CAMERA_YUV422_YUYV))
        {
            return 0xff;
        }
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_YUV422_PACK;
        break;
    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_ARGB8888;
        if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            return 0xff;
        }
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_ARGB8888_PACK;
        break;
    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_ARGB8888;
        if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            return 0xff;
        }
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_ABGR8888_PACK;
        break;
    case E_MI_SYS_PIXEL_FRAME_BGRA8888:
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_ARGB8888;
        if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            return 0xff;
        }
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_BGRA8888_PACK;
        break;
    default:
    next3:
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return 0xff;
        }
        CamOsPrintf("[%s] Un-supported output format, fmt = %d\n", __FUNCTION__, pstDmaCfg->enFormat);
        return 0xff;
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg, 0x10, 0x76d);
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_YUYV;
        ptCfg->eYuvOrder = E_CAMERA_YUV422_YUYV;
        if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            return 0xff;
        }
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_YUV422_SEMI_PLANNER;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg, 0x10, 0x758);
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_NV12;
        if (pstDmaCfg->enFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            stCameraYuvOrdere = E_CAMERA_YUV422_YUYV;
        next4:
            ptCfg->eYuvOrder = stCameraYuvOrdere;
        }
        else if (pstDmaCfg->enFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
        {
            stCameraYuvOrdere = E_CAMERA_YUV422_YVYU;
            goto next4;
        }
        if ((pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT) &&
            (ptCfg->eYuvOrder != E_CAMERA_YUV422_YUYV))
        {
            return 0xff;
        }
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg, 0x10, 0x73c);
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_YUYV;
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_YUV_422_PLANNER;
        goto next5;
    case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
        COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg, 0x10, 0x74a);
        stCameraExtWdmaFmtDoma = E_CAMERA_DOMAIN_YUV_420_PLANNER;
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_YUYV;
    next5:
        ptCfg->eExtWdmaFmtDomainMode = stCameraExtWdmaFmtDoma;
        ptCfg->eYuvOrder = E_CAMERA_YUV422_YUYV;
        if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            return 0xff;
        }
        goto next7;
    }
next6:
    ptCfg->eExtWdmaFmtDomainMode = stCameraExtWdmaFmtDoma;
next7:
    u32Val2 = *(u32 *)((int)pstDmaCfg->u64PhyAddr + 4);
    *(int *)ptCfg->nPhysAddr = (int)pstDmaCfg->u64PhyAddr[0];
    *(u32 *)((int)ptCfg->nPhysAddr + 4) = u32Val2;
    u32Val2 = *(u32 *)((int)pstDmaCfg->u64PhyAddr + 12);
    *(int *)(ptCfg->nPhysAddr + 1) = (int)pstDmaCfg->u64PhyAddr[1];
    *(u32 *)((int)ptCfg->nPhysAddr + 12) = u32Val2;
    u32Val2 = *(u32 *)((int)pstDmaCfg->u64PhyAddr + 0x14);
    *(int *)(ptCfg->nPhysAddr + 2) = (int)pstDmaCfg->u64PhyAddr[2];
    *(u32 *)((int)ptCfg->nPhysAddr + 0x14) = u32Val2;
    ptCfg->nPitch[0] = pstDmaCfg->u32Stride[0];
    ptCfg->nPitch[1] = pstDmaCfg->u32Stride[1];
    stMSU32 = pstDmaCfg->u32Stride[2];
    ptCfg->nIsRawStoreAutoMode = 0;
    ptCfg->nIsRawStoreRingMode = 0;
    ptCfg->nPitch[2] = stMSU32;
    ptCfg->u16CropEn = (u16)(pstDmaCfg->stCropInfo).bCropEn;
    (ptCfg->tExtWdmaCrop).x = (u32)(pstDmaCfg->stCropInfo).stCropWin.u16X;
    (ptCfg->tExtWdmaCrop).y = (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Y;
    (ptCfg->tExtWdmaCrop).width = (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Width;
    (ptCfg->tExtWdmaCrop).height = (u32)(pstDmaCfg->stCropInfo).stCropWin.u16Height;
    ptCfg->eCompressMode = pstDmaCfg->eCompressMode;
    ptCfg->eCrcMode = pstDmaCfg->eCrcMode;
    ptCfg->u32FrameIdx = pstDmaCfg->u32FrameIdx;
    ptCfg->eWdmaType = pstDmaCfg->eWdmaType;
    return 0;
}

MS_BOOL COMMON_ISP_PROC_ProcessWaitDone(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const CommonIspProcWaitDoneInfo_t *pstEventInfo, MS_BOOL bEnMaskInput)
{
    CommonIspChData_t *pIspChData;
    HAL_ISP_HANDLE hHal;
    MS_BOOL bRet = 0;

    if (pstCmdQInfo == NULL || pstEventInfo == NULL)
    {
        ISPMID_ERR("%s, Cmdq=0x%x, Info=0x%x!\n", __FUNCTION__, pstCmdQInfo, pstEventInfo);
        return 0;
    }
    if (uDevId != 0 || uChnId >= 32)
    {
        ISPMID_ERR("%s, ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId, uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    if (COMMON_ISP_GetDrvHnd(0) == NULL || g_stCommonIspDev[0]._pIspChDatas[uChnId] == NULL)
    {
        ISPMID_ERR("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", __FUNCTION__, 0, uChnId);
    }
    else
    {
        pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId];
        COMMON_ISP_CmdqPreSwitchMode(0, pstCmdQInfo, E_ISP_CMDQ_IF_CB_CMDQ);
        if (bEnMaskInput)
        {
            COMMON_ISP_MaskIspInput(0, pIspChData, 0, 0, 1);
        }
        if (COMMON_ISP_IsRealtimeMode(g_stCommonIspDev[0]._pIspChDatas[uChnId]->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID) == 1)
        {
            if (pstEventInfo->eWaitNode & E_COMMON_ISP_EVENT_NODE_IR)
            {
                COMMON_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_IDLE, 0, 1);
            }
            if (pstEventInfo->eWaitNode & E_COMMON_ISP_EVENT_NODE_ISPOUT)
            {
                COMMON_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_IDLE0, 1, 1);
                COMMON_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_DMA420_DONE, 0, 1);
                DRV_ISP_DMA_ExtWdmaActDisable(g_stDrvIspHnd, ISP_WDMA_ISP_OUT, 0);
                DRV_ISP_ModuleDown(g_stDrvIspHnd, E_ISP_MODULE_DMA420, NULL);
            }
            if (pstEventInfo->eWaitNode == E_COMMON_ISP_EVENT_NODE_NONE)
            {
                COMMON_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_IDLE0, 1, 1);
            }
        }
        else
        {
            COMMON_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_RDMA0_DONE, 0, 0);
            COMMON_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_IDLE, 0, 0);
            hHal = g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd;
            HalIspSetDebugFenceID(hHal, 1, HalIspGetDebugFenceID(hHal, 0));
            DRV_ISP_DMA_ExtWdmaActDisable(g_stDrvIspHnd, ISP_WDMA_ISP_OUT, 0);
        }
        bRet = 1;
        if (bEnMaskInput)
        {
            COMMON_ISP_MaskIspInput(0, pIspChData, 0, 1, 1);
        }
    }
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return bRet;
}
