#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../../hal/mercury6/inc/hal_cmdq_dbg.h"
#include "../pub/mhal_cmdq.h"
#include "../inc/drv_cmdq.h"
#include "../inc/drvcmdq_stat.h"
#include "../../hal/mercury6/inc/hal_cmdq.h"
#include "../inc/linux/drv_cmdq_irq.h"
#include <linux/kernel.h>
#include <linux/printk.h>
#include "ms_platform.h"

u32 gCmdqDbgLvl;

#define CMDQ_DBG_LVL_CMD        0x1
#define CMDQ_DBG_LVL_BUF        0x2
#define CMDQ_DBG_LVL_IRQ        0x4

#define CMDQ_NUMBER_MAX         8
#define CMDQ_RIU_BASE           0xFD000000
#define CMDQ_DEFAULT_MCU_CLK    432
#define CMDQ_IRQ_ERR_MASK       0x1700
#define CMDQ_RING_BUFFER_MODE   4
#define CMDQ_DIRECT_MODE        1
#define CMDQ_EARLY_RUN_DONE     0xA55A

#define CMDQ_CMD_NULL           0x00
#define CMDQ_CMD_WRITE          0x10
#define CMDQ_CMD_WAIT           0x20
#define CMDQ_CMD_POLLEQ         0x30
#define CMDQ_CMD_POLLNEQ        0xB0

#define CMDQ_DBG_REG_BANK0      0xFD224000
#define CMDQ_DBG_REG_BANK1      0xFD224C00
#define CMDQ_MB_REG_BANK        0xFD200800
#define CMDQ_REG16(base, reg)   (*(volatile u16 *)((base) + (reg) * 4))

extern const MHAL_CMDQTriggerEvent_t gstMHALCmd0TrigEvt[16];
extern MS_U8 gMHalRegCmdqFreeDummy_0_7[8];
extern MS_U8 gMHalRegMB_PEQ_Value[8];
extern MS_U8 gMHalRegMB_PNEQ_Value[8];
extern MS_U8 gMHalRegMB_PEQ_Mask[8];
extern MS_U8 gMHalRegMB_PNEQ_Mask[8];
extern MS_U8 gMHalRegMB_PEQ_HADR[8];
extern MS_U8 gMHalRegMB_PEQ_LADR[8];
extern MS_U8 gMHalRegMB_PNEQ_HADR[8];
extern MS_U8 gMHalRegMB_PNEQ_LADR[8];

inline bool _MdrvCmdqDcacheFlush(u32 pAddrVirt, u32 tSize);
inline CmdqInterfacePriv_t *_MdrvGetCmdqPrivData(u32 nDrvIpId, DrvCcmdqId_e eCmdId);
void _MdrvDeInitCmdqPrivData(CmdqInterfacePriv_t *pPrivData);
void _MdrvInitCmdqPrivData(void);
int _MDrvCmdqNumUsed(void);
inline s32 _MDrvCmdqSetBuffer(DrvCmdqIPSupport_e eIpNum, u32 StartAddr, u32 EndAddr);
inline u32 _MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, u32 PhyBufAddr);
inline u32 _MDrvCmdqGetCmdqMiuNumber(void *pPriv);
u32 _MDrvCmdqGetCmdqMiuNumberSlave(u32 *buf_phy_slave);
inline u32 _MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum);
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
CmdqInterfacePriv_t *MDrvCmdqInit(DrvCcmdqId_e eCmdId, int nMode);
u32 MDrvCmdqGetCurrentCmdqNumber(void *pPriv);
u32 MDrvCmdqGetAvailCmdqNumber(void *pPriv);
inline u32 MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum);
inline s32 MDrvCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask);
u32 MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size);
s32 MDrvCmdqWriteCommand(void *pPriv, u32 reg_addr, u16 value);
u32 MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, u16 u16Size);
inline s32 MDrvCmdqClearTriggerEvent(void *pPriv, u16 u16Event);
void MDrvCmdqAnalysisCrashCommand(u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit, u32 command_15_0_bit, bool dump_mode);
void MDrvCmdqPrintfCrashCommand(void *pPriv);
inline s32 MDrvCmdqPollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq);
s32 MDrvCmdqPollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq, u32 nTimeNs);
s32 MDrvCmdqWaitCommand(void *pPriv, u8 nTrigEvnt);
s32 MDrvCmdqDummyCommand(void *pPriv);
s32 MDrvCmdqKickOfftCommandByRiu(void *pPriv);
s32 MDrvCmdqKickOfftCommandByTag(void *pPriv, u16 nTagValue);
bool _MdrvCmdqDcacheFlushPart(u32 start_addr, u32 data_len);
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
inline u16 MDrvCmdqReadDummyRegister(void *pPriv);
void MDrvCmdDbgWriteDummy(void *pPriv, u32 value);
u32 MDrvCmdDbgReadDummy(void *pPriv);
void MDrvCmdDbgPause(DrvCmdqIPSupport_e eIpNum);
void MDrvCmdDbgContinue(DrvCmdqIPSupport_e eIpNum);
void MDrvCmdqDumpContext(void);
void MDrvCmdqDumpIrqErr(u16 id, u16 nIrqStatus);
inline int MDrvCmdqGetHWNum(void);
u32 MDrvCmdqGetAppEventDummyRegAddr(void *pPriv);
u16 MDrvCmdqEarlyRunIsIdle(DrvCcmdqId_e eCmdId);
s32 MDrvCmdqDirectModeEarlyRun(DrvCcmdqId_e eCmdId, u32 u32CmdqBufPhyAddr, u32 u32CmdqBufSize);
s32 MDrvCmdqDirectModeEarlyRunStop(DrvCcmdqId_e eCmdId);
s32 MDrvCmdqAddByteModeCmd(DrvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel eByteSel, void *pCmdqBuf);
void MDrvCmdqSetEngineNumber(u32 nCmdqNum);
s32 MDrvCmdqHostControlSlave(void *pPriv, u32 buf_vir, u32 buf_phy, u32 cmd_num, s32 slave_id);
s32 MDrvCmdqHostAddWaitSlaveIdle(void *pPriv, s32 slave_id);

