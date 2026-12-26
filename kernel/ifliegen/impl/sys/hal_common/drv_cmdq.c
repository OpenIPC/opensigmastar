#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq.h"
#include "hal_cmdq_dbg.h"
#include "hal_cmdq_misc.h"
#include "drv_cmdq_stat.h"
#include "hal_cmdq_platform.h"
#include "drv_cmdq.h"
#include "drv_cmdq_irq.h"
#include "mi_sys_internal_rel.h"
#include "sys_macros.h"

#define CMDQ_RIU_BASE         0xFD000000
#define CMDQ_RIU_PHY_BASE     0x1F000000
#define CMDQ_DEFAULT_MCU_CLK  432
#define CMDQ_IRQ_ERR_MASK     0x300
#define CMDQ_IRQ_ERR_CMD      0x200
#define CMDQ_IRQ_PTS_OVERFLOW 0x2000
#define CMDQ_IRQ_RUN_CMD_MASK 0xF0
#define CMDQ_DIRECT_MODE      1
#define CMDQ_RING_BUFFER_MODE 4
#define CMDQ_EARLY_RUN_DONE   0xA55A
#define CMDQ_EARLY_RUN_RETRY  10000
#define CMDQ_BUF_WAIT_CNT     150
#define CMDQ_BUF_WAIT_MS      10
#define CMDQ_RESERVE_NUM      4
#define CMDQ_MAX_COUNT        0xFFFFF
#define CMDQ_MAX_BASE         0xFF
#define CMDQ_MAX_TIMEOUT_NS   2475000000UL
#define CMDQ_NOJUMP_COUNT     0x70000
#define CMDQ_CACHE_LINE       64
#define CMDQ_MEMSCRIPT_MAX    64
#define CMDQ_DEV_NAME_LEN     12
#define CMDQ_BUF_NAME_LEN     32

#define CMDQ_CMD_NULL         0x00
#define CMDQ_CMD_WRITE        0x10
#define CMDQ_CMD_WRITE_INT0   0x11
#define CMDQ_CMD_WRITE_INT1   0x12
#define CMDQ_CMD_WAIT         0x20
#define CMDQ_CMD_POLLEQ       0x30
#define CMDQ_CMD_X32POLLEQ    0x40
#define CMDQ_CMD_BURST        0x60
#define CMDQ_CMD_X32POLLNEQ   0xC0
#define CMDQ_CMD_X32DATA      0x80
#define CMDQ_CMD_X32MASK      0x90
#define CMDQ_CMD_POLLNEQ      0xB0

#define CMDQ_DUMP(handle, fmt, args...)                      \
    do                                                       \
    {                                                        \
        if ((handle) && (handle)->OnPrintOut)                \
        {                                                    \
            (handle)->OnPrintOut(*(handle), fmt, ##args);    \
        }                                                    \
        else                                                 \
        {                                                    \
            CamOsPrintf(fmt, ##args);                        \
        }                                                    \
    } while (0)

#define CMDQ_RIU_REG16(base, reg) (((volatile u16 *)(base))[(reg)])
#define CMDQ_RIU_REG32(base, reg) (*(volatile u32 *)&((volatile u16 *)(base))[(reg)])

struct MhalCmdqAllocateBufferHead_s
{
    MS_U32 u32ListAllocCnt;
    MS_S32 (*AllocMma)(MS_U8 *, MS_U32, MS_PHYADDR *, unsigned long *);
    MS_S32 (*FreeMma)(MS_PHYADDR, unsigned long *);
};

typedef struct MhalCmdqAllocateBufferHead_s MhalCmdqAllocateBufferHead_t;

static MhalCmdqAllocateBufferHead_t g_cmdBufferHead;
static MHAL_CMDQ_CmdqInterface_t g_cmdqOps[HAL_CMDQ_IP_MAX];
static CamOsMutex_t gp_initBufMutex;
unsigned int g_cmdqBufferInitDone = 0;

static unsigned int g_pollTimeOut = 0xFF;
static unsigned int g_pollTimeRatio = 2;
static HAL_CMDQ_MISC_PollTimeRegInfo_t g_cmdqPollTimeReg[HAL_CMDQ_IP_MAX];

static unsigned int g_cmdqStrFlag = 0;
static CamOsMutex_t gp_initSTRMutex;
static unsigned int g_setEngineNumFlg = 0;
static unsigned int g_timeOutVal[HAL_CMDQ_IP_MAX];
static unsigned int g_cmdqIrqMsk[HAL_CMDQ_IP_MAX];
static unsigned int g_cmdqDummy[HAL_CMDQ_IP_MAX];

CamOsMutex_t gp_initMemBufMutex;
HAL_CMDQ_MISC_MemScriptCtx_t g_cmdqMemScriptCtx[CMDQ_MEMSCRIPT_MAX];
HAL_CMDQ_MISC_InterfacePriv_t g_cmdqMemScriptPriv[CMDQ_MEMSCRIPT_MAX];

static unsigned int g_cmdqEarlyRunId = 0;
static unsigned int g_cmdqFreeIdList = 0;

static CamOsMutex_t gp_tCmdqHalMutex;
CamOsMutex_t gp_tCmdqDyTrigEvtMutex;

static u8 g_bEarlyInited = 0;

unsigned int g_noJumpTimeout = 0x70000;

static MS_S32 _DRV_CMDQ_DeleteIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_DeleteRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_RegisterRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_ISR_RUN_CMD_CALL_BACK pCallBackFunc, void *pData);

static MS_U32 _DRV_CMDQ_GetCurrentCmdqNumber(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_RegisterIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_ISR_CALL_BACK pCallBackFunc, void *pData);

static MS_S32 _DRV_CMDQ_GetMemUsedSize(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_MemAbortBuf(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_GetBankAddress(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32BankAddr);

static MS_S32 _DRV_CMDQ_SetWeight(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32Weight);

static MS_S32 _DRV_CMDQ_GetSWDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_GetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_ReadStatusCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32CmdqStatus);

static MS_S32 _DRV_CMDQ_ByIdClrGroupIrq2(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_EnableIdleNotifyCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable);

static MS_S32 _DRV_CMDQ_ReadDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 *u16Value);

static MS_S32 _DRV_CMDQ_ResetEngine(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_WriteDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Value);

static MS_U32 _DRV_CMDQ_WriteRegX32CmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiX32CmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size);

static MS_U32 _DRV_CMDQ_WriteRegX32CmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size);

static MS_U32 _DRV_CMDQ_WriteRegCmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size);

static MS_U32 _DRV_CMDQ_WriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size);

static MS_U32 _DRV_CMDQ_MemWriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MemMultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size);

static MS_S32 _DRV_CMDQ_WriteRegX32CmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value, MS_U32 u32WriteMask);

static MS_S32 _DRV_CMDQ_WriteRegX32Cmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value);

static MS_S32 _DRV_CMDQ_AddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent);

static MS_S32 _DRV_CMDQ_WriteRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value);

static MS_S32 _DRV_CMDQ_WriteRegCmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask);

static MS_S32 _DRV_CMDQ_PollRegBitsByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 u32TimeNs);

static MS_S32 _DRV_CMDQ_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32TimeNs);

static MS_S32 _DRV_CMDQ_AbortBuffer(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_IsCmdqEmptyIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL *bIdleVal);

static MS_S32 _DRV_CMDQ_KickOffCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf);

static MS_S32 _DRV_CMDQ_PollRegBits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq);

static MS_S32 _DRV_CMDQ_PollRegX32Bits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value, MS_U32 u32WriteMask, MS_BOOL bPollEq);

static void *_DRV_CMDQ_BurstWriteGetBuf(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RiuAddr, MS_U32 u32MaxRegNum);

static MS_S32 _DRV_CMDQ_BurstWritePutBuf(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *handle);

static MS_S32 _DRV_CMDQ_CheckBufAvailable(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32CmdqNum);

static MS_S32 _DRV_CMDQ_SetTimeout(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32TimeNs);

static MS_S32 _DRV_CMDQ_Init(void)
{
    int i;

    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        g_cmdqOps[i].MHAL_CMDQ_CheckBufAvailable = _DRV_CMDQ_CheckBufAvailable;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMask = _DRV_CMDQ_WriteRegCmdqMask;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMaskMulti = _DRV_CMDQ_WriteRegCmdqMaskMulti;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdq = _DRV_CMDQ_WriteRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegCmdqMulti = _DRV_CMDQ_WriteRegCmdqMulti;
        g_cmdqOps[i].MHAL_CMDQ_CmdqPollRegBits = _DRV_CMDQ_PollRegBits;
        g_cmdqOps[i].MHAL_CMDQ_CmdqAddWaitEventCmd = _DRV_CMDQ_AddWaitEventCmd;
        g_cmdqOps[i].MHAL_CMDQ_WriteDummyRegCmdq = _DRV_CMDQ_WriteDummyRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_ReadDummyRegCmdq = _DRV_CMDQ_ReadDummyRegCmdq;
        g_cmdqOps[i].MHAL_CMDQ_KickOffCmdq = _DRV_CMDQ_KickOffCmdq;
        g_cmdqOps[i].MHAL_CMDQ_IsCmdqEmptyIdle = _DRV_CMDQ_IsCmdqEmptyIdle;
        g_cmdqOps[i].MHAL_CMDQ_EnableIdleNotifyCmdq = _DRV_CMDQ_EnableIdleNotifyCmdq;
        g_cmdqOps[i].MHAL_CMDQ_ByIdClrGroupIrq2 = _DRV_CMDQ_ByIdClrGroupIrq2;
        g_cmdqOps[i].MHAL_CMDQ_CmdqAbortBuffer = _DRV_CMDQ_AbortBuffer;
        g_cmdqOps[i].MHAL_CMDQ_ReadStatusCmdq = _DRV_CMDQ_ReadStatusCmdq;
        g_cmdqOps[i].MHAL_CMDQ_ClearTriggerEvent = _DRV_CMDQ_ClearTriggerEvent;
        g_cmdqOps[i].MHAL_CMDQ_CmdqResetEngine = _DRV_CMDQ_ResetEngine;
        g_cmdqOps[i].MHAL_CMDQ_RegisterIsrCallBack = _DRV_CMDQ_RegisterIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_DeleteIsrCallBack = _DRV_CMDQ_DeleteIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_CmdDelay = _DRV_CMDQ_CmdDelay;
        g_cmdqOps[i].MHAL_CMDQ_SetTimeout = _DRV_CMDQ_SetTimeout;
        g_cmdqOps[i].MHAL_CMDQ_GetCurrentCmdqNumber = _DRV_CMDQ_GetCurrentCmdqNumber;
        g_cmdqOps[i].MHAL_CMDQ_CmdqPollRegBits_ByTime = _DRV_CMDQ_PollRegBitsByTime;
        g_cmdqOps[i].MHAL_CMDQ_PollRegX32Bits = _DRV_CMDQ_PollRegX32Bits;
        g_cmdqOps[i].MHAL_CMDQ_GetAppEventDummyRegAddr = _DRV_CMDQ_GetAppEventDummyRegAddr;
        g_cmdqOps[i].MHAL_CMDQ_CmdqGetSWDummyRegAddr = _DRV_CMDQ_GetSWDummyRegAddr;
        g_cmdqOps[i].MHAL_CMDQ_SetWeight = _DRV_CMDQ_SetWeight;
        g_cmdqOps[i].MHAL_CMDQ_GetBankAddress = _DRV_CMDQ_GetBankAddress;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegX32Cmdq = _DRV_CMDQ_WriteRegX32Cmdq;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegX32CmdqMask = _DRV_CMDQ_WriteRegX32CmdqMask;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegX32CmdqMulti = _DRV_CMDQ_WriteRegX32CmdqMulti;
        g_cmdqOps[i].MHAL_CMDQ_WriteRegX32CmdqMaskMulti = _DRV_CMDQ_WriteRegX32CmdqMaskMulti;
        g_cmdqOps[i].MHAL_CMDQ_BurstWriteGetBuf = _DRV_CMDQ_BurstWriteGetBuf;
        g_cmdqOps[i].MHAL_CMDQ_BurstWritePutBuf = _DRV_CMDQ_BurstWritePutBuf;
        g_cmdqOps[i].MHAL_CMDQ_RegisterRunCmdIsrCallBack = _DRV_CMDQ_RegisterRunCmdIsrCallBack;
        g_cmdqOps[i].MHAL_CMDQ_DeleteRunCmdIsrCallBack = _DRV_CMDQ_DeleteRunCmdIsrCallBack;
        g_cmdqOps[i].pCtx = NULL;

        CamOsMemset(&g_tCmdqDbgParam.astDrvCmdPriv[i], 0, sizeof(HAL_CMDQ_MISC_InterfacePriv_t));
        g_tCmdqDbgParam.astDrvCmdPriv[i].bUsed = 0;
        g_tCmdqDbgParam.astDrvCmdPriv[i].bFirstFireDone = 0;
        g_tCmdqDbgParam.astDrvCmdPriv[i].nCmdMode = CMDQ_RING_BUFFER_MODE;
        g_tCmdqDbgParam.astDrvCmdPriv[i].nCmdqRiuBase = CMDQ_RIU_BASE;

        HAL_CMDQ_PLATFORM_SetBank(i, CMDQ_RIU_BASE);
        HAL_CMDQ_ClearIrqByFlag(i, CMDQ_IRQ_ERR_MASK);
        HAL_CMDQ_SetIsrMsk(i, 0xFFFF);
        HAL_CMDQ_SetIsrMsk2(i, 0xFFFF);

        g_cmdqPollTimeReg[i].nCmdqCtlReg = HAL_CMDQ_GetCmdqRiuAddr(i);
        g_cmdqPollTimeReg[i].nDummyReg = HAL_CMDQ_GetDummy2RegisterRiuAddr(i);
        g_cmdqPollTimeReg[i].nInitDone = 0;
        CMDQ_DBG(195, CMDQ_DBG_LVL_CMD, "cmd%d add:0x%08x dum:0x%08x\n", i, g_cmdqPollTimeReg[i].nCmdqCtlReg,
                 g_cmdqPollTimeReg[i].nDummyReg);

        g_tCmdqDbgParam.u32McuClk = DrvCmdqGetClk(i);
        if (g_tCmdqDbgParam.u32McuClk == -1)
        {
            CamOsPrintf("%s get mcu clk error from DTS(%d)\n", __FUNCTION__, i);
            g_tCmdqDbgParam.u32McuClk = CMDQ_DEFAULT_MCU_CLK;
        }
        g_noJumpTimeout = ((g_tCmdqDbgParam.u32McuClk * 1000000 / 4 / CMDQ_NOJUMP_COUNT) << 24) | CMDQ_NOJUMP_COUNT;
        CMDQ_DBG(205, CMDQ_DBG_LVL_CMD, "%s cmdq%d get clk=%d TOUT_DO_NOT_JUMP=0x%x\n", __FUNCTION__, i,
                 g_tCmdqDbgParam.u32McuClk, g_noJumpTimeout);
        g_timeOutVal[i] = g_noJumpTimeout;
    }
    HAL_CMDQ_SetEngineNumber(HAL_CMDQ_IP_MAX);
    return 0;
}

