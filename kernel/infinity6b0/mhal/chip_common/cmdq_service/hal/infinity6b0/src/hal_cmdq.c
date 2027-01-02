#include "../inc/hal_cmdq_dbg.h"
#include "../inc/hal_cmdq_reg.h"
#include "../inc/hal_cmdq.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"

#define CMDQ_DBG_LVL_CMD        0x1
#define CMDQ_DBG_LVL_BUF        0x2
#define CMDQ_DBG_LVL_IRQ        0x4

#define HAL_CMDQ_IP_MAX         4

#define HAL_CMDQ_DBG(lvl, fmt, args...) \
    do { if (gCmdqDbgLvl & (lvl)) CamOsPrintf(fmt, ##args); } while (0)

#define _CMDQ_REG32_W(reg, value) \
    do { (reg)->H = ((value) >> 16); (reg)->L = ((value) & 0x0000FFFF); } while (0)

#define CMDQ_RIU_REG16(base, addr)  (*(volatile u16 *)((base) + (addr)))
#define CMDQ_RIU_REG32(base, addr)  (*(volatile u32 *)((base) + (addr)))

unsigned int _CMDQ_REG32_R(REG32 *reg);
void HAL_CMDQ_SetBank(HALCmdqIPSupport_e eIpNum, unsigned int u32BankAddr);
void HAL_CMDQ_Enable(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Enable_TriggerBusSample(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Stop(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset_All(void);
bool HAL_CMDQ_Set_Engine_Number(unsigned int nCmdqNum);
unsigned char HAL_CMDQ_Get_Engine_Number(void);
bool HAL_CMDQ_Set_Mode(HALCmdqIPSupport_e eIpNum, unsigned int ModeSel);
void HAL_CMDQ_Set_Start_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int StartAddr);
void HAL_CMDQ_Set_End_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int EndAddr);
void HAL_CMDQ_Set_Offset_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int OffsetAddr);
void HAL_CMDQ_Set_Timer(HALCmdqIPSupport_e eIpNum, unsigned int time);
void HAL_CMDQ_Set_Ratio(HALCmdqIPSupport_e eIpNum, unsigned int Ratio);
void HAL_CMDQ_SetISRMSK(HALCmdqIPSupport_e eIpNum, unsigned int nMakVal);
short unsigned int HAL_CMDQ_GetISRMSK(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset_Soft_Interrupt(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset_Start_Pointer_bit(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Read_Soft_Interrupt(HALCmdqIPSupport_e eIpNum);
bool HAL_CMDQ_Read_Idle_Done(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Clear_IRQByFlag(HALCmdqIPSupport_e eIpNum, short unsigned int u16IRQ);
short unsigned int HAL_CMDQ_Read_Irq_Status(HALCmdqIPSupport_e eIpNum);
short unsigned int HAL_CMDQ_Read_FinalIrq_Status(HALCmdqIPSupport_e eIpNum);
bool HAL_CMDQ_Read_Dec_Done(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Start(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Print_All(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_Read_Dummy_Register(HALCmdqIPSupport_e eIpNum);
int HAL_CMDQ_Write_Dummy_Register(HALCmdqIPSupport_e eIpNum, unsigned int DummyValue);
int HAL_CMDQ_Clear_HwDummy_Register(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Set_MIU_SELECT(HALCmdqIPSupport_e eIpNum, unsigned int miu_select);
unsigned int HAL_CMDQ_Read_Start_Pointer(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_Read_End_Pointer(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_Get_Dummy_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_Get_Dummy2_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_Get_Cmdq_RiuAddr(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Write_Dummy_Register_release_polling(HALCmdqIPSupport_e eIpNum, unsigned int Write_bit);
unsigned int HAL_CMDQ_Error_Command(HALCmdqIPSupport_e eIpNum, unsigned int select_bit);
void HAL_CMDQ_Write_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int Write_value);
unsigned int HAL_CMDQ_Read_Pointer(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_Buff_Read_Pointer(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_Get_Write_Pointer(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Trigger_Wait(HALCmdqIPSupport_e eIpNum, unsigned int sigbits);
void HAL_CMDQ_Skip_Commands(HALCmdqIPSupport_e eIpNum, unsigned int skipbits);
void HAL_CMDQ_Clear_TiggerBusIrq(HALCmdqIPSupport_e eIpNum, short unsigned int nClrVal);
short unsigned int HAL_CMDQ_Read_TiggerBusFinalIrq(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Reset2(HALCmdqIPSupport_e eIpNum, bool high);
unsigned int HAL_CMDQ_Read_Misc_Status(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Set_Debug_Step_Mode(HALCmdqIPSupport_e eIpNum, bool on);
unsigned int HAL_CMDQ_Get_Debug_Step_Mode(HALCmdqIPSupport_e eIpNum);
void HAL_CMDQ_Debug_One_Step(HALCmdqIPSupport_e eIpNum);
unsigned int HAL_CMDQ_GetHWDummyRegAddr(HALCmdqIPSupport_e eIpNum);
bool HAL_CMDQ_Get_Reg_Bridge(HALCmdqIPSupport_e eIpNum, bool bOneByteMode, unsigned int *nRegAddr, short unsigned int *nRegVal);
void HAL_CMDQ_SetWeight(HALCmdqIPSupport_e eIpNum, unsigned int nWeight);
int HAL_CMDQ_Get_Phy_TrigEvnt(HALCmdqIPSupport_e eIpNum, unsigned char EnumTrigEvnt);
short unsigned int HAL_CMDQ_GetTimeout_Mask(void);
HAL_CMDQ_INT_ATR_e HAL_RTK_CMDQ_GetIntAtr(void);
HAL_CMDQ_INT_ATR_e HAL_Linux_CMDQ_GetIntAtr(void);
unsigned char *HAL_CMDQ_GetTrigEventStr(unsigned int u32TrigBit);

unsigned int gHalRegCmdCtlBase[4] = {0x112000, 0x112300, 0x112400, 0x112500};

const CMDQTriggerEvent_t gstCmd0TrigEvt[16] = {
    {25, 1, "ISP_TRIG"},
    {15, 2, "DUMMY01"},
    {24, 4, "SC_TRIG0"},
    {23, 8, "SC_TRIG1"},
    {22, 16, "DMA_DONE"},
    {21, 32, "JPE_TRIG"},
    {10, 64, "DUMMY06"},
    {20, 128, "DMAGEN_TRIG"},
    {19, 256, "MHE_TRIG"},
    {18, 512, "MFE_TRIG"},
    {6, 1024, "DUMMY10"},
    {17, 2048, "DIP_TRIG"},
    {4, 0x1000, "DUMMY12"},
    {3, 0x2000, "DUMMY13"},
    {2, 0x4000, "DUMMY14"},
    {1, 0x8000, "DUMMY15"},
};

static unsigned int _gu32RiuBase[4];

REG_CMDQCtrl *_CMDQCtrl[4];

unsigned int _CMDQ_REG32_R(REG32 *reg)
{
    u32 value;

    value = (reg)->H << 16;
    value |= (reg)->L;

    return value;
}

void HAL_CMDQ_SetBank(HALCmdqIPSupport_e eIpNum, unsigned int u32BankAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _gu32RiuBase[eIpNum] = u32BankAddr;
    _CMDQCtrl[eIpNum] = (REG_CMDQCtrl *)(u32BankAddr + (gHalRegCmdCtlBase[eIpNum] << 1));
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, " first cmdq ip(%d) is 0x%08x-0x%x\n", eIpNum, (u32)_CMDQCtrl[eIpNum],
                 CMDQ_RIU_REG32(u32BankAddr, 0x247204));

    CMDQ_RIU_REG16(_gu32RiuBase[eIpNum], 0x20025C) |= 0x1;

    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "cmdq ip(%d) is 0x%08x-0x%x\n", eIpNum, (u32)_CMDQCtrl[eIpNum],
                 CMDQ_RIU_REG32(_gu32RiuBase[eIpNum], 0x247204));
}

void HAL_CMDQ_Enable(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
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
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig) | 0x00040000);
}

void HAL_CMDQ_Stop(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Enable) & ~0x00010000);
}

void HAL_CMDQ_Reset(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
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

bool HAL_CMDQ_Set_Engine_Number(unsigned int nCmdqNum)
{
    if (nCmdqNum > HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMDQ engine number error(%d)\n", __func__, nCmdqNum);
        return false;
    }

    if (HAL_CMDQ_Get_Engine_Number() < 2)
    {
        if (nCmdqNum == 1)
            _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Enable) | 0x0);
        else if (nCmdqNum == 2)
            _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Enable) | 0x1);
        else
            _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Enable, _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Enable) | 0x2);

        _CMDQ_REG32_W(&_CMDQCtrl[0]->CMDQ_Length_ReadMode,
                      _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Length_ReadMode) | 0x090D0000);

    }

    return true;
}

unsigned char HAL_CMDQ_Get_Engine_Number(void)
{
    return _CMDQ_REG32_R(&_CMDQCtrl[0]->CMDQ_Enable) & 0x3;
}

bool HAL_CMDQ_Set_Mode(HALCmdqIPSupport_e eIpNum, unsigned int ModeSel)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return false;
    }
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
        return false;
    }
    return true;
}

void HAL_CMDQ_Set_Start_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int StartAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_St_Ptr, StartAddr);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mset SATRT_ADDR: 0x%x\033[m\n", StartAddr);
}

void HAL_CMDQ_Set_End_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int EndAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr, EndAddr);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mset END_ADDR: 0x%x\033[m\n", EndAddr);
}

