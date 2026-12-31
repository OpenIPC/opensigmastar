#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../common_isp_datatype.h"
#include "../libcamera_io.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "isp/mhal_vpe_isp.h"
#include "isp/mi_isp_internal.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../iford/hal_mload.h"
#include "../drv_mload.h"
#include "../iford/hal_isp_af.h"
#include "../drv_ms_isp_general.h"
#include "../drv_ms_rwcfg.h"
#include "../iford/iford_reg_isp0.h"
#include "../iford/iford_reg_isp1.h"
#include "../iford/iford_reg_isp2.h"
#include "../iford/iford_reg_isp_af1.h"
#include "../iford/iford_reg_isp_af.h"
#include "../iford/iford_reg_isp_alsc.h"
#include "../iford/iford_reg_isp_ci.h"
#include "../iford/iford_reg_isp_ct_spk.h"
#include "../iford/iford_reg_isp_decomp.h"
#include "../iford/iford_reg_isp_dnr00.h"
#include "../iford/iford_reg_isp_dnr01.h"
#include "../iford/iford_reg_isp_dnr02.h"
#include "../iford/iford_reg_isp_dnr03.h"
#include "../iford/iford_reg_isp_dnr04.h"
#include "../iford/iford_reg_isp_dnr05.h"
#include "../iford/iford_reg_isp_dnr06.h"
#include "../iford/iford_reg_isp_dnr07.h"
#include "../iford/iford_reg_isp_dobc.h"
#include "../iford/iford_reg_isp_dpc.h"
#include "../iford/iford_reg_isp_ee.h"
#include "../iford/iford_reg_isp_fbcd.h"
#include "../iford/iford_reg_isp_gain1.h"
#include "../iford/iford_reg_isp_hdr1.h"
#include "../iford/iford_reg_isp_hdr.h"
#include "../iford/iford_reg_isp_tnr.h"
#include "../iford/iford_reg_isp_log.h"
#include "../iford/iford_reg_isp_lsc.h"
#include "../iford/iford_reg_isp_mlnr0.h"
#include "../iford/iford_reg_isp_mlnr1.h"
#include "../iford/iford_reg_isp_mload.h"
#include "../iford/iford_reg_isp_patgen.h"
#include "../iford/iford_reg_isp_pxl0.h"
#include "../iford/iford_reg_isp_pxl1.h"
#include "../iford/iford_reg_isp_rgbir.h"
#include "../iford/iford_reg_isp_rot.h"
#include "../iford/iford_reg_isp_shp0.h"
#include "../iford/iford_reg_isp_sta.h"
#include "../iford/iford_reg_isp_tnr_log.h"
#include "../iford/iford_reg_isp_wdr0.h"
#include "../iford/iford_reg_isp_wdr1.h"
#include "../iford/iford_reg_isp_wdr2.h"
#include "../iford/iford_reg_isp_wdr3.h"
#include "../iford/iford_reg_isp_wdr4.h"
#include "../iford/iford_reg_isp_wdr5.h"
#include "../iford/iford_reg_isp_wdr6.h"
#include "../iford/iford_reg_isp_xnr.h"
#include "../iford/iford_reg_isp_xvr2.h"
#include "../iford/iford_reg_isp_xvr.h"
#include "../iford/iford_reg_isp_yee0.h"
#include "../iford/iford_reg_isp_yee10.h"
#include "../iford/iford_reg_isp_yee11.h"
#include "../iford/iford_reg_isp_yee12.h"
#include "../iford/iford_reg_isp_yee1.h"
#include "../iford/iford_reg_isp_yee2.h"
#include "../iford/iford_reg_isp_yuv0.h"
#include "../iford/hal_isp.h"
#include "../iford/hal_isp_shadow.h"
#include "../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../libcamera_iq_struct.h"
#include "../iford/iq_apiset.h"
#include "../isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../../../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../../../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../../../sensor/hal/chip/iford/inc/hal_sensor_if.h"
#include "../../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "sensor/mi_sensor_internal.h"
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
#include "vif/mi_vif_internal.h"
#include "../libcamera_private.h"
#include "../iford/hal_interrupt_handler.h"
#include "../../mi_isp_impl_datatype.h"
#include "../common_isp.h"
#include "../../cus3a/isp_cus3a_if.h"
#include "../drv_isp_work_pool.h"
#include "../mdrv_mload.h"
#include "../isp_cus3a_sync.h"
extern DrvIspHandle_t g_stDrvIspHnd[1];
int DRV_ISP_DMA_RawStorePipeTrigger(DRV_ISP_HANDLE handle, unsigned int nChannel);

typedef struct
{
    MS_U32 u32Shutter;
    MS_U32 u32SensorGain;
    MS_U32 u32ColorTmp;
} IspFrameMetaData_t;

typedef struct
{
    MS_U64 u64FramePts;
    MS_U32 u32FenceID;
} IspFramePtsData_t;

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
MS_BOOL MHalVpeIspPdafConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspPdafConfig_t *pPDAFCfg);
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

static char IspLastMetaData[768];

static char IspLastMetaDataCopy[768];

static char IspFWVer[128];

static char IspIQVer[128];

static int _fw_ver = -1;

static int _iq_ver = -1;

char *CameraIsp_GetInfoString(u32 framenum, u32 poc, u32 bitrate, u32 br1s, u32 ttff)
{
    int iVar1;
    char *pcVar2;

    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pcVar2 = NULL;
    if (ispinfo_output != 0)
    {
        if (ispinfo_output << 0x1f < 0)
        {
            CamOsSnprintf(IspLastMetaDataCopy,0x300,"%s,FN=%d,POC=%d,BR=%d(%d),TTFF=%d SAVE", IspLastMetaData,framenum,poc,bitrate,br1s,ttff / 1000);
        }
        else if (ispinfo_output << 0x1e < 0)
            CamOsStrncpy(IspLastMetaDataCopy, "OVMSALS=386594,IE=72,IG=16,FC=01700007001000100010001000100010048004800280028001e000ce6362514f423f3f00000000f0000000f000000c120000403f3f10100100801515000000000000000000000000000b00000090009000c000c000f000f0,FHS=0x403f,FSS=0,AH=0,A0=15625000,A1=840,A2=30,A3=16,A4=63,A5=120000,A6=400000,A7=-352063741,A8=64,A9=24,A10=15,A11=32,A12=-217843958,A13=-82903280,FNUM=0,RW=1920,RH=1072,ZX=0,ZY=0,ZW=2560,ZH=1440,OVMZ400OVME" ,4);
        pcVar2 = IspLastMetaDataCopy;
    }
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    if (ispinfo_output == 3)
    {
        iVar1 = CamOsStrlen(IspLastMetaDataCopy);
        CamOsPrintf("%d[%s]\n",iVar1,IspLastMetaDataCopy);
    }
    return pcVar2;
}

MS_S32 COMMON_ISP_PROC_FrameMetaDataGetInfo(u32 nIspDevId, u32 nIspCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo)
{
    u32 uVar1;
    int iVar2;
    IspFramePtsData_t *pIVar3;
    MS_U32 MVar4;
    MS_U32 MVar5;

    if (((nIspDevId == 0) && (nIspCh < 4)) && (ptFrameMetaInfo != NULL) )
    {
        pIVar3 = g_tIspFramePtsData;
        iVar2 = 0;
        do
        {
            if (*(int *)((int)&ptFrameMetaInfo->u64Pts + 4) == *(int *)((int)&pIVar3->u64FramePts + 4) && (int)ptFrameMetaInfo->u64Pts == (int)pIVar3->u64FramePts)
            {
                MVar4 = g_tIspFramePtsData[iVar2].u32FenceID;
                ptFrameMetaInfo->u32Shutter = g_tIspFrameMetaDataPool[MVar4].u32Shutter;
                MVar5 = g_tIspFrameMetaDataPool[MVar4].u32ColorTmp;
                ptFrameMetaInfo->u32SensorGain = g_tIspFrameMetaDataPool[MVar4].u32SensorGain;
                ptFrameMetaInfo->u32ColorTmp = MVar5;
                return 0;
            }
            iVar2 = iVar2 + 1;
            pIVar3 = pIVar3 + 1;
        } while (iVar2 != 0x10);
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, ch:%u data:NULL\n","COMMON_ISP_PROC_FrameMetaDataGetInfo",nIspCh);
    }
    return -1;
}

void COMMON_ISP_PROC_Cus3aTriggerFrameEvent(CommonIspChData_t *pIspChData, u32 u3aMask)
{
    MS_BOOL MVar1;
    IspMidSysInfo_t *pIVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u8 bVar6;
    u32 uVar7;
    u32 uVar8;
    int iVar9;
    u8 bVar10;
    CommonIspChData_t **ppCVar11;
    MI_BOOL bVar12;

    if (((((pIspChData->_uIspCtrlFlag & 0x70) == 0) || (uVar3 = pIspChData->_uIspCus3aFlag, (uVar3 & 0x70) == 0)) || (-1 < (int)(uVar3 << 0x17))) || (pIspChData->_bIspInject3aProc != 0))
        return;
    MVar1 = COMMON_ISP_IsSync3aMode(pIspChData->eSync3aGroupId);
    if (MVar1 == 0)
    {
        uVar5 = pIspChData->_uIspDevId;
        uVar7 = pIspChData->_uIspChnId;
    }
    else
    {
        pIVar2 = (IspMidSysInfo_t *)(pIspChData->eSync3aType << 0x1f);
        bVar12 = -1 < (int)pIVar2;
        if (bVar12)
        {
            pIVar2 = &g_stCommonIspSysInfo;
            uVar3 = 0x654;
        }
        uVar4 = (pIspChData->eSync3aGroupId - E_CAMERA_GROUP_ID0) & 0xff;
        if (bVar12)
        {
            uVar8 = 2;
            bVar10 = *(u8 *)((int)(pIVar2->tSync3aInto[0].bStatsBufReady + -1) + 3 + uVar3 * uVar4);
        }
        else
        {
            bVar10 = 1;
            uVar8 = 3;
        }
        if (-1 < (int)(pIspChData->eSync3aType << 0x1e))
        {
            uVar8 = uVar8 & 0xfffffffd;
            bVar10 = g_stCommonIspSysInfo.tSync3aInto[uVar4].u8SyncNum;
        }
        uVar7 = 0xffffffff;
        iVar9 = -1;
        uVar5 = 3;
        bVar6 = 0;
        ppCVar11 = g_stCommonIspDev[0]._pIspChDatas + 3;
        do
        {
            MVar1 = COMMON_ISP_IsSameSync3aGroup(pIspChData->eSync3aGroupId,*ppCVar11);
            if (MVar1 != 0)
            {
                bVar6 = bVar6 + 1;
                if (bVar6 < bVar10)
                    LIBCAMERA_POLL_IspmidConfigFrameEvent(0,uVar5,uVar8);
                iVar9 = 0;
                uVar7 = uVar5;
            }
            bVar12 = uVar5 != 0;
            uVar5 = uVar5 - 1;
            ppCVar11 = ppCVar11 + -1;
        } while (bVar12);
        if (iVar9 != 0)
            return;
        if (uVar7 == 0xffffffff)
            return;
        u3aMask = 0;
        uVar5 = 0;
    }
    LIBCAMERA_POLL_IspmidFrameEvent(uVar5,uVar7,u3aMask);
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
    MS_BOOL MVar1;
    DRV_ISP_HANDLE pvVar2;
    HAL_ISP_HANDLE pvVar3;
    u16 *pSrcNE;
    IQNoiseEst_t *pdnr_iq_noise_est;

    pvVar2 = (DRV_ISP_HANDLE)COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if ((pvVar2 != (DRV_ISP_HANDLE)0x0) && (pvVar3 = (HAL_ISP_HANDLE)COMMON_ISP_GetHalHnd(pIspChData->_uIspDevId), pvVar3 != (HAL_ISP_HANDLE)0x0))
    {
        HalIspHdrReadDynamicAlignEst(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,0, pIspChData->stIspIqHdr.nalignGain);
        pdnr_iq_noise_est = &pIspChData->IqNE0;
        if (((int)(pIspChData->_uIspCtrlFlag << 0x1f) < 0) && (((int)(pIspChData->_uIspCus3aFlag << 0x17) < 0 && (pSrcNE = pIspChData->_pstIspAllStatsRefBuf.pNE, pSrcNE != NULL))))
            HalIspDnrReadIqNoiseEst(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,0,(u16 *)pdnr_iq_noise_est,pSrcNE) ;
        HalIspDnrReadIqNoiseEst(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,0,(u16 *)pdnr_iq_noise_est, (u16 *)pdnr_iq_noise_est);
        MVar1 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
        if (MVar1 == 0)
        {
            COMMON_ISP_ProcFrameIQ(pIspChData,E_ISP_STATE_SET_AWB);
            return;
        }
    }
}

