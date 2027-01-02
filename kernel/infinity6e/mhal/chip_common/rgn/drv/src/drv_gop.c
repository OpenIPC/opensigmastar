#include "cam_os_wrapper.h"
#include "../inc/linux/rgn_debug.h"
#include "../../hal/common/hal_rgn_if.h"
#include "../../hal/infinity6e/inc/hal_gop.h"
#include "../../hal/common/hal_gop_if.h"
#include "../inc/drv_gop.h"

static unsigned char _DrvGopExecQueryFunc(HalGopQueryFuncConfig_t *pstQ);
unsigned char _DrvGopTransId(DrvGopIdType_e eGopId, HalGopIdType_e *pHalId);
unsigned char _DrvGopTransGwinId(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, HalGopIdType_e *pHalId);
HalGopGwinSrcFormat_e _DrvGopTranSrcFmt(DrvGopGwinSrcFmtType_e enType);
unsigned char _DrvGopGwinInit(u8 u8GopIdx);
unsigned char _DrvGopInit(u8 u8GopIdx, HalGopIdType_e eHalGopId);
u8 DrvGopClkRegister(void);
u8 DrvGopClkUnregister(void);
unsigned char DrvGopRgnInit(void);
unsigned char DrvGopSetBindOsd(void);
u8 DrvGopGetGwinEnableCount(DrvGopIdType_e eGopId, DrvGopGwinIdType_e *eGwinId);
unsigned char DrvGopRgnSetEnable(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, unsigned char bEn);
unsigned char DrvGopUpdateBufferXoffset(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u16 u16Hoffset);
unsigned char DrvGopUpdateBase(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u32 u32BaseAddr);
unsigned char DrvGopSetMirror(DrvGopIdType_e eGopId, unsigned char bEn);
unsigned char DrvGopSetFlip(DrvGopIdType_e eGopId, unsigned char bEn);
unsigned char DrvGopSetMemPitchDirect(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u32 u32MemPitch);
unsigned char DrvGopSetSrcFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopGwinSrcFmtType_e eSrcFmt);
unsigned char DrvGopSetAlphaBlending(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopGwinAlphaConfig_t *ptAlphaCfg);
unsigned char DrvGopSetColorKey(DrvGopIdType_e eGopId, DrvGopColorKeyConfig_t *ptColorKeyCfg, unsigned char bVYU);
unsigned char DrvGopSetPaletteRiuOneMem(DrvGopIdType_e eGopId, DrvGopPaletteConfig_t *ptCfg);
unsigned char DrvGopSetGwinSizeWithoutFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopWindowConfig_t *ptWinCfg);
unsigned char DrvGopSetStretchWindowSize(DrvGopIdType_e eGopId, DrvGopWindowConfig_t *ptSrcWinCfg, DrvGopWindowConfig_t *ptDstWinCfg);
unsigned char DrvGopSetAlphaZeroOpaque(DrvGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, DrvGopGwinSrcFmtType_e eSrcFmt);
unsigned char DrvGopSetVideoTimingInfo(DrvGopIdType_e eGopId, DrvGopVideoTimingInfoConfig_t *ptTimingCfg);

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

_DrvGopLocalSettingsConfig_t _tGopLocSettings[3];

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
    u8 uVar1;

    *pHalId = eGopId << 4;
    uVar1 = HalGopCheckIdSupport(eGopId << 4);
    return uVar1 != 0;
}

unsigned char _DrvGopTransGwinId(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, HalGopIdType_e *pHalId)
{
    HalGopIdType_e eGopId_00;

    eGopId_00 = (E_DRV_GOP_GWIN_ID_3 < eGwinId) + eGopId * 0x10 + E_HAL_ISPGOP_ID_01;
    *pHalId = eGopId_00;
    if (HalGopCheckIdSupport(eGopId_00) != 0)
    {
        if (eGwinId < 8)
            return 1;
        return 0;
    }
    return 0;
}

