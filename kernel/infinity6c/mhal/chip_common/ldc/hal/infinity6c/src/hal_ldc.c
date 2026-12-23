#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../common/pub/hal_ldc_def_all.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../drv/pub/drv_ldc.h"
#include "../inc/hal_ldc_reg.h"
#include "../pub/hal_ldc.h"

#define LDC_DEV_NUM            1
#define LDC_RIU_BASE           0xFD000000
#define LDC_RIU_REG(bank, reg) (LDC_RIU_BASE + ((bank) << 9) + ((reg) << 2))
#define LDC_BANK0              0x1378
#define LDC_CLKGEN_BANK        0x1302

#define LDC_REG_BASE_DEFAULT   LDC_RIU_REG(LDC_BANK0, 0x00)
#define LDC_CLKGEN_REG_BASE    LDC_RIU_REG(LDC_CLKGEN_BANK, 0x00)

#define LDC_REG_BK0(base, reg) ((base) + ((reg) << 2))
#define LDC_REG_BK1(base, reg) ((base) + 0x400 + ((reg) << 2))
#define LDC_REG_BK2(base, reg) ((base) + 0x200 + ((reg) << 2))

#define LDC_REG_DUMMY          LDC_RIU_REG(LDC_BANK0, 0x2E)
#define LDC_REG_CUR_INST_ID    LDC_RIU_REG(LDC_BANK0, 0x2F)

#define LDC_REG_CLK_EN(base)   ((base) + (0x04 << 2))
#define LDC_REG_CLK_GATED(base) ((base) + (0x06 << 2))
#define LDC_CLK_BIT            (0x1 << 13)

#define LDC_IRQ_FRM_DONE       0x0001
#define LDC_IRQ_ERR_MASK       0x005C
#define LDC_AXITEST_SEL        0x60

#define LDC_R2BYTE(addr)       (*(volatile UINT16 *)(addr))
#define LDC_W2BYTE(addr, val)  (*(volatile UINT16 *)(addr) = (val))

#define LDC_BK0(reg)           LDC_REG_BK0(g_u32LdcRegBase[u32DevId], reg)
#define LDC_BK1(reg)           LDC_REG_BK1(g_u32LdcRegBase[u32DevId], reg)

#define HAL_LDC_W2BYTE(addr, val)                                              \
    do                                                                         \
    {                                                                          \
        if (pvCmdBuf)                                                          \
        {                                                                      \
            UINT32 u32CmdIdx = *pu32CurCmdLen;                                 \
            if (u32CmdIdx < u32MaxCmdLen - 1)                                  \
                *pu32CurCmdLen = u32CmdIdx + 1;                                \
            ((UINT32 *)pvCmdBuf)[u32CmdIdx * 2]     = ((addr) & 0xFFFFFF) >> 1; \
            ((UINT32 *)pvCmdBuf)[u32CmdIdx * 2 + 1] = (val);                   \
        }                                                                      \
        else                                                                   \
        {                                                                      \
            LDC_W2BYTE(addr, val);                                             \
        }                                                                      \
    } while (0)

static LdcReg_t g_stLdcReg[LDC_DEV_NUM];
static UINT32 g_u32LdcRegBase[LDC_DEV_NUM] = {LDC_REG_BASE_DEFAULT};
static UINT32 g_u32ClkGenRegBase[LDC_DEV_NUM] = {LDC_CLKGEN_REG_BASE};
static HAL_LDC_PATTERN_GEN_T g_stLdcPatternGen[LDC_DEV_NUM];

static inline void _ClrIrqCpuCmdq(void *pvBase, UINT16 u16Bits)
{
    LDC_W2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x12), u16Bits);
    LDC_W2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x16), u16Bits);
}

static inline void _ClrIrqCpu(void *pvBase, UINT16 u16Bits)
{
    LDC_W2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x12), u16Bits);
}

