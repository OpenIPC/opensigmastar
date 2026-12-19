#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "../inc/hal_rgn_common.h"
#include "../../common/hal_rgn_if.h"
#include "../inc/hal_osd.h"
#include "../../common/hal_osd_if.h"

inline unsigned char _HalOsdIdTransCmdqID(HalOsdIdType_e eOsdId, HalRgnCmdqIdType_e *pCmdqId);
inline u32 _HalOsdGetBaseAddr(HalOsdIdType_e eOsdId);
inline u32 _HalGopOsdbRegBaseShift(HalOsdIdType_e eOsdId);
void _HalOsdGetBindReg(u32 u32GopOsdFlag, u16 *u16GopMap);
unsigned char HalOsdTransId(const char *p8Str, HalOsdIdType_e *pHalId);
unsigned char HalOsdColInvParamCheck(HalOsdColorInvParamConfig_t *ptColInvCfg);
void HalOsdSetOsdBypassForScEnable(HalOsdIdType_e eOsdId, unsigned char bEn);
unsigned char HalOsdSetBindGop(u32 u32GopOsdFlag);
void HalOsdSetOsdEnable(HalOsdIdType_e eOsdId, unsigned char bEn);
void HalOsdInit(void);
unsigned char HalOsdQuery(void *pQF);

void (*gOsdpfForSet[E_HAL_QUERY_OSD_MAX])(HalOsdIdType_e, void *);

inline unsigned char _HalOsdIdTransCmdqID(HalOsdIdType_e eOsdId, HalRgnCmdqIdType_e *pCmdqId)
{
    unsigned char bRet = TRUE;

    switch (eOsdId)
    {
        case E_HAL_OSD_PORT0:
        case E_HAL_OSD_PORT1:
        case E_HAL_OSD_PORT2:
        case E_HAL_OSD_PORT3:
        case E_HAL_OSD_PORT4:
        case E_HAL_OSD_PORT5:
            *pCmdqId = E_HAL_RGN_CMDQ_VPE_ID_0;
            break;
        case E_HAL_OSD_DIP:
            *pCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
            break;
        case E_HAL_OSD_LDC:
            *pCmdqId = E_HAL_RGN_CMDQ_LDC_ID_2;
            break;
        case E_HAL_OSD_DISP0_CUR:
        case E_HAL_OSD_DISP0_UI:
        case E_HAL_OSD_DISP1_CUR:
        case E_HAL_OSD_DISP1_UI:
            *pCmdqId = E_HAL_RGN_CMDQ_DISP_ID_3;
            break;
        default:
            HALRGNERR("[OSD]%s %d: wrong OSDId\n", __FUNCTION__, 67);
            bRet = FALSE;
            break;
    }
    return bRet;
}

inline u32 _HalOsdGetBaseAddr(HalOsdIdType_e eOsdId)
{
    u32 u32Base = 0;

    switch (eOsdId)
    {
        case E_HAL_OSD_PORT0:
            u32Base = 0x121400;
            break;
        case E_HAL_OSD_PORT1:
            u32Base = 0x121500;
            break;
        case E_HAL_OSD_PORT2:
            u32Base = 0x121600;
            break;
        case E_HAL_OSD_DIP:
            u32Base = 0x121900;
            break;
        case E_HAL_OSD_LDC:
            u32Base = 0x12F000;
            break;
        case E_HAL_OSD_PORT3:
            u32Base = 0x121700;
            break;
        case E_HAL_OSD_PORT4:
            u32Base = 0x121800;
            break;
        case E_HAL_OSD_PORT5:
            u32Base = 0x121900;
            break;
        case E_HAL_OSD_DISP0_CUR:
        case E_HAL_OSD_DISP0_UI:
        case E_HAL_OSD_DISP1_CUR:
        case E_HAL_OSD_DISP1_UI:
            u32Base = 0;
            break;
        default:
            HALRGNERR("[%s]Wrong eOsdId=%d", __FUNCTION__, eOsdId);
            CamOsPanic("");
            break;
    }
    return u32Base;
}

inline u32 _HalGopOsdbRegBaseShift(HalOsdIdType_e eOsdId)
{
    u32 u32RegBaseShift = 0xA0;

    switch (eOsdId)
    {
        case E_HAL_OSD_PORT0:
        case E_HAL_OSD_PORT1:
        case E_HAL_OSD_PORT2:
        case E_HAL_OSD_DIP:
        case E_HAL_OSD_PORT3:
        case E_HAL_OSD_PORT4:
        case E_HAL_OSD_PORT5:
            u32RegBaseShift = 0xA0;
            break;
        case E_HAL_OSD_LDC:
            u32RegBaseShift = 0xE2;
            break;
        case E_HAL_OSD_DISP0_CUR:
        case E_HAL_OSD_DISP0_UI:
        case E_HAL_OSD_DISP1_CUR:
        case E_HAL_OSD_DISP1_UI:
            u32RegBaseShift = 0;
            break;
        default:
            HALRGNERR("[%s]Wrong eOsdId=%d", __FUNCTION__, eOsdId);
            CamOsPanic("");
            break;
    }
    return u32RegBaseShift;
}

