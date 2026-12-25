#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "../../interface/include/internal/kernel/mi_print.h"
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
#include "../../linux/init/scl/scl_init.h"
#include "mi_scl_datatype.h"
#include "../scl/hal_common/mhal_vpe.h"
#include "../../interface/include/scl/mi_scl_internal_datatype.h"
#include "../scl/hal_common/ifado/hal_scl_platform.h"
#include "../scl/hal_common/ifado/hal_scl_utility.h"
#include "../scl/mi_scl_impl_datatype.h"
#include "../../interface/include/debug/mi_scl_debug.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

extern MI_SCL_IMPL_ModDbgParams_t **g_pstSclModDbgParam;

struct HAL_SCL_DEBUG_ModuleParam_s
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;
    MI_U32 u32initHalSclDeBugCnt;
    CamProcEntry_t *pHalSclDeBugEntry;
};

typedef struct HAL_SCL_DEBUG_ModuleParam_s HAL_SCL_DEBUG_ModuleParam_t;

MI_S32 MI_SCL_DEBUG_GetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t **ppstClkCfg);
MI_S32 MI_SCL_DEBUG_SetClk(MI_SCL_IMPL_ClkType_e eClkType, MI_U32 u32ClkIdx);
void HAL_SCL_DEBUG_DumpCmdqTimeOutBankInfo(MI_SCL_IMPL_DevRes_t *pstDevRes);
static MI_SCL_IMPL_ProcfsOps_t *HAL_SCL_DEBUG_GetProcfsOps(void);
void _HAL_SCL_DEBUG_SplitString(MI_U8 *pStr, HAL_SCL_DEBUG_StringCfg_t *pstStrCfg, MI_U32 u32TblSize);
static void _HAL_SCL_DEBUG_ClkStore(char *u8Buf, int nLen, void *v);
static void _HAL_SCL_DEBUG_ClkShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SCL_DEBUG_LimitRangeEnStore(char *u8Buf, int nLen, void *v);
static void _HAL_SCL_DEBUG_LimitRangeEnShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SCL_DEBUG_MessageStore(char *u8Buf, int nLen, void *v);
static void _HAL_SCL_DEBUG_MessageShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SCL_DEBUG_FuncStore(char *u8Buf, int nLen, void *v);
static void _HAL_SCL_DEBUG_FuncShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SCL_DEBUG_ProcStore(char *u8Buf, int nLen, void *v);
static void _HAL_SCL_SYSFS_PrintChnProc(CamProcSeqFile_t *m, MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);
static void _HAL_SCL_DEBUG_ProcShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SCL_DEBUG_HvspStore(char *u8Buf, int nLen, void *v);
static void _HAL_SCL_DEBUG_HvspShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SCL_DEBUG_IntsStore(char *u8Buf, int nLen, void *v);
static void _HAL_SCL_DEBUG_IntsShow(CamProcSeqFile_t *m, void *v);

static HAL_SCL_DEBUG_ModuleParam_t g_stHalDbgModParam = {
    .DevId = 2,
    .ChnId = 6,
};

static void _HAL_SCL_DEBUG_IntsStore(char *u8Buf, int nLen, void *v)
{
    return;
}

static void _HAL_SCL_DEBUG_HvspShow(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "echo [Id] [up/down] [file_path_v] [file_path_h]\n");
    return;
}

static MI_SCL_IMPL_ProcfsOps_t *HAL_SCL_DEBUG_GetProcfsOps(void)
{
    MI_SCL_IMPL_ProcfsOps_t *pVal;

    if (((g_pstSclModDbgParam == (MI_SCL_IMPL_ModDbgParams_t **)0) || (*g_pstSclModDbgParam == (MI_SCL_IMPL_ModDbgParams_t *)0)) || (pVal = (*g_pstSclModDbgParam)->pstSclProcfsOps, pVal == (MI_SCL_IMPL_ProcfsOps_t *)0))
    {
        DBG_ERR(110, "proc ops is NULL\n");
        pVal = (MI_SCL_IMPL_ProcfsOps_t *)0;
    }
    return pVal;
}



