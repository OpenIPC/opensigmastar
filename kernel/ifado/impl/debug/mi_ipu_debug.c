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
#include "../../interface/include/ipu/mi_ipu_debug.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"

static MI_IPU_ProcFs_Callback_t *_MI_IPU_GetProcFsCallback(void);
static void _proc_serial_mode_show(CamProcSeqFile_t *m, void *v);
static void _proc_serial_mode_store(char *pBuf, int nLen, void *v);
static void _proc_auto_reset_show(CamProcSeqFile_t *m, void *v);
static void _proc_auto_reset_store(char *pBuf, int nLen, void *v);
static void _proc_ipu_log_show(CamProcSeqFile_t *m, void *v);
static void _proc_ipu_log_store(char *pBuf, int nLen, void *v);
static void _proc_ipu_status_show(CamProcSeqFile_t *m, void *v);
static void _proc_ipu_status_store(char *pBuf, int nLen, void *v);
static void _proc_freq_show(CamProcSeqFile_t *m, void *v);
static void _proc_freq_store(char *pBuf, int nLen, void *v);
static void _proc_version_show(CamProcSeqFile_t *m, void *v);
static void _proc_version_store(char *pBuf, int nLen, void *v);
static void _proc_debug_show(CamProcSeqFile_t *m, void *v);
static void _proc_debug_store(char *pBuf, int nLen, void *v);
static void _proc_time_stat_show(CamProcSeqFile_t *m, void *v);
static void _proc_time_stat_store(char *pBuf, int nLen, void *v);
static void _proc_monitor_bus_clk_show(CamProcSeqFile_t *m, void *v);
static void _proc_monitor_bus_clk_store(char *pBuf, int nLen, void *v);
static void _MI_IPU_ProcInit(void);
static void _MI_IPU_ProcDeInit(void);
void MI_IPU_Debug_Init(void);
void MI_IPU_Debug_DeInit(void);

static u32 g_initIpuProc;

static CamProcEntry_t *g_pRootIpuDir;

static MI_IPU_ProcFs_Callback_t **g_ppstProcFsCallback;

static MI_IPU_ProcFs_Callback_t *_MI_IPU_GetProcFsCallback(void)
{
    return *g_ppstProcFsCallback;
}

static void _proc_time_stat_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->time_stat_store != (procfs_store)0))
    {
        pVal->time_stat_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
    return;
}

static void _proc_debug_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->debug_store != (procfs_store)0))
    {
        pVal->debug_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
    return;
}

static void _proc_version_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->version_store != (procfs_store)0))
    {
        pVal->version_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
    return;
}

static void _proc_freq_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->freq_store != (procfs_store)0))
    {
        pVal->freq_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
    return;
}

static void _proc_ipu_status_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->ipu_status_store != (procfs_store)0))
    {
        pVal->ipu_status_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
    return;
}

static void _proc_ipu_log_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->ipu_log_store != (procfs_store)0))
    {
        pVal->ipu_log_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
    return;
}

static void _proc_auto_reset_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->auto_reset_store != (procfs_store)0))
    {
        pVal->auto_reset_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
    return;
}

static void _proc_serial_mode_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->serial_mode_store != (procfs_store)0))
    {
        pVal->serial_mode_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
    return;
}

static void _MI_IPU_ProcDeInit(void)
{
    if (g_pRootIpuDir != (CamProcEntry_t *)0)
    {
        g_pRootIpuDir = (CamProcEntry_t *)0;
        CamProcRemoveEntry("time_stat", (CamProcEntry_t *)g_initIpuProc);
        CamProcRemoveEntry("debug", (CamProcEntry_t *)g_initIpuProc);
        CamProcRemoveEntry("version", (CamProcEntry_t *)g_initIpuProc);
        CamProcRemoveEntry("freq", (CamProcEntry_t *)g_initIpuProc);
        CamProcRemoveEntry("ipu_status", (CamProcEntry_t *)g_initIpuProc);
        CamProcRemoveEntry("ipu_log", (CamProcEntry_t *)g_initIpuProc);
        CamProcRemoveEntry("auto_reset", (CamProcEntry_t *)g_initIpuProc);
        CamProcRemoveEntry("serial_mode", (CamProcEntry_t *)g_initIpuProc);
        return;
    }
    return;
}

