#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/task_stack.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_proc.h"
#include "mi_sys_proc_dev.h"
#include "mi_sys_cmd.h"
#include "mi_sys_common.h"

#define MI_SYS_PROC_ITEM_MAX 24
#define MI_SYS_PROC_ARGS_MAX 32
#define MI_SYS_PROC_LINE_MAX 256

struct mi_sys_CommonInfoProcfsOps_s
{
    MI_S32 (*read)(MI_SYS_DEBUG_HANDLE_t);
    MI_S32 (*write)(MI_SYS_DEBUG_HANDLE_t, const char **, int);
};
typedef struct mi_sys_CommonInfoProcfsOps_s mi_sys_CommonInfoProcfsOps_t;

struct COMMONINFO_PROC_ITEM_S
{
    u8                           entry_name[32];
    CamProcEntry_t *             entry;
    DRV_PROC_READ_FN             read;
    DRV_PROC_WRITE_FN            write;
    mi_sys_CommonInfoProcfsOps_t Ops;
};
typedef struct COMMONINFO_PROC_ITEM_S COMMONINFO_PROC_ITEM_S;

typedef MI_BOOL (*IS_P_MATCH)(int, const char *, const char *);

extern COMMON_PROC_PARAM_S s_stAllocatorProc;

inline CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);

static CamOsTsem_t s_proc_mutex_lock;
static CamOsTsem_t s_allocator_proc_mutex_lock;

CamProcEntry_t *g_pCMPI_proc     = NULL;
CamProcEntry_t *g_pSigmastar_proc = NULL;
CamProcEntry_t *g_pMma_proc      = NULL;
CamProcEntry_t *g_pLog_proc      = NULL;
CamProcEntry_t *g_pCOMMON_proc   = NULL;

static DRV_PROC_ITEM_S       s_proc_items[MI_SYS_PROC_ITEM_MAX];
static ALLOCATOR_PROC_ITEM_S s_allocator_proc_items[MI_SYS_PROC_ITEM_MAX];

MI_SYS_DRV_HANDLE gp_hSysDrv = NULL;

char *dbgStrAffix[12] = {
    "",
    "[MI ERR] %s[%d]: ",
    "[MI WRN] %s[%d]: ",
    "[MI API] %s[%d]: ",
    "[MI KMSG] %s[%d]: ",
    "[MI INFO] %s[%d]: ",
    "[MI DBG] %s[%d]: ",
    "[MI TRA] %s[%d]: ",
    ">>>%s[%d] ",
    "<<<%s[%d] ",
    "<<<%s[%d] ",
    ASCII_COLOR_END,
};

const char *MI_SYS_Proc_StripFileName(const char *file)
{
    int len = strlen(file);

    while (len)
    {
        if (file[len] == '/')
        {
            len++;
            break;
        }
        len--;
    }
    return file + len;
}

static inline char *MI_SYS_Proc_Fmt(char *str, char *str1, int logv, const char *kmsgfmt, const char *color,
                                    const char *fmt, const char *file, const char *func, MI_VIRT line)
{
    int   len;
    int   len1;
    char *pStr = str;

    len = snprintf(str, MI_SYS_PROC_LINE_MAX - 7, "%s%s%s", kmsgfmt, color ? color : "", dbgStrAffix[logv]);
    if (*func == '\0')
    {
        len  = snprintf(str1, MI_SYS_PROC_LINE_MAX - 7, str, MI_SYS_Proc_StripFileName(file), line);
        pStr = str1;
    }
    len1 = snprintf(pStr + len, MI_SYS_PROC_LINE_MAX - 7 - len, "%s", fmt);
    if (color)
    {
        snprintf(pStr + len1 + len, 7, "%s", dbgStrAffix[11]);
    }
    return pStr;
}

