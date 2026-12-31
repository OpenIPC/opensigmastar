#include <linux/kernel.h>
#include <linux/printk.h>
#include "cam_os_wrapper.h"
#include "drv_cmdq_irq.h"
#include "mhal_common.h"
#include "hal_cmdq_dbg.h"
#include "mhal_cmdq.h"
#include "drv_cmdq.h"
#include "hal_cmdq.h"
#include "drvcmdq_stat.h"
#include "ms_platform.h"

u32 gCmdqDbgLvl;

#define CMDQ_DBG_LVL_CMD        0x1
#define CMDQ_DBG_LVL_BUF        0x2
#define CMDQ_DBG_LVL_IRQ        0x4

#define CMDQ_RIU_BASE           0xFD000000
#define CMDQ_DEFAULT_MCU_CLK    266
#define CMDQ_IRQ_ERR_MASK       0x1700
#define CMDQ_RING_BUFFER_MODE   4
#define CMDQ_DIRECT_MODE        1
#define CMDQ_EARLY_RUN_DONE     0x2

#define CMDQ_CMD_NULL           0x00
#define CMDQ_CMD_WRITE          0x10
#define CMDQ_CMD_WAIT           0x20
#define CMDQ_CMD_POLLEQ         0x30
#define CMDQ_CMD_POLLNEQ        0xB0

#define CMDQ_DBG_REG_BANK       0xFD224000
#define CMDQ_MB_REG_BANK        0xFD200800
#define CMDQ_REG16(base, reg)   (*(volatile u16 *)((base) + ((reg) << 2)))

extern const MHAL_CMDQTriggerEvent_t gstMHALCmd0TrigEvt[16];
extern MHAL_CMDQ_INT_ATR_e gCMDQ_Int_Attribute;
extern MS_U8 gMHalRegCmdqFreeDummy[CMDQ_NUMBER_MAX];
extern MS_U8 gMHalRegMB_PEQ_Value[CMDQ_NUMBER_MAX];
extern MS_U8 gMHalRegMB_PNEQ_Value[CMDQ_NUMBER_MAX];
extern MS_U8 gMHalRegMB_PEQ_Mask[CMDQ_NUMBER_MAX];
extern MS_U8 gMHalRegMB_PNEQ_Mask[CMDQ_NUMBER_MAX];
extern MS_U8 gMHalRegMB_PEQ_HADR[CMDQ_NUMBER_MAX];
extern MS_U8 gMHalRegMB_PEQ_LADR[CMDQ_NUMBER_MAX];
extern MS_U8 gMHalRegMB_PNEQ_HADR[CMDQ_NUMBER_MAX];
extern MS_U8 gMHalRegMB_PNEQ_LADR[CMDQ_NUMBER_MAX];

inline bool _MdrvCmdqDcacheFlush(u32 pAddrVirt, u32 tSize);
CmdqInterfacePriv_t *_MdrvGetCmdqPrivData(u32 nDrvIpId, DrvCcmdqId_e eCmdId);
void _MdrvDeInitCmdqPrivData(CmdqInterfacePriv_t *pPrivData);
void _MdrvInitCmdqPrivData(void);
s32 _MDrvCmdqSetBuffer(DrvCmdqIPSupport_e eIpNum, u32 StartAddr, u32 EndAddr);
u32 _MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, u32 PhyBufAddr);
u32 _MDrvCmdqGetCmdqMiuNumber(void *pPriv);
u32 _MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum);
u32 _MdrvCmdAddForbiddenTag(void *pPriv, u16 nTagValue);
u32 _MdrvCmdCheckForbiddenTag(void *pPriv, u16 nTagValue);
s32 _MdrvCmdCalcuTimeoutVlaue(u32 nTimens, u32 *pTimeBase, u32 *pTimeCount);
s32 _MdrvCmdCalcuPollTimeVlaue(u32 nTimens, u32 *pTimeWait, u32 *pTimeRiato);
inline u32 _MdrvCmdqCheckIsAbortTag(void *pPriv, u16 nTagValue);
s32 _MDrvCmdqInsertOneCommand(void *pPriv, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f, u32 g, u32 h);
s32 _MDrvCmdqInsertOneWriteCommand(void *pPriv, u32 reg_addr, u16 value, u16 write_mask);
s32 MdrvCmdqGetFreeId(s32 nCmdqId);
DRV_CMDQ_INT_ATR_e MdrvCmdq_GetIntAtr(void);
void MdrvCmdqReleaseId(s32 nCmdqId);
DRVCMDQ_RESULT MDrvCMDQSetTimerRatio(DrvCmdqIPSupport_e eIpNum, u32 time, u32 ratio);
void MDrvCmdqSetBufInfo(CmdqInterfacePriv_t *pPrivData);
CmdqInterfacePriv_t *MDrvGetCmdqPrivateDataByCmdqId(DrvCcmdqId_e eCmdId);
void MDrvRelesaeCmdqService(CmdqInterfacePriv_t *pPrivData);
void _MDrvCmdqStatusSingleIsr(u32 eIntNum, void *dev_id);
void _MDrvCmdqStatusIsr(u32 eIntNum, void *dev_id);
void _MDrvCmdqHwDummyIsr(u32 eIntNum, void *dev_id);
CmdqInterfacePriv_t *MDrvCmdqInit(DrvCcmdqId_e eCmdId);
u32 MDrvCmdqGetCurrentCmdqNumber(void *pPriv);
u32 MDrvCmdqGetAvailCmdqNumber(void *pPriv);
u32 MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum);
s32 MDrvCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask);
u32 MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size);
s32 MDrvCmdqWriteCommand(void *pPriv, u32 reg_addr, u16 value);
u32 MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, u16 u16Size);
s32 MDrvCmdqClearTriggerEvent(void *pPriv, u16 u16Event);
void MDrvCmdqAnalysisCrashCommand(u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit, u32 command_15_0_bit, bool dump_mode);
void MDrvCmdqPrintfCrashCommand(void *pPriv);
s32 MDrvCmdqPollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq);
s32 MDrvCmdqPollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq, u32 nTimeNs);
s32 MDrvCmdqWaitCommand(void *pPriv, u8 nTrigEvnt);
s32 MDrvCmdqDummyCommand(void *pPriv);
s32 MDrvCmdqKickOfftCommandByRiu(void *pPriv);
s32 MDrvCmdqKickOfftCommandByTag(void *pPriv, u16 nTagValue);
s32 MDrvCmdqKickOfftCommand(void *pPriv);
s32 MDrvCmdqCmdDelay(void *pPriv, u32 nTimens);
bool MDrvCmdqIsIdle(void *pPriv);
u16 MDrvCmdqReadIrqStatus(void *pPriv);
s32 MDrvCmdqResetEngine(void *pPriv);
void MDrvCmdqResetAll(void);
void MDrvCmdqSetWeight(void *pPriv, u32 nWeight);
inline s32 MDrvAbortCmdqCommand(void *pPriv);
s32 MDrvCmdqWriteDummyCmdForRiu(void *pPriv, u16 nValue);
s32 MDrvCmdqWriteDummyRegister(void *pPriv, u16 nValue);
u32 MDrvGetDummyRegisterRiuAddr(void *pPriv);
u16 MDrvCmdqReadDummyRegister(void *pPriv);
void MDrvCmdDbgWriteDummy(void *pPriv, u32 value);
u32 MDrvCmdDbgReadDummy(void *pPriv);
void MDrvCmdDbgPause(DrvCmdqIPSupport_e eIpNum);
void MDrvCmdDbgContinue(DrvCmdqIPSupport_e eIpNum);
void MDrvCmdqDumpContext(void);
void MDrvCmdqDumpIrqErr(u16 id, u16 nIrqStatus);
inline s32 MDrvCmdqGetHWNum(void);
u32 MDrvCmdqGetAppEventDummyRegAddr(void *pPriv);
u16 MDrvCmdqEarlyRunIsIdle(DrvCcmdqId_e eCmdId);
s32 MDrvCmdqDirectModeEarlyRun(DrvCcmdqId_e eCmdId, u32 u32CmdqBufPhyAddr, u32 u32CmdqBufSize);
s32 MDrvCmdqDirectModeEarlyRunStop(DrvCcmdqId_e eCmdId);
s32 MDrvCmdqAddByteModeCmd(DrvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel eByteSel, void *pCmdqBuf);
void MDrvCmdqSetEngineNumber(u32 nCmdqNum);

u32 gu32_mcu_clk;

static int _gRequestIrqServ;
static int _gInitPrivData;

static u32 _gPollTimeOut;
static u32 _gPollTimeRatio;

CmdqInterfacePriv_t gDrvCmdPriv[CMDQ_NUMBER_MAX];
static u32 gCmdqEarlyRunId;

u32 gCmdqFreeIdList;
static CamOsMutex_t tCmdqHalMutex;

CmdqPollTimeRegInfo_t gDrvCmdqPollTimeReg[CMDQ_NUMBER_MAX];

inline bool _MdrvCmdqDcacheFlush(u32 pAddrVirt, u32 tSize)
{
    Chip_Flush_MIU_Pipe();
    return true;
}