void HAL_CMDQ_Set_Offset_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int OffsetAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr, OffsetAddr);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mset END_ADDR: 0x%x\033[m\n", OffsetAddr);
}

void HAL_CMDQ_Set_Timer(HALCmdqIPSupport_e eIpNum, unsigned int time)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time) | time);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mSet Timer: 0x%X\033[m\n", time);
}

void HAL_CMDQ_Set_Ratio(HALCmdqIPSupport_e eIpNum, unsigned int Ratio)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time) | Ratio);
    HAL_CMDQ_DBG(CMDQ_DBG_LVL_CMD, "\033[35mSet Ratio: 0x%X\033[m\n", Ratio);
}

void HAL_CMDQ_SetISRMSK(HALCmdqIPSupport_e eIpNum, unsigned int nMakVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force,
                  (_CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force) & 0x0000FFFF) | (nMakVal << 16));
}

short unsigned int HAL_CMDQ_GetISRMSK(HALCmdqIPSupport_e eIpNum)
{
    u16 nRetVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    nRetVal = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force) >> 16;
    return nRetVal;
}

void HAL_CMDQ_Reset_Soft_Interrupt(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr) | 0xFFFF);
}

void HAL_CMDQ_Reset_Start_Pointer_bit(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x00040000);
}

void HAL_CMDQ_Read_Soft_Interrupt(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);
}

