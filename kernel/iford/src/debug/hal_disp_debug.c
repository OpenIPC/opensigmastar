#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_condition.h"
#include "cam_proc_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "cam_device_wrapper.h"
#include "mi_disp_datatype.h"
#include "disp/mi_disp_impl_datatype.h"
#include "../disp/mi_disp_modparam.h"
#include "../disp/hal_common/disp_debug.h"
#include "../disp/mi_disp_common.h"
#include "../disp/hal_common/iford/hal_disp_chip.h"
#include "../disp/hal_common/hal_disp_st.h"
#include "../disp/hal_common/hal_disp_irq.h"
#include "../disp/hal_common/iford/hal_disp_color.h"
#include "../disp/hal_common/iford/hal_disp.h"
#include "../disp/hal_common/iford/hal_disp_picture.h"
#include "../disp/hal_common/drv_disp_ctx.h"
#include "internal/kernel/mi_common_internal.h"
#include "mi_debug.h"
#include "hal_debug.h"

#define HAL_DISP_DEBUG_MAX_ARGC 128
#define HAL_DISP_DEBUG_CLK_NUM  3

typedef struct
{
    MI_S32 argc;
    MI_U8 *argv[HAL_DISP_DEBUG_MAX_ARGC];
} HAL_DISP_DEBUG_StrConfig_t;

typedef struct
{
    MI_U32 u32VsCnt;
    MI_U32 u32ChangeTimingCnt;
    MI_U64 u64TimeStamp;
    MI_U64 u64ChangeTimingTimeStamp;
    MI_U32 au32VidLayerHist[10];
} HAL_DISP_DEBUG_IrqDevHist_t;

typedef struct
{
    HAL_DISP_DEBUG_IrqDevHist_t stDevHist[1];
    MI_U32                      au32OtherHist[62];
    MI_U32                      au32WorkingStatus[16];
} HAL_DISP_DEBUG_IrqStatusHist_t;

extern MI_DISP_IMPL_ModRefOpsParam_t **g_ppstDispModRefOpsParam;

MI_U32 g_u32DispDbgmgLevel;

MI_BOOL g_bInitDispHalProc;

static CamProcEntry_t *g_pstRootDispHalDir;

static MI_U32 _HAL_DISP_DEBUG_StrToL(MI_U8 *str, MI_U16 u16Base, MI_U32 *pValue)
{
    *pValue = CamOsStrtol((char *)str, NULL, u16Base);
    return 1;
}

static MI_S32 _HAL_DISP_DEBUG_Split(MI_U8 **arr, MI_U8 *str, MI_U8 *del)
{
    MI_S32 cnt = 0;
    char * cur = (char *)str;
    char * token;

    token = CamOsStrsep(&cur, (char *)del);
    while (token)
    {
        if (cnt >= HAL_DISP_DEBUG_MAX_ARGC)
        {
            DBG_ERR(82, "%s %d, Out of Size\n", __FUNCTION__, 82);
            break;
        }
        arr[cnt++] = (MI_U8 *)token;
        token      = CamOsStrsep(&cur, (char *)del);
    }
    return cnt;
}

static void _HAL_DISP_DEBUG_ParsingCommand(u8 *p8Str, HAL_DISP_DEBUG_StrConfig_t *pstStrCfg)
{
    MI_U8 a8Del[2] = " ";
    int   len;

    pstStrCfg->argc = _HAL_DISP_DEBUG_Split(pstStrCfg->argv, p8Str, a8Del);
    len             = CamOsStrlen((char *)pstStrCfg->argv[pstStrCfg->argc - 1]);

    pstStrCfg->argv[pstStrCfg->argc - 1][len] = 0;
}