CmdqInterfacePriv_t *_MdrvGetCmdqPrivData(u32 nDrvIpId, DrvCcmdqId_e eCmdId)
{
    int i;

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (gDrvCmdPriv[i].bUsed && gDrvCmdPriv[i].CmdqIpId == eCmdId)
        {
            CamOsPrintf("%s private data have allocated(%d)\n", __func__, eCmdId);
            return NULL;
        }
    }

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (!gDrvCmdPriv[i].bUsed && gDrvCmdPriv[i].nCmdqDrvIpId == nDrvIpId)
        {
            gDrvCmdPriv[i].CmdqIpId = eCmdId;
            gDrvCmdPriv[i].bUsed = 1;

            CamOsMutexInit(&gDrvCmdPriv[i].tCmdqMutex);
            return &gDrvCmdPriv[i];
        }
    }

    return NULL;
}

void _MdrvDeInitCmdqPrivData(CmdqInterfacePriv_t *pPrivData)
{
    HAL_CMDQ_SetISRMSK(pPrivData->nCmdqDrvIpId, 0xFFFF);
    pPrivData->bUsed = 0;
    pPrivData->bFirstFireDone = 0;

    CamOsIrqDisable(pPrivData->nCmdqIrq);
    CamOsIrqFree(pPrivData->nCmdqIrq, pPrivData);
    HAL_CMDQ_Stop(pPrivData->nCmdqDrvIpId);
    CamOsMutexDestroy(&pPrivData->tCmdqMutex);
    memset(pPrivData->nForbiddenTag, 0, sizeof(pPrivData->nForbiddenTag));
    DrvCmdqStatClear(pPrivData->nCmdqDrvIpId);
}

void _MdrvInitCmdqPrivData(void)
{
    int i;

    memset(gDrvCmdPriv, 0, sizeof(gDrvCmdPriv));

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        gDrvCmdPriv[i].bUsed = 0;
        gDrvCmdPriv[i].bFirstFireDone = 0;
        gDrvCmdPriv[i].nCmdqDrvIpId = i;
        gDrvCmdPriv[i].nCmdMode = CMDQ_RING_BUFFER_MODE;
        gDrvCmdPriv[i].nCmdqRiuBase = CMDQ_RIU_BASE;

        memset(gDrvCmdPriv[i].nForbiddenTag, 0, sizeof(gDrvCmdPriv[i].nForbiddenTag));
    }

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        gDrvCmdqPollTimeReg[i].nCmdqCtlReg = HAL_CMDQ_Get_Cmdq_RiuAddr(i);
        gDrvCmdqPollTimeReg[i].nDummyReg = HAL_CMDQ_Get_Dummy2_Register_RiuAddr(i);
        gDrvCmdqPollTimeReg[i].nInitDone = 0;
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_CMD)
        {
            CamOsPrintf("cmd%d add:0x%08x dum:0x%08x\n", i, gDrvCmdqPollTimeReg[i].nCmdqCtlReg,
                        gDrvCmdqPollTimeReg[i].nDummyReg);
        }
    }
}

s32 _MDrvCmdqSetBuffer(DrvCmdqIPSupport_e eIpNum, u32 StartAddr, u32 EndAddr)
{
    if (eIpNum >= CMDQ_NUMBER_MAX)
    {
        CamOsPrintf("%s IPid is ill(%d)\n", __func__, eIpNum);
        return -1;
    }

    HAL_CMDQ_Set_Start_Pointer(eIpNum, StartAddr);
    HAL_CMDQ_Set_End_Pointer(eIpNum, EndAddr);
    HAL_CMDQ_Write_Pointer(eIpNum, StartAddr);
    HAL_CMDQ_Reset(eIpNum);
    if (gCmdqDbgLvl & CMDQ_DBG_LVL_CMD)
    {
        CamOsPrintf("set cmd%d buffer from 0x%08x to 0x%08x\n", eIpNum, StartAddr, EndAddr);
    }
    return 0;
}

u32 _MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, u32 PhyBufAddr)
{
    u32 nOffSetSize;
    u32 nVirBufAddr;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv data error\n", __func__);
        return 0;
    }

    if (PhyBufAddr < pPrivData->tCmdqBuf.BufPhy)
    {
        CamOsPrintf("%s phy addr is ill(0x%08x-0x%08x)\n", __func__, PhyBufAddr, pPrivData->tCmdqBuf.BufPhy);
        return 0;
    }

    nOffSetSize = PhyBufAddr - pPrivData->tCmdqBuf.BufPhy;
    nVirBufAddr = pPrivData->tCmdqBuf.BufVir + nOffSetSize;
    return nVirBufAddr;
}

u32 _MDrvCmdqGetCmdqMiuNumber(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }

    if (pPrivData->tCmdqBuf.BufPhy >= 0x80000000)
    {
        pPrivData->tCmdqBuf.BufPhy -= 0x80000000;
        return 1;
    }
    return 0;
}

u32 _MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum)
{
    u32 s;
    u32 e;
    u32 r;
    u32 w;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRetVal = 0;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }
    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
            CamOsPrintf("%s force mode", __func__);
        return nCmdqNum;
    }
    s = (u32)pPrivData->tCmdqInfo.pBufStart;
    e = (u32)pPrivData->tCmdqInfo.pBufEnd;
    w = (u32)pPrivData->tCmdqInfo.pBufWrite;
    r = s;
    if (pPrivData->bFirstFireDone)
    {
        pPrivData->tCmdqInfo.pBufReadHw = (u8 *)HAL_CMDQ_Read_Pointer(pPrivData->nCmdqDrvIpId);
        r = (u32)pPrivData->tCmdqInfo.pBufReadHw << 4;
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_CMD)
            CamOsPrintf("%s ReadHw=0x%08x\n", __func__, r);
    }
    if (nCmdqNum & 0x1)
        nCmdqNum++;
    if (r > e || r < s)
    {
        CamOsPrintf("[CMDQ]check buf rdptr out of buffer range.(0x%x-0x%x-0x%x-0x%x)\n", s, e, w, r);
        return 0;
    }
    if (pPrivData->nCmdMode == CMDQ_RING_BUFFER_MODE)
    {
        if (w == r)
        {
            if (pPrivData->tCmdqInfo.nTotalCmdCount < nCmdqNum)
                return 0;
            return pPrivData->tCmdqInfo.nTotalCmdCount;
        }
        if (w < r)
        {
            nRetVal = (r - w) >> 3;
            if (nCmdqNum > nRetVal)
                return 0;
            return nRetVal;
        }
        if (w > r)
        {
            nRetVal = ((e - s - w + r) >> 3) + 1;
            if (nCmdqNum > nRetVal)
                return 0;
            return nRetVal;
        }
        CamOsPrintf("Internal cmdq error(0x%08x-0x%08x)!\n", w, r);
        return 0;
    }
    CamOsPrintf("We only support RING_BUFFER_MODE ONLY!\n");
    return 0;
}

u32 _MdrvCmdAddForbiddenTag(void *pPriv, u16 nTagValue)
{
    u32 i;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }

    for (i = 0; i < 128; i++)
    {
        if (pPrivData->nForbiddenTag[i] == 0)
        {
            pPrivData->nForbiddenTag[i] = nTagValue;
            break;
        }
    }
    return 0;
}

u32 _MdrvCmdCheckForbiddenTag(void *pPriv, u16 nTagValue)
{
    u32 i;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }

    for (i = 0; i < 128; i++)
    {
        if (pPrivData->nForbiddenTag[i] == nTagValue)
        {
            return 1;
        }
        if (pPrivData->nForbiddenTag[i] == 0)
        {
            return 0;
        }
    }
    return 0;
}

