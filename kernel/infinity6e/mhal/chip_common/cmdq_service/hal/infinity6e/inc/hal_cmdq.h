#ifndef _CHIP_COMMON_CMDQ_SERVICE_HAL_INFINITY6E_INC_HAL_CMDQ_H_
#define _CHIP_COMMON_CMDQ_SERVICE_HAL_INFINITY6E_INC_HAL_CMDQ_H_

#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef unsigned int HALCmdqIPSupport_e;

typedef struct
{
    u8 eTrigEvnt;
    u16 nBitMask;
    u8 u8Str[16];
} CMDQTriggerEvent_t;

typedef enum
{
    HAL_CMDQ_INTATR_SINGLE = 0,
    HAL_CMDQ_INTATR_SEPERATE = 1,
    HAL_CMDQ_INTATR_MAX = 2,
} HAL_CMDQ_INT_ATR_e;

void HAL_CMDQ_SetBank(HALCmdqIPSupport_e eIpNum, u32 u32BankAddr);

void HAL_CMDQ_Reset_All(void);

bool HAL_CMDQ_Set_Engine_Number(u32 nCmdqNum);

void HAL_CMDQ_Enable(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Stop(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Reset(HALCmdqIPSupport_e eIpNum);

bool HAL_CMDQ_Set_Mode(HALCmdqIPSupport_e eIpNum, u32 ModeSel);

void HAL_CMDQ_Set_Start_Pointer(HALCmdqIPSupport_e eIpNum, u32 StartAddr);

void HAL_CMDQ_Set_End_Pointer(HALCmdqIPSupport_e eIpNum, u32 EndAddr);

void HAL_CMDQ_Set_Ratio(HALCmdqIPSupport_e eIpNum, u32 Ratio);

void HAL_CMDQ_Reset_Soft_Interrupt(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Start(HALCmdqIPSupport_e eIpNum);

u32 HAL_CMDQ_Read_Dummy_Register(HALCmdqIPSupport_e eIpNum);

s32 HAL_CMDQ_Write_Dummy_Register(HALCmdqIPSupport_e eIpNum, u32 DummyValue);

void HAL_CMDQ_Set_MIU_SELECT(HALCmdqIPSupport_e eIpNum, u32 miu_select);

u32 HAL_CMDQ_Error_Command(HALCmdqIPSupport_e eIpNum, u32 select_bit);

void HAL_CMDQ_Write_Pointer(HALCmdqIPSupport_e eIpNum, u32 Write_value);

u32 HAL_CMDQ_Read_Pointer(HALCmdqIPSupport_e eIpNum);

u32 HAL_CMDQ_Buff_Read_Pointer(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Reset2(HALCmdqIPSupport_e eIpNum, bool high);

void HAL_CMDQ_Set_Timer(HALCmdqIPSupport_e eIpNum, u32 time);

u16 HAL_CMDQ_GetISRMSK(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_SetISRMSK(HALCmdqIPSupport_e eIpNum, u32 nMakVal);

u32 HAL_CMDQ_Get_Dummy_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);

u32 HAL_CMDQ_Get_Dummy2_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);

u32 HAL_CMDQ_Get_Cmdq_RiuAddr(HALCmdqIPSupport_e eIpNum);

bool HAL_CMDQ_Read_Idle_Done(HALCmdqIPSupport_e eIpNum);

u16 HAL_CMDQ_Read_Irq_Status(HALCmdqIPSupport_e eIpNum);

u16 HAL_CMDQ_Read_FinalIrq_Status(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Clear_IRQByFlag(HALCmdqIPSupport_e eIpNum, u16 u16IRQ);

void HAL_CMDQ_Print_All(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Clear_TiggerBusIrq(HALCmdqIPSupport_e eIpNum, u16 nClrVal);

u32 HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);

s32 HAL_CMDQ_Clear_HwDummy_Register(HALCmdqIPSupport_e eIpNum);

u32 HAL_CMDQ_GetHWDummyRegAddr(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_SetWeight(HALCmdqIPSupport_e eIpNum, u32 nWeight);

bool HAL_CMDQ_Get_Reg_Bridge(HALCmdqIPSupport_e eIpNum, bool bOneByteMode, u32 *nRegAddr, u16 *nRegVal);

int HAL_CMDQ_Get_Phy_TrigEvnt(HALCmdqIPSupport_e eIpNum, u8 EnumTrigEvnt);

HAL_CMDQ_INT_ATR_e HAL_Linux_CMDQ_GetIntAtr(void);

u8 *HAL_CMDQ_GetTrigEventStr(u32 u32TrigBit);

#endif
