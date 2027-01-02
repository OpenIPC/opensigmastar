#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq.h"
#include "hal_cmdq_dbg.h"
#include "hal_cmdq_misc.h"
#include "drvcmdq_stat.h"
#include "iford/hal_cmdq_platform.h"
#include "drv_cmdq_irq.h"
#include "hal_cmdq_internal.h"

#define CMDQ_RIU_BASE         0xFD000000
#define CMDQ_DEFAULT_MCU_CLK  432
#define CMDQ_IRQ_ERR_MASK     0x300
#define CMDQ_IRQ_INVALID_CMD  0x10000
#define CMDQ_IRQ_RUN_CMD_MASK 0xF0
#define CMDQ_DIRECT_MODE      1
#define CMDQ_RING_BUFFER_MODE 4
#define CMDQ_EARLY_RUN_DONE   0xA55A
#define CMDQ_EARLY_RUN_RETRY  10000
#define CMDQ_BUF_WAIT_CNT     150
#define CMDQ_BUF_WAIT_MS      10
#define CMDQ_CACHE_LINE       64
#define CMDQ_RESERVE_NUM      4
#define CMDQ_MAX_COUNT        0xFFFFF
#define CMDQ_MAX_BASE         0xFF
#define CMDQ_MAX_TIMEOUT_NS   2475000000UL
#define CMDQ_NOJUMP_COUNT     0x70000
#define CMDQ_MEMSCRIPT_MAX    64
#define CMDQ_DEV_NAME_LEN     12
#define CMDQ_BUF_NAME_LEN     32

#define CMDQ_CMD_NULL         0x00
#define CMDQ_CMD_WRITE        0x10
#define CMDQ_CMD_WRITE_INT0   0x11
#define CMDQ_CMD_WRITE_INT1   0x12
#define CMDQ_CMD_WAIT         0x20
#define CMDQ_CMD_POLLEQ       0x30
#define CMDQ_CMD_X32DATA      0x80
#define CMDQ_CMD_X32MASK      0x90
#define CMDQ_CMD_POLLNEQ      0xB0

#define CMDQ_RIU_REG16(base, reg) (((volatile u16 *)(base))[(reg)])
#define CMDQ_RIU_REG32(base, reg) (*(volatile u32 *)((base) + (reg)))

struct MhalCmdqAllocateBufferHead_s
{
    MS_U32 u32ListAllocCnt;
    MS_S32 (*AllocMma)(MS_U8 *, MS_U32, MS_PHYADDR *, unsigned long *);
    MS_S32 (*FreeMma)(MS_PHYADDR, unsigned long *);
};

typedef struct MhalCmdqAllocateBufferHead_s MhalCmdqAllocateBufferHead_t;

static MhalCmdqAllocateBufferHead_t g_cmdBufferHead;
static MHAL_CMDQ_CmdqInterface_t g_cmdqOps[HAL_CMDQ_IP_MAX];
static CamOsMutex_t g_initBufMutex;
unsigned int g_cmdqBufferInitDone = 0;

static unsigned int g_pollTimeOut = 0xFF;
static unsigned int g_pollTimeRatio = 2;
static CmdqPollTimeRegInfo_t g_cmdqPollTimeReg[HAL_CMDQ_IP_MAX];

static unsigned int g_cmdqStrFlag = 0;
static CamOsMutex_t g_initSTRMutex;
static unsigned int g_SetEngineNumFlg = 0;
static unsigned int g_TimeOutVal[HAL_CMDQ_IP_MAX];
static unsigned int g_CmdqIrqMsk[HAL_CMDQ_IP_MAX];
static unsigned int g_CmdqDummy[HAL_CMDQ_IP_MAX];

CamOsMutex_t g_initMemBufMutex;
unsigned int g_initMemBufMutexDone = 0;
MhalCmdqMemScriptCtx_t g_cmdqMemScriptCtx[CMDQ_MEMSCRIPT_MAX];
CmdqInterfacePriv_t g_cmdqMemScriptPriv[CMDQ_MEMSCRIPT_MAX];

static unsigned int g_cmdqEarlyRunId = 0;
static unsigned int g_cmdqFreeIdList = 0;

static CamOsMutex_t g_tCmdqHalMutex;
CamOsMutex_t g_tCmdqDyTrigEvtMutex;

unsigned int g_noJumpTimeout = 0x70000;

static MS_S32 _MHal_cmdq_DeleteIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_DeleteRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_RegisterRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_CmdqIsrRunCmdCallBack pCallBackFunc, void *pData);

static MS_U32 _MHal_cmdq_GetCurrentCmdqNumber(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_RegisterIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_CmdqIsrCallBack pCallBackFunc, void *pData);

static MS_S32 _MHal_cmdq_GetMemUsedSize(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_MemAbortBuf(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_GetBankAddress(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32BankAddr);

static MS_S32 _MHal_cmdq_SetWeight(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32Weight);

static MS_S32 _MHal_cmdq_GetSWDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_GetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_ReadStatusCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32CmdqStatus);

static MS_S32 _MHal_cmdq_ByIdClrGroupIrq2(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_EnableIdleNotifyCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable);

static MS_S32 _MHal_cmdq_ReadDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 *u16Value);

static MS_S32 _MHal_cmdq_ResetEngine(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_WriteDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Value);

static MS_U32 _MHal_cmdq_WriteRegX32CmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiX32CmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size);

static MS_U32 _MHal_cmdq_WriteRegX32CmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size);

static MS_U32 _MHal_cmdq_WriteRegCmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size);

static MS_U32 _MHal_cmdq_WriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size);

static MS_U32 _MHal_cmdq_MemWriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_MemCMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size);

static MS_S32 _MHal_cmdq_WriteRegX32CmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value, MS_U32 u32WriteMask);

static MS_S32 _MHal_cmdq_WriteRegX32Cmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value);

static MS_S32 _MHal_cmdq_AddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent);

static MS_S32 _MHal_cmdq_WriteRegWithSeq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Seq, MS_U16 u16Value);

static MS_S32 _MHal_cmdq_WriteRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value);

static MS_S32 _MHal_cmdq_WriteRegWithSeqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Seq, MS_U16 u16Value, MS_U16 u16WriteMask);

static MS_S32 _MHal_cmdq_WriteRegCmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask);

static MS_S32 _MHal_cmdq_PollRegBits_ByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 u32TimeNs);

static MS_S32 _MHal_cmdq_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32TimeNs);

static MS_S32 _MHal_cmdq_KickOffCmdqByTag(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16TagValue);

static MS_S32 _MHal_cmdq_AbortBuffer(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_IsCmdqEmptyIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL *bIdleVal);

static MS_S32 _MHal_cmdq_KickOffCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _MHal_cmdq_PollRegBits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq);

static MS_S32 _MHal_cmdq_CheckBufAvailable(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32CmdqNum);

static MS_S32 _MHal_cmdq_SetTimeout(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32TimeNs);

static MS_S32 _MHal_cmdq_Init(void)
{
    int i;

    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        g_cmdqOps[i].MHAL_CMDQ_CheckBufAvailable = _MHal_cmdq_CheckBufAvailable;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMask = _MHal_cmdq_WriteRegCmdqMask;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMaskMulti = _MHal_cmdq_WriteRegCmdqMaskMulti;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdq = _MHal_cmdq_WriteRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMulti = _MHal_cmdq_WriteRegCmdqMulti;
        g_cmdqOps[i].MHAL_CMDQ_CmdqPollRegBits = _MHal_cmdq_PollRegBits;
        g_cmdqOps[i].MHAL_CMDQ_CmdqAddWaitEventCmd = _MHal_cmdq_AddWaitEventCmd;
        g_cmdqOps[i].MHAL_CMDQ_WriteDummyRegCmdq = _MHal_cmdq_WriteDummyRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_ReadDummyRegCmdq = _MHal_cmdq_ReadDummyRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_KickOffCmdq = _MHal_cmdq_KickOffCmdq;
        g_cmdqOps[i].MHAL_CMDQ_IsCmdqEmptyIdle = _MHal_cmdq_IsCmdqEmptyIdle;
        g_cmdqOps[i].MHAL_CMDQ_EnableIdleNotifyCmdq = _MHal_cmdq_EnableIdleNotifyCmdq;
        g_cmdqOps[i].MHAL_CMDQ_ByIdClrGroupIrq2 = _MHal_cmdq_ByIdClrGroupIrq2;
        g_cmdqOps[i].MHAL_CMDQ_CmdqAbortBuffer = _MHal_cmdq_AbortBuffer;
        g_cmdqOps[i].MHAL_CMDQ_ReadStatusCmdq = _MHal_cmdq_ReadStatusCmdq;
        g_cmdqOps[i].MHAL_CMDQ_ClearTriggerEvent = _MHal_cmdq_ClearTriggerEvent;
        g_cmdqOps[i].MHAL_CMDQ_CmdqResetEngine = _MHal_cmdq_ResetEngine;
        g_cmdqOps[i].MHAL_CMDQ_CmdqRegisterIsrCallBack = _MHal_cmdq_RegisterIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_CmdqDeleteIsrCallBack = _MHal_cmdq_DeleteIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_KickOffCmdqByTag = _MHal_cmdq_KickOffCmdqByTag;
        g_cmdqOps[i].MHAL_CMDQ_CmdDelay = _MHal_cmdq_CmdDelay;
        g_cmdqOps[i].MHAL_CMDQ_SetTimeout = _MHal_cmdq_SetTimeout;
        g_cmdqOps[i].MHAL_CMDQ_GetCurrentCmdqNumber = _MHal_cmdq_GetCurrentCmdqNumber;
        g_cmdqOps[i].MHAL_CMDQ_CmdqPollRegBits_ByTime = _MHal_cmdq_PollRegBits_ByTime;
        g_cmdqOps[i].MHAL_CMDQ_CmdqGetAppEventDummyRegAddr = _MHal_cmdq_GetAppEventDummyRegAddr;
        g_cmdqOps[i].MHAL_CMDQ_CmdqGetSWDummyRegAddr = _MHal_cmdq_GetSWDummyRegAddr;
        g_cmdqOps[i].MHAL_CMDQ_SetWeight = _MHal_cmdq_SetWeight;
        g_cmdqOps[i].MHAL_CMDQ_GetBankAddress = _MHal_cmdq_GetBankAddress;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegX32Cmdq = _MHal_cmdq_WriteRegX32Cmdq;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegX32CmdqMask = _MHal_cmdq_WriteRegX32CmdqMask;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegX32CmdqMulti = _MHal_cmdq_WriteRegX32CmdqMulti;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegX32CmdqMaskMulti = _MHal_cmdq_WriteRegX32CmdqMaskMulti;
        g_cmdqOps[i].MHAL_CMDQ_CmdqRegisterRunCmdIsrCallBack = _MHal_cmdq_RegisterRunCmdIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_CmdqDeleteRunCmdIsrCallBack = _MHal_cmdq_DeleteRunCmdIsrCallBack;
        g_cmdqOps[i].pCtx = NULL;

        CamOsMemset(&g_tCmdqDbgParam.g_drvCmdPriv[i], 0, sizeof(CmdqInterfacePriv_t));
        g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed = 0;
        g_tCmdqDbgParam.g_drvCmdPriv[i].bFirstFireDone = 0;
        g_tCmdqDbgParam.g_drvCmdPriv[i].nCmdMode = CMDQ_RING_BUFFER_MODE;
        g_tCmdqDbgParam.g_drvCmdPriv[i].nCmdqRiuBase = CMDQ_RIU_BASE;

        Hal_cmdq_SetBank(i, CMDQ_RIU_BASE);
        Hal_cmdq_ClearIrqByFlag(i, CMDQ_IRQ_ERR_MASK);
        Hal_cmdq_SetIsrMsk(i, 0xFFFF);
        Hal_cmdq_SetIsrMsk2(i, 0xFFFF);

        g_cmdqPollTimeReg[i].nCmdqCtlReg = Hal_cmdq_GetCmdqRiuAddr(i);
        g_cmdqPollTimeReg[i].nDummyReg = Hal_cmdq_GetDummy2RegisterRiuAddr(i);
        g_cmdqPollTimeReg[i].nInitDone = 0;
        CMDQ_DBG(CMDQ_DBG_LVL_CMD, "cmd%d add:0x%08x dum:0x%08x\n", i, g_cmdqPollTimeReg[i].nCmdqCtlReg,
                 g_cmdqPollTimeReg[i].nDummyReg);

        g_tCmdqDbgParam.g_u32McuClk = DrvCmdqGetClk(i);
        if (g_tCmdqDbgParam.g_u32McuClk == -1)
        {
            CamOsPrintf("%s get mcu clk error from DTS(%d)\n", __FUNCTION__, i);
            g_tCmdqDbgParam.g_u32McuClk = CMDQ_DEFAULT_MCU_CLK;
        }
        g_noJumpTimeout = ((g_tCmdqDbgParam.g_u32McuClk * 1000000 / 4 / CMDQ_NOJUMP_COUNT) << 24) | CMDQ_NOJUMP_COUNT;
        CMDQ_DBG(CMDQ_DBG_LVL_CMD, "%s cmdq%d get clk=%d TOUT_DO_NOT_JUMP=0x%x\n", __FUNCTION__, i,
                 g_tCmdqDbgParam.g_u32McuClk, g_noJumpTimeout);
        g_TimeOutVal[i] = g_noJumpTimeout;
    }
    Hal_cmdq_SetEngineNumber(HAL_CMDQ_IP_MAX);
    return 0;
}