bool HAL_CMDQ_Read_Idle_Done(HALCmdqIPSupport_e eIpNum)
{
    u32 nIrqStat;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return false;
    }

    nIrqStat = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);

    return (nIrqStat & 0x08000000) ? true : false;
}

void HAL_CMDQ_Clear_IRQByFlag(HALCmdqIPSupport_e eIpNum, short unsigned int u16IRQ)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    if (u16IRQ & 0x1700)
    {
        u16IRQ |= 0x1700;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr,
                  _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr) | u16IRQ);
}

short unsigned int HAL_CMDQ_Read_Irq_Status(HALCmdqIPSupport_e eIpNum)
{
    u32 nIrqStat;
    u16 nRtnStatus;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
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

short unsigned int HAL_CMDQ_Read_FinalIrq_Status(HALCmdqIPSupport_e eIpNum)
{
    u32 nIrqStat;
    u16 nRtnStatus;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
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
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return false;
    }

    nIrqStat = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);

    return (nIrqStat & 0x4) ? true : false;
}

void HAL_CMDQ_Start(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x00020000);
}

#define HAL_CMDQ_PRINT_REG(fmt, reg) CamOsPrintf(fmt, (u32)&_CMDQCtrl[eIpNum]->reg, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->reg))

void HAL_CMDQ_Print_All(HALCmdqIPSupport_e eIpNum)
{
    REG_CMDQCtrl *pRVar1;
    REG32 *pRVar2;

    CamOsPrintf("*************************************************************\n");
    pRVar1 = _CMDQCtrl[eIpNum];
    CamOsPrintf("0x%08x-0x%08x\n",pRVar1,(((u32)(u16)((pRVar1->CMDQ_Enable).H) << 16) | (u16)((pRVar1->CMDQ_Enable).L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Cmd_St_Ptr;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Cmd_St_Ptr).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Sw_Wr_Mi_Wadr;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Sw_Wr_Mi_Wadr).H) << 16) | (u16)(pRVar2->L)) );
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Rd_Mi_Radr;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Rd_Mi_Radr).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Buf_Radr_Wadr;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Buf_Radr_Wadr).H) << 16) | (u16)(pRVar2->L)) );
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_0F_0E;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_0F_0E).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Mask_Setting;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Mask_Setting).H) << 16) | (u16)(pRVar2->L))) ;
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Force_Skip;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Force_Skip).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Tout_Base_Amount;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Tout_Base_Amount).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_One_Step_Trig;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_One_Step_Trig).H) << 16) | (u16)(pRVar2->L)) );
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Cmd_Replace_Dat2_3;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Cmd_Replace_Dat2_3).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Debug_Sel;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Debug_Sel).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Dma_State_Rb_Cmd;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Dma_State_Rb_Cmd).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Cmd_Sel_Decode_State;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Cmd_Sel_Decode_State).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Cmd_Ptr_Vld;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Cmd_Ptr_Vld).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Round_Robin_Weight_01;
    CamOsPrintf("tb final irq = 0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Round_Robin_Weight_01).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Round_Robin_Weight_23;
    CamOsPrintf("tb irq force = 0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Round_Robin_Weight_23).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Trig_Bus_Irq_Clr;
    CamOsPrintf("tb irq clr = 0x%08x-0x%08x\n",pRVar2, (((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Trig_Bus_Irq_Clr).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_Hw_dummy;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_Hw_dummy).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_dummy;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_dummy).H) << 16) | (u16)(pRVar2->L)));
    pRVar2 = &_CMDQCtrl[eIpNum]->CMDQ_dummy;
    CamOsPrintf("0x%08x-0x%08x\n",pRVar2,(((u32)(u16)((_CMDQCtrl[eIpNum]->CMDQ_dummy).H) << 16) | (u16)(pRVar2->L)));
}

