#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../inc/linux/drv_scl_os.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/infinity6e/scl/inc/hal_scl_st.h"
#include "../inc/scl_dbg.h"
#include "../inc/drv_scl_ctx.h"
#include "../../../hal/infinity6e/scl/inc/hal_utility.h"
#include "cam_os_wrapper.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define DRV_SCL_CTX_INST_MAX     4
#define DRV_SCL_CTX_INQUIRE_SIZE 0x800
#define DRV_SCL_CTX_REGBUF_SIZE  0x1600
#define DRV_SCL_CTX_GFP          0xD0
#define DRV_SCL_CTX_SRAM_SIZE    0xA80

#define DRV_SCL_CTX_MSG_PREFIX "[%s] [%s @ %d] "

#define DRV_SCL_CTX_DBG(line, fmt, args...)                                                          \
    do                                                                                               \
    {                                                                                                \
        if (gbDbgMessageLv[1] & 0x01)                                                                \
        {                                                                                            \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING DRV_SCL_CTX_MSG_PREFIX fmt                  \
                                          : KERN_DEBUG DRV_SCL_CTX_MSG_PREFIX fmt,                   \
                        "DRV_SCL_CTX", __FUNCTION__, line, ##args);                                  \
        }                                                                                            \
    } while (0)

#define DRV_SCL_CTX_ERR(line, fmt, args...) \
    CamOsPrintf(KERN_WARNING "\033[1;31m" DRV_SCL_CTX_MSG_PREFIX fmt "\033[m", "DRV_SCL_CTX", __FUNCTION__, line, ##args)

#define SCL_ERR(fmt, args...) CamOsPrintf(KERN_WARNING "\033[1;31m" fmt "\033[m", ##args)

unsigned char DrvSclCtxInit(void);
unsigned char DrvSclCtxDeInit(void);
DrvSclCtxConfig_t *DrvSclCtxAllocate(DrvSclCtxIdType_e enCtxId);
DrvSclCtxLastCtxType_e DrvSclCtxIsLastHandler(DrvSclCtxConfig_t *pstDrvCtx);
unsigned char DrvSclCtxFree(DrvSclCtxConfig_t *pstDrvCtx);
DrvSclCtxConfig_t *DrvSclCtxGetCtx(short unsigned int u16Inst);
static DrvSclCtxLockConfig_t *_DrvSclCtxGetLockConfig(DrvSclCtxIdType_e enCtxId);
unsigned char DrvSclCtxSetLockConfig(DrvSclCtxIdType_e enCtxId);
unsigned char DrvSclCtxSetUnlockConfig(DrvSclCtxIdType_e enCtxId);
void DrvSclCtxDumpInquireBuf(void *pvCtx);
void DrvSclCtxDumpRegSetting(long unsigned int u32RegAddr, unsigned char bAllbank, void *pvCtx);

DrvSclCtxConfig_t gstGeneralCtx;

DrvSclCtxConfig_t gstSclCtxTbl[4];

DrvSclCtxLockConfig_t gstSclCtxLockTbl;

static unsigned char m_bCtxInit;

unsigned char DrvSclCtxInit(void)
{
    DrvSclCtxConfig_t *pDVar3;
    int iVar6;
    u8 u8CtxLockName[1][16] = {"SCLCTXLOCK1"};

    if (m_bCtxInit == 1)
        return 1;
    m_bCtxInit = 1;
    DrvSclOsMemset(&gstSclCtxLockTbl,0,0xc);
    gstSclCtxLockTbl.bLock = 0;
    gstSclCtxLockTbl.s32Mutex = DrvSclOsCreateSpinlock(E_DRV_SCLOS_FIFO,u8CtxLockName[0],1);
    gstSclCtxLockTbl.s32Sem = DrvSclOsTsemInit(1);
    if ((gstSclCtxLockTbl.s32Mutex == -1) || (gstSclCtxLockTbl.s32Sem == -1))
    {
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Allocate Lock Config [%ld] Fail\n\033[m", "DRV_SCL_CTX", __FUNCTION__, 0x48, 0);
        DrvSclOsDeleteSpinlock(gstSclCtxLockTbl.s32Mutex);
        DrvSclOsTsemDeinit(gstSclCtxLockTbl.s32Sem);
    }
    else
    {
        DrvSclOsMemset(&gstGeneralCtx,0,0x2c);
        gstGeneralCtx.stCtx.u32TblCnt = 0;
        gstGeneralCtx.stCtx.pvValueIdxTbl = DrvSclOsMemalloc(0x1600,0xd0);
        gstGeneralCtx.stCtx.pvInquireTbl = DrvSclOsMemalloc(0x800,0xd0);
        gstGeneralCtx.stCtx.pvSclMhalCtx = DrvSclOsMemalloc(0x378,0xd0);
        gstGeneralCtx.stCtx.pvSclHalHwCtx = DrvSclOsMemalloc(0x430,0xd0);
        if ((gstGeneralCtx.stCtx.pvValueIdxTbl != NULL) && (((gstGeneralCtx.stCtx.pvInquireTbl != NULL && (gstGeneralCtx.stCtx.pvSclMhalCtx != NULL)) && (gstGeneralCtx.stCtx.pvSclHalHwCtx != NULL))))
        {
            DrvSclOsMemset(gstGeneralCtx.stCtx.pvValueIdxTbl,0,0x1600);
            DrvSclOsMemset(gstGeneralCtx.stCtx.pvInquireTbl,0,0x800);
            DrvSclOsMemset(gstGeneralCtx.stCtx.pvSclMhalCtx,0,0x378);
            DrvSclOsMemset(gstGeneralCtx.stCtx.pvSclHalHwCtx,0,0x430);
            if (gstGeneralCtx.stCtx.pvSramTbl[0] != NULL)
                DrvSclOsMemset(gstGeneralCtx.stCtx.pvSramTbl[0],0,0);
            HalUtilitySetDefaultBuffer (gstGeneralCtx.stCtx.pvValueIdxTbl,gstGeneralCtx.stCtx.pvInquireTbl, &gstGeneralCtx.stCtx.u32TblCnt);
            if (gstGeneralCtx.stCtx.pvSramTbl[0] != NULL)
                HalUtilitySetDefaultWdrTblBuffer (gstGeneralCtx.stCtx.pvSramTbl[0],gstGeneralCtx.stCtx.u32SramTblCnt);
            HalUtilityInit(gstSclCtxLockTbl.s32Mutex);
            DrvSclOsMemset(gstSclCtxTbl,0,0xb0);
            pDVar3 = gstSclCtxTbl;
            for (iVar6 = 0; iVar6 < 4; iVar6++)
            {
                pDVar3->u16InstId = iVar6;
                pDVar3->bUsed = 0;
                pDVar3->enCtxId = E_DRV_SCL_CTX_ID_SC_ALL;
                pDVar3 = pDVar3 + 1;
            }
            return 1;
        }
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Allocate General Ctx Fail\n\033[m", "DRV_SCL_CTX", __FUNCTION__, 0x69);
    }
    return 0;
}

unsigned char DrvSclCtxDeInit(void)
{
    DrvSclCtxConfig_t *pDVar2;
    int iVar3;
    bool bVar4;

    if (m_bCtxInit == 0)
        return true;
    m_bCtxInit = 0;
    HalUtilityDeInit();
    bVar4 = (gstSclCtxLockTbl.s32Sem & gstSclCtxLockTbl.s32Mutex) == 0xffffffff;
    if (!bVar4)
    {
        DrvSclOsDeleteSpinlock(gstSclCtxLockTbl.s32Mutex);
        DrvSclOsTsemDeinit(gstSclCtxLockTbl.s32Sem);
        gstSclCtxLockTbl.bLock = 0;
        gstSclCtxLockTbl.s32Mutex = -1;
        gstSclCtxLockTbl.s32Sem = -1;
    }
    gstGeneralCtx.bUsed = 0;
    gstGeneralCtx.enCtxId = E_DRV_SCL_CTX_ID_SC_ALL;
    gstGeneralCtx.stCtx.u32TblCnt = 0;
    DrvSclOsMemFree(gstGeneralCtx.stCtx.pvValueIdxTbl);
    DrvSclOsMemFree(gstGeneralCtx.stCtx.pvInquireTbl);
    DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSclMhalCtx);
    DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSclHalHwCtx);
    gstGeneralCtx.stCtx.pvValueIdxTbl = NULL;
    gstGeneralCtx.stCtx.pvInquireTbl = NULL;
    gstGeneralCtx.stCtx.pvSclMhalCtx = NULL;
    gstGeneralCtx.stCtx.pvSclHalHwCtx = NULL;
    if (gstGeneralCtx.stCtx.pvSramTbl[0] != NULL)
    {
        DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSramTbl[0]);
        gstGeneralCtx.stCtx.pvSramTbl[0] = NULL;
        gstGeneralCtx.stCtx.u32SramTblCnt[0] = 0;
    }
    pDVar2 = gstSclCtxTbl;
    for (iVar3 = 0; iVar3 < 4; iVar3++)
    {
        pDVar2->bUsed = 0;
        pDVar2->enCtxId = E_DRV_SCL_CTX_ID_NUM;
        (pDVar2->stCtx).u32TblCnt = 0;
        if (gstGeneralCtx.stCtx.pvSramTbl[0] != NULL)
        {
            DrvSclOsMemFree((pDVar2->stCtx).pvSramTbl[0]);
            (pDVar2->stCtx).pvSramTbl[0] = NULL;
            (pDVar2->stCtx).u32SramTblCnt[0] = 0;
        }
        pDVar2 = pDVar2 + 1;
    }
    return bVar4;
}

