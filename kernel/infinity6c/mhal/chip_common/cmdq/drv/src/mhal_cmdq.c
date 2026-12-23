#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_cmdq.h"
#include "../inc/drv_cmdq.h"
#include "../../hal/infinity6c/inc/hal_cmdq_dbg.h"
#include "../inc/drvcmdq_stat.h"
#include "../inc/linux/cmdq_proc.h"

#define MHAL_CMDQ_DBG_LVL_CMD     0x1

#define MHAL_CMDQ_NUMBER_MAX      12
#define MHAL_CMDQ_MEMSCRIPT_MAX   32
#define MHAL_CMDQ_MEMSCRIPT_ID    32
#define MHAL_CMDQ_BUF_TAIL_SIZE   16
#define MHAL_CMDQ_RING_BUFFER     4

#define MHAL_CMDQ_DBG(lvl, fmt, args...) \
    do                                   \
    {                                    \
        if (g_cmdqDbgLvl & (lvl))        \
        {                                \
            CamOsPrintf(fmt, ##args);    \
        }                                \
    } while (0)

struct MhalCmdqAlloBufItem_s
{
    ss_miu_addr_t phyCmdqBufItemPaddr;
    void *phyCmdqBufItemVaddr;
    MS_U32 u32CmdqBufSize;
    MS_U32 bUsed;
    struct CamOsListHead_t sItemListHead;
    MS_S32 nCmdqBufItemID;
};

typedef struct MhalCmdqAlloBufItem_s MhalCmdqAlloBufItem_t;

struct MhalCmdqAllocateBufferHead_s
{
    ss_miu_addr_t phyCmdqBufPhyAddr;
    void *phyCmdqBufVirAddr;
    MS_U32 u32CmdqBufSize;
    MS_U32 u32CmdqBufAvailSize;
    MS_U32 u32ListAllocCnt;
    struct CamOsListHead_t sMemAllocListHead;
    CamOsMemCache_t sMemAllocCache;
    CamOsMutex_t tBufMutex;
};

typedef struct MhalCmdqAllocateBufferHead_s MhalCmdqAllocateBufferHead_t;

struct MhalCmdqMemScriptCtx_s
{
    unsigned char bUsed;
    MHAL_CMDQ_CmdqInterface_t CmdqInterface;
};

typedef struct MhalCmdqMemScriptCtx_s MhalCmdqMemScriptCtx_t;

static MS_S32 _MhalCmdqInit(void);
void MhalCmdqPrintBufferCnt(void);
inline void MhalCmdqCheckToReleaseAllBuffer(void);
inline MS_S32 MhalCmdqSplitBufferArea(MhalCmdqAlloBufItem_t *ptBestCfg, MS_U32 u32AlloSz, MS_S32 nCmdqId);
inline MhalCmdqAlloBufItem_t *MhalCmdqGetBufferAreaByIpId(MS_S32 nCmdqId);
MhalCmdqAlloBufItem_t *MhalCmdqGetBestCmdqBuffer(MS_S32 nCmdqId, MS_U32 u32AllocSz);
static inline void _MhalCmdqInitCmdqBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
static inline MS_S32 _MhalCmdqCmdqServiceAllocBuf(CmdqInterfacePriv_t *pCmdqPriv, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp);
MS_S32 MhalCmdqReleaseBufferArea(CmdqInterfacePriv_t *pCmdqPriv);
inline void MhalCmdqCmdqServiceReleaseBuf(CmdqInterfacePriv_t *pCmdqPriv);
inline MS_U32 MHAL_CMDQ_GetCmdqHWNumber(void);
MS_S32 MHAL_CMDQ_GetFreeId(void);
MS_S32 MHAL_CMDQ_GetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp);
MS_S32 MHAL_CMDQ_GetSpecificId(MS_S32 nCmdqId);
void MHAL_CMDQ_ReleaseId(MS_S32 nCmdqId);
MS_S32 MHAL_CMDQ_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
inline MS_S32 MHAL_CMDQ_DeinitCmdqMmapInfo(void);
inline MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp, MS_BOOL bForceRIU);
inline MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU);
inline void MHAL_CMDQ_ReleaseSysCmdqService(MS_S32 nCmdqId);
inline MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_CreateMemoryScriptCmdq(MHAL_CMDQ_BufDescript_t *pCmdqBufDesp);
MS_S32 MHAL_CMDQ_DestoryMemoryScriptCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf);
MS_S32 MHAL_CMDQ_GetMemCmdqBufAddr(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf, ss_miu_addr_t *pStartAddr);
inline void MHAL_CMDQ_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId);
MS_S32 MHAL_CMDQ_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *pBufVir, ss_miu_addr_t nBufMiu, MS_U32 u32CmdNum, MS_S32 nSlaveCmdqId);
MS_S32 MHAL_CMDQ_HostAddWaitSlaveIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_S32 nSlaveCmdqId);
MHAL_CMDQ_EarlyRunStatus_e MHAL_CMDQ_GetEarlyRunStatus(MS_S32 nCmdqId);
inline MS_S32 MHAL_CMDQ_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
inline MS_S32 MHAL_CMDQ_DirectModeEarlyRunStop(MS_S32 nCmdqId);
inline MS_S32 MHAL_CMDQ_DirectModeByteModeCmd(MS_S32 nCmdqId, MHAL_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf);
MS_S32 MHAL_CMDQ_CheckBufAvailable(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32CmdqNum);
MS_S32 MHAL_CMDQ_WriteRegCmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask);
MS_U32 MHAL_CMDQ_WriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size);
MS_S32 MHAL_CMDQ_WriteRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value);
MS_U32 MHAL_CMDQ_WriteRegCmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size);
MS_S32 MHAL_CMDQ_CmdqPollRegBits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq);
MS_S32 MHAL_CMDQ_CmdqAddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent);
MS_S32 MHAL_CMDQ_KickOffCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_U32 MHAL_CMDQ_GetCurrentCmdqNumber(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_IsCmdqEmptyIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL *bIdleVal);
MS_S32 MHAL_CMDQ_WriteDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Value);
MS_S32 MHAL_CMDQ_ReadDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 *u16RegVal);
MS_S32 MHAL_CMDQ_CmdqAbortBuffer(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_ReadStatusCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32StatVal);
MS_S32 MHAL_CMDQ_CmdqResetEngine(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
inline MS_S32 MHAL_CMDQ_CmdqRegisterIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_CmdqIsrCallBack pIsrCallBack, void *pData);
MS_S32 MHAL_CMDQ_CmdqDeleteIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 uTimeNs);
MS_S32 MHAL_CMDQ_SetTimeout(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 uTimeNs);
MS_S32 MHAL_CMDQ_CmdqPollRegBits_ByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 uTimeNs);
MS_S32 MHAL_CMDQ_CmdqGetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_CmdqGetSWDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_GetBankAddress(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *pU32BankAddr);
inline MS_S32 MHAL_CMDQ_CmdqRegisterRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_CmdqIsrRunCmdCallBack pIsrRunCmdCallBack, void *pData);
MS_S32 MHAL_CMDQ_CmdqDeleteRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_MemCmdqAbortBuf(MHAL_CMDQ_CmdqInterface_t *pMemscriptCmdinf);
MS_S32 MHAL_CMDQ_GetMemCmdqUsedSize(MHAL_CMDQ_CmdqInterface_t *pMemscriptCmdinf);
MS_S32 MHAL_CMDQ_EnableRunCmdInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable);
MS_S32 MHAL_CMDQ_WriteRegCmdqMaskWithInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MHAL_CMDQ_RunCmdIntSel_e eIntSel);

