#include <linux/kernel.h>
#include <linux/math64.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "hal_debug.h"
#include "hal_scl_debug.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_scl.h"
#include "mi_debug_util.h"
#include "mi_scl_debug.h"
#include "mi_scl_impl_datatype.h"

#define SCL_SHOW_ALL  0xFF
#define SCL_LINE_LEN  64
#define SCL_HVSP_LEN  320
#define SCL_DEV_NUM   ARRAY_SIZE(((MI_SCL_IMPL_ModuleRes_t *)0)->stDevRes)
#define SCL_CHN_NUM   ARRAY_SIZE(((MI_SCL_IMPL_DevRes_t *)0)->pstChnRes)
#define SCL_PIPE_NUM  ARRAY_SIZE(((MI_SCL_IMPL_ChnRes_t *)0)->astHalPipeRes)

#define SCL_REG16(bank, reg) (*(volatile MI_U16 *)(0xFD000000 + (bank) * 0x200 + (reg) * 4))
#define SCL_REG_NUM          128
#define SCL_REGS_PER_LINE    8

#define SCL_SRC_RDMA     (1 << E_MI_SCL_SRC_FROM_RDMA0)
#define SCL_SRC_REALTIME                                                                                 \
    ((1 << E_MI_SCL_SRC_FROM_ISP_REALTIME) | (1 << E_MI_SCL_SRC_FROM_YUV_REALTIME)                       \
     | (1 << E_MI_SCL_SRC_FROM_ISP_REALTIME1) | (1 << E_MI_SCL_SRC_FROM_YUV_REALTIME1)                   \
     | (1 << E_MI_SCL_SRC_FROM_HVP_REALTIME0))

static MI_U32 g_u32ShowDev = SCL_SHOW_ALL;
static MI_U32 g_u32ShowChn = SCL_SHOW_ALL;
static HAL_SCL_COMMON_InModeType_e g_eShowInMode = E_HAL_SCL_COMMON_INMODE_RDMA;

static const char *const g_apcFuncName[E_MI_SCL_IMPL_FUNC_MAX] = {
    [E_MI_SCL_IMPL_FUNC_RESET]          = "reset",
    [E_MI_SCL_IMPL_FUNC_JPE2SC_RDY]     = "jpe2sc",
    [E_MI_SCL_IMPL_FUNC_VEN2SC_RDY]     = "ven2sc",
    [E_MI_SCL_IMPL_FUNC_DDA_EN]         = "ddaen",
    [E_MI_SCL_IMPL_FUNC_DDA_HTH_MULT]   = "ddahthmult",
    [E_MI_SCL_IMPL_FUNC_DDA_HTH_DIV]    = "ddahthdiv",
    [E_MI_SCL_IMPL_FUNC_DDA_VTH_MULT]   = "ddavthmult",
    [E_MI_SCL_IMPL_FUNC_DDA_VTH_DIV]    = "ddavthdiv",
    [E_MI_SCL_IMPL_FUNC_HVSP_BYPASS_EN] = "hvspbypassen",
};

static const char *const g_apcInModeName[E_HAL_SCL_COMMON_INMODE_MAX] = {
    [E_HAL_SCL_COMMON_INMODE_ISP]   = "isp",
    [E_HAL_SCL_COMMON_INMODE_VIF]   = "vif",
    [E_HAL_SCL_COMMON_INMODE_RDMA]  = "rdma0",
    [E_HAL_SCL_COMMON_INMODE_RDMA1] = "rdma1",
    [E_HAL_SCL_COMMON_INMODE_ROT]   = "rot",
    [E_HAL_SCL_COMMON_INMODE_VDEC]  = "mvop",
};

static MI_SCL_IMPL_ModDbgParams_t *_HAL_SCL_DEBUG_GetParam(void)
{
    if (!g_pstSclModDbgParam || !*g_pstSclModDbgParam || !(*g_pstSclModDbgParam)->pstSclProcfsOps)
    {
        DBG_ERR(110, "proc ops is NULL\n");
        return NULL;
    }
    return *g_pstSclModDbgParam;
}