HalGopGwinSrcFormat_e _DrvGopTranSrcFmt(DrvGopGwinSrcFmtType_e enType)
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
        DRVRGNERR("%s %d: SRC NOTSUPPORT\n", __FUNCTION__, 162);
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
            HalGopSetAlphaPointVal(E_HAL_GOP_GWIN_ALPHA_DEFINE_CONST, &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.tAlphaVal, &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8ConstantAlphaVal);
            HalGopSetAlphaPointVal(E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA0, &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.tAlphaVal, &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha0Val);
            HalGopSetAlphaPointVal(E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA1, &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.tAlphaVal, &_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha1Val);
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].bGwinEn = 0;
            HalGopSetEnableGwin(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, 0);
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.eGwinId = (DrvGopGwinIdType_e)u8GwinIdx;
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.eSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE;
            tGwinParamCfg.eSrcFmt = E_HAL_GOP_GWIN_SRC_I8_PALETTE;
            tGwinParamCfg.u32BaseAddr = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.u32BaseAddr = 0;
            tGwinParamCfg.u16Base_XOffset = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.u16Base_XOffset = 0;
            tGwinParamCfg.u32Base_YOffset = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.u32Base_YOffset = 0;
            tGwinParamCfg.tDispWindow.u16X = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.tDisplayWin.u16X = 0;
            tGwinParamCfg.tDispWindow.u16Y = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.tDisplayWin.u16Y = 0;
            tGwinParamCfg.tDispWindow.u16Width = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.tDisplayWin.u16Width = 0;
            tGwinParamCfg.tDispWindow.u16Height = _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinGenSet.tDisplayWin.u16Height = 0;
            HalGopUpdateGwinParam(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, &tGwinParamCfg);
            *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha0Val = 0;
            HalGopSetArgb1555Alpha(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0, *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha0Val);
            *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha1Val = 0xFF;
            HalGopSetArgb1555Alpha(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1, *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8Argb1555Alpha1Val);
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.eAlphaType = E_DRV_GOP_GWIN_ALPHA_CONSTANT;
            _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].u32MemPitch = 0;
            *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8ConstantAlphaVal = 0xFF;
            HalGopSetAlphaBlending(eHalGopId, (HalGopGwinIdType_e)u8GwinIdx, _tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].tGwinAblSet.eAlphaType == E_DRV_GOP_GWIN_ALPHA_CONSTANT, *_tGopLocSettings[u8GopIdx].tGwinLocSet[u8GwinIdx].p8ConstantAlphaVal);
        }
    }
    return TRUE;
}

unsigned char _DrvGopInit(u8 u8GopIdx, HalGopIdType_e eHalGopId)
{
    _DrvGopLocalSettingsConfig_t *p_Var1;
    HalGopParamConfig_t tParamCfg;

    tParamCfg.eDisplayMode = E_HAL_GOP_DISPLAY_MODE_PROGRESS;
    _tGopLocSettings[u8GopIdx].eGopDispModeSet = E_DRV_GOP_DISPLAY_MD_PROGRESS;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16X = 0;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Y = 0;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Width = 0;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Height = 0;
    tParamCfg.tStretchWindow.u16X = 0;
    tParamCfg.tStretchWindow.u16Y = 0;
    tParamCfg.tStretchWindow.u16Width = 0;
    tParamCfg.tStretchWindow.u16Height = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16X = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Y = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Width = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Height = 0;
    tParamCfg.eOutFormat = eHalGopId;
    HalGopUpdateParam(eHalGopId,&tParamCfg);
    _tGopLocSettings[u8GopIdx].eGopOutFmtSet = tParamCfg.eOutFormat;
    _tGopLocSettings[u8GopIdx].bMirror = 0;
    _tGopLocSettings[u8GopIdx].bFlip = 0;
    p_Var1 = _tGopLocSettings + u8GopIdx;
    (p_Var1->tGopColorKeySet).bEn = 0;
    (p_Var1->tGopColorKeySet).u8R = 0;
    (p_Var1->tGopColorKeySet).u8G = 0;
    (p_Var1->tGopColorKeySet).u8B = 0;
    HalGopSetColorKey(eHalGopId,(HalGopColorKeyConfig_t *)&_tGopLocSettings[u8GopIdx].tGopColorKeySet, 0);
    HalGopSetColorKey(eHalGopId,(HalGopColorKeyConfig_t *)&_tGopLocSettings[u8GopIdx].tGopColorKeySet, 1);
    _tGopLocSettings[u8GopIdx].u8GWinNum = '\b';
    _DrvGopGwinInit(u8GopIdx);
    return 1;
}

