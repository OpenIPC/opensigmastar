#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "mi_common_datatype.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "internal/kernel/mi_common_internal.h"
#include "../sys/hal_common/hal_cmdq_internal.h"
#include "hal_debug.h"

extern MI_SYS_ModRefDbgParam_t *g_pstSysModRefDbgParam;

static u32 CmdqProcReg32R(Reg32_t *reg);
static void _CmdqStatProcShow(CamProcSeqFile_t *m, void *v);

u32 g_initCmdqProc;

u32 g_cmdqDumEngine;

#define CMDQ_DBG_NUM 8

u32 g_cmdqPara[4];

u32 g_cmdqProcTimeoutPara[2];

CamProcEntry_t *g_pRootCmdqDir;

static char g_drvCmdqCmdStr[8][10] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ", "X32_DATA", "X32_MASK", "INVALID"};

static void _CmdqPeakCmdProcShow(CamProcSeqFile_t *m, void *v)
{
    if (g_cmdqDumEngine >= CMDQ_DBG_NUM)
    {
        CamOsPrintf("[CMDQ]CMDQ num is ill(%d)\n", g_cmdqDumEngine);
        return;
    }
    if (g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[g_cmdqDumEngine].bUsed != 0)
    {
        CamOsPrintf("[CMDQ_%d] Peak cmd num : %lu \n", g_cmdqDumEngine, g_pstSysModRefDbgParam->pstCmdqDbgParam->g_u32PeakCmdNum[g_cmdqDumEngine]);
    }
}

static void *_CmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, ss_miu_addr_t PhyBufAddr)
{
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
    return pPrivData->tCmdqBuf.BufVir + (PhyBufAddr - pPrivData->tCmdqBuf.BufPhy);
}

static __always_inline void _CmdqSelectEngine(char *pBuf, int nLen, const char *szAllNote)
{
    char szLine[12] = "0x00000000\n";
    unsigned long u32Engine;

    if (nLen > (int)sizeof(szLine) - 1)
        nLen = sizeof(szLine) - 1;
    CamOsMemcpy(szLine, pBuf, nLen);
    szLine[nLen] = '\0';
    if (CamOsSscanf(szLine, "%li", &u32Engine) != 1)
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", szLine);
    }
    else if (u32Engine == 100)
    {
        if (szAllNote)
            CamOsPrintf(szAllNote);
        g_cmdqDumEngine = CMDQ_DBG_NUM;
    }
    else if (u32Engine >= CMDQ_DBG_NUM)
    {
        CamOsPrintf("[CMDQ]CMDQ num is ill(%lu)\n", u32Engine);
    }
    else
    {
        g_cmdqDumEngine = u32Engine;
    }
}

static void _CmdqPeakCmdlProcWrite(char *pBuf, int nLen, void *v)
{
    _CmdqSelectEngine(pBuf, nLen, NULL);
}

static void _CmdqRunPosProcWrite(char *pBuf, int nLen, void *v)
{
    unsigned long val_para[3] = {0};
    char buf[32] = {0};
    int para_num;
    int len = nLen < (int)sizeof(buf) - 1 ? nLen : sizeof(buf) - 1;
    int i;

    CamOsMemcpy(buf, pBuf, len);
    buf[len] = 0;
    para_num = CamOsSscanf(buf, "%li%li%li", &val_para[0], &val_para[1], &val_para[2]);
    if (para_num == 0)
    {
        CamOsPrintf("[CMDQ PROC] Try to use -> echo [channel][mode][cmd_num] > /proc/cmdq/runpos \n");
        CamOsPrintf("[CMDQ PROC] channel:   0 ~ %d \n", CMDQ_DBG_NUM - 1);
        CamOsPrintf("[CMDQ PROC] mode:      0 ~ 2 \n");
        CamOsPrintf("[CMDQ PROC] cmd_num:   for mode 0, mode 1 \n");
        CamOsPrintf("[CMDQ PROC] mode 0:    CMD Before Running Pointer \n");
        CamOsPrintf("[CMDQ PROC] mode 1:    CMD After Running Pointer \n");
        CamOsPrintf("[CMDQ PROC] mode 2:    Running Pointer - Write Pointer\n");
        return;
    }
    if (para_num > 3)
    {
        CamOsPrintf("[CMDQ PROC] Too many parameter ! Try to use -> echo [channel][mode][cmd_num] > /proc/cmdq/runpos \n");
        return;
    }
    for (i = 0; i < para_num; i++)
    {
        if (i == 0)
        {
            g_cmdqPara[0] = val_para[0];
            if (val_para[0] >= CMDQ_DBG_NUM)
            {
                g_cmdqPara[0] = 0;
                CamOsPrintf("[CMDQ PROC] CMDQ channel is invalid %lu, Set to 0 \n", val_para[0]);
            }
        }
        else
        {
            g_cmdqPara[i] = val_para[i];
        }
    }
}

static void _CmdqDumpAllBufProcWrite(char *pBuf, int nLen, void *v)
{
    _CmdqSelectEngine(pBuf, nLen, "Input 100 : debug and dump over cmdq data buffer \r\n");
}

