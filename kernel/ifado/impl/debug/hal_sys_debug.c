#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "mi_common_datatype.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../sys/hal_common/hal_cmdq_internal.h"
#include "hal_debug.h"

extern MI_SYS_ModRefDbgParam_t *g_pstSysModRefDbgParam;

u32 CmdqProcReg32R(Reg32_t *reg);
static void *_CmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, ss_miu_addr_t PhyBufAddr);
static void _CmdqDbglvlProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqDbglvlProcWrite(char *pBuf, int nLen, void *v);
static void _CmdqDumpHalRegProcShow(CamProcSeqFile_t *m, void *v, u32 eIpNum);
static void _CmdqDumpCtxProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqDumpFinalCmdProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqDumpAllCmdProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqDumpAllBufProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqDumpAllProcWrite(char *pBuf, int nLen, void *v);
static void _CmdqDumpAllBufProcWrite(char *pBuf, int nLen, void *v);
static void _CmdqIrqEvtProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqIrqEvtProcWrite(char *pBuf, int nLen, void *v);
static void _CmdqStatParseCmd(CamProcSeqFile_t *m, u16 *pCmdPoint);
static void _CmdqDumpCommand(CmdqInterfacePriv_t *pPrivData, CamProcSeqFile_t *m, ss_miu_addr_t pPhyStart, ss_miu_addr_t pPhyEnd);
static void _CmdqStatProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqStatProcWrite(char *pBuf, int nLen, void *v);
static void _CmdqRunPosProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqRunPosProcWrite(char *pBuf, int nLen, void *v);
static void _CmdqTimeoutProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqTimeoutProcWrite(char *pBuf, int nLen, void *v);
static void _CmdqPeakCmdProcShow(CamProcSeqFile_t *m, void *v);
static void _CmdqPeakCmdlProcWrite(char *pBuf, int nLen, void *v);

u32 g_initCmdqProc;

u32 g_cmdqDumEngine;

u32 g_cmdqPara[4];

u32 g_cmdqProcTimeoutPara[2];

CamProcEntry_t *g_pRootCmdqDir;

static char g_drvCmdqCmdStr[][10] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ", "X32_DATA", "X32_MASK", "INVALID"};

static void _CmdqPeakCmdProcShow(CamProcSeqFile_t *m, void *v)
{
    if (g_cmdqDumEngine > 3)
    {
        CamOsPrintf("[CMDQ]CMDQ num is ill(%d)\n", g_cmdqDumEngine);
        return;
    }
    if (g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[g_cmdqDumEngine].bUsed != 0)
    {
        CamOsPrintf("[CMDQ_%d] Peak cmd num : %lu \n", g_cmdqDumEngine, g_pstSysModRefDbgParam->pstCmdqDbgParam->g_u32PeakCmdNum[g_cmdqDumEngine]);
        return;
    }
    return;
}

static void *_CmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, ss_miu_addr_t PhyBufAddr)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    void *pVal;
    MS_BOOL bVal;

    u32Val4 = (u32)(PhyBufAddr >> 0x20);
    u32Val3 = (u32)PhyBufAddr;
    if (pPrivData == (CmdqInterfacePriv_t *)0)
    {
        CamOsPrintf("%s priv data error\n", __FUNCTION__);
        pVal = (void *)0;
    }
    else
    {
        u32Val = (u32)(pPrivData->tCmdqBuf).BufPhy;
        u32Val2 = *(u32 *)((int)&(pPrivData->tCmdqBuf).BufPhy + 4);
        bVal = u32Val2 <= u32Val4;
        if (u32Val4 == u32Val2)
        {
            bVal = u32Val <= u32Val3;
        }
        if (bVal)
        {
            pVal = (void *)((int)(pPrivData->tCmdqBuf).BufVir + (u32Val3 - u32Val));
        }
        else
        {
            pVal = (void *)0;
            CamOsPrintf("%s phy addr is ill(0x%08llx-0x%08llx)\n", __FUNCTION__, ((u64)(u32Val4) << 32 | (u32)(u32Val3)), ((u64)(u32Val2) << 32 | (u32)(u32Val)));
        }
    }
    return pVal;
}

