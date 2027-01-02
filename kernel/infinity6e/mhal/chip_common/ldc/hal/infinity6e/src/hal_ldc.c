#include "../../common/pub/hal_ldc_def_all.h"
#include "../../../drv/pub/drv_ldc.h"
#include "../inc/hal_ldc_reg.h"
#include "../pub/hal_ldc_def.h"
#include "cam_os_wrapper.h"

uint32 HAL_LDC_SetBank(uint32 u32LdcBankAddr);
uint32 HAL_LDC_InitModule(void);
uint32 HAL_LDC_UnInitModule(void);
uint32 HAL_LDC_SetFrameAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
static uint32 HAL_LDC_SetBlockAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
static uint32 HAL_LDC_UpdatePosTable(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
static uint32 HAL_LDC_UpdateDeltaTable(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
static uint32 HAL_LDC_UpdateDataMask(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
uint32 HAL_LDC_SetBlockAttrEx(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
uint32 HAL_LDC_SetWdmaMiuPriorityAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
uint32 HAL_LDC_SetWdmaCscAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
uint32 HAL_LDC_SetWdmaAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
uint32 HAL_LDC_TrigDeWrap(void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);
uint32 HAL_LDC_ReTrigDeWrap(void);
uint32 HAL_LDC_GetCurExecInstId(void);
uint32 HAL_LDC_GetFrameFence(uint16 *pu16TrigFence);
uint32 HAL_LDC_GetBlockFence(uint16 *pu16TrigFence, uint16 *pu16DoneFence);
uint32 HAL_LDC_DumpSram(uint32 u32SramSel, uint32 u32SramIdx, uint32 u32SramBits, uint16 *pu16Data0, uint16 *pu16Data1);
uint32 HAL_LDC_ProbeDebugBus(uint16 *pu16Data0, uint16 *pu16Data1, uint16 *pu16Data2, uint16 *pu16Data3);
uint32 HAL_LDC_ISR(void);
void HAL_LDC_SetClockRate(uint32 u32ClkRate);
void HAL_LDC_SetClockOnOff(uint32 u32ClkOnOff);
uint32 HAL_LDC_GetDefaultClockRateHz(uint32 u32IsOD, uint32 *pu32DefClkIdx);
uint32 HAL_LDC_GetClockRateByIdx(uint32 u32Idx);
uint32 HAL_LDC_GetSupportClockNum(void);
void HAL_LDC_ShowAllClock(void);
void HAL_LDC_SetWorkingClockDiv(uint32 u32ClkDivIdx);
void HAL_LDC_SetIdleClockDiv(uint32 u32ClkDivIdx);
void HAL_LDC_ShowAllClockDiv(void);

#define HAL_LDC_W2BYTE(addr, val) LDC_W2BYTE_CMD(pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen, addr, val)
#define LDC_BK0(reg)              LDC_REG_BK0(m_u32LdcRegBase, reg)
#define LDC_BK1(reg)              LDC_REG_BK1(m_u32LdcRegBase, reg)

static HalLdcClk_t m_stLdcClkOptionTbl[8] = {
    {0x1C9C3800},
    {0x19BFCC00, 1},
    {0x16E36000, 2},
    {0x1312D000, 3},
    {0x112A8800, 4},
    {0xCDFE600, 5},
    {0x5204180, 6},
    {0xFFFFFFFF, 7},
};

static LdcReg_t m_stLdcReg;
static uint32 m_u32LdcRegBase = 0xFD287800;
static uint32 m_u32MiuRegBase = LDC_MIU_REG_BASE;

static uint32 m_u32CmdqBufPtr __attribute__((unused));

static void _ClrIrqCpuCmdq(void *pvBase, uint16 u16Bits)
{
    LDC_W2BYTE(LDC_REG_BK1((uint32)pvBase, 0x3B), u16Bits);
    LDC_W2BYTE(LDC_REG_BK1((uint32)pvBase, 0x35), u16Bits);
}

static void _MskIrqCpuCmdq(void *pvBase, uint16 u16Bits)
{
    LDC_W2BYTE(LDC_REG_BK1((uint32)pvBase, 0x36), u16Bits);
    LDC_W2BYTE(LDC_REG_BK1((uint32)pvBase, 0x30), u16Bits);
}

static void _SelIrqCpuCmdq(void *pvBase, uint16 u16Bits)
{
    LDC_W2BYTE(LDC_REG_BK1((uint32)pvBase, 0x3A), u16Bits);
    LDC_W2BYTE(LDC_REG_BK1((uint32)pvBase, 0x34), u16Bits);
}

uint32 HAL_LDC_SetBank(uint32 u32LdcBankAddr)
{
    m_u32LdcRegBase = u32LdcBankAddr;

    return LDC_ERR_NONE;
}

static uint32 HAL_LDC_PreloadRegVal(void)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;

    pstLdcReg->nBk0Reg00 = LDC_R2BYTE(LDC_BK0(0x00));
    pstLdcReg->nBk0Reg01 = LDC_R2BYTE(LDC_BK0(0x01));
    pstLdcReg->nBk0Reg02 = LDC_R2BYTE(LDC_BK0(0x02));
    pstLdcReg->nBk0Reg03 = LDC_R2BYTE(LDC_BK0(0x03));
    pstLdcReg->nBk0Reg04 = LDC_R2BYTE(LDC_BK0(0x04));
    pstLdcReg->nBk0Reg05 = LDC_R2BYTE(LDC_BK0(0x05));
    pstLdcReg->nBk0Reg06 = LDC_R2BYTE(LDC_BK0(0x06));
    pstLdcReg->nBk0Reg07 = LDC_R2BYTE(LDC_BK0(0x07));
    pstLdcReg->nBk0Reg08 = LDC_R2BYTE(LDC_BK0(0x08));
    pstLdcReg->nBk0Reg09 = LDC_R2BYTE(LDC_BK0(0x09));
    pstLdcReg->nBk0Reg0a = LDC_R2BYTE(LDC_BK0(0x0a));
    pstLdcReg->nBk0Reg0b = LDC_R2BYTE(LDC_BK0(0x0b));
    pstLdcReg->nBk0Reg0c = LDC_R2BYTE(LDC_BK0(0x0c));
    pstLdcReg->nBk0Reg0d = LDC_R2BYTE(LDC_BK0(0x0d));
    pstLdcReg->nBk0Reg0e = LDC_R2BYTE(LDC_BK0(0x0e));
    pstLdcReg->nBk0Reg0f = LDC_R2BYTE(LDC_BK0(0x0f));

    pstLdcReg->nBk0Reg10 = LDC_R2BYTE(LDC_BK0(0x10));
    pstLdcReg->nBk0Reg11 = LDC_R2BYTE(LDC_BK0(0x11));
    pstLdcReg->nBk0Reg12 = LDC_R2BYTE(LDC_BK0(0x12));
    pstLdcReg->nBk0Reg13 = LDC_R2BYTE(LDC_BK0(0x13));
    pstLdcReg->nBk0Reg14 = LDC_R2BYTE(LDC_BK0(0x14));
    pstLdcReg->nBk0Reg15 = LDC_R2BYTE(LDC_BK0(0x15));
    pstLdcReg->nBk0Reg16 = LDC_R2BYTE(LDC_BK0(0x16));
    pstLdcReg->nBk0Reg17 = LDC_R2BYTE(LDC_BK0(0x17));
    pstLdcReg->nBk0Reg18 = LDC_R2BYTE(LDC_BK0(0x18));
    pstLdcReg->nBk0Reg19 = LDC_R2BYTE(LDC_BK0(0x19));
    pstLdcReg->nBk0Reg1a = LDC_R2BYTE(LDC_BK0(0x1a));
    pstLdcReg->nBk0Reg1b = LDC_R2BYTE(LDC_BK0(0x1b));

    pstLdcReg->nBk0Reg20 = LDC_R2BYTE(LDC_BK0(0x20));
    pstLdcReg->nBk0Reg21 = LDC_R2BYTE(LDC_BK0(0x21));
    pstLdcReg->nBk0Reg22 = LDC_R2BYTE(LDC_BK0(0x22));
    pstLdcReg->nBk0Reg23 = LDC_R2BYTE(LDC_BK0(0x23));
    pstLdcReg->nBk0Reg24 = LDC_R2BYTE(LDC_BK0(0x24));
    pstLdcReg->nBk0Reg25 = LDC_R2BYTE(LDC_BK0(0x25));
    pstLdcReg->nBk0Reg26 = LDC_R2BYTE(LDC_BK0(0x26));
    pstLdcReg->nBk0Reg27 = LDC_R2BYTE(LDC_BK0(0x27));
    pstLdcReg->nBk0Reg28 = LDC_R2BYTE(LDC_BK0(0x28));
    pstLdcReg->nBk0Reg29 = LDC_R2BYTE(LDC_BK0(0x29));
    pstLdcReg->nBk0Reg2a = LDC_R2BYTE(LDC_BK0(0x2a));
    pstLdcReg->nBk0Reg2b = LDC_R2BYTE(LDC_BK0(0x2b));
    pstLdcReg->nBk0Reg2c = LDC_R2BYTE(LDC_BK0(0x2c));
    pstLdcReg->nBk0Reg2d = LDC_R2BYTE(LDC_BK0(0x2d));
    pstLdcReg->nBk0Reg2e = LDC_R2BYTE(LDC_BK0(0x2e));
    pstLdcReg->nBk0Reg2f = LDC_R2BYTE(LDC_BK0(0x2f));

    pstLdcReg->nBk0Reg30 = LDC_R2BYTE(LDC_BK0(0x30));
    pstLdcReg->nBk0Reg31 = LDC_R2BYTE(LDC_BK0(0x31));
    pstLdcReg->nBk0Reg32 = LDC_R2BYTE(LDC_BK0(0x32));
    pstLdcReg->nBk0Reg33 = LDC_R2BYTE(LDC_BK0(0x33));
    pstLdcReg->nBk0Reg34 = LDC_R2BYTE(LDC_BK0(0x34));
    pstLdcReg->nBk0Reg35 = LDC_R2BYTE(LDC_BK0(0x35));
    pstLdcReg->nBk0Reg36 = LDC_R2BYTE(LDC_BK0(0x36));
    pstLdcReg->nBk0Reg37 = LDC_R2BYTE(LDC_BK0(0x37));
    pstLdcReg->nBk0Reg38 = LDC_R2BYTE(LDC_BK0(0x38));
    pstLdcReg->nBk0Reg39 = LDC_R2BYTE(LDC_BK0(0x39));
    pstLdcReg->nBk0Reg3a = LDC_R2BYTE(LDC_BK0(0x3a));
    pstLdcReg->nBk0Reg3b = LDC_R2BYTE(LDC_BK0(0x3b));
    pstLdcReg->nBk0Reg3c = LDC_R2BYTE(LDC_BK0(0x3c));
    pstLdcReg->nBk0Reg3d = LDC_R2BYTE(LDC_BK0(0x3d));
    pstLdcReg->nBk0Reg3e = LDC_R2BYTE(LDC_BK0(0x3e));
    pstLdcReg->nBk0Reg3f = LDC_R2BYTE(LDC_BK0(0x3f));

    pstLdcReg->nBk0Reg40 = LDC_R2BYTE(LDC_BK0(0x40));
    pstLdcReg->nBk0Reg41 = LDC_R2BYTE(LDC_BK0(0x41));
    pstLdcReg->nBk0Reg42 = LDC_R2BYTE(LDC_BK0(0x42));
    pstLdcReg->nBk0Reg43 = LDC_R2BYTE(LDC_BK0(0x43));
    pstLdcReg->nBk0Reg44 = LDC_R2BYTE(LDC_BK0(0x44));
    pstLdcReg->nBk0Reg45 = LDC_R2BYTE(LDC_BK0(0x45));
    pstLdcReg->nBk0Reg46 = LDC_R2BYTE(LDC_BK0(0x46));
    pstLdcReg->nBk0Reg47 = LDC_R2BYTE(LDC_BK0(0x47));
    pstLdcReg->nBk0Reg48 = LDC_R2BYTE(LDC_BK0(0x48));
    pstLdcReg->nBk0Reg49 = LDC_R2BYTE(LDC_BK0(0x49));
    pstLdcReg->nBk0Reg4a = LDC_R2BYTE(LDC_BK0(0x4a));
    pstLdcReg->nBk0Reg4b = LDC_R2BYTE(LDC_BK0(0x4b));
    pstLdcReg->nBk0Reg4c = LDC_R2BYTE(LDC_BK0(0x4c));
    pstLdcReg->nBk0Reg4d = LDC_R2BYTE(LDC_BK0(0x4d));
    pstLdcReg->nBk0Reg4e = LDC_R2BYTE(LDC_BK0(0x4e));
    pstLdcReg->nBk0Reg4f = LDC_R2BYTE(LDC_BK0(0x4f));

    pstLdcReg->nBk0Reg50 = LDC_R2BYTE(LDC_BK0(0x50));
    pstLdcReg->nBk0Reg51 = LDC_R2BYTE(LDC_BK0(0x51));
    pstLdcReg->nBk0Reg52 = LDC_R2BYTE(LDC_BK0(0x52));
    pstLdcReg->nBk0Reg53 = LDC_R2BYTE(LDC_BK0(0x53));
    pstLdcReg->nBk0Reg54 = LDC_R2BYTE(LDC_BK0(0x54));
    pstLdcReg->nBk0Reg55 = LDC_R2BYTE(LDC_BK0(0x55));

    pstLdcReg->nBk0Reg60 = LDC_R2BYTE(LDC_BK0(0x60));
    pstLdcReg->nBk0Reg61 = LDC_R2BYTE(LDC_BK0(0x61));
    pstLdcReg->nBk0Reg62 = LDC_R2BYTE(LDC_BK0(0x62));
    pstLdcReg->nBk0Reg63 = LDC_R2BYTE(LDC_BK0(0x63));
    pstLdcReg->nBk0Reg64 = LDC_R2BYTE(LDC_BK0(0x64));
    pstLdcReg->nBk0Reg65 = LDC_R2BYTE(LDC_BK0(0x65));
    pstLdcReg->nBk0Reg66 = LDC_R2BYTE(LDC_BK0(0x66));
    pstLdcReg->nBk0Reg67 = LDC_R2BYTE(LDC_BK0(0x67));
    pstLdcReg->nBk0Reg68 = LDC_R2BYTE(LDC_BK0(0x68));
    pstLdcReg->nBk0Reg69 = LDC_R2BYTE(LDC_BK0(0x69));
    pstLdcReg->nBk0Reg6a = LDC_R2BYTE(LDC_BK0(0x6a));
    pstLdcReg->nBk0Reg6b = LDC_R2BYTE(LDC_BK0(0x6b));
    pstLdcReg->nBk0Reg6c = LDC_R2BYTE(LDC_BK0(0x6c));

    pstLdcReg->nBk0Reg71 = LDC_R2BYTE(LDC_BK0(0x71));
    pstLdcReg->nBk0Reg72 = LDC_R2BYTE(LDC_BK0(0x72));
    pstLdcReg->nBk0Reg73 = LDC_R2BYTE(LDC_BK0(0x73));
    pstLdcReg->nBk0Reg74 = LDC_R2BYTE(LDC_BK0(0x74));
    pstLdcReg->nBk0Reg75 = LDC_R2BYTE(LDC_BK0(0x75));

    pstLdcReg->nBk1Reg00 = LDC_R2BYTE(LDC_BK1(0x00));
    pstLdcReg->nBk1Reg01 = LDC_R2BYTE(LDC_BK1(0x01));
    pstLdcReg->nBk1Reg02 = LDC_R2BYTE(LDC_BK1(0x02));
    pstLdcReg->nBk1Reg03 = LDC_R2BYTE(LDC_BK1(0x03));
    pstLdcReg->nBk1Reg04 = LDC_R2BYTE(LDC_BK1(0x04));
    pstLdcReg->nBk1Reg05 = LDC_R2BYTE(LDC_BK1(0x05));
    pstLdcReg->nBk1Reg06 = LDC_R2BYTE(LDC_BK1(0x06));
    pstLdcReg->nBk1Reg07 = LDC_R2BYTE(LDC_BK1(0x07));
    pstLdcReg->nBk1Reg08 = LDC_R2BYTE(LDC_BK1(0x08));
    pstLdcReg->nBk1Reg09 = LDC_R2BYTE(LDC_BK1(0x09));
    pstLdcReg->nBk1Reg0a = LDC_R2BYTE(LDC_BK1(0x0a));
    pstLdcReg->nBk1Reg0b = LDC_R2BYTE(LDC_BK1(0x0b));
    pstLdcReg->nBk1Reg0c = LDC_R2BYTE(LDC_BK1(0x0c));
    pstLdcReg->nBk1Reg0d = LDC_R2BYTE(LDC_BK1(0x0d));
    pstLdcReg->nBk1Reg0e = LDC_R2BYTE(LDC_BK1(0x0e));
    pstLdcReg->nBk1Reg0f = LDC_R2BYTE(LDC_BK1(0x0f));

    pstLdcReg->nBk1Reg10 = LDC_R2BYTE(LDC_BK1(0x10));
    pstLdcReg->nBk1Reg11 = LDC_R2BYTE(LDC_BK1(0x11));
    pstLdcReg->nBk1Reg12 = LDC_R2BYTE(LDC_BK1(0x12));
    pstLdcReg->nBk1Reg13 = LDC_R2BYTE(LDC_BK1(0x13));

    return LDC_ERR_NONE;
}

static uint32 HAL_LDC_ResetModule(void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;

    pstLdcReg->tBk1Reg00.bk1_reg00_sw_rst = 0;

    HAL_LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);

    pstLdcReg->tBk1Reg00.bk1_reg00_sw_rst = 1;

    HAL_LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);

    return LDC_ERR_NONE;
}

uint32 HAL_LDC_InitModule(void)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    uint16 u16OpenInt = 0x0100;
    uint16 u16MaskInt = ~u16OpenInt;

    HAL_LDC_PreloadRegVal();

    pstLdcReg->tBk0Reg00.bk0_reg00_ldc_en = 1;
    pstLdcReg->tBk0Reg00.bk0_reg00_en_clk_ldc = 1;
    pstLdcReg->tBk0Reg00.bk0_reg00_clk_ldc_working_mgn = 0xF;
    pstLdcReg->tBk0Reg00.bk0_reg00_clk_ldc_idle_mgn = 0xF;
    pstLdcReg->tBk0Reg00.bk0_reg00_probe_sel = 0;
    LDC_W2BYTE(LDC_BK0(0x00), pstLdcReg->nBk0Reg00);

    pstLdcReg->tBk0Reg1b.bk0_reg1b_vsync_width = 0xC;
    LDC_W2BYTE(LDC_BK0(0x1b), pstLdcReg->nBk0Reg1b);

    pstLdcReg->tBk0Reg3d.bk0_reg3d_req_th = 0x00;
    pstLdcReg->tBk0Reg3d.bk0_reg3d_req_len = 0x40;
    pstLdcReg->tBk0Reg40.bk0_reg40_max_length_r0 = 0x20;
    pstLdcReg->tBk0Reg40.bk0_reg40_max_length_r1 = 0x20;
    pstLdcReg->tBk0Reg41.bk0_reg41_max_length_all = 0x40;
    LDC_W2BYTE(LDC_BK0(0x3d), pstLdcReg->nBk0Reg3d);
    LDC_W2BYTE(LDC_BK0(0x40), pstLdcReg->nBk0Reg40);
    LDC_W2BYTE(LDC_BK0(0x41), pstLdcReg->nBk0Reg41);

    pstLdcReg->tBk0Reg20.bk0_reg20_hp_cut_in_en0 = 0;
    pstLdcReg->tBk0Reg20.bk0_reg20_hp_cut_in_en1 = 0;
    LDC_W2BYTE(LDC_BK0(0x20), pstLdcReg->nBk0Reg20);

    pstLdcReg->tBk0Reg3d.bk0_reg3d_req_len = 0x38;
    LDC_W2BYTE(LDC_BK0(0x3d), pstLdcReg->nBk0Reg3d);

    pstLdcReg->tBk0Reg51.bk0_reg51_yreq_th = 0x38;
    pstLdcReg->tBk0Reg51.bk0_reg51_creq_th = 0x38;
    LDC_W2BYTE(LDC_BK0(0x51), pstLdcReg->nBk0Reg51);

    LDC_W2BYTE(LDC_REG_DUMMY, 0);
    LDC_W2BYTE(LDC_REG_CUR_INST_ID, 0);
    LDC_W2BYTE(LDC_REG_FRM_TRIG_FENCE, 0);
    LDC_W2BYTE(LDC_REG_BLK_TRIG_FENCE, 0);
    LDC_W2BYTE(LDC_REG_BLK_DONE_FENCE, 0);

    _ClrIrqCpuCmdq((void *)m_u32LdcRegBase, 0xFFFF);
    _MskIrqCpuCmdq((void *)m_u32LdcRegBase, u16MaskInt);
    _SelIrqCpuCmdq((void *)m_u32LdcRegBase, 0x1);

    return LDC_ERR_NONE;
}

