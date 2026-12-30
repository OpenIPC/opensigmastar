#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_cmdq.h"
#include "../inc/drv_cmdq.h"
#include "../../hal/infinity6b0/inc/hal_cmdq_dbg.h"
#include "../inc/drvcmdq_stat.h"
#include "../inc/linux/cmdq_proc.h"

#define MHAL_CMDQ_DBG_LVL_CMD       0x1

#define MHAL_CMDQ_DBG(lvl, fmt, args...) \
    do { if (gCmdqDbgLvl & (lvl)) CamOsPrintf(fmt, ##args); } while (0)

#define MHAL_CMDQ_MB_REG_BASE       0x100400
#define MHAL_CMDQ0_REG_BASE         0x112000
#define MHAL_CMDQ4_REG_BASE         0x112600

#define MHAL_CMDQ_CMD_WAIT          0x20
#define MHAL_CMDQ_CMD_POLLEQ        0x30
#define MHAL_CMDQ_CMD_POLLNEQ       0xB0

#define MHAL_CMDQ_EVENT_POLLEQ      0xFE
#define MHAL_CMDQ_EVENT_POLLNEQ     0xFF

struct MHAL_CMDQ_AlloBufItem_s
{
    MS_PHYADDR phyCmdqBufItemPaddr;
    MS_PHYADDR phyCmdqBufItemVaddr;
    MS_U32 u32CmdqBufSize;
    MS_U32 bUsed;
    struct CamOsListHead_t sItemListHead;
    MS_S32 nCmdqBufItemID;
};

typedef struct MHAL_CMDQ_AlloBufItem_s MHAL_CMDQ_AlloBufItem_t;

struct MHAL_CMDQ_AllocateBufferHead_s
{
    MS_PHYADDR phyCmdqBufPhyAddr;
    MS_PHYADDR phyCmdqBufVirAddr;
    MS_U32 u32CmdqBufSize;
    MS_U32 u32CmdqBufAvailSize;
    MS_PHYADDR phyMloadBufPhyAddr;
    MS_PHYADDR phyMloadBufVirAddr;
    MS_U32 u32MloadBufSize;
    MS_U32 u32ListAllocCnt;
    struct CamOsListHead_t sMemAllocListHead;
    CamOsMemCache_t sMemAllocCache;
    CamOsMutex_t tBufMutex;
};

typedef struct MHAL_CMDQ_AllocateBufferHead_s MHAL_CMDQ_AllocateBufferHead_t;

void _MHAL_CMDQ_PrintBufferCnt(void);
void _MHAL_CMDQ_CheckToReleaseAllBuffer(void);
MS_S32 _MHAL_CMDQ_SplitBufferArea(MHAL_CMDQ_AlloBufItem_t *ptBestCfg, MS_U32 u32AlloSz, MS_S32 nCmdqId);
MHAL_CMDQ_AlloBufItem_t *_MHAL_CMDQ_GetBufferAreaByIpId(MS_S32 nCmdqId);
MHAL_CMDQ_AlloBufItem_t *_MHAL_CMDQ_GetBestCmdqBuffer(MS_S32 nCmdqId, MS_U32 u32AllocSz);
void _MHAL_CMDQ_InitCmdqBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
inline DrvCcmdqId_e _MHAL_CMDQ_CmdqServiceTransToDrvCmdqId(MS_S32 cmdqId);
MS_S32 _MHAL_CMDQ_CmdqServiceAllocBuf(CmdqInterfacePriv_t *pCmdqPriv, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp);
MS_S32 _MHAL_CMDQ_ReleaseBufferArea(CmdqInterfacePriv_t *pCmdqPriv);
inline void _MHAL_CMDQ_CmdqServiceReleaseBuf(CmdqInterfacePriv_t *pCmdqPriv);
inline MS_U32 MHAL_CMDQ_GetCmdqHWNumber(void);
MS_S32 MHAL_CMDQ_GetFreeId(void);
MS_S32 MHAL_CMDQ_GetSpecificId(MS_S32 nCmdqId);
void MHAL_CMDQ_ReleaseId(MS_S32 nCmdqId);
inline MHAL_CMDQ_INT_ATR_e _MHAL_CMDQ_GetCmdq_IntAtr(void);
MS_S32 MHAL_CMDQ_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
inline MS_S32 MHAL_CMDQ_DeinitCmdqMmapInfo(void);
MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp, MS_BOOL bForceRIU);
inline void MHAL_CMDQ_ReleaseSysCmdqService(MS_S32 nCmdqId);
MHAL_CMDQ_EarlyRunStatus_e MHAL_CMDQ_GetEarlyRunStatus(MS_S32 nCmdqId);
inline MS_S32 MHAL_CMDQ_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
inline MS_S32 MHAL_CMDQ_DirectModeEarlyRunStop(MS_S32 nCmdqId);
inline MS_S32 MHAL_CMDQ_DirectModeByteModeCmd(MS_S32 nCmdqId, MHAL_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf);
MS_S32 MHAL_CMDQ_CheckBufAvailable(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32CmdqNum);
MS_S32 MHAL_CMDQ_WriteRegCmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask);
MS_U32 MHAL_CMDQ_WriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size);
MS_S32 MHAL_CMDQ_WriteRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value);
MS_U32 MHAL_CMDQ_WriteRegCmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size);
MS_U16 MHAL_CMDQ_DatatoLog(MHAL_CMDQ_EventId_e event);
MS_S32 MHAL_CMDQ_CmdqPollRegBits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq);
MS_S32 MHAL_CMDQ_CmdqAddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent);
MS_S32 MHAL_CMDQ_KickOffCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_KickOffCmdqByTag(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Tag);
MS_U32 MHAL_CMDQ_GetCurrentCmdqNumber(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_IsCmdqEmptyIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL *bIdleVal);
MS_S32 MHAL_CMDQ_WriteDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Value);
MS_S32 MHAL_CMDQ_ReadDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 *u16RegVal);
MS_S32 MHAL_CMDQ_CmdqAbortBuffer(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_ReadStatusCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32StatVal);
MS_S32 MHAL_CMDQ_CmdqResetEngine(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 uTimeNs);
MS_S32 MHAL_CMDQ_CmdqPollRegBits_ByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 uTimeNs);
MS_S32 MHAL_CMDQ_CmdqGetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_SetWeight(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32Weight);