static void _DRV_CMDQ_InitCmdqBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsMemset(&g_cmdBufferHead, 0, sizeof(MhalCmdqAllocateBufferHead_t));
    g_cmdBufferHead.AllocMma = pCmdqMmapInfo->AllocMma;
    g_cmdBufferHead.FreeMma = pCmdqMmapInfo->FreeMma;
}

static void _DRV_CMDQ_DbgPause(u32 nIpNum)
{
    HAL_CMDQ_Reset2(nIpNum, 0);
}

static void _DRV_CMDQ_DbgContinue(u32 nIpNum)
{
    HAL_CMDQ_Reset2(nIpNum, 1);
}

static s32 _DRV_CMDQ_SetTimerRatio(u32 nIpNum, u32 time, u32 ratio)
{
    HAL_CMDQ_SetTimer(nIpNum, time);
    HAL_CMDQ_SetRatio(nIpNum, ratio);
    return 0;
}

void DRV_CMDQ_DumpIrqErr(u16 id, u32 nIrqStatus)
{
    char aIrqErrStr[6][20] = {"POLLNEQ_TIMEOUT", "POLLEQ_TIMEOUT", "WAIT_TRIG_TIMEOUT",
                              "WRITE_TIMEOUT",   "INVALID_CMD",    "INVALID_ADDR"};
    u8 errStr;

    if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
    {
        nIrqStatus &= 0xFFFF0000;
        switch (nIrqStatus)
        {
            case 0x20000:
                errStr = 1;
                break;
            case 0x40000:
                errStr = 2;
                break;
            case 0x80000:
                errStr = 3;
                break;
            case 0x100000:
                errStr = 4;
                break;
            case 0x200000:
                errStr = 5;
                break;
            default:
                errStr = 0;
                break;
        }
        CamOsPrintf("[CMDQ]cmdq(%d)\033[35m ERR: %s \033[m(0x%08x)\n", id, aIrqErrStr[errStr], nIrqStatus);
    }
}

void DRV_CMDQ_AnalysisCrashCommand(void *pPriv, u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit,
                                    u32 command_15_0_bit, void *pSeqPrintfDump)
{
    u16 uTriggerBus;
    u32 uWMask;
    u32 uTriggerBusBits;
    u32 uBank;
    u32 uOffset;
    u32 uValue;
    char timeoutStr[18] = " command timeout.";
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;
    u8 *pTrigEventStr;
    mi_sys_DebugHandle_t *pHandle = (mi_sys_DebugHandle_t *)pSeqPrintfDump;

    if (pHandle)
    {
        timeoutStr[0] = ':';
        timeoutStr[1] = '\0';
    }

    switch (command_63_56_bit >> 8)
    {
        case CMDQ_CMD_WRITE:
        case CMDQ_CMD_WRITE_INT0:
        case CMDQ_CMD_WRITE_INT1:
            uBank = ((command_63_56_bit & 0xFF) << 16) + command_55_32_bit;
            uOffset = uBank & 0x7F;
            uBank = (uBank >> 7) & 0xFFFF;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CMDQ_DUMP(pHandle, "[CMDQ]\033[35mWrite%s    Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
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
            pTrigEventStr = HAL_CMDQ_GetTrigEventStr(pPrivData->u8CmdqIpId, uTriggerBusBits);
            CMDQ_DUMP(pHandle, "[CMDQ]\033[35mWait%s Trigger_Bus Bit [%d] Event [%s]\033[m\n", timeoutStr,
                      uTriggerBusBits, pTrigEventStr);
            break;
        case CMDQ_CMD_POLLEQ:
            uBank = ((command_63_56_bit & 0xFF) << 16) + command_55_32_bit;
            uOffset = uBank & 0x7F;
            uBank = (uBank >> 7) & 0xFFFF;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CMDQ_DUMP(pHandle, "[CMDQ]\033[35mPoll eq%s  Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
                      timeoutStr, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_POLLNEQ:
            uBank = ((command_63_56_bit & 0xFF) << 16) + command_55_32_bit;
            uOffset = uBank & 0x7F;
            uBank = (uBank >> 7) & 0xFFFF;
            uValue = command_31_16_bit;
            uWMask = command_15_0_bit;
            CMDQ_DUMP(pHandle, "[CMDQ]\033[35mPoll neq%s Bank:0x%04x; Offset:0x%02x; Value:0x%04x; Mask:0x%04x\033[m\n",
                      timeoutStr, uBank, uOffset, uValue, uWMask);
            break;
        case CMDQ_CMD_X32DATA:
            uBank = ((command_63_56_bit & 0xFF) << 16) + command_55_32_bit;
            uOffset = uBank & 0x7F;
            uBank = (uBank >> 7) & 0xFFFF;
            uValue = (command_31_16_bit << 16) | command_15_0_bit;
            CMDQ_DUMP(pHandle, "[CMDQ]\033[35mX32_Data%s Bank:0x%04x; Offset:0x%02x; Value:0x%08x\033[m\n", timeoutStr,
                      uBank, uOffset, uValue);
            break;
        case CMDQ_CMD_X32MASK:
            uBank = ((command_63_56_bit & 0xFF) << 16) + command_55_32_bit;
            uOffset = uBank & 0x7F;
            uBank = (uBank >> 7) & 0xFFFF;
            uWMask = (command_31_16_bit << 16) | command_15_0_bit;
            CMDQ_DUMP(pHandle, "[CMDQ]\033[35mX32_Mask%s Bank:0x%04x; Offset:0x%02x; Mask:0x%08x\033[m\n", timeoutStr,
                      uBank, uOffset, uWMask);
            break;
        default:
            CMDQ_DUMP(pHandle, "[CMDQ]\033[35mUnknown command\033[m\n");
            break;
    }
}

void DRV_CMDQ_PrintfCrashCommand(void *pPriv)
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
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;

    commandBit15To0 = HAL_CMDQ_ErrorCommand(pPrivData->u8CmdqIpId, 0x00000);
    commandBit31To16 = HAL_CMDQ_ErrorCommand(pPrivData->u8CmdqIpId, 0x10000);
    commandBit55To32 = HAL_CMDQ_ErrorCommand(pPrivData->u8CmdqIpId, 0x20000);
    commandBit63To56 = HAL_CMDQ_ErrorCommand(pPrivData->u8CmdqIpId, 0x30000);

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
    DRV_CMDQ_AnalysisCrashCommand(pPrivData, commandBit63To56, commandBit55To32, commandBit31To16, commandBit15To0, NULL);
}

static void _DRV_CMDQ_StatusIsr(u32 eIntNum, void *dev_id)
{
    u32 u32IrqFlag;
    CamOsTimespec_t tRes;
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;
    u32 pointerFifo;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)dev_id;

    if (!pPrivData)
    {
        CamOsPrintf("%s cmdq IRQ(%d) Unknow PrivData\n", __FUNCTION__, eIntNum);
        return;
    }

    u32IrqFlag = HAL_CMDQ_ReadFinalIrqStatus(pPrivData->u8CmdqIpId);
    HAL_CMDQ_ClearIrqByFlag(pPrivData->u8CmdqIpId, u32IrqFlag);
    CamOsGetTimeOfDay(&tRes);
    CMDQ_DBG(521, CMDQ_DBG_LVL_IRQ, "[CMDQ]cmdq%d irq(%d) status(0x%x) time(%llu-%llu)\n", pPrivData->u8CmdqIpId,
             pPrivData->nCmdqIrq, u32IrqFlag, tRes.nSec, tRes.nNanoSec);

    if ((u32IrqFlag & CMDQ_IRQ_RUN_CMD_MASK) && pPrivData->pCmdqIsrRunCmdCallBack)
    {
        if (u32IrqFlag & 0x10)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->u8CmdqIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL0,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x20)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->u8CmdqIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL1,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x40)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->u8CmdqIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL2,
                                              pPrivData->pRunCmdIsrCbData);
        }
        if (u32IrqFlag & 0x80)
        {
            pPrivData->pCmdqIsrRunCmdCallBack(pPrivData->u8CmdqIpId, E_MHAL_CMDQ_RUN_CMD_INT_SEL3,
                                              pPrivData->pRunCmdIsrCbData);
        }
    }

    if (u32IrqFlag & CMDQ_IRQ_ERR_MASK)
    {
        if (pPrivData->pCmdqIsrCallBack)
        {
            pPrivData->pCmdqIsrCallBack(pPrivData->u8CmdqIpId, pPrivData->pIsrCbData);
        }
        DRV_CMDQ_DumpIrqErr(pPrivData->u8CmdqIpId, u32IrqFlag);
        if (u32IrqFlag & CMDQ_IRQ_ERR_CMD)
        {
            CamOsPrintf("[CMDQ]\033[35m ERR: Please check the Cmdq Buf is correct!! \033[m\n");
        }
        else
        {
            DRV_CMDQ_PrintfCrashCommand(pPrivData);
            s = pPrivData->tCmdqInfo.pBufStart;
            e = pPrivData->tCmdqInfo.pBufEnd;
            w = pPrivData->tCmdqInfo.pBufWrite;
            r = (ss_miu_addr_t)HAL_CMDQ_ReadPointer(pPrivData->u8CmdqIpId) << 4;
            pointerFifo = HAL_CMDQ_BuffReadPointer(pPrivData->u8CmdqIpId);
            CamOsPrintf(
                "[CMDQ]dram(s, e, w, r)=(0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx) sram(w,r)=(%03d,%03d)\n", s, e, w, r,
                pointerFifo & 0x7F, (pointerFifo >> 16) & 0x7F);
        }
    }

    if (u32IrqFlag & CMDQ_IRQ_PTS_OVERFLOW)
    {
        CamOsPrintf("cmdq%d PTS FIFO overflow\n", pPrivData->u8CmdqIpId);
    }
}

static void _DRV_CMDQ_DeInitPrivData(HAL_CMDQ_MISC_InterfacePriv_t *pPrivData)
{
    HAL_CMDQ_SetIsrMsk(pPrivData->u8CmdqIpId, 0xFFFF);
    HAL_CMDQ_SetIsrMsk2(pPrivData->u8CmdqIpId, 0xFFFF);
    pPrivData->bUsed = 0;
    pPrivData->bFirstFireDone = 0;
    pPrivData->u16CmdqBackIrqMask = 0;
    if (pPrivData->nCmdqIsIrqReq == 1)
    {
        CamOsPrintf("CMDQ - IRQ Free %d \r\n", pPrivData->u8CmdqIpId);
        CamOsIrqFree(pPrivData->nCmdqIrq, pPrivData);
        pPrivData->nCmdqIsIrqReq = 0;
    }
    HAL_CMDQ_Stop(pPrivData->u8CmdqIpId);
    CamOsMutexDestroy(&pPrivData->tCmdqMutex);
    DRV_CMDQ_STAT_Clear(pPrivData->u8CmdqIpId);
}

