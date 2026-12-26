#include "hal_disp_outpath_if.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_os.h"
#include "hal_disp.h"
#include "hal_disp_irq.h"
#include "hal_disp_st.h"
#include "hal_disp_utility.h"

#define REG_W(u32Reg) (*(volatile MI_U16 *)(0xFD000000 + ((u32Reg) << 1)))
#define W2BYTEMSK(u32Reg, u16Val, u16Mask) \
    (REG_W(u32Reg) = (REG_W(u32Reg) & (0xFFFF - (u16Mask))) | ((u16Val) & (u16Mask)))

#define PNL_DBG(line, fmt, args...) \
    DRV_DISP_OS_Printf(DISP_DBG_LEVEL_HAL, "\001" "7[HALPNL]%s %d:: " fmt, __FUNCTION__, line, ##args)

#define HAL_DISP_PNL_LPLL_REG_NUM 8

#define HAL_DISP_PNL_LPLL_100TO187D5MHZ 0
#define HAL_DISP_PNL_LPLL_50TO100MHZ    1
#define HAL_DISP_PNL_LPLL_25TO50MHZ     2
#define HAL_DISP_PNL_LPLL_12D5TO25MHZ   3
#define HAL_DISP_PNL_LPLL_MAX           4

#define IS_DCLK_LESS_9M(dclk)       ((dclk) < 9000000)
#define IS_DCLK_9M_TO_9D5M(dclk)    ((dclk) >= 9000000 && (dclk) < 9500000)
#define IS_DCLK_12D5M_TO_25M(dclk)  ((dclk) > 12500000 && (dclk) <= 25000000)
#define IS_DCLK_25M_TO_50M(dclk)    ((dclk) > 25000000 && (dclk) <= 50000000)
#define IS_DCLK_50M_TO_100M(dclk)   ((dclk) > 50000000 && (dclk) <= 100000000)
#define IS_DCLK_100M_TO_187D5M(dclk) ((dclk) > 100000000 && (dclk) <= 187500000)

#define IS_BPS_LESS_100M(dclk)      ((dclk) <= 100000000)
#define IS_BPS_100M_TO_200M(dclk)   ((dclk) > 100000000 && (dclk) <= 200000000)
#define IS_BPS_200M_TO_400M(dclk)   ((dclk) > 200000000 && (dclk) <= 400000000)
#define IS_BPS_400M_TO_800M(dclk)   ((dclk) > 400000000 && (dclk) <= 800000000)
#define IS_BPS_800M_TO_1500M(dclk)  ((dclk) > 800000000 && (dclk) <= 1500000000)

HAL_DISP_ST_PnlLpllTbl_t g_lpllSettingTbl[HAL_DISP_PNL_LPLL_MAX][HAL_DISP_PNL_LPLL_REG_NUM] = {
    {{0x103784, 0x0041}, {0x103780, 0x0A81}, {0x103782, 0x0420}, {0x103786, 0x0000},
     {0x103788, 0x0500}, {0x103794, 0x0001}, {0x103796, 0x0000}, {0x103784, 0x0080}},
    {{0x103784, 0x0042}, {0x103780, 0x0A81}, {0x103782, 0x0420}, {0x103786, 0x0001},
     {0x103788, 0x0500}, {0x103794, 0x0001}, {0x103796, 0x0000}, {0x103784, 0x0081}},
    {{0x103784, 0x0043}, {0x103780, 0x0A81}, {0x103782, 0x0420}, {0x103786, 0x0002},
     {0x103788, 0x0500}, {0x103794, 0x0001}, {0x103796, 0x0000}, {0x103784, 0x0082}},
    {{0x103784, 0x0083}, {0x103780, 0x0A81}, {0x103782, 0x0420}, {0x103786, 0x0003},
     {0x103788, 0x0500}, {0x103794, 0x0001}, {0x103796, 0x0000}, {0x103784, 0x0083}},
};

MI_U16 g_u16LpllLoopGainDsi[HAL_DISP_PNL_LPLL_MAX] = {16, 16, 16, 16};
MI_U16 g_u16LpllLoopDivDsi[HAL_DISP_PNL_LPLL_MAX] = {1, 2, 4, 8};
MI_U16 g_u16LpllLoopGain[HAL_DISP_PNL_LPLL_MAX] = {16, 16, 16, 16};
MI_U16 g_u16LpllLoopDiv[HAL_DISP_PNL_LPLL_MAX] = {8, 16, 32, 64};

static void _HAL_DISP_OUTPATH_SetTgenModeEn(MI_U8 u8Val)
{
    W2BYTEMSK(0x123C00, u8Val ? 0x0100 : 0, 0x0100);
}

static void _HAL_DISP_OUTPATH_SetLcdRgbVsyncPol(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D30, 0, 0x0010);
    W2BYTEMSK(0x123C90, 0, 0x0002);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D30, u16Val ? 0x0010 : 0, 0x0010);
    }
    else
    {
        W2BYTEMSK(0x123C90, u16Val ? 0x0002 : 0, 0x0002);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbHsyncPol(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D30, 0, 0x0020);
    W2BYTEMSK(0x123C90, 0, 0x0004);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D30, u16Val ? 0x0020 : 0, 0x0020);
    }
    else
    {
        W2BYTEMSK(0x123C90, u16Val ? 0x0004 : 0, 0x0004);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbClkPol(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D30, 0, 0x0008);
    W2BYTEMSK(0x123CBC, 0, 0x0004);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D30, u16Val ? 0x0008 : 0, 0x0008);
    }
    else
    {
        W2BYTEMSK(0x123CBC, u16Val ? 0x0004 : 0, 0x0004);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbDswap(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U8 u8Val)
{
    DRV_DISP_OS_Printf(DISP_DBG_LEVEL_PNL, "\001" "7[HAL_DISP_]%s %d, RGB Data swap: %d\n", __FUNCTION__, 186, u8Val);
    W2BYTEMSK(0x123D32, 0, 0x0040);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D32, u8Val ? 0x0040 : 0, 0x0040);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdDisp1Used(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D20, 0, 0x0040);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D20, u16Val ? 0x0040 : 0, 0x0040);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdDisp1Type(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D20, 0, 0x0007);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D20, u16Val, 0x0007);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbDtype(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val, MI_U32 u32Interface)
{
    MI_U16 u16YcSwapEn, u16UvSwapEn;

    DRV_DISP_OS_Printf(DISP_DBG_LEVEL_PNL, "\001" "7[HALDISP]%s %d, Dtype Bus cfg: %s\n", __FUNCTION__, 219, PARSING_RGB_DTYPE(u16Val));
    W2BYTEMSK(0x123D32, 0, 0x003F);
    W2BYTEMSK(0x123CAE, 0, 0x0028);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D32, u16Val, 0x003F);
    }
    else if (u32Interface == MHAL_DISP_INTF_TTL)
    {
        if (u16Val == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB888)
        {
            W2BYTEMSK(0x123C48, 0, 0x0180);
        }
        else if (u16Val == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB666)
        {
            W2BYTEMSK(0x123C48, 0x0080, 0x0180);
        }
        else if (u16Val == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB565)
        {
            W2BYTEMSK(0x123C48, 0x0100, 0x0180);
        }
        else
        {
            CamOsPrintf("\33[1;31mNot support format:%s\n\33[m", PARSING_RGB_DTYPE(u16Val));
        }
    }
    else
    {
        if (u16Val == 0x10 || u16Val == 0x20)
        {
            u16YcSwapEn = 0;
            u16UvSwapEn = 0;
        }
        else if (u16Val == 0x11 || u16Val == 0x21)
        {
            u16YcSwapEn = 0;
            u16UvSwapEn = 1;
        }
        else if (u16Val == 0x14 || u16Val == 0x24)
        {
            u16YcSwapEn = 1;
            u16UvSwapEn = 0;
        }
        else if (u16Val == 0x15 || u16Val == 0x25)
        {
            u16YcSwapEn = 1;
            u16UvSwapEn = 1;
        }
        else
        {
            CamOsPrintf("\33[1;31mNot support format:%s\n\33[m", PARSING_RGB_DTYPE(u16Val));
            u16YcSwapEn = 0;
            u16UvSwapEn = 0;
        }
        W2BYTEMSK(0x123CAE, u16YcSwapEn ? 0x0008 : 0, 0x0008);
        W2BYTEMSK(0x123CAE, u16UvSwapEn ? 0x0020 : 0, 0x0020);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdBtEncMode(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123DC0, 0, 0x0100);
    W2BYTEMSK(0x123CBC, 0, 0x0001);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123DC0, u16Val ? 0x0100 : 0, 0x0100);
    }
    else
    {
        W2BYTEMSK(0x123CBC, u16Val, 0x0001);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdBtEncModeEn(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123DC0, 0, 0x8000);
    W2BYTEMSK(0x123CAE, 0, 0x0800);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123DC0, u16Val ? 0x8000 : 0, 0x8000);
    }
    else
    {
        W2BYTEMSK(0x123CAE, u16Val ? 0x0800 : 0, 0x0800);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdBt601En(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123DC0, 0, 0x0004);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123DC0, u16Val ? 0x0004 : 0, 0x0004);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdBt656En(MI_U16 u16Val)
{
    W2BYTEMSK(0x123DC0, u16Val, 0x0001);
}

