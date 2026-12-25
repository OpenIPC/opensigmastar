#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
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
#include "../venc/hal_common/hal/common/inc/mhve_def.h"
#include "mi_venc_datatype.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "../venc/mi_venc_impl.h"
#include "../venc/inc/venc_util.h"
#include "../venc/inc/mi_venc_modparam.h"
#include "../venc/hal_common/hal/common/inc/hal_vcodec_common.h"
#include "../venc/hal_common/hal/ifado/venc/sstar_v5/venc/inc/hal_venc_common.h"
#include "../venc/hal_common/hal/ifado/jpe/inc/hal_jpe_defs.h"
#include "../venc/mi_venc_core.h"
#include "../venc/mi_venc_drvcfg.h"
#include "../venc/mi_venc_debug.h"
#include "../venc/hal_common/hal/ifado/venc/inc/fwRiscvIf.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

extern MI_VENC_DEBUG_ModuleParam_t **g_ppstVencModuleParam;

typedef struct
{
    char *pu8Strs[16];
    uint32 u32Size;
} VencDebugStrArray;

static MI_VENC_DEBUG_ProcfsOps_t *_HalVencDebugGetProcOps(void);
static char *VencDebugRemoveSpace(char *pu8SrcStr);
static inline char *VencDebugSplitStr(char *pu8SrcStr, const char *pu8Delimit, VencDebugStrArray *pstDescStrArray);
static void VencDebugProcSetRcParam(uint32 u32DevId, uint32 u32ChnId, char **pu8CfgParam, int32 s32TotalLine);
static int VencDebugProcSetParam(uint32 u32DevId, uint32 u32ChnId, char **pu8CfgParam, int32 s32TotalLine);
static int VencDebugProcParseCfg(uint32 u32DevId, uint32 u32ChnId, const char *pu8CfgName);
static void _VencExLogProcShow(CamProcSeqFile_t *m, void *v);
static void _VencExlogProcWrite(char *u8Buf, int nLen, void *v);
static void _VencSetParamProcShow(CamProcSeqFile_t *m, void *v);
static void _VencSetParamProcWrite(char *u8Buf, int nLen, void *v);
static void _VencLogCtrlProcShow(CamProcSeqFile_t *m, void *v);
static void _VencLogCtrlProcWrite(char *u8Buf, int nLen, void *v);

static u8 g_u8initHalVencProc;

static CamProcEntry_t *g_pRootHalVencDir;

static MI_VENC_DEBUG_ProcfsOps_t *_HalVencDebugGetProcOps(void)
{
    MI_VENC_DEBUG_ProcfsOps_t *pVal;

    if ((g_ppstVencModuleParam == (MI_VENC_DEBUG_ModuleParam_t **)0) || (*g_ppstVencModuleParam == (MI_VENC_DEBUG_ModuleParam_t *)0))
    {
        DBG_ERR(51, "proc ops = NULL, need create dev\n");
        pVal = (MI_VENC_DEBUG_ProcfsOps_t *)0;
    }
    else
    {
        if ((*g_ppstVencModuleParam)->pstVencProcfsOps == (MI_VENC_DEBUG_ProcfsOps_t *)0)
        {
            DBG_ERR(47, "proc ops = NULL, need create dev\n");
        }
        pVal = (*g_ppstVencModuleParam)->pstVencProcfsOps;
    }
    return pVal;
}

static void _VencLogCtrlProcWrite(char *u8Buf, int nLen, void *v)
{
    MI_VENC_DEBUG_ProcfsOps_t *pVal;
    MI_U32 stU32;
    void *pVal2;

    stU32 = 0;
    pVal2 = v;
    pVal = _HalVencDebugGetProcOps();
    if (pVal != (MI_VENC_DEBUG_ProcfsOps_t *)0)
    {
        CamOsSscanf(u8Buf, "%u", &stU32);
        pVal->VencProcWriteLogCtrl(stU32);
    }
    return;
}

static void _VencLogCtrlProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_DEBUG_ProcfsOps_t *pVal;

    pVal = _HalVencDebugGetProcOps();
    if (pVal != (MI_VENC_DEBUG_ProcfsOps_t *)0)
    {
        pVal->VencProcShowLogCtrl((PROC_PRINT)CamProcSeqPrintf, m, v);
        return;
    }
    return;
}

