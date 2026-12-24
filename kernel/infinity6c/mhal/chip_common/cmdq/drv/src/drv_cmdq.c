#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../../hal/infinity6c/inc/hal_cmdq_dbg.h"
#include "../pub/mhal_cmdq.h"
#include "../inc/drv_cmdq.h"
#include "../../hal/infinity6c/inc/hal_cmdq.h"
#include "../inc/drvcmdq_stat.h"
#include "../inc/linux/drv_cmdq_irq.h"

#define CMDQ_DBG_LVL_CMD       0x1
#define CMDQ_DBG_LVL_BUF       0x2
#define CMDQ_DBG_LVL_IRQ       0x4

#define CMDQ_NUMBER_MAX        12
#define CMDQ_FREE_ID_MAX       8
#define CMDQ_IP_PER_GROUP      4
#define CMDQ_MEMSCRIPT_MAX     32
#define CMDQ_DEV_NAME_LEN      12

#define CMDQ_RIU_BASE          0xFD000000
#define CMDQ_DEFAULT_MCU_CLK   432
#define CMDQ_IRQ_ERR_MASK      0x1700
#define CMDQ_IRQ_RUN_CMD_MASK  0x00F0
#define CMDQ_DIRECT_MODE       1
#define CMDQ_RING_BUFFER_MODE  4
#define CMDQ_EARLY_RUN_DONE    0xA55A
#define CMDQ_EARLY_RUN_RETRY   10000
#define CMDQ_BUF_WAIT_CNT      150
#define CMDQ_BUF_WAIT_MS       10
#define CMDQ_RESERVE_NUM       4
#define CMDQ_MAX_COUNT         0xFFFFF
#define CMDQ_MAX_BASE          0xFF
#define CMDQ_MAX_TIMEOUT_NS    2475000000UL
#define CMDQ_CACHE_LINE        64

#define CMDQ_CMD_NULL          0x00
#define CMDQ_CMD_WRITE         0x10
#define CMDQ_CMD_WRITE_INT     0x11
#define CMDQ_CMD_WAIT          0x20
#define CMDQ_CMD_POLLEQ        0x30
#define CMDQ_CMD_POLLNEQ       0xB0

#define CMDQ_RIU_REG16(base, reg) (((volatile u16 *)(base))[(reg)])

#define CMDQ_DBG(lvl, fmt, args...)    \
    do                                 \
    {                                  \
        if (g_cmdqDbgLvl & (lvl))      \
        {                              \
            CamOsPrintf(fmt, ##args);  \
        }                              \
    } while (0)

inline bool MdrvCmdqDcacheFlush(void *pAddrVirt, u32 tSize);
inline CmdqInterfacePriv_t *MdrvGetCmdqPrivData(u32 nDrvIpId, drvCcmdqId_e eCmdId);
CmdqInterfacePriv_t *MdrvGetCmdqMemScriptPrivData(u32 u32MemScriptIndex);
s32 MdrvReleaseCmdqMemScriptPrivData(void *pPriv);
void MdrvDeInitCmdqPrivData(CmdqInterfacePriv_t *pPrivData);
void MdrvInitCmdqPrivData(void);
int MDrvCmdqNumUsed(void);
inline s32 MDrvCmdqSetBuffer(drvCmdqIPSupport_e eIpNum, u32 StartAddr, u32 EndAddr);
inline void *MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, ss_miu_addr_t PhyBufAddr);
static inline u32 _MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum);
s32 MdrvCmdCalcuTimeoutVlaue(u32 nTimens, u32 *pTimeBase, u32 *pTimeCount);
s32 MDrvCmdqInsertOneCommand(void *pPriv, u32 high_32, u32 low_32);
s32 MDrvCmdqInsertOneWriteCommand(void *pPriv, u32 reg_addr, u16 value, u16 write_mask);
s32 MdrvCmdqGetFreeId(s32 nCmdqId);
MS_S32 MdrvCmdqGetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp);
void MdrvCmdqReleaseId(s32 nCmdqId);
DRVCMDQ_RESULT MDrvCMDQSetTimerRatio(drvCmdqIPSupport_e eIpNum, u32 time, u32 ratio);
void MDrvCmdqSetBufInfo(CmdqInterfacePriv_t *pPrivData);
CmdqInterfacePriv_t *MDrvGetCmdqPrivateDataByCmdqId(drvCcmdqId_e eCmdId);
void MDrvRelesaeCmdqService(CmdqInterfacePriv_t *pPrivData);
int MDrvRelesaeTrigBus(void *pPriv);
void MDrvCmdqStatusIsr(u32 eIntNum, void *dev_id);
CmdqInterfacePriv_t *MDrvCmdqInit(drvCcmdqId_e eCmdId, int nMode);
u32 MDrvCmdqGetCurrentCmdqNumber(void *pPriv);
u32 MDrvCmdqGetAvailCmdqNumber(void *pPriv);
inline u32 MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum);
inline s32 MDrvCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask);
u32 MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size);
s32 MDrvCmdqWriteCommand(void *pPriv, u32 reg_addr, u16 value);
u32 MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, u16 u16Size);
void MDrvCmdqAnalysisCrashCommand(void *pPriv, u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit, u32 command_15_0_bit, bool dump_mode);
void MDrvCmdqPrintfCrashCommand(void *pPriv);
inline s32 MDrvCmdqPollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq);
s32 MDrvCmdqPollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq, u32 nTimeNs);
s32 MDrvCmdqWaitCommand(void *pPriv, u8 nTrigEvnt);
s32 MDrvCmdqDummyCommand(void *pPriv);
s32 MDrvCmdqKickOfftCommand(void *pPriv);
s32 MDrvMemCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask);
s32 MDrvCmdqCmdDelay(void *pPriv, u32 nTimens);
s32 MDrvCmdqSetTimeout(void *pPriv, u32 nTimeNs);
bool MDrvCmdqIsIdle(void *pPriv);
u16 MDrvCmdqReadIrqStatus(void *pPriv);
s32 MDrvCmdqResetEngine(void *pPriv);
void MDrvCmdqResetAll(void);
void MDrvCmdqGetBankAddr(void *pPriv, u32 *pu32BankAddr);
void MDrvCmdqSetMcuClk(u32 u32McuClk);
s32 MDrvAbortCmdqCommand(void *pPriv);
s32 MDrvCmdqWriteDummyRegister(void *pPriv, u16 nValue);
u32 MDrvGetDummyRegisterRiuAddr(void *pPriv);
inline u16 MDrvCmdqReadDummyRegister(void *pPriv);
void MDrvCmdDbgWriteDummy(void *pPriv, u32 value);
u32 MDrvCmdDbgReadDummy(void *pPriv);
void MDrvCmdDbgPause(drvCmdqIPSupport_e eIpNum);
void MDrvCmdDbgContinue(drvCmdqIPSupport_e eIpNum);
void MDrvCmdqDumpContext(void);
void MDrvCmdqDumpIrqErr(u16 id, u16 nIrqStatus);
inline int MDrvCmdqGetHWNum(void);
u32 MDrvCmdqGetAppEventDummyRegAddr(void *pPriv);
u32 MDrvCmdqGetSWDummyRegAddr(void *pPriv);
u16 MDrvCmdqEarlyRunIsIdle(drvCcmdqId_e eCmdId);
s32 MDrvCmdqDirectModeEarlyRun(drvCcmdqId_e eCmdId, ss_miu_addr_t u32CmdqBufPhyAddr, unsigned long u32CmdqBufSize);
s32 MDrvCmdqDirectModeEarlyRunStop(drvCcmdqId_e eCmdId);
s32 MDrvCmdqAddByteModeCmd(drvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf);
s32 MDrvCmdqHostControlSlave(void *pPriv, void *buf_vir, ss_miu_addr_t buf_miu, u32 cmd_num, s32 slave_id);
s32 MDrvCmdqHostAddWaitSlaveIdle(void *pPriv, s32 slave_id);
void MDrvCmdqPrintfTrigEvent(void);
int MDrvCmdqGetDyTrigEventUsedNum(int group);
void MDrvCmdqAllInit(void);
void MDrvCmdqAllDeInit(void);
void MDrvCmdqMainInit(void);
void MDrvCmdqMainDeInit(void);
s32 MDrvCmdqEnableRunCmdInt(void *pPriv, bool bEn);
s32 MDrvCmdqWriteCommandMaskWithInt(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, u8 nIntSel);

unsigned int g_u32McuClk = 0;

u32 g_cmdqDbgLvl = 0;

static unsigned int g_pollTimeOut = 0xFF;
static unsigned int g_pollTimeRatio = 2;

CmdqInterfacePriv_t g_drvCmdPriv[CMDQ_NUMBER_MAX];
CmdqInterfacePriv_t g_drvCmdMemScriptPriv[CMDQ_MEMSCRIPT_MAX];

