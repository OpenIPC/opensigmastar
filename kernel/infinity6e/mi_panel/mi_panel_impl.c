#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_panel_datatype.h"
#include "mhal_pnl_datatype.h"
#include "mhal_pnl.h"
#include "mi_panel_datatype_internal.h"
#include "mi_panel_impl.h"

#define MI_PANEL_MAX_DEV_NUM 100

#define PANEL_INTF_CONVERT(line, eIn, type, X, Y, SPI)   \
    ({                                                   \
        type _eOut;                                      \
        switch (eIn)                                     \
        {                                                \
            case X##TTL:                                 \
                _eOut = Y##TTL;                          \
                break;                                   \
            case X##LVDS:                                \
                _eOut = Y##LVDS;                         \
                break;                                   \
            case X##MIPI_DSI:                            \
                _eOut = Y##MIPI_DSI;                     \
                break;                                   \
            case X##BT656:                               \
                _eOut = Y##BT656;                        \
                break;                                   \
            case X##TTL_SPI_IF:                          \
                _eOut = SPI;                             \
                break;                                   \
            default:                                     \
                DBG_ERR(line, "invalid intf:%d\n", eIn); \
                _eOut = Y##TTL;                          \
                break;                                   \
        }                                                \
        _eOut;                                           \
    })

#define PANEL_OUTFMT_CONVERT(line, eIn)                             \
    ({                                                              \
        MhalPnlOutputFormatBitMode_e _eOut;                         \
        switch (eIn)                                                \
        {                                                           \
            case E_MAPI_OUTPUT_10BIT_MODE:                          \
                _eOut = E_MHAL_PNL_OUTPUT_10BIT_MODE;               \
                break;                                              \
            case E_MAPI_OUTPUT_6BIT_MODE:                           \
                _eOut = E_MHAL_PNL_OUTPUT_6BIT_MODE;                \
                break;                                              \
            case E_MAPI_OUTPUT_8BIT_MODE:                           \
                _eOut = E_MHAL_PNL_OUTPUT_8BIT_MODE;                \
                break;                                              \
            case E_MAPI_OUTPUT_565BIT_MODE:                         \
                _eOut = E_MHAL_PNL_OUTPUT_565BIT_MODE;              \
                break;                                              \
            default:                                                \
                DBG_ERR(line, "invalid output bit mode:%d\n", eIn); \
                _eOut = E_MHAL_PNL_OUTPUT_8BIT_MODE;                \
                break;                                              \
        }                                                           \
        _eOut;                                                      \
    })

#define PANEL_LANE_CONVERT(line, eIn)                                 \
    ({                                                                \
        MhalPnlMipiDsiLaneMode_e _eOut;                               \
        switch (eIn)                                                  \
        {                                                             \
            case E_MAPI_MIPI_DSI_LANE_1:                              \
                _eOut = E_MHAL_PNL_MIPI_DSI_LANE_1;                   \
                break;                                                \
            case E_MAPI_MIPI_DSI_LANE_2:                              \
                _eOut = E_MHAL_PNL_MIPI_DSI_LANE_2;                   \
                break;                                                \
            case E_MAPI_MIPI_DSI_LANE_3:                              \
                _eOut = E_MHAL_PNL_MIPI_DSI_LANE_3;                   \
                break;                                                \
            case E_MAPI_MIPI_DSI_LANE_4:                              \
                _eOut = E_MHAL_PNL_MIPI_DSI_LANE_4;                   \
                break;                                                \
            default:                                                  \
                DBG_ERR(line, "invalid mipi dsi lane num:%d\n", eIn); \
                _eOut = E_MHAL_PNL_MIPI_DSI_LANE_1;                   \
                break;                                                \
        }                                                             \
        _eOut;                                                        \
    })

#define PANEL_PIXEL_CONVERT(line, eIn)                           \
    ({                                                           \
        MhalPnlMipiDsiFormat_e _eOut;                            \
        switch (eIn)                                             \
        {                                                        \
            case E_MAPI_MIPI_DSI_RGB565:                         \
                _eOut = E_MHAL_PNL_MIPI_DSI_RGB565;              \
                break;                                           \
            case E_MAPI_MIPI_DSI_RGB666:                         \
                _eOut = E_MHAL_PNL_MIPI_DSI_RGB666;              \
                break;                                           \
            case E_MAPI_MIPI_DSI_LOOSELY_RGB666:                 \
                _eOut = E_MHAL_PNL_MIPI_DSI_LOOSELY_RGB666;      \
                break;                                           \
            case E_MAPI_MIPI_DSI_RGB888:                         \
                _eOut = E_MHAL_PNL_MIPI_DSI_RGB888;              \
                break;                                           \
            default:                                             \
                DBG_ERR(line, "invalid pixel format:%d\n", eIn); \
                _eOut = E_MHAL_PNL_MIPI_DSI_RGB888;              \
                break;                                           \
        }                                                        \
        _eOut;                                                   \
    })

#define PANEL_CTRL_CONVERT(line, eIn)                                 \
    ({                                                                \
        MhalPnlMipiDsiCtrlMode_e _eOut;                               \
        switch (eIn)                                                  \
        {                                                             \
            case E_MAPI_MIPI_DSI_CMD_MODE:                            \
                _eOut = E_MHAL_PNL_MIPI_DSI_CMD_MODE;                 \
                break;                                                \
            case E_MAPI_MIPI_DSI_SYNC_PULSE:                          \
                _eOut = E_MHAL_PNL_MIPI_DSI_SYNC_PULSE;               \
                break;                                                \
            case E_MAPI_MIPI_DSI_SYNC_EVENT:                          \
                _eOut = E_MHAL_PNL_MIPI_DSI_SYNC_EVENT;               \
                break;                                                \
            case E_MAPI_MIPI_DSI_BURST_MODE:                          \
                _eOut = E_MHAL_PNL_MIPI_DSI_BURST_MODE;               \
                break;                                                \
            default:                                                  \
                DBG_ERR(line, "invalid mipi dsi ctl mode:%d\n", eIn); \
                _eOut = E_MHAL_PNL_MIPI_DSI_SYNC_PULSE;               \
                break;                                                \
        }                                                             \
        _eOut;                                                        \
    })

#define PANEL_PACKET_CONVERT(line, eIn)                                  \
    ({                                                                   \
        MhalPnlMipiDsiPacketType_e _eOut;                                \
        switch (eIn)                                                     \
        {                                                                \
            case E_MAPI_MIPI_DSI_PACKET_TYPE_DCS:                        \
                _eOut = E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_DCS;             \
                break;                                                   \
            case E_MAPI_MIPI_DSI_PACKET_TYPE_GENERIC:                    \
                _eOut = E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_GENERIC;         \
                break;                                                   \
            default:                                                     \
                DBG_ERR(line, "invalid mipi dsi packet type:%d\n", eIn); \
                _eOut = E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_DCS;             \
                break;                                                   \
        }                                                                \
        _eOut;                                                           \
    })

#define PANEL_DBG_INTF(u32Id)                            \
    ({                                                   \
        MI_PANEL_IntfType_e _eIntf;                      \
        switch (u32Id)                                   \
        {                                                \
            case 1:                                      \
                _eIntf = E_MI_PNL_INTF_MIPI_DSI;         \
                break;                                   \
            case 2:                                      \
                _eIntf = E_MI_PNL_INTF_TTL_SPI_IF;       \
                break;                                   \
            default:                                     \
                _eIntf = E_MI_PNL_INTF_TTL;              \
                break;                                   \
        }                                                \
        _eIntf;                                          \
    })

extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static MI_PANEL_ModRes_t _stModRes;

