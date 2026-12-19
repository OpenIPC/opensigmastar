#include "cam_os_wrapper.h"
#include "../inc/linux/rgn_debug.h"
#include "../../hal/common/hal_rgn_if.h"
#include "../../hal/mercury6/inc/hal_gop.h"
#include "../../hal/common/hal_gop_if.h"
#include "../inc/drv_gop.h"

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

_DrvGopLocalSettingsConfig_t _tGopLocSettings[E_HAL_GOP_ID_MAX];
_DrvGopLocalCscSettingConfig_t _tGopLocCscSetting[E_HAL_GOP_ID_MAX];

static unsigned char _DrvGopExecQueryFunc(HalGopQueryFuncConfig_t *pstQ)
{
    HalGopQuery(pstQ);

    if (pstQ->stOutQ.enQueryRet == E_HAL_QUERY_GOP_OK)
    {
        if (pstQ->stOutQ.pfForSet)
        {
            pstQ->stOutQ.pfForSet(pstQ->stInQ.eGopId, pstQ->stInQ.pCfg);
        }
        if (pstQ->stOutQ.pfForPatch)
        {
            pstQ->stOutQ.pfForPatch(pstQ->stInQ.eGopId, pstQ->stOutQ.pPatch);
        }
    }

    return pstQ->stOutQ.enQueryRet;
}

unsigned char _DrvGopTransId(DrvGopIdType_e eGopId, HalGopIdType_e *pHalId)
{
    unsigned char bRet = TRUE;

    *pHalId = (HalGopIdType_e)eGopId;
    if (!HalGopCheckIdSupport((HalGopIdType_e)eGopId))
    {
        bRet = FALSE;
    }

    return bRet;
}

inline unsigned char _DrvGopTransGwinId(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, HalGopIdType_e *pHalId)
{
    unsigned char bRet = TRUE;

    *pHalId = (HalGopIdType_e)eGopId;
    if (!HalGopCheckIdSupport((HalGopIdType_e)eGopId))
    {
        bRet = FALSE;
    }
    else if (eGwinId >= ((*pHalId < E_HAL_GOP_ID_6) ? E_HAL_GOP_GWIN_ID_NUM : 1))
    {
        bRet = FALSE;
    }

    return bRet;
}

inline HalGopGwinSrcFormat_e _DrvGopTranSrcFmt(DrvGopGwinSrcFmtType_e enType)
{
    HalGopGwinSrcFormat_e enHalType;

    switch (enType)
    {
        case E_DRV_GOP_GWIN_SRC_FMT_RGB1555:
            enHalType = E_HAL_GOP_GWIN_SRC_RGB1555;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_RGB565:
            enHalType = E_HAL_GOP_GWIN_SRC_RGB565;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_ARGB4444:
            enHalType = E_HAL_GOP_GWIN_SRC_ARGB4444;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_2266:
            enHalType = E_HAL_GOP_GWIN_SRC_2266;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE:
            enHalType = E_HAL_GOP_GWIN_SRC_I8_PALETTE;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_ARGB8888:
            enHalType = E_HAL_GOP_GWIN_SRC_ARGB8888;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_ARGB1555:
            enHalType = E_HAL_GOP_GWIN_SRC_ARGB1555;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_ABGR8888:
            enHalType = E_HAL_GOP_GWIN_SRC_ABGR8888;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_UV7Y8:
            enHalType = E_HAL_GOP_GWIN_SRC_UV7Y8;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_UV8Y8:
            enHalType = E_HAL_GOP_GWIN_SRC_UV8Y8;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_RGBA5551:
            enHalType = E_HAL_GOP_GWIN_SRC_RGBA5551;
            break;
        case E_DRV_GOP_GWIN_SRC_FMT_RGBA4444:
            enHalType = E_HAL_GOP_GWIN_SRC_RGBA4444;
            break;
        case E_DRV_GOP_GWIN_SRC_I4_PALETTE:
            enHalType = E_HAL_GOP_GWIN_SRC_I4_PALETTE;
            break;
        case E_DRV_GOP_GWIN_SRC_I2_PALETTE:
            enHalType = E_HAL_GOP_GWIN_SRC_I2_PALETTE;
            break;
        default:
            DRVRGNERR("[%s]Wrong enType=%d", __FUNCTION__, enType);
            CamOsPanic("");
            enHalType = E_HAL_GOP_GWIN_SRC_NOTSUPPORT;
            break;
    }

    if (enHalType == E_HAL_GOP_GWIN_SRC_NOTSUPPORT)
    {
        DRVRGNERR("%s %d: SRC NOTSUPPORT\n", __FUNCTION__, 164);
    }

    return enHalType;
}