static void _MHal_cmdq_InitCmdqBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsMemset(&g_cmdBufferHead, 0, sizeof(MhalCmdqAllocateBufferHead_t));
    g_cmdBufferHead.AllocMma = pCmdqMmapInfo->AllocMma;
    g_cmdBufferHead.FreeMma = pCmdqMmapInfo->FreeMma;
}

static void _MHal_cmdq_DbgPause(u32 nIpNum)
{
    Hal_cmdq_Reset2(nIpNum, 0);
}

static void _MHal_cmdq_DbgContinue(u32 nIpNum)
{
    Hal_cmdq_Reset2(nIpNum, 1);
}

static s32 _MHal_cmdq_SetTimerRatio(u32 nIpNum, u32 time, u32 ratio)
{
    Hal_cmdq_SetTimer(nIpNum, time);
    Hal_cmdq_SetRatio(nIpNum, ratio);
    return 0;
}

void MHal_cmdq_DumpIrqErr(u16 id, u32 nIrqStatus)
{
    char aIrqErrStr[5][20] = {"POLLNEQ_TIMEOUT", "POLLEQ_TIMEOUT", "WAIT_TRIG_TIMEOUT", "WRITE_TIMEOUT",
                              "INVALID_CMD"};
    u8 errStr;

    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        nIrqStatus &= 0xFFFF0000;
        switch (nIrqStatus)
        {
            case 0x40000:
                errStr = 1;
                break;
            case 0x80000:
                errStr = 2;
                break;
            case 0x100000:
                errStr = 3;
                break;
            case 0x10000:
                errStr = 4;
                break;
            default:
                errStr = 0;
                break;
        }
        CamOsPrintf("[CMDQ]cmdq(%d)\033[35m ERR: %s \033[m(0x%08x)\n", id, aIrqErrStr[errStr], nIrqStatus);
    }
}

void MHal_cmdq_AnalysisCrashCommand(void *pPriv, u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit,
                                    u32 command_15_0_bit, u8 dump_mode)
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
        case CMDQ_CMD_WRITE_INT0:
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
            pTrigEventStr = Hal_cmdq_GetTrigEventStr(pPrivData->CmdqIpId, uTriggerBusBits);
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
        case CMDQ_CMD_X32DATA:
            uBank = (((command_63_56_bit << 16) + command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uValue = (command_31_16_bit << 16) | command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mX32_Data%s Bank:0x%04x; Offset:0x%02x; Value:0x%08x\033[m\n", timeoutStr, uBank,
                        uOffset, uValue);
            break;
        case CMDQ_CMD_X32MASK:
            uBank = (((command_63_56_bit << 16) + command_55_32_bit) & 0x7FFFFF) >> 7;
            uOffset = command_55_32_bit & 0x7F;
            uWMask = (command_31_16_bit << 16) | command_15_0_bit;
            CamOsPrintf("[CMDQ]\033[35mX32_Mask%s Bank:0x%04x; Offset:0x%02x; Mask:0x%08x\033[m\n", timeoutStr, uBank,
                        uOffset, uWMask);
            break;
        default:
            CamOsPrintf("[CMDQ]\033[35mUnknown command\033[m\n");
            break;
    }
}

void MHal_cmdq_PrintfCrashCommand(void *pPriv)
{
    char aCmdStr[8][8] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ", "X32DATA", "X32MASK", "INVAILD"};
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

    commandBit15To0 = Hal_cmdq_ErrorCommand(pPrivData->CmdqIpId, 0x00000);
    commandBit31To16 = Hal_cmdq_ErrorCommand(pPrivData->CmdqIpId, 0x10000);
    commandBit55To32 = Hal_cmdq_ErrorCommand(pPrivData->CmdqIpId, 0x20000);
    commandBit63To56 = Hal_cmdq_ErrorCommand(pPrivData->CmdqIpId, 0x30000);

    cmd = (commandBit63To56 & 0xF000) >> 12;
    dbg = (commandBit63To56 & 0x0F00) >> 8;
    adr = (((commandBit63To56 & 0xFF) << 16) | commandBit55To32) << 1;
    dat = commandBit31To16;
    mask = commandBit15To0;
    switch (cmd)
    {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
            break;
        case 0xB:
            cmd = 4;
            break;
        case 0x8:
            cmd = 5;
            break;
        case 0x9:
            cmd = 6;
            break;
        default:
            cmd = 7;
            break;
    }

    CamOsPrintf("[CMDQ]\033[35mCmd data = 0x%04X : 0x%04X : 0x%04X : 0x%04X  \033[m\n", commandBit63To56,
                commandBit55To32, commandBit31To16, commandBit15To0);
    CamOsPrintf("[CMDQ]\033[35mCmd:%s, dbg:%x, adr:%06x, dat:%04x, mask:%04x \033[m\n", aCmdStr[cmd], dbg, adr, dat,
                mask);
    MHal_cmdq_AnalysisCrashCommand(pPrivData, commandBit63To56, commandBit55To32, commandBit31To16, commandBit15To0, 0);
}

static void _MHal_cmdq_StatusIsr(u32 eIntNum, void *dev_id)
{
    u32 u32IrqFlag;
    CamOsTimespec_t tRes;
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;
    u32 pointerFifo;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)dev_id;

    if (!pPrivData)
    {
        CamOsPrintf("%s cmdq IRQ(%d) Unknow PrivData\n", __FUNCTION__, eIntNum);
        return;
    }

    u32IrqFlag = Hal_cmdq_ReadFinalIrqStatus(pPrivData->CmdqIpId);
    Hal_cmdq_ClearIrqByFlag(pPrivData->CmdqIpId, u32IrqFlag);
    CamOsGetTimeOfDay(&tRes);
    CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "[CMDQ]cmdq%d irq(%d) status(0x%x) time(%llu-%llu)\n", pPrivData->CmdqIpId,
             pPrivData->nCmdqIrq, u32IrqFlag, tRes.nSec, tRes.nNanoSec);

    if ((u32IrqFlag & CMDQ_IRQ_RUN_CMD_MASK) && pPrivData->pCmdqIsrRunCmdCallBack)
    {
        if (u32IrqFlag & 0x10)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->CmdqIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL0,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x20)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->CmdqIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL1,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x40)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->CmdqIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL2,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x80)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->CmdqIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL3,
                                              pPrivData->pRunCmdIsrCbData);
        }
    }

    if (u32IrqFlag & CMDQ_IRQ_ERR_MASK)
    {
        if (pPrivData->pCmdqIsrCallBack)
        {
            pPrivData->pCmdqIsrCallBack(pPrivData->CmdqIpId, pPrivData->pIsrCbData);
        }
        MHal_cmdq_DumpIrqErr(pPrivData->CmdqIpId, u32IrqFlag);
        if (u32IrqFlag & CMDQ_IRQ_INVALID_CMD)
        {
            CamOsPrintf("[CMDQ]\033[35m ERR: Please check the Cmdq Buf is correct!! \033[m\n");
        }
        else
        {
            MHal_cmdq_PrintfCrashCommand(pPrivData);
            s = pPrivData->tCmdqInfo.pBufStart;
            e = pPrivData->tCmdqInfo.pBufEnd;
            w = pPrivData->tCmdqInfo.pBufWrite;
            r = (ss_miu_addr_t)Hal_cmdq_ReadPointer(pPrivData->CmdqIpId) << 4;
            pointerFifo = Hal_cmdq_BuffReadPointer(pPrivData->CmdqIpId);
            CamOsPrintf(
                "[CMDQ]dram(s, e, w, r)=(0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx) sram(w,r)=(%03d,%03d)\n", s, e, w, r,
                pointerFifo & 0x7F, (pointerFifo >> 16) & 0x7F);
        }
    }
}

static void _MHal_cmdq_DeInitPrivData(CmdqInterfacePriv_t *pPrivData)
{
    Hal_cmdq_SetIsrMsk(pPrivData->CmdqIpId, 0xFFFF);
    Hal_cmdq_SetIsrMsk2(pPrivData->CmdqIpId, 0xFFFF);
    pPrivData->bUsed = 0;
    pPrivData->bFirstFireDone = 0;
    pPrivData->u16CmdqBackIrqMask = 0;
    if (pPrivData->nCmdqIsIrqReq == 1)
    {
        CamOsPrintf("CMDQ - IRQ Free %d \r\n", pPrivData->CmdqIpId);
        CamOsIrqFree(pPrivData->nCmdqIrq, pPrivData);
        pPrivData->nCmdqIsIrqReq = 0;
    }
    Hal_cmdq_Stop(pPrivData->CmdqIpId);
    CamOsMutexDestroy(&pPrivData->tCmdqMutex);
    DrvCmdqStatClear(pPrivData->CmdqIpId);
}

static CmdqInterfacePriv_t *_MHal_cmdq_InitPrivData(u32 eCmdId, int nMode)
{
    CmdqInterfacePriv_t *pPrivData;
    int i;
    int nIrqNum;
    u32 nReadyRetry;
    u32 nDummyRegValue;
    u64 u64StartTime;
    static char sCmdqDevName[HAL_CMDQ_IP_MAX + 1][CMDQ_DEV_NAME_LEN];

    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed && g_tCmdqDbgParam.g_drvCmdPriv[i].CmdqIpId == eCmdId)
        {
            CamOsPrintf("%s private data have allocated(%d)\n", __FUNCTION__, eCmdId);
            return NULL;
        }
    }

    pPrivData = &g_tCmdqDbgParam.g_drvCmdPriv[eCmdId];
    pPrivData->nCmdMode = (nMode == 0) ? CMDQ_RING_BUFFER_MODE : CMDQ_DIRECT_MODE;
    pPrivData->bUsed = 1;
    pPrivData->CmdqIpId = eCmdId;
    CamOsMutexInit(&pPrivData->tCmdqMutex);

    nIrqNum = DrvCmdqGetIrqNum(eCmdId);
    if (nIrqNum == -1)
    {
        CamOsPrintf("%s, cmdq_%d get irq fail\n", __FUNCTION__, eCmdId);
        _MHal_cmdq_DeInitPrivData(pPrivData);
        return NULL;
    }
    pPrivData->nCmdqIrq = nIrqNum;

    if (g_cmdqEarlyRunId & (1 << eCmdId))
    {
        nReadyRetry = CMDQ_EARLY_RUN_RETRY;
        u64StartTime = CamOsGetTimeInMs();
        while (1)
        {
            nDummyRegValue = Hal_cmdq_ReadDummyRegister(pPrivData->CmdqIpId);
            if ((u16)nDummyRegValue == CMDQ_EARLY_RUN_DONE)
            {
                g_cmdqEarlyRunId &= ~(1 << eCmdId);
                CamOsPrintf("[%s] CMDQ reg=0x%X, EarlyInit done, wait done cost %lldms \n", __FUNCTION__,
                            (u16)nDummyRegValue, CamOsGetTimeInMs() - u64StartTime);
                break;
            }
            if (!(g_cmdqEarlyRunId & (1 << eCmdId)))
            {
                CamOsPrintf("Warning: Early run is stop by MDrv_cmdq_DirectModeEarlyRunStop, wait done cost %lldms\n",
                            CamOsGetTimeInMs() - u64StartTime);
                break;
            }
            CamOsUsSleep(1000);
            nReadyRetry--;
            if (nReadyRetry == 0)
            {
                CamOsPrintf("\033[35mCMDQ %d early run not finish!!\033[m\n", eCmdId);
                _MHal_cmdq_DeInitPrivData(pPrivData);
                return NULL;
            }
        }
    }

    Hal_cmdq_Enable(pPrivData->CmdqIpId);
    _MHal_cmdq_DbgPause(pPrivData->CmdqIpId);
    _MHal_cmdq_DbgContinue(pPrivData->CmdqIpId);
    if (!Hal_cmdq_SetMode(pPrivData->CmdqIpId, pPrivData->nCmdMode))
    {
        _MHal_cmdq_DeInitPrivData(pPrivData);
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return NULL;
    }
    _MHal_cmdq_SetTimerRatio(pPrivData->CmdqIpId, g_pollTimeOut, g_pollTimeRatio);
    Hal_cmdq_ResetSoftInterrupt(pPrivData->CmdqIpId);
    Hal_cmdq_ClearIrqByFlag(pPrivData->CmdqIpId, CMDQ_IRQ_ERR_MASK);
    Hal_cmdq_SetIsrMsk(pPrivData->CmdqIpId, (u16)~CMDQ_IRQ_ERR_MASK);
    pPrivData->u16CmdqBackIrqMask = Hal_cmdq_GetIsrMsk(pPrivData->CmdqIpId);
    Hal_cmdq_SetIsrMsk2(pPrivData->CmdqIpId, 0xFFFF);

    CamOsPrintf("CMDQ - IRQ Request %d \r\n", eCmdId);
    pPrivData->nCmdqIsIrqReq = 1;
    CamOsSnprintf(sCmdqDevName[eCmdId], CMDQ_DEV_NAME_LEN, "cmdq%d", eCmdId);
    if (CamOsIrqRequest(nIrqNum, _MHal_cmdq_StatusIsr, sCmdqDevName[eCmdId], pPrivData))
    {
        CamOsPrintf("CMDQ request irq(%d) fail#\n", nIrqNum);
        _MHal_cmdq_DeInitPrivData(pPrivData);
        return NULL;
    }
    DrvCmdqStatClear(eCmdId);
    return pPrivData;
}

