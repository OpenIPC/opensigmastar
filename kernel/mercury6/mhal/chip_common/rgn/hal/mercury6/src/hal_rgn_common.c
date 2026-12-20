#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "../inc/hal_rgn_common.h"
#include "../../common/hal_rgn_if.h"

#define RIU_BASE_ADDR           0xFD000000
#define RIU_REG16(u32Reg)       (*(volatile u16 *)(RIU_BASE_ADDR + ((u32Reg) << 1)))
#define HAL_RGN_CMDQ_BUF_NUM    32

void HalRgnUpdateReg(void);
unsigned char HalRgnCheckBindRation(HalRgnOsdFlag_e *enFlag);
void HalRgnWrite2Byte(u32 u32Reg, u16 u16Val, HalRgnCmdqIdType_e eCmdqId);
u16 HalRgnRead2Byte(u32 u32Reg);
void HalRgnWrite2ByteMsk(u32 u32Reg, u16 u16Val, u16 u16Mask, HalRgnCmdqIdType_e eCmdqId);
void HalRgnInitCmdq(void);
inline void HalRgnUseCmdq(unsigned char bEn);
void HalRgnInit(void);
void HalRgnDeinit(void);
void HalRgnSetCmdq(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HalRgnCmdqIdType_e eHalCmdqId);
unsigned char HalRgnTransCmdqId(const char *p8Str, HalRgnCmdqIdType_e *pHalCmdqId);
unsigned char HalRgnQuery(void *pQF);

MHAL_CMDQ_CmdqInterface_t _tRgnCmdqLocal[E_HAL_RGN_CMDQ_ID_NUM];
MHAL_CMDQ_MultiCmdBufMask_t *pgstCmdqBuf[E_HAL_RGN_CMDQ_ID_NUM];
u32 gu32CmdCnt[E_HAL_RGN_CMDQ_ID_NUM];
CamOsTsem_t gstRgnTsem;
unsigned char gbUseCmdq;
unsigned char gbrgndbglv;
void (*gRgnpfForSet[E_HAL_QUERY_RGN_MAX])(HalRgnOsdFlag_e, void *);

void HalRgnUpdateReg(void)
{
    HalRgnCmdqIdType_e enType;

    CamOsTsemDown(&gstRgnTsem);
    for (enType = E_HAL_RGN_CMDQ_VPE_ID_0; enType < E_HAL_RGN_CMDQ_ID_NUM; enType++)
    {
        if (pgstCmdqBuf[enType] && gu32CmdCnt[enType] && _tRgnCmdqLocal[enType].MHAL_CMDQ_WriteRegCmdqMaskMulti)
        {
            _tRgnCmdqLocal[enType].MHAL_CMDQ_WriteRegCmdqMaskMulti(&_tRgnCmdqLocal[enType], pgstCmdqBuf[enType], gu32CmdCnt[enType]);
            gu32CmdCnt[enType] = 0;
        }
    }
    CamOsTsemUp(&gstRgnTsem);
}

unsigned char HalRgnCheckBindRation(HalRgnOsdFlag_e *enFlag)
{
    unsigned char bRet;
    u32 u32Flag = *enFlag;
    u32 u32DefBind;

    u32DefBind = E_HAL_RGN_OSD_FLAG_PORT0 | E_HAL_RGN_OSD_FLAG_PORT1 | E_HAL_RGN_OSD_FLAG_PORT2 | E_HAL_RGN_OSD_FLAG_PORT3 |
                 E_HAL_RGN_OSD_FLAG_PORT4 | E_HAL_RGN_OSD_FLAG_DISP0_CUR | E_HAL_RGN_OSD_FLAG_DISP0_UI |
                 E_HAL_RGN_OSD_FLAG_DISP1_CUR | E_HAL_RGN_OSD_FLAG_DISP1_UI;
    if (u32Flag == (u32DefBind | E_HAL_RGN_OSD_FLAG_PORT5) || u32Flag == (u32DefBind | E_HAL_RGN_OSD_FLAG_DIP)
        || u32Flag == (u32DefBind | E_HAL_RGN_OSD_FLAG_LDC))
    {
        bRet = TRUE;
    }
    else
    {
        bRet = FALSE;
        HALRGNERR("[GOP]%s %d: Bind Fail \n", __FUNCTION__, 80);
    }
    return bRet;
}