MhalCmdqAllocateBufferHead_t g_cmdBufferHead;

static unsigned int g_cmdqInitDone = 0;
static unsigned int g_cmdqDeinitDone = 0;
static unsigned int g_cmdqBufferInitDone = 0;
static unsigned int g_cmdqMDrvCmdqMainInitDone = 0;

MHAL_CMDQ_CmdqInterface_t g_cmdqOps[MHAL_CMDQ_NUMBER_MAX];
static unsigned int g_cmdqUsed[MHAL_CMDQ_NUMBER_MAX] = {0};

MhalCmdqMemScriptCtx_t g_cmdqMemScriptCtx[MHAL_CMDQ_MEMSCRIPT_MAX];

static unsigned int g_initBufMutexDone = 0;
CamOsMutex_t g_initBufMutex;
static unsigned int g_initMemBufMutexDone = 0;
CamOsMutex_t g_initMemBufMutex;

static MS_S32 _MhalCmdqInit(void)
{
    int i;

    for (i = 0; i < MDrvCmdqGetHWNum(); i++)
    {
        g_cmdqOps[i].MHAL_CMDQ_CheckBufAvailable = MHAL_CMDQ_CheckBufAvailable;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMask = MHAL_CMDQ_WriteRegCmdqMask;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMaskMulti = MHAL_CMDQ_WriteRegCmdqMaskMulti;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdq = MHAL_CMDQ_WriteRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMulti = MHAL_CMDQ_WriteRegCmdqMulti;
        g_cmdqOps[i].MHAL_CMDQ_CmdqPollRegBits = MHAL_CMDQ_CmdqPollRegBits;
        g_cmdqOps[i].MHAL_CMDQ_CmdqAddWaitEventCmd = MHAL_CMDQ_CmdqAddWaitEventCmd;
        g_cmdqOps[i].MHAL_CMDQ_WriteDummyRegCmdq = MHAL_CMDQ_WriteDummyRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_ReadDummyRegCmdq = MHAL_CMDQ_ReadDummyRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_KickOffCmdq = MHAL_CMDQ_KickOffCmdq;
        g_cmdqOps[i].MHAL_CMDQ_IsCmdqEmptyIdle = MHAL_CMDQ_IsCmdqEmptyIdle;
        g_cmdqOps[i].MHAL_CMDQ_CmdqAbortBuffer = MHAL_CMDQ_CmdqAbortBuffer;
        g_cmdqOps[i].MHAL_CMDQ_ReadStatusCmdq = MHAL_CMDQ_ReadStatusCmdq;
        g_cmdqOps[i].MHAL_CMDQ_ClearTriggerEvent = MHAL_CMDQ_ClearTriggerEvent;
        g_cmdqOps[i].MHAL_CMDQ_CmdqResetEngine = MHAL_CMDQ_CmdqResetEngine;
        g_cmdqOps[i].MHAL_CMDQ_CmdqRegisterIsrCallBack = MHAL_CMDQ_CmdqRegisterIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_CmdqDeleteIsrCallBack = MHAL_CMDQ_CmdqDeleteIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_CmdDelay = MHAL_CMDQ_CmdDelay;
        g_cmdqOps[i].MHAL_CMDQ_SetTimeout = MHAL_CMDQ_SetTimeout;
        g_cmdqOps[i].MHAL_CMDQ_GetCurrentCmdqNumber = MHAL_CMDQ_GetCurrentCmdqNumber;
        g_cmdqOps[i].MHAL_CMDQ_CmdqPollRegBits_ByTime = MHAL_CMDQ_CmdqPollRegBits_ByTime;
        g_cmdqOps[i].MHAL_CMDQ_CmdqGetAppEventDummyRegAddr = MHAL_CMDQ_CmdqGetAppEventDummyRegAddr;
        g_cmdqOps[i].MHAL_CMDQ_CmdqGetSWDummyRegAddr = MHAL_CMDQ_CmdqGetSWDummyRegAddr;
        g_cmdqOps[i].MHAL_CMDQ_GetBankAddress = MHAL_CMDQ_GetBankAddress;
        g_cmdqOps[i].MHAL_CMDQ_CmdqRegisterRunCmdIsrCallBack = MHAL_CMDQ_CmdqRegisterRunCmdIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_CmdqDeleteRunCmdIsrCallBack = MHAL_CMDQ_CmdqDeleteRunCmdIsrCallBack;
        g_cmdqOps[i].pCtx = NULL;
    }
    return 0;
}

void MhalCmdqPrintBufferCnt(void)
{
    MS_U32 u32Cnt = 0;
    MhalCmdqAlloBufItem_t *pCmdqItemPos;
    MhalCmdqAlloBufItem_t *pCmdqItemNxt;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &g_cmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        CamOsPrintf("alloc buff ctx (0x%lx-0x%x-0x%x-0x%llx-0x%lx-0x%x)\n", (unsigned long)pCmdqItemPos,
                    pCmdqItemPos->bUsed, pCmdqItemPos->nCmdqBufItemID, pCmdqItemPos->phyCmdqBufItemPaddr,
                    (unsigned long)pCmdqItemPos->phyCmdqBufItemVaddr, pCmdqItemPos->u32CmdqBufSize);
        u32Cnt++;
    }
    CamOsPrintf("buffer count =%d\n", u32Cnt);
}

inline void MhalCmdqCheckToReleaseAllBuffer(void)
{
    MS_U32 u32Cnt = 0;
    MhalCmdqAlloBufItem_t *pCmdqItemPos;
    MhalCmdqAlloBufItem_t *pCmdqItemNxt;
    MhalCmdqAlloBufItem_t *pCmdqItemPosOnly;

    CamOsMutexLock(&g_cmdBufferHead.tBufMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &g_cmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        u32Cnt++;
    }
    CamOsMutexUnlock(&g_cmdBufferHead.tBufMutex);

    if (u32Cnt == 1)
    {
        pCmdqItemPosOnly =
            CAM_OS_LIST_FIRST_ENTRY(&g_cmdBufferHead.sMemAllocListHead, MhalCmdqAlloBufItem_t, sItemListHead);
        g_cmdqInitDone = 0;
        g_cmdqDeinitDone = 1;
        g_cmdBufferHead.u32ListAllocCnt--;
        CamOsMemCacheFree(&g_cmdBufferHead.sMemAllocCache, pCmdqItemPosOnly);
        CamOsMemCacheDestroy(&g_cmdBufferHead.sMemAllocCache);
        CamOsMutexDestroy(&g_cmdBufferHead.tBufMutex);
        CmdqProcDeInit();
        CamOsPrintf("ReleaseAllBuffer count =%d\n", g_cmdBufferHead.u32ListAllocCnt);
    }
}