static HAL_CMDQ_MISC_InterfacePriv_t *_DRV_CMDQ_InitPrivData(u32 eCmdId, int nMode)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData;
    u32 nIrqNum;
    u32 nReadyRetry;
    u16 nDummyRegValue;
    int i;
    static char s_cmdqDevName[HAL_CMDQ_IP_MAX + 1][CMDQ_DEV_NAME_LEN];
    u64 u64BegTickInMs;
    u64 u64EndTickInMs;

    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.astDrvCmdPriv[i].bUsed && g_tCmdqDbgParam.astDrvCmdPriv[i].u8CmdqIpId == eCmdId)
        {
            CamOsPrintf("%s private data have allocated(%d)\n", __FUNCTION__, eCmdId);
            return NULL;
        }
    }

    pPrivData = &g_tCmdqDbgParam.astDrvCmdPriv[eCmdId];
    pPrivData->nCmdMode = (nMode == 0) ? CMDQ_RING_BUFFER_MODE : CMDQ_DIRECT_MODE;
    pPrivData->bUsed = 1;
    pPrivData->u8CmdqIpId = eCmdId;
    CamOsMutexInit(&pPrivData->tCmdqMutex);

    nIrqNum = DrvCmdqGetIrqNum(eCmdId);
    if (nIrqNum == -1)
    {
        CamOsPrintf("%s, cmdq_%d get irq fail\n", __FUNCTION__, eCmdId);
        _DRV_CMDQ_DeInitPrivData(pPrivData);
        return NULL;
    }
    pPrivData->nCmdqIrq = nIrqNum;

    if (g_cmdqEarlyRunId & (1 << eCmdId))
    {
        nReadyRetry = CMDQ_EARLY_RUN_RETRY;
        u64BegTickInMs = CamOsGetTimeInMs();
        while (1)
        {
            nDummyRegValue = HAL_CMDQ_ReadDummyRegister(pPrivData->u8CmdqIpId);
            if (nDummyRegValue == CMDQ_EARLY_RUN_DONE)
            {
                g_cmdqEarlyRunId &= ~(1 << eCmdId);
                u64EndTickInMs = CamOsGetTimeInMs();
                CamOsPrintf("[%s] CMDQ reg=0x%X, EarlyInit done, wait done cost %lldms \n", __FUNCTION__,
                            nDummyRegValue, u64EndTickInMs - u64BegTickInMs);
                break;
            }
            if (!(g_cmdqEarlyRunId & (1 << eCmdId)))
            {
                u64EndTickInMs = CamOsGetTimeInMs();
                CamOsPrintf("Warning: Early run is stop by MDrv_cmdq_DirectModeEarlyRunStop, wait done cost %lldms\n",
                            u64EndTickInMs - u64BegTickInMs);
                break;
            }
            CamOsUsSleep(1000);
            nReadyRetry--;
            if (nReadyRetry == 0)
            {
                CamOsPrintf("\033[35mCMDQ %d early run not finish!!\033[m\n", eCmdId);
                _DRV_CMDQ_DeInitPrivData(pPrivData);
                return NULL;
            }
        }
    }

    HAL_CMDQ_Enable(pPrivData->u8CmdqIpId);
    _DRV_CMDQ_DbgPause(pPrivData->u8CmdqIpId);
    _DRV_CMDQ_DbgContinue(pPrivData->u8CmdqIpId);
    if (!HAL_CMDQ_SetMode(pPrivData->u8CmdqIpId, pPrivData->nCmdMode))
    {
        _DRV_CMDQ_DeInitPrivData(pPrivData);
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return NULL;
    }
    HAL_CMDQ_EnablePtsCounter(pPrivData->u8CmdqIpId);
    HAL_CMDQ_ResetPtsFifo(pPrivData->u8CmdqIpId);
    _DRV_CMDQ_SetTimerRatio(pPrivData->u8CmdqIpId, g_pollTimeOut, g_pollTimeRatio);
    HAL_CMDQ_ResetSoftInterrupt(pPrivData->u8CmdqIpId);
    HAL_CMDQ_ClearIrqByFlag(pPrivData->u8CmdqIpId, CMDQ_IRQ_ERR_MASK);
    HAL_CMDQ_SetIsrMsk(pPrivData->u8CmdqIpId, 0xFCFF);
    pPrivData->u16CmdqBackIrqMask = HAL_CMDQ_GetIsrMsk(pPrivData->u8CmdqIpId);
    HAL_CMDQ_SetIsrMsk2(pPrivData->u8CmdqIpId, 0xFFFF);

    CamOsPrintf("CMDQ - IRQ Request %d \r\n", eCmdId);
    pPrivData->nCmdqIsIrqReq = 1;
    CamOsSnprintf(s_cmdqDevName[eCmdId], CMDQ_DEV_NAME_LEN, "cmdq%d", eCmdId);
    if (CamOsIrqRequest(nIrqNum, _DRV_CMDQ_StatusIsr, s_cmdqDevName[eCmdId], pPrivData))
    {
        CamOsPrintf("CMDQ request irq(%d) fail#\n", nIrqNum);
        _DRV_CMDQ_DeInitPrivData(pPrivData);
        return NULL;
    }
    DRV_CMDQ_STAT_Clear(eCmdId);
    return pPrivData;
}

s32 DRV_CMDQ_SetBuffer(u32 nIpNum, u32 StartAddr, u32 EndAddr)
{
    if (nIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s IPid is ill(%d)\n", __FUNCTION__, nIpNum);
        return -1;
    }
    HAL_CMDQ_SetStartPointer(nIpNum, StartAddr);
    HAL_CMDQ_SetEndPointer(nIpNum, EndAddr);
    HAL_CMDQ_WritePointer(nIpNum, StartAddr);
    HAL_CMDQ_Reset(nIpNum);
    CMDQ_DBG(794, CMDQ_DBG_LVL_CMD, "set cmd%d buffer from 0x%08x to 0x%08x\n", nIpNum, StartAddr, EndAddr);
    return 0;
}

static void _DRV_CMDQ_SetBufInfo(HAL_CMDQ_MISC_InterfacePriv_t *pPrivData)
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

    pPrivData->tCmdqInfo.pBufStart = pPrivData->tCmdqBuf.phyBufAddr;
    pPrivData->tCmdqInfo.pBufEnd = pPrivData->tCmdqBuf.phyBufAddr - 0x10 + pPrivData->tCmdqBuf.nBufSize;
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqBuf.phyBufAddr;
    pPrivData->tCmdqInfo.pBufFireWriteHw = 0;
    pPrivData->tCmdqInfo.pBufReadHw = 0;
    pPrivData->tCmdqInfo.nTotalCmdCount = (pPrivData->tCmdqInfo.pBufEnd - pPrivData->tCmdqInfo.pBufStart + 0x10) >> 3;
    pPrivData->tCmdqInfo.bIncreaseCount = 1;

    nStartAddr = pPrivData->tCmdqInfo.pBufStart >> 4;
    nEndaddr = pPrivData->tCmdqInfo.pBufEnd >> 4;
    DRV_CMDQ_SetBuffer(pPrivData->u8CmdqIpId, nStartAddr, nEndaddr);
}

static MS_S32 _DRV_CMDQ_DeleteIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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

static MS_S32 _DRV_CMDQ_ClearTriggerEvent(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    return 0;
}

static MS_S32 _DRV_CMDQ_DeleteRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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

static MS_S32 _DRV_CMDQ_RegisterRunCmdIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_ISR_RUN_CMD_CALL_BACK pIsrRunCmdCallBack, void *pData)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    if (pPrivData->bUsed)
    {
        pPrivData->pCmdqIsrRunCmdCallBack = pIsrRunCmdCallBack;
        pPrivData->pRunCmdIsrCbData = pData;
        return 0;
    }
    CamOsPrintf("%s CMDQ Uninitialized\n", __FUNCTION__);
    return -1;
}

static MS_U32 _DRV_CMDQ_GetCurrentCmdqNumber(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    return pCmdqPriv->tCmdqInfo.nCurCmdCount;
}

static MS_S32 _DRV_CMDQ_RegisterIsrCallBack(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_ISR_CALL_BACK pIsrCallBack, void *pData)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqHWPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        return -1;
    }
    if (pCmdqHWPriv->bUsed)
    {
        pCmdqHWPriv->pCmdqIsrCallBack = pIsrCallBack;
        pCmdqHWPriv->pIsrCbData = pData;
        return 0;
    }
    CamOsPrintf("%s CMDQ Uninitialized\n", __FUNCTION__);
    return -1;
}

static MS_S32 _DRV_CMDQ_GetMemUsedSize(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }
    return pCmdqPriv->tCmdqInfo.nCurCmdCount * 8;
}

static MS_S32 _DRV_CMDQ_MemAbortBuf(MHAL_CMDQ_CmdqInterface_t *pMemscriptCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pMemscriptCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }
    if (pPrivData->bBufSource)
    {
        CamOsPrintf("[%s] Must be destory dup memory cmdq first.\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_GetBankAddress(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32BankAddr)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    HAL_CMDQ_GetBank(pCmdqPriv->u8CmdqIpId, u32BankAddr);
    return 0;
}

static MS_S32 _DRV_CMDQ_SetWeight(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32Weight)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    HAL_CMDQ_SetWeight(pCmdqPriv->u8CmdqIpId, u32Weight);
    return 0;
}

static MS_S32 _DRV_CMDQ_GetSWDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    return HAL_CMDQ_GetSWDummyRegAddr(pCmdqPriv->u8CmdqIpId);
}

static MS_S32 _DRV_CMDQ_GetAppEventDummyRegAddr(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    return HAL_CMDQ_GetHWDummyRegAddr(pCmdqPriv->u8CmdqIpId);
}

static MS_S32 _DRV_CMDQ_ReadStatusCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 *u32CmdqStatus)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    *u32CmdqStatus = HAL_CMDQ_ReadIrqStatus(pCmdqPriv->u8CmdqIpId);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_ByIdClrGroupIrq2(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    if (HAL_CMDQ_ByIdClrGroupIrq2(pCmdqPriv->u8CmdqIpId) < 0)
    {
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return -1;
    }
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_EnableIdleNotifyCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    if (HAL_CMDQ_EnableIdleNotify(pCmdqPriv->u8CmdqIpId, bEnable) < 0)
    {
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return -1;
    }
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_ReadDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 *u16Value)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    *u16Value = HAL_CMDQ_ReadDummyRegister(pCmdqPriv->u8CmdqIpId);
    return 0;
}

