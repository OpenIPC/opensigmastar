#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "../inc/hal_rgn_common.h"
#include "../../common/hal_rgn_if.h"
#include "../inc/hal_osd.h"
#include "../../common/hal_osd_if.h"

unsigned char _HalOsdIdTransCmdqID(HalOsdIdType_e eOsdId, HalRgnCmdqIdType_e *pCmdqId);
u32 _HalOsdGetBaseAddr(HalOsdIdType_e eOsdId);
u32 _HalGopOsdbRegBaseShift(HalOsdIdType_e eOsdId);
void _HalOsdGetBindReg(u32 u32GopOsdFlag, u16 *u16GopMap, u16 *u16Gop2Map);
unsigned char HalOsdTransId(const char *p8Str, HalOsdIdType_e *pHalId);
unsigned char HalOsdColInvParamCheck(HalOsdColorInvParamConfig_t *ptColInvCfg);
void HalOsdSetOsdBypassForScEnable(HalOsdIdType_e eOsdId, unsigned char bEn);
unsigned char HalOsdSetBindGop(u32 u32GopOsdFlag);
void HalOsdSetOsdEnable(HalOsdIdType_e eOsdId, unsigned char bEn);
void HalOsdInit(void);
unsigned char HalOsdQuery(void *pQF);

void (*gOsdpfForSet[E_HAL_QUERY_OSD_MAX])(HalOsdIdType_e, void *);

unsigned char _HalOsdIdTransCmdqID(HalOsdIdType_e eOsdId, HalRgnCmdqIdType_e *pCmdqId)
{
    HalRgnCmdqIdType_e HVar1;

    if (eOsdId != E_HAL_OSD_DIP)
    {
        if (eOsdId >= E_HAL_OSD_LDC)
        {
            if (eOsdId != E_HAL_OSD_LDC)
            {
                CamOsPrintf("\0014[OSD]%s %d: wrong OSDId\n", __FUNCTION__, 0x39);
                return 0;
            }
            HVar1 = E_HAL_RGN_CMDQ_LDC_ID_2;
        }
        else
            HVar1 = E_HAL_RGN_CMDQ_VPE_ID_0;
        *pCmdqId = HVar1;
    }
    else
        *pCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
    return 1;
}

u32 _HalOsdGetBaseAddr(HalOsdIdType_e eOsdId)
{
    u32 u32Base = 0;

    switch (eOsdId)
    {
        case E_HAL_OSD_PORT0:
            u32Base = 0x121A00;
            break;
        case E_HAL_OSD_PORT1:
            u32Base = 0x121A00;
            break;
        case E_HAL_OSD_PORT2:
            u32Base = 0x121A00;
            break;
        case E_HAL_OSD_DIP:
            u32Base = 0x123A00;
            break;
        case E_HAL_OSD_LDC:
            u32Base = 0x143C00;
            break;
        default:
            HALRGNERR("[%s]Wrong eOsdId=%d", __FUNCTION__, eOsdId);
            CamOsPanic("");
            break;
    }
    return u32Base;
}

u32 _HalGopOsdbRegBaseShift(HalOsdIdType_e eOsdId)
{
    u32 u32RegBaseShift = 0xC0;

    switch (eOsdId)
    {
        case E_HAL_OSD_PORT0:
            u32RegBaseShift = 0xC0;
            break;
        case E_HAL_OSD_PORT1:
            u32RegBaseShift = 0xC8;
            break;
        case E_HAL_OSD_PORT2:
            u32RegBaseShift = 0xD0;
            break;
        case E_HAL_OSD_DIP:
            u32RegBaseShift = 0x20;
            break;
        case E_HAL_OSD_LDC:
            u32RegBaseShift = 0xE2;
            break;
        default:
            HALRGNERR("[%s]Wrong eOsdId=%d", __FUNCTION__, eOsdId);
            CamOsPanic("");
            break;
    }
    return u32RegBaseShift;
}