static inline void _MskIrqCpuCmdq(void *pvBase, UINT16 u16Bits)
{
    LDC_W2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x14), u16Bits);
    LDC_W2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x10), u16Bits);
}

static inline void _SelIrqCpuCmdq(void *pvBase, UINT16 u16Bits) {}

static inline UINT16 _BitIrqCpu(void *pvBase)
{
    return LDC_R2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x13));
}

static inline UINT32 _HalLdcPreloadRegVal(UINT32 u32DevId)
{
    LdcReg_t *pstLdcReg = &g_stLdcReg[u32DevId];

    pstLdcReg->nBk0Reg00 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x00));
    pstLdcReg->nBk0Reg01 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x01));
    pstLdcReg->nBk0Reg02 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x02));
    pstLdcReg->nBk0Reg03 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x03));
    pstLdcReg->nBk0Reg04 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x04));
    pstLdcReg->nBk0Reg05 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x05));
    pstLdcReg->nBk0Reg06 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x06));
    pstLdcReg->nBk0Reg07 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x07));
    pstLdcReg->nBk0Reg08 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x08));
    pstLdcReg->nBk0Reg09 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x09));
    pstLdcReg->nBk0Reg0a = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x0a));
    pstLdcReg->nBk0Reg0b = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x0b));
    pstLdcReg->nBk0Reg0c = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x0c));
    pstLdcReg->nBk0Reg0d = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x0d));
    pstLdcReg->nBk0Reg0e = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x0e));
    pstLdcReg->nBk0Reg0f = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x0f));
    pstLdcReg->nBk0Reg10 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x10));
    pstLdcReg->nBk0Reg11 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x11));
    pstLdcReg->nBk0Reg12 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x12));
    pstLdcReg->nBk0Reg13 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x13));
    pstLdcReg->nBk0Reg14 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x14));
    pstLdcReg->nBk0Reg15 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x15));
    pstLdcReg->nBk0Reg16 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x16));
    pstLdcReg->nBk0Reg17 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x17));
    pstLdcReg->nBk0Reg18 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x18));
    pstLdcReg->nBk0Reg19 = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x19));
    pstLdcReg->nBk0Reg1a = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x1a));
    pstLdcReg->nBk0Reg1b = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x1b));
    pstLdcReg->nBk0Reg2b = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x2b));
    pstLdcReg->nBk0Reg2c = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x2c));
    pstLdcReg->nBk0Reg2d = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x2d));
    pstLdcReg->nBk0Reg2e = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x2e));
    pstLdcReg->nBk0Reg2f = LDC_R2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x2f));
    pstLdcReg->nBk1Reg00 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x00));
    pstLdcReg->nBk1Reg01 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x01));
    pstLdcReg->nBk1Reg02 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x02));
    pstLdcReg->nBk1Reg03 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x03));
    pstLdcReg->nBk1Reg04 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x04));
    pstLdcReg->nBk1Reg05 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x05));
    pstLdcReg->nBk1Reg06 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x06));
    pstLdcReg->nBk1Reg07 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x07));
    pstLdcReg->nBk1Reg08 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x08));
    pstLdcReg->nBk1Reg09 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x09));
    pstLdcReg->nBk1Reg0a = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x0a));
    pstLdcReg->nBk1Reg0b = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x0b));
    pstLdcReg->nBk1Reg0c = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x0c));
    pstLdcReg->nBk1Reg0d = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x0d));
    pstLdcReg->nBk1Reg0e = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x0e));
    pstLdcReg->nBk1Reg0f = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x0f));
    pstLdcReg->nBk1Reg10 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x10));
    pstLdcReg->nBk1Reg11 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x11));
    pstLdcReg->nBk1Reg12 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x12));
    pstLdcReg->nBk1Reg13 = LDC_R2BYTE(LDC_REG_BK1(LDC_REG_BASE_DEFAULT, 0x13));
    pstLdcReg->nBk2Reg18 = LDC_R2BYTE(LDC_REG_BK2(LDC_REG_BASE_DEFAULT, 0x18));
    pstLdcReg->nBk2Reg19 = LDC_R2BYTE(LDC_REG_BK2(LDC_REG_BASE_DEFAULT, 0x19));

    return LDC_ERR_NONE;
}

