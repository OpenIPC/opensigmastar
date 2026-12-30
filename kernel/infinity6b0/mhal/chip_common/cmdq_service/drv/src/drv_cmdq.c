#include <linux/kernel.h>
#include <linux/printk.h>
#include "cam_os_wrapper.h"
#include "../inc/linux/drv_cmdq_irq.h"
#include "../../../../include/common/mhal_common.h"
#include "../../hal/infinity6b0/inc/hal_cmdq_dbg.h"
#include "../pub/mhal_cmdq.h"
#include "../inc/drv_cmdq.h"
#include "../../hal/infinity6b0/inc/hal_cmdq.h"
#include "../inc/drvcmdq_stat.h"
#include "ms_platform.h"

unsigned int gCmdqDbgLvl;

#define CMDQ_DBG_LVL_CMD        0x1
#define CMDQ_DBG_LVL_BUF        0x2
#define CMDQ_DBG_LVL_IRQ        0x4

#define CMDQ_NUMBER_MAX         4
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

#define CMDQ_MB_REG_BANK        0xFD200800
#define CMDQ_REG16(base, reg)   (*(volatile u16 *)((base) + (reg) * 4))

extern const MHAL_CMDQTriggerEvent_t gstMHALCmd0TrigEvt[16];
extern MHAL_CMDQ_INT_ATR_e gCMDQ_Int_Attribute;
extern MS_U8 gMHalRegCmdqFreeDummy[4];
extern MS_U8 gMHalRegMB_PEQ_Value[4];
extern MS_U8 gMHalRegMB_PNEQ_Value[4];
extern MS_U8 gMHalRegMB_PEQ_Mask[4];
extern MS_U8 gMHalRegMB_PNEQ_Mask[4];
extern MS_U8 gMHalRegMB_PEQ_HADR[4];
extern MS_U8 gMHalRegMB_PEQ_LADR[4];
extern MS_U8 gMHalRegMB_PNEQ_HADR[4];
extern MS_U8 gMHalRegMB_PNEQ_LADR[4];

