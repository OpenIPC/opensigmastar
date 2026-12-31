#include "mi_common_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../drv_ldc.h"
#include "mi_sys_datatype.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../../../../mi_ldc_pass.h"
#include "../../../../mi_ldc_modparam.h"
#include "../../../../mi_ldc_debug.h"
#include "../hal_ldc_def_all.h"
#include "hal_ldc_reg.h"
#include "../../../../include/iford/mi_eptz_linux.h"
#include "../../../../mi_ldc_log.h"

/* the full-mask form of the read-modify-write: the register is still read first */
#define LDC_REG_SET(addr, val)                     \
    do                                             \
    {                                              \
        (void)*(volatile u32 *)(addr);             \
        *(volatile u32 *)(addr) = (u32)(val);      \
    } while (0)

static MI_U32 _HalLdcPreloadRegVal(MI_U32 u32DevId);
MI_U32 _HalLdcSetFrameAttr(MI_U32 u32DevId, MI_U32 u32WorkMode, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen);




HalLdcClk_t g_mStLdcClkOptionTbl[5] = {
    {.u32ClkSpeed = 0x16e36000},
    {.u32ClkSpeed = 0xcdfe600, .u32ClkIdx = 1},
    {.u32ClkSpeed = 0xa408300, .u32ClkIdx = 2},
    {.u32ClkSpeed = 0x75aef40, .u32ClkIdx = 3},
    {.u32ClkSpeed = 0x19bfcc00, .u32ClkIdx = 4},
};


static LdcReg_t g_stLdcReg[1];


static MI_U32 g_u32LdcRegBase[1] = {0xfd365000};

static void _ClrIrqCpuCmdq(void *pvBase)
{
    *(volatile u32 *)((int)pvBase + 0xa0) = *(volatile u32 *)((int)pvBase + 0xa0) | 0xff;
}

static void _ClrIrqCpu(void *pvBase)
{
    *(volatile u32 *)((int)pvBase + 0xa0) = *(volatile u32 *)((int)pvBase + 0xa0) | 0xff0000;
}

static void _MskIrqCpuCmdq(void *pvBase)
{
    LDC_REG_SET((int)pvBase + 0x9c, 0xffffffff);
}

static void _MskIrqCpu(void *pvBase, MI_U16 u16Bits)
{
    *(volatile u32 *)((int)pvBase + 0x9c) = (u16Bits & 0xff) << 0x10 | (*(volatile u32 *)((int)pvBase + 0x9c) & 0xff00ffff);
}

static MI_U16 _BitIrqCpu(void *pvBase)
{
    return (MI_U16)((u32)*(volatile u32 *)((int)pvBase + 0xa4) >> 0x10);
}