uint32 HAL_LDC_UnInitModule(void)
{
    uint32 uVar1;

    uVar1 = m_u32LdcRegBase;
    *(volatile u16 *)(m_u32LdcRegBase + 0x2ec) = 0xffff;
    *(volatile u16 *)(uVar1 + 0x2d4) = 0xffff;
    *(volatile u16 *)(uVar1 + 0x2d8) = 0xffff;
    *(volatile u16 *)(uVar1 + 0x2c0) = 0xffff;
    *(volatile u16 *)(uVar1 + 0x2e8) = 0;
    *(volatile u16 *)(uVar1 + 0x2d0) = 0;
    (*(volatile u16 *)0xFD287ABC) = 0;
    m_stLdcReg.nBk0Reg00 = m_stLdcReg.nBk0Reg00 & 0x800a | 0x1f0;
    *(__typeof__(((LdcReg_t *)0)->tBk0Reg00) *)m_u32LdcRegBase = m_stLdcReg.tBk0Reg00;
    return 0;
}

uint32 HAL_LDC_SetFrameAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    DRV_LDC_FRM_ATTR *pstFrmAttr = (DRV_LDC_FRM_ATTR *)pAttr;
    uint32 u32ImgYAddrMiu = pstFrmAttr->u32ImgYAddr >> 5;
    uint32 u32ImgUAddrMiu = pstFrmAttr->u32ImgUAddr >> 5;
    uint32 u32ImgVAddrMiu = pstFrmAttr->u32ImgVAddr >> 5;

    m_u32CmdqBufPtr = (uint32)pvCmdBuf;
    if (pvCmdBuf == NULL)
        HAL_LDC_ResetModule(pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
    if ((u32ImgYAddrMiu == 0) || (u32ImgUAddrMiu == 0))
    {
        LDC_ERR(409, "Invalid buf addr Y[%x] U[%x]\r\n", pstFrmAttr->u32ImgYAddr, pstFrmAttr->u32ImgUAddr);
        return LDC_ERR_INVALID_ADDR;
    }
    if ((pstFrmAttr->u32InputFmt == 1) && (u32ImgVAddrMiu == 0))
    {
        LDC_ERR(414, "Invalid buf addr V[%x]\r\n", pstFrmAttr->u32ImgVAddr);
        return LDC_ERR_INVALID_ADDR;
    }
    pstLdcReg->tBk0Reg01.bk0_reg01_fb_mode = pstFrmAttr->u32FbWidthMode;
    switch (pstFrmAttr->u32FbWidthMode)
    {
        case 0:
            pstLdcReg->tBk0Reg12.bk0_reg12_share_fb_deep = 0x10;
            break;
        case 1:
            pstLdcReg->tBk0Reg12.bk0_reg12_share_fb_deep = 0x20;
            break;
        case 2:
            pstLdcReg->tBk0Reg12.bk0_reg12_share_fb_deep = 0x40;
            break;
        case 3:
            pstLdcReg->tBk0Reg12.bk0_reg12_share_fb_deep = 0x80;
            break;
        case 4:
            pstLdcReg->tBk0Reg12.bk0_reg12_share_fb_deep = 0x100;
            break;
        default:
            pstLdcReg->tBk0Reg12.bk0_reg12_share_fb_deep = 0x80;
            break;
    }
    pstLdcReg->tBk0Reg1a.bk0_reg1a_y_low_bound_ini = 0x80;
    pstLdcReg->tBk0Reg1a.bk0_reg1a_y_low_bound_ini_en = 1;
    pstLdcReg->tBk1Reg02.bk1_reg02_in_format = (pstFrmAttr->u32InputFmt == 0) ? 0 : 1;
    pstLdcReg->nBk1Reg05 = (uint16)u32ImgYAddrMiu;
    pstLdcReg->tBk1Reg06.bk1_reg06_src_y_addr_high = u32ImgYAddrMiu >> 16;
    pstLdcReg->nBk1Reg07 = (uint16)u32ImgUAddrMiu;
    pstLdcReg->tBk1Reg08.bk1_reg08_src_u_addr_high = u32ImgUAddrMiu >> 16;
    pstLdcReg->nBk1Reg09 = (uint16)u32ImgVAddrMiu;
    pstLdcReg->tBk1Reg0a.bk1_reg0a_src_v_addr_high = u32ImgVAddrMiu >> 16;
    pstLdcReg->tBk1Reg0b.bk1_reg0b_src_pitch = pstFrmAttr->u32ImgPitch;
    HAL_LDC_W2BYTE(LDC_BK0(0x01), pstLdcReg->nBk0Reg01);
    HAL_LDC_W2BYTE(LDC_BK0(0x12), pstLdcReg->nBk0Reg12);
    HAL_LDC_W2BYTE(LDC_BK0(0x1a), pstLdcReg->nBk0Reg1a);
    HAL_LDC_W2BYTE(LDC_BK1(0x02), pstLdcReg->nBk1Reg02);
    HAL_LDC_W2BYTE(LDC_BK1(0x05), pstLdcReg->nBk1Reg05);
    HAL_LDC_W2BYTE(LDC_BK1(0x06), pstLdcReg->nBk1Reg06);
    HAL_LDC_W2BYTE(LDC_BK1(0x07), pstLdcReg->nBk1Reg07);
    HAL_LDC_W2BYTE(LDC_BK1(0x08), pstLdcReg->nBk1Reg08);
    HAL_LDC_W2BYTE(LDC_BK1(0x09), pstLdcReg->nBk1Reg09);
    HAL_LDC_W2BYTE(LDC_BK1(0x0a), pstLdcReg->nBk1Reg0a);
    HAL_LDC_W2BYTE(LDC_BK1(0x0b), pstLdcReg->nBk1Reg0b);
    return LDC_ERR_NONE;
}

