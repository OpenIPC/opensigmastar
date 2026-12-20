#include "cam_os_wrapper.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "../inc/hal_rgn_common.h"
#include "../../common/hal_rgn_if.h"
#include "../inc/hal_cover.h"
#include "../../common/hal_cover_if.h"

inline u32 _HalCoverGetBaseAddr(HalCoverIdType_e eCoverId);
u16 _HalCoverGetDoubleRW(HalCoverIdType_e eCoverId);
inline unsigned char _HalCoverIdTransCmdqID(HalCoverIdType_e eCoverId, HalCoverCmdqIdType_e *pCmdqId);
inline void _HalCoverWriteDoubleBuffer(u32 COVER_Reg_Base, HalCoverIdType_e eCoverId, HalRgnCmdqIdType_e eCmdqId);
inline void _HalCoverSwitchRegBase(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, u32 *COVER_Reg_Base);
void HalCoverSetWindowSize(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverWindowType_t *ptWinCfg);
void HalCoverSetColor(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverColorType_t *ptType);
void HalCoverSetEnableWin(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, unsigned char bEn);
void HalCoverInit(void);
unsigned char HalCoverQuery(void *pQF);
unsigned char HalCoverTransHalId(const char *p8Str, HalCoverIdType_e *pCoverId);

void (*gCovpfForSet[E_HAL_QUERY_COV_MAX])(HalCoverIdType_e, void *);

inline u32 _HalCoverGetBaseAddr(HalCoverIdType_e eCoverId)
{
    u32 u32Base = 0x121400;

    switch (eCoverId)
    {
        case E_HAL_ISPSCL0_COVER:
            u32Base = 0x121400;
            break;
        case E_HAL_ISPSCL1_COVER:
            u32Base = 0x121500;
            break;
        case E_HAL_ISPSCL2_COVER:
            u32Base = 0x121600;
            break;
        case E_HAL_ISPSCL3_COVER:
            u32Base = 0x121700;
            break;
        case E_HAL_ISPSCL4_COVER:
            u32Base = 0x121800;
            break;
        case E_HAL_ISPSCL5_COVER:
            u32Base = 0x121900;
            break;
        case E_HAL_DIP_COVER_ID:
            u32Base = 0x121900;
            break;
        default:
            HALRGNERR("[%s]Wrong eCoverId=%d", __FUNCTION__, eCoverId);
            CamOsPanic("");
            break;
    }
    return u32Base;
}

u16 _HalCoverGetDoubleRW(HalCoverIdType_e eCoverId)
{
    u16 u16DoubleRW = 0x7E;

    switch (eCoverId)
    {
        case E_HAL_ISPSCL0_COVER:
        case E_HAL_ISPSCL1_COVER:
        case E_HAL_ISPSCL2_COVER:
        case E_HAL_ISPSCL3_COVER:
        case E_HAL_ISPSCL4_COVER:
        case E_HAL_ISPSCL5_COVER:
        case E_HAL_DIP_COVER_ID:
            u16DoubleRW = 0x04;
            break;
        default:
            HALRGNERR("[%s]Wrong eCoverId=%d", __FUNCTION__, eCoverId);
            CamOsPanic("");
            break;
    }
    return u16DoubleRW;
}

inline unsigned char _HalCoverIdTransCmdqID(HalCoverIdType_e eCoverId, HalCoverCmdqIdType_e *pCmdqId)
{
    unsigned char bRet = TRUE;

    switch (eCoverId)
    {
        case E_HAL_ISPSCL0_COVER:
        case E_HAL_ISPSCL1_COVER:
        case E_HAL_ISPSCL2_COVER:
        case E_HAL_ISPSCL3_COVER:
        case E_HAL_ISPSCL4_COVER:
        case E_HAL_ISPSCL5_COVER:
            *pCmdqId = E_HAL_COVER_CMDQ_VPE_ID_0;
            bRet = TRUE;
            break;
        case E_HAL_DIP_COVER_ID:
            *pCmdqId = E_HAL_COVER_CMDQ_DIVP_ID_1;
            bRet = TRUE;
            break;
        default:
            HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[COVER]%s %d: wrong CoverId\n", __FUNCTION__, 117);
            bRet = FALSE;
            break;
    }
    return bRet;
}

