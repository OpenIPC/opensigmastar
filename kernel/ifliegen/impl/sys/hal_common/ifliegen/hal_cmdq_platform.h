#ifndef _HAL_CMDQ_PLATFORM_H_
#define _HAL_CMDQ_PLATFORM_H_


#include "cam_os_wrapper.h"
#include "hal_cmdq.h"
#include "mhal_cmdq.h"

extern u32 g_halRegCmdCtlBase[8];

extern const HAL_CMDQ_MappingTriggerEven_t g_stCmdMappingTrigEvt[14];

void HAL_CMDQ_PLATFORM_SetBank(HAL_CMDQ_IP_SUPPORT eIpNum, long unsigned int u32BankAddr);

s32 HAL_CMDQ_PLATFORM_GetBridgeGroup(MHAL_CMDQ_BridgeIP_e bridgeIp);

void HAL_CMDQ_PLATFORM_ResetXiuPipe(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_PLATFORM_WaitClkReady(HAL_CMDQ_IP_SUPPORT eIpNum, long unsigned int u32RiuBaseAddr);

void HAL_CMDQ_PLATFORM_WaitRdMiRadrReady(HAL_CMDQ_IP_SUPPORT eIpNum);

#endif