void COMMON_ISP_PROC_FrameDoneProc(void *pData, void *pParam)
{
    MS_BOOL MVar1;
    DRV_ISP_HANDLE pvVar2;
    HAL_ISP_HANDLE pvVar3;
    MS_U32 MVar4;
    BufHandle hBuf;
    void *pvVar5;
    u32 uVar6;
    CommonIspChData_t *pCVar7;

    if (pData == NULL)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        pvVar2 = COMMON_ISP_GetDrvHnd(0);
        if (((((pvVar2 != (DRV_ISP_HANDLE)0x0) && (pvVar3 = COMMON_ISP_GetHalHnd(0), pvVar3 != (HAL_ISP_HANDLE)0x0)) && (g_stCommonIspDev[0]._uIspCurSerialCh < 4)) && ((pCVar7 = g_stCommonIspDev[0]._pIspChDatas[g_stCommonIspDev[0]._uIspCurSerialCh], pCVar7 != NULL && (pCVar7->_bIspChnEn != 0)))) && ((MVar1 = COMMON_ISP_IsFrameMode(pCVar7->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID), MVar1 == 0 && (-1 < (int)(g_nIspDbgSkipFuncFlag << 0x1e)))))
        {
            pCVar7 = COMMON_ISP_GetProcChData(pCVar7,(u8)((g_nIspDbgSkipFuncFlag << 0x1e) >> 0x1f));
            MVar1 = COMMON_ISP_IsRealtimeMode(pCVar7->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if ((MVar1 != 0) && (MVar4 = COMMON_ISP_ChnOpenedNum(pCVar7->_uIspDevId), 1 < MVar4))
            {
                hBuf = pCVar7->hIspStatsBufWorkingHnd;
                pCVar7->hIspStatsBufFinishedHnd = hBuf;
                if (hBuf != (BufHandle)0x0)
                {
                    uVar6 = pCVar7->_uIspDevId;
                    pvVar5 = BufGetVirtAddr(hBuf);
                    DRV_ISP_AssignAllStatsRefBuf(g_stDrvIspHnd + uVar6,pvVar5,&pCVar7->_pstIspAllStatsRefBuf);
                }
            }
            if (((pCVar7->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE) && (MVar1 = COMMON_ISP_IsRealtimeMode(pCVar7->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID), MVar1 != 0)) && (pCVar7->hIspStatsBufFinishedHnd != (BufHandle)0x0))
            {
                uVar6 = pCVar7->_uIspDevId;
                pvVar5 = BufGetVirtAddr(pCVar7->hIspStatsBufFinishedHnd);
                DRV_ISP_AssignAllStatsRefBuf(g_stDrvIspHnd + uVar6,pvVar5,&pCVar7->_pstIspAllStatsRefBuf);
            }
            MVar1 = HalIspIsRotEngineType(pCVar7->_eIspRotationType);
            if ((MVar1 == 0) || (((MVar1 = HalIspIsRotEngineType(pCVar7->_eIspRotationType), MVar1 == 1 && (MVar1 = HalIspIsModuleAfterRot(E_ISP_MODULE_STATS), MVar1 != 0)) && (*(int *)((int)&pCVar7->_u64IspFrameCount + 4) != 0 || 2 < (u32)pCVar7->_u64IspFrameCount ))))
                pCVar7->_uIspCus3aFlag = pCVar7->_uIspCus3aFlag | 0x100;
            COMMON_ISP_PROC_FrameDoneIQ(pCVar7);
            if ((pCVar7->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE) && (MVar1 = COMMON_ISP_IsRealtimeMode(pCVar7->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID), MVar1 != 0))
                COMMON_ISP_PROC_Cus3aTriggerFrameEvent(pCVar7,0);
        }
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        return;
    }
}

void COMMON_ISP_PROC_FrameStartProc(void *pData, void *pParam)
{
    static MS_U16 uJumpCounter;
    u64 uVar1;
    MI_BOOL (*p_Var2)(MI_U32,  MI_VIF_INTL_MetaData_t *);
    MS_BOOL MVar3;
    MI_BOOL MVar4;
    u16 uVar5;
    DRV_ISP_HANDLE pvVar6;
    u32 uVar7;
    HAL_ISP_HANDLE pvVar8;
    MS_U32 MVar9;
    u32 uVar10;
    CommonIspChData_t *pIspChData;
    u16 id;
    int iVar11;
    CommonIspChData_t *pIspChData_00;
    MI_VIF_INTL_MetaData_t vifMetaData;

    memset(&vifMetaData,0,0x10);
    if (pData == NULL)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        pvVar6 = COMMON_ISP_GetDrvHnd(0);
        if ((((pvVar6 == (DRV_ISP_HANDLE)0x0) || (pvVar8 = COMMON_ISP_GetHalHnd(0), pvVar8 == (HAL_ISP_HANDLE)0x0)) || (3 < g_stCommonIspDev[0]._uIspCurSerialCh)) || (pIspChData_00 = g_stCommonIspDev[0]._pIspChDatas[g_stCommonIspDev[0]._uIspCurSerialCh], pIspChData_00 == NULL))
        {
            uVar7 = IspLogGetEn();
            if ((int)(uVar7 << 0x1f) < 0)
                CamOsPrintf("[%s] DrvHnd=0x%x, HalHnd=0x%x, Chn=%d, pIspChData=0x%x\n", "COMMON_ISP_PROC_FrameStartProc",(u32)g_stDrvIspHnd,(u32)g_stDrvIspHnd[0].hHalIspHnd, g_stCommonIspDev[0]._uIspCurSerialCh, (u32)g_stCommonIspDev[0]._pIspChDatas[g_stCommonIspDev[0]._uIspCurSerialCh]);
        }
        else if ((pIspChData_00->_bIspChnEn != 0) && (MVar3 = COMMON_ISP_IsFrameMode (pIspChData_00->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID), p_Var2 = g_mi_vif_internal_apis.mi_vif_GetUserSensorShutterGain, MVar3 == 0))
        {
            MVar9 = COMMON_ISP_GetVifChBySensorId(pIspChData_00->_uIspSensorBindId);
            MVar4 = (*p_Var2)(MVar9,&vifMetaData);
            if (MVar4 == 1)
            {
                pIspChData_00->tAe.tAeOutput.Shutter = vifMetaData.u32SnrShutter;
                pIspChData_00->tAe.tAeOutput.SensorGain = vifMetaData.u32SnrGain;
                COMMON_ISP_PROC_Cus3aResumeEvent(pIspChData_00);
                uVar7 = IspLogGetEn();
                if ((int)(uVar7 << 0x1c) < 0)
                    CamOsPrintf("\0014%s, set shut and gain from vif,us:%d,gain:%d\n", "COMMON_ISP_PROC_FrameStartProc",vifMetaData.u32SnrShutter, vifMetaData.u32SnrGain);
            }
            if (g_stCommonIspDev[0].bIspSuspendStatus == 0)
            {
                uVar7 = g_nIspDbgSkipFuncFlag & 3;
                if (-1 < (int)(g_nIspDbgSkipFuncFlag << 0x1e))
                {
                    uVar1 = pIspChData_00->_u64IspFrameCount;
                    id = (u16)((g_nIspDbgSkipFuncFlag << 0x1e) >> 0x1f);
                    uVar5 = HalIspGetDebugFenceID(g_stDrvIspHnd[pIspChData_00->_uIspDevId].hHalIspHnd,id);
                    if (uVar5 < (u16)uVar1)
                    {
                        uJumpCounter = uJumpCounter + 1;
                        if ((0x1e < uJumpCounter) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
                        {
                            uVar1 = pIspChData_00->_u64IspFrameCount;
                            uVar5 = HalIspGetDebugFenceID(g_stDrvIspHnd[pIspChData_00->_uIspDevId].hHalIspHnd,id);
                            CamOsPrintf("[%s] Jump(%d %d) JumpCounter:%d\n","COMMON_ISP_PROC_FrameStartProc", (int)uVar1,(u32)uVar5,(u32)uJumpCounter) ;
                        }
                    }
                    else
                    {
                        uJumpCounter = id;
                        uVar10 = DRV_ISP_GetIspInputMask(g_stDrvIspHnd + pIspChData_00->_uIspDevId,uVar7 >> 1);
                        if (uVar10 == 0)
                        {
                            pIspChData = COMMON_ISP_GetProcChData(pIspChData_00,1);
                            g_stCommonIspDev[0]._uIspCurSerialCh = pIspChData->_uIspChnId;
                            uVar7 = (u32)pIspChData->_u64IspFrameCount;
                            iVar11 = *(int *)((int)&pIspChData->_u64IspFrameCount + 4);
                            *(u32 *)&pIspChData->_u64IspFrameCount = uVar7 + 1;
                            *(u32 *)((int)&pIspChData->_u64IspFrameCount + 4) = iVar11 + (u32)(0xfffffffe < uVar7);
                            MVar3 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                            COMMON_ISP_AeAwbIntsIssueWorkaround(pIspChData,MVar3);
                            COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, g_stCommonIspDev[pIspChData->_uIspDevId]._pstIspLocalCmdqHnd, E_ISP_CMDQ_IF_CB_CMDQ);
                            COMMON_ISP_CmdqAddWaitEvent(pIspChData->_uIspDevId,E_ISP_CMDQ_IRQ_IDLE,1,1);
                            COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, g_stCommonIspDev[pIspChData->_uIspDevId]._pstIspLocalCmdqHnd, E_ISP_CMDQ_IF_CB_BUF);
                            COMMON_ISP_FullConfig(pIspChData,E_ISP_STATE_RUNTIME);
                            COMMON_ISP_CmdqBuffKick(pIspChData->_uIspDevId);
                            if (pIspChData_00->eAeOpMode == AE_OP_MODE_NORMAL)
                                COMMON_ISP_PROC_Cus3aTriggerFrameEvent(pIspChData_00,0);
                        }
                    }
                }
            }
            else
            {
                uVar7 = IspLogGetEn();
                if ((int)(uVar7 << 0x1f) < 0)
                    CamOsPrintf("%s Update\n","COMMON_ISP_PROC_FrameStartProc");
                COMMON_ISP_3dnrUpdate(pIspChData_00);
            }
        }
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    }
}