void HalRgnWrite2Byte(u32 u32Reg, u16 u16Val, HalRgnCmdqIdType_e eCmdqId)
{
    if (eCmdqId < E_HAL_RGN_CMDQ_ID_NUM && pgstCmdqBuf[eCmdqId] && gbUseCmdq && _tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdq)
    {
        CamOsTsemDown(&gstRgnTsem);
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16Mask = 0xFFFF;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16RegValue = u16Val;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u32RegAddr = u32Reg;
        gu32CmdCnt[eCmdqId]++;
        if (gu32CmdCnt[eCmdqId] == HAL_RGN_CMDQ_BUF_NUM)
        {
            HALRGNERR("[GOP]Cnt overflow\n");
            if (_tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdqMaskMulti)
                _tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdqMaskMulti(&_tRgnCmdqLocal[eCmdqId], pgstCmdqBuf[eCmdqId], gu32CmdCnt[eCmdqId]);
            gu32CmdCnt[eCmdqId] = 0;
        }
        CamOsTsemUp(&gstRgnTsem);
    }
    else
    {
        RIU_REG16(u32Reg) = u16Val;
        if ((u32Reg & 0xFF) != 0xFE)
            HALRGNDBG(HAL_RGN_DBG_LV_REG, "[GOP]%s %d: reg:%x val:%hx \n", __FUNCTION__, 108,
                      (u32Reg & 0xFFFF00) + ((u32Reg & 0xFF) >> 1), u16Val);
    }
}

u16 HalRgnRead2Byte(u32 u32Reg)
{
    return RIU_REG16(u32Reg);
}

void HalRgnWrite2ByteMsk(u32 u32Reg, u16 u16Val, u16 u16Mask, HalRgnCmdqIdType_e eCmdqId)
{
    if (gbrgndbglv & HAL_RGN_DBG_LV_REGMSK)
        CamOsPrintf("[GOP]reg:0x%06x val:0x%04x mask:0x%04x\n", (u32Reg & 0xFFFF00) | ((u32Reg & 0xFF) >> 1), u16Val, u16Mask);
    if (eCmdqId < E_HAL_RGN_CMDQ_ID_NUM && pgstCmdqBuf[eCmdqId] && gbUseCmdq && _tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdqMask)
    {
        CamOsTsemDown(&gstRgnTsem);
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16RegValue = u16Val;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16Mask = u16Mask;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u32RegAddr = u32Reg;
        gu32CmdCnt[eCmdqId]++;
        if (gu32CmdCnt[eCmdqId] == HAL_RGN_CMDQ_BUF_NUM)
        {
            HALRGNERR("[GOP]Cnt overflow\n");
            if (_tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdqMaskMulti)
                _tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdqMaskMulti(&_tRgnCmdqLocal[eCmdqId], pgstCmdqBuf[eCmdqId], gu32CmdCnt[eCmdqId]);
            gu32CmdCnt[eCmdqId] = 0;
        }
        CamOsTsemUp(&gstRgnTsem);
    }
    else
    {
        RIU_REG16(u32Reg) = (u16Val & u16Mask) | (RIU_REG16(u32Reg) & ~u16Mask);
    }
}

void HalRgnInitCmdq(void)
{
    memset(_tRgnCmdqLocal, 0, sizeof(MHAL_CMDQ_CmdqInterface_t) * E_HAL_RGN_CMDQ_ID_NUM);
    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: out \n", __FUNCTION__, 144);
}

inline void HalRgnUseCmdq(unsigned char bEn)
{
    gbUseCmdq = bEn;
}

