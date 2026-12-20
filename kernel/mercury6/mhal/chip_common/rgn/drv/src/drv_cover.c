#include "cam_os_wrapper.h"
#include "../inc/linux/rgn_debug.h"
#include "../../hal/common/hal_rgn_if.h"
#include "../../hal/mercury6/inc/hal_cover.h"
#include "../../hal/common/hal_cover_if.h"
#include "../inc/drv_cover.h"

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

_DrvCoverLocalSettingsConfig_t _tCoverLocSettings[E_HAL_COVER_ID_NUM];

unsigned char _DrvCoverTransId(DrvCoverIdType_e eCoverId, HalCoverIdType_e *pHalId)
{
    unsigned char bRet = FALSE;
    unsigned char str[8];

    if (eCoverId == E_DRV_ISPSC0_COVER)
    {
        strcpy((char *)str, "PORT0");
    }
    else if (eCoverId == E_DRV_ISPSC1_COVER)
    {
        strcpy((char *)str, "PORT1");
    }
    else if (eCoverId == E_DRV_ISPSC2_COVER)
    {
        strcpy((char *)str, "PORT2");
    }
    else if (eCoverId == E_DRV_ISPSC3_COVER)
    {
        strcpy((char *)str, "PORT3");
    }
    else if (eCoverId == E_DRV_DIP_COVER)
    {
        strcpy((char *)str, "DIVP");
    }
    else if (eCoverId == E_DRV_ISPSC4_COVER)
    {
        strcpy((char *)str, "PORT4");
    }
    else if (eCoverId == E_DRV_ISPSC5_COVER)
    {
        strcpy((char *)str, "PORT5");
    }
    else
    {
        return FALSE;
    }

    bRet = HalCoverTransHalId((const char *)str, pHalId);

    return bRet;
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

    if (eWinId < E_DRV_COVER_WIN_ID_NUM && _DrvCoverTransId(eCoverId, &eHalCoverId) == TRUE)
    {
        if (_tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16X != ptWinCfg->u16X
            || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Y != ptWinCfg->u16Y
            || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Width != ptWinCfg->u16Width
            || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Height != ptWinCfg->u16Height)
        {
            tHalWinCfg.u16X = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16X = ptWinCfg->u16X;
            tHalWinCfg.u16Y = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Y = ptWinCfg->u16Y;
            tHalWinCfg.u16Width = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Width = ptWinCfg->u16Width;
            tHalWinCfg.u16Height = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinSet.u16Height = ptWinCfg->u16Height;
            HalCoverSetWindowSize(eHalCoverId, (HalCoverWinIdType_e)eWinId, &tHalWinCfg);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 142);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 148);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvCoverSetColor(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, DrvCoverColorConfig_t *ptColorCfg)
{
    unsigned char bRet = TRUE;
    HalCoverIdType_e eHalCoverId;
    HalCoverColorType_t tHalType;

    if (eWinId < E_DRV_COVER_WIN_ID_NUM && _DrvCoverTransId(eCoverId, &eHalCoverId) == TRUE)
    {
        if (_tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8R != ptColorCfg->u8R
            || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8G != ptColorCfg->u8G
            || _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8B != ptColorCfg->u8B)
        {
            tHalType.u8R = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8R = ptColorCfg->u8R;
            tHalType.u8G = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8G = ptColorCfg->u8G;
            tHalType.u8B = _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].tWinColorSet.u8B = ptColorCfg->u8B;
            HalCoverSetColor(eHalCoverId, (HalCoverWinIdType_e)eWinId, &tHalType);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 172);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 178);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvCoverSetEnableWin(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, unsigned char bEn)
{
    unsigned char bRet = TRUE;
    HalCoverIdType_e eHalCoverId;

    if (eWinId < E_DRV_COVER_WIN_ID_NUM && _DrvCoverTransId(eCoverId, &eHalCoverId) == TRUE)
    {
        if (_tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].bBwinEn != bEn)
        {
            _tCoverLocSettings[eHalCoverId].tCoverWinsSet[eWinId].bBwinEn = bEn;
            HalCoverSetEnableWin(eHalCoverId, (HalCoverWinIdType_e)eWinId, bEn);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 197);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 203);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvCoverCheckAvailable(DrvCoverIdType_e eCoverId)
{
    HalCoverIdType_e eHalCoverId;

    return _DrvCoverTransId(eCoverId, &eHalCoverId);
}
