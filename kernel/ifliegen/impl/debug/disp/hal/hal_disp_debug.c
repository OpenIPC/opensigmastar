#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "hal_debug.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_disp.h"
#include "mi_debug_util.h"
#include "mi_disp_common.h"
#include "mi_disp_impl_datatype.h"
#include "disp_debug.h"
#include "drv_disp_ctx.h"
#include "hal_disp_irq.h"

#define DISP_LINE_LEN   128
#define DISP_TRIM_NUM   4
#define DISP_HAL_DEV_ID 0

typedef struct
{
    MI_U32 u32Id;
    const char *szName;
} HAL_DISP_DEBUG_Name_t;

static MI_U32 g_u32DispDbgmgLevel;

static const char *const g_apcDispClkName[] = {"fclk", "disp_pixel_0", "disppll"};

static const char *const g_apcDispTimingName[] = {
    [E_MI_DISP_OUTPUT_PAL]            = "PAL",
    [E_MI_DISP_OUTPUT_NTSC]           = "NTSC",
    [E_MI_DISP_OUTPUT_960H_PAL]       = "960H_PAL",
    [E_MI_DISP_OUTPUT_960H_NTSC]      = "960H_NTSC",
    [E_MI_DISP_OUTPUT_480P60]         = "480P60",
    [E_MI_DISP_OUTPUT_576P50]         = "576P50",
    [E_MI_DISP_OUTPUT_720P50]         = "720P50",
    [E_MI_DISP_OUTPUT_720P60]         = "720P60",
    [E_MI_DISP_OUTPUT_1080P24]        = "1080P24",
    [E_MI_DISP_OUTPUT_1080P25]        = "1080P25",
    [E_MI_DISP_OUTPUT_1080P30]        = "1080P30",
    [E_MI_DISP_OUTPUT_1080I50]        = "1080I50",
    [E_MI_DISP_OUTPUT_1080I60]        = "1080I60",
    [E_MI_DISP_OUTPUT_1080P50]        = "1080P50",
    [E_MI_DISP_OUTPUT_1080P60]        = "1080P60",
    [E_MI_DISP_OUTPUT_640x480_60]     = "640x480_60",
    [E_MI_DISP_OUTPUT_800x600_60]     = "800x600_60",
    [E_MI_DISP_OUTPUT_1024x768_60]    = "1024x768_60",
    [E_MI_DISP_OUTPUT_1280x1024_60]   = "1280x1024_60",
    [E_MI_DISP_OUTPUT_1366x768_60]    = "1366x768_60",
    [E_MI_DISP_OUTPUT_1440x900_60]    = "1440x900_60",
    [E_MI_DISP_OUTPUT_1280x800_60]    = "1280x800_60",
    [E_MI_DISP_OUTPUT_1680x1050_60]   = "1680x1050_60",
    [E_MI_DISP_OUTPUT_1920x2160_30]   = "1920x2160_30",
    [E_MI_DISP_OUTPUT_1600x1200_60]   = "1600x1200_60",
    [E_MI_DISP_OUTPUT_1920x1200_60]   = "1920x1200_60",
    [E_MI_DISP_OUTPUT_2560x1440_30]   = "2560x1440_30",
    [E_MI_DISP_OUTPUT_2560x1440_50]   = "2560x1440_50",
    [E_MI_DISP_OUTPUT_2560x1440_60]   = "2560x1440_60",
    [E_MI_DISP_OUTPUT_2560x1600_60]   = "2560x1600_60",
    [E_MI_DISP_OUTPUT_3840x2160_25]   = "3840x2160_25",
    [E_MI_DISP_OUTPUT_3840x2160_30]   = "3840x2160_30",
    [E_MI_DISP_OUTPUT_3840x2160_60]   = "3840x2160_60",
    [E_MI_DISP_OUTPUT_1920x1080_5994] = "1080P59D94",
    [E_MI_DISP_OUTPUT_1920x1080_2997] = "1080P29D97",
    [E_MI_DISP_OUTPUT_1280x720_5994]  = "720P59D94",
    [E_MI_DISP_OUTPUT_1280x720_2997]  = "720P29D97",
    [E_MI_DISP_OUTPUT_3840x2160_2997] = "3840x2160_29D97",
    [E_MI_DISP_OUTPUT_720P24]         = "720P24",
    [E_MI_DISP_OUTPUT_720P25]         = "720P25",
    [E_MI_DISP_OUTPUT_720P30]         = "720P30",
    [E_MI_DISP_OUTPUT_1920x1080_2398] = "1080P23D98",
    [E_MI_DISP_OUTPUt_3840x2160_24]   = "3840x2160_24",
    [E_MI_DISP_OUTPUT_848x480_60]     = "848x480_60",
    [E_MI_DISP_OUTPUT_1280x768_60]    = "1280x768_60",
    [E_MI_DISP_OUTPUT_1280x960_60]    = "1280x960_60",
    [E_MI_DISP_OUTPUT_1360x768_60]    = "1360x768_60",
    [E_MI_DISP_OUTPUT_1400x1050_60]   = "1400x1050_60",
    [E_MI_DISP_OUTPUT_1600x900_60]    = "1600x900_60",
    [E_MI_DISP_OUTPUT_1920x1440_60]   = "1920x1440_60",
    [E_MI_DISP_OUTPUT_USER]           = "USER",
};