static unsigned int g_cmdqEarlyRunId = 0;

unsigned int g_cmdqFreeIdList = 0;

static unsigned int g_IsInitCmdqHalMutex = 0;
static CamOsMutex_t g_tCmdqHalMutex;
static CamOsMutex_t g_tCmdqDyTrigEvtMutex;

CmdqPollTimeRegInfo_t g_drvCmdqPollTimeReg[CMDQ_NUMBER_MAX];

inline bool MdrvCmdqDcacheFlush(void *pAddrVirt, u32 tSize)
{
    CamOsMemFlush(pAddrVirt, tSize);
    return true;
}

inline CmdqInterfacePriv_t *MdrvGetCmdqPrivData(u32 nDrvIpId, drvCcmdqId_e eCmdId)
{
    int i;

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (g_drvCmdPriv[i].bUsed && g_drvCmdPriv[i].CmdqIpId == eCmdId)
        {
            CamOsPrintf("%s private data have allocated(%d)\n", __FUNCTION__, eCmdId);
            return NULL;
        }
    }

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (!g_drvCmdPriv[i].bUsed && g_drvCmdPriv[i].nCmdqDrvIpId == nDrvIpId)
        {
            g_drvCmdPriv[i].bUsed = true;
            g_drvCmdPriv[i].CmdqIpId = eCmdId;
            g_drvCmdPriv[i].pCmdqIsrCallBack = NULL;
            g_drvCmdPriv[i].pCmdqIsrRunCmdCallBack = NULL;
            g_drvCmdPriv[i].pRunCmdIsrCbData = NULL;
            CamOsMutexInit(&g_drvCmdPriv[i].tCmdqMutex);
            return &g_drvCmdPriv[i];
        }
    }
    return NULL;
}

CmdqInterfacePriv_t *MdrvGetCmdqMemScriptPrivData(u32 u32MemScriptIndex)
{
    if (g_drvCmdMemScriptPriv[u32MemScriptIndex].bUsed)
    {
        CamOsPrintf("%s private data have allocated(%d)\n", __FUNCTION__, u32MemScriptIndex);
        return NULL;
    }
    g_drvCmdMemScriptPriv[u32MemScriptIndex].bUsed = true;
    CamOsMutexInit(&g_drvCmdMemScriptPriv[u32MemScriptIndex].tCmdqMutex);
    return &g_drvCmdMemScriptPriv[u32MemScriptIndex];
}

s32 MdrvReleaseCmdqMemScriptPrivData(void *pPriv)
{
    CmdqInterfacePriv_t *ptCmdMemScriptPriv = (CmdqInterfacePriv_t *)pPriv;

    if (ptCmdMemScriptPriv->bUsed == true)
    {
        CamOsMutexDestroy(&ptCmdMemScriptPriv->tCmdqMutex);
        ptCmdMemScriptPriv->bUsed = false;
    }
    return 0;
}

void MdrvDeInitCmdqPrivData(CmdqInterfacePriv_t *pPrivData)
{
    HalCmdqSetIsrMsk(pPrivData->nCmdqDrvIpId, 0xFFFF);
    HalCmdqSetIsrMsk2(pPrivData->nCmdqDrvIpId, 0xFFFF);
    pPrivData->bUsed = false;
    pPrivData->bFirstFireDone = false;
    if (pPrivData->nCmdqIsIrqReq)
    {
        CamOsPrintf("CMDQ - IRQ Free %d \r\n", pPrivData->nCmdqDrvIpId);
        CamOsIrqFree(pPrivData->nCmdqIrq, pPrivData);
        pPrivData->nCmdqIsIrqReq = false;
    }
    HalCmdqStop(pPrivData->nCmdqDrvIpId);
    CamOsMutexDestroy(&pPrivData->tCmdqMutex);
    DrvCmdqStatClear(pPrivData->nCmdqDrvIpId);
}

void MdrvInitCmdqPrivData(void)
{
    int i;

    memset(g_drvCmdPriv, 0, sizeof(g_drvCmdPriv));
    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        g_drvCmdPriv[i].bUsed = false;
        g_drvCmdPriv[i].bFirstFireDone = false;
        g_drvCmdPriv[i].nCmdMode = CMDQ_RING_BUFFER_MODE;
        g_drvCmdPriv[i].nCmdqRiuBase = CMDQ_RIU_BASE;
        g_drvCmdPriv[i].nCmdqDrvIpId = i;
        g_drvCmdPriv[i].nCmdqIsIrqReq = false;
    }

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        g_drvCmdqPollTimeReg[i].nCmdqCtlReg = HalCmdqGetCmdqRiuAddr(i);
        g_drvCmdqPollTimeReg[i].nDummyReg = HalCmdqGetDummy2RegisterRiuAddr(i);
        g_drvCmdqPollTimeReg[i].nInitDone = 0;
        CMDQ_DBG(CMDQ_DBG_LVL_CMD, "cmd%d add:0x%08x dum:0x%08x\n", i, g_drvCmdqPollTimeReg[i].nCmdqCtlReg,
                 g_drvCmdqPollTimeReg[i].nDummyReg);
    }
}

int MDrvCmdqNumUsed(void)
{
    int i;
    int cnt = 0;

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (g_drvCmdPriv[i].bUsed)
        {
            cnt++;
        }
    }
    return cnt;
}

inline s32 MDrvCmdqSetBuffer(drvCmdqIPSupport_e eIpNum, u32 StartAddr, u32 EndAddr)
{
    if (eIpNum >= CMDQ_NUMBER_MAX)
    {
        CamOsPrintf("%s IPid is ill(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }
    HalCmdqSetStartPointer(eIpNum, StartAddr);
    HalCmdqSetEndPointer(eIpNum, EndAddr);
    HalCmdqWritePointer(eIpNum, StartAddr);
    HalCmdqReset(eIpNum);
    CMDQ_DBG(CMDQ_DBG_LVL_CMD, "set cmd%d buffer from 0x%08x to 0x%08x\n", eIpNum, StartAddr, EndAddr);
    return 0;
}

inline void *MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, ss_miu_addr_t PhyBufAddr)
{
    ss_miu_addr_t nOffSetSize;
    void *pVirAddr;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv data error\n", __FUNCTION__);
        return NULL;
    }
    if (PhyBufAddr < pPrivData->tCmdqBuf.BufPhy)
    {
        CamOsPrintf("%s phy addr is ill(0x%08llx-0x%08llx)\n", __FUNCTION__, PhyBufAddr, pPrivData->tCmdqBuf.BufPhy);
        return NULL;
    }
    nOffSetSize = PhyBufAddr - pPrivData->tCmdqBuf.BufPhy;
    pVirAddr = (void *)((uintptr_t)pPrivData->tCmdqBuf.BufVir + (uintptr_t)nOffSetSize);
    return pVirAddr;
}

static inline u32 _MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum)
{
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRetVal;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return nCmdqNum;
    }

    s = pPrivData->tCmdqInfo.pBufStart;
    e = pPrivData->tCmdqInfo.pBufEnd;
    w = pPrivData->tCmdqInfo.pBufWrite;
    if (pPrivData->bFirstFireDone)
    {
        pPrivData->tCmdqInfo.pBufReadHw = HalCmdqReadPointer(pPrivData->nCmdqDrvIpId);
        r = pPrivData->tCmdqInfo.pBufReadHw << 4;
        CMDQ_DBG(CMDQ_DBG_LVL_CMD, "%s ReadHw=0x%08llx\n", __FUNCTION__, r);
    }
    else
    {
        r = s;
    }

    if (nCmdqNum & 0x1)
    {
        nCmdqNum++;
    }

    if (r > e || r < s)
    {
        CamOsPrintf("[CMDQ]check buf rdptr out of buffer range.(0x%llx-0x%llx-0x%llx-0x%llx)\n", s, e, w, r);
        return 0;
    }
    if (pPrivData->nCmdMode != CMDQ_RING_BUFFER_MODE)
    {
        CamOsPrintf("We only support RING_BUFFER_MODE ONLY!\n");
        return 0;
    }

    if (w == r)
    {
        nRetVal = pPrivData->tCmdqInfo.nTotalCmdCount;
        return (nRetVal < nCmdqNum) ? 0 : nRetVal;
    }
    else if (w < r)
    {
        nRetVal = (r - w) >> 3;
        return (((r - w) >> 3) < nCmdqNum) ? 0 : nRetVal;
    }
    else if (w > r)
    {
        nRetVal = ((e - (s + w) + r) >> 3) + 1;
        return ((((e - (s + w) + r) >> 3) + 1) < nCmdqNum) ? 0 : nRetVal;
    }
    CamOsPrintf("Internal cmdq error(0x%08x-0x%08x)!\n", w, r);
    return 0;
}