static MI_U32 _HalLdcPreloadRegVal(MI_U32 u32DevId)
{
    volatile MI_U32 *paVar1;
    paVar1 = (volatile MI_U32 *)g_u32LdcRegBase[u32DevId];
    g_stLdcReg[u32DevId].nBk0Reg00 = *paVar1;
    g_stLdcReg[u32DevId].nBk0Reg01 = paVar1[1];
    g_stLdcReg[u32DevId].nBk0Reg03 = paVar1[3];
    g_stLdcReg[u32DevId].nBk0Reg04 = paVar1[4];
    g_stLdcReg[u32DevId].nBk0Reg05 = paVar1[5];
    g_stLdcReg[u32DevId].nBk0Reg06 = paVar1[6];
    g_stLdcReg[u32DevId].nBk0Reg07 = paVar1[7];
    g_stLdcReg[u32DevId].nBk0Reg08 = paVar1[8];
    g_stLdcReg[u32DevId].nBk0Reg09 = paVar1[9];
    g_stLdcReg[u32DevId].nBk0Reg0a = paVar1[10];
    g_stLdcReg[u32DevId].nBk0Reg0c = paVar1[0xc];
    g_stLdcReg[u32DevId].nBk0Reg0e = paVar1[0xe];
    g_stLdcReg[u32DevId].nBk0Reg0f = paVar1[0xf];
    g_stLdcReg[u32DevId].nBk0Reg10 = paVar1[0x10];
    g_stLdcReg[u32DevId].nBk0Reg11 = paVar1[0x11];
    g_stLdcReg[u32DevId].nBk0Reg12 = paVar1[0x12];
    g_stLdcReg[u32DevId].nBk0Reg13 = paVar1[0x13];
    g_stLdcReg[u32DevId].nBk0Reg14 = paVar1[0x14];
    g_stLdcReg[u32DevId].nBk0Reg27 = paVar1[0x27];
    g_stLdcReg[u32DevId].nBk0Reg28 = paVar1[0x28];
    g_stLdcReg[u32DevId].nBk0Reg29 = paVar1[0x29];
    g_stLdcReg[u32DevId].nBk0Reg2a = paVar1[0x2a];
    g_stLdcReg[u32DevId].nBk0Reg2b = paVar1[0x2b];
    g_stLdcReg[u32DevId].nBk0Reg2c = paVar1[0x2c];
    g_stLdcReg[u32DevId].nBk0Reg2d = paVar1[0x2d];
    g_stLdcReg[u32DevId].nBk0Reg2e = paVar1[0x2e];
    g_stLdcReg[u32DevId].nBk0Reg2f = paVar1[0x2f];
    g_stLdcReg[u32DevId].nBk0Reg30 = paVar1[0x30];
    g_stLdcReg[u32DevId].nBk0Reg31 = paVar1[0x31];
    g_stLdcReg[u32DevId].nBk0Reg32 = paVar1[0x32];
    g_stLdcReg[u32DevId].nBk0Reg33 = paVar1[0x33];
    g_stLdcReg[u32DevId].nBk0Reg34 = paVar1[0x34];
    g_stLdcReg[u32DevId].nBk0Reg35 = paVar1[0x35];
    g_stLdcReg[u32DevId].nBk0Reg38 = paVar1[0x38];
    g_stLdcReg[u32DevId].nBk0Reg39 = paVar1[0x39];
    g_stLdcReg[u32DevId].nBk0Reg3a = paVar1[0x3a];
    g_stLdcReg[u32DevId].nBk0Reg3b = paVar1[0x3b];
    g_stLdcReg[u32DevId].nBk0Reg3d = paVar1[0x3d];
    g_stLdcReg[u32DevId].nBk0Reg3e = paVar1[0x3e];
    g_stLdcReg[u32DevId].nBk0Reg3f = paVar1[0x3f];
    g_stLdcReg[u32DevId].nBk0Reg40 = paVar1[0x40];
    g_stLdcReg[u32DevId].nBk0Reg41 = paVar1[0x41];
    g_stLdcReg[u32DevId].nBk0Reg42 = paVar1[0x42];
    g_stLdcReg[u32DevId].nBk0Reg43 = paVar1[0x43];
    g_stLdcReg[u32DevId].nBk0Reg45 = paVar1[0x45];
    g_stLdcReg[u32DevId].nBk0Reg46 = paVar1[0x46];
    g_stLdcReg[u32DevId].nBk0Reg47 = paVar1[0x47];
    return 0;
}

static MI_U32 _HalLdcResetModule(MI_U32 u32DevId)
{
    short sVar1;
    volatile u32 *puVar2;

    puVar2 = (volatile u32 *)g_u32LdcRegBase[u32DevId];
    *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 = *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 | 4;
    *puVar2 = (g_stLdcReg[u32DevId].nBk0Reg00 & 4) | (*puVar2 & 0xfffffffb);
    sVar1 = 1000;
    g_stLdcReg[u32DevId].nBk1Reg33 = g_stLdcReg[u32DevId].nBk1Reg33 | 0xff00ff;
    *(volatile MI_U32 *)(g_u32LdcRegBase[u32DevId] + 0x2cc) = (g_stLdcReg[u32DevId].nBk1Reg33 & 0x30003) | (*(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0x2cc) & 0xfffcfffc);
    do
    {
        if ((*(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0x2cc) & 0x30003) == 0)
            break;
        sVar1 = sVar1 + -1;
        CamOsUsSleep(1);
    } while (sVar1 != 0);
    g_stLdcReg[u32DevId].nBk1Reg33 = g_stLdcReg[u32DevId].nBk1Reg33 & 0xff00ff00;
    *(volatile MI_U32 *)(g_u32LdcRegBase[u32DevId] + 0x2cc) = (g_stLdcReg[u32DevId].nBk1Reg33 & 0x30003) | (*(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0x2cc) & 0xfffcfffc);
    puVar2 = (volatile u32 *)g_u32LdcRegBase[u32DevId];
    *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 = *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 & 0xfb;
    *puVar2 = (g_stLdcReg[u32DevId].nBk0Reg00 & 4) | (*puVar2 & 0xfffffffb);
    return 0;
}

MI_U32 HalLdcResetModule(MI_U32 u32DevId)
{
    u8 bVar1;
    MI_U32 MVar2;
    volatile u32 *puVar3;

    _HalLdcResetModule(u32DevId);
    MVar2 = g_u32LdcRegBase[u32DevId];
    bVar1 = (s8)*(volatile u32 *)(MVar2 + 0xc) + 1;
    g_stLdcReg[u32DevId].tBk0Reg03.bk0_reg03_frame_idx_cfg = bVar1;
    *(volatile u32 *)(MVar2 + 0xc) = (u32)bVar1 | (*(volatile u32 *)(MVar2 + 0xc) & 0xffffff00);
    puVar3 = (volatile u32 *)g_u32LdcRegBase[u32DevId];
    *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 = *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 | 8;
    *puVar3 = (g_stLdcReg[u32DevId].nBk0Reg00 & 8) | (*puVar3 & 0xfffffff7);
    *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 = *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 & 0xf7;
    return 0;
}