unsigned char _DrvGopGwinInit(u8 u8GopIdx)
{
    u8 u8GwinIdx;
    HalGopIdType_e eHalGopId;
    HalGopGwinParamConfig_t tGwinParamCfg;

    for (u8GwinIdx = 0; u8GwinIdx < E_HAL_GOP_GWIN_ID_NUM; u8GwinIdx++)
    {
        if (_DrvGopTransGwinId((DrvGopIdType_e)u8GopIdx, (DrvGopGwinIdType_e)u8GwinIdx, &eHalGopId))
        {
            HalGopSetAlphaPointVal(E_HAL_GOP_GWIN_ALPHA_DEFINE_CONST,
                                   &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.tAlphaVal,
                                   &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8ConstantAlphaVal);
            HalGopSetAlphaPointVal(E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA0,
                                   &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.tAlphaVal,
                                   &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha0Val);
            HalGopSetAlphaPointVal(E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA1,
                                   &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.tAlphaVal,
                                   &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha1Val);

            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].bGwinEn = 0;
            HalGopSetEnableGwin(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, 0);
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.eGwinId = (DrvGopGwinIdType_e)u8GwinIdx;
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.eSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE;
            tGwinParamCfg.eSrcFmt = E_HAL_GOP_GWIN_SRC_I8_PALETTE;
            HalGopSetGwinSrcFmt(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, tGwinParamCfg.eSrcFmt);
            tGwinParamCfg.u32BaseAddr = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.u32BaseAddr = 0;
            tGwinParamCfg.u16Base_XOffset = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.u16Base_XOffset = 0;
            tGwinParamCfg.u32Base_YOffset = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.u32Base_YOffset = 0;
            tGwinParamCfg.tDispWindow.u16X = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.tDisplayWin.u16X = 0;
            tGwinParamCfg.tDispWindow.u16Y = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.tDisplayWin.u16Y = 0;
            tGwinParamCfg.tDispWindow.u16Width = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.tDisplayWin.u16Width = 0;
            tGwinParamCfg.tDispWindow.u16Height = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.tDisplayWin.u16Height = 0;
            HalGopUpdateGwinParam(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, &tGwinParamCfg);
            *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha0Val = 0;
            HalGopSetArgb1555Alpha(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0,
                                   *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha0Val);
            *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha1Val = 0xFF;
            HalGopSetArgb1555Alpha(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1,
                                   *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha1Val);
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.eAlphaType = E_DRV_GOP_GWIN_ALPHA_CONSTANT;
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].u32MemPitch = 0;
            *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8ConstantAlphaVal = 0xFF;
            HalGopSetAlphaBlending(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx,
                                   _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.eAlphaType == E_DRV_GOP_GWIN_ALPHA_CONSTANT,
                                   *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8ConstantAlphaVal);
        }
    }

    return TRUE;
}

inline unsigned char _DrvGopGetForceUpdate(DrvGopIdType_e eGopId)
{
    unsigned char bForceUpdate = FALSE;
    HalGopIdType_e eHalGopId;
    HalGopForceUpdateConfig_t stForceCfg;
    HalGopQueryFuncConfig_t stQ;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        stQ.stInQ.eGopId = eHalGopId;
        stQ.stInQ.enQF = E_HAL_QUERY_GETFORCEUPDATE;
        stQ.stInQ.pCfg = &stForceCfg;
        stQ.stInQ.u32CfgSize = sizeof(HalGopForceUpdateConfig_t);
        if (_DrvGopExecQueryFunc(&stQ) == E_HAL_QUERY_GOP_OK)
        {
            bForceUpdate = stForceCfg.bEn;
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 238);
    }

    return bForceUpdate;
}