static void _CmdqSelectEngine(char *pBuf, int nLen, const char *szAllNote)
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
        g_cmdqDumEngine = 4;
    }
    else if (u32Engine > 3)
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
    s32 sts32;
    char *szFmt;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    char cVals[32];

    u32Val = 0;
    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x1c);
    u32Val2 = 0;
    u32Val3 = 0;
    if (nLen > 0x1e)
    {
        nLen = 0x1f;
    }
    u32Val4 = 0;
    CamOsMemcpy(cVals, pBuf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%li%li%li", &u32Val2, &u32Val3, &u32Val4);
    if (sts32 == 0)
    {
        CamOsPrintf("[CMDQ PROC] Try to use -> echo [channel][mode][cmd_num] > /proc/cmdq/runpos \n");
        CamOsPrintf("[CMDQ PROC] channel:   0 ~ %d \n", 3);
        CamOsPrintf("[CMDQ PROC] mode:      0 ~ 2 \n");
        CamOsPrintf("[CMDQ PROC] cmd_num:   for mode 0, mode 1 \n");
        CamOsPrintf("[CMDQ PROC] mode 0:    CMD Before Running Pointer \n");
        CamOsPrintf("[CMDQ PROC] mode 1:    CMD After Running Pointer \n");
        szFmt = "[CMDQ PROC] mode 2:    Running Pointer - Write Pointer\n";
    }
    else
    {
        if (sts32 < 4)
        {
            for (; (int)u32Val < sts32; u32Val++)
            {
                if (u32Val == 0)
                {
                    g_cmdqPara[0] = u32Val2;
                    if (u32Val2 > 3)
                    {
                        g_cmdqPara[0] = u32Val;
                        CamOsPrintf("[CMDQ PROC] CMDQ channel is invalid %lu, Set to 0 \n", u32Val2);
                    }
                }
                else if (u32Val == 1)
                {
                    g_cmdqPara[1] = u32Val3;
                }
                else
                {
                    g_cmdqPara[2] = u32Val4;
                }
            }
            return;
        }
        szFmt = "[CMDQ PROC] Too many parameter ! Try to use -> echo [channel][mode][cmd_num] > /proc/cmdq/runpos \n";
    }
    CamOsPrintf(szFmt);
    return;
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
    s32 sts32;
    u32 u32Val;
    char cVals[12];

    memcpy(cVals, "0x000000", 8);
    if (nLen > 10)
    {
        nLen = 11;
    }
    memcpy(cVals + 8, "00\n", 4);
    CamOsMemcpy(cVals, pBuf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%li", &u32Val);
    if (sts32 == 1)
    {
        g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqDbgLvl = u32Val;
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _CmdqTimeoutProcWrite(char *pBuf, int nLen, void *v)
{
    u32 u32Val;
    s32 sts32;
    char *szFmt;
    HAL_CMDQ_internal_apis_t *pVal;
    u32 u32Val2;
    DrvCmdqDbgParam_t *pVal2;
    u32 u32Val3;
    u32 u32Val4;
    char cVals[32];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x1c);
    u32Val3 = 0;
    u32Val4 = 0;
    if (nLen > 0x1e)
    {
        nLen = 0x1f;
    }
    CamOsMemcpy(cVals, pBuf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%li%li", &u32Val3, &u32Val4);
    CamOsPrintf("\n");
    u32Val = u32Val3;
    if (1 < sts32 - 1U)
    {
        CamOsPrintf("[CMDQ PROC] echo [channel][timeout] > /proc/mi_modules/mi_sys/debug_hal/timeout \n");
        CamOsPrintf("[CMDQ PROC] channel:   0 ~ %d \n", 3);
        CamOsPrintf("[CMDQ PROC] timeout:   Unit: ns, Max: 2.475 secs \n");
        return;
    }
    if (u32Val3 < 4)
    {
        CamOsPrintf("[CMDQ PROC] CMDQ channel %lu is selected.\n", u32Val3);
        g_cmdqProcTimeoutPara[0] = u32Val3;
        pVal2 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
        if (pVal2->g_drvCmdPriv[u32Val].bUsed == 0)
        {
            CamOsPrintf("[CMDQ PROC] CMDQ channel %lu is not yet used.\n", u32Val);
        }
        u32Val2 = u32Val4;
        if (sts32 != 2)
        {
            return;
        }
        pVal = HAL_CMDQ_GetInternalApis();
        sts32 = pVal->mhal_cmdq_SetTimeoutByPriv(pVal2->g_drvCmdPriv + u32Val, u32Val2);
        if (sts32 < 0)
        {
            CamOsPrintf("[CMDQ PROC] CMDQ channel %lu set timeout %lu failed !\n", u32Val, u32Val2);
            return;
        }
        szFmt = "[CMDQ PROC] Set timeout: %lu \n";
    }
    else
    {
        szFmt = "[CMDQ PROC] CMDQ channel %lu is invalid !\n";
        u32Val2 = u32Val3;
    }
    CamOsPrintf(szFmt, u32Val2);
    return;
}

static void _CmdqIrqEvtProcWrite(char *pBuf, int nLen, void *v)
{
    u16 u16Val;
    s32 sts32;
    HAL_CMDQ_internal_apis_t *pVal;
    u32 u32Val;
    u32 u32Val2;
    DrvCmdqDbgParam_t *pVal2;
    int s32Val;
    int s32Val2;
    char cVals[12];

    s32Val = 0;
    memcpy(cVals, "0x000000", 8);
    if (nLen > 10)
    {
        nLen = 11;
    }
    memcpy(cVals + 8, "00\n", 4);
    CamOsMemcpy(cVals, pBuf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%x", &s32Val2);
    if (sts32 == 1)
    {
        do
        {
            pVal2 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
            if (pVal2->g_drvCmdPriv[s32Val].bUsed != 0)
            {
                pVal = HAL_CMDQ_GetInternalApis();
                u16Val = pVal->hal_cmdq_GetIsrMsk((u32)pVal2->g_drvCmdPriv[s32Val].CmdqIpId);
                if (s32Val2 << 0x1f < 0)
                {
                    u32Val = u16Val | 0x100;
                }
                else
                {
                    u32Val = u16Val & 0xfffffeff;
                }
                if (s32Val2 << 0x1e < 0)
                {
                    u32Val2 = u32Val | 0x200;
                }
                else
                {
                    u32Val2 = u32Val & 0xfffffdff;
                }
                pVal = HAL_CMDQ_GetInternalApis();
                pVal->hal_cmdq_SetIsrMsk((u32)pVal2->g_drvCmdPriv[s32Val].CmdqIpId, u32Val2);
                pVal = HAL_CMDQ_GetInternalApis();
                u16Val = pVal->hal_cmdq_GetIsrMsk((u32)pVal2->g_drvCmdPriv[s32Val].CmdqIpId);
                pVal2->g_drvCmdPriv[s32Val].u16CmdqBackIrqMask = u16Val;
            }
            s32Val++;
        } while (s32Val != 4);
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _CmdqDumpFinalCmdProcShow(CamProcSeqFile_t *m, void *v)
{
    HAL_CMDQ_internal_apis_t *pVal;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    int s32Val;
    DrvCmdqDbgParam_t *pVal2;

    s32Val = 0;
    do
    {
        pVal2 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
        if (pVal2->g_drvCmdPriv[s32Val].bUsed != 0)
        {
            pVal = HAL_CMDQ_GetInternalApis();
            u32Val = pVal->Hal_cmdq_ErrorCommand((u32)pVal2->g_drvCmdPriv[s32Val].CmdqIpId, 0);
            pVal = HAL_CMDQ_GetInternalApis();
            u32Val2 = pVal->Hal_cmdq_ErrorCommand((u32)pVal2->g_drvCmdPriv[s32Val].CmdqIpId, 0x10000);
            pVal = HAL_CMDQ_GetInternalApis();
            u32Val3 = pVal->Hal_cmdq_ErrorCommand((u32)pVal2->g_drvCmdPriv[s32Val].CmdqIpId, 0x20000);
            pVal = HAL_CMDQ_GetInternalApis();
            u32Val4 = pVal->Hal_cmdq_ErrorCommand((u32)pVal2->g_drvCmdPriv[s32Val].CmdqIpId, 0x30000);
            pVal = HAL_CMDQ_GetInternalApis();
            pVal->mhal_cmdq_AnalysisCrashCommand(pVal2->g_drvCmdPriv + s32Val, u32Val4, u32Val3, u32Val2, u32Val, 0x01);
        }
        s32Val++;
    } while (s32Val != 4);
    return;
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
    if (g_cmdqProcTimeoutPara[0] < 4)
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
    return;
}

static void _CmdqStatParseCmd(CamProcSeqFile_t *m, u16 *pCmdPoint)
{
    u32 u32Addr = ((pCmdPoint[3] & 0xff) << 16) + pCmdPoint[2];
    u32 u32Bank = u32Addr >> 7;
    u32 u32Offset = u32Addr & 0x7f;

    switch (pCmdPoint[3] >> 8)
    {
        case 0x00:
            CamProcSeqPrintf(m, "\t\x1b[32m        %10s\x1b[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_NULL]);
            break;
        case 0x10:
        case 0x11:
        case 0x12:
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

static void _CmdqRunPosProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqQueInfor_t *pVal;
    ss_miu_addr_t PhyBufAddr;
    ss_miu_addr_t PhyBufAddr_00;
    ss_miu_addr_t stssmiuaddr;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    HAL_CMDQ_internal_apis_t *pVal2;
    u32 u32Val4;
    u32 u32Val5;
    u16 *pu16Val;
    u16 *pu16Val2;
    u16 *pu16Val3;
    void *pVal3;
    u16 *pu16Val4;
    char *fmt;
    int s32Val;
    u32 u32Val6;
    u32 u32Val7;
    DrvCmdqDbgParam_t *pVal4;
    u32 u32Val8;
    u32 u32Val9;
    u32 u32Val10;
    u32 u32Val11;
    u32 u32Val12;
    u32 u32Val13;
    ss_miu_addr_t *pVal5;
    int s32Val2;
    u32 u32Val14;
    u32 u32Val15;
    CmdqInterfacePriv_t *pPrivData;
    MS_BOOL bVal;
    u16 *pu16Val5;
    u32 u32Val16;
    u32 u32Val17;
    u16 *pu16Val6;
    u32 u32Val18;
    u32 u32Val19;

    CamProcSeqPrintf(m, "-------------------------------------\n");
    u32Val3 = g_cmdqPara[2];
    u32Val2 = g_cmdqPara[1];
    u32Val = g_cmdqPara[0];
    if (g_cmdqPara[0] > 4)
    {
        fmt = "[CMDQ PROC] Channel num is invalid (%d)\n";
        CamProcSeqPrintf(m, fmt, g_cmdqPara[0]);
        return;
    }
    if (g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[g_cmdqPara[0]].bUsed == 0)
    {
        fmt = "[CMDQ PROC] CMDQ[%d] is not using\n";
        CamProcSeqPrintf(m, fmt, g_cmdqPara[0]);
        return;
    }
    if (g_cmdqPara[2] == 0)
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d] command number is invalid (%d)\n", g_cmdqPara[0], 0);
        return;
    }
    CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d]\n", g_cmdqPara[0]);
    pVal4 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
    pVal5 = &pVal4->g_drvCmdPriv[u32Val].tCmdqInfo.pBufWrite;
    pVal = &pVal4->g_drvCmdPriv[u32Val].tCmdqInfo;
    u32Val6 = (u32)pVal->pBufStart;
    s32Val2 = *(int *)((int)&pVal4->g_drvCmdPriv[u32Val].tCmdqInfo.pBufStart + 4);
    PhyBufAddr = pVal->pBufStart;
    u32Val5 = (u32)pVal4->g_drvCmdPriv[u32Val].tCmdqInfo.pBufEnd;
    u32Val7 = u32Val5 + 8;
    u32Val8 = *(int *)((int)&pVal4->g_drvCmdPriv[u32Val].tCmdqInfo.pBufEnd + 4) +
              (u32)(u32Val5 > 0xfffffff7);
    stssmiuaddr = *pVal5;
    u32Val9 = *(u32 *)((int)&pVal4->g_drvCmdPriv[u32Val].tCmdqInfo.pBufWrite + 4);
    PhyBufAddr_00 = *pVal5;
    pVal2 = HAL_CMDQ_GetInternalApis();
    u32Val4 = pVal2->hal_cmdq_ReadPointer(u32Val);
    u32Val10 = u32Val4 >> 0x1c;
    u32Val11 = u32Val4 * 0x10;
    pVal2 = HAL_CMDQ_GetInternalApis();
    u32Val4 = pVal2->Hal_cmdq_BuffReadPointer(u32Val);
    u32Val15 = u32Val4 & 0xff;
    pVal2 = HAL_CMDQ_GetInternalApis();
    u32Val4 = pVal2->Hal_cmdq_BuffReadPointer(u32Val);
    s32Val = 0;
    u32Val5 = (u32Val4 & 0xffffff) >> 0x10;
    if (u32Val15 != u32Val5)
    {
        if (u32Val5 == 0)
        {
            u32Val5 = 0xff;
            s32Val = 0;
        }
        else
        {
            bVal = u32Val5 != 0;
            u32Val5--;
            s32Val = bVal - 1;
        }
        bVal = s32Val == 0;
        if (s32Val == 0)
        {
            bVal = u32Val5 <= u32Val15;
        }
        if (!bVal)
        {
            u32Val12 = (u32Val15 + 0x100) - u32Val5;
            s32Val = ((u32)(u32Val15 > 0xfffffeff) - s32Val) - (u32)(u32Val15 + 0x100 < u32Val5);
            goto next;
        }
    }
    u32Val12 = u32Val15 - u32Val5;
    s32Val = -(u32)(u32Val15 < u32Val5) - s32Val;
next:
    u32Val5 = s32Val2 + (u32)(u32Val6 > 0xffffffef);
    bVal = u32Val5 <= u32Val10;
    if (u32Val10 == u32Val5)
    {
        bVal = u32Val6 + 0x10 <= u32Val11;
    }
    u32Val5 = u32Val8;
    u32Val19 = u32Val7;
    if (bVal)
    {
        u32Val5 = (u32Val10 - 1) + (u32)(u32Val11 > 15);
        u32Val19 = u32Val11 - 0x10;
    }
    u32Val14 = s32Val << 4 | u32Val12 >> 0x1c;
    u32Val15 = u32Val12 * 0x10;
    u32Val13 = u32Val14 + s32Val2 + (u32)((u32)((u32Val15) + (u32Val6)) < (u32)(u32Val15));
    bVal = u32Val13 <= u32Val5;
    if (u32Val5 == u32Val13)
    {
        bVal = u32Val15 + u32Val6 <= u32Val19;
    }
    if (bVal)
    {
        u32Val12 = u32Val12 * -0x10;
        s32Val = (u32Val5 - u32Val14) - (u32)(u32Val19 < u32Val15);
    }
    else
    {
        u32Val13 = (u32Val7 - u32Val6) + 8;
        u32Val12 = u32Val13 + u32Val12 * -0x10;
        s32Val = (((((u32Val8 - s32Val2) - (u32)(u32Val7 < u32Val6)) + (u32)(0xfffffff7 < u32Val7 - u32Val6)) - u32Val14) - (u32)(u32Val13 < u32Val15)) + u32Val5 + ((u32)((u32Val12) + (u32Val19)) < (u32)(u32Val12));
    }
    CamProcSeqPrintf(m, "[CMDQ PROC] s,e,w,r,run_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", ((u64)(s32Val2) << 32 | (u32)(u32Val6)), ((u64)(u32Val8) << 32 | (u32)(u32Val7)), ((u64)(u32Val9) << 32 | (u32)((int)stssmiuaddr)), ((u64)(u32Val10) << 32 | (u32)(u32Val11)), ((u64)(s32Val) << 32 | (u32)(u32Val19 + u32Val12)));
    pPrivData = g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv + u32Val;
    pu16Val = _CmdqTransPhyBuf2VirBuf(pPrivData, PhyBufAddr);
    pu16Val2 = _CmdqTransPhyBuf2VirBuf(pPrivData, ((u64)(u32Val8) << 32 | (u32)(u32Val7)));
    pu16Val3 = _CmdqTransPhyBuf2VirBuf(pPrivData, PhyBufAddr_00);
    pVal3 = _CmdqTransPhyBuf2VirBuf(pPrivData, ((u64)(u32Val10) << 32 | (u32)(u32Val11)));
    pu16Val4 = _CmdqTransPhyBuf2VirBuf(pPrivData, ((u64)(s32Val) << 32 | (u32)(u32Val19 + u32Val12)));
    if ((((pu16Val == (u16 *)0) || (pu16Val2 == (u16 *)0)) || (pu16Val3 == (u16 *)0)) || ((pVal3 == (void *)0 || (pu16Val4 == (u16 *)0))))
    {
        CamProcSeqPrintf(m, "[CMDQ PROC] Pointer is invalid ! vs,ve,vw,vr,vrun_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", (u64)(pu16Val), (u64)(pu16Val2), (u64)(pu16Val3), (u64)(pVal3), (u64)(pu16Val4));
    }
    else
    {
        u32Val18 = 0;
        u32Val17 = 0;
        u32Val16 = 0;
        u32Val9 = 0;
        pu16Val5 = pu16Val3;
        pu16Val6 = pu16Val4;
        CamProcSeqPrintf(m, "[CMDQ PROC] vs,ve,vw,vr,vrun_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", (u64)(pu16Val), (u64)(pu16Val2), (u64)(pu16Val3), (u64)(pVal3), (u64)(pu16Val4));
        u32Val5 = (u32Val7 - u32Val6) + 8 >> 3;
        CamProcSeqPrintf(m, "[CMDQ PROC] Buffer depth: %ld cmds\n", u32Val5);
        if (u32Val5 < u32Val3)
        {
            CamProcSeqPrintf(m, "[CMDQ PROC] CMDQ[%d] command number (%d) is larger than buffer size (%d) \n", g_cmdqPara[0], u32Val3, u32Val5);
        }
        else
        {
            CamProcSeqPrintf(m, "[CMDQ PROC] Deubg Mode %d\n", u32Val2);
            if (u32Val2 == 0)
            {
                if ((u32)((int)pu16Val4 + (8 - (int)pu16Val)) < u32Val3 << 3)
                {
                    for (pu16Val3 = (u16 *)((int)pu16Val4 + ((u32Val3 * -8 + 0x10) - (int)pu16Val) + (int)pu16Val2); pu16Val3 <= pu16Val2; pu16Val3 += 4)
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val3, (u32)pu16Val3[3], (u32)pu16Val3[2], (u32)pu16Val3[1], (u32)*pu16Val3);
                        _CmdqStatParseCmd(m, pu16Val3);
                    }
                    for (; pu16Val <= pu16Val4; pu16Val += 4)
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val, (u32)pu16Val[3], (u32)pu16Val[2], (u32)pu16Val[1], (u32)*pu16Val);
                        _CmdqStatParseCmd(m, pu16Val);
                    }
                }
                else
                {
                    pu16Val = pu16Val4 + u32Val3 * -4;
                    while (pu16Val2 = pu16Val + 4, pu16Val2 <= pu16Val4)
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val2, (u32)pu16Val[7], (u32)pu16Val[6], (u32)pu16Val[5], (u32)*pu16Val2);
                        _CmdqStatParseCmd(m, pu16Val2);
                        pu16Val = pu16Val2;
                    }
                }
            }
            else if (u32Val2 == 1)
            {
                s32Val = (int)pu16Val2 - (int)pu16Val4;
                if (s32Val + 8U < u32Val3 << 3)
                {
                    for (; pu16Val4 <= pu16Val2; pu16Val4 += 4)
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val4, (u32)pu16Val4[3], (u32)pu16Val4[2], (u32)pu16Val4[1], (u32)*pu16Val4);
                        _CmdqStatParseCmd(m, pu16Val4);
                    }
                    pu16Val4 = (u16 *)(((u32Val3 * 8 + -0x10) - s32Val) + (int)pu16Val);
                    for (; pu16Val <= pu16Val4; pu16Val += 4)
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val, (u32)pu16Val[3], (u32)pu16Val[2], (u32)pu16Val[1], (u32)*pu16Val);
                        _CmdqStatParseCmd(m, pu16Val);
                    }
                }
                else
                {
                    pu16Val = pu16Val4 + u32Val3 * 4 + -4;
                    for (; pu16Val4 <= pu16Val; pu16Val4 += 4)
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val4, (u32)pu16Val4[3], (u32)pu16Val4[2], (u32)pu16Val4[1], (u32)*pu16Val4);
                        _CmdqStatParseCmd(m, pu16Val4);
                    }
                }
            }
            else if (u32Val2 == 2)
            {
                if (pu16Val3 < pu16Val4)
                {
                    for (; pu16Val4 <= pu16Val2; pu16Val4 += 4)
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val4, (u32)pu16Val4[3], (u32)pu16Val4[2], (u32)pu16Val4[1], (u32)*pu16Val4);
                        _CmdqStatParseCmd(m, pu16Val4);
                    }
                    for (; pu16Val <= pu16Val3; pu16Val += 4)
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val, (u32)pu16Val[3], (u32)pu16Val[2], (u32)pu16Val[1], (u32)*pu16Val);
                        _CmdqStatParseCmd(m, pu16Val);
                    }
                }
                else
                {
                    do
                    {
                        CamProcSeqPrintf(m, "\t \x1b[35m [0x%08lx]: %04x, %04x, %04x, %04x \x1b[m\n", pu16Val4, (u32)pu16Val4[3], (u32)pu16Val4[2], (u32)pu16Val4[1], (u32)*pu16Val4);
                        pu16Val = pu16Val4 + 4;
                        _CmdqStatParseCmd(m, pu16Val4);
                        pu16Val4 = pu16Val;
                    } while (pu16Val <= pu16Val3);
                }
            }
        }
    }
    return;
}