MI_U32 HalLdcInitModule(MI_U32 u32DevId, MI_U32 u32WorkMode)
{
    MI_U32 MVar1;
    void *pvBase;

    g_u32LdcRegBase[0] = 0xfd365000;
    _HalLdcResetModule(u32DevId);
    _HalLdcPreloadRegVal(u32DevId);
    *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 = *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg00 & 0xd;
    *(volatile u32 *)g_u32LdcRegBase[u32DevId] = (g_stLdcReg[u32DevId].nBk0Reg00 & 0xf2) | (*(volatile u32 *)g_u32LdcRegBase[u32DevId] & 0xffffff0d);
    *(u8 *)((int)&g_stLdcReg[u32DevId].tBk0Reg03 + 1) = (*(u8 *)((int)&g_stLdcReg[u32DevId].tBk0Reg03 + 1) & 0x78) | 2;
    *(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0xc) = (g_stLdcReg[u32DevId].nBk0Reg03 & 0x8700) | (*(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0xc) & 0xffff78ff);
    *(u8 *)((int)&g_stLdcReg[u32DevId].tBk0Reg10 + 1) = (*(u8 *)((int)&g_stLdcReg[u32DevId].tBk0Reg10 + 1) & 0x8f) | 0x20;
    *(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0x40) = (g_stLdcReg[u32DevId].nBk0Reg10 & 0x7000) | (*(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0x40) & 0xffff8fff);
    MVar1 = g_u32LdcRegBase[u32DevId];
    g_stLdcReg[u32DevId].nBk0Reg2a = 0xffffffff;
    *(volatile u32 *)(MVar1 + 0xa8) = 0xffffffff;
    *(volatile u32 *)0xFD3650D0 = *(volatile u32 *)0xFD3650D0 & 0xffff0000;
    *(volatile u32 *)0xFD3650D4 = *(volatile u32 *)0xFD3650D4 & 0xffff0000;
    *(volatile u32 *)0xFD3650D0 = *(volatile u32 *)0xFD3650D0 & 0xffff;
    pvBase = (void *)g_u32LdcRegBase[u32DevId];
    _ClrIrqCpuCmdq(pvBase);
    _MskIrqCpuCmdq(pvBase);
    *(u16 *)&g_stLdcReg[u32DevId].tBk0Reg04 = (*(u16 *)&g_stLdcReg[u32DevId].tBk0Reg04 & 0xfe00) | 1;
    *(volatile u32 *)((int)pvBase + 0x10) = (g_stLdcReg[u32DevId].nBk0Reg04 & 0x1ff) | (*(volatile u32 *)((int)pvBase + 0x10) & 0xfffffe00);
    *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg04 = *(u8 *)&g_stLdcReg[u32DevId].tBk0Reg04 & 0xfe;
    return 0;
}

MI_U32 HalLdcUnInitModule(MI_U32 u32DevId)
{
    void *pvBase;

    pvBase = (void *)g_u32LdcRegBase[u32DevId];
    _ClrIrqCpuCmdq(pvBase);
    _MskIrqCpuCmdq(pvBase);
    *(volatile u32 *)0xFD3650D0 = *(volatile u32 *)0xFD3650D0 & 0xffff0000;
    return 0;
}

