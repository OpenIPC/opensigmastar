#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "internal/kernel/mi_print.h"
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
#include "../ipu/include/mi_ipu_debug.h"
#include "internal/kernel/mi_common_internal.h"

static void _proc_serial_mode_show(CamProcSeqFile_t *m, void *v);
static void _proc_auto_reset_show(CamProcSeqFile_t *m, void *v);
static void _proc_ipu_log_show(CamProcSeqFile_t *m, void *v);
static void _proc_ipu_status_show(CamProcSeqFile_t *m, void *v);
static void _proc_freq_show(CamProcSeqFile_t *m, void *v);
static void _proc_version_show(CamProcSeqFile_t *m, void *v);
static void _proc_debug_show(CamProcSeqFile_t *m, void *v);
static void _proc_time_stat_show(CamProcSeqFile_t *m, void *v);
static void _proc_monitor_bus_clk_show(CamProcSeqFile_t *m, void *v);
static void _proc_monitor_bus_clk_store(char *pBuf, int nLen, void *v);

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
}

static void _MI_IPU_ProcDeInit(void)
{
    if (g_initIpuProc != 0)
    {
        g_initIpuProc = 0;
        CamProcRemoveEntry("monitor_bus_clk",g_pRootIpuDir);
        CamProcRemoveEntry("time_stat",g_pRootIpuDir);
        CamProcRemoveEntry("debug",g_pRootIpuDir);
        CamProcRemoveEntry("version",g_pRootIpuDir);
        CamProcRemoveEntry("freq",g_pRootIpuDir);
        CamProcRemoveEntry("ipu_status",g_pRootIpuDir);
        CamProcRemoveEntry("ipu_log",g_pRootIpuDir);
        CamProcRemoveEntry("auto_reset",g_pRootIpuDir);
        CamProcRemoveEntry("serial_mode",g_pRootIpuDir);
    }
}

static void _MI_IPU_ProcInit(void)
{
    void *pVal;

    g_pRootIpuDir = MI_DEVICE_GetProcHalDir_Tag(0x1d);
    if ((g_initIpuProc == 0) && (g_pRootIpuDir))
    {
        g_initIpuProc = 1;
        pVal = CamProcCreate("serial_mode", g_pRootIpuDir, _proc_serial_mode_show, _proc_serial_mode_store, NULL);
        if (pVal)
        {
            pVal = CamProcCreate("auto_reset", g_pRootIpuDir, _proc_auto_reset_show, _proc_auto_reset_store, NULL);
            if (pVal)
            {
                pVal = CamProcCreate("ipu_log", g_pRootIpuDir, _proc_ipu_log_show, _proc_ipu_log_store, NULL);
                if (pVal)
                {
                    pVal = CamProcCreate("ipu_status", g_pRootIpuDir, _proc_ipu_status_show, _proc_ipu_status_store, NULL);
                    if (pVal)
                    {
                        pVal = CamProcCreate("freq", g_pRootIpuDir, _proc_freq_show, _proc_freq_store, NULL );
                        if (pVal)
                        {
                            pVal = CamProcCreate("version", g_pRootIpuDir, _proc_version_show, _proc_version_store, NULL);
                            if (pVal)
                            {
                                pVal = CamProcCreate("debug", g_pRootIpuDir, _proc_debug_show, _proc_debug_store, NULL);
                                if (pVal)
                                {
                                    pVal = CamProcCreate("time_stat", g_pRootIpuDir, _proc_time_stat_show, _proc_time_stat_store, NULL);
                                    if (pVal)
                                    {
                                        pVal = CamProcCreate("monitor_bus_clk", g_pRootIpuDir, _proc_monitor_bus_clk_show, _proc_monitor_bus_clk_store, NULL);
                                        if (pVal)
                                        {
                                            return;
                                        }
                                        CamProcRemoveEntry("time_stat", g_pRootIpuDir);
                                    }
                                    CamProcRemoveEntry("debug", g_pRootIpuDir);
                                }
                                CamProcRemoveEntry("version", g_pRootIpuDir);
                            }
                            CamProcRemoveEntry("freq", g_pRootIpuDir);
                        }
                        CamProcRemoveEntry("ipu_status", g_pRootIpuDir);
                    }
                    CamProcRemoveEntry("ipu_log", g_pRootIpuDir);
                }
                CamProcRemoveEntry("auto_reset", g_pRootIpuDir);
            }
            CamProcRemoveEntry("serial_mode", g_pRootIpuDir);
            return;
        }
    }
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
}

static void _proc_monitor_bus_clk_show(CamProcSeqFile_t *m, void *v)
{
    MI_IPU_ProcFs_Callback_t *pstCallback;

    pstCallback = _MI_IPU_GetProcFsCallback();
    if ((pstCallback) && (pstCallback->monitor_bus_clk_show != (procfs_show)0x0))
    {
        pstCallback->monitor_bus_clk_show(m);
        return;
    }
    CamProcSeqPrintf(m, "invalid\n");
}

static void _proc_monitor_bus_clk_store(char *pBuf, int nLen, void *v)
{
    MI_IPU_ProcFs_Callback_t *pstCallback;

    pstCallback = _MI_IPU_GetProcFsCallback();
    if ((pstCallback) && (pstCallback->monitor_bus_clk_store != (procfs_store)0x0))
    {
        pstCallback->monitor_bus_clk_store(pBuf, nLen);
        return;
    }
    CamOsPrintf("invalid\n");
}

void MI_IPU_Debug_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 s32Res;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(387, "fail to alloc memory for ipu debug\n");
    }
    else
    {
        CamOsMemset(pRegFunc, 0, 0x20);
        pRegFunc->OnDumpDevAttr = NULL;
        pRegFunc->OnDumpChannelAttr = NULL;
        pRegFunc->OnDumpInputPortAttr = NULL;
        pRegFunc->OnDumpOutPortAttr = NULL;
        pRegFunc->OnExecCmd = NULL;
        pRegFunc->OnDbgHalInit = _MI_IPU_ProcInit;
        pRegFunc->OnDbgHalDeInit = _MI_IPU_ProcDeInit;
        s32Res = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_IPU, pRegFunc, (void ***)&g_ppstProcFsCallback);
        if (s32Res == 0)
        {
            CamOsMemRelease(pRegFunc);
            CamOsPrintf("mi ipu debug init success\n");
            return;
        }
        CamOsMemRelease(pRegFunc);
        DBG_ERR(404, "ipu debug ops register fail\n");
    }
}

void MI_IPU_Debug_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_IPU);
    CamOsPrintf("mi ipu debug deinit success\n");
}