s32 MdrvCmdCalcuTimeoutVlaue(u32 nTimens, u32 *pTimeBase, u32 *pTimeCount)
{
    u32 i;
    u32 min;
    u32 bfound;
    u32 nTotalNs;
    u32 nTempTimeDist;
    u32 nTempTimeCount;
    u32 nBestTimeCount;
    u32 nBestTimeBase;

    nTimens = nTimens / 4;
    nTotalNs = g_u32McuClk * (nTimens / 1000) + (g_u32McuClk * (nTimens % 1000)) / 1000;

    if (nTotalNs == 0)
    {
        nBestTimeBase = 1;
        nBestTimeCount = 1;
    }
    else if (nTotalNs <= CMDQ_MAX_COUNT)
    {
        nBestTimeBase = 1;
        nBestTimeCount = nTotalNs;
    }
    else
    {
        min = 0xFFFFFFFF;
        bfound = 0;
        nBestTimeCount = CMDQ_MAX_COUNT;
        nBestTimeBase = CMDQ_MAX_BASE;
        for (i = 1; i <= CMDQ_MAX_BASE; i++)
        {
            nTempTimeCount = nTotalNs / i;
            if (nTempTimeCount <= CMDQ_MAX_COUNT)
            {
                nTempTimeDist = nTotalNs % i;
                if (i * nTempTimeCount >= nTotalNs)
                {
                    nTempTimeDist = i * nTempTimeCount - nTotalNs;
                }
                if (nTempTimeDist < min)
                {
                    bfound = 1;
                    min = nTempTimeDist;
                    nBestTimeBase = i;
                    nBestTimeCount = nTempTimeCount;
                }
            }
        }
        if (!bfound)
        {
            nBestTimeCount = CMDQ_MAX_COUNT;
            nBestTimeBase = CMDQ_MAX_BASE;
            CamOsPrintf("[CMDQ]<CalcuTimeoutVlaue>Warn! Check limitation of max timeout %dmhz\n",
                        (CMDQ_MAX_COUNT * CMDQ_MAX_BASE) / g_u32McuClk / 1000);
        }
    }

    *pTimeCount = nBestTimeCount;
    *pTimeBase = nBestTimeBase;
    return 0;
}

s32 MDrvCmdqInsertOneCommand(void *pPriv, u32 high_32, u32 low_32)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 *pVirBufwrite;
    DrvCmdqStatCmdType_e eCmdType;

    CMDQ_DBG(CMDQ_DBG_LVL_CMD, " cmdq(%d) -> 0x%04x 0x%04x \n", pPrivData->CmdqIpId, high_32, low_32);

    pVirBufwrite = (u32 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufWrite);
    pVirBufwrite[0] = low_32;
    pVirBufwrite[1] = high_32;

    pPrivData->tCmdqInfo.pBufWrite += 8;
    if (pPrivData->tCmdqInfo.bIncreaseCount)
    {
        pPrivData->tCmdqInfo.nCurCmdCount++;
    }

    if (pPrivData->tCmdqInfo.pBufWrite >= pPrivData->tCmdqInfo.pBufEnd + 0x10)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_BUF, " cmdq write >= cmdq end(0x%08llx-0x%08llx)\n", pPrivData->tCmdqInfo.pBufWrite,
                 pPrivData->tCmdqInfo.pBufEnd);
        pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    }

    switch (high_32 >> 24)
    {
        case CMDQ_CMD_NULL:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_NULL;
            break;
        case CMDQ_CMD_WRITE:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_WRITE;
            break;
        case CMDQ_CMD_WAIT:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_WAIT;
            break;
        case CMDQ_CMD_POLLEQ:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_POLLEQ;
            break;
        case CMDQ_CMD_POLLNEQ:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_POLLNEQ;
            break;
        default:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_INVALID;
            break;
    }
    DrvCmdqStatCmdCountIncrease(pPrivData->nCmdqDrvIpId, eCmdType, 1);
    return 0;
}

s32 MDrvCmdqInsertOneWriteCommand(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 h32;
    u32 l32;
    u16 nWMask;

    nWMask = ~write_mask;
    h32 = (CMDQ_CMD_WRITE << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    return MDrvCmdqInsertOneCommand(pPriv, h32, l32);
}

s32 MdrvCmdqGetFreeId(s32 nCmdqId)
{
    int i;

    if (!g_IsInitCmdqHalMutex)
    {
        CamOsPrintf("[CMDQ] ERROR ! g_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return -1;
    }

    CamOsMutexLock(&g_tCmdqHalMutex);
    if (nCmdqId < 0)
    {
        for (i = 0; i < CMDQ_FREE_ID_MAX; i++)
        {
            if (!(g_cmdqFreeIdList & (1 << i)))
            {
                g_cmdqFreeIdList |= (1 << i);
                CamOsMutexUnlock(&g_tCmdqHalMutex);
                return i;
            }
        }
    }
    else if (nCmdqId < CMDQ_FREE_ID_MAX)
    {
        if (!(g_cmdqFreeIdList & (1 << nCmdqId)))
        {
            g_cmdqFreeIdList |= (1 << nCmdqId);
            CamOsMutexUnlock(&g_tCmdqHalMutex);
            return nCmdqId;
        }
    }
    CamOsMutexUnlock(&g_tCmdqHalMutex);
    return -1;
}

MS_S32 MdrvCmdqGetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp)
{
    s32 i;
    s32 nGroup;

    if (!g_IsInitCmdqHalMutex)
    {
        CamOsPrintf("[CMDQ] ERROR ! g_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return -1;
    }
    if (bridgeIp < E_MHAL_CMDQ_MIPI_TX_CSI || bridgeIp >= E_MHAL_CMDQ_BRIDGE_IP_MAX)
    {
        return -1;
    }
    nGroup = HalCmdqGetBridgeGroup(bridgeIp);
    if (nGroup < 2)
    {
        return -1;
    }

    CamOsMutexLock(&g_tCmdqHalMutex);
    for (i = nGroup * CMDQ_IP_PER_GROUP; i < (nGroup + 1) * CMDQ_IP_PER_GROUP; i++)
    {
        if (!(g_cmdqFreeIdList & (1 << i)))
        {
            g_cmdqFreeIdList |= (1 << i);
            CamOsMutexUnlock(&g_tCmdqHalMutex);
            return i;
        }
    }
    CamOsMutexUnlock(&g_tCmdqHalMutex);
    return -1;
}

void MdrvCmdqReleaseId(s32 nCmdqId)
{
    if (!g_IsInitCmdqHalMutex)
    {
        CamOsPrintf("[CMDQ] ERROR ! g_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return;
    }
    CamOsMutexLock(&g_tCmdqHalMutex);
    if (nCmdqId < CMDQ_NUMBER_MAX)
    {
        g_cmdqFreeIdList &= ~(1 << nCmdqId);
    }
    CamOsMutexUnlock(&g_tCmdqHalMutex);
}

DRVCMDQ_RESULT MDrvCMDQSetTimerRatio(drvCmdqIPSupport_e eIpNum, u32 time, u32 ratio)
{
    HalCmdqSetTimer(eIpNum, time);
    HalCmdqSetRatio(eIpNum, ratio);
    return 0;
}

void MDrvCmdqSetBufInfo(CmdqInterfacePriv_t *pPrivData)
{
    u32 nStartAddr;
    u32 nEndaddr;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv data error\n", __FUNCTION__);
        return;
    }
    if (pPrivData->tCmdqBuf.nBufSize == 0)
    {
        CamOsPrintf("%s priv CMDQ buffer empty\n", __FUNCTION__);
        return;
    }

    pPrivData->tCmdqInfo.pBufStart = pPrivData->tCmdqBuf.BufPhy;
    pPrivData->tCmdqInfo.pBufEnd = pPrivData->tCmdqBuf.BufPhy - 0x10 + pPrivData->tCmdqBuf.nBufSize;
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqBuf.BufPhy;
    pPrivData->tCmdqInfo.pBufReadHw = 0;
    pPrivData->tCmdqInfo.pBufFireWriteHw = 0;
    pPrivData->tCmdqInfo.nTotalCmdCount =
        (pPrivData->tCmdqInfo.pBufEnd - pPrivData->tCmdqInfo.pBufStart + 0x10) >> 3;
    pPrivData->tCmdqInfo.bIncreaseCount = true;

    nStartAddr = pPrivData->tCmdqInfo.pBufStart >> 4;
    nEndaddr = pPrivData->tCmdqInfo.pBufEnd >> 4;
    MDrvCmdqSetBuffer(pPrivData->nCmdqDrvIpId, nStartAddr, nEndaddr);
}

CmdqInterfacePriv_t *MDrvGetCmdqPrivateDataByCmdqId(drvCcmdqId_e eCmdId)
{
    int i;
    u32 nDrvIpId = eCmdId;

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (g_drvCmdPriv[i].bUsed && g_drvCmdPriv[i].nCmdqDrvIpId == nDrvIpId)
        {
            return &g_drvCmdPriv[i];
        }
    }
    return NULL;
}

void MDrvRelesaeCmdqService(CmdqInterfacePriv_t *pPrivData)
{
    MdrvDeInitCmdqPrivData(pPrivData);
}

int MDrvRelesaeTrigBus(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    if (HalCmdqReleaseTrigBus(pPrivData->nCmdqDrvIpId))
    {
        CamOsPrintf("%s ReleaseTrigBus fail ! nCmdqId=%d\n", __FUNCTION__, pPrivData->nCmdqDrvIpId);
        CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

void MDrvCmdqStatusIsr(u32 eIntNum, void *dev_id)
{
    u32 u32IrqFlag;
    CamOsTimespec_t tRes;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)dev_id;

    if (!pPrivData)
    {
        CamOsPrintf("%s cmdq IRQ(%d) Unknow PrivData\n", __FUNCTION__, eIntNum);
        return;
    }

    u32IrqFlag = HalCmdqReadFinalIrqStatus(pPrivData->nCmdqDrvIpId);
    HalCmdqClearIrqByFlag(pPrivData->nCmdqDrvIpId, u32IrqFlag);
    CamOsGetTimeOfDay(&tRes);
    CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "[CMDQ]cmdq%d irq(%d) status(0x%x) time(%u-%u)\n", pPrivData->CmdqIpId,
             pPrivData->nCmdqIrq, u32IrqFlag, tRes.nSec, tRes.nNanoSec);

    if ((u32IrqFlag & CMDQ_IRQ_RUN_CMD_MASK) && pPrivData->pCmdqIsrRunCmdCallBack)
    {
        if (u32IrqFlag & 0x10)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->nCmdqDrvIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL0,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x20)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->nCmdqDrvIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL1,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x40)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->nCmdqDrvIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL2,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x80)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->nCmdqDrvIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL3,
                                              pPrivData->pRunCmdIsrCbData);
        }
    }

    if (u32IrqFlag & CMDQ_IRQ_ERR_MASK)
    {
        ss_miu_addr_t s;
        ss_miu_addr_t e;
        ss_miu_addr_t r;
        ss_miu_addr_t w;
        u32 pointerFifo;

        if (pPrivData->pCmdqIsrCallBack)
        {
            pPrivData->pCmdqIsrCallBack(pPrivData->nCmdqDrvIpId, pPrivData->pIsrCbData);
        }
        MDrvCmdqDumpIrqErr(pPrivData->CmdqIpId, u32IrqFlag);
        MDrvCmdqPrintfCrashCommand(pPrivData);

        s = pPrivData->tCmdqInfo.pBufStart;
        e = pPrivData->tCmdqInfo.pBufEnd;
        w = pPrivData->tCmdqInfo.pBufWrite;
        r = (ss_miu_addr_t)HalCmdqReadPointer(pPrivData->CmdqIpId) << 4;
        pointerFifo = HalCmdqBuffReadPointer(pPrivData->CmdqIpId);
        CamOsPrintf("[CMDQ]dram(s, e, w, r)=(0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx) sram(w,r)=(%03d,%03d)\n", s, e, w,
                    r, pointerFifo & 0x7F, (pointerFifo >> 16) & 0x7F);
    }
}