u8 DrvGopClkDisable(DrvGopIdType_e eGopId, unsigned char bEn)
{
    return 1;
}

u8 DrvGopClkEnable(DrvGopIdType_e eGopId)
{
    return 1;
}

u8 DrvGopClkRegister(void)
{
    return 1;
}

u8 DrvGopClkUnregister(void)
{
    return 1;
}

unsigned char DrvGopRgnInit(void)
{
    DrvGopIdType_e eGopId;
    HalGopIdType_e local_c;

    eGopId = E_DRV_GOP_ID_0;
    HalGopInit();
    do
    {
        if (_DrvGopTransId(eGopId,&local_c) != 0)
            _DrvGopInit((u8)eGopId,local_c);
        eGopId = eGopId + E_DRV_GOP_ID_1;
    } while (eGopId != E_DRV_GOP_ID_3);
    return 1;
}

unsigned char DrvGopSetBindOsd(void)
{
    DrvGopIdType_e eGopId;
    HalGopIdType_e local_c;

    eGopId = E_DRV_GOP_ID_0;
    do
    {
        if (_DrvGopTransId(eGopId,&local_c) != 0)
            HalGopBindOsd(local_c);
        eGopId = eGopId + E_DRV_GOP_ID_1;
    } while (eGopId != E_DRV_GOP_ID_3);
    return 1;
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
    u8 uVar1;
    HalGopIdType_e local_20;
    DrvGopGwinIdType_e eDrvGwinId;

    uVar1 = _DrvGopTransGwinId(eGopId,eGwinId,&local_20);
    if (uVar1 == 1)
    {
        uVar1 = 1;
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].bGwinEn != bEn)
        {
            if ((DrvGopGetGwinEnableCount(eGopId,&eDrvGwinId) == 0) && (bEn != 0))
                HalGopEnsureIdle(local_20);
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].bGwinEn = bEn;
            HalGopSetEnableGwin(local_20,eGwinId,bEn);
        }
        else if (gbrgndbglv & 0x4)
            CamOsPrintf("\0017%s %d: Not need to exec\n", __FUNCTION__, 0x19a);
    }
    else
    {
        uVar1 = 0;
        CamOsPrintf("\0014%s %d: Fail ID\n", __FUNCTION__, 0x1a0);
    }
    return uVar1;
}

unsigned char DrvGopUpdateBufferXoffset(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u16 u16Hoffset)
{
    u8 uVar1;
    HalGopIdType_e local_1c;

    uVar1 = _DrvGopTransId(eGopId,&local_1c);
    if (uVar1 == 1)
    {
        uVar1 = _DrvGopTransGwinId(eGopId,eGwinId,&local_1c);
        if (uVar1 == 1)
        {
            uVar1 = 1;
            if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u16Base_XOffset != u16Hoffset)
            {
                _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u16Base_XOffset = u16Hoffset;
                HalGopUpdateBaseXoffset(local_1c,eGwinId,u16Hoffset);
            }
            else if (gbrgndbglv & 0x4)
                CamOsPrintf("\0017%s %d: Not need to exec\n", __FUNCTION__, 0x1b6);
        }
        else
            uVar1 = 1;
    }
    else
    {
        uVar1 = 0;
        CamOsPrintf("\0014%s %d: Fail ID\n", __FUNCTION__, 0x1bd);
    }
    return uVar1;
}

unsigned char DrvGopUpdateBase(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u32 u32BaseAddr)
{
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        HalGopMiuSelect(eHalGopId, &u32BaseAddr);
    }
    else
    {
        DRVRGNDBG("%s %d: Fail ID\n", __FUNCTION__, 462);
        return FALSE;
    }
    if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) != TRUE)
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 475);
        return FALSE;
    }
    if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u32BaseAddr != u32BaseAddr)
    {
        _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u32BaseAddr = u32BaseAddr;
        HalGopUpdateBase(eHalGopId, (HalGopGwinIdType_e)eGwinId, u32BaseAddr);
    }
    else
        DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 481);
    return TRUE;
}

