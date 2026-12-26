#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "../sys/hal_common/hal_cmdq_internal.h"
#include "../sys/mi_sys_common_param.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "mi_debug_sys_proc.h"
#include "hal_debug.h"

#define CMDQ_DUMP_ALL        DRVCMDQ_IP_MAX
#define CMDQ_DUMP_ALL_ARG    100
#define CMDQ_CMD_SIZE        8
#define CMDQ_CMD_WORDS       (CMDQ_CMD_SIZE / sizeof(u16))
#define CMDQ_FIFO_DEPTH      0x100
#define CMDQ_CMDS_PER_FETCH  2
#define CMDQ_LINE_LEN        32
#define CMDQ_IRQ_TIMEOUT     0x100
#define CMDQ_IRQ_INVALID_CMD 0x200
#define CMDQ_REG(name)       (offsetof(RegCmdqCtrl_t, name) / sizeof(Reg32_t))

enum
{
    E_CMDQ_RUNPOS_BEFORE = 0,
    E_CMDQ_RUNPOS_AFTER = 1,
    E_CMDQ_RUNPOS_TO_WRITE = 2,
    E_CMDQ_RUNPOS_MAX,
};

static u32 g_u32DumpCmdq;

static struct
{
    u32 u32Cmdq;
    u32 u32Mode;
    u32 u32CmdNum;
} g_stRunPos;

static u32 g_u32TimeoutCmdq;

static const char *const g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_MAX] = {
    "NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ", "X32_DATA", "X32_MASK", "INVALID",
};

static const u8 g_au8CmdqDumpReg[] = {
    CMDQ_REG(cmdqEnable),
    CMDQ_REG(cmdqTrigMode),
    CMDQ_REG(cmdqCmdStPtr),
    CMDQ_REG(cmdqCmdEndPtr),
    CMDQ_REG(cmdqSwWrMiWadr),
    CMDQ_REG(cmdqRdMiRadr),
    CMDQ_REG(cmdqBufRadrWadr),
    CMDQ_REG(cmdqFrom0x0fTo0x0e),
    CMDQ_REG(cmdqLengthReadMode),
    CMDQ_REG(cmdqFrom0x15To0x14),
    CMDQ_REG(cmdqFrom0x1fTo0x12),
    CMDQ_REG(cmdqMaskSetting),
    CMDQ_REG(cmdqWaitTrig),
    CMDQ_REG(cmdqForceSkip),
    CMDQ_REG(cmdqToutBaseAmount),
    CMDQ_REG(cmdqCmdModeEnable),
    CMDQ_REG(cmdqOneStepTrig),
    CMDQ_REG(cmdqCmdReplaceDat2and3),
    CMDQ_REG(cmdqEnClkMiu),
    CMDQ_REG(cmdqDebugSel),
    CMDQ_REG(cmdqDmaStateRbCmd),
    CMDQ_REG(cmdqCmdSelDecodeState),
    CMDQ_REG(cmdqRawIrqFinalIrq),
    CMDQ_REG(cmdqIrqMaskIrqForce),
    CMDQ_REG(cmdqSwTrigCapSelIrqClr),
    CMDQ_REG(cmdqPollRatioWaitTime),
    CMDQ_REG(cmdqCmdPtrVld),
    CMDQ_REG(cmdqPtsCounter),
    CMDQ_REG(cmdqHwDummy),
    CMDQ_REG(cmdqDummy),
};

static DrvCmdqDbgParam_t *_CmdqParam(void)
{
    return g_pstSysModRefDbgParam->pstCmdqDbgParam;
}

static CmdqInterfacePriv_t *_CmdqGetUsed(u32 u32Cmdq)
{
    if (u32Cmdq >= DRVCMDQ_IP_MAX || !_CmdqParam()->g_drvCmdPriv[u32Cmdq].bUsed)
    {
        return NULL;
    }
    return &_CmdqParam()->g_drvCmdPriv[u32Cmdq];
}

static u32 _CmdqReadReg(const Reg32_t *pstReg)
{
    return (pstReg->H << 16) | pstReg->L;
}

static u32 _CmdqBufDepth(const CmdqInterfacePriv_t *pstPriv)
{
    return pstPriv->tCmdqBuf.BufVir ? pstPriv->tCmdqBuf.nBufSize / CMDQ_CMD_SIZE : 0;
}