char g_aCmdqDevName[CMDQ_NUMBER_MAX + 1][CMDQ_DEV_NAME_LEN];
char g_aDummyDevName[CMDQ_NUMBER_MAX + 1][CMDQ_DEV_NAME_LEN];
CmdqInterfacePriv_t *MDrvCmdqInit(drvCcmdqId_e eCmdId, int nMode)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 nDrvIpId = eCmdId;
    u32 nIrqNum;
    u32 nReadyRetry;
    u16 nDummyRegValue;
    u32 nClearIrqStatus = CMDQ_IRQ_ERR_MASK;

    if (MDrvCmdqNumUsed() == 0)
    {
        int i;

        MdrvInitCmdqPrivData();
        for (i = 0; i < CMDQ_NUMBER_MAX; i++)
        {
            HalCmdqSetBank(i, CMDQ_RIU_BASE);
            HalCmdqClearIrqByFlag(i, nClearIrqStatus);
            HalCmdqSetIsrMsk(i, 0xFFFF);
            HalCmdqSetIsrMsk2(i, 0xFFFF);
        }
        HalCmdqSetEngineNumber(CMDQ_NUMBER_MAX);
    }

    g_drvCmdPriv[nDrvIpId].nCmdMode = (nMode == 0) ? CMDQ_RING_BUFFER_MODE : CMDQ_DIRECT_MODE;

    g_u32McuClk = DrvCmdqGetClk(nDrvIpId);
    if (g_u32McuClk == 0)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d-%d)\n", __FUNCTION__, eCmdId, nDrvIpId);
        g_u32McuClk = CMDQ_DEFAULT_MCU_CLK;
    }
    CMDQ_DBG(CMDQ_DBG_LVL_CMD, "%s cmdq%d get clk=%d \n", __FUNCTION__, eCmdId, g_u32McuClk);

    pPrivData = MdrvGetCmdqPrivData(nDrvIpId, eCmdId);
    if (!pPrivData)
    {
        CamOsPrintf("%s priv data error(%d-%d)\n", __FUNCTION__, eCmdId, nDrvIpId);
        return NULL;
    }

    nIrqNum = DrvCmdqGetIrqNum(nDrvIpId);
    if (nIrqNum == (u32)-ENODEV)
    {
        CamOsPrintf("%s, cmdq_%d get irq fail\n", __FUNCTION__, eCmdId);
        MdrvDeInitCmdqPrivData(pPrivData);
        return NULL;
    }
    pPrivData->nCmdqIrq = nIrqNum;

    if (g_cmdqEarlyRunId & (1 << nDrvIpId))
    {
        nReadyRetry = CMDQ_EARLY_RUN_RETRY;
        while (1)
        {
            nDummyRegValue = MDrvCmdqReadDummyRegister(pPrivData);
            if (nDummyRegValue == CMDQ_EARLY_RUN_DONE)
            {
                g_cmdqEarlyRunId &= ~(1 << nDrvIpId);
                CamOsPrintf("[%s] CMDQ reg=0x%X, EarlyInit done \n", __FUNCTION__, nDummyRegValue);
                break;
            }
            if (!(g_cmdqEarlyRunId & (1 << nDrvIpId)))
            {
                CamOsPrintf("Early run is stop by MDrvCmdqDirectModeEarlyRunStop \n");
                break;
            }
            CamOsUsSleep(1000);
            nReadyRetry--;
            if (nReadyRetry == 0)
            {
                CamOsPrintf("\033[35mCMDQ %d early run not finish!!\033[m\n", eCmdId);
                MdrvDeInitCmdqPrivData(pPrivData);
                return NULL;
            }
        }
    }

    HalCmdqEnable(pPrivData->nCmdqDrvIpId);
    MDrvCmdDbgPause(pPrivData->nCmdqDrvIpId);
    MDrvCmdDbgContinue(pPrivData->nCmdqDrvIpId);
    if (!HalCmdqSetMode(pPrivData->nCmdqDrvIpId, pPrivData->nCmdMode))
    {
        MdrvDeInitCmdqPrivData(pPrivData);
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return NULL;
    }
    MDrvCMDQSetTimerRatio(pPrivData->nCmdqDrvIpId, g_pollTimeOut, g_pollTimeRatio);
    HalCmdqResetSoftInterrupt(pPrivData->nCmdqDrvIpId);
    HalCmdqClearIrqByFlag(pPrivData->nCmdqDrvIpId, nClearIrqStatus);
    HalCmdqSetIsrMsk(pPrivData->nCmdqDrvIpId, 0xFEFF);
    HalCmdqSetIsrMsk2(pPrivData->nCmdqDrvIpId, 0xFFFF);

    CamOsPrintf("CMDQ - IRQ Request %d \r\n", eCmdId);
    pPrivData->nCmdqIsIrqReq = true;
    sprintf(g_aCmdqDevName[eCmdId], "cmdq%d", eCmdId);
    if (CamOsIrqRequest(nIrqNum, MDrvCmdqStatusIsr, g_aCmdqDevName[eCmdId], pPrivData))
    {
        CamOsPrintf("CMDQ request irq(%d) fail#\n", nIrqNum);
        MdrvDeInitCmdqPrivData(pPrivData);
        return NULL;
    }
    DrvCmdqStatClear(eCmdId);
    return pPrivData;
}

u32 MDrvCmdqGetCurrentCmdqNumber(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    return pPrivData->tCmdqInfo.nCurCmdCount;
}