MI_U32 _HalLdcSetFrameAttr(MI_U32 u32DevId, MI_U32 u32WorkMode, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U8 MVar1;
    u8 bVar2;
    void *pvVar3;
    u32 uVar5;
    u32 uVar6;
    MI_U32 MVar7;
    u32 uVar8;
    DrvLdcFrmAttr_t *pstFrmAttr = pAttr;

    MI_U32 aVar9;
    MI_U32 aVar10;
    MI_U32 aVar11;
    MI_U32 aVar12;
    MI_U32 aVar13;
    MI_U32 aVar14;
    MI_U32 aVar15;
    u32 uVar16;
    u8 bVar17;
    MI_U32 aVar18;
    MI_U32 aVar19;
    u32 uVar20;
    if ((pstFrmAttr->u8DeltaBaseX != 0) && (pstFrmAttr->u8DeltaBaseY != 0))
    {
        if (1 < pstFrmAttr->u8DeltaBaseX - 3U)
        {
            pvVar3 = MI_SYS_Proc_FuncName();
            bVar17 = pstFrmAttr->u8DeltaBaseX;
            uVar20 = 0x151;
            MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "Invalid delta base x[%x]\n", IS_PRINT_MATCH_ldc, __FILE__, pvVar3, uVar20, (u32)bVar17);
            return 1;
        }
        if (1 < pstFrmAttr->u8DeltaBaseY - 3U)
        {
            pvVar3 = MI_SYS_Proc_FuncName();
            bVar17 = pstFrmAttr->u8DeltaBaseY;
            uVar20 = 0x157;
            MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "Invalid delta base y[%x]\n", IS_PRINT_MATCH_ldc, __FILE__, pvVar3, uVar20, (u32)bVar17);
            return 1;
        }
    }
    if (pstFrmAttr->u8PatternGenEn == 1)
    {
        g_stLdcReg[u32DevId].tBk0Reg14.bk0_reg14_ldc_pattern_set_y = pstFrmAttr->u8PatternGenY0;
        g_stLdcReg[u32DevId].tBk0Reg14.bk0_reg14_ldc_pattern_set_u = pstFrmAttr->u8PatternGenU0;
        g_stLdcReg[u32DevId].tBk0Reg14.bk0_reg14_ldc_pattern_set_v = pstFrmAttr->u8PatternGenV0;
        bVar17 = *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg14 + 3) | 1;
    }
    else
        bVar17 = *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg14 + 3) & 0xfe;
    *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg14 + 3) = bVar17;
    if (u32WorkMode < 2)
    {
        uVar5 = *(u32 *)((int)&pstFrmAttr->u32ImgYAddr + 4);
        uVar16 = (u32)pstFrmAttr->u32ImgYAddr >> 4 | uVar5 << 0x1c;
        uVar6 = *(u32 *)((int)&pstFrmAttr->u32ImgUAddr + 4);
        MVar7 = (u32)pstFrmAttr->u32ImgUAddr >> 4 | uVar6 << 0x1c;
        if (uVar16 == 0 && uVar5 >> 4 == 0)
        {
            DBG_ERR(368, "Invalid buf addr Y[%x]\n", pstFrmAttr->u32ImgYAddr);
            return 6;
        }
        if (pstFrmAttr->u32InputFmt < 2)
        {
            if (MVar7 == 0 && uVar6 >> 4 == 0)
            {
                DBG_ERR(375, "Invalid buf addr U[%x]\n", pstFrmAttr->u32ImgUAddr);
                return 6;
            }
            if ((pstFrmAttr->u32InputFmt == 1) && (uVar5 = *(u32 *)((int)&pstFrmAttr->u32ImgVAddr + 4), ((u32)pstFrmAttr->u32ImgVAddr >> 4 == 0 && (uVar5 & 0xf) == 0) && uVar5 >> 4 == 0))
            {
                DBG_ERR(381, "Invalid buf addr V[%x]\n", pstFrmAttr->u32ImgVAddr);
                return 6;
            }
        }
        if (u32WorkMode == 1)
        {
            g_stLdcReg[u32DevId].tBk0Reg03.bk0_reg03_frame_idx_cfg = pstFrmAttr->u8FrmIdx;
            *(u16 *)((int)&g_stLdcReg[u32DevId].nBk0Reg03 + 2) = (*(u16 *)((int)&g_stLdcReg[u32DevId].nBk0Reg03 + 2) & 0xe000) | (((short)pstFrmAttr->u32ImgPitchY - 1U) & 0x1fff);
        }
    }
    else
    {
        MVar7 = 0;
        uVar16 = MVar7;
    }
    g_stLdcReg[u32DevId].nBk0Reg11 = 0xff0000;
    g_stLdcReg[u32DevId].nBk0Reg12 = 0xff0000;
    bVar17 = *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg10 + 3);
    g_stLdcReg[u32DevId].nBk0Reg13 = 0xff0000;
    *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg10 + 3) = bVar17 & 0x7f;
    bVar17 = *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg01;
    *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg10 = (*(u8 *)&g_stLdcReg[u32DevId].nBk0Reg10 & 0x8f) | (pstFrmAttr->u8DeltaBaseX & 7) << 4;
    *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg10 + 1) = (*(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg10 + 1) & 0xf8) | (pstFrmAttr->u8DeltaBaseY & 7);
    *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg10 = (*(u8 *)&g_stLdcReg[u32DevId].nBk0Reg10 & 0xfe) | (pstFrmAttr->u8BoundExtEn & 1);
    MVar1 = pstFrmAttr->u8OverUvDis;
    bVar2 = *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg10;
    *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg01 = bVar17 | 8;
    uVar5 = (bVar2 & 0xfffffffd) | (u32)(MVar1 == 0) << 1;
    *(s8 *)&g_stLdcReg[u32DevId].nBk0Reg10 = (s8)uVar5;
    if (u32WorkMode == 0)
    {
        bVar17 = (bVar17 & 0xcf) | 8;
    }
    else
    {
        if (u32WorkMode != 1)
            goto LAB_6000238a;
        bVar17 = (*(u8 *)&g_stLdcReg[u32DevId].nBk0Reg01 & 0xcf) | 0x20;
    }
    *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg01 = bVar17;
    g_stLdcReg[u32DevId].nBk0Reg06 = uVar16;
    g_stLdcReg[u32DevId].nBk0Reg07 = MVar7;