static inline MI_PANEL_DevContex_t *_MI_PANEL_GetDevCtx(MI_PANEL_IntfType_e eIntfType)
{
    MI_U8 u8DevIdx;

    for (u8DevIdx = 0; u8DevIdx < MI_PANEL_MAX_DEV_NUM; u8DevIdx++)
    {
        if (_stModRes.pastPanelDevCtx[u8DevIdx] && _stModRes.pastPanelDevCtx[u8DevIdx]->eIntfType == eIntfType)
            return _stModRes.pastPanelDevCtx[u8DevIdx];
    }
    return NULL;
}

static void _MI_PANEL_ConvertToHalPnlInfo(const PanelInfo_t *pstPanelInfo, MhalPnlUnifiedParamConfig_t *pstHalPnlParamCfg)
{
    pstHalPnlParamCfg->pPanelName = pstPanelInfo->pPanelName;
    pstHalPnlParamCfg->eLinkType = PANEL_INTF_CONVERT(71, pstPanelInfo->eIntfType, MhalPnlLinkType_e, E_MAPI_PNL_INTF_, E_MHAL_PNL_LINK_, E_MHAL_PNL_LINK_TTL_SPI_IF);
    if (pstPanelInfo->bTgnTimingFlag)
    {
        pstHalPnlParamCfg->u8TgnTimingFlag = pstPanelInfo->bTgnTimingFlag;
        pstHalPnlParamCfg->stTgnTimingInfo.u16HSyncWidth = pstPanelInfo->stTgnTimingCfg.wPanelHSyncWidth;
        pstHalPnlParamCfg->stTgnTimingInfo.u16HSyncBackPorch = pstPanelInfo->stTgnTimingCfg.wPanelHSyncBackPorch;
        pstHalPnlParamCfg->stTgnTimingInfo.u16VSyncWidth = pstPanelInfo->stTgnTimingCfg.wPanelVSyncWidth;
        pstHalPnlParamCfg->stTgnTimingInfo.u16VSyncBackPorch = pstPanelInfo->stTgnTimingCfg.wPanelVBackPorch;
        pstHalPnlParamCfg->stTgnTimingInfo.u16HStart = pstPanelInfo->stTgnTimingCfg.wPanelHStart;
        pstHalPnlParamCfg->stTgnTimingInfo.u16VStart = pstPanelInfo->stTgnTimingCfg.wPanelVStart;
        pstHalPnlParamCfg->stTgnTimingInfo.u16HActive = pstPanelInfo->stTgnTimingCfg.wPanelWidth;
        pstHalPnlParamCfg->stTgnTimingInfo.u16VActive = pstPanelInfo->stTgnTimingCfg.wPanelHeight;
        pstHalPnlParamCfg->stTgnTimingInfo.u16HTotal = pstPanelInfo->stTgnTimingCfg.wPanelHTotal;
        pstHalPnlParamCfg->stTgnTimingInfo.u16VTotal = pstPanelInfo->stTgnTimingCfg.wPanelVTotal;
        pstHalPnlParamCfg->stTgnTimingInfo.u32Dclk = pstPanelInfo->stTgnTimingCfg.wPanelDCLK;
    }
    if (pstPanelInfo->bTgnPolarityFlag)
    {
        pstHalPnlParamCfg->u8TgnPolarityFlag = pstPanelInfo->bTgnPolarityFlag;
        pstHalPnlParamCfg->stTgnPolarityInfo.u8InvDCLK = pstPanelInfo->stTgnPolarityCfg.bPanelInvDCLK;
        pstHalPnlParamCfg->stTgnPolarityInfo.u8InvDE = pstPanelInfo->stTgnPolarityCfg.bPanelInvDE;
        pstHalPnlParamCfg->stTgnPolarityInfo.u8InvHSync = pstPanelInfo->stTgnPolarityCfg.bPanelInvHSync;
        pstHalPnlParamCfg->stTgnPolarityInfo.u8InvVSync = pstPanelInfo->stTgnPolarityCfg.bPanelInvVSync;
    }
    if (pstPanelInfo->bTgnSscFlag)
    {
        pstHalPnlParamCfg->u8TgnSscFlag = pstPanelInfo->bTgnSscFlag;
        pstHalPnlParamCfg->stTgnSscInfo.u16SpreadSpectrumStep = pstPanelInfo->stTgnSscCfg.wSpreadSpectrumStep;
        pstHalPnlParamCfg->stTgnSscInfo.u16SpreadSpectrumSpan = pstPanelInfo->stTgnSscCfg.wSpreadSpectrumSpan;
    }
    if (pstPanelInfo->bTgnOutputBitMdFlag)
    {
        pstHalPnlParamCfg->u8TgnOutputBitMdFlag = pstPanelInfo->bTgnOutputBitMdFlag;
        pstHalPnlParamCfg->eOutputFormatBitMode = PANEL_OUTFMT_CONVERT(104, pstPanelInfo->eOutputFormatBitMode);
    }
    if (pstPanelInfo->bTgnFixedDclkFlag)
    {
        pstHalPnlParamCfg->u8TgnFixedDclkFlag = pstPanelInfo->bTgnFixedDclkFlag;
        pstHalPnlParamCfg->u32FDclk = pstPanelInfo->u32FDclk;
    }
    if (pstPanelInfo->bTgnPadMuxFlag)
    {
        pstHalPnlParamCfg->u8TgnPadMuxFlag = pstPanelInfo->bTgnPadMuxFlag;
        pstHalPnlParamCfg->u16PadMux = pstPanelInfo->u16PadMux;
    }
    if (pstPanelInfo->bTgnRgbSwapFlag)
    {
        pstHalPnlParamCfg->u8TgnRgbSwapFlag = pstPanelInfo->bTgnRgbSwapFlag;
        pstHalPnlParamCfg->stTgnRgbSwapInfo.u8SwapChnR = pstPanelInfo->stTgnRgbSwapCfg.ucPanelSwapChnR == 1 ? 1 : pstPanelInfo->stTgnRgbSwapCfg.ucPanelSwapChnR == 2 ? 2 : 3;
        pstHalPnlParamCfg->stTgnRgbSwapInfo.u8SwapChnG = pstPanelInfo->stTgnRgbSwapCfg.ucPanelSwapChnG == 1 ? 1 : pstPanelInfo->stTgnRgbSwapCfg.ucPanelSwapChnG == 3 ? 3 : 2;
        pstHalPnlParamCfg->stTgnRgbSwapInfo.u8SwapChnB = pstPanelInfo->stTgnRgbSwapCfg.ucPanelSwapChnB == 1 ? 1 : pstPanelInfo->stTgnRgbSwapCfg.ucPanelSwapChnB == 2 ? 2 : pstPanelInfo->stTgnRgbSwapCfg.ucPanelSwapChnB == 3 ? 3 : 1;
        pstHalPnlParamCfg->stTgnRgbSwapInfo.u8SwapRgbML = pstPanelInfo->stTgnRgbSwapCfg.ucPanelSwapRgbML;
    }
    if (pstPanelInfo->bMipiDsiFlag)
    {
        pstHalPnlParamCfg->u8MpdFlag = pstPanelInfo->bMipiDsiFlag;
        pstHalPnlParamCfg->stMpdInfo.u8HsTrail = pstPanelInfo->stMipiDsiCfg.wHsTrail;
        pstHalPnlParamCfg->stMpdInfo.u8HsPrpr = pstPanelInfo->stMipiDsiCfg.wHsPrpr;
        pstHalPnlParamCfg->stMpdInfo.u8HsZero = pstPanelInfo->stMipiDsiCfg.wHsZero;
        pstHalPnlParamCfg->stMpdInfo.u8ClkHsPrpr = pstPanelInfo->stMipiDsiCfg.wClkHsPrpr;
        pstHalPnlParamCfg->stMpdInfo.u8ClkHsExit = pstPanelInfo->stMipiDsiCfg.wClkHsExit;
        pstHalPnlParamCfg->stMpdInfo.u8ClkTrail = pstPanelInfo->stMipiDsiCfg.wClkTrail;
        pstHalPnlParamCfg->stMpdInfo.u8ClkZero = pstPanelInfo->stMipiDsiCfg.wClkZero;
        pstHalPnlParamCfg->stMpdInfo.u8ClkHsPost = pstPanelInfo->stMipiDsiCfg.wClkHsPost;
        pstHalPnlParamCfg->stMpdInfo.u8DaHsExit = pstPanelInfo->stMipiDsiCfg.wDaHsExit;
        pstHalPnlParamCfg->stMpdInfo.u8ContDet = pstPanelInfo->stMipiDsiCfg.wContDet;
        pstHalPnlParamCfg->stMpdInfo.u8Lpx = pstPanelInfo->stMipiDsiCfg.wLpx;
        pstHalPnlParamCfg->stMpdInfo.u8TaGet = pstPanelInfo->stMipiDsiCfg.wTaGet;
        pstHalPnlParamCfg->stMpdInfo.u8TaSure = pstPanelInfo->stMipiDsiCfg.wTaSure;
        pstHalPnlParamCfg->stMpdInfo.u8TaGo = pstPanelInfo->stMipiDsiCfg.wTaGo;
        pstHalPnlParamCfg->stMpdInfo.u16Hactive = pstPanelInfo->stMipiDsiCfg.wHactive;
        pstHalPnlParamCfg->stMpdInfo.u16Hpw = pstPanelInfo->stMipiDsiCfg.wHpw;
        pstHalPnlParamCfg->stMpdInfo.u16Hbp = pstPanelInfo->stMipiDsiCfg.wHbp;
        pstHalPnlParamCfg->stMpdInfo.u16Hfp = pstPanelInfo->stMipiDsiCfg.wHfp;
        pstHalPnlParamCfg->stMpdInfo.u16Vactive = pstPanelInfo->stMipiDsiCfg.wVactive;
        pstHalPnlParamCfg->stMpdInfo.u16Vpw = pstPanelInfo->stMipiDsiCfg.wVpw;
        pstHalPnlParamCfg->stMpdInfo.u16Vbp = pstPanelInfo->stMipiDsiCfg.wVbp;
        pstHalPnlParamCfg->stMpdInfo.u16Vfp = pstPanelInfo->stMipiDsiCfg.wVfp;
        pstHalPnlParamCfg->stMpdInfo.u16Bllp = pstPanelInfo->stMipiDsiCfg.wBllp;
        pstHalPnlParamCfg->stMpdInfo.u16Fps = pstPanelInfo->stMipiDsiCfg.wFps;
        pstHalPnlParamCfg->stMpdInfo.enLaneNum = PANEL_LANE_CONVERT(164, pstPanelInfo->stMipiDsiCfg.enLaneNum);
        pstHalPnlParamCfg->stMpdInfo.enFormat = PANEL_PIXEL_CONVERT(165, pstPanelInfo->stMipiDsiCfg.enFormat);
        pstHalPnlParamCfg->stMpdInfo.enCtrl = PANEL_CTRL_CONVERT(166, pstPanelInfo->stMipiDsiCfg.enCtrl);
        pstHalPnlParamCfg->stMpdInfo.u8SyncCalibrate = pstPanelInfo->stMipiDsiCfg.wSyncCalibrate;
        pstHalPnlParamCfg->stMpdInfo.u16VirHsyncSt = pstPanelInfo->stMipiDsiCfg.wVirHsyncSt;
        pstHalPnlParamCfg->stMpdInfo.u16VirHsyncEnd = pstPanelInfo->stMipiDsiCfg.wVirHsyncEnd;
        pstHalPnlParamCfg->stMpdInfo.u16VsyncRef = pstPanelInfo->stMipiDsiCfg.wVsyncRef;
        pstHalPnlParamCfg->stMpdInfo.u16DataClkSkew = pstPanelInfo->stMipiDsiCfg.wDataClkSkew;
        pstHalPnlParamCfg->stMpdInfo.u8PolCh0 = pstPanelInfo->stMipiDsiCfg.ucPolCh0;
        pstHalPnlParamCfg->stMpdInfo.u8PolCh1 = pstPanelInfo->stMipiDsiCfg.ucPolCh1;
        pstHalPnlParamCfg->stMpdInfo.u8PolCh2 = pstPanelInfo->stMipiDsiCfg.ucPolCh2;
        pstHalPnlParamCfg->stMpdInfo.u8PolCh3 = pstPanelInfo->stMipiDsiCfg.ucPolCh3;
        pstHalPnlParamCfg->stMpdInfo.u8PolCh4 = pstPanelInfo->stMipiDsiCfg.ucPolCh4;
        pstHalPnlParamCfg->stMpdInfo.u8SwapCh0 = pstPanelInfo->stMipiDsiCfg.ucSwapCh0;
        pstHalPnlParamCfg->stMpdInfo.u8SwapCh1 = pstPanelInfo->stMipiDsiCfg.ucSwapCh1;
        pstHalPnlParamCfg->stMpdInfo.u8SwapCh2 = pstPanelInfo->stMipiDsiCfg.ucSwapCh2;
        pstHalPnlParamCfg->stMpdInfo.u8SwapCh3 = pstPanelInfo->stMipiDsiCfg.ucSwapCh3;
        pstHalPnlParamCfg->stMpdInfo.u8SwapCh4 = pstPanelInfo->stMipiDsiCfg.ucSwapCh4;
        pstHalPnlParamCfg->stMpdInfo.enPacketType = PANEL_PACKET_CONVERT(185, pstPanelInfo->stMipiDsiCfg.enPacketType);
        pstHalPnlParamCfg->stMpdInfo.pu8CmdBuf = pstPanelInfo->stMipiDsiCfg.pu8CmdBuf;
        pstHalPnlParamCfg->stMpdInfo.u32CmdBufSize = pstPanelInfo->stMipiDsiCfg.dwCmdBufSize;
    }
}

