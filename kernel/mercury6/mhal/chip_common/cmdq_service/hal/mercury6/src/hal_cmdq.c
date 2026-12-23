#include "cam_os_wrapper.h"
#include "../inc/hal_cmdq_dbg.h"
#include "../inc/hal_cmdq_reg.h"
#include "../inc/hal_cmdq.h"
#include "../../../../../include/common/mhal_cmdq.h"

#define CMDQ_DBG_LVL_CMD        0x1
#define CMDQ_DBG_LVL_BUF        0x2
#define CMDQ_DBG_LVL_IRQ        0x4

#define HAL_CMDQ_IP_MAX         8

#define HAL_CMDQ_DBG(lvl, fmt, args...) \
    do { if (gCmdqDbgLvl & (lvl)) CamOsPrintf(fmt, ##args); } while (0)

#define _CMDQ_REG32_W(reg, value) \
    do { (reg)->H = ((value) >> 16); (reg)->L = ((value) & 0x0000FFFF); } while (0)

#define CMDQ_RIU_REG16(base, addr)  (*(volatile u16 *)((base) + (addr)))
#define CMDQ_RIU_REG32(base, addr)  (*(volatile u32 *)((base) + (addr)))

inline u32 _CMDQ_REG32_R(REG32 *reg);
void HAL_CMDQ_SetBank(HALCmdqIPSupport_e eIpNum, u32 u32BankAddr);
void HAL_CMDQ_Enable(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Enable_TriggerBusSample(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Stop(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset_All(void);
bool HAL_CMDQ_Set_Engine_Number(u32 nCmdqNum);
u8 HAL_CMDQ_Get_Engine_Number(void);
bool HAL_CMDQ_Set_Mode(HALCmdqIPSupport_e eIpNum, u32 ModeSel);
void HAL_CMDQ_Set_Start_Pointer(HALCmdqIPSupport_e eIpNum, u32 StartAddr);
void HAL_CMDQ_Set_End_Pointer(HALCmdqIPSupport_e eIpNum, u32 EndAddr);
void HAL_CMDQ_Set_Offset_Pointer(HALCmdqIPSupport_e eIpNum, u32 OffsetAddr);
void HAL_CMDQ_Set_Timer(HALCmdqIPSupport_e eIpNum, u32 time);
void HAL_CMDQ_Set_Ratio(HALCmdqIPSupport_e eIpNum, u32 Ratio);
void HAL_CMDQ_SetISRMSK(HALCmdqIPSupport_e eIpNum, u32 nMakVal);
u16 HAL_CMDQ_GetISRMSK(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset_Soft_Interrupt(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset_Start_Pointer_bit(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Read_Soft_Interrupt(HALCmdqIPSupport_e eIpNum);
bool HAL_CMDQ_Read_Idle_Done(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Clear_IRQByFlag(HALCmdqIPSupport_e eIpNum, u16 u16IRQ);
u16 HAL_CMDQ_Read_Irq_Status(HALCmdqIPSupport_e eIpNum);
u16 HAL_CMDQ_Read_FinalIrq_Status(HALCmdqIPSupport_e eIpNum);
bool HAL_CMDQ_Read_Dec_Done(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Start(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Print_All(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_Read_Dummy_Register(HALCmdqIPSupport_e eIpNum);
s32 HAL_CMDQ_Write_Dummy_Register(HALCmdqIPSupport_e eIpNum, u32 DummyValue);
s32 HAL_CMDQ_Clear_HwDummy_Register(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Set_MIU_SELECT(HALCmdqIPSupport_e eIpNum, u32 miu_select);
u32 HAL_CMDQ_Read_Start_Pointer(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_Read_End_Pointer(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_Get_Dummy_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_Get_Dummy2_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_Get_Cmdq_RiuAddr(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Write_Dummy_Register_release_polling(HALCmdqIPSupport_e eIpNum, u32 Write_bit);
u32 HAL_CMDQ_Error_Command(HALCmdqIPSupport_e eIpNum, u32 select_bit);
void HAL_CMDQ_Write_Pointer(HALCmdqIPSupport_e eIpNum, u32 Write_value);
u32 HAL_CMDQ_Read_Pointer(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_Buff_Read_Pointer(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_Get_Write_Pointer(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Trigger_Wait(HALCmdqIPSupport_e eIpNum, u32 sigbits);
void HAL_CMDQ_Skip_Commands(HALCmdqIPSupport_e eIpNum, u32 skipbits);
void HAL_CMDQ_Clear_TiggerBusIrq(HALCmdqIPSupport_e eIpNum, u16 nClrVal);
u16 HAL_CMDQ_Read_TiggerBusFinalIrq(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset2(HALCmdqIPSupport_e eIpNum, bool high);
u32 HAL_CMDQ_Read_Misc_Status(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Set_Debug_Step_Mode(HALCmdqIPSupport_e eIpNum, bool on);
u32 HAL_CMDQ_Get_Debug_Step_Mode(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Debug_One_Step(HALCmdqIPSupport_e eIpNum);
u32 HAL_CMDQ_GetHWDummyRegAddr(HALCmdqIPSupport_e eIpNum);
bool HAL_CMDQ_Get_Reg_Bridge(HALCmdqIPSupport_e eIpNum, bool bOneByteMode, u32 *nRegAddr, u16 *nRegVal);
void HAL_CMDQ_SetWeight(HALCmdqIPSupport_e eIpNum, u32 nWeight);
int HAL_CMDQ_Get_Phy_TrigEvnt(HALCmdqIPSupport_e eIpNum, u8 EnumTrigEvnt);
u16 HAL_CMDQ_GetTimeout_Mask(void);
HAL_CMDQ_INT_ATR_e HAL_RTK_CMDQ_GetIntAtr(void);
HAL_CMDQ_INT_ATR_e HAL_Linux_CMDQ_GetIntAtr(void);
u8 *HAL_CMDQ_GetTrigEventStr(u32 u32TrigBit);

u32 gHalRegCmdCtlBase[8] =
{
    0x112000, 0x112300, 0x112400, 0x112500, 0x112600, 0x112700, 0x112800, 0x112900
};

const CMDQTriggerEvent_t gstCmd0TrigEvt[16] =
{
    {E_MHAL_CMDQEVE_ISP_TRIG,   0x0001, "ISP_TRIG"},
    {E_MHAL_CMDQEVE_ISPVSYNC,   0x0002, "ISP_VSYNC"},
    {E_MHAL_CMDQEVE_DISP0_INT,  0x0004, "DISP0_INT"},
    {E_MHAL_CMDQEVE_DISP1_INT,  0x0008, "DISP1_INT"},
    {E_MHAL_CMDQEVE_DMA_DONE,   0x0010, "DMA_DONE"},
    {E_MHAL_CMDQEVE_JPE_TRIG,   0x0020, "JPE_TRIG"},
    {E_MHAL_CMDQEVE_IVE_CMDQ,   0x0040, "IVE_TRIG"},
    {E_MHAL_CMDQEVE_BDMA_TRIG,  0x0080, "BDMA_TRIG"},
    {E_MHAL_CMDQEVE_CODEC_INT,  0x0100, "CODEC_INT"},
    {E_MHAL_CMDQEVE_DUMMY09,    0x0200, "DUMMY09"},
    {E_MHAL_CMDQEVE_WDMA0_DONE, 0x0400, "WDMA0_DONE"},
    {E_MHAL_CMDQEVE_WDMA1_DONE, 0x0800, "WDMA1_DONE"},
    {E_MHAL_CMDQEVE_WDMA2_DONE, 0x1000, "WDMA2_DONE"},
    {E_MHAL_CMDQEVE_WDMA3_DONE, 0x2000, "WDMA3_DONE"},
    {E_MHAL_CMDQEVE_LDC_TRIG,   0x4000, "LDC_TRIG"},
    {E_MHAL_CMDQEVE_DUMMY15,    0x8000, "DUMMY15"},
};

static u32 _gu32RiuBase[8];

REG_CMDQCtrl *_CMDQCtrl[8];

inline u32 _CMDQ_REG32_R(REG32 *reg)
{
    u32 value;

    value = (reg)->H << 16;
    value |= (reg)->L;

    return value;
}

void HAL_CMDQ_SetBank(HALCmdqIPSupport_e eIpNum, u32 u32BankAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _gu32RiuBase[eIpNum] = u32BankAddr;
    _CMDQCtrl[eIpNum] = (REG_CMDQCtrl *)(u32BankAddr + (gHalRegCmdCtlBase[eIpNum] << 1));
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, " first cmdq ip(%d) is 0x%08x-0x%x\n", eIpNum, (u32)_CMDQCtrl[eIpNum],
                 CMDQ_RIU_REG32(u32BankAddr, 0x247204));

    CMDQ_RIU_REG16(_gu32RiuBase[eIpNum], 0x20025C) |= 0x1;

    CMDQ_RIU_REG16(_gu32RiuBase[eIpNum], 0x24025C) |= 0x1;

    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "cmdq ip(%d) is 0x%08x-0x%x\n", eIpNum, (u32)_CMDQCtrl[eIpNum],
                 CMDQ_RIU_REG32(_gu32RiuBase[eIpNum], 0x247204));
}

void HAL_CMDQ_Enable(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Enable) | 0x00010000);
    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode) | 0x190D0000);
    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Mask_Setting, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Mask_Setting) | 0x80);

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Tout_Base_Amount, 0xFF070000);
}

void HAL_CMDQ_Enable_TriggerBusSample(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig) | 0x00040000);
}

void HAL_CMDQ_Stop(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Enable) & ~0x00010000);
}

void HAL_CMDQ_Reset(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu) & ~0x00010000);

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu) | 0x00010000);
}

void HAL_CMDQ_Reset_All(void)
{
    _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Enable) & ~0x100);
    _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Enable) | 0x100);
}

bool HAL_CMDQ_Set_Engine_Number(u32 nCmdqNum)
{
    if (nCmdqNum > HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMDQ engine number error(%d)\n", __FUNCTION__, nCmdqNum);
        return false;
    }

    if (HAL_CMDQ_Get_Engine_Number() < HAL_CMDQ_IP_MAX)
    {
        _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Enable) | 0x2);
        _CMDQ_REG32_W(&_CMDQCtrl[4]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[4]->CMDQ_Enable) | 0x2);

        _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Length_ReadMode,
                      _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Length_ReadMode) | 0x090D0000);
        _CMDQ_REG32_W(&_CMDQCtrl[4]->CMDQ_Length_ReadMode,
                      _CMDQ_REG32_R(&_CMDQCtrl[4]->CMDQ_Length_ReadMode) | 0x090D0000);
    }

    return true;
}