inline bool _MdrvCmdqDcacheFlush(unsigned int pAddrVirt, unsigned int tSize);
CmdqInterfacePriv_t *_MdrvGetCmdqPrivData(unsigned int nDrvIpId, DrvCcmdqId_e eCmdId);
void _MdrvDeInitCmdqPrivData(CmdqInterfacePriv_t *pPrivData);
void _MdrvInitCmdqPrivData(void);
int _MDrvCmdqNumUsed(void);
int _MDrvCmdqSetBuffer(DrvCmdqIPSupport_e eIpNum, unsigned int StartAddr, unsigned int EndAddr);
unsigned int _MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, unsigned int PhyBufAddr);
unsigned int _MDrvCmdqGetCmdqMiuNumber(void *pPriv);
unsigned int _MDrvCmdqCheckBufferAvail(void *pPriv, unsigned int nCmdqNum);
unsigned int _MdrvCmdAddForbiddenTag(void *pPriv, short unsigned int nTagValue);
unsigned int _MdrvCmdCheckForbiddenTag(void *pPriv, short unsigned int nTagValue);
int _MdrvCmdCalcuTimeoutVlaue(unsigned int nTimens, unsigned int *pTimeBase, unsigned int *pTimeCount);
int _MdrvCmdCalcuPollTimeVlaue(unsigned int nTimens, unsigned int *pTimeWait, unsigned int *pTimeRiato);
inline unsigned int _MdrvCmdqCheckIsAbortTag(void *pPriv, short unsigned int nTagValue);
int _MDrvCmdqInsertOneCommand(void *pPriv, unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e, unsigned int f, unsigned int g, unsigned int h);
int _MDrvCmdqInsertOneWriteCommand(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask);
int MdrvCmdqGetFreeId(int nCmdqId);
DRV_CMDQ_INT_ATR_e MdrvCmdq_GetIntAtr(void);
void MdrvCmdqReleaseId(int nCmdqId);
DRVCMDQ_RESULT MDrvCMDQSetTimerRatio(DrvCmdqIPSupport_e eIpNum, unsigned int time, unsigned int ratio);
void MDrvCmdqSetBufInfo(CmdqInterfacePriv_t *pPrivData);
CmdqInterfacePriv_t *MDrvGetCmdqPrivateDataByCmdqId(DrvCcmdqId_e eCmdId);
void MDrvRelesaeCmdqService(CmdqInterfacePriv_t *pPrivData);
void _MDrvCmdqStatusSingleIsr(unsigned int eIntNum, void *dev_id);
void _MDrvCmdqStatusIsr(unsigned int eIntNum, void *dev_id);
void _MDrvCmdqHwDummyIsr(unsigned int eIntNum, void *dev_id);
CmdqInterfacePriv_t *MDrvCmdqInit(DrvCcmdqId_e eCmdId);
unsigned int MDrvCmdqGetCurrentCmdqNumber(void *pPriv);
unsigned int MDrvCmdqGetAvailCmdqNumber(void *pPriv);
unsigned int MDrvCmdqCheckBufferAvail(void *pPriv, unsigned int nCmdqNum);
int MDrvCmdqWriteCommandMask(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask);
unsigned int MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, short unsigned int u16Size);
int MDrvCmdqWriteCommand(void *pPriv, unsigned int reg_addr, short unsigned int value);
unsigned int MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, short unsigned int u16Size);
int MDrvCmdqClearTriggerEvent(void *pPriv, short unsigned int u16Event);
void MDrvCmdqAnalysisCrashCommand(unsigned int command_63_56_bit, unsigned int command_55_32_bit, unsigned int command_31_16_bit, unsigned int command_15_0_bit, bool dump_mode);
void MDrvCmdqPrintfCrashCommand(void *pPriv);
int MDrvCmdqPollEqCommandMask(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask, bool bPollEq);
int MDrvCmdqPollEqCommandMaskByTime(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask, bool bPollEq, unsigned int nTimeNs);
int MDrvCmdqWaitCommand(void *pPriv, unsigned char nTrigEvnt);
int MDrvCmdqDummyCommand(void *pPriv);
int MDrvCmdqKickOfftCommandByRiu(void *pPriv);
int MDrvCmdqKickOfftCommandByTag(void *pPriv, short unsigned int nTagValue);
int MDrvCmdqKickOfftCommand(void *pPriv);
int MDrvCmdqCmdDelay(void *pPriv, unsigned int nTimens);
bool MDrvCmdqIsIdle(void *pPriv);
short unsigned int MDrvCmdqReadIrqStatus(void *pPriv);
int MDrvCmdqResetEngine(void *pPriv);
void MDrvCmdqResetAll(void);
void MDrvCmdqSetWeight(void *pPriv, unsigned int nWeight);
inline int MDrvAbortCmdqCommand(void *pPriv);
int MDrvCmdqWriteDummyCmdForRiu(void *pPriv, short unsigned int nValue);
int MDrvCmdqWriteDummyRegister(void *pPriv, short unsigned int nValue);
unsigned int MDrvGetDummyRegisterRiuAddr(void *pPriv);
short unsigned int MDrvCmdqReadDummyRegister(void *pPriv);
void MDrvCmdDbgWriteDummy(void *pPriv, unsigned int value);
unsigned int MDrvCmdDbgReadDummy(void *pPriv);
void MDrvCmdDbgPause(DrvCmdqIPSupport_e eIpNum);
void MDrvCmdDbgContinue(DrvCmdqIPSupport_e eIpNum);
void MDrvCmdqDumpContext(void);
void MDrvCmdqDumpIrqErr(short unsigned int id, short unsigned int nIrqStatus);
inline int MDrvCmdqGetHWNum(void);
unsigned int MDrvCmdqGetAppEventDummyRegAddr(void *pPriv);
short unsigned int MDrvCmdqEarlyRunIsIdle(DrvCcmdqId_e eCmdId);
int MDrvCmdqDirectModeEarlyRun(DrvCcmdqId_e eCmdId, unsigned int u32CmdqBufPhyAddr, unsigned int u32CmdqBufSize);
int MDrvCmdqDirectModeEarlyRunStop(DrvCcmdqId_e eCmdId);
int MDrvCmdqAddByteModeCmd(DrvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel eByteSel, void *pCmdqBuf);
void MDrvCmdqSetEngineNumber(unsigned int nCmdqNum);

unsigned int gu32_mcu_clk;

static int _gRequestIrqServ;

static unsigned int _gPollTimeOut;
static unsigned int _gPollTimeRatio;

CmdqInterfacePriv_t gDrvCmdPriv[4];
static unsigned int gCmdqEarlyRunId;

unsigned int gCmdqFreeIdList;
static CamOsMutex_t tCmdqHalMutex;

CmdqPollTimeRegInfo_t gDrvCmdqPollTimeReg[4];

inline bool _MdrvCmdqDcacheFlush(unsigned int pAddrVirt, unsigned int tSize)
{
    CamOsMemFlush((void *)pAddrVirt, tSize);
    return true;
}

CmdqInterfacePriv_t *_MdrvGetCmdqPrivData(unsigned int nDrvIpId, DrvCcmdqId_e eCmdId)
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
        gDrvCmdPriv[i].nCmdqDrvIpId = i;
        gDrvCmdPriv[i].bUsed = 0;
        gDrvCmdPriv[i].bFirstFireDone = 0;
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

int _MDrvCmdqSetBuffer(DrvCmdqIPSupport_e eIpNum, unsigned int StartAddr, unsigned int EndAddr)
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

unsigned int _MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, unsigned int PhyBufAddr)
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

unsigned int _MDrvCmdqGetCmdqMiuNumber(void *pPriv)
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

unsigned int _MDrvCmdqCheckBufferAvail(void *pPriv, unsigned int nCmdqNum)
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
        if (nRetVal >= nCmdqNum)
            return nRetVal;
        return 0;
    }
    CamOsPrintf("We only support RING_BUFFER_MODE ONLY!\n");
    return 0;
}

unsigned int _MdrvCmdAddForbiddenTag(void *pPriv, short unsigned int nTagValue)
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