s32 MHal_cmdq_SetBuffer(u32 nIpNum, u32 StartAddr, u32 EndAddr)
{
    if (nIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s IPid is ill(%d)\n", __FUNCTION__, nIpNum);
        return -1;
    }
    Hal_cmdq_SetStartPointer(nIpNum, StartAddr);
    Hal_cmdq_SetEndPointer(nIpNum, EndAddr);
    Hal_cmdq_WritePointer(nIpNum, StartAddr);
    Hal_cmdq_Reset(nIpNum);
    CMDQ_DBG(CMDQ_DBG_LVL_CMD, "set cmd%d buffer from 0x%08x to 0x%08x\n", nIpNum, StartAddr, EndAddr);
    return 0;
}

static void _MHal_cmdq_SetBufInfo(CmdqInterfacePriv_t *pPrivData)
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
    pPrivData->tCmdqInfo.nTotalCmdCount = (pPrivData->tCmdqInfo.pBufEnd - pPrivData->tCmdqInfo.pBufStart + 0x10) >> 3;
    pPrivData->tCmdqInfo.bIncreaseCount = 1;

    nStartAddr = pPrivData->tCmdqInfo.pBufStart >> 4;
    nEndaddr = pPrivData->tCmdqInfo.pBufEnd >> 4;
    MHal_cmdq_SetBuffer(pPrivData->CmdqIpId, nStartAddr, nEndaddr);
}

static void *_MHal_cmdq_TransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, ss_miu_addr_t PhyBufAddr)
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

static MS_S32 _MHal_cmdq_DeleteIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (pCmdqPriv->bUsed)
    {
        pCmdqPriv->pCmdqIsrCallBack = NULL;
        pCmdqPriv->pIsrCbData = NULL;
    }
    return 0;
}

static MS_S32 _MHal_cmdq_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    return 0;
}

static MS_S32 _MHal_cmdq_DeleteRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    if (pCmdqPriv->bUsed)
    {
        pCmdqPriv->pCmdqIsrRunCmdCallBack = NULL;
    }
    return 0;
}

static MS_S32 _MHal_cmdq_RegisterRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_CmdqIsrRunCmdCallBack pCallBackFunc, void *pData)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    if (pCmdqPriv->bUsed == 0)
    {
        CamOsPrintf("%s CMDQ Uninitialized\n", __FUNCTION__);
        return -1;
    }
    pCmdqPriv->pCmdqIsrRunCmdCallBack = pCallBackFunc;
    pCmdqPriv->pRunCmdIsrCbData = pData;
    return 0;
}

static MS_U32 _MHal_cmdq_GetCurrentCmdqNumber(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    return pCmdqPriv->tCmdqInfo.nCurCmdCount;
}

static MS_S32 _MHal_cmdq_RegisterIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_CmdqIsrCallBack pCallBackFunc, void *pData)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (pCmdqPriv->bUsed == 0)
    {
        CamOsPrintf("%s CMDQ Uninitialized\n", __FUNCTION__);
        return -1;
    }
    pCmdqPriv->pCmdqIsrCallBack = pCallBackFunc;
    pCmdqPriv->pIsrCbData = pData;
    return 0;
}

static MS_S32 _MHal_cmdq_GetMemUsedSize(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }
    return pCmdqPriv->tCmdqInfo.nCurCmdCount * 8;
}

static void _MHal_cmdq_HashTableDeInit(HasSsHtable_t *pHsTable)
{
    if (!pHsTable)
    {
        CamOsPrintf("%s Pls check input params \n", __FUNCTION__);
        return;
    }
    if (SsHtIsInitialized(pHsTable))
    {
        SsHtDestroy(pHsTable);
    }
    CamOsMemset(pHsTable, 0, sizeof(HasSsHtable_t));
}

static void _MHal_cmdq_HashTableInit(HasSsHtable_t *pHsTable)
{
    CamOsMemset(pHsTable, 0, sizeof(HasSsHtable_t));
    if (!SsHtIsInitialized(pHsTable))
    {
        SsHtSetup(pHsTable, sizeof(u64), sizeof(u32), 0);
    }
}

static MS_S32 _MHal_cmdq_MemAbortBuf(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }
    if (pCmdqPriv->bBufSource && pCmdqPriv->phHsTable->RefCnt > 1)
    {
        CamOsPrintf("[%s] Must be destory dup memory cmdq first.\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    _MHal_cmdq_HashTableDeInit(pCmdqPriv->phHsTable);
    pCmdqPriv->phHsTable->RefCnt++;
    pCmdqPriv->tCmdqInfo.nCurCmdCount = 0;
    pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufStart;
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_GetBankAddress(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32BankAddr)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    Hal_cmdq_GetBank(pCmdqPriv->CmdqIpId, u32BankAddr);
    return 0;
}

static MS_S32 _MHal_cmdq_SetWeight(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32Weight)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    Hal_cmdq_SetWeight(pCmdqPriv->CmdqIpId, u32Weight);
    return 0;
}

static MS_S32 _MHal_cmdq_GetSWDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    return Hal_cmdq_GetSWDummyRegAddr(pCmdqPriv->CmdqIpId);
}

static MS_S32 _MHal_cmdq_GetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    return Hal_cmdq_GetHWDummyRegAddr(pCmdqPriv->CmdqIpId);
}

static MS_S32 _MHal_cmdq_ReadStatusCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32CmdqStatus)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    *u32CmdqStatus = Hal_cmdq_ReadIrqStatus(pCmdqPriv->CmdqIpId);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_ByIdClrGroupIrq2(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    if (Hal_cmdq_ByIdClrGroupIrq2(pCmdqPriv->CmdqIpId) < 0)
    {
        return -1;
    }
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_EnableIdleNotifyCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    if (Hal_cmdq_EnableIdleNotify(pCmdqPriv->CmdqIpId, bEnable) < 0)
    {
        return -1;
    }
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_ReadDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 *u16Value)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    *u16Value = Hal_cmdq_ReadDummyRegister(pCmdqPriv->CmdqIpId);
    return 0;
}

static MS_S32 _MHal_cmdq_ResetEngineByPriv(CmdqInterfacePriv_t *pCmdqPriv)
{
    s32 ret;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv data error\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    pCmdqPriv->tCmdqBuf.BufPhy = pCmdqPriv->nCmdqPhyBase;
    pCmdqPriv->tCmdqBuf.BufVir = pCmdqPriv->pCmdqVirBase;
    _MHal_cmdq_SetBufInfo(pCmdqPriv);
    pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufStart;
    pCmdqPriv->tCmdqInfo.pBufReadHw = 0;
    pCmdqPriv->tCmdqInfo.pBufFireWriteHw = 0;
    pCmdqPriv->tCmdqInfo.nCurCmdCount = 0;
    pCmdqPriv->bFirstFireDone = 0;
    g_tCmdqDbgParam.g_u32PeakCmdNum[pCmdqPriv->CmdqIpId] = 0;
    _MHal_cmdq_DbgPause(pCmdqPriv->CmdqIpId);
    _MHal_cmdq_DbgContinue(pCmdqPriv->CmdqIpId);

    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    ret = Hal_cmdq_ReleaseTrigBus(pCmdqPriv->CmdqIpId);
    if (ret)
    {
        CamOsPrintf("%s ReleaseTrigBus fail ! nCmdqId=%d\n", __FUNCTION__, pCmdqPriv->CmdqIpId);
        CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return -1;
    }
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_ResetEngine(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    return _MHal_cmdq_ResetEngineByPriv((CmdqInterfacePriv_t *)pCmdinf->pCtx);
}

static u32 _MHal_cmdq_CheckBufferAvail(void *pPriv, u32 nCmdqNum)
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
        pPrivData->tCmdqInfo.pBufReadHw = Hal_cmdq_ReadPointer(pPrivData->CmdqIpId);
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
    CamOsPrintf("Internal cmdq error(0x%08llx-0x%08llx)!\n", w, r);
    return 0;
}

MS_S32 MHal_cmdq_CheckBufferAvailTimeout(void *pPriv, MS_U32 u32CmdqNum)
{
    u32 nCmdcnt;
    u32 nWaitCnt = CMDQ_BUF_WAIT_CNT;
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t w;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        return u32CmdqNum;
    }

    nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, u32CmdqNum);
    while (nCmdcnt == 0)
    {
        CamOsMsSleep(CMDQ_BUF_WAIT_MS);
        if (nWaitCnt-- == 0)
        {
            CamOsPrintf("%s Wait cmdq buffer TimeOut(%d)\n", __FUNCTION__, u32CmdqNum);
            s = pPrivData->tCmdqInfo.pBufStart;
            e = pPrivData->tCmdqInfo.pBufEnd;
            w = pPrivData->tCmdqInfo.pBufWrite;
            CamOsPrintf("CMDQ(%d): (s, e, w, r)=(0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx) , nCurCmdCount =%d \n",
                        pPrivData->CmdqIpId, s, e, w,
                        (ss_miu_addr_t)Hal_cmdq_ReadPointer(pPrivData->CmdqIpId), pPrivData->tCmdqInfo.nCurCmdCount);
            CamOsPrintf("CMDQ(%d): bFirstFireDone=%d\n", pPrivData->CmdqIpId, pPrivData->bFirstFireDone);
            MHal_cmdq_PrintfCrashCommand(pPrivData);
            CamOsCallStack();
            return 0;
        }
        nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, u32CmdqNum);
    }
    return nCmdcnt;
}

u32 MHal_cmdq_GetAvailCmdqNumber(void *pPriv)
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
        pPrivData->tCmdqInfo.pBufReadHw = Hal_cmdq_ReadPointer(pPrivData->CmdqIpId);
        r = pPrivData->tCmdqInfo.pBufReadHw << 4;
        CMDQ_DBG(CMDQ_DBG_LVL_CMD, "%s ReadHw=0x%08llx\n", __FUNCTION__, r);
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

s32 MHal_cmdq_InsertOneCommand(void *pPriv, u32 high_32, u32 low_32)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;
    u32 *pVirBufwrite;
    DrvCmdqStatCmdType_e eCmdType;

    CMDQ_DBG(CMDQ_DBG_LVL_CMD, " cmdq(%d) -> 0x%04x 0x%04x \n", pPrivData->CmdqIpId, high_32, low_32);

    pVirBufwrite = (u32 *)_MHal_cmdq_TransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufWrite);
    pVirBufwrite[0] = low_32;
    pVirBufwrite[1] = high_32;

    pPrivData->tCmdqInfo.pBufWrite += 8;
    if (pPrivData->tCmdqInfo.bIncreaseCount)
    {
        pPrivData->tCmdqInfo.nCurCmdCount++;
    }

    if (pPrivData->tCmdqInfo.pBufWrite >= pPrivData->tCmdqInfo.pBufEnd + 0x10)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_BUF, " cmdq write >= cmdq end(0x%08llx-0x%08llx)\n",
                 pPrivData->tCmdqInfo.pBufWrite, pPrivData->tCmdqInfo.pBufEnd);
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
        case CMDQ_CMD_X32DATA:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_X32DATA;
            break;
        case CMDQ_CMD_X32MASK:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_X32MASK;
            break;
        default:
            eCmdType = E_DRVCMDQSTAT_CMDTYPE_INVALID;
            break;
    }
    DrvCmdqStatCmdCountIncrease(pPrivData->CmdqIpId, eCmdType, 1);
    return 0;
}