static MS_S32 _DRV_CMDQ_ResetEngineByPriv(HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv)
{
    s32 ret;

    if (!pCmdqPriv)
    {
        CamOsPrintf("%s priv data error\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    pCmdqPriv->tCmdqBuf.phyBufAddr = pCmdqPriv->nCmdqPhyBase;
    pCmdqPriv->tCmdqBuf.pBufVir = pCmdqPriv->pCmdqVirBase;
    _DRV_CMDQ_SetBufInfo(pCmdqPriv);
    pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqInfo.pBufStart;
    pCmdqPriv->tCmdqInfo.pBufReadHw = 0;
    pCmdqPriv->tCmdqInfo.pBufFireWriteHw = 0;
    pCmdqPriv->tCmdqInfo.nCurCmdCount = 0;
    pCmdqPriv->bFirstFireDone = 0;
    g_tCmdqDbgParam.au32PeakCmdNum[pCmdqPriv->u8CmdqIpId] = 0;
    HAL_CMDQ_PLATFORM_ResetXiuPipe(pCmdqPriv->u8CmdqIpId);
    HAL_CMDQ_ResetPtsFifo(pCmdqPriv->u8CmdqIpId);
    _DRV_CMDQ_DbgPause(pCmdqPriv->u8CmdqIpId);
    _DRV_CMDQ_DbgContinue(pCmdqPriv->u8CmdqIpId);

    CamOsMutexLock(&gp_tCmdqDyTrigEvtMutex);
    ret = HAL_CMDQ_ReleaseTrigBus(pCmdqPriv->u8CmdqIpId);
    if (ret)
    {
        CamOsPrintf("%s ReleaseTrigBus fail ! nCmdqId=%d\n", __FUNCTION__, pCmdqPriv->u8CmdqIpId);
        CamOsMutexUnlock(&gp_tCmdqDyTrigEvtMutex);
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        return -1;
    }
    CamOsMutexUnlock(&gp_tCmdqDyTrigEvtMutex);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_ResetEngine(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    if (pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    return _DRV_CMDQ_ResetEngineByPriv((HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx);
}

static u32 _DRV_CMDQ_CheckBufferAvail(void *pPriv, u32 nCmdqNum)
{
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;
    u32 nRetVal;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return 0;
    }

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(858, CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return nCmdqNum;
    }

    s = pPrivData->tCmdqInfo.pBufStart;
    e = pPrivData->tCmdqInfo.pBufEnd;
    w = pPrivData->tCmdqInfo.pBufWrite;
    if (pPrivData->bFirstFireDone)
    {
        pPrivData->tCmdqInfo.pBufReadHw = HAL_CMDQ_ReadPointer(pPrivData->u8CmdqIpId);
        r = pPrivData->tCmdqInfo.pBufReadHw << 4;
        CMDQ_DBG(871, CMDQ_DBG_LVL_CMD, "%s ReadHw=0x%08llx\n", __FUNCTION__, r);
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
    if (pPrivData->nCmdMode == CMDQ_RING_BUFFER_MODE)
    {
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
        else
        {
            nRetVal = ((e - (s + w) + r) >> 3) + 1;
            return ((((e - (s + w) + r) >> 3) + 1) < nCmdqNum) ? 0 : nRetVal;
        }
    }
    CamOsPrintf("We only support RING_BUFFER_MODE ONLY!\n");
    return 0;
}

MS_S32 DRV_CMDQ_CheckBufferAvailTimeout(void *pPriv, MS_U32 u32CmdqNum)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;
    u32 nBufWaitCnt;
    u32 nRetVal;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }

    if (pPrivData->bForceRIU)
    {
        return u32CmdqNum;
    }

    nRetVal = _DRV_CMDQ_CheckBufferAvail(pPrivData, u32CmdqNum);
    if (nRetVal == 0)
    {
        nBufWaitCnt = CMDQ_BUF_WAIT_CNT;
        do
        {
            CamOsMsSleep(CMDQ_BUF_WAIT_MS);
            if (nBufWaitCnt-- == 0)
            {
                CamOsPrintf("%s Wait cmdq buffer TimeOut(%d)\n", __FUNCTION__, u32CmdqNum);
                CamOsPrintf("CMDQ(%d): (s, e, w, r)=(0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx) , nCurCmdCount =%d \n",
                            pPrivData->u8CmdqIpId, pPrivData->tCmdqInfo.pBufStart, pPrivData->tCmdqInfo.pBufEnd,
                            pPrivData->tCmdqInfo.pBufWrite, (ss_miu_addr_t)HAL_CMDQ_ReadPointer(pPrivData->u8CmdqIpId),
                            pPrivData->tCmdqInfo.nCurCmdCount);
                CamOsPrintf("CMDQ(%d): bFirstFireDone=%d\n", pPrivData->u8CmdqIpId, pPrivData->bFirstFireDone);
                DRV_CMDQ_PrintfCrashCommand(pPrivData);
                CamOsCallStack();
                return 0;
            }
            nRetVal = _DRV_CMDQ_CheckBufferAvail(pPrivData, u32CmdqNum);
        } while (nRetVal == 0);
    }
    return nRetVal;
}

u32 DRV_CMDQ_GetAvailCmdqNumber(void *pPriv)
{
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;
    u32 nRetVal;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;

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
        pPrivData->tCmdqInfo.pBufReadHw = HAL_CMDQ_ReadPointer(pPrivData->u8CmdqIpId);
        r = pPrivData->tCmdqInfo.pBufReadHw << 4;
        CMDQ_DBG(999, CMDQ_DBG_LVL_CMD, "%s ReadHw=0x%08llx\n", __FUNCTION__, r);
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
        else
        {
            nRetVal = ((e - (s + w) + r) >> 3) + 1;
        }
        return nRetVal;
    }
    CamOsPrintf("We only support RING_BUFFER_MODE ONLY!\n");
    return 0;
}

s32 DRV_CMDQ_InsertOneCommand(void *pPriv, u32 high_32, u32 low_32)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;
    u32 *pVirBufwrite;

    CMDQ_DBG(1056, CMDQ_DBG_LVL_CMD, " cmdq(%d) -> 0x%04x 0x%04x \n", pPrivData->u8CmdqIpId, high_32, low_32);

    if (pPrivData->tCmdqInfo.pBufWrite < pPrivData->tCmdqBuf.phyBufAddr)
    {
        CamOsPrintf("%s phy addr is ill(0x%08llx-0x%08llx)\n", __FUNCTION__, pPrivData->tCmdqInfo.pBufWrite,
                    pPrivData->tCmdqBuf.phyBufAddr);
        return -1;
    }
    pVirBufwrite = (u32 *)(pPrivData->tCmdqBuf.pBufVir
                           + ((MI_VIRT)pPrivData->tCmdqInfo.pBufWrite - (MI_VIRT)pPrivData->tCmdqBuf.phyBufAddr));
    if (!pVirBufwrite)
    {
        CamOsPrintf("%s invalid pVirBufwrite\n", __FUNCTION__);
        return -1;
    }
    pVirBufwrite[0] = low_32;
    pVirBufwrite[1] = high_32;

    pPrivData->tCmdqInfo.pBufWrite += 8;
    if (pPrivData->tCmdqInfo.bIncreaseCount)
    {
        pPrivData->tCmdqInfo.nCurCmdCount++;
    }

    if (pPrivData->tCmdqInfo.pBufWrite >= pPrivData->tCmdqInfo.pBufEnd + 0x10)
    {
        CMDQ_DBG(1083, CMDQ_DBG_LVL_BUF, " cmdq write >= cmdq end(0x%08llx-0x%08llx)\n",
                 pPrivData->tCmdqInfo.pBufWrite, pPrivData->tCmdqInfo.pBufEnd);
        pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    }

    {
        DRV_CMDQ_STAT_CmdType_e eCmdType;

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
        DRV_CMDQ_STAT_CmdCountIncrease(pPrivData->u8CmdqIpId, eCmdType, 1);
    }
    return 0;
}

static s32 _DRV_CMDQ_InsertOneWriteCommand(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 h32;
    u32 l32;
    u16 nWMask;

    nWMask = ~write_mask;
    h32 = (CMDQ_CMD_WRITE << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    return DRV_CMDQ_InsertOneCommand(pPriv, h32, l32);
}

static s32 _DRV_CMDQ_InsertOneWriteX32Command(void *pPriv, u32 reg_addr, u32 value, u32 write_mask)
{
    u32 h32;

    if (write_mask)
    {
        h32 = (CMDQ_CMD_X32MASK << 24) | (reg_addr >> 1);
        DRV_CMDQ_InsertOneCommand(pPriv, h32, ~write_mask);
    }
    h32 = (CMDQ_CMD_X32DATA << 24) | (reg_addr >> 1);
    DRV_CMDQ_InsertOneCommand(pPriv, h32, value);
    return 0;
}

s32 DRV_CMDQ_WriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;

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
    nCmdcnt = DRV_CMDQ_CheckBufferAvailTimeout(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        DRV_CMDQ_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    h32 = (CMDQ_CMD_WRITE << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

s32 DRV_CMDQ_WriteX32CommandMask(void *pPriv, u32 reg_addr, u32 value, u32 write_mask)
{
    u32 nCmdcnt;
    u32 nCmdqNum;
    u32 h32;
    u32 nWMask;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        if (write_mask == 0xFFFFFFFF)
        {
            CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, reg_addr) = value;
        }
        else
        {
            CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, reg_addr) =
                (CMDQ_RIU_REG32(pPrivData->nCmdqRiuBase, reg_addr) & ~write_mask) | (value & write_mask);
        }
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
    nCmdcnt = DRV_CMDQ_CheckBufferAvailTimeout(pPrivData, nCmdqNum);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        DRV_CMDQ_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    if (nWMask != 0xFFFFFFFF)
    {
        h32 = (CMDQ_CMD_X32MASK << 24) | (reg_addr >> 1);
        DRV_CMDQ_InsertOneCommand(pPrivData, h32, nWMask);
    }
    h32 = (CMDQ_CMD_X32DATA << 24) | (reg_addr >> 1);
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, value);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static s32 _DRV_CMDQ_WriteCommand(void *pPriv, u32 reg_addr, u16 value)
{
    return DRV_CMDQ_WriteCommandMask(pPriv, reg_addr, value, 0xFFFF);
}

MS_S32 DRV_CMDQ_ServiceAllocBuf(HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp)
{
    MS_S32 s32Ret;
    MS_U32 u32AllocSize;
    MS_PHYADDR phyAddr = 0;
    unsigned long vir_addr = 0;
    char aName[CMDQ_BUF_NAME_LEN] = {0};

    if (pCmdqBufDesp->u32CmdqBufSizeAlign == 0 || (pCmdqBufDesp->u32CmdqBufSizeAlign & 0xF))
    {
        if (pCmdqBufDesp->u32CmdqBufSizeAlign > 0x10)
        {
            pCmdqBufDesp->u32CmdqBufSizeAlign = (pCmdqBufDesp->u32CmdqBufSizeAlign + 0xF) & ~0xF;
        }
        else
        {
            pCmdqBufDesp->u32CmdqBufSizeAlign = 0x10;
        }
    }

    u32AllocSize = ((pCmdqBufDesp->u32CmdqBufSize + pCmdqBufDesp->u32CmdqBufSizeAlign - 1)
                    / pCmdqBufDesp->u32CmdqBufSizeAlign)
                   * pCmdqBufDesp->u32CmdqBufSizeAlign;
    if (u32AllocSize == 0)
    {
        CamOsPrintf("[CMDQ]%d Allocate buffer zero \n", pCmdqPriv->u8CmdqIpId);
        return -1;
    }

    CamOsSnprintf(aName, CMDQ_BUF_NAME_LEN, "cmdq%d", pCmdqPriv->u8CmdqIpId);
    s32Ret = g_cmdBufferHead.AllocMma((MS_U8 *)aName, u32AllocSize, &phyAddr, &vir_addr);
    if (s32Ret)
    {
        CamOsPrintf("[CMDQ]%d Allocate buffer fail \n", pCmdqPriv->u8CmdqIpId);
        return s32Ret;
    }

    pCmdqPriv->tCmdqBuf.phyBufAddr = phyAddr;
    pCmdqPriv->tCmdqBuf.pBufVir = (void *)vir_addr;
    pCmdqPriv->tCmdqBuf.nBufSize = u32AllocSize;
    pCmdqPriv->nCmdqPhyBase = phyAddr;
    pCmdqPriv->pCmdqVirBase = (unsigned long *)vir_addr;
    g_cmdBufferHead.u32ListAllocCnt++;
    CMDQ_DBG(1324, CMDQ_DBG_LVL_IRQ, "CMDQ_ALLOC phybase: %llx, virbase: %lx, phy: %llx, vir: %lx, cnt: %d\n",
             pCmdqPriv->nCmdqPhyBase, (unsigned long)pCmdqPriv->pCmdqVirBase, pCmdqPriv->tCmdqBuf.phyBufAddr,
             (unsigned long)pCmdqPriv->tCmdqBuf.pBufVir, g_cmdBufferHead.u32ListAllocCnt);
    return s32Ret;
}

static void _DRV_CMDQ_ServiceReleaseBuf(HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv)
{
    if (!g_cmdBufferHead.FreeMma)
    {
        CamOsPrintf("[CMDQ]%d free callback is not init \n", pCmdqPriv->u8CmdqIpId);
        return;
    }

    CMDQ_DBG(1347, CMDQ_DBG_LVL_IRQ, "CMDQ_FREE phybase: %llx, virbase: %lx, phy: %llx, vir: %lx, cnt: %d\n",
             pCmdqPriv->nCmdqPhyBase, (unsigned long)pCmdqPriv->pCmdqVirBase, pCmdqPriv->tCmdqBuf.phyBufAddr,
             (unsigned long)pCmdqPriv->tCmdqBuf.pBufVir, g_cmdBufferHead.u32ListAllocCnt - 1);
    g_cmdBufferHead.FreeMma(pCmdqPriv->nCmdqPhyBase, pCmdqPriv->pCmdqVirBase);
    g_cmdBufferHead.u32ListAllocCnt--;
}

static s32 _DRV_CMDQ_CalcuTimeoutVlaue(u32 nTimens, u32 *pTimeBase, u32 *pTimeCount)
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
    nTotalNs = g_tCmdqDbgParam.u32McuClk * (nTimens / 1000) + (g_tCmdqDbgParam.u32McuClk * (nTimens % 1000)) / 1000;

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
                        (CMDQ_MAX_COUNT * CMDQ_MAX_BASE) / g_tCmdqDbgParam.u32McuClk / 1000);
        }
    }

    *pTimeCount = nBestTimeCount;
    *pTimeBase = nBestTimeBase;
    return 0;
}

static s32 _DRV_CMDQ_PollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, u8 bPollEq)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(1446, CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = DRV_CMDQ_CheckBufferAvailTimeout(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    nWMask = ~write_mask;
    h32 = ((bPollEq ? CMDQ_CMD_POLLEQ : CMDQ_CMD_POLLNEQ) << 24) | (reg_addr >> 1);
    l32 = (value << 16) | nWMask;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

int DRV_CMDQ_LogGet(void)
{
    return g_tCmdqDbgParam.u32CmdqDbgLvl;
}

MS_U32 DRV_CMDQ_GetCmdqHWNumber(void)
{
    return HAL_CMDQ_IP_MAX;
}

static s32 _DRV_CMDQ_GetFreeId(s32 nCmdqId)
{
    int i;

    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("[CMDQ] ERROR ! gp_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return -1;
    }

    CamOsMutexLock(&gp_tCmdqHalMutex);
    if (nCmdqId < 0)
    {
        for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
        {
            if (!(g_cmdqFreeIdList & (1 << i)))
            {
                g_cmdqFreeIdList |= (1 << i);
                CamOsMutexUnlock(&gp_tCmdqHalMutex);
                return i;
            }
        }
    }
    else if (nCmdqId < HAL_CMDQ_IP_MAX)
    {
        if (!(g_cmdqFreeIdList & (1 << nCmdqId)))
        {
            g_cmdqFreeIdList |= (1 << nCmdqId);
            CamOsMutexUnlock(&gp_tCmdqHalMutex);
            return nCmdqId;
        }
    }
    CamOsMutexUnlock(&gp_tCmdqHalMutex);
    return -1;
}

MS_S32 DRV_CMDQ_GetFreeId(void)
{
    return _DRV_CMDQ_GetFreeId(-1);
}

MS_S32 DRV_CMDQ_GetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp)
{
    s32 i;
    s32 nGroup;

    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("[CMDQ] ERROR ! gp_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return -1;
    }
    if (bridgeIp < E_MHAL_CMDQ_MIPI_TX_CSI || bridgeIp >= E_MHAL_CMDQ_BRIDGE_IP_MAX)
    {
        return -1;
    }
    nGroup = HAL_CMDQ_PLATFORM_GetBridgeGroup(bridgeIp);
    if (nGroup <= 1 || (nGroup + 1) * HAL_CMDQ_IP_PER_GROUP > HAL_CMDQ_IP_MAX)
    {
        return -1;
    }

    CamOsMutexLock(&gp_tCmdqHalMutex);
    for (i = nGroup * HAL_CMDQ_IP_PER_GROUP; i < (nGroup + 1) * HAL_CMDQ_IP_PER_GROUP; i++)
    {
        if (!(g_cmdqFreeIdList & (1 << i)))
        {
            g_cmdqFreeIdList |= (1 << i);
            CamOsMutexUnlock(&gp_tCmdqHalMutex);
            return i;
        }
    }
    CamOsMutexUnlock(&gp_tCmdqHalMutex);
    return -1;
}

MS_S32 DRV_CMDQ_GetSpecificId(MS_S32 nCmdqId)
{
    return _DRV_CMDQ_GetFreeId(nCmdqId);
}

void DRV_CMDQ_ReleaseId(MS_S32 nCmdqId)
{
    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("[CMDQ] ERROR ! gp_tCmdqHalMutex has NOT been Inited ! In function %s \n", __FUNCTION__);
        return;
    }

    CamOsMutexLock(&gp_tCmdqHalMutex);
    if (nCmdqId >= 0 && nCmdqId < HAL_CMDQ_IP_MAX)
    {
        g_cmdqFreeIdList &= ~(1 << nCmdqId);
    }
    CamOsMutexUnlock(&gp_tCmdqHalMutex);
}