const MHAL_CMDQTriggerEvent_t gstMHALCmd0TrigEvt[16] = {
    {25, 1},
    {15, 2},
    {24, 4},
    {23, 8},
    {22, 16},
    {21, 32},
    {29, 64},
    {20, 128},
    {19, 256},
    {18, 512},
    {6, 1024},
    {17, 2048},
    {28, 0x1000},
    {27, 0x2000},
    {26, 0x4000},
    {1, 0x8000},
};

MHAL_CMDQ_AllocateBufferHead_t gCmdBufferHead;

static unsigned int gCmdqInitDone;

static unsigned int gCmdqDeinitDone;

static unsigned int gCmdqBufferInitDone;

MHAL_CMDQ_INT_ATR_e gCMDQ_Int_Attribute;

MHAL_CMDQ_CmdqInterface_t gCmdqOps[8];

static unsigned int gInitBufMutexDone;

CamOsMutex_t gInitBufMutex;

MS_U8 gMHalRegCmdqFreeDummy[4] = {14, 15, 45, 46};

MS_U8 gMHalRegMB_PEQ_Value[4] = {16, 17, 18, 19};

MS_U8 gMHalRegMB_PNEQ_Value[4] = {20, 21, 22, 23};

MS_U8 gMHalRegMB_PEQ_Mask[4] = {24, 25, 26, 27};

MS_U8 gMHalRegMB_PNEQ_Mask[4] = {28, 29, 30, 31};

MS_U8 gMHalRegMB_PEQ_HADR[4] = {32, 34, 36, 38};

MS_U8 gMHalRegMB_PEQ_LADR[4] = {33, 35, 37, 39};

MS_U8 gMHalRegMB_PNEQ_HADR[4] = {40, 42, 44, 46};

MS_U8 gMHalRegMB_PNEQ_LADR[4] = {41, 43, 45, 47};

void _MHAL_CMDQ_PrintBufferCnt(void)
{
    MS_U32 u32Cnt = 0;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemPos;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemNxt;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &gCmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        CamOsPrintf("alloc buff ctx (0x%x-0x%x-0x%x-0x%x-0x%x-0x%x)\n", (MS_U32)pCmdqItemPos, pCmdqItemPos->bUsed,
                    pCmdqItemPos->nCmdqBufItemID, (MS_U32)pCmdqItemPos->phyCmdqBufItemPaddr,
                    (MS_U32)pCmdqItemPos->phyCmdqBufItemVaddr, pCmdqItemPos->u32CmdqBufSize);
        u32Cnt++;
    }

    CamOsPrintf("buffer count =%d\n", u32Cnt);
}

void _MHAL_CMDQ_CheckToReleaseAllBuffer(void)
{
    MS_U32 u32Cnt = 0;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemPos;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemNxt;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemPosOnly;

    CamOsMutexLock(&gCmdBufferHead.tBufMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &gCmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        u32Cnt++;
    }
    CamOsMutexUnlock(&gCmdBufferHead.tBufMutex);

    if (u32Cnt == 1)
    {
        pCmdqItemPosOnly = CAM_OS_LIST_FIRST_ENTRY(&gCmdBufferHead.sMemAllocListHead, MHAL_CMDQ_AlloBufItem_t, sItemListHead);
        gCmdqInitDone = 0;
        gCmdqDeinitDone = 1;
        gCmdBufferHead.u32ListAllocCnt--;
        CamOsMemCacheFree(&gCmdBufferHead.sMemAllocCache, pCmdqItemPosOnly);
        CamOsMemCacheDestroy(&gCmdBufferHead.sMemAllocCache);
        CamOsMutexDestroy(&gCmdBufferHead.tBufMutex);
        CmdqProcDeInit();
        CamOsPrintf("ReleaseAllBuffer count =%d\n", gCmdBufferHead.u32ListAllocCnt);
    }
}