static uint32 HAL_LDC_SetBlockAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    DRV_LDC_BLK_ATTR *pstBlkAttr = (DRV_LDC_BLK_ATTR *)pAttr;

    pstLdcReg->tBk0Reg01.bk0_reg01_grab_en = 0;

    pstLdcReg->tBk0Reg02.bk0_reg02_init_x_ofst = 0;
    pstLdcReg->tBk0Reg03.bk0_reg03_init_y_ofst = 0;
    pstLdcReg->tBk0Reg04.bk0_reg04_proc_x_start = 0;
    pstLdcReg->tBk0Reg05.bk0_reg05_proc_y_start = 0;

    pstLdcReg->tBk0Reg06.bk0_reg06_in_x_start = 0;
    pstLdcReg->tBk0Reg07.bk0_reg07_in_y_start = 0;
    pstLdcReg->tBk0Reg08.bk0_reg08_in_grab_w = 0;
    pstLdcReg->tBk0Reg09.bk0_reg09_in_grab_h = 0;

    pstLdcReg->tBk0Reg0a.bk0_reg0a_out_crop_en = pstBlkAttr->bOutCrop;
    pstLdcReg->tBk0Reg0a.bk0_reg0a_scl_busy_chk = 1;
    pstLdcReg->tBk0Reg0a.bk0_reg0a_out_line_blanking = 0;

    pstLdcReg->tBk0Reg0b.bk0_reg0b_in_frm_w = pstBlkAttr->u32InputW;
    pstLdcReg->tBk0Reg0c.bk0_reg0b_in_frm_h = pstBlkAttr->u32InputH;

    pstLdcReg->tBk0Reg0d.bk0_reg0d_out_crop_x_start = pstBlkAttr->u32OutputStX;
    pstLdcReg->tBk0Reg0e.bk0_reg0e_out_crop_y_start = pstBlkAttr->u32OutputStY;
    pstLdcReg->tBk0Reg0f.bk0_reg0f_out_crop_w = pstBlkAttr->u32OutputW;
    pstLdcReg->tBk0Reg10.bk0_reg10_out_crop_h = pstBlkAttr->u32OutputH;

    pstLdcReg->tBk0Reg11.bk0_reg11_bound_ext = 0;
    pstLdcReg->tBk0Reg11.bk0_reg11_uv_ovf_val = 0;
    pstLdcReg->tBk0Reg11.bk0_reg11_eol_rst_load_fsm = 1;
    pstLdcReg->tBk0Reg11.bk0_reg11_extra_buf_en = 0;
    pstLdcReg->tBk0Reg11.bk0_reg11_fb_margin = 0;

    pstLdcReg->tBk0Reg13.bk0_reg13_bicubic_int_en = 1;
    pstLdcReg->tBk0Reg13.bk0_reg13_utility_tbl_en = 0;
    pstLdcReg->tBk0Reg13.bk0_reg13_x_scale_ratio = 0;
    pstLdcReg->tBk0Reg13.bk0_reg13_y_scale_ratio = 0;
    pstLdcReg->tBk0Reg13.bk0_reg13_x_delta_base = pstBlkAttr->u32DeltaBaseX;
    pstLdcReg->tBk0Reg13.bk0_reg13_y_delta_base = pstBlkAttr->u32DeltaBaseY;

    pstLdcReg->tBk0Reg14.bk0_reg14_y_src_offset = 0;
    pstLdcReg->tBk0Reg14.bk0_reg14_y_tgt_offset = 0;
    pstLdcReg->tBk0Reg15.bk0_reg15_y_out_clip_high_thd = 0xFF;
    pstLdcReg->tBk0Reg15.bk0_reg15_y_out_clip_low_thd = 0;
    pstLdcReg->tBk0Reg16.bk0_reg16_u_src_offset = 0;
    pstLdcReg->tBk0Reg16.bk0_reg16_u_tgt_offset = 0;
    pstLdcReg->tBk0Reg17.bk0_reg17_u_out_clip_high_thd = 0xFF;
    pstLdcReg->tBk0Reg17.bk0_reg17_u_out_clip_low_thd = 0;
    pstLdcReg->tBk0Reg18.bk0_reg18_v_src_offset = 0;
    pstLdcReg->tBk0Reg18.bk0_reg18_v_tgt_offset = 0;
    pstLdcReg->tBk0Reg19.bk0_reg19_v_out_clip_high_thd = 0xFF;
    pstLdcReg->tBk0Reg19.bk0_reg19_v_out_clip_low_thd = 0;

    pstLdcReg->tBk1Reg02.bk1_reg02_fifo_thd = 0x24;

    pstLdcReg->tBk1Reg0c.bk1_reg0c_src_x_start = pstBlkAttr->u32InputStX;
    pstLdcReg->tBk1Reg0d.bk1_reg0d_src_y_start = pstBlkAttr->u32InputStY;
    pstLdcReg->tBk1Reg0e.bk1_reg0e_src_width = pstBlkAttr->u32InputW;
    pstLdcReg->tBk1Reg0f.bk1_reg0f_src_height = pstBlkAttr->u32InputH;

    HAL_LDC_W2BYTE(LDC_BK0(0x01), pstLdcReg->nBk0Reg01);
    HAL_LDC_W2BYTE(LDC_BK0(0x02), pstLdcReg->nBk0Reg02);
    HAL_LDC_W2BYTE(LDC_BK0(0x03), pstLdcReg->nBk0Reg03);
    HAL_LDC_W2BYTE(LDC_BK0(0x04), pstLdcReg->nBk0Reg04);
    HAL_LDC_W2BYTE(LDC_BK0(0x05), pstLdcReg->nBk0Reg05);
    HAL_LDC_W2BYTE(LDC_BK0(0x06), pstLdcReg->nBk0Reg06);
    HAL_LDC_W2BYTE(LDC_BK0(0x07), pstLdcReg->nBk0Reg07);
    HAL_LDC_W2BYTE(LDC_BK0(0x08), pstLdcReg->nBk0Reg08);
    HAL_LDC_W2BYTE(LDC_BK0(0x09), pstLdcReg->nBk0Reg09);
    HAL_LDC_W2BYTE(LDC_BK0(0x0a), pstLdcReg->nBk0Reg0a);
    HAL_LDC_W2BYTE(LDC_BK0(0x0b), pstLdcReg->nBk0Reg0b);
    HAL_LDC_W2BYTE(LDC_BK0(0x0c), pstLdcReg->nBk0Reg0c);
    HAL_LDC_W2BYTE(LDC_BK0(0x0d), pstLdcReg->nBk0Reg0d);
    HAL_LDC_W2BYTE(LDC_BK0(0x0e), pstLdcReg->nBk0Reg0e);
    HAL_LDC_W2BYTE(LDC_BK0(0x0f), pstLdcReg->nBk0Reg0f);
    HAL_LDC_W2BYTE(LDC_BK0(0x10), pstLdcReg->nBk0Reg10);
    HAL_LDC_W2BYTE(LDC_BK0(0x11), pstLdcReg->nBk0Reg11);
    HAL_LDC_W2BYTE(LDC_BK0(0x12), pstLdcReg->nBk0Reg12);
    HAL_LDC_W2BYTE(LDC_BK0(0x13), pstLdcReg->nBk0Reg13);
    HAL_LDC_W2BYTE(LDC_BK0(0x14), pstLdcReg->nBk0Reg14);
    HAL_LDC_W2BYTE(LDC_BK0(0x15), pstLdcReg->nBk0Reg15);
    HAL_LDC_W2BYTE(LDC_BK0(0x16), pstLdcReg->nBk0Reg16);
    HAL_LDC_W2BYTE(LDC_BK0(0x17), pstLdcReg->nBk0Reg17);
    HAL_LDC_W2BYTE(LDC_BK0(0x18), pstLdcReg->nBk0Reg18);
    HAL_LDC_W2BYTE(LDC_BK0(0x19), pstLdcReg->nBk0Reg19);

    HAL_LDC_W2BYTE(LDC_BK1(0x02), pstLdcReg->nBk1Reg02);
    HAL_LDC_W2BYTE(LDC_BK1(0x0c), pstLdcReg->nBk1Reg0c);
    HAL_LDC_W2BYTE(LDC_BK1(0x0d), pstLdcReg->nBk1Reg0d);
    HAL_LDC_W2BYTE(LDC_BK1(0x0e), pstLdcReg->nBk1Reg0e);
    HAL_LDC_W2BYTE(LDC_BK1(0x0f), pstLdcReg->nBk1Reg0f);

    return LDC_ERR_NONE;
}