u8 HAL_CMDQ_Get_Engine_Number(void)
{
    return (_CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Enable) & 0x3) + (_CMDQ_REG32_R(&_CMDQCtrl[4]->CMDQ_Enable) & 0x3);
}

bool HAL_CMDQ_Set_Mode(HALCmdqIPSupport_e eIpNum, u32 ModeSel)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        goto fail;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) & ~0x6);

    if (ModeSel == 1)
    {
        HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "[CMDQ%d] Direct mode\n", eIpNum);
        _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x0);
    }
    else if (ModeSel == 0)
    {
        HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "[CMDQ%d] Increment mode\n", eIpNum);
        _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x2);
    }
    else if (ModeSel == 4)
    {
        HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "[CMDQ%d] Ring buffer mode\n", eIpNum);
        _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x4);
    }
    else
    {
        CamOsPrintf("\033[35mHAL_CMDQ_Set_Mode ERROR!! Unknown mode, ModeSel = %d\033[m\n", ModeSel);
        goto fail;
    }

    return true;

fail:
    return false;
}

void HAL_CMDQ_Set_Start_Pointer(HALCmdqIPSupport_e eIpNum, u32 StartAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_St_Ptr, StartAddr);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mset SATRT_ADDR: 0x%x\033[m\n", StartAddr);
}