MS_S32 _MHAL_CMDQ_SplitBufferArea(MHAL_CMDQ_AlloBufItem_t *ptBestCfg, MS_U32 u32AlloSz, MS_S32 nCmdqId)
{
    MHAL_CMDQ_AlloBufItem_t *pAllocItem;
    MS_U32 u32RemindSz;

    if (nCmdqId >= MDrvCmdqGetHWNum() || !ptBestCfg)
    {
        CamOsPrintf("%s param error (0x%x-%d)!!\n", __func__, (MS_U32)ptBestCfg, nCmdqId);
        return 2;
    }
    if (ptBestCfg->u32CmdqBufSize >= u32AlloSz)
    {
        pAllocItem = CamOsMemCacheAlloc(&gCmdBufferHead.sMemAllocCache);
        if (!pAllocItem)
        {
            CamOsPrintf("%s No kmem_cache (%d)!!\n", __func__, nCmdqId);
            return 1;
        }
        u32RemindSz = ptBestCfg->u32CmdqBufSize - u32AlloSz;
        ptBestCfg->u32CmdqBufSize = u32AlloSz;
        ptBestCfg->bUsed = 1;
        ptBestCfg->nCmdqBufItemID = nCmdqId;
        gCmdBufferHead.u32ListAllocCnt++;
        CAM_OS_INIT_LIST_HEAD(&pAllocItem->sItemListHead);
        pAllocItem->nCmdqBufItemID = MHAL_CMDQ_GetCmdqHWNumber();
        pAllocItem->u32CmdqBufSize = u32RemindSz;
        pAllocItem->bUsed = 0;
        pAllocItem->phyCmdqBufItemPaddr = ptBestCfg->phyCmdqBufItemPaddr + u32AlloSz;
        pAllocItem->phyCmdqBufItemVaddr = ptBestCfg->phyCmdqBufItemVaddr + u32AlloSz;
        CAM_OS_LIST_ADD_TAIL(&pAllocItem->sItemListHead, &gCmdBufferHead.sMemAllocListHead);
        return 0;
    }
    CamOsPrintf("%s remind buffer(%d) <= alloc sz (%d)!!\n", __func__, ptBestCfg->u32CmdqBufSize, u32AlloSz);
    return 1;
}

MHAL_CMDQ_AlloBufItem_t *_MHAL_CMDQ_GetBufferAreaByIpId(MS_S32 nCmdqId)
{
    int bfound = 0;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemPos;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemNxt;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &gCmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        if (pCmdqItemPos->bUsed && pCmdqItemPos->nCmdqBufItemID == nCmdqId)
        {
            bfound = 1;
            break;
        }
    }

    if (!bfound)
    {
        CamOsPrintf("%s CMDQ Buffer not found By ID(%d)!!\n", __func__, nCmdqId);
        return NULL;
    }

    return pCmdqItemPos;
}

MHAL_CMDQ_AlloBufItem_t *_MHAL_CMDQ_GetBestCmdqBuffer(MS_S32 nCmdqId, MS_U32 u32AllocSz)
{
    int bfound = 0;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemPos;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemNxt;
    MHAL_CMDQ_AlloBufItem_t *pBestCfg = NULL;

    CamOsMutexLock(&gCmdBufferHead.tBufMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &gCmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        if (!pCmdqItemPos->bUsed && pCmdqItemPos->u32CmdqBufSize >= u32AllocSz)
        {
            if (!pBestCfg || pCmdqItemPos->u32CmdqBufSize < pBestCfg->u32CmdqBufSize)
            {
                pBestCfg = pCmdqItemPos;
                bfound = 1;
                if (pCmdqItemPos->u32CmdqBufSize == u32AllocSz)
                    break;
            }
        }
    }

    if (bfound)
    {
        if (_MHAL_CMDQ_SplitBufferArea(pBestCfg, u32AllocSz, nCmdqId))
        {
            CamOsPrintf("MHAL_CMDQ_SplitBufferArea fail\n");
            pBestCfg->bUsed = 0;
        }
        else
        {
            MHAL_CMDQ_DBG(MHAL_CMDQ_DBG_LVL_CMD, "[CMDQ]Get best memory(0x%x-0x%x-0x%x-0x%x-0x%x)\n",
                          (MS_U32)pBestCfg->phyCmdqBufItemPaddr, (MS_U32)pBestCfg->phyCmdqBufItemVaddr,
                          pBestCfg->u32CmdqBufSize, pBestCfg->nCmdqBufItemID, pBestCfg->bUsed);

            memset((void *)((MS_U32)pBestCfg->phyCmdqBufItemVaddr + pBestCfg->u32CmdqBufSize - 16), 0, 16);
            CamOsMutexUnlock(&gCmdBufferHead.tBufMutex);
            return pBestCfg;
        }
    }

    CamOsMutexUnlock(&gCmdBufferHead.tBufMutex);
    CamOsPrintf("%s CMDQ Buffer not found(%d-%d)!!\n", __func__, nCmdqId, u32AllocSz);
    return NULL;
}