unsigned int _MdrvCmdCheckForbiddenTag(void *pPriv, short unsigned int nTagValue)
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

int _MdrvCmdCalcuTimeoutVlaue(unsigned int nTimens, unsigned int *pTimeBase, unsigned int *pTimeCount)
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

int _MdrvCmdCalcuPollTimeVlaue(unsigned int nTimens, unsigned int *pTimeWait, unsigned int *pTimeRiato)
{
    bool bVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;

    uVar4 = gu32_mcu_clk;
    uVar2 = ((10000) / (gu32_mcu_clk));
    if (nTimens >= 0x1908b101)
    {
        uVar2 = ((nTimens) / (uVar2));
        uVar2 = uVar2 * 10;
    }
    else
        uVar2 = ((nTimens * 10) / (uVar2));
    uVar8 = 0xff;
    if (uVar2 == 0)
        uVar2 = 1;
    bVar1 = false;
    uVar5 = 0xffffffff;
    uVar10 = 0xffff;
    for (uVar9 = 0xff; uVar9 != 0; uVar9--)
    {
        uVar3 = ((uVar2) / (uVar9 + 1));
        if (uVar3 < 0x10000)
        {
            iVar6 = uVar9 * uVar3 + uVar3;
            uVar7 = (uVar9 * uVar3 < uVar2) ? uVar2 - iVar6 : iVar6 - uVar2;
            if (uVar7 < uVar5)
            {
                bVar1 = true;
                uVar5 = uVar7;
                uVar8 = uVar9;
                uVar10 = uVar3;
            }
        }
    }
    if (!bVar1)
    {
        uVar4 = ((0xfefff01) / (uVar4));
        uVar8 = 0xff;
        uVar10 = 0xffff;
        CamOsPrintf("[CMDQ]<PollTimeVlaue>Warn! Check limitation of max timeout %dmhz\n", uVar4 / 1000);
    }
    *pTimeWait = uVar10;
    *pTimeRiato = uVar8;
    if (*pTimeWait < 4)
    {
        *pTimeRiato = (uVar8 + 1 >> 2) - 1;
    }
    else
        *pTimeWait = *pTimeWait >> 2;
    return 0;
}

inline unsigned int _MdrvCmdqCheckIsAbortTag(void *pPriv, short unsigned int nTagValue)
{
    CamOsPrintf("%s not suport\n", __func__);
    return 0;
}

int _MDrvCmdqInsertOneCommand(void *pPriv, unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e, unsigned int f, unsigned int g, unsigned int h)
{
    u8 *puVar1;
    u32 a1;
    DrvCmdqStatCmdType_e eCmdType;

    if ((int)(gCmdqDbgLvl << 0x1f) < 0)
    {
        CamOsPrintf(" cmdq(%d) cmd=0x%02X -> |L| %02x %02x %02x %02x %02x %02x %02x %02x |H|\n", *(int *)((int)pPriv + 4),(h & 0xff) >> 4,a,b,c,d,e,f,g,h);
    }
    puVar1 = (u8 *)_MDrvCmdqTransPhyBuf2VirBuf(pPriv,*(u32 *)((int)pPriv + 0x60));
    *puVar1 = (char)a;
    puVar1[1] = (char)b;
    puVar1[3] = (u8)d;
    puVar1[2] = (char)c;
    puVar1[4] = (char)e;
    puVar1[5] = (char)f;
    puVar1[6] = (u8)g;
    puVar1[7] = (char)h;
    a1 = *(int *)((int)pPriv + 0x60) + 8;
    *(int *)((int)pPriv + 0x70) = *(int *)((int)pPriv + 0x70) + 1;
    *(u32 *)((int)pPriv + 0x60) = a1;
    if (*(u32 *)((int)pPriv + 0x5c) + 0x10 <= a1)
    {
        if ((int)(gCmdqDbgLvl << 0x1e) < 0)
        {
            CamOsPrintf(" cmdq write >= cmdq end(0x%08x-0x%08x)\n",a1,*(u32 *)((int)pPriv + 0x5c));
        }
        *(u32 *)((int)pPriv + 0x60) = *(u32 *)((int)pPriv + 0x58);
    }
    if (h == 0x20)
    {
        eCmdType = DRVCMDQSTAT_CMDTYPE_WAIT;
        goto LAB_000739d8;
    }
    if (h < 0x21)
    {
        if (h == 0)
        {
            eCmdType = DRVCMDQSTAT_CMDTYPE_NULL;
            goto LAB_000739d8;
        }
        if (h == 0x10)
        {
            eCmdType = DRVCMDQSTAT_CMDTYPE_WRITE;
            goto LAB_000739d8;
        }
    }
    else
    {
        if (h == 0x30)
        {
            eCmdType = DRVCMDQSTAT_CMDTYPE_POLLEQ;
            goto LAB_000739d8;
        }
        if (h == 0xb0)
        {
            eCmdType = DRVCMDQSTAT_CMDTYPE_POLLNEQ;
            goto LAB_000739d8;
        }
    }
    eCmdType = DRVCMDQSTAT_CMDTYPE_INVALID;
LAB_000739d8:
    DrvCmdqStatCmdCountIncrease(*(DrvCcmdqId_e *)((int)pPriv + 8),eCmdType,1);
    return 0;
}