static void _HAL_SCL_DEBUG_PrintBank(MI_U32 u32Bank)
{
    char szLine[SCL_LINE_LEN];
    MI_U32 u32Len;
    MI_U32 i, j;

    CamOsPrintf("BANK:0x%04x\n", u32Bank);
    for (i = 0; i < SCL_REG_NUM; i += SCL_REGS_PER_LINE)
    {
        u32Len = CamOsSnprintf(szLine, sizeof(szLine), "%02x: ", i);
        for (j = 0; j < SCL_REGS_PER_LINE; j++)
        {
            u32Len += CamOsSnprintf(szLine + u32Len, sizeof(szLine) - u32Len, "0x%04x ", SCL_REG16(u32Bank, i + j));
        }
        CamOsPrintf("%s\n", szLine);
    }
}

void HAL_SCL_DEBUG_DumpCmdqTimeOutBankInfo(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    _HAL_SCL_DEBUG_PrintBank(0x1210);
    _HAL_SCL_DEBUG_PrintBank(0x1211);
    if (pstDevRes->u32SclSrcMask & SCL_SRC_RDMA)
    {
        _HAL_SCL_DEBUG_PrintBank(0x1212);
        _HAL_SCL_DEBUG_PrintBank(0x1251);
    }
    if (!(pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & 1))
    {
        return;
    }
    _HAL_SCL_DEBUG_PrintBank(0x1227);
    if (pstDevRes->u32BindMringH26x)
    {
        _HAL_SCL_DEBUG_PrintBank(0x1253);
    }
    if (pstDevRes->u32SclSrcMask & SCL_SRC_REALTIME)
    {
        _HAL_SCL_DEBUG_PrintBank(0x1215);
    }
}

static MI_SCL_IMPL_ClkDescript_t *_HAL_SCL_DEBUG_GetClkDescript(void)
{
    MI_SCL_IMPL_ClkDescript_t *pstClk = NULL;

    if (_HAL_SCL_DEBUG_GetParam())
    {
        MI_SCL_DEBUG_GetClkDescript(E_MI_SCL_IMPL_CLKTYPE_FCLK1, &pstClk);
    }
    if (!pstClk)
    {
        DBG_ERR(611, "GetClkDescript fail\n");
    }
    return pstClk;
}

static void _HAL_SCL_DEBUG_ClkShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SCL_IMPL_ClkDescript_t *pstClk = _HAL_SCL_DEBUG_GetClkDescript();
    MI_U32 au32Rate[ARRAY_SIZE(pstClk->au32ClkRateHz)];
    MI_U32 u32SourceIdx = 0;
    MI_U32 u32CurRate;
    MI_U32 u32Num;
    MI_U32 i, j;

    if (!pstClk)
    {
        return;
    }
    u32CurRate = pstClk->stSclClkCfg.u32CurClkRateHz;
    u32Num     = min_t(MI_U32, pstClk->u32MaxClkIdx, ARRAY_SIZE(au32Rate));
    CamOsMemcpy(au32Rate, pstClk->au32ClkRateHz, sizeof(au32Rate));
    for (i = 1; i < u32Num; i++)
    {
        for (j = i; j > 0 && au32Rate[j] < au32Rate[j - 1]; j--)
        {
            swap(au32Rate[j], au32Rate[j - 1]);
        }
    }
    for (i = 0; i < u32Num; i++)
    {
        CamProcSeqPrintf(m, "[%u] %u%s\n", i, au32Rate[i], au32Rate[i] == u32CurRate ? " <-------" : "");
        if (au32Rate[i] == pstClk->u32CurClkSourceRateHz)
        {
            u32SourceIdx = i;
        }
    }
    if (pstClk->u32CurClkSourceRateHz != u32CurRate && pstClk->u8ExtClkDenominator)
    {
        CamProcSeqPrintf(m, "ExtClock[%u]:\n", u32CurRate);
        CamProcSeqPrintf(m, "[%d] [%u * %u / %u] =  %llu", u32SourceIdx, pstClk->u32CurClkSourceRateHz, pstClk->u8ExtClkNumerator,
                         pstClk->u8ExtClkDenominator,
                         div_u64((MI_U64)pstClk->u32CurClkSourceRateHz * pstClk->u8ExtClkNumerator, pstClk->u8ExtClkDenominator));
        CamProcSeqPrintf(m, " <-------\n");
    }
}