void _MHAL_CMDQ_InitCmdqBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    MHAL_CMDQ_AlloBufItem_t *pAllocBuf;

    memset(&gCmdBufferHead, 0, sizeof(MHAL_CMDQ_AllocateBufferHead_t));
    CAM_OS_INIT_LIST_HEAD(&gCmdBufferHead.sMemAllocListHead);
    CamOsMemCacheCreate(&gCmdBufferHead.sMemAllocCache, "cmdq_pool", sizeof(MHAL_CMDQ_AlloBufItem_t), 0);

    gCmdBufferHead.phyCmdqBufPhyAddr = pCmdqMmapInfo->u32CmdqMmapPhyAddr;
    gCmdBufferHead.phyCmdqBufVirAddr = pCmdqMmapInfo->u32CmdqMmapVirAddr;
    gCmdBufferHead.u32CmdqBufSize = pCmdqMmapInfo->u32CmdqMmapSize;

    pAllocBuf = CamOsMemCacheAlloc(&gCmdBufferHead.sMemAllocCache);
    if (!pAllocBuf)
    {
        CamOsPrintf("%s No kmem_cache!!\n", __func__);
        return;
    }

    gCmdBufferHead.u32ListAllocCnt++;

    pAllocBuf->bUsed = 0;
    pAllocBuf->nCmdqBufItemID = MHAL_CMDQ_GetCmdqHWNumber();
    pAllocBuf->phyCmdqBufItemPaddr = gCmdBufferHead.phyCmdqBufPhyAddr;
    pAllocBuf->phyCmdqBufItemVaddr = gCmdBufferHead.phyCmdqBufVirAddr;
    pAllocBuf->u32CmdqBufSize = gCmdBufferHead.u32CmdqBufSize;
    CAM_OS_INIT_LIST_HEAD(&pAllocBuf->sItemListHead);
    CamOsMutexInit(&gCmdBufferHead.tBufMutex);
    CAM_OS_LIST_ADD_TAIL(&pAllocBuf->sItemListHead, &gCmdBufferHead.sMemAllocListHead);

    MHAL_CMDQ_DBG(MHAL_CMDQ_DBG_LVL_CMD, "[CMDQ]init buffer cmdq(0x%x-0x%x-0x%x)\n", (MS_U32)gCmdBufferHead.phyCmdqBufPhyAddr,
                  (MS_U32)gCmdBufferHead.phyCmdqBufVirAddr, gCmdBufferHead.u32CmdqBufSize);
}

inline DrvCcmdqId_e _MHAL_CMDQ_CmdqServiceTransToDrvCmdqId(MS_S32 cmdqId)
{
    return (DrvCcmdqId_e)cmdqId;
}

MS_S32 _MHAL_CMDQ_CmdqServiceAllocBuf(CmdqInterfacePriv_t *pCmdqPriv, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp)
{
    MHAL_CMDQ_AlloBufItem_t *pAllocBufItem;
    MS_U32 nTmpBufSize;

    if (!pCmdqBufDesp->u32CmdqBufSizeAlign)
        pCmdqBufDesp->u32CmdqBufSizeAlign = 16;

    nTmpBufSize = ((pCmdqBufDesp->u32CmdqBufSize + pCmdqBufDesp->u32CmdqBufSizeAlign - 1) / pCmdqBufDesp->u32CmdqBufSizeAlign)
                  * pCmdqBufDesp->u32CmdqBufSizeAlign;
    if (!nTmpBufSize)
    {
        CamOsPrintf("[CMDQ]%d Allocate buffer zero \n", pCmdqPriv->nCmdqDrvIpId);
        return -1;
    }

    pAllocBufItem = _MHAL_CMDQ_GetBestCmdqBuffer(pCmdqPriv->CmdqIpId, nTmpBufSize);
    if (!pAllocBufItem)
    {
        CamOsPrintf("[CMDQ]%d can't get best buffer\n", pCmdqPriv->nCmdqDrvIpId);
        return -1;
    }

    pCmdqPriv->tCmdqBuf.BufPhy = (u32)pAllocBufItem->phyCmdqBufItemPaddr;
    pCmdqPriv->tCmdqBuf.BufVir = (u32)pAllocBufItem->phyCmdqBufItemVaddr;
    pCmdqPriv->tCmdqBuf.nBufSize = nTmpBufSize;

    return 0;
}

MS_S32 _MHAL_CMDQ_ReleaseBufferArea(CmdqInterfacePriv_t *pCmdqPriv)
{
    int bfound = 0;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemPos;
    MHAL_CMDQ_AlloBufItem_t *pCmdqItemNxt;
    MHAL_CMDQ_AlloBufItem_t *pMergeCfg;
    MHAL_CMDQ_AlloBufItem_t *pPreCfg = NULL;
    MHAL_CMDQ_AlloBufItem_t *pNxtCfg = NULL;

    CamOsMutexLock(&gCmdBufferHead.tBufMutex);
    pMergeCfg = _MHAL_CMDQ_GetBufferAreaByIpId(pCmdqPriv->CmdqIpId);

    if (!pMergeCfg)
    {
        CamOsMutexUnlock(&gCmdBufferHead.tBufMutex);
        CamOsPrintf("%s err!!!(%d)!!\n", __func__, pCmdqPriv->CmdqIpId);
        return 1;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &gCmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        if (!pCmdqItemPos->bUsed)
        {
            if ((MS_U32)pCmdqItemPos->phyCmdqBufItemPaddr + pCmdqItemPos->u32CmdqBufSize
                == (MS_U32)pMergeCfg->phyCmdqBufItemPaddr)
            {
                pPreCfg = pCmdqItemPos;
            }
            if ((MS_U32)pCmdqItemPos->phyCmdqBufItemPaddr
                == (MS_U32)pMergeCfg->phyCmdqBufItemPaddr + pMergeCfg->u32CmdqBufSize)
            {
                pNxtCfg = pCmdqItemPos;
            }
        }
        if (pCmdqItemPos == pMergeCfg)
            bfound = 1;
    }

    if (!bfound)
    {
        CamOsMutexUnlock(&gCmdBufferHead.tBufMutex);
        CamOsPrintf("%s err not found!!!(%d)!!\n", __func__, pCmdqPriv->CmdqIpId);
        return 1;
    }

    if (pPreCfg)
    {
        pPreCfg->u32CmdqBufSize += pMergeCfg->u32CmdqBufSize;
        CAM_OS_LIST_DEL(&pMergeCfg->sItemListHead);
        gCmdBufferHead.u32ListAllocCnt--;
        CamOsMemCacheFree(&gCmdBufferHead.sMemAllocCache, pMergeCfg);

        if (pNxtCfg)
        {
            pPreCfg->u32CmdqBufSize += pNxtCfg->u32CmdqBufSize;
            CAM_OS_LIST_DEL(&pNxtCfg->sItemListHead);
            gCmdBufferHead.u32ListAllocCnt--;
            CamOsMemCacheFree(&gCmdBufferHead.sMemAllocCache, pNxtCfg);
        }
    }
    else if (pNxtCfg)
    {
        pMergeCfg->u32CmdqBufSize += pNxtCfg->u32CmdqBufSize;
        CAM_OS_LIST_DEL(&pNxtCfg->sItemListHead);
        gCmdBufferHead.u32ListAllocCnt--;
        pMergeCfg->bUsed = 0;
        CamOsMemCacheFree(&gCmdBufferHead.sMemAllocCache, pNxtCfg);
    }
    else
    {
        pMergeCfg->bUsed = 0;
    }

    CamOsMutexUnlock(&gCmdBufferHead.tBufMutex);

    _MHAL_CMDQ_CheckToReleaseAllBuffer();

    return 0;
}