static s32 _MHal_cmdq_InsertOneWriteCommand(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 h32;
    u32 l32;
    u16 nWMask;

    nWMask = ~write_mask;
    h32 = (CMDQ_CMD_WRITE << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    return MHal_cmdq_InsertOneCommand(pPriv, h32, l32);
}

static s32 _MHal_cmdq_InsertOneWriteX32Command(void *pPriv, u32 reg_addr, u32 value, u32 write_mask)
{
    u32 h32;

    if (write_mask)
    {
        h32 = (CMDQ_CMD_X32MASK << 24) | (reg_addr >> 1);
        MHal_cmdq_InsertOneCommand(pPriv, h32, ~write_mask);
    }
    h32 = (CMDQ_CMD_X32DATA << 24) | (reg_addr >> 1);
    MHal_cmdq_InsertOneCommand(pPriv, h32, value);
    return 0;
}

s32 MHal_cmdq_WriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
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
    nCmdcnt = MHal_cmdq_CheckBufferAvailTimeout(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MHal_cmdq_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    h32 = (CMDQ_CMD_WRITE << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    MHal_cmdq_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MHal_cmdq_WriteX32CommandMask(void *pPriv, u32 reg_addr, u32 value, u32 write_mask)
{
    u32 nCmdcnt;
    u32 nCmdqNum;
    u32 h32;
    u32 nWMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        if (write_mask != 0xFFFFFFFF)
        {
            value = (CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, reg_addr) & ~write_mask) | (value & write_mask);
        }
        CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, reg_addr) = value;
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdqNum = 1;
    nWMask = write_mask;
    if (write_mask != 0xFFFFFFFF)
    {
        nWMask = ~write_mask;
        nCmdqNum = 2;
    }
    nCmdcnt = MHal_cmdq_CheckBufferAvailTimeout(pPrivData, nCmdqNum);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MHal_cmdq_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    if (nWMask != 0xFFFFFFFF)
    {
        h32 = (CMDQ_CMD_X32MASK << 24) | (reg_addr >> 1);
        MHal_cmdq_InsertOneCommand(pPrivData, h32, nWMask);
    }
    h32 = (CMDQ_CMD_X32DATA << 24) | (reg_addr >> 1);
    MHal_cmdq_InsertOneCommand(pPrivData, h32, value);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static s32 _MHal_cmdq_WriteCommand(void *pPriv, u32 reg_addr, u16 value)
{
    return MHal_cmdq_WriteCommandMask(pPriv, reg_addr, value, 0xFFFF);
}

MS_S32 MHal_cmdq_ServiceAllocBuf(CmdqInterfacePriv_t *pCmdqPriv, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp)
{
    MS_S32 s32Ret;
    MS_U32 u32AllocSize;
    MS_PHYADDR phyAddr = 0;
    unsigned long virAddr = 0;
    char aName[CMDQ_BUF_NAME_LEN] = {0};

    if (pCmdqBufDesp->u32CmdqBufSizeAlign == 0)
    {
        pCmdqBufDesp->u32CmdqBufSizeAlign = 0x10;
    }

    u32AllocSize = ((pCmdqBufDesp->u32CmdqBufSize + pCmdqBufDesp->u32CmdqBufSizeAlign - 1)
                    / pCmdqBufDesp->u32CmdqBufSizeAlign)
                   * pCmdqBufDesp->u32CmdqBufSizeAlign;
    if (u32AllocSize == 0)
    {
        CamOsPrintf("[CMDQ]%d Allocate buffer zero \n", pCmdqPriv->CmdqIpId);
        return -1;
    }

    CamOsSnprintf(aName, CMDQ_BUF_NAME_LEN, "cmdq%d", pCmdqPriv->CmdqIpId);
    s32Ret = g_cmdBufferHead.AllocMma((MS_U8 *)aName, u32AllocSize, &phyAddr, &virAddr);
    if (s32Ret)
    {
        CamOsPrintf("[CMDQ]%d Allocate buffer fail \n", pCmdqPriv->CmdqIpId);
        return s32Ret;
    }

    pCmdqPriv->tCmdqBuf.BufPhy = phyAddr;
    pCmdqPriv->tCmdqBuf.BufVir = (void *)virAddr;
    pCmdqPriv->tCmdqBuf.nBufSize = u32AllocSize;
    pCmdqPriv->nCmdqPhyBase = phyAddr;
    pCmdqPriv->pCmdqVirBase = (unsigned long *)virAddr;
    g_cmdBufferHead.u32ListAllocCnt++;
    CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "CMDQ_ALLOC phybase: %llx, virbase: %lx, phy: %llx, vir: %lx, cnt: %d\n",
             pCmdqPriv->nCmdqPhyBase, (unsigned long)pCmdqPriv->pCmdqVirBase, pCmdqPriv->tCmdqBuf.BufPhy,
             (unsigned long)pCmdqPriv->tCmdqBuf.BufVir, g_cmdBufferHead.u32ListAllocCnt);
    return s32Ret;
}

static void MHal_cmdq_ServiceReleaseBuf(CmdqInterfacePriv_t *pCmdqPriv)
{
    if (!g_cmdBufferHead.FreeMma)
    {
        CamOsPrintf("[CMDQ]%d free callback is not init \n", pCmdqPriv->CmdqIpId);
        return;
    }

    CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "CMDQ_FREE phybase: %llx, virbase: %lx, phy: %llx, vir: %lx, cnt: %d\n",
             pCmdqPriv->nCmdqPhyBase, (unsigned long)pCmdqPriv->pCmdqVirBase, pCmdqPriv->tCmdqBuf.BufPhy,
             (unsigned long)pCmdqPriv->tCmdqBuf.BufVir, g_cmdBufferHead.u32ListAllocCnt - 1);
    g_cmdBufferHead.FreeMma(pCmdqPriv->nCmdqPhyBase, pCmdqPriv->pCmdqVirBase);
    g_cmdBufferHead.u32ListAllocCnt--;
}

static s32 _MHal_cmdq_CalcuTimeoutVlaue(u32 nTimens, u32 *pTimeBase, u32 *pTimeCount)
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
    nTotalNs = g_tCmdqDbgParam.g_u32McuClk * (nTimens / 1000) + (g_tCmdqDbgParam.g_u32McuClk * (nTimens % 1000)) / 1000;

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
                        (CMDQ_MAX_COUNT * CMDQ_MAX_BASE) / g_tCmdqDbgParam.g_u32McuClk / 1000);
        }
    }

    *pTimeCount = nBestTimeCount;
    *pTimeBase = nBestTimeBase;
    return 0;
}

static s32 _MHal_cmdq_PollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, u8 bPollEq)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = MHal_cmdq_CheckBufferAvailTimeout(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nWMask = ~write_mask;
    h32 = ((bPollEq ? CMDQ_CMD_POLLEQ : CMDQ_CMD_POLLNEQ) << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    MHal_cmdq_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 MHal_cmdq_PollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, u8 bPollEq, u32 nTimeNs)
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

    _MHal_cmdq_CalcuTimeoutVlaue(nTimeNs, &nTimeBase, &nTimeCount);
    nRegValue = nTimeCount & 0xFFFF;
    MHal_cmdq_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x50, nRegValue, 0xFFFF);
    nSetPollTimeValue = (u16)(nTimeBase << 8) | ((nTimeCount >> 16) & 0xF);
    MHal_cmdq_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x52, nSetPollTimeValue,
                               0xFFFF);
    if (_MHal_cmdq_PollEqCommandMask(pPrivData, reg_addr, value, write_mask, bPollEq))
    {
        return -1;
    }
    nRegValue = g_noJumpTimeout & 0xFFFF;
    MHal_cmdq_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x50, nRegValue, 0xFFFF);
    nSetPollTimeValue = ((g_noJumpTimeout >> 16) & 0xF) | ((g_noJumpTimeout >> 24) << 8);
    MHal_cmdq_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x52, nSetPollTimeValue,
                               0xFFFF);
    return 0;
}

int CMDQ_Log_Get(void)
{
    return g_tCmdqDbgParam.g_cmdqDbgLvl;
}

MS_U32 MHal_cmdq_GetCmdqHWNumber(void)
{
    return HAL_CMDQ_IP_MAX;
}

static s32 _MHal_cmdq_GetFreeId(s32 nCmdqId)
{
    int i;

    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("[CMDQ] ERROR ! g_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return -1;
    }

    CamOsMutexLock(&g_tCmdqHalMutex);
    if (nCmdqId < 0)
    {
        for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
        {
            if (!(g_cmdqFreeIdList & (1 << i)))
            {
                g_cmdqFreeIdList |= (1 << i);
                CamOsMutexUnlock(&g_tCmdqHalMutex);
                return i;
            }
        }
    }
    else if (nCmdqId < HAL_CMDQ_IP_MAX)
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

MS_S32 MHal_cmdq_GetFreeId(void)
{
    return _MHal_cmdq_GetFreeId(-1);
}

MS_S32 MHal_cmdq_GetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp)
{
    s32 i;
    s32 nGroup;

    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("[CMDQ] ERROR ! g_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return -1;
    }
    if (bridgeIp < E_MHAL_CMDQ_MIPI_TX_CSI || bridgeIp >= E_MHAL_CMDQ_BRIDGE_IP_MAX)
    {
        return -1;
    }
    nGroup = Hal_cmdq_GetBridgeGroup(bridgeIp);
    if (nGroup < HAL_CMDQ_GROUP_MAX)
    {
        return -1;
    }

    CamOsMutexLock(&g_tCmdqHalMutex);
    for (i = nGroup * HAL_CMDQ_IP_PER_GROUP; i < (nGroup + 1) * HAL_CMDQ_IP_PER_GROUP; i++)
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

MS_S32 MHal_cmdq_GetSpecificId(MS_S32 nCmdqId)
{
    return _MHal_cmdq_GetFreeId(nCmdqId);
}

void MHal_cmdq_ReleaseId(MS_S32 nCmdqId)
{
    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("[CMDQ] ERROR ! g_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return;
    }

    CamOsMutexLock(&g_tCmdqHalMutex);
    if (nCmdqId < HAL_CMDQ_IP_MAX)
    {
        g_cmdqFreeIdList &= ~(1 << nCmdqId);
    }
    CamOsMutexUnlock(&g_tCmdqHalMutex);
}

MS_S32 MHal_cmdq_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    if (!g_cmdqBufferInitDone)
    {
        _MHal_cmdq_InitCmdqBuffer(pCmdqMmapInfo);
        _MHal_cmdq_Init();
        DrvCmdqStatInit();
        CamOsMutexInit(&g_initBufMutex);
        CamOsMutexInit(&g_tCmdqHalMutex);
        CamOsMutexInit(&g_initSTRMutex);
        g_cmdqBufferInitDone = 1;
    }
    return 0;
}

MS_S32 MHal_cmdq_DeinitCmdqMmapInfo(void)
{
    int i;

    if (g_cmdqBufferInitDone)
    {
        if (g_cmdBufferHead.u32ListAllocCnt)
        {
            CamOsPrintf("%s Cmdq pool released but cmdq service still in used\n", __FUNCTION__);
            return -1;
        }
        for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
        {
            if (g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed)
            {
                CamOsPrintf("%s Not all CMDQ are released %d\n", __FUNCTION__, i);
                return -1;
            }
        }
        g_cmdBufferHead.AllocMma = NULL;
        g_cmdBufferHead.FreeMma = NULL;
        CamOsMutexDestroy(&g_initSTRMutex);
        CamOsMutexDestroy(&g_tCmdqHalMutex);
        CamOsMutexDestroy(&g_initBufMutex);
        g_cmdqBufferInitDone = 0;
    }
    return 0;
}

static MS_S32 _MHal_cmdq_WriteDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Value)
{
    u32 nDummyRegAddr;
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    if (pCmdqPriv->bForceRIU)
    {
        if (Hal_cmdq_WriteDummyRegister(pCmdqPriv->CmdqIpId, u16Value) < 0)
        {
            CamOsPrintf("%s write dummy error\n", __FUNCTION__);
            return -1;
        }
    }
    else
    {
        nDummyRegAddr = Hal_cmdq_GetDummyRegisterRiuAddr(pCmdqPriv->CmdqIpId);
        if (MHal_cmdq_WriteCommandMask(pCmdqPriv, nDummyRegAddr, u16Value, 0xFFFF) < 0)
        {
            CamOsPrintf("%s write cmdq dummy error\n", __FUNCTION__);
            return -1;
        }
    }
    return 0;
}

static MS_U32 _MHal_cmdq_WriteRegX32CmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiX32CmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size)
{
    MHAL_CMDQ_MultiX32CmdBufMask_t *pstCmdBuf = (MHAL_CMDQ_MultiX32CmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) =
                (CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) & ~pstCmdBuf[idx].u32Mask)
                | (pstCmdBuf[idx].u32RegValue & pstCmdBuf[idx].u32Mask);
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 2);
        nCmdcnt -= (nCmdcnt > CMDQ_RESERVE_NUM) ? CMDQ_RESERVE_NUM : nCmdcnt;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain * 2)
        {
            nCmdcntThis = nCmdcnt / 2;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            _MHal_cmdq_InsertOneWriteX32Command(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                                pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegValue,
                                                pstCmdBuf[u16Size - nCmdcntRemain + idx].u32Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static u32 _MHal_cmdq_WriteCommandMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *u32MultiCmdBuf, u16 u16Size, u8 bIsX32Cmd)
{
    MHAL_CMDQ_MultiCmdBuf_t *pstCmdBuf = (MHAL_CMDQ_MultiCmdBuf_t *)u32MultiCmdBuf;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            if (!bIsX32Cmd)
            {
                CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) = pstCmdBuf[idx].u32RegValue;
            }
            else
            {
                CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) = pstCmdBuf[idx].u32RegValue;
            }
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
        nCmdcnt -= (nCmdcnt > CMDQ_RESERVE_NUM) ? CMDQ_RESERVE_NUM : nCmdcnt;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            if (!bIsX32Cmd)
            {
                _MHal_cmdq_InsertOneWriteCommand(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                                 pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegValue, 0xFFFF);
            }
            else
            {
                _MHal_cmdq_InsertOneWriteX32Command(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                                    pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegValue, 0);
            }
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static MS_U32 _MHal_cmdq_WriteRegX32CmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size)
{
    return _MHal_cmdq_WriteCommandMulti(pCmdinf, u32MultiCmdBuf, u16Size, 1);
}

static MS_U32 _MHal_cmdq_WriteRegCmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size)
{
    return _MHal_cmdq_WriteCommandMulti(pCmdinf, u32MultiCmdBuf, u16Size, 0);
}