int _MDrvCmdqInsertOneWriteCommand(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask)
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

int MdrvCmdqGetFreeId(int nCmdqId)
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

void MdrvCmdqReleaseId(int nCmdqId)
{
    CamOsMutexLock(&tCmdqHalMutex);
    if (nCmdqId < CMDQ_NUMBER_MAX)
    {
        gCmdqFreeIdList &= ~(1 << nCmdqId);
    }
    CamOsMutexUnlock(&tCmdqHalMutex);
}

DRVCMDQ_RESULT MDrvCMDQSetTimerRatio(DrvCmdqIPSupport_e eIpNum, unsigned int time, unsigned int ratio)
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

void _MDrvCmdqStatusSingleIsr(unsigned int eIntNum, void *dev_id)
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

void _MDrvCmdqStatusIsr(unsigned int eIntNum, void *dev_id)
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

void _MDrvCmdqHwDummyIsr(unsigned int eIntNum, void *dev_id)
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

char aCmdqDevName[5][12];
char aDummyDevName[5][12];
CmdqInterfacePriv_t *MDrvCmdqInit(DrvCcmdqId_e eCmdId)
{
    CmdqInterfacePriv_t *pPrivData;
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
                CamOsPrintf("[%s] CMDQ reg=0x%X, EarlyInit done \n", __func__, nDummyRegValue);
                break;
            }
            if (!(gCmdqEarlyRunId & (1 << eCmdId)))
            {
                CamOsPrintf("Early run is stop by MDrvCmdqDirectModeEarlyRunStop \n");
                break;
            }
            CamOsUsSleep(1000);
            nReadyRetry--;
            if (nReadyRetry == 0)
            {
                CamOsPrintf("\033[35mCMDQ %d early run not finish!!\033[m\n", eCmdId);
                return NULL;
            }
        }
    }
    HAL_CMDQ_Enable(pPrivData->nCmdqDrvIpId);
    MDrvCmdDbgPause(pPrivData->nCmdqDrvIpId);
    MDrvCmdDbgContinue(pPrivData->nCmdqDrvIpId);
    if (HAL_CMDQ_Set_Mode(pPrivData->nCmdqDrvIpId, pPrivData->nCmdMode))
    {
        MDrvCMDQSetTimerRatio(pPrivData->nCmdqDrvIpId, 0xFF, 0xF);
        HAL_CMDQ_Reset_Soft_Interrupt(pPrivData->nCmdqDrvIpId);
        HAL_CMDQ_Clear_IRQByFlag(pPrivData->nCmdqDrvIpId, CMDQ_IRQ_ERR_MASK);
        HAL_CMDQ_SetISRMSK(pPrivData->nCmdqDrvIpId, 0xFEFF);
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
    _MdrvDeInitCmdqPrivData(pPrivData);
    CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
    return NULL;
}

unsigned int MDrvCmdqGetCurrentCmdqNumber(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }
    return pPrivData->tCmdqInfo.nCurCmdCount;
}

unsigned int MDrvCmdqGetAvailCmdqNumber(void *pPriv)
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

unsigned int MDrvCmdqCheckBufferAvail(void *pPriv, unsigned int nCmdqNum)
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

int MDrvCmdqWriteCommandMask(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nWMask = write_mask;

    if (pPrivData->bForceRIU)
    {
        ((volatile u16 *)pPrivData->nCmdqRiuBase)[reg_addr] = (((volatile u16 *)pPrivData->nCmdqRiuBase)[reg_addr] & ~write_mask) | (value & write_mask);
        return 0;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nWMask = (u16)~nWMask;
    if (!MDrvCmdqCheckBufferAvail(pPrivData, 1))
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, 0);
        MDrvCmdqPrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    _MDrvCmdqInsertOneCommand(pPrivData, nWMask & 0xFF, nWMask >> 8, value & 0xFF, value >> 8, (reg_addr & 0x1FF) >> 1, (reg_addr & 0x1FFFF) >> 9, (reg_addr & 0xFFFFFF) >> 17, CMDQ_CMD_WRITE);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

unsigned int MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, short unsigned int u16Size)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u16 *puVar4;
    void *p0;
    u32 uVar5;

    uVar3 = (u32)u16Size;
    if (*(char *)((int)pPriv + 0xc) != 0)
    {
        for (uVar1 = 0; uVar1 < uVar3; uVar1 = uVar1 + 1)
        {
            *(volatile u16 *)(*(int *)((int)pPriv + 0x18) + *(int *)u32MultiCmdBufMask * 2) = *(u16 *)((int)u32MultiCmdBufMask + 6) & *(u16 *)((int)u32MultiCmdBufMask + 4) | *(volatile u16 *)(*(int *)((int)pPriv + 0x18) + *(int *)u32MultiCmdBufMask * 2) & ~*(u16 *)((int)u32MultiCmdBufMask + 6);
            u32MultiCmdBufMask = (int *)((int)u32MultiCmdBufMask + 8);
        }
        return 0;
    }
    p0 = (void *)((int)pPriv + 0x20);
    CamOsMutexLock(p0);
    uVar1 = uVar3;
    do
    {
        uVar2 = _MDrvCmdqCheckBufferAvail(pPriv,1);
        if (uVar2 < 5)
        {
            uVar2 = 0;
        }
        else
        {
            uVar2 = uVar2 - 4;
        }
        uVar5 = uVar1;
        if ((uVar2 < uVar1) && (uVar5 = uVar2, uVar2 == 0))
        {
            CamOsPrintf("%s cmdq buffer isn\'t available(%d)\n",__func__,0);
            CamOsMutexUnlock(p0);
            return uVar3 - uVar1;
        }
        puVar4 = (u16 *)((int)u32MultiCmdBufMask + (uVar3 - uVar1) * 8 + 4);
        for (uVar2 = 0; uVar2 != uVar5; uVar2 = uVar2 + 1)
        {
            _MDrvCmdqInsertOneWriteCommand(pPriv,*(u32 *)(puVar4 + -2),*puVar4,puVar4[1]);
            puVar4 = puVar4 + 4;
        }
        uVar1 = uVar1 - uVar2;
    } while (uVar1 != 0);
    CamOsMutexUnlock(p0);
    return uVar3;
}