MI_S32 MI_SYS_Proc_Print(int level, int logv, const char *kmsgfmt, const char *color, const char *fmt,
                         void *fP_printMatch, const char *file, ...)
{
    MI_U32      len = 0;
    va_list     args;
    va_list     argp;
    const char *func;
    MI_VIRT     line;

    va_start(argp, file);
    va_start(args, file);
    func = va_arg(args, const char *);
    line = va_arg(args, MI_VIRT);

    if (!fP_printMatch || ((IS_P_MATCH)fP_printMatch)(level, file, func))
    {
        char  nLineStr[MI_SYS_PROC_LINE_MAX]  = {0};
        char  nLineStr0[MI_SYS_PROC_LINE_MAX] = {0};
        char  nLineStr1[MI_SYS_PROC_LINE_MAX] = {0};
        char *pStr;

        pStr = MI_SYS_Proc_Fmt(nLineStr0, nLineStr1, logv, kmsgfmt, color, fmt, file, func, line);
        if (*func == '\0')
        {
            len = vsnprintf(nLineStr, sizeof(nLineStr), pStr, args);
        }
        else
        {
            len = vsnprintf(nLineStr, sizeof(nLineStr), pStr, argp);
        }
        if (len >= sizeof(nLineStr))
        {
            nLineStr[255] = '\0';
            nLineStr[254] = '\n';
            nLineStr[253] = '.';
            nLineStr[252] = '.';
            nLineStr[251] = '.';
        }
        CamOsPrintf("%s", nLineStr);
    }
    va_end(args);
    va_end(argp);
    return len;
}

static inline void _MI_SYS_PROC_CommonInfo_ReadProc(CamProcSeqFile_t *q, void *pData)
{
    COMMONINFO_PROC_ITEM_S *item   = (COMMONINFO_PROC_ITEM_S *)pData;
    MI_SYS_DEBUG_HANDLE_t   handle = {.OnPrintOut = MI_SYS_Proc_DevOnPrintOutSeqWrite, .file = q};

    MI_SYS_BUG_ON(184, item->read != _MI_SYS_PROC_CommonInfo_ReadProc);
    if (item->Ops.read)
    {
        item->Ops.read(handle);
    }
    else
    {
        CamOsPrintf("not realize read proc\n");
    }
}

static void _MI_SYS_PROC_CommonInfo_WriteProc(char *pBuf, int nLen, void *pData)
{
    char                    szBuf[250] = {0};
    size_t                  buf_copied_size;
    const char *            args[MI_SYS_PROC_ARGS_MAX] = {0};
    int                     c                          = 0;
    char *                  p                          = szBuf;
    char                    tc;
    COMMONINFO_PROC_ITEM_S *item   = (COMMONINFO_PROC_ITEM_S *)pData;
    MI_SYS_DEBUG_HANDLE_t   handle = {.OnPrintOut = MI_SYS_Proc_DevOnPrintOutVprintk, .file = pData};

    MI_SYS_BUG_ON(214, item->write != _MI_SYS_PROC_CommonInfo_WriteProc);

    buf_copied_size = min((size_t)nLen, sizeof(szBuf) - 1);
    memcpy(szBuf, pBuf, buf_copied_size);

    do
    {
        p += strspn(p, " \t\r\f\v");
        if (*p == '\n' || *p == '\0')
        {
            break;
        }
        args[c++] = p;
        p += strcspn(p, " \t\n\r\f\v");
        tc   = *p;
        *p++ = '\0';
    } while (tc != '\n' && tc != '\0' && c < MI_SYS_PROC_ARGS_MAX);

    if (!c)
    {
        return;
    }
    if (c == MI_SYS_PROC_ARGS_MAX)
    {
        DBG_ERR(232, "%s :%d \n", __FUNCTION__, 232);
        return;
    }
    item->Ops.write(handle, args, c);
}

COMMON_PROC_PARAM_S s_stCommonInfoProc = {
    .pfnReadProc  = _MI_SYS_PROC_CommonInfo_ReadProc,
    .pfnWriteProc = _MI_SYS_PROC_CommonInfo_WriteProc,
};

