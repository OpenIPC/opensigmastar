#include "../../hal/infinity6b0/inc/hal_gop.h"
#include "../../hal/common/hal_gop_if.h"
#include "../inc/drv_gop.h"
#include "../inc/linux/rgn_debug.h"
#include "cam_os_wrapper.h"
#include "../../hal/common/hal_rgn_if.h"

unsigned char _DrvGopTransId(DrvGopIdType_e eGopId, HalGopIdType_e *pHalId);
unsigned char _DrvGopTransGwinId(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, HalGopIdType_e *pHalId);
HalGopGwinSrcFormat_e _DrvGopTranSrcFmt(DrvGopGwinSrcFmtType_e enType);
unsigned char _DrvGopGwinInit(unsigned char u8GopIdx);
unsigned char _DrvGopInit(unsigned char u8GopIdx, HalGopIdType_e eHalGopId);
unsigned char DrvGopClkDisable(DrvGopIdType_e eGopId, unsigned char bEn);
unsigned char DrvGopClkEnable(DrvGopIdType_e eGopId);
unsigned char DrvGopClkRegister(void);
unsigned char DrvGopClkUnregister(void);
unsigned char DrvGopRgnInit(void);
unsigned char DrvGopSetBindOsd(void);
unsigned char DrvGopGetGwinEnableCount(DrvGopIdType_e eGopId, DrvGopGwinIdType_e *eGwinId);
unsigned char DrvGopRgnSetEnable(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, unsigned char bEn);
unsigned char DrvGopUpdateBufferXoffset(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, short unsigned int u16Hoffset);
unsigned char DrvGopUpdateBase(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, unsigned int u32BaseAddr);
unsigned char DrvGopSetMirror(DrvGopIdType_e eGopId, unsigned char bEn);
unsigned char DrvGopSetFlip(DrvGopIdType_e eGopId, unsigned char bEn);
unsigned char DrvGopSetMemPitchDirect(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, unsigned int u32MemPitch);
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

_DrvGopLocalSettingsConfig_t _tGopLocSettings[4];

unsigned char _DrvGopTransId(DrvGopIdType_e eGopId, HalGopIdType_e *pHalId)
{
    u8 uVar1;

    *pHalId = eGopId << 4;
    uVar1 = HalGopCheckIdSupport(eGopId << 4);
    return uVar1 != 0;
}