static uint32 HAL_LDC_UpdatePosTable(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    DRV_LDC_BLK_ATTR *pstBlkAttr = (DRV_LDC_BLK_ATTR *)pAttr;
    uint32 u32TblAddrMiu = pstBlkAttr->u32PosTblAddr >> 5;

    if (u32TblAddrMiu == 0)
    {
        LDC_ERR(583, "Invalid buf addr [%x]\r\n", pstBlkAttr->u32PosTblAddr);
        return LDC_ERR_INVALID_ADDR;
    }

    pstLdcReg->nBk1Reg10 = (uint16)u32TblAddrMiu;
    pstLdcReg->tBk1Reg11.bk1_reg11_pos_tbl_addr_high = u32TblAddrMiu >> 16;

    HAL_LDC_W2BYTE(LDC_BK1(0x10), pstLdcReg->nBk1Reg10);
    HAL_LDC_W2BYTE(LDC_BK1(0x11), pstLdcReg->nBk1Reg11);

    return LDC_ERR_NONE;
}

static uint32 HAL_LDC_UpdateDeltaTable(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    DRV_LDC_BLK_ATTR *pstBlkAttr = (DRV_LDC_BLK_ATTR *)pAttr;
    uint32 u32TblAddrMiu = pstBlkAttr->u32DeltaTblAddr >> 5;

    if (u32TblAddrMiu == 0)
    {
        LDC_ERR(607, "Invalid buf addr [%x]\r\n", pstBlkAttr->u32DeltaTblAddr);
        return LDC_ERR_INVALID_ADDR;
    }

    pstLdcReg->tBk1Reg02.bk1_reg02_load_delta_tbl_en = 1;

    pstLdcReg->nBk1Reg03 = (uint16)u32TblAddrMiu;
    pstLdcReg->tBk1Reg04.bk1_reg04_delta_tbl_addr_high = u32TblAddrMiu >> 16;

    HAL_LDC_W2BYTE(LDC_BK1(0x02), pstLdcReg->nBk1Reg02);
    HAL_LDC_W2BYTE(LDC_BK1(0x03), pstLdcReg->nBk1Reg03);
    HAL_LDC_W2BYTE(LDC_BK1(0x04), pstLdcReg->nBk1Reg04);

    return LDC_ERR_NONE;
}