static void _CmdqDumpAllProcWrite(char *pBuf, int nLen, void *v)
{
    _CmdqSelectEngine(pBuf, nLen, NULL);
}

static void _CmdqDbglvlProcWrite(char *pBuf, int nLen, void *v)
{
    s32 s32Ret;
    u32 u32Val;
    char cVals[12] = "0x00000000\n";

    if (nLen > 10)
    {
        nLen = 11;
    }
    CamOsMemcpy(cVals, pBuf, nLen);
    cVals[nLen] = 0;
    s32Ret = CamOsSscanf(cVals, "%li", &u32Val);
    if (s32Ret == 1)
    {
        g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqDbgLvl = u32Val;
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
}

static void _CmdqTimeoutProcWrite(char *pBuf, int nLen, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    unsigned long val_para[2] = {0};
    char buf[32] = {0};
    int para_num;
    int len = nLen < (int)sizeof(buf) - 1 ? nLen : sizeof(buf) - 1;
    u32 uTimeNs;
    u32 ch;

    CamOsMemcpy(buf, pBuf, len);
    buf[len] = 0;
    para_num = CamOsSscanf(buf, "%li%li", &val_para[0], &val_para[1]);
    CamOsPrintf("\n");
    if (para_num != 1 && para_num != 2)
    {
        CamOsPrintf("[CMDQ PROC] echo [channel][timeout] > /proc/mi_modules/mi_sys/debug_hal/timeout \n");
        CamOsPrintf("[CMDQ PROC] channel:   0 ~ %d \n", CMDQ_DBG_NUM - 1);
        CamOsPrintf("[CMDQ PROC] timeout:   Unit: ns, Max: 2.475 secs \n");
        return;
    }
    ch = val_para[0];
    if (ch >= CMDQ_DBG_NUM)
    {
        CamOsPrintf("[CMDQ PROC] CMDQ channel %lu is invalid !\n", ch);
        return;
    }
    CamOsPrintf("[CMDQ PROC] CMDQ channel %lu is selected.\n", ch);
    g_cmdqProcTimeoutPara[0] = ch;
    pPrivData = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[ch];
    if (!pPrivData->bUsed)
    {
        CamOsPrintf("[CMDQ PROC] CMDQ channel %lu is not yet used.\n", ch);
    }
    if (para_num != 2)
    {
        return;
    }
    uTimeNs = val_para[1];
    if (HAL_CMDQ_GetInternalApis()->mhal_cmdq_SetTimeoutByPriv(pPrivData, uTimeNs) < 0)
    {
        CamOsPrintf("[CMDQ PROC] CMDQ channel %lu set timeout %lu failed !\n", ch, uTimeNs);
        return;
    }
    CamOsPrintf("[CMDQ PROC] Set timeout: %lu \n", uTimeNs);
}

static void _CmdqIrqEvtProcWrite(char *pBuf, int nLen, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    char buf[12] = "0x00000000\n";
    int len = nLen < (int)sizeof(buf) - 1 ? nLen : sizeof(buf) - 1;
    unsigned int val;
    u32 nIrqMsk;
    u32 i;

    CamOsMemcpy(buf, pBuf, len);
    buf[len] = 0;
    if (CamOsSscanf(buf, "%x", &val) != 1)
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", buf);
        return;
    }
    for (i = 0; i < CMDQ_DBG_NUM; i++)
    {
        pPrivData = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[i];
        if (!pPrivData->bUsed)
        {
            continue;
        }
        nIrqMsk = HAL_CMDQ_GetInternalApis()->hal_cmdq_GetIsrMsk(pPrivData->CmdqIpId);
        nIrqMsk = (val & 1) ? nIrqMsk | 0x100 : nIrqMsk & ~0x100;
        nIrqMsk = (val & 2) ? nIrqMsk | 0x200 : nIrqMsk & ~0x200;
        HAL_CMDQ_GetInternalApis()->hal_cmdq_SetIsrMsk(pPrivData->CmdqIpId, nIrqMsk);
        pPrivData->u16CmdqBackIrqMask = HAL_CMDQ_GetInternalApis()->hal_cmdq_GetIsrMsk(pPrivData->CmdqIpId);
    }
}

static void _CmdqDumpFinalCmdProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 commandBit15To0;
    u32 commandBit31To16;
    u32 commandBit55To32;
    u32 commandBit63To56;
    u32 i;

    for (i = 0; i < CMDQ_DBG_NUM; i++)
    {
        pPrivData = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[i];
        if (!pPrivData->bUsed)
        {
            continue;
        }
        commandBit15To0 = HAL_CMDQ_GetInternalApis()->Hal_cmdq_ErrorCommand(pPrivData->CmdqIpId, 0);
        commandBit31To16 = HAL_CMDQ_GetInternalApis()->Hal_cmdq_ErrorCommand(pPrivData->CmdqIpId, 0x10000);
        commandBit55To32 = HAL_CMDQ_GetInternalApis()->Hal_cmdq_ErrorCommand(pPrivData->CmdqIpId, 0x20000);
        commandBit63To56 = HAL_CMDQ_GetInternalApis()->Hal_cmdq_ErrorCommand(pPrivData->CmdqIpId, 0x30000);
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_AnalysisCrashCommand(pPrivData, commandBit63To56, commandBit55To32, commandBit31To16, commandBit15To0, 1);
    }
}