u32 MDrvCmdqGetAvailCmdqNumber(void *pPriv)
{
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    s = pPrivData->tCmdqInfo.pBufStart;
    e = pPrivData->tCmdqInfo.pBufEnd;
    w = pPrivData->tCmdqInfo.pBufWrite;
    if (pPrivData->bFirstFireDone)
    {
        pPrivData->tCmdqInfo.pBufReadHw = HalCmdqReadPointer(pPrivData->nCmdqDrvIpId);
        r = pPrivData->tCmdqInfo.pBufReadHw << 4;
        CMDQ_DBG(CMDQ_DBG_LVL_CMD, "%s ReadHw=0x%08x\n", __FUNCTION__, r);
    }
    else
    {
        r = s;
    }

    if (r > e || r < s)
    {
        CamOsPrintf("rdptr out of buffer range.(0x%llx-0x%llx-0x%llx)\n", s, e, r);
        return 0;
    }
    if (pPrivData->nCmdMode != CMDQ_RING_BUFFER_MODE)
    {
        CamOsPrintf("We only support RING_BUFFER_MODE ONLY!\n");
        return 0;
    }

    if (w == r)
    {
        return pPrivData->tCmdqInfo.nTotalCmdCount;
    }
    else if (w < r)
    {
        return (r - w) >> 3;
    }
    else if (w > r)
    {
        return ((e - (s + w) + r) >> 3) + 1;
    }
    CamOsPrintf("Internal cmdq error(0x%08llx-0x%08llx)!\n", w, r);
    return 0;
}

inline u32 MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum)
{
    u32 nBufWaitCnt = 0;
    u32 nRetVal;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    if (pPrivData->bForceRIU)
    {
        return nCmdqNum;
    }

    while (1)
    {
        nRetVal = _MDrvCmdqCheckBufferAvail(pPrivData, nCmdqNum);
        if (nRetVal)
        {
            break;
        }
        CamOsMsSleep(CMDQ_BUF_WAIT_MS);
        if (nBufWaitCnt++ >= CMDQ_BUF_WAIT_CNT)
        {
            CamOsPrintf("%s Wait cmdq buffer TimeOut(%d)\n", __FUNCTION__, nCmdqNum);
            CamOsPrintf(
                "CMDQ(%d): (s, e, w, r)=(0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx) , nCurCmdCount =%d \n",
                pPrivData->CmdqIpId, pPrivData->tCmdqInfo.pBufStart, pPrivData->tCmdqInfo.pBufEnd,
                pPrivData->tCmdqInfo.pBufWrite, (ss_miu_addr_t)HalCmdqReadPointer(pPrivData->nCmdqDrvIpId),
                pPrivData->tCmdqInfo.nCurCmdCount);
            CamOsPrintf("CMDQ(%d): bFirstFireDone=%d\n", pPrivData->CmdqIpId, pPrivData->bFirstFireDone);
            MDrvCmdqPrintfCrashCommand(pPrivData);
            dump_stack();
            return 0;
        }
    }
    return nRetVal;
}

inline s32 MDrvCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, reg_addr) =
            (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, reg_addr) & ~write_mask) | (write_mask & value);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nWMask = write_mask;
    if (write_mask != 0xFFFF)
    {
        nWMask = ~write_mask;
    }
    nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MDrvCmdqPrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    h32 = (CMDQ_CMD_WRITE << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    MDrvCmdqInsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

u32 MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size)
{
    MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32MultiCmdBuf[idx].u32RegAddr) =
                (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32MultiCmdBuf[idx].u32RegAddr) & ~u32MultiCmdBuf[idx].u16Mask)
                | (u32MultiCmdBuf[idx].u16Mask & u32MultiCmdBuf[idx].u16RegValue);
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MDrvCmdqCheckBufferAvail(pPrivData, 1);
        nCmdcnt = (nCmdcnt > CMDQ_RESERVE_NUM) ? (nCmdcnt - CMDQ_RESERVE_NUM) : 0;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcntThis);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            MDrvCmdqInsertOneWriteCommand(pPrivData, u32MultiCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                          u32MultiCmdBuf[u16Size - nCmdcntRemain + idx].u16RegValue,
                                          u32MultiCmdBuf[u16Size - nCmdcntRemain + idx].u16Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

s32 MDrvCmdqWriteCommand(void *pPriv, u32 reg_addr, u16 value)
{
    return MDrvCmdqWriteCommandMask(pPriv, reg_addr, value, 0xFFFF);
}

u32 MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, u16 u16Size)
{
    MHAL_CMDQ_MultiCmdBuf_t *u32LocalMultiCmdBuf = (MHAL_CMDQ_MultiCmdBuf_t *)u32MultiCmdBuf;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32LocalMultiCmdBuf[idx].u32RegAddr) =
                u32LocalMultiCmdBuf[idx].u32RegValue;
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MDrvCmdqCheckBufferAvail(pPrivData, 1);
        nCmdcnt = (nCmdcnt > CMDQ_RESERVE_NUM) ? (nCmdcnt - CMDQ_RESERVE_NUM) : 0;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcntThis);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            MDrvCmdqInsertOneWriteCommand(pPrivData, u32LocalMultiCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                          u32LocalMultiCmdBuf[u16Size - nCmdcntRemain + idx].u32RegValue,
                                          0xFFFF);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static char g_mdrvCmdqCMDStr[5][8] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ"};