int MDrvCmdqWriteCommand(void *pPriv, unsigned int reg_addr, short unsigned int value)
{
    int iVar1;

    iVar1 = MDrvCmdqWriteCommandMask(pPriv,reg_addr,value,0xffff);
    return iVar1;
}

unsigned int MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, short unsigned int u16Size)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u16 *puVar4;
    void *p0;
    u32 uVar5;

    uVar2 = (u32)u16Size;
    if (*(char *)((int)pPriv + 0xc) != 0)
    {
        for (uVar3 = 0; uVar3 < uVar2; uVar3 = uVar3 + 1)
        {
            *(volatile short *)(*(int *)((int)pPriv + 0x18) + *(int *)u32MultiCmdBuf * 2) = (short)*(int *)((int)u32MultiCmdBuf + 4);
            u32MultiCmdBuf = (int *)((int)u32MultiCmdBuf + 8);
        }
        return 0;
    }
    p0 = (void *)((int)pPriv + 0x20);
    CamOsMutexLock(p0);
    uVar3 = uVar2;
    do
    {
        uVar1 = _MDrvCmdqCheckBufferAvail(pPriv,1);
        if (uVar1 < 5)
        {
            uVar1 = 0;
        }
        else
        {
            uVar1 = uVar1 - 4;
        }
        uVar5 = uVar3;
        if ((uVar1 < uVar3) && (uVar5 = uVar1, uVar1 == 0))
        {
            CamOsPrintf("%s cmdq buffer isn\'t available(%d)\n",__func__,0);
            CamOsMutexUnlock(p0);
            return uVar2 - uVar3;
        }
        puVar4 = (u16 *)((int)u32MultiCmdBuf + (uVar2 - uVar3) * 8 + 4);
        for (uVar1 = 0; uVar1 != uVar5; uVar1 = uVar1 + 1)
        {
            _MDrvCmdqInsertOneWriteCommand(pPriv,*(u32 *)(puVar4 + -2),*puVar4,0xffff);
            puVar4 = puVar4 + 4;
        }
        uVar3 = uVar3 - uVar1;
    } while (uVar3 != 0);
    CamOsMutexUnlock(p0);
    return uVar2;
}

int MDrvCmdqClearTriggerEvent(void *pPriv, short unsigned int u16Event)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nRegAddr;
    int i;

    if (!pPrivData->bForceRIU)
    {
        CamOsMutexLock(&pPrivData->tCmdqMutex);
        if (!MDrvCmdqCheckBufferAvail(pPrivData, 4))
        {
            CamOsPrintf("%s cmdq buffer isn't available(%d-%d)\n", __func__, 0, 4);
            CamOsMutexUnlock(&pPrivData->tCmdqMutex);
            return -1;
        }
        nRegAddr = HAL_CMDQ_Get_TriggerClr_Register_RiuAddr(pPrivData->nCmdqDrvIpId);
        for (i = 0; i < 4; i++)
            _MDrvCmdqInsertOneCommand(pPrivData, 0, 0, u16Event & 0xFF, u16Event >> 8, (nRegAddr & 0x1FF) >> 1, (nRegAddr & 0x1FFFF) >> 9, (nRegAddr & 0xFFFFFF) >> 17, CMDQ_CMD_WRITE);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return 0;
    }
    return 0;
}

static char _MDrvCmdqCMDStr[5][8] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ"};