static void _VencExLogProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_DEBUG_ProcfsOps_t *pVal;

    pVal = _HalVencDebugGetProcOps();
    if (pVal != (MI_VENC_DEBUG_ProcfsOps_t *)0)
    {
        pVal->VencProcShowExlog((PROC_PRINT)CamProcSeqPrintf, m, v);
        return;
    }
    return;
}

static void _VencExlogProcWrite(char *u8Buf, int nLen, void *v)
{
    MI_VENC_DEBUG_ProcfsOps_t *pVal;
    char *pcVal;
    s32 sts32;
    MI_U32 stU32;
    MI_U8 *pVal2;
    MI_U8 *pVal3;
    MI_U32 stU322;
    MI_U32 stU323;
    MI_U8 *pVal4;
    MI_U8 stU8s[64];
    MI_U8 stU8s2[128];

    stU8s2[0] = 0;
    stU8s2[1] = 0;
    stU8s2[2] = 0;
    stU8s2[3] = 0;
    memset(stU8s2 + 4, 0, 0x7c);
    stU8s[0] = 0;
    stU8s[1] = 0;
    stU8s[2] = 0;
    stU8s[3] = 0;
    memset(stU8s + 4, 0, 0x3c);
    stU322 = 0;
    stU323 = 0;
    pVal4 = (MI_U8 *)0;
    pVal = _HalVencDebugGetProcOps();
    if (pVal == (MI_VENC_DEBUG_ProcfsOps_t *)0)
        goto next3;
    pcVal = CamOsStrstr(u8Buf, "ramlog ");
    if (pcVal == u8Buf)
    {
        pVal2 = stU8s2;
        pVal3 = pVal2;
        sts32 = CamOsSscanf(pcVal, "%s %d %s", stU8s, &stU322, pVal2);
        if (sts32 == 3)
        {
            stU32 = stU322;
        }
        else
        {
            sts32 = CamOsSscanf(pcVal, "%s %d", stU8s, &stU322, pVal3);
            if (sts32 != 2)
            {
                DBG_ERR(89, "Wrong tag:please cat /proc/mi_modules/mi_venc/debug_hal/ex_log to see how to use\n");
                goto next2;
            }
            pVal2 = (MI_U8 *)0;
            stU32 = stU322;
        }
    next:
        pVal->VencProcWriteRamlog(stU8s, stU32, pVal2);
    }
    else
    {
        pcVal = CamOsStrstr(u8Buf, "rclog ");
        if (u8Buf == pcVal)
        {
            sts32 = CamOsSscanf(pcVal, "%s %d %d", stU8s, &stU323, &pVal4);
            if (sts32 == 3)
            {
                stU32 = stU323;
                pVal2 = pVal4;
                goto next;
            }
            DBG_ERR(100, "Wrong tag:please cat /proc/mi_modules/mi_venc/debug_hal/ex_log to see how to use\n");
        }
        else
        {
            DBG_ERR(105, "Wrong tag:please cat /proc/mi_modules/mi_venc/debug_hal/ex_log to see how to use\n");
        }
    next2:;
    }
next3:
    return;
}

void HalVencProcInit(void)
{
    g_pRootHalVencDir = MI_DEVICE_GetProcHalDir_Tag(2);
    if ((g_u8initHalVencProc == 0) && (g_pRootHalVencDir != (CamProcEntry_t *)0))
    {
        g_u8initHalVencProc = 0x01;
        CamProcCreate("ex_log", g_pRootHalVencDir, _VencExLogProcShow, _VencExlogProcWrite, (void *)0);
        CamProcCreate("log_ctrl", g_pRootHalVencDir, _VencLogCtrlProcShow, _VencLogCtrlProcWrite, (void *)0);
    }
    return;
}

void HalVencProcDeInit(void)
{
    if (g_u8initHalVencProc != 0)
    {
        g_u8initHalVencProc = 0;
        CamProcRemoveEntry("ex_log", g_pRootHalVencDir);
        CamProcRemoveEntry("set_param", g_pRootHalVencDir);
        CamProcRemoveEntry("log_ctrl", g_pRootHalVencDir);
        CamProcRemoveEntry("venc_scdn_table", g_pRootHalVencDir);
        return;
    }
    return;
}