unsigned char _DrvGopTransGwinId(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, HalGopIdType_e *pHalId)
{
    u8 uVar1;
    u8 uVar2;
    HalGopIdType_e eGopId_00;

    eGopId_00 = eGopId * 0x10 + E_HAL_ISPGOP_ID_01;
    *pHalId = eGopId_00;
    uVar1 = HalGopCheckIdSupport(eGopId_00);
    uVar2 = 0;
    if (uVar1 != 0)
    {
        if (eGwinId < E_DRV_GOP_GWIN_ID_4)
        {
            uVar2 = 1;
        }
        else
        {
            uVar2 = 0;
        }
    }
    return uVar2;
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

unsigned char _DrvGopGwinInit(unsigned char u8GopIdx)
{
    u8 uVar1;
    u8 *puVar2;
    HalGopGwinAlphaVal_t *tAlphaVal;
    HalGopGwinIdType_e eGwinId;
    HalGopIdType_e eHalGopId;
    HalGopGwinParamConfig_t tGwinParamCfg;

    eGwinId = E_HAL_GOP_GWIN_ID_0;
    tAlphaVal = &_tGopLocSettings[u8GopIdx].tGwinLocSet[0].tGwinAblSet.tAlphaVal;
    do
    {
        uVar1 = _DrvGopTransGwinId((u32)u8GopIdx,eGwinId,&eHalGopId);
        if (uVar1 != 0)
        {
            HalGopSetAlphaPointVal (E_HAL_GOP_GWIN_ALPHA_DEFINE_CONST,tAlphaVal, (u8 **)&tAlphaVal[2].u8Argb1555Alpha1Val);
            HalGopSetAlphaPointVal(E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA0,tAlphaVal,(u8 **)(tAlphaVal + 4)) ;
            HalGopSetAlphaPointVal (E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA1,tAlphaVal, (u8 **)&tAlphaVal[5].u8Argb1555Alpha0Val);
            tAlphaVal[-0xe].u8Argb1555Alpha1Val = 0;
            HalGopSetEnableGwin(eHalGopId,eGwinId,0);
            *(HalGopGwinIdType_e *)(tAlphaVal + -0xc) = eGwinId;
            *(u32 *)&tAlphaVal[-0xb].u8Argb1555Alpha0Val = 4;
            tGwinParamCfg.eSrcFmt = _DrvGopTranSrcFmt(E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE);
            *(u32 *)&tAlphaVal[-7].u8Argb1555Alpha0Val = 0;
            *(u16 *)&tAlphaVal[-6].u8Argb1555Alpha1Val = 0;
            *(u32 *)(tAlphaVal + -4) = 0;
            *(u16 *)&tAlphaVal[-10].u8Argb1555Alpha1Val = 0;
            tAlphaVal[-0xffffffff00000009].u8Argb1555Alpha0Val = 0;
            tAlphaVal[-0xffffffff00000009].u8Argb1555Alpha1Val = 0;
            tAlphaVal[-0xffffffff00000008].u8ConstantAlpahValue = 0;
            tAlphaVal[-0xffffffff00000008].u8Argb1555Alpha0Val = 0;
            *(u16 *)&tAlphaVal[-8].u8Argb1555Alpha1Val = 0;
            tGwinParamCfg.u32BaseAddr = 0;
            tGwinParamCfg.u16Base_XOffset = 0;
            tGwinParamCfg.u32Base_YOffset = 0;
            tGwinParamCfg.tDispWindow.u16X = 0;
            tGwinParamCfg.tDispWindow.u16Y = 0;
            tGwinParamCfg.tDispWindow.u16Width = 0;
            tGwinParamCfg.tDispWindow.u16Height = 0;
            HalGopUpdateGwinParam(eHalGopId,eGwinId,&tGwinParamCfg);
            **(u8 **)(tAlphaVal + 4) = 0;
            HalGopSetArgb1555Alpha (eHalGopId,eGwinId,E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0,**(u8 **)(tAlphaVal + 4) );
            **(u8 **)&tAlphaVal[5].u8Argb1555Alpha0Val = 0xff;
            HalGopSetArgb1555Alpha (eHalGopId,eGwinId,E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1, **(u8 **)&tAlphaVal[5].u8Argb1555Alpha0Val);
            puVar2 = *(u8 **)&tAlphaVal[2].u8Argb1555Alpha1Val;
            *(u32 *)&tAlphaVal[-3].u8Argb1555Alpha0Val = 0;
            *(u32 *)&tAlphaVal[1].u8Argb1555Alpha0Val = 0;
            *puVar2 = 0xff;
            HalGopSetAlphaBlending (eHalGopId,eGwinId,*(int *)&tAlphaVal[-3].u8Argb1555Alpha0Val == 0, **(u8 **)&tAlphaVal[2].u8Argb1555Alpha1Val);
        }
        eGwinId = eGwinId + E_HAL_GOP_GWIN_ID_1;
        tAlphaVal = tAlphaVal + 0x14;
    } while (eGwinId != E_HAL_GOP_GWIN_ID_NUM);
    return 1;
}

unsigned char _DrvGopInit(unsigned char u8GopIdx, HalGopIdType_e eHalGopId)
{
    HalGopParamConfig_t tParamCfg;

    tParamCfg.eDisplayMode = E_HAL_GOP_DISPLAY_MODE_PROGRESS;
    _tGopLocSettings[u8GopIdx].eGopDispModeSet = E_DRV_GOP_DISPLAY_MD_PROGRESS;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16X = 0;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Y = 0;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Width = 0;
    _tGopLocSettings[u8GopIdx].tGopSrcStrWinSet.u16Height = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16X = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Y = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Width = 0;
    _tGopLocSettings[u8GopIdx].tGopDstStrWinSet.u16Height = 0;
    tParamCfg.tStretchWindow.u16X = 0;
    tParamCfg.tStretchWindow.u16Y = 0;
    tParamCfg.tStretchWindow.u16Width = 0;
    tParamCfg.tStretchWindow.u16Height = 0;
    HalGopUpdateParam(eHalGopId,&tParamCfg);
    _tGopLocSettings[u8GopIdx].bMirror = 0;
    _tGopLocSettings[u8GopIdx].bFlip = 0;
    _tGopLocSettings[u8GopIdx].eGopOutFmtSet = tParamCfg.eOutFormat;
    _tGopLocSettings[u8GopIdx].tGopColorKeySet.bEn = 0;
    _tGopLocSettings[u8GopIdx].tGopColorKeySet.u8R = 0;
    _tGopLocSettings[u8GopIdx].tGopColorKeySet.u8G = 0;
    _tGopLocSettings[u8GopIdx].tGopColorKeySet.u8B = 0;
    HalGopSetColorKey(eHalGopId,(HalGopColorKeyConfig_t *)&_tGopLocSettings[u8GopIdx].tGopColorKeySet, 0);
    HalGopSetColorKey(eHalGopId,(HalGopColorKeyConfig_t *)&_tGopLocSettings[u8GopIdx].tGopColorKeySet, 1);
    _tGopLocSettings[u8GopIdx].u8GWinNum = 4;
    _DrvGopGwinInit(u8GopIdx);
    return 1;
}

unsigned char DrvGopClkDisable(DrvGopIdType_e eGopId, unsigned char bEn)
{
    return 1;
}

unsigned char DrvGopClkEnable(DrvGopIdType_e eGopId)
{
    return 1;
}

unsigned char DrvGopClkRegister(void)
{
    return 1;
}

unsigned char DrvGopClkUnregister(void)
{
    return 1;
}

unsigned char DrvGopRgnInit(void)
{
    u8 uVar1;
    DrvGopIdType_e eGopId;
    HalGopIdType_e eHalGopId;

    HalGopInit();
    eGopId = E_DRV_GOP_ID_0;
    do
    {
        uVar1 = _DrvGopTransId(eGopId,&eHalGopId);
        if (uVar1 != 0)
        {
            _DrvGopInit((u8)eGopId,eHalGopId);
        }
        eGopId = eGopId + E_DRV_GOP_ID_1;
    } while (eGopId != E_DRV_GOP_ID_4);
    return 1;
}

unsigned char DrvGopSetBindOsd(void)
{
    u8 uVar1;
    DrvGopIdType_e eGopId;
    HalGopIdType_e eHalGopId;

    eGopId = E_DRV_GOP_ID_0;
    do
    {
        uVar1 = _DrvGopTransId(eGopId,&eHalGopId);
        if (uVar1 != 0)
        {
            HalGopBindOsd(eHalGopId);
        }
        eGopId = eGopId + E_DRV_GOP_ID_1;
    } while (eGopId != E_DRV_GOP_ID_4);
    return 1;
}

unsigned char DrvGopGetGwinEnableCount(DrvGopIdType_e eGopId, DrvGopGwinIdType_e *eGwinId)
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

    local_20 = eGopId;
    eDrvGwinId = eGwinId;
    uVar1 = _DrvGopTransGwinId(eGopId,eGwinId,&local_20);
    if (uVar1 == 1)
    {
        if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].bGwinEn == bEn)
        {
            if (-1 < (int)((u32)gbrgndbglv << 0x1d))
            {
                return 1;
            }
            CamOsPrintf("\0017%s %d: Not need to exec\n",__FUNCTION__,0x19a);
        }
        else
        {
            uVar1 = DrvGopGetGwinEnableCount(eGopId,&eDrvGwinId);
            if ((uVar1 == 0) && (bEn != 0))
            {
                HalGopEnsureIdle(local_20);
            }
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].bGwinEn = bEn;
            HalGopSetEnableGwin(local_20,eGwinId,bEn);
        }
        uVar1 = 1;
    }
    else
    {
        CamOsPrintf("\0014%s %d: Fail ID\n",__FUNCTION__,0x1a0);
        uVar1 = 0;
    }
    return uVar1;
}