static u32 _CmdqPhyToIdx(const CmdqInterfacePriv_t *pstPriv, ss_miu_addr_t phyAddr)
{
    u32 u32Depth = _CmdqBufDepth(pstPriv);

    if (phyAddr < pstPriv->tCmdqBuf.BufPhy || phyAddr > pstPriv->tCmdqBuf.BufPhy + pstPriv->tCmdqBuf.nBufSize)
    {
        CamOsPrintf("[CMDQ_%d] address 0x%08llx is outside of the buffer\n", pstPriv->CmdqIpId, (u64)phyAddr);
        return 0;
    }
    return (u32)(phyAddr - pstPriv->tCmdqBuf.BufPhy) / CMDQ_CMD_SIZE % u32Depth;
}

static const u16 *_CmdqGetCmd(const CmdqInterfacePriv_t *pstPriv, u32 u32Idx)
{
    return (const u16 *)pstPriv->tCmdqBuf.BufVir + u32Idx % _CmdqBufDepth(pstPriv) * CMDQ_CMD_WORDS;
}

static ss_miu_addr_t _CmdqReadPointer(const CmdqInterfacePriv_t *pstPriv)
{
    return (ss_miu_addr_t)HAL_CMDQ_GetInternalApis()->hal_cmdq_ReadPointer(pstPriv->CmdqIpId) << 4;
}

static void _CmdqPrintCmd(CamProcSeqFile_t *m, const u16 *pu16Cmd)
{
    u32 u32Addr   = ((pu16Cmd[3] & 0xff) << 16) + pu16Cmd[2];
    u32 u32Bank   = u32Addr >> 7;
    u32 u32Offset = u32Addr & 0x7f;
    u32 u32Data   = (pu16Cmd[1] << 16) | pu16Cmd[0];

    switch (pu16Cmd[3] >> 8)
    {
        case 0x00:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s\x1b[m\n", g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_NULL]);
            break;
        case 0x10:
        case 0x11:
        case 0x12:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x = 0x%04x & ~(0x%04x) \x1b[m\n",
                             g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_WRITE], u32Bank, u32Offset, pu16Cmd[1], pu16Cmd[0]);
            break;
        case 0x20:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Trigger Bus 0x%04x\x1b[m\n", g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_WAIT],
                             pu16Cmd[0]);
            break;
        case 0x30:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x == 0x%04x & ~(0x%04x) \x1b[m\n",
                             g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_POLLEQ], u32Bank, u32Offset, pu16Cmd[1], pu16Cmd[0]);
            break;
        case 0xb0:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x == 0x%04x & ~(0x%04x) \x1b[m\n",
                             g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_POLLNEQ], u32Bank, u32Offset, pu16Cmd[1], pu16Cmd[0]);
            break;
        case 0x80:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x Data 0x%08x \x1b[m\n",
                             g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_X32DATA], u32Bank, u32Offset, u32Data);
            break;
        case 0x90:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x Mask 0x%08x \x1b[m\n",
                             g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_X32MASK], u32Bank, u32Offset, u32Data);
            break;
        default:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s\x1b[m\n", g_apcCmdName[E_DRVCMDQSTAT_CMDTYPE_INVALID]);
            break;
    }
}

static void _CmdqAnalyseCmds(CmdqInterfacePriv_t *pstPriv, u32 u32First, u32 u32Num)
{
    const u16 *pu16Cmd;
    u32 i;

    for (i = 0; i < u32Num; i++)
    {
        pu16Cmd = _CmdqGetCmd(pstPriv, u32First + i);
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_AnalysisCrashCommand(pstPriv, pu16Cmd[3], pu16Cmd[2], pu16Cmd[1], pu16Cmd[0], TRUE);
    }
}