unsigned char _DrvGopInit(u8 u8GopIdx, HalGopIdType_e eHalGopId)
{
    HalGopParamConfig_t tParamCfg;

    tParamCfg.eDisplayMode = E_HAL_GOP_DISPLAY_MODE_PROGRESS;
    _tGopLocSettings[u8GopIdx].eGopDispModeSet = E_DRV_GOP_DISPLAY_MD_PROGRESS;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16X = 0;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Y = 0;
    tParamCfg.tStretchWindow.u16X = _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Width = 0;
    tParamCfg.tStretchWindow.u16Y = _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Height = 0;
    tParamCfg.tStretchWindow.u16Width = _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16X = 0;
    tParamCfg.tStretchWindow.u16Height = _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Y = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Width = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Height = 0;
    HalGopUpdateParam(eHalGopId, &tParamCfg);
    _tGopLocSettings[u8GopIdx].eGopOutFmtSet = (DrvGopOutFmtType_e)tParamCfg.eOutFormat;
    _tGopLocSettings[u8GopIdx].bMirror = 0;
    _tGopLocSettings[u8GopIdx].bFlip = 0;
    _tGopLocSettings[u8GopIdx].tGopColorKeySet.bEn = 0;
    _tGopLocSettings[u8GopIdx].tGopColorKeySet.u8R = 0;
    _tGopLocSettings[u8GopIdx].tGopColorKeySet.u8G = 0;
    _tGopLocSettings[u8GopIdx].tGopColorKeySet.u8B = 0;
    HalGopSetColorKey(eHalGopId, (HalGopColorKeyConfig_t *)&_tGopLocSettings[u8GopIdx].tGopColorKeySet, FALSE);
    HalGopSetColorKey(eHalGopId, (HalGopColorKeyConfig_t *)&_tGopLocSettings[u8GopIdx].tGopColorKeySet, TRUE);
    _tGopLocSettings[u8GopIdx].u8GWinNum = E_HAL_GOP_GWIN_ID_NUM;
    _DrvGopGwinInit(u8GopIdx);
    DrvGopInitCscConfig((DrvGopIdType_e)u8GopIdx);

    return TRUE;
}

u8 DrvGopClkDisable(DrvGopIdType_e eGopId, unsigned char bEn)
{
    return 1;
}

u8 DrvGopClkEnable(DrvGopIdType_e eGopId)
{
    return 1;
}

inline u8 DrvGopClkRegister(void)
{
    return 1;
}

u8 DrvGopClkUnregister(void)
{
    return 1;
}

unsigned char DrvGopRgnInit(void)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    u16 u16GopCnt;

    HalGopInit();
    for (u16GopCnt = 0; u16GopCnt < E_DRV_GOP_UNBIND; u16GopCnt++)
    {
        if (_DrvGopTransId((DrvGopIdType_e)u16GopCnt, &eHalGopId))
        {
            DrvGopInitCscConfig((DrvGopIdType_e)u16GopCnt);
            _DrvGopInit((u8)u16GopCnt, eHalGopId);
        }
    }

    return bRet;
}

unsigned char DrvGopRgnInitByType(DrvGopSrcType_e eType)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    u16 u16GopCnt;
    HalGopSrcType_e eHalType = E_HAL_GOP_TYPE_MAX;
    HalGopQueryFuncConfig_t stQ;

    HalGopInit();
    for (u16GopCnt = 0; u16GopCnt < E_DRV_GOP_UNBIND; u16GopCnt++)
    {
        if (_DrvGopTransId((DrvGopIdType_e)u16GopCnt, &eHalGopId))
        {
            stQ.stInQ.eGopId = eHalGopId;
            stQ.stInQ.enQF = E_HAL_QUERY_TRANSGOPIDTOTYPE;
            stQ.stInQ.pCfg = &eHalType;
            stQ.stInQ.u32CfgSize = sizeof(HalGopSrcType_e);
            _DrvGopExecQueryFunc(&stQ);
            if ((eType == E_DRV_GOP_TYPE_SCL && eHalType == E_HAL_GOP_TYPE_SCL)
                || (eType == E_DRV_GOP_TYPE_DISP && eHalType == E_HAL_GOP_TYPE_DISP))
            {
                _DrvGopInit((u8)u16GopCnt, eHalGopId);
            }
        }
    }

    return bRet;
}

unsigned char DrvGopSetBindOsd(void)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    u16 u16GopCnt;

    for (u16GopCnt = 0; u16GopCnt < E_DRV_GOP_UNBIND; u16GopCnt++)
    {
        if (_DrvGopTransId((DrvGopIdType_e)u16GopCnt, &eHalGopId))
        {
            HalGopBindOsd(eHalGopId);
        }
    }

    return bRet;
}