inline CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry)
{
    return proc_dir_entry;
}

static inline DRV_PROC_ITEM_S *_MI_SYS_PROC_AddDev(char *entry_name, DRV_PROC_EX_S *pFnOp,
                                                   mi_sys_ModuleDevProcfsOps_t *Ops, CamProcEntry_t *dir_entry)
{
    CamProcEntry_t *entry;
    int             i;

    if (!entry_name || strlen(entry_name) >= sizeof(s_proc_items[0].entry_name))
    {
        return NULL;
    }

    CamOsTsemDown(&s_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (!s_proc_items[i].entry)
        {
            break;
        }
    }
    if (i == MI_SYS_PROC_ITEM_MAX)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        DBG_ERR(274, "ERROR: add proc entry %s over LIMIT:%#x\n", entry_name, MI_SYS_PROC_ITEM_MAX);
        return NULL;
    }

    strncpy(s_proc_items[i].entry_name, entry_name, strlen(entry_name));
    s_proc_items[i].entry_name[strlen(entry_name)] = '\0';
    if (pFnOp)
    {
        s_proc_items[i].read  = pFnOp->fnRead;
        s_proc_items[i].write = pFnOp->fnWrite;
    }
    else
    {
        s_proc_items[i].read  = NULL;
        s_proc_items[i].write = NULL;
    }
    s_proc_items[i].Ops = *Ops;

    if (dir_entry)
    {
        entry = CamProcCreate(entry_name, dir_entry, s_proc_items[i].read, s_proc_items[i].write, &s_proc_items[i]);
        s_proc_items[i].dir_entry = dir_entry;
    }
    else
    {
        if (strncmp(entry_name, "mi_fb", 5) != 0)
        {
            CamOsTsemUp(&s_proc_mutex_lock);
            DBG_ERR(309, "fail,error! this case only support mi_fbxxx!!!\n");
            MI_SYS_BUG(310);
        }
        entry = CamProcCreate(entry_name, g_pCMPI_proc, s_proc_items[i].read, s_proc_items[i].write, &s_proc_items[i]);
        s_proc_items[i].dir_entry = g_pCMPI_proc;
    }

    if (!entry)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        return NULL;
    }
    s_proc_items[i].entry = entry;
    CamOsTsemUp(&s_proc_mutex_lock);
    return &s_proc_items[i];
}

static inline void _MI_SYS_PROC_RemoveDev(char *entry_name)
{
    int i;

    CamOsTsemDown(&s_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (strncmp(s_proc_items[i].entry_name, entry_name, strlen(entry_name) + 1) == 0)
        {
            break;
        }
    }
    if (i != MI_SYS_PROC_ITEM_MAX)
    {
        CamProcRemoveEntry(s_proc_items[i].entry_name, s_proc_items[i].dir_entry);
        s_proc_items[i].entry     = NULL;
        s_proc_items[i].dir_entry = NULL;
    }
    CamOsTsemUp(&s_proc_mutex_lock);
}

DRV_PROC_ITEM_S *MI_SYS_PROC_AddDev(char *entry_name, DRV_PROC_EX_S *pFnOp, mi_sys_ModuleDevProcfsOps_t *Ops,
                                    CamProcEntry_t *dir_entry)
{
    return _MI_SYS_PROC_AddDev(entry_name, pFnOp, Ops, dir_entry);
}

void MI_SYS_PROC_RemoveDev(char *entry_name)
{
    _MI_SYS_PROC_RemoveDev(entry_name);
}