int CameraIspContextSwitchSTA(MS_U32 uDevId, u32 uChnId, const MS_U32 *pphyMetaDataAddr, const MS_U32 *ptu32MetaDataSize)
{
    return 0;
}

MS_BOOL COMMON_ISP_PROC_ContextSwitch(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    u16 uVar1;
    s32 (*p_Var2)(void *, u32);
    MS_BOOL MVar3;
    u32 uVar4;
    DRV_ISP_HANDLE pvVar5;
    void *pvVar6;
    u32 uVar7;
    int iVar8;
    u32 u32Idx;
    CommonIspChData_t *pIspChData;
    CommonIspProcFrameInfo_t tProcFrameInfo;

    if (pstCmdQInfo == NULL)
    {
        uVar4 = IspLogGetEn();
        if ((int)(uVar4 << 0x1e) < 0)
            CamOsPrintf("%s, Cmdq is NULL!\n","COMMON_ISP_PROC_ContextSwitch");
        return 0;
    }
    if ((uDevId != 0) || (3 < uChnId))
    {
        uVar4 = IspLogGetEn();
        if (-1 < (int)(uVar4 << 0x1e))
            return 0;
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_PROC_ContextSwitch",uDevId, uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pvVar5 = COMMON_ISP_GetDrvHnd(0);
    if ((pvVar5 == (DRV_ISP_HANDLE)0x0) || (pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId], pIspChData == NULL) )
    {
        uVar4 = IspLogGetEn();
        if ((int)(uVar4 << 0x1e) < 0)
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", "COMMON_ISP_PROC_ContextSwitch",0,uChnId);
    }
    else
    {
        if (((pIspChData->_uIspDevId == 0) && (pIspChData->_uIspChnId == uChnId)) && (pIspChData->_bIspChnEn != 0))
        {
            MVar3 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (MVar3 == 0)
            {
                if (pIspChData->_bIspInject3aProc == 0)
                {
                    uVar4 = (u32)pIspChData->_u64IspFrameCount;
                    iVar8 = *(int *)((int)&pIspChData->_u64IspFrameCount + 4);
                    *(u32 *)&pIspChData->_u64IspFrameCount = uVar4 + 1;
                    *(u32 *)((int)&pIspChData->_u64IspFrameCount + 4) = iVar8 + (u32)(0xfffffffe < uVar4);
                }
                uVar1 = *(u16 *)((int)&pstProcessCfg->stVidInfo.u64MetaInfo + 4);
                *(int *)&pIspChData->_u64IspMetaInfo = (int)pstProcessCfg->stVidInfo.u64MetaInfo;
                *(u32 *)((int)&pIspChData->_u64IspMetaInfo + 4) = (u32)uVar1;
                CamOsMemset(&tProcFrameInfo,0,0x60);
                tProcFrameInfo.uProcFrmChn = pIspChData->_uIspChnId;
                tProcFrameInfo.uProcFrmFrameId = pIspChData->_u64IspFrameCount;
                tProcFrameInfo.uProcMetaInfo = pIspChData->_u64IspMetaInfo;
                tProcFrameInfo.nProcFrmMloadBufId = -1;
                tProcFrameInfo.bUpdateCusIQ = (u8)pstProcessCfg->stVidInfo.u16CustomFlag & 3;
                if (((pIspChData->_uIspCtrlFlag & 0xc) != 0) && (pIspChData->IqNE0.dummy2 != 0xdb))
                {
                    tProcFrameInfo.nProcFrmMloadBufId = IspMLoadNextFrame(pIspChData->_hIspMloadHnd);
                    if ((tProcFrameInfo.nProcFrmMloadBufId < 0) && (uVar4 = IspLogGetEn(), (int)(uVar4 << 0x1e) < 0))
                        CamOsPrintf("%s, ISP device/chn ID(%d, %d) mload out of memory\n", "COMMON_ISP_PROC_ContextSwitch",pIspChData->_uIspDevId, pIspChData->_uIspChnId);
                    pIspChData->nIspMloadFireResult = -1;
                }
                MVar3 = COMMON_ISP_IsSync3aMode(pIspChData->eSync3aGroupId);
                if (MVar3 != 0)
                {
                    u32Idx = pIspChData->_u64IspFrameCount % 3;
                    tProcFrameInfo.hWdr0Buf = pIspChData->hWdrBufHndOutput[u32Idx];
                    tProcFrameInfo.hWdr1Buf = pIspChData->hWdrSmaBufHndOutput[u32Idx];
                    pvVar6 = BufGetVirtAddr(tProcFrameInfo.hWdr0Buf);
                    p_Var2 = g_stCommonIspDev[0]._stIspMemAlloc.flush_cache;
                    if (pvVar6 != NULL)
                    {
                        pvVar6 = BufGetVirtAddr(tProcFrameInfo.hWdr0Buf);
                        uVar7 = DRV_ISP_WdrGetBigBufSize();
                        (*p_Var2)(pvVar6,uVar7);
                    }
                    pvVar6 = BufGetVirtAddr(tProcFrameInfo.hWdr1Buf);
                    p_Var2 = g_stCommonIspDev[0]._stIspMemAlloc.flush_cache;
                    if (pvVar6 != NULL)
                    {
                        pvVar6 = BufGetVirtAddr(tProcFrameInfo.hWdr1Buf);
                        uVar7 = DRV_ISP_WdrGetSmallBufSize();
                        (*p_Var2)(pvVar6,uVar7);
                    }
                }
                COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId,pstCmdQInfo,E_ISP_CMDQ_IF_CB_BUF);
                COMMON_ISP_FullConfig(pIspChData,E_ISP_STATE_RUNTIME);
                COMMON_ISP_CmdqBuffKick(pIspChData->_uIspDevId);
                tProcFrameInfo.eProcFrmHistoSrcSel = pIspChData->_eIspHistoSrcSel;
                tProcFrameInfo.eProcFrmAwbSrcSel = pIspChData->_eIspAwbSrcSel;
                if ((((pIspChData->_uIspCtrlFlag & 0xc) != 0) && (pIspChData->IqNE0.dummy2 != 0xdb)) && (pIspChData->nIspMloadFireResult == 0))
                {
                    COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId,pstCmdQInfo,E_ISP_CMDQ_IF_CB_CMDQ);
                    COMMON_ISP_CmdqAddWaitEvent(pIspChData->_uIspDevId,E_ISP_CMDQ_IRQ_MLOAD_DONE,0,0);
                }
                tProcFrameInfo.hProcFrmStatsBufWorkingHnd = pIspChData->hIspStatsBufWorkingHnd;
                DRV_ISP_GetAllStatsRefBufFromLayout(g_stDrvIspHnd + pIspChData->_uIspDevId,&tProcFrameInfo._pstProcFrmAllStatsRefBuf) ;
                iVar8 = IspFrameCtxtRingBufPush(g_stCommonIspDev[0].hProcFrameQueueHnd,&tProcFrameInfo);
                if (iVar8 < 0)
                {
                    uVar4 = IspLogGetEn();
                    if ((int)(uVar4 << 0x1e) < 0)
                    {
                        CamOsPrintf("%s, ISP device ID(%d) Push frame data fail.\n", "COMMON_ISP_PROC_ContextSwitch",pIspChData->_uIspDevId);
                        MVar3 = 0;
                        goto LAB_60038062;
                    }
                    goto LAB_60038060;
                }
            }
            MVar3 = 1;
            goto LAB_60038062;
        }
        uVar4 = IspLogGetEn();
        if ((int)(uVar4 << 0x1f) < 0)
            CamOsPrintf("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n","COMMON_ISP_PROC_ContextSwitch", pIspChData->_uIspDevId,0,pIspChData->_uIspChnId,uChnId, (u32)pIspChData->_bIspChnEn);
    }
LAB_60038060:
    MVar3 = 0;