void MDrvCmdqAnalysisCrashCommand(unsigned int command_63_56_bit, unsigned int command_55_32_bit, unsigned int command_31_16_bit, unsigned int command_15_0_bit, bool dump_mode)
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
            uBank = ((command_63_56_bit << 16 | command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mPoll eq%s  Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n", timeout_str, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_POLLNEQ:
            uBank = ((command_63_56_bit << 16 | command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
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
    u16 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 a1;
    int iVar5;
    u16 uVar6;
    int iVar7;
    MS_U8 *pMVar8;
    u32 uVar9;

    uVar2 = HAL_CMDQ_Error_Command(*(HALCmdqIPSupport_e *)((int)pPriv + 8),0);
    uVar3 = HAL_CMDQ_Error_Command(*(HALCmdqIPSupport_e *)((int)pPriv + 8),0x10000);
    uVar4 = HAL_CMDQ_Error_Command(*(HALCmdqIPSupport_e *)((int)pPriv + 8),0x20000);
    a1 = HAL_CMDQ_Error_Command(*(HALCmdqIPSupport_e *)((int)pPriv + 8),0x30000);
    uVar9 = (a1 & 0xffff) >> 0xc;
    if (uVar9 == 0xb)
    {
        uVar9 = 4;
    }
    CamOsPrintf("[CMDQ]\x1b[35mCmd data = 0x%04X : 0x%04X : 0x%04X : 0x%04X  \x1b[m\n",a1,uVar4,uVar3, uVar2);
    CamOsPrintf("[CMDQ]\x1b[35mCmd:%s, dbg:%x, adr:%06x, dat:%04x, mask:%04x \x1b[m\n", _MDrvCmdqCMDStr[uVar9],(a1 & 0xfff) >> 8,(uVar4 | (a1 & 0xff) << 0x10) << 1,uVar3, uVar2);
    MDrvCmdqAnalysisCrashCommand(a1,uVar4,uVar3,uVar2,false);
    CamOsPrintf("[CMDQ] Parsing from Debug Log\n");
    iVar7 = *(int *)((int)pPriv + 8);
    uVar1 = *(volatile u16 *)((u32)gMHalRegCmdqFreeDummy[iVar7] * 4 + -0x2ddc000);
    uVar6 = uVar1 & 0xf0;
    if (uVar6 == 0x20)
    {
        uVar6 = 0;
        iVar7 = 0;
        do
        {
            iVar5 = iVar7 + 4;
            if ((u16)(&gstMHALCmd0TrigEvt[0].eTrigEvnt)[iVar7] == uVar1 >> 8)
            {
                uVar6 = ~*(u16 *)((int)&gstMHALCmd0TrigEvt[0].nBitMask + iVar7);
            }
            iVar7 = iVar5;
        } while (iVar5 != 0x40);
        uVar3 = 0;
        uVar2 = 0x2000;
        uVar4 = 0;
    }
    else
    {
        if (uVar6 == 0x30)
        {
            pMVar8 = gMHalRegMB_PEQ_Mask;
            uVar3 = (((u32)(u16)(*(volatile u16 *)((u32)gMHalRegMB_PEQ_HADR[iVar7] * 4 + -0x2dff800)) << 16) | (u16)(*(volatile u16 *)((u32)gMHalRegMB_PEQ_LADR[iVar7] * 4 + -0x2dff800)));
            uVar2 = (uVar3 & 0xffffff) >> 0x11 | 0x3000;
            uVar1 = *(volatile u16 *)((u32)gMHalRegMB_PEQ_Value[iVar7] * 4 + -0x2dff800);
        }
        else
        {
            if (uVar6 != 0xb0)
            {
                return;
            }
            pMVar8 = gMHalRegMB_PNEQ_Mask;
            uVar3 = (((u32)(u16)(*(volatile u16 *)((u32)gMHalRegMB_PNEQ_HADR[iVar7] * 4 + -0x2dff800)) << 16) | (u16)(*(volatile u16 *)((u32)gMHalRegMB_PNEQ_LADR[iVar7] * 4 + -0x2dff800)));
            uVar2 = (uVar3 & 0xffffff) >> 0x11 | 0xb000;
            uVar1 = *(volatile u16 *)((u32)gMHalRegMB_PNEQ_Value[iVar7] * 4 + -0x2dff800);
        }
        uVar4 = (u32)uVar1;
        uVar3 = (uVar3 & 0xffffff) >> 1 & 0xffff;
        uVar6 = ~*(volatile u16 *)((u32)pMVar8[iVar7] * 4 + -0x2dff800);
    }
    MDrvCmdqAnalysisCrashCommand(uVar2,uVar3,uVar4,(u32)uVar6,false);
}

int MDrvCmdqPollEqCommandMask(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask, bool bPollEq)
{
    u32 uVar2;
    void *p0;

    if (*(s8 *)((int)pPriv + 0xc) != 0)
    {
        if ((gCmdqDbgLvl & 4) != 0)
        {
            CamOsPrintf("%s force mode", __FUNCTION__);
            return 0;
        }
        return 0;
    }
    p0 = (void *)((int)pPriv + 0x20);
    CamOsMutexLock(p0);
    uVar2 = MDrvCmdqCheckBufferAvail(pPriv,1);
    if (uVar2 == 0)
    {
        CamOsPrintf("%s cmdq buffer isn\'t available(%d)\n", __FUNCTION__, 0);
        CamOsMutexUnlock(p0);
        return -1;
    }
    uVar2 = bPollEq ? 0x30 : 0xb0;
    _MDrvCmdqInsertOneCommand (pPriv,~(u32)write_mask & 0xff,(~(u32)write_mask & 0xffff) >> 8,(u32)(u8)value, (u32)(value >> 8),(reg_addr & 0x1ff) >> 1,(reg_addr & 0x1ffff) >> 9, (reg_addr & 0xffffff) >> 0x11,uVar2);
    CamOsMutexUnlock(p0);
    return 0;
}

int MDrvCmdqPollEqCommandMaskByTime(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask, bool bPollEq, unsigned int nTimeNs)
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
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, (nTimeBase << 8) | ((nTimeCount >> 16) & 0xF), 0xFFFF);
    if (MDrvCmdqPollEqCommandMask(pPrivData, reg_addr, value, write_mask, bPollEq) != 0)
        return -1;
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, 0, 0xFFFF);
    MDrvCmdqWriteCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, 0xFF07, 0xFFFF);
    return 0;
}