static void _CmdqDumpWholeBuf(CamProcSeqFile_t *m)
{
    CmdqInterfacePriv_t *pstPriv;
    const u16 *pu16Cmd;
    u32 u32Cmdq;
    u32 i;

    for (u32Cmdq = 0; u32Cmdq < DRVCMDQ_IP_MAX; u32Cmdq++)
    {
        pstPriv = _CmdqGetUsed(u32Cmdq);
        if (!pstPriv || !_CmdqBufDepth(pstPriv))
        {
            continue;
        }
        CamProcSeqPrintf(m, "[CMDQ_%d]\x1b[35mpCmdPoint: %08lx, size: %08x \x1b[m\n", u32Cmdq, (unsigned long)pstPriv->tCmdqBuf.BufVir,
                         pstPriv->tCmdqBuf.nBufSize);
        for (i = 0; i < _CmdqBufDepth(pstPriv); i++)
        {
            pu16Cmd = _CmdqGetCmd(pstPriv, i);
            CamProcSeqPrintf(m, "[CMDQ_%d]\x1b[35mCommand[%d]: %04x, %04x, %04x, %04x \x1b[m\n", u32Cmdq, i, pu16Cmd[0], pu16Cmd[1],
                             pu16Cmd[2], pu16Cmd[3]);
        }
    }
}

static void _CmdqSelectWrite(char *pBuf, int nLen, void *pPrivData)
{
    u32 u32Cmdq;

    if (!MI_DEBUG_ReadNum(pBuf, nLen, CMDQ_DUMP_ALL_ARG, &u32Cmdq))
    {
        return;
    }
    if (u32Cmdq == CMDQ_DUMP_ALL_ARG)
    {
        g_u32DumpCmdq = CMDQ_DUMP_ALL;
    }
    else if (u32Cmdq < DRVCMDQ_IP_MAX)
    {
        g_u32DumpCmdq = u32Cmdq;
    }
    else
    {
        CamOsPrintf("[CMDQ]CMDQ num is ill(%u)\n", u32Cmdq);
    }
}

static void _CmdqDbglvlShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CamProcSeqPrintf(m, "0:disbale 1: lv1 2:lv2 4:lv3 7:all\n");
    CamProcSeqPrintf(m, "dbglvl = 0x%08x\n", _CmdqParam()->g_cmdqDbgLvl);
}

static void _CmdqDbglvlWrite(char *pBuf, int nLen, void *pPrivData)
{
    u32 u32Level;

    if (MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32Level))
    {
        _CmdqParam()->g_cmdqDbgLvl = u32Level;
    }
}

static void _CmdqContextShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;
    const Reg32_t *pstReg;
    u32 u32Cmdq;
    u32 i;

    CamProcSeqPrintf(m, "-- Total %d CMDQ HW Ver:%s---------------------------------------------\n", DRVCMDQ_IP_MAX, "V2.0");
    for (u32Cmdq = 0; u32Cmdq < DRVCMDQ_IP_MAX; u32Cmdq++)
    {
        pstPriv = _CmdqGetUsed(u32Cmdq);
        if (!pstPriv)
        {
            continue;
        }
        CamProcSeqPrintf(m, " ====================================================== CMDQ #%d ===============\n", u32Cmdq);
        CamProcSeqPrintf(m, " Mode: (%d-%d-%d)DRVID(%d)\n", pstPriv->nCmdMode, pstPriv->bForceRIU, pstPriv->bUsed, pstPriv->CmdqIpId);
        CamProcSeqPrintf(m, " Basis: miu        size         phyadr -     viradr \n");
        CamProcSeqPrintf(m, "        0x%8lx      0x%8x        0x%08llx - 0x%08lx \n", pstPriv->nCmdqRiuBase, pstPriv->tCmdqBuf.nBufSize,
                         (u64)pstPriv->tCmdqBuf.BufPhy, (unsigned long)pstPriv->tCmdqBuf.BufVir);
        CamProcSeqPrintf(m, "s,e,w,r: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", (u64)pstPriv->tCmdqInfo.pBufStart,
                         (u64)pstPriv->tCmdqInfo.pBufEnd, (u64)pstPriv->tCmdqInfo.pBufWrite, (u64)_CmdqReadPointer(pstPriv));
        CamProcSeqPrintf(m, "fire_w,total_cnt,current_cnt: 0x%08llx,%d,%d\n", (u64)pstPriv->tCmdqInfo.pBufFireWriteHw,
                         pstPriv->tCmdqInfo.nTotalCmdCount, pstPriv->tCmdqInfo.nCurCmdCount);
        CamProcSeqPrintf(m, "*************************************************************\n");
        for (i = 0; i < ARRAY_SIZE(g_au8CmdqDumpReg); i++)
        {
            pstReg = (const Reg32_t *)_CmdqParam()->g_cmdqCtrl[pstPriv->CmdqIpId] + g_au8CmdqDumpReg[i];
            CamProcSeqPrintf(m, "%s0x%08lx-0x%08x\n", g_au8CmdqDumpReg[i] == CMDQ_REG(cmdqPtsCounter) ? "tb irq clr = " : "",
                             (unsigned long)pstReg, _CmdqReadReg(pstReg));
        }
    }
    CamProcSeqPrintf(m, "-- CMDQ Dump Context ----------------------------------------------------------\n");
}