void HAL_CMDQ_Set_End_Pointer(HALCmdqIPSupport_e eIpNum, u32 EndAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr, EndAddr);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mset END_ADDR: 0x%x\033[m\n", EndAddr);
}

void HAL_CMDQ_Set_Offset_Pointer(HALCmdqIPSupport_e eIpNum, u32 OffsetAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr, OffsetAddr);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mset END_ADDR: 0x%x\033[m\n", OffsetAddr);
}

void HAL_CMDQ_Set_Timer(HALCmdqIPSupport_e eIpNum, u32 time)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time) | time);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mSet Timer: 0x%X\033[m\n", time);
}

void HAL_CMDQ_Set_Ratio(HALCmdqIPSupport_e eIpNum, u32 Ratio)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time) | Ratio);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mSet Ratio: 0x%X\033[m\n", Ratio);
}

void HAL_CMDQ_SetISRMSK(HALCmdqIPSupport_e eIpNum, u32 nMakVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force,
                  (_CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force) & 0x0000FFFF) | (nMakVal << 16));
}

u16 HAL_CMDQ_GetISRMSK(HALCmdqIPSupport_e eIpNum)
{
    u16 nRetVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nRetVal = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force) >> 16;
    return nRetVal;
}

void HAL_CMDQ_Reset_Soft_Interrupt(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr) | 0xFFFF);
}

