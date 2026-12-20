#include "cam_os_wrapper.h"
#include "../inc/linux/rgn_debug.h"
#include "../../hal/mercury6/inc/hal_rgn_common.h"
#include "../../hal/common/hal_rgn_if.h"
#include "../../hal/mercury6/inc/hal_osd.h"
#include "../../hal/common/hal_osd_if.h"
#include "../inc/drv_osd.h"

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

_DrvOsdLocalSettingsConfig_t _tOsdpLocSettings[E_HAL_OSD_ID_MAX];

unsigned char _DrvOsdTransId(DrvOsdId_e eOsdId, HalOsdIdType_e *pHalId)
{
    unsigned char bRet = FALSE;
    unsigned char str[16];

    if (eOsdId == E_DRV_OSD_PORT0)
    {
        strcpy((char *)str, "PORT0");
    }
    else if (eOsdId == E_DRV_OSD_PORT1)
    {
        strcpy((char *)str, "PORT1");
    }
    else if (eOsdId == E_DRV_OSD_PORT2)
    {
        strcpy((char *)str, "PORT2");
    }
    else if (eOsdId == E_DRV_OSD_PORT3)
    {
        strcpy((char *)str, "PORT3");
    }
    else if (eOsdId == E_DRV_OSD_PORT4)
    {
        strcpy((char *)str, "PORT4");
    }
    else if (eOsdId == E_DRV_OSD_PORT5)
    {
        strcpy((char *)str, "PORT5");
    }
    else if (eOsdId == E_DRV_OSD_DIP)
    {
        strcpy((char *)str, "DIVP");
    }
    else if (eOsdId == E_DRV_OSD_LDC)
    {
        strcpy((char *)str, "LDC");
    }
    else if (eOsdId == E_DRV_OSD_DISP0_CUR)
    {
        strcpy((char *)str, "DISP0_CUR");
    }
    else if (eOsdId == E_DRV_OSD_DISP0_UI)
    {
        strcpy((char *)str, "DISP0_UI");
    }
    else if (eOsdId == E_DRV_OSD_DISP1_CUR)
    {
        strcpy((char *)str, "DISP1_CUR");
    }
    else if (eOsdId == E_DRV_OSD_DISP1_UI)
    {
        strcpy((char *)str, "DISP1_UI");
    }
    else
    {
        return FALSE;
    }

    bRet = HalOsdTransId((const char *)str, pHalId);

    return bRet;
}

static unsigned char _DrvOsdExecQueryFunc(HalOsdQueryFuncConfig_t *pstQ)
{
    HalOsdQuery(pstQ);

    if (pstQ->stOutQ.enQueryRet == E_HAL_QUERY_OSD_OK)
    {
        if (pstQ->stOutQ.pfForSet)
        {
            pstQ->stOutQ.pfForSet(pstQ->stInQ.eOsdId, pstQ->stInQ.pCfg);
        }
        if (pstQ->stOutQ.pfForPatch)
        {
            pstQ->stOutQ.pfForPatch(pstQ->stInQ.eOsdId, pstQ->stOutQ.pPatch);
        }
    }

    return pstQ->stOutQ.enQueryRet;
}

unsigned char DrvOsdInit(void)
{
    unsigned char bRet = TRUE;
    HalOsdIdType_e eHalOsdId;
    DrvOsdId_e eOsdId;

    HalOsdInit();
    bRet = HalRgnCheckBindRation((HalRgnOsdFlag_e *)&geGopOsdFlag);
    for (eOsdId = E_DRV_OSD_PORT0; eOsdId < E_DRV_OSD_ID_MAX; eOsdId++)
    {
        if (_DrvOsdTransId(eOsdId, &eHalOsdId) == TRUE)
        {
            _tOsdpLocSettings[eHalOsdId].bBypassEn = 1;
            _tOsdpLocSettings[eHalOsdId].bOsdEn = 0;
            HalOsdSetOsdBypassForScEnable(eHalOsdId, TRUE);
            HalOsdSetOsdEnable(eHalOsdId, 0);
        }
    }
    HalOsdSetBindGop(geGopOsdFlag);

    return bRet;
}

unsigned char DrvOsdSetBindGop(u32 u32GopOsdFlag)
{
    unsigned char bRet = TRUE;

    HalOsdSetBindGop(u32GopOsdFlag);

    return bRet;
}

unsigned char DrvOsdSetEnable(DrvOsdId_e eOsdId, unsigned char bEn)
{
    unsigned char bRet = TRUE;
    HalOsdIdType_e eHalOsdId;

    if (_DrvOsdTransId(eOsdId, &eHalOsdId) == TRUE)
    {
        if (_tOsdpLocSettings[eHalOsdId].bOsdEn != bEn)
        {
            _tOsdpLocSettings[eHalOsdId].bOsdEn = bEn;
            HalOsdSetOsdEnable(eHalOsdId, bEn);
        }
        else
        {
            DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 163);
        }
    }

    return bRet;
}