static void _HAL_SCL_DEBUG_ClkWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SCL_IMPL_ClkConfig_t stClkCfg = {0};

    if (!_HAL_SCL_DEBUG_GetClkDescript() || !MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &stClkCfg.u32CurClkRateHz))
    {
        return;
    }
    if (MI_SCL_DEBUG_SetClkCfg(E_MI_SCL_IMPL_CLKTYPE_FCLK1, &stClkCfg) != MI_SUCCESS)
    {
        DBG_WRN(573, "set type %d clk %u fail\n", E_MI_SCL_IMPL_CLKTYPE_FCLK1, stClkCfg.u32CurClkRateHz);
        return;
    }
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->stFclk1Cfg.bProcfsSetClk = TRUE;
    CamOsPrintf("set clk %u\n", stClkCfg.u32CurClkRateHz);
}

static void _HAL_SCL_DEBUG_LimitRangeShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_BOOL bLimitRange = FALSE;

    if (_HAL_SCL_DEBUG_GetParam())
    {
        MI_SCL_DEBUG_GetLimitRange(&bLimitRange);
        CamProcSeqPrintf(m, "LimitRangeEn [%d]\n", bLimitRange);
    }
}

static void _HAL_SCL_DEBUG_LimitRangeWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_U32 u32Enable;

    if (_HAL_SCL_DEBUG_GetParam() && MI_DEBUG_ReadNum(pBuf, nLen, 1, &u32Enable))
    {
        MI_SCL_DEBUG_SetLimitRange(u32Enable);
    }
}

static void _HAL_SCL_DEBUG_MessageShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_U32 u32Level = 0;

    if (_HAL_SCL_DEBUG_GetParam())
    {
        MI_SCL_DEBUG_GetDbgMsgLv(&u32Level);
        CamProcSeqPrintf(m, "u32DbgMsgLv [%d]\n", u32Level);
    }
}

static void _HAL_SCL_DEBUG_MessageWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_U32 u32Level;

    if (_HAL_SCL_DEBUG_GetParam() && MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32Level))
    {
        MI_SCL_DEBUG_SetDbgMsgLv(u32Level);
    }
}

static void _HAL_SCL_DEBUG_FuncShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SCL_IMPL_FuncType_e eFunc;
    MI_U8 u8Val = 0;

    if (!_HAL_SCL_DEBUG_GetParam())
    {
        return;
    }
    for (eFunc = 0; eFunc < E_MI_SCL_IMPL_FUNC_MAX; eFunc++)
    {
        MI_SCL_DEBUG_GetFuncVal(eFunc, &u8Val);
        CamProcSeqPrintf(m, "(%13s) [%d]\n", g_apcFuncName[eFunc], u8Val);
    }
}

static void _HAL_SCL_DEBUG_FuncWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SCL_IMPL_FuncType_e eFunc;
    char szLine[SCL_LINE_LEN];
    char *apcArg[2];
    MI_U32 u32Val;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (!_HAL_SCL_DEBUG_GetParam() || MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg)
        || !MI_DEBUG_ParseNum(apcArg[1], U8_MAX, &u32Val))
    {
        DBG_ERR(255, "echo [function] [value 0..255]\n");
        return;
    }
    for (eFunc = 0; eFunc < E_MI_SCL_IMPL_FUNC_MAX; eFunc++)
    {
        if (strcmp(apcArg[0], g_apcFuncName[eFunc]) == 0)
        {
            MI_SCL_DEBUG_SetFuncVal(eFunc, u32Val);
            return;
        }
    }
    DBG_ERR(262, "%s is not support Function type\n", apcArg[0]);
}