static const HAL_DISP_DEBUG_Name_t g_astDispInterfaceName[] = {
    {0x00000001, "HDMI"},       {0x00000002, "CVBS"},       {0x00000004, "VGA"},       {0x00000005, "HDMI_VGA"},
    {0x00000010, "LCD"},        {0x00000020, "DMA"},        {0x00000040, "HVP"},       {0x00010000, "TTL"},
    {0x00020000, "MIPIDSI"},    {0x00040000, "BT656"},      {0x00080000, "BT601"},     {0x00100000, "BT1120"},
    {0x00200000, "MCU"},        {0x00400000, "SRGB"},       {0x00800000, "MCU_NO_FLM"}, {0x01000000, "BT1120_DDR"},
    {0x02000000, "LVDS"},       {0x04000000, "LVDS_1"},     {0x08000000, "DUAL_LVDS"}, {0x10000000, "MIPIDSI_1"},
};

static const HAL_DISP_DEBUG_Name_t g_astDispDbgmg[] = {
    {0x00000001, "DRV:"},       {0x00000002, "HAL:"},      {0x00000004, "IO:"},        {0x00000008, "CTX:"},
    {0x00000010, "COLOR:"},     {0x00000020, "IRQ:"},      {0x00000040, "IRQ:"},       {0x00000080, "Inter IRQ:"},
    {0x00000100, "CLK:"},       {0x00000200, "CMDQ:"},     {0x00000400, "FLIP:"},      {0x00000800, "DMA:"},
    {0x00001000, "MCU:"},       {0x00002000, "IRQ_FPLL:"}, {0x00004000, "MOP_ORDER:"}, {0x00008000, "TIMEZONE:"},
    {0x00010000, "HPQ:"},       {0x00020000, "HPQHL:"},    {0x00040000, "MACE:"},      {0x00080000, "HPQREG:"},
    {0x00100000, "HWRD:"},      {0x00200000, "HWRDDL:"},   {0x80000000, "WARN:"},
};

static const DRV_DISP_DEBUG_ProcfsOps_t *_HAL_DISP_DEBUG_GetOps(void)
{
    DRV_DISP_DEBUG_ProcfsOps_t *pstOps = NULL;

    if (g_ppstDispModRefOpsParam && *g_ppstDispModRefOpsParam && (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetHalProcfsOps)
    {
        (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetHalProcfsOps(&pstOps);
    }
    if (!pstOps)
    {
        DBG_ERR(122, "GetHalProcfsOps is NULL\n");
    }
    return pstOps;
}

static const char *_HAL_DISP_DEBUG_InterfaceName(MI_U32 u32Interface)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astDispInterfaceName); i++)
    {
        if (g_astDispInterfaceName[i].u32Id == u32Interface)
        {
            return g_astDispInterfaceName[i].szName;
        }
    }
    return "UNKNOWN";
}

