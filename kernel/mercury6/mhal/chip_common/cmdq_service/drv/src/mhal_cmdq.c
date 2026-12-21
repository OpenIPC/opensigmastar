#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_cmdq.h"
#include "../inc/drv_cmdq.h"
#include "../../hal/mercury6/inc/hal_cmdq_dbg.h"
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
inline void _MHAL_CMDQ_CheckToReleaseAllBuffer(void);
inline MS_S32 _MHAL_CMDQ_SplitBufferArea(MHAL_CMDQ_AlloBufItem_t *ptBestCfg, MS_U32 u32AlloSz, MS_S32 nCmdqId);
inline MHAL_CMDQ_AlloBufItem_t *_MHAL_CMDQ_GetBufferAreaByIpId(MS_S32 nCmdqId);
MHAL_CMDQ_AlloBufItem_t *_MHAL_CMDQ_GetBestCmdqBuffer(MS_S32 nCmdqId, MS_U32 u32AllocSz);
void _MHAL_CMDQ_InitCmdqBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
inline DrvCcmdqId_e _MHAL_CMDQ_CmdqServiceTransToDrvCmdqId(MS_S32 cmdqId);
inline MS_S32 _MHAL_CMDQ_CmdqServiceAllocBuf(CmdqInterfacePriv_t *pCmdqPriv, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp);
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
MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU);
inline void MHAL_CMDQ_ReleaseSysCmdqService(MS_S32 nCmdqId);
inline void MHAL_CMDQ_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId);
MS_S32 MHAL_CMDQ_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32BufVir, MS_U32 u32BufPhy, MS_U32 u32CmdNum, MS_S32 nSlaveCmdqId);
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
inline MS_U16 MHAL_CMDQ_DatatoLog(MHAL_CMDQ_EventId_e event);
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
inline MS_S32 MHAL_CMDQ_CmdqRegisterIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_CmdqIsrCallBack pIsrCallBack);
MS_S32 MHAL_CMDQ_CmdqDeleteIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 uTimeNs);
MS_S32 MHAL_CMDQ_CmdqPollRegBits_ByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 uTimeNs);
MS_S32 MHAL_CMDQ_CmdqGetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf);
MS_S32 MHAL_CMDQ_SetWeight(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32Weight);

const MHAL_CMDQTriggerEvent_t gstMHALCmd0TrigEvt[16] =
{
    {E_MHAL_CMDQEVE_ISP_TRIG,       0x0001},
    {E_MHAL_CMDQEVE_DUMMY01,        0x0002},
    {E_MHAL_CMDQEVE_SC_TRIG0,       0x0004},
    {E_MHAL_CMDQEVE_SC_TRIG1,       0x0008},
    {E_MHAL_CMDQEVE_DMA_DONE,       0x0010},
    {E_MHAL_CMDQEVE_JPE_TRIG,       0x0020},
    {E_MHAL_CMDQEVE_IVE_CMDQ,       0x0040},
    {E_MHAL_CMDQEVE_DMAGEN_TRIGGER, 0x0080},
    {E_MHAL_CMDQEVE_MHE_TRIG,       0x0100},
    {E_MHAL_CMDQEVE_MFE_TRIG,       0x0200},
    {E_MHAL_CMDQEVE_DUMMY10,        0x0400},
    {E_MHAL_CMDQEVE_DIP_TRIG,       0x0800},
    {E_MHAL_CMDQEVE_DIP_INT1,       0x1000},
    {E_MHAL_CMDQEVE_DIP_CMDQ_INT1,  0x2000},
    {E_MHAL_CMDQEVE_LDC_TRIG,       0x4000},
    {E_MHAL_CMDQEVE_DUMMY15,        0x8000},
};

MHAL_CMDQ_AllocateBufferHead_t gCmdBufferHead;

static unsigned int gCmdqInitDone = 0;

static unsigned int gCmdqDeinitDone = 0;

static unsigned int gCmdqBufferInitDone = 0;

MHAL_CMDQ_INT_ATR_e gCMDQ_Int_Attribute;

MHAL_CMDQ_CmdqInterface_t gCmdqOps[8];

static unsigned int gInitBufMutexDone = 0;

CamOsMutex_t gInitBufMutex;

MS_U8 gMHalRegCmdqFreeDummy_0_7[8] =
{
    0x79, 0x7A, 0x7B, 0x7C, 0x79, 0x7A, 0x7B, 0x7C
};

MS_U8 gMHalRegCmdqFreeDummy[8] =
{
    0x0E, 0x0F, 0x2D, 0x2E, 0x78, 0x78, 0x78, 0x78
};