unsigned int gu32_mcu_clk;

static unsigned int __maybe_unused _gPollTimeOut;
static unsigned int __maybe_unused _gPollTimeRatio;

CmdqInterfacePriv_t gDrvCmdPriv[CMDQ_NUMBER_MAX];
static unsigned int gCmdqEarlyRunId;

unsigned int gCmdqFreeIdList;
static CamOsMutex_t tCmdqHalMutex;

CmdqPollTimeRegInfo_t gDrvCmdqPollTimeReg[CMDQ_NUMBER_MAX];

inline bool _MdrvCmdqDcacheFlush(u32 pAddrVirt, u32 tSize)
{
    CamOsMemFlush((void *)pAddrVirt, tSize);
    return true;
}

inline CmdqInterfacePriv_t *_MdrvGetCmdqPrivData(u32 nDrvIpId, DrvCcmdqId_e eCmdId)
{
    int i;

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (gDrvCmdPriv[i].bUsed && gDrvCmdPriv[i].CmdqIpId == eCmdId)
        {
            CamOsPrintf("%s private data have allocated(%d)\n", __FUNCTION__, eCmdId);
            return NULL;
        }
    }

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (!gDrvCmdPriv[i].bUsed && gDrvCmdPriv[i].nCmdqDrvIpId == nDrvIpId)
        {
            gDrvCmdPriv[i].CmdqIpId = eCmdId;
            gDrvCmdPriv[i].bUsed = 1;
            gDrvCmdPriv[i].pCmdqIsrCallBack = NULL;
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

    if (pPrivData->nCmdqIsIrqReq)
    {
        CamOsPrintf("CMDQ - IRQ Free %d \r\n", pPrivData->nCmdqDrvIpId);
        CamOsIrqFree(pPrivData->nCmdqIrq, pPrivData);
        pPrivData->nCmdqIsIrqReq = false;
    }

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
        gDrvCmdPriv[i].nCmdqDrvIpId = i;
        gDrvCmdPriv[i].bUsed = 0;
        gDrvCmdPriv[i].bFirstFireDone = 0;
        gDrvCmdPriv[i].nCmdMode = CMDQ_RING_BUFFER_MODE;
        gDrvCmdPriv[i].nCmdqRiuBase = CMDQ_RIU_BASE;
        gDrvCmdPriv[i].nCmdqIsIrqReq = false;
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

int _MDrvCmdqNumUsed(void)
{
    int i;
    int cnt = 0;

    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
    {
        if (gDrvCmdPriv[i].bUsed)
        {
            cnt++;
        }
    }
    return cnt;
}

inline s32 _MDrvCmdqSetBuffer(DrvCmdqIPSupport_e eIpNum, u32 StartAddr, u32 EndAddr)
{
    if (eIpNum >= CMDQ_NUMBER_MAX)
    {
        CamOsPrintf("%s IPid is ill(%d)\n", __FUNCTION__, eIpNum);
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

inline u32 _MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, u32 PhyBufAddr)
{
    u32 nOffSetSize;
    u32 nVirBufAddr;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv data error\n", __FUNCTION__);
        return 0;
    }

    if (PhyBufAddr < pPrivData->tCmdqBuf.BufPhy)
    {
        CamOsPrintf("%s phy addr is ill(0x%08x-0x%08x)\n", __FUNCTION__, PhyBufAddr, pPrivData->tCmdqBuf.BufPhy);
        return 0;
    }

    nOffSetSize = PhyBufAddr - pPrivData->tCmdqBuf.BufPhy;
    nVirBufAddr = pPrivData->tCmdqBuf.BufVir + nOffSetSize;
    return nVirBufAddr;
}

inline u32 _MDrvCmdqGetCmdqMiuNumber(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    if (pPrivData->tCmdqBuf.BufPhy >= 0x80000000)
    {
        pPrivData->tCmdqBuf.BufPhy -= 0x80000000;
        return 1;
    }
    return 0;
}

u32 _MDrvCmdqGetCmdqMiuNumberSlave(u32 *buf_phy_slave)
{
    if (*buf_phy_slave >= 0x80000000)
    {
        *buf_phy_slave -= 0x80000000;
        return 1;
    }
    return 0;
}

inline u32 _MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum)
{
    u32 s;
    u32 e;
    u32 r;
    u32 w;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRetVal = 0;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
        }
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
        {
            CamOsPrintf("%s ReadHw=0x%08x\n", __FUNCTION__, r);
        }
    }

    if (nCmdqNum & 0x1)
    {
        nCmdqNum++;
    }

    if (r > e || r < s)
    {
        CamOsPrintf("[CMDQ]check buf rdptr out of buffer range.(0x%x-0x%x-0x%x-0x%x)\n", s, e, w, r);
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
    }
    else if (w < r)
    {
        nRetVal = (r - w) >> 3;
    }
    else if (w > r)
    {
        nRetVal = ((e - s - w + r) >> 3) + 1;
    }
    else
    {
        CamOsPrintf("Internal cmdq error(0x%08x-0x%08x)!\n", w, r);
        return 0;
    }

    if (nRetVal < nCmdqNum)
    {
        return 0;
    }
    return nRetVal;
}