int MDrvCmdqWaitCommand(void *pPriv, unsigned char nTrigEvnt)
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

int MDrvCmdqDummyCommand(void *pPriv)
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

int MDrvCmdqKickOfftCommandByRiu(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTmpBufWrite;
    u32 nTmpBufNum;
    u16 nIrqStatus;

    nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    if (nTmpBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10 || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart && pPrivData->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n", pPrivData->nCmdqDrvIpId, nTmpBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd, (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
        dump_stack();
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

int MDrvCmdqKickOfftCommandByTag(void *pPriv, short unsigned int nTagValue)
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
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
        if (nTmpBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10 || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart && pPrivData->tCmdqInfo.pBufReadHw))
        {
            CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n", pPrivData->nCmdqDrvIpId, nTmpBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd, (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
            nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
            dump_stack();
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

int MDrvCmdqKickOfftCommand(void *pPriv)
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
    nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufWrite;
    if (nTmpBufWrite > (u32)pPrivData->tCmdqInfo.pBufEnd + 0x10 || (((u32)pPrivData->tCmdqInfo.pBufReadHw << 4) < (u32)pPrivData->tCmdqInfo.pBufStart && pPrivData->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08x) bigger than end(0x%08x) or readHw(0x%08x) small than start(0x%08x) \n", pPrivData->nCmdqDrvIpId, nTmpBufWrite, (u32)pPrivData->tCmdqInfo.pBufEnd, (u32)pPrivData->tCmdqInfo.pBufReadHw << 4, (u32)pPrivData->tCmdqInfo.pBufStart);
        nTmpBufWrite = (u32)pPrivData->tCmdqInfo.pBufEnd;
        dump_stack();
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
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    pPrivData->bFirstFireDone = 1;
    CamOsMemFlush((void *)pPrivData->tCmdqBuf.BufVir, pPrivData->tCmdqBuf.nBufSize);
    HAL_CMDQ_Write_Pointer(pPrivData->nCmdqDrvIpId, (u32)pPrivData->tCmdqInfo.pBufFireWriteHw);
    HAL_CMDQ_Start(pPrivData->nCmdqDrvIpId);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return nTmpBufNum;
}

int MDrvCmdqCmdDelay(void *pPriv, unsigned int nTimens)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 nTimeBase;
    u32 nTimeCount;
    u16 backupISRMask;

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
    backupISRMask = HAL_CMDQ_GetISRMSK(pPrivData->CmdqIpId);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x8E, 0xFFFF);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, nTimeCount & 0xFFFF);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, (nTimeBase << 8) | ((nTimeCount >> 16) & 0xF) | 0x80);
    MDrvCmdqPollEqCommandMask(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x02, 0xFFFF, 0xFFFF, true);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x50, 0);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x52, 0xFF07);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x90, 0xFFFF);
    MDrvCmdqWriteCommand(pPrivData, gDrvCmdqPollTimeReg[pPrivData->nCmdqDrvIpId].nCmdqCtlReg | 0x8E, backupISRMask);
    return 0;
}

bool MDrvCmdqIsIdle(void *pPriv)
{
    bool cVar1;

    if (pPriv == NULL)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        cVar1 = 0;
    }
    else
    {
        cVar1 = ((CmdqInterfacePriv_t *)pPriv)->bForceRIU;
        if (cVar1 != 0)
        {
            if (gCmdqDbgLvl & 0x4)
                CamOsPrintf("%s force mode", __FUNCTION__);
        }
        else
        {
            CamOsMutexLock(pPriv + 0x20);
            cVar1 = HAL_CMDQ_Read_Idle_Done(*(HALCmdqIPSupport_e *)((int)pPriv + 8));
            CamOsMutexUnlock(pPriv + 0x20);
        }
    }
    return cVar1;
}

short unsigned int MDrvCmdqReadIrqStatus(void *pPriv)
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

int MDrvCmdqResetEngine(void *pPriv)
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

void MDrvCmdqSetWeight(void *pPriv, unsigned int nWeight)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    HAL_CMDQ_SetWeight(pPrivData->nCmdqDrvIpId, nWeight);
}

inline int MDrvAbortCmdqCommand(void *pPriv)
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

int MDrvCmdqWriteDummyCmdForRiu(void *pPriv, short unsigned int nValue)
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