static void _HAL_DISP_DEBUG_ClkWrite(char *pBuf, int nLen, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();
    MI_U32 au32Rate[ARRAY_SIZE(g_apcDispClkName)] = {0};
    char szLine[DISP_LINE_LEN];
    char *apcArg[2 + ARRAY_SIZE(g_apcDispClkName)];
    MI_U32 u32Enable;
    MI_U32 u32ArgNum;
    MI_BOOL bTreeOn;
    MI_U32 i;

    if (!pstOps)
    {
        return;
    }
    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32ArgNum = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    if ((u32ArgNum != 3 && u32ArgNum != ARRAY_SIZE(apcArg)) || !MI_DEBUG_ParseNum(apcArg[1], 1, &u32Enable))
    {
        goto usage;
    }
    bTreeOn = strcmp(apcArg[0], "clktree") == 0 && u32Enable;
    if (bTreeOn && u32ArgNum != ARRAY_SIZE(apcArg))
    {
        goto usage;
    }
    for (i = 2; i < u32ArgNum; i++)
    {
        if (!MI_DEBUG_ParseNum(apcArg[i], U32_MAX, &au32Rate[i - 2]))
        {
            goto usage;
        }
    }
    pstOps->SetClk((MI_U8 *)apcArg[0], u32Enable, au32Rate[u32ArgNum - 3], au32Rate);
    return;

usage:
    CamOsPrintf("----------------- CLK TREE  -----------------\n");
    CamOsPrintf("clktree [En] [Value0 ~ %zu]\n", ARRAY_SIZE(g_apcDispClkName) - 1);
    CamOsPrintf("----------------- DRV Update -----------------\n");
    CamOsPrintf("[CLK Type] [En] [Value]\n");
}

static void _HAL_DISP_DEBUG_ClkShow(CamProcSeqFile_t *m, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();
    MI_U8 au8Enable[ARRAY_SIZE(g_apcDispClkName)] = {0};
    MI_U32 au32Rate[ARRAY_SIZE(g_apcDispClkName)] = {0};
    MI_U32 i;

    if (pstOps)
    {
        pstOps->GetClk(au8Enable, au32Rate);
    }
    for (i = 0; i < ARRAY_SIZE(g_apcDispClkName); i++)
    {
        CamProcSeqPrintf(m, "CLK_%-15s: En:%d, ClkRate:%d \n", g_apcDispClkName[i], au8Enable[i], au32Rate[i]);
    }
}

static void _HAL_DISP_DEBUG_MessageWrite(char *pBuf, int nLen, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();
    char szLine[DISP_LINE_LEN];
    char *apcArg[1];
    MI_U32 u32Level;
    MI_U32 i;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != 1 || !MI_DEBUG_ParseHex(apcArg[0], U32_MAX, &u32Level))
    {
        CamOsPrintf("DBGMG      [level] \n");
        for (i = 0; i < ARRAY_SIZE(g_astDispDbgmg); i++)
        {
            CamOsPrintf("%-11s0x%08x \n", g_astDispDbgmg[i].szName, g_astDispDbgmg[i].u32Id);
        }
        return;
    }
    if (pstOps)
    {
        g_u32DispDbgmgLevel = u32Level;
        pstOps->SetDbgmgFlag(u32Level);
    }
}

static void _HAL_DISP_DEBUG_MessageShow(CamProcSeqFile_t *m, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();

    CamProcSeqPrintf(m, "HalDispDbgLevel: %08x \n", g_u32DispDbgmgLevel);
    if (pstOps)
    {
        pstOps->GetDbgmgFlag(m);
    }
}

