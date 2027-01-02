#include "../inc/hal_rgn_common.h"
#include "../inc/hal_cover.h"
#include "../../common/hal_cover_if.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "cam_os_wrapper.h"
#include "../../common/hal_rgn_if.h"

unsigned int _HalCoverGetBaseAddr(HalCoverIdType_e eCoverId);
short unsigned int _HalCoverGetDoubleRW(HalCoverIdType_e eCoverId);
unsigned char _HalCoverIdTransCmdqID(HalCoverIdType_e eCoverId, HalCoverCmdqIdType_e *pCmdqId);
inline void _HalCoverWriteDoubleBuffer(unsigned int COVER_Reg_Base, HalCoverIdType_e eCoverId, HalRgnCmdqIdType_e eCmdqId);
void _HalCoverSwitchRegBase(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, unsigned int *COVER_Reg_Base);
void HalCoverSetWindowSize(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverWindowType_t *ptWinCfg);
void HalCoverSetColor(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverColorType_t *ptType);
void HalCoverSetEnableWin(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, unsigned char bEn);
void HalCoverInit(void);
unsigned char HalCoverQuery(void *pQF);
unsigned char HalCoverTransHalId(const char *p8Str, HalCoverIdType_e *pCoverId);

void (*gCovpfForSet[E_HAL_QUERY_COV_MAX])(HalCoverIdType_e, void *);

void (*gCovpfForSet[1])(HalCoverIdType_e, void *);

unsigned int _HalCoverGetBaseAddr(HalCoverIdType_e eCoverId)
{
    u32 u32Base = 0x122D00;

    switch (eCoverId)
    {
        case E_HAL_ISPSCL0_COVER:
            u32Base = 0x122D00;
            break;
        case E_HAL_ISPSCL1_COVER:
            u32Base = 0x122D00;
            break;
        case E_HAL_ISPSCL2_COVER:
            u32Base = 0x122E00;
            break;
        case E_HAL_DIP_COVER_ID:
            u32Base = 0x123D00;
            break;
        default:
            HALRGNERR("[%s]Wrong eCoverId=%d", __FUNCTION__, eCoverId);
            CamOsPanic("");
            break;
    }
    return u32Base;
}

short unsigned int _HalCoverGetDoubleRW(HalCoverIdType_e eCoverId)
{
    switch(eCoverId)
    {
        case E_HAL_ISPSCL0_COVER:
        case E_HAL_ISPSCL2_COVER:
        case E_HAL_DIP_COVER_ID:
        break;
        case E_HAL_ISPSCL1_COVER:
        return 0x84;
        default:
        CamOsPrintf("\0014[%s]Wrong eCoverId=%d",__FUNCTION__,eCoverId);
        CamOsPanic("");
    }
    return 4;
}

unsigned char _HalCoverIdTransCmdqID(HalCoverIdType_e eCoverId, HalCoverCmdqIdType_e *pCmdqId)
{
    u8 bVar1;

    if (eCoverId < E_HAL_DIP_COVER_ID)
    {
        *pCmdqId = E_HAL_COVER_CMDQ_VPE_ID_0;
        return 1;
    }
    if (eCoverId == E_HAL_DIP_COVER_ID)
    {
        *pCmdqId = E_HAL_COVER_CMDQ_DIVP_ID_1;
        return 1;
    }
    bVar1 = gbrgndbglv & 1;
    if ((gbrgndbglv & 1) != 0)
    {
        CamOsPrintf("\0017[COVER]%s %d: wrong CoverId\n",__FUNCTION__,0x6b);
        bVar1 = 0;
    }
    return bVar1;
}

inline void _HalCoverWriteDoubleBuffer(unsigned int COVER_Reg_Base, HalCoverIdType_e eCoverId, HalRgnCmdqIdType_e eCmdqId)
{
}

void _HalCoverSwitchRegBase(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, unsigned int *COVER_Reg_Base)
{
    switch(eCoverId)
    {
        case E_HAL_ISPSCL0_COVER:
        case E_HAL_ISPSCL2_COVER:
        case E_HAL_DIP_COVER_ID:
        goto code_r0x0004f5b4;
        case E_HAL_ISPSCL1_COVER:
        eWinId = eWinId + 8;
        code_r0x0004f5b4: *COVER_Reg_Base = *COVER_Reg_Base + eWinId * 0x10;
        return;
        default:
        CamOsPrintf("\0014[%s]Wrong eCoverId=%d",__FUNCTION__,eCoverId);
        CamOsPanic("");
        return;
    }
}

