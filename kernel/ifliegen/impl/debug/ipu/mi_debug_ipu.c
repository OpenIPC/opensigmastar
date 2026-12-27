#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "mi_ipu_debug.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

static MI_IPU_ProcFs_Callback_t **g_ppstProcFsCallback;

#define IPU_PROC_FILE(name)                                                   \
    static void _MI_IPU_DEBUG_Show_##name(CamProcSeqFile_t *m, void *v)       \
    {                                                                         \
        MI_IPU_ProcFs_Callback_t *pstCb = *g_ppstProcFsCallback;              \
                                                                              \
        if (pstCb && pstCb->name##_show)                                      \
        {                                                                     \
            pstCb->name##_show(m);                                            \
            return;                                                           \
        }                                                                     \
        CamProcSeqPrintf(m, "invalid\n");                                     \
    }                                                                         \
                                                                              \
    static void _MI_IPU_DEBUG_Store_##name(char *pBuf, int nLen, void *v)     \
    {                                                                         \
        MI_IPU_ProcFs_Callback_t *pstCb = *g_ppstProcFsCallback;              \
                                                                              \
        if (nLen > 0 && pstCb && pstCb->name##_store)                         \
        {                                                                     \
            pstCb->name##_store(pBuf, nLen);                                  \
            return;                                                           \
        }                                                                     \
        CamOsPrintf("invalid\n");                                             \
    }

IPU_PROC_FILE(serial_mode)
IPU_PROC_FILE(auto_reset)
IPU_PROC_FILE(ipu_log)
IPU_PROC_FILE(ipu_status)
IPU_PROC_FILE(freq)
IPU_PROC_FILE(version)
IPU_PROC_FILE(debug)
IPU_PROC_FILE(time_stat)
IPU_PROC_FILE(perf_timeout)
IPU_PROC_FILE(engine_timeout)

static const MI_DEBUG_ProcFile_t g_astIpuFiles[] = {
    {"serial_mode", _MI_IPU_DEBUG_Show_serial_mode, _MI_IPU_DEBUG_Store_serial_mode},
    {"auto_reset", _MI_IPU_DEBUG_Show_auto_reset, _MI_IPU_DEBUG_Store_auto_reset},
    {"ipu_log", _MI_IPU_DEBUG_Show_ipu_log, _MI_IPU_DEBUG_Store_ipu_log},
    {"ipu_status", _MI_IPU_DEBUG_Show_ipu_status, _MI_IPU_DEBUG_Store_ipu_status},
    {"freq", _MI_IPU_DEBUG_Show_freq, _MI_IPU_DEBUG_Store_freq},
    {"version", _MI_IPU_DEBUG_Show_version, _MI_IPU_DEBUG_Store_version},
    {"debug", _MI_IPU_DEBUG_Show_debug, _MI_IPU_DEBUG_Store_debug},
    {"time_stat", _MI_IPU_DEBUG_Show_time_stat, _MI_IPU_DEBUG_Store_time_stat},
    {"perf_timeout", _MI_IPU_DEBUG_Show_perf_timeout, _MI_IPU_DEBUG_Store_perf_timeout},
    {"engine_timeout", _MI_IPU_DEBUG_Show_engine_timeout, _MI_IPU_DEBUG_Store_engine_timeout},
};

static MI_DEBUG_ProcDir_t g_stIpuDir = MI_DEBUG_PROC_DIR(g_astIpuFiles);

static void _MI_IPU_DEBUG_CreateFiles(void)
{
    MI_DEBUG_CreateFiles(&g_stIpuDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_IPU));
}

static void _MI_IPU_DEBUG_RemoveFiles(void)
{
    MI_DEBUG_RemoveFiles(&g_stIpuDir);
}

static const mi_sys_ModuleDevProcfsOps_t g_stIpuOps = {
    .OnDbgHalInit   = _MI_IPU_DEBUG_CreateFiles,
    .OnDbgHalDeInit = _MI_IPU_DEBUG_RemoveFiles,
};

void MI_IPU_Debug_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_IPU, "ipu", &g_stIpuOps, (void ***)&g_ppstProcFsCallback);
}

void MI_IPU_Debug_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_IPU);
    CamOsPrintf("mi ipu debug deinit success\n");
}