static void _HAL_DISP_DEBUG_FuncWrite(char *pBuf, int nLen, void *pPrivData)
{
    static const MI_U32 au32Max[] = {U8_MAX, DISP_HAL_DEV_ID};
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    char szLine[DISP_LINE_LEN];
    char *apcArg[1 + ARRAY_SIZE(au32Max)];

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg)
        || !MI_DEBUG_ParseNums((MI_U8 **)&apcArg[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        CamOsPrintf("[func] [value] [Id]  \n");
        return;
    }
    if (pstOps)
    {
        pstOps->SetFunc((MI_U8 *)apcArg[0], au32Val[0], au32Val[1]);
    }
}

static void _HAL_DISP_DEBUG_FuncShow(CamProcSeqFile_t *m, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();
    MI_DISP_IMPL_MhalDeviceConfig_t stDevCfg;

    CamProcSeqPrintf(m, "----------DISP FUNC SHOW----------\n");
    CamProcSeqPrintf(m, "echo [func] [value] [Id] > func \n");
    CamOsMemset(&stDevCfg, 0, sizeof(stDevCfg));
    if (pstOps)
    {
        pstOps->GetFunc(DISP_HAL_DEV_ID, &stDevCfg);
    }
    CamProcSeqPrintf(m, "-------DISP FUNC DEV%hhd-------\n", DISP_HAL_DEV_ID);
    CamProcSeqPrintf(m, "disppat::%hhu\n", stDevCfg.bDispPat);
    CamProcSeqPrintf(m, "test pattern Md:%hhu\n", stDevCfg.u8PatMd);
    CamProcSeqPrintf(m, "bootlogo::%hhu\n", stDevCfg.bBootlogoEn);
    CamProcSeqPrintf(m, "colorid::%hhu\n", stDevCfg.u8ColorId);
    CamProcSeqPrintf(m, "cscen::%hhu\n", stDevCfg.bCscEn);
    CamProcSeqPrintf(m, "gopblendid::%hhu\n", stDevCfg.u8GopBlendId);
    CamProcSeqPrintf(m, "rstdac::%hhu\n", stDevCfg.bRstDac);
    CamProcSeqPrintf(m, "rstdacaff::%hhu\n", stDevCfg.bRstDacAff);
    CamProcSeqPrintf(m, "rstdacsyn::%hhu\n", stDevCfg.bRstDacSyn);
    CamProcSeqPrintf(m, "rstdisp::%hhu\n", stDevCfg.bRstDisp);
    CamProcSeqPrintf(m, "rstfpll::%hhu\n", stDevCfg.bRstFpll);
    CamProcSeqPrintf(m, "rsthdmitx::%hhu\n", stDevCfg.bRstHdmitx);
    CamProcSeqPrintf(m, "rstlcd::%hhu\n", stDevCfg.bRstLcd);
    CamProcSeqPrintf(m, "rstmop::%hhu\n", stDevCfg.bRstMop);
    CamProcSeqPrintf(m, "mopythrd::%hhu\n", stDevCfg.u8MopYThrd);
    CamProcSeqPrintf(m, "mopcthrd::%hhu\n", stDevCfg.u8MopCThrd);
}

static void _HAL_DISP_DEBUG_CfgWrite(char *pBuf, int nLen, void *pPrivData)
{
}