MS_U8 gMHalRegMB_PEQ_Value[8] =
{
    0x10, 0x11, 0x12, 0x13, 0x30, 0x31, 0x32, 0x33
};

MS_U8 gMHalRegMB_PNEQ_Value[8] =
{
    0x14, 0x15, 0x16, 0x17, 0x34, 0x35, 0x36, 0x37
};

MS_U8 gMHalRegMB_PEQ_Mask[8] =
{
    0x18, 0x19, 0x1A, 0x1B, 0x38, 0x39, 0x3A, 0x3B
};

MS_U8 gMHalRegMB_PNEQ_Mask[8] =
{
    0x1C, 0x1D, 0x1E, 0x1F, 0x3C, 0x3D, 0x3E, 0x3F
};

MS_U8 gMHalRegMB_PEQ_HADR[8] =
{
    0x20, 0x22, 0x24, 0x26, 0x40, 0x42, 0x44, 0x46
};

MS_U8 gMHalRegMB_PEQ_LADR[8] =
{
    0x21, 0x23, 0x25, 0x27, 0x41, 0x43, 0x45, 0x47
};

MS_U8 gMHalRegMB_PNEQ_HADR[8] =
{
    0x28, 0x2A, 0x2C, 0x2E, 0x48, 0x4A, 0x4C, 0x4E
};

MS_U8 gMHalRegMB_PNEQ_LADR[8] =
{
    0x29, 0x2B, 0x2D, 0x2F, 0x49, 0x4B, 0x4D, 0x4F
};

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

inline void _MHAL_CMDQ_CheckToReleaseAllBuffer(void)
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

inline MS_S32 _MHAL_CMDQ_SplitBufferArea(MHAL_CMDQ_AlloBufItem_t *ptBestCfg, MS_U32 u32AlloSz, MS_S32 nCmdqId)
{
    MHAL_CMDQ_AlloBufItem_t *pAllocItem;
    MS_U32 u32RemindSz;

    if (nCmdqId >= MDrvCmdqGetHWNum() || !ptBestCfg)
    {
        CamOsPrintf("%s param error (0x%x-%d)!!\n", __FUNCTION__, (MS_U32)ptBestCfg, nCmdqId);
        return 2;
    }

    if (ptBestCfg->u32CmdqBufSize >= u32AlloSz)
    {
        pAllocItem = CamOsMemCacheAlloc(&gCmdBufferHead.sMemAllocCache);
        if (!pAllocItem)
        {
            CamOsPrintf("%s No kmem_cache (%d)!!\n", __FUNCTION__, nCmdqId);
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

    CamOsPrintf("%s remind buffer(%d) <= alloc sz (%d)!!\n", __FUNCTION__, ptBestCfg->u32CmdqBufSize, u32AlloSz);
    return 1;
}

inline MHAL_CMDQ_AlloBufItem_t *_MHAL_CMDQ_GetBufferAreaByIpId(MS_S32 nCmdqId)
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
        CamOsPrintf("%s CMDQ Buffer not found By ID(%d)!!\n", __FUNCTION__, nCmdqId);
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
    CamOsPrintf("%s CMDQ Buffer not found(%d-%d)!!\n", __FUNCTION__, nCmdqId, u32AllocSz);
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
        CamOsPrintf("%s No kmem_cache!!\n", __FUNCTION__);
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

inline MS_S32 _MHAL_CMDQ_CmdqServiceAllocBuf(CmdqInterfacePriv_t *pCmdqPriv, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp)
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
        CamOsPrintf("%s err!!!(%d)!!\n", __FUNCTION__, pCmdqPriv->CmdqIpId);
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
        CamOsPrintf("%s err not found!!!(%d)!!\n", __FUNCTION__, pCmdqPriv->CmdqIpId);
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
                CamOsPrintf("%s Cmdq pool released but cmdq service still in used\n", __FUNCTION__);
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
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __FUNCTION__, nCmdqId);
        return NULL;
    }

    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __FUNCTION__, nCmdqId);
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
            gCmdqOps[i].MHAL_CMDQ_CmdqRegisterIsrCallBack = MHAL_CMDQ_CmdqRegisterIsrCallBack;
            gCmdqOps[i].MHAL_CMDQ_CmdqDeleteIsrCallBack = MHAL_CMDQ_CmdqDeleteIsrCallBack;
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
        pCmdqPriv = MDrvCmdqInit(nDrvID, 0);

        if (!pCmdqPriv)
        {
            CamOsPrintf("%s (%d) FAIL\n", __FUNCTION__, nCmdqId);
            CamOsMutexUnlock(&gInitBufMutex);
            return NULL;
        }

        pCmdqPriv->bForceRIU = bForceRIU;

        if (!pCmdqBufDesp->u32CmdqBufSize || !pCmdqBufDesp->u32CmdqBufSizeAlign)
        {
            CamOsPrintf("CMDQID(%d) buf sz(%d),alignSz(%d) err\n", nCmdqId, pCmdqBufDesp->u32CmdqBufSize,
                        pCmdqBufDesp->u32CmdqBufSizeAlign);
            MDrvRelesaeCmdqService(pCmdqPriv);
            CamOsMutexUnlock(&gInitBufMutex);
            return NULL;
        }

        if (_MHAL_CMDQ_CmdqServiceAllocBuf(pCmdqPriv, pCmdqBufDesp) < 0)
        {
            CamOsPrintf("%s CmdqServiceAllocBuf fail(%d)\n", __FUNCTION__, nCmdqId);
            MDrvRelesaeCmdqService(pCmdqPriv);
            CamOsMutexUnlock(&gInitBufMutex);
            return NULL;
        }

        MDrvCmdqSetBufInfo(pCmdqPriv);
        gCmdqOps[nCmdqId].pCtx = pCmdqPriv;
    }
    else
    {
        CamOsPrintf("%s double allocate(%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&gInitBufMutex);
        return NULL;
    }

    CamOsMutexUnlock(&gInitBufMutex);
    return &gCmdqOps[nCmdqId];
}

MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU)
{
    int i;
    DrvCcmdqId_e nDrvID;
    CmdqInterfacePriv_t *pCmdqPriv;
    MHAL_CMDQ_Mmap_Info_t tCmdqMmapInfo;

    if (!gCmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __FUNCTION__, nCmdqId);
        return NULL;
    }

    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __FUNCTION__, nCmdqId);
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
        pCmdqPriv = MDrvCmdqInit(nDrvID, 1);

        if (!pCmdqPriv)
        {
            CamOsPrintf("%s (%d) FAIL\n", __FUNCTION__, nCmdqId);
            CamOsMutexUnlock(&gInitBufMutex);
            return NULL;
        }

        gCmdqOps[nCmdqId].pCtx = pCmdqPriv;
    }
    else
    {
        CamOsPrintf("%s double allocate(%d)\n", __FUNCTION__, nCmdqId);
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
        CamOsPrintf("%s priv data error(%d)\n", __FUNCTION__, nCmdqId);
        return;
    }

    CamOsMutexLock(&gInitBufMutex);
    nDrvID = _MHAL_CMDQ_CmdqServiceTransToDrvCmdqId(nCmdqId);
    pCmdqPriv = MDrvGetCmdqPrivateDataByCmdqId(nDrvID);

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s get priv data fail(%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&gInitBufMutex);
        return;
    }

    _MHAL_CMDQ_CmdqServiceReleaseBuf(pCmdqPriv);
    MDrvRelesaeCmdqService(pCmdqPriv);
    gCmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&gInitBufMutex);
}

inline void MHAL_CMDQ_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId)
{
    CmdqInterfacePriv_t *pCmdqPriv;
    DrvCcmdqId_e nDrvID;

    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s priv data error(%d)\n", __FUNCTION__, nCmdqId);
        return;
    }

    CamOsMutexLock(&gInitBufMutex);
    nDrvID = _MHAL_CMDQ_CmdqServiceTransToDrvCmdqId(nCmdqId);
    pCmdqPriv = MDrvGetCmdqPrivateDataByCmdqId(nDrvID);

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s get priv data fail(%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&gInitBufMutex);
        return;
    }

    MDrvRelesaeCmdqService(pCmdqPriv);
    gCmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&gInitBufMutex);
}

MS_S32 MHAL_CMDQ_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32BufVir, MS_U32 u32BufPhy, MS_U32 u32CmdNum, MS_S32 nSlaveCmdqId)
{
    if (MDrvCmdqHostControlSlave(pCmdinf->pCtx, u32BufVir, u32BufPhy, u32CmdNum, nSlaveCmdqId) < 0)
        return -1;

    return 0;
}

MS_S32 MHAL_CMDQ_HostAddWaitSlaveIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_S32 nSlaveCmdqId)
{
    if (MDrvCmdqHostAddWaitSlaveIdle(pCmdinf->pCtx, nSlaveCmdqId) < 0)
        return -1;

    return 0;
}

MHAL_CMDQ_EarlyRunStatus_e MHAL_CMDQ_GetEarlyRunStatus(MS_S32 nCmdqId)
{
    if (MDrvCmdqEarlyRunIsIdle(nCmdqId))
        return E_CMDQ_EARLYRUN_DONE;

    return E_CMDQ_EARLYRUN_BUSY;
}