static void _CmdqDumpAllBufProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqInterfacePriv_t *pVal;
    u16 *pu16Val;
    u16 *pu16Val2;
    HAL_CMDQ_internal_apis_t *pVal2;
    u16 *pu16Val3;
    int s32Val;
    CmdqInterfacePriv_t *pPrivData;
    DrvCmdqDbgParam_t *pVal3;

    if (g_cmdqDumEngine == 4)
    {
        s32Val = 0;
        pVal3 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
        pu16Val3 = pVal3->g_drvCmdPriv[0].tCmdqBuf.BufVir;
        CamProcSeqPrintf(m, "[CMDQ_all]\x1b[35mpCmdPoint: %08lx, size: %08lx \x1b[m\n", pu16Val3, 0x100000);
        for (; pu16Val3 < (u16 *)((int)pVal3->g_drvCmdPriv[0].tCmdqBuf.BufVir + 0x100000); pu16Val3 += 4)
        {
            CamProcSeqPrintf(m, "[CMDQ_all]\x1b[35mCommand[%d]: %04x, %04x, %04x, %04x \x1b[m\n", s32Val, (u32)*pu16Val3, (u32)pu16Val3[1], (u32)pu16Val3[2], (u32)pu16Val3[3]);
            s32Val++;
        }
    }
    else
    {
        if (g_cmdqDumEngine > 4)
        {
            CamOsPrintf("[CMDQ]CMDQ num is ill(%d)\n", g_cmdqDumEngine);
            return;
        }
        pVal3 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
        if (pVal3->g_drvCmdPriv[g_cmdqDumEngine].bUsed != 0)
        {
            pPrivData = pVal3->g_drvCmdPriv + g_cmdqDumEngine;
            pVal = pVal3->g_drvCmdPriv + g_cmdqDumEngine;
            pu16Val = _CmdqTransPhyBuf2VirBuf(pPrivData, pVal3->g_drvCmdPriv[g_cmdqDumEngine].tCmdqInfo.pBufStart);
            pu16Val2 = _CmdqTransPhyBuf2VirBuf(pPrivData, (pVal->tCmdqInfo).pBufEnd);
            CamOsPrintf("[CMDQ(%d)]show all-area,[pVirStartBufwrite=(0x%lx)] [pVirEndBufwrite=(0x%lx)] \n", g_cmdqDumEngine, pu16Val, pu16Val2);
            for (; pu16Val < pu16Val2; pu16Val += 4)
            {
                pVal2 = HAL_CMDQ_GetInternalApis();
                pVal2->mhal_cmdq_AnalysisCrashCommand(pPrivData, (u32)pu16Val[3], (u32)pu16Val[2], (u32)pu16Val[1], (u32)*pu16Val, 0x01);
            }
        }
    }
    return;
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
    return;
}

