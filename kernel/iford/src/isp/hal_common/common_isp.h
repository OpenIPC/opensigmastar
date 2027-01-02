#ifndef _IMPL_ISP_HAL_COMMON_COMMON_ISP_H_
#define _IMPL_ISP_HAL_COMMON_COMMON_ISP_H_

#include "isp/mhal_vpe_isp.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../mi_isp_impl_datatype.h"
#include "common_isp_datatype.h"
#include "common_isp_private.h"
#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"

typedef enum
{
    E_ISP_STATE_NONE = 0,
    E_ISP_STATE_INIT = 1,
    E_ISP_STATE_RUNTIME = 2,
    E_ISP_STATE_UPDATE = 4,
    E_ISP_STATE_EXEC_SENSOR = 8,
    E_ISP_STATE_SET_AE = 16,
    E_ISP_STATE_SET_AWB = 32,
} IspRunState_e;

typedef enum
{
    E_ISP_CLOSE_STATE_NONE = 0,
    E_ISP_CLOSE_STATE_DISABLE = 1,
    E_ISP_CLOSE_STATE_DESTROY = 2,
    E_ISP_CLOSE_STATE_REOPEN = 3,
} IspCloseState_e;

typedef enum
{
    E_ISP_CMDQ_IF_CB_RIU = 0,
    E_ISP_CMDQ_IF_CB_CMDQ = 1,
    E_ISP_CMDQ_IF_CB_BUF = 2,
    E_ISP_CMDQ_IF_CB_MAX = 3,
} CommonIspCmdqIfCb_e;

MS_BOOL CommonIspInit(MS_U32 uDevId);

MS_BOOL CommonIspDeInit(MS_U32 uDevId);

MS_BOOL COMMON_ISP_Create(MI_ISP_IMPL_ChnRes_t *pstCommonIspChnRes, MI_ISP_IMPL_SubChnRes_t *pstCommonIspSubChnRes, MI_ISP_ChannelAttr_t *pstChAttr);

MS_BOOL COMMON_ISP_Open(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes);

MS_BOOL COMMON_ISP_Close(MS_U32 uDevId, MS_U32 uChnId);

MS_BOOL COMMON_ISP_Reset(MS_U32 uDevId);

MS_BOOL COMMON_ISP_PROC_ProcessOutDma(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);

MS_BOOL COMMON_ISP_PROC_ProcessInDma(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);

MS_BOOL COMMON_ISP_PROC_ContextSwitch(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);

MS_BOOL COMMON_ISP_PROC_ContextSwitchDone(MS_U32 uDevId, MS_U32 uChnId);

MS_BOOL COMMON_ISP_MODULE_GetIrqNum(MI_U32 uIspDevId, MI_U32 *puIspIrqNum);

CommonIspIrqStatus_e CommonIspCheckIrq(MI_U32 uIspDevId, CommonIspIrqMode_e eIspIrqMode);

MS_BOOL COMMON_ISP_PROC_FrameMetaDataInfoSetNextPts(MS_U32 uDevId, MS_U32 uChnId, MI_U64 u64NextPts);

MS_BOOL COMMON_ISP_PROC_ConfigAckTie1(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MS_U8 u8AckTieMask);

MS_BOOL COMMON_ISP_PROC_ProcessWaitDone(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const CommonIspProcWaitDoneInfo_t *pstEventInfo);

MS_S32 COMMON_ISP_PROC_ApiSet(MS_U32 uDevId, MS_U32 uChnId, MS_U32 nCtlID, MS_U32 nSize, void *pData);

MS_S32 COMMON_ISP_PROC_ApiGet(MS_U32 uDevId, MS_U32 uChnId, MS_U32 nCtlID, MS_U32 nSize, void *pData);

MS_S32 COMMON_ISP_InsideLdcConfig(MS_U32 uDevId, MS_U32 uChnId, MI_ISP_LdcAttr_t stParam);

MS_S32 COMMON_ISP_PmPreSuspend(MI_U32 uIspDevId, MI_BOOL bEnWaitProcDone);

MS_S32 COMMON_ISP_PmExitSuspend(MI_U32 uIspDevId);

MS_S32 COMMON_ISP_PmSuspend(MI_U32 uIspDevId);

MS_S32 COMMON_ISP_PmResume(MI_U32 uIspDevId);

MS_S32 COMMON_ISP_PmResumeNotify(MI_U32 uIspDevId);