static void _CmdqFinalCmdShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;
    u32 au32Cmd[CMDQ_CMD_WORDS];
    u32 u32Cmdq;
    u32 i;

    for (u32Cmdq = 0; u32Cmdq < DRVCMDQ_IP_MAX; u32Cmdq++)
    {
        pstPriv = _CmdqGetUsed(u32Cmdq);
        if (!pstPriv)
        {
            continue;
        }
        for (i = 0; i < CMDQ_CMD_WORDS; i++)
        {
            au32Cmd[i] = HAL_CMDQ_GetInternalApis()->Hal_cmdq_ErrorCommand(pstPriv->CmdqIpId, i << 16);
        }
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_AnalysisCrashCommand(pstPriv, au32Cmd[3], au32Cmd[2], au32Cmd[1], au32Cmd[0], TRUE);
    }
}

static void _CmdqFiredCmdShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;
    ss_miu_addr_t phyLast;
    u32 u32First = 0;
    u32 u32End;

    if (g_u32DumpCmdq == CMDQ_DUMP_ALL)
    {
        _CmdqDumpWholeBuf(m);
        return;
    }
    pstPriv = _CmdqGetUsed(g_u32DumpCmdq);
    if (!pstPriv || !_CmdqBufDepth(pstPriv))
    {
        return;
    }
    if (!pstPriv->tCmdqInfo.pBufFireWriteHw)
    {
        CamOsPrintf("[CMDQ]CMDQ(%d) no fire yet\n", g_u32DumpCmdq);
        return;
    }
    phyLast = pstPriv->tCmdqInfo.pBufLastFireWriteHw << 4;
    if (phyLast)
    {
        u32First = _CmdqPhyToIdx(pstPriv, phyLast);
    }
    u32End = _CmdqPhyToIdx(pstPriv, pstPriv->tCmdqInfo.pBufFireWriteHw << 4);
    _CmdqAnalyseCmds(pstPriv, u32First, (u32End + _CmdqBufDepth(pstPriv) - u32First) % _CmdqBufDepth(pstPriv));
}

static void _CmdqAllCmdShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;

    if (g_u32DumpCmdq == CMDQ_DUMP_ALL)
    {
        _CmdqDumpWholeBuf(m);
        return;
    }
    pstPriv = _CmdqGetUsed(g_u32DumpCmdq);
    if (!pstPriv || !_CmdqBufDepth(pstPriv))
    {
        return;
    }
    CamOsPrintf("[CMDQ(%d)]show all-area,[pVirStartBufwrite=(0x%lx)] [pVirEndBufwrite=(0x%lx)] \n", g_u32DumpCmdq,
                (unsigned long)pstPriv->tCmdqBuf.BufVir, (unsigned long)pstPriv->tCmdqBuf.BufVir + pstPriv->tCmdqBuf.nBufSize);
    _CmdqAnalyseCmds(pstPriv, 0, _CmdqBufDepth(pstPriv));
}

static void _CmdqIrqEvtShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;
    u32 u32Cmdq;

    for (u32Cmdq = 0; u32Cmdq < DRVCMDQ_IP_MAX; u32Cmdq++)
    {
        pstPriv = _CmdqGetUsed(u32Cmdq);
        if (pstPriv)
        {
            CamProcSeqPrintf(m, "[CMDQ_%d] IrqMask: %04x\n", u32Cmdq, HAL_CMDQ_GetInternalApis()->hal_cmdq_GetIsrMsk(pstPriv->CmdqIpId));
        }
    }
    CamProcSeqPrintf(m, "echo Mask, for all CMDQ (0x1:timeout 0x2:invalid command)\n");
}