s32 _MdrvCmdCalcuTimeoutVlaue(u32 nTimens, u32 *pTimeBase, u32 *pTimeCount)
{
    u32 i;
    u32 min;
    u32 bfound;
    u32 nTotalNs;
    u32 nTempTimeDist;
    u32 nTempTimeCount;
    u32 nBestTimeCount;
    u32 nBestTimeBase;

    nTotalNs = gu32_mcu_clk * (nTimens / 1000) + (gu32_mcu_clk * (nTimens % 1000)) / 1000;
    if (nTotalNs == 0)
    {
        nBestTimeBase = 1;
        nBestTimeCount = 1;
    }
    else if (nTotalNs < 0x100000)
    {
        nBestTimeBase = 1;
        nBestTimeCount = nTotalNs;
    }
    else
    {
        min = 0xFFFFFFFF;
        bfound = 0;
        nBestTimeCount = 0xfffff;
        nBestTimeBase = 0xFF;
        for (i = 1; i < 0x100; i++)
        {
            nTempTimeCount = nTotalNs / i;
            if (nTempTimeCount < 0x100000)
            {
                nTempTimeDist = nTotalNs % i;
                if (i * nTempTimeCount >= nTotalNs)
                    nTempTimeDist = i * nTempTimeCount - nTotalNs;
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
            nBestTimeCount = 0xfffff;
            nBestTimeBase = 0xFF;
            CamOsPrintf("[CMDQ]<CalcuTimeoutVlaue>Warn! Check limitation of max timeout %dmhz\n", (0xFEFFF01 / gu32_mcu_clk) / 1000);
        }
    }
    *pTimeCount = nBestTimeCount;
    *pTimeBase = nBestTimeBase;
    return 0;
}

s32 _MdrvCmdCalcuPollTimeVlaue(u32 nTimens, u32 *pTimeWait, u32 *pTimeRiato)
{
    u32 i;
    u32 min;
    u32 nClk;
    u32 bfound;
    u32 nTotalNs;
    u32 nTempTimeDist;
    u32 nTempTimeCount;
    u32 nBestTimeCount;
    u32 nBestTimeBase;

    nClk = 10000 / gu32_mcu_clk;
    if (nTimens > 420000000)
        nTotalNs = (nTimens / nClk) * 10;
    else
        nTotalNs = (nTimens * 10) / nClk;
    if (nTotalNs == 0)
        nTotalNs = 1;
    min = 0xFFFFFFFF;
    bfound = 0;
    nBestTimeCount = 0xFFFF;
    nBestTimeBase = 0xFF;
    for (i = 0xFF; i > 0; i--)
    {
        nTempTimeCount = nTotalNs / (i + 1);
        if (nTempTimeCount < 0x10000)
        {
            nTempTimeDist = nTotalNs % (i + 1);
            if (i * nTempTimeCount >= nTotalNs)
                nTempTimeDist = i * nTempTimeCount + nTempTimeCount - nTotalNs;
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
        nBestTimeCount = 0xFFFF;
        nBestTimeBase = 0xFF;
        CamOsPrintf("[CMDQ]<PollTimeVlaue>Warn! Check limitation of max timeout %dmhz\n", (0xFEFFF01 / gu32_mcu_clk) / 1000);
    }
    *pTimeWait = nBestTimeCount;
    *pTimeRiato = nBestTimeBase;
    return 0;
}

inline u32 _MdrvCmdqCheckIsAbortTag(void *pPriv, u16 nTagValue)
{
    CamOsPrintf("%s not suport\n", __func__);
    return 0;
}

s32 _MDrvCmdqInsertOneCommand(void *pPriv, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f, u32 g, u32 h)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u8 *pVirBufwrite;

    if (gCmdqDbgLvl & CMDQ_DBG_LVL_CMD)
    {
        CamOsPrintf(" cmdq(%d) cmd=0x%02X -> |L| %02x %02x %02x %02x %02x %02x %02x %02x |H|\n", pPrivData->CmdqIpId, (h & 0xFF) >> 4, a, b, c, d, e, f, g, h);
    }
    pVirBufwrite = (u8 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, (u32)pPrivData->tCmdqInfo.pBufWrite);
    pVirBufwrite[0] = a;
    pVirBufwrite[1] = b;
    pVirBufwrite[2] = c;
    pVirBufwrite[3] = d;
    pVirBufwrite[4] = e;
    pVirBufwrite[5] = f;
    pVirBufwrite[6] = g;
    pVirBufwrite[7] = h;
    pPrivData->tCmdqInfo.pBufWrite += 8;
    pPrivData->tCmdqInfo.nCurCmdCount++;
    if (pPrivData->tCmdqInfo.pBufWrite >= pPrivData->tCmdqInfo.pBufEnd + 0x10)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_BUF)
        {
            CamOsPrintf(" cmdq write >= cmdq end(0x%08x-0x%08x)\n", (u32)pPrivData->tCmdqInfo.pBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd);
        }
        pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    }
    {
        DrvCmdqStatCmdType_e eCmdType;

        switch (h)
        {
            case CMDQ_CMD_NULL:
                eCmdType = DRVCMDQSTAT_CMDTYPE_NULL;
                break;
            case CMDQ_CMD_WRITE:
                eCmdType = DRVCMDQSTAT_CMDTYPE_WRITE;
                break;
            case CMDQ_CMD_WAIT:
                eCmdType = DRVCMDQSTAT_CMDTYPE_WAIT;
                break;
            case CMDQ_CMD_POLLEQ:
                eCmdType = DRVCMDQSTAT_CMDTYPE_POLLEQ;
                break;
            case CMDQ_CMD_POLLNEQ:
                eCmdType = DRVCMDQSTAT_CMDTYPE_POLLNEQ;
                break;
            default:
                eCmdType = DRVCMDQSTAT_CMDTYPE_INVALID;
                break;
        }
        DrvCmdqStatCmdCountIncrease(pPrivData->nCmdqDrvIpId, eCmdType, 1);
    }
    return 0;
}

s32 _MDrvCmdqInsertOneWriteCommand(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 u1;
    u32 DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8;
    u16 nWMask;
    u16 u16Bank;
    u8 u8addr;

    nWMask = ~write_mask;
    u16Bank = reg_addr >> 8;
    u8addr = (reg_addr & 0xFF) >> 1;
    u1 = (u16Bank << 7) | u8addr;
    DDR_1 = nWMask & 0xFF;
    DDR_2 = nWMask >> 8;
    DDR_3 = value & 0xFF;
    DDR_4 = value >> 8;
    DDR_5 = u1 & 0xFF;
    DDR_6 = (u1 >> 8) & 0xFF;
    DDR_7 = (u1 >> 16) & 0xFF;
    DDR_8 = CMDQ_CMD_WRITE;

    return _MDrvCmdqInsertOneCommand(pPriv, DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8);
}

s32 MdrvCmdqGetFreeId(s32 nCmdqId)
{
    int i;

    CamOsMutexLock(&tCmdqHalMutex);
    if (nCmdqId < 0)
    {
        for (i = 0; i < CMDQ_NUMBER_MAX; i++)
        {
            if (!(gCmdqFreeIdList & (1 << i)))
            {
                gCmdqFreeIdList |= (1 << i);
                CamOsMutexUnlock(&tCmdqHalMutex);
                return i;
            }
        }
    }
    else if (nCmdqId < CMDQ_NUMBER_MAX && !(gCmdqFreeIdList & (1 << nCmdqId)))
    {
        gCmdqFreeIdList |= (1 << nCmdqId);
        CamOsMutexUnlock(&tCmdqHalMutex);
        return nCmdqId;
    }
    CamOsMutexUnlock(&tCmdqHalMutex);
    return -1;
}

DRV_CMDQ_INT_ATR_e MdrvCmdq_GetIntAtr(void)
{
    return (DRV_CMDQ_INT_ATR_e)DRV_CMDQ_GetIntAtr();
}

void MdrvCmdqReleaseId(s32 nCmdqId)
{
    CamOsMutexLock(&tCmdqHalMutex);
    if (nCmdqId < CMDQ_NUMBER_MAX)
    {
        gCmdqFreeIdList &= ~(1 << nCmdqId);
    }
    CamOsMutexUnlock(&tCmdqHalMutex);
}

DRVCMDQ_RESULT MDrvCMDQSetTimerRatio(DrvCmdqIPSupport_e eIpNum, u32 time, u32 ratio)
{
    HAL_CMDQ_Set_Timer(eIpNum, time);
    HAL_CMDQ_Set_Ratio(eIpNum, ratio);
    return 0;
}

void MDrvCmdqSetBufInfo(CmdqInterfacePriv_t *pPrivData)
{
    u32 nStartAddr;
    u32 nEndaddr;
    u32 nMiuNum;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv data error\n", __func__);
        return;
    }

    if (pPrivData->tCmdqBuf.nBufSize == 0)
    {
        CamOsPrintf("%s priv CMDQ buffer empty\n", __func__);
        return;
    }

    nMiuNum = _MDrvCmdqGetCmdqMiuNumber(pPrivData);
    HAL_CMDQ_Set_MIU_SELECT(pPrivData->nCmdqDrvIpId, nMiuNum);

    pPrivData->tCmdqInfo.pBufReadHw = NULL;
    pPrivData->tCmdqInfo.pBufFireWriteHw = NULL;
    pPrivData->tCmdqInfo.pBufStart = (u8 *)pPrivData->tCmdqBuf.BufPhy;
    pPrivData->tCmdqInfo.pBufEnd = (u8 *)(pPrivData->tCmdqBuf.BufPhy + pPrivData->tCmdqBuf.nBufSize - 0x10);
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    pPrivData->tCmdqInfo.nTotalCmdCount =
        ((int)(pPrivData->tCmdqInfo.pBufEnd - pPrivData->tCmdqInfo.pBufStart) + 0x10) / 8;

    nStartAddr = (u32)pPrivData->tCmdqInfo.pBufStart >> 4;
    nEndaddr = (u32)pPrivData->tCmdqInfo.pBufEnd >> 4;
    _MDrvCmdqSetBuffer(pPrivData->nCmdqDrvIpId, nStartAddr, nEndaddr);
}

CmdqInterfacePriv_t *MDrvGetCmdqPrivateDataByCmdqId(DrvCcmdqId_e eCmdId)
{
    int i;
    u32 nDrvIpId = eCmdId;

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (gDrvCmdPriv[i].bUsed && gDrvCmdPriv[i].nCmdqDrvIpId == nDrvIpId)
        {
            return &gDrvCmdPriv[i];
        }
    }
    return NULL;
}

void MDrvRelesaeCmdqService(CmdqInterfacePriv_t *pPrivData)
{
    _MdrvDeInitCmdqPrivData(pPrivData);
}

void _MDrvCmdqStatusSingleIsr(u32 eIntNum, void *dev_id)
{
    int i;
    CmdqInterfacePriv_t *pPrivData = NULL;
    u16 u16IrqFlag;

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        pPrivData = &gDrvCmdPriv[i];
        if (pPrivData->bUsed)
        {
            u16IrqFlag = HAL_CMDQ_Read_FinalIrq_Status(pPrivData->nCmdqDrvIpId);
            if (u16IrqFlag)
            {
                break;
            }
        }
    }
    _MDrvCmdqStatusIsr(eIntNum, pPrivData);
}