static DRV_DISP_DEBUG_ProcfsOps_t *HAL_DISP_DEBUG_GetHalProcfsOps(void)
{
    DRV_DISP_DEBUG_ProcfsOps_t *pDispDebugProcfsOps = NULL;

    if (!g_ppstDispModRefOpsParam || !*g_ppstDispModRefOpsParam)
    {
        DBG_ERR(122, "g_ppstDispModRefOpsParam is NULL\n");
        return NULL;
    }
    if (!(*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetHalProcfsOps)
    {
        DBG_ERR(111, "ProcOps is NULL\n");
        return NULL;
    }
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetHalProcfsOps(&pDispDebugProcfsOps);
    if (!pDispDebugProcfsOps)
    {
        DBG_ERR(117, "GetHalProcfsOps is NULL \n");
    }
    return pDispDebugProcfsOps;
}

static void _HAL_DISP_DEBUG_ClkStore(char *u8Buff, int nLen, void *v)
{
    HAL_DISP_DEBUG_StrConfig_t stStringCfg;
    MI_U32                     u32Enable  = 0;
    MI_U32                     u32ClkRate = 0;
    MI_U32 *                   pu32ClkRate;
    MI_U8 *                    p8ClkName;
    MI_BOOL                    bParamSet = FALSE;
    MI_U32                     i;

    if (!u8Buff)
    {
        return;
    }
    _HAL_DISP_DEBUG_ParsingCommand((u8 *)u8Buff, &stStringCfg);
    if (stStringCfg.argc <= 0)
    {
        return;
    }
    pu32ClkRate = CamOsMemAlloc(sizeof(MI_U32) * HAL_DISP_DEBUG_CLK_NUM);
    p8ClkName   = stStringCfg.argv[0];
    if (stStringCfg.argc == HAL_DISP_DEBUG_CLK_NUM + 2)
    {
        _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[1], 10, &u32Enable);
        for (i = 0; i < HAL_DISP_DEBUG_CLK_NUM; i++)
        {
            _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[2 + i], 10, &u32ClkRate);
            pu32ClkRate[i] = u32ClkRate;
        }
        bParamSet = TRUE;
    }
    else if (stStringCfg.argc == 3)
    {
        _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[1], 10, &u32Enable);
        _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[2], 10, &u32ClkRate);
        bParamSet = TRUE;
    }
    else
    {
        DBG_ERR(166, "----------------- CLK TREE  -----------------\n");
        DBG_ERR(167, "clktree [En] [Value0 ~ %d]\n", HAL_DISP_DEBUG_CLK_NUM - 1);
        DBG_ERR(168, "----------------- DRV Update -----------------\n");
        DBG_ERR(169, "[CLK Type] [En] [Value]\n");
    }
    if (bParamSet)
    {
        if (HAL_DISP_DEBUG_GetHalProcfsOps())
        {
            HAL_DISP_DEBUG_GetHalProcfsOps()->SetClk(p8ClkName, u32Enable, u32ClkRate, pu32ClkRate);
        }
        else
        {
            DBG_ERR(175, "call function fail \n");
        }
    }
    if (pu32ClkRate)
    {
        CamOsMemRelease(pu32ClkRate);
    }
}

static __always_inline char *_HAL_DISP_DEBUG_ClkIdToStr(MI_U32 u32Id)
{
    switch (u32Id)
    {
        case 1:
            return "disp_pixel_0";
        case 2:
            return "disppll";
        default:
            return "fclk";
    }
}

static void _HAL_DISP_DEBUG_ClkShow(CamProcSeqFile_t *m, void *v)
{
    MI_U8 * pbClkEn;
    MI_U32 *pu32ClkRate;
    MI_U32  i;

    pbClkEn     = CamOsMemAlloc(sizeof(MI_U8) * HAL_DISP_DEBUG_CLK_NUM);
    pu32ClkRate = CamOsMemAlloc(sizeof(MI_U32) * HAL_DISP_DEBUG_CLK_NUM);
    if (pbClkEn && pu32ClkRate)
    {
        if (HAL_DISP_DEBUG_GetHalProcfsOps())
        {
            HAL_DISP_DEBUG_GetHalProcfsOps()->GetClk(pbClkEn, pu32ClkRate);
        }
        else
        {
            DBG_ERR(201, "call function fail \n");
        }
        for (i = 0; i < HAL_DISP_DEBUG_CLK_NUM; i++)
        {
            CamProcSeqPrintf(m, "CLK_%-15s: En:%d, ClkRate:%d \n", _HAL_DISP_DEBUG_ClkIdToStr(i), pbClkEn[i], pu32ClkRate[i]);
        }
    }
    if (pbClkEn)
    {
        CamOsMemRelease(pbClkEn);
    }
    if (pu32ClkRate)
    {
        CamOsMemRelease(pu32ClkRate);
    }
}

