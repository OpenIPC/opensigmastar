#ifndef _IMPL_SYS_HAL_COMMON_IFADO_HAL_CMDQ_PLATFORM_H_
#define _IMPL_SYS_HAL_COMMON_IFADO_HAL_CMDQ_PLATFORM_H_

#include "../hal_cmdq.h"
#include "../mhal_cmdq.h"
#include "cam_os_wrapper.h"

void Hal_cmdq_SetBank(halCmdqIpSupport eIpNum, long unsigned int u32BankAddr);

s32 Hal_cmdq_GetBridgeGroup(MHAL_CMDQ_BridgeIP_e bridgeIp);

void Hal_cmdq_ResetXiuPipe(halCmdqIpSupport eIpNum);

#endif