static void _CmdqIrqEvtWrite(char *pBuf, int nLen, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;
    u32 u32Mask;
    u32 u32Evt;
    u32 u32Cmdq;

    if (!MI_DEBUG_ReadNum(pBuf, nLen, 3, &u32Evt))
    {
        return;
    }
    for (u32Cmdq = 0; u32Cmdq < DRVCMDQ_IP_MAX; u32Cmdq++)
    {
        pstPriv = _CmdqGetUsed(u32Cmdq);
        if (!pstPriv)
        {
            continue;
        }
        u32Mask = HAL_CMDQ_GetInternalApis()->hal_cmdq_GetIsrMsk(pstPriv->CmdqIpId) & ~(CMDQ_IRQ_TIMEOUT | CMDQ_IRQ_INVALID_CMD);
        u32Mask |= (u32Evt & 1) ? CMDQ_IRQ_TIMEOUT : 0;
        u32Mask |= (u32Evt & 2) ? CMDQ_IRQ_INVALID_CMD : 0;
        HAL_CMDQ_GetInternalApis()->hal_cmdq_SetIsrMsk(pstPriv->CmdqIpId, u32Mask);
        pstPriv->u16CmdqBackIrqMask = HAL_CMDQ_GetInternalApis()->hal_cmdq_GetIsrMsk(pstPriv->CmdqIpId);
    }
}

static void _CmdqDumpKick(CamProcSeqFile_t *m, const CmdqInterfacePriv_t *pstPriv, ss_miu_addr_t phyWrite, u32 u32Num)
{
    u32 u32Depth = _CmdqBufDepth(pstPriv);
    u32 u32First = _CmdqPhyToIdx(pstPriv, phyWrite) + u32Depth - u32Num;
    const u16 *pu16Cmd;
    u32 i;

    for (i = 0; i < u32Num; i++)
    {
        pu16Cmd = _CmdqGetCmd(pstPriv, u32First + i);
        CamProcSeqPrintf(m, "\t[CMDQ_%d]\x1b[35mCommand[0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pstPriv->CmdqIpId, (unsigned long)pu16Cmd,
                         pu16Cmd[3], pu16Cmd[2], pu16Cmd[1], pu16Cmd[0]);
        _CmdqPrintCmd(m, pu16Cmd);
    }
}

static void _CmdqDumpKickHistory(CamProcSeqFile_t *m, const CmdqInterfacePriv_t *pstPriv)
{
    const DrvCmdqStatKickHist_t *pstHist = &_CmdqParam()->g_drvCmdqStatInfo[pstPriv->CmdqIpId].stKickHist;
    u32 u32Curr                          = pstHist->nCurrIdx % DRVCMDQSTAT_HIST_MAX;
    u32 u32Left                          = _CmdqBufDepth(pstPriv);
    u32 u32Num;
    u32 u32Idx;
    u32 i;

    for (i = 1; i <= DRVCMDQSTAT_HIST_MAX; i++)
    {
        u32Idx = (u32Curr + DRVCMDQSTAT_HIST_MAX - i) % DRVCMDQSTAT_HIST_MAX;
        u32Num = pstHist->BufLastFireCount[u32Idx];
        CamProcSeqPrintf(m, "    [%d]: 0x%08llx -> %6d cmds @ %u.%09u\n", u32Idx, (u64)pstHist->BufLastFireWrite[u32Idx], u32Num,
                         (u32)pstHist->stTimeStampFire[u32Idx].nSec, (u32)pstHist->stTimeStampFire[u32Idx].nNanoSec);
        if (u32Num > u32Left)
        {
            CamProcSeqPrintf(m, "\t\x1b[35m - Buffer has been overwritten - \x1b[m\n");
            u32Left = 0;
        }
        else if (u32Num)
        {
            _CmdqDumpKick(m, pstPriv, pstHist->BufLastFireWrite[u32Idx], u32Num);
            u32Left -= u32Num;
        }
    }
}