inline MS_S32 MhalCmdqSplitBufferArea(MhalCmdqAlloBufItem_t *ptBestCfg, MS_U32 u32AlloSz, MS_S32 nCmdqId)
{
    MhalCmdqAlloBufItem_t *pAllocItem;
    MS_U32 u32RemindSz;

    if (!ptBestCfg)
    {
        CamOsPrintf("%s param error (0x%lx-%d)!!\n", __func__, (unsigned long)ptBestCfg, nCmdqId);
        return 2;
    }

    if (ptBestCfg->u32CmdqBufSize >= u32AlloSz)
    {
        pAllocItem = CamOsMemCacheAlloc(&g_cmdBufferHead.sMemAllocCache);
        if (!pAllocItem)
        {
            CamOsPrintf("%s No kmem_cache (%d)!!\n", __func__, nCmdqId);
            return 1;
        }

        u32RemindSz = ptBestCfg->u32CmdqBufSize - u32AlloSz;
        ptBestCfg->u32CmdqBufSize = u32AlloSz;
        ptBestCfg->bUsed = 1;
        ptBestCfg->nCmdqBufItemID = nCmdqId;
        g_cmdBufferHead.u32ListAllocCnt++;

        CAM_OS_INIT_LIST_HEAD(&pAllocItem->sItemListHead);
        pAllocItem->nCmdqBufItemID = MHAL_CMDQ_GetCmdqHWNumber();
        pAllocItem->u32CmdqBufSize = u32RemindSz;
        pAllocItem->bUsed = 0;
        pAllocItem->phyCmdqBufItemPaddr = ptBestCfg->phyCmdqBufItemPaddr + u32AlloSz;
        pAllocItem->phyCmdqBufItemVaddr = ptBestCfg->phyCmdqBufItemVaddr + u32AlloSz;
        CAM_OS_LIST_ADD_TAIL(&pAllocItem->sItemListHead, &g_cmdBufferHead.sMemAllocListHead);
        return 0;
    }

    CamOsPrintf("%s remind buffer(%d) <= alloc sz (%d)!!\n", __func__, ptBestCfg->u32CmdqBufSize, u32AlloSz);
    return 1;
}

inline MhalCmdqAlloBufItem_t *MhalCmdqGetBufferAreaByIpId(MS_S32 nCmdqId)
{
    int bfound = 0;
    MhalCmdqAlloBufItem_t *pCmdqItemPos;
    MhalCmdqAlloBufItem_t *pCmdqItemNxt;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &g_cmdBufferHead.sMemAllocListHead, sItemListHead)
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

MhalCmdqAlloBufItem_t *MhalCmdqGetBestCmdqBuffer(MS_S32 nCmdqId, MS_U32 u32AllocSz)
{
    int bfound = 0;
    MhalCmdqAlloBufItem_t *pCmdqItemPos;
    MhalCmdqAlloBufItem_t *pCmdqItemNxt;
    MhalCmdqAlloBufItem_t *pBestCfg = NULL;

    CamOsMutexLock(&g_cmdBufferHead.tBufMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &g_cmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        if (!pCmdqItemPos->bUsed && pCmdqItemPos->u32CmdqBufSize >= u32AllocSz)
        {
            if (!pBestCfg || pCmdqItemPos->u32CmdqBufSize < pBestCfg->u32CmdqBufSize)
            {
                pBestCfg = pCmdqItemPos;
                bfound = 1;
                if (pCmdqItemPos->u32CmdqBufSize == u32AllocSz)
                {
                    break;
                }
            }
        }
    }

    if (bfound)
    {
        if (MhalCmdqSplitBufferArea(pBestCfg, u32AllocSz, nCmdqId))
        {
            CamOsPrintf("MHAL_CMDQ_SplitBufferArea fail\n");
            pBestCfg->bUsed = 0;
        }
        else
        {
            MHAL_CMDQ_DBG(MHAL_CMDQ_DBG_LVL_CMD, "[CMDQ]Get best memory(0x%llx-0x%lx-0x%x-0x%x-0x%x)\n",
                          pBestCfg->phyCmdqBufItemPaddr, (unsigned long)pBestCfg->phyCmdqBufItemVaddr,
                          pBestCfg->u32CmdqBufSize, pBestCfg->nCmdqBufItemID, pBestCfg->bUsed);
            memset(pBestCfg->phyCmdqBufItemVaddr + pBestCfg->u32CmdqBufSize - MHAL_CMDQ_BUF_TAIL_SIZE, 0,
                   MHAL_CMDQ_BUF_TAIL_SIZE);
            CamOsMutexUnlock(&g_cmdBufferHead.tBufMutex);
            return pBestCfg;
        }
    }

    CamOsMutexUnlock(&g_cmdBufferHead.tBufMutex);
    CamOsPrintf("%s CMDQ Buffer not found(%d-%d)!!\n", __func__, nCmdqId, u32AllocSz);
    return NULL;
}

static inline void _MhalCmdqInitCmdqBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    MhalCmdqAlloBufItem_t *pAllocBuf;

    memset(&g_cmdBufferHead, 0, sizeof(g_cmdBufferHead));
    CAM_OS_INIT_LIST_HEAD(&g_cmdBufferHead.sMemAllocListHead);
    CamOsMemCacheCreate(&g_cmdBufferHead.sMemAllocCache, "cmdq_pool", sizeof(MhalCmdqAlloBufItem_t), 0);

    g_cmdBufferHead.phyCmdqBufPhyAddr = pCmdqMmapInfo->nCmdqMmapMiuAddr;
    g_cmdBufferHead.phyCmdqBufVirAddr = pCmdqMmapInfo->pCmdqMmapVirAddr;
    g_cmdBufferHead.u32CmdqBufSize = pCmdqMmapInfo->u32CmdqMmapSize;

    pAllocBuf = CamOsMemCacheAlloc(&g_cmdBufferHead.sMemAllocCache);
    if (!pAllocBuf)
    {
        CamOsPrintf("%s No kmem_cache!!\n", __func__);
        return;
    }
    g_cmdBufferHead.u32ListAllocCnt++;

    pAllocBuf->bUsed = 0;
    pAllocBuf->nCmdqBufItemID = MHAL_CMDQ_GetCmdqHWNumber();
    pAllocBuf->phyCmdqBufItemPaddr = g_cmdBufferHead.phyCmdqBufPhyAddr;
    pAllocBuf->phyCmdqBufItemVaddr = g_cmdBufferHead.phyCmdqBufVirAddr;
    pAllocBuf->u32CmdqBufSize = g_cmdBufferHead.u32CmdqBufSize;
    CAM_OS_INIT_LIST_HEAD(&pAllocBuf->sItemListHead);
    CamOsMutexInit(&g_cmdBufferHead.tBufMutex);
    CAM_OS_LIST_ADD_TAIL(&pAllocBuf->sItemListHead, &g_cmdBufferHead.sMemAllocListHead);

    MHAL_CMDQ_DBG(MHAL_CMDQ_DBG_LVL_CMD, "[CMDQ]init buffer cmdq(0x%llx-0x%lx-0x%x)\n",
                  g_cmdBufferHead.phyCmdqBufPhyAddr, (unsigned long)g_cmdBufferHead.phyCmdqBufVirAddr,
                  g_cmdBufferHead.u32CmdqBufSize);
}