MS_S32 DRV_CMDQ_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    if (!g_cmdqBufferInitDone)
    {
        _DRV_CMDQ_InitCmdqBuffer(pCmdqMmapInfo);
        _DRV_CMDQ_Init();
        DRV_CMDQ_STAT_Init();
        CamOsMutexInit(&gp_initBufMutex);
        CamOsMutexInit(&gp_tCmdqHalMutex);
        CamOsMutexInit(&gp_initSTRMutex);
        CamOsMutexInit(&gp_initMemBufMutex);
        g_cmdqBufferInitDone = 1;
    }
    CMDQ_RIU_REG16(CMDQ_RIU_BASE, 0x103884) &= ~0x100;
    return 0;
}

MS_S32 DRV_CMDQ_DeinitCmdqMmapInfo(void)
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
            if (g_tCmdqDbgParam.astDrvCmdPriv[i].bUsed)
            {
                CamOsPrintf("%s Not all CMDQ are released %d\n", __FUNCTION__, i);
                return -1;
            }
        }
        g_cmdBufferHead.AllocMma = NULL;
        g_cmdBufferHead.FreeMma = NULL;
        CamOsMutexDestroy(&gp_initMemBufMutex);
        CamOsMutexDestroy(&gp_initSTRMutex);
        CamOsMutexDestroy(&gp_tCmdqHalMutex);
        CamOsMutexDestroy(&gp_initBufMutex);
        g_cmdqBufferInitDone = 0;
    }
    CMDQ_RIU_REG16(CMDQ_RIU_BASE, 0x103884) &= ~0x100;
    return 0;
}

static MS_S32 _DRV_CMDQ_WriteDummyRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U16 u16Value)
{
    u32 nDummyRegAddr;
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    if (pCmdqPriv->bForceRIU)
    {
        if (HAL_CMDQ_WriteDummyRegister(pCmdqPriv->u8CmdqIpId, u16Value) < 0)
        {
            CamOsPrintf("%s write dummy error\n", __FUNCTION__);
            return -1;
        }
    }
    else
    {
        nDummyRegAddr = HAL_CMDQ_GetDummyRegisterRiuAddr(pCmdqPriv->u8CmdqIpId);
        if (DRV_CMDQ_WriteCommandMask(pCmdqPriv, nDummyRegAddr, u16Value, 0xFFFF) < 0)
        {
            CamOsPrintf("%s write cmdq dummy error\n", __FUNCTION__);
            return -1;
        }
    }
    return 0;
}

static MS_U32 _DRV_CMDQ_WriteRegX32CmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiX32CmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size)
{
    MHAL_CMDQ_MultiX32CmdBufMask_t *pstCmdBuf = (MHAL_CMDQ_MultiX32CmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
        nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 2);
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
            _DRV_CMDQ_InsertOneWriteX32Command(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                                pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegValue,
                                                pstCmdBuf[u16Size - nCmdcntRemain + idx].u32Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static u32 _DRV_CMDQ_WriteCommandMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *u32MultiCmdBuf, u16 u16Size, u8 bIsX32Cmd)
{
    MHAL_CMDQ_MultiCmdBuf_t *pstCmdBuf = (MHAL_CMDQ_MultiCmdBuf_t *)u32MultiCmdBuf;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
        nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 1);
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
                _DRV_CMDQ_InsertOneWriteCommand(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                                 pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegValue, 0xFFFF);
            }
            else
            {
                _DRV_CMDQ_InsertOneWriteX32Command(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                                    pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegValue, 0);
            }
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static MS_U32 _DRV_CMDQ_WriteRegX32CmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size)
{
    return _DRV_CMDQ_WriteCommandMulti(pCmdinf, u32MultiCmdBuf, u16Size, 1);
}

static MS_U32 _DRV_CMDQ_WriteRegCmdqMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBuf_t *u32MultiCmdBuf, MS_U16 u16Size)
{
    return _DRV_CMDQ_WriteCommandMulti(pCmdinf, u32MultiCmdBuf, u16Size, 0);
}

static MS_U32 _DRV_CMDQ_WriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pstCmdBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
        nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 1);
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
            _DRV_CMDQ_InsertOneWriteCommand(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16RegValue,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static MS_U32 _DRV_CMDQ_MemWriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_MemMultiCmdBufMask_t *u32MultiCmdBufMask, MS_U16 u16Size)
{
    MHAL_CMDQ_MemMultiCmdBufMask_t *pstCmdBuf = (MHAL_CMDQ_MemMultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
        nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 1);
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
            _DRV_CMDQ_InsertOneWriteCommand(pPrivData, pstCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16RegValue,
                                             pstCmdBuf[u16Size - nCmdcntRemain + idx].u16Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

static MS_S32 _DRV_CMDQ_WriteRegX32CmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value, MS_U32 u32WriteMask)
{
    u32 nCmdcnt;
    u32 h32;
    u32 nWMask;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
    nCmdcnt = DRV_CMDQ_CheckBufferAvailTimeout(pPrivData, 2);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        DRV_CMDQ_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = (CMDQ_CMD_X32MASK << 24) | (u32RegAddr >> 1);
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, nWMask);
    h32 = (CMDQ_CMD_X32DATA << 24) | (u32RegAddr >> 1);
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, u32Value);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_WriteRegX32Cmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value)
{
    u32 nCmdcnt;
    u32 h32;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
    nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        DRV_CMDQ_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = (CMDQ_CMD_X32DATA << 24) | (u32RegAddr >> 1);
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, u32Value);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_AddWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MHAL_CMDQ_EventId_e eEvent)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    s32 nEvent;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
    nCmdcnt = DRV_CMDQ_CheckBufferAvailTimeout(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }

    CamOsMutexLock(&gp_tCmdqDyTrigEvtMutex);
    nEvent = HAL_CMDQ_GetPhyTrigEvnt(pPrivData->u8CmdqIpId, eEvent);
    CamOsMutexUnlock(&gp_tCmdqDyTrigEvtMutex);
    if (nEvent < 0)
    {
        CamOsPrintf("%s cmdq event isn't support (0x%x)\n", __FUNCTION__, eEvent);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = CMDQ_CMD_WAIT << 24;
    l32 = (u16)~nEvent;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_WriteRegCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value)
{
    HAL_CMDQ_MISC_InterfacePriv_t *ptCmdMemScriptPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!ptCmdMemScriptPriv)
    {
        CamOsPrintf("Invalid parameter of ptCmdMemScriptPriv\n");
        return -1;
    }
    if (DRV_CMDQ_WriteCommandMask(ptCmdMemScriptPriv, u32RegAddr, u16Value, 0xFFFF) < 0)
    {
        return -1;
    }
    return 0;
}

static MS_S32 _DRV_CMDQ_WriteRegCmdqMask(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
    nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        DRV_CMDQ_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = (CMDQ_CMD_WRITE << 24) | (u32RegAddr >> 1);
    l32 = (u16Value << 16) | nWMask;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_PollRegBitsByTime(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq, MS_U32 u32TimeNs)
{
    u32 nTimeBase;
    u32 nTimeCount;
    u32 nRegValue;
    u32 nSetPollTimeValue;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(4061, CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    _DRV_CMDQ_CalcuTimeoutVlaue(u32TimeNs, &nTimeBase, &nTimeCount);
    nRegValue = nTimeCount & 0xFFFF;
    DRV_CMDQ_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x50, nRegValue, 0xFFFF);
    nSetPollTimeValue = ((nTimeCount >> 16) & 0xF) | ((nTimeBase << 8) & 0xFFFF);
    DRV_CMDQ_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x52, nSetPollTimeValue,
                               0xFFFF);
    if (_DRV_CMDQ_PollEqCommandMask(pPrivData, u32RegAddr, u16Value, u16WriteMask, bPollEq))
    {
        return -1;
    }
    nRegValue = g_timeOutVal[pPrivData->u8CmdqIpId] & 0xFFFF;
    DRV_CMDQ_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x50, nRegValue, 0xFFFF);
    nSetPollTimeValue = ((g_timeOutVal[pPrivData->u8CmdqIpId] >> 16) & 0xF) | ((g_timeOutVal[pPrivData->u8CmdqIpId] >> 24) << 8);
    DRV_CMDQ_WriteCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x52, nSetPollTimeValue,
                               0xFFFF);
    return 0;
}

static MS_S32 _DRV_CMDQ_CmdDelay(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 uTimeNs)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;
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
        CMDQ_DBG(3911, CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }

    _DRV_CMDQ_CalcuTimeoutVlaue(uTimeNs, &nTimeBase, &nTimeCount);
    CMDQ_DBG(3919, CMDQ_DBG_LVL_IRQ, "[CMDQ]delay cmd%d (%u)ns (%u-%u)\n", pPrivData->u8CmdqIpId, uTimeNs, nTimeBase,
             nTimeCount);
    backupISRMask = HAL_CMDQ_GetIsrMsk(pPrivData->u8CmdqIpId);
    _DRV_CMDQ_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x8E, 0xFFFF);
    _DRV_CMDQ_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x50, nTimeCount & 0xFFFF);
    nRegValue = g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x52;
    nSetJumpTimeValue = ((nTimeBase << 8) & 0xFFFF) | ((nTimeCount >> 16) & 0xF) | 0x80;
    _DRV_CMDQ_WriteCommand(pPrivData, nRegValue, nSetJumpTimeValue);
    _DRV_CMDQ_PollEqCommandMask(pPrivData, nRegValue, nSetJumpTimeValue, 0xFFFF, 1);
    _DRV_CMDQ_PollEqCommandMask(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x02, 0xFFFF, 0xFFFF, 1);
    _DRV_CMDQ_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x50,
                           g_timeOutVal[pPrivData->u8CmdqIpId] & 0xFFFF);
    _DRV_CMDQ_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x52,
                           g_timeOutVal[pPrivData->u8CmdqIpId] >> 16);
    _DRV_CMDQ_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x90, 0x100);
    _DRV_CMDQ_WriteCommand(pPrivData, g_cmdqPollTimeReg[pPrivData->u8CmdqIpId].nCmdqCtlReg | 0x8E, backupISRMask);
    return 0;
}

