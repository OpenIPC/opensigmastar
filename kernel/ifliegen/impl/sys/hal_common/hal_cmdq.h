#ifndef _HAL_CMDQ_H_
#define _HAL_CMDQ_H_

typedef struct HAL_CMDQ_DynamicTriggerEvent_s HAL_CMDQ_DynamicTriggerEvent_t;
typedef struct HAL_CMDQ_MappingTriggerEven_s HAL_CMDQ_MappingTriggerEven_t;

#include "cam_os_wrapper.h"

typedef unsigned int HAL_CMDQ_IP_SUPPORT;

struct HAL_CMDQ_MappingTriggerEven_s
{
    u8 eMapTrigEvnt;
    u8 nMapStr[16];
};

typedef struct HAL_CMDQ_MappingTriggerEven_s HAL_CMDQ_MappingTriggerEven_t;

struct HAL_CMDQ_DynamicTriggerEvent_s
{
    u32 nDyTrigCmdqId;
    u8 bDyTrigUsed;
    u8 eDyTrigEvnt;
    u16 nDyTrigBitMask;
};

typedef struct HAL_CMDQ_DynamicTriggerEvent_s HAL_CMDQ_DynamicTriggerEvent_t;

void HAL_CMDQ_GetBank(HAL_CMDQ_IP_SUPPORT eIpNum, u32 *pu32BankAddr);

u8 HAL_CMDQ_SetEngineNumber(u32 nCmdqNum);

void HAL_CMDQ_Enable(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_Stop(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_Reset(HAL_CMDQ_IP_SUPPORT eIpNum);

u8 HAL_CMDQ_SetMode(HAL_CMDQ_IP_SUPPORT eIpNum, u32 ModeSel);

void HAL_CMDQ_SetStartPointer(HAL_CMDQ_IP_SUPPORT eIpNum, u32 StartAddr);

void HAL_CMDQ_SetEndPointer(HAL_CMDQ_IP_SUPPORT eIpNum, u32 EndAddr);

void HAL_CMDQ_SetRatio(HAL_CMDQ_IP_SUPPORT eIpNum, u32 Ratio);

void HAL_CMDQ_SetTimeout(HAL_CMDQ_IP_SUPPORT eIpNum, u32 nToutAmount, u32 nToutBaseAmount);

void HAL_CMDQ_ResetSoftInterrupt(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_Start(HAL_CMDQ_IP_SUPPORT eIpNum);

u32 HAL_CMDQ_ReadDummyRegister(HAL_CMDQ_IP_SUPPORT eIpNum);

s32 HAL_CMDQ_WriteDummyRegister(HAL_CMDQ_IP_SUPPORT eIpNum, u32 DummyValue);

u32 HAL_CMDQ_ErrorCommand(HAL_CMDQ_IP_SUPPORT eIpNum, u32 select_bit);

void HAL_CMDQ_WritePointer(HAL_CMDQ_IP_SUPPORT eIpNum, u32 Write_value);

u32 HAL_CMDQ_ReadPointer(HAL_CMDQ_IP_SUPPORT eIpNum);

u32 HAL_CMDQ_BuffReadPointer(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_Reset2(HAL_CMDQ_IP_SUPPORT eIpNum, u8 high);

void HAL_CMDQ_SetTimer(HAL_CMDQ_IP_SUPPORT eIpNum, u32 time);

u16 HAL_CMDQ_GetIsrMsk(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_SetIsrMsk(HAL_CMDQ_IP_SUPPORT eIpNum, u32 nMakVal);

void HAL_CMDQ_SetIsrMsk2(HAL_CMDQ_IP_SUPPORT eIpNum, u32 nMakVal);

u32 HAL_CMDQ_GetDummyRegisterRiuAddr(HAL_CMDQ_IP_SUPPORT eIpNum);

u32 HAL_CMDQ_GetDummy2RegisterRiuAddr(HAL_CMDQ_IP_SUPPORT eIpNum);

u32 HAL_CMDQ_GetCmdqRiuAddr(HAL_CMDQ_IP_SUPPORT eIpNum);

u8 HAL_CMDQ_ReadIdleDone(HAL_CMDQ_IP_SUPPORT eIpNum);

s32 HAL_CMDQ_EnableIdleNotify(HAL_CMDQ_IP_SUPPORT eIpNum, u8 enable);

s32 HAL_CMDQ_ByIdClrGroupIrq2(HAL_CMDQ_IP_SUPPORT eIpNum);

u32 HAL_CMDQ_ReadIrqStatus(HAL_CMDQ_IP_SUPPORT eIpNum);

u32 HAL_CMDQ_ReadFinalIrqStatus(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_ClearIrqByFlag(HAL_CMDQ_IP_SUPPORT eIpNum, u16 u16IRQ);

u32 HAL_CMDQ_GetHWDummyRegAddr(HAL_CMDQ_IP_SUPPORT eIpNum);

u32 HAL_CMDQ_GetSWDummyRegAddr(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_SetWeight(HAL_CMDQ_IP_SUPPORT eIpNum, u32 nWeight);

int HAL_CMDQ_GetPhyTrigEvnt(HAL_CMDQ_IP_SUPPORT eIpNum, u8 EnumTrigEvnt);

s32 HAL_CMDQ_ReleaseTrigBus(HAL_CMDQ_IP_SUPPORT eIpNum);

u8 *HAL_CMDQ_GetTrigEventStr(HAL_CMDQ_IP_SUPPORT eIpNum, u32 u32TrigBit);

int HAL_CMDQ_EnableRunCmdInt(HAL_CMDQ_IP_SUPPORT eIpNum, u8 bEn);

s32 HAL_CMDQ_SetImiMode(HAL_CMDQ_IP_SUPPORT eIpNum, u8 bEn);

void HAL_CMDQ_EnablePtsCounter(HAL_CMDQ_IP_SUPPORT eIpNum);

u32 HAL_CMDQ_GetFrameIdxRegisterRiuAddr(HAL_CMDQ_IP_SUPPORT eIpNum);

void HAL_CMDQ_ResetPtsFifo(HAL_CMDQ_IP_SUPPORT eIpNum);

#endif