static inline MS_S32 _MhalCmdqCmdqServiceAllocBuf(CmdqInterfacePriv_t *pCmdqPriv, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp)
{
    MhalCmdqAlloBufItem_t *pAllocBufItem;
    MS_U32 nTmpBufSize;

    if (!pCmdqBufDesp->u32CmdqBufSizeAlign)
    {
        pCmdqBufDesp->u32CmdqBufSizeAlign = 16;
    }

    nTmpBufSize = ((pCmdqBufDesp->u32CmdqBufSize + pCmdqBufDesp->u32CmdqBufSizeAlign - 1)
                   / pCmdqBufDesp->u32CmdqBufSizeAlign)
                  * pCmdqBufDesp->u32CmdqBufSizeAlign;
    if (!nTmpBufSize)
    {
        CamOsPrintf("[CMDQ]%d Allocate buffer zero \n", pCmdqPriv->nCmdqDrvIpId);
        return -1;
    }

    pAllocBufItem = MhalCmdqGetBestCmdqBuffer(pCmdqPriv->CmdqIpId, nTmpBufSize);
    if (!pAllocBufItem)
    {
        CamOsPrintf("[CMDQ]%d can't get best buffer\n", pCmdqPriv->nCmdqDrvIpId);
        return -1;
    }

    pCmdqPriv->tCmdqBuf.BufPhy = pAllocBufItem->phyCmdqBufItemPaddr;
    pCmdqPriv->tCmdqBuf.BufVir = pAllocBufItem->phyCmdqBufItemVaddr;
    pCmdqPriv->tCmdqBuf.nBufSize = nTmpBufSize;
    return 0;
}

MS_S32 MhalCmdqReleaseBufferArea(CmdqInterfacePriv_t *pCmdqPriv)
{
    int bfound = 0;
    MhalCmdqAlloBufItem_t *pCmdqItemPos;
    MhalCmdqAlloBufItem_t *pCmdqItemNxt;
    MhalCmdqAlloBufItem_t *pMergeCfg;
    MhalCmdqAlloBufItem_t *pPreCfg = NULL;
    MhalCmdqAlloBufItem_t *pNxtCfg = NULL;

    CamOsMutexLock(&g_cmdBufferHead.tBufMutex);
    pMergeCfg = MhalCmdqGetBufferAreaByIpId(pCmdqPriv->CmdqIpId);
    if (!pMergeCfg)
    {
        CamOsMutexUnlock(&g_cmdBufferHead.tBufMutex);
        CamOsPrintf("%s err!!!(%d)!!\n", __func__, pCmdqPriv->CmdqIpId);
        return 1;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCmdqItemPos, pCmdqItemNxt, &g_cmdBufferHead.sMemAllocListHead, sItemListHead)
    {
        if (!pCmdqItemPos->bUsed)
        {
            if (pCmdqItemPos->phyCmdqBufItemPaddr + pCmdqItemPos->u32CmdqBufSize == pMergeCfg->phyCmdqBufItemPaddr)
            {
                pPreCfg = pCmdqItemPos;
            }
            if (pCmdqItemPos->phyCmdqBufItemPaddr == pMergeCfg->phyCmdqBufItemPaddr + pMergeCfg->u32CmdqBufSize)
            {
                pNxtCfg = pCmdqItemPos;
            }
        }
        if (pCmdqItemPos == pMergeCfg)
        {
            bfound = 1;
        }
    }

    if (!bfound)
    {
        CamOsMutexUnlock(&g_cmdBufferHead.tBufMutex);
        CamOsPrintf("%s err not found!!!(%d)!!\n", __func__, pCmdqPriv->CmdqIpId);
        return 1;
    }

    if (pPreCfg)
    {
        pPreCfg->u32CmdqBufSize += pMergeCfg->u32CmdqBufSize;
        CAM_OS_LIST_DEL(&pMergeCfg->sItemListHead);
        g_cmdBufferHead.u32ListAllocCnt--;
        CamOsMemCacheFree(&g_cmdBufferHead.sMemAllocCache, pMergeCfg);
        if (pNxtCfg)
        {
            pPreCfg->u32CmdqBufSize += pNxtCfg->u32CmdqBufSize;
            CAM_OS_LIST_DEL(&pNxtCfg->sItemListHead);
            g_cmdBufferHead.u32ListAllocCnt--;
            CamOsMemCacheFree(&g_cmdBufferHead.sMemAllocCache, pNxtCfg);
        }
    }
    else if (pNxtCfg)
    {
        pMergeCfg->u32CmdqBufSize += pNxtCfg->u32CmdqBufSize;
        CAM_OS_LIST_DEL(&pNxtCfg->sItemListHead);
        g_cmdBufferHead.u32ListAllocCnt--;
        pMergeCfg->bUsed = 0;
        CamOsMemCacheFree(&g_cmdBufferHead.sMemAllocCache, pNxtCfg);
    }
    else
    {
        pMergeCfg->bUsed = 0;
    }
    CamOsMutexUnlock(&g_cmdBufferHead.tBufMutex);

    MhalCmdqCheckToReleaseAllBuffer();
    return 0;
}

inline void MhalCmdqCmdqServiceReleaseBuf(CmdqInterfacePriv_t *pCmdqPriv)
{
    MhalCmdqReleaseBufferArea(pCmdqPriv);
}

inline MS_U32 MHAL_CMDQ_GetCmdqHWNumber(void)
{
    return MDrvCmdqGetHWNum();
}

MS_S32 MHAL_CMDQ_GetFreeId(void)
{
    return MdrvCmdqGetFreeId(-1);
}

MS_S32 MHAL_CMDQ_GetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp)
{
    return MdrvCmdqGetBridgeFreeId(bridgeIp);
}
EXPORT_SYMBOL(MHAL_CMDQ_GetBridgeFreeId);

MS_S32 MHAL_CMDQ_GetSpecificId(MS_S32 nCmdqId)
{
    return MdrvCmdqGetFreeId(nCmdqId);
}

void MHAL_CMDQ_ReleaseId(MS_S32 nCmdqId)
{
    MdrvCmdqReleaseId(nCmdqId);
}