static void _HAL_DISP_OUTPATH_SetYuv444To422(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123CAE, 0, 0x0010);
    if (eScanMd == E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT || eScanMd == E_MI_DISP_MHALPNL_SCAN_INTERLACE_EXT)
    {
        W2BYTEMSK(0x123CAE, u16Val ? 0x0010 : 0, 0x0010);
    }
}

static void _HAL_DISP_OUTPATH_SetBtModeSel(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CAE, u16Val << 8, 0x0300);
}

static void _HAL_DISP_OUTPATH_SetBtModeAuto(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CAE, u16Val ? 0x0400 : 0, 0x0400);
}

static void _HAL_DISP_OUTPATH_SetTtlMux(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C94, u16Val ? 0x0002 : 0, 0x0002);
}

static void _HAL_DISP_OUTPATH_SetBtMux(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C94, u16Val ? 0x0001 : 0, 0x0001);
}

static void _HAL_DISP_OUTPATH_SetCkgPipeTtl(MI_U16 u16Val)
{
    W2BYTEMSK(0x11334C, 0, 0x0001);
    W2BYTEMSK(0x11334C, u16Val ? 0x0004 : 0, 0x0004);
}

static void _HAL_DISP_OUTPATH_SetCkgPipeBt(MI_U16 u16Val)
{
    W2BYTEMSK(0x11334C, 0, 0x0010);
    W2BYTEMSK(0x11334C, u16Val ? 0x0040 : 0, 0x0040);
}

static void _HAL_DISP_OUTPATH_SetCkgLcd(void)
{
    W2BYTEMSK(0x113348, 0, 0x0001);
    W2BYTEMSK(0x113348, 0, 0x0004);
}

static void _HAL_DISP_OUTPATH_SetCkgBtClk(void)
{
    W2BYTEMSK(0x113348, 0, 0x1000);
    W2BYTEMSK(0x113348, 0, 0x4000);
}

static void _HAL_DISP_OUTPATH_SetLcdRgbR2YMode(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D32, 0, 0x0080);
    REG_W(0x123CAE) |= 0x0001;
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D32, u16Val ? 0x0080 : 0, 0x0080);
    }
    else
    {
        W2BYTEMSK(0x123CAE, 0, 0x0001);
        REG_W(0x123CAE) |= 0x0002;
    }
}

static void _HAL_DISP_OUTPATH_SetOdClkRate(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C92, u16Val, 0x000F);
}

static void _HAL_DISP_OUTPATH_LpllSetSscEn(MI_U8 u8Val)
{
    W2BYTEMSK(0x10379C, u8Val ? 0x8000 : 0, 0x8000);
}

static void _HAL_DISP_OUTPATH_LpllSetSscSpan(MI_U16 u16Val)
{
    W2BYTEMSK(0x10379E, u16Val, 0x3FFF);
}

static void _HAL_DISP_OUTPATH_LpllSetSscStep(MI_U16 u16Val)
{
    W2BYTEMSK(0x10379C, u16Val, 0x0FFF);
}

static void _HAL_DISP_OUTPATH_LcdSetRgbDeltaMode(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U8 u8DummyMode, MI_DISP_IMPL_MhalPnlRgbDeltaMode_e eOddLine,
    MI_DISP_IMPL_MhalPnlRgbDeltaMode_e eEvenLine)
{
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D36, 0x0001, 0x0001);
        W2BYTEMSK(0x123D36, u8DummyMode ? 0x0002 : 0, 0x0002);
        W2BYTEMSK(0x123D36, eOddLine << 2, 0x001C);
        W2BYTEMSK(0x123D36, eEvenLine << 5, 0x00E0);
    }
}

static void _HAL_DISP_OUTPATH_SetTgenVfdeSt0(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CB0, u16Val, 0x0FFF);
}

static void _HAL_DISP_OUTPATH_SetTgenVfdeEnd0(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CB2, u16Val, 0x0FFF);
}

static void _HAL_DISP_OUTPATH_SetTgenVfdeSt1(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CB4, u16Val, 0x0FFF);
}

static void _HAL_DISP_OUTPATH_SetTgenVfdeEnd1(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CB6, u16Val, 0x0FFF);
}

static void _HAL_DISP_OUTPATH_SetTgenField0St(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CB8, u16Val, 0x0FFF);
}

static void _HAL_DISP_OUTPATH_SetTgenField0End(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CBA, u16Val, 0x0FFF);
}

static void _HAL_DISP_OUTPATH_SetBtClip(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CBC, u16Val ? 0x0002 : 0, 0x0002);
}

static void _HAL_DISP_OUTPATH_SetRegenMode(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CBE, u16Val, 0x0001);
}

static void _HAL_DISP_OUTPATH_SetTgenFwVtt(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C10, u16Val, 0x0001);
}

static void _HAL_DISP_OUTPATH_SetTgenSwReset(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C00, u16Val, 0x00FF);
}

static void _HAL_DISP_OUTPATH_SetRgbSwap(MI_U8 u8ChR, MI_U8 u8ChG, MI_U8 u8ChB)
{
    MI_U16 u16R, u16G, u16B;
    MI_U32 u32Reg = 0x123C48;

    u16B = u8ChB == 1 ? 0x0001 : u8ChB == 2 ? 0x0002 : u8ChB == 3 ? 0x0003 : 0;
    u16G = u8ChG == 1 ? 0x0004 : u8ChG == 2 ? 0x0008 : u8ChG == 3 ? 0x000C : 0;
    u16R = u8ChR == 1 ? 0x0010 : u8ChR == 2 ? 0x0020 : u8ChR == 3 ? 0x0030 : 0;
    W2BYTEMSK(u32Reg, u16R | u16G | u16B, 0x003F);
}