MI_S32 MI_SYS_Proc_AllocatorCreate(MI_U8 *allocator_proc_name, mi_sys_AllocatorProcfsOps_t *Ops,
                                   void *allocator_private_data)
{
    CamProcEntry_t *entry;
    int             i;

    if (!allocator_proc_name || strlen(allocator_proc_name) >= sizeof(s_allocator_proc_items[0].entry_name))
    {
        return MI_ERR_SYS_FAILED;
    }

    CamOsTsemDown(&s_allocator_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (!s_allocator_proc_items[i].entry)
        {
            break;
        }
    }
    if (i == MI_SYS_PROC_ITEM_MAX)
    {
        CamOsTsemUp(&s_allocator_proc_mutex_lock);
        return MI_ERR_SYS_FAILED;
    }

    strncpy(s_allocator_proc_items[i].entry_name, allocator_proc_name, strlen(allocator_proc_name));
    s_allocator_proc_items[i].entry_name[strlen(allocator_proc_name)] = '\0';
    s_allocator_proc_items[i].read                                    = s_stAllocatorProc.pfnReadProc;
    s_allocator_proc_items[i].write                                   = s_stAllocatorProc.pfnWriteProc;
    s_allocator_proc_items[i].Ops                                     = *Ops;
    s_allocator_proc_items[i].allocator_private_data                  = allocator_private_data;

    entry = CamProcCreate(allocator_proc_name, g_pMma_proc, s_allocator_proc_items[i].read,
                          s_allocator_proc_items[i].write, &s_allocator_proc_items[i]);
    if (!entry)
    {
        CamOsTsemUp(&s_allocator_proc_mutex_lock);
        CamOsPrintf(KERN_ERR "failed  to  create  procfs  file  %s.\n", allocator_proc_name);
        return MI_ERR_SYS_FAILED;
    }
    s_allocator_proc_items[i].entry = entry;
    CamOsTsemUp(&s_allocator_proc_mutex_lock);
    return MI_SUCCESS;
}

void MI_SYS_Proc_AllocatorRemove(MI_U8 *allocator_proc_name)
{
    int i;

    CamOsTsemDown(&s_allocator_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (strncmp(s_allocator_proc_items[i].entry_name, allocator_proc_name,
                    max(strlen(s_allocator_proc_items[i].entry_name), strlen(allocator_proc_name)))
            == 0)
        {
            break;
        }
    }
    if (i != MI_SYS_PROC_ITEM_MAX)
    {
        CamProcRemoveEntry(allocator_proc_name, g_pMma_proc);
        s_allocator_proc_items[i].entry = NULL;
    }
    CamOsTsemUp(&s_allocator_proc_mutex_lock);
}

void MI_SYS_Proc_ShowTask(struct task_struct *p)
{
    int           ppid;
    unsigned long state;

    state = p->state;
    if (!try_get_task_stack(p))
    {
        return;
    }
    printk(KERN_INFO "%-15.15s %c", p->comm, task_state_to_char(p));
    if (state == TASK_RUNNING)
    {
        CamOsPrintf(KERN_CONT "  running task    ");
    }
    ppid = 0;
    if (pid_alive(p))
    {
        ppid = task_pid_nr(p->real_parent);
    }
    CamOsPrintf(KERN_CONT "%5d %6d 0x%08lx\n", task_pid_nr(p), ppid, (unsigned long)task_thread_info(p)->flags);
    show_stack(p, NULL, "");
    put_task_stack(p);
}