static void _HAL_SCL_DEBUG_ShowPipes(CamProcSeqFile_t *m, MI_SCL_IMPL_ChnRes_t *pstChn)
{
    MI_SCL_IMPL_PipeRes_t *pstPipe;
    MI_SCL_IMPL_PipeAttr_t *pstAttr;
    MI_U32 i;

    CamProcSeqPrintf(m, "%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s\n", "Port", "CrpE", "CrpX",
                     "CrpY", "CrpW", "CrpH", "DdaW", "DdaH", "W", "H", "Filt", "BwEn", "BwX", "Mir", "Flip", "Type", "Comp", "Fmt", "EncN",
                     "Crc");
    for (i = 0; i < SCL_PIPE_NUM; i++)
    {
        if (!(pstChn->stHalTopRes.eOutMode & (1 << i)))
        {
            continue;
        }
        pstPipe = &pstChn->astHalPipeRes[i];
        pstAttr = &pstPipe->stAttr;
        CamProcSeqPrintf(m, "%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d\n", i, pstAttr->bCropEn,
                         pstAttr->stPreCrop.u16X, pstAttr->stPreCrop.u16Y, pstAttr->stPreCrop.u16Width, pstAttr->stPreCrop.u16Height,
                         pstPipe->stDdaHvspCfg.u16DdaOutW, pstPipe->stDdaHvspCfg.u16DdaOutH, pstAttr->stSize.u16Width,
                         pstAttr->stSize.u16Height, pstAttr->eMhalFilterType, pstAttr->bByteWriteEn, pstAttr->u16HStart, pstAttr->bMirror,
                         pstAttr->bFlip, pstAttr->eWdmaType, pstAttr->eCompress, pstAttr->eFormat, pstAttr->eEncDevNum, pstAttr->eCrc);
    }
    CamProcSeqPrintf(m, "\n");
}