inline void _MHAL_CMDQ_CmdqServiceReleaseBuf(CmdqInterfacePriv_t *pCmdqPriv)
{
    _MHAL_CMDQ_ReleaseBufferArea(pCmdqPriv);
}

inline MS_U32 MHAL_CMDQ_GetCmdqHWNumber(void)
{
    return MDrvCmdqGetHWNum();
}

MS_S32 MHAL_CMDQ_GetFreeId(void)
{
    return MdrvCmdqGetFreeId(-1);
}

MS_S32 MHAL_CMDQ_GetSpecificId(MS_S32 nCmdqId)
{
    return MdrvCmdqGetFreeId(nCmdqId);
}

void MHAL_CMDQ_ReleaseId(MS_S32 nCmdqId)
{
    MdrvCmdqReleaseId(nCmdqId);
}

inline MHAL_CMDQ_INT_ATR_e _MHAL_CMDQ_GetCmdq_IntAtr(void)
{
    return (MHAL_CMDQ_INT_ATR_e)MdrvCmdq_GetIntAtr();
}

MS_S32 MHAL_CMDQ_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    if (!gCmdqBufferInitDone)
    {
        gCmdqBufferInitDone = 1;
        _MHAL_CMDQ_InitCmdqBuffer(pCmdqMmapInfo);
        gCMDQ_Int_Attribute = _MHAL_CMDQ_GetCmdq_IntAtr();
        gCmdqDeinitDone = 0;
    }

    DrvCmdqStatInit();

    return 0;
}

inline MS_S32 MHAL_CMDQ_DeinitCmdqMmapInfo(void)
{
    if (gCmdqBufferInitDone)
    {
        if (!gCmdqDeinitDone)
        {
            if (gCmdBufferHead.u32ListAllocCnt == 1)
            {
                _MHAL_CMDQ_CheckToReleaseAllBuffer();
            }
            else
            {
                CamOsPrintf("%s Cmdq pool released but cmdq service still in used\n", __func__);
                return -1;
            }
        }
        gCmdqBufferInitDone = 0;
    }

    return 0;
}

MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp, MS_BOOL bForceRIU)
{
    int i;
    DrvCcmdqId_e nDrvID;
    CmdqInterfacePriv_t *pCmdqPriv;
    MHAL_CMDQ_Mmap_Info_t tCmdqMmapInfo;

    if (!gCmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __func__, nCmdqId);
        return NULL;
    }

    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __func__, nCmdqId);
        return NULL;
    }

    if (!gInitBufMutexDone)
    {
        gInitBufMutexDone = 1;
        CamOsMutexInit(&gInitBufMutex);
    }

    CamOsMutexLock(&gInitBufMutex);
    if (!gCmdqInitDone)
    {
        gCmdqInitDone = 1;

        for (i = 0; i < MDrvCmdqGetHWNum(); i++)
        {
            gCmdqOps[i].MHAL_CMDQ_CheckBufAvailable = MHAL_CMDQ_CheckBufAvailable;
            gCmdqOps[i].MHAL_CMDQ_WriteRegCmdqMask = MHAL_CMDQ_WriteRegCmdqMask;
            gCmdqOps[i].MHAL_CMDQ_WriteRegCmdqMaskMulti = MHAL_CMDQ_WriteRegCmdqMaskMulti;
            gCmdqOps[i].MHAL_CMDQ_WriteRegCmdq = MHAL_CMDQ_WriteRegCmdq;
            gCmdqOps[i].MHAL_CMDQ_WriteRegCmdqMulti = MHAL_CMDQ_WriteRegCmdqMulti;
            gCmdqOps[i].MHAL_CMDQ_CmdqPollRegBits = MHAL_CMDQ_CmdqPollRegBits;
            gCmdqOps[i].MHAL_CMDQ_CmdqAddWaitEventCmd = MHAL_CMDQ_CmdqAddWaitEventCmd;
            gCmdqOps[i].MHAL_CMDQ_WriteDummyRegCmdq = MHAL_CMDQ_WriteDummyRegCmdq;
            gCmdqOps[i].MHAL_CMDQ_ReadDummyRegCmdq = MHAL_CMDQ_ReadDummyRegCmdq;
            gCmdqOps[i].MHAL_CMDQ_KickOffCmdq = MHAL_CMDQ_KickOffCmdq;
            gCmdqOps[i].MHAL_CMDQ_IsCmdqEmptyIdle = MHAL_CMDQ_IsCmdqEmptyIdle;
            gCmdqOps[i].MHAL_CMDQ_CmdqAbortBuffer = MHAL_CMDQ_CmdqAbortBuffer;
            gCmdqOps[i].MHAL_CMDQ_ReadStatusCmdq = MHAL_CMDQ_ReadStatusCmdq;
            gCmdqOps[i].MHAL_CMDQ_ClearTriggerEvent = MHAL_CMDQ_ClearTriggerEvent;
            gCmdqOps[i].MHAL_CMDQ_CmdqResetEngine = MHAL_CMDQ_CmdqResetEngine;

            gCmdqOps[i].MHAL_CMDQ_KickOffCmdqByTag = MHAL_CMDQ_KickOffCmdqByTag;
            gCmdqOps[i].MHAL_CMDQ_CmdDelay = MHAL_CMDQ_CmdDelay;
            gCmdqOps[i].MHAL_CMDQ_GetCurrentCmdqNumber = MHAL_CMDQ_GetCurrentCmdqNumber;
            gCmdqOps[i].MHAL_CMDQ_CmdqPollRegBits_ByTime = MHAL_CMDQ_CmdqPollRegBits_ByTime;
            gCmdqOps[i].MHAL_CMDQ_CmdqGetAppEventDummyRegAddr = MHAL_CMDQ_CmdqGetAppEventDummyRegAddr;
            gCmdqOps[i].MHAL_CMDQ_SetWeight = MHAL_CMDQ_SetWeight;
            gCmdqOps[i].pCtx = NULL;
        }

        if (gCmdqDeinitDone)
        {
            tCmdqMmapInfo.u32CmdqMmapPhyAddr = (MS_U32)gCmdBufferHead.phyCmdqBufPhyAddr;
            tCmdqMmapInfo.u32CmdqMmapVirAddr = (MS_U32)gCmdBufferHead.phyCmdqBufVirAddr;
            tCmdqMmapInfo.u32CmdqMmapSize = gCmdBufferHead.u32CmdqBufSize;

            tCmdqMmapInfo.u32MloadMmapPhyAddr = (MS_U32)gCmdBufferHead.phyMloadBufPhyAddr;
            tCmdqMmapInfo.u32MloadMmapVirAddr = (MS_U32)gCmdBufferHead.phyMloadBufVirAddr;
            tCmdqMmapInfo.u32MloadMmapSize = gCmdBufferHead.u32MloadBufSize;
            gCmdqBufferInitDone = 0;
            CamOsPrintf("[CMDQ]Reinit buffer cmdq(0x%x-0x%x-0x%x)\n", tCmdqMmapInfo.u32CmdqMmapPhyAddr,
                        tCmdqMmapInfo.u32CmdqMmapVirAddr, tCmdqMmapInfo.u32CmdqMmapSize);

            MHAL_CMDQ_InitCmdqMmapInfo(&tCmdqMmapInfo);
        }

        CmdqProcInit();
    }

    if (gCmdqOps[nCmdqId].pCtx == NULL)
    {
        nDrvID = _MHAL_CMDQ_CmdqServiceTransToDrvCmdqId(nCmdqId);
        pCmdqPriv = MDrvCmdqInit(nDrvID);

        if (!pCmdqPriv)
        {
            CamOsPrintf("%s (%d) FAIL\n", __func__, nCmdqId);
        }

        pCmdqPriv->bForceRIU = bForceRIU;

        if (!pCmdqBufDesp->u32CmdqBufSize || !pCmdqBufDesp->u32CmdqBufSizeAlign)
        {
            CamOsPrintf("CMDQID(%d) buf sz(%d),alignSz(%d) err\n", nCmdqId, pCmdqBufDesp->u32CmdqBufSize,
                        pCmdqBufDesp->u32CmdqBufSizeAlign);
            CamOsMutexUnlock(&gInitBufMutex);
            return NULL;
        }

        if (_MHAL_CMDQ_CmdqServiceAllocBuf(pCmdqPriv, pCmdqBufDesp) < 0)
        {
            CamOsPrintf("%s CmdqServiceAllocBuf fail(%d)\n", __func__, nCmdqId);
            CamOsMutexUnlock(&gInitBufMutex);
            return NULL;
        }

        MDrvCmdqSetBufInfo(pCmdqPriv);
        gCmdqOps[nCmdqId].pCtx = pCmdqPriv;
    }
    else
    {
        CamOsPrintf("%s double allocate(%d)\n", __func__, nCmdqId);
        CamOsMutexUnlock(&gInitBufMutex);
        return NULL;
    }

    CamOsMutexUnlock(&gInitBufMutex);
    return &gCmdqOps[nCmdqId];
}

