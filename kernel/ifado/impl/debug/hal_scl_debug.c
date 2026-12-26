#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../linux/init/scl/scl_init.h"
#include "mi_scl_datatype.h"
#include "../scl/hal_common/mhal_vpe.h"
#include "../../interface/include/scl/mi_scl_internal_datatype.h"
#include "../scl/hal_common/ifado/hal_scl_platform.h"
#include "../scl/hal_common/ifado/hal_scl_utility.h"
#include "../scl/mi_scl_impl_datatype.h"
#include "../../interface/include/debug/mi_scl_debug.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define SCL_SHOW_ALL  0xFF
#define SCL_LINE_LEN  64
#define SCL_HVSP_LEN  320
#define SCL_DEV_NUM   ARRAY_SIZE(((MI_SCL_IMPL_ModuleRes_t *)0)->stDevRes)
#define SCL_CHN_NUM   ARRAY_SIZE(((MI_SCL_IMPL_DevRes_t *)0)->pstChnRes)
#define SCL_PIPE_NUM  ARRAY_SIZE(((MI_SCL_IMPL_ChnRes_t *)0)->astHalPipeRes)

extern MI_SCL_IMPL_ModDbgParams_t **g_pstSclModDbgParam;

MI_S32 MI_SCL_DEBUG_GetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t **ppstClkCfg);
MI_S32 MI_SCL_DEBUG_SetClk(MI_SCL_IMPL_ClkType_e eClkType, MI_U32 u32ClkIdx);

static MI_U32 g_u32ShowDev = SCL_SHOW_ALL;
static MI_U32 g_u32ShowChn = SCL_SHOW_ALL;

static const char *const g_apcFuncName[E_MI_SCL_IMPL_FUNC_MAX] = {
    [E_MI_SCL_IMPL_FUNC_RESET]        = "reset",
    [E_MI_SCL_IMPL_FUNC_JPE2SC_RDY]   = "jpe2sc",
    [E_MI_SCL_IMPL_FUNC_VEN2SC_RDY]   = "ven2sc",
    [E_MI_SCL_IMPL_FUNC_DDA_EN]       = "ddaen",
    [E_MI_SCL_IMPL_FUNC_DDA_HTH_MULT] = "ddahthmult",
    [E_MI_SCL_IMPL_FUNC_DDA_HTH_DIV]  = "ddahthdiv",
    [E_MI_SCL_IMPL_FUNC_DDA_VTH_MULT] = "ddavthmult",
    [E_MI_SCL_IMPL_FUNC_DDA_VTH_DIV]  = "ddavthdiv",
};

static const char *const g_apcInModeName[E_HAL_SCL_COMMON_INMODE_MAX] = {
    [E_HAL_SCL_COMMON_INMODE_ISP]   = "isp_realtime",
    [E_HAL_SCL_COMMON_INMODE_VIF]   = "vif_realtime",
    [E_HAL_SCL_COMMON_INMODE_RDMA]  = "rdma",
    [E_HAL_SCL_COMMON_INMODE_RDMA1] = "rdma1",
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

static MI_SCL_IMPL_ClkConfig_t *_HAL_SCL_DEBUG_GetClkCfg(void)
{
    MI_SCL_IMPL_ClkConfig_t *pstClkCfg = NULL;

    if (_HAL_SCL_DEBUG_GetParam())
    {
        MI_SCL_DEBUG_GetClkCfg(0, &pstClkCfg);
    }
    if (!pstClkCfg)
    {
        DBG_ERR(166, "GetClkCfg fail\n");
    }
    return pstClkCfg;
}

static void _HAL_SCL_DEBUG_ClkShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SCL_IMPL_ClkConfig_t *pstClkCfg = _HAL_SCL_DEBUG_GetClkCfg();
    MI_U32 i;

    for (i = 0; pstClkCfg && i < pstClkCfg->u32MaxClkIdx; i++)
    {
        CamProcSeqPrintf(m, "[%u] %u%s\n", i, pstClkCfg->au32ClkRateHz[i], pstClkCfg->u32ClkIdx == i ? " <-------" : "");
    }
}

static void _HAL_SCL_DEBUG_ClkWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SCL_IMPL_ClkConfig_t *pstClkCfg = _HAL_SCL_DEBUG_GetClkCfg();
    MI_U32 u32Rate;
    MI_U32 i;

    if (!pstClkCfg || !MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32Rate))
    {
        return;
    }
    for (i = 0; i < pstClkCfg->u32MaxClkIdx; i++)
    {
        if (pstClkCfg->au32ClkRateHz[i] == u32Rate)
        {
            CamOsPrintf("set clk %u, clkid %u \n", u32Rate, i);
            MI_SCL_DEBUG_SetClk(0, i);
            return;
        }
    }
    DBG_ERR(138, "%u is not one of the clock rates\n", u32Rate);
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
    MHalVpeSclOutputPortBufferConfig_t *pstCfg;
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

