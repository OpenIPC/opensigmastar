#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_rgn_common.h"
#include "../../common/hal_rgn_if.h"
#include "../../../drv/inc/linux/rgn_debug.h"

#define RIU_BASE_ADDR           0xFD000000
#define RIU_REG16(u32Reg)       (*(volatile u16 *)(RIU_BASE_ADDR + ((u32Reg) << 1)))
#define HAL_RGN_CMDQ_BUF_NUM    32

void HalRgnUpdateReg(void);
unsigned char HalRgnCheckBindRation(HalRgnOsdFlag_e *enFlag);
void HalRgnWrite2Byte(unsigned int u32Reg, short unsigned int u16Val, HalRgnCmdqIdType_e eCmdqId);
short unsigned int HalRgnRead2Byte(unsigned int u32Reg);
void HalRgnWrite2ByteMsk(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalRgnCmdqIdType_e eCmdqId);
void HalRgnInitCmdq(void);
inline void HalRgnUseCmdq(unsigned char bEn);
void HalRgnInit(void);
void HalRgnDeinit(void);
void HalRgnSetCmdq(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HalRgnCmdqIdType_e eHalCmdqId);
unsigned char HalRgnTransCmdqId(const char *p8Str, HalRgnCmdqIdType_e *pHalCmdqId);
unsigned char HalRgnQuery(void *pQF);

MHAL_CMDQ_CmdqInterface_t _tRgnCmdqLocal[2];
MHAL_CMDQ_MultiCmdBufMask_t *pgstCmdqBuf[2];
unsigned int gu32CmdCnt[2];
CamOsTsem_t gstRgnTsem;
unsigned char gbUseCmdq;
unsigned char gbrgndbglv;
void (*gRgnpfForSet[E_HAL_QUERY_RGN_MAX])(HalRgnOsdFlag_e, void *);

void (*gRgnpfForSet[1])(HalRgnOsdFlag_e, void *);

void HalRgnUpdateReg(void)
{
    int iVar1;
    MHAL_CMDQ_CmdqInterface_t *pMVar2;

    iVar1 = 0;
    pMVar2 = _tRgnCmdqLocal;
    while( true )
    {
        if (((pgstCmdqBuf[iVar1] != NULL) && (gu32CmdCnt[iVar1] != 0)) && (pMVar2->MHAL_CMDQ_WriteRegCmdqMaskMulti != NULL))
        {
            (*pMVar2->MHAL_CMDQ_WriteRegCmdqMaskMulti) (pMVar2,pgstCmdqBuf[iVar1],(MS_U16)gu32CmdCnt[iVar1]);
            gu32CmdCnt[iVar1] = 0;
        }
        pMVar2 = pMVar2 + 1;
        if (iVar1 != 0) break;
        iVar1 = 1;
    }
}

unsigned char HalRgnCheckBindRation(HalRgnOsdFlag_e *enFlag)
{
    if ((int)(*enFlag << 0x1c) < 0)
    {
        CamOsPrintf("\0014[GOP]%s %d: Bind Fail \n",__FUNCTION__,0x49);
        return 0;
    }
    return 1;
}

void HalRgnWrite2Byte(unsigned int u32Reg, short unsigned int u16Val, HalRgnCmdqIdType_e eCmdqId)
{
    if (pgstCmdqBuf[eCmdqId] && eCmdqId < E_HAL_RGN_CMDQ_ID_NUM && gbUseCmdq && _tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdq)
    {

        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16Mask = 0xFFFF;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16RegValue = u16Val;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u32RegAddr = u32Reg;
        gu32CmdCnt[eCmdqId]++;
        if (gu32CmdCnt[eCmdqId] == HAL_RGN_CMDQ_BUF_NUM)
            HALRGNERR("[GOP]Cnt overflow\n");

    }
    else
    {
        RIU_REG16(u32Reg) = u16Val;
        if ((u32Reg & 0xFF) != 0xFE)
            HALRGNDBG(HAL_RGN_DBG_LV_REG, "[GOP]%s %d: reg:%x val:%hx \n", __FUNCTION__, 101, (u32Reg & 0xFFFF00) + ((u32Reg & 0xFF) >> 1), u16Val);
    }
}