static uint32 HAL_LDC_UpdateDataMask(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    DRV_LDC_BLK_ATTR *pstBlkAttr = (DRV_LDC_BLK_ATTR *)pAttr;
    uint32 u32TblAddrMiu = pstBlkAttr->u32MaskTblAddr >> 5;

    pstLdcReg->tBk1Reg02.bk1_reg02_data_mask_en = pstBlkAttr->bMaskTblEn;

    HAL_LDC_W2BYTE(LDC_BK1(0x02), pstLdcReg->nBk1Reg02);

    if (pstBlkAttr->bMaskTblEn)
    {
        if (u32TblAddrMiu == 0)
        {
            LDC_ERR(640, "Invalid buf addr [%x]\r\n", pstBlkAttr->u32MaskTblAddr);
            return LDC_ERR_INVALID_ADDR;
        }

        pstLdcReg->nBk1Reg12 = (uint16)u32TblAddrMiu;
        pstLdcReg->tBk1Reg13.bk1_reg13_mask_tbl_addr_high = u32TblAddrMiu >> 16;

        HAL_LDC_W2BYTE(LDC_BK1(0x12), pstLdcReg->nBk1Reg12);
        HAL_LDC_W2BYTE(LDC_BK1(0x13), pstLdcReg->nBk1Reg13);
    }

    return LDC_ERR_NONE;
}