static void _CmdqTimeoutProcShow(CamProcSeqFile_t *m, void *v)
{
    s64 s64Val;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    char *fmt;
    DrvCmdqDbgParam_t *pVal;

    u32Val = g_cmdqProcTimeoutPara[0];
    if (g_cmdqProcTimeoutPara[0] < CMDQ_DBG_NUM)
    {
        pVal = g_pstSysModRefDbgParam->pstCmdqDbgParam;
        if (pVal->g_drvCmdPriv[g_cmdqProcTimeoutPara[0]].bUsed != 0)
        {
            u32Val2 = CmdqProcReg32R(&pVal->g_cmdqCtrl[pVal->g_drvCmdPriv[g_cmdqProcTimeoutPara[0]].CmdqIpId]->cmdqToutBaseAmount);
            s64Val = (u64)(u32Val2 & 0xfffff) * (u64)(u32Val2 >> 0x18) * 4000;
            u32Val3 = (((u64)s64Val) / (g_pstSysModRefDbgParam->pstCmdqDbgParam->g_u32McuClk));
            CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ channel %u Timeout is: %lu ns \n", u32Val, u32Val3);
            return;
        }
        fmt = "[CMDQ PROC] CMDQ channel %u is not yet used.\n";
    }
    else
    {
        fmt = "[CMDQ PROC] CMDQ channel is invalid %u\n";
    }
    CamProcSeqPrintf(m, fmt, g_cmdqProcTimeoutPara[0]);
}

static void _CmdqStatParseCmd(CamProcSeqFile_t *m, u16 *pCmdPoint)
{
    u32 u32Addr = ((pCmdPoint[3] & 0xff) << 16) + pCmdPoint[2];
    u32 u32Bank = u32Addr >> 7;
    u32 u32Offset = u32Addr & 0x7f;

    switch (pCmdPoint[3] >> 8)
    {
        case 0:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s\x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_NULL]);
            break;
        case 0x10:
        case 0x11:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x = 0x%04x & ~(0x%04x) \x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_WRITE], u32Bank, u32Offset, pCmdPoint[1], pCmdPoint[0]);
            break;
        case 0x20:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Trigger Bus 0x%04x\x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_WAIT], pCmdPoint[0]);
            break;
        case 0x30:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x == 0x%04x & ~(0x%04x) \x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_POLLEQ], u32Bank, u32Offset, pCmdPoint[1], pCmdPoint[0]);
            break;
        case 0xb0:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x == 0x%04x & ~(0x%04x) \x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_POLLNEQ], u32Bank, u32Offset, pCmdPoint[1], pCmdPoint[0]);
            break;
        case 0x80:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x Data 0x%08x \x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_X32DATA], u32Bank, u32Offset, *(u32 *)pCmdPoint);
            break;
        case 0x90:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s - Bank 0x%04x Offset 0x%02x Mask 0x%08x \x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_X32MASK], u32Bank, u32Offset, *(u32 *)pCmdPoint);
            break;
        default:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s\x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_INVALID]);
            break;
    }
}

static __always_inline void _CmdqShowCmds(CamProcSeqFile_t *m, u16 *pCmd, u16 *pCmdLast)
{
    for (; pCmd <= pCmdLast; pCmd += 4)
    {
        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pCmd, pCmd[3], pCmd[2], pCmd[1], pCmd[0]);
        _CmdqStatParseCmd(m, pCmd);
    }
}