void HAL_CMDQ_Reset_Start_Pointer_bit(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x00040000);
}

void HAL_CMDQ_Read_Soft_Interrupt(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);
}

bool HAL_CMDQ_Read_Idle_Done(HALCmdqIPSupport_e eIpNum)
{
    u32 nIrqStat;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return false;
    }

    nIrqStat = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);

    return (nIrqStat & 0x08000000) ? true : false;
}

void HAL_CMDQ_Clear_IRQByFlag(HALCmdqIPSupport_e eIpNum, u16 u16IRQ)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    if (u16IRQ & 0x1700)
    {
        u16IRQ |= 0x1700;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr) | u16IRQ);
}

u16 HAL_CMDQ_Read_Irq_Status(HALCmdqIPSupport_e eIpNum)
{
    u32 nIrqStat;
    u16 nRtnStatus;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);

    nRtnStatus = nIrqStat >> 16;

    if (nRtnStatus & 0x100)
    {
        u32 timeout_cmd;

        timeout_cmd = (_CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Tout_Irq_Cmd) >> 16) & 0xFF;
        nRtnStatus &= ~0x100;

        if (timeout_cmd == 0xB0)
            nRtnStatus |= 0x100;
        else if (timeout_cmd == 0x30)
            nRtnStatus |= 0x200;
        else if (timeout_cmd == 0x20)
            nRtnStatus |= 0x400;
        else if (timeout_cmd == 0x10)
            nRtnStatus |= 0x1000;
    }

    return nRtnStatus;
}

u16 HAL_CMDQ_Read_FinalIrq_Status(HALCmdqIPSupport_e eIpNum)
{
    u32 nIrqStat;
    u16 nRtnStatus;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);

    nRtnStatus = nIrqStat & 0x0000FFFF;

    if (nRtnStatus & 0x100)
    {
        u32 timeout_cmd;

        timeout_cmd = (_CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Tout_Irq_Cmd) >> 16) & 0xFF;
        nRtnStatus &= ~0x100;

        if (timeout_cmd == 0xB0)
            nRtnStatus |= 0x100;
        else if (timeout_cmd == 0x30)
            nRtnStatus |= 0x200;
        else if (timeout_cmd == 0x20)
            nRtnStatus |= 0x400;
        else if (timeout_cmd == 0x10)
            nRtnStatus |= 0x1000;
    }

    return nRtnStatus;
}

bool HAL_CMDQ_Read_Dec_Done(HALCmdqIPSupport_e eIpNum)
{
    u32 nIrqStat;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return false;
    }

    nIrqStat = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);

    return (nIrqStat & 0x4) ? true : false;
}

void HAL_CMDQ_Start(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x00020000);
}

#define HAL_CMDQ_PRINT_REG(fmt, reg) CamOsPrintf(fmt, (u32)&_CMDQCtrl[eIpNum]->reg, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->reg))

void HAL_CMDQ_Print_All(HALCmdqIPSupport_e eIpNum)
{
    CamOsPrintf("*************************************************************\n");

    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Enable);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Trig_Mode);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Cmd_St_Ptr);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Cmd_End_Ptr);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Sw_Wr_Mi_Wadr);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Rd_Mi_Radr);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Buf_Radr_Wadr);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_0F_0E);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Length_ReadMode);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Mask_Setting);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Wait_Trig);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Force_Skip);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Tout_Base_Amount);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Cmd_Mode_Enable);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_One_Step_Trig);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Cmd_Replace_Dat2_3);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_En_Clk_Miu);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Debug_Sel);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Dma_State_Rb_Cmd);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Cmd_Sel_Decode_State);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Raw_Irq_Final_Irq);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Irq_Mask_Irq_Force);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Sw_Trig_Cap_Sel_Irq_Clr);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Poll_Ratio_Wait_Time);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Cmd_Ptr_Vld);
    HAL_CMDQ_PRINT_REG("tb final irq = 0x%08x-0x%08x\n", CMDQ_Round_Robin_Weight_01);
    HAL_CMDQ_PRINT_REG("tb irq force = 0x%08x-0x%08x\n", CMDQ_Round_Robin_Weight_23);
    HAL_CMDQ_PRINT_REG("tb irq clr = 0x%08x-0x%08x\n", CMDQ_Trig_Bus_Irq_Clr);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_Hw_dummy);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_dummy);
    HAL_CMDQ_PRINT_REG("0x%08x-0x%08x\n", CMDQ_dummy);
}