static MS_U32 _MHal_cmdq_WriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pstCmdBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) =
                (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) & ~pstCmdBuf[idx].u16Mask)
                | (pstCmdBuf[idx].u16Mask & pstCmdBuf[idx].u16RegValue);
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
        nCmdcnt -= (nCmdcnt > CMDQ_RESERVE_NUM) ? CMDQ_RESERVE_NUM : nCmdcnt;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            _MHal_cmdq_InsertOneWriteCommand(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16RegValue,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static MS_U32 _MHal_cmdq_MemWriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_MemCMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size)
{
    MHAL_MemCMDQ_MultiCmdBufMask_t *pstCmdBuf = (MHAL_MemCMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    u32 u32Offset = 0;
    u64 u64Key = 0;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) =
                (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) & ~pstCmdBuf[idx].u16Mask)
                | (pstCmdBuf[idx].u16Mask & pstCmdBuf[idx].u16RegValue);
        }
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return 0;
    }

    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
        nCmdcnt -= (nCmdcnt > CMDQ_RESERVE_NUM) ? CMDQ_RESERVE_NUM : nCmdcnt;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            if (!pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Seq)
            {
                CamOsPrintf("Invalid parameter [u16Seq], It must be greater than 0 !\n");
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return -1;
            }
            u64Key = ((u64)pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Seq << 24) | (pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr & 0xFFFFFF);
            if (SsHtContains(pPrivData->phHsTable, &u64Key) == SS_HT_FOUND)
            {
                u32Offset = *(u32 *)SsHtLookup(pPrivData->phHsTable, &u64Key);
                pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart + u32Offset;
                pPrivData->tCmdqInfo.bIncreaseCount = 0;
            }
            else
            {
                u32Offset = (ss_miu_addr_t)pPrivData->tCmdqInfo.nCurCmdCount << 3;
                pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart
                                                 + ((ss_miu_addr_t)pPrivData->tCmdqInfo.nCurCmdCount << 3);
                SsHtInsert(pPrivData->phHsTable, &u64Key, &u32Offset);
                pPrivData->tCmdqInfo.bIncreaseCount = 1;
            }
            _MHal_cmdq_InsertOneWriteCommand(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16RegValue,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static MS_S32 _MHal_cmdq_WriteRegX32CmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value, MS_U32 u32WriteMask)
{
    u32 nCmdcnt;
    u32 h32;
    u32 nWMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, u32RegAddr) =
            (CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, u32RegAddr) & ~u32WriteMask) | (u32Value & u32WriteMask);
        return 0;
    }

    nWMask = ~u32WriteMask;
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = MHal_cmdq_CheckBufferAvailTimeout(pPrivData, 2);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MHal_cmdq_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = (CMDQ_CMD_X32MASK << 24) | (u32RegAddr >> 1);
    MHal_cmdq_InsertOneCommand(pPrivData, h32, nWMask);
    h32 = (CMDQ_CMD_X32DATA << 24) | (u32RegAddr >> 1);
    MHal_cmdq_InsertOneCommand(pPrivData, h32, u32Value);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_WriteRegX32Cmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value)
{
    u32 nCmdcnt;
    u32 h32;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, u32RegAddr) = u32Value;
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MHal_cmdq_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = (CMDQ_CMD_X32DATA << 24) | (u32RegAddr >> 1);
    MHal_cmdq_InsertOneCommand(pPrivData, h32, u32Value);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_AddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    s32 nEvent;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        CamOsPrintf("wait cmd no support RIU mode\n");
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = MHal_cmdq_CheckBufferAvailTimeout(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    nEvent = Hal_cmdq_GetPhyTrigEvnt(pPrivData->CmdqIpId, eEvent);
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
    if (nEvent < 0)
    {
        CamOsPrintf("%s cmdq event isn't support (0x%x)\n", __FUNCTION__, eEvent);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = CMDQ_CMD_WAIT << 24;
    l32 = (u16)~nEvent;
    MHal_cmdq_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static s32 _MHal_cmdq_MemWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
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
    nCmdcnt = MHal_cmdq_CheckBufferAvailTimeout(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MHal_cmdq_PrintfCrashCommand(pPrivData);
        return -1;
    }
    h32 = (CMDQ_CMD_WRITE << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    MHal_cmdq_InsertOneCommand(pPrivData, h32, l32);
    return 0;
}

static MS_S32 _MHal_cmdq_WriteRegWithSeq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Seq, MS_U16 u16Value)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;
    u32 u32Offset = 0;
    u64 u64Key = 0;

    if (!u16Seq)
    {
        CamOsPrintf("Invalid parameter [u16Seq], It must be greater than 0 !\n");
        return -1;
    }
    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    u64Key = ((u64)u16Seq << 24) | (u32RegAddr & 0xFFFFFF);
    if (SsHtContains(pCmdqPriv->phHsTable, &u64Key) == SS_HT_FOUND)
    {
        u32Offset = *(u32 *)SsHtLookup(pCmdqPriv->phHsTable, &u64Key);
        pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufStart + u32Offset;
        pCmdqPriv->tCmdqInfo.bIncreaseCount = 0;
    }
    else
    {
        u32Offset = pCmdqPriv->tCmdqInfo.nCurCmdCount * 8;
        pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufStart + u32Offset;
        SsHtInsert(pCmdqPriv->phHsTable, &u64Key, &u32Offset);
        pCmdqPriv->tCmdqInfo.bIncreaseCount = 1;
    }
    if (_MHal_cmdq_MemWriteCommandMask(pCmdinf->pCtx, u32RegAddr, u16Value, 0xFFFF) < 0)
    {
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return -1;
    }
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_WriteRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value)
{
    CmdqInterfacePriv_t *ptCmdMemScriptPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!ptCmdMemScriptPriv)
    {
        CamOsPrintf("Invalid parameter of ptCmdMemScriptPriv\n");
        return -1;
    }
    if (pCmdinf->eCmdqType == E_MHAL_CMDQ_TYPE_MEMSCRIPT && ptCmdMemScriptPriv->bPartialUpdate)
    {
        if (_MHal_cmdq_WriteRegWithSeq(pCmdinf, u32RegAddr, ptCmdMemScriptPriv->u16Sequence, u16Value) < 0)
        {
            return -1;
        }
    }
    else
    {
        if (MHal_cmdq_WriteCommandMask(ptCmdMemScriptPriv, u32RegAddr, u16Value, 0xFFFF) < 0)
        {
            return -1;
        }
    }
    return 0;
}

static MS_S32 _MHal_cmdq_WriteRegWithSeqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Seq, MS_U16 u16Value, MS_U16 u16WriteMask)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;
    u32 u32Offset = 0;
    u64 u64Key = 0;

    if (!u16Seq)
    {
        CamOsPrintf("Invalid parameter [u16Seq], It must be greater than 0 !\n");
        return -1;
    }
    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    u64Key = ((u64)u16Seq << 24) | (u32RegAddr & 0xFFFFFF);
    if (SsHtContains(pCmdqPriv->phHsTable, &u64Key) == SS_HT_FOUND)
    {
        u32Offset = *(u32 *)SsHtLookup(pCmdqPriv->phHsTable, &u64Key);
        pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufStart + u32Offset;
        pCmdqPriv->tCmdqInfo.bIncreaseCount = 0;
    }
    else
    {
        u32Offset = pCmdqPriv->tCmdqInfo.nCurCmdCount * 8;
        pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufStart + u32Offset;
        SsHtInsert(pCmdqPriv->phHsTable, &u64Key, &u32Offset);
        pCmdqPriv->tCmdqInfo.bIncreaseCount = 1;
    }
    if (_MHal_cmdq_MemWriteCommandMask(pCmdinf->pCtx, u32RegAddr, u16Value, u16WriteMask) < 0)
    {
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return -1;
    }
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_WriteRegCmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pPrivData->bForceRIU)
    {
        CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32RegAddr) =
            (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32RegAddr) & ~u16WriteMask) | (u16WriteMask & u16Value);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nWMask = u16WriteMask;
    if (u16WriteMask != 0xFFFF)
    {
        nWMask = ~u16WriteMask;
    }
    nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MHal_cmdq_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = (CMDQ_CMD_WRITE << 24) | (u32RegAddr >> 1);
    l32 = (u16Value << 16) | nWMask;
    MHal_cmdq_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_PollRegBits_ByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 u32TimeNs)
{
    u32 nTimeBase;
    u32 nTimeCount;
    u32 nRegValue;
    u32 nSetPollTimeValue;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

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

    _MHal_cmdq_CalcuTimeoutVlaue(u32TimeNs, &nTimeBase, &nTimeCount);
    nRegValue = nTimeCount & 0xFFFF;
    MHal_cmdq_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x50, nRegValue, 0xFFFF);
    nSetPollTimeValue = (u16)(nTimeBase << 8) | ((nTimeCount >> 16) & 0xF);
    MHal_cmdq_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x52, nSetPollTimeValue,
                               0xFFFF);
    if (_MHal_cmdq_PollEqCommandMask(pPrivData, u32RegAddr, u16Value, u16WriteMask, bPollEq))
    {
        return -1;
    }
    nRegValue = g_noJumpTimeout & 0xFFFF;
    MHal_cmdq_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x50, nRegValue, 0xFFFF);
    nSetPollTimeValue = ((g_noJumpTimeout >> 16) & 0xF) | ((g_noJumpTimeout >> 24) << 8);
    MHal_cmdq_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x52, nSetPollTimeValue,
                               0xFFFF);
    return 0;
}

static MS_S32 _MHal_cmdq_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32TimeNs)
{
    u32 nTimeBase;
    u32 nTimeCount;
    u32 nRegValue;
    u32 nRegAddr;
    u16 nIrqMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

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

    _MHal_cmdq_CalcuTimeoutVlaue(u32TimeNs, &nTimeBase, &nTimeCount);
    CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "[CMDQ]delay cmd%d (%u)ns (%u-%u)\n", pPrivData->CmdqIpId, u32TimeNs, nTimeBase,
             nTimeCount);
    nIrqMask = Hal_cmdq_GetIsrMsk(pPrivData->CmdqIpId);
    _MHal_cmdq_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x8E, 0xFFFF);
    _MHal_cmdq_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x50, nTimeCount & 0xFFFF);
    nRegValue = (u16)(nTimeBase << 8) | ((nTimeCount >> 16) & 0xF) | 0x80;
    nRegAddr = g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x52;
    _MHal_cmdq_WriteCommand(pPrivData, nRegAddr, nRegValue);
    _MHal_cmdq_PollEqCommandMask(pPrivData, nRegAddr, nRegValue, 0xFFFF, 1);
    _MHal_cmdq_PollEqCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x02, 0xFFFF, 0xFFFF, 1);
    _MHal_cmdq_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x50, g_noJumpTimeout & 0xFFFF);
    _MHal_cmdq_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x52, g_noJumpTimeout >> 16);
    _MHal_cmdq_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x90, 0x100);
    _MHal_cmdq_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->CmdqIpId].nCmdqCtlReg | 0x8E, nIrqMask);
    return 0;
}

static MS_S32 _MHal_cmdq_KickOffCmdqByTag(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16TagValue)
{
    ss_miu_addr_t pBufWrite;
    u32 nCmdqCount;
    u16 nIrqStatus;
    u32 nCmdcnt;
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    if (pCmdqPriv->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    pBufWrite = pCmdqPriv->tCmdqInfo.pBufWrite;
    if (pBufWrite > pCmdqPriv->tCmdqInfo.pBufEnd + 0x10
        || ((pCmdqPriv->tCmdqInfo.pBufReadHw << 4) < pCmdqPriv->tCmdqInfo.pBufStart
            && pCmdqPriv->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08llx) bigger than end(0x%08llx) or readHw(0x%08llx) small than "
                    "start(0x%08llx) \n",
                    pCmdqPriv->CmdqIpId, pBufWrite, pCmdqPriv->tCmdqInfo.pBufEnd,
                    pCmdqPriv->tCmdqInfo.pBufReadHw << 4, pCmdqPriv->tCmdqInfo.pBufStart);
        pBufWrite = pCmdqPriv->tCmdqInfo.pBufEnd;
        CamOsCallStack();
    }

    if (pBufWrite & 0xF)
    {
        nCmdcnt = MHal_cmdq_GetAvailCmdqNumber(pCmdqPriv);
        if (nCmdcnt == 0)
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __FUNCTION__, nCmdcnt);
            CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
            return -1;
        }
        MHal_cmdq_InsertOneCommand(pCmdqPriv, CMDQ_CMD_NULL << 24, 0xFFFF);
        pBufWrite = pCmdqPriv->tCmdqInfo.pBufWrite;
    }

    nIrqStatus = Hal_cmdq_ReadIrqStatus(pCmdqPriv->CmdqIpId);
    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __FUNCTION__, pCmdqPriv->CmdqIpId, nIrqStatus);
        MHal_cmdq_DumpIrqErr(pCmdqPriv->CmdqIpId, nIrqStatus);
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return -1;
    }

    pCmdqPriv->tCmdqInfo.pBufLastFireWriteHw = pCmdqPriv->tCmdqInfo.pBufFireWriteHw;
    pCmdqPriv->tCmdqInfo.pBufFireWriteHw = pBufWrite >> 4;
    nCmdqCount = pCmdqPriv->tCmdqInfo.nCurCmdCount;
    DrvCmdqStatKickInfoPut(pCmdqPriv->CmdqIpId, pBufWrite, nCmdqCount);
    pCmdqPriv->tCmdqInfo.nCurCmdCount = 0;
    pCmdqPriv->bFirstFireDone = 1;
    CamOsMemFlush(pCmdqPriv->tCmdqBuf.BufVir, pCmdqPriv->tCmdqBuf.nBufSize);
    Hal_cmdq_WritePointer(pCmdqPriv->CmdqIpId, pCmdqPriv->tCmdqInfo.pBufFireWriteHw);
    Hal_cmdq_Start(pCmdqPriv->CmdqIpId);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return nCmdqCount;
}