LAB_60038062:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return MVar3;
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
        if ((u32Val < 3) && (stU32s[0] < 12))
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
    u32 uVar1;
    int iVar2;
    MS_BOOL MVar3;
    MHalVpeIspIrDmaBufferConfig_t *pstIrDmaCfg;
    MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg;
    CommonIspChData_t *pCVar4;
    CameraRawStoreNode_e eNode;
    CameraRawStoreCfg_t tRawStoreCfg;

    if (pstCmdQInfo == NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, Cmdq is NULL!\n","COMMON_ISP_PROC_ProcessOutDma");
        return 0;
    }
    if (pstProcessCfg == NULL)
        return 1;
    if ((uDevId != 0) || (3 < uChnId))
    {
        uVar1 = IspLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
            return 0;
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_PROC_ProcessOutDma",uDevId, uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pCVar4 = g_stCommonIspDev[0]._pIspChDatas[uChnId];
    if (pCVar4 == NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", "COMMON_ISP_PROC_ProcessOutDma",0,uChnId);
    }
    else if (((pCVar4->_uIspDevId == 0) && (pCVar4->_uIspChnId == uChnId)) && (pCVar4->_bIspChnEn != 0))
    {
        if (pstProcessCfg->stExtDmaCfg.bDmaPortEn == 1)
        {
            pstDmaCfg = (void *)&pstProcessCfg->stExtDmaCfg;
            if (pstDmaCfg != NULL)
            {
                eNode = eRawStoreNode_ISPOUT;
                pstIrDmaCfg = NULL;
            LAB_60038a88:
                CamOsMemset(&tRawStoreCfg,0,0x80);
                if (pstDmaCfg == NULL)
                {
                    if (pstIrDmaCfg == NULL)
                    {
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            CamOsPrintf("[%s] Fill out dma config error.\n","COMMON_ISP_PROC_ProcessOutDma");
                            MVar3 = 0;
                            goto LAB_60038a76;
                        }
                        goto LAB_60038a1a;
                    }
                    COMMON_ISP_PROC_FillOutDmaConfigByIrDma(pCVar4->_uIspDevId,pCVar4->_uIspChnId,pstIrDmaCfg,&tRawStoreCfg);
                }
                else
                    COMMON_ISP_PROC_FillOutDmaConfigByExtDma(pCVar4->_uIspDevId,pCVar4->_uIspChnId,pstDmaCfg,&tRawStoreCfg);
                COMMON_ISP_CmdqPreSwitchMode(pCVar4->_uIspDevId,pstCmdQInfo,E_ISP_CMDQ_IF_CB_CMDQ);
                DRV_ISP_PollCmdqIrq(g_stDrvIspHnd,0x10,1000000000);
                iVar2 = LIBCAMERA_CameraIspRawStore(pCVar4->_uIspDevId,pCVar4->_uIspChnId,eNode,&tRawStoreCfg);
                if (iVar2 != -1)
                    goto LAB_60038a74;
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                    CamOsPrintf("[%s] LIBCAMERA_CameraIspRawStore error.\n","COMMON_ISP_PROC_ProcessOutDma");
            }
        }
        else
        {
            if (pstProcessCfg->stIrDmaCfg.bDmaPortEn != 1)
            {
            LAB_60038a74:
                MVar3 = 1;
                goto LAB_60038a76;
            }
            pstIrDmaCfg = (void *)&pstProcessCfg->stIrDmaCfg;
            if (pstIrDmaCfg != NULL)
            {
                eNode = eRawStoreNode_RGBIR_IR_ONLY;
                pstDmaCfg = NULL;
                goto LAB_60038a88;
            }
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n","COMMON_ISP_PROC_ProcessOutDma", pCVar4->_uIspDevId,0,pCVar4->_uIspChnId,uChnId,(u32)pCVar4->_bIspChnEn);
    }
LAB_60038a1a:
    MVar3 = 0;
LAB_60038a76:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return MVar3;
}

int CameraSetHdrRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchCfg_t *ptRawFetchCfg, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    return 0;
}

MS_BOOL COMMON_ISP_PROC_ConfigAckTie1(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MS_U8 u8AckTieMask)
{
    u32 uVar1;
    DRV_ISP_HANDLE pvVar2;
    MS_BOOL MVar3;
    CommonIspChData_t *pCVar4;

    if ((uDevId != 0) || (3 < uChnId))
    {
        uVar1 = IspLogGetEn();
        if ((uVar1 & 2) == 0)
            return 0;
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_PROC_ConfigAckTie1",uDevId, uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pvVar2 = COMMON_ISP_GetDrvHnd(0);
    if (pvVar2 == (DRV_ISP_HANDLE)0x0)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) NULL handle!\n","COMMON_ISP_PROC_ConfigAckTie1",0, uChnId);
        MVar3 = 0xff;
    }
    else
    {
        pCVar4 = g_stCommonIspDev[0]._pIspChDatas[uChnId];
        if (pCVar4 == NULL)
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", "COMMON_ISP_PROC_ConfigAckTie1",0,uChnId);
                MVar3 = 0;
                goto LAB_60038f9e;
            }
        }
        else
        {
            if (((pCVar4->_uIspDevId == 0) && (pCVar4->_uIspChnId == uChnId)) && (pCVar4->_bIspChnEn != 0))
            {
                MVar3 = 1;
                pCVar4->_stIspCfgAttr.u8IspAckTie1Mask = u8AckTieMask;
                pCVar4->_bIsRunStateExecIspPipe = 1;
                goto LAB_60038f9e;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
                CamOsPrintf("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n","COMMON_ISP_PROC_ConfigAckTie1", pCVar4->_uIspDevId,0,pCVar4->_uIspChnId,uChnId,(u32)pCVar4->_bIspChnEn);
        }
        MVar3 = 0;
    }
LAB_60038f9e:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return MVar3;
}

MS_BOOL COMMON_ISP_PROC_ConfigDataGen(MS_U32 uDevId, MS_U32 uChnId, MS_BOOL bEnable)
{
    u32 uVar1;
    CameraPixelFmtDomain_e CVar2;
    MS_BOOL MVar3;
    CommonIspChData_t *pCVar4;

    if ((uDevId != 0) || (3 < uChnId))
    {
        uVar1 = IspLogGetEn();
        if ((uVar1 & 2) != 0)
        {
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_PROC_ConfigDataGen",uDevId, uChnId);
            return 0;
        }
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pCVar4 = g_stCommonIspDev[0]._pIspChDatas[uChnId];
    if (pCVar4 == NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", "COMMON_ISP_PROC_ConfigDataGen",0,uChnId);
            MVar3 = 0;
            goto LAB_6003905a;
        }
    }
    else
    {
        if (((pCVar4->_uIspDevId == 0) && (pCVar4->_uIspChnId == uChnId)) && (pCVar4->_bIspChnEn != 0))
        {
            pCVar4->tDataGen.bEnable = bEnable;
            pCVar4->tDataGen.u32Width = (u32)pCVar4->_stIspCfgAttr.u16InWidth;
            pCVar4->tDataGen.u32Height = (u32)pCVar4->_stIspCfgAttr.u16InHeight;
            CVar2 = pCVar4->_eIspOpenPixelFmtDomain;
            MVar3 = 1;
            pCVar4->tDataGen.bStatusChangeFlag = 1;
            pCVar4->tDataGen.eInputFmt = CVar2;
            goto LAB_6003905a;
        }
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n","COMMON_ISP_PROC_ConfigDataGen", pCVar4->_uIspDevId,0,pCVar4->_uIspChnId,uChnId,(u32)pCVar4->_bIspChnEn);
    }
    MVar3 = 0;
LAB_6003905a:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return MVar3;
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

    if ((uDevId == 0) && (uChnId < 4))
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

    if ((uDevId == 0) && (uChnId < 4))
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
    MS_BOOL MVar1;
    MS_U32 nVifCh;
    IspMidWorkResult_e IVar2;
    CommonIspChData_t *pCVar3;
    CommonIspChData_t **ppCVar4;
    u32 uVar6;
    u64 nFrameID;
    CommonIspChData_t **ppCVar5;
    CommonIspDev_t *ptCommonIspDev = pData;

    CamOsMutexLock(&ptCommonIspDev->stIspMutexLock);
    ppCVar4 = ptCommonIspDev->_pIspChDatas;
    while ( 1 )
    {
        ppCVar5 = ppCVar4 + 1;
        pCVar3 = *ppCVar4;
        if ((((pCVar3 != NULL) && (pCVar3->_bIspChnEn != 0)) && (MVar1 = COMMON_ISP_IsRealtimeMode(pCVar3->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID), MVar1 == 0)) && ((pCVar3 = *ppCVar4, pCVar3->_uIspSensorBindId == ((u32)pParam & 0xffff) && (pCVar3->_uIspWdmaBindId == (u32)pParam >> 0x10))))
            break;
        ppCVar4 = ppCVar5;
        if (ppCVar5 == (CommonIspChData_t **)ptCommonIspDev->_uIspCtrlFlags)
        {
        LAB_60037642:
            CamOsMutexUnlock(&ptCommonIspDev->stIspMutexLock);
            return;
        }
    }
    nVifCh = COMMON_ISP_GetVifChBySensorId((u32)pParam & 0xffff);
    if ((int)(pCVar3->_uIspCtrlFlag << 0x1b) < 0)
    {
        nFrameID = COMMON_ISP_GetSensorFrmCnt(pCVar3);
        pCVar3->_uIspCurSensorFID = nFrameID;
        while ((uVar6 = (u32)pCVar3->_uIspCurSensorFID, nFrameID != (((u64)(u32)(*(int *)((int)&pCVar3->_uIspCurSensorFID + 4) + (u32)(0xfffffffc < uVar6)) << 32) | (u32)(uVar6 + 3)) && (IVar2 = IspMidWorkExecute(&pCVar3->_stIspIqWQ,nFrameID,ISPMID_WORK_PARAM_TYPE_SENSOR,1,0 ), IVar2 != ISPMID_WORK_OK)))
            nFrameID = nFrameID + 1;
        COMMON_ISP_SetSensorAeNotify(nVifCh,pCVar3);
    }
    goto LAB_60037642;
}

MS_S32 COMMON_ISP_PROC_FrameMetaDataInfoSaveToPool(CommonIspChData_t *pIspChData)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    u64 uVar5;

    if (pIspChData != NULL)
    {
        uVar3 = (u32)(u8)pIspChData->tDbgInfo.nLastFrameIndex;
        uVar4 = (u16)pIspChData->_u64IspFrameCount & 0xf;
        uVar5 = (((u64)(u32)((int)(uVar3 + 3) % (int)(6)) << 32) | (u32)((int)(uVar3 + 3) / (int)(6)));
        iVar2 = (int)(uVar5 >> 0x20);
        uVar1 = ispinfo_output & 1;
        g_tIspFrameMetaDataPool[uVar4].u32Shutter = pIspChData->tDbgInfo.Shutter[iVar2];
        g_tIspFrameMetaDataPool[uVar4].u32SensorGain = pIspChData->tDbgInfo.SensorGain[iVar2];
        g_tIspFrameMetaDataPool[uVar4].u32ColorTmp = pIspChData->tDbgInfo.ColorTmp[uVar3];
        if (uVar1 == 0)
            return 0;
        if ((pIspChData != (CommonIspChData_t *)0xffffff68) && (pIspChData != (CommonIspChData_t *)0xfffffebc))
        {
            if (fw_ver != _fw_ver)
            {
                CamOsSprintf(IspFWVer,"%d.%d.%d.%d",(u32)fw_ver >> 0x18,(fw_ver & 0xffffffU) >> 0x10, (fw_ver & 0xffffU) >> 8,fw_ver & 0xff);
                _fw_ver = fw_ver;
            }
            if (iq_ver != _iq_ver)
            {
                CamOsSprintf(IspIQVer,"%d.%d.%d.%d",(u32)iq_ver >> 0x18,(iq_ver & 0xffffffU) >> 0x10, (iq_ver & 0xffffU) >> 8,iq_ver & 0xff);
                _iq_ver = iq_ver;
            }
            CamOsSnprintf(IspLastMetaData,0x300, "SAVS Ver:%s/%s,AG=%d,DG=%d,SH=%d,CUR=%d,AVG=%d,TAR=%d,CT=%d,R=%d,GR=%d,GB=%d,B=%d,AVGY=%d,LUMA=%d,HDR=%d,IRCUT=%d,IRLED=%d,ALS=%d" ,IspFWVer,IspIQVer,pIspChData->tAe.tAeOutput.SensorGain, pIspChData->tAe.tAeOutput.IspGain,pIspChData->tAe.tAeOutput.Shutter, pIspChData->tAe.tAeOutput.CurYx10,pIspChData->tAe.tAeOutput.AvgYx10, pIspChData->tAe.tAeOutput.SceneTargetx10, (u32)pIspChData->tAwb.tAwbOutput.nColorTmp, (u32)pIspChData->tAwb.tAwbOutput.tGain.nRgain, (u32)pIspChData->tAwb.tAwbOutput.tGain.nGrgain, (u32)pIspChData->tAwb.tAwbOutput.tGain.nGbgain, (u32)pIspChData->tAwb.tAwbOutput.tGain.nBgain,0,0,-1,ir_cut,ir_led,als_value) ;
            return 0;
        }
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1e) < 0)
        CamOsPrintf("%s, data:NULL\n","COMMON_ISP_PROC_FrameMetaDataInfoSaveToPool");
    return -1;
}