u32 HAL_CMDQ_Read_Dummy_Register(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_dummy) & 0x0000FFFF;

    return reg_value;
}

s32 HAL_CMDQ_Write_Dummy_Register(HALCmdqIPSupport_e eIpNum, u32 DummyValue)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_dummy, (_CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_dummy) & 0x0) | DummyValue);
    return 0;
}

s32 HAL_CMDQ_Clear_HwDummy_Register(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Hw_dummy, 0);
    return 0;
}

void HAL_CMDQ_Set_MIU_SELECT(HALCmdqIPSupport_e eIpNum, u32 miu_select)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    if (miu_select == 1)
    {
        HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mset miu_1\033[m\n");
        _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode,
                      _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode) | 0x2);
    }
    else
    {
        HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mset miu_0\033[m\n");
        _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode,
                      _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode) & ~0x2);
    }
}

u32 HAL_CMDQ_Read_Start_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_St_Ptr);
    return reg_value;
}

u32 HAL_CMDQ_Read_End_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr);
    return reg_value;
}

u32 HAL_CMDQ_Get_Dummy_Register_RiuAddr(HALCmdqIPSupport_e eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nRetAdr = gHalRegCmdCtlBase[eIpNum] | 0xF0;
    return nRetAdr;
}

u32 HAL_CMDQ_Get_Dummy2_Register_RiuAddr(HALCmdqIPSupport_e eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nRetAdr = gHalRegCmdCtlBase[eIpNum] | 0xEE;
    return nRetAdr;
}

u32 HAL_CMDQ_Get_Cmdq_RiuAddr(HALCmdqIPSupport_e eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nRetAdr = gHalRegCmdCtlBase[eIpNum];
    return nRetAdr;
}

u32 HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(HALCmdqIPSupport_e eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        nRetAdr = 0;
    }
    else
    {
        nRetAdr = gHalRegCmdCtlBase[eIpNum] | 0xA8;
        HAL_CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "trigger bus register address 0x%08x\n", nRetAdr);
    }

    return nRetAdr;
}

void HAL_CMDQ_Write_Dummy_Register_release_polling(HALCmdqIPSupport_e eIpNum, u32 Write_bit)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_dummy, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_dummy) | (1 << Write_bit));
}

u32 HAL_CMDQ_Error_Command(HALCmdqIPSupport_e eIpNum, u32 select_bit)
{
    u32 reg_value = 0;
    u8 GroupEngNum = 0;
    u8 Group1IPNum = 0;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    if (eIpNum >= 4 && eIpNum <= 7)
    {
        GroupEngNum = 4;
        Group1IPNum = eIpNum - 4;
        _CMDQ_REG32_W(&_CMDQCtrl[4]->CMDQ_3f_3e, Group1IPNum);
    }
    else
    {
        _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_3f_3e, eIpNum);
    }

    _CMDQ_REG32_W(&_CMDQCtrl[GroupEngNum]->CMDQ_Cmd_Sel_Decode_State, select_bit);

    if (eIpNum >= 4 && eIpNum <= 7)
        _CMDQ_REG32_W(&_CMDQCtrl[GroupEngNum]->CMDQ_3f_3e, 0x10000 | Group1IPNum);
    else
        _CMDQ_REG32_W(&_CMDQCtrl[GroupEngNum]->CMDQ_3f_3e, 0x10000 | eIpNum);

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[GroupEngNum]->CMDQ_Dma_State_Rb_Cmd) & 0x0000FFFF;

    return reg_value;
}

void HAL_CMDQ_Write_Pointer(HALCmdqIPSupport_e eIpNum, u32 Write_value)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Wr_Mi_Wadr, Write_value);
}

u32 HAL_CMDQ_Read_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x01000000);
    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Rd_Mi_Radr);

    return reg_value;
}

u32 HAL_CMDQ_Buff_Read_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Buf_Radr_Wadr);

    return reg_value;
}

u32 HAL_CMDQ_Get_Write_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Wr_Mi_Wadr);

    return reg_value;
}

void HAL_CMDQ_Trigger_Wait(HALCmdqIPSupport_e eIpNum, u32 sigbits)
{
    u32 v;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    v = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig);
    v &= 0xFFFF0000;
    v |= (sigbits & 0xFFFF);

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig, v);
}