MS_S32 MHAL_CMDQ_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    if (!g_cmdqBufferInitDone)
    {
        g_cmdqBufferInitDone = 1;
        _MhalCmdqInitCmdqBuffer(pCmdqMmapInfo);
        g_cmdqDeinitDone = 0;
    }
    DrvCmdqStatInit();
    if (!g_cmdqMDrvCmdqMainInitDone)
    {
        MDrvCmdqMainInit();
        g_cmdqMDrvCmdqMainInitDone = 1;
    }
    return 0;
}

inline MS_S32 MHAL_CMDQ_DeinitCmdqMmapInfo(void)
{
    int i;

    if (g_cmdqBufferInitDone)
    {
        if (!g_cmdqDeinitDone)
        {
            if (g_cmdBufferHead.u32ListAllocCnt == 1)
            {
                MhalCmdqCheckToReleaseAllBuffer();
            }
            else
            {
                CamOsPrintf("%s Cmdq pool released but cmdq service still in used\n", __func__);
                return -1;
            }
        }
        for (i = 0; i < MDrvCmdqGetHWNum(); i++)
        {
            if (g_cmdqUsed[i])
            {
                CamOsPrintf("%s Not all CMDQ are released %d\n", __func__, i);
                return -1;
            }
        }
        g_cmdqBufferInitDone = 0;
    }
    if (g_cmdqMDrvCmdqMainInitDone)
    {
        MDrvCmdqMainDeInit();
        g_cmdqMDrvCmdqMainInitDone = 0;
    }
    return 0;
}