unsigned char DrvGopSetMirror(DrvGopIdType_e eGopId, unsigned char bEn)
{
    unsigned char bRet = TRUE;

    DRVRGNHLDBG("%s %d: Not support\n", __FUNCTION__, 492);
    return bRet;
}

unsigned char DrvGopSetFlip(DrvGopIdType_e eGopId, unsigned char bEn)
{
    unsigned char bRet = TRUE;

    DRVRGNHLDBG("%s %d: Not support\n", __FUNCTION__, 520);
    return bRet;
}

unsigned char DrvGopSetMemPitchDirect(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u32 u32MemPitch)
{
    u8 uVar1;
    HalGopIdType_e local_1c;

    uVar1 = _DrvGopTransGwinId(eGopId,eGwinId,&local_1c);
    if (uVar1 == 1)
    {
        uVar1 = 1;
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].u32MemPitch != u32MemPitch)
        {
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].u32MemPitch = u32MemPitch;
            HalGopSetGwinMemPitchDirect(local_1c,eGwinId,u32MemPitch);
        }
        else if (gbrgndbglv & 0x4)
            CamOsPrintf("\0017%s %d: Not need to exec\n", __FUNCTION__, 0x22e);
    }
    else
    {
        uVar1 = 0;
        CamOsPrintf("\0014%s %d: Fail ID\n", __FUNCTION__, 0x234);
    }
    return uVar1;
}

unsigned char DrvGopSetSrcFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopGwinSrcFmtType_e eSrcFmt)
{
    HalGopIdType_e eHalGopId;
    HalGopGwinSrcFormat_e eHalSrcFmt;

    if (_DrvGopTransGwinId(eGopId, eGwinId, &eHalGopId) == TRUE)
    {
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.eSrcFmt != eSrcFmt)
        {
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.eSrcFmt = eSrcFmt;
            eHalSrcFmt = _DrvGopTranSrcFmt(eSrcFmt);
            if (eHalSrcFmt==E_HAL_GOP_GWIN_SRC_NOTSUPPORT)
                return FALSE;
            HalGopSetGwinSrcFmt(eHalGopId, (HalGopGwinIdType_e)eGwinId, eHalSrcFmt);
        }
        else
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 588);
        return TRUE;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 594);
    return FALSE;
}

unsigned char DrvGopSetAlphaBlending(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopGwinAlphaConfig_t *ptAlphaCfg)
{
    u8 uVar1;
    u8 *puVar3;
    HalGopGwinArgb1555Def_e eAlphaType;
    u8 u8AlphaVal;
    HalGopIdType_e local_1c;

    local_1c = (HalGopIdType_e)eGwinId;
    uVar1 = _DrvGopTransGwinId(eGopId,eGwinId,&local_1c);
    if (uVar1 == 1)
    {
        uVar1 = 1;
        if (ptAlphaCfg->ePixelAlphaType == E_DRV_GOP_GWIN_ARGB1555_DEFINE_NOUSE)
        {
            if ((_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinAblSet.eAlphaType != ptAlphaCfg->eAlphaType) || (*_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8ConstantAlphaVal != (ptAlphaCfg->tAlphaVal).u8ConstantAlpahValue))
            {
                _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinAblSet.eAlphaType = ptAlphaCfg->eAlphaType;
                if (ptAlphaCfg->eAlphaType == E_DRV_GOP_GWIN_ALPHA_CONSTANT)
                    *_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8ConstantAlphaVal = (ptAlphaCfg->tAlphaVal).u8ConstantAlpahValue;
                HalGopSetAlphaBlending (local_1c,eGwinId,ptAlphaCfg->eAlphaType == E_DRV_GOP_GWIN_ALPHA_CONSTANT, (ptAlphaCfg->tAlphaVal).u8ConstantAlpahValue);
            }
        }
        else
        {
            if (ptAlphaCfg->ePixelAlphaType == E_DRV_GOP_GWIN_ARGB1555_DEFINE_ALPHA0)
            {
                u8AlphaVal = (ptAlphaCfg->tAlphaVal).u8Argb1555Alpha0Val;
                puVar3 = _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8Argb1555Alpha0Val;
                if (*puVar3 == u8AlphaVal)
                    return 1;
                *puVar3 = u8AlphaVal;
                eAlphaType = E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0;
            }
            else
            {
                if (ptAlphaCfg->ePixelAlphaType != E_DRV_GOP_GWIN_ARGB1555_DEFINE_ALPHA1)
                    return 1;
                u8AlphaVal = (ptAlphaCfg->tAlphaVal).u8Argb1555Alpha1Val;
                puVar3 = _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8Argb1555Alpha1Val;
                if (*puVar3 == u8AlphaVal)
                    return 1;
                *puVar3 = u8AlphaVal;
                eAlphaType = E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1;
            }
            HalGopSetArgb1555Alpha(local_1c,eGwinId,eAlphaType,u8AlphaVal);
        }
    }
    else
    {
        uVar1 = 0;
        CamOsPrintf("\0014%s %d: Fail ID\n", __FUNCTION__, 0x283);
    }
    return uVar1;
}