static void _CmdqIrqEvtProcShow(CamProcSeqFile_t *m, void *v)
{
    u16 u16Val;
    HAL_CMDQ_internal_apis_t *pVal;
    int s32Val;
    DrvCmdqDbgParam_t *pVal2;

    s32Val = 0;
    do
    {
        pVal2 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
        if (pVal2->g_drvCmdPriv[s32Val].bUsed != 0)
        {
            pVal = HAL_CMDQ_GetInternalApis();
            u16Val = pVal->hal_cmdq_GetIsrMsk((u32)pVal2->g_drvCmdPriv[s32Val].CmdqIpId);
            CamProcSeqPrintf(m, "[CMDQ_%d] IrqMask: %04x\n", s32Val, (u32)u16Val);
        }
        s32Val++;
    } while (s32Val != 4);
    CamProcSeqPrintf(m, "[CMDQ_%d] echo cmdqId Mask (0x1:timeout 0x2:invalid command)\n", g_cmdqDumEngine);
    return;
}

static void _CmdqDumpAllCmdProcShow(CamProcSeqFile_t *m, void *v)
{
    CmdqInterfacePriv_t *pVal;
    u32 u32Val;
    char *szFmt;
    u16 *pu16Val;
    u32 u32Val2;
    u16 *pu16Val2;
    u16 *pu16Val3;
    u16 *pu16Val4;
    HAL_CMDQ_internal_apis_t *pVal2;
    u16 *pu16Val5;
    int s32Val;
    CmdqInterfacePriv_t *pPrivData;
    DrvCmdqDbgParam_t *pVal3;

    u32Val = g_cmdqDumEngine;
    if (g_cmdqDumEngine == 4)
    {
        s32Val = 0;
        pVal3 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
        pu16Val5 = pVal3->g_drvCmdPriv[0].tCmdqBuf.BufVir;
        CamProcSeqPrintf(m, "[CMDQ_all]\x1b[35mpCmdPoint: %08lx, size: %08lx \x1b[m\n", pu16Val5, 0x100000);
        for (; pu16Val5 < (u16 *)((int)pVal3->g_drvCmdPriv[0].tCmdqBuf.BufVir + 0x100000); pu16Val5 += 4)
        {
            CamProcSeqPrintf(m, "[CMDQ_all]\x1b[35mCommand[%d]: %04x, %04x, %04x, %04x \x1b[m\n", s32Val, (u32)*pu16Val5, (u32)pu16Val5[1], (u32)pu16Val5[2], (u32)pu16Val5[3]);
            s32Val++;
        }
    }
    else
    {
        if (g_cmdqDumEngine > 4)
        {
            szFmt = "[CMDQ]CMDQ num is ill(%d)\n";
            CamOsPrintf(szFmt, g_cmdqDumEngine);
            return;
        }
        pVal3 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
        if (pVal3->g_drvCmdPriv[g_cmdqDumEngine].bUsed != 0)
        {
            pPrivData = pVal3->g_drvCmdPriv + g_cmdqDumEngine;
            pVal = pVal3->g_drvCmdPriv + g_cmdqDumEngine;
            pu16Val = _CmdqTransPhyBuf2VirBuf(pPrivData, pVal3->g_drvCmdPriv[g_cmdqDumEngine].tCmdqInfo.pBufStart);
            u32Val2 = (u32)(pVal->tCmdqInfo).pBufLastFireWriteHw;
            s32Val = *(int *)((int)&pVal3->g_drvCmdPriv[u32Val].tCmdqInfo.pBufLastFireWriteHw + 4);
            pu16Val2 = pu16Val;
            if (u32Val2 != 0 || s32Val != 0)
            {
                pu16Val2 = _CmdqTransPhyBuf2VirBuf(pPrivData, ((u64)(s32Val << 4 | u32Val2 >> 0x1c) << 32 | (u32)(u32Val2 << 4)));
            }
            pu16Val3 = _CmdqTransPhyBuf2VirBuf(pPrivData, pVal3->g_drvCmdPriv[u32Val].tCmdqInfo.pBufEnd);
            u32Val2 = (u32)pVal3->g_drvCmdPriv[u32Val].tCmdqInfo.pBufFireWriteHw;
            s32Val = *(int *)((int)&pVal3->g_drvCmdPriv[u32Val].tCmdqInfo.pBufFireWriteHw + 4);
            if (u32Val2 == 0 && s32Val == 0)
            {
                szFmt = "[CMDQ]CMDQ(%d) no fire yet\n";
                CamOsPrintf(szFmt, g_cmdqDumEngine);
                return;
            }
            pu16Val4 = _CmdqTransPhyBuf2VirBuf(pPrivData, ((u64)(s32Val << 4 | u32Val2 >> 0x1c) << 32 | (u32)(u32Val2 << 4)));
            if (pu16Val2 < pu16Val4)
            {
                do
                {
                    pVal2 = HAL_CMDQ_GetInternalApis();
                    pu16Val = pu16Val2 + 4;
                    pVal2->mhal_cmdq_AnalysisCrashCommand(pPrivData, (u32)pu16Val2[3], (u32)pu16Val2[2], (u32)pu16Val2[1], (u32)*pu16Val2, 0x01);
                    pu16Val2 = pu16Val;
                } while (pu16Val < pu16Val4);
            }
            else if (pu16Val2 != pu16Val4)
            {
                for (; pu16Val2 < pu16Val3; pu16Val2 += 4)
                {
                    pVal2 = HAL_CMDQ_GetInternalApis();
                    pVal2->mhal_cmdq_AnalysisCrashCommand(pPrivData, (u32)pu16Val2[3], (u32)pu16Val2[2], (u32)pu16Val2[1], (u32)*pu16Val2, 0x01);
                }
                for (; pu16Val < pu16Val4; pu16Val += 4)
                {
                    pVal2 = HAL_CMDQ_GetInternalApis();
                    pVal2->mhal_cmdq_AnalysisCrashCommand(pPrivData, (u32)pu16Val[3], (u32)pu16Val[2], (u32)pu16Val[1], (u32)*pu16Val, 0x01);
                }
            }
        }
    }
    return;
}