void _HalOsdGetBindReg(u32 u32GopOsdFlag, u16 *u16GopMap, u16 *u16Gop2Map)
{
    u16 uVar1;

    uVar1 = ((u32GopOsdFlag & 0x1) == 0) ? 0x20 : ((u32GopOsdFlag & 0x2) != 0) ? 0 : 0x10;
    *u16GopMap = uVar1;
    uVar1 = ((u32GopOsdFlag & 0x10) != 0) ? 0 : ((u32GopOsdFlag & 0x20) != 0) ? 0x80 : 0x40;
    *u16Gop2Map = uVar1;
}

unsigned char HalOsdTransId(const char *p8Str, HalOsdIdType_e *pHalId)
{
    HalOsdIdType_e HVar2;

    if (strcmp(p8Str,"PORT0") == 0)
    {
        *pHalId = E_HAL_OSD_PORT0;
    }
    else
    {
        if (strcmp(p8Str,"PORT1") == 0)
        {
            *pHalId = E_HAL_OSD_PORT1;
            return 1;
        }
        if (strcmp(p8Str,"PORT2") == 0)
        {
            HVar2 = E_HAL_OSD_PORT2;
        }
        else if (strcmp(p8Str,"LDC") != 0)
        {
            if (strcmp(p8Str,"DIVP") != 0)
                return 0;
            HVar2 = E_HAL_OSD_DIP;
        }
        else
            HVar2 = E_HAL_OSD_LDC;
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

unsigned char HalOsdSetBindGop(u32 u32GopOsdFlag)
{
    u16 local_c[2];

    local_c[0] = 0;
    local_c[1] = 0;
    if (gbrgndbglv & 0x1)
        CamOsPrintf("\0017[OSD]%s %d: Set BindGop  = [%lx]\n", __FUNCTION__, 0xc4, u32GopOsdFlag);
    _HalOsdGetBindReg(u32GopOsdFlag,local_c,local_c + 1);
    HalRgnWrite2ByteMsk(0x121806,local_c[0],0x30,E_HAL_RGN_CMDQ_ID_NUM);
    HalRgnWrite2ByteMsk(0x121806,local_c[1],0xc0,E_HAL_RGN_CMDQ_ID_NUM);
    return 1;
}

void HalOsdSetOsdEnable(HalOsdIdType_e eOsdId, unsigned char bEn)
{
    u32 uVar1;
    u32 uVar2;
    u16 uVar3;
    u32 uVar4;
    u32 uVar5;
    HalRgnCmdqIdType_e local_1c;

    uVar4 = (u32)bEn;
    uVar5 = uVar4;
    if ((gbrgndbglv & 1) != 0)
    {
        CamOsPrintf("\0017[OSD]%s %d: Set enable_OSD  ID:%d = [%d]\n",__FUNCTION__,0xd2,eOsdId,uVar4);
    }
    uVar1 = _HalOsdGetBaseAddr(eOsdId);
    if (uVar1 != 0)
    {
        uVar2 = _HalGopOsdbRegBaseShift(eOsdId);
        _HalOsdIdTransCmdqID(eOsdId,&local_1c);
        if (gbrgndbglv & 0x1)
        {
            CamOsPrintf("\0017[OSD]%s %d: OSD_Reg_Base=0x%x, OSDB_Reg_Shift_Base=0x%x\n",__FUNCTION__,0xda,uVar1,uVar2);
        }
        uVar2 = uVar2 + uVar1;
        HalRgnWrite2ByteMsk(uVar2,(u16)(uVar4 != 0),1,local_1c);
        if ((uVar1 == 0x123a00) || (uVar1 == 0x143c00))
        {
            if (uVar4 == 0)
            {
                uVar3 = 2;
            }
            else
            {
                uVar3 = 0;
            }
            HalRgnWrite2ByteMsk(uVar2,uVar3,2,local_1c);
            if (uVar4 == 0)
            {
                uVar3 = 0x40;
            }
            else
            {
                uVar3 = 0;
            }
            HalRgnWrite2ByteMsk(uVar2,uVar3,0x40,local_1c);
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