static void _CmdqStatShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;
    DrvCmdqStatInfo_t *pstStat;
    u32 u32Fifo;
    u32 u32Cmdq;
    u32 i;

    for (u32Cmdq = 0; u32Cmdq < DRVCMDQ_IP_MAX; u32Cmdq++)
    {
        pstPriv = _CmdqGetUsed(u32Cmdq);
        if (!pstPriv)
        {
            continue;
        }
        pstStat = &_CmdqParam()->g_drvCmdqStatInfo[pstPriv->CmdqIpId];
        u32Fifo = HAL_CMDQ_GetInternalApis()->Hal_cmdq_BuffReadPointer(pstPriv->CmdqIpId);
        CamProcSeqPrintf(m, "[CMDQ_%d]\n", u32Cmdq);
        CamProcSeqPrintf(m, "  Kick History: (curr-max):(%d-%d)\n", pstStat->stKickHist.nCurrIdx, pstStat->stKickHist.nMaxHistCount);
        CamProcSeqPrintf(m, "    - buffer depth: %u cmds\n", _CmdqBufDepth(pstPriv));
        CamProcSeqPrintf(m, "    - s,e,w,r: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", (u64)pstPriv->tCmdqInfo.pBufStart,
                         (u64)pstPriv->tCmdqInfo.pBufEnd, (u64)pstPriv->tCmdqInfo.pBufWrite, (u64)_CmdqReadPointer(pstPriv));
        CamProcSeqPrintf(m, "    - sram w,r: %03d, %03d\n", u32Fifo % CMDQ_FIFO_DEPTH, (u32Fifo >> 16) % CMDQ_FIFO_DEPTH);
        _CmdqDumpKickHistory(m, pstPriv);
        CamProcSeqPrintf(m, "  CMD statistics:\n");
        for (i = 0; i < E_DRVCMDQSTAT_CMDTYPE_MAX; i++)
        {
            CamProcSeqPrintf(m, "    %10s: %6d\n", g_apcCmdName[i], pstStat->stCmdCount.nCmdCount[i]);
        }
    }
}

static void _CmdqStatWrite(char *pBuf, int nLen, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;
    DrvCmdqStatInfo_t *pstStat;
    u32 u32Cmdq;

    if (!MI_DEBUG_ReadNum(pBuf, nLen, DRVCMDQ_IP_MAX - 1, &u32Cmdq))
    {
        return;
    }
    pstPriv = _CmdqGetUsed(u32Cmdq);
    if (!pstPriv)
    {
        return;
    }
    CamOsPrintf("[CMDQ_%d] Reset cmdq statistics.\n", pstPriv->CmdqIpId);
    pstStat = &_CmdqParam()->g_drvCmdqStatInfo[pstPriv->CmdqIpId];
    CamOsMemset(pstStat->stKickHist.BufLastFireCount, 0, sizeof(pstStat->stKickHist.BufLastFireCount));
    CamOsMemset(pstStat->stKickHist.BufLastFireWrite, 0, sizeof(pstStat->stKickHist.BufLastFireWrite));
    CamOsMemset(pstStat->stKickHist.stTimeStampFire, 0, sizeof(pstStat->stKickHist.stTimeStampFire));
    CamOsMemset(&pstStat->stCmdCount, 0, sizeof(pstStat->stCmdCount));
}

static void _CmdqRunPosShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv = _CmdqGetUsed(g_stRunPos.u32Cmdq);
    const u16 *pu16Cmd;
    u32 u32Num = g_stRunPos.u32CmdNum;
    u32 u32Pending;
    u32 u32Depth;
    u32 u32First;
    u32 u32Fifo;
    u32 u32Read;
    u32 u32Run;
    u32 i;

    CamProcSeqPrintf(m, "-------------------------------------\n");
    if (!pstPriv || !_CmdqBufDepth(pstPriv))
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d] is not using\n", g_stRunPos.u32Cmdq);
        return;
    }
    u32Depth = _CmdqBufDepth(pstPriv);
    if (u32Num == 0 || u32Num > u32Depth)
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d] command number is invalid (%d)\n", g_stRunPos.u32Cmdq, u32Num);
        return;
    }
    u32Read    = _CmdqPhyToIdx(pstPriv, _CmdqReadPointer(pstPriv));
    u32Fifo    = HAL_CMDQ_GetInternalApis()->Hal_cmdq_BuffReadPointer(pstPriv->CmdqIpId);
    u32Pending = (u32Fifo - (u32Fifo >> 16)) % CMDQ_FIFO_DEPTH;
    u32Pending = u32Pending ? u32Pending + 1 : 0;
    u32Run     = (u32Read + u32Depth - (u32Pending + 1) * CMDQ_CMDS_PER_FETCH % u32Depth) % u32Depth;

    CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d]\n", g_stRunPos.u32Cmdq);
    CamProcSeqPrintf(m, "[CMDQ PROC] s,e,w,r,run_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", (u64)pstPriv->tCmdqInfo.pBufStart,
                     (u64)pstPriv->tCmdqInfo.pBufEnd + CMDQ_CMD_SIZE, (u64)pstPriv->tCmdqInfo.pBufWrite, (u64)_CmdqReadPointer(pstPriv),
                     (u64)pstPriv->tCmdqInfo.pBufStart + u32Run * CMDQ_CMD_SIZE);
    CamProcSeqPrintf(m, "[CMDQ PROC] Buffer depth: %u cmds\n", u32Depth);
    CamProcSeqPrintf(m, "[CMDQ PROC] Deubg Mode %d\n", g_stRunPos.u32Mode);
    switch (g_stRunPos.u32Mode)
    {
        case E_CMDQ_RUNPOS_BEFORE:
            u32First = u32Run + u32Depth + 1 - u32Num;
            break;
        case E_CMDQ_RUNPOS_AFTER:
            u32First = u32Run;
            break;
        default:
            u32First = u32Run;
            u32Num   = (_CmdqPhyToIdx(pstPriv, pstPriv->tCmdqInfo.pBufWrite) + u32Depth - u32Run) % u32Depth + 1;
            break;
    }
    for (i = 0; i < u32Num; i++)
    {
        pu16Cmd = _CmdqGetCmd(pstPriv, u32First + i);
        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", (unsigned long)pu16Cmd, pu16Cmd[3], pu16Cmd[2],
                         pu16Cmd[1], pu16Cmd[0]);
        _CmdqPrintCmd(m, pu16Cmd);
    }
}