static void _HAL_SCL_DEBUG_ShowBuffers(CamProcSeqFile_t *m, MI_SCL_IMPL_ChnRes_t *pstChn)
{
    MHalSclOutputPortBufferConfig_t *pstCfg;
    MI_U32 i;

    CamProcSeqPrintf(m, "%-5s%-5s%-9s%-9s%-9s%-5s%-5s%-5s%-9s%-9s%-9s%-9s%-9s%-9s\n", "Port", "BufE", "Adr0", "Adr1", "Adr2", "Std0",
                     "Std1", "Std2", "Start0", "Start1", "Start2", "End0", "End1", "End2");
    for (i = 0; pstChn->pstSclOutBuffConfig && i < SCL_PIPE_NUM; i++)
    {
        if (!(pstChn->stHalTopRes.eOutMode & (1 << i)))
        {
            continue;
        }
        pstCfg = &pstChn->pstSclOutBuffConfig->stCfg[i];
        CamProcSeqPrintf(m, "%-5d%-5d%08llx %08llx %08llx %-5d%-5d%-5d%08llx %08llx %08llx %08llx %08llx %08llx \n", i, pstCfg->bEn,
                         pstCfg->stBufferInfo.u64PhyAddr[0], pstCfg->stBufferInfo.u64PhyAddr[1], pstCfg->stBufferInfo.u64PhyAddr[2],
                         pstCfg->stBufferInfo.u32Stride[0], pstCfg->stBufferInfo.u32Stride[1], pstCfg->stBufferInfo.u32Stride[2],
                         pstCfg->stBufferInfo.u64PhyRingStartAddr[0], pstCfg->stBufferInfo.u64PhyRingStartAddr[1],
                         pstCfg->stBufferInfo.u64PhyRingStartAddr[2], pstCfg->stBufferInfo.u64PhyEndAddr[0],
                         pstCfg->stBufferInfo.u64PhyEndAddr[1], pstCfg->stBufferInfo.u64PhyEndAddr[2]);
    }
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-9s%-9s%-9s%-9s%-9s%-9s%-5s%-5s%-5s%-5s\n", "Port", "HdrAdr0", "HdrAdr1", "HdrAdr2", "HSz0", "HSz1", "HSz2",
                     "BufH", "BufS", "FIdx", "CIdx");
    for (i = 0; pstChn->pstSclOutBuffConfig && i < SCL_PIPE_NUM; i++)
    {
        if (!(pstChn->stHalTopRes.eOutMode & (1 << i)))
        {
            continue;
        }
        pstCfg = &pstChn->pstSclOutBuffConfig->stCfg[i];
        CamProcSeqPrintf(m, "%-5d%08llx %08llx %08llx %08llx %08llx %08llx %-5d%-5d%-5d%-5d\n", i, pstCfg->stBufferInfo.u64HeaderBaseAddr[0],
                         pstCfg->stBufferInfo.u64HeaderBaseAddr[1], pstCfg->stBufferInfo.u64HeaderBaseAddr[2],
                         pstCfg->stBufferInfo.u64HeaderSize[0], pstCfg->stBufferInfo.u64HeaderSize[1], pstCfg->stBufferInfo.u64HeaderSize[2],
                         pstCfg->stBufferInfo.u16RingBufHeight, pstCfg->stBufferInfo.u16RingBufStartLine, pstCfg->stBufferInfo.u16FrameIdx,
                         pstCfg->stBufferInfo.u16ChnIdx);
    }
    CamProcSeqPrintf(m, "\n");
}

static void _HAL_SCL_DEBUG_ShowHvsp(CamProcSeqFile_t *m, MI_SCL_IMPL_ChnRes_t *pstChn)
{
    MI_SCL_IMPL_PipeRes_t *pstPipe;
    MI_U32 i;

    CamProcSeqPrintf(m, "%-5s%-5s%-5s%-5s%-6s%-6s%-5s%-6s%-6s%-5s%-5s%-6s\n", "Port", "Pln", "JpeL", "VenL", "HFixE", "HFixI", "HBcE",
                     "VFixE", "VFixI", "VBcE", "LbEn", "BypEn");
    for (i = 0; i < SCL_PIPE_NUM; i++)
    {
        if (!(pstChn->stHalTopRes.eOutMode & (1 << i)))
        {
            continue;
        }
        pstPipe = &pstChn->astHalPipeRes[i];
        CamProcSeqPrintf(m, "%-5d%-5d%-5d%-5d%-6d%-6d%-5d%-6d%-6d%-5d%-5d%-6d\n", i, pstPipe->u16Plane, pstPipe->bJpeUnlock,
                         pstPipe->bVencUnlock, pstPipe->stDdaHvspCfg.bHvspHFixedTblEn, pstPipe->stDdaHvspCfg.u8HvspHFixedTblId,
                         pstPipe->stDdaHvspCfg.bHvspHBicubicEn, pstPipe->stDdaHvspCfg.bHvspVFixedTblEn,
                         pstPipe->stDdaHvspCfg.u8HvspVFixedTblId, pstPipe->stDdaHvspCfg.bHvspVBicubicEn, pstPipe->stDdaHvspCfg.bLineBufMd,
                         pstPipe->stDdaHvspCfg.bHvspBypassEn);
    }
}