u32 _MdrvCmdAddForbiddenTag(void *pPriv, u16 nTagValue)
{
    u32 i;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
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
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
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

    nTotalNs = gu32_mcu_clk * ((nTimens / 4) / 1000) + (gu32_mcu_clk * ((nTimens / 4) % 1000)) / 1000;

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
        nBestTimeCount = 0xFFFFF;
        nBestTimeBase = 0xFF;
        for (i = 1; i < 0x100; i++)
        {
            nTempTimeCount = nTotalNs / i;
            if (nTempTimeCount < 0x100000)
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
            nBestTimeCount = 0xFFFFF;
            nBestTimeBase = 0xFF;
            CamOsPrintf("[CMDQ]<CalcuTimeoutVlaue>Warn! Check limitation of max timeout %dmhz\n",
                        (0xFEFFF01 / gu32_mcu_clk) / 1000);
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
    if (nTimens <= 0x1908B100)
    {
        nTotalNs = (nTimens * 10) / nClk;
    }
    else
    {
        nTotalNs = (nTimens / nClk) * 10;
    }

    nBestTimeBase = 0xFF;
    nBestTimeCount = 0xFFFF;
    if (nTotalNs == 0)
    {
        nTotalNs = 1;
    }

    bfound = 0;
    min = 0xFFFFFFFF;
    for (i = 0xFF; i > 0; i--)
    {
        nTempTimeCount = nTotalNs / (i + 1);
        if (nTempTimeCount < 0x10000)
        {
            nTempTimeDist = nTotalNs % (i + 1);
            if (i * nTempTimeCount >= nTotalNs)
            {
                nTempTimeDist = (i + 1) * nTempTimeCount - nTotalNs;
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
        nBestTimeBase = 0xFF;
        nBestTimeCount = 0xFFFF;
        CamOsPrintf("[CMDQ]<PollTimeVlaue>Warn! Check limitation of max timeout %dmhz\n",
                    (0xFEFFF01 / gu32_mcu_clk) / 1000);
    }

    *pTimeWait = nBestTimeCount;
    *pTimeRiato = nBestTimeBase;
    if (*pTimeWait < 4)
    {
        *pTimeRiato = ((nBestTimeBase + 1) >> 2) - 1;
    }
    else
    {
        *pTimeWait = *pTimeWait >> 2;
    }
    return 0;
}

inline u32 _MdrvCmdqCheckIsAbortTag(void *pPriv, u16 nTagValue)
{
    CamOsPrintf("%s not suport\n", __FUNCTION__);
    return 0;
}

s32 _MDrvCmdqInsertOneCommand(void *pPriv, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f, u32 g, u32 h)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u8 *pVirBufwrite;
    DrvCmdqStatCmdType_e eCmdType;

    if (gCmdqDbgLvl & CMDQ_DBG_LVL_CMD)
    {
        CamOsPrintf(" cmdq(%d) cmd=0x%02X -> |L| %02x %02x %02x %02x %02x %02x %02x %02x |H|\n",
                    pPrivData->CmdqIpId, (h & 0xFF) >> 4, a, b, c, d, e, f, g, h);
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

    if ((u32)pPrivData->tCmdqInfo.pBufWrite >= (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_BUF)
        {
            CamOsPrintf(" cmdq write >= cmdq end(0x%08x-0x%08x)\n", (u32)pPrivData->tCmdqInfo.pBufWrite,
                        (u32)pPrivData->tCmdqInfo.pBufEnd);
        }
        pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    }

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
    return 0;
}

s32 _MDrvCmdqInsertOneWriteCommand(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 DDR_1, DDR_2, DDR_3, DDR_4, DDR_5, DDR_6, DDR_7, DDR_8;
    u16 nWMask;

    nWMask = ~write_mask;
    DDR_1 = nWMask & 0xFF;
    DDR_2 = nWMask >> 8;
    DDR_3 = value & 0xFF;
    DDR_4 = value >> 8;
    DDR_5 = (reg_addr & 0x1FF) >> 1;
    DDR_6 = (reg_addr & 0x1FFFF) >> 9;
    DDR_7 = (reg_addr & 0xFFFFFF) >> 17;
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
    return DRV_CMDQ_INTATR_SEPERATE;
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
        CamOsPrintf("%s priv data error\n", __FUNCTION__);
        return;
    }

    if (pPrivData->tCmdqBuf.nBufSize == 0)
    {
        CamOsPrintf("%s priv CMDQ buffer empty\n", __FUNCTION__);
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
        if (pPrivData->pCmdqIsrCallBack)
        {
            pPrivData->pCmdqIsrCallBack(pPrivData->nCmdqDrvIpId);
        }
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

char aCmdqDevName[CMDQ_NUMBER_MAX + 1][12];
char aDummyDevName[CMDQ_NUMBER_MAX + 1][12];
CmdqInterfacePriv_t *MDrvCmdqInit(DrvCcmdqId_e eCmdId, int nMode)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 nDrvIpId;
    u32 nIrqNum;
    u32 nReadyRetry;
    u16 nDummyRegValue;
    int i;

    if (_MDrvCmdqNumUsed() == 0)
    {
        _MdrvInitCmdqPrivData();
        for (i = 0; i < CMDQ_NUMBER_MAX; i++)
        {
            HAL_CMDQ_SetBank(i, CMDQ_RIU_BASE);
            HAL_CMDQ_Clear_IRQByFlag(i, CMDQ_IRQ_ERR_MASK);
            HAL_CMDQ_SetISRMSK(i, 0xFFFF);
        }
        HAL_CMDQ_Set_Engine_Number(CMDQ_NUMBER_MAX);
    }

    nDrvIpId = eCmdId;
    if (nMode == 0)
    {
        gDrvCmdPriv[nDrvIpId].nCmdMode = CMDQ_RING_BUFFER_MODE;
    }
    else
    {
        gDrvCmdPriv[nDrvIpId].nCmdMode = CMDQ_DIRECT_MODE;
    }

    gu32_mcu_clk = DrvCmdqGetClk(nDrvIpId);
    if (gu32_mcu_clk == 0)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d-%d)\n", __FUNCTION__, eCmdId, nDrvIpId);
        gu32_mcu_clk = CMDQ_DEFAULT_MCU_CLK;
    }

    if (gCmdqDbgLvl & CMDQ_DBG_LVL_CMD)
    {
        CamOsPrintf("%s cmdq%d get clk=%d \n", __FUNCTION__, nDrvIpId, gu32_mcu_clk);
    }

    pPrivData = _MdrvGetCmdqPrivData(nDrvIpId, eCmdId);
    if (!pPrivData)
    {
        CamOsPrintf("%s priv data error(%d-%d)\n", __FUNCTION__, eCmdId, nDrvIpId);
        return NULL;
    }

    nIrqNum = DrvCmdqGetIrqNum(nDrvIpId);
    if (nIrqNum == -ENODEV)
    {
        CamOsPrintf("%s, cmdq_%d get irq fail\n", __FUNCTION__, nDrvIpId);
        return NULL;
    }
    pPrivData->nCmdqIrq = nIrqNum;

    if (gCmdqEarlyRunId & (1 << nDrvIpId))
    {
        nReadyRetry = 10000;
        while (1)
        {
            nDummyRegValue = MDrvCmdqReadDummyRegister(pPrivData);
            if (nDummyRegValue == CMDQ_EARLY_RUN_DONE)
            {
                gCmdqEarlyRunId &= ~(1 << nDrvIpId);
                CamOsPrintf("[%s] CMDQ reg=0x%X, EarlyInit done \n", __FUNCTION__, nDummyRegValue);
                break;
            }

            if (!(gCmdqEarlyRunId & (1 << nDrvIpId)))
            {
                CamOsPrintf("Early run is stop by MDrvCmdqDirectModeEarlyRunStop \n");
                break;
            }

            CamOsUsSleep(1000);
            nReadyRetry--;
            if (nReadyRetry == 0)
            {
                CamOsPrintf("\033[35mCMDQ %d early run not finish!!\033[m\n", nDrvIpId);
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
    HAL_CMDQ_SetISRMSK(pPrivData->nCmdqDrvIpId, 0xFEFF);

    CamOsPrintf("CMDQ - IRQ Request %d \r\n", nDrvIpId);
    pPrivData->nCmdqIsIrqReq = true;
    sprintf(aCmdqDevName[nDrvIpId], "cmdq%d", nDrvIpId);
    if (CamOsIrqRequest(nIrqNum, _MDrvCmdqStatusIsr, aCmdqDevName[nDrvIpId], pPrivData))
    {
        CamOsPrintf("CMDQ request irq(%d) fail#\n", nIrqNum);
        _MdrvDeInitCmdqPrivData(pPrivData);
        return NULL;
    }

    DrvCmdqStatClear(nDrvIpId);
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
    u32 s;
    u32 e;
    u32 r;
    u32 w;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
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
        {
            CamOsPrintf("%s ReadHw=0x%08x\n", __FUNCTION__, r);
        }
    }

    if (r > e || r < s)
    {
        CamOsPrintf("rdptr out of buffer range.(0x%x-0x%x-0x%x)\n", s, e, r);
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
        return ((e - s - w + r) >> 3) + 1;
    }

    CamOsPrintf("Internal cmdq error(0x%08x-0x%08x)!\n", w, r);
    return 0;
}

inline u32 MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRetVal;
    u32 nWaitCnt = 0;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    if (pPrivData->bForceRIU)
    {
        return nCmdqNum;
    }

    while (!(nRetVal = _MDrvCmdqCheckBufferAvail(pPrivData, nCmdqNum)))
    {
        CamOsMsSleep(10);
        nWaitCnt++;
        if (nWaitCnt > 150)
        {
            CamOsPrintf("%s Wait cmdq buffer TimeOut(%d)\n", __FUNCTION__, nCmdqNum);
            CamOsPrintf("CMDQ(%d): (s, e, w, r)=(0x%08x, 0x%08x, 0x%08x, 0x%08x) , nCurCmdCount =%d \n",
                        pPrivData->CmdqIpId, (u32)pPrivData->tCmdqInfo.pBufStart, (u32)pPrivData->tCmdqInfo.pBufEnd,
                        (u32)pPrivData->tCmdqInfo.pBufWrite, HAL_CMDQ_Read_Pointer(pPrivData->nCmdqDrvIpId),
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
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nWMask = write_mask;
    u16 *pRegBase;

    if (pPrivData->bForceRIU)
    {
        pRegBase = (u16 *)pPrivData->nCmdqRiuBase;
        pRegBase[reg_addr] = (pRegBase[reg_addr] & ~write_mask) | (value & write_mask);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if (nWMask != 0xFFFF)
    {
        nWMask = (u16)~nWMask;
    }

    if (!MDrvCmdqCheckBufferAvail(pPrivData, 1))
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, 0);
        MDrvCmdqPrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    _MDrvCmdqInsertOneCommand(pPrivData, nWMask & 0xFF, nWMask >> 8, value & 0xFF, value >> 8,
                              (reg_addr & 0x1FF) >> 1, (reg_addr & 0x1FFFF) >> 9, (reg_addr & 0xFFFFFF) >> 17,
                              CMDQ_CMD_WRITE);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

u32 MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    MHAL_CMDQ_MultiCmdBufMask_t *_u32MultiCmdBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask;
    u16 *pRegBase;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    u32 idx;

    if (pPrivData->bForceRIU)
    {
        pRegBase = (u16 *)pPrivData->nCmdqRiuBase;
        for (idx = 0; idx < u16Size; idx++)
        {
            pRegBase[_u32MultiCmdBuf->u32RegAddr] = (pRegBase[_u32MultiCmdBuf->u32RegAddr] & ~_u32MultiCmdBuf->u16Mask)
                                                    | (_u32MultiCmdBuf->u16Mask & _u32MultiCmdBuf->u16RegValue);
            _u32MultiCmdBuf++;
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    while (nCmdcntRemain)
    {
        nCmdcnt = _MDrvCmdqCheckBufferAvail(pPrivData, 1);
        nCmdcnt = (nCmdcnt > 4) ? (nCmdcnt - 4) : 0;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcnt == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, 0);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }

        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            MHAL_CMDQ_MultiCmdBufMask_t *pCmd = &_u32MultiCmdBuf[u16Size - nCmdcntRemain + idx];

            _MDrvCmdqInsertOneWriteCommand(pPrivData, pCmd->u32RegAddr, pCmd->u16RegValue, pCmd->u16Mask);
        }
        nCmdcntRemain -= idx;
    }
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

s32 MDrvCmdqWriteCommand(void *pPriv, u32 reg_addr, u16 value)
{
    return MDrvCmdqWriteCommandMask(pPriv, reg_addr, value, 0xFFFF);
}

u32 MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, u16 u16Size)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    MHAL_CMDQ_MultiCmdBuf_t *_u32MultiCmdBuf = (MHAL_CMDQ_MultiCmdBuf_t *)u32MultiCmdBuf;
    u16 *pRegBase;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    u32 idx;

    if (pPrivData->bForceRIU)
    {
        pRegBase = (u16 *)pPrivData->nCmdqRiuBase;
        for (idx = 0; idx < u16Size; idx++)
        {
            pRegBase[_u32MultiCmdBuf[idx].u32RegAddr] = _u32MultiCmdBuf[idx].u32RegValue;
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    while (nCmdcntRemain)
    {
        nCmdcnt = _MDrvCmdqCheckBufferAvail(pPrivData, 1);
        nCmdcnt = (nCmdcnt > 4) ? (nCmdcnt - 4) : 0;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcnt == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, 0);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }

        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            MHAL_CMDQ_MultiCmdBuf_t *pCmd = &_u32MultiCmdBuf[u16Size - nCmdcntRemain + idx];

            _MDrvCmdqInsertOneWriteCommand(pPrivData, pCmd->u32RegAddr, pCmd->u32RegValue, 0xFFFF);
        }
        nCmdcntRemain -= idx;
    }
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

inline s32 MDrvCmdqClearTriggerEvent(void *pPriv, u16 u16Event)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRegAddr;
    int i;

    if (pPrivData->bForceRIU)
    {
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if (!MDrvCmdqCheckBufferAvail(pPrivData, 4))
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d-%d)\n", __FUNCTION__, 0, 4);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nRegAddr = HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
    for (i = 0; i < 4; i++)
    {
        _MDrvCmdqInsertOneCommand(pPrivData, 0, 0, u16Event & 0xFF, u16Event >> 8, (nRegAddr & 0x1FF) >> 1,
                                  (nRegAddr & 0x1FFFF) >> 9, (nRegAddr & 0xFFFFFF) >> 17, CMDQ_CMD_WRITE);
    }
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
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
            uBank = ((command_63_56_bit << 16 | command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mWrite%s    Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
                        timeout_str, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_WAIT:
            uTriggerBus = ~command_15_0_bit;
            uTriggerBusBits = 0;
            while (uTriggerBus)
            {
                uTriggerBus >>= 1;
                uTriggerBusBits++;
            }
            CamOsPrintf("[CMDQ]\033[35mWait%s Trigger_Bus Bit [%d] Event [%s]\033[m\n", timeout_str,
                        uTriggerBusBits - 1, HAL_CMDQ_GetTrigEventStr(uTriggerBusBits - 1));
            break;
        case CMDQ_CMD_POLLEQ:
            uBank = ((command_63_56_bit << 16 | command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mPoll eq%s  Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
                        timeout_str, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_POLLNEQ:
            uBank = ((command_63_56_bit << 16 | command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mPoll neq%s Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
                        timeout_str, uBank, uOffset, uValue, uWMask);
            break;
        default:
            CamOsPrintf("[CMDQ]\033[35mUnknown command\033[m\n");
            break;
    }
}

void MDrvCmdqPrintfCrashCommand(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 Command_15_0_bit;
    u32 Command_31_16_bit;
    u32 Command_55_32_bit;
    u32 Command_63_56_bit;
    u32 cmd;
    u32 dbg;
    u32 adr;
    u32 dat;
    u32 mask;
    u16 u16RegData;
    u32 u32RegAddr;
    u8 u8Event;
    int i;
    volatile u16 *pDbgReg;

    Command_15_0_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x00000);
    Command_31_16_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x10000);
    Command_55_32_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x20000);
    Command_63_56_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x30000);

    cmd = (Command_63_56_bit & 0xF000) >> 12;
    if (cmd == 0xB)
    {
        cmd = 4;
    }
    dbg = (Command_63_56_bit & 0x0F00) >> 8;
    adr = (((Command_63_56_bit & 0xFF) << 16) | Command_55_32_bit) << 1;
    dat = Command_31_16_bit;
    mask = Command_15_0_bit;

    CamOsPrintf("[CMDQ]\033[35mCmd data = 0x%04X : 0x%04X : 0x%04X : 0x%04X  \033[m\n", Command_63_56_bit,
                Command_55_32_bit, Command_31_16_bit, Command_15_0_bit);
    CamOsPrintf("[CMDQ]\033[35mCmd:%s, dbg:%x, adr:%06x, dat:%04x, mask:%04x \033[m\n", _MDrvCmdqCMDStr[cmd], dbg,
                adr, dat, mask);
    MDrvCmdqAnalysisCrashCommand(Command_63_56_bit, Command_55_32_bit, Command_31_16_bit, Command_15_0_bit, false);

    CamOsPrintf("[CMDQ] Parsing from Debug Log\n");

    if (pPrivData->nCmdqDrvIpId < 4)
    {
        pDbgReg = &CMDQ_REG16(CMDQ_DBG_REG_BANK0, gMHalRegCmdqFreeDummy_0_7[pPrivData->nCmdqDrvIpId]);
    }
    else
    {
        pDbgReg = &CMDQ_REG16(CMDQ_DBG_REG_BANK1, gMHalRegCmdqFreeDummy_0_7[pPrivData->nCmdqDrvIpId]);
    }

    switch (*pDbgReg & 0xF0)
    {
        case CMDQ_CMD_WAIT:
            u16RegData = 0;
            for (i = 0; i < 16; i++)
            {
                u8Event = *pDbgReg >> 8;
                if (gstMHALCmd0TrigEvt[i].eTrigEvnt == u8Event)
                {
                    u16RegData = ~gstMHALCmd0TrigEvt[i].nBitMask;
                }
            }
            Command_63_56_bit = CMDQ_CMD_WAIT << 8;
            Command_55_32_bit = 0;
            Command_31_16_bit = 0;
            Command_15_0_bit = u16RegData;
            break;
        case CMDQ_CMD_POLLEQ:
            u32RegAddr = (CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PEQ_HADR[pPrivData->nCmdqDrvIpId]) << 16)
                         | CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PEQ_LADR[pPrivData->nCmdqDrvIpId]);
            Command_63_56_bit = ((u32RegAddr & 0xFFFFFF) >> 17) | (CMDQ_CMD_POLLEQ << 8);
            Command_55_32_bit = (u32RegAddr & 0x1FFFF) >> 1;
            Command_31_16_bit = CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PEQ_Value[pPrivData->nCmdqDrvIpId]);
            u16RegData = ~CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PEQ_Mask[pPrivData->nCmdqDrvIpId]);
            Command_15_0_bit = u16RegData;
            break;
        case CMDQ_CMD_POLLNEQ:
            u32RegAddr = (CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PNEQ_HADR[pPrivData->nCmdqDrvIpId]) << 16)
                         | CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PNEQ_LADR[pPrivData->nCmdqDrvIpId]);
            Command_63_56_bit = ((u32RegAddr & 0xFFFFFF) >> 17) | (CMDQ_CMD_POLLNEQ << 8);
            Command_55_32_bit = (u32RegAddr & 0x1FFFF) >> 1;
            Command_31_16_bit = CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PNEQ_Value[pPrivData->nCmdqDrvIpId]);
            u16RegData = ~CMDQ_REG16(CMDQ_MB_REG_BANK, gMHalRegMB_PNEQ_Mask[pPrivData->nCmdqDrvIpId]);
            Command_15_0_bit = u16RegData;
            break;
        default:
            return;
    }
    MDrvCmdqAnalysisCrashCommand(Command_63_56_bit, Command_55_32_bit, Command_31_16_bit, Command_15_0_bit, false);
}