unsigned char DrvOsdSetColorInverseEn(DrvOsdId_e eOsdId, unsigned char bEn)
{
    unsigned char bRet = TRUE;
    HalOsdIdType_e eHalOsdId;
    HalOsdQueryFuncConfig_t stQ;

    if (_DrvOsdTransId(eOsdId, &eHalOsdId) == TRUE)
    {
        _tOsdpLocSettings[eHalOsdId].bColorInv = bEn;
        stQ.stInQ.enQF = E_HAL_QUERY_OSD_CI_EN;
        stQ.stInQ.eOsdId = eHalOsdId;
        stQ.stInQ.pCfg = &_tOsdpLocSettings[eHalOsdId].bColorInv;
        stQ.stInQ.u32CfgSize = sizeof(unsigned char);
        _DrvOsdExecQueryFunc(&stQ);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 185);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvOsdSetColorInverseParam(DrvOsdId_e eOsdId, DrvOsdColorInvWindowIdType_e eAeId, DrvOsdColorInvParamConfig_t *ptColInvCfg)
{
    unsigned char bRet = TRUE;
    HalOsdIdType_e eHalOsdId;
    HalOsdColorInvParamConfig_t tHalColInvCfg;
    HalOsdQueryFuncConfig_t stQ;

    memcpy(&tHalColInvCfg, ptColInvCfg, sizeof(DrvOsdColorInvParamConfig_t));
    if (_DrvOsdTransId(eOsdId, &eHalOsdId))
    {
        stQ.stInQ.enQF = E_HAL_QUERY_OSD_CI_PARAM_CHECK;
        stQ.stInQ.eOsdId = eHalOsdId;
        stQ.stInQ.pCfg = &tHalColInvCfg;
        stQ.stInQ.u32CfgSize = sizeof(HalOsdColorInvParamConfig_t);
        if (_DrvOsdExecQueryFunc(&stQ) == E_HAL_QUERY_OSD_OK)
        {
            memcpy(&_tOsdpLocSettings[eHalOsdId].stColorInvCfg[eAeId], ptColInvCfg, sizeof(DrvOsdColorInvParamConfig_t));
            tHalColInvCfg.enCiWin = (HalOsdColorInvWindowIdType_e)eAeId;
            stQ.stInQ.enQF = E_HAL_QUERY_OSD_CI_PARAM;
            _DrvOsdExecQueryFunc(&stQ);
        }
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 215);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvOsdSetColorInverseUpdate(DrvOsdId_e eOsdId)
{
    unsigned char bRet = TRUE;
    HalOsdIdType_e eHalOsdId;
    HalOsdQueryFuncConfig_t stQ;

    if (_DrvOsdTransId(eOsdId, &eHalOsdId) == TRUE)
    {
        stQ.stInQ.enQF = E_HAL_QUERY_OSD_CI_UPDATE;
        stQ.stInQ.eOsdId = eHalOsdId;
        stQ.stInQ.pCfg = NULL;
        stQ.stInQ.u32CfgSize = 0;
        _DrvOsdExecQueryFunc(&stQ);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 237);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvOsdWriteColorInverseData(DrvOsdId_e eOsdId, u16 addr, u32 wdata)
{
    unsigned char bRet = TRUE;
    HalOsdIdType_e eHalOsdId;
    HalOsdQueryFuncConfig_t stQ;
    HalOsdColorInvRWConfig_t stRw;

    if (_DrvOsdTransId(eOsdId, &eHalOsdId) == TRUE)
    {
        stRw.addr = addr;
        stRw.wdata = wdata;
        stQ.stInQ.enQF = E_HAL_QUERY_OSD_CI_WRITEDATA;
        stQ.stInQ.eOsdId = eHalOsdId;
        stQ.stInQ.pCfg = &stRw;
        stQ.stInQ.u32CfgSize = sizeof(HalOsdColorInvRWConfig_t);
        _DrvOsdExecQueryFunc(&stQ);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 262);
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvOsdReadColorInverseData(DrvOsdId_e eOsdId, u16 addr, u32 *rdata)
{
    unsigned char bRet = TRUE;
    HalOsdIdType_e eHalOsdId;
    HalOsdQueryFuncConfig_t stQ;
    HalOsdColorInvRWConfig_t stRw;

    if (_DrvOsdTransId(eOsdId, &eHalOsdId) == TRUE)
    {
        stRw.addr = addr;
        stRw.rdata = rdata;
        stQ.stInQ.enQF = E_HAL_QUERY_OSD_CI_READDATA;
        stQ.stInQ.eOsdId = eHalOsdId;
        stQ.stInQ.pCfg = &stRw;
        stQ.stInQ.u32CfgSize = sizeof(HalOsdColorInvRWConfig_t);
        _DrvOsdExecQueryFunc(&stQ);
    }
    else
    {
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 287);
        bRet = FALSE;
    }

    return bRet;
}