inline void _HalCoverWriteDoubleBuffer(u32 COVER_Reg_Base, HalCoverIdType_e eCoverId, HalRgnCmdqIdType_e eCmdqId)
{
}

inline void _HalCoverSwitchRegBase(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, u32 *COVER_Reg_Base)
{
    switch (eCoverId)
    {
        case E_HAL_ISPSCL0_COVER:
        case E_HAL_ISPSCL1_COVER:
        case E_HAL_ISPSCL2_COVER:
        case E_HAL_ISPSCL3_COVER:
        case E_HAL_ISPSCL4_COVER:
        case E_HAL_ISPSCL5_COVER:
        case E_HAL_DIP_COVER_ID:
            *COVER_Reg_Base = *COVER_Reg_Base + (eWinId * 0x10);
            break;
        default:
            HALRGNERR("[%s]Wrong eCoverId=%d", __FUNCTION__, eCoverId);
            CamOsPanic("");
            break;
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
            COVER_Reg_HStart_Base = 0x42;
            COVER_Reg_VStart_Base = 0x46;
            COVER_Reg_HEnd_Base = 0x44;
            COVER_Reg_VEnd_Base = 0x48;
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
            _HalCoverWriteDoubleBuffer(COVER_Reg_Base, eCoverId, eCmdqId);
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
            COVER_Reg_Replace_R_Base = 0x4A;
            COVER_Reg_Replace_G_Base = 0x4A;
            COVER_Reg_Replace_B_Base = 0x4C;
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_Replace_R_Base);
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_Replace_G_Base);
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_Replace_B_Base);
            HalRgnWrite2ByteMsk(COVER_Reg_Base + COVER_Reg_Replace_R_Base, ptType->u8R, 0x00FF, eCmdqId);
            HalRgnWrite2ByteMsk(COVER_Reg_Base + COVER_Reg_Replace_G_Base, ptType->u8G << 8, 0xFF00, eCmdqId);
            HalRgnWrite2ByteMsk(COVER_Reg_Base + COVER_Reg_Replace_B_Base, ptType->u8B, 0x00FF, eCmdqId);
            _HalCoverWriteDoubleBuffer(COVER_Reg_Base, eCoverId, eCmdqId);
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
            COVER_Reg_Enable_Base = 0x40;
            _HalCoverSwitchRegBase(eCoverId, eWinId, &COVER_Reg_Enable_Base);
            HalRgnWrite2ByteMsk(COVER_Reg_Base + COVER_Reg_Enable_Base, bEn ? 0x0001 : 0x0000, 0x0001, eCmdqId);
            _HalCoverWriteDoubleBuffer(COVER_Reg_Base, eCoverId, eCmdqId);
            HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[COV]%s %d bEn=%hhd\n", __FUNCTION__, 250, bEn);
        }
    }
}

void HalCoverInit(void)
{
    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[COV]%s %d \n", __FUNCTION__, 254);
    gCovpfForSet[E_HAL_QUERY_COV_NULL] = NULL;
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
    if (pQFunc->stOutQ.pfForSet == NULL)
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_COV_NOTSUPPORT;
    }
    else
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_COV_OK;
    }
    return bRet;
}

unsigned char HalCoverTransHalId(const char *p8Str, HalCoverIdType_e *pCoverId)
{
    unsigned char ret = TRUE;

    if (strcmp(p8Str, "PORT0") == 0)
    {
        *pCoverId = E_HAL_ISPSCL0_COVER;
    }
    else if (strcmp(p8Str, "PORT1") == 0)
    {
        *pCoverId = E_HAL_ISPSCL1_COVER;
    }
    else if (strcmp(p8Str, "PORT2") == 0)
    {
        *pCoverId = E_HAL_ISPSCL2_COVER;
    }
    else if (strcmp(p8Str, "DIVP") == 0)
    {
        *pCoverId = E_HAL_DIP_COVER_ID;
    }
    else if (strcmp(p8Str, "PORT3") == 0)
    {
        *pCoverId = E_HAL_ISPSCL3_COVER;
    }
    else if (strcmp(p8Str, "PORT4") == 0)
    {
        *pCoverId = E_HAL_ISPSCL4_COVER;
    }
    else if (strcmp(p8Str, "PORT5") == 0)
    {
        *pCoverId = E_HAL_ISPSCL5_COVER;
    }
    else
    {
        ret = FALSE;
    }
    return ret;
}