static void _CmdqDbglvlProcShow(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "0:disbale 1: lv1 2:lv2 4:lv3 7:all\n");
    CamProcSeqPrintf(m, "dbglvl = 0x%08x\n", g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqDbgLvl);
    return;
}

static void _CmdqStatProcWrite(char *pBuf, int nLen, void *v)
{
    s32 sts32;
    char *szFmt;
    DrvCmdqDbgParam_t *pVal;
    char *pcVal;
    char cVals[12];

    memcpy(cVals, "0x000000", 8);
    if (nLen > 10)
    {
        nLen = 11;
    }
    memcpy(cVals + 8, "00\n", 4);
    CamOsMemcpy(cVals, pBuf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%x", &pcVal);
    if (sts32 == 1)
    {
        if (pcVal < (char *)4)
        {
            pVal = g_pstSysModRefDbgParam->pstCmdqDbgParam;
            if (pVal->g_drvCmdPriv[(int)pcVal].bUsed != 0)
            {
                CamOsPrintf("[CMDQ_%d] Reset cmdq statistics.\n", (u32)pVal->g_drvCmdPriv[(int)pcVal].CmdqIpId);
                CamOsMemset(g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdqStatInfo + pVal->g_drvCmdPriv[(int)pcVal].CmdqIpId, 0, 0x120);
                CamOsMemset(&g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdqStatInfo[pVal->g_drvCmdPriv[(int)pcVal].CmdqIpId].stCmdCount, 0, 0x20);
                g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdqStatInfo
                    [pVal->g_drvCmdPriv[(int)pcVal].CmdqIpId]
                        .stKickHist.nMaxHistCount = 10;
            }
            return;
        }
        szFmt = "eng:%d is larger than max cmdq hw number.\n";
    }
    else
    {
        szFmt = ": %s is not in hex or decimal form.\n";
        pcVal = cVals;
    }
    CamOsPrintf(szFmt, pcVal);
    return;
}

static void _CmdqDumpHalRegProcShow(CamProcSeqFile_t *m, void *v, u32 eIpNum)
{
    u32 u32Val;
    RegCmdqCtrl_t *reg;
    Reg32_t *pVal;

    CamProcSeqPrintf(m, "*************************************************************\n");
    reg = g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v];
    u32Val = CmdqProcReg32R(&reg->cmdqEnable);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", reg, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqTrigMode;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqCmdStPtr;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqCmdEndPtr;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqSwWrMiWadr;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqRdMiRadr;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqBufRadrWadr;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqFrom0x0fTo0x0e;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqLengthReadMode;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqFrom0x15To0x14;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqFrom0x1fTo0x12;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqMaskSetting;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqWaitTrig;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqForceSkip;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqToutBaseAmount;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqCmdModeEnable;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqOneStepTrig;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqCmdReplaceDat2and3;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqEnClkMiu;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqDebugSel;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqDmaStateRbCmd;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqCmdSelDecodeState;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqRawIrqFinalIrq;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqIrqMaskIrqForce;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqSwTrigCapSelIrqClr;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqPollRatioWaitTime;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqCmdPtrVld;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqPtsCounter;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "tb irq clr = 0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqHwDummy;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqDummy;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    pVal = &g_pstSysModRefDbgParam->pstCmdqDbgParam->g_cmdqCtrl[(int)v]->cmdqDummy;
    u32Val = CmdqProcReg32R(pVal);
    CamProcSeqPrintf(m, "0x%08lx-0x%08x\n", pVal, u32Val);
    return;
}