static void _HAL_SCL_DEBUG_HvspStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    u32 num;
    MI_SCL_IMPL_ProcfsOps_t *pVal;
    u32 u32Val;
    char cVals[64];
    char cVals2[128];
    char cVals3[128];
    char cVals4[320];

    cVals4[0] = 0;
    cVals4[1] = 0;
    cVals4[2] = 0;
    cVals4[3] = 0;
    memset(cVals4 + 4, 0, 0x13c);
    u32Val = 0;
    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x3c);
    cVals2[0] = 0;
    cVals2[1] = 0;
    cVals2[2] = 0;
    cVals2[3] = 0;
    memset(cVals2 + 4, 0, 0x7c);
    cVals3[0] = 0;
    cVals3[1] = 0;
    cVals3[2] = 0;
    cVals3[3] = 0;
    memset(cVals3 + 4, 0, 0x7c);
    if (nLen > 0x13e)
    {
        nLen = 0x13f;
    }
    CamOsMemcpy(cVals4, u8Buf, nLen);
    cVals4[nLen] = 0;
    sts32 = CamOsSscanf(cVals4, "%d %s %s %s", &u32Val, cVals, cVals3, cVals2);
    if (sts32 == 4)
    {
        num = CamOsStrlen("up");
        sts32 = CamOsStrncmp(cVals, "up", num);
        pVal = HAL_SCL_DEBUG_GetProcfsOps();
        if ((pVal != (MI_SCL_IMPL_ProcfsOps_t *)0) && (pVal = HAL_SCL_DEBUG_GetProcfsOps(), pVal->OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath != (void *)0))
        {
            pVal = HAL_SCL_DEBUG_GetProcfsOps();
            pVal->OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath((MI_U16)u32Val, sts32 == 0, cVals2, cVals3);
        }
    }
    else
    {
        DBG_ERR(476, "%s is not in decimal or string form.\n", cVals4);
    }
    return;
}