inline void MHAL_CMDQ_ReleaseSysCmdqService(MS_S32 nCmdqId)
{
    CmdqInterfacePriv_t *pCmdqPriv;
    DrvCcmdqId_e nDrvID;

    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error(%d)\n", __func__, nCmdqId);
        return;
    }

    CamOsMutexLock(&gInitBufMutex);
    nDrvID = _MHAL_CMDQ_CmdqServiceTransToDrvCmdqId(nCmdqId);
    pCmdqPriv = MDrvGetCmdqPrivateDataByCmdqId(nDrvID);

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s get priv data fail(%d)\n", __func__, nCmdqId);
        CamOsMutexUnlock(&gInitBufMutex);
        return;
    }

    _MHAL_CMDQ_CmdqServiceReleaseBuf(pCmdqPriv);
    MDrvRelesaeCmdqService(pCmdqPriv);
    gCmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&gInitBufMutex);
}

MHAL_CMDQ_EarlyRunStatus_e MHAL_CMDQ_GetEarlyRunStatus(MS_S32 nCmdqId)
{
    if (!MDrvCmdqEarlyRunIsIdle(nCmdqId))
        return E_CMDQ_EARLYRUN_BUSY;
    return E_CMDQ_EARLYRUN_DONE;
}

inline MS_S32 MHAL_CMDQ_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s CMD%d not support\n", __func__, nCmdqId);
        return -1;
    }

    return MDrvCmdqDirectModeEarlyRun(nCmdqId, pCmdqMmapInfo->u32CmdqMmapPhyAddr, pCmdqMmapInfo->u32CmdqMmapSize);
}

inline MS_S32 MHAL_CMDQ_DirectModeEarlyRunStop(MS_S32 nCmdqId)
{
    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s CMD%d not support\n", __func__, nCmdqId);
        return -1;
    }

    MDrvCmdqDirectModeEarlyRunStop(nCmdqId);

    return 0;
}

inline MS_S32 MHAL_CMDQ_DirectModeByteModeCmd(MS_S32 nCmdqId, MHAL_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf)
{
    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s CMD%d not support\n", __func__, nCmdqId);
        return -1;
    }

    if (eByteSel == E_CMDQ_BYTE_SEL_HBYTE)
    {
        CamOsPrintf("%s byte mode %d not support\n", __func__, eByteSel);
        return -1;
    }

    return MDrvCmdqAddByteModeCmd(nCmdqId, (DRV_CMDQ_ByteSel)eByteSel, pCmdqBuf);
}

MS_S32 MHAL_CMDQ_CheckBufAvailable(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32CmdqNum)
{
    return MDrvCmdqCheckBufferAvail(pCmdinf->pCtx, u32CmdqNum);
}

MS_S32 MHAL_CMDQ_WriteRegCmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask)
{
    if (MDrvCmdqWriteCommandMask(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask) < 0)
        return -1;

    return 0;
}

MS_U32 MHAL_CMDQ_WriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size)
{
    return MDrvCmdqWriteCommandMaskMulti(pCmdinf->pCtx, (void *)u32MultiCmdBufMask, u16Size);
}

MS_S32 MHAL_CMDQ_WriteRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value)
{
    if (MDrvCmdqWriteCommand(pCmdinf->pCtx, u32RegAddr, u16Value) < 0)
        return -1;

    return 0;
}

MS_U32 MHAL_CMDQ_WriteRegCmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size)
{
    return MDrvCmdqWriteCommandMulti(pCmdinf->pCtx, (void *)u32MultiCmdBuf, u16Size);
}

MS_U16 MHAL_CMDQ_DatatoLog(MHAL_CMDQ_EventId_e event)
{
    MS_U16 u16Wdata;

    if (event != MHAL_CMDQ_EVENT_POLLEQ && event != MHAL_CMDQ_EVENT_POLLNEQ)
    {
        u16Wdata = (event << 8) | MHAL_CMDQ_CMD_WAIT;
    }
    else if (event == MHAL_CMDQ_EVENT_POLLEQ)
    {
        u16Wdata = MHAL_CMDQ_CMD_POLLEQ;
    }
    else
    {
        u16Wdata = MHAL_CMDQ_CMD_POLLNEQ;
    }

    return u16Wdata;
}

MS_S32 MHAL_CMDQ_CmdqPollRegBits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq)
{
    u16 u16Data;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (bPollEq)
    {
        u16Data = MHAL_CMDQ_CMD_POLLEQ;
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ_MB_REG_BASE + gMHalRegMB_PEQ_Value[pPrivData->CmdqIpId] * 2, u16Value) < 0)
            return -1;
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ_MB_REG_BASE + gMHalRegMB_PEQ_Mask[pPrivData->CmdqIpId] * 2, u16WriteMask) < 0)
            return -1;
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ_MB_REG_BASE + gMHalRegMB_PEQ_HADR[pPrivData->CmdqIpId] * 2, u32RegAddr >> 16) < 0)
            return -1;
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ_MB_REG_BASE + gMHalRegMB_PEQ_LADR[pPrivData->CmdqIpId] * 2, u32RegAddr & 0xFFFF) < 0)
            return -1;
    }
    else
    {
        u16Data = MHAL_CMDQ_CMD_POLLNEQ;
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ_MB_REG_BASE + gMHalRegMB_PNEQ_Value[pPrivData->CmdqIpId] * 2, u16Value) < 0)
            return -1;
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ_MB_REG_BASE + gMHalRegMB_PNEQ_Mask[pPrivData->CmdqIpId] * 2, u16WriteMask) < 0)
            return -1;
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ_MB_REG_BASE + gMHalRegMB_PNEQ_HADR[pPrivData->CmdqIpId] * 2, u32RegAddr >> 16) < 0)
            return -1;
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ_MB_REG_BASE + gMHalRegMB_PNEQ_LADR[pPrivData->CmdqIpId] * 2, u32RegAddr & 0xFFFF) < 0)
            return -1;
    }
    if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ0_REG_BASE + gMHalRegCmdqFreeDummy[pPrivData->CmdqIpId] * 2, u16Data) < 0)
        return -1;
    if (MDrvCmdqPollEqCommandMask(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask, bPollEq ? true : false) >= 0)
        return 0;
    return -1;
}