static void _CmdqRunPosProcShow(CamProcSeqFile_t *m, void *v)
{
    u32                  u32CmdqId, u32Mode, u32CmdNum, u32Depth;
    CmdqQueInfor_t *     pstInfo;
    CmdqInterfacePriv_t *pPrivData;
    ss_miu_addr_t        PhyStart, PhyEnd, PhyWrite, PhyRead, PhyRunPos, PhyPending;
    s64                  s64BufRead, s64BufWrite;
    u16 *                pVirStart, *pVirEnd, *pVirWrite, *pVirRead, *pVirRunPos;

    CamProcSeqPrintf(m, "-------------------------------------\n");
    u32CmdqId = g_cmdqPara[0];
    u32Mode   = g_cmdqPara[1];
    u32CmdNum = g_cmdqPara[2];
    if (u32CmdqId > CMDQ_DBG_NUM)
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] Channel num is invalid (%d)\n", u32CmdqId);
        return;
    }
    if (!g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[u32CmdqId].bUsed)
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d] is not using\n", u32CmdqId);
        return;
    }
    if (u32CmdNum == 0)
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d] command number is invalid (%d)\n", u32CmdqId, u32CmdNum);
        return;
    }
    CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d]\n", u32CmdqId);
    pstInfo  = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[u32CmdqId].tCmdqInfo;
    PhyStart = pstInfo->pBufStart;
    PhyEnd   = pstInfo->pBufEnd + 8;
    PhyWrite = pstInfo->pBufWrite;
    PhyRead  = (ss_miu_addr_t)HAL_CMDQ_GetInternalApis()->hal_cmdq_ReadPointer(u32CmdqId) << 4;

    s64BufRead  = HAL_CMDQ_GetInternalApis()->Hal_cmdq_BuffReadPointer(u32CmdqId) & 0xff;
    s64BufWrite = (HAL_CMDQ_GetInternalApis()->Hal_cmdq_BuffReadPointer(u32CmdqId) >> 16) & 0xff;
    if (s64BufRead != s64BufWrite)
    {
        s64BufWrite = s64BufWrite ? s64BufWrite - 1 : 0xff;
        if (s64BufRead < s64BufWrite)
        {
            s64BufRead += 0x100;
        }
    }
    PhyPending = (s64BufRead - s64BufWrite) << 4;
    PhyRunPos  = PhyRead >= PhyStart + 0x10 ? PhyRead - 0x10 : PhyEnd;
    if (PhyRunPos >= PhyStart + PhyPending)
    {
        PhyRunPos -= PhyPending;
    }
    else
    {
        PhyRunPos += PhyEnd - PhyStart + 8 - PhyPending;
    }
    CamProcSeqPrintf(m, "[CMDQ PROC] s,e,w,r,run_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", PhyStart, PhyEnd, PhyWrite, PhyRead, PhyRunPos);
    pPrivData  = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[u32CmdqId];
    pVirStart  = _CmdqTransPhyBuf2VirBuf(pPrivData, PhyStart);
    pVirEnd    = _CmdqTransPhyBuf2VirBuf(pPrivData, PhyEnd);
    pVirWrite  = _CmdqTransPhyBuf2VirBuf(pPrivData, PhyWrite);
    pVirRead   = _CmdqTransPhyBuf2VirBuf(pPrivData, PhyRead);
    pVirRunPos = _CmdqTransPhyBuf2VirBuf(pPrivData, PhyRunPos);
    if (!pVirStart || !pVirEnd || !pVirWrite || !pVirRead || !pVirRunPos)
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] Pointer is invalid ! vs,ve,vw,vr,vrun_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n",
                         (u64)(u32)pVirStart, (u64)(u32)pVirEnd, (u64)(u32)pVirWrite, (u64)(u32)pVirRead, (u64)(u32)pVirRunPos);
        return;
    }
    CamProcSeqPrintf(m, "[CMDQ PROC] vs,ve,vw,vr,vrun_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", (u64)(u32)pVirStart,
                     (u64)(u32)pVirEnd, (u64)(u32)pVirWrite, (u64)(u32)pVirRead, (u64)(u32)pVirRunPos);
    u32Depth = (u32)(PhyEnd - PhyStart + 8) >> 3;
    CamProcSeqPrintf(m, "[CMDQ PROC] Buffer depth: %ld cmds\n", u32Depth);
    if (u32CmdNum > u32Depth)
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d] command number (%d) is larger than buffer size (%d) \n", g_cmdqPara[0], u32CmdNum, u32Depth);
        return;
    }
    CamProcSeqPrintf(m, "[CMDQ PROC] Deubg Mode %d\n", u32Mode);
    if (u32Mode == 0)
    {
        if ((u32)pVirRunPos - (u32)pVirStart + 8 < u32CmdNum * 8)
        {
            _CmdqShowCmds(m, (u16 *)((u32)pVirEnd + (u32)pVirRunPos - (u32)pVirStart + 16 - u32CmdNum * 8), pVirEnd);
            _CmdqShowCmds(m, pVirStart, pVirRunPos);
        }
        else
        {
            _CmdqShowCmds(m, pVirRunPos - u32CmdNum * 4 + 4, pVirRunPos);
        }
    }
    else if (u32Mode == 1)
    {
        if ((u32)pVirEnd - (u32)pVirRunPos + 8 < u32CmdNum * 8)
        {
            _CmdqShowCmds(m, pVirRunPos, pVirEnd);
            _CmdqShowCmds(m, pVirStart, (u16 *)((u32)pVirStart + u32CmdNum * 8 - 16 - ((u32)pVirEnd - (u32)pVirRunPos)));
        }
        else
        {
            _CmdqShowCmds(m, pVirRunPos, pVirRunPos + u32CmdNum * 4 - 4);
        }
    }
    else if (u32Mode == 2)
    {
        if (pVirRunPos > pVirWrite)
        {
            _CmdqShowCmds(m, pVirRunPos, pVirEnd);
            _CmdqShowCmds(m, pVirStart, pVirWrite);
        }
        else
        {
            _CmdqShowCmds(m, pVirRunPos, pVirWrite);
        }
    }
}

#define CMDQ_DUMP_ALL_SIZE 0x100000

