#ifndef _IMPL_SYS_HAL_COMMON_HAL_CMDQ_H_
#define _IMPL_SYS_HAL_COMMON_HAL_CMDQ_H_

#include "cam_os_wrapper.h"
#include "hal_cmdq_reg.h"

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

#define HAL_CMDQ_IP_MAX       4
#define HAL_CMDQ_IP_PER_GROUP 4
#define HAL_CMDQ_GROUP_MAX    1
#define HAL_CMDQ_TRIG_BUS_MAX 16
#define HAL_CMDQ_TRIG_EVT_MAX 11

#define REG32_W(reg, value)             \
    do                                  \
    {                                   \
        (reg)->H = ((value) >> 16);     \
        (reg)->L = ((value) & 0xFFFF);  \
    } while (0)

extern u32 g_halRegCmdCtlBase[HAL_CMDQ_IP_MAX];

extern unsigned int g_noJumpTimeout;

extern const CmdqMappingTriggerEven_t g_stCmdMappingTrigEvt[HAL_CMDQ_TRIG_EVT_MAX];

u32 CmdqReg32R(Reg32_t *reg);

void Hal_cmdq_GetBank(halCmdqIpSupport eIpNum, u32 *pu32BankAddr);

u8 Hal_cmdq_SetEngineNumber(u32 nCmdqNum);

u8 Hal_cmdq_GetEngineNumber(void);

void Hal_cmdq_Enable(halCmdqIpSupport eIpNum);

void Hal_cmdq_Stop(halCmdqIpSupport eIpNum);

void Hal_cmdq_Reset(halCmdqIpSupport eIpNum);

u8 Hal_cmdq_SetMode(halCmdqIpSupport eIpNum, u32 ModeSel);

void Hal_cmdq_SetStartPointer(halCmdqIpSupport eIpNum, u32 StartAddr);

void Hal_cmdq_SetEndPointer(halCmdqIpSupport eIpNum, u32 EndAddr);

void Hal_cmdq_SetRatio(halCmdqIpSupport eIpNum, u32 Ratio);

void Hal_cmdq_SetTimeout(halCmdqIpSupport eIpNum, u32 nToutAmount, u32 nToutBaseAmount);

void Hal_cmdq_ResetSoftInterrupt(halCmdqIpSupport eIpNum);

void Hal_cmdq_Start(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_ReadDummyRegister(halCmdqIpSupport eIpNum);

s32 Hal_cmdq_WriteDummyRegister(halCmdqIpSupport eIpNum, u32 DummyValue);

u32 Hal_cmdq_ErrorCommand(halCmdqIpSupport eIpNum, u32 select_bit);

void Hal_cmdq_WritePointer(halCmdqIpSupport eIpNum, u32 Write_value);

u32 Hal_cmdq_ReadPointer(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_BuffReadPointer(halCmdqIpSupport eIpNum);

void Hal_cmdq_Reset2(halCmdqIpSupport eIpNum, u8 high);

void Hal_cmdq_SetTimer(halCmdqIpSupport eIpNum, u32 time);

u16 Hal_cmdq_GetIsrMsk(halCmdqIpSupport eIpNum);

void Hal_cmdq_SetIsrMsk(halCmdqIpSupport eIpNum, u32 nMakVal);

void Hal_cmdq_SetIsrMsk2(halCmdqIpSupport eIpNum, u32 nMakVal);

u32 Hal_cmdq_GetDummyRegisterRiuAddr(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_GetDummy2RegisterRiuAddr(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_GetCmdqRiuAddr(halCmdqIpSupport eIpNum);

u8 Hal_cmdq_ReadIdleDone(halCmdqIpSupport eIpNum);

s32 Hal_cmdq_EnableIdleNotify(halCmdqIpSupport eIpNum, u8 enable);

s32 Hal_cmdq_ByIdClrGroupIrq2(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_ReadIrqStatus(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_ReadFinalIrqStatus(halCmdqIpSupport eIpNum);

void Hal_cmdq_ClearIrqByFlag(halCmdqIpSupport eIpNum, u16 u16IRQ);

u32 Hal_cmdq_GetHWDummyRegAddr(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_GetSWDummyRegAddr(halCmdqIpSupport eIpNum);

void Hal_cmdq_SetWeight(halCmdqIpSupport eIpNum, u32 nWeight);

u8 Hal_cmdq_GetRegBridge(halCmdqIpSupport eIpNum, u8 bOneByteMode, u32 *nRegAddr, u16 *nRegVal);

int Hal_cmdq_GetPhyTrigEvnt(halCmdqIpSupport eIpNum, u8 EnumTrigEvnt);

s32 Hal_cmdq_ReleaseTrigBus(halCmdqIpSupport eIpNum);

int Hal_cmdq_GetDyTrigEventUsedNum(int group);

u8 *Hal_cmdq_GetTrigEventStr(halCmdqIpSupport eIpNum, u32 u32TrigBit);

int Hal_cmdq_EnableRunCmdInt(halCmdqIpSupport eIpNum, u8 bEn);

s32 Hal_cmdq_SetImiMode(halCmdqIpSupport eIpNum, u8 bEn);

void Hal_cmdq_ResetPtsFifo(halCmdqIpSupport eIpNum);

void Hal_cmdq_EnablePtsCounter(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_GetPtsCounterVal(halCmdqIpSupport eIpNum);

s32 Hal_cmdq_GetPtsFifoItem(halCmdqIpSupport eIpNum, u32 *pu32Pts, u8 *pu8FrameIdx);

s32 Hal_cmdq_PopPtsFifoItem(halCmdqIpSupport eIpNum);

u32 Hal_cmdq_GetFrameIdxRegisterRiuAddr(halCmdqIpSupport eIpNum);

#endif