inline s32 MDrvCmdqPollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u16 nWMask;

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if (!MDrvCmdqCheckBufferAvail(pPrivData, 1))
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, 0);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nWMask = ~write_mask;
    _MDrvCmdqInsertOneCommand(pPrivData, nWMask & 0xFF, nWMask >> 8, value & 0xFF, value >> 8,
                              (reg_addr & 0x1FF) >> 1, (reg_addr & 0x1FFFF) >> 9, (reg_addr & 0xFFFFFF) >> 17,
                              bPollEq ? CMDQ_CMD_POLLEQ : CMDQ_CMD_POLLNEQ);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MDrvCmdqPollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq, u32 nTimeNs)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTimeBase;
    u32 nTimeCount;
    u32 nRegValue;
    u32 nSetPollTimeValue;

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
        }
        return 0;
    }

    _MdrvCmdCalcuTimeoutVlaue(nTimeNs, &nTimeBase, &nTimeCount);
    nRegValue = nTimeCount & 0xFFFF;
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, nRegValue,
                             0xFFFF);
    nSetPollTimeValue = (nTimeBase << 8) | ((nTimeCount >> 16) & 0xF);
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52,
                             nSetPollTimeValue, 0xFFFF);

    if (MDrvCmdqPollEqCommandMask(pPrivData, reg_addr, value, write_mask, bPollEq) != 0)
    {
        return -1;
    }

    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, 0, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, 0xFF07,
                             0xFFFF);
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
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, 0);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nBitMask = HAL_CMDQ_Get_Phy_TrigEvnt(pPrivData->nCmdqDrvIpId, nTrigEvnt);
    if (nBitMask == 0xFFFF)
    {
        CamOsPrintf("%s cmdq event isn't support (0x%x)\n", __FUNCTION__, nTrigEvnt);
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
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, 0);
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

    nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    if (nTmpBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10
        || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart
            && pPrivData->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n",
                    pPrivData->nCmdqDrvIpId, nTmpBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd,
                    (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
        dump_stack();
    }

    if (nTmpBufWrite & 0xF)
    {
        if (!MDrvCmdqGetAvailCmdqNumber(pPrivData))
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __FUNCTION__, 0);
            return -1;
        }
        _MDrvCmdqInsertOneCommand(pPrivData, 0xFF, 0xFF, 0, 0, 0, 0, 0, CMDQ_CMD_NULL);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    }

    nIrqStatus = HAL_CMDQ_Read_Irq_Status(pPrivData->nCmdqDrvIpId);
    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __FUNCTION__, pPrivData->nCmdqDrvIpId, nIrqStatus);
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
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
        }
        return 0;
    }

    if (_MdrvCmdqCheckIsAbortTag(pPrivData, nTagValue))
    {
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    if (nTmpBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10
        || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart
            && pPrivData->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n",
                    pPrivData->nCmdqDrvIpId, nTmpBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd,
                    (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
        dump_stack();
    }

    if (nTmpBufWrite & 0xF)
    {
        if (!MDrvCmdqGetAvailCmdqNumber(pPrivData))
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __FUNCTION__, 0);
            CamOsMutexUnlock(&pPrivData->tCmdqMutex);
            return -1;
        }
        _MDrvCmdqInsertOneCommand(pPrivData, 0xFF, 0xFF, 0, 0, 0, 0, 0, CMDQ_CMD_NULL);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    }

    nIrqStatus = HAL_CMDQ_Read_Irq_Status(pPrivData->nCmdqDrvIpId);
    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __FUNCTION__, pPrivData->nCmdqDrvIpId, nIrqStatus);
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