static __always_inline void _CmdqDumpRawBuf(CamProcSeqFile_t *m)
{
    void *pBufVir = g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[0].tCmdqBuf.BufVir;
    u16 * pCmd    = pBufVir;
    int   i       = 0;

    CamProcSeqPrintf(m, "[CMDQ_all]\x1b[35mpCmdPoint: %08lx, size: %08lx \x1b[m\n", pCmd, CMDQ_DUMP_ALL_SIZE);
    for (; pCmd < (u16 *)(pBufVir + CMDQ_DUMP_ALL_SIZE); pCmd += 4)
    {
        CamProcSeqPrintf(m, "[CMDQ_all]\x1b[35mCommand[%d]: %04x, %04x, %04x, %04x \x1b[m\n", i, pCmd[0], pCmd[1], pCmd[2], pCmd[3]);
        i++;
    }
}

static __always_inline void _CmdqAnalysisCmds(CmdqInterfacePriv_t *pPrivData, u16 *pCmd, u16 *pCmdEnd)
{
    for (; pCmd < pCmdEnd; pCmd += 4)
    {
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_AnalysisCrashCommand(pPrivData, pCmd[3], pCmd[2], pCmd[1], pCmd[0], TRUE);
    }
}

static void _CmdqDumpAllBufProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u16 *                pVirStart, *pVirEnd;

    if (g_cmdqDumEngine == CMDQ_DBG_NUM)
    {
        _CmdqDumpRawBuf(m);
        return;
    }
    if (g_cmdqDumEngine > CMDQ_DBG_NUM)
    {
        CamOsPrintf("[CMDQ]CMDQ num is ill(%d)\n", g_cmdqDumEngine);
        return;
    }
    pPrivData = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[g_cmdqDumEngine];
    if (!pPrivData->bUsed)
    {
        return;
    }
    pVirStart = _CmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufStart);
    pVirEnd   = _CmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufEnd);
    CamOsPrintf("[CMDQ(%d)]show all-area,[pVirStartBufwrite=(0x%lx)] [pVirEndBufwrite=(0x%lx)] \n", g_cmdqDumEngine, pVirStart, pVirEnd);
    _CmdqAnalysisCmds(pPrivData, pVirStart, pVirEnd);
}

static void _CmdqDumpCommand(CmdqInterfacePriv_t *pPrivData, CamProcSeqFile_t *m, ss_miu_addr_t pPhyStart, ss_miu_addr_t pPhyEnd)
{
    u16 *pCmdPoint;
    u16 *pu16Val;

    pCmdPoint = _CmdqTransPhyBuf2VirBuf(pPrivData, pPhyStart);
    pu16Val = _CmdqTransPhyBuf2VirBuf(pPrivData, pPhyEnd);
    for (; pCmdPoint < pu16Val; pCmdPoint += 4)
    {
        CamProcSeqPrintf(m, "\t[CMDQ_%d]\x1b[35mCommand[0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", g_cmdqDumEngine, pCmdPoint, (u32)pCmdPoint[3], (u32)pCmdPoint[2], (u32)pCmdPoint[1], (u32)*pCmdPoint);
        _CmdqStatParseCmd(m, pCmdPoint);
    }
}

static void _CmdqIrqEvtProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 i;

    for (i = 0; i < CMDQ_DBG_NUM; i++)
    {
        pPrivData = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[i];
        if (pPrivData->bUsed)
        {
            CamProcSeqPrintf(m, "[CMDQ_%d] IrqMask: %04x\n", i, HAL_CMDQ_GetInternalApis()->hal_cmdq_GetIsrMsk(pPrivData->CmdqIpId));
        }
    }
    CamProcSeqPrintf(m, "[CMDQ_%d] echo cmdqId Mask (0x1:timeout 0x2:invalid command)\n", g_cmdqDumEngine);
}

static void _CmdqDumpAllCmdProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u16 *                pVirStart, *pVirEnd, *pVirLastFire, *pVirFire;

    if (g_cmdqDumEngine == CMDQ_DBG_NUM)
    {
        _CmdqDumpRawBuf(m);
        return;
    }
    if (g_cmdqDumEngine > CMDQ_DBG_NUM)
    {
        CamOsPrintf("[CMDQ]CMDQ num is ill(%d)\n", g_cmdqDumEngine);
        return;
    }
    pPrivData = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[g_cmdqDumEngine];
    if (!pPrivData->bUsed)
    {
        return;
    }
    pVirStart    = _CmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufStart);
    pVirLastFire = pVirStart;
    if (pPrivData->tCmdqInfo.pBufLastFireWriteHw)
    {
        pVirLastFire = _CmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufLastFireWriteHw << 4);
    }
    pVirEnd = _CmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufEnd);
    if (!pPrivData->tCmdqInfo.pBufFireWriteHw)
    {
        CamOsPrintf("[CMDQ]CMDQ(%d) no fire yet\n", g_cmdqDumEngine);
        return;
    }
    pVirFire = _CmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufFireWriteHw << 4);
    if (pVirLastFire < pVirFire)
    {
        _CmdqAnalysisCmds(pPrivData, pVirLastFire, pVirFire);
    }
    else if (pVirLastFire > pVirFire)
    {
        _CmdqAnalysisCmds(pPrivData, pVirLastFire, pVirEnd);
        _CmdqAnalysisCmds(pPrivData, pVirStart, pVirFire);
    }
}