uint32 HAL_LDC_SetBlockAttrEx(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    uint32 u32Ret = LDC_ERR_NONE;

    u32Ret |= HAL_LDC_UpdatePosTable(pAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
    u32Ret |= HAL_LDC_UpdateDeltaTable(pAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
    u32Ret |= HAL_LDC_UpdateDataMask(pAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
    u32Ret |= HAL_LDC_SetBlockAttr(pAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
    return u32Ret;
}

uint32 HAL_LDC_SetWdmaMiuPriorityAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    DRV_LDC_WDMA_MIU_PRIO_ATTR *pstMiuPrioAttr = (DRV_LDC_WDMA_MIU_PRIO_ATTR *)pAttr;

    pstLdcReg->tBk0Reg20.bk0_reg20_hp_cut_in_en0 = pstMiuPrioAttr->u32HpCutInEn0;
    pstLdcReg->tBk0Reg20.bk0_reg20_hp_cut_in_en1 = pstMiuPrioAttr->u32HpCutInEn1;
    pstLdcReg->tBk0Reg20.bk0_reg20_hp_mask = pstMiuPrioAttr->u32HpMask;
    pstLdcReg->tBk0Reg20.bk0_reg20_req_mask = pstMiuPrioAttr->u32ReqMaskY;
    pstLdcReg->tBk0Reg20.bk0_reg20_last_ctrl = pstMiuPrioAttr->u32LastCtrlY;
    pstLdcReg->tBk0Reg22.bk0_reg22_uv_req_mask = pstMiuPrioAttr->u32ReqMaskUV;
    pstLdcReg->tBk0Reg22.bk0_reg22_uv_last_ctrl = pstMiuPrioAttr->u32LastCtrlUV;
    pstLdcReg->tBk0Reg23.bk0_reg23_req_len_c = pstMiuPrioAttr->u32ReqLenUV;
    pstLdcReg->tBk0Reg23.bk0_reg23_req_th_c = pstMiuPrioAttr->u32ReqThdUV;
    pstLdcReg->tBk0Reg3c.bk0_reg3c_force_priority = pstMiuPrioAttr->u32ForcePrioEn;
    pstLdcReg->tBk0Reg3c.bk0_reg3c_force_priority_by_wf = pstMiuPrioAttr->u32ForcePrioByWfEn;
    pstLdcReg->tBk0Reg3c.bk0_reg3c_priority_by_wf = pstMiuPrioAttr->u32PrioByWfEn;
    pstLdcReg->tBk0Reg3c.bk0_reg3c_pri_thd = pstMiuPrioAttr->u32PrioThd;
    pstLdcReg->tBk0Reg3d.bk0_reg3d_req_th = pstMiuPrioAttr->u32ReqThdY;
    pstLdcReg->tBk0Reg3d.bk0_reg3d_req_len = pstMiuPrioAttr->u32ReqLenY;
    pstLdcReg->tBk0Reg40.bk0_reg40_max_length_r0 = pstMiuPrioAttr->u32MaxLenR0;
    pstLdcReg->tBk0Reg40.bk0_reg40_max_length_r1 = pstMiuPrioAttr->u32MaxLenR1;
    pstLdcReg->tBk0Reg41.bk0_reg41_max_length_all = pstMiuPrioAttr->u32MaxLenAll;
    pstLdcReg->tBk0Reg42.bk0_reg42_hp_cut_min0 = pstMiuPrioAttr->u32HpCutMin0;
    pstLdcReg->tBk0Reg42.bk0_reg42_hp_cut_min1 = pstMiuPrioAttr->u32HpCutMin1;
    pstLdcReg->tBk0Reg50.bk0_reg50_ldc_priority = pstMiuPrioAttr->u32LdcPrio;
    HAL_LDC_W2BYTE(LDC_BK0(0x20), pstLdcReg->nBk0Reg20);
    HAL_LDC_W2BYTE(LDC_BK0(0x22), pstLdcReg->nBk0Reg22);
    HAL_LDC_W2BYTE(LDC_BK0(0x23), pstLdcReg->nBk0Reg23);
    HAL_LDC_W2BYTE(LDC_BK0(0x3c), pstLdcReg->nBk0Reg3c);
    HAL_LDC_W2BYTE(LDC_BK0(0x3d), pstLdcReg->nBk0Reg3d);
    HAL_LDC_W2BYTE(LDC_BK0(0x40), pstLdcReg->nBk0Reg40);
    HAL_LDC_W2BYTE(LDC_BK0(0x41), pstLdcReg->nBk0Reg41);
    HAL_LDC_W2BYTE(LDC_BK0(0x42), pstLdcReg->nBk0Reg42);
    HAL_LDC_W2BYTE(LDC_BK0(0x50), pstLdcReg->nBk0Reg50);
    return LDC_ERR_NONE;
}

uint32 HAL_LDC_SetWdmaCscAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    DRV_LDC_WDMA_CSC_ATTR *pstCscAttr = (DRV_LDC_WDMA_CSC_ATTR *)pAttr;

    pstLdcReg->tBk0Reg60.bk0_reg60_mdma_cbs_bri = pstCscAttr->u32CbsBri;
    pstLdcReg->tBk0Reg60.bk0_reg60_mdma_cbs_clamp_mode = pstCscAttr->u32CbsClampMode;
    pstLdcReg->tBk0Reg61.bk0_reg61_mdma_csc_y2r_en = pstCscAttr->u32CscY2rEn;
    pstLdcReg->tBk0Reg61.bk0_reg61_mdma_csc_y2r_y_ofset8 = pstCscAttr->u32CscY2rYOfst8;
    pstLdcReg->tBk0Reg62.bk0_reg62_mdma_csc_y2r_cb_ofset8 = pstCscAttr->u32CscY2rCbOfst8;
    pstLdcReg->tBk0Reg62.bk0_reg62_mdma_csc_y2r_cr_ofset8 = pstCscAttr->u32CscY2rCrOfst8;
    pstLdcReg->tBk0Reg63.bk0_reg63_mdma_csc_y2r_a11 = pstCscAttr->u32CscY2rA11;
    pstLdcReg->tBk0Reg64.bk0_reg64_mdma_csc_y2r_a12 = pstCscAttr->u32CscY2rA12;
    pstLdcReg->tBk0Reg65.bk0_reg65_mdma_csc_y2r_a13 = pstCscAttr->u32CscY2rA13;
    pstLdcReg->tBk0Reg66.bk0_reg66_mdma_csc_y2r_a21 = pstCscAttr->u32CscY2rA21;
    pstLdcReg->tBk0Reg67.bk0_reg67_mdma_csc_y2r_a22 = pstCscAttr->u32CscY2rA22;
    pstLdcReg->tBk0Reg68.bk0_reg68_mdma_csc_y2r_a23 = pstCscAttr->u32CscY2rA23;
    pstLdcReg->tBk0Reg69.bk0_reg69_mdma_csc_y2r_a31 = pstCscAttr->u32CscY2rA31;
    pstLdcReg->tBk0Reg6a.bk0_reg6a_mdma_csc_y2r_a32 = pstCscAttr->u32CscY2rA32;
    pstLdcReg->tBk0Reg6b.bk0_reg6b_mdma_csc_y2r_a33 = pstCscAttr->u32CscY2rA33;
    HAL_LDC_W2BYTE(LDC_BK0(0x60), pstLdcReg->nBk0Reg60);
    HAL_LDC_W2BYTE(LDC_BK0(0x61), pstLdcReg->nBk0Reg61);
    HAL_LDC_W2BYTE(LDC_BK0(0x62), pstLdcReg->nBk0Reg62);
    HAL_LDC_W2BYTE(LDC_BK0(0x63), pstLdcReg->nBk0Reg63);
    HAL_LDC_W2BYTE(LDC_BK0(0x64), pstLdcReg->nBk0Reg64);
    HAL_LDC_W2BYTE(LDC_BK0(0x65), pstLdcReg->nBk0Reg65);
    HAL_LDC_W2BYTE(LDC_BK0(0x66), pstLdcReg->nBk0Reg66);
    HAL_LDC_W2BYTE(LDC_BK0(0x67), pstLdcReg->nBk0Reg67);
    HAL_LDC_W2BYTE(LDC_BK0(0x68), pstLdcReg->nBk0Reg68);
    HAL_LDC_W2BYTE(LDC_BK0(0x69), pstLdcReg->nBk0Reg69);
    HAL_LDC_W2BYTE(LDC_BK0(0x6a), pstLdcReg->nBk0Reg6a);
    HAL_LDC_W2BYTE(LDC_BK0(0x6b), pstLdcReg->nBk0Reg6b);
    return LDC_ERR_NONE;
}

uint32 HAL_LDC_SetWdmaAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    DRV_LDC_WDMA_ATTR *pstWdmaAttr = (DRV_LDC_WDMA_ATTR *)pAttr;
    uint32 u32ImgYAddrMiu = pstWdmaAttr->u32WdmaYAddr >> 3;
    uint32 u32ImgUAddrMiu = pstWdmaAttr->u32WdmaUAddr >> 3;
    uint32 u32ImgVAddrMiu = pstWdmaAttr->u32WdmaVAddr >> 3;

    if (u32ImgYAddrMiu == 0)
    {
        LDC_ERR(780, "Invalid buf addr [%x]\r\n", pstWdmaAttr->u32WdmaYAddr);
        return LDC_ERR_INVALID_ADDR;
    }
    pstLdcReg->tBk0Reg20.bk0_reg20_mdma_argb_mode = ((pstWdmaAttr->u32WdmaOutFmt == 5) || (pstWdmaAttr->u32WdmaOutFmt == 6)) ? 1 : 0;
    pstLdcReg->tBk0Reg20.bk0_reg20_422_pack = (pstWdmaAttr->u32WdmaOutFmt == 2) ? 1 : 0;
    pstLdcReg->tBk0Reg20.bk0_reg20_dma_en = pstWdmaAttr->u32WdmaEn;
    if (pstWdmaAttr->u32WdmaOutFmt == 5)
    {
        pstLdcReg->tBk0Reg21.bk0_reg21_444_y_location = 1;
        pstLdcReg->tBk0Reg21.bk0_reg21_444_u_location = 0;
        pstLdcReg->tBk0Reg21.bk0_reg21_444_v_location = 2;
    }
    else if (pstWdmaAttr->u32WdmaOutFmt == 6)
    {
        pstLdcReg->tBk0Reg21.bk0_reg21_444_y_location = 2;
        pstLdcReg->tBk0Reg21.bk0_reg21_444_u_location = 3;
        pstLdcReg->tBk0Reg21.bk0_reg21_444_v_location = 1;
    }
    else
    {
        pstLdcReg->tBk0Reg21.bk0_reg21_444_y_location = 0;
        pstLdcReg->tBk0Reg21.bk0_reg21_444_u_location = 0;
        pstLdcReg->tBk0Reg21.bk0_reg21_444_v_location = 0;
    }
    pstLdcReg->tBk0Reg22.bk0_reg22_420_planer_md = (pstWdmaAttr->u32WdmaOutFmt == 1) ? 1 : 0;
    pstLdcReg->tBk0Reg22.bk0_reg22_422_sep = (pstWdmaAttr->u32WdmaOutFmt == 3) ? 1 : 0;
    pstLdcReg->tBk0Reg22.bk0_reg22_422_planer = (pstWdmaAttr->u32WdmaOutFmt == 4) ? 1 : 0;
    pstLdcReg->tBk0Reg22.bk0_reg22_uv_inv = 0;
    pstLdcReg->tBk0Reg22.bk0_reg22_c_filter = 4;
    pstLdcReg->tBk0Reg22.bk0_reg22_422to420_md = (pstWdmaAttr->u32WdmaOutFmt <= 2) ? 1 : 0;
    pstLdcReg->tBk0Reg22.bk0_reg22_10to8_md = 1;
    pstLdcReg->nBk0Reg24 = (uint16)u32ImgYAddrMiu;
    pstLdcReg->tBk0Reg25.bk0_reg25_base_y_adr0_high = u32ImgYAddrMiu >> 16;
    pstLdcReg->nBk0Reg26 = (uint16)u32ImgUAddrMiu;
    pstLdcReg->tBk0Reg27.bk0_reg27_base_c_adr0_high = u32ImgUAddrMiu >> 16;
    pstLdcReg->nBk0Reg28 = (uint16)u32ImgVAddrMiu;
    pstLdcReg->tBk0Reg29.bk0_reg29_base_v_adr0_high = u32ImgVAddrMiu >> 16;
    pstLdcReg->tBk0Reg3c.bk0_reg3c_idx_md = 0;
    pstLdcReg->tBk0Reg3c.bk0_reg3c_ldcw_miu_sel = pstWdmaAttr->u32WdmaMiuSel;
    pstLdcReg->nBk0Reg3e = pstWdmaAttr->u32WdmaHSize;
    pstLdcReg->nBk0Reg3f = pstWdmaAttr->u32WdmaVSize;
    pstLdcReg->tBk0Reg43.bk0_reg43_lf_en = pstWdmaAttr->u32LnOfstEn;
    pstLdcReg->nBk0Reg4c = ((pstWdmaAttr->u32WdmaOutFmt == 5) || (pstWdmaAttr->u32WdmaOutFmt == 6)) ? (pstWdmaAttr->u32YLineOfst >> 2)
    : ((pstWdmaAttr->u32WdmaOutFmt == 2) ? (pstWdmaAttr->u32YLineOfst >> 1) : pstWdmaAttr->u32YLineOfst);
    pstLdcReg->nBk0Reg4d = ((pstWdmaAttr->u32WdmaOutFmt == 5) || (pstWdmaAttr->u32WdmaOutFmt == 6) || (pstWdmaAttr->u32WdmaOutFmt == 2)) ? 0 : pstWdmaAttr->u32UVLineOfst;
    pstLdcReg->tBk0Reg50.bk0_reg50_ldcr_miu_sel = pstWdmaAttr->u32WdmaMiuSel;
    pstLdcReg->tBk0Reg50.bk0_reg50_h_mirror = pstWdmaAttr->u32HMirrorEn;
    pstLdcReg->tBk0Reg50.bk0_reg50_v_flip = pstWdmaAttr->u32VFlipEn;
    pstLdcReg->tBk0Reg50.bk0_reg50_444_pack = ((pstWdmaAttr->u32WdmaOutFmt == 5) || (pstWdmaAttr->u32WdmaOutFmt == 6)) ? 1 : 0;
    HAL_LDC_W2BYTE(LDC_BK0(0x20), pstLdcReg->nBk0Reg20);
    HAL_LDC_W2BYTE(LDC_BK0(0x21), pstLdcReg->nBk0Reg21);
    HAL_LDC_W2BYTE(LDC_BK0(0x22), pstLdcReg->nBk0Reg22);
    HAL_LDC_W2BYTE(LDC_BK0(0x24), pstLdcReg->nBk0Reg24);
    HAL_LDC_W2BYTE(LDC_BK0(0x25), pstLdcReg->nBk0Reg25);
    HAL_LDC_W2BYTE(LDC_BK0(0x26), pstLdcReg->nBk0Reg26);
    HAL_LDC_W2BYTE(LDC_BK0(0x27), pstLdcReg->nBk0Reg27);
    HAL_LDC_W2BYTE(LDC_BK0(0x28), pstLdcReg->nBk0Reg28);
    HAL_LDC_W2BYTE(LDC_BK0(0x29), pstLdcReg->nBk0Reg29);
    HAL_LDC_W2BYTE(LDC_BK0(0x3c), pstLdcReg->nBk0Reg3c);
    HAL_LDC_W2BYTE(LDC_BK0(0x3e), pstLdcReg->nBk0Reg3e);
    HAL_LDC_W2BYTE(LDC_BK0(0x3f), pstLdcReg->nBk0Reg3f);
    HAL_LDC_W2BYTE(LDC_BK0(0x43), pstLdcReg->nBk0Reg43);
    HAL_LDC_W2BYTE(LDC_BK0(0x4c), pstLdcReg->nBk0Reg4c);
    HAL_LDC_W2BYTE(LDC_BK0(0x4d), pstLdcReg->nBk0Reg4d);
    HAL_LDC_W2BYTE(LDC_BK0(0x50), pstLdcReg->nBk0Reg50);
    return LDC_ERR_NONE;
}

uint32 HAL_LDC_TrigDeWrap(void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    uint16 u16OrigMask;

    HAL_LDC_W2BYTE(LDC_BK1(0x3b), 0xFFFF);
    u16OrigMask = LDC_R2BYTE(LDC_REG_MIU_CLIENT_MASK(m_u32MiuRegBase));
    u16OrigMask &= ~LDC_MIU_CLIENT_LDC;
    HAL_LDC_W2BYTE(LDC_REG_MIU_CLIENT_MASK(m_u32MiuRegBase), u16OrigMask);
    pstLdcReg->tBk1Reg00.bk1_reg00_sw_rst = 1;
    HAL_LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    HAL_LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    HAL_LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    HAL_LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    HAL_LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    pstLdcReg->tBk1Reg01.bk1_reg01_fisheye_go = 1;
    HAL_LDC_W2BYTE(LDC_BK1(0x01), pstLdcReg->nBk1Reg01);
    pstLdcReg->tBk1Reg01.bk1_reg01_fisheye_go = 0;
    return LDC_ERR_NONE;
}

uint32 HAL_LDC_ReTrigDeWrap(void)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    uint16 u16OrigMask;
    uint16 u16MaskLdcClient;

    u16OrigMask = LDC_R2BYTE(LDC_REG_MIU_CLIENT_MASK(m_u32MiuRegBase));
    u16MaskLdcClient = u16OrigMask | LDC_MIU_CLIENT_LDC;
    LDC_W2BYTE(LDC_REG_MIU_CLIENT_MASK(m_u32MiuRegBase), u16MaskLdcClient);

    pstLdcReg->tBk1Reg00.bk1_reg00_sw_rst = 0;

    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);

    pstLdcReg->tBk1Reg00.bk1_reg00_sw_rst = 1;

    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);

    LDC_W2BYTE(LDC_REG_MIU_CLIENT_MASK(m_u32MiuRegBase), u16OrigMask);

    pstLdcReg->tBk1Reg01.bk1_reg01_fisheye_go = 1;

    LDC_W2BYTE(LDC_BK1(0x01), pstLdcReg->nBk1Reg01);

    pstLdcReg->tBk1Reg01.bk1_reg01_fisheye_go = 0;

    return LDC_ERR_NONE;
}