void HalCoverSetWindowSize(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverWindowType_t *ptWinCfg)
{
    u32 COVER_Reg_Base;
    u32 COVER_Reg_HStart_Base = 0;
    u32 COVER_Reg_VStart_Base = 0;
    u32 COVER_Reg_HEnd_Base = 0;
    u32 COVER_Reg_VEnd_Base = 0;
    u16 u16DispImage_HStart, u16DispImage_HEnd;
    u16 u16DispImage_VStart, u16DispImage_VEnd;
    HalCoverCmdqIdType_e eCmdqId;

    if (_HalCoverIdTransCmdqID(eCoverId, &eCmdqId))
    {
        if (eWinId == E_HAL_COVER_BWIN_ID_NUM)
        {
            HALRGNERR("[%s]Wrong eWinId=%d", __FUNCTION__, eWinId);
            CamOsPanic("");
        }
        else
        {
            COVER_Reg_Base = _HalCoverGetBaseAddr(eCoverId);
            COVER_Reg_HStart_Base = 0x12;
            COVER_Reg_VStart_Base = 0x16;
            COVER_Reg_HEnd_Base = 0x14;
            COVER_Reg_VEnd_Base = 0x18;
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_HStart_Base);
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_HEnd_Base);
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_VStart_Base);
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_VEnd_Base);
            u16DispImage_HStart = ptWinCfg->u16X;
            u16DispImage_VStart = ptWinCfg->u16Y;
            u16DispImage_HEnd = ptWinCfg->u16X + ptWinCfg->u16Width;
            u16DispImage_VEnd = ptWinCfg->u16Y + ptWinCfg->u16Height;

            HalRgnWrite2Byte(COVER_Reg_Base + COVER_Reg_HStart_Base, u16DispImage_HStart, eCmdqId);
            HalRgnWrite2Byte(COVER_Reg_Base + COVER_Reg_HEnd_Base, u16DispImage_HEnd, eCmdqId);
            HalRgnWrite2Byte(COVER_Reg_Base + COVER_Reg_VStart_Base, u16DispImage_VStart, eCmdqId);
            HalRgnWrite2Byte(COVER_Reg_Base + COVER_Reg_VEnd_Base, u16DispImage_VEnd, eCmdqId);
        }
    }
}

void HalCoverSetColor(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverColorType_t *ptType)
{
    u32 COVER_Reg_Base;
    u32 COVER_Reg_Replace_R_Base = 0;
    u32 COVER_Reg_Replace_G_Base = 0;
    u32 COVER_Reg_Replace_B_Base = 0;
    HalCoverCmdqIdType_e eCmdqId;

    if (_HalCoverIdTransCmdqID(eCoverId, &eCmdqId))
    {
        if (eWinId == E_HAL_COVER_BWIN_ID_NUM)
        {
            HALRGNERR("[%s]Wrong eWinId=%d", __FUNCTION__, eWinId);
            CamOsPanic("");
        }
        else
        {
            COVER_Reg_Base = _HalCoverGetBaseAddr(eCoverId);
            COVER_Reg_Replace_R_Base = 0x1A;
            COVER_Reg_Replace_G_Base = 0x1A;
            COVER_Reg_Replace_B_Base = 0x1C;
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_Replace_R_Base);
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_Replace_G_Base);
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_Replace_B_Base);
            HalRgnWrite2ByteMsk(COVER_Reg_Base + COVER_Reg_Replace_R_Base, ptType->u8R, 0x00FF, eCmdqId);
            HalRgnWrite2ByteMsk(COVER_Reg_Base + COVER_Reg_Replace_G_Base, ptType->u8G << 8, 0xFF00, eCmdqId);
            HalRgnWrite2ByteMsk(COVER_Reg_Base + COVER_Reg_Replace_B_Base, ptType->u8B, 0x00FF, eCmdqId);
        }
    }
}

void HalCoverSetEnableWin(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, unsigned char bEn)
{
    u32 COVER_Reg_Base;
    u32 COVER_Reg_Enable_Base = 0;
    HalCoverCmdqIdType_e eCmdqId;

    if (_HalCoverIdTransCmdqID(eCoverId, &eCmdqId))
    {
        if (eWinId == E_HAL_COVER_BWIN_ID_NUM)
        {
            HALRGNERR("[%s]Wrong eWinId=%d", __FUNCTION__, eWinId);
            CamOsPanic("");
        }
        else
        {
            COVER_Reg_Base = _HalCoverGetBaseAddr(eCoverId);
            COVER_Reg_Enable_Base = 0x10;
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_Enable_Base);
            HalRgnWrite2ByteMsk(COVER_Reg_Base + COVER_Reg_Enable_Base, bEn ? 0x0001 : 0x0000, 0x0001, eCmdqId);
            HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[COV]%s %d bEn=%hhd\n", __FUNCTION__, 239, bEn);
        }
    }
}

void HalCoverInit(void)
{
    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        CamOsPrintf("\0017[COV]%s %d \n",__FUNCTION__,0xf3);
    }
    __memzero(gCovpfForSet,4);
}

unsigned char HalCoverQuery(void *pQF)
{
    unsigned char bRet = TRUE;
    HalCovQueryFuncConfig_t *pQFunc = (HalCovQueryFuncConfig_t *)pQF;

    if (pQFunc->stInQ.enQF < E_HAL_QUERY_COV_MAX)
    {
        pQFunc->stOutQ.pfForSet = gCovpfForSet[pQFunc->stInQ.enQF];
        pQFunc->stOutQ.pfForPatch = NULL;
    }
    if (pQFunc->stOutQ.pfForSet != NULL)
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_COV_OK;
    }
    else
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_COV_NOTSUPPORT;
    return bRet;
}

unsigned char HalCoverTransHalId(const char *p8Str, HalCoverIdType_e *pCoverId)
{
    HalCoverIdType_e HVar2;

    if (strcmp(p8Str,"PORT0") == 0)
    {
        *pCoverId = E_HAL_ISPSCL0_COVER;
    }
    else
    {
        if (strcmp(p8Str,"PORT1") == 0)
        {
            *pCoverId = E_HAL_ISPSCL1_COVER;
            return 1;
        }
        if (strcmp(p8Str,"PORT2") != 0)
        {
            if (strcmp(p8Str,"DIVP") != 0)
                return 0;
            HVar2 = E_HAL_DIP_COVER_ID;
        }
        else
            HVar2 = E_HAL_ISPSCL2_COVER;
        *pCoverId = HVar2;
    }
    return 1;
}