static MS_S32 _MHal_cmdq_AbortBuffer(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    if (pCmdqPriv->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    pCmdqPriv->tCmdqInfo.nCurCmdCount = 0;
    pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufFireWriteHw << 4;
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _MHal_cmdq_IsCmdqEmptyIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL *bIdleVal)
{
    u32 nIdle;
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        *bIdleVal = 0;
        return -1;
    }
    if (pCmdqPriv->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        *bIdleVal = 1;
        return 0;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    nIdle = Hal_cmdq_ReadIdleDone(pCmdqPriv->CmdqIpId);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    if (nIdle)
    {
        *bIdleVal = 1;
    }
    else
    {
        *bIdleVal = 0;
    }
    return 0;
}

static MS_S32 _MHal_cmdq_KickOffCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;
    ss_miu_addr_t pBufWrite;
    u32 nCmdqCount;
    u32 nIrqStatus;
    u32 nCmdcnt;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    if (pCmdqPriv->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    pBufWrite = pCmdqPriv->tCmdqInfo.pBufWrite;
    if (pBufWrite > pCmdqPriv->tCmdqInfo.pBufEnd + 0x10
        || ((pCmdqPriv->tCmdqInfo.pBufReadHw << 4) < pCmdqPriv->tCmdqInfo.pBufStart
            && pCmdqPriv->tCmdqInfo.pBufReadHw))
    {
        CamOsPrintf("kickoff cmd%d buffer write(0x%08llx) bigger than end(0x%08llx) or readHw(0x%08llx) small than "
                    "start(0x%08llx) \n",
                    pCmdqPriv->CmdqIpId, pBufWrite, pCmdqPriv->tCmdqInfo.pBufEnd,
                    pCmdqPriv->tCmdqInfo.pBufReadHw << 4, pCmdqPriv->tCmdqInfo.pBufStart);
        pBufWrite = pCmdqPriv->tCmdqInfo.pBufEnd;
        CamOsCallStack();
    }

    if (pBufWrite & 0xF)
    {
        nCmdcnt = MHal_cmdq_GetAvailCmdqNumber(pCmdqPriv);
        if (nCmdcnt == 0)
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __FUNCTION__, nCmdcnt);
            CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
            return -1;
        }
        MHal_cmdq_InsertOneCommand(pCmdqPriv, CMDQ_CMD_NULL << 24, 0xFFFF);
        pBufWrite = pCmdqPriv->tCmdqInfo.pBufWrite;
    }

    if (Hal_cmdq_ReadFinalIrqStatus(pCmdqPriv->CmdqIpId) & CMDQ_IRQ_ERR_MASK)
    {
        nIrqStatus = Hal_cmdq_ReadFinalIrqStatus(pCmdqPriv->CmdqIpId);
        if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
        {
            CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __FUNCTION__, pCmdqPriv->CmdqIpId, nIrqStatus);
            MHal_cmdq_DumpIrqErr(pCmdqPriv->CmdqIpId, nIrqStatus);
            CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
            return -1;
        }
    }

    pCmdqPriv->tCmdqInfo.pBufLastFireWriteHw = pCmdqPriv->tCmdqInfo.pBufFireWriteHw;
    pCmdqPriv->tCmdqInfo.pBufFireWriteHw = pBufWrite >> 4;
    nCmdqCount = pCmdqPriv->tCmdqInfo.nCurCmdCount;
    if (nCmdqCount > g_tCmdqDbgParam.g_u32PeakCmdNum[pCmdqPriv->CmdqIpId])
    {
        g_tCmdqDbgParam.g_u32PeakCmdNum[pCmdqPriv->CmdqIpId] = nCmdqCount;
    }
    DrvCmdqStatKickInfoPut(pCmdqPriv->CmdqIpId, pBufWrite, nCmdqCount);
    pCmdqPriv->tCmdqInfo.nCurCmdCount = 0;
    pCmdqPriv->bFirstFireDone = 1;
    CamOsMiuPipeFlush();
    Hal_cmdq_WritePointer(pCmdqPriv->CmdqIpId, pCmdqPriv->tCmdqInfo.pBufFireWriteHw);
    Hal_cmdq_Start(pCmdqPriv->CmdqIpId);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return nCmdqCount;
}


static MS_S32 _MHal_cmdq_PollRegBits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    nWMask = ~u16WriteMask;
    h32 = ((bPollEq ? CMDQ_CMD_POLLEQ : CMDQ_CMD_POLLNEQ) << 24) | (u32RegAddr >> 1);
    l32 = (u16Value << 16) | nWMask;
    MHal_cmdq_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

MHAL_CMDQ_CmdqInterface_t *MHal_cmdq_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp,
                                                       MS_BOOL bForceRIU)
{
    int i;
    int bFirstInit;
    CmdqInterfacePriv_t *pCmdqPriv;

    CamOsMutexLock(&g_initBufMutex);
    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    if (nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    bFirstInit = 1;
    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed)
        {
            bFirstInit = 0;
            break;
        }
    }

    if (g_cmdqOps[nCmdqId].pCtx)
    {
        CamOsPrintf("%s double allocate(%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    pCmdqPriv = _MHal_cmdq_InitPrivData(nCmdqId, 0);
    if (!pCmdqPriv)
    {
        CamOsPrintf("%s (%d) _MHal_cmdq_InitPrivData FAIL\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    pCmdqPriv->bForceRIU = bForceRIU;

    if (!pCmdqBufDesp->u32CmdqBufSize || !pCmdqBufDesp->u32CmdqBufSizeAlign)
    {
        CamOsPrintf("CMDQID(%d) buf sz(%d),alignSz(%d) err\n", nCmdqId, pCmdqBufDesp->u32CmdqBufSize,
                    pCmdqBufDesp->u32CmdqBufSizeAlign);
        _MHal_cmdq_DeInitPrivData(pCmdqPriv);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    if (MHal_cmdq_ServiceAllocBuf(pCmdqPriv, pCmdqBufDesp) < 0)
    {
        CamOsPrintf("%s CmdqServiceAllocBuf fail(%d)\n", __FUNCTION__, nCmdqId);
        _MHal_cmdq_DeInitPrivData(pCmdqPriv);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    _MHal_cmdq_SetBufInfo(pCmdqPriv);
    if (bFirstInit)
    {
        CamOsMutexInit(&g_tCmdqDyTrigEvtMutex);
    }
    g_cmdqOps[nCmdqId].pCtx = pCmdqPriv;
    g_cmdqOps[nCmdqId].eCmdqType = E_MHAL_CMDQ_TYPE_ASIC;
    CamOsMutexUnlock(&g_initBufMutex);
    return &g_cmdqOps[nCmdqId];
}

MHAL_CMDQ_CmdqInterface_t *MHal_cmdq_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU)
{
    int i;
    int bFirstInit;
    CmdqInterfacePriv_t *pCmdqPriv;

    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __FUNCTION__, nCmdqId);
        return NULL;
    }
    if (nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __FUNCTION__, nCmdqId);
        return NULL;
    }

    CamOsMutexLock(&g_initBufMutex);
    bFirstInit = 1;
    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed)
        {
            bFirstInit = 0;
            break;
        }
    }

    if (g_cmdqOps[nCmdqId].pCtx)
    {
        CamOsPrintf("%s double allocate(%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    pCmdqPriv = _MHal_cmdq_InitPrivData(nCmdqId, 1);
    if (!pCmdqPriv)
    {
        CamOsPrintf("%s (%d) MDrvCmdqInit FAIL\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return NULL;
    }

    if (bFirstInit)
    {
        CamOsMutexInit(&g_tCmdqDyTrigEvtMutex);
    }
    g_cmdqOps[nCmdqId].pCtx = pCmdqPriv;
    g_cmdqOps[nCmdqId].eCmdqType = E_MHAL_CMDQ_TYPE_ASIC;
    CamOsMutexUnlock(&g_initBufMutex);
    return &g_cmdqOps[nCmdqId];
}

void MHal_cmdq_ReleaseSysCmdqService(MS_S32 nCmdqId)
{
    int i;
    CmdqInterfacePriv_t *pCmdqPriv;

    if (nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s priv data error(%d)\n", __FUNCTION__, nCmdqId);
        return;
    }

    CamOsMutexLock(&g_initBufMutex);
    pCmdqPriv = &g_tCmdqDbgParam.g_drvCmdPriv[nCmdqId];
    if (!pCmdqPriv)
    {
        CamOsPrintf("%s get priv data fail(%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return;
    }

    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    if (Hal_cmdq_ReleaseTrigBus(pCmdqPriv->CmdqIpId))
    {
        CamOsPrintf("%s ReleaseTrigBus fail ! nCmdqId=%d\n", __FUNCTION__, pCmdqPriv->CmdqIpId);
        CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return;
    }
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);

    MHal_cmdq_ServiceReleaseBuf(pCmdqPriv);
    _MHal_cmdq_DeInitPrivData(pCmdqPriv);

    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed)
        {
            break;
        }
    }
    if (i == HAL_CMDQ_IP_MAX)
    {
        CamOsMutexDestroy(&g_tCmdqDyTrigEvtMutex);
    }
    g_cmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&g_initBufMutex);
}

MHAL_CMDQ_CmdqInterface_t *MHal_cmdq_CreateMemoryScriptCmdq(MHAL_CMDQ_BufDescript_t *pCmdqBufDesp)
{
    u32 i;
    CmdqInterfacePriv_t *pCmdqPriv;

    if (!pCmdqBufDesp->u32CmdqBufSize)
    {
        CamOsPrintf("%s Pls check input params \n", __FUNCTION__);
        return NULL;
    }
    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap\n", __FUNCTION__);
        return NULL;
    }
    if (!g_initMemBufMutexDone)
    {
        g_initMemBufMutexDone = 1;
        CamOsMutexInit(&g_initMemBufMutex);
    }

    CamOsMutexLock(&g_initMemBufMutex);
    for (i = 0; i < CMDQ_MEMSCRIPT_MAX; i++)
    {
        if (!g_cmdqMemScriptCtx[i].bUsed)
        {
            CamOsMemset(&g_cmdqMemScriptCtx[i], 0, sizeof(MhalCmdqMemScriptCtx_t));
            g_cmdqMemScriptCtx[i].bUsed = 1;
            g_cmdqMemScriptCtx[i].CmdqInterface.pCtx = NULL;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_MemCmdqAbortBuf = _MHal_cmdq_MemAbortBuf;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_GetMemCmdqUsedSize = _MHal_cmdq_GetMemUsedSize;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_WriteRegWithSeq = _MHal_cmdq_WriteRegWithSeq;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_WriteRegWithSeqMask = _MHal_cmdq_WriteRegWithSeqMask;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_MemCMDQ_WriteRegCmdqMaskMulti = _MHal_cmdq_MemWriteRegCmdqMaskMulti;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_WriteRegCmdq = _MHal_cmdq_WriteRegCmdq;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_WriteRegCmdqMaskMulti = _MHal_cmdq_WriteRegCmdqMaskMulti;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_WriteRegX32Cmdq = _MHal_cmdq_WriteRegX32Cmdq;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_WriteRegX32CmdqMask = _MHal_cmdq_WriteRegX32CmdqMask;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_WriteRegX32CmdqMulti = _MHal_cmdq_WriteRegX32CmdqMulti;
            g_cmdqMemScriptCtx[i].CmdqInterface.MHAL_CMDQ_WriteRegX32CmdqMaskMulti = _MHal_cmdq_WriteRegX32CmdqMaskMulti;
            _MHal_cmdq_HashTableInit(&g_cmdqMemScriptCtx[i].hHsTable);
            if (g_cmdqMemScriptCtx[i].CmdqInterface.pCtx)
            {
                CamOsPrintf("%s double pstCmdqMemScriptCtx->CmdqInterface.\n", __FUNCTION__);
                CamOsMutexUnlock(&g_initMemBufMutex);
                return NULL;
            }
            break;
        }
    }
    if (i == CMDQ_MEMSCRIPT_MAX)
    {
        CamOsPrintf("%s Not enough memscript CMDQ interface!\n", __FUNCTION__);
        CamOsMutexUnlock(&g_initMemBufMutex);
        return NULL;
    }

    pCmdqPriv = &g_cmdqMemScriptPriv[i];
    if (pCmdqPriv->bUsed)
    {
        CamOsPrintf("%s private data have allocated(%d)\n", __FUNCTION__, i);
        CamOsMutexUnlock(&g_initMemBufMutex);
        return NULL;
    }

    pCmdqPriv->bUsed = 1;
    CamOsMutexInit(&pCmdqPriv->tCmdqMutex);
    if (MHal_cmdq_ServiceAllocBuf(pCmdqPriv, pCmdqBufDesp) < 0)
    {
        CamOsPrintf("%s MEMCmdqServiceAllocBuf fail!\n", __FUNCTION__);
        CamOsMutexUnlock(&g_initMemBufMutex);
        return NULL;
    }

    pCmdqPriv->nCmdMode = CMDQ_RING_BUFFER_MODE;
    pCmdqPriv->bPartialUpdate = 0;
    pCmdqPriv->bBufSource = 1;
    pCmdqPriv->u16Sequence = 0;
    pCmdqPriv->tCmdqInfo.pBufStart = pCmdqPriv->tCmdqBuf.BufPhy;
    pCmdqPriv->tCmdqInfo.pBufEnd = pCmdqPriv->tCmdqBuf.BufPhy - 0x10 + pCmdqPriv->tCmdqBuf.nBufSize;
    pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqBuf.BufPhy;
    pCmdqPriv->tCmdqInfo.pBufReadHw = 0;
    pCmdqPriv->tCmdqInfo.pBufFireWriteHw = 0;
    pCmdqPriv->tCmdqInfo.nTotalCmdCount = (pCmdqPriv->tCmdqInfo.pBufEnd - pCmdqPriv->tCmdqInfo.pBufStart + 0x10) >> 3;
    pCmdqPriv->tCmdqInfo.bIncreaseCount = 1;
    pCmdqPriv->phHsTable = &g_cmdqMemScriptCtx[i].hHsTable;
    g_cmdqMemScriptCtx[i].hHsTable.RefCnt++;

    g_cmdqMemScriptCtx[i].CmdqInterface.pCtx = pCmdqPriv;
    g_cmdqMemScriptCtx[i].CmdqInterface.eCmdqType = E_MHAL_CMDQ_TYPE_MEMSCRIPT;
    CamOsMutexUnlock(&g_initMemBufMutex);
    return &g_cmdqMemScriptCtx[i].CmdqInterface;
}

