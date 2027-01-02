#include "../../hal/infinity6b0/inc/hal_cover.h"
#include "../../hal/common/hal_cover_if.h"
#include "../inc/drv_cover.h"
#include "../inc/linux/rgn_debug.h"
#include "cam_os_wrapper.h"
#include "../../hal/common/hal_rgn_if.h"

unsigned char _DrvCoverTransId(DrvCoverIdType_e eCoverId, HalCoverIdType_e *pHalId);
unsigned char DrvCoverRgnInit(void);
unsigned char DrvCoverSetWinSize(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, DrvCoverWindowConfig_t *ptWinCfg);
unsigned char DrvCoverSetColor(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, DrvCoverColorConfig_t *ptColorCfg);
unsigned char DrvCoverSetEnableWin(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, unsigned char bEn);

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

_DrvCoverLocalSettingsConfig_t _tCoverLocSettings[4];

unsigned char _DrvCoverTransId(DrvCoverIdType_e eCoverId, HalCoverIdType_e *pHalId)
{
    u8 uVar2;
    char *p1;
    u8 str[8];

    if (eCoverId == E_DRV_ISPSC0_COVER)
    {
        p1 = "PORT0";
    }
    else if (eCoverId == E_DRV_ISPSC1_COVER)
    {
        p1 = "PORT1";
    }
    else if (eCoverId == E_DRV_ISPSC2_COVER)
    {
        p1 = "PORT2";
    }
    else if (eCoverId == E_DRV_ISPSC3_COVER)
    {
        p1 = "PORT3";
    }
    else
    {
        if (eCoverId != E_DRV_DIP_COVER)
        {
            uVar2 = 0;
            goto LAB_0004d30c;
        }
        p1 = "DIVP";
    }
    strcpy(str,p1);
    uVar2 = HalCoverTransHalId((char *)str,pHalId);
LAB_0004d30c:
    if (0)
    {
    }
    return uVar2;
}

unsigned char DrvCoverRgnInit(void)
{
    unsigned char bRet = TRUE;
    u8 u8CoverId;
    u8 u8WinId;
    HalCoverIdType_e eHalCoverId;
    HalCoverWindowType_t tHalWinCfg;
    HalCoverColorType_t tHalType;

    for (u8CoverId = 0; u8CoverId < E_DRV_COVER_ID_NUM; u8CoverId++)
    {
        if (_DrvCoverTransId((DrvCoverIdType_e)u8CoverId, &eHalCoverId) == TRUE)
        {
            _tCoverLocSettings[eHalCoverId].bDbEn = 0;
            HalCoverInit();
            for (u8WinId = 0; u8WinId < E_DRV_COVER_WIN_ID_NUM; u8WinId++)
            {
                _tCoverLocSettings[eHalCoverId].tCoverWinsSet[u8WinId].bBwinEn = 0;
                tHalType.u8R = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[u8WinId].tWinColorSet.u8R = 0;
                tHalType.u8G = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[u8WinId].tWinColorSet.u8G = 0;
                tHalType.u8B = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[u8WinId].tWinColorSet.u8B = 0;
                tHalWinCfg.u16X = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[u8WinId].tWinSet.u16X = 0;
                tHalWinCfg.u16Y = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[u8WinId].tWinSet.u16Y = 0;
                tHalWinCfg.u16Width = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[u8WinId].tWinSet.u16Width = 0;
                tHalWinCfg.u16Height = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[u8WinId].tWinSet.u16Height = 0;

                HalCoverSetEnableWin(eHalCoverId, (HalCoverWinIdType_e)u8WinId, 0);

                HalCoverSetWindowSize(eHalCoverId, (HalCoverWinIdType_e)u8WinId, &tHalWinCfg);
                HalCoverSetColor(eHalCoverId, (HalCoverWinIdType_e)u8WinId, &tHalType);
            }
        }
    }

    return bRet;
}

unsigned char DrvCoverSetWinSize(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, DrvCoverWindowConfig_t *ptWinCfg)
{
    unsigned char bRet = TRUE;
    HalCoverIdType_e eHalCoverId;
    HalCoverWindowType_t tHalWinCfg;

    if (_DrvCoverTransId(eCoverId, &eHalCoverId) == TRUE)
    {
        if (_tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16X != ptWinCfg->u16X || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Y != ptWinCfg->u16Y || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Width != ptWinCfg->u16Width || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Height != ptWinCfg->u16Height)
        {
            tHalWinCfg.u16X = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16X = ptWinCfg->u16X;
            tHalWinCfg.u16Y = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Y = ptWinCfg->u16Y;
            tHalWinCfg.u16Width = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Width = ptWinCfg->u16Width;
            tHalWinCfg.u16Height = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Height = ptWinCfg->u16Height;
            HalCoverSetWindowSize(eHalCoverId, (HalCoverWinIdType_e)eWinId, &tHalWinCfg);
        }
        else
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 133);
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 139);
    return FALSE;
}

unsigned char DrvCoverSetColor(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, DrvCoverColorConfig_t *ptColorCfg)
{
    unsigned char bRet = TRUE;
    HalCoverIdType_e eHalCoverId;
    HalCoverColorType_t tHalType;

    if (_DrvCoverTransId(eCoverId, &eHalCoverId) == TRUE)
    {
        if (_tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8R != ptColorCfg->u8R || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8G != ptColorCfg->u8G || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8B != ptColorCfg->u8B)
        {
            tHalType.u8R = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8R = ptColorCfg->u8R;
            tHalType.u8G = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8G = ptColorCfg->u8G;
            tHalType.u8B = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8B = ptColorCfg->u8B;
            HalCoverSetColor(eHalCoverId, (HalCoverWinIdType_e)eWinId, &tHalType);
        }
        else
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 163);
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 169);
    return FALSE;
}

unsigned char DrvCoverSetEnableWin(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, unsigned char bEn)
{
    unsigned char bRet = TRUE;
    HalCoverIdType_e eHalCoverId;

    if (_DrvCoverTransId(eCoverId, &eHalCoverId) == TRUE)
    {
        if (_tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].bBwinEn != bEn)
        {
            _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].bBwinEn = bEn;
            HalCoverSetEnableWin(eHalCoverId, (HalCoverWinIdType_e)eWinId, bEn);
        }
        else
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 188);
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 194);
    return FALSE;
}