static MI_S32 _MI_PANEL_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevID, void *pUsrData)
{
    MI_U8 u8DevIdx;

    for (u8DevIdx = 0; u8DevIdx < MI_PANEL_MAX_DEV_NUM; u8DevIdx++)
    {
        if (_stModRes.pastPanelDevCtx[u8DevIdx])
        {
            MhalPnlUnifiedParamConfig_t *pstHalPnlParamCfg = &_stModRes.pastPanelDevCtx[u8DevIdx]->stHalPnlUnifiedParamCfg;

            handle.OnPrintOut(handle, "\n===========================================================================\n");
            handle.OnPrintOut(handle, "PANEL_NAME:%s LINK_TYPE:%s\n", pstHalPnlParamCfg->pPanelName, pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_TTL ? "TTL" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_LVDS ? "LVDS" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_RSDS ? "RSDS" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_MINILVDS ? "MINILVDS" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_ANALOG_MINILVDS ? "ANALOG_MINILVDS" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_DIGITAL_MINILVDS ? "DIGITAL_MINILVDS" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_MFC ? "MFC" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_DAC_I ? "DAC_I" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_DAC_P ? "DAC_P" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_PDPLVDS ? "PDPLVDS" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_MIPI_DSI ? "MIPI_DSI" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_BT656 ? "BT656" : pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_EXT ? "EXT" : "UNKNOWN");
            handle.OnPrintOut(handle, "-----------------------tgen timing--------------------\n");
            handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "H_Total", "V_Total", "Width", "Height", "H_Start", "V_Start");
            handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", pstHalPnlParamCfg->stTgnTimingInfo.u16HTotal, pstHalPnlParamCfg->stTgnTimingInfo.u16VTotal, pstHalPnlParamCfg->stTgnTimingInfo.u16HActive, pstHalPnlParamCfg->stTgnTimingInfo.u16VActive, pstHalPnlParamCfg->stTgnTimingInfo.u16HStart, pstHalPnlParamCfg->stTgnTimingInfo.u16VStart);
            handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "hbp", "hspw", "hfp", "vbp", "vspw", "vfp", "dclk", "fdclk", "fps");
            handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d%15d%15d%15d\n", pstHalPnlParamCfg->stTgnTimingInfo.u16HSyncBackPorch, pstHalPnlParamCfg->stTgnTimingInfo.u16HSyncWidth, pstHalPnlParamCfg->stTgnTimingInfo.u16HTotal - (pstHalPnlParamCfg->stTgnTimingInfo.u16HSyncWidth + pstHalPnlParamCfg->stTgnTimingInfo.u16HSyncBackPorch) - pstHalPnlParamCfg->stTgnTimingInfo.u16HActive, pstHalPnlParamCfg->stTgnTimingInfo.u16VSyncBackPorch, pstHalPnlParamCfg->stTgnTimingInfo.u16VSyncWidth, pstHalPnlParamCfg->stTgnTimingInfo.u16VTotal - (pstHalPnlParamCfg->stTgnTimingInfo.u16VSyncWidth + pstHalPnlParamCfg->stTgnTimingInfo.u16VSyncBackPorch) - pstHalPnlParamCfg->stTgnTimingInfo.u16VActive, pstHalPnlParamCfg->stTgnTimingInfo.u32Dclk, pstHalPnlParamCfg->u32FDclk, pstHalPnlParamCfg->stTgnTimingInfo.u32Dclk / (pstHalPnlParamCfg->stTgnTimingInfo.u16HTotal * pstHalPnlParamCfg->stTgnTimingInfo.u16VTotal));
            handle.OnPrintOut(handle, "-----------------------tgen polarity------------------\n");
            handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "INV_DCLK", "INV_DE", "InvHSync", "InvVSync");
            handle.OnPrintOut(handle, "%10d%15d%15d%15d\n", pstHalPnlParamCfg->stTgnPolarityInfo.u8InvDCLK, pstHalPnlParamCfg->stTgnPolarityInfo.u8InvDE, pstHalPnlParamCfg->stTgnPolarityInfo.u8InvHSync, pstHalPnlParamCfg->stTgnPolarityInfo.u8InvVSync);
            handle.OnPrintOut(handle, "-----------------------tgen ssc------------------\n");
            handle.OnPrintOut(handle, "%10s%15s\n", "SSC_Step", "SSC_Span");
            handle.OnPrintOut(handle, "%10d%15d\n", pstHalPnlParamCfg->stTgnSscInfo.u16SpreadSpectrumStep, pstHalPnlParamCfg->stTgnSscInfo.u16SpreadSpectrumSpan);
            handle.OnPrintOut(handle, "-----------------------tgen rgb swap------------------\n");
            handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "chnR", "chnG", "chnB", "ML_swap");
            handle.OnPrintOut(handle, "%10d%15d%15d%15d\n", pstHalPnlParamCfg->stTgnRgbSwapInfo.u8SwapChnR, pstHalPnlParamCfg->stTgnRgbSwapInfo.u8SwapChnG, pstHalPnlParamCfg->stTgnRgbSwapInfo.u8SwapChnB, pstHalPnlParamCfg->stTgnRgbSwapInfo.u8SwapRgbML);
            handle.OnPrintOut(handle, "-----------------------tgen out format------------------\n");
            handle.OnPrintOut(handle, "%15s\n", "OutPutFormat");
            handle.OnPrintOut(handle, "%15s\n", pstHalPnlParamCfg->eOutputFormatBitMode == E_MHAL_PNL_OUTPUT_10BIT_MODE ? "10BIT" : pstHalPnlParamCfg->eOutputFormatBitMode == E_MHAL_PNL_OUTPUT_6BIT_MODE ? "6BIT" : pstHalPnlParamCfg->eOutputFormatBitMode == E_MHAL_PNL_OUTPUT_8BIT_MODE ? "8BIT" : pstHalPnlParamCfg->eOutputFormatBitMode == E_MHAL_PNL_OUTPUT_565BIT_MODE ? "565BIT" : "UNKNOWN");
            if (pstHalPnlParamCfg->eLinkType == E_MHAL_PNL_LINK_MIPI_DSI)
            {
                handle.OnPrintOut(handle, "-----------------------mipi dsi------------------\n");
                handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "HsTrail", "HsPrpr", "HsZero", "ClkHsPrpr", "ClkHsExit", "ClkTrail");
                handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", pstHalPnlParamCfg->stMpdInfo.u8HsTrail, pstHalPnlParamCfg->stMpdInfo.u8HsPrpr, pstHalPnlParamCfg->stMpdInfo.u8HsZero, pstHalPnlParamCfg->stMpdInfo.u8ClkHsPrpr, pstHalPnlParamCfg->stMpdInfo.u8ClkHsExit, pstHalPnlParamCfg->stMpdInfo.u8ClkTrail);
                handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "ClkZero", "ClkHsPost", "DaHsExit", "ContDet", "Lpx", "TaGet");
                handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", pstHalPnlParamCfg->stMpdInfo.u8ClkZero, pstHalPnlParamCfg->stMpdInfo.u8ClkHsPost, pstHalPnlParamCfg->stMpdInfo.u8DaHsExit, pstHalPnlParamCfg->stMpdInfo.u8ContDet, pstHalPnlParamCfg->stMpdInfo.u8Lpx, pstHalPnlParamCfg->stMpdInfo.u8TaGet);
                handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "TaSure", "TaGo", "Hactive", "Hpw", "Hbp", "Hfp");
                handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", pstHalPnlParamCfg->stMpdInfo.u8TaSure, pstHalPnlParamCfg->stMpdInfo.u8TaGo, pstHalPnlParamCfg->stMpdInfo.u16Hactive, pstHalPnlParamCfg->stMpdInfo.u16Hpw, pstHalPnlParamCfg->stMpdInfo.u16Hbp, pstHalPnlParamCfg->stMpdInfo.u16Hfp);
                handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "Vactive", "Vpw", "Vbp", "Vfp", "Bllp", "Fps");
                handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15d\n", pstHalPnlParamCfg->stMpdInfo.u16Vactive, pstHalPnlParamCfg->stMpdInfo.u16Vpw, pstHalPnlParamCfg->stMpdInfo.u16Vbp, pstHalPnlParamCfg->stMpdInfo.u16Vfp, pstHalPnlParamCfg->stMpdInfo.u16Bllp, pstHalPnlParamCfg->stMpdInfo.u16Fps);
                handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s\n", "lanemode", "format", "ctrlmode", "SyncCalibrate", "VirHsyncSt", "VirHsyncEnd", "VsyncRef", "DataClkSkew");
                handle.OnPrintOut(handle, "%10s%15s%15s%15d%15d%15d%15d%15d\n", pstHalPnlParamCfg->stMpdInfo.enLaneNum == E_MHAL_PNL_MIPI_DSI_LANE_1 ? "1lane" : pstHalPnlParamCfg->stMpdInfo.enLaneNum == E_MHAL_PNL_MIPI_DSI_LANE_2 ? "2lane" : pstHalPnlParamCfg->stMpdInfo.enLaneNum == E_MHAL_PNL_MIPI_DSI_LANE_3 ? "3lane" : pstHalPnlParamCfg->stMpdInfo.enLaneNum == E_MHAL_PNL_MIPI_DSI_LANE_4 ? "4lane" : "UNKNOWN", pstHalPnlParamCfg->stMpdInfo.enFormat == E_MHAL_PNL_MIPI_DSI_RGB565 ? "rgb565" : pstHalPnlParamCfg->stMpdInfo.enFormat == E_MHAL_PNL_MIPI_DSI_RGB666 ? "rgb666" : pstHalPnlParamCfg->stMpdInfo.enFormat == E_MHAL_PNL_MIPI_DSI_LOOSELY_RGB666 ? "loosely_rgb666" : pstHalPnlParamCfg->stMpdInfo.enFormat == E_MHAL_PNL_MIPI_DSI_RGB888 ? "rgb888" : "UNKNOWN", pstHalPnlParamCfg->stMpdInfo.enCtrl == E_MHAL_PNL_MIPI_DSI_CMD_MODE ? "cmd_mode" : pstHalPnlParamCfg->stMpdInfo.enCtrl == E_MHAL_PNL_MIPI_DSI_SYNC_PULSE ? "sync_pulse" : pstHalPnlParamCfg->stMpdInfo.enCtrl == E_MHAL_PNL_MIPI_DSI_SYNC_EVENT ? "sync_event" : pstHalPnlParamCfg->stMpdInfo.enCtrl == E_MHAL_PNL_MIPI_DSI_BURST_MODE ? "burst_mode" : "UNKNOWN", pstHalPnlParamCfg->stMpdInfo.u8SyncCalibrate, pstHalPnlParamCfg->stMpdInfo.u16VirHsyncSt, pstHalPnlParamCfg->stMpdInfo.u16VirHsyncEnd, pstHalPnlParamCfg->stMpdInfo.u16VsyncRef, pstHalPnlParamCfg->stMpdInfo.u16DataClkSkew);
                handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s\n", "ClkLane", "DataLane0", "DataLane1", "DataLane2", "DataLane3", "PacketType");
                handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d%15s\n", pstHalPnlParamCfg->stMpdInfo.u8SwapCh0, pstHalPnlParamCfg->stMpdInfo.u8SwapCh1, pstHalPnlParamCfg->stMpdInfo.u8SwapCh2, pstHalPnlParamCfg->stMpdInfo.u8SwapCh3, pstHalPnlParamCfg->stMpdInfo.u8SwapCh4, pstHalPnlParamCfg->stMpdInfo.enPacketType == E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_DCS ? "DCS" : pstHalPnlParamCfg->stMpdInfo.enPacketType == E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_GENERIC ? "GENERIC" : "UNKNOWN");
                handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s\n", "PolCh0", "PolCh1", "PolCh2", "PolCh3", "PolCh4");
                handle.OnPrintOut(handle, "%10d%15d%15d%15d%15d\n", pstHalPnlParamCfg->stMpdInfo.u8PolCh0, pstHalPnlParamCfg->stMpdInfo.u8PolCh1, pstHalPnlParamCfg->stMpdInfo.u8PolCh2, pstHalPnlParamCfg->stMpdInfo.u8PolCh3, pstHalPnlParamCfg->stMpdInfo.u8PolCh4);
            }
            handle.OnPrintOut(handle, "===========================================================================\n");
        }
    }
    return MI_SUCCESS;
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