static void _CmdqDumpCtxProcShow(CamProcSeqFile_t *m, void *v)
{
    ss_miu_addr_t stssmiuaddr;
    ss_miu_addr_t stssmiuaddr2;
    ss_miu_addr_t stssmiuaddr3;
    HAL_CMDQ_internal_apis_t *pVal;
    u32 u32Val;
    DrvCmdqDbgParam_t *pVal2;
    u32 eIpNum;
    u32 u32Val2;
    u32 u32Val3;
    void *v_00;
    u32 u32Val4;

    CamProcSeqPrintf(m, "-- Total %d CMDQ HW Ver:%s---------------------------------------------\n", 4, "V2.0");
    v_00 = (void *)0;
    do
    {
        if (g_pstSysModRefDbgParam->pstCmdqDbgParam->g_drvCmdPriv[(int)v_00].bUsed != 0)
        {
            CamProcSeqPrintf(m, " ====================================================== CMDQ #%d ===============\n", v_00);
            pVal2 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
            CamProcSeqPrintf(m, " Mode: (%d-%d-%d)DRVID(%d)\n", pVal2->g_drvCmdPriv[(int)v_00].nCmdMode, (u32)pVal2->g_drvCmdPriv[(int)v_00].bForceRIU, (u32)pVal2->g_drvCmdPriv[(int)v_00].bUsed, (u32)pVal2->g_drvCmdPriv[(int)v_00].CmdqIpId);
            CamProcSeqPrintf(m, " Basis: miu        size         phyadr -     viradr \n");
            pVal2 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
            CamProcSeqPrintf(m, "        0x%8lx      0x%8x        0x%08llx - 0x%08lx \n", pVal2->g_drvCmdPriv[(int)v_00].nCmdqRiuBase, pVal2->g_drvCmdPriv[(int)v_00].tCmdqBuf.nBufSize, ((u64)(*(u32 *)((int)&pVal2->g_drvCmdPriv[(int)v_00].tCmdqBuf.BufPhy + 4)) << 32 | (u32)((int)pVal2->g_drvCmdPriv[(int)v_00].tCmdqBuf.BufPhy)), pVal2->g_drvCmdPriv[(int)v_00].tCmdqBuf.BufVir);
            pVal2 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
            stssmiuaddr = pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.pBufStart;
            u32Val2 = *(u32 *)((int)&pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.pBufStart + 4);
            stssmiuaddr2 = pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.pBufWrite;
            u32Val4 = *(u32 *)((int)&pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.pBufWrite + 4);
            stssmiuaddr3 = pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.pBufEnd;
            u32Val3 = *(u32 *)((int)&pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.pBufEnd + 4);
            pVal = HAL_CMDQ_GetInternalApis();
            u32Val = pVal->hal_cmdq_ReadPointer((u32)v_00);
            CamProcSeqPrintf(m, "s,e,w,r: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", ((u64)(u32Val2) << 32 | (u32)((int)stssmiuaddr)), ((u64)(u32Val3) << 32 | (u32)((int)stssmiuaddr3)), ((u64)(u32Val4) << 32 | (u32)((int)stssmiuaddr2)), ((u64)(u32Val >> 0x1c) << 32 | (u32)(u32Val << 4)));
            pVal2 = g_pstSysModRefDbgParam->pstCmdqDbgParam;
            CamProcSeqPrintf(m, "fire_w,total_cnt,current_cnt: 0x%08llx,%d,%d\n", ((u64)(*(u32 *)((int)&pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.pBufFireWriteHw + 4)) << 32 | (u32)((int)pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.pBufFireWriteHw)), pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.nTotalCmdCount, pVal2->g_drvCmdPriv[(int)v_00].tCmdqInfo.nCurCmdCount);
            _CmdqDumpHalRegProcShow(m, v_00, eIpNum);
        }
        v_00 = (void *)((int)v_00 + 1);
    } while (v_00 != (void *)4);
    CamProcSeqPrintf(m, "-- CMDQ Dump Context ----------------------------------------------------------\n");
    return;
}

