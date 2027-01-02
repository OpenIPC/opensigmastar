#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/idr.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_panel_datatype.h"
#include "mhal_pnl_datatype.h"
#include "mhal_pnl.h"
#include "mi_panel_datatype_internal.h"
#include "mi_panel_impl.h"

#define MI_PANEL_MAX_GPIO_NUM 512

extern int MDrv_GPIO_PadVal_Set(u8 u8IndexGPIO, u32 u32PadMode);
extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static MI_PANEL_DevContex_t _gstPanelDevCtx;

typedef struct
{
    void *pHalCtx;
    MI_PANEL_LinkType_e eLinkType;
    MI_U8 *pu8MipiDsiCmdBuf;  /* the HAL keeps the address */
} MI_PANEL_Instance_t;

/* The panel HAL has two instances: Init works twice before it fails. All calls go to the last one. */
static MI_PANEL_Instance_t _astInstance[2];
static MI_PANEL_Instance_t *_pstInstance;
static MI_BOOL _bUsersGone;
static DEFINE_IDR(gpio_idr);

MhalPnlLinkType_e _MI_PANEL_ConvertToMhalLinkType(MI_PANEL_LinkType_e eLinkType)
{
    MhalPnlLinkType_e eMhalLinkType;

    switch (eLinkType)
    {
        case E_MI_PNL_LINK_TTL:
            eMhalLinkType = E_MHAL_PNL_LINK_TTL;
            break;
        case E_MI_PNL_LINK_LVDS:
            eMhalLinkType = E_MHAL_PNL_LINK_LVDS;
            break;
        case E_MI_PNL_LINK_RSDS:
            eMhalLinkType = E_MHAL_PNL_LINK_RSDS;
            break;
        case E_MI_PNL_LINK_MINILVDS:
            eMhalLinkType = E_MHAL_PNL_LINK_MINILVDS;
            break;
        case E_MI_PNL_LINK_ANALOG_MINILVDS:
            eMhalLinkType = E_MHAL_PNL_LINK_ANALOG_MINILVDS;
            break;
        case E_MI_PNL_LINK_DIGITAL_MINILVDS:
            eMhalLinkType = E_MHAL_PNL_LINK_DIGITAL_MINILVDS;
            break;
        case E_MI_PNL_LINK_MFC:
            eMhalLinkType = E_MHAL_PNL_LINK_MFC;
            break;
        case E_MI_PNL_LINK_DAC_I:
            eMhalLinkType = E_MHAL_PNL_LINK_DAC_I;
            break;
        case E_MI_PNL_LINK_DAC_P:
            eMhalLinkType = E_MHAL_PNL_LINK_DAC_P;
            break;
        case E_MI_PNL_LINK_PDPLVDS:
            eMhalLinkType = E_MHAL_PNL_LINK_PDPLVDS;
            break;
        case E_MI_PNL_LINK_EXT:
            eMhalLinkType = E_MHAL_PNL_LINK_EXT;
            break;
        case E_MI_PNL_LINK_MIPI_DSI:
            eMhalLinkType = E_MHAL_PNL_LINK_MIPI_DSI;
            break;
        default:
            eMhalLinkType = E_MHAL_PNL_LINK_TTL;
            break;
    }
    return eMhalLinkType;
}