static MI_S32 _MI_PANEL_IMPL_DebugSetOutputPattern(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_DevContex_t *pstDevCtx;
    MhalPnlTestPatternConfig_t stMhalTestPatternCfg;

    if (argc != 5)
    {
        DBG_ERR(336, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    eIntfType = PANEL_DBG_INTF(CamOsStrtoul(argv[1], NULL, 10));
    pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);
    if (pstDevCtx)
    {
        stMhalTestPatternCfg.bEn = TRUE;
        stMhalTestPatternCfg.u16R = CamOsStrtoul(argv[2], NULL, 10);
        stMhalTestPatternCfg.u16G = CamOsStrtoul(argv[3], NULL, 10);
        stMhalTestPatternCfg.u16B = CamOsStrtoul(argv[4], NULL, 10);
        if (!MhalPnlSetTestPatternConfig(pstDevCtx->pHalCtx, &stMhalTestPatternCfg))
        {
            DBG_ERR(365, "setoutputpattern failed\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        pstDevCtx->stTestPatternCfg.bEn = stMhalTestPatternCfg.bEn;
        pstDevCtx->stTestPatternCfg.u16R = stMhalTestPatternCfg.u16R;
        pstDevCtx->stTestPatternCfg.u16G = stMhalTestPatternCfg.u16G;
        pstDevCtx->stTestPatternCfg.u16B = stMhalTestPatternCfg.u16B;
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_PANEL_IMPL_DebugSetSscCfg(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlSscConfig_t stMhalPnlSscConfig;
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_DevContex_t *pstDevCtx;

    if (argc != 5)
    {
        DBG_ERR(387, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    eIntfType = PANEL_DBG_INTF(CamOsStrtoul(argv[1], NULL, 10));
    pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);
    if (pstDevCtx)
    {
        if (!strcmp(argv[2], "enable"))
        {
            stMhalPnlSscConfig.bEn = TRUE;
        }
        else if (!strcmp(argv[2], "disable"))
        {
            stMhalPnlSscConfig.bEn = FALSE;
        }
        else
        {
            DBG_ERR(419, "param is Invalid\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        stMhalPnlSscConfig.u16Span = CamOsStrtoul(argv[3], NULL, 10);
        stMhalPnlSscConfig.u16Step = CamOsStrtoul(argv[4], NULL, 10);
        if (!MhalPnlSetSscConfig(pstDevCtx->pHalCtx, &stMhalPnlSscConfig))
        {
            DBG_ERR(428, "set sscconfig failed\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        pstDevCtx->stSscCfg.bEn = stMhalPnlSscConfig.bEn;
        pstDevCtx->stSscCfg.u16Freq = stMhalPnlSscConfig.u16Step;
        pstDevCtx->stSscCfg.u16Ratio = stMhalPnlSscConfig.u16Span;
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_PANEL_IMPL_DebugSetMipiDsiCfg(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlMipiDsiConfig_t stMhalPnlMipiDsiCfg;
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_DevContex_t *pstDevCtx;

    if (argc != 4)
    {
        DBG_ERR(448, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    eIntfType = PANEL_DBG_INTF(CamOsStrtoul(argv[1], NULL, 10));
    pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);
    if (pstDevCtx)
    {
        if (!MhalPnlGetMipiDsiConfig(pstDevCtx->pHalCtx, &stMhalPnlMipiDsiCfg))
        {
            DBG_ERR(473, "get mipi dsi config failed\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        if (!strcmp(argv[2], "width"))
        {
            stMhalPnlMipiDsiCfg.u16Hactive = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.u16Hactive = stMhalPnlMipiDsiCfg.u16Hactive;
        }
        else if (!strcmp(argv[2], "hpw"))
        {
            stMhalPnlMipiDsiCfg.u16Hpw = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.u16Hpw = stMhalPnlMipiDsiCfg.u16Hpw;
        }
        else if (!strcmp(argv[2], "hbp"))
        {
            stMhalPnlMipiDsiCfg.u16Hbp = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.u16Hbp = stMhalPnlMipiDsiCfg.u16Hbp;
        }
        else if (!strcmp(argv[2], "hfp"))
        {
            stMhalPnlMipiDsiCfg.u16Hfp = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.u16Hfp = stMhalPnlMipiDsiCfg.u16Hfp;
        }
        else if (!strcmp(argv[2], "height"))
        {
            stMhalPnlMipiDsiCfg.u16Vactive = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.u16Vactive = stMhalPnlMipiDsiCfg.u16Vactive;
        }
        else if (!strcmp(argv[2], "vpw"))
        {
            stMhalPnlMipiDsiCfg.u16Vpw = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.u16Vpw = stMhalPnlMipiDsiCfg.u16Vpw;
        }
        else if (!strcmp(argv[2], "vbp"))
        {
            stMhalPnlMipiDsiCfg.u16Vbp = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.u16Vbp = stMhalPnlMipiDsiCfg.u16Vbp;
        }
        else if (!strcmp(argv[2], "vfp"))
        {
            stMhalPnlMipiDsiCfg.u16Vfp = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.u16Vfp = stMhalPnlMipiDsiCfg.u16Vfp;
        }
        else if (!strcmp(argv[2], "lanenum"))
        {
            stMhalPnlMipiDsiCfg.enLaneNum = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.enLaneNum = (MI_PANEL_MipiDsiLaneMode_e)stMhalPnlMipiDsiCfg.enLaneNum;
        }
        else if (!strcmp(argv[2], "format"))
        {
            stMhalPnlMipiDsiCfg.enFormat = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.enformat = (MI_PANEL_MipiDsiFormat_e)stMhalPnlMipiDsiCfg.enFormat;
        }
        else if (!strcmp(argv[2], "ctlmode"))
        {
            stMhalPnlMipiDsiCfg.enCtrl = CamOsStrtoul(argv[3], NULL, 10);
            pstDevCtx->stMipiDsiCfg.enCtrl = (MI_PANEL_MipiDsiCtrlMode_e)stMhalPnlMipiDsiCfg.enCtrl;
        }
        else
        {
            CamOsPrintf("param is Invalid\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        if (!MhalPnlSetMipiDsiConfig(pstDevCtx->pHalCtx, &stMhalPnlMipiDsiCfg))
        {
            DBG_ERR(540, "set mipi dsi config failed\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_PANEL_IMPL_DebugSetPanelParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ParamIdx;
    MI_PANEL_ParamConfig_t stParamCfg;
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_DevContex_t *pstDevCtx;

    if (argc < 4)
    {
        DBG_ERR(558, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    eIntfType = PANEL_DBG_INTF(CamOsStrtoul(argv[1], NULL, 10));
    pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);
    if (pstDevCtx)
    {
        memcpy(&stParamCfg, &pstDevCtx->stParamCfg, sizeof(MI_PANEL_ParamConfig_t));
        for (u32ParamIdx = 2; u32ParamIdx < argc; u32ParamIdx += 2)
        {
            if (!strcmp(argv[u32ParamIdx], "width"))
            {
                stParamCfg.u16Width = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "height"))
            {
                stParamCfg.u16Height = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "hpw"))
            {
                stParamCfg.u16HSyncWidth = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "hbp"))
            {
                stParamCfg.u16HSyncBackPorch = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "htotal"))
            {
                stParamCfg.u16HTotal = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "vpw"))
            {
                stParamCfg.u16VSyncWidth = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "vbp"))
            {
                stParamCfg.u16VSyncBackPorch = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "vtotal"))
            {
                stParamCfg.u16VTotal = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "hstart"))
            {
                stParamCfg.u16HStart = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "vstart"))
            {
                stParamCfg.u16VStart = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else if (!strcmp(argv[u32ParamIdx], "dclk"))
            {
                stParamCfg.u16DCLK = CamOsStrtoul(argv[u32ParamIdx + 1], NULL, 10);
            }
            else
            {
                DBG_ERR(631, "param %s is Invalid\n", argv[u32ParamIdx]);
                s32Ret = E_MI_ERR_FAILED;
                goto EXIT;
            }
        }
        if (MI_PANEL_IMPL_SetPanelParam(eIntfType, &stParamCfg) != MI_SUCCESS)
        {
            DBG_ERR(639, "set panel param failed\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
    }
EXIT:
    return s32Ret;
}

static MI_S32 _MI_PANEL_IMPL_DebugDumpMipiDsiCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_DevContex_t *pstDevCtx;

    if (argc < 1)
    {
        DBG_ERR(655, "param is Invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    pstDevCtx = _MI_PANEL_GetDevCtx(E_MI_PNL_INTF_MIPI_DSI);
    if (pstDevCtx)
    {
        MhalPnlUnifiedMipiDsiConfig_t *pstMipiDsiCfg = &pstDevCtx->stHalPnlUnifiedParamCfg.stMpdInfo;

        if (pstMipiDsiCfg->pu8CmdBuf)
        {
            MI_U32 u32CmdIdx = 0;

            CamOsPrintf("mipi dsi cmdbuff size:%d\n", pstMipiDsiCfg->u32CmdBufSize);
            CamOsPrintf("mipi dsi cmdbuff:\n");
            while (u32CmdIdx < pstMipiDsiCfg->u32CmdBufSize)
            {
                MI_U8 u8ParamCnt;
                MI_U8 u8ParamIdx;

                if (pstMipiDsiCfg->pu8CmdBuf[u32CmdIdx] == 0xFE && pstMipiDsiCfg->pu8CmdBuf[u32CmdIdx + 1] == 0xFE)
                {
                    u32CmdIdx += 3;
                    continue;
                }
                if (pstMipiDsiCfg->pu8CmdBuf[u32CmdIdx] == 0xFF && pstMipiDsiCfg->pu8CmdBuf[u32CmdIdx + 1] == 0xFF)
                    break;
                CamOsPrintf("[0x%x]:", pstMipiDsiCfg->pu8CmdBuf[u32CmdIdx]);
                u8ParamCnt = pstMipiDsiCfg->pu8CmdBuf[u32CmdIdx + 1];
                if (u8ParamCnt == 0)
                {
                    u32CmdIdx += 3;
                }
                else
                {
                    for (u8ParamIdx = 1; u8ParamIdx <= u8ParamCnt; u8ParamIdx++)
                        CamOsPrintf("0x%x ", pstMipiDsiCfg->pu8CmdBuf[u32CmdIdx + 1 + u8ParamIdx]);
                    u32CmdIdx += u8ParamCnt + 2;
                }
                CamOsPrintf("\n");
            }
        }
    }
EXIT:
    return s32Ret;
}

static MI_U32 MI_PANEL_RegisterDev(void)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    _stModRes.stDevPassOpsInfo.OnPreProcessInputTask = NULL;
    _stModRes.stDevPassOpsInfo.EnqueueInputTask = NULL;
    _stModRes.stDevPassOpsInfo.BarrierInputTask = NULL;
    _stModRes.stDevPassOpsInfo.CheckInputTaskStatus = NULL;
    _stModRes.stDevPassOpsInfo.DequeueInputTask = NULL;
    _stModRes.stDevPassOpsInfo.CheckOutputTaskStatus = NULL;
    _stModRes.stDevPassOpsInfo.DequeueOutputTask = NULL;
    _stModRes.stDevPassOpsInfo.OnGetInputPortBindCapability = NULL;
    _stModRes.stDevPassOpsInfo.OnGetOutputPortBindCapability = NULL;
    _stModRes.stDevPassOpsInfo.OnBindInputPort = NULL;
    _stModRes.stDevPassOpsInfo.OnUnBindInputPort = NULL;
    _stModRes.stDevPassOpsInfo.OnBindOutputPort = NULL;
    _stModRes.stDevPassOpsInfo.OnUnBindOutputPort = NULL;
    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_PANEL;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32DevChnNum = 0;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = 0;

    pstModuleProcfsOps.OnDumpChannelAttr = NULL;
    pstModuleProcfsOps.OnDumpInputPortAttr = NULL;
    pstModuleProcfsOps.OnDumpOutPortAttr = NULL;
    pstModuleProcfsOps.OnDumpDevAttr = _MI_PANEL_IMPL_OnDumpDevAttr;
    pstModuleProcfsOps.OnHelp = _MI_PANEL_IMPL_OnHelp;
    _stModRes.hDevSysHandle = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!_stModRes.hDevSysHandle)
        MI_SYS_DBG_PRINT(MI_DBG_ERR, 742, "\033[1;31m<<<%s[%d] ", "mi_sys_RegisterDev error.\n");
    DBG_INFO(744, "DevSysHandle = %p\n", _stModRes.hDevSysHandle);
    mi_sys_RegistCommand("pattern", 3, _MI_PANEL_IMPL_DebugSetOutputPattern, _stModRes.hDevSysHandle);
    mi_sys_RegistCommand("setssc", 3, _MI_PANEL_IMPL_DebugSetSscCfg, _stModRes.hDevSysHandle);
    mi_sys_RegistCommand("settiming", 4, _MI_PANEL_IMPL_DebugSetPanelParam, _stModRes.hDevSysHandle);
    mi_sys_RegistCommand("setmipidsi", 2, _MI_PANEL_IMPL_DebugSetMipiDsiCfg, _stModRes.hDevSysHandle);
    mi_sys_RegistCommand("dumpcmd", 0, _MI_PANEL_IMPL_DebugDumpMipiDsiCmd, _stModRes.hDevSysHandle);
    return MI_SUCCESS;
}

MI_S32 MI_PANEL_IMPL_Init(MI_PANEL_IntfType_e eIntfType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8DevIdx;
    MI_PANEL_DevContex_t *pstPnlDevCtx = NULL;
    MhalPnlLinkType_e eMhalLinkType;
    PanelInfo_t *pstPanelInfo;
    MAPI_PNL_INTF_TYPE eMapiIntfType;

    eMhalLinkType = PANEL_INTF_CONVERT(761, eIntfType, MhalPnlLinkType_e, E_MI_PNL_INTF_, E_MHAL_PNL_LINK_, E_MHAL_PNL_LINK_TTL_SPI_IF);
    if (_MI_PANEL_GetDevCtx(eIntfType))
        goto EXIT;
    for (u8DevIdx = 0; u8DevIdx < MI_PANEL_MAX_DEV_NUM; u8DevIdx++)
    {
        if (_stModRes.pastPanelDevCtx[u8DevIdx])
            continue;
        pstPnlDevCtx = CamOsMemAlloc(sizeof(MI_PANEL_DevContex_t));
        if (pstPnlDevCtx == NULL)
        {
            DBG_ERR(779, "alloc panel dev ctx failed\n");
            goto EXIT;
        }
        memset(pstPnlDevCtx, 0, sizeof(MI_PANEL_DevContex_t));
        if (!MhalPnlCreateInstance(&pstPnlDevCtx->pHalCtx, eMhalLinkType))
        {
            s32Ret = E_MI_ERR_FAILED;
            CamOsMemRelease(pstPnlDevCtx);
            DBG_ERR(787, "mi panel init failed\n");
            goto EXIT;
        }
        pstPnlDevCtx->eIntfType = eIntfType;
        _stModRes.pastPanelDevCtx[u8DevIdx] = pstPnlDevCtx;
        break;
    }
    eMapiIntfType = PANEL_INTF_CONVERT(799, eIntfType, MAPI_PNL_INTF_TYPE, E_MI_PNL_INTF_, E_MAPI_PNL_INTF_, E_MAPI_PNL_INTF_TTL_SPI_IF);
    pstPanelInfo = MI_SYSCFG_GetPanelInfo(eMapiIntfType, DISPLAYTIMING_USER);
    if (pstPanelInfo)
    {
        MhalPnlUnifiedParamConfig_t stHalPnlUnifiedParamCfg;

        memset(&stHalPnlUnifiedParamCfg, 0, sizeof(MhalPnlUnifiedParamConfig_t));
        _MI_PANEL_ConvertToHalPnlInfo(pstPanelInfo, &stHalPnlUnifiedParamCfg);
        MhalPnlSetUnifiedParamConfig(pstPnlDevCtx->pHalCtx, &stHalPnlUnifiedParamCfg);
        memcpy(&pstPnlDevCtx->stHalPnlUnifiedParamCfg, &stHalPnlUnifiedParamCfg, sizeof(MhalPnlUnifiedParamConfig_t));
    }
    else
    {
        DBG_ERR(809, "not found eIntfType:%d panel info\n", eIntfType);
    }
    MI_PANEL_RegisterDev();
    DBG_INFO(816, "panel init, interface:%d\n", eIntfType);
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8DevIdx;

    if (_stModRes.hDevSysHandle)
    {
        mi_sys_UnRegisterDev(_stModRes.hDevSysHandle);
        _stModRes.hDevSysHandle = NULL;
    }
    for (u8DevIdx = 0; u8DevIdx < MI_PANEL_MAX_DEV_NUM; u8DevIdx++)
    {
        if (_stModRes.pastPanelDevCtx[u8DevIdx])
        {
            if (!MhalPnlDestroyInstance(_stModRes.pastPanelDevCtx[u8DevIdx]->pHalCtx))
            {
                s32Ret = E_MI_ERR_FAILED;
                DBG_ERR(842, "mi panel deinit failed\n");
                goto EXIT;
            }
            CamOsMemRelease(_stModRes.pastPanelDevCtx[u8DevIdx]);
            _stModRes.pastPanelDevCtx[u8DevIdx] = NULL;
        }
    }
    DBG_INFO(850, "panel deinit\n");
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetTotalNum(MI_U32 *pu32TotalNum)
{
    return E_MI_ERR_FAILED;
}

MI_S32 MI_PANEL_IMPL_SetPowerOn(MI_PANEL_IntfType_e eIntfType, MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlPowerConfig_t stMhalPnlPowerCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        stMhalPnlPowerCfg.bEn = pstPowerCfg->bEn;
        if (!MhalPnlSetPowerConfig(pstDevCtx->pHalCtx, &stMhalPnlPowerCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(873, "mi panel set power status failed\n");
            goto EXIT;
        }
        pstDevCtx->stPowerCfg.bEn = pstPowerCfg->bEn;
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetPowerOn(MI_PANEL_IntfType_e eIntfType, MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlPowerConfig_t stMhalPnlPowerCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        if (!MhalPnlGetPowerConfig(pstDevCtx->pHalCtx, &stMhalPnlPowerCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            CamOsPrintf("mi panel get power status failed");
            goto EXIT;
        }
        pstPowerCfg->bEn = stMhalPnlPowerCfg.bEn;
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetBackLight(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlBackLightOnOffConfig_t stMhalPnlBackLightOnOffCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        stMhalPnlBackLightOnOffCfg.bEn = pstBackLightCfg->bEn;
        if (!MhalPnlSetBackLightOnOffConfig(pstDevCtx->pHalCtx, &stMhalPnlBackLightOnOffCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(916, "mi panel setbacklight on/off failed\n");
            goto EXIT;
        }
        pstDevCtx->stBackLightCfg.bEn = pstBackLightCfg->bEn;
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetBackLight(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlBackLightOnOffConfig_t stMhalPnlBackLightOnOffCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        if (!MhalPnlGetBackLightOnOffConfig(pstDevCtx->pHalCtx, &stMhalPnlBackLightOnOffCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(937, "mi panel getbacklight on/off failed\n");
            goto EXIT;
        }
        pstBackLightCfg->bEn = stMhalPnlBackLightOnOffCfg.bEn;
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetBackLightLevel(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlBackLightLevelConfig_t stMhalPnlBackLightLevelCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        stMhalPnlBackLightLevelCfg.u16Duty = pstBackLightCfg->u16Duty;
        stMhalPnlBackLightLevelCfg.u16Period = pstBackLightCfg->u16Period;
        if (!MhalPnlSetBackLightLevelConfig(pstDevCtx->pHalCtx, &stMhalPnlBackLightLevelCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(960, "mi panel set BackLightlevel failed\n");
            goto EXIT;
        }
        pstDevCtx->stBackLightCfg.u16Duty = pstBackLightCfg->u16Duty;
        pstDevCtx->stBackLightCfg.u16Period = pstBackLightCfg->u16Period;
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetBackLightLevel(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlBackLightLevelConfig_t stMhalPnlBackLightLevelCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        if (!MhalPnlGetBackLightLevelConfig(pstDevCtx->pHalCtx, &stMhalPnlBackLightLevelCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(981, "mi panel get BackLightlevel failed\n");
            goto EXIT;
        }
        pstBackLightCfg->u16Duty = stMhalPnlBackLightLevelCfg.u16Duty;
        pstBackLightCfg->u16Period = stMhalPnlBackLightLevelCfg.u16Period;
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetSscConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_SscConfig_t *pstSscCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlSscConfig_t stMhalPnlSscConfig;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        stMhalPnlSscConfig.bEn = pstSscCfg->bEn;
        stMhalPnlSscConfig.u16Step = pstSscCfg->u16Freq;
        stMhalPnlSscConfig.u16Span = pstSscCfg->u16Ratio;
        if (!MhalPnlSetSscConfig(pstDevCtx->pHalCtx, &stMhalPnlSscConfig))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(1006, "mi panel set sscconfig failed\n");
            goto EXIT;
        }
        memcpy(&pstDevCtx->stSscCfg, pstSscCfg, sizeof(MI_PANEL_SscConfig_t));
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetMipiDsiConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_MipiDsiConfig_t *pstMipiDsiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8CmdBuf = NULL;
    MhalPnlMipiDsiConfig_t stMhalPnlMipiDsiCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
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
        pu8CmdBuf = CamOsMemAlloc(pstMipiDsiCfg->u32CmdBufSize);
        if (pu8CmdBuf)
        {
            CamOsCopyFromUpperLayer(pu8CmdBuf, pstMipiDsiCfg->pu8CmdBuf, pstMipiDsiCfg->u32CmdBufSize);
        }
        else
        {
            DBG_ERR(1072, "copy cmdbuff from user failed\n");
            goto EXIT;
        }
        stMhalPnlMipiDsiCfg.pu8CmdBuf = pu8CmdBuf;
        stMhalPnlMipiDsiCfg.u32CmdBufSize = pstMipiDsiCfg->u32CmdBufSize;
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
        if (!MhalPnlSetMipiDsiConfig(pstDevCtx->pHalCtx, &stMhalPnlMipiDsiCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(1093, "mi panel set mipi dsi failed\n");
            CamOsMemRelease(pu8CmdBuf);
            goto EXIT;
        }
        CamOsMemRelease(pu8CmdBuf);
        memcpy(&pstDevCtx->stMipiDsiCfg, pstMipiDsiCfg, sizeof(MI_PANEL_MipiDsiConfig_t));
        pstDevCtx->bSetMipiDsiCfg = TRUE;
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetTimingConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TimingConfig_t *pstTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlTimingConfig_t stMhalPnlTimingCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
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
        if (!MhalPnlSetTimingConfig(pstDevCtx->pHalCtx, &stMhalPnlTimingCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(1130, "mi panel settimingconfig failed\n");
            goto EXIT;
        }
        pstDevCtx->bSetTimingCfg = TRUE;
        memcpy(&pstDevCtx->stTimingCfg, pstTimingCfg, sizeof(MI_PANEL_TimingConfig_t));
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetTimingConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TimingConfig_t *pstTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlTimingConfig_t stMhalTimingCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        if (!MhalPnlGetTimingConfig(pstDevCtx->pHalCtx, &stMhalTimingCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(1152, "mi panel Get timing config failed\n");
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
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetDrvCurrentConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_DrvCurrentConfig_t *pstDrvCurrentCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlDrvCurrentConfig_t stMhalPnlDrvCurrentCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        stMhalPnlDrvCurrentCfg.u16Val = pstDrvCurrentCfg->u16DrvCurrent;
        if (!MhalPnlSetDrvCurrentConfig(pstDevCtx->pHalCtx, &stMhalPnlDrvCurrentCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(1185, "mi panel setdrvcurrentconfig failed\n");
            goto EXIT;
        }
        pstDevCtx->stDrvCurrentCfg.u16DrvCurrent = pstDrvCurrentCfg->u16DrvCurrent;
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetOutputPattern(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TestPatternConfig_t *pstTestPatternCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlTestPatternConfig_t stMhalTestPatternCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        stMhalTestPatternCfg.bEn = pstTestPatternCfg->bEn;
        stMhalTestPatternCfg.u16R = pstTestPatternCfg->u16R;
        stMhalTestPatternCfg.u16G = pstTestPatternCfg->u16G;
        stMhalTestPatternCfg.u16B = pstTestPatternCfg->u16B;
        if (!MhalPnlSetTestPatternConfig(pstDevCtx->pHalCtx, &stMhalTestPatternCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(1210, "mi panel setoutputpattern failed\n");
            goto EXIT;
        }
        memcpy(&pstDevCtx->stTestPatternCfg, pstTestPatternCfg, sizeof(MI_PANEL_TestPatternConfig_t));
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_SetPanelParam(MI_PANEL_IntfType_e eIntfType, MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MhalPnlParamConfig_t stMhalPnlParamCfg;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        stMhalPnlParamCfg.pPanelName = pstParamCfg->pPanelName;
        stMhalPnlParamCfg.u8Dither = pstParamCfg->u8Dither;
        stMhalPnlParamCfg.eLinkType = PANEL_INTF_CONVERT(1230, pstParamCfg->eIntfType, MhalPnlLinkType_e, E_MI_PNL_INTF_, E_MHAL_PNL_LINK_, E_MHAL_PNL_LINK_TTL_SPI_IF);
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
        if (!MhalPnlSetParamConfig(pstDevCtx->pHalCtx, &stMhalPnlParamCfg))
        {
            s32Ret = E_MI_ERR_FAILED;
            DBG_ERR(1307, "mi panel set panel param failed\n");
            goto EXIT;
        }
        memcpy(&pstDevCtx->stParamCfg, pstParamCfg, sizeof(MI_PANEL_ParamConfig_t));
        if (pstParamCfg->u16SpreadSpectrumStep || pstParamCfg->u16SpreadSpectrumSpan)
        {
            pstDevCtx->stSscCfg.bEn = TRUE;
            pstDevCtx->stSscCfg.u16Freq = pstParamCfg->u16SpreadSpectrumStep;
            pstDevCtx->stSscCfg.u16Ratio = pstParamCfg->u16SpreadSpectrumSpan;
        }
        DBG_INFO(1319, "set panel param success\n");
    }
EXIT:
    return s32Ret;
}

MI_S32 MI_PANEL_IMPL_GetPanelParam(MI_PANEL_IntfType_e eIntfType, MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_DevContex_t *pstDevCtx = _MI_PANEL_GetDevCtx(eIntfType);

    if (pstDevCtx)
    {
        pstParamCfg->pPanelName = pstDevCtx->stHalPnlUnifiedParamCfg.pPanelName;
        pstParamCfg->u16HSyncWidth = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16HSyncWidth;
        pstParamCfg->u16HSyncBackPorch = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16HSyncBackPorch;
        pstParamCfg->u16VSyncWidth = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16VSyncWidth;
        pstParamCfg->u16VSyncBackPorch = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16VSyncBackPorch;
        pstParamCfg->u16HStart = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16HStart;
        pstParamCfg->u16VStart = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16VStart;
        pstParamCfg->u16Width = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16HActive;
        pstParamCfg->u16Height = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16VActive;
        pstParamCfg->u16HTotal = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16HTotal;
        pstParamCfg->u16VTotal = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16VTotal;
        pstParamCfg->u16DCLK = pstDevCtx->stHalPnlUnifiedParamCfg.stTgnTimingInfo.u16Dclk;
    }
    else
    {
        s32Ret = E_MI_ERR_FAILED;
        DBG_ERR(1350, "not found panel interface:%d\n", eIntfType);
    }
    return s32Ret;
}