MS_BOOL COMMON_ISP_PROC_FrameMetaDataInfoSetNextPts(MS_U32 uDevId, MS_U32 uChnId, MI_U64 u64NextPts)
{
    u32 u32Val;
    u32 u32Val2;
    MS_U32 stMSU32;

    u32Val2 = (u32)(u64NextPts >> 0x20);
    if ((uDevId == 0) && (uChnId < 4))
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

MS_BOOL COMMON_ISP_PROC_FrameMetaDataInfoAssignBuffer(MS_U32 uDevId, MS_U32 uChnId, CameraFrameMetaDataInfoBuffer_t *pstMetaBuffer)
{
    u32 uVar1;
    void *p1;
    MS_BOOL MVar2;
    CommonIspChData_t *v1;
    MS_CAM_AF_WINDOW_TYPE_t stAfRoiMode;
    MS_CAM_AF_WINDOW_TYPE_t tTempIspAfWin;

    memset(&stAfRoiMode,0,0x108);
    if ((uDevId == 0) && (uChnId < 4))
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        v1 = g_stCommonIspDev[0]._pIspChDatas[g_stCommonIspDev[0]._uIspCurSerialCh];
        if ((v1 == NULL) || (pstMetaBuffer == NULL))
        {
            uVar1 = IspLogGetEn();
            MVar2 = (MS_BOOL)(uVar1 & 2);
            if ((uVar1 & 2) != 0)
            {
                CamOsPrintf("[%s] pChData: %p, pstMetaBuffer: %p\n", "COMMON_ISP_PROC_FrameMetaDataInfoAssignBuffer",v1,pstMetaBuffer);
                MVar2 = 0;
            }
        }
        else
        {
            pstMetaBuffer->MetadataType = 0;
            LIBCAMERA_CameraIspGetAfRoiMode(0,uChnId,&stAfRoiMode);
            pstMetaBuffer->eWinLayout = stAfRoiMode.mode;
            pstMetaBuffer->u16WinBlockNumX = 0x10;
            pstMetaBuffer->u16WinBlockNumY = (u16)stAfRoiMode.u32_vertical_block_number;
            LIBCAMERA_CameraIspGetAfWindow(0,uChnId,&tTempIspAfWin);
            CamOsMemcpy(pstMetaBuffer->stWinPos,tTempIspAfWin.stParaAPI,0x100);
            p1 = v1->_pstIspAllStatsRefBuf.pAF;
            if (p1 != NULL)
                CamOsMemcpy(pstMetaBuffer + 1,p1,0x1b00);
            MVar2 = 1;
        }
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    }
    else
    {
        uVar1 = IspLogGetEn();
        MVar2 = (MS_BOOL)(uVar1 & 2);
        if ((uVar1 & 2) != 0)
        {
            CamOsPrintf("[%s] ISP device/chn ID(%d, %d) Error!\n", "COMMON_ISP_PROC_FrameMetaDataInfoAssignBuffer",uDevId,uChnId);
            MVar2 = 0;
        }
    }
    return MVar2;
}

MS_BOOL COMMON_ISP_PROC_ContextSwitchDone(MS_U32 uDevId, MS_U32 uChnId)
{
    MS_BOOL MVar1;
    u32 uVar2;
    DRV_ISP_HANDLE pvVar3;
    int iVar4;
    CommonIspChData_t *pIspChData;
    void *pvVar5;
    void *pvVar6;
    MI_BOOL bVar7;
    CommonIspProcFrameInfo_t tProcFrameInfo;

    if ((uDevId != 0) || (3 < uChnId))
    {
        uVar2 = IspLogGetEn();
        if ((uVar2 & 2) == 0)
            return 0;
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_PROC_ContextSwitchDone",uDevId, uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pvVar3 = COMMON_ISP_GetDrvHnd(0);
    if ((pvVar3 == (DRV_ISP_HANDLE)0x0) || (pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId], pIspChData == NULL) )
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", "COMMON_ISP_PROC_ContextSwitchDone",0,uChnId);
    }
    else if (((pIspChData->_uIspDevId == 0) && (pIspChData->_uIspChnId == uChnId)) && (pIspChData->_bIspChnEn != 0))
    {
        MVar1 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (MVar1 != 0)
        {
        LAB_6003833c:
            MVar1 = 1;
            goto LAB_600382ea;
        }
        CamOsMemset(&tProcFrameInfo,0,0x60);
        iVar4 = IspFrameCtxtRingBufPop(g_stCommonIspDev[0].hProcFrameQueueHnd,&tProcFrameInfo);
        MVar1 = 0;
        if (iVar4 < 0)
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
            {
                CamOsPrintf("%s ISP device ID(%d) Pop frame data fail.\n", "COMMON_ISP_PROC_ContextSwitchDone",0);
                goto LAB_600382ea;
            }
        }
        else
        {
            if (tProcFrameInfo.uProcFrmChn == uChnId)
            {
                if (tProcFrameInfo.hProcFrmStatsBufWorkingHnd != (BufHandle)0x0)
                {
                    MVar1 = HalIspIsRotEngineType(pIspChData->_eIspRotationType);
                    if (MVar1 == 0)
                    {
                    LAB_6003839e:
                        MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
                        if (MVar1 == 1)
                        {
                            if (((tProcFrameInfo.eProcFrmAwbSrcSel == E_AWB_SOURCE_P0_OBC_BF_HDR) && (pvVar5 = pIspChData->_pstIspAllStatsRefBuf.pAWB, pvVar6 = tProcFrameInfo._pstProcFrmAllStatsRefBuf.pAWB, pvVar5 != NULL)) || (pvVar5 = pIspChData->_pstIspAllStatsRefBuf.pAWB_short_frame, pvVar6 = tProcFrameInfo._pstProcFrmAllStatsRefBuf.pAWB_short_frame, pvVar5 != NULL))
                            {
                                uVar2 = HalIspHwStatisticsGetSizeAWB();
                                CamOsMemcpy(pvVar6,pvVar5,uVar2);
                            }
                            if (((tProcFrameInfo.eProcFrmHistoSrcSel == E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR) && (pvVar5 = pIspChData->_pstIspAllStatsRefBuf.pHisto0, pvVar6 = tProcFrameInfo._pstProcFrmAllStatsRefBuf.pHisto0, pvVar5 != NULL)) || (pvVar5 = pIspChData->_pstIspAllStatsRefBuf.pHisto0_Short_Frame, pvVar6 = tProcFrameInfo._pstProcFrmAllStatsRefBuf.pHisto0_Short_Frame, pvVar5 != NULL))
                            {
                                uVar2 = HalIspHwStatisticsGetSizeHisto();
                                CamOsMemcpy(pvVar6,pvVar5,uVar2);
                            }
                        }
                        CamOsMemcpy(&pIspChData->_pstIspAllStatsRefBuf,&tProcFrameInfo._pstProcFrmAllStatsRefBuf ,0x2c);
                        MVar1 = COMMON_ISP_IsSync3aMode(pIspChData->eSync3aGroupId);
                        if (MVar1 == 0)
                        {
                            bVar7 = 1;
                        }
                        else
                        {
                            MVar1 = COMMON_ISP_Sync3aStatsFrameDoneProc(pIspChData);
                            bVar7 = MVar1 == 1;
                            if ((tProcFrameInfo.hWdr0Buf != (BufHandle)0x0) && (tProcFrameInfo.hWdr1Buf != (BufHandle)0x0))
                                COMMON_ISP_Sync3aWdrFrameDoneProc(pIspChData,&tProcFrameInfo);
                        }
                        pIspChData->_uIspCus3aFlag = pIspChData->_uIspCus3aFlag | 0x100;
                    }
                    else
                    {
                        MVar1 = HalIspIsRotEngineType(pIspChData->_eIspRotationType);
                        bVar7 = 0;
                        if (((MVar1 == 1) && (MVar1 = HalIspIsModuleAfterRot(E_ISP_MODULE_STATS), MVar1 != 0)) && (*(int *)((int)&pIspChData->_u64IspFrameCount + 4) != 0 || 1 < (u32)pIspChData->_u64IspFrameCount))
                            goto LAB_6003839e;
                    }
                    COMMON_ISP_PROC_FrameDoneIQ(pIspChData);
                    if (((tProcFrameInfo.bUpdateCusIQ & 3) != 2) && (bVar7))
                        COMMON_ISP_PROC_Cus3aTriggerFrameEvent(pIspChData,0);
                    if ((((pIspChData->hIspStatsBufPoolHnd != NULL) && (tProcFrameInfo.hProcFrmStatsBufWorkingHnd != (BufHandle)0x0)) && (iVar4 = BufPoolPut(pIspChData->hIspStatsBufPoolHnd, tProcFrameInfo.hProcFrmStatsBufWorkingHnd), iVar4 != 0)) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
                        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Put stats fail.\n", "COMMON_ISP_PROC_ContextSwitchDone",pIspChData->_uIspDevId, tProcFrameInfo.uProcFrmChn);
                }
                if ((((pIspChData->_uIspCtrlFlag & 0xc) != 0) && (pIspChData->IqNE0.dummy2 != 0xdb)) && (-1 < tProcFrameInfo.nProcFrmMloadBufId))
                    IspMLoadFreeFrame(pIspChData->_hIspMloadHnd,tProcFrameInfo.nProcFrmMloadBufId);
                goto LAB_6003833c;
            }
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
            {
                CamOsPrintf("%s ProcFrmChn:%d NOT equal to uChnId:%d ???\n", "COMMON_ISP_PROC_ContextSwitchDone",tProcFrameInfo.uProcFrmChn,uChnId);
                goto LAB_600382ea;
            }
        }
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n","COMMON_ISP_PROC_ContextSwitchDone", pIspChData->_uIspDevId,0,pIspChData->_uIspChnId,uChnId, (u32)pIspChData->_bIspChnEn);
    }
    MVar1 = 0;