LAB_6000238a:
    g_stLdcReg[u32DevId].tBk0Reg0e.bk0_reg0e_src_pitch = (u16)pstFrmAttr->u32ImgPitchX;
    *(u16 *)((int)&g_stLdcReg[u32DevId].nBk0Reg0e + 2) = (*(u16 *)((int)&g_stLdcReg[u32DevId].nBk0Reg0e + 2) & 0xfc00) | ((u16)pstFrmAttr->u32BlockNum & 0x3ff);
    MVar7 = g_u32LdcRegBase[u32DevId];
    uVar16 = g_stLdcReg[u32DevId].nBk0Reg14;
    if (pvCmdBuf == NULL)
    {
        *(volatile u32 *)(MVar7 + 0x50) = (uVar16 & 0x1ffffff) | (*(volatile u32 *)(MVar7 + 0x50) & 0xfe000000);
        if (u32WorkMode == 1)
            *(volatile MI_U32 *)(g_u32LdcRegBase[u32DevId] + 0xc) = (g_stLdcReg[u32DevId].nBk0Reg03 & 0x1fff00ff) | (*(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0xc) & 0xe000ff00);
        LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x44, g_stLdcReg[u32DevId].nBk0Reg11);
        LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x48, g_stLdcReg[u32DevId].nBk0Reg12);
        LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x4c, g_stLdcReg[u32DevId].nBk0Reg13);
        *(volatile MI_U32 *)(g_u32LdcRegBase[u32DevId] + 0x40) = (g_stLdcReg[u32DevId].nBk0Reg10 & 0x80000fff) | (*(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 0x40) & 0x7ffff000);
        *(volatile MI_U32 *)(g_u32LdcRegBase[u32DevId] + 4) = (g_stLdcReg[u32DevId].nBk0Reg01 & 0x3f) | (*(volatile u32 *)(g_u32LdcRegBase[u32DevId] + 4) & 0xffffffc0);
        if (u32WorkMode < 2)
        {
            LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x18, g_stLdcReg[u32DevId].nBk0Reg06);
            LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x1c, g_stLdcReg[u32DevId].nBk0Reg07);
        }
        LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x38, g_stLdcReg[u32DevId].nBk0Reg0e);
    }
    else
    {
        uVar8 = *pu32CurCmdLen;
        uVar6 = u32MaxCmdLen - 1;
        if (uVar8 < uVar6)
        {
            uVar5 = uVar8 + 1;
            *pu32CurCmdLen = uVar5;
        }
        *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8) = ((MVar7 + 0x50) & 0xffffff) >> 1;
        *(u32 *)((int)pvCmdBuf + uVar8 * 8 + 4) = uVar16;
        if (u32WorkMode == 1)
        {
            MVar7 = g_u32LdcRegBase[u32DevId];
            aVar10 = g_stLdcReg[u32DevId].nBk0Reg03;
            uVar16 = *pu32CurCmdLen;
            if (uVar16 < uVar6)
            {
                uVar5 = uVar16 + 1;
                *pu32CurCmdLen = uVar5;
            }
            *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 0xc) & 0xffffff) >> 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar10;
        }
        MVar7 = g_u32LdcRegBase[u32DevId];
        aVar11 = g_stLdcReg[u32DevId].nBk0Reg11;
        uVar16 = *pu32CurCmdLen;
        if (uVar16 < uVar6)
            uVar5 = uVar16 + 1;
        if (uVar16 < uVar6)
            *pu32CurCmdLen = uVar5;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 0x44) & 0xffffff) >> 1;
        MVar7 = g_u32LdcRegBase[u32DevId];
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar11;
        aVar12 = g_stLdcReg[u32DevId].nBk0Reg12;
        uVar16 = *pu32CurCmdLen;
        if (uVar16 < uVar6)
            *pu32CurCmdLen = uVar16 + 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 0x48) & 0xffffff) >> 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar12;
        MVar7 = g_u32LdcRegBase[u32DevId];
        aVar13 = g_stLdcReg[u32DevId].nBk0Reg13;
        uVar16 = *pu32CurCmdLen;
        if (uVar16 < uVar6)
            *pu32CurCmdLen = uVar16 + 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 0x4c) & 0xffffff) >> 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar13;
        MVar7 = g_u32LdcRegBase[u32DevId];
        aVar14 = g_stLdcReg[u32DevId].nBk0Reg10;
        uVar16 = *pu32CurCmdLen;
        if (uVar16 < uVar6)
            *pu32CurCmdLen = uVar16 + 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 0x40) & 0xffffff) >> 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar14;
        MVar7 = g_u32LdcRegBase[u32DevId];
        aVar15 = g_stLdcReg[u32DevId].nBk0Reg01;
        uVar16 = *pu32CurCmdLen;
        if (uVar16 < uVar6)
            *pu32CurCmdLen = uVar16 + 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 4) & 0xffffff) >> 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar15;
        if (u32WorkMode < 2)
        {
            MVar7 = g_u32LdcRegBase[u32DevId];
            aVar18 = g_stLdcReg[u32DevId].nBk0Reg06;
            uVar16 = *pu32CurCmdLen;
            if (uVar16 < uVar6)
                aVar15 = uVar16 + 1;
            if (uVar16 < uVar6)
                *pu32CurCmdLen = (MI_U32)aVar15;
            *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 0x18) & 0xffffff) >> 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar18;
            MVar7 = g_u32LdcRegBase[u32DevId];
            aVar19 = g_stLdcReg[u32DevId].nBk0Reg07;
            uVar16 = *pu32CurCmdLen;
            if (uVar16 < uVar6)
                *pu32CurCmdLen = uVar16 + 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 0x1c) & 0xffffff) >> 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar19;
        }
        MVar7 = g_u32LdcRegBase[u32DevId];
        aVar9 = g_stLdcReg[u32DevId].nBk0Reg0e;
        uVar16 = *pu32CurCmdLen;
        if (uVar16 < uVar6)
            *pu32CurCmdLen = uVar16 + 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8) = ((MVar7 + 0x38) & 0xffffff) >> 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar16 * 8 + 4) = aVar9;
    }
    return 0;
}