inline MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp,
                                                              MS_BOOL bForceRIU)
{
    int i;
    int nDoOkInit;
    drvCcmdqId_e nDrvID;
    CmdqInterfacePriv_t *pCmdqPriv;
    MHAL_CMDQ_Mmap_Info_t tCmdqMmapInfo;

    if (!g_initBufMutexDone)
    {
        g_initBufMutexDone = 1;
        CamOsMutexInit(&g_initBufMutex);
    }
    CamOsMutexLock(&g_initBufMutex);

    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __func__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __func__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    nDoOkInit = 0;
    for (i = 0; i < MDrvCmdqGetHWNum(); i++)
    {
        if (g_cmdqUsed[i])
        {
            break;
        }
    }
    if (i == MDrvCmdqGetHWNum())
    {
        _MhalCmdqInit();
        nDoOkInit = 1;
    }

    if (!g_cmdqInitDone)
    {
        g_cmdqInitDone = 1;
        if (g_cmdqDeinitDone)
        {
            tCmdqMmapInfo.nCmdqMmapMiuAddr = g_cmdBufferHead.phyCmdqBufPhyAddr;
            tCmdqMmapInfo.pCmdqMmapVirAddr = g_cmdBufferHead.phyCmdqBufVirAddr;
            tCmdqMmapInfo.u32CmdqMmapSize = g_cmdBufferHead.u32CmdqBufSize;
            g_cmdqBufferInitDone = 0;
            CamOsPrintf("[CMDQ]Reinit buffer cmdq(0x%llx-0x%lx-0x%x)\n", tCmdqMmapInfo.nCmdqMmapMiuAddr,
                        (unsigned long)tCmdqMmapInfo.pCmdqMmapVirAddr, tCmdqMmapInfo.u32CmdqMmapSize);
            MHAL_CMDQ_InitCmdqMmapInfo(&tCmdqMmapInfo);
        }
        CmdqProcInit();
    }

    if (g_cmdqOps[nCmdqId].pCtx)
    {
        CamOsPrintf("%s double allocate(%d)\n", __func__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    nDrvID = nCmdqId;
    pCmdqPriv = MDrvCmdqInit(nDrvID, 0);
    if (!pCmdqPriv)
    {
        CamOsPrintf("%s (%d) MDrvCmdqInit FAIL\n", __func__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    pCmdqPriv->bForceRIU = bForceRIU;

    if (!pCmdqBufDesp->u32CmdqBufSize || !pCmdqBufDesp->u32CmdqBufSizeAlign)
    {
        CamOsPrintf("CMDQID(%d) buf sz(%d),alignSz(%d) err\n", nCmdqId, pCmdqBufDesp->u32CmdqBufSize,
                    pCmdqBufDesp->u32CmdqBufSizeAlign);
        MDrvRelesaeCmdqService(pCmdqPriv);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    if (_MhalCmdqCmdqServiceAllocBuf(pCmdqPriv, pCmdqBufDesp) < 0)
    {
        CamOsPrintf("%s CmdqServiceAllocBuf fail(%d)\n", __func__, nCmdqId);
        MDrvRelesaeCmdqService(pCmdqPriv);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    MDrvCmdqSetBufInfo(pCmdqPriv);
    g_cmdqUsed[nCmdqId] = 1;
    if (nDoOkInit)
    {
        MDrvCmdqAllInit();
    }
    g_cmdqOps[nCmdqId].pCtx = pCmdqPriv;
    g_cmdqOps[nCmdqId].eCmdqType = E_MHAL_CMDQ_TYPE_ASIC;
    CamOsMutexUnlock(&g_initBufMutex);
    return &g_cmdqOps[nCmdqId];
}

inline MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU)
{
    int i;
    int nDoOkInit;
    drvCcmdqId_e nDrvID;
    CmdqInterfacePriv_t *pCmdqPriv;

    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __func__, nCmdqId);
        return NULL;
    }
    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __func__, nCmdqId);
        return NULL;
    }
    if (!g_initBufMutexDone)
    {
        g_initBufMutexDone = 1;
        CamOsMutexInit(&g_initBufMutex);
    }
    CamOsMutexLock(&g_initBufMutex);

    nDoOkInit = 0;
    for (i = 0; i < MDrvCmdqGetHWNum(); i++)
    {
        if (g_cmdqUsed[i])
        {
            break;
        }
    }
    if (i == MDrvCmdqGetHWNum())
    {
        _MhalCmdqInit();
        nDoOkInit = 1;
    }

    if (g_cmdqOps[nCmdqId].pCtx)
    {
        CamOsPrintf("%s double allocate(%d)\n", __func__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    nDrvID = nCmdqId;
    pCmdqPriv = MDrvCmdqInit(nDrvID, 1);
    if (!pCmdqPriv)
    {
        CamOsPrintf("%s (%d) MDrvCmdqInit FAIL\n", __func__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    g_cmdqUsed[nCmdqId] = 1;
    if (nDoOkInit)
    {
        MDrvCmdqAllInit();
    }
    g_cmdqOps[nCmdqId].pCtx = pCmdqPriv;
    g_cmdqOps[nCmdqId].eCmdqType = E_MHAL_CMDQ_TYPE_ASIC;
    CamOsMutexUnlock(&g_initBufMutex);
    return &g_cmdqOps[nCmdqId];
}
EXPORT_SYMBOL(MHAL_CMDQ_GetSysCmdqServiceBufferDirectMode);

inline void MHAL_CMDQ_ReleaseSysCmdqService(MS_S32 nCmdqId)
{
    CmdqInterfacePriv_t *pCmdqPriv;
    drvCcmdqId_e nDrvID;
    int i;

    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error(%d)\n", __func__, nCmdqId);
        return;
    }

    CamOsMutexLock(&g_initBufMutex);
    nDrvID = nCmdqId;
    pCmdqPriv = MDrvGetCmdqPrivateDataByCmdqId(nDrvID);
    if (!pCmdqPriv)
    {
        CamOsPrintf("%s get priv data fail(%d)\n", __func__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return;
    }

    if (MDrvRelesaeTrigBus(pCmdqPriv) < 0)
    {
        CamOsPrintf("%s RelesaeTrigBus fail(%d)\n", __func__, nCmdqId);
    }
    MhalCmdqCmdqServiceReleaseBuf(pCmdqPriv);
    MDrvRelesaeCmdqService(pCmdqPriv);
    g_cmdqUsed[nCmdqId] = 0;
    for (i = 0; i < MDrvCmdqGetHWNum(); i++)
    {
        if (g_cmdqUsed[i])
        {
            break;
        }
    }
    if (i == MDrvCmdqGetHWNum())
    {
        MDrvCmdqAllDeInit();
    }
    g_cmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&g_initBufMutex);
}

inline MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_CreateMemoryScriptCmdq(MHAL_CMDQ_BufDescript_t *pCmdqBufDesp)
{
    int i;
    CmdqInterfacePriv_t *pCmdqMemScriptPriv;
    MhalCmdqMemScriptCtx_t *pstCmdqMemScriptCtx = NULL;

    if (!pCmdqBufDesp->u32CmdqBufSize)
    {
        CamOsPrintf("%s Pls check input params \n", __func__);
        return NULL;
    }
    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap\n", __func__);
        return NULL;
    }
    if (!g_initMemBufMutexDone)
    {
        g_initMemBufMutexDone = 1;
        CamOsMutexInit(&g_initMemBufMutex);
    }
    CamOsMutexLock(&g_initMemBufMutex);

    for (i = 0; i < MHAL_CMDQ_MEMSCRIPT_MAX; i++)
    {
        if (!g_cmdqMemScriptCtx[i].bUsed)
        {
            pstCmdqMemScriptCtx = &g_cmdqMemScriptCtx[i];
            memset(pstCmdqMemScriptCtx, 0, sizeof(MhalCmdqMemScriptCtx_t));
            pstCmdqMemScriptCtx->bUsed = 1;
            break;
        }
    }
    if (!pstCmdqMemScriptCtx)
    {
        CamOsPrintf("%s Not enough memscript CMDQ interface!\n", __func__);
        CamOsMutexUnlock(&g_initMemBufMutex);
        return NULL;
    }

    pstCmdqMemScriptCtx->CmdqInterface.MHAL_CMDQ_WriteRegCmdqMaskMulti = MHAL_CMDQ_WriteRegCmdqMaskMulti;
    pstCmdqMemScriptCtx->CmdqInterface.MHAL_CMDQ_WriteRegCmdq = MHAL_CMDQ_WriteRegCmdq;
    pstCmdqMemScriptCtx->CmdqInterface.MHAL_CMDQ_MemCmdqAbortBuf = MHAL_CMDQ_MemCmdqAbortBuf;
    pstCmdqMemScriptCtx->CmdqInterface.MHAL_CMDQ_GetMemCmdqUsedSize = MHAL_CMDQ_GetMemCmdqUsedSize;
    pstCmdqMemScriptCtx->CmdqInterface.pCtx = NULL;

    pCmdqMemScriptPriv = MdrvGetCmdqMemScriptPrivData(i);
    if (pCmdqMemScriptPriv)
    {
        pCmdqMemScriptPriv->CmdqIpId = i + MHAL_CMDQ_MEMSCRIPT_ID;
        if (_MhalCmdqCmdqServiceAllocBuf(pCmdqMemScriptPriv, pCmdqBufDesp) < 0)
        {
            CamOsPrintf("%s MEMCmdqServiceAllocBuf fail!\n", __func__);
            MdrvReleaseCmdqMemScriptPrivData(pCmdqMemScriptPriv);
            memset(pstCmdqMemScriptCtx, 0, sizeof(MhalCmdqMemScriptCtx_t));
            CamOsMutexUnlock(&g_initMemBufMutex);
            return NULL;
        }
        pCmdqMemScriptPriv->bBufSource = true;
        pCmdqMemScriptPriv->nCmdMode = MHAL_CMDQ_RING_BUFFER;
        pCmdqMemScriptPriv->tCmdqInfo.pBufStart = pCmdqMemScriptPriv->tCmdqBuf.BufPhy;
        pCmdqMemScriptPriv->tCmdqInfo.pBufEnd =
            pCmdqMemScriptPriv->tCmdqBuf.BufPhy - 0x10 + pCmdqMemScriptPriv->tCmdqBuf.nBufSize;
        pCmdqMemScriptPriv->tCmdqInfo.pBufWrite = pCmdqMemScriptPriv->tCmdqBuf.BufPhy;
        pCmdqMemScriptPriv->tCmdqInfo.pBufReadHw = 0;
        pCmdqMemScriptPriv->tCmdqInfo.pBufFireWriteHw = 0;
        pCmdqMemScriptPriv->tCmdqInfo.nTotalCmdCount =
            (pCmdqMemScriptPriv->tCmdqInfo.pBufEnd - pCmdqMemScriptPriv->tCmdqInfo.pBufStart + 0x10) >> 3;
        pCmdqMemScriptPriv->tCmdqInfo.bIncreaseCount = true;
    }
    else
    {
        memset(pstCmdqMemScriptCtx, 0, sizeof(MhalCmdqMemScriptCtx_t));
        CamOsMutexUnlock(&g_initMemBufMutex);
        return NULL;
    }
    pstCmdqMemScriptCtx->CmdqInterface.pCtx = pCmdqMemScriptPriv;
    pstCmdqMemScriptCtx->CmdqInterface.eCmdqType = E_MHAL_CMDQ_TYPE_MEMSCRIPT;
    CamOsMutexUnlock(&g_initMemBufMutex);
    return &pstCmdqMemScriptCtx->CmdqInterface;
}
EXPORT_SYMBOL(MHAL_CMDQ_CreateMemoryScriptCmdq);

MS_S32 MHAL_CMDQ_DestoryMemoryScriptCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf)
{
    int i;
    MS_S32 s32Ret;
    CmdqInterfacePriv_t *ptCmdMemScriptPriv = (CmdqInterfacePriv_t *)pCmdqMemScriptInf->pCtx;

    for (i = 0; i < MHAL_CMDQ_MEMSCRIPT_MAX; i++)
    {
        if (g_cmdqMemScriptCtx[i].CmdqInterface.pCtx == ptCmdMemScriptPriv)
        {
            break;
        }
    }
    if (i == MHAL_CMDQ_MEMSCRIPT_MAX)
    {
        CamOsPrintf("%s Not found memscript CMDQ interface!\n", __func__);
        return -1;
    }

    MhalCmdqReleaseBufferArea(ptCmdMemScriptPriv);
    s32Ret = MdrvReleaseCmdqMemScriptPrivData(pCmdqMemScriptInf->pCtx) ? -1 : 0;
    if (ptCmdMemScriptPriv->bBufSource)
    {
        memset(&g_cmdqMemScriptCtx[i].CmdqInterface, 0, sizeof(MHAL_CMDQ_CmdqInterface_t));
    }
    if (ptCmdMemScriptPriv)
    {
        memset(ptCmdMemScriptPriv, 0, sizeof(CmdqInterfacePriv_t));
    }
    memset(&g_cmdqMemScriptCtx[i], 0, sizeof(MhalCmdqMemScriptCtx_t));

    for (i = 0; i < MHAL_CMDQ_MEMSCRIPT_MAX; i++)
    {
        if (g_cmdqMemScriptCtx[i].bUsed == 1)
        {
            return s32Ret;
        }
    }
    if (g_initMemBufMutexDone)
    {
        g_initMemBufMutexDone = 0;
        CamOsMutexDestroy(&g_initMemBufMutex);
    }
    return s32Ret;
}
EXPORT_SYMBOL(MHAL_CMDQ_DestoryMemoryScriptCmdq);

MS_S32 MHAL_CMDQ_GetMemCmdqBufAddr(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf, ss_miu_addr_t *pStartAddr)
{
    CmdqInterfacePriv_t *ptCmdMemScriptPriv = (CmdqInterfacePriv_t *)pCmdqMemScriptInf->pCtx;

    if (!ptCmdMemScriptPriv)
    {
        CamOsPrintf("Invalid parameter of ptCmdMemScriptPriv\n");
        return -1;
    }
    *pStartAddr = ptCmdMemScriptPriv->tCmdqBuf.BufPhy;
    return 0;
}
EXPORT_SYMBOL(MHAL_CMDQ_GetMemCmdqBufAddr);

inline void MHAL_CMDQ_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId)
{
    CmdqInterfacePriv_t *pCmdqPriv;
    drvCcmdqId_e nDrvID;
    int i;

    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error(%d)\n", __func__, nCmdqId);
        return;
    }

    CamOsMutexLock(&g_initBufMutex);
    nDrvID = nCmdqId;
    pCmdqPriv = MDrvGetCmdqPrivateDataByCmdqId(nDrvID);
    if (!pCmdqPriv)
    {
        CamOsPrintf("%s get priv data fail(%d)\n", __func__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return;
    }

    if (MDrvRelesaeTrigBus(pCmdqPriv) < 0)
    {
        CamOsPrintf("%s RelesaeTrigBus fail(%d)\n", __func__, nCmdqId);
    }
    MDrvRelesaeCmdqService(pCmdqPriv);
    g_cmdqUsed[nCmdqId] = 0;
    for (i = 0; i < MDrvCmdqGetHWNum(); i++)
    {
        if (g_cmdqUsed[i])
        {
            break;
        }
    }
    if (i == MDrvCmdqGetHWNum())
    {
        MDrvCmdqAllDeInit();
    }
    g_cmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&g_initBufMutex);
}