unsigned char DrvGopSetColorKey(DrvGopIdType_e eGopId, DrvGopColorKeyConfig_t *ptColorKeyCfg, unsigned char bVYU)
{
    u8 uVar1;
    DrvGopColorKeyConfig_t *local_1c;

    local_1c = ptColorKeyCfg;
    uVar1 = _DrvGopTransId(eGopId,(HalGopIdType_e *)&local_1c);
    if (uVar1 == 1)
    {
        uVar1 = 1;
        if (_tGopLocSettings[eGopId].tGopColorKeySet.bEn != ptColorKeyCfg->bEn || _tGopLocSettings[eGopId].tGopColorKeySet.u8R != ptColorKeyCfg->u8R || _tGopLocSettings[eGopId].tGopColorKeySet.u8G != ptColorKeyCfg->u8G || _tGopLocSettings[eGopId].tGopColorKeySet.u8B != ptColorKeyCfg->u8B)
        {
            _tGopLocSettings[eGopId].tGopColorKeySet.bEn = ptColorKeyCfg->bEn;
            _tGopLocSettings[eGopId].tGopColorKeySet.u8R = ptColorKeyCfg->u8R;
            _tGopLocSettings[eGopId].tGopColorKeySet.u8G = ptColorKeyCfg->u8G;
            _tGopLocSettings[eGopId].tGopColorKeySet.u8B = ptColorKeyCfg->u8B;
            HalGopSetColorKey((HalGopIdType_e)local_1c,(HalGopColorKeyConfig_t *)ptColorKeyCfg,bVYU);
        }
        else if (gbrgndbglv & 0x4)
            CamOsPrintf("\0017%s %d: Not need to exec\n", __FUNCTION__, 0x29d);
    }
    else
    {
        uVar1 = 0;
        CamOsPrintf("\0014%s %d: Fail ID\n", __FUNCTION__, 0x2a3);
    }
    return uVar1;
}

unsigned char DrvGopSetPaletteRiuOneMem(DrvGopIdType_e eGopId, DrvGopPaletteConfig_t *ptCfg)
{
    unsigned char bRet = TRUE;
    HalGopIdType_e eHalGopId;

    if (_DrvGopTransId(eGopId, &eHalGopId) == TRUE)
    {
        HalGopSetPaletteRiu(eHalGopId, (HalGopPaletteConfig_t *)ptCfg);
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 693);
    return FALSE;
}

