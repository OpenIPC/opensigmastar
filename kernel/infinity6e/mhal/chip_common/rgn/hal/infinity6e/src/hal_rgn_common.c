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
void HalRgnUseCmdq(unsigned char bEn);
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
    if (*enFlag - (E_HAL_RGN_OSD_FLAG_PORT2|E_HAL_RGN_OSD_FLAG_PORT1|E_HAL_RGN_OSD_FLAG_PORT0) < 0x20 && (int)((0xd000d001U >> (*enFlag - (E_HAL_RGN_OSD_FLAG_PORT2|E_HAL_RGN_OSD_FLAG_PORT1| E_HAL_RGN_OSD_FLAG_PORT0) & 0xff)) << 0x1f) < 0)
        return 1;
    CamOsPrintf("\0014[GOP]%s %d: Bind Fail \n", __FUNCTION__, 0x4f);
    return 0;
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
            HALRGNERR("[GOP]Cnt overflow\n");
        CamOsTsemUp(&gstRgnTsem);
    }
    else
    {
        RIU_REG16(u32Reg) = u16Val;
        if ((u32Reg & 0xFF) != 0xFE)
            HALRGNDBG(HAL_RGN_DBG_LV_REG, "[GOP]%s %d: reg:%x val:%hx \n", __FUNCTION__, 107, (u32Reg & 0xFFFF00) + ((u32Reg & 0xFF) >> 1), u16Val);
    }
}

u16 HalRgnRead2Byte(u32 u32Reg)
{
    return RIU_REG16(u32Reg);
}

void HalRgnWrite2ByteMsk(u32 u32Reg, u16 u16Val, u16 u16Mask, HalRgnCmdqIdType_e eCmdqId)
{
    u16 *puVar1;

    if ((((eCmdqId < E_HAL_RGN_CMDQ_ID_NUM) && (gbUseCmdq != 0)) && (pgstCmdqBuf[eCmdqId] != NULL)) && (_tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdqMask != NULL))
    {
        CamOsTsemDown(&gstRgnTsem);
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16RegValue = u16Val;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16Mask = u16Mask;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u32RegAddr = u32Reg;
        gu32CmdCnt[eCmdqId] = gu32CmdCnt[eCmdqId] + 1;
        if (gu32CmdCnt[eCmdqId] == HAL_RGN_CMDQ_BUF_NUM)
            CamOsPrintf("\0014[GOP]Cnt overflow\n");
        CamOsTsemUp(&gstRgnTsem);
        return;
    }
    puVar1 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar1 = *puVar1 & ~u16Mask | u16Val & u16Mask;
    if (((u32Reg & 0xff) != 0xfe) && ((gbrgndbglv & 0x4) != 0))
        CamOsPrintf("\0017[GOP]%s %d: reg:%x val:%hx mask:%hx\n", __FUNCTION__, 0x8a, (u32Reg & 0xffff00) + ((u32Reg & 0xff) >> 1), u16Val, u16Mask);
}

void HalRgnInitCmdq(void)
{
    memset(_tRgnCmdqLocal, 0, sizeof(MHAL_CMDQ_CmdqInterface_t) * E_HAL_RGN_CMDQ_ID_NUM);
    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: out \n", __FUNCTION__, 143);
}

void HalRgnUseCmdq(unsigned char bEn)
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
        HALRGNERR("[GOP]%s %d: wrong CMDQId\n", __FUNCTION__, 190);
        return;
    }
    if (pstCmdq)
    {
        memcpy(&_tRgnCmdqLocal[eHalCmdqId], pstCmdq, sizeof(MHAL_CMDQ_CmdqInterface_t));
    }
    else if (_tRgnCmdqLocal[eHalCmdqId].MHAL_CMDQ_WriteRegCmdqMask)
        memset(&_tRgnCmdqLocal[eHalCmdqId], 0, sizeof(MHAL_CMDQ_CmdqInterface_t));
}

unsigned char HalRgnTransCmdqId(const char *p8Str, HalRgnCmdqIdType_e *pHalCmdqId)
{
    int iVar1;

    iVar1 = strcmp(p8Str,"VPE");
    if (iVar1 == 0)
    {
        *pHalCmdqId = E_HAL_RGN_CMDQ_VPE_ID_0;
    }
    else
    {
        iVar1 = strcmp(p8Str,"DIVP");
        if (iVar1 == 0)
        {
            *pHalCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
            return 1;
        }
        iVar1 = strcmp(p8Str,"LDC");
        if (iVar1 != 0)
        {
            return 0;
        }
        *pHalCmdqId = E_HAL_RGN_CMDQ_LDC_ID_2;
    }
    return 1;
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
    pQFunc->stOutQ.enQueryRet = (pQFunc->stOutQ.pfForSet != NULL) ? E_HAL_QUERY_RGN_OK : E_HAL_QUERY_RGN_NOTSUPPORT;
    return bRet;
}