LAB_600382ea:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return MVar1;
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
    MS_BOOL MVar1;
    u32 uVar2;
    char *p0;
    MI_SYS_PixelFormat_e MVar3;
    CameraYuvOrder_e CVar4;
    u32 uVar5;
    MS_U32 MVar6;
    CameraExtWdmaFmtDomainMode CVar7;
    CommonIspChData_t *pCVar8;
    MS_U32 MVar9;
    MS_U32 v1;

    if ((nIspDevId != 0) || (3 < nIspCh))
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return 0xff;
        p0 = "[%s] ISP device/chn ID(%d, %d) Error!\n";
    LAB_6003862c:
        CamOsPrintf(p0,"COMMON_ISP_PROC_FillOutDmaConfigByExtDma",nIspDevId,nIspCh);
        return 0xff;
    }
    if (pstDmaCfg == NULL)
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return 0xff;
        p0 = "[%s] ISP device/chn ID(%d, %d) Dma buffer config is NULL!\n";
        nIspDevId = 0;
        goto LAB_6003862c;
    }
    pCVar8 = g_stCommonIspDev[0]._pIspChDatas[nIspCh];
    if (pCVar8 == NULL)
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return 0xff;
        p0 = "[%s] ISP device/chn ID(%d, %d) Isp ChData is NULL!\n";
        nIspDevId = 0;
        goto LAB_6003862c;
    }
    ptCfg->u16DmaEn = (u16)pstDmaCfg->bDmaPortEn;
    MVar1 = COMMON_ISP_IsRotMode(pCVar8->_stIspRotCfgAttr.eRotType);
    v1 = pCVar8->_stIspCfgAttr.tCrop.h;
    MVar9 = pCVar8->_stIspCfgAttr.tCrop.w;
    MVar6 = MVar9;
    if (MVar1 == 0)
    {
        MVar6 = v1;
        v1 = MVar9;
    }
    if (pstDmaCfg->stCropInfo.bCropEn == 0)
    {
        ptCfg->nWidth = v1;
        ptCfg->nHeight = MVar6;
    }
    else
    {
        if (((v1 < (u32)pstDmaCfg->stCropInfo.stCropWin.u16X + (u32)pstDmaCfg->stCropInfo.stCropWin.u16Width) || (MVar6 < (u32)pstDmaCfg->stCropInfo.stCropWin.u16Y + (u32)pstDmaCfg->stCropInfo.stCropWin.u16Height)) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
            CamOsPrintf("[%s] DMA420 crop size is larger than ISP out max W/H(%d, %d), Crop: (%d, %d, %d, %d)\n" ,"COMMON_ISP_PROC_FillOutDmaConfigByExtDma",v1,MVar6, (u32)pstDmaCfg->stCropInfo.stCropWin.u16X, (u32)pstDmaCfg->stCropInfo.stCropWin.u16Y, (u32)pstDmaCfg->stCropInfo.stCropWin.u16Width, (u32)pstDmaCfg->stCropInfo.stCropWin.u16Height);
        ptCfg->nWidth = (u32)pstDmaCfg->stCropInfo.stCropWin.u16Width;
        ptCfg->nHeight = (u32)pstDmaCfg->stCropInfo.stCropWin.u16Height;
    }
    MVar3 = pstDmaCfg->enFormat;
    if (E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR < MVar3)
    {
        if (MVar3 != E_MI_SYS_PIXEL_FRAME_GRAY8)
            goto LAB_60038702;
        if (((pstDmaCfg->stCropInfo.bCropEn != 0) && ((int)((u32)pstDmaCfg->stCropInfo.stCropWin.u16Width << 0x1f) < 0)) || (((int)(ptCfg->nWidth << 0x1f) < 0 || (((pstDmaCfg->u32Stride[0] & 0xf) != 0 || ((pstDmaCfg->u32Stride[1] & 0xf) != 0))))))
        {
            uVar2 = IspLogGetEn();
            if ((uVar2 & 2) != 0)
            {
                CamOsPrintf("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV422 SP format. width = %d\n" ,"COMMON_ISP_PROC_FillOutDmaConfigByExtDma",0x850, (u32)pstDmaCfg->stCropInfo.stCropWin.u16Width);
                return 0;
            }
            return 0;
        }
        ptCfg->ePixelFmt = eCameraPixelFmtDomain_GRAY8;
        CVar7 = E_CAMERA_DOMAIN_GRAY_8;
        goto LAB_6003873c;
    }
    switch (MVar3)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg,'\b',0x7cb);
            ptCfg->ePixelFmt = eCameraPixelFmtDomain_YUYV;
            MVar3 = pstDmaCfg->enFormat;
            CVar4 = E_CAMERA_YUV422_YUYV;
            if (MVar3 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
            LAB_6003872a:
                ptCfg->eYuvOrder = CVar4;
            }
            else
            {
                if (MVar3 == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
                {
                    CVar4 = E_CAMERA_YUV422_UYVY;
                    goto LAB_6003872a;
                }
                if (MVar3 == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
                {
                    CVar4 = E_CAMERA_YUV422_YVYU;
                    goto LAB_6003872a;
                }
                if (MVar3 == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
                {
                    CVar4 = E_CAMERA_YUV422_VYUY;
                    goto LAB_6003872a;
                }
            }
            if ((pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT) && (ptCfg->eYuvOrder != E_CAMERA_YUV422_YUYV))
                return 0xff;
            CVar7 = E_CAMERA_DOMAIN_YUV422_PACK;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            ptCfg->ePixelFmt = eCameraPixelFmtDomain_ARGB8888;
            if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
                return 0xff;
            CVar7 = E_CAMERA_DOMAIN_ARGB8888_PACK;
            break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            ptCfg->ePixelFmt = eCameraPixelFmtDomain_ARGB8888;
            if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
                return 0xff;
            CVar7 = E_CAMERA_DOMAIN_ABGR8888_PACK;
            break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            ptCfg->ePixelFmt = eCameraPixelFmtDomain_ARGB8888;
            if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
                return 0xff;
            CVar7 = E_CAMERA_DOMAIN_BGRA8888_PACK;
            break;
        default:
        LAB_60038702:
            uVar2 = IspLogGetEn();
            if (-1 < (int)(uVar2 << 0x1e))
                return 0xff;
            CamOsPrintf("[%s] Un-supported output format, fmt = %d\n", "COMMON_ISP_PROC_FillOutDmaConfigByExtDma",pstDmaCfg->enFormat);
            return 0xff;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg,16,0x822);
            ptCfg->ePixelFmt = eCameraPixelFmtDomain_YUYV;
            ptCfg->eYuvOrder = E_CAMERA_YUV422_YUYV;
            if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
                return 0xff;
            CVar7 = E_CAMERA_DOMAIN_YUV422_SEMI_PLANNER;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg,16,0x80b);
            ptCfg->ePixelFmt = eCameraPixelFmtDomain_NV12;
            if (pstDmaCfg->enFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                CVar4 = E_CAMERA_YUV422_YUYV;
            LAB_600387f8:
                ptCfg->eYuvOrder = CVar4;
            }
            else if (pstDmaCfg->enFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
            {
                CVar4 = E_CAMERA_YUV422_YVYU;
                goto LAB_600387f8;
            }
            if ((pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT) && (ptCfg->eYuvOrder != E_CAMERA_YUV422_YUYV))
                return 0xff;
            CVar7 = E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg,16,0x7ea);
            ptCfg->ePixelFmt = eCameraPixelFmtDomain_YUYV;
            CVar7 = E_CAMERA_DOMAIN_YUV_422_PLANNER;
            goto LAB_6003876a;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            COMMON_ISP_PROC_CheckDmaAlignment(pstDmaCfg,16,0x7f9);
            CVar7 = E_CAMERA_DOMAIN_YUV_420_PLANNER;
            ptCfg->ePixelFmt = eCameraPixelFmtDomain_YUYV;
        LAB_6003876a:
            ptCfg->eExtWdmaFmtDomainMode = CVar7;
            ptCfg->eYuvOrder = E_CAMERA_YUV422_YUYV;
            if (pstDmaCfg->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
                return 0xff;
            goto LAB_60038778;
    }
LAB_6003873c:
    ptCfg->eExtWdmaFmtDomainMode = CVar7;
LAB_60038778:
    uVar5 = *(u32 *)((int)pstDmaCfg->u64PhyAddr + 4);
    *(int *)ptCfg->nPhysAddr = (int)pstDmaCfg->u64PhyAddr[0];
    *(u32 *)((int)ptCfg->nPhysAddr + 4) = uVar5;
    uVar5 = *(u32 *)((int)pstDmaCfg->u64PhyAddr + 0xc);
    *(int *)(ptCfg->nPhysAddr + 1) = (int)pstDmaCfg->u64PhyAddr[1];
    *(u32 *)((int)ptCfg->nPhysAddr + 0xc) = uVar5;
    uVar5 = *(u32 *)((int)pstDmaCfg->u64PhyAddr + 0x14);
    *(int *)(ptCfg->nPhysAddr + 2) = (int)pstDmaCfg->u64PhyAddr[2];
    *(u32 *)((int)ptCfg->nPhysAddr + 0x14) = uVar5;
    ptCfg->nPitch[0] = pstDmaCfg->u32Stride[0];
    ptCfg->nPitch[1] = pstDmaCfg->u32Stride[1];
    MVar6 = pstDmaCfg->u32Stride[2];
    ptCfg->nIsRawStoreAutoMode = 0;
    ptCfg->nIsRawStoreRingMode = 0;
    ptCfg->nPitch[2] = MVar6;
    ptCfg->u16CropEn = (u16)pstDmaCfg->stCropInfo.bCropEn;
    ptCfg->tExtWdmaCrop.x = (u32)pstDmaCfg->stCropInfo.stCropWin.u16X;
    ptCfg->tExtWdmaCrop.y = (u32)pstDmaCfg->stCropInfo.stCropWin.u16Y;
    ptCfg->tExtWdmaCrop.width = (u32)pstDmaCfg->stCropInfo.stCropWin.u16Width;
    ptCfg->tExtWdmaCrop.height = (u32)pstDmaCfg->stCropInfo.stCropWin.u16Height;
    ptCfg->eCompressMode = pstDmaCfg->eCompressMode;
    ptCfg->eCrcMode = pstDmaCfg->eCrcMode;
    ptCfg->u32FrameIdx = pstDmaCfg->u32FrameIdx;
    ptCfg->eWdmaType = pstDmaCfg->eWdmaType;
    return 0;
}