UINT32 HalLdcResetModule(UINT32 u32DevId)
{
    void     *pvBase    = (void *)g_u32LdcRegBase[u32DevId];
    LdcReg_t *pstLdcReg = &g_stLdcReg[u32DevId];
    UINT16    u16TimeOutCnt;
    UINT16    u16Reg18Val, u16Reg19Val;

    pstLdcReg->tBk0Reg00.bk0_reg00_ldc_en = 0;
    LDC_W2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x00), pstLdcReg->nBk0Reg00);

    pstLdcReg->tBk1Reg00.bk1_reg00_swrst_eng = 1;
    pstLdcReg->tBk1Reg00.bk1_reg00_swrst_axi = 1;
    pstLdcReg->tBk1Reg00.bk1_reg00_swrst_top = 1;
    LDC_W2BYTE(LDC_REG_BK1((UINT32)pvBase, 0x00), pstLdcReg->nBk1Reg00);

    pstLdcReg->tBk2Reg19.bk2_reg19_axitest_sel = LDC_AXITEST_SEL;
    LDC_W2BYTE(LDC_REG_BK2((UINT32)pvBase, 0x19), pstLdcReg->nBk2Reg19);

    for (u16TimeOutCnt = 0; u16TimeOutCnt < 2; u16TimeOutCnt++)
    {
        u16Reg18Val = LDC_R2BYTE(LDC_REG_BK2((UINT32)pvBase, 0x18));
        u16Reg19Val = LDC_R2BYTE(LDC_REG_BK2((UINT32)pvBase, 0x19));
        if ((((u16Reg19Val & 0xFF) << 16) | (u16Reg18Val & 0xFF)) == 0)
        {
            break;
        }
        CamOsUsSleep(1);
    }

    if (u16TimeOutCnt == 2)
    {
        LDC_ERR(231, "LDC reset error, [RESET_TIMEOUT]! \r\n");
        return LDC_ERR_RESET_TIMEOUT;
    }

    pstLdcReg->tBk0Reg02.bk0_reg02_ldc_sw_rst = 3;
    LDC_W2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x02), pstLdcReg->nBk0Reg02);

    pstLdcReg->tBk1Reg00.bk1_reg00_rdma_en   = 1;
    pstLdcReg->tBk1Reg00.bk1_reg00_swrst_eng = 0;
    pstLdcReg->tBk1Reg00.bk1_reg00_swrst_axi = 0;
    pstLdcReg->tBk1Reg00.bk1_reg00_swrst_top = 0;
    pstLdcReg->tBk0Reg02.bk0_reg02_ldc_sw_rst = 0;
    LDC_W2BYTE(LDC_REG_BK1((UINT32)pvBase, 0x00), pstLdcReg->nBk1Reg00);
    LDC_W2BYTE(LDC_REG_BK0((UINT32)pvBase, 0x02), pstLdcReg->nBk0Reg02);

    return LDC_ERR_NONE;
}