void MDrvCmdqAnalysisCrashCommand(void *pPriv, u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit,
                                  u32 command_15_0_bit, bool dump_mode)
{
    u16 uTriggerBus;
    u32 uWMask;
    u32 uTriggerBusBits;
    u32 uBank;
    u32 uOffset;
    u32 uValue;
    char timeoutStr[18] = " command timeout.";
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u8 *pTrigEventStr;

    if (dump_mode)
    {
        timeoutStr[0] = ':';
        timeoutStr[1] = '\0';
    }

    switch (command_63_56_bit >> 8)
    {
        case CMDQ_CMD_WRITE:
        case CMDQ_CMD_WRITE_INT:
            uBank = (((command_63_56_bit << 16) + command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mWrite%s    Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
                        timeoutStr, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_WAIT:
            uTriggerBus = ~command_15_0_bit;
            uTriggerBusBits = 0;
            while (uTriggerBus)
            {
                uTriggerBus >>= 1;
                uTriggerBusBits++;
            }
            uTriggerBusBits--;
            CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
            pTrigEventStr = HalCmdqGetTrigEventStr(pPrivData->nCmdqDrvIpId, uTriggerBusBits);
            CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
            CamOsPrintf("[CMDQ]\033[35mWait%s Trigger_Bus Bit [%d] Event [%s]\033[m\n", timeoutStr, uTriggerBusBits,
                        pTrigEventStr);
            break;
        case CMDQ_CMD_POLLEQ:
            uBank = (((command_63_56_bit << 16) + command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mPoll eq%s  Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
                        timeoutStr, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_POLLNEQ:
            uBank = (((command_63_56_bit << 16) + command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mPoll neq%s Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
                        timeoutStr, uBank, uOffset, uValue, uWMask);
            break;
        default:
            CamOsPrintf("[CMDQ]\033[35mUnknown command\033[m\n");
            break;
    }
}

void MDrvCmdqPrintfCrashCommand(void *pPriv)
{
    u32 commandBit15To0;
    u32 commandBit31To16;
    u32 commandBit55To32;
    u32 commandBit63To56;
    u32 cmd;
    u32 dbg;
    u32 adr;
    u32 dat;
    u32 mask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    commandBit15To0 = HalCmdqErrorCommand(pPrivData->nCmdqDrvIpId, 0x00000);
    commandBit31To16 = HalCmdqErrorCommand(pPrivData->nCmdqDrvIpId, 0x10000);
    commandBit55To32 = HalCmdqErrorCommand(pPrivData->nCmdqDrvIpId, 0x20000);
    commandBit63To56 = HalCmdqErrorCommand(pPrivData->nCmdqDrvIpId, 0x30000);

    cmd = (commandBit63To56 & 0xF000) >> 12;
    if (cmd == 0xB)
    {
        cmd = 4;
    }
    dbg = (commandBit63To56 & 0x0F00) >> 8;
    adr = (((commandBit63To56 & 0xFF) << 16) | commandBit55To32) << 1;
    dat = commandBit31To16;
    mask = commandBit15To0;

    CamOsPrintf("[CMDQ]\033[35mCmd data = 0x%04X : 0x%04X : 0x%04X : 0x%04X  \033[m\n", commandBit63To56,
                commandBit55To32, commandBit31To16, commandBit15To0);
    CamOsPrintf("[CMDQ]\033[35mCmd:%s, dbg:%x, adr:%06x, dat:%04x, mask:%04x \033[m\n", g_mdrvCmdqCMDStr[cmd], dbg, adr,
                dat, mask);
    MDrvCmdqAnalysisCrashCommand(pPrivData, commandBit63To56, commandBit55To32, commandBit31To16, commandBit15To0,
                                 false);
}

inline s32 MDrvCmdqPollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    u32 nCmdType;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nCmdType = bPollEq ? CMDQ_CMD_POLLEQ : CMDQ_CMD_POLLNEQ;
    nWMask = ~write_mask;
    h32 = (nCmdType << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    MDrvCmdqInsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MDrvCmdqPollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq, u32 nTimeNs)
{
    u32 nTimeBase;
    u32 nTimeCount;
    u32 nRegValue;
    u32 nSetPollTimeValue;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    MdrvCmdCalcuTimeoutVlaue(nTimeNs, &nTimeBase, &nTimeCount);
    nRegValue = nTimeCount & 0xFFFF;
    nSetPollTimeValue = ((nTimeCount >> 16) & 0xF) | (nTimeBase << 8);
    MDrvCmdqWriteCommandMask(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, nRegValue,
                             0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52,
                             nSetPollTimeValue, 0xFFFF);
    if (MDrvCmdqPollEqCommandMask(pPrivData, reg_addr, value, write_mask, bPollEq))
    {
        return -1;
    }
    MDrvCmdqWriteCommandMask(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, 0, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, 0xFF07,
                             0xFFFF);
    return 0;
}

s32 MDrvCmdqWaitCommand(void *pPriv, u8 nTrigEvnt)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nMask;
    u32 nBitMask;
    int sMaskRet;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CamOsPrintf("wait cmd no support RIU mode\n");
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    sMaskRet = HalCmdqGetPhyTrigEvnt(pPrivData->nCmdqDrvIpId, nTrigEvnt);
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
    if (sMaskRet < 0)
    {
        CamOsPrintf("%s cmdq event isn't support (0x%x)\n", __FUNCTION__, nTrigEvnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    nBitMask = sMaskRet;
    nMask = ~nBitMask;
    h32 = CMDQ_CMD_WAIT << 24;
    l32 = nMask;
    MDrvCmdqInsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MDrvCmdqDummyCommand(void *pPriv)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    h32 = CMDQ_CMD_NULL << 24;
    l32 = 0xFFFF;
    MDrvCmdqInsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MDrvCmdqKickOfftCommand(void *pPriv)
{
    ss_miu_addr_t nTmpBufWrite;
    u32 nTmpBufNum;
    u16 nIrqStatus;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nTmpBufWrite = pPrivData->tCmdqInfo.pBufWrite;
    if (nTmpBufWrite > pPrivData->tCmdqInfo.pBufEnd + 0x10
        || ((pPrivData->tCmdqInfo.pBufReadHw << 4) < pPrivData->tCmdqInfo.pBufStart && pPrivData->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf(
            "kickoff cmd%d buffer write(0x%08llx) bigger than end(0x%08llx) or readHw(0x%08llx) small than start(0x%08llx) \n",
            pPrivData->nCmdqDrvIpId, nTmpBufWrite, pPrivData->tCmdqInfo.pBufEnd, pPrivData->tCmdqInfo.pBufReadHw << 4,
            pPrivData->tCmdqInfo.pBufStart);
        nTmpBufWrite = pPrivData->tCmdqInfo.pBufEnd;
        dump_stack();
    }

    if (nTmpBufWrite & 0xF)
    {
        u32 h32 = CMDQ_CMD_NULL << 24;
        u32 l32 = 0xFFFF;

        nTmpBufNum = MDrvCmdqGetAvailCmdqNumber(pPrivData);
        if (nTmpBufNum == 0)
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __FUNCTION__, nTmpBufNum);
            CamOsMutexUnlock(&pPrivData->tCmdqMutex);
            return -1;
        }
        MDrvCmdqInsertOneCommand(pPrivData, h32, l32);
        nTmpBufWrite = pPrivData->tCmdqInfo.pBufWrite;
    }

    nIrqStatus = HalCmdqReadFinalIrqStatus(pPrivData->nCmdqDrvIpId);
    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        nIrqStatus = HalCmdqReadFinalIrqStatus(pPrivData->nCmdqDrvIpId);
    }
    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __FUNCTION__, pPrivData->nCmdqDrvIpId, nIrqStatus);
        MDrvCmdqDumpIrqErr(pPrivData->nCmdqDrvIpId, nIrqStatus);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    pPrivData->tCmdqInfo.pBufLastFireWriteHw = pPrivData->tCmdqInfo.pBufFireWriteHw;
    pPrivData->tCmdqInfo.pBufFireWriteHw = nTmpBufWrite >> 4;
    nTmpBufNum = pPrivData->tCmdqInfo.nCurCmdCount;
    DrvCmdqStatKickInfoPut(pPrivData->nCmdqDrvIpId, nTmpBufWrite, nTmpBufNum);
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    pPrivData->bFirstFireDone = true;
    CamOsMiuPipeFlush();
    HalCmdqWritePointer(pPrivData->nCmdqDrvIpId, pPrivData->tCmdqInfo.pBufFireWriteHw);
    HalCmdqStart(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nTmpBufNum;
}

s32 MDrvMemCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, reg_addr) =
            (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, reg_addr) & ~write_mask) | (write_mask & value);
        return 0;
    }

    nWMask = write_mask;
    if (write_mask != 0xFFFF)
    {
        nWMask = ~write_mask;
    }
    nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MDrvCmdqPrintfCrashCommand(pPrivData);
        return -1;
    }

    h32 = (CMDQ_CMD_WRITE << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    MDrvCmdqInsertOneCommand(pPrivData, h32, l32);
    return 0;
}

s32 MDrvCmdqCmdDelay(void *pPriv, u32 nTimens)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTimeBase;
    u32 nTimeCount;
    u32 nRegValue;
    u32 nSetJumpTimeValue;
    u16 backupISRMask;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    MdrvCmdCalcuTimeoutVlaue(nTimens, &nTimeBase, &nTimeCount);
    CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "[CMDQ]delay cmd%d (%u)ns (%u-%u)\n", pPrivData->nCmdqDrvIpId, nTimens, nTimeBase,
             nTimeCount);
    backupISRMask = HalCmdqGetIsrMsk(pPrivData->nCmdqDrvIpId);
    nRegValue = nTimeCount & 0xFFFF;
    nSetJumpTimeValue = ((nTimeCount >> 16) & 0xF) | (nTimeBase << 8) | 0x80;

    MDrvCmdqWriteCommand(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x8E, 0xFFFF);
    MDrvCmdqWriteCommand(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, nRegValue);
    MDrvCmdqWriteCommand(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52,
                         nSetJumpTimeValue);
    MDrvCmdqDummyCommand(pPrivData);
    MDrvCmdqPollEqCommandMask(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x2, 0xFFFF,
                              0xFFFF, true);
    MDrvCmdqWriteCommand(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, 0);
    MDrvCmdqWriteCommand(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, 0xFF07);
    MDrvCmdqWriteCommand(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x90, 0xFFFF);
    MDrvCmdqWriteCommand(pPrivData, g_drvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x8E, backupISRMask);
    return 0;
}

s32 MDrvCmdqSetTimeout(void *pPriv, u32 nTimeNs)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTimeBase;
    u32 nTimeCount;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (nTimeNs > CMDQ_MAX_TIMEOUT_NS)
    {
        CamOsPrintf("%s cmdq:%d set timeout %lu is invalid ! max is 2475000000 !\n", __FUNCTION__,
                    pPrivData->nCmdqDrvIpId, nTimeNs);
        return -1;
    }
    MdrvCmdCalcuTimeoutVlaue(nTimeNs, &nTimeBase, &nTimeCount);
    CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "[CMDQ]Set timeout %d (%u)ns (%u-%u)\n", pPrivData->nCmdqDrvIpId, nTimeNs, nTimeBase,
             nTimeCount);
    HalCmdqSetTimeout(pPrivData->nCmdqDrvIpId, nTimeBase, nTimeCount);
    return 0;
}

bool MDrvCmdqIsIdle(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    bool bRetV;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return false;
    }

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return true;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    bRetV = HalCmdqReadIdleDone(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return bRetV;
}