void _HalOsdGetBindReg(u32 u32GopOsdFlag, u16 *u16GopMap)
{
    if (u32GopOsdFlag & E_HAL_RGN_OSD_FLAG_LDC)
    {
        *u16GopMap = 0x1000;
    }
    else
    {
        *u16GopMap = 0;
    }
}

unsigned char HalOsdTransId(const char *p8Str, HalOsdIdType_e *pHalId)
{
    unsigned char ret = TRUE;

    if (strcmp(p8Str, "PORT0") == 0)
    {
        *pHalId = E_HAL_OSD_PORT0;
    }
    else if (strcmp(p8Str, "PORT1") == 0)
    {
        *pHalId = E_HAL_OSD_PORT1;
    }
    else if (strcmp(p8Str, "PORT2") == 0)
    {
        *pHalId = E_HAL_OSD_PORT2;
    }
    else if (strcmp(p8Str, "PORT3") == 0)
    {
        *pHalId = E_HAL_OSD_PORT3;
    }
    else if (strcmp(p8Str, "PORT4") == 0)
    {
        *pHalId = E_HAL_OSD_PORT4;
    }
    else if (strcmp(p8Str, "PORT5") == 0)
    {
        *pHalId = E_HAL_OSD_PORT5;
    }
    else if (strcmp(p8Str, "LDC") == 0)
    {
        *pHalId = E_HAL_OSD_LDC;
    }
    else if (strcmp(p8Str, "DIVP") == 0)
    {
        *pHalId = E_HAL_OSD_DIP;
    }
    else if (strcmp(p8Str, "DISP0_CUR") == 0)
    {
        *pHalId = E_HAL_OSD_DISP0_CUR;
    }
    else if (strcmp(p8Str, "DISP0_UI") == 0)
    {
        *pHalId = E_HAL_OSD_DISP0_UI;
    }
    else if (strcmp(p8Str, "DISP1_CUR") == 0)
    {
        *pHalId = E_HAL_OSD_DISP1_CUR;
    }
    else if (strcmp(p8Str, "DISP1_UI") == 0)
    {
        *pHalId = E_HAL_OSD_DISP1_UI;
    }
    else
    {
        ret = FALSE;
    }
    return ret;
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
    u32 OSD_Reg_Base;
    u32 OSDB_Reg_Shift_Base;
    unsigned char bRet = TRUE;
    u16 u16GopMap = 0;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[OSD]%s %d: Set BindGop  = [%lx]\n", __FUNCTION__, 233, u32GopOsdFlag);
    OSD_Reg_Base = 0x121000;
    OSDB_Reg_Shift_Base = 0x10;
    _HalOsdGetBindReg(u32GopOsdFlag, &u16GopMap);
    HalRgnWrite2ByteMsk(OSD_Reg_Base + OSDB_Reg_Shift_Base, u16GopMap, 0x1000, E_HAL_RGN_CMDQ_ID_NUM);
    return bRet;
}

void HalOsdSetOsdEnable(HalOsdIdType_e eOsdId, unsigned char bEn)
{
    u32 OSD_Reg_Base = 0;
    u32 OSDB_Reg_Shift_Base = 0;
    HalRgnCmdqIdType_e eCmdqId;

    if (eOsdId == E_HAL_OSD_DISP0_CUR || eOsdId == E_HAL_OSD_DISP0_UI || eOsdId == E_HAL_OSD_DISP1_CUR
        || eOsdId == E_HAL_OSD_DISP1_UI)
    {
        HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[OSD]%s %d: Skip enable_OSD ID:%d = [%d]\n", __FUNCTION__, 251, eOsdId, bEn);
    }
    else
    {
        HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[OSD]%s %d: Set enable_OSD  ID:%d = [%d]\n", __FUNCTION__, 255, eOsdId, bEn);
        OSD_Reg_Base = _HalOsdGetBaseAddr(eOsdId);
        if (OSD_Reg_Base == 0)
        {
            return;
        }
        OSDB_Reg_Shift_Base = _HalGopOsdbRegBaseShift(eOsdId);
        _HalOsdIdTransCmdqID(eOsdId, &eCmdqId);
        HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[OSD]%s %d: OSD_Reg_Base=0x%x, OSDB_Reg_Shift_Base=0x%x\n", __FUNCTION__, 263,
                  OSD_Reg_Base, OSDB_Reg_Shift_Base);
        HalRgnWrite2ByteMsk(OSD_Reg_Base + OSDB_Reg_Shift_Base, bEn ? 0x0001 : 0x0000, 0x0001, eCmdqId);
        if (OSD_Reg_Base == 0x12F000)
        {
            HalRgnWrite2ByteMsk(OSD_Reg_Base + OSDB_Reg_Shift_Base, bEn ? 0x0000 : 0x0002, 0x0002, eCmdqId);
            HalRgnWrite2ByteMsk(OSD_Reg_Base + OSDB_Reg_Shift_Base, bEn ? 0x0000 : 0x0040, 0x0040, eCmdqId);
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
    if (pQFunc->stOutQ.pfForSet == NULL)
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_OSD_NOTSUPPORT;
    }
    else
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_OSD_OK;
    }
    return bRet;
}