static void _HAL_DISP_DEBUG_CfgShow(CamProcSeqFile_t *m, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();
    const HAL_DISP_ST_DeviceTimingConfig_t *pstTiming;
    const DRV_DISP_CTX_DeviceContain_t *pstDev;
    DRV_DISP_CTX_Config_t *pstCtx = NULL;
    const char *szTiming = NULL;

    if (pstOps)
    {
        pstOps->GetDeviceInstance(DISP_HAL_DEV_ID, (void **)&pstCtx);
    }
    CamProcSeqPrintf(m, "-------DISP CAP -------\n");
    if (!pstCtx || !pstCtx->pstCtxContain || !pstCtx->pstCtxContain->bDevContainUsed[0] || !pstCtx->pstCtxContain->pstDevContain[0])
    {
        return;
    }
    pstDev    = pstCtx->pstCtxContain->pstDevContain[0];
    pstTiming = &pstDev->stDevTimingCfg;
    if (pstDev->eTimeType < ARRAY_SIZE(g_apcDispTimingName))
    {
        szTiming = g_apcDispTimingName[pstDev->eTimeType];
    }
    CamProcSeqPrintf(m, "-------DISP CFG Con %hhd DEV%d BindVid:%x-------\n", 0, pstDev->u32DevId, pstDev->eBindVideoLayer);
    CamProcSeqPrintf(m, "En      TIMING      BGcolor       Interface\n");
    CamProcSeqPrintf(m, "%hhd        %s       %x            %s\n", pstDev->bEnable, szTiming ? szTiming : "UNKNOWN", pstDev->u32BgColor,
                     _HAL_DISP_DEBUG_InterfaceName(pstDev->u32Interface));
    CamProcSeqPrintf(m, "H[SyncW, BackP, Hstart, Act, Htt]: [%hu ,%hu ,%hu ,%hu ,%hu]\n", pstTiming->u16HsyncWidth, pstTiming->u16HsyncBackPorch,
                     pstTiming->u16Hstart, pstTiming->u16Hactive, pstTiming->u16Htotal);
    CamProcSeqPrintf(m, "V[SyncW, BackP, Vstart, Act, Vtt]: [%hu ,%hu ,%hu ,%hu ,%hu]\n", pstTiming->u16VsyncWidth, pstTiming->u16VsyncBackPorch,
                     pstTiming->u16Vstart, pstTiming->u16Vactive, pstTiming->u16Vtotal);
    CamProcSeqPrintf(m, "SSC: [%hu ,%hu]\n", pstTiming->u16SscStep, pstTiming->u16SscSpan);
    CamProcSeqPrintf(m, "CSC:[Type, Luma, Con, Hue, Sat, shp]: [%d ,%u ,%u ,%u ,%u ,%u]   \n", pstDev->stDeviceParam.stCsc.eCscMatrix,
                     pstDev->stDeviceParam.stCsc.u32Luma, pstDev->stDeviceParam.stCsc.u32Contrast, pstDev->stDeviceParam.stCsc.u32Hue,
                     pstDev->stDeviceParam.stCsc.u32Saturation, pstDev->stDeviceParam.u32Sharpness);
    if (pstDev->u32Interface & 0x1)
    {
        CamProcSeqPrintf(m, "HDMI:[Synth Dclk]: [0x%x ,%u]   \n", pstDev->u32DeviceSynth[0], pstTiming->u32Dclk);
    }
    if (pstDev->u32Interface & 0x4)
    {
        CamProcSeqPrintf(m, "VGA:[Synth Dclk]: [0x%x ,%u]   \n", pstDev->u32DeviceSynth[1], pstTiming->u32Dclk);
    }
    if (pstDev->u32Interface & 0x2)
    {
        CamProcSeqPrintf(m, "CVBS:[Synth Dclk]: [0x%x ,%u]   \n", pstDev->u32DeviceSynth[2], pstTiming->u32Dclk);
    }
}

static void _HAL_DISP_DEBUG_IntsWrite(char *pBuf, int nLen, void *pPrivData)
{
}