static MI_S32 _MI_PANEL_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevID, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_ParamConfig_t stParamCfg;

    s32Ret = MI_PANEL_IMPL_GetPanelParam(&stParamCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(109, "dump dev attr--get panel param failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    handle.OnPrintOut(handle, "\nPanelName:%.*s\n", (int)sizeof(stParamCfg.pPanelName), stParamCfg.pPanelName);
    handle.OnPrintOut(handle, "\n--------------------------------------- PANEL Dev%d Info -------------------------------------\n", u32DevID);
    handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "LVDS_POL", "LVDS_CH", "LINK_TYPE", "TI_MODE");
    handle.OnPrintOut(handle, "%10d%15d%15s%15d\n", stParamCfg.u8SwapLVDS_POL, stParamCfg.u8SwapLVDS_CH, stParamCfg.eLinkType == E_MI_PNL_LINK_TTL ? "TTL" : stParamCfg.eLinkType == E_MI_PNL_LINK_LVDS ? "LVDS" : stParamCfg.eLinkType == E_MI_PNL_LINK_RSDS ? "RSDS" : stParamCfg.eLinkType == E_MI_PNL_LINK_MINILVDS ? "MINILVDS" : stParamCfg.eLinkType == E_MI_PNL_LINK_ANALOG_MINILVDS ? "ANALOG_MINILVDS" : stParamCfg.eLinkType == E_MI_PNL_LINK_DIGITAL_MINILVDS ? "DIGITAL_MINILVDS" : stParamCfg.eLinkType == E_MI_PNL_LINK_MFC ? "MFC" : stParamCfg.eLinkType == E_MI_PNL_LINK_DAC_I ? "DAC_I" : stParamCfg.eLinkType == E_MI_PNL_LINK_DAC_P ? "DAC_P" : stParamCfg.eLinkType == E_MI_PNL_LINK_PDPLVDS ? "PDPLVDS" : stParamCfg.eLinkType == E_MI_PNL_LINK_EXT ? "EXT" : stParamCfg.eLinkType == E_MI_PNL_LINK_MIPI_DSI ? "MIPI_DSI" : "UNKNOWN", stParamCfg.u8LVDS_TI_MODE);
    handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "SW_ODD", "SW_EVEN", "SW_ODD_RB", "SW_EVEN_RB");
    handle.OnPrintOut(handle, "%10d%15d%15d%15d\n", stParamCfg.u8SwapOdd_ML, stParamCfg.u8SwapEven_ML, stParamCfg.u8SwapOdd_RB, stParamCfg.u8SwapEven_RB);
    handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "H_Total", "V_Total", "Width", "Height", "H_Start", "V_Start");
    handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", stParamCfg.u16HTotal, stParamCfg.u16VTotal, stParamCfg.u16Width, stParamCfg.u16Height, stParamCfg.u16HStart, stParamCfg.u16VStart);
    handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "hbp", "hspw", "hfp", "vbp", "vspw", "vfp");
    handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", stParamCfg.u16HSyncBackPorch, stParamCfg.u16HSyncWidth, stParamCfg.u16HTotal - (stParamCfg.u16HSyncWidth + stParamCfg.u16HSyncBackPorch) - stParamCfg.u16Width, stParamCfg.u16VSyncBackPorch, stParamCfg.u16VSyncWidth, stParamCfg.u16VTotal - (stParamCfg.u16VSyncWidth + stParamCfg.u16VSyncBackPorch) - stParamCfg.u16Height);
    handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "DClk", "FrameRate", "INV_DCLK", "INV_DE", "InvHSync", "InvVSync");
    handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", stParamCfg.u16DCLK, (MI_U32)(stParamCfg.u16DCLK * 1000) / (MI_U32)(stParamCfg.u16HTotal * stParamCfg.u16VTotal), stParamCfg.u8InvDCLK, stParamCfg.u8InvDE, stParamCfg.u8InvHSync, stParamCfg.u8InvVSync);
    handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "SSC_Enable", "SSC_Step", "SSC_Span", "TI_BIT", "Format", "chnswap");
    handle.OnPrintOut(handle, "%10s%15d%15d%15s%15s%8s%d,%d,%d,%d,%d%s\n", _gstPanelDevCtx.stSscCfg.bEn == TRUE ? "enable" : "disable", _gstPanelDevCtx.stSscCfg.u16Step, _gstPanelDevCtx.stSscCfg.u16Span, stParamCfg.eTiBitMode == E_MI_PNL_TI_10BIT_MODE ? "10BIT " : stParamCfg.eTiBitMode == E_MI_PNL_TI_8BIT_MODE ? "8BIT" : stParamCfg.eTiBitMode == E_MI_PNL_TI_6BIT_MODE ? "6BIT" : "UNKNOWN", stParamCfg.eOutputFormatBitMode == E_MI_PNL_OUTPUT_10BIT_MODE ? "10BIT" : stParamCfg.eOutputFormatBitMode == E_MI_PNL_OUTPUT_6BIT_MODE ? "6BIT" : stParamCfg.eOutputFormatBitMode == E_MI_PNL_OUTPUT_8BIT_MODE ? "8BIT" : "UNKNOWN", "(", stParamCfg.eCh0, stParamCfg.eCh1, stParamCfg.eCh2, stParamCfg.eCh3, stParamCfg.eCh4, ")");
    if (_gstPanelDevCtx.bSetMipiDsiCfg == TRUE)
    {
        handle.OnPrintOut(handle, "--------------------------------MIPI CONFIG-------------------------------\n");
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "HsTrail", "HsPrpr", "HsZero", "ClkHsPrpr", "ClkHsExit", "ClkTrail");
        handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", _gstPanelDevCtx.stMipiDsiCfg.u8HsTrail, _gstPanelDevCtx.stMipiDsiCfg.u8HsPrpr, _gstPanelDevCtx.stMipiDsiCfg.u8HsZero, _gstPanelDevCtx.stMipiDsiCfg.u8ClkHsPrpr, _gstPanelDevCtx.stMipiDsiCfg.u8ClkHsExit, _gstPanelDevCtx.stMipiDsiCfg.u8ClkTrail);
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "ClkZero", "ClkHsPost", "DaHsExit", "ContDet", "Lpx", "TaGet");
        handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", _gstPanelDevCtx.stMipiDsiCfg.u8ClkZero, _gstPanelDevCtx.stMipiDsiCfg.u8ClkHsPost, _gstPanelDevCtx.stMipiDsiCfg.u8DaHsExit, _gstPanelDevCtx.stMipiDsiCfg.u8ContDet, _gstPanelDevCtx.stMipiDsiCfg.u8Lpx, _gstPanelDevCtx.stMipiDsiCfg.u8TaGet);
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "TaSure", "TaGo", "Hactive", "Hpw", "Hbp", "Hfp");
        handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", _gstPanelDevCtx.stMipiDsiCfg.u8TaSure, _gstPanelDevCtx.stMipiDsiCfg.u8TaGo, _gstPanelDevCtx.stMipiDsiCfg.u16Hactive, _gstPanelDevCtx.stMipiDsiCfg.u16Hpw, _gstPanelDevCtx.stMipiDsiCfg.u16Hbp, _gstPanelDevCtx.stMipiDsiCfg.u16Hfp);
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "Vactive", "Vpw", "Vbp", "Vfp", "Bllp", "Fps");
        handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", _gstPanelDevCtx.stMipiDsiCfg.u16Vactive, _gstPanelDevCtx.stMipiDsiCfg.u16Vpw, _gstPanelDevCtx.stMipiDsiCfg.u16Vbp, _gstPanelDevCtx.stMipiDsiCfg.u16Vfp, _gstPanelDevCtx.stMipiDsiCfg.u16Bllp, _gstPanelDevCtx.stMipiDsiCfg.u16Fps);
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s\n", "lanemode", "format", "ctrlmode", "SyncCalibrate", "VirHsyncSt", "VirHsyncEnd", "VsyncRef", "DataClkSkew");
        handle.OnPrintOut(handle, "%10s%15s%15s%15d%15d%15d%15d%15d\n", _gstPanelDevCtx.stMipiDsiCfg.enLaneNum == E_MI_PNL_MIPI_DSI_LANE_1 ? "1lane" : _gstPanelDevCtx.stMipiDsiCfg.enLaneNum == E_MI_PNL_MIPI_DSI_LANE_2 ? "2lane" : _gstPanelDevCtx.stMipiDsiCfg.enLaneNum == E_MI_PNL_MIPI_DSI_LANE_3 ? "3lane" : _gstPanelDevCtx.stMipiDsiCfg.enLaneNum == E_MI_PNL_MIPI_DSI_LANE_4 ? "4lane" : "NONE", _gstPanelDevCtx.stMipiDsiCfg.enformat == E_MI_PNL_MIPI_DSI_RGB565 ? "rgb565" : _gstPanelDevCtx.stMipiDsiCfg.enformat == E_MI_PNL_MIPI_DSI_RGB666 ? "rgb666" : _gstPanelDevCtx.stMipiDsiCfg.enformat == E_MI_PNL_MIPI_DSI_LOOSELY_RGB666 ? "loosely_rgb666" : _gstPanelDevCtx.stMipiDsiCfg.enformat == E_MI_PNL_MIPI_DSI_RGB888 ? "rgb888" : "UNKNOWN", _gstPanelDevCtx.stMipiDsiCfg.enCtrl == E_MI_PNL_MIPI_DSI_CMD_MODE ? "cmd_mode" : _gstPanelDevCtx.stMipiDsiCfg.enCtrl == E_MI_PNL_MIPI_DSI_SYNC_PULSE ? "sync_pulse" : _gstPanelDevCtx.stMipiDsiCfg.enCtrl == E_MI_PNL_MIPI_DSI_SYNC_EVENT ? "sync_event" : _gstPanelDevCtx.stMipiDsiCfg.enCtrl == E_MI_PNL_MIPI_DSI_BURST_MODE ? "burst_mode" : "UNKNOWN", _gstPanelDevCtx.stMipiDsiCfg.u8SyncCalibrate, _gstPanelDevCtx.stMipiDsiCfg.u16VirHsyncSt, _gstPanelDevCtx.stMipiDsiCfg.u16VirHsyncEnd, _gstPanelDevCtx.stMipiDsiCfg.u16VsyncRef, _gstPanelDevCtx.stMipiDsiCfg.u16DataClkSkew);
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s\n", "PolChn0", "PolChn1", "PolChn2", "PolChn3", "PolChn4");
        handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d\n", _gstPanelDevCtx.stMipiDsiCfg.u8PolCh0, _gstPanelDevCtx.stMipiDsiCfg.u8PolCh1, _gstPanelDevCtx.stMipiDsiCfg.u8PolCh2, _gstPanelDevCtx.stMipiDsiCfg.u8PolCh3, _gstPanelDevCtx.stMipiDsiCfg.u8PolCh4);
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_PANEL_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    handle.OnPrintOut(handle, "-----------------------------------panel procfs help info--------------------------------\n");
    handle.OnPrintOut(handle, "CatModuleInfo: cat /proc/mi_modules/mi_panel/mi_panel%d\n", u32DevId);
    handle.OnPrintOut(handle, "pattern: echo pattern [r] [g] [b] > /proc/mi_modules/mi_panel/mi_panel%d\n", u32DevId);
    handle.OnPrintOut(handle, "pattern: echo setssc [enable/disable] [span] [step] > /proc/mi_modules/mi_panel/mi_panel%d\n", u32DevId);
    handle.OnPrintOut(handle, "pattern: echo settiming [hbp] [hbp_value] [htotal] [htotal_value] > /proc/mi_modules/mi_panel/mi_panel%d\n", u32DevId);
    handle.OnPrintOut(handle, "pattern: echo setmipidsi [hbp] [hbp_value] > /proc/mi_modules/mi_panel/mi_panel%d\n", u32DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_PANEL_IMPL_CmdSetOutputPattern(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlTestPatternConfig_t stMhalTestPatternCfg;

    if (argc != 4)
    {
        DBG_ERR(195, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    stMhalTestPatternCfg.bEn = TRUE;
    stMhalTestPatternCfg.u16R = simple_strtoul(argv[1], NULL, 10);
    stMhalTestPatternCfg.u16G = simple_strtoul(argv[2], NULL, 10);
    stMhalTestPatternCfg.u16B = simple_strtoul(argv[3], NULL, 10);
    if (!MhalPnlSetTestPatternConfig(_gstPanelDevCtx.pHalCtx, &stMhalTestPatternCfg))
    {
        DBG_ERR(206, "setoutputpattern failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    _gstPanelDevCtx.stTestPatternCfg.bEn = stMhalTestPatternCfg.bEn;
    _gstPanelDevCtx.stTestPatternCfg.u16R = stMhalTestPatternCfg.u16R;
    _gstPanelDevCtx.stTestPatternCfg.u16G = stMhalTestPatternCfg.u16G;
    _gstPanelDevCtx.stTestPatternCfg.u16B = stMhalTestPatternCfg.u16B;
EXIT:
    return s32Ret;
}

static MI_S32 _MI_PANEL_IMPL_CmdSetSscCfg(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlSscConfig_t stMhalPnlSscConfig;

    if (argc != 4)
    {
        DBG_ERR(225, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    if (!strcmp(argv[1], "enable"))
    {
        stMhalPnlSscConfig.bEn = TRUE;
    }
    else if (!strcmp(argv[1], "disable"))
    {
        stMhalPnlSscConfig.bEn = FALSE;
    }
    else
    {
        DBG_ERR(239, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    stMhalPnlSscConfig.u16Span = simple_strtoul(argv[2], NULL, 10);
    stMhalPnlSscConfig.u16Step = simple_strtoul(argv[3], NULL, 10);
    if (!MhalPnlSetSscConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlSscConfig))
    {
        DBG_ERR(248, "set sscconfig failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    _gstPanelDevCtx.stSscCfg.bEn = stMhalPnlSscConfig.bEn;
    _gstPanelDevCtx.stSscCfg.u16Step = stMhalPnlSscConfig.u16Step;
    _gstPanelDevCtx.stSscCfg.u16Span = stMhalPnlSscConfig.u16Span;
EXIT:
    return s32Ret;
}

static MI_S32 _MI_PANEL_IMPL_CmdSetMipiDsiCfg(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlMipiDsiConfig_t stMhalPnlMipiDsiCfg;

    if (argc != 3)
    {
        DBG_ERR(266, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    if (!MhalPnlGetMipiDsiConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlMipiDsiCfg))
    {
        DBG_ERR(273, "get mipi dsi config failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    if (!strcmp(argv[1], "width"))
    {
        stMhalPnlMipiDsiCfg.u16Hactive = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.u16Hactive = stMhalPnlMipiDsiCfg.u16Hactive;
    }
    else if (!strcmp(argv[1], "hpw"))
    {
        stMhalPnlMipiDsiCfg.u16Hpw = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.u16Hpw = stMhalPnlMipiDsiCfg.u16Hpw;
    }
    else if (!strcmp(argv[1], "hbp"))
    {
        stMhalPnlMipiDsiCfg.u16Hbp = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.u16Hbp = stMhalPnlMipiDsiCfg.u16Hbp;
    }
    else if (!strcmp(argv[1], "hfp"))
    {
        stMhalPnlMipiDsiCfg.u16Hfp = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.u16Hfp = stMhalPnlMipiDsiCfg.u16Hfp;
    }
    else if (!strcmp(argv[1], "height"))
    {
        stMhalPnlMipiDsiCfg.u16Vactive = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.u16Vactive = stMhalPnlMipiDsiCfg.u16Vactive;
    }
    else if (!strcmp(argv[1], "vpw"))
    {
        stMhalPnlMipiDsiCfg.u16Vpw = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.u16Vpw = stMhalPnlMipiDsiCfg.u16Vpw;
    }
    else if (!strcmp(argv[1], "vbp"))
    {
        stMhalPnlMipiDsiCfg.u16Vbp = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.u16Vbp = stMhalPnlMipiDsiCfg.u16Vbp;
    }
    else if (!strcmp(argv[1], "vfp"))
    {
        stMhalPnlMipiDsiCfg.u16Vfp = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.u16Vfp = stMhalPnlMipiDsiCfg.u16Vfp;
    }
    else if (!strcmp(argv[1], "lanenum"))
    {
        stMhalPnlMipiDsiCfg.enLaneNum = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.enLaneNum = (MI_PANEL_MipiDsiLaneMode_e)stMhalPnlMipiDsiCfg.enLaneNum;
    }
    else if (!strcmp(argv[1], "format"))
    {
        stMhalPnlMipiDsiCfg.enFormat = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.enformat = (MI_PANEL_MipiDsiFormat_e)stMhalPnlMipiDsiCfg.enFormat;
    }
    else if (!strcmp(argv[1], "ctlmode"))
    {
        stMhalPnlMipiDsiCfg.enCtrl = simple_strtoul(argv[2], NULL, 10);
        _gstPanelDevCtx.stMipiDsiCfg.enCtrl = (MI_PANEL_MipiDsiCtrlMode_e)stMhalPnlMipiDsiCfg.enCtrl;
    }
    else
    {
        printk("param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    if (!MhalPnlSetMipiDsiConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlMipiDsiCfg))
    {
        DBG_ERR(340, "set mipi dsi config failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_PANEL_IMPL_CmdSetPanelParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ParamIdx;
    MI_PANEL_ParamConfig_t stParamCfg;

    /* Every name needs a value. */
    if (argc < 3 || argc % 2 == 0)
    {
        DBG_ERR(356, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    memcpy(&stParamCfg, &_gstPanelDevCtx.stParamCfg, sizeof(MI_PANEL_ParamConfig_t));
    for (u32ParamIdx = 1; u32ParamIdx < argc; u32ParamIdx += 2)
    {
        if (!strcmp(argv[u32ParamIdx], "width"))
        {
            stParamCfg.u16Width = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "height"))
        {
            stParamCfg.u16Height = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "hpw"))
        {
            stParamCfg.u16HSyncWidth = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "hbp"))
        {
            stParamCfg.u16HSyncBackPorch = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "htotal"))
        {
            stParamCfg.u16HTotal = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "vpw"))
        {
            stParamCfg.u16VSyncWidth = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "vbp"))
        {
            stParamCfg.u16VSyncBackPorch = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "vtotal"))
        {
            stParamCfg.u16VTotal = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "hstart"))
        {
            stParamCfg.u16HStart = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "vstart"))
        {
            stParamCfg.u16VStart = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else if (!strcmp(argv[u32ParamIdx], "dclk"))
        {
            stParamCfg.u16DCLK = simple_strtoul(argv[u32ParamIdx + 1], NULL, 10);
        }
        else
        {
            DBG_ERR(411, "param %s is Invalid\n", argv[u32ParamIdx]);
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
    }
    if (MI_PANEL_IMPL_SetPanelParam(&stParamCfg) != MI_SUCCESS)
    {
        DBG_ERR(419, "set panel param failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
EXIT:
    return s32Ret;
}

static MI_U32 MI_Moduledev_RegisterDev(void)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;
    mi_sys_DevPassOpsInfo_t *pstDevPassOpsInfo = &_gstPanelDevCtx.stDevPassOpsInfo;

    pstDevPassOpsInfo->OnPreProcessInputTask = NULL;
    pstDevPassOpsInfo->EnqueueInputTask = NULL;
    pstDevPassOpsInfo->BarrierInputTask = NULL;
    pstDevPassOpsInfo->CheckInputTaskStatus = NULL;
    pstDevPassOpsInfo->DequeueInputTask = NULL;
    pstDevPassOpsInfo->CheckOutputTaskStatus = NULL;
    pstDevPassOpsInfo->DequeueOutputTask = NULL;
    pstDevPassOpsInfo->OnGetInputPortBindCapability = NULL;
    pstDevPassOpsInfo->OnGetOutputPortBindCapability = NULL;
    pstDevPassOpsInfo->OnBindInputPort = NULL;
    pstDevPassOpsInfo->OnUnBindInputPort = NULL;
    pstDevPassOpsInfo->OnBindOutputPort = NULL;
    pstDevPassOpsInfo->OnUnBindOutputPort = NULL;
    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_PANEL;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevChnNum = 0;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = 0;
    stModInfo.u32DevPassNum = 1;

    memset(&pstModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pstModuleProcfsOps.OnDumpDevAttr = _MI_PANEL_IMPL_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = NULL;
    pstModuleProcfsOps.OnDumpInputPortAttr = NULL;
    pstModuleProcfsOps.OnDumpOutPortAttr = NULL;
    pstModuleProcfsOps.OnHelp = _MI_PANEL_IMPL_OnHelp;
    _gstPanelDevCtx.hDevSysHandle = mi_sys_RegisterDev(&stModInfo, &_gstPanelDevCtx, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!_gstPanelDevCtx.hDevSysHandle)
    {
        DBG_EXIT_ERR(467, "mi_sys_RegisterDev error.\n");
        return E_MI_ERR_FAILED;
    }
    DBG_INFO(469, "DevSysHandle = %p\n", _gstPanelDevCtx.hDevSysHandle);
    mi_sys_RegistCommand("pattern", 3, _MI_PANEL_IMPL_CmdSetOutputPattern, _gstPanelDevCtx.hDevSysHandle);
    mi_sys_RegistCommand("setssc", 3, _MI_PANEL_IMPL_CmdSetSscCfg, _gstPanelDevCtx.hDevSysHandle);
    mi_sys_RegistCommand("settiming", 4, _MI_PANEL_IMPL_CmdSetPanelParam, _gstPanelDevCtx.hDevSysHandle);
    mi_sys_RegistCommand("setmipidsi", 2, _MI_PANEL_IMPL_CmdSetMipiDsiCfg, _gstPanelDevCtx.hDevSysHandle);
    return MI_SUCCESS;
}

static MI_BOOL _MI_PANEL_DestroyInstance(MI_PANEL_Instance_t *pstInstance)
{
    if (!MhalPnlDestroyInstance(pstInstance->pHalCtx))
        return FALSE;
    kfree(pstInstance->pu8MipiDsiCmdBuf);
    memset(pstInstance, 0, sizeof(MI_PANEL_Instance_t));
    return TRUE;
}

static void _MI_PANEL_FreeGpio(void)
{
    void *entry;
    int id;

    idr_for_each_entry(&gpio_idr, entry, id)
    {
        gpio_free(id);
        kfree(entry);
    }
    idr_destroy(&gpio_idr);
    idr_init(&gpio_idr);
}

/* The context of the current instance; the device in mi_sys stays. */
static void _MI_PANEL_ResetCtx(void)
{
    MI_SYS_DRV_HANDLE hDevSysHandle = _gstPanelDevCtx.hDevSysHandle;

    memset(&_gstPanelDevCtx, 0, sizeof(MI_PANEL_DevContex_t));
    _gstPanelDevCtx.hDevSysHandle = hDevSysHandle;
    _gstPanelDevCtx.pHalCtx = _pstInstance->pHalCtx;
    _gstPanelDevCtx.eLinkType = _pstInstance->eLinkType;
}

/*
 * The programs before went without DeInit. Destroying their last instance stops the panel's clocks,
 * so the next Init goes on with it unless it asks for another kind of panel.
 */
static MI_BOOL _MI_PANEL_TakeOver(MI_PANEL_LinkType_e eLinkType)
{
    int i;

    for (i = 0; i < ARRAY_SIZE(_astInstance); i++)
    {
        if (!_astInstance[i].pHalCtx || &_astInstance[i] == _pstInstance)
            continue;
        if (_pstInstance)
            _MI_PANEL_DestroyInstance(&_astInstance[i]);
        else
            _pstInstance = &_astInstance[i];
    }
    if (!_pstInstance)
        return FALSE;
    _MI_PANEL_FreeGpio();
    if (_pstInstance->eLinkType != eLinkType)
    {
        _MI_PANEL_DestroyInstance(_pstInstance);
        _pstInstance = NULL;
        _gstPanelDevCtx.pHalCtx = NULL;
        return FALSE;
    }
    _MI_PANEL_ResetCtx();
    return TRUE;
}

/* Called when the last program has closed the device. */
void MI_PANEL_IMPL_UsersGone(void)
{
    _bUsersGone = TRUE;
}

MI_S32 MI_PANEL_IMPL_Init(MI_PANEL_LinkType_e eLinkType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlLinkType_e eMhalLinkType;
    void *pHalCtx = NULL;
    MI_BOOL bNewDev = FALSE;

    if (!_gstPanelDevCtx.hDevSysHandle)
    {
        if (MI_Moduledev_RegisterDev() != MI_SUCCESS)
        {
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        bNewDev = TRUE;
    }
    if (_bUsersGone)
    {
        _bUsersGone = FALSE;
        if (_MI_PANEL_TakeOver(eLinkType))
            goto EXIT;
    }
    eMhalLinkType = _MI_PANEL_ConvertToMhalLinkType(eLinkType);
    if (!MhalPnlCreateInstance(&pHalCtx, eMhalLinkType))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(490, "mi panel init failed\n");
        if (bNewDev)
        {
            mi_sys_UnRegisterDev(_gstPanelDevCtx.hDevSysHandle);
            _gstPanelDevCtx.hDevSysHandle = NULL;
        }
        goto EXIT;
    }
    _pstInstance = _astInstance[0].pHalCtx ? &_astInstance[1] : &_astInstance[0];
    _pstInstance->pHalCtx = pHalCtx;
    _pstInstance->eLinkType = eLinkType;
    _MI_PANEL_ResetCtx();
    printk(KERN_DEBUG "[%s][%d]success\n", __FUNCTION__, 499);
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_gstPanelDevCtx.hDevSysHandle)
    {
        mi_sys_UnRegisterDev(_gstPanelDevCtx.hDevSysHandle);
        _gstPanelDevCtx.hDevSysHandle = NULL;
    }
    if (!_pstInstance || !_MI_PANEL_DestroyInstance(_pstInstance))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(521, "mi panel deinit failed\n");
        goto EXIT;
    }
    _pstInstance = NULL;
    _MI_PANEL_FreeGpio();
    memset(&_gstPanelDevCtx, 0, sizeof(MI_PANEL_DevContex_t));
    printk(KERN_DEBUG "[%s][%d]success\n", __FUNCTION__, 537);
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetIndex(MI_PANEL_INDEX_e eIndex)
{
    return E_MI_ERR_FAILED;
}

MI_S32 MI_PANEL_IMPL_GetTotalNum(MI_U32 *pu32TotalNum)
{
    return E_MI_ERR_FAILED;
}

MI_S32 MI_PANEL_IMPL_SetPowerOn(MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlPowerConfig_t stMhalPnlPowerCfg;

    stMhalPnlPowerCfg.bEn = pstPowerCfg->bEn;
    if (!MhalPnlSetPowerConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlPowerCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(564, "mi panel set power status failed\n");
        goto EXIT;
    }
    _gstPanelDevCtx.stPowerCfg.bEn = pstPowerCfg->bEn;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetPowerOn(MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlPowerConfig_t stMhalPnlPowerCfg;

    if (!MhalPnlGetPowerConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlPowerCfg))
    {
        printk("mi panel get power status failed");
        goto EXIT;
    }
    pstPowerCfg->bEn = stMhalPnlPowerCfg.bEn;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetBackLight(MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlBackLightOnOffConfig_t stMhalPnlBackLightOnOffCfg;

    stMhalPnlBackLightOnOffCfg.bEn = pstBackLightCfg->bEn;
    if (!MhalPnlSetBackLightOnOffConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlBackLightOnOffCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(600, "mi panel setbacklight on/off failed\n");
        goto EXIT;
    }
    _gstPanelDevCtx.stBackLightCfg.bEn = pstBackLightCfg->bEn;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetBackLight(MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlBackLightOnOffConfig_t stMhalPnlBackLightOnOffCfg;

    if (!MhalPnlGetBackLightOnOffConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlBackLightOnOffCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(617, "mi panel getbacklight on/off failed\n");
        goto EXIT;
    }
    pstBackLightCfg->bEn = stMhalPnlBackLightOnOffCfg.bEn;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetBackLightLevel(MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlBackLightLevelConfig_t stMhalPnlBackLightLevelCfg;

    stMhalPnlBackLightLevelCfg.u16Duty = pstBackLightCfg->u16Duty;
    stMhalPnlBackLightLevelCfg.u16Period = pstBackLightCfg->u16Period;
    if (!MhalPnlSetBackLightLevelConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlBackLightLevelCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(636, "mi panel set BackLightlevel failed\n");
        goto EXIT;
    }
    _gstPanelDevCtx.stBackLightCfg.u16Duty = pstBackLightCfg->u16Duty;
    _gstPanelDevCtx.stBackLightCfg.u16Period = pstBackLightCfg->u16Period;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetBackLightLevel(MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlBackLightLevelConfig_t stMhalPnlBackLightLevelCfg;

    if (!MhalPnlGetBackLightLevelConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlBackLightLevelCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(654, "mi panel get BackLightlevel failed\n");
        goto EXIT;
    }
    pstBackLightCfg->u16Duty = stMhalPnlBackLightLevelCfg.u16Duty;
    pstBackLightCfg->u16Period = stMhalPnlBackLightLevelCfg.u16Period;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetSscConfig(MI_PANEL_SscConfig_t *pstSscCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlSscConfig_t stMhalPnlSscConfig;

    stMhalPnlSscConfig.bEn = pstSscCfg->bEn;
    stMhalPnlSscConfig.u16Step = pstSscCfg->u16Step;
    stMhalPnlSscConfig.u16Span = pstSscCfg->u16Span;
    if (!MhalPnlSetSscConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlSscConfig))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(675, "mi panel set sscconfig failed\n");
        goto EXIT;
    }
    memcpy(&_gstPanelDevCtx.stSscCfg, pstSscCfg, sizeof(MI_PANEL_SscConfig_t));
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetMipiDsiConfig(MI_PANEL_MipiDsiConfig_t *pstMipiDsiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8CmdBuf = NULL;
    MI_BOOL bSet;
    MhalPnlMipiDsiConfig_t stMhalPnlMipiDsiCfg;

    memset(&stMhalPnlMipiDsiCfg, 0, sizeof(MhalPnlMipiDsiConfig_t));
    stMhalPnlMipiDsiCfg.u8HsTrail = pstMipiDsiCfg->u8HsTrail;
    stMhalPnlMipiDsiCfg.u8HsPrpr = pstMipiDsiCfg->u8HsPrpr;
    stMhalPnlMipiDsiCfg.u8HsZero = pstMipiDsiCfg->u8HsZero;
    stMhalPnlMipiDsiCfg.u8ClkHsPrpr = pstMipiDsiCfg->u8ClkHsPrpr;
    stMhalPnlMipiDsiCfg.u8ClkHsExit = pstMipiDsiCfg->u8ClkHsExit;
    stMhalPnlMipiDsiCfg.u8ClkTrail = pstMipiDsiCfg->u8ClkTrail;
    stMhalPnlMipiDsiCfg.u8ClkZero = pstMipiDsiCfg->u8ClkZero;
    stMhalPnlMipiDsiCfg.u8ClkHsPost = pstMipiDsiCfg->u8ClkHsPost;
    stMhalPnlMipiDsiCfg.u8DaHsExit = pstMipiDsiCfg->u8DaHsExit;
    stMhalPnlMipiDsiCfg.u8ContDet = pstMipiDsiCfg->u8ContDet;
    stMhalPnlMipiDsiCfg.u8Lpx = pstMipiDsiCfg->u8Lpx;
    stMhalPnlMipiDsiCfg.u8TaGet = pstMipiDsiCfg->u8TaGet;
    stMhalPnlMipiDsiCfg.u8TaSure = pstMipiDsiCfg->u8TaSure;
    stMhalPnlMipiDsiCfg.u8TaGo = pstMipiDsiCfg->u8TaGo;
    stMhalPnlMipiDsiCfg.u16Hactive = pstMipiDsiCfg->u16Hactive;
    stMhalPnlMipiDsiCfg.u16Hpw = pstMipiDsiCfg->u16Hpw;
    stMhalPnlMipiDsiCfg.u16Hbp = pstMipiDsiCfg->u16Hbp;
    stMhalPnlMipiDsiCfg.u16Hfp = pstMipiDsiCfg->u16Hfp;
    stMhalPnlMipiDsiCfg.u16Vactive = pstMipiDsiCfg->u16Vactive;
    stMhalPnlMipiDsiCfg.u16Vpw = pstMipiDsiCfg->u16Vpw;
    stMhalPnlMipiDsiCfg.u16Vbp = pstMipiDsiCfg->u16Vbp;
    stMhalPnlMipiDsiCfg.u16Vfp = pstMipiDsiCfg->u16Vfp;
    stMhalPnlMipiDsiCfg.u16Bllp = pstMipiDsiCfg->u16Bllp;
    stMhalPnlMipiDsiCfg.u16Fps = pstMipiDsiCfg->u16Fps;
    stMhalPnlMipiDsiCfg.enLaneNum = pstMipiDsiCfg->enLaneNum == E_MI_PNL_MIPI_DSI_LANE_NONE ? E_MHAL_PNL_MIPI_DSI_LANE_NONE : pstMipiDsiCfg->enLaneNum == E_MI_PNL_MIPI_DSI_LANE_1 ? E_MHAL_PNL_MIPI_DSI_LANE_1 : pstMipiDsiCfg->enLaneNum == E_MI_PNL_MIPI_DSI_LANE_2 ? E_MHAL_PNL_MIPI_DSI_LANE_2 : pstMipiDsiCfg->enLaneNum == E_MI_PNL_MIPI_DSI_LANE_3 ? E_MHAL_PNL_MIPI_DSI_LANE_3 : E_MHAL_PNL_MIPI_DSI_LANE_4;
    stMhalPnlMipiDsiCfg.enFormat = pstMipiDsiCfg->enformat == E_MI_PNL_MIPI_DSI_RGB565 ? E_MHAL_PNL_MIPI_DSI_RGB565 : pstMipiDsiCfg->enformat == E_MI_PNL_MIPI_DSI_RGB666 ? E_MHAL_PNL_MIPI_DSI_RGB666 : pstMipiDsiCfg->enformat == E_MI_PNL_MIPI_DSI_LOOSELY_RGB666 ? E_MHAL_PNL_MIPI_DSI_LOOSELY_RGB666 : E_MHAL_PNL_MIPI_DSI_RGB888;
    stMhalPnlMipiDsiCfg.enCtrl = pstMipiDsiCfg->enCtrl == E_MI_PNL_MIPI_DSI_CMD_MODE ? E_MHAL_PNL_MIPI_DSI_CMD_MODE : pstMipiDsiCfg->enCtrl == E_MI_PNL_MIPI_DSI_SYNC_PULSE ? E_MHAL_PNL_MIPI_DSI_SYNC_PULSE : pstMipiDsiCfg->enCtrl == E_MI_PNL_MIPI_DSI_SYNC_EVENT ? E_MHAL_PNL_MIPI_DSI_SYNC_EVENT : E_MHAL_PNL_MIPI_DSI_BURST_MODE;
    /* The HAL keeps the pointer, and _MI_PANEL_IMPL_CmdSetMipiDsiCfg uses it again. */
    pu8CmdBuf = memdup_user(pstMipiDsiCfg->pu8CmdBuf, pstMipiDsiCfg->u32CmdBufSize);
    if (!IS_ERR(pu8CmdBuf))
    {
        stMhalPnlMipiDsiCfg.pu8CmdBuf = pu8CmdBuf;
        stMhalPnlMipiDsiCfg.u32CmdBufSize = pstMipiDsiCfg->u32CmdBufSize;
    }
    else
    {
        DBG_ERR(736, "copy cmdbuff from user failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    stMhalPnlMipiDsiCfg.u8SyncCalibrate = pstMipiDsiCfg->u8SyncCalibrate;
    stMhalPnlMipiDsiCfg.u16VirHsyncSt = pstMipiDsiCfg->u16VirHsyncSt;
    stMhalPnlMipiDsiCfg.u16VirHsyncEnd = pstMipiDsiCfg->u16VirHsyncEnd;
    stMhalPnlMipiDsiCfg.u16VsyncRef = pstMipiDsiCfg->u16VsyncRef;
    stMhalPnlMipiDsiCfg.u16DataClkSkew = pstMipiDsiCfg->u16DataClkSkew;
    stMhalPnlMipiDsiCfg.u8PolCh0 = pstMipiDsiCfg->u8PolCh0;
    stMhalPnlMipiDsiCfg.u8PolCh1 = pstMipiDsiCfg->u8PolCh1;
    stMhalPnlMipiDsiCfg.u8PolCh2 = pstMipiDsiCfg->u8PolCh2;
    stMhalPnlMipiDsiCfg.u8PolCh3 = pstMipiDsiCfg->u8PolCh3;
    stMhalPnlMipiDsiCfg.u8PolCh4 = pstMipiDsiCfg->u8PolCh4;
    stMhalPnlMipiDsiCfg.enPacketType = pstMipiDsiCfg->ePacketType == E_MI_PNL_MIPI_DSI_PACKET_TYPE_GENERIC ? E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_GENERIC : E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_DCS;
    bSet = MhalPnlSetMipiDsiConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlMipiDsiCfg);
    if (_pstInstance)
    {
        kfree(_pstInstance->pu8MipiDsiCmdBuf);
        _pstInstance->pu8MipiDsiCmdBuf = pu8CmdBuf;
    }
    else
        kfree(pu8CmdBuf);
    if (!bSet)
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(757, "mi panel set mipi dsi failed\n");
        goto EXIT;
    }
    memcpy(&_gstPanelDevCtx.stMipiDsiCfg, pstMipiDsiCfg, sizeof(MI_PANEL_MipiDsiConfig_t));
    _gstPanelDevCtx.bSetMipiDsiCfg = TRUE;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetTimingConfig(MI_PANEL_TimingConfig_t *pstTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlTimingConfig_t stMhalPnlTimingCfg;

    stMhalPnlTimingCfg.u16HSyncWidth = pstTimingCfg->u16HSyncWidth;
    stMhalPnlTimingCfg.u16HSyncBackPorch = pstTimingCfg->u16HSyncBackPorch;
    stMhalPnlTimingCfg.u16HSyncFrontPorch = pstTimingCfg->u16HSyncFrontPorch;
    stMhalPnlTimingCfg.u16VSyncWidth = pstTimingCfg->u16VSyncWidth;
    stMhalPnlTimingCfg.u16VSyncBackPorch = pstTimingCfg->u16VSyncBackPorch;
    stMhalPnlTimingCfg.u16VSyncFrontPorch = pstTimingCfg->u16VSyncFrontPorch;
    stMhalPnlTimingCfg.u16HStart = pstTimingCfg->u16HStart;
    stMhalPnlTimingCfg.u16VStart = pstTimingCfg->u16VStart;
    stMhalPnlTimingCfg.u16HActive = pstTimingCfg->u16Width;
    stMhalPnlTimingCfg.u16VActive = pstTimingCfg->u16Height;
    stMhalPnlTimingCfg.u16HTotal = pstTimingCfg->u16HTotal;
    stMhalPnlTimingCfg.u16VTotal = pstTimingCfg->u16VTotal;
    stMhalPnlTimingCfg.u16Dclk = pstTimingCfg->u16Dclk;
    if (!MhalPnlSetTimingConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlTimingCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(790, "mi panel settimingconfig failed\n");
        goto EXIT;
    }
    _gstPanelDevCtx.bSetTimingCfg = TRUE;
    memcpy(&_gstPanelDevCtx.stTimingCfg, pstTimingCfg, sizeof(MI_PANEL_TimingConfig_t));
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetDrvCurrentConfig(MI_PANEL_DrvCurrentConfig_t *pstDrvCurrentCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlDrvCurrentConfig_t stMhalPnlDrvCurrentCfg;

    stMhalPnlDrvCurrentCfg.u16Val = pstDrvCurrentCfg->u16DrvCurrent;
    if (!MhalPnlSetDrvCurrentConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlDrvCurrentCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(809, "mi panel setdrvcurrentconfig failed\n");
        goto EXIT;
    }
    _gstPanelDevCtx.stDrvCurrentCfg.u16DrvCurrent = pstDrvCurrentCfg->u16DrvCurrent;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetOutputPattern(MI_PANEL_TestPatternConfig_t *pstTestPatternCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlTestPatternConfig_t stMhalTestPatternCfg;

    stMhalTestPatternCfg.bEn = pstTestPatternCfg->bEn;
    stMhalTestPatternCfg.u16R = pstTestPatternCfg->u16R;
    stMhalTestPatternCfg.u16G = pstTestPatternCfg->u16G;
    stMhalTestPatternCfg.u16B = pstTestPatternCfg->u16B;
    if (!MhalPnlSetTestPatternConfig(_gstPanelDevCtx.pHalCtx, &stMhalTestPatternCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(830, "mi panel setoutputpattern failed\n");
        goto EXIT;
    }
    memcpy(&_gstPanelDevCtx.stTestPatternCfg, pstTestPatternCfg, sizeof(MI_PANEL_TestPatternConfig_t));
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetPanelParam(MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlParamConfig_t stMhalPnlParamCfg;

    stMhalPnlParamCfg.pPanelName = pstParamCfg->pPanelName;
    stMhalPnlParamCfg.u8Dither = pstParamCfg->u8Dither;
    stMhalPnlParamCfg.eLinkType = pstParamCfg->eLinkType == E_MI_PNL_LINK_TTL ? E_MHAL_PNL_LINK_TTL : pstParamCfg->eLinkType == E_MI_PNL_LINK_LVDS ? E_MHAL_PNL_LINK_LVDS : pstParamCfg->eLinkType == E_MI_PNL_LINK_RSDS ? E_MHAL_PNL_LINK_RSDS : pstParamCfg->eLinkType == E_MI_PNL_LINK_MINILVDS ? E_MHAL_PNL_LINK_MINILVDS : pstParamCfg->eLinkType == E_MI_PNL_LINK_ANALOG_MINILVDS ? E_MHAL_PNL_LINK_ANALOG_MINILVDS : pstParamCfg->eLinkType == E_MI_PNL_LINK_DIGITAL_MINILVDS ? E_MHAL_PNL_LINK_DIGITAL_MINILVDS : pstParamCfg->eLinkType == E_MI_PNL_LINK_MFC ? E_MHAL_PNL_LINK_MFC : pstParamCfg->eLinkType == E_MI_PNL_LINK_DAC_I ? E_MHAL_PNL_LINK_DAC_I : pstParamCfg->eLinkType == E_MI_PNL_LINK_DAC_P ? E_MHAL_PNL_LINK_DAC_P : pstParamCfg->eLinkType == E_MI_PNL_LINK_PDPLVDS ? E_MHAL_PNL_LINK_PDPLVDS : pstParamCfg->eLinkType == E_MI_PNL_LINK_EXT ? E_MHAL_PNL_LINK_EXT : E_MHAL_PNL_LINK_MIPI_DSI;
    stMhalPnlParamCfg.u8DualPort = pstParamCfg->u8DualPort;
    stMhalPnlParamCfg.u8SwapPort = pstParamCfg->u8SwapPort;
    stMhalPnlParamCfg.u8SwapOdd_ML = pstParamCfg->u8SwapOdd_ML;
    stMhalPnlParamCfg.u8SwapEven_ML = pstParamCfg->u8SwapEven_ML;
    stMhalPnlParamCfg.u8SwapOdd_RB = pstParamCfg->u8SwapOdd_RB;
    stMhalPnlParamCfg.u8SwapEven_RB = pstParamCfg->u8SwapEven_RB;
    stMhalPnlParamCfg.u8SwapLVDS_POL = pstParamCfg->u8SwapLVDS_POL;
    stMhalPnlParamCfg.u8SwapLVDS_CH = pstParamCfg->u8SwapLVDS_CH;
    stMhalPnlParamCfg.u8PDP10BIT = pstParamCfg->u8PDP10BIT;
    stMhalPnlParamCfg.u8LVDS_TI_MODE = pstParamCfg->u8LVDS_TI_MODE;
    stMhalPnlParamCfg.u8DCLKDelay = pstParamCfg->u8DCLKDelay;
    stMhalPnlParamCfg.u8InvDCLK = pstParamCfg->u8InvDCLK;
    stMhalPnlParamCfg.u8InvDE = pstParamCfg->u8InvDE;
    stMhalPnlParamCfg.u8InvHSync = pstParamCfg->u8InvHSync;
    stMhalPnlParamCfg.u8InvVSync = pstParamCfg->u8InvVSync;
    stMhalPnlParamCfg.u8DCKLCurrent = pstParamCfg->u8DCKLCurrent;
    stMhalPnlParamCfg.u8DECurrent = pstParamCfg->u8DECurrent;
    stMhalPnlParamCfg.u8ODDDataCurrent = pstParamCfg->u8ODDDataCurrent;
    stMhalPnlParamCfg.u8EvenDataCurrent = pstParamCfg->u8EvenDataCurrent;
    stMhalPnlParamCfg.u16OnTiming1 = pstParamCfg->u16OnTiming1;
    stMhalPnlParamCfg.u16OnTiming2 = pstParamCfg->u16OnTiming2;
    stMhalPnlParamCfg.u16OffTiming1 = pstParamCfg->u16OffTiming1;
    stMhalPnlParamCfg.u16OffTiming2 = pstParamCfg->u16OffTiming2;
    stMhalPnlParamCfg.u16HSyncWidth = pstParamCfg->u16HSyncWidth;
    stMhalPnlParamCfg.u16HSyncBackPorch = pstParamCfg->u16HSyncBackPorch;
    stMhalPnlParamCfg.u16VSyncWidth = pstParamCfg->u16VSyncWidth;
    stMhalPnlParamCfg.u16VSyncBackPorch = pstParamCfg->u16VSyncBackPorch;
    stMhalPnlParamCfg.u16HStart = pstParamCfg->u16HStart;
    stMhalPnlParamCfg.u16VStart = pstParamCfg->u16VStart;
    stMhalPnlParamCfg.u16Width = pstParamCfg->u16Width;
    stMhalPnlParamCfg.u16Height = pstParamCfg->u16Height;
    stMhalPnlParamCfg.u16MaxHTotal = pstParamCfg->u16MaxHTotal;
    stMhalPnlParamCfg.u16HTotal = pstParamCfg->u16HTotal;
    stMhalPnlParamCfg.u16MinHTotal = pstParamCfg->u16MinHTotal;
    stMhalPnlParamCfg.u16MaxVTotal = pstParamCfg->u16MaxVTotal;
    stMhalPnlParamCfg.u16VTotal = pstParamCfg->u16VTotal;
    stMhalPnlParamCfg.u16MinVTotal = pstParamCfg->u16MinVTotal;
    stMhalPnlParamCfg.u16MaxDCLK = pstParamCfg->u16MaxDCLK;
    stMhalPnlParamCfg.u16DCLK = pstParamCfg->u16DCLK;
    stMhalPnlParamCfg.u16MinDCLK = pstParamCfg->u16MinDCLK;
    stMhalPnlParamCfg.u16SpreadSpectrumStep = pstParamCfg->u16SpreadSpectrumStep;
    stMhalPnlParamCfg.u16SpreadSpectrumSpan = pstParamCfg->u16SpreadSpectrumSpan;
    stMhalPnlParamCfg.u8PwmPeriodL = pstParamCfg->u8PwmPeriodL;
    stMhalPnlParamCfg.u8PwmPeriodH = pstParamCfg->u8PwmPeriodH;
    stMhalPnlParamCfg.u8PwmDuty = pstParamCfg->u8PwmDuty;
    stMhalPnlParamCfg.u8DeinterMode = pstParamCfg->u8DeinterMode;
    stMhalPnlParamCfg.ePanelAspectRatio = pstParamCfg->ePanelAspectRatio == E_MI_PNL_ASPECT_RATIO_4_3 ? E_MHAL_PNL_ASPECT_RATIO_4_3 : pstParamCfg->ePanelAspectRatio == E_MI_PNL_ASPECT_RATIO_WIDE ? E_MHAL_PNL_ASPECT_RATIO_WIDE : E_MHAL_PNL_ASPECT_RATIO_OTHER;
    stMhalPnlParamCfg.u16LVDSTxSwapValue = pstParamCfg->u16LVDSTxSwapValue;
    stMhalPnlParamCfg.eTiBitMode = pstParamCfg->eTiBitMode == E_MI_PNL_TI_10BIT_MODE ? E_MHAL_PNL_TI_10BIT_MODE : pstParamCfg->eTiBitMode == E_MI_PNL_TI_8BIT_MODE ? E_MHAL_PNL_TI_8BIT_MODE : E_MHAL_PNL_TI_6BIT_MODE;
    stMhalPnlParamCfg.eOutputFormatBitMode = pstParamCfg->eOutputFormatBitMode == E_MI_PNL_OUTPUT_10BIT_MODE ? E_MHAL_PNL_OUTPUT_10BIT_MODE : pstParamCfg->eOutputFormatBitMode == E_MI_PNL_OUTPUT_6BIT_MODE ? E_MHAL_PNL_OUTPUT_6BIT_MODE : pstParamCfg->eOutputFormatBitMode == E_MI_PNL_OUTPUT_565BIT_MODE ? E_MHAL_PNL_OUTPUT_565BIT_MODE : E_MHAL_PNL_OUTPUT_8BIT_MODE;
    stMhalPnlParamCfg.u8SwapOdd_RG = pstParamCfg->u8SwapOdd_RG;
    stMhalPnlParamCfg.u8SwapEven_RG = pstParamCfg->u8SwapEven_RG;
    stMhalPnlParamCfg.u8SwapOdd_GB = pstParamCfg->u8SwapOdd_GB;
    stMhalPnlParamCfg.u8SwapEven_GB = pstParamCfg->u8SwapEven_GB;
    stMhalPnlParamCfg.u8DoubleClk = pstParamCfg->u8DoubleClk;
    stMhalPnlParamCfg.u32MaxSET = pstParamCfg->u32MaxSET;
    stMhalPnlParamCfg.u32MinSET = pstParamCfg->u32MinSET;
    stMhalPnlParamCfg.eOutTimingMode = pstParamCfg->eOutTimingMode == E_MI_PNL_CHG_DCLK ? E_MHAL_PNL_CHG_DCLK : pstParamCfg->eOutTimingMode == E_MI_PNL_CHG_HTOTAL ? E_MHAL_PNL_CHG_HTOTAL : E_MHAL_PNL_CHG_VTOTAL;
    stMhalPnlParamCfg.u8NoiseDith = pstParamCfg->u8NoiseDith;
    stMhalPnlParamCfg.eCh0 = pstParamCfg->eCh0;
    stMhalPnlParamCfg.eCh1 = pstParamCfg->eCh1;
    stMhalPnlParamCfg.eCh2 = pstParamCfg->eCh2;
    stMhalPnlParamCfg.eCh3 = pstParamCfg->eCh3;
    stMhalPnlParamCfg.eCh4 = pstParamCfg->eCh4;
    if (!MhalPnlSetParamConfig(_gstPanelDevCtx.pHalCtx, &stMhalPnlParamCfg))
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(934, "mi panel set panel param failed\n");
        goto EXIT;
    }
    memcpy(&_gstPanelDevCtx.stParamCfg, pstParamCfg, sizeof(MI_PANEL_ParamConfig_t));
    if (pstParamCfg->u16SpreadSpectrumStep || pstParamCfg->u16SpreadSpectrumSpan)
    {
        _gstPanelDevCtx.stSscCfg.bEn = TRUE;
        _gstPanelDevCtx.stSscCfg.u16Step = pstParamCfg->u16SpreadSpectrumStep;
        _gstPanelDevCtx.stSscCfg.u16Span = pstParamCfg->u16SpreadSpectrumSpan;
    }
    DBG_INFO(946, "set panel param success\n");
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetPanelParam(MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_ParamConfig_t *pgstParamCfg = &_gstPanelDevCtx.stParamCfg;

    memcpy((char *)pstParamCfg->pPanelName, pgstParamCfg->pPanelName, sizeof(pstParamCfg->pPanelName));
    pstParamCfg->u8Dither = pgstParamCfg->u8Dither;
    pstParamCfg->eLinkType = pgstParamCfg->eLinkType;
    pstParamCfg->u8DualPort = pgstParamCfg->u8DualPort;
    pstParamCfg->u8SwapPort = pgstParamCfg->u8SwapPort;
    pstParamCfg->u8SwapOdd_ML = pgstParamCfg->u8SwapOdd_ML;
    pstParamCfg->u8SwapEven_ML = pgstParamCfg->u8SwapEven_ML;
    pstParamCfg->u8SwapOdd_RB = pgstParamCfg->u8SwapOdd_RB;
    pstParamCfg->u8SwapEven_RB = pgstParamCfg->u8SwapEven_RB;
    pstParamCfg->u8SwapLVDS_POL = pgstParamCfg->u8SwapLVDS_POL;
    pstParamCfg->u8SwapLVDS_CH = pgstParamCfg->u8SwapLVDS_CH;
    pstParamCfg->u8PDP10BIT = pgstParamCfg->u8PDP10BIT;
    pstParamCfg->u8LVDS_TI_MODE = pgstParamCfg->u8LVDS_TI_MODE;
    pstParamCfg->u8DCLKDelay = pgstParamCfg->u8DCLKDelay;
    pstParamCfg->u8InvDCLK = pgstParamCfg->u8InvDCLK;
    pstParamCfg->u8InvDE = pgstParamCfg->u8InvDE;
    pstParamCfg->u8InvHSync = pgstParamCfg->u8InvHSync;
    pstParamCfg->u8InvVSync = pgstParamCfg->u8InvVSync;
    pstParamCfg->u8DCKLCurrent = pgstParamCfg->u8DCKLCurrent;
    pstParamCfg->u8DECurrent = pgstParamCfg->u8DECurrent;
    pstParamCfg->u8ODDDataCurrent = pgstParamCfg->u8ODDDataCurrent;
    pstParamCfg->u8EvenDataCurrent = pgstParamCfg->u8EvenDataCurrent;
    pstParamCfg->u16OnTiming1 = pgstParamCfg->u16OnTiming1;
    pstParamCfg->u16OnTiming2 = pgstParamCfg->u16OnTiming2;
    pstParamCfg->u16OffTiming1 = pgstParamCfg->u16OffTiming1;
    pstParamCfg->u16OffTiming2 = pgstParamCfg->u16OffTiming2;
    pstParamCfg->u16HSyncWidth = pgstParamCfg->u16HSyncWidth;
    pstParamCfg->u16HSyncBackPorch = pgstParamCfg->u16HSyncBackPorch;
    pstParamCfg->u16VSyncWidth = pgstParamCfg->u16VSyncWidth;
    pstParamCfg->u16VSyncBackPorch = pgstParamCfg->u16VSyncBackPorch;
    pstParamCfg->u16HStart = pgstParamCfg->u16HStart;
    pstParamCfg->u16VStart = pgstParamCfg->u16VStart;
    pstParamCfg->u16Width = pgstParamCfg->u16Width;
    pstParamCfg->u16Height = pgstParamCfg->u16Height;
    pstParamCfg->u16MaxHTotal = pgstParamCfg->u16MaxHTotal;
    pstParamCfg->u16HTotal = pgstParamCfg->u16HTotal;
    pstParamCfg->u16MinHTotal = pgstParamCfg->u16MinHTotal;
    pstParamCfg->u16MaxVTotal = pgstParamCfg->u16MaxVTotal;
    pstParamCfg->u16VTotal = pgstParamCfg->u16VTotal;
    pstParamCfg->u16MinVTotal = pgstParamCfg->u16MinVTotal;
    pstParamCfg->u16MaxDCLK = pgstParamCfg->u16MaxDCLK;
    pstParamCfg->u16DCLK = pgstParamCfg->u16DCLK;
    pstParamCfg->u16MinDCLK = pgstParamCfg->u16MinDCLK;
    pstParamCfg->u16SpreadSpectrumStep = pgstParamCfg->u16SpreadSpectrumStep;
    pstParamCfg->u16SpreadSpectrumSpan = pgstParamCfg->u16SpreadSpectrumSpan;
    pstParamCfg->u8DeinterMode = pgstParamCfg->u8DeinterMode;
    pstParamCfg->ePanelAspectRatio = pgstParamCfg->ePanelAspectRatio;
    pstParamCfg->u16LVDSTxSwapValue = pgstParamCfg->u16LVDSTxSwapValue;
    pstParamCfg->eTiBitMode = pgstParamCfg->eTiBitMode;
    pstParamCfg->eOutputFormatBitMode = pgstParamCfg->eOutputFormatBitMode;
    pstParamCfg->u8SwapOdd_RG = pgstParamCfg->u8SwapOdd_RG;
    pstParamCfg->u8SwapEven_RG = pgstParamCfg->u8SwapEven_RG;
    pstParamCfg->u8SwapOdd_GB = pgstParamCfg->u8SwapOdd_GB;
    pstParamCfg->u8SwapEven_GB = pgstParamCfg->u8SwapEven_GB;
    pstParamCfg->u8DoubleClk = pgstParamCfg->u8DoubleClk;
    pstParamCfg->u32MaxSET = pgstParamCfg->u32MaxSET;
    pstParamCfg->u32MinSET = pgstParamCfg->u32MinSET;
    pstParamCfg->eOutTimingMode = pgstParamCfg->eOutTimingMode;
    pstParamCfg->u8NoiseDith = pgstParamCfg->u8NoiseDith;
    pstParamCfg->eCh0 = pgstParamCfg->eCh0;
    pstParamCfg->eCh1 = pgstParamCfg->eCh1;
    pstParamCfg->eCh2 = pgstParamCfg->eCh2;
    pstParamCfg->eCh3 = pgstParamCfg->eCh3;
    pstParamCfg->eCh4 = pgstParamCfg->eCh4;
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetTimingConfig(MI_PANEL_TimingConfig_t *pstTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlTimingConfig_t stMhalTimingCfg;

    if (!MhalPnlGetTimingConfig(_gstPanelDevCtx.pHalCtx, &stMhalTimingCfg))
    {
        DBG_ERR(1034, "mi panel Get timing config failed\n");
        goto EXIT;
    }
    pstTimingCfg->u16HSyncWidth = stMhalTimingCfg.u16HSyncWidth;
    pstTimingCfg->u16HSyncBackPorch = stMhalTimingCfg.u16HSyncBackPorch;
    pstTimingCfg->u16HSyncFrontPorch = stMhalTimingCfg.u16HSyncFrontPorch;
    pstTimingCfg->u16VSyncWidth = stMhalTimingCfg.u16VSyncWidth;
    pstTimingCfg->u16VSyncBackPorch = stMhalTimingCfg.u16VSyncBackPorch;
    pstTimingCfg->u16VSyncFrontPorch = stMhalTimingCfg.u16VSyncFrontPorch;
    pstTimingCfg->u16HStart = stMhalTimingCfg.u16HStart;
    pstTimingCfg->u16VStart = stMhalTimingCfg.u16VStart;
    pstTimingCfg->u16Height = stMhalTimingCfg.u16HActive;
    pstTimingCfg->u16Width = stMhalTimingCfg.u16VActive;
    pstTimingCfg->u16HTotal = stMhalTimingCfg.u16HTotal;
    pstTimingCfg->u16VTotal = stMhalTimingCfg.u16VTotal;
    pstTimingCfg->u16Dclk = stMhalTimingCfg.u16Dclk;
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetGpioStatus(MI_U16 u16GpioNum, MI_BOOL bValue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_GpioStatus_t *pstGpioStatus;

    pstGpioStatus = idr_find(&gpio_idr, u16GpioNum);
    if (pstGpioStatus && pstGpioStatus->u16GpioNum == u16GpioNum)
    {
        if (pstGpioStatus->eGpioDirection == E_MI_PNL_GPIO_OUT)
        {
            gpio_set_value(u16GpioNum, bValue);
            pstGpioStatus->bValue = bValue;
        }
        else
        {
            gpio_direction_output(u16GpioNum, 1);
            gpio_set_value(u16GpioNum, bValue);
            pstGpioStatus->bValue = bValue;
        }
    }
    else
    {
        DBG_ERR(1078, "gpio:%d is not requested\n", u16GpioNum);
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetCmd(MI_U32 value, MI_U8 u8Bits)
{
    MI_S32 s32Ret = MI_SUCCESS;
    unsigned int i;
    MI_U16 u16GpioCS = _gstPanelDevCtx.stGpioCfg.u16GpioCS;
    MI_U16 u16GpioSDO = _gstPanelDevCtx.stGpioCfg.u16GpioSDO;
    MI_U16 u16GpioSCL = _gstPanelDevCtx.stGpioCfg.u16GpioSCL;
    MI_PANEL_GpioStatus_t *pstGpioStatus;

    pstGpioStatus = idr_find(&gpio_idr, u16GpioCS);
    if (!pstGpioStatus)
    {
        DBG_ERR(1104, "idr_find gpio:%d falied\n", u16GpioCS);
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    pstGpioStatus = idr_find(&gpio_idr, u16GpioSDO);
    if (!pstGpioStatus)
    {
        DBG_ERR(1111, "idr_find gpio:%d falied\n", u16GpioSDO);
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    pstGpioStatus = idr_find(&gpio_idr, u16GpioSCL);
    if (!pstGpioStatus)
    {
        DBG_ERR(1118, "idr_find gpio:%d falied\n", u16GpioSCL);
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    for (i = 0; i < u8Bits; i++)
    {
        gpio_set_value(u16GpioSCL, 0);
        udelay(1);
        if (value & (1 << (u8Bits - 1)))
            gpio_set_value(u16GpioSDO, 1);
        else
            gpio_set_value(u16GpioSDO, 0);
        value <<= 1;
        udelay(1);
        gpio_set_value(u16GpioSCL, 1);
        udelay(1);
    }
    gpio_set_value(u16GpioSDO, 1);
    udelay(1);
    gpio_set_value(u16GpioSCL, 1);
    udelay(1);
EXIT:
    return s32Ret;
}

#define PANEL_GPIO_SETUP(u16Pin, line1, line2, line3, szFail)                                            \
    do                                                                                                   \
    {                                                                                                    \
        if (u16Pin < MI_PANEL_MAX_GPIO_NUM)                                                              \
        {                                                                                                \
            if (gpio_request(u16Pin, label) < 0)                                                         \
            {                                                                                            \
                DBG_ERR(line1, "gpio:%d request falied\n", u16Pin);                                      \
                s32Ret = E_MI_ERR_FAILED;                                                                \
                goto EXIT;                                                                               \
            }                                                                                            \
            if (gpio_direction_output(u16Pin, 1) < 0)                                                    \
            {                                                                                            \
                DBG_ERR(line2, "gpio:%d set direction " szFail "\n", u16Pin);                            \
                s32Ret = E_MI_ERR_FAILED;                                                                \
                goto EXIT;                                                                               \
            }                                                                                            \
            gpio_set_value(u16Pin, 1);                                                                   \
            pstGpioStatus = kmalloc(sizeof(MI_PANEL_GpioStatus_t), GFP_KERNEL);                          \
            pstGpioStatus->u16GpioNum = u16Pin;                                                          \
            pstGpioStatus->eGpioDirection = E_MI_PNL_GPIO_OUT;                                           \
            pstGpioStatus->bValue = TRUE;                                                                \
            if (idr_alloc(&gpio_idr, pstGpioStatus, u16Pin, u16Pin + 1, GFP_KERNEL) < 0)                 \
            {                                                                                            \
                DBG_ERR(line3, "idr_alloc failed\n");                                                    \
                s32Ret = E_MI_ERR_FAILED;                                                                \
                goto EXIT;                                                                               \
            }                                                                                            \
        }                                                                                                \
    } while (0)

MI_S32 MI_PANEL_IMPL_GPIO_Init(MI_PANEL_GpioConfig_t *pstGpioCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 label[20] = "PANEL";
    MI_PANEL_GpioStatus_t *pstGpioStatus;

    printk(KERN_DEBUG "[%s][%d]bl:%d rst:%d scl:%d sdo:%d cs:%d en:%d\n", __FUNCTION__, 1152, pstGpioCfg->u16GpioBL, pstGpioCfg->u16GpioRST, pstGpioCfg->u16GpioSCL, pstGpioCfg->u16GpioSDO, pstGpioCfg->u16GpioCS, pstGpioCfg->u16GpioEN);
    PANEL_GPIO_SETUP(pstGpioCfg->u16GpioBL, 1160, 1166, 1178, "falied");
    PANEL_GPIO_SETUP(pstGpioCfg->u16GpioRST, 1187, 1193, 1205, "falied");
    PANEL_GPIO_SETUP(pstGpioCfg->u16GpioSCL, 1214, 1220, 1232, "falied");
    PANEL_GPIO_SETUP(pstGpioCfg->u16GpioSDO, 1241, 1247, 1259, "falied");
    PANEL_GPIO_SETUP(pstGpioCfg->u16GpioCS, 1268, 1274, 1286, "falied");
    PANEL_GPIO_SETUP(pstGpioCfg->u16GpioEN, 1295, 1301, 1313, "failed");
    memcpy(&_gstPanelDevCtx.stGpioCfg, pstGpioCfg, sizeof(MI_PANEL_GpioConfig_t));
    _gstPanelDevCtx.bSetGpioCfg = TRUE;
EXIT:
    return s32Ret;
}

/* Gives the pin to the PWM: the mode is the kernel's number of the pad function. */
MI_S32 MI_PANEL_IMPL_PwmInit(MI_U16 u16PwmPinIndex, MI_U16 u16PwmMode)
{
    if (u16PwmPinIndex > 0xFF)
        return E_MI_ERR_FAILED;
    return MDrv_GPIO_PadVal_Set(u16PwmPinIndex, u16PwmMode) ? E_MI_ERR_FAILED : MI_SUCCESS;
}
