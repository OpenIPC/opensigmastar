#ifndef _IMPL_ISP_HAL_COMMON_COMMON_ISP_H_
#define _IMPL_ISP_HAL_COMMON_COMMON_ISP_H_

#include "mi_common_datatype.h"
#include "../../../interface/include/isp/mhal_vpe_isp.h"
#include "mi_isp_datatype.h"
#include "../../common/hal_common/mhal_common.h"
#include "../../sys/hal_common/mhal_cmdq.h"
#include "common_isp_datatype.h"

struct MI_ISP_IMPL_ChnRes_s;
struct MI_ISP_IMPL_SubChnRes_s;

MS_BOOL CommonIspInit(MS_U32 uDevId);

MS_BOOL CommonIspDeInit(MS_U32 uDevId);

MS_BOOL COMMON_ISP_Create(struct MI_ISP_IMPL_ChnRes_s *pstCommonIspChnRes, struct MI_ISP_IMPL_SubChnRes_s *pstCommonIspSubChnRes, MI_ISP_ChannelAttr_t *pstChAttr);

MS_BOOL COMMON_ISP_Open(struct MI_ISP_IMPL_SubChnRes_s *pstCommonIspChnRes);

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

MS_BOOL COMMON_ISP_PROC_ProcessWaitDone(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const CommonIspProcWaitDoneInfo_t *pstEventInfo, MS_BOOL bEnMaskInput);

MS_S32 COMMON_ISP_PROC_ApiSet(MS_U32 uDevId, MS_U32 uChnId, MS_U32 nCtlID, MS_U32 nSize, void *pData);

MS_S32 COMMON_ISP_PROC_ApiGet(MS_U32 uDevId, MS_U32 uChnId, MS_U32 nCtlID, MS_U32 nSize, void *pData);

MS_S32 COMMON_ISP_InsideLdcConfig(MS_U32 uDevId, MS_U32 uChnId, MI_ISP_LdcAttr_t stParam);

MS_S32 COMMON_ISP_PmPreSuspend(MI_U32 uIspDevId, MI_BOOL bEnWaitProcDone);

MS_S32 COMMON_ISP_PmExitSuspend(MI_U32 uIspDevId);

MS_S32 COMMON_ISP_PmSuspend(MI_U32 uIspDevId);

MS_S32 COMMON_ISP_PmResume(MI_U32 uIspDevId);

MS_S32 COMMON_ISP_PmResumeNotify(MI_U32 uIspDevId, MS_U32 bUnmask);

MS_BOOL COMMON_ISP_DumpDebugInfo(MI_U32 uDevId);

MS_BOOL MHalVpeIspPdafConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspPdafConfig_t *pPDAFCfg);

MS_BOOL MHalVpeIspSTAConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalVpeIspSTAConfig_t *pSTACfg);

MS_BOOL MHalVpeIspHdrConfig(MS_U32 uDevId, MS_U32 uChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalVpeIspHdrConfig_t *pstHdrCfg);

MS_BOOL MHalVpeIspGetCus3AParams(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspCus3AParams_t *pstCus3AParams);

MS_BOOL MHalVpeIspGetSensorPad(MS_U32 uDevId, MS_U32 uChnId, MhalVpeIspGetSnrPadInfo_t *pSnrPadInfo, MS_U8 *pSensorPadId);

int COMMON_ISP_CmdqBuffKick(MS_U32 uDevId);

void COMMON_ISP_CmdqPreSwitchMode(MS_U32 uDevId, MHAL_CMDQ_CmdqInterface_t *pstNewCmdqHnd, CommonIspCmdqIfCb_e eIspCmdqIfCb);

#endif