unsigned int HAL_CMDQ_Read_Dummy_Register(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_dummy) & 0x0000FFFF;

    return reg_value;
}

int HAL_CMDQ_Write_Dummy_Register(HALCmdqIPSupport_e eIpNum, unsigned int DummyValue)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return -1;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_dummy, (_CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_dummy) & 0x0) | DummyValue);
    return 0;
}

int HAL_CMDQ_Clear_HwDummy_Register(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return -1;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Hw_dummy, 0);
    return 0;
}

void HAL_CMDQ_Set_MIU_SELECT(HALCmdqIPSupport_e eIpNum, unsigned int miu_select)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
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

unsigned int HAL_CMDQ_Read_Start_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_St_Ptr);
    return reg_value;
}

unsigned int HAL_CMDQ_Read_End_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr);
    return reg_value;
}

unsigned int HAL_CMDQ_Get_Dummy_Register_RiuAddr(HALCmdqIPSupport_e eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    nRetAdr = gHalRegCmdCtlBase[eIpNum] | 0xF0;
    return nRetAdr;
}

unsigned int HAL_CMDQ_Get_Dummy2_Register_RiuAddr(HALCmdqIPSupport_e eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    nRetAdr = gHalRegCmdCtlBase[eIpNum] | 0xEE;
    return nRetAdr;
}

unsigned int HAL_CMDQ_Get_Cmdq_RiuAddr(HALCmdqIPSupport_e eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    nRetAdr = gHalRegCmdCtlBase[eIpNum];
    return nRetAdr;
}

unsigned int HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(HALCmdqIPSupport_e eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        nRetAdr = 0;
    }
    else
    {
        nRetAdr = gHalRegCmdCtlBase[eIpNum] | 0xA8;
        HAL_CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "trigger bus register address 0x%08x\n", nRetAdr);
    }

    return nRetAdr;
}

void HAL_CMDQ_Write_Dummy_Register_release_polling(HALCmdqIPSupport_e eIpNum, unsigned int Write_bit)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_dummy, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_dummy) | (1 << Write_bit));
}

unsigned int HAL_CMDQ_Error_Command(HALCmdqIPSupport_e eIpNum, unsigned int select_bit)
{
    if (3 < eIpNum)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }
    (_CMDQCtrl[0]->CMDQ_3f_3e).H = 1;
    (_CMDQCtrl[0]->CMDQ_3f_3e).L = eIpNum;
    (_CMDQCtrl[0]->CMDQ_Cmd_Sel_Decode_State).H = (u16)(select_bit >> 0x10);
    (_CMDQCtrl[0]->CMDQ_Cmd_Sel_Decode_State).L = select_bit;
    return (_CMDQCtrl[0]->CMDQ_Dma_State_Rb_Cmd).L;
}

