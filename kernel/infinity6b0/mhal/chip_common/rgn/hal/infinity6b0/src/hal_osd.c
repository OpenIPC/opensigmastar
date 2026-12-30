#include "../../../../../include/common/mhal_common.h"
#include "../inc/hal_rgn_common.h"
#include "../inc/hal_osd.h"
#include "../../common/hal_osd_if.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "cam_os_wrapper.h"
#include "../../common/hal_rgn_if.h"

unsigned char _HalOsdIdTransCmdqID(HalOsdIdType_e eOsdId, HalRgnCmdqIdType_e *pCmdqId);
unsigned int _HalOsdGetBaseAddr(HalOsdIdType_e eOsdId);
unsigned int _HalGopOsdbRegBaseShift(HalOsdIdType_e eOsdId);
void _HalOsdGetBindReg(unsigned int u32GopOsdFlag, short unsigned int *u16DIP, short unsigned int *u16GopMap);
unsigned char HalOsdTransId(const char *p8Str, HalOsdIdType_e *pHalId);
unsigned char HalOsdColInvParamCheck(HalOsdColorInvParamConfig_t *ptColInvCfg);
void HalOsdSetOsdBypassForScEnable(HalOsdIdType_e eOsdId, unsigned char bEn);
unsigned char HalOsdSetBindGop(unsigned int u32GopOsdFlag);
void HalOsdSetOsdEnable(HalOsdIdType_e eOsdId, unsigned char bEn);
void HalOsdInit(void);
unsigned char HalOsdQuery(void *pQF);

void (*gOsdpfForSet[E_HAL_QUERY_OSD_MAX])(HalOsdIdType_e, void *);

void (*gOsdpfForSet[6])(HalOsdIdType_e, void *);

unsigned char _HalOsdIdTransCmdqID(HalOsdIdType_e eOsdId, HalRgnCmdqIdType_e *pCmdqId)
{
    if (eOsdId < E_HAL_OSD_DIP)
    {
        *pCmdqId = E_HAL_RGN_CMDQ_VPE_ID_0;
        return 1;
    }
    if (eOsdId == E_HAL_OSD_DIP)
    {
        *pCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
        return 1;
    }
    CamOsPrintf("\0014[OSD]%s %d: wrong OSDId\n",__FUNCTION__,0x35);
    return 0;
}

unsigned int _HalOsdGetBaseAddr(HalOsdIdType_e eOsdId)
{
    if (eOsdId < E_HAL_OSD_DIP)
    {
        return 0x121a00;
    }
    if (eOsdId == E_HAL_OSD_DIP)
    {
        return 0x123a00;
    }
    CamOsPrintf("\0014[%s]Wrong eOsdId=%d",__FUNCTION__,eOsdId);
    CamOsPanic("");
    return 0;
}

unsigned int _HalGopOsdbRegBaseShift(HalOsdIdType_e eOsdId)
{
    switch(eOsdId)
    {
        case E_HAL_OSD_PORT0:
        break;
        case E_HAL_OSD_PORT1:
        return 200;
        case E_HAL_OSD_PORT2:
        return 0xd0;
        case E_HAL_OSD_DIP:
        return 0x20;
        default:
        CamOsPrintf("\0014[%s]Wrong eOsdId=%d",__FUNCTION__,eOsdId);
        CamOsPanic("");
    }
    return 0xc0;
}

void _HalOsdGetBindReg(unsigned int u32GopOsdFlag, short unsigned int *u16DIP, short unsigned int *u16GopMap)
{
    u16 uVar1;

    if ((u32GopOsdFlag & 0x10) == 0)
    {
        *u16DIP = 0x4000;
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0;
        *u16DIP = 0;
        if ((int)(u32GopOsdFlag << 0x1f) < 0)
        {
            if (-1 < (int)(u32GopOsdFlag << 0x1e))
            {
                uVar1 = 0x1000;
            }
        }
        else
        {
            uVar1 = 0x2000;
        }
    }
    *u16GopMap = uVar1;
}