void _MDrvCmdqStatusIsr(u32 eIntNum, void *dev_id)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)dev_id;
    u32 u32IrqFlag;
    u32 s, e, w, r;
    u32 pointer_fifo;
    CamOsTimespec_t tRes;

    if (!pPrivData)
    {
        CamOsPrintf("%s cmdq IRQ(%d) Unknow PrivData\n", __FUNCTION__, eIntNum);
        return;
    }

    u32IrqFlag = HAL_CMDQ_Read_FinalIrq_Status(pPrivData->nCmdqDrvIpId);
    HAL_CMDQ_Clear_IRQByFlag(pPrivData->nCmdqDrvIpId, u32IrqFlag);
    CamOsGetTimeOfDay(&tRes);

    if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
    {
        CamOsPrintf("[CMDQ]cmdq%d irq(%d) status(0x%x) time(%u-%u)\n", pPrivData->CmdqIpId, pPrivData->nCmdqIrq,
                    u32IrqFlag, tRes.nSec, tRes.nNanoSec);
    }

    if (u32IrqFlag & CMDQ_IRQ_ERR_MASK)
    {

        MDrvCmdqDumpIrqErr(pPrivData->CmdqIpId, u32IrqFlag);
        MDrvCmdqPrintfCrashCommand(pPrivData);

        s = (u32)pPrivData->tCmdqInfo.pBufStart;
        e = (u32)pPrivData->tCmdqInfo.pBufEnd;
        w = (u32)pPrivData->tCmdqInfo.pBufWrite;
        r = HAL_CMDQ_Read_Pointer(pPrivData->CmdqIpId) << 4;
        pointer_fifo = HAL_CMDQ_Buff_Read_Pointer(pPrivData->CmdqIpId);
        CamOsPrintf("[CMDQ]dram(s, e, w, r)=(0x%08x, 0x%08x, 0x%08x, 0x%08x) sram(w,r)=(%03d,%03d)\n", s, e, w, r,
                    pointer_fifo & 0x7F, (pointer_fifo >> 16) & 0x7F);
    }
}

void _MDrvCmdqHwDummyIsr(u32 eIntNum, void *dev_id)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)dev_id;

    if (!pPrivData)
    {
        CamOsPrintf("%s cmdq IRQ(%d) Unknow PrivData\n", __FUNCTION__, eIntNum);
        return;
    }

    HAL_CMDQ_Clear_HwDummy_Register(pPrivData->nCmdqDrvIpId);
    CamOsPrintf("HwDummyIsr cmdq(%d)\n", pPrivData->nCmdqDrvIpId);
}

char aCmdqDevName[2][12];
char aDummyDevName[2][12];
CmdqInterfacePriv_t *MDrvCmdqInit(DrvCcmdqId_e eCmdId)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 nIrqNum;
    u32 nReadyRetry;
    u16 nDummyRegValue;
    int i;

    if (!_gInitPrivData)
    {
        _gInitPrivData = 1;
        _MdrvInitCmdqPrivData();
        for (i = 0; i < CMDQ_NUMBER_MAX; i++)
        {
            HAL_CMDQ_SetBank(i, CMDQ_RIU_BASE);
            HAL_CMDQ_Clear_IRQByFlag(i, CMDQ_IRQ_ERR_MASK);
            HAL_CMDQ_SetISRMSK(i, 0xFFFF);
        }
        HAL_CMDQ_Set_Engine_Number(CMDQ_NUMBER_MAX);
    }
    gu32_mcu_clk = DrvCmdqGetClk(eCmdId);
    if (gu32_mcu_clk == 0)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d-%d)\n", __func__, eCmdId, eCmdId);
        gu32_mcu_clk = CMDQ_DEFAULT_MCU_CLK;
    }
    if (gCmdqDbgLvl & CMDQ_DBG_LVL_CMD)
        CamOsPrintf("%s cmdq%d get clk=%d \n", __func__, eCmdId, gu32_mcu_clk);
    nIrqNum = DrvCmdqGetIrqNum(eCmdId);
    pPrivData = _MdrvGetCmdqPrivData(eCmdId, eCmdId);
    if (!pPrivData)
    {
        CamOsPrintf("%s priv data error(%d-%d)\n", __func__, eCmdId, eCmdId);
        return NULL;
    }
    pPrivData->nCmdqIrq = nIrqNum;
    if (gCmdqEarlyRunId & (1 << eCmdId))
    {
        nReadyRetry = 10000;
        while (1)
        {
            nDummyRegValue = MDrvCmdqReadDummyRegister(pPrivData);
            if (nDummyRegValue == CMDQ_EARLY_RUN_DONE)
            {
                gCmdqEarlyRunId &= ~(1 << eCmdId);
                CamOsPrintf("[%s] CMDQ reg=0x%X, EarlyInit done \n", __FUNCTION__, nDummyRegValue);
                break;
            }
            if (!(gCmdqEarlyRunId & (1 << eCmdId)))
            {
                break;
            }
            CamOsMsSleep(1);
            nReadyRetry--;
            if (nReadyRetry == 0)
            {
                CamOsPrintf("\033[35mCMDQ %d early run not finish!!\033[m\n", eCmdId);
                pPrivData->bUsed = 0;
                return NULL;
            }
        }
    }
    HAL_CMDQ_Enable(pPrivData->nCmdqDrvIpId);
    MDrvCmdDbgPause(pPrivData->nCmdqDrvIpId);
    MDrvCmdDbgContinue(pPrivData->nCmdqDrvIpId);
    if (!HAL_CMDQ_Set_Mode(pPrivData->nCmdqDrvIpId, pPrivData->nCmdMode))
    {
        _MdrvDeInitCmdqPrivData(pPrivData);
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return NULL;
    }
    MDrvCMDQSetTimerRatio(pPrivData->nCmdqDrvIpId, 0xFF, 0xF);
    HAL_CMDQ_Reset_Soft_Interrupt(pPrivData->nCmdqDrvIpId);
    HAL_CMDQ_Clear_IRQByFlag(pPrivData->nCmdqDrvIpId, CMDQ_IRQ_ERR_MASK);
    HAL_CMDQ_SetISRMSK(pPrivData->nCmdqDrvIpId, 0xEAFF);
    if (gCMDQ_Int_Attribute == E_MHAL_CMDQ_INTATR_SINGLE)
    {
        if (!_gRequestIrqServ)
        {
            _gRequestIrqServ = 1;
            sprintf(aCmdqDevName[eCmdId], "cmdq%d", eCmdId);
            if (CamOsIrqRequest(nIrqNum, _MDrvCmdqStatusSingleIsr, aCmdqDevName[eCmdId], NULL))
            {
                CamOsPrintf("CMDQ request irq(%d) fail*\n", nIrqNum);
                return NULL;
            }
            CamOsIrqDisable(nIrqNum);
            CamOsIrqEnable(nIrqNum);
        }
    }
    else if (gCMDQ_Int_Attribute == E_MHAL_CMDQ_INTATR_SEPERATE)
    {
        sprintf(aCmdqDevName[eCmdId], "cmdq%d", eCmdId);
        if (CamOsIrqRequest(nIrqNum, _MDrvCmdqStatusIsr, aCmdqDevName[eCmdId], pPrivData))
        {
            _MdrvDeInitCmdqPrivData(pPrivData);
            CamOsPrintf("CMDQ request irq(%d) fail#\n", nIrqNum);
            return NULL;
        }
        CamOsIrqDisable(nIrqNum);
        CamOsIrqEnable(nIrqNum);
    }
    DrvCmdqStatClear(eCmdId);
    return pPrivData;
}

u32 MDrvCmdqGetCurrentCmdqNumber(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }
    return pPrivData->tCmdqInfo.nCurCmdCount;
}

u32 MDrvCmdqGetAvailCmdqNumber(void *pPriv)
{
    u32 s;
    u32 e;
    u32 r;
    u32 w;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }
    s = (u32)pPrivData->tCmdqInfo.pBufStart;
    e = (u32)pPrivData->tCmdqInfo.pBufEnd;
    w = (u32)pPrivData->tCmdqInfo.pBufWrite;
    r = s;
    if (pPrivData->bFirstFireDone)
    {
        pPrivData->tCmdqInfo.pBufReadHw = (u8 *)HAL_CMDQ_Read_Pointer(pPrivData->nCmdqDrvIpId);
        r = (u32)pPrivData->tCmdqInfo.pBufReadHw * 16;
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_CMD)
            CamOsPrintf("%s ReadHw=0x%08x\n", __func__, r);
    }
    if (r > e || r < s)
    {
        CamOsPrintf("rdptr out of buffer range.(0x%x-0x%x-0x%x)\n", s, e, r);
        return 0;
    }
    if (pPrivData->nCmdMode == CMDQ_RING_BUFFER_MODE)
    {
        if (w == r)
            return pPrivData->tCmdqInfo.nTotalCmdCount;
        if (w < r)
            return (r - w) >> 3;
        if (w > r)
            return ((e - s - w + r) >> 3) + 1;
        CamOsPrintf("Internal cmdq error(0x%08x-0x%08x)!\n", w, r);
        return 0;
    }
    CamOsPrintf("We only support RING_BUFFER_MODE ONLY!\n");
    return 0;
}