static void _HAL_DISP_DEBUG_DbgmgStore(char *u8Buff, int nLen, void *v)
{
    HAL_DISP_DEBUG_StrConfig_t stStringCfg;
    MI_U32                     u32Level;

    if (!u8Buff)
    {
        return;
    }
    _HAL_DISP_DEBUG_ParsingCommand((u8 *)u8Buff, &stStringCfg);
    if (stStringCfg.argc <= 0)
    {
        return;
    }
    if (stStringCfg.argc != 1)
    {
        DBG_ERR(242, "DBGMG      [level] \n");
        DBG_ERR(243, "DRV:       0x00000001 \n");
        DBG_ERR(244, "HAL:       0x00000002 \n");
        DBG_ERR(245, "IO:        0x00000004 \n");
        DBG_ERR(246, "CTX:       0x00000008 \n");
        DBG_ERR(247, "COLOR:     0x00000010 \n");
        DBG_ERR(248, "IRQ:       0x00000020 \n");
        DBG_ERR(249, "IRQ:       0x00000040 \n");
        DBG_ERR(250, "Inter IRQ: 0x00000080 \n");
        DBG_ERR(251, "CLK:       0x00000100 \n");
        DBG_ERR(252, "CMDQ:      0x00000200 \n");
        DBG_ERR(253, "FLIP:      0x00000400 \n");
        DBG_ERR(254, "DMA:       0x00000800 \n");
        DBG_ERR(255, "MCU:       0x00001000 \n");
        DBG_ERR(256, "IRQ_FPLL:  0x00002000 \n");
        DBG_ERR(257, "MOP_ORDER: 0x00004000 \n");
        DBG_ERR(258, "TIMEZONE:  0x00008000 \n");
        DBG_ERR(259, "HPQ:       0x00010000 \n");
        DBG_ERR(260, "HPQHL:     0x00020000 \n");
        DBG_ERR(261, "MACE:      0x00040000 \n");
        DBG_ERR(262, "HPQREG:    0x00080000 \n");
        DBG_ERR(263, "HWRD:      0x00100000 \n");
        DBG_ERR(264, "HWRDDL:    0x00200000 \n");
        DBG_ERR(265, "WARN:      0x80000000 \n");
        return;
    }
    _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[0], 16, &u32Level);
    g_u32DispDbgmgLevel = u32Level;
    if (HAL_DISP_DEBUG_GetHalProcfsOps())
    {
        HAL_DISP_DEBUG_GetHalProcfsOps()->SetDbgmgFlag(u32Level);
    }
    else
    {
        DBG_ERR(269, "call function fail \n");
    }
}

static void _HAL_DISP_DEBUG_DbgmgShow(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "HalDispDbgLevel: %08x \n", g_u32DispDbgmgLevel);
    if (!HAL_DISP_DEBUG_GetHalProcfsOps())
    {
        DBG_ERR(278, "call function fail \n");
        return;
    }
    HAL_DISP_DEBUG_GetHalProcfsOps()->GetDbgmgFlag(m);
}

static void _HAL_DISP_DEBUG_FuncStore(char *u8Buff, int nLen, void *v)
{
    HAL_DISP_DEBUG_StrConfig_t stStringCfg;
    MI_U32                     u32Val;
    MI_U32                     u32DevId;

    if (!u8Buff)
    {
        return;
    }
    _HAL_DISP_DEBUG_ParsingCommand((u8 *)u8Buff, &stStringCfg);
    if (stStringCfg.argc != 3)
    {
        DBG_ERR(303, "[func] [value] [Id]  \n");
        return;
    }
    _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[1], 10, &u32Val);
    _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[2], 10, &u32DevId);
    if (HAL_DISP_DEBUG_GetHalProcfsOps())
    {
        HAL_DISP_DEBUG_GetHalProcfsOps()->SetFunc(stStringCfg.argv[0], u32Val, u32DevId);
    }
    else
    {
        DBG_ERR(299, "call function fail \n");
    }
}