unsigned char DrvGopUpdateBufferXoffset(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, short unsigned int u16Hoffset)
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

unsigned char DrvGopUpdateBase(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, unsigned int u32BaseAddr)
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
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 481);
        return FALSE;
    }
    if (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u32BaseAddr != u32BaseAddr)
    {
        _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.u32BaseAddr = u32BaseAddr;
        HalGopUpdateBase(eHalGopId, (HalGopGwinIdType_e)eGwinId, u32BaseAddr);
    }
    else
        DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 475);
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

unsigned char DrvGopSetMemPitchDirect(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, unsigned int u32MemPitch)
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
    u8 *puVar2;
    DrvGopGwinArgb1555Def_e DVar3;
    HalGopIdType_e local_1c;

    local_1c = eGwinId;
    uVar1 = _DrvGopTransGwinId(eGopId,eGwinId,&local_1c);
    if (uVar1 == 1)
    {
        DVar3 = ptAlphaCfg->ePixelAlphaType;
        if (DVar3 == E_DRV_GOP_GWIN_ARGB1555_DEFINE_NOUSE)
        {
            if ((_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinAblSet.eAlphaType != ptAlphaCfg->eAlphaType) || (*_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8ConstantAlphaVal != (ptAlphaCfg->tAlphaVal).u8ConstantAlpahValue))
            {
                _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinAblSet.eAlphaType = ptAlphaCfg->eAlphaType;
                if (ptAlphaCfg->eAlphaType == E_DRV_GOP_GWIN_ALPHA_CONSTANT)
                {
                    *_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8ConstantAlphaVal = (ptAlphaCfg->tAlphaVal).u8ConstantAlpahValue;
                }
                HalGopSetAlphaBlending (local_1c,eGwinId,ptAlphaCfg->eAlphaType == E_DRV_GOP_GWIN_ALPHA_CONSTANT, (ptAlphaCfg->tAlphaVal).u8ConstantAlpahValue);
            }
        }
        else if (DVar3 == E_DRV_GOP_GWIN_ARGB1555_DEFINE_ALPHA0)
        {
            uVar1 = (ptAlphaCfg->tAlphaVal).u8Argb1555Alpha0Val;
            puVar2 = _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8Argb1555Alpha0Val;
            if (*puVar2 != uVar1)
            {
                *puVar2 = uVar1;
                HalGopSetArgb1555Alpha (local_1c,eGwinId,E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0, (ptAlphaCfg->tAlphaVal).u8Argb1555Alpha0Val);
            }
        }
        else if (DVar3 == E_DRV_GOP_GWIN_ARGB1555_DEFINE_ALPHA1)
        {
            uVar1 = (ptAlphaCfg->tAlphaVal).u8Argb1555Alpha1Val;
            puVar2 = _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].p8Argb1555Alpha1Val;
            if (*puVar2 != uVar1)
            {
                *puVar2 = uVar1;
                HalGopSetArgb1555Alpha (local_1c,eGwinId,E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1, (ptAlphaCfg->tAlphaVal).u8Argb1555Alpha1Val);
            }
            return 1;
        }
        uVar1 = 1;
    }
    else
    {
        CamOsPrintf("\0014%s %d: Fail ID\n",__FUNCTION__,0x283);
        uVar1 = 0;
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
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 693);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvGopSetGwinSizeWithoutFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopWindowConfig_t *ptWinCfg)
{
    u16 uVar1;
    u8 uVar2;
    HalGopGwinSrcFormat_e eSrcFmt;
    HalGopIdType_e local_24;
    HalGopWindowType_t tHalGwinCfg;

    local_24 = eGwinId;
    *(u32 *)&tHalGwinCfg = ptWinCfg;
    uVar2 = _DrvGopTransGwinId(eGopId,eGwinId,&local_24);
    if (uVar2 == 1)
    {
        uVar1 = ptWinCfg->u16X;
        if ((((_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16X == uVar1) && (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Y == ptWinCfg->u16Y)) && (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Width == ptWinCfg->u16Width)) && (_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Height == ptWinCfg->u16Height))
        {
            if (-1 < (int)((u32)gbrgndbglv << 0x1d))
            {
                return 1;
            }
            CamOsPrintf("\0017%s %d: Not need to exec\n",__FUNCTION__,0x2d1);
        }
        else
        {
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16X = uVar1;
            tHalGwinCfg.u16Y = ptWinCfg->u16Y;
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Y = tHalGwinCfg.u16Y;
            tHalGwinCfg.u16X = uVar1;
            tHalGwinCfg.u16Width = ptWinCfg->u16Width;
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Width = tHalGwinCfg.u16Width;
            tHalGwinCfg.u16Height = ptWinCfg->u16Height;
            _tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.tDisplayWin.u16Height = tHalGwinCfg.u16Height;
            eSrcFmt = _DrvGopTranSrcFmt(_tGopLocSettings[eGopId].tGwinLocSet[eGwinId].tGwinGenSet.eSrcFmt) ;
            HalGopSetGwinSize(local_24,eGwinId,&tHalGwinCfg,eSrcFmt);
        }
        uVar2 = 1;
    }
    else
    {
        CamOsPrintf("\0014%s %d: Fail ID\n",__FUNCTION__,0x2d7);
        uVar2 = 0;
    }
    return uVar2;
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
    u8 uVar1;
    HalGopIdType_e local_44;
    HalGopVideoTimingInfoConfig_t tHalVdTmgCfg;
    HalGopQueryFuncConfig_t stQ;

    uVar1 = _DrvGopTransId(eGopId,&local_44);
    if (uVar1 == 1)
    {
        tHalVdTmgCfg.u16Htotal = ptTimingCfg->u16Htotal;
        stQ.stInQ.eGopId = local_44;
        _tGopLocSettings[eGopId].tVideoTiming.u16Htotal = tHalVdTmgCfg.u16Htotal;
        tHalVdTmgCfg.u16Vtotal = ptTimingCfg->u16Vtotal;
        stQ.stInQ.enQF = E_HAL_QUERY_SETVIDEOTIMINGINFO;
        stQ.stInQ.pCfg = &tHalVdTmgCfg;
        _tGopLocSettings[eGopId].tVideoTiming.u16Vtotal = tHalVdTmgCfg.u16Vtotal;
        tHalVdTmgCfg.u16HdeStart = ptTimingCfg->u16HdeStart;
        stQ.stInQ.u32CfgSize = 0xe;
        _tGopLocSettings[eGopId].tVideoTiming.u16HdeStart = tHalVdTmgCfg.u16HdeStart;
        tHalVdTmgCfg.u16VdeStart = ptTimingCfg->u16VdeStart;
        _tGopLocSettings[eGopId].tVideoTiming.u16VdeStart = tHalVdTmgCfg.u16VdeStart;
        tHalVdTmgCfg.u16Width = ptTimingCfg->u16Width;
        _tGopLocSettings[eGopId].tVideoTiming.u16Width = tHalVdTmgCfg.u16Width;
        tHalVdTmgCfg.u16Height = ptTimingCfg->u16Height;
        _tGopLocSettings[eGopId].tVideoTiming.u16Height = tHalVdTmgCfg.u16Height;
        tHalVdTmgCfg.bInterlaceMode = ptTimingCfg->bInterlaceMode;
        _tGopLocSettings[eGopId].tVideoTiming.bInterlaceMode = tHalVdTmgCfg.bInterlaceMode;
        tHalVdTmgCfg.bYuvOutput = ptTimingCfg->bYuvOutput;
        _tGopLocSettings[eGopId].tVideoTiming.bYuvOutput = tHalVdTmgCfg.bYuvOutput;
        HalGopQuery(&stQ);
        if (stQ.stOutQ.enQueryRet == E_HAL_QUERY_GOP_OK)
        {
            if (stQ.stOutQ.pfForSet != NULL)
            {
                (*stQ.stOutQ.pfForSet)(stQ.stInQ.eGopId,stQ.stInQ.pCfg);
            }
            if (stQ.stOutQ.pfForPatch != NULL)
            {
                (*stQ.stOutQ.pfForPatch)(stQ.stInQ.eGopId,stQ.stOutQ.pPatch);
            }
        }
        uVar1 = 1;
    }
    else
    {
        CamOsPrintf("\0014%s %d: Fail ID\n",__FUNCTION__,0x335);
        uVar1 = 0;
    }
    return uVar1;
}