inline MS_S32 MHAL_CMDQ_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s CMD%d not support\n", __FUNCTION__, nCmdqId);
        return -1;
    }

    return MDrvCmdqDirectModeEarlyRun(nCmdqId, pCmdqMmapInfo->u32CmdqMmapPhyAddr, pCmdqMmapInfo->u32CmdqMmapSize);
}

inline MS_S32 MHAL_CMDQ_DirectModeEarlyRunStop(MS_S32 nCmdqId)
{
    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s CMD%d not support\n", __FUNCTION__, nCmdqId);
        return -1;
    }

    MDrvCmdqDirectModeEarlyRunStop(nCmdqId);

    return 0;
}

inline MS_S32 MHAL_CMDQ_DirectModeByteModeCmd(MS_S32 nCmdqId, MHAL_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf)
{
    if (nCmdqId >= MDrvCmdqGetHWNum())
    {
        CamOsPrintf("%s CMD%d not support\n", __FUNCTION__, nCmdqId);
        return -1;
    }

    if (eByteSel == E_CMDQ_BYTE_SEL_HBYTE)
    {
        CamOsPrintf("%s byte mode %d not support\n", __FUNCTION__, eByteSel);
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

inline MS_U16 MHAL_CMDQ_DatatoLog(MHAL_CMDQ_EventId_e event)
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

    if (MHAL_CMDQ_GetCmdqHWNumber() == 8)
    {
        if (pPrivData->CmdqIpId < 4)
        {
            if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ0_REG_BASE + gMHalRegCmdqFreeDummy_0_7[pPrivData->CmdqIpId] * 2, u16Data) < 0)
                return -1;
        }
        else
        {
            if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ4_REG_BASE + gMHalRegCmdqFreeDummy_0_7[pPrivData->CmdqIpId] * 2, u16Data) < 0)
                return -1;
        }
    }
    else
    {
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ0_REG_BASE + gMHalRegCmdqFreeDummy[pPrivData->CmdqIpId] * 2, u16Data) < 0)
            return -1;
    }

    if (MDrvCmdqPollEqCommandMask(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask, bPollEq ? true : false) < 0)
        return -1;

    return 0;
}

MS_S32 MHAL_CMDQ_CmdqAddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent)
{
    u16 u16Data;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    u16Data = MHAL_CMDQ_DatatoLog(eEvent);
    if (MHAL_CMDQ_GetCmdqHWNumber() == 8)
    {
        if (pPrivData->CmdqIpId < 4)
        {
            if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ0_REG_BASE + gMHalRegCmdqFreeDummy_0_7[pPrivData->CmdqIpId] * 2, u16Data) < 0)
                return -1;
        }
        else
        {
            if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ4_REG_BASE + gMHalRegCmdqFreeDummy_0_7[pPrivData->CmdqIpId] * 2, u16Data) < 0)
                return -1;
        }
    }
    else
    {
        if (MDrvCmdqWriteCommand(pCmdinf->pCtx, MHAL_CMDQ0_REG_BASE + gMHalRegCmdqFreeDummy[pPrivData->CmdqIpId] * 2, u16Data) < 0)
            return -1;
    }

    if (MDrvCmdqWaitCommand(pCmdinf->pCtx, eEvent) < 0)
        return -1;

    return 0;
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
    *bIdleVal = MDrvCmdqIsIdle(pCmdinf->pCtx);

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

inline MS_S32 MHAL_CMDQ_CmdqRegisterIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_CmdqIsrCallBack pIsrCallBack)
{
    CmdqInterfacePriv_t *pCmdqHWPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqHWPriv->bUsed)
    {
        CamOsPrintf("%s CMDQ Uninitialized\n", __FUNCTION__);
        return -1;
    }

    pCmdqHWPriv->pCmdqIsrCallBack = pIsrCallBack;

    return 0;
}

MS_S32 MHAL_CMDQ_CmdqDeleteIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqHWPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pCmdqHWPriv->bUsed)
    {
        pCmdqHWPriv->pCmdqIsrCallBack = NULL;
    }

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
EXPORT_SYMBOL(MHAL_CMDQ_HostAddWaitSlaveIdle);
EXPORT_SYMBOL(MHAL_CMDQ_HostControlSlave);
EXPORT_SYMBOL(MHAL_CMDQ_InitCmdqMmapInfo);
EXPORT_SYMBOL(MHAL_CMDQ_ReleaseId);
EXPORT_SYMBOL(MHAL_CMDQ_ReleaseSysCmdqService);
EXPORT_SYMBOL(MHAL_CMDQ_ReleaseSysCmdqServiceBufferDirectMode);
