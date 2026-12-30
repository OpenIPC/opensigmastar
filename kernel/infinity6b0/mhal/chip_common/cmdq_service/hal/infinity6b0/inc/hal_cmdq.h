#ifndef _MHAL_CHIP_COMMON_CMDQ_SERVICE_HAL_INFINITY6B0_INC_HAL_CMDQ_H_
#define _MHAL_CHIP_COMMON_CMDQ_SERVICE_HAL_INFINITY6B0_INC_HAL_CMDQ_H_

#include <linux/types.h>

typedef unsigned int HALCmdqIPSupport_e;

typedef struct
{
    unsigned char eTrigEvnt;
    short unsigned int nBitMask;
    unsigned char u8Str[16];
} CMDQTriggerEvent_t;

typedef enum
{
    HAL_CMDQ_INTATR_SINGLE = 0,
    HAL_CMDQ_INTATR_SEPERATE = 1,
    HAL_CMDQ_INTATR_MAX = 2,
} HAL_CMDQ_INT_ATR_e;

void HAL_CMDQ_SetBank(HALCmdqIPSupport_e eIpNum, unsigned int u32BankAddr);

void HAL_CMDQ_Reset_All(void);

bool HAL_CMDQ_Set_Engine_Number(unsigned int nCmdqNum);

void HAL_CMDQ_Enable(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Stop(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Reset(HALCmdqIPSupport_e eIpNum);

bool HAL_CMDQ_Set_Mode(HALCmdqIPSupport_e eIpNum, unsigned int ModeSel);

void HAL_CMDQ_Set_Start_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int StartAddr);

void HAL_CMDQ_Set_End_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int EndAddr);

void HAL_CMDQ_Set_Ratio(HALCmdqIPSupport_e eIpNum, unsigned int Ratio);

void HAL_CMDQ_Reset_Soft_Interrupt(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Start(HALCmdqIPSupport_e eIpNum);

unsigned int HAL_CMDQ_Read_Dummy_Register(HALCmdqIPSupport_e eIpNum);

int HAL_CMDQ_Write_Dummy_Register(HALCmdqIPSupport_e eIpNum, unsigned int DummyValue);

void HAL_CMDQ_Set_MIU_SELECT(HALCmdqIPSupport_e eIpNum, unsigned int miu_select);

unsigned int HAL_CMDQ_Error_Command(HALCmdqIPSupport_e eIpNum, unsigned int select_bit);

void HAL_CMDQ_Write_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int Write_value);

unsigned int HAL_CMDQ_Read_Pointer(HALCmdqIPSupport_e eIpNum);

unsigned int HAL_CMDQ_Buff_Read_Pointer(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Reset2(HALCmdqIPSupport_e eIpNum, bool high);

void HAL_CMDQ_Set_Timer(HALCmdqIPSupport_e eIpNum, unsigned int time);

short unsigned int HAL_CMDQ_GetISRMSK(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_SetISRMSK(HALCmdqIPSupport_e eIpNum, unsigned int nMakVal);

unsigned int HAL_CMDQ_Get_Dummy_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);

unsigned int HAL_CMDQ_Get_Dummy2_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);

unsigned int HAL_CMDQ_Get_Cmdq_RiuAddr(HALCmdqIPSupport_e eIpNum);

bool HAL_CMDQ_Read_Idle_Done(HALCmdqIPSupport_e eIpNum);

short unsigned int HAL_CMDQ_Read_Irq_Status(HALCmdqIPSupport_e eIpNum);

short unsigned int HAL_CMDQ_Read_FinalIrq_Status(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Clear_IRQByFlag(HALCmdqIPSupport_e eIpNum, short unsigned int u16IRQ);

void HAL_CMDQ_Print_All(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_Clear_TiggerBusIrq(HALCmdqIPSupport_e eIpNum, short unsigned int nClrVal);

unsigned int HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);

int HAL_CMDQ_Clear_HwDummy_Register(HALCmdqIPSupport_e eIpNum);

unsigned int HAL_CMDQ_GetHWDummyRegAddr(HALCmdqIPSupport_e eIpNum);

void HAL_CMDQ_SetWeight(HALCmdqIPSupport_e eIpNum, unsigned int nWeight);

bool HAL_CMDQ_Get_Reg_Bridge(HALCmdqIPSupport_e eIpNum, bool bOneByteMode, unsigned int *nRegAddr, short unsigned int *nRegVal);

int HAL_CMDQ_Get_Phy_TrigEvnt(HALCmdqIPSupport_e eIpNum, unsigned char EnumTrigEvnt);

HAL_CMDQ_INT_ATR_e HAL_Linux_CMDQ_GetIntAtr(void);

unsigned char *HAL_CMDQ_GetTrigEventStr(unsigned int u32TrigBit);

#endif