MS_S32 MHal_cmdq_DestoryMemoryScriptCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf)
{
    u32 i;
    CmdqInterfacePriv_t *ptCmdMemScriptPriv = (CmdqInterfacePriv_t *)pCmdqMemScriptInf->pCtx;

    if (!ptCmdMemScriptPriv)
    {
        CamOsPrintf("[%s] NULL ptCmdMemScriptPriv", __FUNCTION__);
        return -1;
    }
    if (!ptCmdMemScriptPriv->phHsTable->RefCnt)
    {
        CamOsPrintf("%s No Init MemCMDQ\n", __FUNCTION__);
        return -1;
    }
    if (ptCmdMemScriptPriv->bBufSource && ptCmdMemScriptPriv->phHsTable->RefCnt > 1)
    {
        CamOsPrintf("[%s] Must be destory dup memory cmdq first.\n", __FUNCTION__);
        return -1;
    }

    for (i = 0; i < CMDQ_MEMSCRIPT_MAX; i++)
    {
        if (g_cmdqMemScriptCtx[i].CmdqInterface.pCtx == ptCmdMemScriptPriv)
        {
            break;
        }
    }
    if (i == CMDQ_MEMSCRIPT_MAX)
    {
        CamOsPrintf("%s Not found memscript CMDQ interface!\n", __FUNCTION__);
        return -1;
    }

    MHal_cmdq_ServiceReleaseBuf(ptCmdMemScriptPriv);
    ptCmdMemScriptPriv->phHsTable->RefCnt--;
    if (ptCmdMemScriptPriv->bUsed == 1)
    {
        CamOsMutexDestroy(&ptCmdMemScriptPriv->tCmdqMutex);
        ptCmdMemScriptPriv->bUsed = 0;
    }
    if (ptCmdMemScriptPriv->bBufSource)
    {
        _MHal_cmdq_HashTableDeInit(&g_cmdqMemScriptCtx[i].hHsTable);
        CamOsMemset(&g_cmdqMemScriptCtx[i].CmdqInterface, 0, sizeof(MHAL_CMDQ_CmdqInterface_t));
    }
    CamOsMemset(ptCmdMemScriptPriv, 0, sizeof(CmdqInterfacePriv_t));
    CamOsMemset(&g_cmdqMemScriptCtx[i], 0, sizeof(MhalCmdqMemScriptCtx_t));
    CamOsMemset(&g_cmdqMemScriptPriv[i], 0, sizeof(CmdqInterfacePriv_t));

    for (i = 0; i < CMDQ_MEMSCRIPT_MAX; i++)
    {
        if (g_cmdqMemScriptCtx[i].bUsed == 1)
        {
            break;
        }
    }
    if (i == CMDQ_MEMSCRIPT_MAX && g_initMemBufMutexDone)
    {
        g_initMemBufMutexDone = 0;
        CamOsMutexDestroy(&g_initMemBufMutex);
    }
    return 0;
}

MS_S32 MHal_cmdq_GetMemCmdqBufAddr(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf, ss_miu_addr_t *pStartAddr)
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

void MHal_cmdq_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId)
{
    int i;
    CmdqInterfacePriv_t *pCmdqPriv;

    if (nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s priv data error(%d)\n", __FUNCTION__, nCmdqId);
        return;
    }

    CamOsMutexLock(&g_initBufMutex);
    pCmdqPriv = &g_tCmdqDbgParam.g_drvCmdPriv[nCmdqId];
    if (!pCmdqPriv)
    {
        CamOsPrintf("%s get priv data fail(%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&g_initBufMutex);
        return;
    }

    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    CamOsMutexLock(&g_tCmdqDyTrigEvtMutex);
    if (Hal_cmdq_ReleaseTrigBus(pCmdqPriv->CmdqIpId))
    {
        CamOsPrintf("%s ReleaseTrigBus fail ! nCmdqId=%d\n", __FUNCTION__, pCmdqPriv->CmdqIpId);
        CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return;
    }
    CamOsMutexUnlock(&g_tCmdqDyTrigEvtMutex);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);

    _MHal_cmdq_DeInitPrivData(pCmdqPriv);

    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed)
        {
            break;
        }
    }
    if (i == HAL_CMDQ_IP_MAX)
    {
        CamOsMutexDestroy(&g_tCmdqDyTrigEvtMutex);
    }
    g_cmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&g_initBufMutex);
}

MS_S32 MHal_cmdq_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *pBufVir, ss_miu_addr_t nBufMiu,
                                  MS_U32 u32CmdNum, MS_S32 nSlaveCmdqId)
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
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;
    u32 u32TmpLen;
    uintptr_t ulTmpAddrStart;
    u32 u32DataTranLen;
    uintptr_t ulCacheAddrStart;
    uintptr_t ulCacheAddrStop;

    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }
    if (nBufMiu & 0xF)
    {
        CamOsPrintf("\033[35mCMDQ buf_miu not Align!!\033[m\n");
        return -1;
    }

    if (u32CmdNum & 0x1)
    {
        fillNullNum = 1;
        nBufSizeSlave = (u32CmdNum + 1) * 8;
    }
    else
    {
        fillNullNum = 2;
        nBufSizeSlave = (u32CmdNum + 2) * 8;
    }
    bufMiuSlave = nBufMiu;
    bufVirSlave = (uintptr_t)pBufVir;
    nStartAddrSlave = bufMiuSlave;
    nEndaddrSlave = bufMiuSlave + nBufSizeSlave;

    regBaseSlave = Hal_cmdq_GetCmdqRiuAddr(nSlaveCmdqId);
    regL16Slave = (nStartAddrSlave >> 4) & 0xFFFF;
    regH16Slave = nStartAddrSlave >> 20;
    MHal_cmdq_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x08, regL16Slave, 0xFFFF);
    MHal_cmdq_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x0A, regH16Slave, 0xFFFF);
    regL16Slave = (nEndaddrSlave >> 4) & 0xFFFF;
    regH16Slave = nEndaddrSlave >> 20;
    MHal_cmdq_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x0C, regL16Slave, 0xFFFF);
    MHal_cmdq_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x0E, regH16Slave, 0xFFFF);
    MHal_cmdq_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x62, 0xFFFE, 0x0001);
    MHal_cmdq_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x62, 0x0001, 0x0001);

    if (fillNullNum == 1)
    {
        ulTmpAddrStart = bufVirSlave + nBufSizeSlave - 8;
        u32TmpLen = 8;
        pVirBufwrite = (u8 *)ulTmpAddrStart;
        pVirBufwrite[0] = 0xFF;
        pVirBufwrite[1] = 0xFF;
        pVirBufwrite[2] = 0x00;
        pVirBufwrite[3] = 0x00;
        pVirBufwrite[4] = 0x00;
        pVirBufwrite[5] = 0x00;
        pVirBufwrite[6] = 0x00;
        pVirBufwrite[7] = 0x00;
    }
    else
    {
        ulTmpAddrStart = bufVirSlave + nBufSizeSlave - 0x10;
        u32TmpLen = 0x10;
        pVirBufwrite = (u8 *)ulTmpAddrStart;
        pVirBufwrite[0] = 0xFF;
        pVirBufwrite[1] = 0xFF;
        pVirBufwrite[2] = 0x00;
        pVirBufwrite[3] = 0x00;
        pVirBufwrite[4] = 0x00;
        pVirBufwrite[5] = 0x00;
        pVirBufwrite[6] = 0x00;
        pVirBufwrite[7] = 0x00;
        pVirBufwrite[8] = 0xFF;
        pVirBufwrite[9] = 0xFF;
        pVirBufwrite[10] = 0x00;
        pVirBufwrite[11] = 0x00;
        pVirBufwrite[12] = 0x00;
        pVirBufwrite[13] = 0x00;
        pVirBufwrite[14] = 0x00;
        pVirBufwrite[15] = 0x00;
    }

    ulCacheAddrStart = ulTmpAddrStart & ~(CMDQ_CACHE_LINE - 1);
    ulCacheAddrStop = (ulTmpAddrStart + u32TmpLen + CMDQ_CACHE_LINE - 1) & ~(CMDQ_CACHE_LINE - 1);
    u32DataTranLen = ulCacheAddrStop - ulCacheAddrStart;
    CamOsMemFlush((void *)ulCacheAddrStart, u32DataTranLen);

    MHal_cmdq_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x06, 0x0002, 0x0002);
    return 0;
}

MS_S32 MHal_cmdq_HostAddWaitSlaveIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_S32 nSlaveCmdqId)
{
    u32 regBaseSlave;
    u32 regH16Slave = 0x0800;
    CmdqInterfacePriv_t *pCmdqPriv = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }

    regBaseSlave = Hal_cmdq_GetCmdqRiuAddr(nSlaveCmdqId);
    _MHal_cmdq_PollEqCommandMask(pCmdqPriv, regBaseSlave + 0x8A, regH16Slave, regH16Slave, 1);
    return 0;
}

MHAL_CMDQ_EarlyRunStatus_e MHal_cmdq_GetEarlyRunStatus(MS_S32 nCmdqId)
{
    if (g_cmdqEarlyRunId & (1 << nCmdqId))
    {
        if (!Hal_cmdq_ReadIdleDone(nCmdqId))
        {
            return E_CMDQ_EARLYRUN_BUSY;
        }
    }
    return E_CMDQ_EARLYRUN_DONE;
}

MS_S32 MHal_cmdq_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    ss_miu_addr_t phyCmdqBuf = pCmdqMmapInfo->nCmdqMmapMiuAddr;
    u8 *pVirCmdqBuf = (u8 *)pCmdqMmapInfo->pCmdqMmapVirAddr;
    u32 u32CmdqBufSize = pCmdqMmapInfo->u32CmdqMmapSize;
    u32 nStartAddr;
    u32 nEndaddr;
    u16 u16Bank;
    u32 nRegAddr;
    u8 *pVirBufwrite;
    static u8 bInited = 0;
    u32 i;

    if (nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMD%d not support\n", __FUNCTION__, nCmdqId);
        return -1;
    }
    if (u32CmdqBufSize & 0xF)
    {
        CamOsPrintf("\033[35mCMDQ Buffer Size not Align!!\033[m\n");
        return -1;
    }

    if (!bInited)
    {
        for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
        {
            Hal_cmdq_SetBank(i, CMDQ_RIU_BASE);
        }
        Hal_cmdq_SetEngineNumber(HAL_CMDQ_IP_MAX);
        bInited = 1;
    }

    g_tCmdqDbgParam.g_u32McuClk = DrvCmdqGetClk(nCmdqId);
    if (g_tCmdqDbgParam.g_u32McuClk == -1)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d)\n", __FUNCTION__, nCmdqId);
        g_tCmdqDbgParam.g_u32McuClk = CMDQ_DEFAULT_MCU_CLK;
    }

    Hal_cmdq_Enable(nCmdqId);
    _MHal_cmdq_DbgPause(nCmdqId);
    _MHal_cmdq_DbgContinue(nCmdqId);
    if (!Hal_cmdq_SetMode(nCmdqId, CMDQ_DIRECT_MODE))
    {
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return -1;
    }

    pVirBufwrite = pVirCmdqBuf + u32CmdqBufSize - 0x10;
    u16Bank = Hal_cmdq_GetCmdqRiuAddr(nCmdqId) >> 8;
    nRegAddr = (u16Bank << 7) | 0x78;
    pVirBufwrite[0] = 0x00;
    pVirBufwrite[1] = 0x00;
    pVirBufwrite[2] = CMDQ_EARLY_RUN_DONE & 0xFF;
    pVirBufwrite[3] = CMDQ_EARLY_RUN_DONE >> 8;
    pVirBufwrite[4] = nRegAddr;
    pVirBufwrite[5] = nRegAddr >> 8;
    pVirBufwrite[6] = nRegAddr >> 16;
    pVirBufwrite[7] = CMDQ_CMD_WRITE;

    nStartAddr = phyCmdqBuf >> 4;
    nEndaddr = (phyCmdqBuf + u32CmdqBufSize) >> 4;
    MHal_cmdq_SetBuffer(nCmdqId, nStartAddr, nEndaddr);
    g_cmdqEarlyRunId |= (1 << nCmdqId);
    CamOsMemFlush(pVirCmdqBuf, u32CmdqBufSize);
    Hal_cmdq_Start(nCmdqId);
    return 0;
}