bool _MdrvCmdqDcacheFlushPart(u32 start_addr, u32 data_len)
{
    ulong ulCacheAddrStart;
    ulong ulCacheAddrStop;
    u32 u32DataTranLen;

    ulCacheAddrStart = start_addr & ~0x3F;
    ulCacheAddrStop = (start_addr + data_len + 0x3F) & ~0x3F;
    u32DataTranLen = ulCacheAddrStop - ulCacheAddrStart;
    return _MdrvCmdqDcacheFlush(ulCacheAddrStart, u32DataTranLen);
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
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    if (nTmpBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10
        || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart
            && pPrivData->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n",
                    pPrivData->nCmdqDrvIpId, nTmpBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd,
                    (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
        dump_stack();
    }

    if (nTmpBufWrite & 0xF)
    {
        if (!MDrvCmdqGetAvailCmdqNumber(pPrivData))
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __FUNCTION__, 0);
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
        {
            break;
        }
    }

    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __FUNCTION__, pPrivData->nCmdqDrvIpId, nIrqStatus);
        MDrvCmdqDumpIrqErr(pPrivData->nCmdqDrvIpId, nIrqStatus);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nTmpBufNum = pPrivData->tCmdqInfo.nCurCmdCount;
    pPrivData->tCmdqInfo.pBufLastFireWriteHw = pPrivData->tCmdqInfo.pBufFireWriteHw;
    pPrivData->tCmdqInfo.pBufFireWriteHw = (u8 *)(nTmpBufWrite >> 4);
    DrvCmdqStatKickInfoPut(pPrivData->nCmdqDrvIpId, nTmpBufWrite, nTmpBufNum);
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    pPrivData->bFirstFireDone = 1;
    Chip_Flush_MIU_Pipe();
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
    u16 backupISRMask;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
        }
        return 0;
    }

    _MdrvCmdCalcuTimeoutVlaue(nTimens, &nTimeBase, &nTimeCount);
    if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
    {
        CamOsPrintf("[CMDQ]delay cmd%d (%u)ns (%u-%u)\n", pPrivData->nCmdqDrvIpId, nTimens, nTimeBase, nTimeCount);
    }

    backupISRMask = HAL_CMDQ_GetISRMSK(pPrivData->CmdqIpId);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x8E, 0xFFFF);
    nRegValue = nTimeCount & 0xFFFF;
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, nRegValue);
    nSetJumpTimeValue = (nTimeBase << 8) | ((nTimeCount >> 16) & 0xF) | 0x80;
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, nSetJumpTimeValue);
    MDrvCmdqDummyCommand(pPrivData);
    MDrvCmdqPollEqCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x02, 0xFFFF, 0xFFFF,
                              true);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, 0);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, 0xFF07);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x90, 0xFFFF);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x8E, backupISRMask);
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
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
        }
        return pPrivData->bForceRIU;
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
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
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
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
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
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        if (gCmdqDbgLvl & CMDQ_DBG_LVL_IRQ)
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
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
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    nDumyAdr = HAL_CMDQ_Get_Dummy_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
    if (MDrvCmdqWriteCommandMask(pPrivData, nDumyAdr, nValue, 0xFFFF) < 0)
    {
        CamOsPrintf("%s write cmdq dummy error\n", __FUNCTION__);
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
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        if (HAL_CMDQ_Write_Dummy_Register(pPrivData->nCmdqDrvIpId, nValue) < 0)
        {
            CamOsPrintf("%s write dummy error\n", __FUNCTION__);
            return -1;
        }
        return 0;
    }

    nDumyAdr = HAL_CMDQ_Get_Dummy_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
    if (MDrvCmdqWriteCommandMask(pPrivData, nDumyAdr, nValue, 0xFFFF) < 0)
    {
        CamOsPrintf("%s write cmdq dummy error\n", __FUNCTION__);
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
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0xFFFFFFFF;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nRetValue = HAL_CMDQ_Get_Dummy_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nRetValue;
}