int MDrvCmdqWriteDummyRegister(void *pPriv, short unsigned int nValue)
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

unsigned int MDrvGetDummyRegisterRiuAddr(void *pPriv)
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

short unsigned int MDrvCmdqReadDummyRegister(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __func__);
        return 0;
    }
    return HAL_CMDQ_Read_Dummy_Register(pPrivData->nCmdqDrvIpId);
}

void MDrvCmdDbgWriteDummy(void *pPriv, unsigned int value)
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

unsigned int MDrvCmdDbgReadDummy(void *pPriv)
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

void MDrvCmdqDumpIrqErr(short unsigned int id, short unsigned int nIrqStatus)
{
    u32 uVar1;

    if ((nIrqStatus & 0x1700) != 0)
    {
        if (nIrqStatus == 0x400)
        {
            uVar1 = 2;
        }
        else if (nIrqStatus == 0x1000)
        {
            uVar1 = 3;
        }
        else
        {
            uVar1 = (u32)(nIrqStatus == 0x200);
        }
        CamOsPrintf("[CMDQ]cmdq(%d)\x1b[35m ERR: %s \x1b[m(0x%08x)\n",id,_MDrvCmdqIrqErrStr + uVar1,nIrqStatus);
        return;
    }
}

inline int MDrvCmdqGetHWNum(void)
{
    return CMDQ_NUMBER_MAX;
}

unsigned int MDrvCmdqGetAppEventDummyRegAddr(void *pPriv)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    return HAL_CMDQ_GetHWDummyRegAddr(pPrivData->nCmdqDrvIpId);
}

short unsigned int MDrvCmdqEarlyRunIsIdle(DrvCcmdqId_e eCmdId)
{
    if (gCmdqEarlyRunId & (1 << eCmdId))
    {
        return HAL_CMDQ_Read_Idle_Done(eCmdId);
    }
    return 1;
}

int MDrvCmdqDirectModeEarlyRun(DrvCcmdqId_e eCmdId, unsigned int u32CmdqBufPhyAddr, unsigned int u32CmdqBufSize)
{
    static u8 bInited = 0;
    u32 nDrvIpId = eCmdId;
    u32 nEndaddr;
    u32 u1;
    u32 u2;
    u32 u3;
    u16 u16Bank;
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
            HAL_CMDQ_SetBank(i, CMDQ_RIU_BASE);
        HAL_CMDQ_Set_Engine_Number(CMDQ_NUMBER_MAX);
        bInited = 1;
    }
    gu32_mcu_clk = DrvCmdqGetClk(nDrvIpId);
    if (gu32_mcu_clk == 0)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d-%d)\n", __func__, eCmdId, nDrvIpId);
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
    nEndaddr = u32CmdqBufPhyAddr + u32CmdqBufSize;
    u1 = HAL_CMDQ_Get_Cmdq_RiuAddr(nDrvIpId) & 0xFFFFFF;
    u16Bank = u1 >> 8;
    u2 = u1 >> 9;
    u3 = u1 >> 17;
    pVirBufwrite = (u8 *)(nEndaddr - 0x10 + 0x20000000);
    pVirBufwrite[0] = 0x00;
    pVirBufwrite[1] = 0x00;
    pVirBufwrite[2] = CMDQ_EARLY_RUN_DONE & 0xFF;
    pVirBufwrite[3] = CMDQ_EARLY_RUN_DONE >> 8;
    pVirBufwrite[4] = (u16Bank << 7) | 0x78;
    pVirBufwrite[5] = u2;
    pVirBufwrite[6] = u3;
    pVirBufwrite[7] = CMDQ_CMD_WRITE;
    _MDrvCmdqSetBuffer(nDrvIpId, u32CmdqBufPhyAddr >> 4, nEndaddr >> 4);
    gCmdqEarlyRunId |= (1 << nDrvIpId);
    _MdrvCmdqDcacheFlush(u32CmdqBufPhyAddr + 0x20000000, u32CmdqBufSize);
    HAL_CMDQ_Start(nDrvIpId);
    return 0;
}

int MDrvCmdqDirectModeEarlyRunStop(DrvCcmdqId_e eCmdId)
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

int MDrvCmdqAddByteModeCmd(DrvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel eByteSel, void *pCmdqBuf)
{
    u32 nRegAddr;
    u16 nRegBridgeSetting;
    u8 *pCmdqPtr = (u8 *)pCmdqBuf;

    if (HAL_CMDQ_Get_Reg_Bridge(eCmdId, eByteSel == DRVCMDQ_BYTE_SEL_LBYTE, &nRegAddr, &nRegBridgeSetting))
    {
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
    return -1;
}

void MDrvCmdqSetEngineNumber(unsigned int nCmdqNum)
{
    bool bStatus;

    bStatus = HAL_CMDQ_Set_Engine_Number(nCmdqNum);
    if (!bStatus)
    {
        CamOsPrintf("%s Set engine number error, set to max cmdq number:%d\n", __func__, CMDQ_NUMBER_MAX);
        HAL_CMDQ_Set_Engine_Number(CMDQ_NUMBER_MAX);
    }
}