static void _HAL_DISP_OUTPATH_SetRgbMlSwap(MI_U8 u8Val)
{
    MI_U32 u32Reg = 0x123C48;

    W2BYTEMSK(u32Reg, u8Val ? 0x0040 : 0, 0x0040);
}

static void _HAL_DISP_OUTPATH_ClrFrmSyncStatus(MI_U16 u16Val)
{
    REG_W(0x123C6E) |= u16Val ? 0xC000 : 0;
}

static void _HAL_DISP_OUTPATH_SetFpllMode(MI_U16 u16Val)
{
    W2BYTEMSK(0x103798, u16Val, 0x0001);
}

static void _HAL_DISP_OUTPATH_SetFpllIdclk(MI_U16 u16Val)
{
    W2BYTEMSK(0x11334C, u16Val ? ((u16Val & 0x3) << 2) | 0x0040 : 0, 0x00CC);
}

static void _HAL_DISP_OUTPATH_FpllIdclkSel(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CDE, u16Val ? (u16Val & 0x3) | 0x0004 : 0, 0x000F);
}

static void _HAL_DISP_OUTPATH_SetFpllStepGain(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C74, u16Val, 0x0FFF);
}

static void _HAL_DISP_OUTPATH_SetFpllPhaseGain(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C76, u16Val, 0x000F);
}

static void _HAL_DISP_OUTPATH_SetFpllFreqGain(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C76, u16Val << 4, 0x00F0);
}

static void _HAL_DISP_OUTPATH_SetFpllPhaseLockThd(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C76, u16Val << 8, 0xFF00);
}

static void _HAL_DISP_OUTPATH_SetFpllAbsLimit(MI_U32 u32Val)
{
    MI_U16 u16Val;

    u16Val = u32Val & 0xFFFF;
    W2BYTEMSK(0x123C78, u16Val, 0xFFFF);
    u16Val = (u32Val >> 16) & 0xFFFF;
    W2BYTEMSK(0x123C7A, u16Val, 0x000F);
}

static void _HAL_DISP_OUTPATH_SetFrmPllEn(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C6A, u16Val, 0x0001);
}

static void _HAL_DISP_OUTPATH_SetFpllOvsSel(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C6A, u16Val ? 0x0002 : 0, 0x0002);
}

static void _HAL_DISP_OUTPATH_SetFrmPllRst(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C6A, u16Val ? 0x0080 : 0, 0x0080);
}

static void _HAL_DISP_OUTPATH_SetFpllfreerunClr(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C6A, u16Val ? 0x0100 : 0, 0x0100);
}

static void _HAL_DISP_OUTPATH_SynSetSelf(void)
{
    MI_U16 u16Val;

    u16Val = REG_W(0x103790);
    W2BYTEMSK(0x123C64, u16Val, 0xFFFF);
    u16Val = REG_W(0x103792);
    W2BYTEMSK(0x123C66, u16Val, 0x00FF);
}

static void _HAL_DISP_OUTPATH_SynSetMux(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C68, u16Val, 0x0001);
}

static void _HAL_DISP_OUTPATH_FpllTotalCntMux(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C6C, u16Val, 0x0001);
}

static void _HAL_DISP_OUTPATH_FpllDiffCntMux(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C6C, u16Val ? 0x0002 : 0, 0x0002);
}

static void _HAL_DISP_OUTPATH_FpllCntAutoEn(MI_U16 u16Val)
{
    W2BYTEMSK(0x123C6C, u16Val ? 0x0004 : 0, 0x0004);
}

static void _HAL_DISP_OUTPATH_VfreqCtrlMode(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CE8, u16Val, 0x0003);
}

static void _HAL_DISP_OUTPATH_VfreqIdclkFmask(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CEA, u16Val, 0x00FF);
}

static void _HAL_DISP_OUTPATH_VfreqOdclkFmask(MI_U16 u16Val)
{
    W2BYTEMSK(0x123CEA, u16Val << 8, 0xFF00);
}

static void _HAL_DISP_OUTPATH_GetFpllLockStatus(MI_U16 *pu16Val)
{
    *pu16Val = REG_W(0x123C6E);
}

static void _HAL_DISP_OUTPATH_SetLcdRgbVSyncWidth(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D2C, 0, 0xFF00);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D2C, u16Val << 8, 0xFF00);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbVBp(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D24, 0, 0x1FFF);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D24, u16Val, 0x1FFF);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbVPorchTotal(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D26, 0, 0x1FFF);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D26, u16Val, 0x1FFF);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbVActive(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D4A, 0, 0x1FFF);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D4A, u16Val, 0x1FFF);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbHSyncWidth(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D2C, 0, 0x00FF);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D2C, u16Val, 0x00FF);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbHBp(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D28, 0, 0x1FFF);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D28, u16Val, 0x1FFF);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbHPorchTotal(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D2A, 0, 0x1FFF);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D2A, u16Val, 0x1FFF);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbHActive(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D48, 0, 0x1FFF);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D48, u16Val, 0x1FFF);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdRgbFramePixelCnt(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U32 u32Cnt)
{
    MI_U16 u16Val;

    W2BYTEMSK(0x123D70, 0, 0xFFFF);
    W2BYTEMSK(0x123D72, 0, 0xFFFF);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        u16Val = u32Cnt & 0xFFFF;
        W2BYTEMSK(0x123D70, u16Val, 0xFFFF);
        u16Val = (u32Cnt >> 16) & 0xFFFF;
        W2BYTEMSK(0x123D72, u16Val, 0xFFFF);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdMiscTgenSyncEn(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123E46, 0, 0x0010);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123E46, u16Val ? 0x0010 : 0, 0x0010);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdMiscSwReset(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123E00, 0, 0x0001);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123E00, u16Val, 0x0001);
    }
}

static void _HAL_DISP_OUTPATH_SetLcdAutoAffReset(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg = 0x123E80;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val ? 0x0007 : 0, 0x0007, pCmdqCtx);
    }
}

static void _HAL_DISP_OUTPATH_IfSetFrmScanningConfig(void *pCtx)
{
    _HAL_DISP_OUTPATH_SetTgenSwReset(1);
    _HAL_DISP_OUTPATH_SetTgenVfdeSt0(0);
    _HAL_DISP_OUTPATH_SetTgenVfdeEnd0(0);
    _HAL_DISP_OUTPATH_SetTgenVfdeSt1(0);
    _HAL_DISP_OUTPATH_SetTgenVfdeEnd1(0);
    _HAL_DISP_OUTPATH_SetTgenField0St(0);
    _HAL_DISP_OUTPATH_SetTgenField0End(0);
    _HAL_DISP_OUTPATH_SetBtClip(0);
    _HAL_DISP_OUTPATH_SetRegenMode(1);
    _HAL_DISP_OUTPATH_SetTgenSwReset(0);
    _HAL_DISP_OUTPATH_SetTgenFwVtt(1);
}

