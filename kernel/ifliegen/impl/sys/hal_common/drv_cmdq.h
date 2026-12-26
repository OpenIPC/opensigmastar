#ifndef _DRV_CMDQ_H_
#define _DRV_CMDQ_H_

#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"

MHAL_CMDQ_EarlyRunStatus_e DRV_CMDQ_GetEarlyRunStatus(MS_S32 nCmdqId);

MS_S32 DRV_CMDQ_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);

MS_S32 DRV_CMDQ_DirectModeEarlyRunStop(MS_S32 nCmdqId);

MS_U32 DRV_CMDQ_GetCmdqHWNumber(void);

MS_S32 DRV_CMDQ_GetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp);

MS_S32 DRV_CMDQ_GetFreeId(void);

MS_S32 DRV_CMDQ_GetSpecificId(MS_S32 nCmdqId);

void DRV_CMDQ_ReleaseId(MS_S32 nCmdqId);

MS_S32 DRV_CMDQ_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);

MS_S32 DRV_CMDQ_DeinitCmdqMmapInfo(void);

MHAL_CMDQ_CmdqInterface_t *DRV_CMDQ_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp, MS_BOOL bForceRIU);

MHAL_CMDQ_CmdqInterface_t *DRV_CMDQ_CreateMemoryScriptCmdq(MHAL_CMDQ_BufDescript_t *pCmdqBufDesp);

MS_S32 DRV_CMDQ_DestoryMemoryScriptCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf);

MS_S32 DRV_CMDQ_GetMemCmdqBufAddr(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf, ss_miu_addr_t *pStartAddr);

MHAL_CMDQ_CmdqInterface_t *DRV_CMDQ_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU);

void DRV_CMDQ_ReleaseSysCmdqService(MS_S32 nCmdqId);

void DRV_CMDQ_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId);

MS_S32 DRV_CMDQ_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *pBufVir, ss_miu_addr_t nBufMiu, MS_U32 u32CmdNum, MS_S32 nSlaveCmdqId);

MS_S32 DRV_CMDQ_HostAddWaitSlaveIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_S32 nSlaveCmdqId);

MS_S32 DRV_CMDQ_EnableRunCmdInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable);

MS_S32 DRV_CMDQ_WriteRegCmdqMaskWithInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MHAL_CMDQ_RunCmdIntSel_e eIntSel);

MS_S32 DRV_CMDQ_SetImiMode(MS_S32 nCmdqId, MS_BOOL bEnable);

MS_S32 DRV_CMDQ_Suspend(void);

MS_S32 DRV_CMDQ_Resume(void);

s32 DRV_CMDQ_SetTimeoutByPriv(void *pPriv, u32 nTimeNs);
void DRV_CMDQ_LockBuf(MS_BOOL bLock);

void DRV_CMDQ_AnalysisCrashCommand(void *pPriv, u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit, u32 command_15_0_bit, void *pSeqPrintfDump);

MS_S32 DRV_CMDQ_SetPtsFrameIdx(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U8 u8FrameIdx);

u32 HAL_CMDQ_GetPtsCounterVal(HAL_CMDQ_IP_SUPPORT eIpNum);

s32 HAL_CMDQ_GetPtsFifoItem(HAL_CMDQ_IP_SUPPORT eIpNum, u32 *pu32Pts, u8 *pu8FrameIdx);

s32 HAL_CMDQ_PopPtsFifoItem(HAL_CMDQ_IP_SUPPORT eIpNum);

#endif