u8 DrvGopGetGwinEnableCount(DrvGopIdType_e eGopId, DrvGopGwinIdType_e *eGwinId)
{
    u8 u8GwinEnCnt = 0;
    u8 u8GwinIdx;

    for (u8GwinIdx = 0; u8GwinIdx < E_HAL_GOP_GWIN_ID_NUM; u8GwinIdx++)
    {
        if (_tGopLocSettings[eGopId].tGwinLocSet[u8GwinIdx].bGwinEn == TRUE)
        {
            *eGwinId = (DrvGopGwinIdType_e)u8GwinIdx;
            u8GwinEnCnt++;
        }
    }

    return u8GwinEnCnt;
}

unsigned char DrvGopRgnSetEnable(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, unsigned char bEn)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    DrvGopGwinIdType_e eDrvGwinId;

    if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) == TRUE)
    {
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].bGwinEn != bEn
            || _DrvGopGetForceUpdate(eGopId))
        {
            if (!DrvGopGetGwinEnableCount(eGopId, &eDrvGwinId) && bEn)
            {
                HalGopEnsureIdle(eHalGopId);
            }
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].bGwinEn = bEn;
            HalGopSetEnableGwin(eHalGopId, (HalGopGwinIdType_e)eGwinId, bEn);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 472);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 478);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopUpdateBufferXoffset(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u16 u16Hoffset)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) == TRUE)
        {
            if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u16Base_XOffset != u16Hoffset
                || _DrvGopGetForceUpdate(eGopId))
            {
                _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u16Base_XOffset = u16Hoffset;
                HalGopUpdateBaseXoffset(eHalGopId, (HalGopGwinIdType_e)eGwinId, u16Hoffset);
            }
            else
            {
                DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 501);
            }
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 508);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopUpdateBase(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u32 u32BaseAddr)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        HalGopMiuSelect(eHalGopId, &u32BaseAddr);
    }
    else
    {
        DRVRGNDBG("%s %d: Fail ID\n", __FUNCTION__, 525);
        return FALSE;
    }

    if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) == TRUE)
    {
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u32BaseAddr != u32BaseAddr
            || _DrvGopGetForceUpdate(eGopId))
        {
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u32BaseAddr = u32BaseAddr;
            HalGopUpdateBase(eHalGopId, (HalGopGwinIdType_e)eGwinId, u32BaseAddr);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 539);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 545);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetMirror(DrvGopIdType_e eGopId, unsigned char bEn)
{
    unsigned char bRet = TRUE;

    DRVRGNHLDBG("%s %d: Not support\n", __FUNCTION__, 556);

    return bRet;
}

unsigned char DrvGopSetFlip(DrvGopIdType_e eGopId, unsigned char bEn)
{
    unsigned char bRet = TRUE;

    DRVRGNHLDBG("%s %d: Not support\n", __FUNCTION__, 584);

    return bRet;
}