u16 MDrvCmdqReadIrqStatus(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u16 nRetValue;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nRetValue = HalCmdqReadIrqStatus(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nRetValue;
}

s32 MDrvCmdqResetEngine(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    pPrivData->tCmdqInfo.pBufReadHw = 0;
    pPrivData->tCmdqInfo.pBufFireWriteHw = 0;
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    pPrivData->bFirstFireDone = false;
    MDrvCmdDbgPause(pPrivData->nCmdqDrvIpId);
    MDrvCmdDbgContinue(pPrivData->nCmdqDrvIpId);
    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    if (HalCmdqReleaseTrigBus(pPrivData->nCmdqDrvIpId))
    {
        CamOsPrintf("%s ReleaseTrigBus fail ! nCmdqId=%d\n", __FUNCTION__, pPrivData->nCmdqDrvIpId);
        CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

void MDrvCmdqResetAll(void)
{
    HalCmdqResetAll();
}

void MDrvCmdqGetBankAddr(void *pPriv, u32 *pu32BankAddr)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    HalCmdqGetBank(pPrivData->nCmdqDrvIpId, pu32BankAddr);
}

void MDrvCmdqSetMcuClk(u32 u32McuClk)
{
    g_u32McuClk = u32McuClk;
}

s32 MDrvAbortCmdqCommand(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufFireWriteHw << 4;
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MDrvCmdqWriteDummyRegister(void *pPriv, u16 nValue)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nDumyAdr;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        if (HalCmdqWriteDummyRegister(pPrivData->nCmdqDrvIpId, nValue) < 0)
        {
            CamOsPrintf("%s write dummy error\n", __FUNCTION__);
            return -1;
        }
    }
    else
    {
        nDumyAdr = HalCmdqGetDummyRegisterRiuAddr(pPrivData->nCmdqDrvIpId);
        if (MDrvCmdqWriteCommandMask(pPrivData, nDumyAdr, nValue, 0xFFFF) < 0)
        {
            CamOsPrintf("%s write cmdq dummy error\n", __FUNCTION__);
            return -1;
        }
    }
    return 0;
}

u32 MDrvGetDummyRegisterRiuAddr(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRetValue;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nRetValue = HalCmdqGetDummyRegisterRiuAddr(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nRetValue;
}

inline u16 MDrvCmdqReadDummyRegister(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u16 nRetValue;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    nRetValue = HalCmdqReadDummyRegister(pPrivData->nCmdqDrvIpId);
    return nRetValue;
}

void MDrvCmdDbgWriteDummy(void *pPriv, u32 value)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    HalCmdqWriteDummyRegister(pPrivData->nCmdqDrvIpId, value);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
}

u32 MDrvCmdDbgReadDummy(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRetValue;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nRetValue = HalCmdqReadDummyRegister(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nRetValue;
}

void MDrvCmdDbgPause(drvCmdqIPSupport_e eIpNum)
{
    HalCmdqReset2(eIpNum, false);
}

void MDrvCmdDbgContinue(drvCmdqIPSupport_e eIpNum)
{
    HalCmdqReset2(eIpNum, true);
}

void MDrvCmdqDumpContext(void)
{
    int i;
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;

    CamOsPrintf("-- Total %d CMDQ HW ----------------------------------------------------\n", CMDQ_NUMBER_MAX);
    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (g_drvCmdPriv[i].bUsed)
        {
            CamOsPrintf(" ====================================================== CMDQ #%d ===============\n", i);
            CamOsPrintf(" Mode: (%d-%d-%d)DRVID(%d-%d)\n", g_drvCmdPriv[i].nCmdMode, g_drvCmdPriv[i].bForceRIU,
                        g_drvCmdPriv[i].bUsed, g_drvCmdPriv[i].CmdqIpId, g_drvCmdPriv[i].nCmdqDrvIpId);
            CamOsPrintf(" Basis: miu        size         phyadr -     viradr \n");
            CamOsPrintf("        0x%8lx      0x%8x        0x%08llx - 0x%08lx \n", g_drvCmdPriv[i].nCmdqRiuBase,
                        g_drvCmdPriv[i].tCmdqBuf.nBufSize, g_drvCmdPriv[i].tCmdqBuf.BufPhy,
                        (unsigned long)g_drvCmdPriv[i].tCmdqBuf.BufVir);
            s = g_drvCmdPriv[i].tCmdqInfo.pBufStart;
            e = g_drvCmdPriv[i].tCmdqInfo.pBufEnd;
            w = g_drvCmdPriv[i].tCmdqInfo.pBufWrite;
            r = HalCmdqReadPointer(i);
            CamOsPrintf("s,e,w,r: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", s, e, w, r);
            CamOsPrintf("fire_w,total_cnt,current_cnt: 0x%08llx,%d,%d\n", g_drvCmdPriv[i].tCmdqInfo.pBufFireWriteHw,
                        g_drvCmdPriv[i].tCmdqInfo.nTotalCmdCount, g_drvCmdPriv[i].tCmdqInfo.nCurCmdCount);
            CamOsPrintf("bUsed,bFirstFireDone,bForceRIU: %d,%d,%d\n", g_drvCmdPriv[i].bUsed,
                        g_drvCmdPriv[i].bFirstFireDone, g_drvCmdPriv[i].bForceRIU);
            HalCmdqPrintAll(i);
        }
    }
    CamOsPrintf("-- CMDQ Dump Context ----------------------------------------------------------\n");
}

static char g_mdrvCmdqIrqErrStr[4][20] = {"POLLNEQ_TIMEOUT", "POLLEQ_TIMEOUT", "WAIT_TRIG_TIMEOUT", "WRITE_TIMEOUT"};

void MDrvCmdqDumpIrqErr(u16 id, u16 nIrqStatus)
{
    u8 errStr;

    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        switch (nIrqStatus)
        {
            case 0x200:
                errStr = 1;
                break;
            case 0x400:
                errStr = 2;
                break;
            case 0x1000:
                errStr = 3;
                break;
            default:
                errStr = 0;
                break;
        }
        CamOsPrintf("[CMDQ]cmdq(%d)\033[35m ERR: %s \033[m(0x%08x)\n", id, g_mdrvCmdqIrqErrStr[errStr], nIrqStatus);
    }
}

inline int MDrvCmdqGetHWNum(void)
{
    return CMDQ_NUMBER_MAX;
}

u32 MDrvCmdqGetAppEventDummyRegAddr(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    return HalCmdqGetHWDummyRegAddr(pPrivData->nCmdqDrvIpId);
}

u32 MDrvCmdqGetSWDummyRegAddr(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    return HalCmdqGetSWDummyRegAddr(pPrivData->nCmdqDrvIpId);
}

u16 MDrvCmdqEarlyRunIsIdle(drvCcmdqId_e eCmdId)
{
    if (g_cmdqEarlyRunId & (1 << eCmdId))
    {
        return HalCmdqReadIdleDone(eCmdId);
    }
    return true;
}

s32 MDrvCmdqDirectModeEarlyRun(drvCcmdqId_e eCmdId, ss_miu_addr_t u32CmdqBufPhyAddr, unsigned long u32CmdqBufSize)
{
    u32 nDrvIpId = eCmdId;
    u32 nStartAddr;
    u32 nEndaddr;
    u16 u16Bank;
    u8 u8addr;
    u32 u1;
    u32 u2;
    u32 u3;
    u8 *pVirBufwrite;
    static u8 bInited = 0;
    u8 i;

    if (u32CmdqBufSize & 0xF)
    {
        CamOsPrintf("\033[35mCMDQ Buffer Size not Align!!\033[m\n");
        return -1;
    }

    if (!bInited)
    {
        for (i = 0; i < CMDQ_NUMBER_MAX; i++)
        {
            HalCmdqSetBank(i, CMDQ_RIU_BASE);
        }
        HalCmdqSetEngineNumber(CMDQ_NUMBER_MAX);
        bInited = 1;
    }

    g_u32McuClk = DrvCmdqGetClk(nDrvIpId);
    if (g_u32McuClk == 0)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d-%d)\n", __FUNCTION__, eCmdId, nDrvIpId);
        g_u32McuClk = CMDQ_DEFAULT_MCU_CLK;
    }

    HalCmdqEnable(nDrvIpId);
    MDrvCmdDbgPause(nDrvIpId);
    MDrvCmdDbgContinue(nDrvIpId);
    if (!HalCmdqSetMode(nDrvIpId, CMDQ_DIRECT_MODE))
    {
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return -1;
    }

    pVirBufwrite = (u8 *)(uintptr_t)CamOsMemMiuToPhys(u32CmdqBufPhyAddr) + u32CmdqBufSize - 0x10;
    u1 = HalCmdqGetCmdqRiuAddr(nDrvIpId) & 0xFFFFFF;
    u16Bank = u1 >> 8;
    u8addr = 0x78;
    u2 = u1 >> 9;
    u3 = u1 >> 17;
    pVirBufwrite[0] = 0x00;
    pVirBufwrite[1] = 0x00;
    pVirBufwrite[2] = CMDQ_EARLY_RUN_DONE & 0xFF;
    pVirBufwrite[3] = CMDQ_EARLY_RUN_DONE >> 8;
    pVirBufwrite[4] = (u16Bank << 7) | u8addr;
    pVirBufwrite[5] = u2;
    pVirBufwrite[6] = u3;
    pVirBufwrite[7] = CMDQ_CMD_WRITE;

    nStartAddr = u32CmdqBufPhyAddr >> 4;
    nEndaddr = (u32CmdqBufPhyAddr + u32CmdqBufSize) >> 4;
    MDrvCmdqSetBuffer(nDrvIpId, nStartAddr, nEndaddr);
    g_cmdqEarlyRunId |= (1 << nDrvIpId);
    MdrvCmdqDcacheFlush((void *)(uintptr_t)CamOsMemMiuToPhys(u32CmdqBufPhyAddr), u32CmdqBufSize);
    HalCmdqStart(nDrvIpId);
    return 0;
}