u32 MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum)
{
    u32 uVar1;
    int iVar2;
    u32 a3;
    u32 a2;
    u32 a4;

    if (pPriv == NULL)
    {
        CamOsPrintf("%s priv is NULL\n",__func__);
        uVar1 = 0;
    }
    else
    {
        uVar1 = nCmdqNum;
        if ((*(char *)((int)pPriv + 0xc) == 0) && (uVar1 = _MDrvCmdqCheckBufferAvail(pPriv,nCmdqNum), uVar1 == 0))
        {
            iVar2 = 0x97;
            do
            {
                CamOsMsSleep(10);
                iVar2 = iVar2 + -1;
                if (iVar2 == 0)
                {
                    CamOsPrintf("%s Wait cmdq buffer TimeOut(%d)\n",__func__,nCmdqNum);
                    iVar2 = *(int *)((int)pPriv + 4);
                    a2 = *(u32 *)((int)pPriv + 0x58);
                    a3 = *(u32 *)((int)pPriv + 0x5c);
                    a4 = *(u32 *)((int)pPriv + 0x60);
                    uVar1 = HAL_CMDQ_Read_Pointer(*(HALCmdqIPSupport_e *)((int)pPriv + 8));
                    CamOsPrintf("CMDQ(%d): (s, e, w, r)=(0x%08x, 0x%08x, 0x%08x, 0x%08x) , nCurCmdCount =%d \n" ,iVar2,a2,a3,a4,uVar1,*(int *)((int)pPriv + 0x70));
                    CamOsPrintf("CMDQ(%d): bFirstFireDone=%d\n",*(int *)((int)pPriv + 4), (u32)*(u8 *)((int)pPriv + 1));
                    MDrvCmdqPrintfCrashCommand(pPriv);
                    dump_stack();
                    return 0;
                }
                uVar1 = _MDrvCmdqCheckBufferAvail(pPriv,nCmdqNum);
            } while (uVar1 == 0);
        }
    }
    return uVar1;
}

s32 MDrvCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 u1;
    u32 nCmdcnt;
    u32 DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8;
    u16 nWMask;
    u16 u16Bank;
    u8 u8addr;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        volatile u16 *pReg = (volatile u16 *)pPrivData->nCmdqRiuBase;

        pReg[reg_addr] = (pReg[reg_addr] & ~write_mask) | (value & write_mask);
        return 0;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nWMask = ~write_mask;
    nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, nCmdcnt);
        MDrvCmdqPrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    u16Bank = reg_addr >> 8;
    u8addr = (reg_addr & 0xFF) >> 1;
    u1 = (u16Bank << 7) | u8addr;
    DDR_1 = nWMask & 0xFF;
    DDR_2 = nWMask >> 8;
    DDR_3 = value & 0xFF;
    DDR_4 = value >> 8;
    DDR_5 = u1 & 0xFF;
    DDR_6 = (u1 >> 8) & 0xFF;
    DDR_7 = (u1 >> 16) & 0xFF;
    DDR_8 = CMDQ_CMD_WRITE;
    _MDrvCmdqInsertOneCommand(pPrivData, DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

u32 MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size)
{
    MHAL_CMDQ_MultiCmdBufMask_t *_u32MultiCmdBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        volatile u16 *pReg;

        for (idx = 0; idx < u16Size; idx++)
        {
            pReg = (volatile u16 *)pPrivData->nCmdqRiuBase;
            pReg[_u32MultiCmdBuf[idx].u32RegAddr] = (pReg[_u32MultiCmdBuf[idx].u32RegAddr] & ~_u32MultiCmdBuf[idx].u16Mask) | (_u32MultiCmdBuf[idx].u16RegValue & _u32MultiCmdBuf[idx].u16Mask);
        }
        return 0;
    }
    nCmdcntRemain = u16Size;
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    do
    {
        nCmdcnt = _MDrvCmdqCheckBufferAvail(pPrivData, 1);
        if (nCmdcnt > 4)
            nCmdcnt -= 4;
        else
            nCmdcnt = 0;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcntRemain > nCmdcnt)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcnt == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        _u32MultiCmdBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask + (u16Size - nCmdcntRemain);
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            _MDrvCmdqInsertOneWriteCommand(pPrivData, _u32MultiCmdBuf[idx].u32RegAddr, _u32MultiCmdBuf[idx].u16RegValue, _u32MultiCmdBuf[idx].u16Mask);
        }
        nCmdcntRemain -= nCmdcntThis;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

s32 MDrvCmdqWriteCommand(void *pPriv, u32 reg_addr, u16 value)
{
    int iVar1;

    iVar1 = MDrvCmdqWriteCommandMask(pPriv,reg_addr,value,0xffff);
    return iVar1;
}

u32 MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, u16 u16Size)
{
    MHAL_CMDQ_MultiCmdBuf_t *_u32MultiCmdBuf = (MHAL_CMDQ_MultiCmdBuf_t *)u32MultiCmdBuf;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            ((volatile u16 *)pPrivData->nCmdqRiuBase)[_u32MultiCmdBuf[idx].u32RegAddr] = _u32MultiCmdBuf[idx].u32RegValue;
        }
        return 0;
    }
    nCmdcntRemain = u16Size;
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    do
    {
        nCmdcnt = _MDrvCmdqCheckBufferAvail(pPrivData, 1);
        if (nCmdcnt > 4)
            nCmdcnt -= 4;
        else
            nCmdcnt = 0;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcntRemain > nCmdcnt)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcnt == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        _u32MultiCmdBuf = (MHAL_CMDQ_MultiCmdBuf_t *)u32MultiCmdBuf + (u16Size - nCmdcntRemain);
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            _MDrvCmdqInsertOneWriteCommand(pPrivData, _u32MultiCmdBuf[idx].u32RegAddr, _u32MultiCmdBuf[idx].u32RegValue, 0xFFFF);
        }
        nCmdcntRemain -= nCmdcntThis;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

s32 MDrvCmdqClearTriggerEvent(void *pPriv, u16 u16Event)
{
    u32 u1;
    u32 nClrTriAdr;
    u32 nCmdcnt;
    u32 i;
    u32 DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8;
    u16 u16Bank;
    u8 u8addr;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData->bForceRIU)
    {
        CamOsMutexLock(&pPrivData->tCmdqMutex);
        nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 4);
        if (nCmdcnt == 0)
        {
            CamOsPrintf("%s cmdq buffer isn't available(%d-%d)\n", __func__, nCmdcnt, 4);
            CamOsMutexUnlock(&pPrivData->tCmdqMutex);
            return -1;
        }
        nClrTriAdr = HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
        u16Bank = nClrTriAdr >> 8;
        u8addr = (nClrTriAdr & 0xFF) >> 1;
        u1 = (u16Bank << 7) | u8addr;
        DDR_1 = 0;
        DDR_2 = 0;
        DDR_3 = u16Event & 0xFF;
        DDR_4 = u16Event >> 8;
        DDR_5 = u1 & 0xFF;
        DDR_6 = (u1 >> 8) & 0xFF;
        DDR_7 = (u1 >> 16) & 0xFF;
        DDR_8 = CMDQ_CMD_WRITE;
        for (i = 0; i < 4; i++)
        {
            _MDrvCmdqInsertOneCommand(pPrivData, DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8);
        }
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    }
    return 0;
}

static char _MDrvCmdqCMDStr[5][8] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ"};

void MDrvCmdqAnalysisCrashCommand(u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit, u32 command_15_0_bit, bool dump_mode)
{
    u32 uBank;
    u32 uOffset;
    u32 uValue;
    u32 uWMask;
    u16 uTriggerBus;
    u32 uTriggerBusBits;
    char timeout_str[18] = " command timeout.";

    if (dump_mode)
    {
        timeout_str[0] = ':';
        timeout_str[1] = '\0';
    }
    switch (command_63_56_bit >> 8)
    {
        case CMDQ_CMD_WRITE:
            uBank = ((((command_63_56_bit & 0xFF) << 16) + command_55_32_bit) >> 7) & 0xFFFF;
            uOffset = (((command_63_56_bit & 0xFF) << 16) + command_55_32_bit) & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mWrite%s    Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n", timeout_str, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_WAIT:
            uTriggerBus = ~command_15_0_bit;
            uTriggerBusBits = 0;
            while (uTriggerBus)
            {
                uTriggerBus >>= 1;
                uTriggerBusBits++;
            }
            CamOsPrintf("[CMDQ]\033[35mWait%s Trigger_Bus Bit [%d] Event [%s]\033[m\n", timeout_str, uTriggerBusBits - 1, HAL_CMDQ_GetTrigEventStr(uTriggerBusBits - 1));
            break;
        case CMDQ_CMD_POLLEQ:
            uBank = ((((command_63_56_bit & 0xFF) << 16) + command_55_32_bit) >> 7) & 0xFFFF;
            uOffset = (((command_63_56_bit & 0xFF) << 16) + command_55_32_bit) & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mPoll eq%s  Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n", timeout_str, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_POLLNEQ:
            uBank = ((((command_63_56_bit & 0xFF) << 16) + command_55_32_bit) >> 7) & 0xFFFF;
            uOffset = (((command_63_56_bit & 0xFF) << 16) + command_55_32_bit) & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mPoll neq%s Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n", timeout_str, uBank, uOffset, uValue, uWMask);
            break;
        default:
            CamOsPrintf("[CMDQ]\033[35mUnknown command\033[m\n");
            break;
    }
}