uint32 HAL_LDC_GetCurExecInstId(void)
{
    return (u32)(*(volatile u16 *)0xFD287B4C);
}

uint32 HAL_LDC_GetFrameFence(uint16 *pu16TrigFence)
{
    if (pu16TrigFence != NULL)
    {
        *pu16TrigFence = (*(volatile u16 *)0xFD287B50);
    }
    return 0;
}

uint32 HAL_LDC_GetBlockFence(uint16 *pu16TrigFence, uint16 *pu16DoneFence)
{
    if (pu16TrigFence != NULL)
    {
        *pu16TrigFence = (*(volatile u16 *)0xFD2878D8);
    }
    if (pu16DoneFence != NULL)
    {
        *pu16DoneFence = (*(volatile u16 *)0xFD2878E0);
    }
    return 0;
}

uint32 HAL_LDC_DumpSram(uint32 u32SramSel, uint32 u32SramIdx, uint32 u32SramBits, uint16 *pu16Data0, uint16 *pu16Data1)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    uint16 u16SramData0 = 0;
    uint16 u16SramData1 = 0;

    pstLdcReg->tBk1Reg41.bk1_reg41_sram_sel = u32SramSel;
    pstLdcReg->tBk1Reg41.bk1_reg41_sram_rw_sel = 0;

    LDC_W2BYTE(LDC_BK1(0x41), pstLdcReg->nBk1Reg41);

    pstLdcReg->nBk1Reg42 = u32SramIdx;
    LDC_W2BYTE(LDC_BK1(0x42), pstLdcReg->nBk1Reg42);

    pstLdcReg->tBk1Reg40.bk1_reg40_sram_access_en = 1;
    LDC_W2BYTE(LDC_BK1(0x40), pstLdcReg->nBk1Reg40);

    if (u32SramBits <= 16)
    {
        u16SramData0 = LDC_R2BYTE(LDC_BK1(0x4b));
    }
    else if (u32SramBits <= 32)
    {
        u16SramData0 = LDC_R2BYTE(LDC_BK1(0x4b));
        u16SramData1 = LDC_R2BYTE(LDC_BK1(0x4c));
    }

    if (pu16Data0)
    {
        *pu16Data0 = u16SramData0;
    }

    if (pu16Data1)
    {
        *pu16Data1 = u16SramData1;
    }

    return LDC_ERR_NONE;
}