void HAL_CMDQ_Write_Pointer(HALCmdqIPSupport_e eIpNum, unsigned int Write_value)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Wr_Mi_Wadr, Write_value);
}

unsigned int HAL_CMDQ_Read_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode) | 0x01000000);
    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Rd_Mi_Radr);

    return reg_value;
}

unsigned int HAL_CMDQ_Buff_Read_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Buf_Radr_Wadr);

    return reg_value;
}

unsigned int HAL_CMDQ_Get_Write_Pointer(HALCmdqIPSupport_e eIpNum)
{
    u32 reg_value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    reg_value = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Wr_Mi_Wadr);

    return reg_value;
}

void HAL_CMDQ_Trigger_Wait(HALCmdqIPSupport_e eIpNum, unsigned int sigbits)
{
    u32 v;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    v = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig);
    v &= 0xFFFF0000;
    v |= (sigbits & 0xFFFF);

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig, v);
}

void HAL_CMDQ_Skip_Commands(HALCmdqIPSupport_e eIpNum, unsigned int skipbits)
{
    u32 v;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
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

void HAL_CMDQ_Clear_TiggerBusIrq(HALCmdqIPSupport_e eIpNum, short unsigned int nClrVal)
{
    u32 nVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    nVal = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode);

    nVal |= nClrVal;
    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Bus_Irq_Clr, nVal);
}

short unsigned int HAL_CMDQ_Read_TiggerBusFinalIrq(HALCmdqIPSupport_e eIpNum)
{
    u32 nVal;
    u16 nRtnStatus;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    nVal = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq);
    nRtnStatus = nVal & 0x0000FFFF;

    return nRtnStatus;
}

void HAL_CMDQ_Reset2(HALCmdqIPSupport_e eIpNum, bool high)
{
    u32 u32Val;
    if (eIpNum > 3)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }
    u32Val = _CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu.H << 16 | _CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu.L;
    if (high)
        u32Val |= 0x10000;
    else
        u32Val &= ~0x10000;
    _CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu.H = u32Val >> 16;
    _CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu.L = u32Val;
}

unsigned int HAL_CMDQ_Read_Misc_Status(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    return _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Ptr_Vld);
}

void HAL_CMDQ_Set_Debug_Step_Mode(HALCmdqIPSupport_e eIpNum, bool on)
{
    u32 r;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    r = _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable);
    if (on)
        r |= 0x3;
    else
        r &= ~0x3;

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable, r);
}

unsigned int HAL_CMDQ_Get_Debug_Step_Mode(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    return _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable);
}

void HAL_CMDQ_Debug_One_Step(HALCmdqIPSupport_e eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }

    _CMDQ_REG32_W(&_CMDQCtrl[eIpNum]->CMDQ_One_Step_Trig, _CMDQ_REG32_R(&_CMDQCtrl[eIpNum]->CMDQ_One_Step_Trig) | 0x1);
}

unsigned int HAL_CMDQ_GetHWDummyRegAddr(HALCmdqIPSupport_e eIpNum)
{
    return gHalRegCmdCtlBase[eIpNum] + 0xEE;
}

bool HAL_CMDQ_Get_Reg_Bridge(HALCmdqIPSupport_e eIpNum, bool bOneByteMode, unsigned int *nRegAddr, short unsigned int *nRegVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return false;
    }

    *nRegAddr = gHalRegCmdCtlBase[eIpNum] | 0x40;
    if (bOneByteMode)
        *nRegVal = 0xC7;
    else
        *nRegVal = 0xFF;

    return true;
}

void HAL_CMDQ_SetWeight(HALCmdqIPSupport_e eIpNum, unsigned int nWeight)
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
            CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
            break;
    }
}

int HAL_CMDQ_Get_Phy_TrigEvnt(HALCmdqIPSupport_e eIpNum, unsigned char EnumTrigEvnt)
{
    int i;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return 0;
    }

    for (i = 0; i < 16; i++)
    {
        if (gstCmd0TrigEvt[i].eTrigEvnt == EnumTrigEvnt)
            return gstCmd0TrigEvt[i].nBitMask;
    }

    CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, EnumTrigEvnt);
    return -1;
}

short unsigned int HAL_CMDQ_GetTimeout_Mask(void)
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

unsigned char *HAL_CMDQ_GetTrigEventStr(unsigned int u32TrigBit)
{
    return (u8 *)gstCmd0TrigEvt[u32TrigBit & 0xF].u8Str;
}