void MDrvCmdqPrintfCrashCommand(void *pPriv)
{
    u32 Command_15_0_bit;
    u32 Command_31_16_bit;
    u32 Command_55_32_bit;
    u32 Command_63_56_bit;
    u32 cmd, dbg, adr, dat, mask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    int i;
    u16 u16RegData;
    u8 u8Event;
    u32 u1;
    u16 u16Bank;
    u8 u8Addr;
    u32 u32RegAddr;

    Command_15_0_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0);
    Command_31_16_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x10000);
    Command_55_32_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x20000);
    Command_63_56_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x30000);

    cmd = (Command_63_56_bit & 0xF000) >> 12;
    if (cmd == 0xB)
        cmd = 4;
    dbg = (Command_63_56_bit & 0xF00) >> 8;
    adr = (((Command_63_56_bit & 0xFF) << 16) | Command_55_32_bit) << 1;
    dat = Command_31_16_bit;
    mask = Command_15_0_bit;
    CamOsPrintf("[CMDQ]\033[35mCmd:%s, dbg:%x, adr:%06x, dat:%04x, mask:%04x \033[m\n", _MDrvCmdqCMDStr[cmd], dbg, adr, dat, mask);
    MDrvCmdqAnalysisCrashCommand(Command_63_56_bit, Command_55_32_bit, Command_31_16_bit, Command_15_0_bit, false);

    CamOsPrintf("[CMDQ] Parsing from Debug Log\n");
    u16RegData = CMDQ_REG16(CMDQ_DBG_REG_BANK, gMHalRegCmdqFreeDummy[pPrivData->nCmdqDrvIpId]);
    if ((u16RegData & 0xF0) == CMDQ_CMD_WAIT)
    {
        u8Event = u16RegData >> 8;
        Command_15_0_bit = 0;
        for (i = 0; i < 16; i++)
        {
            if (gstMHALCmd0TrigEvt[i].eTrigEvnt == u8Event)
                Command_15_0_bit = (u16)~gstMHALCmd0TrigEvt[i].nBitMask;
        }
        MDrvCmdqAnalysisCrashCommand(CMDQ_CMD_WAIT << 8, 0, 0, Command_15_0_bit, false);
    }
    else if ((u16RegData & 0xF0) == CMDQ_CMD_POLLEQ)
    {
        u32RegAddr = CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PEQ_HADR[pPrivData->nCmdqDrvIpId]) << 16;
        u32RegAddr |= CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PEQ_LADR[pPrivData->nCmdqDrvIpId]);
        u16Bank = u32RegAddr >> 8;
        u8Addr = (u32RegAddr & 0xFF) >> 1;
        u1 = (u16Bank << 7) | u8Addr;
        Command_63_56_bit = (CMDQ_CMD_POLLEQ << 8) | (u1 >> 16);
        Command_55_32_bit = u1 & 0xFFFF;
        Command_31_16_bit = CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PEQ_Value[pPrivData->nCmdqDrvIpId]);
        Command_15_0_bit = (u16)~CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PEQ_Mask[pPrivData->nCmdqDrvIpId]);
        MDrvCmdqAnalysisCrashCommand(Command_63_56_bit, Command_55_32_bit, Command_31_16_bit, Command_15_0_bit, false);
    }
    else if ((u16RegData & 0xF0) == CMDQ_CMD_POLLNEQ)
    {
        u32RegAddr = CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PNEQ_HADR[pPrivData->nCmdqDrvIpId]) << 16;
        u32RegAddr |= CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PNEQ_LADR[pPrivData->nCmdqDrvIpId]);
        u16Bank = u32RegAddr >> 8;
        u8Addr = (u32RegAddr & 0xFF) >> 1;
        u1 = (u16Bank << 7) | u8Addr;
        Command_63_56_bit = (CMDQ_CMD_POLLNEQ << 8) | (u1 >> 16);
        Command_55_32_bit = u1 & 0xFFFF;
        Command_31_16_bit = CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PNEQ_Value[pPrivData->nCmdqDrvIpId]);
        Command_15_0_bit = (u16)~CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PNEQ_Mask[pPrivData->nCmdqDrvIpId]);
        MDrvCmdqAnalysisCrashCommand(Command_63_56_bit, Command_55_32_bit, Command_31_16_bit, Command_15_0_bit, false);
    }
}

s32 MDrvCmdqPollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq)
{
    u32 u1;
    u32 DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8;
    u16 nWMask;
    u32 nCmdcnt;
    u16 u16Bank;
    u8 u8addr;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
            CamOsPrintf("%s force mode", __func__);
        return 0;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = MDrvCmdqCheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    nWMask = ~write_mask;
    u16Bank = reg_addr >> 8;
    u8addr = (reg_addr & 0xFF) >> 1;
    u1 = (u16Bank << 7) | u8addr;
    DDR_1 = nWMask & 0xFF;
    DDR_2 = nWMask >> 8;
    DDR_3 = value & 0xFF;
    DDR_4 = value >> 8;
    DDR_5 = u1 & 0xFF;
    DDR_6 = (u1 >> 8) & 0xFF;
    DDR_7 = (u1 >> 16) & 0xFF;
    if (bPollEq)
        DDR_8 = CMDQ_CMD_POLLEQ;
    else
        DDR_8 = CMDQ_CMD_POLLNEQ;
    _MDrvCmdqInsertOneCommand(pPrivData, DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MDrvCmdqPollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq, u32 nTimeNs)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTimeBase;
    u32 nTimeCount;

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
            CamOsPrintf("%s force mode", __func__);
        return 0;
    }
    _MdrvCmdCalcuTimeoutVlaue(nTimeNs, &nTimeBase, &nTimeCount);
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, nTimeCount & 0xFFFF, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, ((nTimeBase & 0xFF) << 8) | ((nTimeCount >> 16) & 0xF), 0xFFFF);
    if (MDrvCmdqPollEqCommandMask(pPrivData, reg_addr, value, write_mask, bPollEq) != 0)
        return -1;
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, 0xFFFF, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, 0xFF0F, 0xFFFF);
    return 0;
}

s32 MDrvCmdqWaitCommand(void *pPriv, u8 nTrigEvnt)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8;
    u32 nBitMask;
    u16 nMask;

    if (pPrivData->bForceRIU)
    {
        CamOsPrintf("wait cmd no support RIU mode\n");
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if (!MDrvCmdqCheckBufferAvail(pPrivData, 1))
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, 0);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nBitMask = HAL_CMDQ_Get_Phy_TrigEvnt(pPrivData->nCmdqDrvIpId, nTrigEvnt);
    if (nBitMask == 0xFFFF)
    {
        CamOsPrintf("%s cmdq event isn't support (0x%x)\n", __func__, nTrigEvnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nMask = ~nBitMask;
    DDR_1 = nMask & 0xFF;
    DDR_2 = nMask >> 8;
    DDR_3 = 0;
    DDR_4 = 0;
    DDR_5 = 0;
    DDR_6 = 0;
    DDR_7 = 0;
    DDR_8 = CMDQ_CMD_WAIT;
    _MDrvCmdqInsertOneCommand(pPrivData, DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    MDrvCmdqClearTriggerEvent(pPrivData, nBitMask);
    return 0;
}

s32 MDrvCmdqDummyCommand(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8;

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if (!MDrvCmdqCheckBufferAvail(pPrivData, 1))
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, 0);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    DDR_1 = 0xFF;
    DDR_2 = 0xFF;
    DDR_3 = 0;
    DDR_4 = 0;
    DDR_5 = 0;
    DDR_6 = 0;
    DDR_7 = 0;
    DDR_8 = CMDQ_CMD_NULL;
    _MDrvCmdqInsertOneCommand(pPrivData, DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MDrvCmdqKickOfftCommandByRiu(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTmpBufWrite;
    u32 nTmpBufNum;
    u16 nIrqStatus;

    if ((u32)pPrivData->tCmdqInfo.pBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10 || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart && pPrivData->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n", pPrivData->nCmdqDrvIpId, (u32)pPrivData->tCmdqInfo.pBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd, (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
        dump_stack();
    }
    else
    {
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    }
    if (nTmpBufWrite & 0xF)
    {
        if (!MDrvCmdqGetAvailCmdqNumber(pPrivData))
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __func__, 0);
            return -1;
        }
        _MDrvCmdqInsertOneCommand(pPrivData, 0xFF, 0xFF, 0, 0, 0, 0, 0, CMDQ_CMD_NULL);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    }
    nIrqStatus = HAL_CMDQ_Read_Irq_Status(pPrivData->nCmdqDrvIpId);
    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __func__, pPrivData->nCmdqDrvIpId, nIrqStatus);
        MDrvCmdqDumpIrqErr(pPrivData->nCmdqDrvIpId, nIrqStatus);
        return -1;
    }
    nTmpBufNum = pPrivData->tCmdqInfo.nCurCmdCount;
    pPrivData->tCmdqInfo.pBufLastFireWriteHw = pPrivData->tCmdqInfo.pBufFireWriteHw;
    pPrivData->tCmdqInfo.pBufFireWriteHw = (u8 *)(nTmpBufWrite >> 4);
    DrvCmdqStatKickInfoPut(pPrivData->nCmdqDrvIpId, nTmpBufWrite, nTmpBufNum);
    pPrivData->bFirstFireDone = 1;
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    _MdrvCmdqDcacheFlush(pPrivData->tCmdqBuf.BufVir, pPrivData->tCmdqBuf.nBufSize);
    HAL_CMDQ_Write_Pointer(pPrivData->nCmdqDrvIpId, (u32)pPrivData->tCmdqInfo.pBufFireWriteHw);
    HAL_CMDQ_Start(pPrivData->nCmdqDrvIpId);
    return nTmpBufNum;
}