UINT32 HalLdcInitModule(UINT32 u32DevId, UINT32 u32WorkMode)
{
    LdcReg_t *pstLdcReg  = &g_stLdcReg[u32DevId];
    UINT16    u16OpenInt = LDC_IRQ_FRM_DONE;
    UINT16    u16MaskInt = ~u16OpenInt;
    void     *pvBase;
    UINT16    u16RegClk_En;
    UINT16    u16RegClk_Gated;

    g_u32LdcRegBase[0] = LDC_REG_BASE_DEFAULT;

    u16RegClk_En    = LDC_R2BYTE(LDC_REG_CLK_EN(g_u32ClkGenRegBase[0]));
    u16RegClk_Gated = LDC_R2BYTE(LDC_REG_CLK_GATED(g_u32ClkGenRegBase[0]));

    _HalLdcPreloadRegVal(u32DevId);

    u16RegClk_En |= LDC_CLK_BIT;
    u16RegClk_Gated &= ~LDC_CLK_BIT;
    LDC_W2BYTE(LDC_REG_CLK_EN(g_u32ClkGenRegBase[0]), u16RegClk_En);
    LDC_W2BYTE(LDC_REG_CLK_GATED(g_u32ClkGenRegBase[0]), u16RegClk_Gated);

    pstLdcReg->tBk0Reg00.bk0_reg00_img_wh_by_setting = 1;
    LDC_W2BYTE(LDC_REG_BK0(LDC_REG_BASE_DEFAULT, 0x00), pstLdcReg->nBk0Reg00);

    pstLdcReg->tBk1Reg00.bk1_reg00_rdma_en    = 1;
    pstLdcReg->tBk1Reg00.bk1_reg00_trigger_md = 1;
    pstLdcReg->tBk1Reg01.bk1_reg01_rfifo_nums = 0;
    pstLdcReg->tBk1Reg01.bk1_reg01_rfifosize  = 1;
    pstLdcReg->tBk1Reg01.bk1_reg01_rfifostart = 0;
    LDC_W2BYTE(LDC_BK1(0x01), pstLdcReg->nBk1Reg01);
    LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);

    LDC_W2BYTE(LDC_REG_DUMMY, 0);
    LDC_W2BYTE(LDC_REG_CUR_INST_ID, 0);

    pvBase = (void *)g_u32LdcRegBase[u32DevId];
    _ClrIrqCpuCmdq(pvBase, 0xFFFF);
    _MskIrqCpuCmdq(pvBase, u16MaskInt);
    _SelIrqCpuCmdq(pvBase, 0x1);

    return LDC_ERR_NONE;
}

UINT32 HalLdcUnInitModule(UINT32 u32DevId)
{
    LdcReg_t *pstLdcReg = &g_stLdcReg[u32DevId];

    _ClrIrqCpuCmdq((void *)g_u32LdcRegBase[u32DevId], 0xFFFF);
    _MskIrqCpuCmdq((void *)g_u32LdcRegBase[u32DevId], 0xFFFF);
    _SelIrqCpuCmdq((void *)g_u32LdcRegBase[u32DevId], 0x0);

    LDC_W2BYTE(LDC_REG_DUMMY, 0);

    pstLdcReg->tBk0Reg00.bk0_reg00_ldc_en = 0;
    LDC_W2BYTE(LDC_BK0(0x00), pstLdcReg->nBk0Reg00);

    return LDC_ERR_NONE;
}