unsigned char DrvGopSetGwinSizeWithoutFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopWindowConfig_t *ptWinCfg)
{
    u8 uVar1;
    HalGopGwinSrcFormat_e eSrcFmt;
    HalGopIdType_e local_24;
    HalGopWindowType_t tHalGwinCfg;

    uVar1 = _DrvGopTransGwinId(eGopId,eGwinId,&local_24);
    if (uVar1 == 1)
    {
        tHalGwinCfg.u16X = ptWinCfg->u16X;
        uVar1 = 1;
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16X != tHalGwinCfg.u16X || _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Y != ptWinCfg->u16Y || _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Width != ptWinCfg->u16Width || _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Height != ptWinCfg->u16Height)
        {
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16X = tHalGwinCfg.u16X;
            tHalGwinCfg.u16Y = ptWinCfg->u16Y;
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Y = tHalGwinCfg.u16Y;
            tHalGwinCfg.u16Width = ptWinCfg->u16Width;
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Width = tHalGwinCfg.u16Width;
            tHalGwinCfg.u16Height = ptWinCfg->u16Height;
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Height = tHalGwinCfg.u16Height;
            eSrcFmt = _DrvGopTranSrcFmt(_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.eSrcFmt);
            HalGopSetGwinSize(local_24,eGwinId,&tHalGwinCfg,eSrcFmt);
        }
        else if (gbrgndbglv & 0x4)
            CamOsPrintf("\0017%s %d: Not need to exec\n", __FUNCTION__, 0x2d1);
    }
    else
    {
        uVar1 = 0;
        CamOsPrintf("\0014%s %d: Fail ID\n", __FUNCTION__, 0x2d7);
    }
    return uVar1;
}

unsigned char DrvGopSetStretchWindowSize(DrvGopIdType_e eGopId, DrvGopWindowConfig_t *ptSrcWinCfg, DrvGopWindowConfig_t *ptDstWinCfg)
{
    u8 uVar1;
    HalGopIdType_e local_2c;
    HalGopWindowType_t tHalSrcWinCfg;
    HalGopWindowType_t tHalDstWinCfg;

    uVar1 = _DrvGopTransId(eGopId,&local_2c);
    if (uVar1 == 1)
    {
        tHalSrcWinCfg.u16X = ptSrcWinCfg->u16X;
        uVar1 = 1;
        if (_tGopLocSettings[eGopId].tGopSrcStrWinSet.u16X != tHalSrcWinCfg.u16X || _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Y != ptSrcWinCfg->u16Y || _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Width != ptSrcWinCfg->u16Width || _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Height != ptSrcWinCfg->u16Height || _tGopLocSettings[eGopId].tGopDstStrWinSet.u16X != ptDstWinCfg->u16X || _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Y != ptDstWinCfg->u16Y || _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Width != ptDstWinCfg->u16Width || _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Height != ptDstWinCfg->u16Height)
        {
            _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16X = tHalSrcWinCfg.u16X;
            tHalSrcWinCfg.u16Y = ptSrcWinCfg->u16Y;
            _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Y = tHalSrcWinCfg.u16Y;
            tHalSrcWinCfg.u16Width = ptSrcWinCfg->u16Width;
            _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Width = tHalSrcWinCfg.u16Width;
            tHalSrcWinCfg.u16Height = ptSrcWinCfg->u16Height;
            _tGopLocSettings[eGopId].tGopSrcStrWinSet.u16Height = tHalSrcWinCfg.u16Height;
            tHalDstWinCfg.u16X = ptDstWinCfg->u16X;
            _tGopLocSettings[eGopId].tGopDstStrWinSet.u16X = tHalDstWinCfg.u16X;
            tHalDstWinCfg.u16Y = ptDstWinCfg->u16Y;
            _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Y = tHalDstWinCfg.u16Y;
            tHalDstWinCfg.u16Width = ptDstWinCfg->u16Width;
            _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Width = tHalDstWinCfg.u16Width;
            tHalDstWinCfg.u16Height = ptDstWinCfg->u16Height;
            _tGopLocSettings[eGopId].tGopDstStrWinSet.u16Height = tHalDstWinCfg.u16Height;
            HalGopSetStretchWindowSize(local_2c,&tHalSrcWinCfg,&tHalDstWinCfg);
        }
        else if (gbrgndbglv & 0x4)
            CamOsPrintf("\0017%s %d: Not need to exec\n", __FUNCTION__, 0x2fa);
    }
    else
    {
        uVar1 = 0;
        CamOsPrintf("\0014%s %d: Fail ID\n", __FUNCTION__, 0x300);
    }
    return uVar1;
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
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 787);
    return FALSE;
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
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 821);
    return FALSE;
}