MS_S32 MHAL_CMDQ_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *pBufVir, ss_miu_addr_t nBufMiu, MS_U32 u32CmdNum,
                                  MS_S32 nSlaveCmdqId)
{
    if (MDrvCmdqHostControlSlave(pCmdinf->pCtx, pBufVir, nBufMiu, u32CmdNum, nSlaveCmdqId) < 0)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_HostAddWaitSlaveIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_S32 nSlaveCmdqId)
{
    if (MDrvCmdqHostAddWaitSlaveIdle(pCmdinf->pCtx, nSlaveCmdqId) < 0)
    {
        return -1;
    }
    return 0;
}

MHAL_CMDQ_EarlyRunStatus_e MHAL_CMDQ_GetEarlyRunStatus(MS_S32 nCmdqId)
{
    if (MDrvCmdqEarlyRunIsIdle(nCmdqId))
    {
        return E_CMDQ_EARLYRUN_DONE;
    }
    return E_CMDQ_EARLYRUN_BUSY;
}

inline MS_S32 MHAL_CMDQ_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s CMD%d not support\n", __func__, nCmdqId);
        return -1;
    }
    return MDrvCmdqDirectModeEarlyRun(nCmdqId, pCmdqMmapInfo->nCmdqMmapMiuAddr, pCmdqMmapInfo->u32CmdqMmapSize);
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
    return MDrvCmdqAddByteModeCmd(nCmdqId, (DRV_CMDQ_ByteSel_e)eByteSel, pCmdqBuf);
}

MS_S32 MHAL_CMDQ_CheckBufAvailable(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32CmdqNum)
{
    return MDrvCmdqCheckBufferAvail(pCmdinf->pCtx, u32CmdqNum);
}

MS_S32 MHAL_CMDQ_WriteRegCmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value,
                                  MS_U16 u16WriteMask)
{
    if (MDrvCmdqWriteCommandMask(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask) < 0)
    {
        return -1;
    }
    return 0;
}

MS_U32 MHAL_CMDQ_WriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf,
                                       MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size)
{
    return MDrvCmdqWriteCommandMaskMulti(pCmdinf->pCtx, (void *)u32MultiCmdBufMask, u16Size);
}

MS_S32 MHAL_CMDQ_WriteRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value)
{
    CmdqInterfacePriv_t *ptCmdMemScriptPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!ptCmdMemScriptPriv)
    {
        CamOsPrintf("Invalid parameter of ptCmdMemScriptPriv\n");
        return -1;
    }
    if (MDrvCmdqWriteCommand(ptCmdMemScriptPriv, u32RegAddr, u16Value) < 0)
    {
        return -1;
    }
    return 0;
}

MS_U32 MHAL_CMDQ_WriteRegCmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf,
                                   MS_U16 u16Size)
{
    return MDrvCmdqWriteCommandMulti(pCmdinf->pCtx, (void *)u32MultiCmdBuf, u16Size);
}

MS_S32 MHAL_CMDQ_CmdqPollRegBits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value,
                                 MS_U16 u16WriteMask, MS_BOOL bPollEq)
{
    if (MDrvCmdqPollEqCommandMask(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask, bPollEq ? true : false) < 0)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_CmdqAddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent)
{
    if (MDrvCmdqWaitCommand(pCmdinf->pCtx, eEvent) < 0)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_KickOffCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    MS_S32 s32TmpVal;

    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    s32TmpVal = MDrvCmdqKickOfftCommand(pCmdinf->pCtx);
    if (s32TmpVal < 0)
    {
        return -1;
    }
    return s32TmpVal;
}