short unsigned int HalRgnRead2Byte(unsigned int u32Reg)
{
    return RIU_REG16(u32Reg);
}

void HalRgnWrite2ByteMsk(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalRgnCmdqIdType_e eCmdqId)
{
    volatile u16 *puVar1;

    if ((((pgstCmdqBuf[eCmdqId] != NULL) && (eCmdqId < E_HAL_RGN_CMDQ_ID_NUM)) && (gbUseCmdq != 0)) && (_tRgnCmdqLocal[eCmdqId].MHAL_CMDQ_WriteRegCmdqMask != NULL))
    {

        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16RegValue = u16Val;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u16Mask = u16Mask;
        pgstCmdqBuf[eCmdqId][gu32CmdCnt[eCmdqId]].u32RegAddr = u32Reg;
        gu32CmdCnt[eCmdqId] = gu32CmdCnt[eCmdqId] + 1;
        if (gu32CmdCnt[eCmdqId] == 0x20)
            CamOsPrintf("\0014[GOP]Cnt overflow\n");

        return;
    }
    puVar1 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar1 = *puVar1 & ~u16Mask | u16Val & u16Mask;
    if (((u32Reg & 0xff) != 0xfe) && ((gbrgndbglv & 0x4) != 0))
        CamOsPrintf("\0017[GOP]%s %d: reg:%x val:%hx mask:%hx\n", __FUNCTION__, 0x82, (u32Reg & 0xffff00) + ((u32Reg & 0xff) >> 1), u16Val, u16Mask);
}

void HalRgnInitCmdq(void)
{
    __memzero(_tRgnCmdqLocal,200);
    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        CamOsPrintf("\0017[GOP]%s %d: out \n",__FUNCTION__,0x88);
        return;
    }
}

inline void HalRgnUseCmdq(unsigned char bEn)
{
    gbUseCmdq = bEn;
}

void HalRgnInit(void)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pMVar1;

    pMVar1 = pgstCmdqBuf[0];
    if (pgstCmdqBuf[0] == NULL)
    {
        pgstCmdqBuf[0] = CamOsMemAlloc(0x100);
        gu32CmdCnt[0] = (u32)pMVar1;
    }
    pMVar1 = pgstCmdqBuf[1];
    if (pgstCmdqBuf[1] == NULL)
    {
        pgstCmdqBuf[1] = CamOsMemAlloc(0x100);
        gu32CmdCnt[1] = (u32)pMVar1;
    }
    gbUseCmdq = 1;
}

void HalRgnDeinit(void)
{
    if (pgstCmdqBuf[0] != NULL)
    {
        CamOsMemRelease(pgstCmdqBuf[0]);
        pgstCmdqBuf[0] = NULL;
        gu32CmdCnt[0] = 0;
    }
    if (pgstCmdqBuf[1] != NULL)
    {
        CamOsMemRelease(pgstCmdqBuf[1]);
        pgstCmdqBuf[1] = NULL;
        gu32CmdCnt[1] = 0;
    }
    gbUseCmdq = 0;
}

void HalRgnSetCmdq(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HalRgnCmdqIdType_e eHalCmdqId)
{
    if (E_HAL_RGN_CMDQ_DIVP_ID_1 < eHalCmdqId)
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong CMDQId\n",__FUNCTION__,0xb7);
        return;
    }
    if (pstCmdq != NULL)
    {
        memcpy(_tRgnCmdqLocal + eHalCmdqId,pstCmdq,100);
        return;
    }
    if (_tRgnCmdqLocal[eHalCmdqId].MHAL_CMDQ_WriteRegCmdqMask != NULL)
    {
        __memzero(_tRgnCmdqLocal + eHalCmdqId,100);
        return;
    }
}

unsigned char HalRgnTransCmdqId(const char *p8Str, HalRgnCmdqIdType_e *pHalCmdqId)
{
    u32 uVar1;

    uVar1 = strcmp(p8Str,"VPE");
    if (uVar1 == 0)
    {
        *pHalCmdqId = E_HAL_RGN_CMDQ_VPE_ID_0;
        return 1;
    }
    uVar1 = strcmp(p8Str,"DIVP");
    if (uVar1 == 0)
    {
        *pHalCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
        return 1;
    }
    return 0;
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