DrvSclCtxConfig_t *DrvSclCtxAllocate(DrvSclCtxIdType_e enCtxId)
{
    DrvSclCtxConfig_t *pstDrvCtx = NULL;

    unsigned char      u8bRet    = FALSE;
    unsigned int       u32RegSize = (enCtxId == E_DRV_SCL_CTX_ID_SC_ALL) ? DRV_SCL_CTX_REGBUF_SIZE : 0;
    unsigned int       u32MhalSize = (enCtxId == E_DRV_SCL_CTX_ID_SC_ALL) ? sizeof(MhalSclHandleConfig_t) : 0;
    unsigned int       u32HwSize = (enCtxId == E_DRV_SCL_CTX_ID_SC_ALL) ? sizeof(HalSclHwCtxConfig_t) : 0;
    HalUtilityIdType_e enUtiId = (enCtxId == E_DRV_SCL_CTX_ID_SC_ALL) ? E_HAL_SCL_UTI_ID_SC_ALL : E_HAL_SCL_UTI_ID_NUM;
    short unsigned int u16Start, u16End;
    unsigned int       i, j;
    u16Start = enCtxId * DRV_SCL_CTX_INST_MAX;
    u16End   = u16Start + DRV_SCL_CTX_INST_MAX;
    for (i = u16Start; i < u16End; i++)
    {
        if (gstSclCtxTbl[i].bUsed == FALSE)
        {
            pstDrvCtx = &gstSclCtxTbl[i];
            gstSclCtxTbl[i].bUsed   = TRUE;
            gstSclCtxTbl[i].enCtxId = enCtxId;
            gstSclCtxTbl[i].stCtx.u32TblCnt = 0;
            gstSclCtxTbl[i].stCtx.pvValueIdxTbl = DrvSclOsMemalloc(u32RegSize, DRV_SCL_CTX_GFP);
            gstSclCtxTbl[i].stCtx.pvInquireTbl  = DrvSclOsMemalloc(DRV_SCL_CTX_INQUIRE_SIZE, DRV_SCL_CTX_GFP);
            gstSclCtxTbl[i].stCtx.pvSclMhalCtx  = DrvSclOsMemalloc(u32MhalSize, DRV_SCL_CTX_GFP);
            gstSclCtxTbl[i].stCtx.pvSclHalHwCtx = DrvSclOsMemalloc(u32HwSize, DRV_SCL_CTX_GFP);
            if (gstSclCtxTbl[i].stCtx.pvValueIdxTbl == NULL || gstSclCtxTbl[i].stCtx.pvInquireTbl == NULL || gstSclCtxTbl[i].stCtx.pvSclMhalCtx == NULL || gstSclCtxTbl[i].stCtx.pvSclHalHwCtx == NULL)
            {
                if (gstSclCtxTbl[i].stCtx.pvValueIdxTbl)
                {
                    DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvValueIdxTbl);
                    gstSclCtxTbl[i].stCtx.pvValueIdxTbl = NULL;
                }
                if (gstSclCtxTbl[i].stCtx.pvInquireTbl)
                {
                    DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvInquireTbl);
                    gstSclCtxTbl[i].stCtx.pvInquireTbl = NULL;
                }
                if (gstSclCtxTbl[i].stCtx.pvSclMhalCtx)
                {
                    DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvSclMhalCtx);
                    gstSclCtxTbl[i].stCtx.pvSclMhalCtx = NULL;
                }
                if (gstSclCtxTbl[i].stCtx.pvSclHalHwCtx)
                {
                    DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvSclHalHwCtx);
                    gstSclCtxTbl[i].stCtx.pvSclHalHwCtx = NULL;
                }
                for (j = 0; j < E_HAL_SCL_CTX_CMDBUF_NUM; j++)
                {
                    if (gstSclCtxTbl[i].stCtx.pvSramTbl[j])
                    {
                        DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvSramTbl[j]);
                        gstSclCtxTbl[i].stCtx.pvSramTbl[j] = NULL;
                    }
                }
                DRV_SCL_CTX_ERR(310, "Inst [%ld] Allocate Buffer Fail\n", i);
                return NULL;
            }
            DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvValueIdxTbl, 0, u32RegSize);
            DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvInquireTbl, 0, DRV_SCL_CTX_INQUIRE_SIZE);
            DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvSclMhalCtx, 0, u32MhalSize);
            DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvSclHalHwCtx, 0, u32HwSize);
            for (j = 0; j < E_HAL_SCL_CTX_CMDBUF_NUM; j++)
            {
                if (gstSclCtxTbl[i].stCtx.pvSramTbl[j])
                    DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvSramTbl[j], 0, 0);
            }
            HalUtilityCreateInst(enUtiId, gstSclCtxTbl[i].stCtx.pvValueIdxTbl);
            u8bRet = TRUE;
            break;
        }
    }
    if (u8bRet != FALSE)
    {
        DRV_SCL_CTX_DBG(345, "InstId [%hu] DrvCtx [%lx] HalCtx [%lx] MhalCtx [%lx] HalHwCtx [%lx] ValueIdxTbl [%lx]\n", gstSclCtxTbl[i].u16InstId, (unsigned int)pstDrvCtx, (unsigned int)&gstSclCtxTbl[i].stCtx, (unsigned int)gstSclCtxTbl[i].stCtx.pvSclMhalCtx, (unsigned int)gstSclCtxTbl[i].stCtx.pvSclHalHwCtx, (unsigned int)gstSclCtxTbl[i].stCtx.pvValueIdxTbl);
        return pstDrvCtx;
    }
    DRV_SCL_CTX_ERR(337, "Can't find empty inst\n");
    return NULL;
}