static MS_S32 _DRV_CMDQ_AbortBuffer(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(3693, CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufFireWriteHw << 4;
    if (pPrivData->tCmdqInfo.pBufWrite == 0)
    {
        pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqInfo.pBufStart;
    }
    pPrivData->tCmdqInfo.nCurCmdCount = 0;
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static MS_S32 _DRV_CMDQ_IsCmdqEmptyIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL *bIdleVal)
{
    u32 nIdle;
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        *bIdleVal = 0;
        return -1;
    }
    if (pCmdqPriv->bForceRIU)
    {
        CMDQ_DBG(3527, CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        *bIdleVal = 1;
        return 0;
    }
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    nIdle = HAL_CMDQ_ReadIdleDone(pCmdqPriv->u8CmdqIpId);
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

static MS_S32 _DRV_CMDQ_KickOffCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdinf)
{
    ss_miu_addr_t pBufWrite;
    u32 nCmdqCount;
    u32 nIrqStatus;
    u32 nCmdcnt;
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    if (pCmdqPriv->bForceRIU)
    {
        CMDQ_DBG(3405, CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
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
                    pCmdqPriv->u8CmdqIpId, pBufWrite, pCmdqPriv->tCmdqInfo.pBufEnd,
                    pCmdqPriv->tCmdqInfo.pBufReadHw << 4, pCmdqPriv->tCmdqInfo.pBufStart);
        pBufWrite = pCmdqPriv->tCmdqInfo.pBufEnd;
        CamOsCallStack();
    }

    if (pBufWrite & 0xF)
    {
        nCmdcnt = DRV_CMDQ_GetAvailCmdqNumber(pCmdqPriv);
        if (nCmdcnt == 0)
        {
            CamOsPrintf("%s no more cmdq(%d)\n", __FUNCTION__, nCmdcnt);
            CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
            return -1;
        }
        DRV_CMDQ_InsertOneCommand(pCmdqPriv, CMDQ_CMD_NULL << 24, 0xFFFF);
        pBufWrite = pCmdqPriv->tCmdqInfo.pBufWrite;
    }

    if (HAL_CMDQ_ReadFinalIrqStatus(pCmdqPriv->u8CmdqIpId) & CMDQ_IRQ_ERR_MASK)
    {
        nIrqStatus = HAL_CMDQ_ReadFinalIrqStatus(pCmdqPriv->u8CmdqIpId);
        if (nIrqStatus & CMDQ_IRQ_ERR_MASK)
        {
            CamOsPrintf("%s cmdq(%d) error (0x%08x)\n", __FUNCTION__, pCmdqPriv->u8CmdqIpId, nIrqStatus);
            DRV_CMDQ_DumpIrqErr(pCmdqPriv->u8CmdqIpId, nIrqStatus);
            CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
            return -1;
        }
    }

    pCmdqPriv->tCmdqInfo.pBufLastFireWriteHw = pCmdqPriv->tCmdqInfo.pBufFireWriteHw;
    pCmdqPriv->tCmdqInfo.pBufFireWriteHw = pBufWrite >> 4;
    nCmdqCount = pCmdqPriv->tCmdqInfo.nCurCmdCount;
    if (nCmdqCount > g_tCmdqDbgParam.au32PeakCmdNum[pCmdqPriv->u8CmdqIpId])
    {
        g_tCmdqDbgParam.au32PeakCmdNum[pCmdqPriv->u8CmdqIpId] = nCmdqCount;
    }
    DRV_CMDQ_STAT_KickInfoPut(pCmdqPriv->u8CmdqIpId, pBufWrite, nCmdqCount);
    pCmdqPriv->tCmdqInfo.nCurCmdCount = 0;
    pCmdqPriv->bFirstFireDone = 1;
    CamOsMiuPipeFlush();
    HAL_CMDQ_WritePointer(pCmdqPriv->u8CmdqIpId, pCmdqPriv->tCmdqInfo.pBufFireWriteHw);
    HAL_CMDQ_Start(pCmdqPriv->u8CmdqIpId);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
    return nCmdqCount;
}

static MS_S32 _DRV_CMDQ_PollRegBits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MS_BOOL bPollEq)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }
    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(3218, CMDQ_DBG_LVL_IRQ, "%s force mode", __FUNCTION__);
        return 0;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    nWMask = ~u16WriteMask;
    h32 = ((bPollEq ? CMDQ_CMD_POLLEQ : CMDQ_CMD_POLLNEQ) << 24) | (u32RegAddr >> 1);
    l32 = (u16Value << 16) | nWMask;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

MHAL_CMDQ_CmdqInterface_t *DRV_CMDQ_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp,
                                                       MS_BOOL bForceRIU)
{
    int i;
    int nDoOkInit;
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv;

    CamOsMutexLock(&gp_initBufMutex);
    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&gp_initBufMutex);
        return NULL;
    }

    if (nCmdqId < 0 || nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __FUNCTION__, nCmdqId);
        CamOsMutexUnlock(&gp_initBufMutex);
        return NULL;
    }

    nDoOkInit = 1;
    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.astDrvCmdPriv[i].bUsed)
        {
            nDoOkInit = 0;
            break;
        }
    }

    if (!g_cmdqOps[nCmdqId].pCtx)
    {
        pCmdqPriv = _DRV_CMDQ_InitPrivData(nCmdqId, 0);
        if (!pCmdqPriv)
        {
            CamOsPrintf("%s (%d) _DRV_CMDQ_InitPrivData FAIL\n", __FUNCTION__, nCmdqId);
            CamOsMutexUnlock(&gp_initBufMutex);
            return NULL;
        }

        pCmdqPriv->bForceRIU = bForceRIU;

        if (!pCmdqBufDesp->u32CmdqBufSize || !pCmdqBufDesp->u32CmdqBufSizeAlign)
        {
            CamOsPrintf("CMDQID(%d) buf sz(%d),alignSz(%d) err\n", nCmdqId, pCmdqBufDesp->u32CmdqBufSize,
                        pCmdqBufDesp->u32CmdqBufSizeAlign);
            _DRV_CMDQ_DeInitPrivData(pCmdqPriv);
            CamOsMutexUnlock(&gp_initBufMutex);
            return NULL;
        }

        if (DRV_CMDQ_ServiceAllocBuf(pCmdqPriv, pCmdqBufDesp) < 0)
        {
            CamOsPrintf("%s CmdqServiceAllocBuf fail(%d)\n", __FUNCTION__, nCmdqId);
            _DRV_CMDQ_DeInitPrivData(pCmdqPriv);
            CamOsMutexUnlock(&gp_initBufMutex);
            return NULL;
        }

        _DRV_CMDQ_SetBufInfo(pCmdqPriv);
        if (nDoOkInit)
        {
            CamOsMutexInit(&gp_tCmdqDyTrigEvtMutex);
        }
        g_cmdqOps[nCmdqId].pCtx = pCmdqPriv;
        g_cmdqOps[nCmdqId].eCmdqType = E_MHAL_CMDQ_TYPE_ASIC;
        CamOsMutexUnlock(&gp_initBufMutex);
        return &g_cmdqOps[nCmdqId];
    }
    CamOsPrintf("%s double allocate(%d)\n", __FUNCTION__, nCmdqId);
    CamOsMutexUnlock(&gp_initBufMutex);
    return NULL;
}

MHAL_CMDQ_CmdqInterface_t *DRV_CMDQ_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU)
{
    int i;
    int nDoOkInit;
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv;

    if (!g_cmdqBufferInitDone)
    {
        CamOsPrintf("%s No Init CMDQ MMap (%d)\n", __FUNCTION__, nCmdqId);
        return NULL;
    }
    if (nCmdqId < 0 || nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s priv data error, CMD%d not support\n", __FUNCTION__, nCmdqId);
        return NULL;
    }

    CamOsMutexLock(&gp_initBufMutex);
    nDoOkInit = 1;
    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.astDrvCmdPriv[i].bUsed)
        {
            nDoOkInit = 0;
            break;
        }
    }

    if (!g_cmdqOps[nCmdqId].pCtx)
    {
        pCmdqPriv = _DRV_CMDQ_InitPrivData(nCmdqId, 1);
        if (!pCmdqPriv)
        {
            CamOsPrintf("%s (%d) MDrvCmdqInit FAIL\n", __FUNCTION__, nCmdqId);
            CamOsMutexUnlock(&gp_initBufMutex);
            return NULL;
        }

        if (nDoOkInit)
        {
            CamOsMutexInit(&gp_tCmdqDyTrigEvtMutex);
        }
        g_cmdqOps[nCmdqId].pCtx = pCmdqPriv;
        g_cmdqOps[nCmdqId].eCmdqType = E_MHAL_CMDQ_TYPE_ASIC;
        CamOsMutexUnlock(&gp_initBufMutex);
        return &g_cmdqOps[nCmdqId];
    }
    CamOsPrintf("%s double allocate(%d)\n", __FUNCTION__, nCmdqId);
    CamOsMutexUnlock(&gp_initBufMutex);
    return NULL;
}

void DRV_CMDQ_LockBuf(MS_BOOL bLock)
{
    if (bLock)
    {
        CamOsMutexLock(&gp_initBufMutex);
    }
    else
    {
        CamOsMutexUnlock(&gp_initBufMutex);
    }
}

void DRV_CMDQ_ReleaseSysCmdqService(MS_S32 nCmdqId)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv;
    int i;

    if (nCmdqId < 0 || nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s priv data error(%d)\n", __FUNCTION__, nCmdqId);
        return;
    }

    CamOsMutexLock(&gp_initBufMutex);
    pCmdqPriv = &g_tCmdqDbgParam.astDrvCmdPriv[nCmdqId];
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    CamOsMutexLock(&gp_tCmdqDyTrigEvtMutex);
    if (HAL_CMDQ_ReleaseTrigBus(pCmdqPriv->u8CmdqIpId))
    {
        CamOsPrintf("%s ReleaseTrigBus fail ! nCmdqId=%d\n", __FUNCTION__, pCmdqPriv->u8CmdqIpId);
        CamOsMutexUnlock(&gp_tCmdqDyTrigEvtMutex);
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        CamOsMutexUnlock(&gp_initBufMutex);
        return;
    }
    CamOsMutexUnlock(&gp_tCmdqDyTrigEvtMutex);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);

    _DRV_CMDQ_DeInitPrivData(pCmdqPriv);
    _DRV_CMDQ_ServiceReleaseBuf(pCmdqPriv);

    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.astDrvCmdPriv[i].bUsed)
        {
            break;
        }
    }
    if (i == HAL_CMDQ_IP_MAX)
    {
        CamOsMutexDestroy(&gp_tCmdqDyTrigEvtMutex);
    }
    g_cmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&gp_initBufMutex);
}

MHAL_CMDQ_CmdqInterface_t *DRV_CMDQ_CreateMemoryScriptCmdq(MHAL_CMDQ_BufDescript_t *pCmdqBufDesp)
{
    u32 i;
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv;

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

    CamOsMutexLock(&gp_initMemBufMutex);
    for (i = 0; i < CMDQ_MEMSCRIPT_MAX; i++)
    {
        if (!g_cmdqMemScriptCtx[i].bUsed)
        {
            CamOsMemset(&g_cmdqMemScriptCtx[i], 0, sizeof(HAL_CMDQ_MISC_MemScriptCtx_t));
            g_cmdqMemScriptCtx[i].bUsed = 1;
            g_cmdqMemScriptCtx[i].stCmdqInterface.pCtx = NULL;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_CMDQ_MemCmdqAbortBuf = _DRV_CMDQ_MemAbortBuf;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_CMDQ_GetMemCmdqUsedSize = _DRV_CMDQ_GetMemUsedSize;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_MemCMDQ_WriteRegCmdqMaskMulti = _DRV_CMDQ_MemWriteRegCmdqMaskMulti;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_CMDQ_WriteRegCmdq = _DRV_CMDQ_WriteRegCmdq;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_CMDQ_WriteRegCmdqMaskMulti = _DRV_CMDQ_WriteRegCmdqMaskMulti;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_CMDQ_WriteRegX32Cmdq = _DRV_CMDQ_WriteRegX32Cmdq;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_CMDQ_WriteRegX32CmdqMask = _DRV_CMDQ_WriteRegX32CmdqMask;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_CMDQ_WriteRegX32CmdqMulti = _DRV_CMDQ_WriteRegX32CmdqMulti;
            g_cmdqMemScriptCtx[i].stCmdqInterface.MHAL_CMDQ_WriteRegX32CmdqMaskMulti = _DRV_CMDQ_WriteRegX32CmdqMaskMulti;
            break;
        }
    }
    if (i == CMDQ_MEMSCRIPT_MAX)
    {
        CamOsPrintf("%s Not enough memscript CMDQ interface!\n", __FUNCTION__);
        CamOsMutexUnlock(&gp_initMemBufMutex);
        return NULL;
    }

    pCmdqPriv = &g_cmdqMemScriptPriv[i];
    if (pCmdqPriv->bUsed)
    {
        CamOsPrintf("%s private data have allocated(%d)\n", __FUNCTION__, i);
        g_cmdqMemScriptCtx[i].bUsed = 0;
        CamOsMutexUnlock(&gp_initMemBufMutex);
        return NULL;
    }

    if (DRV_CMDQ_ServiceAllocBuf(pCmdqPriv, pCmdqBufDesp) < 0)
    {
        CamOsPrintf("%s MEMCmdqServiceAllocBuf fail!\n", __FUNCTION__);
        g_cmdqMemScriptCtx[i].bUsed = 0;
        CamOsMutexUnlock(&gp_initMemBufMutex);
        return NULL;
    }

    pCmdqPriv->bUsed = 1;
    CamOsMutexInit(&pCmdqPriv->tCmdqMutex);
    pCmdqPriv->nCmdMode = CMDQ_RING_BUFFER_MODE;
    pCmdqPriv->bBufSource = 0;
    pCmdqPriv->tCmdqInfo.pBufStart = pCmdqPriv->tCmdqBuf.phyBufAddr;
    pCmdqPriv->tCmdqInfo.pBufEnd = pCmdqPriv->tCmdqBuf.phyBufAddr - 0x10 + pCmdqPriv->tCmdqBuf.nBufSize;
    pCmdqPriv->tCmdqInfo.pBufWrite = pCmdqPriv->tCmdqBuf.phyBufAddr;
    pCmdqPriv->tCmdqInfo.pBufFireWriteHw = 0;
    pCmdqPriv->tCmdqInfo.pBufReadHw = 0;
    pCmdqPriv->tCmdqInfo.bIncreaseCount = 1;
    pCmdqPriv->tCmdqInfo.nTotalCmdCount = (pCmdqPriv->tCmdqInfo.pBufEnd - pCmdqPriv->tCmdqInfo.pBufStart + 0x10) >> 3;

    g_cmdqMemScriptCtx[i].stCmdqInterface.pCtx = pCmdqPriv;
    g_cmdqMemScriptCtx[i].stCmdqInterface.eCmdqType = E_MHAL_CMDQ_TYPE_MEMSCRIPT;
    CamOsMutexUnlock(&gp_initMemBufMutex);
    return &g_cmdqMemScriptCtx[i].stCmdqInterface;
}