static void _CmdqRunPosWrite(char *pBuf, int nLen, void *pPrivData)
{
    char szLine[CMDQ_LINE_LEN];
    char *apcArg[3];
    u32 u32Cmdq;
    u32 u32Mode   = g_stRunPos.u32Mode;
    u32 u32CmdNum = g_stRunPos.u32CmdNum;
    u32 u32ArgNum;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32ArgNum = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    if (u32ArgNum < 1 || !MI_DEBUG_ParseNum(apcArg[0], DRVCMDQ_IP_MAX - 1, &u32Cmdq)
        || (u32ArgNum > 1 && !MI_DEBUG_ParseNum(apcArg[1], E_CMDQ_RUNPOS_MAX - 1, &u32Mode))
        || (u32ArgNum > 2 && !MI_DEBUG_ParseNum(apcArg[2], U32_MAX, &u32CmdNum)))
    {
        CamOsPrintf("[CMDQ PROC] Try to use -> echo [channel] [mode] [cmd_num] > /proc/mi_modules/mi_sys/debug_hal/runpos \n");
        CamOsPrintf("[CMDQ PROC] channel:   0 ~ %d \n", DRVCMDQ_IP_MAX - 1);
        CamOsPrintf("[CMDQ PROC] mode:      0 ~ 2 \n");
        CamOsPrintf("[CMDQ PROC] cmd_num:   for mode 0, mode 1 \n");
        CamOsPrintf("[CMDQ PROC] mode 0:    CMD Before Running Pointer \n");
        CamOsPrintf("[CMDQ PROC] mode 1:    CMD After Running Pointer \n");
        CamOsPrintf("[CMDQ PROC] mode 2:    Running Pointer - Write Pointer\n");
        return;
    }
    g_stRunPos.u32Cmdq   = u32Cmdq;
    g_stRunPos.u32Mode   = u32Mode;
    g_stRunPos.u32CmdNum = u32CmdNum;
}

static void _CmdqTimeoutShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv = _CmdqGetUsed(g_u32TimeoutCmdq);
    u32 u32Clk                   = _CmdqParam()->g_u32McuClk;
    u32 u32Reg;

    if (!pstPriv || !u32Clk)
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ channel %u is not yet used.\n", g_u32TimeoutCmdq);
        return;
    }
    u32Reg = _CmdqReadReg(&_CmdqParam()->g_cmdqCtrl[pstPriv->CmdqIpId]->cmdqToutBaseAmount);
    CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ channel %u Timeout is: %u ns \n", g_u32TimeoutCmdq,
                     (u32)CamOsMathDivU64((u64)(u32Reg & 0xfffff) * (u32Reg >> 24) * 4000, u32Clk, NULL));
}