DrvSclCtxLastCtxType_e DrvSclCtxIsLastHandler(DrvSclCtxConfig_t *pstDrvCtx)
{
    bool bVar1;
    short sVar2;
    int iVar3;
    u32 uVar4;
    u32 uVar5;
    void *pvVar6;
    short sVar7;
    short sVar8;
    int iVar9;

    if (pstDrvCtx == NULL)
        return E_DRV_SCL_CTX_LAST_SC_NONE;
    sVar8 = 0;
    sVar7 = 0;
    sVar2 = 0;
    bVar1 = false;
    uVar4 = (pstDrvCtx->enCtxId & 0x3fff) * 4;
    uVar5 = ((uVar4 + 4 & 0xffff) < uVar4) ? 1 : 5;
    iVar3 = uVar4 + uVar5;
    while ( true )
    {
        uVar4 = iVar3 - uVar5;
        uVar5 = uVar5 - 1 & 0xffff;
        uVar4 = uVar4 & 0xffff;
        if (uVar5 == 0)
            break;
        if (gstSclCtxTbl[uVar4].bUsed == 1)
        {
            sVar7 = sVar7 + 1;
            if (pstDrvCtx->enCtxId == E_DRV_SCL_CTX_ID_SC_ALL)
            {
                iVar9 = *(int *)((int)gstSclCtxTbl[uVar4].stCtx.pvSclMhalCtx + 0x368);
                if (iVar9 == 0)
                {
                    sVar2 = sVar2 + 1;
                }
                else if (iVar9 == 1)
                    sVar8 = sVar8 + 1;
            }
            if (pstDrvCtx == gstSclCtxTbl + uVar4)
                bVar1 = true;
        }
    }
    if (!bVar1)
        return E_DRV_SCL_CTX_LAST_SC_NONE;
    if (sVar7 != 1)
    {
        pvVar6 = (pstDrvCtx->stCtx).pvSclMhalCtx;
        if (sVar2 != 1 || *(int *)((int)pvVar6 + 0x368) != 0)
        {
            if (sVar8 == 1)
            {
                if (*(int *)((int)pvVar6 + 0x368) == 1)
                    return E_DRV_SCL_CTX_LAST_SC_SUB;
                return E_DRV_SCL_CTX_LAST_SC_NONE;
            }
            return E_DRV_SCL_CTX_LAST_SC_NONE;
        }
        return E_DRV_SCL_CTX_LAST_SC_MAIN;
    }
    return E_DRV_SCL_CTX_LAST_SC_ALL;
}