s32 MDrvCmdqKickOfftCommandByTag(void *pPriv, u16 nTagValue)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTmpBufWrite;
    u32 nTmpBufNum;
    u16 nIrqStatus;

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
            CamOsPrintf("%s force mode", __func__);
        return 0;
    }
    if (!_MdrvCmdqCheckIsAbortTag(pPrivData, nTagValue))
    {
        CamOsMutexLock(&pPrivData->tCmdqMutex);
        if ((u32)pPrivData->tCmdqInfo.pBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10 || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart && pPrivData->tCmdqInfo.pBufReadHw))
        {
            CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n", pPrivData->nCmdqDrvIpId, (u32)pPrivData->tCmdqInfo.pBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd, (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
            nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
            dump_stack();
        }
        else
        {
            nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
        }
        if (nTmpBufWrite & 0xF)
        {
            if (!MDrvCmdqGetAvailCmdqNumber(pPrivData))
            {
                CamOsPrintf("%s no more cmdq(%d)\n", __func__, 0);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return -1;
            }
            _MDrvCmdqInsertOneCommand(pPrivData, 0xFF, 0xFF, 0, 0, 0, 0, 0, CMDQ_CMD_NULL);
            nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
        }
        nIrqStatus = HAL_CMDQ_Read_Irq_Status(pPrivData->nCmdqDrvIpId);
        if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
        {
            CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __func__, pPrivData->nCmdqDrvIpId, nIrqStatus);
            MDrvCmdqDumpIrqErr(pPrivData->nCmdqDrvIpId, nIrqStatus);
            CamOsMutexUnlock(&pPrivData->tCmdqMutex);
            return -1;
        }
        nTmpBufNum = pPrivData->tCmdqInfo.nCurCmdCount;
        pPrivData->tCmdqInfo.pBufLastFireWriteHw = pPrivData->tCmdqInfo.pBufFireWriteHw;
        pPrivData->tCmdqInfo.pBufFireWriteHw = (u8 *)(nTmpBufWrite >> 4);
        DrvCmdqStatKickInfoPut(pPrivData->nCmdqDrvIpId, nTmpBufWrite, nTmpBufNum);
        pPrivData->bFirstFireDone = 1;
        pPrivData->tCmdqInfo.nCurCmdCount = 0;
        _MdrvCmdqDcacheFlush(pPrivData->tCmdqBuf.BufVir, pPrivData->tCmdqBuf.nBufSize);
        HAL_CMDQ_Write_Pointer(pPrivData->nCmdqDrvIpId, (u32)pPrivData->tCmdqInfo.pBufFireWriteHw);
        HAL_CMDQ_Start(pPrivData->nCmdqDrvIpId);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return nTmpBufNum;
    }
    return 0;
}

s32 MDrvCmdqKickOfftCommand(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTmpBufWrite;
    u32 nTmpBufNum;
    u16 nIrqStatus;
    u32 retry;

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
            CamOsPrintf("%s force mode", __func__);
        return 0;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if ((u32)pPrivData->tCmdqInfo.pBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10 || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart && pPrivData->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n", pPrivData->nCmdqDrvIpId, (u32)pPrivData->tCmdqInfo.pBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd, (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
        dump_stack();
    }
    else
    {
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    }
    if (nTmpBufWrite & 0xF)
    {
        if (!MDrvCmdqGetAvailCmdqNumber(pPrivData))
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __func__, 0);
            CamOsMutexUnlock(&pPrivData->tCmdqMutex);
            return -1;
        }
        _MDrvCmdqInsertOneCommand(pPrivData, 0xFF, 0xFF, 0, 0, 0, 0, 0, CMDQ_CMD_NULL);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    }
    for (retry = 0; retry < 2; retry++)
    {
        nIrqStatus = HAL_CMDQ_Read_FinalIrq_Status(pPrivData->nCmdqDrvIpId);
        if (!(nIrqStatus & CMDQ_IRQ_ERR_MASK))
            break;
    }
    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __func__, pPrivData->nCmdqDrvIpId, nIrqStatus);
        MDrvCmdqDumpIrqErr(pPrivData->nCmdqDrvIpId, nIrqStatus);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    nTmpBufNum = pPrivData->tCmdqInfo.nCurCmdCount;
    pPrivData->tCmdqInfo.pBufLastFireWriteHw = pPrivData->tCmdqInfo.pBufFireWriteHw;
    pPrivData->tCmdqInfo.pBufFireWriteHw = (u8 *)(nTmpBufWrite >> 4);
    DrvCmdqStatKickInfoPut(pPrivData->nCmdqDrvIpId, nTmpBufWrite, nTmpBufNum);
    pPrivData->bFirstFireDone = 1;
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    _MdrvCmdqDcacheFlush(pPrivData->tCmdqBuf.BufVir, pPrivData->tCmdqBuf.nBufSize);
    HAL_CMDQ_Write_Pointer(pPrivData->nCmdqDrvIpId, (u32)pPrivData->tCmdqInfo.pBufFireWriteHw);
    HAL_CMDQ_Start(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nTmpBufNum;
}

s32 MDrvCmdqCmdDelay(void *pPriv, u32 nTimens)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTimeBase;
    u32 nTimeCount;
    u32 nRegValue;
    u32 nSetJumpTimeValue;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
            CamOsPrintf("%s force mode", __func__);
        return 0;
    }
    _MdrvCmdCalcuTimeoutVlaue(nTimens, &nTimeBase, &nTimeCount);
    if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
        CamOsPrintf("[CMDQ]delay cmd%d (%u)ns (%u-%u)\n", pPrivData->nCmdqDrvIpId, nTimens, nTimeBase, nTimeCount);

    nRegValue = gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50;
    nSetJumpTimeValue = nTimeCount & 0xFFFF;
    MDrvCmdqWriteCommand(pPrivData, nRegValue, nSetJumpTimeValue);
    nRegValue = gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52;
    nSetJumpTimeValue = ((nTimeBase & 0xFF) << 8) | ((nTimeCount >> 16) & 0xF) | 0x80;
    MDrvCmdqWriteCommand(pPrivData, nRegValue, nSetJumpTimeValue);
    MDrvCmdqPollEqCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x02, 0xFFFF, 0xFFFF, true);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, 0xFFFF);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, 0xFF0F);
    return 0;
}

bool MDrvCmdqIsIdle(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    bool bRetV;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return false;
    }
    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
            CamOsPrintf("%s force mode", __func__);
        return true;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    bRetV = HAL_CMDQ_Read_Idle_Done(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return bRetV;
}

u16 MDrvCmdqReadIrqStatus(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u16 nRetValue;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nRetValue = HAL_CMDQ_Read_Irq_Status(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nRetValue;
}

s32 MDrvCmdqResetEngine(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return -1;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    pPrivData->tCmdqInfo.pBufReadHw = NULL;
    pPrivData->tCmdqInfo.pBufFireWriteHw = NULL;
    pPrivData->bFirstFireDone = 0;
    MDrvCmdDbgPause(pPrivData->nCmdqDrvIpId);
    MDrvCmdDbgContinue(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

void MDrvCmdqResetAll(void)
{
    HAL_CMDQ_Reset_All();
}

void MDrvCmdqSetWeight(void *pPriv, u32 nWeight)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    HAL_CMDQ_SetWeight(pPrivData->nCmdqDrvIpId, nWeight);
}

inline s32 MDrvAbortCmdqCommand(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
        {
            CamOsPrintf("%s force mode", __func__);
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    pPrivData->tCmdqInfo.pBufWrite = (u8 *)((u32)pPrivData->tCmdqInfo.pBufFireWriteHw << 4);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MDrvCmdqWriteDummyCmdForRiu(void *pPriv, u16 nValue)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nDumyAdr;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return -1;
    }

    nDumyAdr = HAL_CMDQ_Get_Dummy_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
    if (MDrvCmdqWriteCommandMask(pPrivData, nDumyAdr, nValue, 0xFFFF) < 0)
    {
        CamOsPrintf("%s write cmdq dummy error\n", __func__);
        return -1;
    }
    return 0;
}

s32 MDrvCmdqWriteDummyRegister(void *pPriv, u16 nValue)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nDumyAdr;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        if (HAL_CMDQ_Write_Dummy_Register(pPrivData->nCmdqDrvIpId, nValue) < 0)
        {
            CamOsPrintf("%s write dummy error\n", __func__);
            return -1;
        }
        return 0;
    }

    nDumyAdr = HAL_CMDQ_Get_Dummy_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
    if (MDrvCmdqWriteCommandMask(pPrivData, nDumyAdr, nValue, 0xFFFF) < 0)
    {
        CamOsPrintf("%s write cmdq dummy error\n", __func__);
        return -1;
    }
    return 0;
}

