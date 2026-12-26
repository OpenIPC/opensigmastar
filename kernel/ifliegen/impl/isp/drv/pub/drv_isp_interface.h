#ifndef _DRV_ISP_INTERFACE_H_
#define _DRV_ISP_INTERFACE_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;

#include "cam_os_wrapper.h"
#include "drv_types.h"
#include "isp_sys_common.h"
#include "isp_sys_datatype.h"
#include <asm-generic/int-ll64.h>

int DRV_ISP_InitModule(void);

int DRV_ISP_DeinitModule(void);

int DRV_ISP_InitDevice(u32 dev, ISP_MemAllocator_t memAlloc, void *miHnd);

int DRV_ISP_DeInitDevice(u32 dev);

int DRV_ISP_CreateInstance(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg);

int DRV_ISP_DestroyInstance(u32 dev, u32 chn);

void DRV_ISP_NotifyVifStates(u32 dev, u32 chn, bool vifEnable);

int DRV_ISP_ConfigChannel(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg);

int DRV_ISP_ResetChannel(u32 dev, u32 chn);

int DRV_ISP_ProcessChannel(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_SwitchChannelEnd(u32 dev, u32 chn);

int DRV_ISP_SwitchChannelDone(u32 dev, u32 chn);

int DRV_ISP_SwitchChannelFinal(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg);

int DRV_ISP_ProcessInDma(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, ISP_InBufConfig_t *pInBufCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_ProcessOutDma(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, ISP_OutConfig_t *pOutCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_ConfigAcktie(u32 dev, u32 chn, u32 mask, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_ProcessWaitDone(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_ProcessWaitDoneEx(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo, int passId);

int DRV_ISP_ApiSet(u32 dev, u32 chn, u32 ctrlId, u32 size, void *pData);

int DRV_ISP_ApiGet(u32 dev, u32 chn, u32 ctrlId, u32 size, void *pData);

int DRV_ISP_ModuleGetIrqNum(u32 dev);

ISP_IrqStatus_e DRV_ISP_Isr(u32 dev, ISP_IrqMode_e mode);

int DRV_ISP_GetHwCapability(u32 dev, ISP_HwCapability_t *pCap);

u32 DRV_ISP_CmdqGetBufferSizePerFrame(u32 *buf, u32 num);

int DRV_ISP_GetInfoString(u32 dev, u32 chn, u32 frameNum, u32 poc, u32 bitrate, u32 br1s, u32 ttff, char *str);

int DRV_ISP_ClkOnOff(u32 dev, u8 enable);

void DRV_ISP_ClkSetPreClkRate(u32 dev, u32 clkRate);

int DRV_ISP_PmPreSuspend(u32 dev);

int DRV_ISP_PmExitSuspend(u32 dev);

int DRV_ISP_PmSuspend(u32 dev);

int DRV_ISP_PmResume(u32 dev);

int DRV_ISP_PmResumeNotify(u32 dev);

int DRV_ISP_SwitchSegFe(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_SwitchSegIpu(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_SwitchSegBe(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_SwitchSegFeDone(u32 dev, u32 chn);

int DRV_ISP_SwitchSegIpuDone(u32 dev, u32 chn);

int DRV_ISP_SwitchSegBeDone(u32 dev, u32 chn);

int DRV_ISP_ProcessSegFeWaitDone(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_ProcessSegIpuWaitDone(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_ProcessSegBeWaitDone(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_GetModParaInfoCus3aParam(u32 dev, u32 chn, ISP_ModParaInfoCus3aParam_t *pParam);

int DRV_ISP_Sync3aGetFreeGroup(u32 type, u32 *pGroupId);

int DRV_ISP_Sync3aGroupInit(void);

int DRV_ISP_Sync3aGroupDeinit(void);

int DRV_ISP_Sync3aGetMasterChId(u32 group, u32 *chId);

int DRV_ISP_GetMotionMapSize(u32 dev, u32 chn, u32 *motionMapBufSize);

#endif