static void _HAL_SCL_DEBUG_ShowChn(CamProcSeqFile_t *m, MI_SCL_IMPL_ModDbgParams_t *pstParam, MI_U32 u32Dev, MI_U32 u32Chn)
{
    MI_SCL_IMPL_DevRes_t *pstDev = &pstParam->pstSclModRes->stDevRes[u32Dev];
    MI_SCL_IMPL_ChnRes_t *pstChn;

    if (!pstParam->pstSclProcfsOps->OnMI_SCL_CHECK_DevChnCreate
        || pstParam->pstSclProcfsOps->OnMI_SCL_CHECK_DevChnCreate(u32Dev, u32Chn) != MI_SUCCESS)
    {
        return;
    }
    pstChn = pstDev->pstChnRes[u32Chn];
    CamProcSeqPrintf(m, "========== [dev %u, chn %u] ==========\n", u32Dev, u32Chn);
    CamProcSeqPrintf(m, "%-6s%-13s%-5s\n", "oMod", "Cmdq", "halM");
    CamProcSeqPrintf(m, "%-5d0x%-12px0x%-4x\n", pstChn->stHalTopRes.eOutMode, pstDev->pstCmdQInf, pstChn->stHalTopRes.eHalInMode);
    CamProcSeqPrintf(m, "\n");
    _HAL_SCL_DEBUG_ShowPipes(m, pstChn);
    _HAL_SCL_DEBUG_ShowBuffers(m, pstChn);
    _HAL_SCL_DEBUG_ShowHvsp(m, pstChn);
}

static void _HAL_SCL_DEBUG_ProcShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SCL_IMPL_ModDbgParams_t *pstParam = _HAL_SCL_DEBUG_GetParam();
    MI_U32 u32Dev;
    MI_U32 u32Chn;

    for (u32Dev = 0; pstParam && u32Dev < SCL_DEV_NUM; u32Dev++)
    {
        for (u32Chn = 0; u32Chn < SCL_CHN_NUM; u32Chn++)
        {
            if ((g_u32ShowDev == SCL_SHOW_ALL || g_u32ShowDev == u32Dev) && (g_u32ShowChn == SCL_SHOW_ALL || g_u32ShowChn == u32Chn))
            {
                _HAL_SCL_DEBUG_ShowChn(m, pstParam, u32Dev, u32Chn);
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
    CamProcSeqPrintf(m, "echo [Id] [up/down] [file_path_v] [file_path_h]\n");
}

static void _HAL_SCL_DEBUG_HvspWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SCL_IMPL_ModDbgParams_t *pstParam = _HAL_SCL_DEBUG_GetParam();
    char szLine[SCL_HVSP_LEN];
    char *apcArg[4];
    MI_U32 u32Port;

    if (!pstParam || !pstParam->pstSclProcfsOps->OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath)
    {
        return;
    }
    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg) || !MI_DEBUG_ParseNum(apcArg[0], U16_MAX, &u32Port)
        || (strcmp(apcArg[1], "up") && strcmp(apcArg[1], "down")))
    {
        DBG_ERR(476, "echo [Id] [up/down] [file_path_v] [file_path_h]\n");
        return;
    }
    pstParam->pstSclProcfsOps->OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath(u32Port, strcmp(apcArg[1], "up") == 0, apcArg[3], apcArg[2]);
}

static void _HAL_SCL_DEBUG_IntsShow(CamProcSeqFile_t *m, void *pPrivData)
{
    static const char *const apcIrqName[E_MI_SCL_IMPL_IRQ_MAX] = {"Vsync", "Done", "CrcFail"};
    HAL_SCL_COMMON_InModeType_e eInMode;
    MI_SCL_IMPL_IrqStat_t *pstStat = NULL;
    MI_U32 i;

    if (!_HAL_SCL_DEBUG_GetParam())
    {
        return;
    }
    for (eInMode = 0; eInMode < E_HAL_SCL_COMMON_INMODE_MAX; eInMode++)
    {
        MI_SCL_DEBUG_GetIrqStat(eInMode, &pstStat);
        if (pstStat->u16IrqCnt[0] == 0)
        {
            continue;
        }
        CamProcSeqPrintf(m, "%-25s[%s]\n", "InMode", g_apcInModeName[eInMode]);
        for (i = 0; i < ARRAY_SIZE(apcIrqName); i++)
        {
            CamProcSeqPrintf(m, "%-25s[%u]\n", apcIrqName[i], pstStat->u16IrqCnt[i]);
        }
        CamProcSeqPrintf(m, "%-25s[%llu]\n", "Vsync Interval Time(us)", pstStat->u64CurVsyncDiffVsyncTime);
        CamProcSeqPrintf(m, "%-25s[%llu]\n", "Active Time(us)", pstStat->u64CurVsyncDiffDoneTime);
        CamProcSeqPrintf(m, "%-25s[%llu]\n", "Vblanking Time(us)", pstStat->u64CurDoneDiffVsyncTime);
        CamProcSeqPrintf(m, "%-25s[%u.%02u]\n", "HW FPS", pstStat->u16HwFps100x / 100, pstStat->u16HwFps100x % 100);
        CamProcSeqPrintf(m, "------------------------------------\n");
    }
}

static const MI_DEBUG_ProcFile_t g_astSclFile[] = {
    {"clk", _HAL_SCL_DEBUG_ClkShow, _HAL_SCL_DEBUG_ClkWrite},
    {"limitRangeEn", _HAL_SCL_DEBUG_LimitRangeShow, _HAL_SCL_DEBUG_LimitRangeWrite},
    {"dbgmg", _HAL_SCL_DEBUG_MessageShow, _HAL_SCL_DEBUG_MessageWrite},
    {"func", _HAL_SCL_DEBUG_FuncShow, _HAL_SCL_DEBUG_FuncWrite},
    {"proc", _HAL_SCL_DEBUG_ProcShow, _HAL_SCL_DEBUG_ProcWrite},
    {"hvsp", _HAL_SCL_DEBUG_HvspShow, _HAL_SCL_DEBUG_HvspWrite},
    {"ints", _HAL_SCL_DEBUG_IntsShow, NULL},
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