static void _HAL_DISP_DEBUG_FuncShow(CamProcSeqFile_t *m, void *v)
{
    MI_DISP_IMPL_MhalDeviceConfig_t stDevCfg;
    MI_U8                           u8DevIdx;

    CamOsMemset(&stDevCfg, 0, sizeof(stDevCfg));
    CamProcSeqPrintf(m, "----------DISP FUNC SHOW----------\n");
    CamProcSeqPrintf(m, "echo [func] [value] [Id] > func \n");
    for (u8DevIdx = 0; u8DevIdx < 1; u8DevIdx++)
    {
        if (HAL_DISP_DEBUG_GetHalProcfsOps())
        {
            HAL_DISP_DEBUG_GetHalProcfsOps()->GetFunc(u8DevIdx, &stDevCfg);
        }
        else
        {
            DBG_ERR(321, "call function fail \n");
        }
        CamProcSeqPrintf(m, "-------DISP FUNC DEV%hhd-------\n", u8DevIdx);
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
}

static void _HAL_DISP_DEBUG_CfgStore(char *u8Buff, int nLen, void *v)
{
}

static __always_inline char *_HAL_DISP_DEBUG_TimingToStr(MI_DISP_OutputTiming_e eTiming)
{
    switch (eTiming)
    {
        case E_MI_DISP_OUTPUT_PAL:
            return "PAL";
        case E_MI_DISP_OUTPUT_NTSC:
            return "NTSC";
        case E_MI_DISP_OUTPUT_960H_PAL:
            return "960H_PAL";
        case E_MI_DISP_OUTPUT_960H_NTSC:
            return "960H_NTSC";
        case E_MI_DISP_OUTPUT_720P24:
            return "720P24";
        case E_MI_DISP_OUTPUT_720P25:
            return "720P25";
        case E_MI_DISP_OUTPUT_1280x720_2997:
            return "720P29D97";
        case E_MI_DISP_OUTPUT_720P30:
            return "720P30";
        case E_MI_DISP_OUTPUT_720P50:
            return "720P50";
        case E_MI_DISP_OUTPUT_1280x720_5994:
            return "720P59D94";
        case E_MI_DISP_OUTPUT_720P60:
            return "720P60";
        case E_MI_DISP_OUTPUT_1920x1080_2398:
            return "1080P23D98";
        case E_MI_DISP_OUTPUT_1080P24:
            return "1080P24";
        case E_MI_DISP_OUTPUT_1080P25:
            return "1080P25";
        case E_MI_DISP_OUTPUT_1920x1080_2997:
            return "1080P29D97";
        case E_MI_DISP_OUTPUT_1080P30:
            return "1080P30";
        case E_MI_DISP_OUTPUT_1080P50:
            return "1080P50";
        case E_MI_DISP_OUTPUT_1920x1080_5994:
            return "1080P59D94";
        case E_MI_DISP_OUTPUT_1080P60:
            return "1080P60";
        case E_MI_DISP_OUTPUT_1080I50:
            return "1080I50";
        case E_MI_DISP_OUTPUT_1080I60:
            return "1080I60";
        case E_MI_DISP_OUTPUT_2560x1440_30:
            return "2560x1440_30";
        case E_MI_DISP_OUTPUT_2560x1440_50:
            return "2560x1440_50";
        case E_MI_DISP_OUTPUT_2560x1440_60:
            return "2560x1440_60";
        case E_MI_DISP_OUTPUt_3840x2160_24:
            return "3840x2160_24";
        case E_MI_DISP_OUTPUT_3840x2160_25:
            return "3840x2160_25";
        case E_MI_DISP_OUTPUT_3840x2160_2997:
            return "3840x2160_29D97";
        case E_MI_DISP_OUTPUT_3840x2160_30:
            return "3840x2160_30";
        case E_MI_DISP_OUTPUT_3840x2160_60:
            return "3840x2160_60";
        case E_MI_DISP_OUTPUT_640x480_60:
            return "640x480_60";
        case E_MI_DISP_OUTPUT_480P60:
            return "480P60";
        case E_MI_DISP_OUTPUT_576P50:
            return "576P50";
        case E_MI_DISP_OUTPUT_800x600_60:
            return "800x600_60";
        case E_MI_DISP_OUTPUT_848x480_60:
            return "848x480_60";
        case E_MI_DISP_OUTPUT_1024x768_60:
            return "1024x768_60";
        case E_MI_DISP_OUTPUT_1280x768_60:
            return "1280x768_60";
        case E_MI_DISP_OUTPUT_1280x800_60:
            return "1280x800_60";
        case E_MI_DISP_OUTPUT_1280x960_60:
            return "1280x960_60";
        case E_MI_DISP_OUTPUT_1280x1024_60:
            return "1280x1024_60";
        case E_MI_DISP_OUTPUT_1360x768_60:
            return "1360x768_60";
        case E_MI_DISP_OUTPUT_1366x768_60:
            return "1366x768_60";
        case E_MI_DISP_OUTPUT_1400x1050_60:
            return "1400x1050_60";
        case E_MI_DISP_OUTPUT_1440x900_60:
            return "1440x900_60";
        case E_MI_DISP_OUTPUT_1600x900_60:
            return "1600x900_60";
        case E_MI_DISP_OUTPUT_1600x1200_60:
            return "1600x1200_60";
        case E_MI_DISP_OUTPUT_1680x1050_60:
            return "1680x1050_60";
        case E_MI_DISP_OUTPUT_1920x1200_60:
            return "1920x1200_60";
        case E_MI_DISP_OUTPUT_1920x1440_60:
            return "1920x1440_60";
        case E_MI_DISP_OUTPUT_1920x2160_30:
            return "1920x2160_30";
        case E_MI_DISP_OUTPUT_2560x1600_60:
            return "2560x1600_60";
        case E_MI_DISP_OUTPUT_USER:
            return "USER";
        default:
            return "UNKNOWN";
    }
}

static __always_inline char *_HAL_DISP_DEBUG_InterfaceToStr(MI_U32 u32Interface)
{
    switch (u32Interface)
    {
        case 1:
            return "HDMI";
        case 2:
            return "CVBS";
        case 4:
            return "VGA";
        case 0x20:
            return "DMA";
        case 0x40:
            return "HVP";
        case 0x10:
            return "LCD";
        case 0x10000:
            return "TTL";
        case 0x20000:
            return "MIPIDSI";
        case 0x10000000:
            return "MIPIDSI_1";
        case 0x40000:
            return "BT656";
        case 0x80000:
            return "BT601";
        case 0x100000:
            return "BT1120";
        case 0x200000:
            return "MCU";
        case 0x800000:
            return "MCU_NO_FLM";
        case 0x400000:
            return "SRGB";
        case 5:
            return "HDMI_VGA";
        case 0x1000000:
            return "BT1120_DDR";
        case 0x2000000:
            return "LVDS";
        case 0x4000000:
            return "LVDS_1";
        case 0x8000000:
            return "DUAL_LVDS";
        default:
            return "UNKNOWN";
    }
}

static void _HAL_DISP_DEBUG_CfgShow(CamProcSeqFile_t *m, void *v)
{
    DRV_DISP_CTX_Config_t *       pDevCtx = NULL;
    DRV_DISP_CTX_DeviceContain_t *pDevCon;

    if (HAL_DISP_DEBUG_GetHalProcfsOps())
    {
        HAL_DISP_DEBUG_GetHalProcfsOps()->GetDeviceInstance(0, (void **)&pDevCtx);
    }
    else
    {
        DBG_ERR(366, "call function fail \n");
    }
    CamProcSeqPrintf(m, "-------DISP CAP -------\n");
    if (!pDevCtx || !pDevCtx->pstCtxContain || !pDevCtx->pstCtxContain->bDevContainUsed[0])
    {
        return;
    }
    pDevCon = pDevCtx->pstCtxContain->pstDevContain[0];
    CamProcSeqPrintf(m, "-------DISP CFG Con %hhd DEV%d BindVid:%x-------\n", 0, pDevCon->u32DevId, pDevCon->eBindVideoLayer);
    if (!pDevCon)
    {
        return;
    }
    CamProcSeqPrintf(m, "En      TIMING      BGcolor       Interface\n");
    CamProcSeqPrintf(m, "%hhd        %s       %x            %s\n", pDevCon->bEnable, _HAL_DISP_DEBUG_TimingToStr(pDevCon->eTimeType),
                     pDevCon->u32BgColor, _HAL_DISP_DEBUG_InterfaceToStr(pDevCon->u32Interface));
    CamProcSeqPrintf(m, "H[SyncW, BackP, Hstart, Act, Htt]: [%hu ,%hu ,%hu ,%hu ,%hu]\n", pDevCon->stDevTimingCfg.u16HsyncWidth,
                     pDevCon->stDevTimingCfg.u16HsyncBackPorch, pDevCon->stDevTimingCfg.u16Hstart, pDevCon->stDevTimingCfg.u16Hactive, pDevCon->stDevTimingCfg.u16Htotal);
    CamProcSeqPrintf(m, "V[SyncW, BackP, Vstart, Act, Vtt]: [%hu ,%hu ,%hu ,%hu ,%hu]\n", pDevCon->stDevTimingCfg.u16VsyncWidth,
                     pDevCon->stDevTimingCfg.u16VsyncBackPorch, pDevCon->stDevTimingCfg.u16Vstart, pDevCon->stDevTimingCfg.u16Vactive, pDevCon->stDevTimingCfg.u16Vtotal);
    CamProcSeqPrintf(m, "SSC: [%hu ,%hu]\n", pDevCon->stDevTimingCfg.u16SscStep, pDevCon->stDevTimingCfg.u16SscSpan);
    CamProcSeqPrintf(m, "CSC:[Type, Luma, Con, Hue, Sat, shp]: [%s ,%u ,%u ,%u ,%u ,%u]   \n", pDevCon->stDeviceParam.stCsc.eCscMatrix, pDevCon->stDeviceParam.stCsc.u32Luma,
                     pDevCon->stDeviceParam.stCsc.u32Contrast, pDevCon->stDeviceParam.stCsc.u32Hue, pDevCon->stDeviceParam.stCsc.u32Saturation);
    if (pDevCon->u32Interface & 1)
    {
        CamProcSeqPrintf(m, "HDMI:[Synth Dclk]: [0x%x ,%u]   \n", pDevCon->u32DeviceSynth[0], pDevCon->stDevTimingCfg.u32Dclk);
    }
    if (pDevCon->u32Interface & 4)
    {
        CamProcSeqPrintf(m, "VGA:[Synth Dclk]: [0x%x ,%u]   \n", pDevCon->u32DeviceSynth[1], pDevCon->stDevTimingCfg.u32Dclk);
    }
    if (pDevCon->u32Interface & 2)
    {
        CamProcSeqPrintf(m, "CVBS:[Synth Dclk]: [0x%x ,%u]   \n", pDevCon->u32DeviceSynth[2], pDevCon->stDevTimingCfg.u32Dclk);
    }
}

static void _HAL_DISP_DEBUG_IntsStore(char *u8Buff, int nLen, void *v)
{
}

static void _HAL_DISP_DEBUG_IntsShow(CamProcSeqFile_t *m, void *v)
{
    HAL_DISP_DEBUG_IrqStatusHist_t stDispIrqHist;
    MI_U8                          u8DevIdx;

    CamOsMemset(&stDispIrqHist, 0, sizeof(stDispIrqHist));
    for (u8DevIdx = 0; u8DevIdx < 1; u8DevIdx++)
    {
        CamProcSeqPrintf(m, "-------DISP INTS DEV%hhd-------\n", u8DevIdx);
        if (HAL_DISP_DEBUG_GetHalProcfsOps())
        {
            HAL_DISP_DEBUG_GetHalProcfsOps()->GetIrqHist(&stDispIrqHist);
        }
        else
        {
            DBG_ERR(484, "call function fail \n");
        }
        CamProcSeqPrintf(m, "MOP VS CNT:%u     @:%llu\n", stDispIrqHist.stDevHist[u8DevIdx].u32VsCnt, stDispIrqHist.stDevHist[u8DevIdx].u64TimeStamp);
        CamProcSeqPrintf(m, "Dev Change Timing Cnt:%u  @:%llu\n", stDispIrqHist.stDevHist[u8DevIdx].u32ChangeTimingCnt,
                         stDispIrqHist.stDevHist[u8DevIdx].u64ChangeTimingTimeStamp);
    }
}

static void _HAL_DISP_DEBUG_TurnDrvStore(char *u8Buff, int nLen, void *v)
{
    HAL_DISP_DEBUG_StrConfig_t stStringCfg;
    MI_U32                     u32Val = 0;
    MI_U16                     u16Trim[4];

    if (!u8Buff)
    {
        return;
    }
    _HAL_DISP_DEBUG_ParsingCommand((u8 *)u8Buff, &stStringCfg);
    if (stStringCfg.argc < 2)
    {
        DBG_ERR(535, "vga_drv [value] {[value] [value]} \n");
        DBG_ERR(536, "cvbs_drv [BLACKER] [SETUP] [SYNC TIP] [BURST] \n");
        return;
    }
    _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[1], 10, &u32Val);
    u16Trim[0] = u32Val;
    if (stStringCfg.argc > 2)
    {
        _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[2], 10, &u32Val);
        u16Trim[1] = u32Val;
    }
    if (stStringCfg.argc > 3)
    {
        _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[3], 10, &u32Val);
        u16Trim[2] = u32Val;
    }
    if (stStringCfg.argc > 4)
    {
        _HAL_DISP_DEBUG_StrToL(stStringCfg.argv[4], 10, &u32Val);
        u16Trim[3] = u32Val;
    }
    if (HAL_DISP_DEBUG_GetHalProcfsOps())
    {
        HAL_DISP_DEBUG_GetHalProcfsOps()->SetTurnDrv(0, stStringCfg.argv[0], u16Trim);
    }
    else
    {
        DBG_ERR(531, "call function fail \n");
    }
}