UINT32 HalLdcSetFrameAttr(UINT32 u32DevId, UINT32 u32WorkMode, void *pAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    LdcReg_t        *pstLdcReg  = &g_stLdcReg[u32DevId];
    DrvLdcFrmAttr_t *pstFrmAttr = (DrvLdcFrmAttr_t *)pAttr;
    static int       seq        = 20;
    int              seqStart   = 21;
    int              seqEnd     = 30;

    seq = (seq < seqEnd) ? (seq + 1) : seqStart;

    if (((g_stLdcPatternGen[u32DevId].u8Force == 0) && (pstFrmAttr->u8PatternGenEn == 1))
        || ((g_stLdcPatternGen[u32DevId].u8Force != 0) && (g_stLdcPatternGen[u32DevId].u8En != 0)))
    {
        pstLdcReg->tBk0Reg0c.bk0_reg0c_pattern_gen_y_0           = pstFrmAttr->u8PatternGenY0;
        pstLdcReg->tBk0Reg0c.bk0_reg0c_pattern_gen_u_0           = pstFrmAttr->u8PatternGenU0;
        pstLdcReg->tBk0Reg0d.bk0_reg0d_pattern_gen_v_0           = pstFrmAttr->u8PatternGenV0;
        pstLdcReg->tBk0Reg0d.bk0_reg0d_pattern_gen_y_1           = pstFrmAttr->u8PatternGenY1;
        pstLdcReg->tBk0Reg0e.bk0_reg0e_pattern_gen_u_1           = pstFrmAttr->u8PatternGenU1;
        pstLdcReg->tBk0Reg0e.bk0_reg0e_pattern_gen_v_1           = pstFrmAttr->u8PatternGenV1;
        pstLdcReg->tBk0Reg0f.bk0_reg0f_pattern_gen_colorbar_w_m1 = pstFrmAttr->u8PatternGenColorBar_w;
        pstLdcReg->tBk0Reg0f.bk0_reg0f_pattern_gen_en            = 1;
    }
    else
    {
        pstLdcReg->tBk0Reg0f.bk0_reg0f_pattern_gen_en = 0;
    }

    if (pstFrmAttr->u8PatternGenEn == 1)
    {
        HAL_LDC_W2BYTE(LDC_BK0(0x0c), pstLdcReg->nBk0Reg0c);
        HAL_LDC_W2BYTE(LDC_BK0(0x0d), pstLdcReg->nBk0Reg0d);
        HAL_LDC_W2BYTE(LDC_BK0(0x0e), pstLdcReg->nBk0Reg0e);
        HAL_LDC_W2BYTE(LDC_BK0(0x0f), pstLdcReg->nBk0Reg0f);
    }
    else
    {
        HAL_LDC_W2BYTE(LDC_BK0(0x0f), pstLdcReg->nBk0Reg0f);
    }

    return LDC_ERR_NONE;
}

static inline UINT32 _HalLdcSetBlockAttr(UINT32 u32DevId, UINT32 u32WorkMode, void *pAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    LdcReg_t        *pstLdcReg  = &g_stLdcReg[u32DevId];
    DrvLdcBlkAttr_t *pstBlkAttr = (DrvLdcBlkAttr_t *)pAttr;

    pstLdcReg->tBk0Reg08.bk0_reg08_map_fixpointbits = pstBlkAttr->u32DeltaBaseX;

    if (pstBlkAttr->u32DeltaTableM == 0)
    {
        pstLdcReg->tBk0Reg08.bk0_reg08_map_gridbits = 5;
    }
    else if (pstBlkAttr->u32DeltaTableM == 5)
    {
        pstLdcReg->tBk0Reg08.bk0_reg08_map_gridbits = 4;
    }

    pstLdcReg->tBk0Reg09.bk0_reg09_map_w_aligned = pstBlkAttr->u32DeltaTableW;
    pstLdcReg->tBk0Reg0a.bk0_reg0a_map_h         = pstBlkAttr->u32DeltaTableH;

    pstLdcReg->tBk0Reg04.bk0_reg04_in_img_w  = pstBlkAttr->u32InputW;
    pstLdcReg->tBk0Reg05.bk0_reg05_in_img_h  = pstBlkAttr->u32InputH;
    pstLdcReg->tBk0Reg06.bk0_reg06_out_img_w = pstBlkAttr->u32OutputW;
    pstLdcReg->tBk0Reg07.bk0_reg07_out_img_h = pstBlkAttr->u32OutputH;

    pstLdcReg->tBk0Reg00.bk0_reg00_boundary_extend = 0;

    HAL_LDC_W2BYTE(LDC_BK0(0x08), pstLdcReg->nBk0Reg08);
    HAL_LDC_W2BYTE(LDC_BK0(0x09), pstLdcReg->nBk0Reg09);
    HAL_LDC_W2BYTE(LDC_BK0(0x0a), pstLdcReg->nBk0Reg0a);
    HAL_LDC_W2BYTE(LDC_BK0(0x04), pstLdcReg->nBk0Reg04);
    HAL_LDC_W2BYTE(LDC_BK0(0x05), pstLdcReg->nBk0Reg05);
    HAL_LDC_W2BYTE(LDC_BK0(0x06), pstLdcReg->nBk0Reg06);
    HAL_LDC_W2BYTE(LDC_BK0(0x07), pstLdcReg->nBk0Reg07);
    HAL_LDC_W2BYTE(LDC_BK0(0x00), pstLdcReg->nBk0Reg00);

    return LDC_ERR_NONE;
}