MS_S32 DRV_CMDQ_DestoryMemoryScriptCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf)
{
    int i;
    HAL_CMDQ_MISC_InterfacePriv_t *ptCmdMemScriptPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdqMemScriptInf->pCtx;

    if (!ptCmdMemScriptPriv)
    {
        CamOsPrintf("[%s] NULL ptCmdMemScriptPriv", __FUNCTION__);
        return -1;
    }
    if (ptCmdMemScriptPriv->bBufSource)
    {
        CamOsPrintf("[%s] Must be destory dup memory cmdq first.\n", __FUNCTION__);
        return -1;
    }

    CamOsMutexLock(&gp_initMemBufMutex);
    for (i = 0; i < CMDQ_MEMSCRIPT_MAX; i++)
    {
        if (g_cmdqMemScriptCtx[i].stCmdqInterface.pCtx == ptCmdMemScriptPriv)
        {
            _DRV_CMDQ_ServiceReleaseBuf(ptCmdMemScriptPriv);
            if (ptCmdMemScriptPriv->bUsed == 1)
            {
                CamOsMutexDestroy(&ptCmdMemScriptPriv->tCmdqMutex);
                ptCmdMemScriptPriv->bUsed = 0;
            }
            if (ptCmdMemScriptPriv->bBufSource)
            {
                CamOsMemset(&g_cmdqMemScriptCtx[i].stCmdqInterface, 0, sizeof(MHAL_CMDQ_CmdqInterface_t));
            }
            CamOsMemset(ptCmdMemScriptPriv, 0, sizeof(HAL_CMDQ_MISC_InterfacePriv_t));
            CamOsMemset(&g_cmdqMemScriptCtx[i], 0, sizeof(HAL_CMDQ_MISC_MemScriptCtx_t));
            CamOsMemset(&g_cmdqMemScriptPriv[i], 0, sizeof(HAL_CMDQ_MISC_InterfacePriv_t));
            CamOsMutexUnlock(&gp_initMemBufMutex);
            return 0;
        }
    }
    CamOsMutexUnlock(&gp_initMemBufMutex);
    CamOsPrintf("%s Not found memscript CMDQ interface!\n", __FUNCTION__);
    return -1;
}

MS_S32 DRV_CMDQ_GetMemCmdqBufAddr(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf, ss_miu_addr_t *pStartAddr)
{
    HAL_CMDQ_MISC_InterfacePriv_t *ptCmdMemScriptPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdqMemScriptInf->pCtx;

    if (!ptCmdMemScriptPriv)
    {
        CamOsPrintf("Invalid parameter of ptCmdMemScriptPriv\n");
        return -1;
    }
    *pStartAddr = ptCmdMemScriptPriv->tCmdqBuf.phyBufAddr;
    return 0;
}

void DRV_CMDQ_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv;
    int i;

    if (nCmdqId < 0 || nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s priv data error(%d)\n", __FUNCTION__, nCmdqId);
        return;
    }

    CamOsMutexLock(&gp_initBufMutex);
    pCmdqPriv = &g_tCmdqDbgParam.astDrvCmdPriv[nCmdqId];
    CamOsMutexLock(&pCmdqPriv->tCmdqMutex);
    CamOsMutexLock(&gp_tCmdqDyTrigEvtMutex);
    if (HAL_CMDQ_ReleaseTrigBus(pCmdqPriv->u8CmdqIpId))
    {
        CamOsPrintf("%s ReleaseTrigBus fail ! nCmdqId=%d\n", __FUNCTION__, pCmdqPriv->u8CmdqIpId);
        CamOsMutexUnlock(&gp_tCmdqDyTrigEvtMutex);
        CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);
        CamOsMutexUnlock(&gp_initBufMutex);
        return;
    }
    CamOsMutexUnlock(&gp_tCmdqDyTrigEvtMutex);
    CamOsMutexUnlock(&pCmdqPriv->tCmdqMutex);

    _DRV_CMDQ_DeInitPrivData(pCmdqPriv);

    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        if (g_tCmdqDbgParam.astDrvCmdPriv[i].bUsed)
        {
            break;
        }
    }
    if (i == HAL_CMDQ_IP_MAX)
    {
        CamOsMutexDestroy(&gp_tCmdqDyTrigEvtMutex);
    }
    g_cmdqOps[nCmdqId].pCtx = NULL;
    CamOsPrintf("[CMDQ]Release CMDQ(%d) service\n", nCmdqId);
    CamOsMutexUnlock(&gp_initBufMutex);
}

MS_S32 DRV_CMDQ_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *pBufVir, ss_miu_addr_t nBufMiu,
                                  MS_U32 u32CmdNum, MS_S32 nSlaveCmdqId)
{
    u8 *pVirBufwrite;
    u8 fillNullNum;
    ss_miu_addr_t bufMiuSlave;
    MI_VIRT bufVirSlave;
    u32 regBaseSlave;
    u32 regH16Slave;
    u32 regL16Slave;
    ss_miu_addr_t nStartAddrSlave;
    ss_miu_addr_t nEndaddrSlave;
    u32 nBufSizeSlave;
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;
    u32 u32TmpLen;
    MI_VIRT ulTmpAddrStart;
    u32 u32DataTranLen;
    MI_VIRT ulCacheAddrStart;
    MI_VIRT ulCacheAddrStop;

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

    regBaseSlave = HAL_CMDQ_GetCmdqRiuAddr(nSlaveCmdqId);
    HAL_CMDQ_Reset(nSlaveCmdqId);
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
    bufVirSlave = (MI_VIRT)pBufVir;
    nStartAddrSlave = bufMiuSlave;
    nEndaddrSlave = bufMiuSlave + nBufSizeSlave;

    regL16Slave = (nStartAddrSlave >> 4) & 0xFFFF;
    regH16Slave = nStartAddrSlave >> 20;
    DRV_CMDQ_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x08, regL16Slave, 0xFFFF);
    DRV_CMDQ_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x0A, regH16Slave, 0xFFFF);
    regL16Slave = (nEndaddrSlave >> 4) & 0xFFFF;
    regH16Slave = nEndaddrSlave >> 20;
    DRV_CMDQ_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x0C, regL16Slave, 0xFFFF);
    DRV_CMDQ_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x0E, regH16Slave, 0xFFFF);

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

    DRV_CMDQ_WriteCommandMask(pCmdqPriv, regBaseSlave + 0x06, 0x0002, 0x0002);
    return 0;
}

MS_S32 DRV_CMDQ_HostAddWaitSlaveIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_S32 nSlaveCmdqId)
{
    u32 regBaseSlave;
    u32 regH16Slave = 0x0800;
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv)
    {
        CamOsPrintf("Invalid parameter of pCmdqPriv\n");
        return -1;
    }

    regBaseSlave = HAL_CMDQ_GetCmdqRiuAddr(nSlaveCmdqId);
    _DRV_CMDQ_PollEqCommandMask(pCmdqPriv, regBaseSlave + 0x8A, regH16Slave, regH16Slave, 1);
    return 0;
}

MHAL_CMDQ_EarlyRunStatus_e DRV_CMDQ_GetEarlyRunStatus(MS_S32 nCmdqId)
{
    if (g_cmdqEarlyRunId & (1 << nCmdqId))
    {
        if (!HAL_CMDQ_ReadIdleDone(nCmdqId))
        {
            return E_CMDQ_EARLYRUN_BUSY;
        }
    }
    return E_CMDQ_EARLYRUN_DONE;
}

MS_S32 DRV_CMDQ_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    u32 nStartAddr;
    u32 nEndaddr;
    u16 u16Bank;
    u8 u8addr;
    u32 u1;
    u32 u2;
    u32 u3;
    u8 *pVirBufwrite;
    u8 i;
    ss_miu_addr_t u32CmdqBufPhyAddr = pCmdqMmapInfo->nCmdqMmapMiuAddr;
    void *pCmdqBufVirAddr = pCmdqMmapInfo->pCmdqMmapVirAddr;
    unsigned long u32CmdqBufSize = pCmdqMmapInfo->u32CmdqMmapSize;

    if (nCmdqId < 0 || nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMD%d not support\n", __FUNCTION__, nCmdqId);
        return -1;
    }
    if (u32CmdqBufSize & 0xF)
    {
        CamOsPrintf("\033[35mCMDQ Buffer Size not Align!!\033[m\n");
        return -1;
    }

    if (!g_bEarlyInited)
    {
        for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
        {
            HAL_CMDQ_PLATFORM_SetBank(i, CMDQ_RIU_BASE);
        }
        HAL_CMDQ_SetEngineNumber(HAL_CMDQ_IP_MAX);
        g_bEarlyInited = 1;
    }

    g_tCmdqDbgParam.u32McuClk = DrvCmdqGetClk(nCmdqId);
    if (g_tCmdqDbgParam.u32McuClk == -1)
    {
        CamOsPrintf("%s get mcu clk error from DTS(%d)\n", __FUNCTION__, nCmdqId);
        g_tCmdqDbgParam.u32McuClk = CMDQ_DEFAULT_MCU_CLK;
    }

    HAL_CMDQ_Enable(nCmdqId);
    _DRV_CMDQ_DbgPause(nCmdqId);
    _DRV_CMDQ_DbgContinue(nCmdqId);
    if (!HAL_CMDQ_SetMode(nCmdqId, CMDQ_DIRECT_MODE))
    {
        CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
        return -1;
    }

    pVirBufwrite = (u8 *)pCmdqBufVirAddr + u32CmdqBufSize - 0x10;
    u16Bank = HAL_CMDQ_GetCmdqRiuAddr(nCmdqId) >> 8;
    u8addr = 0x78;
    u1 = (((u32)u16Bank << 7) | u8addr) & 0xFF;
    u2 = (((u32)u16Bank << 7) | u8addr) >> 8;
    u3 = (((u32)u16Bank << 7) | u8addr) >> 16;
    pVirBufwrite[0] = 0x00;
    pVirBufwrite[1] = 0x00;
    pVirBufwrite[2] = CMDQ_EARLY_RUN_DONE & 0xFF;
    pVirBufwrite[3] = CMDQ_EARLY_RUN_DONE >> 8;
    pVirBufwrite[4] = u1;
    pVirBufwrite[5] = u2;
    pVirBufwrite[6] = u3;
    pVirBufwrite[7] = CMDQ_CMD_WRITE;

    nStartAddr = u32CmdqBufPhyAddr >> 4;
    nEndaddr = (u32CmdqBufPhyAddr + u32CmdqBufSize) >> 4;
    DRV_CMDQ_SetBuffer(nCmdqId, nStartAddr, nEndaddr);
    g_cmdqEarlyRunId |= (1 << nCmdqId);
    CamOsMemFlush(pCmdqBufVirAddr, ((u32CmdqBufSize + CamOsGetCacheLineSize() - 1) / CamOsGetCacheLineSize())
                                       * CamOsGetCacheLineSize());
    HAL_CMDQ_Start(nCmdqId);
    return 0;
}

MS_S32 DRV_CMDQ_DirectModeEarlyRunStop(MS_S32 nCmdqId)
{
    u8 i;

    if (nCmdqId < 0 || nCmdqId >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMD%d not support\n", __FUNCTION__, nCmdqId);
        return -1;
    }

    if (!g_bEarlyInited)
    {
        for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
        {
            HAL_CMDQ_PLATFORM_SetBank(i, CMDQ_RIU_BASE);
        }
        HAL_CMDQ_SetEngineNumber(HAL_CMDQ_IP_MAX);
        g_bEarlyInited = 1;
    }

    _DRV_CMDQ_DbgPause(nCmdqId);
    _DRV_CMDQ_DbgContinue(nCmdqId);
    g_cmdqEarlyRunId &= ~(1 << nCmdqId);
    return 0;
}

static MS_S32 _DRV_CMDQ_CheckBufAvailable(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32CmdqNum)
{
    return DRV_CMDQ_CheckBufferAvailTimeout(pCmdinf->pCtx, u32CmdqNum);
}

u32 DRV_CMDQ_MemWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size)
{
    MHAL_CMDQ_MemMultiCmdBufMask_t *u32MultiCmdBuf = (MHAL_CMDQ_MemMultiCmdBufMask_t *)u32MultiCmdBufMask;
    u32 idx;
    u32 nCmdcnt;
    u32 nCmdcntRemain;
    u32 nCmdcntThis;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;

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
            CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32MultiCmdBuf[idx].u32RegAddr) =
                (CMDQ_RIU_REG16(pPrivData->nCmdqRiuBase, u32MultiCmdBuf[idx].u32RegAddr) & ~u32MultiCmdBuf[idx].u16Mask)
                | (u32MultiCmdBuf[idx].u16Mask & u32MultiCmdBuf[idx].u16RegValue);
        }
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return 0;
    }

    nCmdcntRemain = u16Size;
    do
    {
        nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 1);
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
            _DRV_CMDQ_InsertOneWriteCommand(pPrivData, u32MultiCmdBuf[u16Size - nCmdcntRemain + idx].u32RegAddr,
                                             u32MultiCmdBuf[u16Size - nCmdcntRemain + idx].u16RegValue,
                                             u32MultiCmdBuf[u16Size - nCmdcntRemain + idx].u16Mask);
        }
        nCmdcntRemain -= idx;
    } while (nCmdcntRemain);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return u16Size;
}