static void _HAL_SCL_DEBUG_ShowChn(CamProcSeqFile_t *m, MI_U32 u32Dev, MI_U32 u32Chn)
{
    MI_SCL_IMPL_DevRes_t *pstDev  = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[u32Dev];
    MI_SCL_IMPL_ChnRes_t *pstChn = pstDev->mainDevId == u32Dev ? MI_SCL_DEBUG_LockChn(u32Dev, u32Chn) : NULL;

    if (!pstChn)
    {
        return;
    }
    CamProcSeqPrintf(m, "========== [dev %u, chn %u] ==========\n", u32Dev, u32Chn);
    CamProcSeqPrintf(m, "%-6s%-13s%-5s\n", "oMod", "Cmdq", "halM");
    CamProcSeqPrintf(m, "%-5d%-14s0x%-4x\n", pstChn->stHalTopRes.eOutMode, pstDev->pstCmdQInf ? "yes" : "no", pstChn->stHalTopRes.eHalInMode);
    CamProcSeqPrintf(m, "\n");
    _HAL_SCL_DEBUG_ShowPipes(m, pstChn);
    _HAL_SCL_DEBUG_ShowBuffers(m, pstChn);
    _HAL_SCL_DEBUG_ShowHvsp(m, pstChn);
    MI_SCL_DEBUG_UnlockChn(u32Dev, u32Chn);
}

static void _HAL_SCL_DEBUG_ProcShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_U32 u32Dev;
    MI_U32 u32Chn;

    if (!_HAL_SCL_DEBUG_GetParam())
    {
        return;
    }
    for (u32Dev = 0; u32Dev < SCL_DEV_NUM; u32Dev++)
    {
        for (u32Chn = 0; u32Chn < SCL_CHN_NUM; u32Chn++)
        {
            if ((g_u32ShowDev == SCL_SHOW_ALL || g_u32ShowDev == u32Dev) && (g_u32ShowChn == SCL_SHOW_ALL || g_u32ShowChn == u32Chn))
            {
                _HAL_SCL_DEBUG_ShowChn(m, u32Dev, u32Chn);
            }
        }
    }
}

static void _HAL_SCL_DEBUG_ProcWrite(char *pBuf, int nLen, void *pPrivData)
{
    char szLine[SCL_LINE_LEN];
    char *apcArg[2];
    MI_U32 u32Chn = SCL_SHOW_ALL;
    MI_U32 u32Dev;
    MI_U32 u32Argc;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32Argc = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    if (u32Argc == 0 || !MI_DEBUG_ParseNum(apcArg[0], SCL_SHOW_ALL, &u32Dev)
        || (u32Argc == 2 && !MI_DEBUG_ParseNum(apcArg[1], SCL_SHOW_ALL, &u32Chn)))
    {
        DBG_ERR(310, "echo [dev] [chn], %d means all\n", SCL_SHOW_ALL);
        return;
    }
    g_u32ShowDev = u32Dev < SCL_DEV_NUM ? u32Dev : SCL_SHOW_ALL;
    g_u32ShowChn = u32Chn < SCL_CHN_NUM ? u32Chn : SCL_SHOW_ALL;
}

static void _HAL_SCL_DEBUG_HvspShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CamProcSeqPrintf(m, "echo [Id] [up/down] [file_path_v] [file_path_h] [tableId]\n");
}

static void _HAL_SCL_DEBUG_HvspWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SCL_IMPL_ModDbgParams_t *pstParam = _HAL_SCL_DEBUG_GetParam();
    char szLine[SCL_HVSP_LEN];
    char *apcArg[5];
    MI_U32 u32TableId;
    MI_U32 u32Id;

    if (!pstParam || !pstParam->pstSclProcfsOps->OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath)
    {
        return;
    }
    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg) || !MI_DEBUG_ParseNum(apcArg[0], 2, &u32Id)
        || !MI_DEBUG_ParseNum(apcArg[4], U8_MAX, &u32TableId) || (strcmp(apcArg[1], "up") && strcmp(apcArg[1], "down")))
    {
        DBG_ERR(476, "echo [Id 0-2] [up/down] [file_path_v] [file_path_h] [tableId]\n");
        return;
    }
    pstParam->pstSclProcfsOps->OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath(u32Id, strcmp(apcArg[1], "up") == 0, apcArg[3], apcArg[2],
                                                                           u32TableId);
}