MS_BOOL COMMON_ISP_PROC_FillOutDmaConfigByIrDma(u32 nIspDevId, u32 nIspCh, const MHalVpeIspIrDmaBufferConfig_t *pstIrDmaCfg, CameraRawStoreCfg_t *ptCfg)
{
    MS_BOOL MVar1;
    u32 uVar2;
    char *p0;
    MS_U32 MVar3;
    MS_U32 MVar4;
    MS_U32 MVar5;
    CommonIspChData_t *pCVar6;
    u32 uVar7;

    if ((nIspDevId == 0) && (nIspCh < 4))
    {
        if (pstIrDmaCfg == NULL)
        {
            uVar2 = IspLogGetEn();
            if (-1 < (int)(uVar2 << 0x1e))
                return 0xff;
            p0 = "[%s] ISP device/chn ID(%d, %d) Dma buffer config is NULL!\n";
            nIspDevId = 0;
        }
        else
        {
            pCVar6 = g_stCommonIspDev[0]._pIspChDatas[nIspCh];
            if (pCVar6 != NULL)
            {
                ptCfg->u16DmaEn = (u16)pstIrDmaCfg->bDmaPortEn;
                MVar1 = COMMON_ISP_IsRotMode(pCVar6->_stIspRotCfgAttr.eRotType);
                MVar3 = pCVar6->_stIspCfgAttr.tCrop.h;
                MVar5 = pCVar6->_stIspCfgAttr.tCrop.w;
                MVar4 = MVar3;
                if (MVar1 == 0)
                {
                    MVar4 = MVar5;
                    MVar5 = MVar3;
                }
                ptCfg->nWidth = MVar4;
                ptCfg->nHeight = MVar5;
                ptCfg->eYuvOrder = E_CAMERA_YUV422_YUYV;
                uVar7 = *(u32 *)((int)pstIrDmaCfg->u64PhyAddr + 4);
                *(int *)ptCfg->nPhysAddr = (int)pstIrDmaCfg->u64PhyAddr[0];
                *(u32 *)((int)ptCfg->nPhysAddr + 4) = uVar7;
                uVar7 = *(u32 *)((int)pstIrDmaCfg->u64PhyAddr + 0xc);
                *(int *)(ptCfg->nPhysAddr + 1) = (int)pstIrDmaCfg->u64PhyAddr[1];
                *(u32 *)((int)ptCfg->nPhysAddr + 0xc) = uVar7;
                uVar7 = *(u32 *)((int)pstIrDmaCfg->u64PhyAddr + 0x14);
                *(int *)(ptCfg->nPhysAddr + 2) = (int)pstIrDmaCfg->u64PhyAddr[2];
                *(u32 *)((int)ptCfg->nPhysAddr + 0x14) = uVar7;
                ptCfg->nPitch[0] = pstIrDmaCfg->u32Stride[0];
                ptCfg->nPitch[1] = pstIrDmaCfg->u32Stride[1];
                MVar3 = pstIrDmaCfg->u32Stride[2];
                ptCfg->nIsRawStoreAutoMode = 0;
                ptCfg->nIsRawStoreRingMode = 0;
                ptCfg->u16CropEn = 0;
                ptCfg->nPitch[2] = MVar3;
                ptCfg->tExtWdmaCrop.x = 0;
                ptCfg->tExtWdmaCrop.y = 0;
                ptCfg->tExtWdmaCrop.width = MVar4;
                ptCfg->tExtWdmaCrop.height = MVar5;
                ptCfg->eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
                ptCfg->eCrcMode = E_MHAL_VPE_ISP_CRC_NONE;
                ptCfg->u32FrameIdx = 0;
                ptCfg->eWdmaType = E_CAMERA_WDMA_TYPE_NORMAL;
                return 0;
            }
            uVar2 = IspLogGetEn();
            if (-1 < (int)(uVar2 << 0x1e))
                return 0xff;
            p0 = "[%s] ISP device/chn ID(%d, %d) Isp ChData is NULL!\n";
            nIspDevId = 0;
        }
    }
    else
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return 0xff;
        p0 = "[%s] ISP device/chn ID(%d, %d) Error!\n";
    }
    CamOsPrintf(p0,"COMMON_ISP_PROC_FillOutDmaConfigByIrDma",nIspDevId,nIspCh,ptCfg);
    return 0xff;
}

MS_BOOL COMMON_ISP_PROC_ProcessInDma(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL MVar1;
    MS_BOOL bIsRealtimeMode;
    u32 uVar2;
    CameraRawFetchNode_e eRawFetchNode;
    CommonIspChData_t *pIspChData;
    MI_BOOL bVar3;
    CameraRawFetchCfg_t tRawFetchCfg;

    if (pstCmdQInfo == NULL)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("%s, Cmdq is NULL!\n","COMMON_ISP_PROC_ProcessInDma");
        return 0;
    }
    if (pstProcessCfg == NULL)
        return 0;
    if (*(int *)((int)pstProcessCfg->stVidInfo.u64PhyAddr + 4) == 0 && (int)pstProcessCfg->stVidInfo.u64PhyAddr[0] == 0)
        return 1;
    if ((uDevId != 0) || (3 < uChnId))
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return 0;
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_PROC_ProcessInDma",uDevId, uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId];
    if (pIspChData == NULL)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", "COMMON_ISP_PROC_ProcessInDma",0,uChnId);
    LAB_60038bba:
        MVar1 = 0;
        goto LAB_60038bbc;
    }
    if (((pIspChData->_uIspDevId != 0) || (pIspChData->_uIspChnId != uChnId)) || (pIspChData->_bIspChnEn == 0))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("[%s] DevId(%d,%d), ChnId(%d,%d), En(%d)\n","COMMON_ISP_PROC_ProcessInDma", pIspChData->_uIspDevId,0,pIspChData->_uIspChnId,uChnId, (u32)pIspChData->_bIspChnEn);
        goto LAB_60038bba;
    }
    MVar1 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (MVar1 != 0)
    {
        MVar1 = 1;
        goto LAB_60038bbc;
    }
    CamOsMemset(&tRawFetchCfg,0,0x48);
    tRawFetchCfg.ePixelFmt = pIspChData->_eIspOpenPixelFmtDomain;
    tRawFetchCfg.nIsRawFetchAutoMode = 0;
    tRawFetchCfg.nIsRawFetchRingMode = 0;
    tRawFetchCfg.nStartX = 0;
    tRawFetchCfg.eBayerID = pIspChData->_eIspOpenBayerId;
    tRawFetchCfg.eYuvOrder = pIspChData->_eIspOpenYuvOrder;
    tRawFetchCfg.nPitch = pstProcessCfg->stVidInfo.u32Stride[0];
    tRawFetchCfg.nWidth = pIspChData->_stIspCfgAttr.tCrop.w;
    tRawFetchCfg.nHeight = pIspChData->_stIspCfgAttr.tCrop.h;
    *(u32 *)&tRawFetchCfg.nPhysAddr = (u32)pstProcessCfg->stVidInfo.u64PhyAddr[0];
    *(u32 *)((char *)&tRawFetchCfg.nPhysAddr + 4) = *(int *)((int)pstProcessCfg->stVidInfo.u64PhyAddr + 4);
    tRawFetchCfg.eHdrType = pIspChData->stHdrCfg.eHDRMode;
    tRawFetchCfg.eCompressMode = pstProcessCfg->stVidInfo.eMHalCompressMode;
    tRawFetchCfg.eCrcMode = pstProcessCfg->stVidInfo.eCrcMode;
    COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId,pstCmdQInfo,E_ISP_CMDQ_IF_CB_CMDQ);
    COMMON_ISP_MaskIspInput(pIspChData->_uIspDevId,pIspChData,0,0,1);
    MVar1 = 0;
    switch (pIspChData->stHdrCfg.eHDRMode)
    {
        case eIspHdrType_OFF:
        case eIspHdrType_EMB:
            LIBCAMERA_CameraIspRawFetch(pIspChData->_uIspDevId,pIspChData->_uIspChnId,eRawFetchNode_P0HEAD,&tRawFetchCfg);
            eRawFetchNode = eRawFetchNode_P0HEAD;
            break;
        case eIspHdrType_VC:
        case eIspHdrType_DOL:
        case eIspHdrType_DCG:
            LIBCAMERA_CameraIspRawFetch(pIspChData->_uIspDevId,pIspChData->_uIspChnId,eRawFetchNode_P0HEAD,&tRawFetchCfg);
            LIBCAMERA_CameraIspRawFetchTrigger(pIspChData->_uIspDevId,pIspChData->_uIspChnId,eRawFetchNode_P0HEAD);
            uVar2 = tRawFetchCfg.nHeight * pstProcessCfg->stVidInfo.u32Stride[0];
            bVar3 = ((u32)((u32)tRawFetchCfg.nPhysAddr) + (u32)(uVar2) < (u32)((u32)tRawFetchCfg.nPhysAddr));
            *(u32 *)&tRawFetchCfg.nPhysAddr = (u32)tRawFetchCfg.nPhysAddr + uVar2;
            *(u32 *)((char *)&tRawFetchCfg.nPhysAddr + 4) = *(u32 *)((char *)&tRawFetchCfg.nPhysAddr + 4) + (u32)bVar3;
            LIBCAMERA_CameraIspRawFetch(pIspChData->_uIspDevId,pIspChData->_uIspChnId,eRawFetchNode_P1HEAD,&tRawFetchCfg);
            eRawFetchNode = eRawFetchNode_P1HEAD;
            break;
        default:
            goto LAB_60038cc6;
    }
    MVar1 = 1;
    LIBCAMERA_CameraIspRawFetchTrigger(pIspChData->_uIspDevId,pIspChData->_uIspChnId,eRawFetchNode);
LAB_60038cc6:
    bIsRealtimeMode = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    COMMON_ISP_AeAwbIntsIssueWorkaround(pIspChData,bIsRealtimeMode);
LAB_60038bbc:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return MVar1;
}