s32 DRV_CMDQ_SetTimeoutByPriv(void *pPriv, u32 nTimeNs)
{
    u32 nTimeBase;
    u32 nTimeCount;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pPriv;

    if (!pPrivData)
    {
        CamOsPrintf("%s priv is NULL\n", __FUNCTION__);
        return -1;
    }
    if (nTimeNs > CMDQ_MAX_TIMEOUT_NS)
    {
        CamOsPrintf("%s cmdq:%d set timeout %lu is invalid ! max is 2475000000 !\n", __FUNCTION__, pPrivData->u8CmdqIpId,
                    (unsigned long)nTimeNs);
        return -1;
    }

    _DRV_CMDQ_CalcuTimeoutVlaue(nTimeNs, &nTimeBase, &nTimeCount);
    g_timeOutVal[pPrivData->u8CmdqIpId] = (nTimeBase << 24) | (nTimeCount & 0xFFFFF);
    CMDQ_DBG(4010, CMDQ_DBG_LVL_IRQ, "[CMDQ]Set timeout %d (%u)ns (%u-%u)\n", pPrivData->u8CmdqIpId, nTimeNs, nTimeBase,
             nTimeCount);
    HAL_CMDQ_SetTimeout(pPrivData->u8CmdqIpId, nTimeBase, nTimeCount);
    return 0;
}

static MS_S32 _DRV_CMDQ_SetTimeout(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32TimeNs)
{
    return DRV_CMDQ_SetTimeoutByPriv(pCmdinf->pCtx, u32TimeNs);
}

MS_S32 DRV_CMDQ_EnableRunCmdInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pPrivData)
    {
        CamOsPrintf("Invalid parameter of pPrivData\n");
        return -1;
    }
    if (HAL_CMDQ_EnableRunCmdInt(pPrivData->u8CmdqIpId, bEnable))
    {
        return -1;
    }
    pPrivData->u16CmdqBackIrqMask = HAL_CMDQ_GetIsrMsk(pPrivData->u8CmdqIpId);
    return 0;
}

MS_S32 DRV_CMDQ_WriteRegCmdqMaskWithInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MHAL_CMDQ_RunCmdIntSel_e eIntSel)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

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
    nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 1);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __FUNCTION__, nCmdcnt);
        DRV_CMDQ_PrintfCrashCommand(pPrivData);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    h32 = (CMDQ_CMD_WRITE << 24) | ((1 << 24) << eIntSel) | (u32RegAddr >> 1);
    l32 = (u16Value << 16) | nWMask;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

MS_S32 DRV_CMDQ_SetImiMode(MS_S32 nCmdqId, MS_BOOL bEnable)
{
    if (HAL_CMDQ_SetImiMode(nCmdqId, bEnable) < 0)
    {
        return 8;
    }
    return 0;
}

MS_S32 DRV_CMDQ_Suspend(void)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData;
    MS_U32 i;
    MS_S32 nRet = 0;

    if (g_cmdqStrFlag)
    {
        CamOsPrintf("Don't repeat suspend or must be resume first !\r\n");
        return -1;
    }

    CamOsMutexLock(&gp_initSTRMutex);
    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        g_cmdqIrqMsk[i] = HAL_CMDQ_GetIsrMsk(i);
        pPrivData = &g_tCmdqDbgParam.astDrvCmdPriv[i];
        if (!pPrivData->bUsed)
        {
            continue;
        }
        g_cmdqDummy[i] = HAL_CMDQ_ReadDummyRegister(i);
        if (pPrivData->u8CmdqIpId != i)
        {
            CMDQ_DBG(4439, CMDQ_DBG_LVL_CMD, "%s Unused CMDQ_%d \n", __FUNCTION__, i);
            break;
        }
        if (pPrivData->bFirstFireDone && !HAL_CMDQ_ReadIdleDone(i))
        {
            CamOsPrintf("%s Found CMDQ_%d is busy! \n", __FUNCTION__, i);
        }
    }
    g_cmdqStrFlag = 1;
    g_setEngineNumFlg = 1;
    CamOsMutexUnlock(&gp_initSTRMutex);
    return nRet;
}

MS_S32 DRV_CMDQ_Resume(void)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData;
    MS_U32 i;
    MS_S32 nRet = 0;

    if (!g_cmdqStrFlag)
    {
        CamOsPrintf("Don't repeat resume or must be suspend first !\r\n");
        return -1;
    }

    CamOsMutexLock(&gp_initSTRMutex);
    for (i = 0; i < HAL_CMDQ_IP_MAX; i++)
    {
        HAL_CMDQ_PLATFORM_SetBank(i, CMDQ_RIU_BASE);
        HAL_CMDQ_ResetSoftInterrupt(i);
        HAL_CMDQ_ClearIrqByFlag(i, CMDQ_IRQ_ERR_MASK);
        HAL_CMDQ_SetIsrMsk(i, g_cmdqIrqMsk[i]);
        if (g_setEngineNumFlg)
        {
            HAL_CMDQ_SetEngineNumber(HAL_CMDQ_IP_MAX);
            g_setEngineNumFlg = 0;
        }
        pPrivData = &g_tCmdqDbgParam.astDrvCmdPriv[i];
        if (!pPrivData->bUsed)
        {
            continue;
        }
        if (pPrivData->u8CmdqIpId != i)
        {
            CMDQ_DBG(4499, CMDQ_DBG_LVL_CMD, "%s Unused CMDQ_%d \n", __FUNCTION__, i);
            break;
        }
        HAL_CMDQ_Enable(i);
        if (!HAL_CMDQ_SetMode(pPrivData->u8CmdqIpId, pPrivData->nCmdMode))
        {
            _DRV_CMDQ_DeInitPrivData(pPrivData);
            CamOsPrintf("\033[35mCMDQ Set Mode FAIL!!\033[m\n");
            nRet = -1;
            break;
        }
        _DRV_CMDQ_SetTimerRatio(pPrivData->u8CmdqIpId, g_pollTimeOut, g_pollTimeRatio);
        HAL_CMDQ_WriteDummyRegister(pPrivData->u8CmdqIpId, g_cmdqDummy[i]);
        if (g_timeOutVal[pPrivData->u8CmdqIpId] != g_noJumpTimeout)
        {
            HAL_CMDQ_SetTimeout(pPrivData->u8CmdqIpId, g_timeOutVal[pPrivData->u8CmdqIpId] >> 24,
                                g_timeOutVal[pPrivData->u8CmdqIpId] & 0xFFFFF);
        }
        _DRV_CMDQ_SetBufInfo(pPrivData);
        _DRV_CMDQ_ResetEngineByPriv(pPrivData);
        DRV_CMDQ_STAT_Clear(i);
    }
    g_cmdqStrFlag = 0;
    CamOsMutexUnlock(&gp_initSTRMutex);
    return nRet;
}

MS_S32 DRV_CMDQ_SetPtsFrameIdx(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U8 u8FrameIdx)
{
    HAL_CMDQ_MISC_InterfacePriv_t *pCmdqPriv = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (!pCmdqPriv || pCmdinf->eCmdqType != E_MHAL_CMDQ_TYPE_ASIC)
    {
        CamOsPrintf("%s error eCmdqType=%d\n", __FUNCTION__, pCmdinf->eCmdqType);
        return -1;
    }
    _DRV_CMDQ_InsertOneWriteCommand(pCmdqPriv, HAL_CMDQ_GetFrameIdxRegisterRiuAddr(pCmdqPriv->u8CmdqIpId), u8FrameIdx,
                                     0xFF);
    return 0;
}

static MS_S32 _DRV_CMDQ_PollRegX32Bits(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U32 u32Value, MS_U32 u32WriteMask, MS_BOOL bPollEq)
{
    u32 nCmdcnt;
    u32 h32;
    u32 l32;
    u16 nWMask;
    u32 nCmdType;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;

    if (pPrivData->bForceRIU)
    {
        CMDQ_DBG(3280, CMDQ_DBG_LVL_IRQ, "%s force mode", __func__);
        return 0;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nCmdcnt = _DRV_CMDQ_CheckBufferAvail(pPrivData, 2);
    if (nCmdcnt == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, nCmdcnt);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    nCmdType = bPollEq ? CMDQ_CMD_X32POLLEQ : CMDQ_CMD_X32POLLNEQ;
    nWMask = ~u32WriteMask;
    h32 = (CMDQ_CMD_X32MASK << 24) | (u32RegAddr >> 1);
    l32 = nWMask;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    h32 = (nCmdType << 24) | (u32RegAddr >> 1);
    l32 = u32Value;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}

static void *_DRV_CMDQ_BurstWriteGetBuf(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RiuAddr, MS_U32 u32MaxRegNum)
{
    u32 nValidCmd, nReqCmdNum;
    void *pBurstBufEnd, *pBurstBufStart;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;
    HAL_CMDQ_MISC_BurstWriteDesc_t *pDesc = &pPrivData->stBurstWriteDesc;

    if (pPrivData->nCmdMode != CMDQ_RING_BUFFER_MODE)
    {
        CamOsPrintf("%s only support ringbuf mode\n", __func__);
        return NULL;
    }
    nReqCmdNum = u32MaxRegNum / 4 + 1 + (u32MaxRegNum % 4 ? 1 : 0);
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    nValidCmd = _DRV_CMDQ_CheckBufferAvail(pPrivData, nReqCmdNum);
    if (nValidCmd == 0)
    {
        CamOsPrintf("%s cmdq buffer isn't available(%d)\n", __func__, nValidCmd);
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return NULL;
    }
    pDesc->stBufInfo.pRingbufStart = pPrivData->tCmdqBuf.pBufVir + (u32)(pPrivData->tCmdqInfo.pBufStart - pPrivData->tCmdqBuf.phyBufAddr);
    pDesc->stBufInfo.pRingbufEnd = pDesc->stBufInfo.pRingbufStart + pPrivData->tCmdqBuf.nBufSize;
    pBurstBufStart = pPrivData->tCmdqBuf.pBufVir + (u32)(pPrivData->tCmdqInfo.pBufWrite - pPrivData->tCmdqBuf.phyBufAddr);
    pBurstBufEnd = pBurstBufStart + nReqCmdNum * 8;
    if (pBurstBufEnd > pDesc->stBufInfo.pRingbufEnd)
    {
        pBurstBufEnd -= pPrivData->tCmdqBuf.nBufSize;
    }
    pDesc->stBufInfo.pBurstBufStart = pBurstBufStart;
    pDesc->stBufInfo.pBurstBufEnd = pBurstBufEnd;
    pDesc->bStart = 1;
    pDesc->stBufInfo.pCurPosition = pBurstBufStart + 8;
    pDesc->u32RiuAddr = u32RiuAddr;
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return pDesc;
}

static MS_S32 _DRV_CMDQ_BurstWritePutBuf(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *handle)
{
    u32 h32, l32, u32RegNum;
    HAL_CMDQ_MISC_InterfacePriv_t *pPrivData = (HAL_CMDQ_MISC_InterfacePriv_t *)pCmdinf->pCtx;
    HAL_CMDQ_MISC_BurstWriteDesc_t *pDesc = (HAL_CMDQ_MISC_BurstWriteDesc_t *)handle;
    void *pBurstDataEnd;

    if (pDesc != &pPrivData->stBurstWriteDesc)
    {
        CamOsPrintf("handle not corect\n");
        return -1;
    }
    CamOsMutexLock(&pPrivData->tCmdqMutex);
    if (!pDesc->bStart || pDesc->stBufInfo.pCurPosition > pDesc->stBufInfo.pBurstBufEnd)
    {
        CamOsPrintf("error bstart(%d), pCur(%p) > pBurstBufEnd(%p)\n", pDesc->bStart, pDesc->stBufInfo.pCurPosition, pDesc->stBufInfo.pBurstBufEnd);
        pDesc->bStart = 0;
        CamOsMutexUnlock(&pPrivData->tCmdqMutex);
        return -1;
    }
    if (pDesc->stBufInfo.pCurPosition < pDesc->stBufInfo.pBurstBufStart)
    {
        pDesc->stBufInfo.pCurPosition += pPrivData->tCmdqBuf.nBufSize;
    }
    u32RegNum = ((u32)(pDesc->stBufInfo.pCurPosition - pDesc->stBufInfo.pBurstBufStart) - 8) / 2;
    h32 = (CMDQ_CMD_BURST << 24) | (pDesc->u32RiuAddr >> 1);
    l32 = (u32RegNum << 16) | 0xFFFF;
    DRV_CMDQ_InsertOneCommand(pPrivData, h32, l32);
    pBurstDataEnd = pDesc->stBufInfo.pBurstBufStart + (u32RegNum / 4 + 1 + (u32RegNum % 4 ? 1 : 0)) * 8;
    if (pBurstDataEnd > pDesc->stBufInfo.pRingbufEnd)
    {
        pBurstDataEnd -= pPrivData->tCmdqBuf.nBufSize;
    }
    pPrivData->tCmdqInfo.pBufWrite = pPrivData->tCmdqBuf.phyBufAddr + (pBurstDataEnd - pPrivData->tCmdqBuf.pBufVir);
    pDesc->bStart = 0;
    CamOsMutexUnlock(&pPrivData->tCmdqMutex);
    return 0;
}