static MI_U32 _HalLdcUpdateDeltaTable(MI_U32 u32DevId, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar1;
    u32 uVar2;
    u32 uVar3;
    DrvLdcFrmAttr_t *pstFrmAttr = pAttr;

    uVar2 = *(u32 *)((int)&pstFrmAttr->u32DeltaTblAddr + 4);
    uVar3 = (u32)pstFrmAttr->u32DeltaTblAddr >> 4 | uVar2 << 0x1c;
    if (uVar3 == 0 && uVar2 >> 4 == 0)
    {
        DBG_ERR(494, "Invalid buf addr [%x]\n", pstFrmAttr->u32DeltaTblAddr);
        MVar1 = 6;
    }
    else
    {
        g_stLdcReg[u32DevId].nBk0Reg05 = uVar3;
        MVar1 = g_u32LdcRegBase[u32DevId];
        if (pvCmdBuf == NULL)
        {
            LDC_REG_SET(MVar1 + 0x14, uVar3);
            MVar1 = 0;
        }
        else
        {
            uVar2 = *pu32CurCmdLen;
            if (uVar2 < u32MaxCmdLen - 1)
                *pu32CurCmdLen = uVar2 + 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar2 * 8) = ((MVar1 + 0x14) & 0xffffff) >> 1;
            MVar1 = 0;
            *(u32 *)((int)pvCmdBuf + uVar2 * 8 + 4) = uVar3;
        }
    }
    return MVar1;
}

static MI_U32 _HalLdcUpdateDataMask(MI_U32 u32DevId, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar1;
    u32 uVar2;
    u32 uVar3;
    DrvLdcFrmAttr_t *pstFrmAttr = pAttr;

    uVar2 = *(u32 *)((int)&pstFrmAttr->u32MaskTblAddr + 4);
    uVar3 = (u32)pstFrmAttr->u32MaskTblAddr >> 4 | uVar2 << 0x1c;
    if (uVar3 == 0 && uVar2 >> 4 == 0)
    {
        DBG_ERR(518, "Invalid buf addr [%x]\n", pstFrmAttr->u32MaskTblAddr);
        MVar1 = 6;
    }
    else
    {
        g_stLdcReg[u32DevId].nBk0Reg08 = uVar3;
        MVar1 = g_u32LdcRegBase[u32DevId];
        if (pvCmdBuf == NULL)
        {
            LDC_REG_SET(MVar1 + 0x20, uVar3);
            MVar1 = 0;
        }
        else
        {
            uVar2 = *pu32CurCmdLen;
            if (uVar2 < u32MaxCmdLen - 1)
                *pu32CurCmdLen = uVar2 + 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar2 * 8) = ((MVar1 + 0x20) & 0xffffff) >> 1;
            MVar1 = 0;
            *(u32 *)((int)pvCmdBuf + uVar2 * 8 + 4) = uVar3;
        }
    }
    return MVar1;
}