static MI_U8 _HAL_DISP_OUTPATH_OpIfGetPnlLpllIdx(MI_U64 u64Dclk, MI_U16 *pu16Idx, MI_U8 bDsi)
{
    MI_U8 u8Ret = 1;

    if (bDsi)
    {
        if (IS_BPS_LESS_100M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_MAX;
            u8Ret = 0;
        }
        else if (IS_BPS_100M_TO_200M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_12D5TO25MHZ;
        }
        else if (IS_BPS_200M_TO_400M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_25TO50MHZ;
        }
        else if (IS_BPS_400M_TO_800M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_50TO100MHZ;
        }
        else if (IS_BPS_800M_TO_1500M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_100TO187D5MHZ;
        }
        else
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_MAX;
            u8Ret = 0;
        }
    }
    else
    {
        if (IS_DCLK_LESS_9M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_MAX;
            u8Ret = 0;
        }
        else if (IS_DCLK_9M_TO_9D5M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_MAX;
            u8Ret = 1;
        }
        else if (IS_DCLK_12D5M_TO_25M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_12D5TO25MHZ;
        }
        else if (IS_DCLK_25M_TO_50M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_25TO50MHZ;
        }
        else if (IS_DCLK_50M_TO_100M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_50TO100MHZ;
        }
        else if (IS_DCLK_100M_TO_187D5M(u64Dclk))
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_100TO187D5MHZ;
        }
        else
        {
            *pu16Idx = HAL_DISP_PNL_LPLL_MAX;
            u8Ret = 0;
        }
    }
    return u8Ret;
}

static void _HAL_DISP_OUTPATH_LpllDumpSetting(MI_U16 u16Idx, MI_U8 bDsi, MI_U8 bLpll1)
{
    MI_U16 u16StartIdx, u16EndIdx, u16RegIdx;

    if (u16Idx < HAL_DISP_PNL_LPLL_MAX)
    {
        u16StartIdx = bDsi ? 1 : 0;
        u16EndIdx = bDsi ? HAL_DISP_PNL_LPLL_REG_NUM : HAL_DISP_PNL_LPLL_REG_NUM - 1;
        DISP_DBG(888, DISP_DBG_LEVEL_PNL, ", Idx:%d, Num(%d %d), bDsi:%d, bLpll1:%d\n", u16Idx, u16StartIdx, u16EndIdx, bDsi, bLpll1);
        for (u16RegIdx = u16StartIdx; u16RegIdx < u16EndIdx; u16RegIdx++)
        {
            if (g_lpllSettingTbl[u16Idx][u16RegIdx].address == 0xFFFFFFF)
            {
                continue;
            }
            if (!bLpll1)
            {
                REG_W(g_lpllSettingTbl[u16Idx][u16RegIdx].address) = g_lpllSettingTbl[u16Idx][u16RegIdx].value;
            }
        }
    }
}

static void _HAL_DISP_OUTPATH_LpllSetLpllSet(MI_U32 u32LpllSet, MI_U8 bLpll1)
{
    MI_U16 u16LpllSetLo, u16LpllSetHi;

    u16LpllSetLo = (MI_U16)(u32LpllSet & 0x0000FFFF);
    u16LpllSetHi = (MI_U16)((u32LpllSet & 0x00FF0000) >> 16);
    if (!bLpll1)
    {
        REG_W(0x103790) = u16LpllSetLo;
        REG_W(0x103792) = u16LpllSetHi;
    }
}

static MI_U16 _HAL_DISP_OUTPATH_OpIfGetPnlLpllGain(MI_U16 u16Idx, MI_U8 bDsi)
{
    MI_U16 *pu16Tbl = NULL;

    pu16Tbl = bDsi ? g_u16LpllLoopGainDsi : g_u16LpllLoopGain;
    return u16Idx < HAL_DISP_PNL_LPLL_MAX ? pu16Tbl[u16Idx] : 1;
}

static MI_U16 _HAL_DISP_OUTPATH_OpIfGetPnlLpllDiv(MI_U16 u16Idx, MI_U8 bDsi)
{
    MI_U16 *pu16Tbl = NULL;

    pu16Tbl = bDsi ? g_u16LpllLoopDivDsi : g_u16LpllLoopDiv;
    return u16Idx < HAL_DISP_PNL_LPLL_MAX ? pu16Tbl[u16Idx] : 1;
}

static void _HAL_DISP_OUTPATH_LpllSetTbl(MI_U16 u16LpllIdx, MI_U32 u32LpllSet, MI_U8 bDsi, MI_U32 u32Interface, MI_U32 u32DevId)
{
    MI_U8 bLpll1;

    bLpll1 = u32Interface == MHAL_DISP_INTF_LVDS1 ? 1
             : u32Interface == MHAL_DISP_INTF_TTL || u32Interface == MHAL_DISP_INTF_BT601 || u32Interface == MHAL_DISP_INTF_BT656
                 ? (u32DevId == 1 ? 1 : 0)
                 : 0;
    _HAL_DISP_OUTPATH_LpllDumpSetting(u16LpllIdx, bDsi, bLpll1);
    _HAL_DISP_OUTPATH_LpllSetLpllSet(u32LpllSet, bLpll1);
}

static void _HAL_DISP_OUTPATH_LcdIsrEnable(HAL_DISP_IRQ_LcdIrqType_e enLcdType, MI_BOOL *pbEn)
{
    MI_U16 u16Val = 0, u16Msk = 0;
    MI_BOOL bEnable = *pbEn;

    DISP_DBG(972, DISP_DBG_LEVEL_HAL, ", Type:%x, En:%d\n", enLcdType, bEnable);
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_FRM_END)
    {
        u16Msk |= 0x0001;
        u16Val |= bEnable ? 0 : 0x0001;
    }
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_IDX_RDY)
    {
        u16Msk |= 0x0002;
        u16Val |= bEnable ? 0 : 0x0002;
    }
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_CMD_RDY)
    {
        u16Msk |= 0x0004;
        u16Val |= bEnable ? 0 : 0x0004;
    }
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_FLM)
    {
        u16Msk |= 0x0200;
        u16Val |= bEnable ? 0 : 0x0200;
    }
    REG_W(0x123D10) = (REG_W(0x123D10) & ~u16Msk) | (u16Val & u16Msk);
}

static void _HAL_DISP_OUTPATH_LcdGetIrqFlag(HAL_DISP_IRQ_LcdIrqType_e enLcdType, MI_U32 *pu32Flag)
{
    MI_U16 u16Val, u16IrqMsk;

    *pu32Flag = 0;
    u16Val = REG_W(0x123D16);
    u16IrqMsk = REG_W(0x123D10);
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_FRM_END)
    {
        *pu32Flag |= u16Val & 0x0001 ? E_HAL_DISP_IRQ_TYPE_LCD_FRM_END : 0;
    }
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_IDX_RDY)
    {
        *pu32Flag |= u16Val & 0x0002 ? E_HAL_DISP_IRQ_TYPE_LCD_IDX_RDY : 0;
    }
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_CMD_RDY)
    {
        *pu32Flag |= u16Val & 0x0004 ? E_HAL_DISP_IRQ_TYPE_LCD_CMD_RDY : 0;
    }
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_FLM)
    {
        *pu32Flag |= u16Val & 0x0200 ? E_HAL_DISP_IRQ_TYPE_LCD_FLM : 0;
    }
    DISP_DBG(1028, DISP_DBG_LEVEL_HAL, ", enLcdType:%x, Flag:%lx (%04x %04x)\n", enLcdType, *pu32Flag, u16IrqMsk, u16Val);
}

static void _HAL_DISP_OUTPATH_LcdClearIrq(HAL_DISP_IRQ_LcdIrqType_e enLcdType, void *pCfg)
{
    MI_U16 u16Val = 0, u16Msk = 0;

    DISP_DBG(1039, DISP_DBG_LEVEL_HAL, ", enLcdType:%x\n", enLcdType);
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_IDX_RDY)
    {
        u16Msk |= 0x0002;
        u16Val |= 0x0002;
    }
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_CMD_RDY)
    {
        u16Msk |= 0x0004;
        u16Val |= 0x0004;
    }
    if (enLcdType & E_HAL_DISP_IRQ_TYPE_LCD_FLM)
    {
        REG_W(0x123D1A) |= 0x0200;
    }
    if (u16Msk)
    {
        REG_W(0x123D1A) |= u16Val;
        REG_W(0x123D10) |= u16Val;
    }
}