inline u16 MDrvCmdqReadDummyRegister(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }
    return HAL_CMDQ_Read_Dummy_Register(pPrivData->nCmdqDrvIpId);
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
    HAL_CMDQ_Write_Dummy_Register(pPrivData->nCmdqDrvIpId, value);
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

    if (!(nIrqStatus & CMDQ_IRQ_ERR_MASK))
    {
        return;
    }

    if (nIrqStatus == 0x0200)
    {
        ErrStr = 1;
    }
    else if (nIrqStatus == 0x0400)
    {
        ErrStr = 2;
    }
    else if (nIrqStatus == 0x1000)
    {
        ErrStr = 3;
    }
    else
    {
        ErrStr = 0;
    }
    CamOsPrintf("[CMDQ]cmdq(%d)\033[35m ERR: %s \033[m(0x%08x)\n", id, _MDrvCmdqIrqErrStr[ErrStr], nIrqStatus);
}

inline int MDrvCmdqGetHWNum(void)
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
    static u8 bInited = 0;
    u32 nDrvIpId = eCmdId;
    u32 nStartAddr;
    u32 nEndaddr;
    u32 u1;
    u32 u2;
    u32 u3;
    u16 u16Bank;
    u8 u8addr;
    u8 *pVirBufwrite;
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
            HAL_CMDQ_SetBank(i, CMDQ_RIU_BASE);
        }
        HAL_CMDQ_Set_Engine_Number(CMDQ_NUMBER_MAX);
        bInited = 1;
    }

    gu32_mcu_clk = DrvCmdqGetClk(nDrvIpId);
    if (gu32_mcu_clk == 0)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d-%d)\n", __FUNCTION__, eCmdId, nDrvIpId);
        gu32_mcu_clk = CMDQ_DEFAULT_MCU_CLK;
    }

    HAL_CMDQ_Enable(nDrvIpId);
    MDrvCmdDbgPause(nDrvIpId);
    MDrvCmdDbgContinue(nDrvIpId);

    if (!HAL_CMDQ_Set_Mode(nDrvIpId, CMDQ_DIRECT_MODE))
    {
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return -1;
    }

    nStartAddr = u32CmdqBufPhyAddr;
    nEndaddr = u32CmdqBufPhyAddr + u32CmdqBufSize;
    u1 = HAL_CMDQ_Get_Cmdq_RiuAddr(nDrvIpId) & 0xFFFFFF;
    u16Bank = u1 >> 8;
    u8addr = 0x78;
    u2 = u1 >> 9;
    u3 = u1 >> 17;

    pVirBufwrite = (u8 *)(nEndaddr - 0x10 + 0x20000000);
    pVirBufwrite[0] = 0x00;
    pVirBufwrite[1] = 0x00;
    pVirBufwrite[2] = CMDQ_EARLY_RUN_DONE & 0xFF;
    pVirBufwrite[3] = CMDQ_EARLY_RUN_DONE >> 8;
    pVirBufwrite[4] = (u16Bank << 7) | u8addr;
    pVirBufwrite[5] = u2;
    pVirBufwrite[6] = u3;
    pVirBufwrite[7] = CMDQ_CMD_WRITE;

    _MDrvCmdqSetBuffer(nDrvIpId, nStartAddr >> 4, nEndaddr >> 4);
    gCmdqEarlyRunId |= (1 << nDrvIpId);
    _MdrvCmdqDcacheFlush(u32CmdqBufPhyAddr + 0x20000000, u32CmdqBufSize);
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
    u32 nRegAddr;
    u16 nRegBridgeSetting;
    u8 *pCmdqPtr = (u8 *)pCmdqBuf;

    if (!HAL_CMDQ_Get_Reg_Bridge(eCmdId, eByteSel == DRVCMDQ_BYTE_SEL_LBYTE, &nRegAddr, &nRegBridgeSetting))
    {
        return -1;
    }

    pCmdqPtr[0] = 0xC3;
    pCmdqPtr[1] = 0xFF;
    pCmdqPtr[2] = nRegBridgeSetting & 0xFF;
    pCmdqPtr[3] = nRegBridgeSetting >> 8;
    pCmdqPtr[4] = (nRegAddr & 0xFFFFFF) >> 1;
    pCmdqPtr[5] = (nRegAddr & 0xFFFFFF) >> 9;
    pCmdqPtr[6] = (nRegAddr & 0xFFFFFF) >> 17;
    pCmdqPtr[7] = CMDQ_CMD_WRITE;
    return 1;
}