static MI_U32 _HalLdcUpdateTileParaCfg(MI_U32 u32DevId, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar1;
    u32 uVar2;
    u32 uVar3;
    DrvLdcFrmAttr_t *pstFrmAttr = pAttr;

    uVar2 = *(u32 *)((int)&pstFrmAttr->u32TileBufAddr + 4);
    uVar3 = (u32)pstFrmAttr->u32TileBufAddr >> 4 | uVar2 << 0x1c;
    if (uVar3 == 0 && uVar2 >> 4 == 0)
    {
        DBG_ERR(542, "Invalid buf addr [%x]\n", pstFrmAttr->u32TileBufAddr);
        MVar1 = 6;
    }
    else
    {
        g_stLdcReg[u32DevId].nBk0Reg09 = uVar3;
        MVar1 = g_u32LdcRegBase[u32DevId];
        if (pvCmdBuf == NULL)
        {
            LDC_REG_SET(MVar1 + 0x24, uVar3);
            MVar1 = 0;
        }
        else
        {
            uVar2 = *pu32CurCmdLen;
            if (uVar2 < u32MaxCmdLen - 1)
                *pu32CurCmdLen = uVar2 + 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar2 * 8) = ((MVar1 + 0x24) & 0xffffff) >> 1;
            MVar1 = 0;
            *(u32 *)((int)pvCmdBuf + uVar2 * 8 + 4) = uVar3;
        }
    }
    return MVar1;
}

MI_U32 HalLdcSetFrameAttr(MI_U32 u32DevId, MI_U32 u32WorkMode, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar1;
    MI_U32 MVar2;
    u32 uVar3;

    if (u32WorkMode < 3)
    {
        MVar1 = _HalLdcUpdateDeltaTable(u32DevId,pAttr,pvCmdBuf,pu32CurCmdLen,u32MaxCmdLen);
        MVar2 = _HalLdcUpdateDataMask(u32DevId,pAttr,pvCmdBuf,pu32CurCmdLen,u32MaxCmdLen);
        uVar3 = MVar1 | MVar2;
    }
    else
        uVar3 = 3;
    MVar1 = _HalLdcUpdateTileParaCfg(u32DevId,pAttr,pvCmdBuf,pu32CurCmdLen,u32MaxCmdLen);
    MVar2 = _HalLdcSetFrameAttr(u32DevId,u32WorkMode,pAttr,pvCmdBuf,pu32CurCmdLen,u32MaxCmdLen);
    return MVar2 | uVar3 | MVar1;
}

MI_U32 HalLdcSetWdmaAttr(MI_U32 u32DevId, MI_U32 u32WorkMode, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    u8 bVar1;
    u8 bVar2;
    LDC_PHY LVar3;
    MI_U32 MVar4;
    u32 uVar5;
    int iVar6;
    DrvLdcWdmaAttr_t *pstWdmaAttr = pAttr;

    MI_U32 aVar7;
    u32 uVar8;
    MI_U32 aVar9;
    MI_U32 aVar10;
    MI_U32 aVar11;
    uVar5 = *(u32 *)((int)&pstWdmaAttr->u32WdmaYAddr + 4);
    uVar8 = (u32)pstWdmaAttr->u32WdmaYAddr >> 4 | uVar5 << 0x1c;
    LVar3 = pstWdmaAttr->u32WdmaUAddr;
    iVar6 = *(int *)((int)&pstWdmaAttr->u32WdmaUAddr + 4);
    if (uVar8 == 0 && uVar5 >> 4 == 0)
    {
        DBG_ERR(593, "Invalid buf addr [%x]\n", pstWdmaAttr->u32WdmaYAddr);
        MVar4 = 6;
    }
    else
    {
        *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg1c + 1) = *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg1c + 1) | 8;
        bVar1 = *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg1c + 1);
        bVar2 = (pstWdmaAttr->u32WdmaOutFmt < 2) << 2;
        *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg1c + 1) = (bVar1 & 0xfb) | bVar2;
        MVar4 = pstWdmaAttr->u32WdmaOutFmt;
        g_stLdcReg[u32DevId].nBk0Reg0a = uVar8;
        g_stLdcReg[u32DevId].nBk0Reg0c = (u32)LVar3 >> 4 | iVar6 << 0x1c;
        *(u8 *)((int)&g_stLdcReg[u32DevId].nBk0Reg1c + 1) = (bVar1 & 0xeb) | bVar2 | (MVar4 == 2) << 4;
        MVar4 = g_u32LdcRegBase[u32DevId];
        aVar9 = g_stLdcReg[u32DevId].nBk0Reg1c;
        g_stLdcReg[u32DevId].tBk0Reg0f.bk0_reg0f_out_stride0 = pstWdmaAttr->u16Stride0;
        if (pvCmdBuf == NULL)
        {
            LDC_REG_SET(MVar4 + 0x70, aVar9);
            LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x28, g_stLdcReg[u32DevId].nBk0Reg0a);
            LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x30, g_stLdcReg[u32DevId].nBk0Reg0c);
            LDC_REG_SET(g_u32LdcRegBase[u32DevId] + 0x3c, g_stLdcReg[u32DevId].nBk0Reg0f);
        }
        else
        {
            uVar8 = *pu32CurCmdLen;
            uVar5 = u32MaxCmdLen - 1;
            if (uVar8 < uVar5)
                *pu32CurCmdLen = uVar8 + 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8) = ((MVar4 + 0x70) & 0xffffff) >> 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8 + 4) = aVar9;
            MVar4 = g_u32LdcRegBase[u32DevId];
            aVar10 = g_stLdcReg[u32DevId].nBk0Reg0a;
            uVar8 = *pu32CurCmdLen;
            if (uVar8 < uVar5)
                *pu32CurCmdLen = uVar8 + 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8) = ((MVar4 + 0x28) & 0xffffff) >> 1;
            MVar4 = g_u32LdcRegBase[u32DevId];
            *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8 + 4) = aVar10;
            aVar11 = g_stLdcReg[u32DevId].nBk0Reg0c;
            uVar8 = *pu32CurCmdLen;
            if (uVar8 < uVar5)
                *pu32CurCmdLen = uVar8 + 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8) = ((MVar4 + 0x30) & 0xffffff) >> 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8 + 4) = aVar11;
            MVar4 = g_u32LdcRegBase[u32DevId];
            aVar7 = g_stLdcReg[u32DevId].nBk0Reg0f;
            uVar8 = *pu32CurCmdLen;
            if (uVar8 < uVar5)
                *pu32CurCmdLen = uVar8 + 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8) = ((MVar4 + 0x3c) & 0xffffff) >> 1;
            *(MI_U32 *)((int)pvCmdBuf + uVar8 * 8 + 4) = aVar7;
        }
        MVar4 = 0;
    }
    return MVar4;
}