static void _HAL_DISP_OUTPATH_LcdGetIrqId(MI_U8 *pu8Id)
{
    *pu8Id = 1;
}

MI_U8 HAL_DISP_OUTPATH_NotSupport(MI_U32 u32Line, MI_U8 *pfile, MI_U8 *pstr)
{
    DRV_DISP_OS_Printf(DISP_DBG_LEVEL_NOT_SUPPORT, "\001" "7[%s] Not Support :%s %s@%d\n", __FUNCTION__, pstr, pfile, u32Line);
    return 0;
}

void HAL_DISP_OUTPATH_SetLcdRgbEn(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val)
{
    W2BYTEMSK(0x123D30, 0, 0x0001);
    if (eScanMd < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
    {
        W2BYTEMSK(0x123D30, u16Val ? 0x0001 : 0, 0x0001);
    }
}

void HAL_DISP_OUTPATH_LpllSetSscEn(MI_U8 u8Val)
{
    _HAL_DISP_OUTPATH_LpllSetSscEn(u8Val);
}

void HAL_DISP_OUTPATH_LpllSetSscConfigEx(MI_DISP_IMPL_MhalPnlUnifiedTgnSpreadSpectrumConfig_t *pstSscCfg)
{
    DISP_DBG(1098, DISP_DBG_LEVEL_PNL, ", Span:0x%x, Step:0x%x\n", pstSscCfg->u16SpreadSpectrumSpan, pstSscCfg->u16SpreadSpectrumStep);
    _HAL_DISP_OUTPATH_LpllSetSscStep(pstSscCfg->u16SpreadSpectrumStep);
    _HAL_DISP_OUTPATH_LpllSetSscSpan(pstSscCfg->u16SpreadSpectrumSpan);
    _HAL_DISP_OUTPATH_LpllSetSscEn(1);
}

void HAL_DISP_OUTPATH_SetTgenExtHsEn(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg = 0x123C10;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val ? 0x0002 : 0, 0x0002, pCmdqCtx);
    }
}