static void _HAL_DISP_DEBUG_IntsShow(CamProcSeqFile_t *m, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();
    HAL_DISP_IRQ_DevWorkingHist_t *pstDevHist;
    HAL_DISP_IRQ_StatusHist_t stHist;

    CamOsMemset(&stHist, 0, sizeof(stHist));
    pstDevHist = &stHist.stWorkingHist.stDevHist[DISP_HAL_DEV_ID];
    if (pstOps)
    {
        pstOps->GetIrqHist(&stHist);
    }
    CamProcSeqPrintf(m, "-------DISP INTS DEV%hhd-------\n", DISP_HAL_DEV_ID);
    CamProcSeqPrintf(m, "MOP VS CNT:%u     @:%llu\n", (MI_U32)pstDevHist->u64VsCnt, pstDevHist->u64TimeStamp);
    CamProcSeqPrintf(m, "Dev Change Timing Cnt:%u  @:%llu\n", (MI_U32)pstDevHist->u64ChangeTimingCnt, pstDevHist->u64ChangeTimingTimeStamp);
}

static void _HAL_DISP_DEBUG_TurnDrvWrite(char *pBuf, int nLen, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();
    MI_U16 au16Trim[DISP_TRIM_NUM] = {0};
    char szLine[DISP_LINE_LEN];
    char *apcArg[1 + DISP_TRIM_NUM];
    MI_U32 u32ArgNum;
    MI_U32 u32Val;
    MI_U32 i;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32ArgNum = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    if (u32ArgNum < 2 || u32ArgNum > ARRAY_SIZE(apcArg))
    {
        goto usage;
    }
    for (i = 1; i < u32ArgNum; i++)
    {
        if (!MI_DEBUG_ParseNum(apcArg[i], U16_MAX, &u32Val))
        {
            goto usage;
        }
        au16Trim[i - 1] = u32Val;
    }
    if (pstOps)
    {
        pstOps->SetTurnDrv(u32ArgNum, (MI_U8 *)apcArg[0], au16Trim);
    }
    return;

usage:
    CamOsPrintf("vga_drv [value] {[value] [value]} \n");
    CamOsPrintf("cvbs_drv [BLACKER] [SETUP] [SYNC TIP] [BURST] \n");
}

static void _HAL_DISP_DEBUG_TurnDrvShow(CamProcSeqFile_t *m, void *pPrivData)
{
    const DRV_DISP_DEBUG_ProcfsOps_t *pstOps = _HAL_DISP_DEBUG_GetOps();

    if (pstOps)
    {
        pstOps->GetTurnDrv();
    }
    CamProcSeqPrintf(m, "Vga Drv: 0x%02x 0x%02x 0x%02x \n", 0, 0, 0);
    CamProcSeqPrintf(m, "Cvbs Drv: BLACKER:0x%02x SETUP:0x%02x SYNC TIP:0x%02x BURST:0x%02x\n", 0, 0, 0, 0);
}

static const MI_DEBUG_ProcFile_t g_astDispFile[] = {
    {"clk", _HAL_DISP_DEBUG_ClkShow, _HAL_DISP_DEBUG_ClkWrite},
    {"dbgmg", _HAL_DISP_DEBUG_MessageShow, _HAL_DISP_DEBUG_MessageWrite},
    {"func", _HAL_DISP_DEBUG_FuncShow, _HAL_DISP_DEBUG_FuncWrite},
    {"cfg", _HAL_DISP_DEBUG_CfgShow, _HAL_DISP_DEBUG_CfgWrite},
    {"ints", _HAL_DISP_DEBUG_IntsShow, _HAL_DISP_DEBUG_IntsWrite},
    {"turndrv", _HAL_DISP_DEBUG_TurnDrvShow, _HAL_DISP_DEBUG_TurnDrvWrite},
};

static MI_DEBUG_ProcDir_t g_stDispDir = MI_DEBUG_PROC_DIR(g_astDispFile);

void HAL_DISP_DEBUG_Init(void)
{
    MI_DEBUG_CreateFiles(&g_stDispDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_DISP));
}

void HAL_DISP_DEBUG_DeInit(void)
{
    MI_DEBUG_RemoveFiles(&g_stDispDir);
}