static void _CmdqDbglvlProcShow(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "0:disbale 1: lv1 2:lv2 4:lv3 7:all\n");
    CamProcSeqPrintf(m, "dbglvl = 0x%08x\n", g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqDbgLvl);
}

static void _CmdqStatProcWrite(char *pBuf, int nLen, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    DrvCmdqStatInfo_t *pStatInfo;
    char buf[12] = "0x00000000\n";
    int len = nLen < (int)sizeof(buf) - 1 ? nLen : sizeof(buf) - 1;
    unsigned int eng;

    CamOsMemcpy(buf, pBuf, len);
    buf[len] = 0;
    if (CamOsSscanf(buf, "%x", &eng) != 1)
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", buf);
        return;
    }
    if (eng >= CMDQ_DBG_NUM)
    {
        CamOsPrintf("eng:%d is larger than max cmdq hw number.\n", eng);
        return;
    }
    pPrivData = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[eng];
    if (!pPrivData->bUsed)
    {
        return;
    }
    CamOsPrintf("[CMDQ_%d] Reset cmdq statistics.\n", pPrivData->CmdqIpId);
    pStatInfo = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdqStatInfo[pPrivData->CmdqIpId];
    CamOsMemset(pStatInfo, 0, sizeof(*pStatInfo));
    CamOsMemset(&pStatInfo->stCmdCount, 0, sizeof(pStatInfo->stCmdCount));
    pStatInfo->stKickHist.nMaxHistCount = 10;
}

#define CMDQ_REG_SHOW(fmt, reg)                                                               \
    do                                                                                        \
    {                                                                                         \
        pReg = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[eIpNum]->reg;             \
        CamProcSeqPrintf(m, fmt "0x%08lx-0x%08x\n", (u32)pReg, CmdqProcReg32R(pReg));         \
    } while (0)

static void _CmdqDumpHalRegProcShow(CamProcSeqFile_t *m, u32 eIpNum)
{
    Reg32_t *pReg;

    CamProcSeqPrintf(m, "*************************************************************\n");
    CMDQ_REG_SHOW("", cmdqEnable);
    CMDQ_REG_SHOW("", cmdqTrigMode);
    CMDQ_REG_SHOW("", cmdqCmdStPtr);
    CMDQ_REG_SHOW("", cmdqCmdEndPtr);
    CMDQ_REG_SHOW("", cmdqSwWrMiWadr);
    CMDQ_REG_SHOW("", cmdqRdMiRadr);
    CMDQ_REG_SHOW("", cmdqBufRadrWadr);
    CMDQ_REG_SHOW("", cmdqFrom0x0fTo0x0e);
    CMDQ_REG_SHOW("", cmdqLengthReadMode);
    CMDQ_REG_SHOW("", cmdqMaskSetting);
    CMDQ_REG_SHOW("", cmdqWaitTrig);
    CMDQ_REG_SHOW("", cmdqForceSkip);
    CMDQ_REG_SHOW("", cmdqToutBaseAmount);
    CMDQ_REG_SHOW("", cmdqCmdModeEnable);
    CMDQ_REG_SHOW("", cmdqOneStepTrig);
    CMDQ_REG_SHOW("", cmdqCmdReplaceDat2and3);
    CMDQ_REG_SHOW("", cmdqEnClkMiu);
    CMDQ_REG_SHOW("", cmdqDebugSel);
    CMDQ_REG_SHOW("", cmdqDmaStateRbCmd);
    CMDQ_REG_SHOW("", cmdqCmdSelDecodeState);
    CMDQ_REG_SHOW("", cmdqRawIrqFinalIrq);
    CMDQ_REG_SHOW("", cmdqIrqMaskIrqForce);
    CMDQ_REG_SHOW("", cmdqSwTrigCapSelIrqClr);
    CMDQ_REG_SHOW("", cmdqPollRatioWaitTime);
    CMDQ_REG_SHOW("", cmdqCmdPtrVld);
    CMDQ_REG_SHOW("tb irq clr = ", cmdqTrigBusIrqClr);
    CMDQ_REG_SHOW("", cmdqHwDummy);
    CMDQ_REG_SHOW("", cmdqDummy);
    CMDQ_REG_SHOW("", cmdqDummy);
}