void HAL_DISP_OUTPATH_LcdSetUnifiedPrototypeConfig(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstUfdParamCfg = &pstDevContain->stPnlUdParamCfg;
    MI_DISP_IMPL_MhalPnlScanMode_e ePnlScanMode;
    MI_U16 u16RgbDtype;
    MI_U8 u8RgbDswap;
    MI_U8 u8RgbDummy;

    u16RgbDtype = (MI_U16)pstUfdParamCfg->stRgbDataInfo.eRgbDtype;
    u8RgbDswap = pstUfdParamCfg->stRgbDataInfo.u8RgbDswap;
    u8RgbDummy = pstUfdParamCfg->stRgbDeltaInfo.u8DummyMode;
    ePnlScanMode = pstUfdParamCfg->ePnlScanMode;
    if (pstUfdParamCfg->u8RgbDataFlag)
    {
        _HAL_DISP_OUTPATH_SetLcdRgbDswap(ePnlScanMode, u8RgbDswap);
    }
    if (pstDevContain->u32Interface == MHAL_DISP_INTF_TTL)
    {
        _HAL_DISP_OUTPATH_SetLcdDisp1Used(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdDisp1Type(ePnlScanMode, 2);
        _HAL_DISP_OUTPATH_SetLcdRgbDtype(ePnlScanMode, u16RgbDtype, pstDevContain->u32Interface);
        _HAL_DISP_OUTPATH_SetLcdBtEncMode(ePnlScanMode, 0);
        _HAL_DISP_OUTPATH_SetLcdBtEncModeEn(ePnlScanMode, 0);
        _HAL_DISP_OUTPATH_SetLcdBt601En(ePnlScanMode, 0);
        HAL_DISP_OUTPATH_SetLcdRgbEn(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetYuv444To422(ePnlScanMode, 0);
        _HAL_DISP_OUTPATH_SetBtModeSel(0);
        _HAL_DISP_OUTPATH_SetBtModeAuto(0);
        if (ePnlScanMode < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
        {
            _HAL_DISP_OUTPATH_SetTtlMux(1);
            _HAL_DISP_OUTPATH_SetCkgPipeTtl(1);
        }
        else if (ePnlScanMode == E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
        {
            _HAL_DISP_OUTPATH_SetTtlMux(0);
            _HAL_DISP_OUTPATH_SetCkgPipeTtl(0);
        }
        else
        {
            DISP_ERR(1194, ", ePnlScanMode is invalid value: %d\n", ePnlScanMode);
        }
        _HAL_DISP_OUTPATH_SetCkgLcd();
        if (ePnlScanMode < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
        {
            _HAL_DISP_OUTPATH_IfSetFrmScanningConfig(pCtx);
        }
        _HAL_DISP_OUTPATH_SetLcdAutoAffReset(1, pCtx);
    }
    else if (pstDevContain->u32Interface == MHAL_DISP_INTF_BT656)
    {
        _HAL_DISP_OUTPATH_SetLcdDisp1Used(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdDisp1Type(ePnlScanMode, 2);
        _HAL_DISP_OUTPATH_SetLcdRgbDtype(ePnlScanMode, 0x20 | ((u16RgbDtype & 0x70) >> 4), pstDevContain->u32Interface);
        _HAL_DISP_OUTPATH_SetLcdBtEncMode(ePnlScanMode, 0);
        _HAL_DISP_OUTPATH_SetLcdRgbR2YMode(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdBtEncModeEn(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdBt601En(ePnlScanMode, 0);
        HAL_DISP_OUTPATH_SetLcdRgbEn(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetYuv444To422(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetCkgPipeTtl(0);
        _HAL_DISP_OUTPATH_SetTtlMux(0);
        _HAL_DISP_OUTPATH_IfSetFrmScanningConfig(pCtx);
        if (ePnlScanMode < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
        {
            _HAL_DISP_OUTPATH_SetBtModeAuto(0);
            _HAL_DISP_OUTPATH_SetOdClkRate(1);
            _HAL_DISP_OUTPATH_SetBtMux(1);
            _HAL_DISP_OUTPATH_SetBtModeSel(0);
            _HAL_DISP_OUTPATH_SetCkgPipeBt(1);
            _HAL_DISP_OUTPATH_SetCkgLcd();
            _HAL_DISP_OUTPATH_SetLcdAutoAffReset(1, pCtx);
        }
        else if (ePnlScanMode == E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
        {
            _HAL_DISP_OUTPATH_SetBtModeAuto(1);
            _HAL_DISP_OUTPATH_SetBtMux(0);
            _HAL_DISP_OUTPATH_SetBtModeSel(0);
            _HAL_DISP_OUTPATH_SetCkgPipeBt(0);
            _HAL_DISP_OUTPATH_SetCkgBtClk();
        }
        else
        {
            DISP_ERR(1243, ", ePnlScanMode is invalid value: %d\n", ePnlScanMode);
        }
    }
    else if (pstDevContain->u32Interface == MHAL_DISP_INTF_BT1120)
    {
        _HAL_DISP_OUTPATH_SetLcdDisp1Used(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdDisp1Type(ePnlScanMode, 2);
        _HAL_DISP_OUTPATH_SetLcdRgbDtype(ePnlScanMode, 0x10 | ((u16RgbDtype & 0x70) >> 4), pstDevContain->u32Interface);
        _HAL_DISP_OUTPATH_SetLcdBtEncMode(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdRgbR2YMode(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdBtEncModeEn(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdBt601En(ePnlScanMode, 0);
        HAL_DISP_OUTPATH_SetLcdRgbEn(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetCkgPipeTtl(0);
        _HAL_DISP_OUTPATH_SetYuv444To422(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetTtlMux(0);
        _HAL_DISP_OUTPATH_IfSetFrmScanningConfig(pCtx);
        if (ePnlScanMode < E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
        {
            _HAL_DISP_OUTPATH_SetBtModeAuto(0);
            _HAL_DISP_OUTPATH_SetOdClkRate(0);
            _HAL_DISP_OUTPATH_SetBtMux(1);
            _HAL_DISP_OUTPATH_SetBtModeSel(0);
            _HAL_DISP_OUTPATH_SetCkgPipeBt(1);
            _HAL_DISP_OUTPATH_SetCkgLcd();
            _HAL_DISP_OUTPATH_SetLcdAutoAffReset(1, pCtx);
        }
        else if (ePnlScanMode == E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT)
        {
            _HAL_DISP_OUTPATH_SetBtModeAuto(1);
            _HAL_DISP_OUTPATH_SetBtMux(0);
            _HAL_DISP_OUTPATH_SetBtModeSel(2);
            _HAL_DISP_OUTPATH_SetCkgPipeBt(0);
            _HAL_DISP_OUTPATH_SetCkgBtClk();
        }
        else
        {
            DISP_ERR(1284, ", ePnlScanMode is invalid value: %d\n", ePnlScanMode);
        }
    }
    else if (pstDevContain->u32Interface == MHAL_DISP_INTF_SRGB)
    {
        _HAL_DISP_OUTPATH_SetLcdBt656En(0);
        _HAL_DISP_OUTPATH_SetLcdBt601En(ePnlScanMode, 0);
        _HAL_DISP_OUTPATH_SetLcdDisp1Used(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetLcdDisp1Type(ePnlScanMode, 2);
        _HAL_DISP_OUTPATH_SetLcdBtEncModeEn(ePnlScanMode, 0);
        HAL_DISP_OUTPATH_SetLcdRgbEn(ePnlScanMode, 1);
        _HAL_DISP_OUTPATH_SetOdClkRate(u8RgbDummy ? 3 : 2);
        _HAL_DISP_OUTPATH_SetTtlMux(1);
        _HAL_DISP_OUTPATH_SetCkgPipeTtl(1);
        _HAL_DISP_OUTPATH_SetCkgLcd();
        _HAL_DISP_OUTPATH_SetLcdAutoAffReset(1, pCtx);
    }
    HAL_DISP_OUTPATH_SetTgenExtHsEn(0, pCtx);
}

void HAL_DISP_OUTPATH_LcdSetUnifiedTimeGenConfig(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstUfdParamCfg = &pstDevContain->stPnlUdParamCfg;
    MI_DISP_IMPL_MhalPnlScanMode_e ePnlScanMode = pstUfdParamCfg->ePnlScanMode;
    MI_U16 u16VsyncSt, u16HsyncSt;
    MI_U16 u16VdeSt, u16HdeSt;
    MI_U32 u32PixelCnt;

    u16VdeSt = pstUfdParamCfg->stTgnTimingInfo.u16VStart;
    u16HdeSt = pstUfdParamCfg->stTgnTimingInfo.u16HStart;
    if (u16VdeSt)
    {
        u16VsyncSt = u16VdeSt - pstUfdParamCfg->stTgnTimingInfo.u16VSyncWidth - pstUfdParamCfg->stTgnTimingInfo.u16VSyncBackPorch;
    }
    else
    {
        u16VsyncSt = pstUfdParamCfg->stTgnTimingInfo.u16VTotal - pstUfdParamCfg->stTgnTimingInfo.u16VSyncWidth
                     - pstUfdParamCfg->stTgnTimingInfo.u16VSyncBackPorch;
    }
    if (u16HdeSt)
    {
        u16HsyncSt = u16HdeSt - pstUfdParamCfg->stTgnTimingInfo.u16HSyncWidth - pstUfdParamCfg->stTgnTimingInfo.u16HSyncBackPorch;
    }
    else
    {
        u16HsyncSt = pstUfdParamCfg->stTgnTimingInfo.u16HTotal - pstUfdParamCfg->stTgnTimingInfo.u16HSyncWidth
                     - pstUfdParamCfg->stTgnTimingInfo.u16HSyncBackPorch;
    }
    DISP_DBG(1349, DISP_DBG_LEVEL_PNL,
             ", LinkType:%s, HSYNC(%d %d), VSYNC(%d %d) SyncStart(%d %d), DeStart(%d, %d) Size(%d %d), Total(%d %d)\n",
             PARSING_INTERFACE_TYPE(pstDevContain->u32Interface), pstUfdParamCfg->stTgnTimingInfo.u16HSyncWidth,
             pstUfdParamCfg->stTgnTimingInfo.u16HSyncBackPorch, pstUfdParamCfg->stTgnTimingInfo.u16VSyncWidth,
             pstUfdParamCfg->stTgnTimingInfo.u16VSyncBackPorch, u16HsyncSt, u16VsyncSt, u16HdeSt, u16VdeSt,
             pstUfdParamCfg->stTgnTimingInfo.u16HActive, pstUfdParamCfg->stTgnTimingInfo.u16VActive,
             pstUfdParamCfg->stTgnTimingInfo.u16HTotal, pstUfdParamCfg->stTgnTimingInfo.u16VTotal);
    _HAL_DISP_OUTPATH_SetLcdRgbVActive(ePnlScanMode, pstUfdParamCfg->stTgnTimingInfo.u16VActive);
    _HAL_DISP_OUTPATH_SetLcdRgbVSyncWidth(ePnlScanMode, pstUfdParamCfg->stTgnTimingInfo.u16VSyncWidth - 1);
    _HAL_DISP_OUTPATH_SetLcdRgbVBp(ePnlScanMode,
                                   pstUfdParamCfg->stTgnTimingInfo.u16VSyncWidth + pstUfdParamCfg->stTgnTimingInfo.u16VSyncBackPorch);
    _HAL_DISP_OUTPATH_SetLcdRgbVPorchTotal(ePnlScanMode,
                                           pstUfdParamCfg->stTgnTimingInfo.u16VTotal - pstUfdParamCfg->stTgnTimingInfo.u16VActive);
    _HAL_DISP_OUTPATH_SetLcdRgbHActive(ePnlScanMode, pstUfdParamCfg->stTgnTimingInfo.u16HActive);
    _HAL_DISP_OUTPATH_SetLcdRgbHSyncWidth(ePnlScanMode, pstUfdParamCfg->stTgnTimingInfo.u16HSyncWidth - 1);
    if (pstDevContain->u32Interface == MHAL_DISP_INTF_BT656 || pstDevContain->u32Interface == MHAL_DISP_INTF_BT1120)
    {
        _HAL_DISP_OUTPATH_SetLcdRgbHBp(ePnlScanMode,
                                       pstUfdParamCfg->stTgnTimingInfo.u16HTotal - pstUfdParamCfg->stTgnTimingInfo.u16HActive);
    }
    else
    {
        _HAL_DISP_OUTPATH_SetLcdRgbHBp(ePnlScanMode,
                                       pstUfdParamCfg->stTgnTimingInfo.u16HSyncWidth + pstUfdParamCfg->stTgnTimingInfo.u16HSyncBackPorch);
    }
    _HAL_DISP_OUTPATH_SetLcdRgbHPorchTotal(ePnlScanMode,
                                           pstUfdParamCfg->stTgnTimingInfo.u16HTotal - pstUfdParamCfg->stTgnTimingInfo.u16HActive);
    u32PixelCnt = pstUfdParamCfg->stTgnTimingInfo.u16VActive * pstUfdParamCfg->stTgnTimingInfo.u16HActive;
    _HAL_DISP_OUTPATH_SetLcdRgbFramePixelCnt(ePnlScanMode, u32PixelCnt);
    _HAL_DISP_OUTPATH_SetLcdMiscTgenSyncEn(ePnlScanMode, 1);
    _HAL_DISP_OUTPATH_SetLcdMiscSwReset(ePnlScanMode, 0);
}

void HAL_DISP_OUTPATH_OpSetUnifiedLpllConfig(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstUfdParamCfg = &pstDevContain->stPnlUdParamCfg;
    MI_U16 u16LpllIdx = 0;
    MI_U16 u16Htotal, u16Vtotal;
    MI_U32 u32Fps;
    MI_U32 u32HttVtt, u32Mod;
    MI_U32 u32DclkHz;
    MI_U64 u64Dclk;
    MI_U16 u16LaneNum, u16BitPerPixel;
    MI_U8 bDsi = 0;
    MI_U16 u16LoopGain, u16LoopDiv;
    MI_U32 u32Dividen, u32Divisor, u32LplLSet;

    u16LaneNum = 1;
    u16BitPerPixel = 1;
    u16Htotal = pstUfdParamCfg->stTgnTimingInfo.u16HTotal;
    u16Vtotal = pstUfdParamCfg->stTgnTimingInfo.u16VTotal;
    u32DclkHz = pstUfdParamCfg->stTgnTimingInfo.u32Dclk;
    u32HttVtt = (MI_U32)(u16Vtotal * u16Htotal);
    u32Mod = u32DclkHz % u32HttVtt;
    if (u32Mod > (u32HttVtt / 2))
    {
        u32Fps = (u32DclkHz + u32HttVtt - 1) / u32HttVtt;
    }
    else
    {
        u32Fps = u32DclkHz / u32HttVtt;
    }
    u64Dclk = u32DclkHz * u16BitPerPixel / u16LaneNum;
    DISP_DBG(1428, DISP_DBG_LEVEL_PNL, ", DclkHz:%ld, Lane:%d, BPS:%d\n", u32DclkHz, u16LaneNum, u16BitPerPixel);
    if (_HAL_DISP_OUTPATH_OpIfGetPnlLpllIdx(u64Dclk, &u16LpllIdx, bDsi))
    {
        if (u16LpllIdx != HAL_DISP_PNL_LPLL_MAX)
        {
            u16LoopDiv = _HAL_DISP_OUTPATH_OpIfGetPnlLpllDiv(u16LpllIdx, bDsi);
            u16LoopGain = _HAL_DISP_OUTPATH_OpIfGetPnlLpllGain(u16LpllIdx, bDsi);
            u32Dividen = (MI_U32)432 * (MI_U32)524288 * (MI_U32)u16LoopGain;
            u32Divisor = (MI_U32)(u64Dclk * u16LoopDiv / 1000000);
            u32LplLSet = u32Dividen / u32Divisor;
            DISP_DBG(1445, DISP_DBG_LEVEL_PNL,
                     ", Idx:%d, LoopGain:%d, LoopDiv:%d, fps=%ld, dclk=%ld, Divden:0x%lx, Divisor:0x%lx, LpllSe:0x%lx, bDsi:%d\n",
                     u16LpllIdx, u16LoopGain, u16LoopDiv, u32Fps, u64Dclk, u32Dividen, u32Divisor, u32LplLSet, bDsi);
            _HAL_DISP_OUTPATH_LpllSetTbl(u16LpllIdx, u32LplLSet, bDsi, pstDevContain->u32Interface, pstDevContain->u32DevId);
            CamOsUsDelay(200);
        }
    }
    else
    {
        DISP_ERR(1460, ", DCLK out of range: %ld\n", u64Dclk);
    }
}

void HAL_DISP_OUTPATH_LcdSetUnifiedPolarityConfig(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstUfdParamCfg = &pstDevContain->stPnlUdParamCfg;
    MI_DISP_IMPL_MhalPnlScanMode_e ePnlScanMode = pstUfdParamCfg->ePnlScanMode;

    DISP_DBG(1476, DISP_DBG_LEVEL_PNL, ", ClkInv:%d, DeInv:%d, HsyncInv:%d, VsyncInv:%d\n",
             pstUfdParamCfg->stTgnPolarityInfo.u8InvDCLK, pstUfdParamCfg->stTgnPolarityInfo.u8InvDE,
             pstUfdParamCfg->stTgnPolarityInfo.u8InvHSync, pstUfdParamCfg->stTgnPolarityInfo.u8InvVSync);
    _HAL_DISP_OUTPATH_SetLcdRgbVsyncPol(ePnlScanMode, pstUfdParamCfg->stTgnPolarityInfo.u8InvVSync);
    _HAL_DISP_OUTPATH_SetLcdRgbHsyncPol(ePnlScanMode, pstUfdParamCfg->stTgnPolarityInfo.u8InvHSync);
    _HAL_DISP_OUTPATH_SetLcdRgbClkPol(ePnlScanMode, pstUfdParamCfg->stTgnPolarityInfo.u8InvDCLK);
}

void HAL_DISP_OUTPATH_LcdSetUnifiedSwapChnConfig(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstUfdParamCfg = &pstDevContain->stPnlUdParamCfg;

    DISP_DBG(1495, DISP_DBG_LEVEL_PNL, ", (%s %s %s) MlSwap=%d\n", PARSING_RGB_SWAP(pstUfdParamCfg->stTgnRgbSwapInfo.u8SwapChnR),
             PARSING_RGB_SWAP(pstUfdParamCfg->stTgnRgbSwapInfo.u8SwapChnG),
             PARSING_RGB_SWAP(pstUfdParamCfg->stTgnRgbSwapInfo.u8SwapChnB), pstUfdParamCfg->stTgnRgbSwapInfo.u8SwapRgbML);
    _HAL_DISP_OUTPATH_SetRgbSwap(pstUfdParamCfg->stTgnRgbSwapInfo.u8SwapChnR, pstUfdParamCfg->stTgnRgbSwapInfo.u8SwapChnG,
                                 pstUfdParamCfg->stTgnRgbSwapInfo.u8SwapChnB);
    _HAL_DISP_OUTPATH_SetRgbMlSwap(pstUfdParamCfg->stTgnRgbSwapInfo.u8SwapRgbML);
}

void HAL_DISP_OUTPATH_LcdSetUnifiedRgbDeltaMode(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstUfdParamCfg = &pstDevContain->stPnlUdParamCfg;
    MI_DISP_IMPL_MhalPnlScanMode_e ePnlScanMode = pstUfdParamCfg->ePnlScanMode;

    DISP_DBG(1519, DISP_DBG_LEVEL_PNL, ", LinkType:%s, RgbDeltaMdFlag:%d RgbDelta:(%s, %s) RgbDummy:%d\n",
             PARSING_INTERFACE_TYPE(pstDevContain->u32Interface), pstUfdParamCfg->u8RgbDeltaMdFlag,
             PARSING_RGB_DELTA_MODE(pstUfdParamCfg->stRgbDeltaInfo.eOddLine),
             PARSING_RGB_DELTA_MODE(pstUfdParamCfg->stRgbDeltaInfo.eEvenLine), pstUfdParamCfg->stRgbDeltaInfo.u8DummyMode);
    _HAL_DISP_OUTPATH_LcdSetRgbDeltaMode(ePnlScanMode, pstUfdParamCfg->stRgbDeltaInfo.u8DummyMode,
                                         pstUfdParamCfg->stRgbDeltaInfo.eOddLine, pstUfdParamCfg->stRgbDeltaInfo.eEvenLine);
}

void HAL_DISP_OUTPATH_SetPadDrivingLvl(MI_U32 u32PadMode, MI_U8 u8PadDrvngLvl)
{
    MI_U32 *u32PadID = NULL;
    MI_U16 i = 0;
    MI_U8 u8PadRealDrvngLvl = 0;

    PNL_DBG(1536, "PadMode:0x%x, Driving_Level:0x%x\n", u32PadMode, u8PadDrvngLvl);
    u32PadID = DRV_DISP_OS_GpioPadModeToPadIndex(u32PadMode);
    while (u32PadID[i] != 0xFFFF)
    {
        DRV_DISP_OS_GpioDrvSet(u32PadID[i], u8PadDrvngLvl);
        if (!DRV_DISP_OS_GpioDrvGet(u32PadID[i], &u8PadRealDrvngLvl))
        {
            DRV_DISP_OS_Printf(DISP_DBG_LEVEL_HAL, "\001" "7[HALPNL]PAD driving level is %d\n", u8PadRealDrvngLvl);
        }
        i++;
    }
}

void HAL_DISP_OUTPATH_SetTgenModeEn(MI_U8 u8Val)
{
    _HAL_DISP_OUTPATH_SetTgenModeEn(u8Val);
}

void HAL_DISP_OUTPATH_ConfigFrameSync(MI_DISP_IMPL_MhalFrmSyncSrc_e eFrmSync_Src)
{
    MI_U16 u16FrmSyncSrc;

    DISP_DBG(1559, DISP_DBG_LEVEL_FRMSYNC, ", Frame Sync src:%d\n", eFrmSync_Src);
    u16FrmSyncSrc = eFrmSync_Src - E_MI_DISP_FRMSYNC_SRC_CSI_0;
    _HAL_DISP_OUTPATH_SetFpllMode(1);
    _HAL_DISP_OUTPATH_SetFpllIdclk(u16FrmSyncSrc);
    _HAL_DISP_OUTPATH_FpllIdclkSel(u16FrmSyncSrc);
    _HAL_DISP_OUTPATH_SetFpllStepGain(0x1B);
    _HAL_DISP_OUTPATH_SetFpllPhaseGain(7);
    _HAL_DISP_OUTPATH_SetFpllFreqGain(7);
    _HAL_DISP_OUTPATH_SetFpllPhaseLockThd(0x1C);
    _HAL_DISP_OUTPATH_SetFpllAbsLimit(0xF0000);
    _HAL_DISP_OUTPATH_SetFrmPllEn(0);
    _HAL_DISP_OUTPATH_SetFpllOvsSel(1);
    _HAL_DISP_OUTPATH_SetFrmPllRst(0);
    _HAL_DISP_OUTPATH_SetFpllfreerunClr(0);
    _HAL_DISP_OUTPATH_SynSetSelf();
    _HAL_DISP_OUTPATH_SynSetMux(0);
    _HAL_DISP_OUTPATH_FpllTotalCntMux(0);
    _HAL_DISP_OUTPATH_FpllDiffCntMux(0);
    _HAL_DISP_OUTPATH_FpllCntAutoEn(0);
    _HAL_DISP_OUTPATH_VfreqCtrlMode(1);
    _HAL_DISP_OUTPATH_VfreqIdclkFmask(1);
    _HAL_DISP_OUTPATH_VfreqOdclkFmask(1);
    _HAL_DISP_OUTPATH_SetFrmPllEn(1);
    _HAL_DISP_OUTPATH_SetFpllOvsSel(1);
    _HAL_DISP_OUTPATH_SetFrmPllRst(0);
    _HAL_DISP_OUTPATH_SetFpllfreerunClr(1);
}

void HAL_DISP_OUTPATH_ClrFrameSync(void)
{
    _HAL_DISP_OUTPATH_ClrFrmSyncStatus(1);
    _HAL_DISP_OUTPATH_SetFrmPllEn(0);
    _HAL_DISP_OUTPATH_SetFrmPllRst(1);
    _HAL_DISP_OUTPATH_SetFpllMode(0);
}

void HAL_DISP_OUTPATH_GetFrameSyncStatus(MI_U8 *pu8LockStatus)
{
    MI_U16 u16FpllLockRegVal = 0;

    _HAL_DISP_OUTPATH_GetFpllLockStatus(&u16FpllLockRegVal);
    if ((u16FpllLockRegVal & 0x8000) && !(u16FpllLockRegVal & 0x4000))
    {
        *pu8LockStatus = 1;
    }
    else
    {
        *pu8LockStatus = 0;
    }
}

void HAL_DISP_OUTPATH_SetOutputInterfaceDeInit(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];

    if (pstDevContain->u32Interface == MHAL_DISP_INTF_TTL)
    {
        W2BYTEMSK(0x113348, 0x0001, 0x000F);
        W2BYTEMSK(0x113348, 0x0010, 0x00F0);
        W2BYTEMSK(0x113348, 0x0100, 0x0F00);
    }
}

void HAL_DISP_OUTPATH_SetOutputInterfacePowerDown(void *pCtx)
{
}

MI_U8 HAL_DISP_OUTPATH_LcdIrqIoCtl(void *pIoctlCfg)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    HAL_DISP_IRQ_IoctlConfig_t *pCfg = (HAL_DISP_IRQ_IoctlConfig_t *)pIoctlCfg;

    pstDispCtx = (DRV_DISP_CTX_Config_t *)pCfg->pDispCtx;
    if (pstDispCtx == NULL)
    {
        DISP_ERR(1657, ", Null DispCtx\n");
        return 0;
    }
    if (pstDispCtx->enCtxType != E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        return 0;
    }
    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    DISP_DBG(1665, DISP_DBG_LEVEL_IRQ, ", ContainId:%d, DevId:%d, Ioctl:%s, IrqType:%s\n", pstDispCtx->u32ContainIdx,
             pstDevContain->u32DevId, PARSING_IRQ_IOCTL_TYPE(pCfg->enIoctlType), PARSING_IRQ_TYPE(pCfg->enIrqType));
    switch (pCfg->enIoctlType)
    {
        case E_HAL_DISP_IRQ_IOCTL_LCD_ENABLE:
            _HAL_DISP_OUTPATH_LcdIsrEnable(pCfg->enLcdIrqType, (MI_BOOL *)pCfg->pParam);
            break;
        case E_HAL_DISP_IRQ_IOCTL_LCD_GET_FLAG:
            _HAL_DISP_OUTPATH_LcdGetIrqFlag(pCfg->enLcdIrqType, (MI_U32 *)pCfg->pParam);
            break;
        case E_HAL_DISP_IRQ_IOCTL_LCD_CLEAR:
            _HAL_DISP_OUTPATH_LcdClearIrq(pCfg->enLcdIrqType, pstDevContain);
            break;
        case E_HAL_DISP_IRQ_IOCTL_LCD_GET_ID:
            _HAL_DISP_OUTPATH_LcdGetIrqId((MI_U8 *)pCfg->pParam);
            break;
        default:
            bRet = 0;
            DISP_ERR(1694, ", UnKnown Irq Iocl:%d\n", pCfg->enIoctlType);
            break;
    }
    return bRet;
}