void HAL_CMDQ_Skip_Commands(HALCmdqIPSupport_e eIpNum, u32 skipbits)
{
    u32 v;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    v = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Force_Skip);
    if (skipbits & 0x1)
        v |= 0x11;
    else if (skipbits & 0x2)
        v |= 0x22;
    else if (skipbits & 0x3)
        v |= 0x44;
    else if (skipbits & 0x4)
        v |= 0x88;

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Force_Skip, v);
}

void HAL_CMDQ_Clear_TiggerBusIrq(HALCmdqIPSupport_e eIpNum, u16 nClrVal)
{
    u32 nVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    nVal = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode);

    nVal |= nClrVal;
    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Bus_Irq_Clr, nVal);
}

u16 HAL_CMDQ_Read_TiggerBusFinalIrq(HALCmdqIPSupport_e eIpNum)
{
    u32 nVal;
    u16 nRtnStatus;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nVal = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);
    nRtnStatus = nVal & 0x0000FFFF;

    return nRtnStatus;
}

void HAL_CMDQ_Reset2(HALCmdqIPSupport_e eIpNum, bool high)
{
    u32 v;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    v = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu);
    if (high)
        v |= 0x00010000;
    else
        v &= ~0x00010000;

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu, v);
}

u32 HAL_CMDQ_Read_Misc_Status(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Ptr_Vld);
}

void HAL_CMDQ_Set_Debug_Step_Mode(HALCmdqIPSupport_e eIpNum, bool on)
{
    u32 r;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    r = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable);
    if (on)
        r |= 0x3;
    else
        r &= ~0x3;

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable, r);
}

u32 HAL_CMDQ_Get_Debug_Step_Mode(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable);
}

void HAL_CMDQ_Debug_One_Step(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_One_Step_Trig, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_One_Step_Trig) | 0x1);
}

u32 HAL_CMDQ_GetHWDummyRegAddr(HALCmdqIPSupport_e eIpNum)
{
    return gHalRegCmdCtlBase[eIpNum] + 0xEE;
}

bool HAL_CMDQ_Get_Reg_Bridge(HALCmdqIPSupport_e eIpNum, bool bOneByteMode, u32 *nRegAddr, u16 *nRegVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return false;
    }

    *nRegAddr = gHalRegCmdCtlBase[eIpNum] | 0x40;
    if (bOneByteMode)
        *nRegVal = 0xC7;
    else
        *nRegVal = 0xFF;

    return true;
}

void HAL_CMDQ_SetWeight(HALCmdqIPSupport_e eIpNum, u32 nWeight)
{
    if (!(_CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_01) & 0x1))
    {
        _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_01,
                      _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_01) | 0x1);
    }

    switch (eIpNum)
    {
        case 0:
            _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_01,
                          _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_01) | ((nWeight & 0xF) << 16));
            break;
        case 1:
            _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_01,
                          _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_01) | ((nWeight & 0xF) << 24));
            break;
        case 2:
            _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_23,
                          _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_23) | (nWeight & 0xF));
            break;
        case 3:
            _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_23,
                          _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Round_Robin_Weight_23) | ((nWeight & 0xF) << 8));
            break;
        default:
            CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
            break;
    }
}

int HAL_CMDQ_Get_Phy_TrigEvnt(HALCmdqIPSupport_e eIpNum, u8 EnumTrigEvnt)
{
    int i;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    if (EnumTrigEvnt == E_MHAL_CMDQEVE_DIP_TRIG)
        EnumTrigEvnt = E_MHAL_CMDQEVE_WDMA3_DONE;
    else if (EnumTrigEvnt == E_MHAL_CMDQEVE_ISP_VSYNC_TRIG)
        return 3;

    for (i = 0; i < 16; i++)
    {
        if (gstCmd0TrigEvt[i].eTrigEvnt == EnumTrigEvnt)
            return gstCmd0TrigEvt[i].nBitMask;
    }

    CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, EnumTrigEvnt);
    return -1;
}

u16 HAL_CMDQ_GetTimeout_Mask(void)
{
    return 0xFEFF;
}

HAL_CMDQ_INT_ATR_e HAL_RTK_CMDQ_GetIntAtr(void)
{
    return HAL_CMDQ_INTATR_SINGLE;
}

HAL_CMDQ_INT_ATR_e HAL_Linux_CMDQ_GetIntAtr(void)
{
    return HAL_CMDQ_INTATR_SEPERATE;
}

u8 *HAL_CMDQ_GetTrigEventStr(u32 u32TrigBit)
{
    return (u8 *)gstCmd0TrigEvt[u32TrigBit & 0xF].u8Str;
}
