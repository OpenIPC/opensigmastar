#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/mm.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "drv_proc_ext_k.h"
#include "mi_sys_log_impl.h"

#define MI_ERR_SYS_FAILED MI_DEF_ERR(E_MI_MODULE_ID_SYS, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *func);
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *file);
MI_S32 MI_COMMON_Print(const char *fmt, ...);

#define DBG_ON(lvl) \
    (MI_DEVICE_GetDebugLevel() >= (lvl) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__) || MI_DEVICE_IsDebugFileMatch(__FILE__))
#define DBG_ERR(line, fmt, args...) \
    do { if (DBG_ON(MI_DBG_ERR)) MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_RED "[MI ERR ]: %s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); } while (0)
#define DBG_INFO(line, fmt, args...) \
    do { if (DBG_ON(MI_DBG_INFO)) MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); } while (0)
#define MI_SYS_BUG_ON(line, cond) \
    do { if (cond) { MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __PRETTY_FUNCTION__, line, #cond); BUG(); } } while (0)

#define MI_SYS_PROC_ITEM_MAX 36

struct MI_SYS_CmdList_s
{
    DRV_PROC_EXEC_CMD_t stExecCmd;
    struct CamOsListHead_t stCmdList;
};

typedef struct MI_SYS_CmdList_s MI_SYS_CmdList_t;

MI_SYS_DRV_HANDLE g_hSysDrv;

static CamOsTsem_t s_proc_mutex_lock;
static CamOsTsem_t s_allocator_proc_mutex_lock;

struct proc_dir_entry *g_pCMPI_proc;
struct proc_dir_entry *g_pSigmastar_proc;
struct proc_dir_entry *g_pMma_proc;
struct proc_dir_entry *g_pLog_proc;
struct proc_dir_entry *g_pCOMMON_proc;

static DRV_PROC_ITEM_S s_proc_items[MI_SYS_PROC_ITEM_MAX];
static ALLOCATOR_PROC_ITEM_S s_allocator_proc_items[MI_SYS_PROC_ITEM_MAX];

struct CamOsListHead_t mi_sys_global_queue_buf_list;
CamOsTsem_t mi_sys_global_queue_buf_semlock;

extern COMMON_PROC_PARAM_S s_stAllocatorProc;

MI_S32 MI_SYS_IMPL_DumpAllModuleInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
int stat_memory_usage(struct seq_file *m, void *v);
int miu_protect_open(struct inode *inode, struct file *file);
ssize_t miu_protect_write(struct file *file, const char *buf, size_t count, loff_t *ppos);
int MI_SYS_IMPL_InitInferGraphProcShow(struct seq_file *m, void *v);
int MI_SYS_LOG_IMPL_ProcRead(struct seq_file *m, void *v);
ssize_t MI_SYS_LOG_IMPL_ProcWrite(struct file *file, const char *user_buf, size_t count, loff_t *ppos);
ssize_t MI_SYS_BufQueueStatus_IMPL_ProcWrite(struct file *file, const char *user_buf, size_t count, loff_t *ppos);
int MI_SYS_BufQueueStatus_IMPL_ProcRead(struct seq_file *m, void *v);
ssize_t mi_dump_buffer_delay_worker_write(struct file *file, const char *user_buf, size_t count, loff_t *ppos);
int mi_dump_buffer_delay_worker_open(struct inode *inode, struct file *file);
MI_S32 MI_SYS_IMPL_CMDQ_EnableDebugRing(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_IMPL_FrameRate_EnableDebugFRC(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_IMPL_DebugSramInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_IMPL_SetOuputPortDepthForDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_IMPL_SetModuleDevWorkThreadPriority(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_IMPL_DebugMmu(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_ReCountMemPeak(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

static inline struct CamOsListHead_t *_MI_SYS_IMPL_ListFind(struct CamOsListHead_t *head, void *key, struct CamOsListHead_t *(*list_find_fp)(struct CamOsListHead_t *, void *))
{
    struct CamOsListHead_t *pstList;
    struct CamOsListHead_t *pstFound;

    pstList = head->pNext;
    while (pstList != head)
    {
        pstFound = list_find_fp(pstList, key);
        if (pstFound)
            return pstFound;
        pstList = pstList->pNext;
    }
    return NULL;
}

static inline struct CamOsListHead_t *_MI_SYS_IMPL_CmdListCmp(struct CamOsListHead_t *pstList, void *key)
{
    MI_SYS_CmdList_t *pstCmdList;

    MI_SYS_BUG_ON(76, !pstList);
    pstCmdList = CAM_OS_LIST_ENTRY(pstList, MI_SYS_CmdList_t, stCmdList);
    if (strcmp((char *)key, (char *)pstCmdList->stExecCmd.pu8CmdName) == 0)
        return pstList;
    return NULL;
}

static void _MI_SYS_IMPL_Proc_AddCmd(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_U8 *entry_name)
{
    int i;
    MI_SYS_CmdList_t *pstCmdList;

    MI_SYS_BUG_ON(92, !u8Cmd);
    MI_SYS_BUG_ON(93, !fpExecCmd);
    MI_SYS_BUG_ON(94, !entry_name);

    CamOsTsemDown(&s_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (strncmp(s_proc_items[i].entry_name, (char *)entry_name, 32) == 0)
            break;
    }
    if (i == MI_SYS_PROC_ITEM_MAX)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        DBG_INFO(106, "Not find the entry:%s\n", entry_name);
        return;
    }

    pstCmdList = CamOsMemAlloc(sizeof(MI_SYS_CmdList_t));
    MI_SYS_BUG_ON(110, !pstCmdList);
    memset(pstCmdList, 0, sizeof(MI_SYS_CmdList_t));
    pstCmdList->stExecCmd.pu8CmdName = CamOsMemAlloc(strlen((char *)u8Cmd) + 1);
    MI_SYS_BUG_ON(113, !pstCmdList->stExecCmd.pu8CmdName);
    strcpy((char *)pstCmdList->stExecCmd.pu8CmdName, (char *)u8Cmd);
    pstCmdList->stExecCmd.fpExecCmd = fpExecCmd;
    pstCmdList->stExecCmd.u8MaxPara = u8MaxPara;
    CAM_OS_LIST_ADD_TAIL(&pstCmdList->stCmdList, &s_proc_items[i].stCmdListHead);

    CamOsTsemUp(&s_proc_mutex_lock);
}

static inline void _MI_SYS_IMPL_Proc_ClearCmd(MI_U8 *entry_name)
{
    MI_SYS_CmdList_t *pstCmdList;
    MI_SYS_CmdList_t *pstNCmdList;
    int i;

    MI_SYS_BUG_ON(129, !entry_name);

    CamOsTsemDown(&s_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (strncmp(s_proc_items[i].entry_name, (char *)entry_name, 32) == 0)
            break;
    }
    if (i == MI_SYS_PROC_ITEM_MAX)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        DBG_INFO(141, "Not find the entry:%s\n", entry_name);
        return;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCmdList, pstNCmdList, &s_proc_items[i].stCmdListHead, stCmdList)
    {
        CAM_OS_LIST_DEL(&pstCmdList->stCmdList);
        CamOsMemRelease(pstCmdList->stExecCmd.pu8CmdName);
        CamOsMemRelease(pstCmdList);
    }
    CamOsTsemUp(&s_proc_mutex_lock);
}

static void _MI_SYS_IMPL_Proc_FindCmd(MI_U8 *u8Cmd, MI_U8 *entry_name, DRV_PROC_EXEC_CMD_t *pstExecCmd)
{
    MI_SYS_CmdList_t *pstCmdList;
    struct CamOsListHead_t *pstList;
    int i;

    MI_SYS_BUG_ON(161, !u8Cmd);
    MI_SYS_BUG_ON(162, !entry_name);
    MI_SYS_BUG_ON(163, !pstExecCmd);

    memset(pstExecCmd, 0, sizeof(DRV_PROC_EXEC_CMD_t));
    CamOsTsemDown(&s_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (strncmp(s_proc_items[i].entry_name, (char *)entry_name, strlen((char *)entry_name) + 1) == 0)
            break;
    }
    if (i == MI_SYS_PROC_ITEM_MAX)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        DBG_INFO(176, "Not find the entry:%s\n", entry_name);
        return;
    }

    pstList = _MI_SYS_IMPL_ListFind(&s_proc_items[i].stCmdListHead, u8Cmd, _MI_SYS_IMPL_CmdListCmp);
    if (pstList)
    {
        pstCmdList = CAM_OS_LIST_ENTRY(pstList, MI_SYS_CmdList_t, stCmdList);
        *pstExecCmd = pstCmdList->stExecCmd;
    }
    CamOsTsemUp(&s_proc_mutex_lock);
}

static int _MI_SYS_IMPL_Dev_Proc_Open(struct inode *inode, struct file *file)
{
    DRV_PROC_ITEM_S *item = PDE_DATA(inode);

    if (item && item->read)
        return single_open(file, item->read, item);
    return -ENOSYS;
}

static ssize_t _MI_SYS_IMPL_Dev_Proc_Write(struct file *file, const char *buf, size_t count, loff_t *ppos)
{
    struct seq_file *s = file->private_data;
    DRV_PROC_ITEM_S *item = s->private;

    if (item->write)
        return item->write(file, buf, count, ppos);
    return -ENOSYS;
}

static struct file_operations Dev_proc_ops = {
    .owner = THIS_MODULE,
    .open = _MI_SYS_IMPL_Dev_Proc_Open,
    .read = seq_read,
    .write = _MI_SYS_IMPL_Dev_Proc_Write,
    .llseek = seq_lseek,
    .release = single_release,
};

static inline DRV_PROC_ITEM_S *_MI_SYS_IMPL_Proc_AddDev(char *entry_name, DRV_PROC_EX_S *pFnOp, mi_sys_ModuleDevProcfsOps_t *Ops, struct proc_dir_entry *dir_entry)
{
    struct proc_dir_entry *entry;
    int i;

    if (!entry_name || strlen(entry_name) > 31)
        return NULL;

    CamOsTsemDown(&s_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (s_proc_items[i].entry == NULL)
            break;
    }
    if (i == MI_SYS_PROC_ITEM_MAX)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        DBG_INFO(241, "ERROR: add proc entry %s over LIMIT:%#x\n", entry_name, MI_SYS_PROC_ITEM_MAX);
        return NULL;
    }

    strncpy(s_proc_items[i].entry_name, entry_name, strlen(entry_name));
    s_proc_items[i].entry_name[strlen(entry_name)] = 0;

    if (pFnOp)
    {
        s_proc_items[i].read = pFnOp->fnRead;
        s_proc_items[i].write = pFnOp->fnWrite;
    }
    else
    {
        s_proc_items[i].read = NULL;
        s_proc_items[i].write = NULL;
    }

    s_proc_items[i].Ops = *Ops;

    if (dir_entry)
    {
        entry = proc_create_data(entry_name, 0, dir_entry, &Dev_proc_ops, &s_proc_items[i]);
        s_proc_items[i].dir_entry = dir_entry;
    }
    else if (strncmp(entry_name, "mi_fb", 5) == 0)
    {
        entry = proc_create_data(entry_name, 0, g_pCMPI_proc, &Dev_proc_ops, &s_proc_items[i]);
        s_proc_items[i].dir_entry = g_pCMPI_proc;
    }
    else
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        DBG_ERR(276, "fail,error! this case only support mi_fbxxx!!!\n");
        MI_SYS_BUG_ON(277, 1);
    }

    if (!entry)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        return NULL;
    }

    s_proc_items[i].entry = entry;
    CAM_OS_INIT_LIST_HEAD(&s_proc_items[i].stCmdListHead);
    CamOsTsemUp(&s_proc_mutex_lock);

    DBG_INFO(299, "add: i:%#x, entry_name:%s\n", i, s_proc_items[i].entry_name);
    return &s_proc_items[i];
}

static void _MI_SYS_IMPL_Proc_RemoveDev(char *entry_name)
{
    int i;
    struct CamOsListHead_t *pos;
    MI_BOOL bSleep = FALSE;
    struct queue_dump_buf_cmd_info *dump_buf_cmd_info;

    CamOsTsemDown(&s_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (strncmp(s_proc_items[i].entry_name, entry_name, strlen(entry_name) + 1) == 0)
            break;
    }
    if (i == MI_SYS_PROC_ITEM_MAX)
    {
        CamOsTsemUp(&s_proc_mutex_lock);
        DBG_INFO(321, "Not find the entry:%s\n", entry_name);
        return;
    }

    CamOsTsemDown(&mi_sys_global_queue_buf_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_queue_buf_list)
    {
        dump_buf_cmd_info = CAM_OS_LIST_ENTRY(pos, struct queue_dump_buf_cmd_info, pos);
        if (dump_buf_cmd_info->pstModDev == s_proc_items[i].pstModDev)
        {
            dump_buf_cmd_info->force_stop = TRUE;
            bSleep = TRUE;
        }
    }
    CamOsTsemUp(&mi_sys_global_queue_buf_semlock);

RETRY_WAIT:
    if (bSleep)
        CamOsMsSleep(100);

    CamOsTsemDown(&mi_sys_global_queue_buf_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_queue_buf_list)
    {
        dump_buf_cmd_info = CAM_OS_LIST_ENTRY(pos, struct queue_dump_buf_cmd_info, pos);
        if (dump_buf_cmd_info->pstModDev == s_proc_items[i].pstModDev)
        {
            CamOsTsemUp(&mi_sys_global_queue_buf_semlock);
            goto RETRY_WAIT;
        }
    }
    CamOsTsemUp(&mi_sys_global_queue_buf_semlock);

    /* This waits for a command being written, which needs the lock to be looked up.
     * The place is not given away as long as entry is set. */
    CamOsTsemUp(&s_proc_mutex_lock);
    remove_proc_entry(s_proc_items[i].entry_name, s_proc_items[i].dir_entry);
    CamOsTsemDown(&s_proc_mutex_lock);
    s_proc_items[i].entry = NULL;
    s_proc_items[i].dir_entry = NULL;
    s_proc_items[i].pstModDev = NULL;

    CamOsTsemUp(&s_proc_mutex_lock);
}

static DRV_PROC_INTFPARAM procparam = {
    .addDevfun = _MI_SYS_IMPL_Proc_AddDev,
    .rmvDevfun = _MI_SYS_IMPL_Proc_RemoveDev,
    .addDevCmdfun = _MI_SYS_IMPL_Proc_AddCmd,
    .clearDevCmdfun = _MI_SYS_IMPL_Proc_ClearCmd,
    .findDevCmdfun = _MI_SYS_IMPL_Proc_FindCmd,
};

static ssize_t mi_global_info_show(struct seq_file *m, void *v)
{
    static char sstar_mi_sys_version_string[] = "Sigmastar Module mi_sys version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181528";

    seq_printf(m, "miu_and_lx_info:\n");
    dump_miu_and_lx_info(m);
    seq_printf(m, "PAGE_OFFSET - the virtual address of the start of the kernel image\n");
    seq_printf(m, "TASK_SIZE - the maximum size of a user space task\n");
    seq_printf(m, "%15s%15s%15s%15s\n", "PAGE_OFFSET", "TASK_SIZE", "VMALLOC_START", "VMALLOC_END");
    seq_printf(m, "%15lx%15lx%15lx%15lx\n", PAGE_OFFSET, TASK_SIZE, VMALLOC_START, VMALLOC_END);
    seq_printf(m, "%s\n", sstar_mi_sys_version_string);
    return 0;
}

int mi_global_info_open(struct inode *inode, struct file *file)
{
    single_open(file, (int (*)(struct seq_file *, void *))mi_global_info_show, PDE_DATA(inode));
    return 0;
}

static int mi_log_info_open(struct inode *inode, struct file *file)
{
    single_open(file, MI_SYS_LOG_IMPL_ProcRead, PDE_DATA(inode));
    return 0;
}

static int dump_sys_inferGraph_open(struct inode *inode, struct file *file)
{
    return single_open(file, MI_SYS_IMPL_InitInferGraphProcShow, PDE_DATA(inode));
}

static int mem_stat_open(struct inode *inode, struct file *file)
{
    single_open(file, stat_memory_usage, PDE_DATA(inode));
    return 0;
}

static const struct file_operations mi_global_info_fops = {
    .owner = THIS_MODULE,
    .open = mi_global_info_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static const struct file_operations mi_log_info_fops = {
    .owner = THIS_MODULE,
    .open = mi_log_info_open,
    .read = seq_read,
    .write = MI_SYS_LOG_IMPL_ProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static const struct file_operations miu_protect_fops = {
    .owner = THIS_MODULE,
    .open = miu_protect_open,
    .read = seq_read,
    .write = miu_protect_write,
    .llseek = seq_lseek,
    .release = single_release,
};

static const struct file_operations mem_stat_fops = {
    .owner = THIS_MODULE,
    .open = mem_stat_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static const struct file_operations mi_dump_buffer_delay_worker_fops = {
    .owner = THIS_MODULE,
    .open = mi_dump_buffer_delay_worker_open,
    .read = seq_read,
    .write = mi_dump_buffer_delay_worker_write,
    .llseek = seq_lseek,
    .release = single_release,
};

static const struct file_operations mi_dump_sys_inferGraph_fops = {
    .owner = THIS_MODULE,
    .open = dump_sys_inferGraph_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static int mi_BufQueueStatus_open(struct inode *inode, struct file *file)
{
    single_open(file, MI_SYS_BufQueueStatus_IMPL_ProcRead, PDE_DATA(inode));
    return 0;
}

static const struct file_operations mi_BufQueueStatus_fops = {
    .owner = THIS_MODULE,
    .open = mi_BufQueueStatus_open,
    .read = seq_read,
    .write = MI_SYS_BufQueueStatus_IMPL_ProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

ssize_t allocator_proc_write(struct file *file, const char *user_buf, size_t count, loff_t *ppos)
{
    struct seq_file *s = file->private_data;
    ALLOCATOR_PROC_ITEM_S *item = s->private;

    if (item->write)
        return item->write(file, user_buf, count, ppos);
    return -ENOSYS;
}

static inline int allocator_proc_open(struct inode *inode, struct file *file)
{
    ALLOCATOR_PROC_ITEM_S *item = PDE_DATA(inode);
    int ret;

    if (item && item->read)
    {
        ret = single_open(file, item->read, item);
        return ret;
    }
    printk("in  %s:%d\n", __FUNCTION__, 511);
    return -ENOSYS;
}

static const struct file_operations allocator_proc_fops = {
    .owner = THIS_MODULE,
    .open = allocator_proc_open,
    .read = seq_read,
    .write = allocator_proc_write,
    .llseek = seq_lseek,
    .release = single_release,
};

MI_S32 _MI_SYS_IMPL_Allocator_PROC_CREATE(MI_U8 *allocator_proc_name, mi_sys_AllocatorProcfsOps_t *Ops, void *allocator_private_data)
{
    struct proc_dir_entry *entry;
    int i;

    if (!allocator_proc_name || strlen((char *)allocator_proc_name) > 31)
        return MI_ERR_SYS_FAILED;

    CamOsTsemDown(&s_allocator_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (s_allocator_proc_items[i].entry == NULL)
            break;
    }
    if (i == MI_SYS_PROC_ITEM_MAX)
    {
        CamOsTsemUp(&s_allocator_proc_mutex_lock);
        DBG_INFO(541, "ERROR: add proc entry %s over LIMIT:%#x\n", allocator_proc_name, MI_SYS_PROC_ITEM_MAX);
        return MI_ERR_SYS_FAILED;
    }

    strncpy(s_allocator_proc_items[i].entry_name, (char *)allocator_proc_name, strlen((char *)allocator_proc_name));
    s_allocator_proc_items[i].entry_name[strlen((char *)allocator_proc_name)] = 0;
    s_allocator_proc_items[i].read = s_stAllocatorProc.pfnReadProc;
    s_allocator_proc_items[i].write = s_stAllocatorProc.pfnWriteProc;
    s_allocator_proc_items[i].allocator_private_data = allocator_private_data;
    s_allocator_proc_items[i].Ops = *Ops;

    entry = proc_create_data((char *)allocator_proc_name, 0, g_pMma_proc, &allocator_proc_fops, &s_allocator_proc_items[i]);
    if (!entry)
    {
        CamOsTsemUp(&s_allocator_proc_mutex_lock);
        printk(KERN_ERR "failed  to  create  procfs  file  %s.\n", allocator_proc_name);
        return MI_ERR_SYS_FAILED;
    }
    s_allocator_proc_items[i].entry = entry;
    CamOsTsemUp(&s_allocator_proc_mutex_lock);
    return MI_SUCCESS;
}

void _MI_SYS_IMPL_Proc_Remove_Allocator(MI_U8 *allocator_proc_name)
{
    int i;

    CamOsTsemDown(&s_allocator_proc_mutex_lock);
    for (i = 0; i < MI_SYS_PROC_ITEM_MAX; i++)
    {
        if (strncmp(s_allocator_proc_items[i].entry_name, (char *)allocator_proc_name,
                    max(strlen(s_allocator_proc_items[i].entry_name), strlen((char *)allocator_proc_name))) == 0)
        {
            remove_proc_entry((char *)allocator_proc_name, g_pMma_proc);
            s_allocator_proc_items[i].entry = NULL;
            CamOsTsemUp(&s_allocator_proc_mutex_lock);
            return;
        }
    }
    CamOsTsemUp(&s_allocator_proc_mutex_lock);
    DBG_INFO(579, "Not find the entry:%s\n", allocator_proc_name);
}

static const char stat_nam[] = TASK_STATE_TO_CHAR_STR;

void _MI_SYS_IMPL_Proc_ShowTask(struct task_struct *p)
{
    int ppid;
    unsigned long state = p->state;

    if (!try_get_task_stack(p))
        return;
    if (state)
        state = __ffs(state) + 1;
    printk(KERN_INFO "%-15.15s %c", p->comm, state < sizeof(stat_nam) - 1 ? stat_nam[state] : '?');
    if (state == TASK_RUNNING)
        printk(KERN_CONT "  running task    ");
    ppid = 0;
    if (pid_alive(p))
        ppid = task_pid_nr(rcu_dereference(p->real_parent));
    printk(KERN_CONT "%5d %6d 0x%08lx\n", task_pid_nr(p), ppid, (unsigned long)task_thread_info(p)->flags);
    show_stack(p, NULL);
}

inline MI_S32 _MI_SYS_IMPL_Proc_ShowThreads(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct task_struct *g, *p;

    if (argc != 1)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nShow thread info:echo show_threads > /proc/mi_modules/mi_sys/mi_sys0\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    printk(KERN_INFO "  task                PC stack   pid father\n");
    for_each_process_thread(g, p)
    {
        _MI_SYS_IMPL_Proc_ShowTask(p);
    }
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_Drv_Proc_Init(void)
{
    extern struct proc_dir_entry *MI_DEVICE_GetProcModuleDir(void);
    struct proc_dir_entry *entry;

    memset(s_proc_items, 0, sizeof(s_proc_items));
    _MI_SYS_IMPL_Drv_Proc_RegisterParam(&procparam);

    CAM_OS_INIT_LIST_HEAD(&mi_sys_global_queue_buf_list);
    CamOsTsemInit(&mi_sys_global_queue_buf_semlock, 1);
    CamOsTsemInit(&s_proc_mutex_lock, 1);
    CamOsTsemInit(&s_allocator_proc_mutex_lock, 1);

    g_pSigmastar_proc = proc_mkdir("Sigmastar", NULL);
    g_pCMPI_proc = MI_DEVICE_GetProcModuleDir();

    entry = proc_create_data("mi_dump_buffer_delay_worker", 0, g_pCMPI_proc, &mi_dump_buffer_delay_worker_fops, NULL);
    if (!entry)
    {
        printk(KERN_ERR "failed  to  create  procfs  file  mi_dump_buffer_delay_worker.\n");
        return MI_ERR_SYS_FAILED;
    }

    g_pCOMMON_proc = proc_mkdir("common", g_pCMPI_proc);

    entry = proc_create_data("mi_global_info", 0, g_pCMPI_proc, &mi_global_info_fops, NULL);
    if (!entry)
    {
        printk(KERN_ERR "failed  to  create  procfs  file  mi_global_info.\n");
        return MI_ERR_SYS_FAILED;
    }

    entry = proc_create("mi_log_info", 0666, g_pCMPI_proc, &mi_log_info_fops);
    if (!entry)
    {
        printk(KERN_ERR "failed  to  create  procfs  file  mi_log_info.\n");
        return MI_ERR_SYS_FAILED;
    }

    entry = proc_create_data("mi_infer_graph.py", 0, g_pCMPI_proc, &mi_dump_sys_inferGraph_fops, NULL);
    if (!entry)
    {
        printk(KERN_ERR "failed  to  create  procfs  file  mi_infer_graph.py.\n");
        return MI_ERR_SYS_FAILED;
    }

    entry = proc_create("mi_bufqueue_status", 0666, g_pCMPI_proc, &mi_BufQueueStatus_fops);
    if (!entry)
    {
        printk(KERN_ERR "failed  to  create  procfs  file  mi_BufQueueStatus.\n");
        return MI_ERR_SYS_FAILED;
    }

    g_pMma_proc = proc_mkdir("mi_sys_mma", g_pCMPI_proc);

    entry = proc_create_data("miu_protect", 0, g_pMma_proc, &miu_protect_fops, NULL);
    if (!entry)
    {
        printk(KERN_ERR "failed  to  create  procfs  file  miu_protect.\n");
        return MI_ERR_SYS_FAILED;
    }

    entry = proc_create_data("mem_stat", 0, g_pMma_proc, &mem_stat_fops, NULL);
    if (!entry)
    {
        printk(KERN_ERR "failed  to  create  procfs  file  mem_stat.\n");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

void _MI_SYS_IMPL_Drv_Proc_Exit(void)
{
    _MI_SYS_IMPL_Drv_Proc_UnRegisterParam();

    CamOsTsemDeinit(&mi_sys_global_queue_buf_semlock);
    CamOsTsemDeinit(&s_proc_mutex_lock);
    CamOsTsemDeinit(&s_allocator_proc_mutex_lock);

    remove_proc_entry("mi_dump_buffer_delay_worker", g_pCMPI_proc);
    remove_proc_entry("miu_protect", g_pMma_proc);
    remove_proc_entry("mem_stat", g_pMma_proc);
    remove_proc_entry("mi_sys_mma", g_pCMPI_proc);
    remove_proc_entry("mi_bufqueue_status", g_pCMPI_proc);
    remove_proc_entry("mi_log_info", g_pCMPI_proc);
    remove_proc_entry("mi_infer_graph.py", g_pCMPI_proc);
    remove_proc_entry("mi_global_info", g_pCMPI_proc);
    remove_proc_entry("common", g_pCMPI_proc);
    remove_proc_entry("Sigmastar", NULL);
}

struct MI_SYS_DbgFsCmd_s
{
    char *pu8Cmd;
    MI_U8 u8MaxArgc;
    MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *);
};

typedef struct MI_SYS_DbgFsCmd_s MI_SYS_DbgFsCmd_t;

static MI_SYS_DbgFsCmd_t g_astSysDbgFsCmds[] = {
    { "debug_ring", 2, MI_SYS_IMPL_CMDQ_EnableDebugRing },
    { "debug_frc", 8, MI_SYS_IMPL_FrameRate_EnableDebugFRC },
    { "show_sram", 0, MI_SYS_IMPL_DebugSramInfo },
    { "show_threads", 1, _MI_SYS_IMPL_Proc_ShowThreads },
    { "set_ouputport_depth", 8, MI_SYS_IMPL_SetOuputPortDepthForDebug },
    { "set_thread_priority", 4, MI_SYS_IMPL_SetModuleDevWorkThreadPriority },
    { "debug_mmu", 3, MI_SYS_IMPL_DebugMmu },
    { "debug_mem_peak", 4, MI_SYS_ReCountMemPeak },
};

void _MI_SYS_IMPL_Proc_Sys_Debug_Register(void)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;
    int i;

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_SYS;
    memset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
    stModuleProcfsOps.OnDumpDevAttr = MI_SYS_IMPL_DumpAllModuleInfo;
    {
        extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
        extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

        g_hSysDrv = MI_SYS_IMPL_RegisterDev(&stModInfo, NULL, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    }
    for (i = 0; i < sizeof(g_astSysDbgFsCmds) / sizeof(g_astSysDbgFsCmds[0]); i++)
    {
        MI_SYS_IMPL_RegistCommand((MI_U8 *)g_astSysDbgFsCmds[i].pu8Cmd, g_astSysDbgFsCmds[i].u8MaxArgc,
                                  g_astSysDbgFsCmds[i].fpExecCmd, g_hSysDrv);
    }
}

void _MI_SYS_IMPL_Proc_Sys_Debug_UnRegister(void)
{
    MI_SYS_IMPL_UnRegisterDev(g_hSysDrv);
}