MS_U32 MHAL_CMDQ_GetCurrentCmdqNumber(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    return MDrvCmdqGetCurrentCmdqNumber(pCmdinf->pCtx);
}

MS_S32 MHAL_CMDQ_IsCmdqEmptyIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL *bIdleVal)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (MDrvCmdqIsIdle(pCmdinf->pCtx))
    {
        *bIdleVal = 1;
    }
    else
    {
        *bIdleVal = 0;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_WriteDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Value)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (MDrvCmdqWriteDummyRegister(pCmdinf->pCtx, u16Value) < 0)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_ReadDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 *u16RegVal)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    *u16RegVal = MDrvCmdqReadDummyRegister(pCmdinf->pCtx);
    return 0;
}

MS_S32 MHAL_CMDQ_CmdqAbortBuffer(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (MDrvAbortCmdqCommand(pCmdinf->pCtx) < 0)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_ReadStatusCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32StatVal)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    *u32StatVal = MDrvCmdqReadIrqStatus(pCmdinf->pCtx);
    return 0;
}

MS_S32 MHAL_CMDQ_CmdqResetEngine(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (MDrvCmdqResetEngine(pCmdinf->pCtx) < 0)
    {
        return -1;
    }
    return 0;
}

inline MS_S32 MHAL_CMDQ_CmdqRegisterIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf,
        MHAL_CMDQ_CmdqIsrCallBack pIsrCallBack, void *pData)
{
    CmdqInterfacePriv_t *pCmdqHWPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (!pCmdqHWPriv->bUsed)
    {
        CamOsPrintf("%s CMDQ Uninitialized\n", __func__);
        return -1;
    }
    pCmdqHWPriv->pCmdqIsrCallBack = pIsrCallBack;
    pCmdqHWPriv->pIsrCbData = pData;
    return 0;
}

MS_S32 MHAL_CMDQ_CmdqDeleteIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqHWPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (pCmdqHWPriv->bUsed)
    {
        pCmdqHWPriv->pCmdqIsrCallBack = NULL;
        pCmdqHWPriv->pIsrCbData = NULL;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 uTimeNs)
{
    if (MDrvCmdqCmdDelay(pCmdinf->pCtx, uTimeNs) < 0)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_SetTimeout(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 uTimeNs)
{
    if (MDrvCmdqSetTimeout(pCmdinf->pCtx, uTimeNs) < 0)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_CmdqPollRegBits_ByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value,
                                        MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 uTimeNs)
{
    if (MDrvCmdqPollEqCommandMaskByTime(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask, bPollEq ? true : false,
                                        uTimeNs) < 0)
    {
        return -1;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_CmdqGetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    return MDrvCmdqGetAppEventDummyRegAddr(pCmdinf->pCtx);
}

MS_S32 MHAL_CMDQ_CmdqGetSWDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    return MDrvCmdqGetSWDummyRegAddr(pCmdinf->pCtx);
}

MS_S32 MHAL_CMDQ_GetBankAddress(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *pU32BankAddr)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    MDrvCmdqGetBankAddr(pCmdinf->pCtx, pU32BankAddr);
    return 0;
}

inline MS_S32 MHAL_CMDQ_CmdqRegisterRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf,
        MHAL_CMDQ_CmdqIsrRunCmdCallBack pIsrRunCmdCallBack, void *pData)
{
    CmdqInterfacePriv_t *pCmdqHWPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (!pCmdqHWPriv->bUsed)
    {
        CamOsPrintf("%s CMDQ Uninitialized\n", __func__);
        return -1;
    }
    pCmdqHWPriv->pCmdqIsrRunCmdCallBack = pIsrRunCmdCallBack;
    pCmdqHWPriv->pRunCmdIsrCbData = pData;
    return 0;
}

MS_S32 MHAL_CMDQ_CmdqDeleteRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqHWPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (pCmdqHWPriv->bUsed)
    {
        pCmdqHWPriv->pCmdqIsrRunCmdCallBack = NULL;
    }
    return 0;
}

MS_S32 MHAL_CMDQ_MemCmdqAbortBuf(MHAL_CMDQ_CmdqInterface_t *pMemscriptCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pMemscriptCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufStart;
    pCmdqPriv->tCmdqInfo.nCurCmdCount = 0;
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

MS_S32 MHAL_CMDQ_GetMemCmdqUsedSize(MHAL_CMDQ_CmdqInterface_t *pMemscriptCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pMemscriptCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }
    return pCmdqPriv->tCmdqInfo.nCurCmdCount * 8;
}

MS_S32 MHAL_CMDQ_EnableRunCmdInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable)
{
    if (MDrvCmdqEnableRunCmdInt(pCmdinf->pCtx, bEnable ? true : false) < 0)
    {
        return -1;
    }
    return 0;
}
EXPORT_SYMBOL(MHAL_CMDQ_EnableRunCmdInt);

MS_S32 MHAL_CMDQ_WriteRegCmdqMaskWithInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value,
                                         MS_U16 u16WriteMask, MHAL_CMDQ_RunCmdIntSel_e eIntSel)
{
    if (eIntSel >= E_MHAL_CMDQ_RUN_CMD_INT_MAX)
    {
        CamOsPrintf("Invalid parameter of MHAL_CMDQ_RunCmdIntSel_e = %d\n", eIntSel);
    }
    if (MDrvCmdqWriteCommandMaskWithInt(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask, eIntSel) < 0)
    {
        return -1;
    }
    return 0;
}
EXPORT_SYMBOL(MHAL_CMDQ_WriteRegCmdqMaskWithInt);

EXPORT_SYMBOL(MHAL_CMDQ_DeinitCmdqMmapInfo);
EXPORT_SYMBOL(MHAL_CMDQ_DirectModeByteModeCmd);
EXPORT_SYMBOL(MHAL_CMDQ_DirectModeEarlyRun);
EXPORT_SYMBOL(MHAL_CMDQ_DirectModeEarlyRunStop);
EXPORT_SYMBOL(MHAL_CMDQ_GetCmdqHWNumber);
EXPORT_SYMBOL(MHAL_CMDQ_GetEarlyRunStatus);
EXPORT_SYMBOL(MHAL_CMDQ_GetFreeId);
EXPORT_SYMBOL(MHAL_CMDQ_GetSpecificId);
EXPORT_SYMBOL(MHAL_CMDQ_GetSysCmdqService);
EXPORT_SYMBOL(MHAL_CMDQ_HostAddWaitSlaveIdle);
EXPORT_SYMBOL(MHAL_CMDQ_HostControlSlave);
EXPORT_SYMBOL(MHAL_CMDQ_InitCmdqMmapInfo);
EXPORT_SYMBOL(MHAL_CMDQ_ReleaseId);
EXPORT_SYMBOL(MHAL_CMDQ_ReleaseSysCmdqService);
EXPORT_SYMBOL(MHAL_CMDQ_ReleaseSysCmdqServiceBufferDirectMode);