u32 MDrvGetDummyRegisterRiuAddr(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRetValue;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0xFFFFFFFF;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nRetValue = HAL_CMDQ_Get_Dummy_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nRetValue;
}

u16 MDrvCmdqReadDummyRegister(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }
    return HAL_CMDQ_Read_Dummy_Register(pPrivData->nCmdqDrvIpId);
}

void MDrvCmdDbgWriteDummy(void *pPriv, u32 value)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    HAL_CMDQ_Write_Dummy_Register(pPrivData->nCmdqDrvIpId, value);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
}

u32 MDrvCmdDbgReadDummy(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRetValue;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nRetValue = HAL_CMDQ_Read_Dummy_Register(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nRetValue;
}

void MDrvCmdDbgPause(DrvCmdqIPSupport_e eIpNum)
{
    HAL_CMDQ_Reset2(eIpNum, false);
}

void MDrvCmdDbgContinue(DrvCmdqIPSupport_e eIpNum)
{
    HAL_CMDQ_Reset2(eIpNum, true);
}

void MDrvCmdqDumpContext(void)
{
    int i;
    u32 s;
    u32 e;
    u32 w;
    u32 r;

    CamOsPrintf("-- Total %d CMDQ HW ----------------------------------------------------\n", CMDQ_NUMBER_MAX);
    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (!gDrvCmdPriv[i].bUsed)
        {
            continue;
        }

        CamOsPrintf(" ====================================================== CMDQ #%d ===============\n", i);
        CamOsPrintf(" Mode: (%d-%d-%d)DRVID(%d-%d)\n", gDrvCmdPriv[i].nCmdMode, gDrvCmdPriv[i].bForceRIU,
                    gDrvCmdPriv[i].bUsed, gDrvCmdPriv[i].CmdqIpId, gDrvCmdPriv[i].nCmdqDrvIpId);
        CamOsPrintf(" Basis: miu        size         phyadr -     viradr \n");
        CamOsPrintf("        0x%8x      0x%8x        0x%08X - 0x%08X \n", gDrvCmdPriv[i].nCmdqRiuBase,
                    gDrvCmdPriv[i].tCmdqBuf.nBufSize, gDrvCmdPriv[i].tCmdqBuf.BufPhy, gDrvCmdPriv[i].tCmdqBuf.BufVir);
        s = (u32)gDrvCmdPriv[i].tCmdqInfo.pBufStart;
        e = (u32)gDrvCmdPriv[i].tCmdqInfo.pBufEnd;
        w = (u32)gDrvCmdPriv[i].tCmdqInfo.pBufWrite;
        r = HAL_CMDQ_Read_Pointer(i);
        CamOsPrintf("s,e,w,r: 0x%08x, 0x%08x, 0x%08x, 0x%08x\n", s, e, w, r);
        CamOsPrintf("fire_w,total_cnt,current_cnt: 0x%08x,%d,%d\n", (u32)gDrvCmdPriv[i].tCmdqInfo.pBufFireWriteHw,
                    gDrvCmdPriv[i].tCmdqInfo.nTotalCmdCount, gDrvCmdPriv[i].tCmdqInfo.nCurCmdCount);
        CamOsPrintf("bUsed,bFirstFireDone,bForceRIU: %d,%d,%d\n", gDrvCmdPriv[i].bUsed, gDrvCmdPriv[i].bFirstFireDone,
                    gDrvCmdPriv[i].bForceRIU);
        HAL_CMDQ_Print_All(i);
    }
    CamOsPrintf("-- CMDQ Dump Context ----------------------------------------------------------\n");
}

static char _MDrvCmdqIrqErrStr[4][20] = {"POLLNEQ_TIMEOUT", "POLLEQ_TIMEOUT", "WAIT_TRIG_TIMEOUT", "WRITE_TIMEOUT"};

void MDrvCmdqDumpIrqErr(u16 id, u16 nIrqStatus)
{
    u8 ErrStr;

    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        switch (nIrqStatus)
        {
            case 0x200:
                ErrStr = 1;
                break;
            case 0x400:
                ErrStr = 2;
                break;
            case 0x1000:
                ErrStr = 3;
                break;
            default:
                ErrStr = 0;
                break;
        }
        CamOsPrintf("[CMDQ]cmdq(%d)\033[35m ERR: %s \033[m(0x%08x)\n", id, _MDrvCmdqIrqErrStr[ErrStr], nIrqStatus);
    }
}

inline s32 MDrvCmdqGetHWNum(void)
{
    return CMDQ_NUMBER_MAX;
}

u32 MDrvCmdqGetAppEventDummyRegAddr(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    return HAL_CMDQ_GetHWDummyRegAddr(pPrivData->nCmdqDrvIpId);
}

u16 MDrvCmdqEarlyRunIsIdle(DrvCcmdqId_e eCmdId)
{
    if (gCmdqEarlyRunId & (1 << eCmdId))
    {
        return HAL_CMDQ_Read_Idle_Done(eCmdId);
    }
    return 1;
}

s32 MDrvCmdqDirectModeEarlyRun(DrvCcmdqId_e eCmdId, u32 u32CmdqBufPhyAddr, u32 u32CmdqBufSize)
{
    u32 nDrvIpId = eCmdId;
    u32 nStartAddr;
    u32 nEndaddr;

    if (u32CmdqBufSize & 0xF)
    {
        CamOsPrintf("\033[35mCMDQ Buffer Size not Align!!\033[m\n");
        return -1;
    }
    gu32_mcu_clk = DrvCmdqGetClk(nDrvIpId);
    if (gu32_mcu_clk == 0)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d-%d)\n", __func__, eCmdId, nDrvIpId);
        gu32_mcu_clk = CMDQ_DEFAULT_MCU_CLK;
    }
    HAL_CMDQ_SetBank(nDrvIpId, CMDQ_RIU_BASE);
    HAL_CMDQ_Enable(nDrvIpId);
    HAL_CMDQ_Set_Engine_Number(CMDQ_NUMBER_MAX);
    MDrvCmdDbgPause(nDrvIpId);
    MDrvCmdDbgContinue(nDrvIpId);
    if (!HAL_CMDQ_Set_Mode(nDrvIpId, CMDQ_DIRECT_MODE))
    {
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return -1;
    }
    nStartAddr = u32CmdqBufPhyAddr >> 4;
    nEndaddr = (u32CmdqBufPhyAddr + u32CmdqBufSize) >> 4;
    _MDrvCmdqSetBuffer(nDrvIpId, nStartAddr, nEndaddr);
    gCmdqEarlyRunId |= (1 << nDrvIpId);
    HAL_CMDQ_Start(nDrvIpId);
    return 0;
}

s32 MDrvCmdqDirectModeEarlyRunStop(DrvCcmdqId_e eCmdId)
{
    u32 nDrvIpId = eCmdId;

    HAL_CMDQ_Clear_TiggerBusIrq(nDrvIpId, 0xFFFF);
    HAL_CMDQ_Clear_TiggerBusIrq(nDrvIpId, 0xFFFF);
    HAL_CMDQ_Clear_TiggerBusIrq(nDrvIpId, 0xFFFF);
    MDrvCmdDbgPause(nDrvIpId);
    MDrvCmdDbgContinue(nDrvIpId);
    gCmdqEarlyRunId &= ~(1 << nDrvIpId);
    return 0;
}

s32 MDrvCmdqAddByteModeCmd(DrvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel eByteSel, void *pCmdqBuf)
{
    u8 *pCmdqPtr = (u8 *)pCmdqBuf;
    u32 nRegAddr;
    u32 u1;
    u16 nRegBridgeSetting;
    u8 u8Addr;
    u16 u16Bank;

    if (HAL_CMDQ_Get_Reg_Bridge(eCmdId, eByteSel == DRVCMDQ_BYTE_SEL_LBYTE, &nRegAddr, &nRegBridgeSetting))
    {
        u16Bank = nRegAddr >> 8;
        u8Addr = (nRegAddr & 0xFF) >> 1;
        u1 = (u16Bank << 7) | u8Addr;
        pCmdqPtr[0] = 0xC3;
        pCmdqPtr[1] = 0xFF;
        pCmdqPtr[2] = nRegBridgeSetting & 0xFF;
        pCmdqPtr[3] = nRegBridgeSetting >> 8;
        pCmdqPtr[4] = u1 & 0xFF;
        pCmdqPtr[5] = (u1 >> 8) & 0xFF;
        pCmdqPtr[6] = (u1 >> 16) & 0xFF;
        pCmdqPtr[7] = CMDQ_CMD_WRITE;
        return 1;
    }
    return -1;
}

void MDrvCmdqSetEngineNumber(u32 nCmdqNum)
{
    bool bStatus;

    bStatus = HAL_CMDQ_Set_Engine_Number(nCmdqNum);
    if (!bStatus)
    {
        CamOsPrintf("%s Set engine number error, set to max cmdq number:%d\n", __func__, CMDQ_NUMBER_MAX);
        HAL_CMDQ_Set_Engine_Number(CMDQ_NUMBER_MAX);
    }
}