static void _HAL_DISP_DEBUG_TurnDrvShow(CamProcSeqFile_t *m, void *v)
{
    MI_U16 u16VgaTrim[4]  = {0};
    MI_U16 u16CvbsTrim[4] = {0};

    if (HAL_DISP_DEBUG_GetHalProcfsOps())
    {
        HAL_DISP_DEBUG_GetHalProcfsOps()->GetTurnDrv(u16VgaTrim, u16CvbsTrim);
    }
    else
    {
        DBG_ERR(549, "call function fail \n");
    }
    CamProcSeqPrintf(m, "Vga Drv: 0x%02x 0x%02x 0x%02x \n", u16VgaTrim[0], u16VgaTrim[1], u16VgaTrim[2]);
    CamProcSeqPrintf(m, "Cvbs Drv: BLACKER:0x%02x SETUP:0x%02x SYNC TIP:0x%02x BURST:0x%02x\n", u16CvbsTrim[0], u16CvbsTrim[1], u16CvbsTrim[2],
                     u16CvbsTrim[3]);
}

void HAL_DISP_DEBUG_Init(void)
{
    g_pstRootDispHalDir = MI_DEVICE_GetProcHalDir_Tag(0xf);
    if (g_bInitDispHalProc || !g_pstRootDispHalDir)
    {
        return;
    }
    g_bInitDispHalProc = TRUE;
    if (!CamProcCreate("clk", g_pstRootDispHalDir, _HAL_DISP_DEBUG_ClkShow, _HAL_DISP_DEBUG_ClkStore, NULL))
    {
        goto CLK_FAIL;
    }
    if (!CamProcCreate("dbgmg", g_pstRootDispHalDir, _HAL_DISP_DEBUG_DbgmgShow, _HAL_DISP_DEBUG_DbgmgStore, NULL))
    {
        goto DBGMG_FAIL;
    }
    if (!CamProcCreate("func", g_pstRootDispHalDir, _HAL_DISP_DEBUG_FuncShow, _HAL_DISP_DEBUG_FuncStore, NULL))
    {
        goto FUNC_FAIL;
    }
    if (!CamProcCreate("cfg", g_pstRootDispHalDir, _HAL_DISP_DEBUG_CfgShow, _HAL_DISP_DEBUG_CfgStore, NULL))
    {
        goto CFG_FAIL;
    }
    if (!CamProcCreate("ints", g_pstRootDispHalDir, _HAL_DISP_DEBUG_IntsShow, _HAL_DISP_DEBUG_IntsStore, NULL))
    {
        goto INTS_FAIL;
    }
    if (!CamProcCreate("turndrv", g_pstRootDispHalDir, _HAL_DISP_DEBUG_TurnDrvShow, _HAL_DISP_DEBUG_TurnDrvStore, NULL))
    {
        goto TURNDRV_FAIL;
    }
    return;
CLK_FAIL:
    CamProcRemoveEntry("clk", g_pstRootDispHalDir);
DBGMG_FAIL:
    CamProcRemoveEntry("dbgmg", g_pstRootDispHalDir);
FUNC_FAIL:
    CamProcRemoveEntry("func", g_pstRootDispHalDir);
CFG_FAIL:
    CamProcRemoveEntry("cfg", g_pstRootDispHalDir);
INTS_FAIL:
    CamProcRemoveEntry("ints", g_pstRootDispHalDir);
TURNDRV_FAIL:
    CamProcRemoveEntry("turndrv", g_pstRootDispHalDir);
}

void HAL_DISP_DEBUG_DeInit(void)
{
    if (g_bInitDispHalProc != 0)
    {
        g_bInitDispHalProc = 0;
        CamProcRemoveEntry("clk",g_pstRootDispHalDir);
        CamProcRemoveEntry("dbgmg",g_pstRootDispHalDir);
        CamProcRemoveEntry("func",g_pstRootDispHalDir);
        CamProcRemoveEntry("cfg",g_pstRootDispHalDir);
        CamProcRemoveEntry("ints",g_pstRootDispHalDir);
        CamProcRemoveEntry("turndrv",g_pstRootDispHalDir);
        g_pstRootDispHalDir = NULL;
    }
}
