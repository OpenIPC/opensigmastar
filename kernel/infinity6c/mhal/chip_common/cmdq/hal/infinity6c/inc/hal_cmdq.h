#ifndef _MHAL_CHIP_COMMON_CMDQ_HAL_INFINITY6C_INC_HAL_CMDQ_H_
#define _MHAL_CHIP_COMMON_CMDQ_HAL_INFINITY6C_INC_HAL_CMDQ_H_

#include "../../../../../include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef unsigned int halCmdqIpSupport;

struct CmdqMappingTriggerEven_s
{
    u8 eMapTrigEvnt;
    u8 nMapStr[16];
};

typedef struct CmdqMappingTriggerEven_s CmdqMappingTriggerEven_t;

struct CmdqDynamicTriggerEvent_s
{
    u32 nDyTrigCmdqId;
    u8 bDyTrigUsed;
    u8 eDyTrigEvnt;
    u16 nDyTrigBitMask;
};

typedef struct CmdqDynamicTriggerEvent_s CmdqDynamicTriggerEvent_t;

void HalCmdqSetBank(halCmdqIpSupport eIpNum, long unsigned int u32BankAddr);

void HalCmdqGetBank(halCmdqIpSupport eIpNum, u32 *pu32BankAddr);

void HalCmdqResetAll(void);

bool HalCmdqSetEngineNumber(u32 nCmdqNum);

void HalCmdqEnable(halCmdqIpSupport eIpNum);

void HalCmdqStop(halCmdqIpSupport eIpNum);

void HalCmdqReset(halCmdqIpSupport eIpNum);

bool HalCmdqSetMode(halCmdqIpSupport eIpNum, u32 ModeSel);

void HalCmdqSetStartPointer(halCmdqIpSupport eIpNum, u32 StartAddr);

void HalCmdqSetEndPointer(halCmdqIpSupport eIpNum, u32 EndAddr);

void HalCmdqSetRatio(halCmdqIpSupport eIpNum, u32 Ratio);

void HalCmdqSetTimeout(halCmdqIpSupport eIpNum, u32 nToutAmount, u32 nToutBaseAmount);

void HalCmdqResetSoftInterrupt(halCmdqIpSupport eIpNum);

void HalCmdqStart(halCmdqIpSupport eIpNum);

u32 HalCmdqReadDummyRegister(halCmdqIpSupport eIpNum);

s32 HalCmdqWriteDummyRegister(halCmdqIpSupport eIpNum, u32 DummyValue);

u32 HalCmdqErrorCommand(halCmdqIpSupport eIpNum, u32 select_bit);

void HalCmdqWritePointer(halCmdqIpSupport eIpNum, u32 Write_value);

u32 HalCmdqReadPointer(halCmdqIpSupport eIpNum);

u32 HalCmdqBuffReadPointer(halCmdqIpSupport eIpNum);

void HalCmdqReset2(halCmdqIpSupport eIpNum, bool high);

void HalCmdqSetTimer(halCmdqIpSupport eIpNum, u32 time);

u16 HalCmdqGetIsrMsk(halCmdqIpSupport eIpNum);

void HalCmdqSetIsrMsk(halCmdqIpSupport eIpNum, u32 nMakVal);

void HalCmdqSetIsrMsk2(halCmdqIpSupport eIpNum, u32 nMakVal);

u32 HalCmdqGetDummyRegisterRiuAddr(halCmdqIpSupport eIpNum);

u32 HalCmdqGetDummy2RegisterRiuAddr(halCmdqIpSupport eIpNum);

u32 HalCmdqGetCmdqRiuAddr(halCmdqIpSupport eIpNum);

bool HalCmdqReadIdleDone(halCmdqIpSupport eIpNum);

u16 HalCmdqReadIrqStatus(halCmdqIpSupport eIpNum);

u16 HalCmdqReadFinalIrqStatus(halCmdqIpSupport eIpNum);

void HalCmdqClearIrqByFlag(halCmdqIpSupport eIpNum, u16 u16IRQ);

void HalCmdqPrintAll(halCmdqIpSupport eIpNum);

u32 HalCmdqGetHWDummyRegAddr(halCmdqIpSupport eIpNum);

u32 HalCmdqGetSWDummyRegAddr(halCmdqIpSupport eIpNum);

bool HalCmdqGetRegBridge(halCmdqIpSupport eIpNum, bool bOneByteMode, u32 *nRegAddr, u16 *nRegVal);

int HalCmdqGetPhyTrigEvnt(halCmdqIpSupport eIpNum, u8 EnumTrigEvnt);

s32 HalCmdqGetBridgeGroup(MHAL_CMDQ_BridgeIP_e bridgeIp);

s32 HalCmdqReleaseTrigBus(halCmdqIpSupport eIpNum);

u8 *HalCmdqGetTrigEventStr(halCmdqIpSupport eIpNum, u32 u32TrigBit);

void HalCmdqPrintfTrigEvent(void);

int HalCmdqGetDyTrigEventUsedNum(int group);

int HalCmdqEnableRunCmdInt(halCmdqIpSupport eIpNum, bool bEn);

#endif