static void _HAL_SCL_DEBUG_IntsWrite(char *pBuf, int nLen, void *pPrivData)
{
    HAL_SCL_COMMON_InModeType_e eInMode;
    char szLine[SCL_LINE_LEN];
    char *szMode = NULL;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, &szMode, 1) != 1)
    {
        return;
    }
    for (eInMode = 0; eInMode < E_HAL_SCL_COMMON_INMODE_MAX; eInMode++)
    {
        if (g_apcInModeName[eInMode] && strcmp(szMode, g_apcInModeName[eInMode]) == 0)
        {
            g_eShowInMode = eInMode;
            return;
        }
    }
    DBG_ERR(1002, "%s eInMode Parameter error.\n", szMode);
}

static void _HAL_SCL_DEBUG_IntsShow(CamProcSeqFile_t *m, void *pPrivData)
{
    static const char *const apcIrqName[] = {"Vsync", "Done", "CrcFail", "DVsync"};
    HAL_SCL_COMMON_InModeType_e eInMode   = g_eShowInMode;
    MI_SCL_IMPL_IrqStat_t *pstStat        = NULL;
    MI_U16 u16ProcCnt                     = 0;
    MI_U32 i;

    if (!_HAL_SCL_DEBUG_GetParam())
    {
        return;
    }
    MI_SCL_DEBUG_GetIrqStat(eInMode, &pstStat);
    MI_SCL_DEBUG_GetProcessCnt(eInMode, &u16ProcCnt);
    CamProcSeqPrintf(m, "%-10s[%d]\n", "Mode", eInMode);
    CamProcSeqPrintf(m, "%-10s[%u]\n", "Process", u16ProcCnt);
    for (i = 0; i < E_MI_SCL_IMPL_IRQ_MAX; i++)
    {
        CamProcSeqPrintf(m, "%-10s[%u]\n", i < ARRAY_SIZE(apcIrqName) ? apcIrqName[i] : "UNKNOWN", pstStat->u16IrqCnt[i]);
    }
    CamProcSeqPrintf(m, "======= Time =======\n");
    CamProcSeqPrintf(m, "%-16s[%llu] us\n", "Process-Process", pstStat->u64CurProcDiffProcTime);
    CamProcSeqPrintf(m, "%-16s[%llu] us\n", "Vsync-Done", pstStat->u64CurVsyncDiffDoneTime);
    CamProcSeqPrintf(m, "%-16s[%u.%u]\n", "SW FPS", pstStat->u16SwFps100x / 100, pstStat->u16SwFps100x % 100);
    CamProcSeqPrintf(m, "%-16s[%u.%u]\n", "HW FPS", pstStat->u16HwFps100x / 100, pstStat->u16HwFps100x % 100);
}

static void _HAL_SCL_DEBUG_RegShow(CamProcSeqFile_t *m, void *pPrivData)
{
}