static void _CmdqDumpCtxProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqInterfacePriv_t *pstPriv;
    u32 eIpNum;

    CamProcSeqPrintf(m, "-- Total %d CMDQ HW Ver:%s---------------------------------------------\n", 8, "V2.0");
    for (eIpNum = 0; eIpNum < 8; eIpNum++)
    {
        pstPriv = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[eIpNum];
        if (!pstPriv->bUsed)
        {
            continue;
        }
        CamProcSeqPrintf(m, " ====================================================== CMDQ #%d ===============\n", eIpNum);
        CamProcSeqPrintf(m, " Mode: (%d-%d-%d)DRVID(%d)\n", pstPriv->nCmdMode, pstPriv->bForceRIU, pstPriv->bUsed, pstPriv->CmdqIpId);
        CamProcSeqPrintf(m, " Basis: miu        size         phyadr -     viradr \n");
        CamProcSeqPrintf(m, "        0x%8lx      0x%8x        0x%08llx - 0x%08lx \n", pstPriv->nCmdqRiuBase, pstPriv->tCmdqBuf.nBufSize, pstPriv->tCmdqBuf.BufPhy, pstPriv->tCmdqBuf.BufVir);
        CamProcSeqPrintf(m, "s,e,w,r: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", pstPriv->tCmdqInfo.pBufStart, pstPriv->tCmdqInfo.pBufEnd, pstPriv->tCmdqInfo.pBufWrite,
                         (MI_U64)HAL_CMDQ_GetInternalApis()->hal_cmdq_ReadPointer(eIpNum) << 4);
        CamProcSeqPrintf(m, "fire_w,total_cnt,current_cnt: 0x%08llx,%d,%d\n", pstPriv->tCmdqInfo.pBufFireWriteHw, pstPriv->tCmdqInfo.nTotalCmdCount, pstPriv->tCmdqInfo.nCurCmdCount);
        _CmdqDumpHalRegProcShow(m, eIpNum);
    }
    CamProcSeqPrintf(m, "-- CMDQ Dump Context ----------------------------------------------------------\n");
}

void CmdqProcInit(void)
{
    CamProcEntry_t *pVal;

    g_pRootCmdqDir = MI_DEVICE_GetProcHalDir_Tag(9);
    if ((g_initCmdqProc == 0) && (g_pRootCmdqDir != (CamProcEntry_t *)0))
    {
        CamOsPrintf("%s %d\n", __FUNCTION__, 1174);
        g_initCmdqProc = 1;
        pVal = CamProcCreate("dbglvl", g_pRootCmdqDir, _CmdqDbglvlProcShow, _CmdqDbglvlProcWrite, NULL);
        if (pVal != (CamProcEntry_t *)0)
        {
            pVal = CamProcCreate("engdump", g_pRootCmdqDir, _CmdqDumpCtxProcShow, (CamProcWriteCb)0, NULL);
            if (pVal != (CamProcEntry_t *)0)
            {
                pVal = CamProcCreate("finalcmd", g_pRootCmdqDir, _CmdqDumpFinalCmdProcShow, (CamProcWriteCb)0, NULL);
                if (pVal != (CamProcEntry_t *)0)
                {
                    pVal = CamProcCreate("dumpcmd", g_pRootCmdqDir, _CmdqDumpAllCmdProcShow, _CmdqDumpAllProcWrite, NULL);
                    if (pVal != (CamProcEntry_t *)0)
                    {
                        pVal = CamProcCreate("irqevt", g_pRootCmdqDir, _CmdqIrqEvtProcShow, _CmdqIrqEvtProcWrite, NULL);
                        if (pVal != (CamProcEntry_t *)0)
                        {
                            pVal = CamProcCreate("stat", g_pRootCmdqDir, _CmdqStatProcShow, _CmdqStatProcWrite, NULL);
                            if (pVal != (CamProcEntry_t *)0)
                            {
                                pVal = CamProcCreate("dumpall", g_pRootCmdqDir, _CmdqDumpAllBufProcShow, _CmdqDumpAllBufProcWrite, NULL);
                                if (pVal != (CamProcEntry_t *)0)
                                {
                                    pVal = CamProcCreate("runpos", g_pRootCmdqDir, _CmdqRunPosProcShow, _CmdqRunPosProcWrite, NULL);
                                    if (pVal != (CamProcEntry_t *)0)
                                    {
                                        pVal = CamProcCreate("timeout", g_pRootCmdqDir, _CmdqTimeoutProcShow, _CmdqTimeoutProcWrite, NULL);
                                        if (pVal != (CamProcEntry_t *)0)
                                        {
                                            pVal = CamProcCreate("peakcmd", g_pRootCmdqDir, _CmdqPeakCmdProcShow, _CmdqPeakCmdlProcWrite, NULL);
                                            if (pVal != (CamProcEntry_t *)0)
                                            {
                                                return;
                                            }
                                            CamProcRemoveEntry("peakcmd", g_pRootCmdqDir);
                                        }
                                        CamProcRemoveEntry("timeout", g_pRootCmdqDir);
                                    }
                                    CamProcRemoveEntry("runpos", g_pRootCmdqDir);
                                }
                                CamProcRemoveEntry("dumpall", g_pRootCmdqDir);
                            }
                            CamProcRemoveEntry("stat", g_pRootCmdqDir);
                        }
                        CamProcRemoveEntry("irqevt", g_pRootCmdqDir);
                    }
                    CamProcRemoveEntry("dumpcmd", g_pRootCmdqDir);
                }
                CamProcRemoveEntry("finalcmd", g_pRootCmdqDir);
            }
            CamProcRemoveEntry("engdump", g_pRootCmdqDir);
            return;
        }
    }
}