static void _CmdqTimeoutWrite(char *pBuf, int nLen, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv;
    char szLine[CMDQ_LINE_LEN];
    char *apcArg[2];
    u32 u32Timeout;
    u32 u32ArgNum;
    u32 u32Cmdq;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32ArgNum = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    if (u32ArgNum < 1 || !MI_DEBUG_ParseNum(apcArg[0], DRVCMDQ_IP_MAX - 1, &u32Cmdq)
        || (u32ArgNum > 1 && !MI_DEBUG_ParseNum(apcArg[1], U32_MAX, &u32Timeout)))
    {
        CamOsPrintf("[CMDQ PROC] echo [channel] [timeout] > /proc/mi_modules/mi_sys/debug_hal/timeout \n");
        CamOsPrintf("[CMDQ PROC] channel:   0 ~ %d \n", DRVCMDQ_IP_MAX - 1);
        CamOsPrintf("[CMDQ PROC] timeout:   Unit: ns, Max: 2.475 secs \n");
        return;
    }
    CamOsPrintf("[CMDQ PROC] CMDQ channel %u is selected.\n", u32Cmdq);
    g_u32TimeoutCmdq = u32Cmdq;
    pstPriv          = _CmdqGetUsed(u32Cmdq);
    if (!pstPriv)
    {
        CamOsPrintf("[CMDQ PROC] CMDQ channel %u is not yet used.\n", u32Cmdq);
        return;
    }
    if (u32ArgNum < 2)
    {
        return;
    }
    if (HAL_CMDQ_GetInternalApis()->mhal_cmdq_SetTimeoutByPriv(pstPriv, u32Timeout) < 0)
    {
        CamOsPrintf("[CMDQ PROC] CMDQ channel %u set timeout %u failed !\n", u32Cmdq, u32Timeout);
        return;
    }
    CamOsPrintf("[CMDQ PROC] Set timeout: %u \n", u32Timeout);
}

static void _CmdqPeakCmdShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CmdqInterfacePriv_t *pstPriv = _CmdqGetUsed(g_u32DumpCmdq);

    if (pstPriv)
    {
        CamProcSeqPrintf(m, "[CMDQ_%d] Peak cmd num : %u \n", g_u32DumpCmdq, _CmdqParam()->g_u32PeakCmdNum[pstPriv->CmdqIpId]);
    }
}

#define CMDQ_LOCKED_SHOW(pfnShow)                                     \
    static void pfnShow##Locked(CamProcSeqFile_t *m, void *pPrivData) \
    {                                                                 \
        HAL_CMDQ_GetInternalApis()->drv_cmdq_LockBuf(TRUE);           \
        pfnShow(m, pPrivData);                                        \
        HAL_CMDQ_GetInternalApis()->drv_cmdq_LockBuf(FALSE);          \
    }

CMDQ_LOCKED_SHOW(_CmdqFiredCmdShow)
CMDQ_LOCKED_SHOW(_CmdqAllCmdShow)
CMDQ_LOCKED_SHOW(_CmdqStatShow)
CMDQ_LOCKED_SHOW(_CmdqRunPosShow)

static const MI_DEBUG_ProcFile_t g_astCmdqFile[] = {
    {"dbglvl", _CmdqDbglvlShow, _CmdqDbglvlWrite},
    {"engdump", _CmdqContextShow, NULL},
    {"finalcmd", _CmdqFinalCmdShow, NULL},
    {"dumpcmd", _CmdqFiredCmdShowLocked, _CmdqSelectWrite},
    {"irqevt", _CmdqIrqEvtShow, _CmdqIrqEvtWrite},
    {"stat", _CmdqStatShowLocked, _CmdqStatWrite},
    {"dumpall", _CmdqAllCmdShowLocked, _CmdqSelectWrite},
    {"runpos", _CmdqRunPosShowLocked, _CmdqRunPosWrite},
    {"timeout", _CmdqTimeoutShow, _CmdqTimeoutWrite},
    {"peakcmd", _CmdqPeakCmdShow, _CmdqSelectWrite},
};

static MI_DEBUG_ProcDir_t g_stCmdqDir = MI_DEBUG_PROC_DIR(g_astCmdqFile);

void CmdqProcInit(void)
{
    MI_DEBUG_CreateFiles(&g_stCmdqDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_SYS));
}

void CmdqProcDeInit(void)
{
    MI_DEBUG_RemoveFiles(&g_stCmdqDir);
}