static void _HAL_SCL_DEBUG_RegWrite(char *pBuf, int nLen, void *pPrivData)
{
    static const MI_U32 au32Max[] = {U16_MAX, SCL_REG_NUM - 1, U16_MAX, U16_MAX};
    MI_U32 au32Val[]              = {0, 0, 0, 0};
    char szLine[SCL_LINE_LEN];
    char *apcArg[6];
    MI_U32 u32DevArg;
    MI_U32 u32Argc;
    MI_U32 u32Dev = SCL_SHOW_ALL;
    MI_BOOL bClear;
    MI_U32 i;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32Argc   = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    bClear    = u32Argc && strcmp(apcArg[0], "clear") == 0;
    u32DevArg = bClear ? 1 : 5;
    if (!_HAL_SCL_DEBUG_GetParam() || (!bClear && (u32Argc < 5 || strcmp(apcArg[0], "add") != 0))
        || (!bClear && !MI_DEBUG_ParseNums((MI_U8 **)&apcArg[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
        || (u32Argc > u32DevArg && !MI_DEBUG_ParseNum(apcArg[u32DevArg], SCL_DEV_NUM - 1, &u32Dev)))
    {
        DBG_ERR(1060, "echo clear [dev] or add [bank] [16bit offset] [data] [mask] [dev]\n");
        return;
    }
    for (i = 0; i < SCL_DEV_NUM; i++)
    {
        if ((u32Dev == SCL_SHOW_ALL || u32Dev == i)
            && MI_SCL_DEBUG_SetDbgReg(i, bClear, au32Val[0], au32Val[1], au32Val[2], au32Val[3]) != MI_SUCCESS)
        {
            DBG_ERR(1068, "dev %d has no free entry\n", i);
        }
    }
}

static void _HAL_SCL_DEBUG_DvDropShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_BOOL bDrop = FALSE;
    MI_U32 i;

    if (!_HAL_SCL_DEBUG_GetParam())
    {
        return;
    }
    CamProcSeqPrintf(m, "%-10s%-10s\n", "dev", "DVDrop");
    for (i = 0; i < SCL_DEV_NUM; i++)
    {
        MI_SCL_DEBUG_GetDoubleVsyncDrop(i, &bDrop);
        CamProcSeqPrintf(m, "%-10d%-10d\n", i, bDrop);
    }
}

static void _HAL_SCL_DEBUG_DvDropWrite(char *pBuf, int nLen, void *pPrivData)
{
    static const MI_U32 au32Max[] = {SCL_DEV_NUM - 1, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    char szLine[SCL_LINE_LEN];
    char *apcArg[2];

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (!_HAL_SCL_DEBUG_GetParam() || MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg)
        || !MI_DEBUG_ParseNums((MI_U8 **)apcArg, ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        DBG_ERR(1112, "echo [dev] [0/1]\n");
        return;
    }
    MI_SCL_DEBUG_SetDoubleVsyncDrop(au32Val[0], au32Val[1]);
}

static const MI_DEBUG_ProcFile_t g_astSclFile[] = {
    {"clk", _HAL_SCL_DEBUG_ClkShow, _HAL_SCL_DEBUG_ClkWrite},
    {"limitRangeEn", _HAL_SCL_DEBUG_LimitRangeShow, _HAL_SCL_DEBUG_LimitRangeWrite},
    {"dbgmg", _HAL_SCL_DEBUG_MessageShow, _HAL_SCL_DEBUG_MessageWrite},
    {"func", _HAL_SCL_DEBUG_FuncShow, _HAL_SCL_DEBUG_FuncWrite},
    {"proc", _HAL_SCL_DEBUG_ProcShow, _HAL_SCL_DEBUG_ProcWrite},
    {"hvsp", _HAL_SCL_DEBUG_HvspShow, _HAL_SCL_DEBUG_HvspWrite},
    {"ints", _HAL_SCL_DEBUG_IntsShow, _HAL_SCL_DEBUG_IntsWrite},
    {"wreg", _HAL_SCL_DEBUG_RegShow, _HAL_SCL_DEBUG_RegWrite},
    {"dvDrop", _HAL_SCL_DEBUG_DvDropShow, _HAL_SCL_DEBUG_DvDropWrite},
};

static MI_DEBUG_ProcDir_t g_stSclDir = MI_DEBUG_PROC_DIR(g_astSclFile);

void HAL_SCL_DEBUG_Init(void)
{
    MI_DEBUG_CreateFiles(&g_stSclDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_SCL));
}

void HAL_SCL_DEBUG_DeInit(void)
{
    MI_DEBUG_RemoveFiles(&g_stSclDir);
}