void CmdqProcInit(void)
{
    CamProcEntry_t *pVal;

    g_pRootCmdqDir = MI_DEVICE_GetProcHalDir_Tag(9);
    if ((g_initCmdqProc == 0) && (g_pRootCmdqDir != (CamProcEntry_t *)0))
    {
        CamOsPrintf("%s %d\n", __FUNCTION__, 0x49a);
        g_initCmdqProc = 1;
        pVal = CamProcCreate("dbglvl", g_pRootCmdqDir, _CmdqDbglvlProcShow, _CmdqDbglvlProcWrite, (void *)0);
        if (pVal != (CamProcEntry_t *)0)
        {
            pVal = CamProcCreate("engdump", g_pRootCmdqDir, _CmdqDumpCtxProcShow, (CamProcWriteCb)0, (void *)0);
            if (pVal != (CamProcEntry_t *)0)
            {
                pVal = CamProcCreate("finalcmd", g_pRootCmdqDir, _CmdqDumpFinalCmdProcShow, (CamProcWriteCb)0, (void *)0);
                if (pVal != (CamProcEntry_t *)0)
                {
                    pVal = CamProcCreate("dumpcmd", g_pRootCmdqDir, _CmdqDumpAllCmdProcShow, _CmdqDumpAllProcWrite, (void *)0);
                    if (pVal != (CamProcEntry_t *)0)
                    {
                        pVal = CamProcCreate("irqevt", g_pRootCmdqDir, _CmdqIrqEvtProcShow, _CmdqIrqEvtProcWrite, (void *)0);
                        if (pVal != (CamProcEntry_t *)0)
                        {
                            pVal = CamProcCreate("stat", g_pRootCmdqDir, _CmdqStatProcShow, _CmdqStatProcWrite, (void *)0);
                            if (pVal != (CamProcEntry_t *)0)
                            {
                                pVal = CamProcCreate("dumpall", g_pRootCmdqDir, _CmdqDumpAllBufProcShow, _CmdqDumpAllBufProcWrite, (void *)0);
                                if (pVal != (CamProcEntry_t *)0)
                                {
                                    pVal = CamProcCreate("runpos", g_pRootCmdqDir, _CmdqRunPosProcShow, _CmdqRunPosProcWrite, (void *)0);
                                    if (pVal != (CamProcEntry_t *)0)
                                    {
                                        pVal = CamProcCreate("timeout", g_pRootCmdqDir, _CmdqTimeoutProcShow, _CmdqTimeoutProcWrite, (void *)0);
                                        if (pVal != (CamProcEntry_t *)0)
                                        {
                                            pVal = CamProcCreate("peakcmd", g_pRootCmdqDir, _CmdqPeakCmdProcShow, _CmdqPeakCmdlProcWrite, (void *)0);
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
    return;
}

void CmdqProcDeInit(void)
{
    if (g_initCmdqProc != 0)
    {
        g_initCmdqProc = 0;
        CamOsPrintf("%s %d\n", __FUNCTION__, 0x4dc);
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
        return;
    }
    return;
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

    for (u32Id = 0; u32Id < 4; u32Id++)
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