MI_S32 MI_SYS_Proc_DrvInit(void)
{
    CamProcEntry_t *entry;

    memset(s_proc_items, 0, sizeof(s_proc_items));
    CamOsTsemInit(&s_proc_mutex_lock, 1);
    CamOsTsemInit(&s_allocator_proc_mutex_lock, 1);

    g_pSigmastar_proc = CamProcMkdir("Sigmastar", NULL);
    g_pCMPI_proc      = MI_DEVICE_GetProcModuleDir();
    g_pCOMMON_proc    = CamProcMkdir("common", g_pCMPI_proc);
    g_pMma_proc       = CamProcMkdir("mi_sys_mma", g_pCMPI_proc);

    entry = CamProcCreate("miu_protect", g_pMma_proc, MI_SYS_Mprotect_KprotectStatus, MI_SYS_Mprotect_MiuProtectWrite,
                          NULL);
    if (!entry)
    {
        CamOsPrintf(KERN_ERR "failed  to  create  procfs  file  miu_protect.\n");
        return MI_ERR_SYS_FAILED;
    }
    entry = CamProcCreate("mem_stat", g_pMma_proc, MI_SYS_Chunk_StatMemoryUsage, NULL, NULL);
    if (!entry)
    {
        CamOsPrintf(KERN_ERR "failed  to  create  procfs  file  mem_stat.\n");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

void MI_SYS_Proc_DrvExit(void)
{
    CamOsTsemDeinit(&s_proc_mutex_lock);
    CamOsTsemDeinit(&s_allocator_proc_mutex_lock);
    CamProcRemoveEntry("miu_protect", g_pMma_proc);
    CamProcRemoveEntry("mi_sys_mma", g_pCMPI_proc);
    CamProcRemoveEntry("mi_infer_graph.py", g_pCMPI_proc);
    CamProcRemoveEntry("mi_graph_contrl", g_pCMPI_proc);
    CamProcRemoveEntry("common", g_pCMPI_proc);
    CamProcRemoveEntry("Sigmastar", NULL);
}

static MI_ModuleDev_Proc_DbgFsCmd_t g_astSysDbgFsCmds[] = {
    {"debug_frc", MI_SYS_Cmd_FrameRateEnableFrc},
    {"show_sram", MI_SYS_Cmd_SramInfo},
    {"show_threads", MI_SYS_Cmd_ProcShowThreads},
    {"set_ouputport_depth", MI_SYS_Cmd_SetOuputPortDepth},
    {"set_thread_priority", MI_SYS_Cmd_SetModuleDevWorkThreadPriority},
    {"debug_mmu", MI_SYS_Cmd_DebugMmu},
    {"debug_mem_peak", MI_SYS_Chunk_ReCountMemPeak},
    {"enable_backtrace", MI_SYS_Cmd_EnablePrintBacktrace},
    {"show_privMma", MI_SYS_Cmd_ShowPrivMmaChunk},
    {"set_thread_affinity", MI_SYS_Cmd_SetDevWorkThreadAffinityByPid},
    {"mprotect_setBugOn", MI_SYS_Cmd_MprotectSetBugon},
    {"set_Max_EnqTasks", MI_SYS_Cmd_SetMaxEnqueueTasks},
};

static MI_S32 MI_SYS_Cmd_ExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                 void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < sizeof(g_astSysDbgFsCmds) / sizeof(g_astSysDbgFsCmds[0]); i++)
    {
        if (g_astSysDbgFsCmds[i].fpExecCmd && strcmp(argv[0], g_astSysDbgFsCmds[i].pu8Cmd) == 0)
        {
            g_astSysDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }
    return MI_SUCCESS;
}

void MI_SYS_Proc_DebugRegister(void)
{
    mi_sys_ModuleDevInfo_t *    pstModInfo;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(1231, "fail to alloc mem\n");
        return;
    }
    memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId = E_MI_MODULE_ID_SYS;

    memset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
    stModuleProcfsOps.OnDumpDevAttr = MI_SYS_Cmd_DumpAllModuleInfo;
    stModuleProcfsOps.OnExecCmd     = MI_SYS_Cmd_ExecCmd;

    gp_hSysDrv = MI_SYS_IMPL_RegisterDev(pstModInfo, NULL, &stModuleProcfsOps, MI_DEVICE_GetSelfDir_sys());
    if (!gp_hSysDrv)
    {
        DBG_ERR(1258, "mi_sys_RegisterDev error.\n");
    }
    CamOsMemRelease(pstModInfo);
}

void MI_SYS_Proc_DebugUnRegister(void)
{
    MI_SYS_IMPL_UnRegisterDev(gp_hSysDrv);
}