static void _HAL_SCL_DEBUG_FuncStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    u32 u32Val;
    MI_SCL_IMPL_FuncType_e eFuncType;
    u32 u32Val2;
    char cVals[64];
    char cVals2[64];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x3c);
    u32Val2 = 0;
    cVals2[0] = 0;
    cVals2[1] = 0;
    cVals2[2] = 0;
    cVals2[3] = 0;
    memset(cVals2 + 4, 0, 0x3c);
    if (nLen > 0x3e)
    {
        nLen = 0x3f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%s %d", cVals2, &u32Val2);
    if (sts32 == 2)
    {
        u32Val = CamOsStrlen("reset");
        sts32 = CamOsStrncmp(cVals2, "reset", u32Val);
        eFuncType = E_MI_SCL_IMPL_FUNC_RESET;
        if (sts32 != 0)
        {
            u32Val = CamOsStrlen("jpe2sc");
            sts32 = CamOsStrncmp(cVals2, "jpe2sc", u32Val);
            if (sts32 == 0)
            {
                eFuncType = E_MI_SCL_IMPL_FUNC_JPE2SC_RDY;
            }
            else
            {
                u32Val = CamOsStrlen("ven2sc");
                sts32 = CamOsStrncmp(cVals2, "ven2sc", u32Val);
                if (sts32 == 0)
                {
                    eFuncType = E_MI_SCL_IMPL_FUNC_VEN2SC_RDY;
                }
                else
                {
                    u32Val = CamOsStrlen("ddaen");
                    sts32 = CamOsStrncmp(cVals2, "ddaen", u32Val);
                    if (sts32 == 0)
                    {
                        eFuncType = E_MI_SCL_IMPL_FUNC_DDA_EN;
                    }
                    else
                    {
                        u32Val = CamOsStrlen("ddahthmult");
                        sts32 = CamOsStrncmp(cVals2, "ddahthmult", u32Val);
                        if (sts32 == 0)
                        {
                            eFuncType = E_MI_SCL_IMPL_FUNC_DDA_HTH_MULT;
                        }
                        else
                        {
                            u32Val = CamOsStrlen("ddahthdiv");
                            sts32 = CamOsStrncmp(cVals2, "ddahthdiv", u32Val);
                            if (sts32 == 0)
                            {
                                eFuncType = E_MI_SCL_IMPL_FUNC_DDA_HTH_DIV;
                            }
                            else
                            {
                                u32Val = CamOsStrlen("ddavthmult");
                                sts32 = CamOsStrncmp(cVals2, "ddavthmult", u32Val);
                                if (sts32 == 0)
                                {
                                    eFuncType = E_MI_SCL_IMPL_FUNC_DDA_VTH_MULT;
                                }
                                else
                                {
                                    u32Val = CamOsStrlen("ddavthdiv");
                                    sts32 = CamOsStrncmp(cVals2, "ddavthdiv", u32Val);
                                    if (sts32 != 0)
                                    {
                                        DBG_ERR(262, "%s is not support Function type %d \n", cVals, 8);
                                        return;
                                    }
                                    eFuncType = E_MI_SCL_IMPL_FUNC_DDA_VTH_DIV;
                                }
                            }
                        }
                    }
                }
            }
        }
        MI_SCL_DEBUG_SetFuncVal(eFuncType, (MI_U8)u32Val2);
    }
    else
    {
        DBG_ERR(255, "%s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _HAL_SCL_DEBUG_FuncShow(CamProcSeqFile_t *m, void *v)
{
    char *pcVal;
    MI_SCL_IMPL_FuncType_e eFuncType;
    CamProcSeqFile_t *pVal;
    u32 u32Val;

    eFuncType = E_MI_SCL_IMPL_FUNC_RESET;
    u32Val = (u32)v & 0xffffff;
    pVal = m;
    do
    {
        MI_SCL_DEBUG_GetFuncVal(eFuncType, (MI_U8 *)((int)&u32Val + 3));
        if (eFuncType == E_MI_SCL_IMPL_FUNC_RESET)
        {
            pcVal = "reset";
        }
        else if (eFuncType == E_MI_SCL_IMPL_FUNC_JPE2SC_RDY)
        {
            pcVal = "jpe2sc";
        }
        else
        {
            pcVal = "ven2sc";
            if (eFuncType != E_MI_SCL_IMPL_FUNC_VEN2SC_RDY)
            {
                if (eFuncType == E_MI_SCL_IMPL_FUNC_DDA_EN)
                {
                    pcVal = "ddaen";
                }
                else if (eFuncType == E_MI_SCL_IMPL_FUNC_DDA_HTH_MULT)
                {
                    pcVal = "ddahthmult";
                }
                else if (eFuncType == E_MI_SCL_IMPL_FUNC_DDA_HTH_DIV)
                {
                    pcVal = "ddahthdiv";
                }
                else
                {
                    pcVal = "ddavthmult";
                    if (eFuncType != E_MI_SCL_IMPL_FUNC_DDA_VTH_MULT)
                    {
                        pcVal = "ddavthdiv";
                    }
                }
            }
        }
        eFuncType += E_MI_SCL_IMPL_FUNC_JPE2SC_RDY;
        CamProcSeqPrintf(m, "(%13s) [%d]\n", pcVal, u32Val >> 0x18);
    } while (eFuncType != E_MI_SCL_IMPL_FUNC_MAX);
    return;
}

static void _HAL_SCL_DEBUG_MessageStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    MI_U32 stU32;
    char cVals[64];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x3c);
    stU32 = 0;
    if (nLen > 0x3e)
    {
        nLen = 0x3f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%d", &stU32);
    if (sts32 == 1)
    {
        MI_SCL_DEBUG_SetDbgMsgLv(stU32);
    }
    else
    {
        DBG_ERR(222, "%s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _HAL_SCL_DEBUG_MessageShow(CamProcSeqFile_t *m, void *v)
{
    MI_U32 stU32;

    stU32 = 0;
    MI_SCL_DEBUG_GetDbgMsgLv(&stU32);
    CamProcSeqPrintf(m, "u32DbgMsgLv [%d]\n", stU32);
    return;
}

static void _HAL_SCL_DEBUG_LimitRangeEnStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    u32 u32Val;
    char cVals[64];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x3c);
    u32Val = 0;
    if (nLen > 0x3e)
    {
        nLen = 0x3f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%u", &u32Val);
    if (sts32 == 1)
    {
        MI_SCL_DEBUG_SetLimitRange((MI_BOOL)u32Val);
    }
    else
    {
        DBG_ERR(193, "%s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _HAL_SCL_DEBUG_LimitRangeEnShow(CamProcSeqFile_t *m, void *v)
{
    u32 u32Val;

    u32Val = (u32)v & 0xffffff;
    MI_SCL_DEBUG_GetLimitRange((MI_BOOL *)((int)&u32Val + 3));
    CamProcSeqPrintf(m, "LimitRangeEn [%d]\n", u32Val >> 0x18);
    return;
}

static void _HAL_SCL_DEBUG_ClkShow(CamProcSeqFile_t *m, void *v)
{
    MI_SCL_IMPL_ClkConfig_t *pstClkCfg = NULL;
    MI_U32 i;

    MI_SCL_DEBUG_GetClkCfg(0, &pstClkCfg);
    if (!pstClkCfg)
    {
        DBG_ERR(166, "GetClkCfg fail\n");
        return;
    }
    for (i = 0; i < pstClkCfg->u32MaxClkIdx; i++)
    {
        CamProcSeqPrintf(m, "[%u] %u", i, pstClkCfg->au32ClkRateHz[i]);
        if (pstClkCfg->u32ClkIdx == i)
            CamProcSeqPrintf(m, " <-------");
        CamProcSeqPrintf(m, "\n");
    }
}

static void _HAL_SCL_DEBUG_ClkStore(char *u8Buf, int nLen, void *v)
{
    MI_SCL_IMPL_ClkConfig_t *pstClkCfg = NULL;
    char szLine[64] = {0};
    MI_U32 u32Rate = 0;
    MI_U8 i;

    MI_SCL_DEBUG_GetClkCfg(0, &pstClkCfg);
    if (!pstClkCfg)
    {
        DBG_ERR(130, "GetClkCfg fail\n");
        return;
    }
    if (nLen > (int)sizeof(szLine) - 1)
        nLen = sizeof(szLine) - 1;
    CamOsMemcpy(szLine, u8Buf, nLen);
    szLine[nLen] = '\0';
    if (CamOsSscanf(szLine, "%u", &u32Rate) != 1)
    {
        DBG_ERR(138, " %s is not in hex or decimal form.\n", szLine);
        return;
    }
    for (i = 0; i < pstClkCfg->u32MaxClkIdx; i++)
    {
        if (pstClkCfg->au32ClkRateHz[i] == u32Rate)
        {
            CamOsPrintf("set clk %d, clkid %d \n", u32Rate, i);
            break;
        }
    }
    MI_SCL_DEBUG_SetClk(0, i);
}

static void _HAL_SCL_DEBUG_ProcStore(char *u8Buf, int nLen, void *v)
{
    char szBuf[64] = {0};
    u32 u32DevId = 0;
    u32 u32ChnId = 0;
    s32 s32Cnt;

    if (nLen > sizeof(szBuf) - 1)
    {
        nLen = sizeof(szBuf) - 1;
    }
    CamOsMemcpy(szBuf, u8Buf, nLen);
    szBuf[nLen] = 0;
    s32Cnt = CamOsSscanf(szBuf, "%u %u", &u32DevId, &u32ChnId);
    if (s32Cnt == 1)
    {
        g_stHalDbgModParam.DevId = u32DevId;
    }
    else if (s32Cnt == 2)
    {
        g_stHalDbgModParam.DevId = u32DevId;
        g_stHalDbgModParam.ChnId = u32ChnId;
    }
    else
    {
        DBG_ERR(310, "%s is not in hex or decimal form.\n", szBuf);
    }
}

static void _HAL_SCL_DEBUG_ProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;

    if (g_stHalDbgModParam.DevId < 2 && g_stHalDbgModParam.ChnId < (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2)
    {
        _HAL_SCL_SYSFS_PrintChnProc(m, g_stHalDbgModParam.DevId, g_stHalDbgModParam.ChnId);
        return;
    }
    for (DevId = 0; DevId < 2; DevId++)
    {
        for (ChnId = 0; ChnId < 6; ChnId++)
        {
            _HAL_SCL_SYSFS_PrintChnProc(m, DevId, ChnId);
        }
    }
}

static void _HAL_SCL_DEBUG_IntsShow(CamProcSeqFile_t *m, void *v)
{
    HAL_SCL_COMMON_InModeType_e eInMode;
    MI_SCL_IMPL_IrqStat_t *pstIrqStat = NULL;
    MI_U16 u16ProcessCnt = 0;
    char *pcName;
    int i;

    for (eInMode = E_HAL_SCL_COMMON_INMODE_ISP; eInMode != E_HAL_SCL_COMMON_INMODE_MAX; eInMode++)
    {
        MI_SCL_DEBUG_GetIrqStat(eInMode, &pstIrqStat);
        MI_SCL_DEBUG_GetProcessCnt(eInMode, &u16ProcessCnt);
        if (pstIrqStat->u16IrqCnt[0] == 0)
        {
            continue;
        }
        if (eInMode == E_HAL_SCL_COMMON_INMODE_ISP)
        {
            pcName = "isp_realtime";
        }
        else if (eInMode == E_HAL_SCL_COMMON_INMODE_VIF)
        {
            pcName = "vif_realtime";
        }
        else if (eInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
        {
            pcName = "rdma";
        }
        else
        {
            pcName = "rdma1";
        }
        CamProcSeqPrintf(m, "%-25s[%s]\n", "InMode", pcName);
        for (i = 0; i < 3; i++)
        {
            CamProcSeqPrintf(m, "%-25s[%u]\n", i == 0 ? "Vsync" : i == 1 ? "Done" : "CrcFail", pstIrqStat->u16IrqCnt[i]);
        }
        CamProcSeqPrintf(m, "%-25s[%llu]\n", "Vsync Interval Time(us)", pstIrqStat->u64CurVsyncDiffVsyncTime);
        CamProcSeqPrintf(m, "%-25s[%llu]\n", "Active Time(us)", pstIrqStat->u64CurVsyncDiffDoneTime);
        CamProcSeqPrintf(m, "%-25s[%llu]\n", "Vblanking Time(us)", pstIrqStat->u64CurDoneDiffVsyncTime);
        CamProcSeqPrintf(m, "%-25s[%u.%u]\n", "HW FPS", pstIrqStat->u16HwFps100x / 100, pstIrqStat->u16HwFps100x % 100);
        CamProcSeqPrintf(m, "------------------------------------\n");
    }
}

static void _HAL_SCL_SYSFS_PrintChnProc(CamProcSeqFile_t *m, MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_ChnRes_t *pstChn;
    u32 u32OutMode;
    u32 i;

    if (!HAL_SCL_DEBUG_GetProcfsOps() || !HAL_SCL_DEBUG_GetProcfsOps()->OnMI_SCL_CHECK_DevChnCreate)
    {
        return;
    }
    if (HAL_SCL_DEBUG_GetProcfsOps()->OnMI_SCL_CHECK_DevChnCreate(DevId, ChnId) != 0)
    {
        return;
    }
    pstChn = (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[DevId].pstChnRes[ChnId];
    if (!pstChn)
    {
        DBG_ERR(331, "pstChn Is Null\n");
        return;
    }
    CamProcSeqPrintf(m, "========== [dev %u, chn %u] ==========\n", DevId, ChnId);
    CamProcSeqPrintf(m, "%-6s%-13s%-5s\n", "oMod", "Cmdq", "halM");
    CamProcSeqPrintf(m, "%-5d0x%-12px0x%-4x\n", pstChn->stHalTopRes.eOutMode, (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[pstChn->devId].pstCmdQInf, pstChn->stHalTopRes.eHalInMode);
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s\n", "Port", "CrpE", "CrpX", "CrpY", "CrpW", "CrpH", "DdaW", "DdaH", "W", "H", "Filt", "BwEn", "BwX", "Mir", "Flip", "Type", "Comp", "Fmt", "EncN", "Crc");
    for (i = 0; i < 11; i++)
    {
        MI_SCL_IMPL_PipeAttr_t *pstAttr = &pstChn->astHalPipeRes[i].stAttr;

        u32OutMode = pstChn->stHalTopRes.eOutMode;
        if (u32OutMode & (1 << i))
        {
            CamProcSeqPrintf(m, "%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d\n", i, pstAttr->bCropEn, pstAttr->stPreCrop.u16X, pstAttr->stPreCrop.u16Y, pstAttr->stPreCrop.u16Width, pstAttr->stPreCrop.u16Height, pstChn->astHalPipeRes[i].stDdaHvspCfg.u16DdaOutW, pstChn->astHalPipeRes[i].stDdaHvspCfg.u16DdaOutH, pstAttr->stSize.u16Width, pstAttr->stSize.u16Height, pstAttr->eMhalFilterType, pstAttr->bByteWriteEn, pstAttr->u16HStart, pstAttr->bMirror, pstAttr->bFlip, pstAttr->eWdmaType, pstAttr->eCompress, pstAttr->eFormat, pstAttr->eEncDevNum, pstAttr->eCrc);
        }
    }
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-5s%-9s%-9s%-9s%-5s%-5s%-5s%-9s%-9s%-9s%-9s%-9s%-9s\n", "Port", "BufE", "Adr0", "Adr1", "Adr2", "Std0", "Std1", "Std2", "Start0", "Start1", "Start2", "End0", "End1", "End2");
    for (i = 0; i < 11; i++)
    {
        if (pstChn->stHalTopRes.eOutMode & (1 << i))
        {
            MHalVpeSclOutputPortBufferConfig_t *pstCfg = &pstChn->pstSclOutBuffConfig->stCfg[i];

            CamProcSeqPrintf(m, "%-5d%-5d%08llx %08llx %08llx %-5d%-5d%-5d%08llx %08llx %08llx %08llx %08llx %08llx \n", i, pstCfg->bEn, pstCfg->stBufferInfo.u64PhyAddr[0], pstCfg->stBufferInfo.u64PhyAddr[1], pstCfg->stBufferInfo.u64PhyAddr[2], pstCfg->stBufferInfo.u32Stride[0], pstCfg->stBufferInfo.u32Stride[1], pstCfg->stBufferInfo.u32Stride[2], pstCfg->stBufferInfo.u64PhyRingStartAddr[0], pstCfg->stBufferInfo.u64PhyRingStartAddr[1], pstCfg->stBufferInfo.u64PhyRingStartAddr[2], pstCfg->stBufferInfo.u64PhyEndAddr[0], pstCfg->stBufferInfo.u64PhyEndAddr[1], pstCfg->stBufferInfo.u64PhyEndAddr[2]);
        }
    }
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-9s%-9s%-9s%-9s%-9s%-9s%-5s%-5s%-5s%-5s\n", "Port", "HdrAdr0", "HdrAdr1", "HdrAdr2", "HSz0", "HSz1", "HSz2", "BufH", "BufS", "FIdx", "CIdx");
    for (i = 0; i < 11; i++)
    {
        if (pstChn->stHalTopRes.eOutMode & (1 << i))
        {
            MHalVpeSclOutputPortBufferConfig_t *pstCfg = &pstChn->pstSclOutBuffConfig->stCfg[i];

            CamProcSeqPrintf(m, "%-5d%08llx %08llx %08llx %08llx %08llx %08llx %-5d%-5d%-5d%-5d\n", i, pstCfg->stBufferInfo.u64HeaderBaseAddr[0], pstCfg->stBufferInfo.u64HeaderBaseAddr[1], pstCfg->stBufferInfo.u64HeaderBaseAddr[2], pstCfg->stBufferInfo.u64HeaderSize[0], pstCfg->stBufferInfo.u64HeaderSize[1], pstCfg->stBufferInfo.u64HeaderSize[2], pstCfg->stBufferInfo.u16RingBufHeight, pstCfg->stBufferInfo.u16RingBufStartLine, pstCfg->stBufferInfo.u16FrameIdx, pstCfg->stBufferInfo.u16ChnIdx);
        }
    }
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-5s%-5s%-5s%-6s%-6s%-5s%-6s%-6s%-5s%-5s%-6s\n", "Port", "Pln", "JpeL", "VenL", "HFixE", "HFixI", "HBcE", "VFixE", "VFixI", "VBcE", "LbEn", "BypEn");
    for (i = 0; i < 11; i++)
    {
        if (pstChn->stHalTopRes.eOutMode & (1 << i))
        {
            CamProcSeqPrintf(m, "%-5d%-5d%-5d%-5d%-6d%-6d%-5d%-6d%-6d%-5d%-5d%-6d\n", i, pstChn->astHalPipeRes[i].u16Plane, pstChn->astHalPipeRes[i].bJpeUnlock, pstChn->astHalPipeRes[i].bVencUnlock, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspHFixedTblEn, pstChn->astHalPipeRes[i].stDdaHvspCfg.u8HvspHFixedTblId, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspHBicubicEn, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspVFixedTblEn, pstChn->astHalPipeRes[i].stDdaHvspCfg.u8HvspVFixedTblId, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspVBicubicEn, pstChn->astHalPipeRes[i].stDdaHvspCfg.bLineBufMd, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspBypassEn);
        }
    }
}

void HAL_SCL_DEBUG_Init(void)
{
    static const struct
    {
        const char *name;
        CamProcReadCb show;
        CamProcWriteCb store;
    } astEntry[] = {
        {"clk", _HAL_SCL_DEBUG_ClkShow, _HAL_SCL_DEBUG_ClkStore},
        {"limitRangeEn", _HAL_SCL_DEBUG_LimitRangeEnShow, _HAL_SCL_DEBUG_LimitRangeEnStore},
        {"dbgmg", _HAL_SCL_DEBUG_MessageShow, _HAL_SCL_DEBUG_MessageStore},
        {"func", _HAL_SCL_DEBUG_FuncShow, _HAL_SCL_DEBUG_FuncStore},
        {"proc", _HAL_SCL_DEBUG_ProcShow, _HAL_SCL_DEBUG_ProcStore},
        {"hvsp", _HAL_SCL_DEBUG_HvspShow, _HAL_SCL_DEBUG_HvspStore},
        {"ints", _HAL_SCL_DEBUG_IntsShow, _HAL_SCL_DEBUG_IntsStore},
    };
    int i;

    g_stHalDbgModParam.pHalSclDeBugEntry = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_SCL);
    if (g_stHalDbgModParam.u32initHalSclDeBugCnt != 0 || !g_stHalDbgModParam.pHalSclDeBugEntry)
    {
        return;
    }
    g_stHalDbgModParam.u32initHalSclDeBugCnt = 1;
    for (i = 0; i < sizeof(astEntry) / sizeof(astEntry[0]); i++)
    {
        if (!CamProcCreate(astEntry[i].name, g_stHalDbgModParam.pHalSclDeBugEntry, astEntry[i].show, astEntry[i].store, NULL))
        {
            break;
        }
    }
    if (i == sizeof(astEntry) / sizeof(astEntry[0]))
    {
        return;
    }
    for (; i >= 0; i--)
    {
        CamProcRemoveEntry(astEntry[i].name, g_stHalDbgModParam.pHalSclDeBugEntry);
    }
}

void HAL_SCL_DEBUG_DeInit(void)
{
    if (g_stHalDbgModParam.u32initHalSclDeBugCnt != 0)
    {
        g_stHalDbgModParam.u32initHalSclDeBugCnt = 0;
        CamProcRemoveEntry("clk", g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("limitRangeEn", g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("dbgmg", g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("func", g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("proc", g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("hvsp", g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("ints", g_stHalDbgModParam.pHalSclDeBugEntry);
    }
}