s32 MDrvCmdqDirectModeEarlyRunStop(drvCcmdqId_e eCmdId)
{
    u32 nDrvIpId = eCmdId;

    MDrvCmdDbgPause(nDrvIpId);
    MDrvCmdDbgContinue(nDrvIpId);
    g_cmdqEarlyRunId &= ~(1 << nDrvIpId);
    return 0;
}

s32 MDrvCmdqAddByteModeCmd(drvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf)
{
    u8 *pCmdqPtr = (u8 *)pCmdqBuf;
    u32 nRegAddr;
    u32 u1;
    u32 u2;
    u16 nRegBridgeSetting;
    u8 u8Addr;

    if (!HalCmdqGetRegBridge(eCmdId, eByteSel == E_DRVCMDQ_BYTE_SEL_LBYTE, &nRegAddr, &nRegBridgeSetting))
    {
        return -1;
    }

    nRegAddr &= 0xFFFFFF;
    u8Addr = nRegAddr >> 1;
    u1 = nRegAddr >> 9;
    u2 = nRegAddr >> 17;
    pCmdqPtr[0] = 0xC3;
    pCmdqPtr[1] = 0xFF;
    pCmdqPtr[2] = nRegBridgeSetting & 0xFF;
    pCmdqPtr[3] = nRegBridgeSetting >> 8;
    pCmdqPtr[4] = u8Addr;
    pCmdqPtr[5] = u1;
    pCmdqPtr[6] = u2;
    pCmdqPtr[7] = CMDQ_CMD_WRITE;
    return 1;
}

s32 MDrvCmdqHostControlSlave(void *pPriv, void *buf_vir, ss_miu_addr_t buf_miu, u32 cmd_num, s32 slave_id)
{
    u8 *pVirBufwrite;
    u8 fillNullNum;
    ss_miu_addr_t bufMiuSlave;
    uintptr_t bufVirSlave;
    u32 regBaseSlave;
    u32 regH16Slave;
    u32 regL16Slave;
    ss_miu_addr_t nStartAddrSlave;
    ss_miu_addr_t nEndaddrSlave;
    u32 nBufSizeSlave;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 i;
    u32 u32TmpLen;
    uintptr_t ulTmpAddrStart;
    u32 u32DataTranLen;
    uintptr_t ulCacheAddrStart;
    uintptr_t ulCacheAddrStop;

    if (buf_miu & 0xF)
    {
        CamOsPrintf("\033[35mCMDQ buf_miu not Align!!\033[m\n");
        return -1;
    }

    fillNullNum = (cmd_num & 0x1) ? 1 : 2;
    nBufSizeSlave = (cmd_num + fillNullNum) * 8;
    bufMiuSlave = buf_miu;
    bufVirSlave = (uintptr_t)buf_vir;
    nStartAddrSlave = bufMiuSlave;
    nEndaddrSlave = bufMiuSlave + nBufSizeSlave;

    regBaseSlave = HalCmdqGetCmdqRiuAddr(slave_id);
    regL16Slave = (nStartAddrSlave >> 4) & 0xFFFF;
    regH16Slave = nStartAddrSlave >> 20;
    MDrvCmdqWriteCommandMask(pPrivData, regBaseSlave + 0x08, regL16Slave, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, regBaseSlave + 0x0A, regH16Slave, 0xFFFF);
    regL16Slave = (nEndaddrSlave >> 4) & 0xFFFF;
    regH16Slave = nEndaddrSlave >> 20;
    MDrvCmdqWriteCommandMask(pPrivData, regBaseSlave + 0x0C, regL16Slave, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, regBaseSlave + 0x0E, regH16Slave, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, regBaseSlave + 0x62, 0xFFFE, 0x0001);
    MDrvCmdqWriteCommandMask(pPrivData, regBaseSlave + 0x62, 0x0001, 0x0001);

    u32TmpLen = fillNullNum * 8;
    ulTmpAddrStart = bufVirSlave + nBufSizeSlave - u32TmpLen;
    pVirBufwrite = (u8 *)ulTmpAddrStart;
    for (i = 0; i < fillNullNum; i++)
    {
        pVirBufwrite[0] = 0xFF;
        pVirBufwrite[1] = 0xFF;
        pVirBufwrite[2] = 0x00;
        pVirBufwrite[3] = 0x00;
        pVirBufwrite[4] = 0x00;
        pVirBufwrite[5] = 0x00;
        pVirBufwrite[6] = 0x00;
        pVirBufwrite[7] = CMDQ_CMD_NULL;
        pVirBufwrite += 8;
    }

    ulCacheAddrStart = ulTmpAddrStart & ~(CMDQ_CACHE_LINE - 1);
    ulCacheAddrStop = (ulTmpAddrStart + u32TmpLen + CMDQ_CACHE_LINE - 1) & ~(CMDQ_CACHE_LINE - 1);
    u32DataTranLen = ulCacheAddrStop - ulCacheAddrStart;
    MdrvCmdqDcacheFlush((void *)ulCacheAddrStart, u32DataTranLen);

    MDrvCmdqWriteCommandMask(pPrivData, regBaseSlave + 0x06, 0x0002, 0x0002);
    return 0;
}

s32 MDrvCmdqHostAddWaitSlaveIdle(void *pPriv, s32 slave_id)
{
    u32 regBaseSlave;
    u32 regH16Slave = 0x0800;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    regBaseSlave = HalCmdqGetCmdqRiuAddr(slave_id);
    MDrvCmdqPollEqCommandMask(pPrivData, regBaseSlave + 0x8A, regH16Slave, regH16Slave, true);
    return 0;
}

void MDrvCmdqPrintfTrigEvent(void)
{
    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    HalCmdqPrintfTrigEvent();
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
}

int MDrvCmdqGetDyTrigEventUsedNum(int group)
{
    int num;

    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    num = HalCmdqGetDyTrigEventUsedNum(group);
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
    return num;
}

void MDrvCmdqAllInit(void)
{
    CamOsMutexInit(&g_tCmdqDyTrigEvtMutex);
}

void MDrvCmdqAllDeInit(void)
{
    CamOsMutexDestroy(&g_tCmdqDyTrigEvtMutex);
}

void MDrvCmdqMainInit(void)
{
    if (g_IsInitCmdqHalMutex)
    {
        CamOsPrintf("[CMDQ] g_tCmdqHalMutex has been Inited before. \n");
        return;
    }
    CamOsMutexInit(&g_tCmdqHalMutex);
    g_IsInitCmdqHalMutex = 1;
}

void MDrvCmdqMainDeInit(void)
{
    if (!g_IsInitCmdqHalMutex)
    {
        CamOsPrintf("[CMDQ] g_tCmdqHalMutex has been DeInited before. \n");
        return;
    }
    CamOsMutexDestroy(&g_tCmdqHalMutex);
    g_IsInitCmdqHalMutex = 0;
}

s32 MDrvCmdqEnableRunCmdInt(void *pPriv, bool bEn)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    return HalCmdqEnableRunCmdInt(pPrivData->nCmdqDrvIpId, bEn);
}

s32 MDrvCmdqWriteCommandMaskWithInt(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, u8 nIntSel)
{
    u32 nCmdcnt;
    u32 H_32;
    u32 L_32;
    u16 nWMask;
    u32 nIntBit;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, reg_addr) =
            (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, reg_addr) & ~write_mask) | (write_mask & value);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nWMask = write_mask;
    if (write_mask != 0xFFFF)
    {
        nWMask = ~write_mask;
    }
    nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MDrvCmdqPrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    if (nIntSel >= E_MHAL_CMDQ_RUN_CMD_INT_MAX)
    {
        CamOsPrintf("%s nIntSel is invalid (%d)\n", __FUNCTION__, nIntSel);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    nIntBit = 1 << (24 + nIntSel);
    H_32 = (CMDQ_CMD_WRITE << 24) | nIntBit | (reg_addr >> 1);
    L_32 = (value << 16) | nWMask;
    MDrvCmdqInsertOneCommand(pPrivData, H_32, L_32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}