unsigned char DrvGopSetMemPitchDirect(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u32 u32MemPitch)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) == TRUE)
    {
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].u32MemPitch != u32MemPitch
            || _DrvGopGetForceUpdate(eGopId))
        {
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].u32MemPitch = u32MemPitch;
            HalGopSetGwinMemPitchDirect(eHalGopId, (HalGopGwinIdType_e)eGwinId, u32MemPitch);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 623);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 629);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetSrcFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopGwinSrcFmtType_e eSrcFmt)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    HalGopGwinSrcFormat_e eHalSrcFmt;

    if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) == TRUE)
    {
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.eSrcFmt != eSrcFmt
            || _DrvGopGetForceUpdate(eGopId))
        {
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.eSrcFmt = eSrcFmt;
            eHalSrcFmt = _DrvGopTranSrcFmt(eSrcFmt);
            if (eHalSrcFmt == E_HAL_GOP_GWIN_SRC_NOTSUPPORT)
            {
                return FALSE;
            }
            HalGopSetGwinSrcFmt(eHalGopId, (HalGopGwinIdType_e)eGwinId, eHalSrcFmt);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 654);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 660);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetAlphaBlending(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopGwinAlphaConfig_t *ptAlphaCfg)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) == TRUE)
    {
        if (ptAlphaCfg->ePixelAlphaType == E_DRV_GOP_GWIN_ARGB1555_DEFINE_NOUSE)
        {
            if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinAblSet.eAlphaType != ptAlphaCfg->eAlphaType
                || *_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8ConstantAlphaVal != ptAlphaCfg->tAlphaVal.u8ConstantAlpahValue
                || _DrvGopGetForceUpdate(eGopId))
            {
                _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinAblSet.eAlphaType = ptAlphaCfg->eAlphaType;
                if (ptAlphaCfg->eAlphaType == E_DRV_GOP_GWIN_ALPHA_CONSTANT)
                {
                    *_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8ConstantAlphaVal = ptAlphaCfg->tAlphaVal.u8ConstantAlpahValue;
                }
                HalGopSetAlphaBlending(eHalGopId, (HalGopGwinIdType_e)eGwinId,
                                       ptAlphaCfg->eAlphaType == E_DRV_GOP_GWIN_ALPHA_CONSTANT,
                                       ptAlphaCfg->tAlphaVal.u8ConstantAlpahValue);
            }
        }
        else if (ptAlphaCfg->ePixelAlphaType == E_DRV_GOP_GWIN_ARGB1555_DEFINE_ALPHA0
                 && (*_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8Argb1555Alpha0Val != ptAlphaCfg->tAlphaVal.u8Argb1555Alpha0Val
                     || _DrvGopGetForceUpdate(eGopId)))
        {
            *_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8Argb1555Alpha0Val = ptAlphaCfg->tAlphaVal.u8Argb1555Alpha0Val;
            HalGopSetArgb1555Alpha(eHalGopId, (HalGopGwinIdType_e)eGwinId, E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0,
                                   ptAlphaCfg->tAlphaVal.u8Argb1555Alpha0Val);
        }
        else if (ptAlphaCfg->ePixelAlphaType == E_DRV_GOP_GWIN_ARGB1555_DEFINE_ALPHA1
                 && (*_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8Argb1555Alpha1Val != ptAlphaCfg->tAlphaVal.u8Argb1555Alpha1Val
                     || _DrvGopGetForceUpdate(eGopId)))
        {
            *_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8Argb1555Alpha1Val = ptAlphaCfg->tAlphaVal.u8Argb1555Alpha1Val;
            HalGopSetArgb1555Alpha(eHalGopId, (HalGopGwinIdType_e)eGwinId, E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1,
                                   ptAlphaCfg->tAlphaVal.u8Argb1555Alpha1Val);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 712);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetColorKey(DrvGopIdType_e eGopId, DrvGopColorKeyConfig_t *ptColorKeyCfg, unsigned char bVYU)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        if (_tGopLocSettings[eGopId].tGopColorKeySet.bEn != ptColorKeyCfg->bEn
            || _tGopLocSettings[eGopId].tGopColorKeySet.u8R != ptColorKeyCfg->u8R
            || _tGopLocSettings[eGopId].tGopColorKeySet.u8G != ptColorKeyCfg->u8G
            || _tGopLocSettings[eGopId].tGopColorKeySet.u8B != ptColorKeyCfg->u8B
            || _DrvGopGetForceUpdate(eGopId))
        {
            _tGopLocSettings[eGopId].tGopColorKeySet.bEn = ptColorKeyCfg->bEn;
            _tGopLocSettings[eGopId].tGopColorKeySet.u8R = ptColorKeyCfg->u8R;
            _tGopLocSettings[eGopId].tGopColorKeySet.u8G = ptColorKeyCfg->u8G;
            _tGopLocSettings[eGopId].tGopColorKeySet.u8B = ptColorKeyCfg->u8B;
            HalGopSetColorKey(eHalGopId, (HalGopColorKeyConfig_t *)ptColorKeyCfg, bVYU);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 739);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 745);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetPaletteRiuOneMem(DrvGopIdType_e eGopId, DrvGopPaletteConfig_t *ptCfg)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        HalGopSetPaletteRiu(eHalGopId, (HalGopPaletteConfig_t *)ptCfg);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 763);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetGwinSizeWithoutFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopWindowConfig_t *ptWinCfg)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    HalGopWindowType_t tHalGwinCfg;
    HalGopGwinSrcFormat_e enType;

    if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) == TRUE)
    {
        tHalGwinCfg.u16X = _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16X = ptWinCfg->u16X;
        tHalGwinCfg.u16Y = _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Y = ptWinCfg->u16Y;
        tHalGwinCfg.u16Width = _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Width = ptWinCfg->u16Width;
        tHalGwinCfg.u16Height = _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Height = ptWinCfg->u16Height;
        enType = _DrvGopTranSrcFmt(_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.eSrcFmt);
        HalGopSetGwinSize(eHalGopId, (HalGopGwinIdType_e)eGwinId, &tHalGwinCfg, enType);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 797);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetStretchWindowSize(DrvGopIdType_e eGopId, DrvGopWindowConfig_t *ptSrcWinCfg, DrvGopWindowConfig_t *ptDstWinCfg)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    HalGopWindowType_t tHalSrcWinCfg, tHalDstWinCfg;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        if (_tGopLocSettings[eGopId].tGopSrcStrWinSet.u16X != ptSrcWinCfg->u16X
            || _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Y != ptSrcWinCfg->u16Y
            || _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Width != ptSrcWinCfg->u16Width
            || _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Height != ptSrcWinCfg->u16Height
            || _tGopLocSettings[eGopId].tGopDstStrWinSet.u16X != ptDstWinCfg->u16X
            || _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Y != ptDstWinCfg->u16Y
            || _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Width != ptDstWinCfg->u16Width
            || _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Height != ptDstWinCfg->u16Height
            || _DrvGopGetForceUpdate(eGopId))
        {
            tHalSrcWinCfg.u16X = _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16X = ptSrcWinCfg->u16X;
            tHalSrcWinCfg.u16Y = _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Y = ptSrcWinCfg->u16Y;
            tHalSrcWinCfg.u16Width = _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Width = ptSrcWinCfg->u16Width;
            tHalSrcWinCfg.u16Height = _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Height = ptSrcWinCfg->u16Height;
            tHalDstWinCfg.u16X = _tGopLocSettings[eGopId].tGopDstStrWinSet.u16X = ptDstWinCfg->u16X;
            tHalDstWinCfg.u16Y = _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Y = ptDstWinCfg->u16Y;
            tHalDstWinCfg.u16Width = _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Width = ptDstWinCfg->u16Width;
            tHalDstWinCfg.u16Height = _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Height = ptDstWinCfg->u16Height;
            HalGopSetStretchWindowSize(eHalGopId, &tHalSrcWinCfg, &tHalDstWinCfg);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 833);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 839);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetAlphaZeroOpaque(DrvGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, DrvGopGwinSrcFmtType_e eSrcFmt)
{
    unsigned char bRet = TRUE;
    unsigned char binv;
    HalGopGwinSrcFormat_e eHalSrcFmt;
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        eHalSrcFmt = _DrvGopTranSrcFmt(eSrcFmt);
        binv = HalGopCheckAlphaZeroOpaque(eHalGopId, bEn, bConAlpha, eHalSrcFmt);
        HalGopSetAlphaInvert(eHalGopId, binv);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 858);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetVideoTimingInfo(DrvGopIdType_e eGopId, DrvGopVideoTimingInfoConfig_t *ptTimingCfg)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    HalGopVideoTimingInfoConfig_t tHalVdTmgCfg;
    HalGopQueryFuncConfig_t stQ;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        tHalVdTmgCfg.u16Htotal = _tGopLocSettings[eGopId].tVideoTiming.u16Htotal = ptTimingCfg->u16Htotal;
        tHalVdTmgCfg.u16Vtotal = _tGopLocSettings[eGopId].tVideoTiming.u16Vtotal = ptTimingCfg->u16Vtotal;
        tHalVdTmgCfg.u16HdeStart = _tGopLocSettings[eGopId].tVideoTiming.u16HdeStart = ptTimingCfg->u16HdeStart;
        tHalVdTmgCfg.u16VdeStart = _tGopLocSettings[eGopId].tVideoTiming.u16VdeStart = ptTimingCfg->u16VdeStart;
        tHalVdTmgCfg.u16Width = _tGopLocSettings[eGopId].tVideoTiming.u16Width = ptTimingCfg->u16Width;
        tHalVdTmgCfg.u16Height = _tGopLocSettings[eGopId].tVideoTiming.u16Height = ptTimingCfg->u16Height;
        tHalVdTmgCfg.bInterlaceMode = _tGopLocSettings[eGopId].tVideoTiming.bInterlaceMode = ptTimingCfg->bInterlaceMode;
        tHalVdTmgCfg.bYuvOutput = _tGopLocSettings[eGopId].tVideoTiming.bYuvOutput = ptTimingCfg->bYuvOutput;
        stQ.stInQ.eGopId = eHalGopId;
        stQ.stInQ.enQF = E_HAL_QUERY_SETVIDEOTIMINGINFO;
        stQ.stInQ.pCfg = &tHalVdTmgCfg;
        stQ.stInQ.u32CfgSize = sizeof(HalGopVideoTimingInfoConfig_t);
        _DrvGopExecQueryFunc(&stQ);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 891);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetCscConfig(DrvGopIdType_e eGopId, DrvGopCscConfig_t *pCscCfg)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    HalGopCscConfig_t tCscCfg;
    HalGopQueryFuncConfig_t stQ;
    unsigned char bChange;
    u8 i;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        if (pCscCfg->u8CoefNum != 10)
        {
            DRVRGNERR("%s %d, CoefNum(%d) != %d\n", __FUNCTION__, 912, pCscCfg->u8CoefNum, 10);
            bRet = FALSE;
        }
        else if (pCscCfg->eType == E_DRV_GOP_CSC_NUM)
        {
            DRVRGNERR("%s %d, CscType(%d) is Not Support\n", __FUNCTION__, 918, pCscCfg->eType);
            bRet = FALSE;
        }
        else
        {
            bChange = 0;
            for (i = 0; i < 10; i++)
            {
                if (pCscCfg->pu16Coef[i] != _tGopLocCscSetting[eGopId].u16Coef[i])
                {
                    bChange = 1;
                    break;
                }
            }

            if (bChange || pCscCfg->eType != _tGopLocCscSetting[eGopId].eType)
            {
                _tGopLocCscSetting[eGopId].eType = pCscCfg->eType;
                memcpy(_tGopLocCscSetting[eGopId].u16Coef, pCscCfg->pu16Coef, sizeof(u16) * 10);

                tCscCfg.eType = pCscCfg->eType == E_DRV_GOP_CSC_Y2R ? E_HAL_GOP_CSC_Y2R :
                                pCscCfg->eType == E_DRV_GOP_CSC_R2Y ? E_HAL_GOP_CSC_R2Y :
                                                                      E_HAL_GOP_CSC_OFF;
                tCscCfg.u8CoefNum = pCscCfg->u8CoefNum;
                tCscCfg.pu16Coef = pCscCfg->pu16Coef;

                DRVRGNDBG("%s %d, Csc:%d, Num:%d\n", __FUNCTION__, 944, pCscCfg->eType, tCscCfg.u8CoefNum);

                stQ.stInQ.eGopId = eHalGopId;
                stQ.stInQ.enQF = E_HAL_QUERY_SETCSCINFO;
                stQ.stInQ.pCfg = &tCscCfg;
                stQ.stInQ.u32CfgSize = sizeof(HalGopCscConfig_t);
                _DrvGopExecQueryFunc(&stQ);
            }
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 958);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopInitCscConfig(DrvGopIdType_e eGopId)
{
    static unsigned char bInit = 0;

    if (!((bInit >> eGopId) & 0x1))
    {
        _tGopLocCscSetting[eGopId].eType = E_DRV_GOP_CSC_OFF;
        memset(_tGopLocCscSetting[eGopId].u16Coef, 0, sizeof(u16) * 10);
        bInit |= (1 << eGopId);
    }

    return TRUE;
}

unsigned char DrvGopSetOutputFormat(DrvGopIdType_e eGopId, DrvGopOutFmtType_e eFmt)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;
    HalGopOutFormatType_e eHalOutputFmt;
    HalGopQueryFuncConfig_t stQ;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        _tGopLocSettings[eGopId].eGopOutFmtSet = eFmt;
        eHalOutputFmt = (eFmt == E_DRV_GOP_OUT_FMT_RGB) ? E_HAL_GOP_OUT_FMT_RGB : E_HAL_GOP_OUT_FMT_YUV;
        stQ.stInQ.eGopId = eHalGopId;
        stQ.stInQ.enQF = E_HAL_QUERY_SETOUTPUTFORMAT;
        stQ.stInQ.pCfg = &eHalOutputFmt;
        stQ.stInQ.u32CfgSize = sizeof(HalGopOutFormatType_e);
        _DrvGopExecQueryFunc(&stQ);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 998);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopCheckAvailable(DrvGopIdType_e eGopId)
{
    HalGopIdType_e eHalGopId;

    return _DrvGopTransId(eGopId, &eHalGopId);
}