static inline UINT32 _HalLdcUpdateDeltaTable(UINT32 u32DevId, void *pAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    LdcReg_t        *pstLdcReg     = &g_stLdcReg[u32DevId];
    DrvLdcBlkAttr_t *pstBlkAttr    = (DrvLdcBlkAttr_t *)pAttr;
    LDC_PHY          u32TblAddrMiu = pstBlkAttr->u32DeltaTblAddr >> 4;

    if (u32TblAddrMiu == 0)
    {
        LDC_ERR(516, "Invalid buf addr [%x]\r\n", (UINT32)pstBlkAttr->u32DeltaTblAddr);
        return LDC_ERR_INVALID_ADDR;
    }

    pstLdcReg->tBk1Reg02.bk1_reg02_rwidth  = pstBlkAttr->u32DeltaTableW >> 3;
    pstLdcReg->tBk1Reg03.bk1_reg03_rheight = pstBlkAttr->u32DeltaTableH;
    pstLdcReg->tBk1Reg04.bk1_reg04_rpitch  = pstBlkAttr->u32DeltaTableW >> 3;

    pstLdcReg->tBk1Reg06.bk1_reg06_raddr0_15_0  = (UINT16)u32TblAddrMiu;
    pstLdcReg->tBk1Reg07.bk1_reg07_raddr0_31_16 = (UINT16)(u32TblAddrMiu >> 16);

    pstLdcReg->tBk1Reg00.bk1_reg00_raddr_fifo_push = 1;
    pstLdcReg->tBk1Reg00.bk1_reg00_trigger         = 1;

    HAL_LDC_W2BYTE(LDC_BK1(0x02), pstLdcReg->nBk1Reg02);
    HAL_LDC_W2BYTE(LDC_BK1(0x03), pstLdcReg->nBk1Reg03);
    HAL_LDC_W2BYTE(LDC_BK1(0x04), pstLdcReg->nBk1Reg04);
    HAL_LDC_W2BYTE(LDC_BK1(0x06), pstLdcReg->nBk1Reg06);
    HAL_LDC_W2BYTE(LDC_BK1(0x07), pstLdcReg->nBk1Reg07);
    HAL_LDC_W2BYTE(LDC_BK1(0x00), pstLdcReg->nBk1Reg00);

    return LDC_ERR_NONE;
}