void HalRgnInit(void)
{
    HalRgnCmdqIdType_e enType;

    CamOsTsemInit(&gstRgnTsem, 1);
    CamOsTsemDown(&gstRgnTsem);
    for (enType = E_HAL_RGN_CMDQ_VPE_ID_0; enType < E_HAL_RGN_CMDQ_ID_NUM; enType++)
    {
        if (pgstCmdqBuf[enType] == NULL)
        {
            pgstCmdqBuf[enType] = CamOsMemAlloc(sizeof(MHAL_CMDQ_MultiCmdBufMask_t) * HAL_RGN_CMDQ_BUF_NUM);
            gu32CmdCnt[enType] = 0;
        }
    }
    HalRgnUseCmdq(1);
    CamOsTsemUp(&gstRgnTsem);
}

void HalRgnDeinit(void)
{
    HalRgnCmdqIdType_e enType;

    CamOsTsemDown(&gstRgnTsem);
    for (enType = E_HAL_RGN_CMDQ_VPE_ID_0; enType < E_HAL_RGN_CMDQ_ID_NUM; enType++)
    {
        if (pgstCmdqBuf[enType])
        {
            CamOsMemRelease(pgstCmdqBuf[enType]);
            pgstCmdqBuf[enType] = NULL;
            gu32CmdCnt[enType] = 0;
        }
    }
    HalRgnUseCmdq(0);
    CamOsTsemUp(&gstRgnTsem);
    CamOsTsemDeinit(&gstRgnTsem);
}

void HalRgnSetCmdq(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HalRgnCmdqIdType_e eHalCmdqId)
{
    if (eHalCmdqId >= E_HAL_RGN_CMDQ_ID_NUM)
    {
        HALRGNERR("[GOP]%s %d: wrong CMDQId\n", __FUNCTION__, 191);
        return;
    }
    if (pstCmdq)
    {
        memcpy(&_tRgnCmdqLocal[eHalCmdqId], pstCmdq, sizeof(MHAL_CMDQ_CmdqInterface_t));
    }
    else
    {
        if (_tRgnCmdqLocal[eHalCmdqId].MHAL_CMDQ_WriteRegCmdqMask)
        {
            memset(&_tRgnCmdqLocal[eHalCmdqId], 0, sizeof(MHAL_CMDQ_CmdqInterface_t));
        }
    }
}

unsigned char HalRgnTransCmdqId(const char *p8Str, HalRgnCmdqIdType_e *pHalCmdqId)
{
    unsigned char ret = TRUE;

    if (strcmp(p8Str, "VPE") == 0)
    {
        *pHalCmdqId = E_HAL_RGN_CMDQ_VPE_ID_0;
    }
    else if (strcmp(p8Str, "DIVP") == 0)
    {
        *pHalCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
    }
    else if (strcmp(p8Str, "LDC") == 0)
    {
        *pHalCmdqId = E_HAL_RGN_CMDQ_LDC_ID_2;
    }
    else if (strcmp(p8Str, "DISP") == 0)
    {
        *pHalCmdqId = E_HAL_RGN_CMDQ_DISP_ID_3;
    }
    else
    {
        ret = FALSE;
    }
    return ret;
}

unsigned char HalRgnQuery(void *pQF)
{
    unsigned char bRet = TRUE;
    HalRgnQueryFuncConfig_t *pQFunc = (HalRgnQueryFuncConfig_t *)pQF;

    if (pQFunc->stInQ.enQF < E_HAL_QUERY_RGN_MAX)
    {
        pQFunc->stOutQ.pfForSet = gRgnpfForSet[pQFunc->stInQ.enQF];
        pQFunc->stOutQ.pfForPatch = NULL;
    }
    if (pQFunc->stOutQ.pfForSet == NULL)
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_RGN_NOTSUPPORT;
    }
    else
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_RGN_OK;
    }
    return bRet;
}