MS_BOOL COMMON_ISP_DumpDebugInfo(MI_U32 uDevId);

MS_BOOL MHalVpeIspPdafConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspPdafConfig_t *pPDAFCfg);

MS_BOOL MHalVpeIspSTAConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalVpeIspSTAConfig_t *pSTACfg);

MS_BOOL MHalVpeIspHdrConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalVpeIspHdrConfig_t *pstHdrCfg);

MS_BOOL MHalVpeIspGetCus3AParams(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspCus3AParams_t *pstCus3AParams);

MS_BOOL MHalVpeIspGetSensorPad(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspGetSnrPadInfo_t *pSnrPadInfo, MS_U8 *pSensorPadId);

int COMMON_ISP_CmdqBuffKick(MS_U32 uDevId);

void COMMON_ISP_CmdqPreSwitchMode(MS_U32 uDevId, MHAL_CMDQ_CmdqInterface_t *pstNewCmdqHnd, CommonIspCmdqIfCb_e eIspCmdqIfCb);

extern IspMidSysInfo_t g_stCommonIspSysInfo;

extern MS_U32 g_u32Wdma2IspDevIdMap[12];

void COMMON_ISP_3dnrEnable(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
void COMMON_ISP_3dnrUpdate(CommonIspChData_t *pIspChData);
void COMMON_ISP_AeAwbIntsIssueWorkaround(CommonIspChData_t *pIspChData, MS_BOOL bIsRealtimeMode);
void COMMON_ISP_ApplyBypassMode(CommonIspChData_t *pIspChData, MS_U16 nDgainMode);
MS_U32 COMMON_ISP_ChnOpenedNum(MS_U32 uDevId);
void COMMON_ISP_CmdqAddWaitEvent(MS_U32 uIspDevId, IspCmdqIrqEvent_e eIrqEvent, MS_BOOL bIsClrBeforeAdd, MS_BOOL bIsRealtimeMode);
int COMMON_ISP_FullConfig(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
DRV_ISP_HANDLE COMMON_ISP_GetDrvHnd(MS_U32 uDevId);
HAL_ISP_HANDLE COMMON_ISP_GetHalHnd(MS_U32 uDevId);
int COMMON_ISP_GetIspDeviceMapByWdmaId(MS_U32 nVpeBindWdmaId, MS_U32 *pu32IspDevId);
CommonIspChData_t *COMMON_ISP_GetProcChData(CommonIspChData_t *pIspChData, MS_BOOL bNextChn);
MS_U64 COMMON_ISP_GetSensorFrmCnt(CommonIspChData_t *pIspChData);
MS_U32 COMMON_ISP_GetVifChBySensorId(unsigned int nSensorId);
MS_BOOL COMMON_ISP_IsEnableHdrPipe(CameraMode_e eMode);
MS_BOOL COMMON_ISP_IsFrameMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput);
MS_BOOL COMMON_ISP_IsRealtimeMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput);
MS_BOOL COMMON_ISP_IsRgbIrType(SEN_RGBIR eRgbIrId);
MS_BOOL COMMON_ISP_IsRotMode(IspRotationType_e eRotType);
MS_BOOL COMMON_ISP_IsSameSync3aGroup(CameraChGroup_e eSync3aGroup, CommonIspChData_t *pIspChData);
MS_BOOL COMMON_ISP_IsSync3aMode(CameraChGroup_e eSync3aGroup);
MS_BOOL COMMON_ISP_IsYuv(CameraPixelFmtDomain_e ePixelFmtDomain, CommonIspChData_t *pIspChData);
void COMMON_ISP_MaskIspInput(MS_U32 uDevId, CommonIspChData_t *pIspChData, MS_U32 uIspPipe, MS_BOOL bMaskEn, MS_BOOL bShadowEn);
int COMMON_ISP_ProcFrameIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
MS_BOOL COMMON_ISP_SensorBindExist(MS_U32 nSensorID);
void COMMON_ISP_SetSensorAeNotify(u32 nVifCh, CommonIspChData_t *pIspChData);
MS_BOOL COMMON_ISP_Sync3aStatsFrameDoneProc(CommonIspChData_t *pIspChData);
void COMMON_ISP_Sync3aWdrFrameDoneProc(CommonIspChData_t *pIspChData, CommonIspProcFrameInfo_t *pIspProcFrameInfo);
void COMMON_ISP_WdrUpdate(CommonIspChData_t *pIspChData);

#endif