static void _MI_IPU_ProcInit(void)
{
    CamProcEntry_t *pVal;

    g_initIpuProc = (u32)MI_DEVICE_GetProcHalDir_Tag(0x1d);
    if ((g_pRootIpuDir == (CamProcEntry_t *)0) && ((CamProcEntry_t *)g_initIpuProc != (CamProcEntry_t *)0))
    {
        g_pRootIpuDir = (CamProcEntry_t *)1;
        pVal = CamProcCreate("serial_mode", (CamProcEntry_t *)g_initIpuProc, _proc_serial_mode_show, _proc_serial_mode_store, (void *)0);
        if (pVal != (CamProcEntry_t *)0)
        {
            pVal = CamProcCreate("auto_reset", (CamProcEntry_t *)g_initIpuProc, _proc_auto_reset_show, _proc_auto_reset_store, (void *)0);
            if (pVal != (CamProcEntry_t *)0)
            {
                pVal = CamProcCreate("ipu_log", (CamProcEntry_t *)g_initIpuProc, _proc_ipu_log_show, _proc_ipu_log_store, (void *)0);
                if (pVal != (CamProcEntry_t *)0)
                {
                    pVal = CamProcCreate("ipu_status", (CamProcEntry_t *)g_initIpuProc, _proc_ipu_status_show, _proc_ipu_status_store, (void *)0);
                    if (pVal != (CamProcEntry_t *)0)
                    {
                        pVal = CamProcCreate("freq", (CamProcEntry_t *)g_initIpuProc, _proc_freq_show, _proc_freq_store, (void *)0);
                        if (pVal != (CamProcEntry_t *)0)
                        {
                            pVal = CamProcCreate("version", (CamProcEntry_t *)g_initIpuProc, _proc_version_show, _proc_version_store, (void *)0);
                            if (pVal != (CamProcEntry_t *)0)
                            {
                                pVal = CamProcCreate("debug", (CamProcEntry_t *)g_initIpuProc, _proc_debug_show, _proc_debug_store, (void *)0);
                                if (pVal != (CamProcEntry_t *)0)
                                {
                                    pVal = CamProcCreate("time_stat", (CamProcEntry_t *)g_initIpuProc, _proc_time_stat_show, _proc_time_stat_store, (void *)0);
                                    if (pVal != (CamProcEntry_t *)0)
                                    {
                                        return;
                                    }
                                    CamProcRemoveEntry("debug", (CamProcEntry_t *)g_initIpuProc);
                                }
                                CamProcRemoveEntry("version", (CamProcEntry_t *)g_initIpuProc);
                            }
                            CamProcRemoveEntry("freq", (CamProcEntry_t *)g_initIpuProc);
                        }
                        CamProcRemoveEntry("ipu_status", (CamProcEntry_t *)g_initIpuProc);
                    }
                    CamProcRemoveEntry("ipu_log", (CamProcEntry_t *)g_initIpuProc);
                }
                CamProcRemoveEntry("auto_reset", (CamProcEntry_t *)g_initIpuProc);
            }
            CamProcRemoveEntry("serial_mode", (CamProcEntry_t *)g_initIpuProc);
            return;
        }
    }
    return;
}

static void _proc_time_stat_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->time_stat_show != (procfs_show)0))
    {
        pVal->time_stat_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
    return;
}

static void _proc_debug_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->debug_show != (procfs_show)0))
    {
        pVal->debug_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
    return;
}

static void _proc_version_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->version_show != (procfs_show)0))
    {
        pVal->version_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
    return;
}

static void _proc_freq_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->freq_show != (procfs_show)0))
    {
        pVal->freq_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
    return;
}

static void _proc_ipu_status_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->ipu_status_show != (procfs_show)0))
    {
        pVal->ipu_status_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
    return;
}

static void _proc_ipu_log_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->ipu_log_show != (procfs_show)0))
    {
        pVal->ipu_log_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
    return;
}

static void _proc_auto_reset_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->auto_reset_show != (procfs_show)0))
    {
        pVal->auto_reset_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
    return;
}

static void _proc_serial_mode_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pVal;

    pVal = _MI_IPU_GetProcFsCallback();
    if ((pVal != (MI_IPU_ProcFs_Callback_t *)0) && (pVal->serial_mode_show != (procfs_show)0))
    {
        pVal->serial_mode_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
    return;
}

void MI_IPU_Debug_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 stS32;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(355, "fail to alloc memory for ipu debug\n");
    }
    else
    {
        CamOsMemset(pRegFunc, 0, 0x20);
        pRegFunc->OnDumpDevAttr = (void *)0;
        pRegFunc->OnDumpChannelAttr = (void *)0;
        pRegFunc->OnDumpInputPortAttr = (void *)0;
        pRegFunc->OnDumpOutPortAttr = (void *)0;
        pRegFunc->OnExecCmd = (void *)0;
        pRegFunc->OnDbgHalInit = _MI_IPU_ProcInit;
        pRegFunc->OnDbgHalDeInit = _MI_IPU_ProcDeInit;
        stS32 = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_IPU, pRegFunc, (void ***)&g_ppstProcFsCallback);
        if (stS32 == 0)
        {
            CamOsMemRelease(pRegFunc);
            CamOsPrintf("mi ipu debug init success\n");
            return;
        }
        CamOsMemRelease(pRegFunc);
        DBG_ERR(372, "ipu debug ops register fail\n");
    }
    return;
}

void MI_IPU_Debug_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_IPU);
    CamOsPrintf("mi ipu debug deinit success\n");
    return;
}