unsigned char HalOsdTransId(const char *p8Str, HalOsdIdType_e *pHalId)
{
    u32 uVar1;
    HalOsdIdType_e HVar2;

    uVar1 = strcmp(p8Str,"PORT0");
    if (uVar1 == 0)
    {
        *pHalId = E_HAL_OSD_PORT0;
    }
    else
    {
        uVar1 = strcmp(p8Str,"PORT1");
        if (uVar1 == 0)
        {
            *pHalId = E_HAL_OSD_PORT1;
            return 1;
        }
        uVar1 = strcmp(p8Str,"PORT2");
        if (uVar1 == 0)
        {
            HVar2 = E_HAL_OSD_PORT2;
        }
        else
        {
            uVar1 = strcmp(p8Str,"DIVP");
            if (uVar1 != 0)
            {
                return 0;
            }
            HVar2 = E_HAL_OSD_DIP;
        }
        *pHalId = HVar2;
    }
    return 1;
}

unsigned char HalOsdColInvParamCheck(HalOsdColorInvParamConfig_t *ptColInvCfg)
{
    MS_BOOL bRet = TRUE;

    return bRet;
}

void HalOsdSetOsdBypassForScEnable(HalOsdIdType_e eOsdId, unsigned char bEn)
{
}

unsigned char HalOsdSetBindGop(unsigned int u32GopOsdFlag)
{
    return 1;
}

void HalOsdSetOsdEnable(HalOsdIdType_e eOsdId, unsigned char bEn)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar4;
    u32 uVar5;
    HalRgnCmdqIdType_e local_1c;

    uVar4 = (u32)bEn;
    uVar5 = uVar4;
    if ((gbrgndbglv & 1) != 0)
    {
        CamOsPrintf("\0017[OSD]%s %d: Set enable_OSD  ID:%d = [%d]\n",__FUNCTION__,181,eOsdId,uVar4);
    }
    uVar1 = _HalOsdGetBaseAddr(eOsdId);
    if (uVar1 != 0)
    {
        uVar2 = _HalGopOsdbRegBaseShift(eOsdId);
        _HalOsdIdTransCmdqID(eOsdId,&local_1c);
        if (gbrgndbglv & 0x1)
        {
            CamOsPrintf("\0017[OSD]%s %d: OSD_Reg_Base=0x%x, OSDB_Reg_Shift_Base=0x%x\n",__FUNCTION__,189,uVar1,uVar2);
        }
        uVar2 = uVar2 + uVar1;
        HalRgnWrite2ByteMsk(uVar2,(u16)(uVar4 != 0),1,local_1c);
        if (uVar1 == 0x123a00)
        {
            HalRgnWrite2ByteMsk(uVar2,(uVar4 == 0) ? 2 : 0,2,local_1c);
            HalRgnWrite2ByteMsk(uVar2,(uVar4 == 0) ? 0x40 : 0,0x40,local_1c);
        }
        else
        {
            HalRgnWrite2ByteMsk(uVar2 + 2,(u16)((uVar4 != 0) << 13),0x7f00,local_1c);
        }
    }
}

void HalOsdInit(void)
{
    memset(gOsdpfForSet, 0, sizeof(gOsdpfForSet));
}

unsigned char HalOsdQuery(void *pQF)
{
    unsigned char bRet = TRUE;
    HalOsdQueryFuncConfig_t *pQFunc = (HalOsdQueryFuncConfig_t *)pQF;

    if (pQFunc->stInQ.enQF < E_HAL_QUERY_OSD_MAX)
    {
        pQFunc->stOutQ.pfForSet = gOsdpfForSet[pQFunc->stInQ.enQF];
        pQFunc->stOutQ.pfForPatch = NULL;
    }
    if (pQFunc->stOutQ.pfForSet != NULL)
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_OSD_OK;
    }
    else
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_OSD_NOTSUPPORT;
    return bRet;
}
