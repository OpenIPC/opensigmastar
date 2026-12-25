#ifndef _IMPL_ISP_HAL_COMMON_COMMON_ISP_H_
#define _IMPL_ISP_HAL_COMMON_COMMON_ISP_H_

#include "../../../interface/include/isp/mhal_vpe_isp.h"
#include "../../common/hal_common/mhal_common.h"
#include "../../sys/hal_common/mhal_cmdq.h"
#include "../mi_isp_impl_datatype.h"
#include "common_isp_datatype.h"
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

#endif