unsigned char DrvSclCtxFree(DrvSclCtxConfig_t *pstDrvCtx)
{
    void *pstCfg;
    int iVar2;
    u8 bVar3;
    unsigned long size;
    unsigned long size_00;

    if (pstDrvCtx == NULL)
        return 0;
    if (pstDrvCtx->enCtxId == E_DRV_SCL_CTX_ID_SC_ALL)
    {
        size = 0x430;
        iVar2 = 0xb;
        size_00 = 0x378;
    }
    else
    {
        size = 0;
        iVar2 = 0;
        size_00 = 0;
    }
    pstDrvCtx->enCtxId = E_DRV_SCL_CTX_ID_NUM;
    pstDrvCtx->bUsed = 0;
    DrvSclOsMemset((pstDrvCtx->stCtx).pvValueIdxTbl,0,iVar2 << 9);
    DrvSclOsMemset((pstDrvCtx->stCtx).pvInquireTbl,0,0x800);
    DrvSclOsMemset((pstDrvCtx->stCtx).pvSclMhalCtx,0,size_00);
    DrvSclOsMemset((pstDrvCtx->stCtx).pvSclHalHwCtx,0,size);
    DrvSclOsMemFree((pstDrvCtx->stCtx).pvValueIdxTbl);
    DrvSclOsMemFree((pstDrvCtx->stCtx).pvInquireTbl);
    DrvSclOsMemFree((pstDrvCtx->stCtx).pvSclMhalCtx);
    DrvSclOsMemFree((pstDrvCtx->stCtx).pvSclHalHwCtx);
    pstCfg = (pstDrvCtx->stCtx).pvSramTbl[0];
    (pstDrvCtx->stCtx).pvValueIdxTbl = NULL;
    (pstDrvCtx->stCtx).pvInquireTbl = NULL;
    (pstDrvCtx->stCtx).pvSclMhalCtx = NULL;
    (pstDrvCtx->stCtx).pvSclHalHwCtx = NULL;
    (pstDrvCtx->stCtx).u32TblCnt = 0;
    if (pstCfg != NULL)
    {
        DrvSclOsMemset(pstCfg,0,0);
        DrvSclOsMemFree((pstDrvCtx->stCtx).pvSramTbl[0]);
        (pstDrvCtx->stCtx).pvSramTbl[0] = NULL;
        (pstDrvCtx->stCtx).u32SramTblCnt[0] = 0;
    }
    bVar3 = gbDbgMessageLv[1] & 1;
    if ((gbDbgMessageLv[1] & 1) != 0)
    {
        CamOsPrintf((gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstId [%hu] DrvCtx [%lx] HalCtx [%lx] MhalCtx [%lx] HalHwCtx [%lx]\n" : "\0014[%s] [%s @ %d] InstId [%hu] DrvCtx [%lx] HalCtx [%lx] MhalCtx [%lx] HalHwCtx [%lx]\n","DRV_SCL_CTX",__FUNCTION__,0x1d6,pstDrvCtx->u16InstId,pstDrvCtx, &pstDrvCtx->stCtx,(pstDrvCtx->stCtx).pvSclMhalCtx,(pstDrvCtx->stCtx).pvSclHalHwCtx );
        return bVar3;
    }
    return 1;
}

DrvSclCtxConfig_t *DrvSclCtxGetCtx(short unsigned int u16Inst)
{
    return &gstSclCtxTbl[u16Inst];
}

static DrvSclCtxLockConfig_t *_DrvSclCtxGetLockConfig(DrvSclCtxIdType_e enCtxId)
{
    DrvSclCtxLockConfig_t *pstSclCtxLockTbl = &gstSclCtxLockTbl;

    return pstSclCtxLockTbl;
}

unsigned char DrvSclCtxSetLockConfig(DrvSclCtxIdType_e enCtxId)
{
    DrvSclCtxLockConfig_t *pstSclCtxLockTbl;

    pstSclCtxLockTbl = _DrvSclCtxGetLockConfig(enCtxId);
    DrvSclOsObtainTsem(pstSclCtxLockTbl->s32Sem);
    pstSclCtxLockTbl->bLock = TRUE;
    return FALSE;
}

unsigned char DrvSclCtxSetUnlockConfig(DrvSclCtxIdType_e enCtxId)
{
    unsigned char          bRet = FALSE;
    DrvSclCtxLockConfig_t *pstSclCtxLockTbl;

    pstSclCtxLockTbl = _DrvSclCtxGetLockConfig(enCtxId);
    if (!pstSclCtxLockTbl->bLock)
        return bRet;
    pstSclCtxLockTbl->bLock = FALSE;
    DrvSclOsReleaseTsem(pstSclCtxLockTbl->s32Sem);
    return bRet;
}

void DrvSclCtxDumpInquireBuf(void *pvCtx)
{
    HalUtilityDumpInquireBuf(pvCtx);
}

void DrvSclCtxDumpRegSetting(long unsigned int u32RegAddr, unsigned char bAllbank, void *pvCtx)
{
    if (bAllbank != 0)
    {
        HalUtilityDumpRegBufAll(u32RegAddr,pvCtx);
        return;
    }
}

