#include "../../hal/infinity6b0/inc/hal_rgn_common.h"
#include "../../hal/infinity6b0/inc/hal_osd.h"
#include "../../hal/common/hal_osd_if.h"
#include "../inc/drv_osd.h"
#include "../inc/linux/rgn_debug.h"
#include "../../hal/common/hal_rgn_if.h"
#include "cam_os_wrapper.h"

unsigned char _DrvOsdTransId(DrvOsdId_e eOsdId, HalOsdIdType_e *pHalId);
static unsigned char _DrvOsdExecQueryFunc(HalOsdQueryFuncConfig_t *pstQ);
unsigned char DrvOsdInit(void);
unsigned char DrvOsdSetBindGop(unsigned int u32GopOsdFlag);
unsigned char DrvOsdSetEnable(DrvOsdId_e eOsdId, unsigned char bEn);
unsigned char DrvOsdSetColorInverseEn(DrvOsdId_e eOsdId, unsigned char bEn);
unsigned char DrvOsdSetColorInverseParam(DrvOsdId_e eOsdId, DrvOsdColorInvWindowIdType_e eAeId, DrvOsdColorInvParamConfig_t *ptColInvCfg);
unsigned char DrvOsdSetColorInverseUpdate(DrvOsdId_e eOsdId);
unsigned char DrvOsdWriteColorInverseData(DrvOsdId_e eOsdId, short unsigned int addr, unsigned int wdata);
unsigned char DrvOsdReadColorInverseData(DrvOsdId_e eOsdId, short unsigned int addr, unsigned int *rdata);

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

_DrvOsdLocalSettingsConfig_t _tOsdpLocSettings[4];

unsigned char _DrvOsdTransId(DrvOsdId_e eOsdId, HalOsdIdType_e *pHalId)
{
    u8 uVar2;
    char *p1;
    u8 str[8];

    if (eOsdId == E_DRV_OSD_PORT0)
    {
        p1 = "PORT0";
    }
    else if (eOsdId == E_DRV_OSD_PORT1)
    {
        p1 = "PORT1";
    }
    else if (eOsdId == E_DRV_OSD_PORT2)
    {
        p1 = "PORT2";
    }
    else if (eOsdId == E_DRV_OSD_PORT3)
    {
        p1 = "PORT3";
    }
    else if (eOsdId == E_DRV_OSD_DIP)
    {
        p1 = "DIVP";
    }
    else
    {
        if (eOsdId != E_DRV_OSD_LDC)
        {
            uVar2 = 0;
            goto LAB_0004e0be;
        }
        p1 = "LDC";
    }
    strcpy(str,p1);
    uVar2 = HalOsdTransId((char *)str,pHalId);
LAB_0004e0be:
    if (0)
    {
    }
    return uVar2;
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

unsigned char DrvOsdSetBindGop(unsigned int u32GopOsdFlag)
{
    unsigned char bRet = TRUE;

    HalOsdSetBindGop(u32GopOsdFlag);

    return bRet;
}

unsigned char DrvOsdSetEnable(DrvOsdId_e eOsdId, unsigned char bEn)
{
    unsigned char bRet = TRUE;
    HalOsdIdType_e eHalOsdId;

    if (_DrvOsdTransId(eOsdId, &eHalOsdId) != TRUE)
        return bRet;
    if (_tOsdpLocSettings[eHalOsdId].bOsdEn != bEn)
    {
        _tOsdpLocSettings[eHalOsdId].bOsdEn = bEn;
        HalOsdSetOsdEnable(eHalOsdId, bEn);
    }
    else
        DRVRGNHLDBG("%s %d: Not need to exec\n", __FUNCTION__, 138);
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
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 160);
    return FALSE;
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
        DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 190);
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
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 212);
    return FALSE;
}

unsigned char DrvOsdWriteColorInverseData(DrvOsdId_e eOsdId, short unsigned int addr, unsigned int wdata)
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
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 237);
    return FALSE;
}

unsigned char DrvOsdReadColorInverseData(DrvOsdId_e eOsdId, short unsigned int addr, unsigned int *rdata)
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
        return bRet;
    }
    DRVRGNERR("%s %d: Fail ID\n", __FUNCTION__, 262);
    return FALSE;
}