UINT32 HalLdcSetBlockAttrEx(UINT32 u32DevId, UINT32 u32WorkMode, void *pAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    UINT32 u32Ret = LDC_ERR_NONE;

    u32Ret |= _HalLdcUpdateDeltaTable(u32DevId, pAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
    u32Ret |= _HalLdcSetBlockAttr(u32DevId, u32WorkMode, pAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    return u32Ret;
}

UINT32 HalLdcTrigDeWrap(UINT32 u32DevId, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    LdcReg_t *pstLdcReg = &g_stLdcReg[u32DevId];

    pstLdcReg->tBk0Reg00.bk0_reg00_ldc_en = 1;
    HAL_LDC_W2BYTE(LDC_BK0(0x00), pstLdcReg->nBk0Reg00);

    return LDC_ERR_NONE;
}

UINT32 HalLdcDisable(UINT32 u32DevId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    LdcReg_t *pstLdcReg = &g_stLdcReg[u32DevId];
    UINT32    u32RegAddr;
    UINT16    u16Value;

    pstLdcReg->tBk0Reg00.bk0_reg00_ldc_en = 0;

    if (pstCmdQInf)
    {
        u32RegAddr = (LDC_BK0(0x00) & 0xFFFFFF) >> 1;
        u16Value   = pstLdcReg->nBk0Reg00;
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16Value);
    }
    else
    {
        LDC_W2BYTE(LDC_BK0(0x00), pstLdcReg->nBk0Reg00);
    }

    return LDC_ERR_NONE;
}

UINT32 HalLdcClrIrq(UINT32 u32DevId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    LdcReg_t *pstLdcReg = &g_stLdcReg[u32DevId];
    void     *pvBase    = (void *)g_u32LdcRegBase[u32DevId];
    UINT32    u32RegAddr;
    UINT16    u16Value;

    if (pstCmdQInf)
    {
        pstLdcReg->tBk0Reg16.bk0_reg16_cmdq_irq_clr = 0xFF;

        u32RegAddr = (LDC_REG_BK0((UINT32)pvBase, 0x16) & 0xFFFFFF) >> 1;
        u16Value   = pstLdcReg->nBk0Reg16;
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16Value);
    }
    else
    {
        _ClrIrqCpu(pvBase, 0xFFFF);
    }

    return LDC_ERR_NONE;
}

UINT32 HalLdcGetCurExecInstId(UINT32 u32DevId)
{
    return LDC_R2BYTE(LDC_REG_CUR_INST_ID);
}

UINT32 HalLdcSetPatternGenDebug(UINT32 u32DevId, UINT8 u8force, UINT8 u8enable, UINT8 u8Y, UINT8 u8U, UINT8 u8V)
{
    g_stLdcPatternGen[u32DevId].u8Force = u8force;
    g_stLdcPatternGen[u32DevId].u8En    = u8enable;
    g_stLdcPatternGen[u32DevId].u8Y0    = u8Y;
    g_stLdcPatternGen[u32DevId].u8U0    = u8U;
    g_stLdcPatternGen[u32DevId].u8V0    = u8V;

    return LDC_ERR_NONE;
}

UINT32 HalLdcGetPatternGenDebug(UINT32 u32DevId, UINT8 *pu8force, UINT8 *pu8enable, UINT8 *pu8Y, UINT8 *pu8U, UINT8 *pu8V)
{
    *pu8force  = g_stLdcPatternGen[u32DevId].u8Force;
    *pu8enable = g_stLdcPatternGen[u32DevId].u8En;
    *pu8Y      = g_stLdcPatternGen[u32DevId].u8Y0;
    *pu8U      = g_stLdcPatternGen[u32DevId].u8U0;
    *pu8V      = g_stLdcPatternGen[u32DevId].u8V0;

    return LDC_ERR_NONE;
}

UINT32 HalLdcIsr(UINT32 u32DevId, UINT32 u32WorkMode)
{
    void  *pvBase     = (void *)g_u32LdcRegBase[u32DevId];
    UINT16 u16IntFlag = _BitIrqCpu(pvBase);
    UINT16 u16OpenInt = LDC_IRQ_FRM_DONE;
    UINT16 u16MaskInt = ~u16OpenInt;

    _MskIrqCpuCmdq(pvBase, 0xFFFF);
    _ClrIrqCpu(pvBase, 0xFFFF);
    _MskIrqCpuCmdq(pvBase, u16MaskInt);

    if (u16IntFlag & LDC_IRQ_FRM_DONE)
    {
        return LDC_ERR_NONE;
    }

    if (u16IntFlag & LDC_IRQ_ERR_MASK)
    {
        LDC_ERR(854, "Error INT [%x]\r\n", u16IntFlag);
        return LDC_ERR_INT_STS;
    }

    return LDC_ERR_NONE;
}