void MDrvCmdqSetEngineNumber(u32 nCmdqNum)
{
    bool bStatus;

    bStatus = HAL_CMDQ_Set_Engine_Number(nCmdqNum);
    if (!bStatus)
    {
        CamOsPrintf("%s Set engine number error, set to max cmdq number:%d\n", __FUNCTION__, CMDQ_NUMBER_MAX);
        HAL_CMDQ_Set_Engine_Number(CMDQ_NUMBER_MAX);
    }
}

s32 MDrvCmdqHostControlSlave(void *pPriv, u32 buf_vir, u32 buf_phy, u32 cmd_num, s32 slave_id)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 buf_vir_slave;
    u32 buf_phy_slave;
    u32 buf_miu_slave;
    u32 nBufSize_slave;
    u32 nStartAddr_slave;
    u32 nEndaddr_slave;
    u32 reg_base_slave;
    u32 reg_L16_slave;
    u32 reg_H16_slave;
    u8 fill_null_num;
    u8 *pVirBufwrite;
    u32 i;
    ulong ulTmpAddrStart;
    ulong ulCacheAddrStart;
    ulong ulCacheAddrStop;
    u32 u32TmpLen;
    u32 u32DataTranLen;

    if (buf_phy & 0xF)
    {
        CamOsPrintf("\033[35mCMDQ buf_phy not Align!!\033[m\n");
        return -1;
    }

    if (cmd_num & 0x1)
    {
        fill_null_num = 1;
    }
    else
    {
        fill_null_num = 2;
    }
    nBufSize_slave = (cmd_num + fill_null_num) * 8;

    buf_vir_slave = buf_vir;
    buf_phy_slave = buf_phy;
    buf_miu_slave = Chip_Phys_to_MIU(buf_phy_slave);
    nStartAddr_slave = buf_miu_slave;
    nEndaddr_slave = buf_miu_slave + nBufSize_slave;

    reg_base_slave = HAL_CMDQ_Get_Cmdq_RiuAddr(slave_id);
    reg_L16_slave = (nStartAddr_slave >> 4) & 0xFFFF;
    reg_H16_slave = nStartAddr_slave >> 20;
    MDrvCmdqWriteCommandMask(pPrivData, reg_base_slave + 0x08, reg_L16_slave, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, reg_base_slave + 0x0A, reg_H16_slave, 0xFFFF);
    reg_L16_slave = (nEndaddr_slave >> 4) & 0xFFFF;
    reg_H16_slave = nEndaddr_slave >> 20;
    MDrvCmdqWriteCommandMask(pPrivData, reg_base_slave + 0x0C, reg_L16_slave, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, reg_base_slave + 0x0E, reg_H16_slave, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, reg_base_slave + 0x62, 0xFFFE, 0x0001);
    MDrvCmdqWriteCommandMask(pPrivData, reg_base_slave + 0x62, 0x0001, 0x0001);

    ulTmpAddrStart = buf_vir_slave + nBufSize_slave - fill_null_num * 8;
    pVirBufwrite = (u8 *)ulTmpAddrStart;
    for (i = 0; i < fill_null_num; i++)
    {
        pVirBufwrite[0] = 0xFF;
        pVirBufwrite[1] = 0xFF;
        pVirBufwrite[2] = 0x00;
        pVirBufwrite[3] = 0x00;
        pVirBufwrite[4] = 0x00;
        pVirBufwrite[5] = 0x00;
        pVirBufwrite[6] = 0x00;
        pVirBufwrite[7] = 0x00;
        pVirBufwrite += 8;
    }

    u32TmpLen = fill_null_num * 8;
    ulCacheAddrStart = ulTmpAddrStart & ~0x3F;
    ulCacheAddrStop = (ulTmpAddrStart + u32TmpLen + 0x3F) & ~0x3F;
    u32DataTranLen = ulCacheAddrStop - ulCacheAddrStart;
    _MdrvCmdqDcacheFlush(ulCacheAddrStart, u32DataTranLen);

    MDrvCmdqWriteCommandMask(pPrivData, reg_base_slave + 0x06, 0x0002, 0x0002);
    return 0;
}

s32 MDrvCmdqHostAddWaitSlaveIdle(void *pPriv, s32 slave_id)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 reg_base_slave;

    reg_base_slave = HAL_CMDQ_Get_Cmdq_RiuAddr(slave_id);
    MDrvCmdqPollEqCommandMask(pPrivData, reg_base_slave + 0x8A, 0x0800, 0x0800, true);
    return 0;
}