MS_BOOL COMMON_ISP_PROC_ProcessWaitDone(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const CommonIspProcWaitDoneInfo_t *pstEventInfo)
{
    MS_BOOL MVar1;
    u16 nFenceID;
    u32 uVar2;
    char *p0;
    DRV_ISP_HANDLE pvVar3;
    HAL_ISP_HANDLE hnd;
    CommonIspChData_t *pIspChData;
    MS_U32 MVar4;
    MS_U32 MVar5;
    MHAL_CMDQ_CmdqInterface_t *pMVar6;

    pMVar6 = pstCmdQInfo;
    if ((pstCmdQInfo == NULL) || (pstEventInfo == NULL))
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return 0;
        p0 = "%s, Cmdq=0x%x, Info=0x%x!\n";
        MVar4 = uDevId;
        MVar5 = uChnId;
    }
    else
    {
        if ((uDevId == 0) && (uChnId < 4))
        {
            MVar4 = uChnId;
            CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
            pvVar3 = COMMON_ISP_GetDrvHnd(0);
            if ((pvVar3 == (DRV_ISP_HANDLE)0x0) || (pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId], pIspChData == NULL))
            {
                uVar2 = IspLogGetEn();
                MVar1 = (MS_BOOL)(uVar2 & 2);
                if ((uVar2 & 2) != 0)
                {
                    CamOsPrintf("%s, ISP device/chn ID(%d, %d) Isp ChData is NULL!\n", "COMMON_ISP_PROC_ProcessWaitDone", 0, uChnId);
                    MVar1 = 0;
                }
            }
            else
            {
                MVar1 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                if (MVar1 == 1)
                {
                    COMMON_ISP_CmdqPreSwitchMode(0,pstCmdQInfo,E_ISP_CMDQ_IF_CB_CMDQ);
                    if ((int)(pstEventInfo->eWaitNode << 0x1e) < 0)
                        COMMON_ISP_CmdqAddWaitEvent(0,E_ISP_CMDQ_IRQ_IDLE,0,1);
                    if ((int)(pstEventInfo->eWaitNode << 0x1f) < 0)
                    {
                        COMMON_ISP_CmdqAddWaitEvent(0,E_ISP_CMDQ_IRQ_IDLE0,1,1);
                        COMMON_ISP_CmdqAddWaitEvent(0,E_ISP_CMDQ_IRQ_DMA420_DONE,0,1);
                        DRV_ISP_DMA_ExtWdmaActDisable(g_stDrvIspHnd,ISP_WDMA_ISP_OUT,0);
                        DRV_ISP_ModuleDown(g_stDrvIspHnd,E_ISP_MODULE_DMA420,NULL);
                    }
                    MVar1 = 1;
                    if (pstEventInfo->eWaitNode == E_COMMON_ISP_EVENT_NODE_NONE)
                        COMMON_ISP_CmdqAddWaitEvent(0,E_ISP_CMDQ_IRQ_IDLE0,1,1);
                }
                else
                {
                    COMMON_ISP_CmdqPreSwitchMode(0,pstCmdQInfo,E_ISP_CMDQ_IF_CB_CMDQ);
                    MVar1 = COMMON_ISP_IsEnableHdrPipe(g_stCommonIspDev[0]._pIspChDatas[uChnId]->_eIspRunMode) ;
                    if (MVar1 == 0)
                        COMMON_ISP_CmdqAddWaitEvent(0,E_ISP_CMDQ_IRQ_RDMA0_DONE,0,0);
                    COMMON_ISP_CmdqAddWaitEvent(0,E_ISP_CMDQ_IRQ_IDLE,0,0);
                    hnd = g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd;
                    nFenceID = HalIspGetDebugFenceID(hnd,0);
                    HalIspSetDebugFenceID(hnd,1,nFenceID);
                    DRV_ISP_DMA_ExtWdmaActDisable(g_stDrvIspHnd,ISP_WDMA_ISP_OUT,0);
                    MVar1 = 1;
                    COMMON_ISP_MaskIspInput(0,pIspChData,0,1,1);
                    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_3DNR,NULL);
                    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_HDR,NULL);
                    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_ROT,NULL);
                    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_TNR,NULL);
                    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDR,NULL);
                    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,NULL);
                    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
                    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_DMA420,NULL) ;
                }
            }
            CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
            return MVar1;
        }
        MVar4 = uDevId;
        MVar5 = uChnId;
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return 0;
        p0 = "%s, ISP device/chn ID(%d, %d) Error!\n";
        pstCmdQInfo = (MHAL_CMDQ_CmdqInterface_t *)uDevId;
        pstEventInfo = (CommonIspProcWaitDoneInfo_t *)uChnId;
    }
    CamOsPrintf(p0,"COMMON_ISP_PROC_ProcessWaitDone",pstCmdQInfo,pstEventInfo,MVar4,MVar5,pMVar6);
    return 0;
}

void COMMON_ISP_PROC_EarlyAwbDoneProc(void *pData, void *pParam)
{
    MS_BOOL MVar1;
    DRV_ISP_HANDLE pvVar2;
    u32 uVar3;
    HAL_ISP_HANDLE pvVar4;
    void *pVirt;
    u32 uVar5;
    CommonIspChData_t *pIspChData;

    if (pData == NULL)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        pvVar2 = COMMON_ISP_GetDrvHnd(0);
        if ((((pvVar2 == (DRV_ISP_HANDLE)0x0) || (pvVar4 = COMMON_ISP_GetHalHnd(0), pvVar4 == (HAL_ISP_HANDLE)0x0)) || (3 < g_stCommonIspDev[0]._uIspCurSerialCh)) || (pIspChData = g_stCommonIspDev[0]._pIspChDatas[g_stCommonIspDev[0]._uIspCurSerialCh], pIspChData == NULL))
        {
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("[%s] DrvHnd=0x%x, HalHnd=0x%x, Chn=%d, pIspChData=0x%x\n", "COMMON_ISP_PROC_EarlyAwbDoneProc",(u32)g_stDrvIspHnd,(u32)g_stDrvIspHnd[0].hHalIspHnd, g_stCommonIspDev[0]._uIspCurSerialCh, (u32)g_stCommonIspDev[0]._pIspChDatas[g_stCommonIspDev[0]._uIspCurSerialCh]);
        }
        else if (((pIspChData->_bIspChnEn != 0) && ((pIspChData->_uIspCus3aFlag & 0x220) == 0x220)) && ((-1 < (int)(g_nIspDbgSkipFuncFlag << 0x1e) && (MVar1 = COMMON_ISP_IsRealtimeMode (pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID), MVar1 == 1))))
        {
            if (pIspChData->hIspStatsBufFinishedHnd == NULL)
            {
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                    CamOsPrintf("[%s] stats buff is NULL\n","COMMON_ISP_PROC_EarlyAwbDoneProc");
            }
            else
            {
                uVar5 = pIspChData->_uIspDevId;
                pVirt = BufGetVirtAddr(pIspChData->hIspStatsBufFinishedHnd);
                DRV_ISP_AssignAllStatsRefBuf(g_stDrvIspHnd + uVar5,pVirt,&pIspChData->_pstIspAllStatsRefBuf) ;
                MVar1 = HalIspIsRotEngineType(pIspChData->_eIspRotationType);
                if ((MVar1 == 0) || (((MVar1 = HalIspIsRotEngineType(pIspChData->_eIspRotationType), MVar1 == 1 && (MVar1 = HalIspIsModuleAfterRot(E_ISP_MODULE_STATS), MVar1 != 0)) && (*(int *)((int)&pIspChData->_u64IspFrameCount + 4) != 0 || 2 < (u32)pIspChData->_u64IspFrameCount))))
                {
                    pIspChData->_uIspCus3aFlag = pIspChData->_uIspCus3aFlag | 0x100;
                    COMMON_ISP_PROC_Cus3aTriggerFrameEvent(pIspChData,5);
                    pIspChData->_uIspCus3aFlag = pIspChData->_uIspCus3aFlag & 0xfffffeff;
                }
            }
        }
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        return;
    }
}

MS_BOOL MHalVpeIspHdrConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalVpeIspHdrConfig_t *pstHdrCfg)
{
    u32 uVar1;
    MS_BOOL MVar2;
    CommonIspChData_t *pCVar3;

    if ((uDevId != 0) || (3 < uChnId))
    {
        uVar1 = IspLogGetEn();
        if ((uVar1 & 2) == 0)
            return 0;
        CamOsPrintf("%s, ISP device/chn ID(%d, %d) Error!\n","MHalVpeIspHdrConfig",uDevId,uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pCVar3 = g_stCommonIspDev[0]._pIspChDatas[uChnId];
    if (pCVar3 == NULL)
    {
        pCVar3 = CamOsMemAlloc(0x3fe10);
        if (pCVar3 == NULL)
        {
            uVar1 = IspLogGetEn();
            MVar2 = 0;
            if ((uVar1 & 2) != 0)
            {
                CamOsPrintf("[%s] allocate ISP channel data failed!\n","MHalVpeIspHdrConfig");
                MVar2 = 0;
            }
            goto LAB_60039270;
        }
        pCVar3->_uIspDevId = 0;
        pCVar3->_uIspChnId = uChnId;
        g_stCommonIspDev[0]._pIspChDatas[uChnId] = pCVar3;
    }
    MVar2 = 1;
    pCVar3->stHdrCfg.eHDRMode = pstHdrCfg->eHDRMode;
LAB_60039270:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return MVar2;
}

MS_BOOL MHalVpeIspGetCus3AParams(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspCus3AParams_t *pstCus3AParams)
{
    MS_BOOL MVar1;
    int iVar2;
    u32 uVar3;
    CusAEInfo_t stCusAEInfo;

    CamOsMemset(&stCusAEInfo,0,0x5f);
    iVar2 = LIBCAMERA_CameraIspGetAeCurStatus(uDevId,uChnId,&stCusAEInfo);
    if (iVar2 == 0)
    {
        MVar1 = 1;
        pstCus3AParams->u32Shutter = stCusAEInfo.Shutter;
        pstCus3AParams->u32SensorGain = stCusAEInfo.SensorGain;
        pstCus3AParams->u32CurFPS = stCusAEInfo.CurFPS;
        pstCus3AParams->u32IspGain = stCusAEInfo.IspGain;
        pstCus3AParams->u32IsoGain = (stCusAEInfo.SensorGain * stCusAEInfo.IspGain + 0x80000) >> 0x14;
    }
    else
    {
        uVar3 = IspLogGetEn();
        MVar1 = (MS_BOOL)(uVar3 & 2);
        if ((uVar3 & 2) != 0)
        {
            CamOsPrintf("[%s] can not get Cus3AParams by CameraGetAeCurStatus!!!", "MHalVpeIspGetCus3AParams");
            MVar1 = 0;
        }
    }
    return MVar1;
}