MS_S32 MHal_cmdq_DirectModeEarlyRunStop(MS_S32 nCmdqId)
{
    static u8 bInited = 0;
    u32 i;

    if (nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMD%d not support\n", __FUNCTION__, nCmdqId);
        return -1;
    }

    if (!bInited)
    {
        for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
        {
            Hal_cmdq_SetBank(i, CMDQ_RIU_BASE);
        }
        Hal_cmdq_SetEngineNumber(HAL_CMDQ_IP_MAX);
        bInited = 1;
    }

    _MHal_cmdq_DbgPause(nCmdqId);
    _MHal_cmdq_DbgContinue(nCmdqId);
    g_cmdqEarlyRunId &= ~(1 << nCmdqId);
    return 0;
}

MS_S32 MHal_cmdq_DirectModeByteModeCmd(MS_S32 nCmdqId, MHAL_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf)
{
    u8 *pCmdqPtr = (u8 *)pCmdqBuf;
    u32 nRegAddr;
    u16 nRegVal;

    if (nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMD%d not support\n", __FUNCTION__, nCmdqId);
        return -1;
    }
    if (eByteSel == E_CMDQ_BYTE_SEL_HBYTE)
    {
        CamOsPrintf("%s byte mode %d not support\n", __FUNCTION__, eByteSel);
        return -1;
    }

    if (!Hal_cmdq_GetRegBridge(nCmdqId, eByteSel == E_CMDQ_BYTE_SEL_LBYTE, &nRegAddr, &nRegVal))
    {
        return -1;
    }

    nRegAddr &= 0xFFFFFF;
    pCmdqPtr[7] = CMDQ_CMD_WRITE;
    pCmdqPtr[6] = nRegAddr >> 17;
    pCmdqPtr[5] = nRegAddr >> 9;
    pCmdqPtr[4] = nRegAddr >> 1;
    pCmdqPtr[3] = nRegVal >> 8;
    pCmdqPtr[2] = nRegVal & 0xFF;
    pCmdqPtr[1] = 0xFF;
    pCmdqPtr[0] = 0xC3;
    return 0;
}

static MS_S32 _MHal_cmdq_CheckBufAvailable(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32CmdqNum)
{
    return MHal_cmdq_CheckBufferAvailTimeout(pCmdinf->pCtx, u32CmdqNum);
}

u32 MHal_cmdq_WriteCommandMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *u32MultiCmdBufMask, u16 u16Size, u8 bIsX32Cmd)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pstCmdBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) =
                (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) & ~pstCmdBuf[idx].u16Mask)
                | (pstCmdBuf[idx].u16Mask & pstCmdBuf[idx].u16RegValue);
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
        nCmdcnt -= (nCmdcnt > CMDQ_RESERVE_NUM) ? CMDQ_RESERVE_NUM : nCmdcnt;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            _MHal_cmdq_InsertOneWriteCommand(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16RegValue,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

u32 MHal_cmdq_WriteX32CommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size)
{
    MHAL_CMDQ_MultiX32CmdBufMask_t *pstCmdBuf = (MHAL_CMDQ_MultiX32CmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) =
                (CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) & ~pstCmdBuf[idx].u32Mask)
                | (pstCmdBuf[idx].u32RegValue & pstCmdBuf[idx].u32Mask);
        }
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 2);
        nCmdcnt -= (nCmdcnt > CMDQ_RESERVE_NUM) ? CMDQ_RESERVE_NUM : nCmdcnt;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain * 2)
        {
            nCmdcntThis = nCmdcnt / 2;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            _MHal_cmdq_InsertOneWriteX32Command(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                                pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegValue,
                                                pstCmdBuf[u16Size - nCmdcntRemain + idx].u32Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

u32 MHal_cmdq_MemWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size)
{
    MHAL_MemCMDQ_MultiCmdBufMask_t *pstCmdBuf = (MHAL_MemCMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    u32 u32Offset = 0;
    u64 u64Key = 0;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if (pPrivData->bForceRIU)
    {
        for (idx = 0; idx < u16Size; idx++)
        {
            CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) =
                (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, pstCmdBuf[idx].u32RegAddr) & ~pstCmdBuf[idx].u16Mask)
                | (pstCmdBuf[idx].u16Mask & pstCmdBuf[idx].u16RegValue);
        }
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return 0;
    }

    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
        nCmdcnt -= (nCmdcnt > CMDQ_RESERVE_NUM) ? CMDQ_RESERVE_NUM : nCmdcnt;
        nCmdcntThis = nCmdcntRemain;
        if (nCmdcnt < nCmdcntRemain)
        {
            nCmdcntThis = nCmdcnt;
            if (nCmdcntThis == 0)
            {
                CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return u16Size - nCmdcntRemain;
            }
        }
        for (idx = 0; idx < nCmdcntThis; idx++)
        {
            if (!pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Seq)
            {
                CamOsPrintf("Invalid parameter [u16Seq], It must be greater than 0 !\n");
                CamOsMutexUnlock(&pPrivData->tCmdqMutex);
                return -1;
            }
            u64Key = ((u64)pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Seq << 24) | (pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr & 0xFFFFFF);
            if (SsHtContains(pPrivData->phHsTable, &u64Key) == SS_HT_FOUND)
            {
                u32Offset = *(u32 *)SsHtLookup(pPrivData->phHsTable, &u64Key);
                pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart + u32Offset;
                pPrivData->tCmdqInfo.bIncreaseCount = 0;
            }
            else
            {
                u32Offset = (ss_miu_addr_t)pPrivData->tCmdqInfo.nCurCmdCount << 3;
                pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart
                                                 + ((ss_miu_addr_t)pPrivData->tCmdqInfo.nCurCmdCount << 3);
                SsHtInsert(pPrivData->phHsTable, &u64Key, &u32Offset);
                pPrivData->tCmdqInfo.bIncreaseCount = 1;
            }
            _MHal_cmdq_InsertOneWriteCommand(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16RegValue,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

s32 MHal_cmdq_SetTimeoutByPriv(void *pPriv, u32 nTimeNs)
{
    u32 nTimeBase;
    u32 nTimeCount;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    if (nTimeNs > CMDQ_MAX_TIMEOUT_NS)
    {
        CamOsPrintf("%s cmdq:%d set timeout %lu is invalid ! max is 2475000000 !\n", __FUNCTION__, pPrivData->CmdqIpId,
                    (unsigned long)nTimeNs);
        return -1;
    }

    _MHal_cmdq_CalcuTimeoutVlaue(nTimeNs, &nTimeBase, &nTimeCount);
    g_TimeOutVal[pPrivData->CmdqIpId] = (nTimeBase << 24) | (nTimeCount & 0xFFFFF);
    CMDQ_DBG(CMDQ_DBG_LVL_IRQ, "[CMDQ]Set timeout %d (%u)ns (%u-%u)\n", pPrivData->CmdqIpId, nTimeNs, nTimeBase,
             nTimeCount);
    Hal_cmdq_SetTimeout(pPrivData->CmdqIpId, nTimeBase, nTimeCount);
    return 0;
}

static MS_S32 _MHal_cmdq_SetTimeout(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32TimeNs)
{
    return MHal_cmdq_SetTimeoutByPriv(pCmdinf->pCtx, u32TimeNs);
}

MS_S32 MHal_cmdq_EnableRunCmdInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable)
{
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }
    if (Hal_cmdq_EnableRunCmdInt(pPrivData->CmdqIpId, bEnable))
    {
        return -1;
    }
    pPrivData->u16CmdqBackIrqMask = Hal_cmdq_GetIsrMsk(pPrivData->CmdqIpId);
    return 0;
}

MS_S32 MHal_cmdq_WriteRegCmdqMaskWithInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MHAL_CMDQ_RunCmdIntSel_e eIntSel)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    CmdqInterfacePriv_t *pPrivData = (CmdqInterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }
    if (eIntSel > E_MHAL_CMDQ_RUN_CMD_INT_SEL3)
    {
        CamOsPrintf("Invalid parameter of MHAL_CMDQ_RunCmdIntSel_e = %d\n", eIntSel);
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32RegAddr) =
            (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32RegAddr) & ~u16WriteMask) | (u16WriteMask & u16Value);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nWMask = u16WriteMask;
    if (u16WriteMask != 0xFFFF)
    {
        nWMask = ~u16WriteMask;
    }
    nCmdcnt = _MHal_cmdq_CheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        MHal_cmdq_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = (CMDQ_CMD_WRITE << 24) | ((1 << 24) << eIntSel) | (u32RegAddr >> 1);
    l32 = (u16Value << 16) | nWMask;
    MHal_cmdq_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

MS_S32 MHal_cmdq_SetImiMode(MS_S32 nCmdqId, MS_BOOL bEnable)
{
    if (Hal_cmdq_SetImiMode(nCmdqId, bEnable) < 0)
    {
        return 8;
    }
    return 0;
}

MS_S32 MHal_cmdq_Suspend(void)
{
    int i;
    s32 ret = 0;
    CmdqInterfacePriv_t *pCmdqPriv;

    if (g_cmdqStrFlag)
    {
        CamOsPrintf("Don't repeat suspend or must be resume first !\r\n");
        return -1;
    }

    CamOsMutexLock(&g_initSTRMutex);
    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        g_CmdqIrqMsk[i] = Hal_cmdq_GetIsrMsk(i);
        if (!g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed)
        {
            continue;
        }
        g_CmdqDummy[i] = Hal_cmdq_ReadDummyRegister(i);
        pCmdqPriv = &g_tCmdqDbgParam.g_drvCmdPriv[i];
        if (!pCmdqPriv)
        {
            CamOsPrintf("%s CMDQ_%d not init \n", __FUNCTION__, i);
            ret = -1;
            break;
        }
        if (!pCmdqPriv->bUsed || pCmdqPriv->CmdqIpId != i)
        {
            CMDQ_DBG(CMDQ_DBG_LVL_CMD, "%s Unused CMDQ_%d \n", __FUNCTION__, i);
            ret = 0;
            break;
        }
        if (pCmdqPriv->bFirstFireDone && !Hal_cmdq_ReadIdleDone(i))
        {
            CamOsPrintf("%s Found CMDQ_%d is busy! \n", __FUNCTION__, i);
        }
    }
    g_cmdqStrFlag = 1;
    g_SetEngineNumFlg = 1;
    CamOsMutexUnlock(&g_initSTRMutex);
    return ret;
}

MS_S32 MHal_cmdq_Resume(void)
{
    int i;
    s32 ret = 0;
    CmdqInterfacePriv_t *pCmdqPriv;

    if (!g_cmdqStrFlag)
    {
        CamOsPrintf("Don't repeat resume or must be suspend first !\r\n");
        return -1;
    }

    CamOsMutexLock(&g_initSTRMutex);
    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        Hal_cmdq_SetBank(i, CMDQ_RIU_BASE);
        Hal_cmdq_ResetSoftInterrupt(i);
        Hal_cmdq_ClearIrqByFlag(i, CMDQ_IRQ_ERR_MASK);
        Hal_cmdq_SetIsrMsk(i, g_CmdqIrqMsk[i]);
        if (g_SetEngineNumFlg)
        {
            Hal_cmdq_SetEngineNumber(HAL_CMDQ_IP_MAX);
            g_SetEngineNumFlg = 0;
        }
        if (!g_tCmdqDbgParam.g_drvCmdPriv[i].bUsed)
        {
            continue;
        }
        pCmdqPriv = &g_tCmdqDbgParam.g_drvCmdPriv[i];
        if (!pCmdqPriv)
        {
            CamOsPrintf("%s CMDQ_%d not init \n", __FUNCTION__, i);
            ret = -1;
            break;
        }
        if (pCmdqPriv->CmdqIpId != i)
        {
            CMDQ_DBG(CMDQ_DBG_LVL_CMD, "%s Unused CMDQ_%d \n", __FUNCTION__, i);
            ret = 0;
            break;
        }
        Hal_cmdq_Enable(i);
        if (!Hal_cmdq_SetMode(pCmdqPriv->CmdqIpId, pCmdqPriv->nCmdMode))
        {
            _MHal_cmdq_DeInitPrivData(pCmdqPriv);
            CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
            ret = -1;
            break;
        }
        _MHal_cmdq_SetTimerRatio(pCmdqPriv->CmdqIpId, g_pollTimeOut, g_pollTimeRatio);
        Hal_cmdq_WriteDummyRegister(pCmdqPriv->CmdqIpId, g_CmdqDummy[i]);
        if (g_TimeOutVal[pCmdqPriv->CmdqIpId] != g_noJumpTimeout)
        {
            Hal_cmdq_SetTimeout(pCmdqPriv->CmdqIpId, g_TimeOutVal[pCmdqPriv->CmdqIpId] >> 24,
                                g_TimeOutVal[pCmdqPriv->CmdqIpId] & 0xFFFFF);
        }
        _MHal_cmdq_SetBufInfo(pCmdqPriv);
        _MHal_cmdq_ResetEngineByPriv(pCmdqPriv);
        DrvCmdqStatClear(i);
    }
    g_cmdqStrFlag = 0;
    CamOsMutexUnlock(&g_initSTRMutex);
    return ret;
}