MS_S32 MHAL_CMDQ_CmdqAddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent)
{
    MS_U16 value;
    int iVar1;
    void *pPriv;

    pPriv = pCmdinf->pCtx;
    value = MHAL_CMDQ_DatatoLog(eEvent);
    iVar1 = MDrvCmdqWriteCommand (pPriv,(u32)gMHalRegCmdqFreeDummy[*(int *)((int)pPriv + 4)] * 2 + 0x112000, value);
    if (-1 < iVar1)
    {
        iVar1 = MDrvCmdqWaitCommand(pCmdinf->pCtx,(u8)eEvent);
        return iVar1 >> 0x1f;
    }
    return -1;
}

MS_S32 MHAL_CMDQ_KickOffCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    MS_S32 s32TmpVal;

    s32TmpVal = MDrvCmdqKickOfftCommand(pCmdinf->pCtx);
    if (s32TmpVal < 0)
        return -1;

    return s32TmpVal;
}

MS_S32 MHAL_CMDQ_KickOffCmdqByTag(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Tag)
{
    MS_S32 s32TmpVal;

    s32TmpVal = MDrvCmdqKickOfftCommandByTag(pCmdinf->pCtx, u16Tag);
    if (s32TmpVal < 0)
        return -1;

    return s32TmpVal;
}

MS_U32 MHAL_CMDQ_GetCurrentCmdqNumber(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    return MDrvCmdqGetCurrentCmdqNumber(pCmdinf->pCtx);
}

MS_S32 MHAL_CMDQ_IsCmdqEmptyIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL *bIdleVal)
{
    bool bVar1;

    bVar1 = MDrvCmdqIsIdle(pCmdinf->pCtx);
    if (bVar1)
    {
        *bIdleVal = 1;
    }
    else
    {
        *bIdleVal = bVar1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_WriteDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Value)
{
    if (MDrvCmdqWriteDummyRegister(pCmdinf->pCtx, u16Value) < 0)
        return -1;

    return 0;
}

MS_S32 MHAL_CMDQ_ReadDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 *u16RegVal)
{
    *u16RegVal = MDrvCmdqReadDummyRegister(pCmdinf->pCtx);

    return 0;
}

MS_S32 MHAL_CMDQ_CmdqAbortBuffer(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (MDrvAbortCmdqCommand(pCmdinf->pCtx) < 0)
        return -1;

    return 0;
}

MS_S32 MHAL_CMDQ_ReadStatusCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32StatVal)
{
    *u32StatVal = MDrvCmdqReadIrqStatus(pCmdinf->pCtx);

    return 0;
}

MS_S32 MHAL_CMDQ_CmdqResetEngine(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (MDrvCmdqResetEngine(pCmdinf->pCtx) < 0)
        return -1;

    return 0;
}

MS_S32 MHAL_CMDQ_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (MDrvCmdqClearTriggerEvent(pCmdinf->pCtx, 0xFFFF) < 0)
        return -1;

    return 0;
}

MS_S32 MHAL_CMDQ_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 uTimeNs)
{
    if (MDrvCmdqCmdDelay(pCmdinf->pCtx, uTimeNs) < 0)
        return -1;

    return 0;
}

MS_S32 MHAL_CMDQ_CmdqPollRegBits_ByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 uTimeNs)
{
    if (MDrvCmdqPollEqCommandMaskByTime(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask, bPollEq ? true : false, uTimeNs) < 0)
        return -1;

    return 0;
}

MS_S32 MHAL_CMDQ_CmdqGetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    return MDrvCmdqGetAppEventDummyRegAddr(pCmdinf->pCtx);
}

MS_S32 MHAL_CMDQ_SetWeight(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32Weight)
{
    MDrvCmdqSetWeight(pCmdinf->pCtx, u32Weight);

    return 0;
}

EXPORT_SYMBOL(MHAL_CMDQ_DeinitCmdqMmapInfo);
EXPORT_SYMBOL(MHAL_CMDQ_DirectModeByteModeCmd);
EXPORT_SYMBOL(MHAL_CMDQ_DirectModeEarlyRun);
EXPORT_SYMBOL(MHAL_CMDQ_DirectModeEarlyRunStop);
EXPORT_SYMBOL(MHAL_CMDQ_GetCmdqHWNumber);
EXPORT_SYMBOL(MHAL_CMDQ_GetEarlyRunStatus);
EXPORT_SYMBOL(MHAL_CMDQ_GetFreeId);
EXPORT_SYMBOL(MHAL_CMDQ_GetSpecificId);
EXPORT_SYMBOL(MHAL_CMDQ_GetSysCmdqService);
EXPORT_SYMBOL(MHAL_CMDQ_InitCmdqMmapInfo);
EXPORT_SYMBOL(MHAL_CMDQ_ReleaseId);
EXPORT_SYMBOL(MHAL_CMDQ_ReleaseSysCmdqService);