void CmdqProcDeInit(void)
{
    if (g_initCmdqProc != 0)
    {
        g_initCmdqProc = 0;
        CamOsPrintf("%s %d\n", __FUNCTION__, 1240);
        CamProcRemoveEntry("dbglvl", g_pRootCmdqDir);
        CamProcRemoveEntry("engdump", g_pRootCmdqDir);
        CamProcRemoveEntry("finalcmd", g_pRootCmdqDir);
        CamProcRemoveEntry("dumpcmd", g_pRootCmdqDir);
        CamProcRemoveEntry("irqevt", g_pRootCmdqDir);
        CamProcRemoveEntry("stat", g_pRootCmdqDir);
        CamProcRemoveEntry("dumpall", g_pRootCmdqDir);
        CamProcRemoveEntry("runpos", g_pRootCmdqDir);
        CamProcRemoveEntry("timeout", g_pRootCmdqDir);
        CamProcRemoveEntry("peakcmd", g_pRootCmdqDir);
    }
}

u32 CmdqProcReg32R(Reg32_t *reg)
{
    return (reg->H << 16) | reg->L;
}

static void _CmdqStatProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqInterfacePriv_t *pstPriv;
    DrvCmdqStatKickHist_t *pstHist;
    ss_miu_addr_t phyStart;
    ss_miu_addr_t phyEnd;
    ss_miu_addr_t phyWrite;
    ss_miu_addr_t phyRead;
    ss_miu_addr_t phyKick;
    MI_BOOL bOverwritten;
    u32 u32BufDepth;
    u32 u32SramPtr;
    u32 u32CmdCnt;
    u32 u32Last;
    u32 u32Id;
    u32 i;

    for (u32Id = 0; u32Id < CMDQ_DBG_NUM; u32Id++)
    {
        pstPriv = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[u32Id];
        pstHist = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdqStatInfo[u32Id].stKickHist;
        if (!pstPriv->bUsed)
        {
            continue;
        }
        CamProcSeqPrintf(m, "[CMDQ_%d]\n", u32Id);
        u32Last = (pstHist->nCurrIdx ? pstHist->nCurrIdx : pstHist->nMaxHistCount) - 1;
        CamProcSeqPrintf(m, "  Kick History: (curr-max):(%d-%d)\n", pstHist->nCurrIdx, pstHist->nMaxHistCount);
        phyStart = pstPriv->tCmdqInfo.pBufStart;
        phyEnd = pstPriv->tCmdqInfo.pBufEnd;
        phyWrite = pstPriv->tCmdqInfo.pBufWrite;
        phyRead = (ss_miu_addr_t)HAL_CMDQ_GetInternalApis()->hal_cmdq_ReadPointer(u32Id) << 4;
        u32BufDepth = (u32)(phyEnd - phyStart) / 8;
        u32SramPtr = HAL_CMDQ_GetInternalApis()->Hal_cmdq_BuffReadPointer(u32Id);
        CamProcSeqPrintf(m, "    - buffer depth: %ld cmds\n", u32BufDepth);
        CamProcSeqPrintf(m, "    - s,e,w,r: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", phyStart, phyEnd, phyWrite, phyRead);
        CamProcSeqPrintf(m, "    - sram w,r: %03d, %03d\n", u32SramPtr & 0x7f, (u32SramPtr >> 16) & 0x7);
        bOverwritten = FALSE;
        u32CmdCnt = 0;
        i = u32Last;
        do
        {
            CamProcSeqPrintf(m, "    [%d]: 0x%08llx -> %6d cmds @ %ld.%ld\n", i, pstHist->BufLastFireWrite[i], pstHist->BufLastFireCount[i], (u32)pstHist->stTimeStampFire[i].nSec, (u32)pstHist->stTimeStampFire[i].nNanoSec);
            if (pstHist->BufLastFireCount[i] != 0)
            {
                if (pstHist->BufLastFireCount[i] + u32CmdCnt > u32BufDepth || bOverwritten)
                {
                    CamProcSeqPrintf(m, "\t\x1b[35m - Buffer has been overwritten - \x1b[m\n");
                    bOverwritten = TRUE;
                }
                else
                {
                    phyKick = pstHist->BufLastFireWrite[i] - pstHist->BufLastFireCount[i] * 8;
                    if (phyKick < phyStart)
                    {
                        _CmdqDumpCommand(pstPriv, m, phyKick + (phyEnd - phyStart), phyEnd);
                        phyKick = phyStart;
                    }
                    _CmdqDumpCommand(pstPriv, m, phyKick, pstHist->BufLastFireWrite[i]);
                    u32CmdCnt += pstHist->BufLastFireCount[i];
                }
            }
            i = (i ? i : pstHist->nMaxHistCount) - 1;
        } while (i != u32Last);
        CamProcSeqPrintf(m, "  CMD statistics:\n");
        for (i = 0; i < E_DRVCMDQSTAT_CMDTYPE_MAX; i++)
        {
            CamProcSeqPrintf(m, "    %10s: %6d\n", g_drvCmdqCmdStr[i], g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdqStatInfo[u32Id].stCmdCount.nCmdCount[i]);
        }
    }
}