uint32 HAL_LDC_ProbeDebugBus(uint16 *pu16Data0, uint16 *pu16Data1, uint16 *pu16Data2, uint16 *pu16Data3)
{
    LdcReg_t *pstLdcReg = &m_stLdcReg;
    uint16 u16BusData0, u16BusData1, u16BusData2, u16BusData3;

    pstLdcReg->tBk0Reg00.bk0_reg00_ldc_en = 1;
    pstLdcReg->tBk0Reg00.bk0_reg00_en_clk_ldc = 1;
    pstLdcReg->tBk0Reg00.bk0_reg00_clk_ldc_working_mgn = 0xF;
    pstLdcReg->tBk0Reg00.bk0_reg00_clk_ldc_idle_mgn = 0xF;
    pstLdcReg->tBk0Reg00.bk0_reg00_probe_sel = 1;

    LDC_W2BYTE(LDC_BK0(0x00), pstLdcReg->nBk0Reg00);

    u16BusData0 = LDC_R2BYTE(LDC_BK0(0x54));
    u16BusData1 = LDC_R2BYTE(LDC_BK0(0x55));

    pstLdcReg->tBk0Reg00.bk0_reg00_probe_sel = 2;
    LDC_W2BYTE(LDC_BK0(0x00), pstLdcReg->nBk0Reg00);

    u16BusData2 = LDC_R2BYTE(LDC_BK0(0x54));
    u16BusData3 = LDC_R2BYTE(LDC_BK0(0x55));

    pstLdcReg->tBk0Reg00.bk0_reg00_probe_sel = 0;
    LDC_W2BYTE(LDC_BK0(0x00), pstLdcReg->nBk0Reg00);

    if (pu16Data0)
    {
        *pu16Data0 = u16BusData0;
    }

    if (pu16Data1)
    {
        *pu16Data1 = u16BusData1;
    }

    if (pu16Data2)
    {
        *pu16Data2 = u16BusData2;
    }

    if (pu16Data3)
    {
        *pu16Data3 = u16BusData3;
    }

    return LDC_ERR_NONE;
}

uint32 HAL_LDC_ISR(void)
{
    uint32 ret = LDC_ERR_NONE;
    uint16 u16IrqStatus;

    u16IrqStatus = LDC_R2BYTE(LDC_BK1(0x33));

    LDC_W2BYTE(LDC_BK1(0x30), 0xFFFF);
    LDC_W2BYTE(LDC_BK1(0x35), 0xFFFF);
    LDC_W2BYTE(LDC_BK1(0x30), 0xFEFF);

    if (u16IrqStatus & LDC_IRQ_FRM_DONE)
    {
        if (m_u32CmdqBufPtr)
            LDC_W2BYTE(LDC_REG_DUMMY, 1);
    }
    else if (u16IrqStatus & LDC_IRQ_ERR_MASK)
    {
        LDC_ERR(1118, "Error INT [%x]\r\n", u16IrqStatus);
        ret = 2;
    }

    return ret;
}

void HAL_LDC_SetClockRate(uint32 u32ClkRate)
{
    u16 u16Reg = (*(volatile u16 *)0xFD20714C) & 0xffe3;

    switch (u32ClkRate)
    {
        case 0:
            u16Reg |= 1;
            break;
        case 480000000:
            break;
        case 384000000:
            u16Reg |= 8;
            break;
        case 320000000:
            u16Reg |= 0xc;
            break;
        case 288000000:
            u16Reg |= 0x10;
            break;
        case 216000000:
            u16Reg |= 0x14;
            break;
        case 86000000:
            u16Reg |= 0x18;
            break;
        default:
            u16Reg |= 4;
            break;
    }
    (*(volatile u16 *)0xFD20714C) = u16Reg;
}

void HAL_LDC_SetClockOnOff(uint32 u32ClkOnOff)
{
    u16 u16Reg = (*(volatile u16 *)0xFD20714C) & 0xfffe;

    if (u32ClkOnOff != 1)
        u16Reg |= 1;
    (*(volatile u16 *)0xFD20714C) = u16Reg;
}

uint32 HAL_LDC_GetDefaultClockRateHz(uint32 u32IsOD, uint32 *pu32DefClkIdx)
{
    uint32 u32DefClkVal;

    if (pu32DefClkIdx)
    {
        *pu32DefClkIdx = (u32IsOD) ? 0 : 1;
    }

    u32DefClkVal = (u32IsOD) ? m_stLdcClkOptionTbl[0].u32ClkSpeed : m_stLdcClkOptionTbl[1].u32ClkSpeed;

    return u32DefClkVal;
}

uint32 HAL_LDC_GetClockRateByIdx(uint32 u32Idx)
{
    return m_stLdcClkOptionTbl[u32Idx].u32ClkSpeed;
}

uint32 HAL_LDC_GetSupportClockNum(void)
{
    return 7;
}

void HAL_LDC_ShowAllClock(void)
{
    uint32 u32Idx;

    for (u32Idx = 0; u32Idx < HAL_LDC_GetSupportClockNum(); u32Idx++)
        LDC_ERR(1240, "Clock Idx [%d] Val [%d] Hz\r\n ", u32Idx, m_stLdcClkOptionTbl[u32Idx].u32ClkSpeed);
}

void HAL_LDC_SetWorkingClockDiv(uint32 u32ClkDivIdx)
{
    void *pvBase = (void *)m_u32LdcRegBase;
    uint16 u16RegVal;

    u16RegVal = LDC_R2BYTE(LDC_REG_BK0((uint32)pvBase, 0x00));

    u16RegVal &= ~(0xF << 4);

    u16RegVal |= (u32ClkDivIdx << 4);

    LDC_W2BYTE(LDC_REG_BK0((uint32)pvBase, 0x00), u16RegVal);
}

void HAL_LDC_SetIdleClockDiv(uint32 u32ClkDivIdx)
{
    void *pvBase = (void *)m_u32LdcRegBase;
    uint16 u16RegVal;

    u16RegVal = LDC_R2BYTE(LDC_REG_BK0((uint32)pvBase, 0x00));

    u16RegVal &= ~(0xF << 8);

    u16RegVal |= (u32ClkDivIdx << 8);

    LDC_W2BYTE(LDC_REG_BK0((uint32)pvBase, 0x00), u16RegVal);
}

void HAL_LDC_ShowAllClockDiv(void)
{
    uint32 u32Idx;

    for (u32Idx = 0; u32Idx < 16; u32Idx++)
    {
        if (u32Idx == 0)
        {
            LDC_ERR(1286, "ClockDiv Idx [%d] No Clock\n ", u32Idx);
        }
        else if (u32Idx == 15)
        {
            LDC_ERR(1288, "ClockDiv Idx [%d] Always On\n ", u32Idx);
        }
        else
            LDC_ERR(1290, "ClockDiv Idx [%d] n/16 Clocks\n ", u32Idx);
    }
}