MI_U32 HalLdcTrigDeWrap(MI_U32 u32DevId, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    u32 uVar1;
    volatile u32 *puVar2;
    MI_U32 MVar3;

    MI_U32 aVar4;
    MVar3 = g_u32LdcRegBase[u32DevId];
    if (pvCmdBuf == NULL)
    {
        g_stLdcReg[u32DevId].nBk0Reg27 = 0xfffeffff;
        LDC_REG_SET(MVar3 + 0x9c, 0xfffeffff);
    }
    else
    {
        g_stLdcReg[u32DevId].nBk0Reg27 = 0xfffffffe;
        uVar1 = *pu32CurCmdLen;
        if (uVar1 < u32MaxCmdLen - 1)
            *pu32CurCmdLen = uVar1 + 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar1 * 8) = ((MVar3 + 0x9c) & 0xffffff) >> 1;
        *(u32 *)((int)pvCmdBuf + uVar1 * 8 + 4) = 0xfffffffe;
    }
    puVar2 = (volatile u32 *)g_u32LdcRegBase[u32DevId];
    *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg00 = *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg00 | 1;
    if (pvCmdBuf == NULL)
    {
        *puVar2 = (g_stLdcReg[u32DevId].nBk0Reg00 & 1) | (*puVar2 & 0xfffffffe);
    }
    else
    {
        aVar4 = g_stLdcReg[u32DevId].nBk0Reg00;
        uVar1 = *pu32CurCmdLen;
        if (uVar1 < u32MaxCmdLen - 1)
            *pu32CurCmdLen = uVar1 + 1;
        *(u32 *)((int)pvCmdBuf + uVar1 * 8) = ((u32)puVar2 & 0xffffff) >> 1;
        *(MI_U32 *)((int)pvCmdBuf + uVar1 * 8 + 4) = aVar4;
    }
    *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg00 = *(u8 *)&g_stLdcReg[u32DevId].nBk0Reg00 & 0xfe;
    return 0;
}

MI_U32 HalLdcGetCurExecInstId(MI_U32 u32DevId)
{
    return *(volatile u32 *)0xFD3650D4 & 0xffff;
}

MI_U32 HalLdcIsr(MI_U32 u32DevId, MI_U32 u32WorkMode)
{
    MI_U16 MVar1;
    u32 uVar2;
    void *pvBase;
    u32 v2;

    pvBase = (void *)g_u32LdcRegBase[u32DevId];
    MVar1 = _BitIrqCpu(pvBase);
    v2 = (u32)MVar1;
    _MskIrqCpu(pvBase,0xffff);
    _ClrIrqCpu(pvBase);
    _MskIrqCpu(pvBase,0xfffe);
    if ((int)(v2 << 0x1f) < 0)
    {
        uVar2 = 0;
    }
    else
    {
        uVar2 = v2 & 0xe;
        if ((MVar1 & 0xe) != 0)
        {
            DBG_ERR(718, "Error INT [%x]\n", v2);
            uVar2 = 2;
        }
    }
    return uVar2;
}

MI_U32 HalLdcGetCycle(MI_U32 u32DevId)
{
    return *(volatile MI_U32 *)(g_u32LdcRegBase[u32DevId] + 0xac);
}
