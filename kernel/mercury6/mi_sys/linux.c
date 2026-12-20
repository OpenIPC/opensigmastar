#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/semaphore.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "drv_proc_ext_k.h"
#include "mi_sys_debug.h"

#define MI_COMMON_PROC_ITEM_MAX 36

extern struct proc_dir_entry *g_pCOMMON_proc;
MI_S32 OnPrintOut_linux_seq_write(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...);
MI_S32 OnPrintOut_linux_vprintk(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...);

MI_S32 MI_COMMON_Print(const char *fmt, ...);
MI_S32 MI_COMMON_Info(const char *fmt, ...);
MI_S32 MI_COMMON_Warning(const char *fmt, ...);
MI_S32 MI_COMMON_Error(const char *fmt, ...);
inline MI_S32 _MI_SYS_IMPL_CommonInfo_ReadProc(struct seq_file *q, void *v);
MI_S32 _MI_SYS_IMPL_CommonInfo_WriteProc(struct file *file, const char *user_buf, size_t count, loff_t *ppos);
ssize_t commoninfo_proc_write(struct file *file, const char *user_buf, size_t count, loff_t *ppos);
static int commoninfo_proc_open(struct inode *inode, struct file *file);
inline MI_S32 MI_COMMON_SetupDebugFile(const char *name, MI_S32 (*write)(MI_SYS_DEBUG_HANDLE_t, const char **, int), MI_S32 (*read)(MI_SYS_DEBUG_HANDLE_t));
inline MI_S32 MI_COMMON_UnloadDebugFile(const char *name);
static int commonraw_proc_open(struct inode *inode, struct file *file);
ssize_t commonraw_proc_read(struct file *file, char *user_buf, size_t size, loff_t *ppos);
ssize_t commonraw_proc_write(struct file *file, const char *user_buf, size_t size, loff_t *ppos);
inline MI_S32 MI_COMMON_SetupDebugRawFile(const char *name, MI_S32 (*write)(const char *, MI_U64, size_t), MI_S32 (*read)(char *, MI_U64, size_t));
inline MI_S32 MI_COMMON_UnloadDebugRawFile(const char *name);
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static DEFINE_SEMAPHORE(s_commoninfo_proc_mutex_lock);

typedef struct mi_sys_CommonInfoProcfsOps_s
{
    MI_S32 (*read)(MI_SYS_DEBUG_HANDLE_t handle);
    MI_S32 (*write)(MI_SYS_DEBUG_HANDLE_t handle, const char **args, int count);
} mi_sys_CommonInfoProcfsOps_t;

typedef struct COMMONINFO_PROC_ITEM_S
{
    u8 entry_name[32];
    struct proc_dir_entry *entry;
    DRV_PROC_READ_FN read;
    DRV_PROC_WRITE_FN write;
    mi_sys_CommonInfoProcfsOps_t Ops;
} COMMONINFO_PROC_ITEM_S;

static COMMONINFO_PROC_ITEM_S s_commoninfo_proc_items[MI_COMMON_PROC_ITEM_MAX];

static DEFINE_SEMAPHORE(s_commonraw_proc_mutex_lock);

typedef struct mi_sys_CommonRawProcfsOps_s
{
    MI_S32 (*read)(char *buf, MI_U64 offset, size_t size);
    MI_S32 (*write)(const char *buf, MI_U64 offset, size_t size);
} mi_sys_CommonRawProcfsOps_t;

typedef struct COMMONRAW_PROC_ITEM_S
{
    u8 entry_name[32];
    struct proc_dir_entry *entry;
    mi_sys_CommonRawProcfsOps_t Ops;
} COMMONRAW_PROC_ITEM_S;

static COMMONRAW_PROC_ITEM_S s_commonraw_proc_items[MI_COMMON_PROC_ITEM_MAX];

MI_S32 MI_COMMON_Print(const char *fmt, ...)
{
    va_list args;
    int i;

    va_start(args, fmt);
    i = vprintk(fmt, args);
    va_end(args);
    return i;
}
EXPORT_SYMBOL(MI_COMMON_Print);

MI_S32 MI_COMMON_Info(const char *fmt, ...)
{
    va_list args;
    int i;
    char buf[256];

    sprintf(buf, "%s%s", KERN_INFO, fmt);
    va_start(args, fmt);
    i = vprintk(buf, args);
    va_end(args);
    return i;
}
EXPORT_SYMBOL(MI_COMMON_Info);

MI_S32 MI_COMMON_Warning(const char *fmt, ...)
{
    va_list args;
    int i;
    char buf[256];

    sprintf(buf, "%s%s", KERN_WARNING, fmt);
    va_start(args, fmt);
    i = vprintk(buf, args);
    va_end(args);
    return i;
}
EXPORT_SYMBOL(MI_COMMON_Warning);

MI_S32 MI_COMMON_Error(const char *fmt, ...)
{
    va_list args;
    int i;
    char buf[256];

    sprintf(buf, "%s%s", KERN_ERR, fmt);
    va_start(args, fmt);
    i = vprintk(buf, args);
    va_end(args);
    return i;
}
EXPORT_SYMBOL(MI_COMMON_Error);

inline MI_S32 _MI_SYS_IMPL_CommonInfo_ReadProc(struct seq_file *q, void *v)
{
    COMMONINFO_PROC_ITEM_S *item = q->private;
    MI_SYS_DEBUG_HANDLE_t handle;

    MI_SYS_BUG_ON(118, item->read != _MI_SYS_IMPL_CommonInfo_ReadProc);
    handle.OnPrintOut = OnPrintOut_linux_seq_write;
    handle.file = q;
    if (item->Ops.read)
        item->Ops.read(handle);
    else
        printk("not realize read proc\n");
    return 0;
}

MI_S32 _MI_SYS_IMPL_CommonInfo_WriteProc(struct file *file, const char *user_buf, size_t count, loff_t *ppos)
{
    size_t buf_copied_size;
    int c;
    MI_S32 rval;
    char *p;
    char tc;
    struct seq_file *q;
    COMMONINFO_PROC_ITEM_S *item;
    MI_SYS_DEBUG_HANDLE_t handle;
    char *args[32];
    char szBuf[250];

    memset(args, 0, sizeof(args));
    q = file->private_data;
    item = q->private;
    handle.OnPrintOut = OnPrintOut_linux_vprintk;
    handle.file = q;
    MI_SYS_BUG_ON(152, item->write != _MI_SYS_IMPL_CommonInfo_WriteProc);

    buf_copied_size = min_t(size_t, count, sizeof(szBuf) - 1);
    if (copy_from_user(szBuf, user_buf, buf_copied_size))
    {
        DBG_ERR(156, "%s :%d \n", __FUNCTION__, 156);
        return -EFAULT;
    }
    szBuf[buf_copied_size] = '\0';

    p = szBuf;
    c = 0;
    do
    {
        p += strspn(p, " \t\r\f\v");
        if (*p == '\n')
            break;
        args[c++] = p;
        p += strcspn(p, " \t\n\r\f\v");
        tc = *p;
        *p = '\0';
        p++;
    } while (tc != '\n' && c != 32);

    if (c == 32)
    {
        DBG_ERR(174, "%s :%d \n", __FUNCTION__, 174);
        return -EFAULT;
    }

    rval = item->Ops.write(handle, (const char **)args, c);
    return rval;
}

ssize_t commoninfo_proc_write(struct file *file, const char *user_buf, size_t count, loff_t *ppos)
{
    struct seq_file *s = file->private_data;
    COMMONINFO_PROC_ITEM_S *item = s->private;

    if (item->write)
        return item->write(file, user_buf, count, ppos);
    return -ENOSYS;
}

static int commoninfo_proc_open(struct inode *inode, struct file *file)
{
    COMMONINFO_PROC_ITEM_S *item = PDE_DATA(inode);
    int ret;

    if (item && item->read)
    {
        ret = single_open(file, item->read, item);
        return ret;
    }
    return -ENOSYS;
}

static const struct file_operations _mi_commoninfo_debug_fops = {
    .owner = THIS_MODULE,
    .open = commoninfo_proc_open,
    .read = seq_read,
    .write = commoninfo_proc_write,
    .llseek = seq_lseek,
    .release = single_release,
};

COMMON_PROC_PARAM_S s_stCommonInfoProc = {
    .pfnReadProc = _MI_SYS_IMPL_CommonInfo_ReadProc,
    .pfnWriteProc = _MI_SYS_IMPL_CommonInfo_WriteProc,
};

inline MI_S32 MI_COMMON_SetupDebugFile(const char *name, MI_S32 (*write)(MI_SYS_DEBUG_HANDLE_t, const char **, int), MI_S32 (*read)(MI_SYS_DEBUG_HANDLE_t))
{
    int i;
    struct proc_dir_entry *entry;

    if (!name || strlen(name) >= 32)
        return MI_ERR_SYS_FAILED;

    down(&s_commoninfo_proc_mutex_lock);
    for (i = 0; i < MI_COMMON_PROC_ITEM_MAX; i++)
    {
        if (!s_commoninfo_proc_items[i].entry)
        {
            strncpy(s_commoninfo_proc_items[i].entry_name, name, 31);
            s_commoninfo_proc_items[i].read = s_stCommonInfoProc.pfnReadProc;
            s_commoninfo_proc_items[i].write = s_stCommonInfoProc.pfnWriteProc;
            s_commoninfo_proc_items[i].Ops.read = read;
            s_commoninfo_proc_items[i].Ops.write = write;
            entry = proc_create_data(name, 0, g_pCOMMON_proc, &_mi_commoninfo_debug_fops, &s_commoninfo_proc_items[i]);
            if (!entry)
            {
                printk(KERN_ERR "failed  to  create  procfs  file  %s.\n", name);
                up(&s_commoninfo_proc_mutex_lock);
                return MI_ERR_SYS_FAILED;
            }
            s_commoninfo_proc_items[i].entry = entry;
            up(&s_commoninfo_proc_mutex_lock);
            return MI_SUCCESS;
        }
    }
    up(&s_commoninfo_proc_mutex_lock);
    DBG_INFO(243, "ERROR: add proc entry %s over LIMIT:%#x\n", name, MI_COMMON_PROC_ITEM_MAX);
    return MI_ERR_SYS_FAILED;
}
EXPORT_SYMBOL(MI_COMMON_SetupDebugFile);

inline MI_S32 MI_COMMON_UnloadDebugFile(const char *name)
{
    int i;

    down(&s_commoninfo_proc_mutex_lock);
    for (i = 0; i < MI_COMMON_PROC_ITEM_MAX; i++)
    {
        if (!strncmp(s_commoninfo_proc_items[i].entry_name, name, strlen(name) + 1))
        {
            remove_proc_entry(name, g_pCOMMON_proc);
            memset(&s_commoninfo_proc_items[i], 0, sizeof(COMMONRAW_PROC_ITEM_S));
            up(&s_commoninfo_proc_mutex_lock);
            return MI_SUCCESS;
        }
    }
    up(&s_commoninfo_proc_mutex_lock);
    DBG_INFO(279, "ERROR: remove proc entry %s over LIMIT:%#x\n", name, MI_COMMON_PROC_ITEM_MAX);
    return MI_ERR_SYS_FAILED;
}
EXPORT_SYMBOL(MI_COMMON_UnloadDebugFile);

static int commonraw_proc_open(struct inode *inode, struct file *file)
{
    COMMONRAW_PROC_ITEM_S *item = PDE_DATA(inode);

    file->private_data = item;
    return 0;
}

ssize_t commonraw_proc_read(struct file *file, char *user_buf, size_t size, loff_t *ppos)
{
    COMMONRAW_PROC_ITEM_S *item = file->private_data;
    void *tmp_buf;
    int ret;

    if (!item->Ops.read)
    {
        printk("not register read!! for %s\n", __FUNCTION__);
        return -1;
    }

    tmp_buf = kzalloc(size, GFP_KERNEL | __GFP_NOWARN);
    if (!tmp_buf && size > PAGE_SIZE)
        tmp_buf = vzalloc(size);
    if (!tmp_buf)
    {
        printk("in %s:%d\n", __FUNCTION__, 320);
        return -ENOMEM;
    }

    ret = item->Ops.read(tmp_buf, *ppos, size);
    if (copy_to_user(user_buf, tmp_buf, ret))
    {
        kvfree(tmp_buf);
        printk("in %s:%d \n", __FUNCTION__, 329);
        goto fail;
    }
    kvfree(tmp_buf);
    return ret;

fail:
    printk("in %s:%d\n", __FUNCTION__, 338);
    return ret;
}

ssize_t commonraw_proc_write(struct file *file, const char *user_buf, size_t size, loff_t *ppos)
{
    COMMONRAW_PROC_ITEM_S *item = file->private_data;
    void *tmp_buf;
    int ret;

    if (!user_buf || !size)
    {
        DBG_ERR(350, "Invalid argument: user_buf:%p size:%d \n", user_buf, size);
        dump_stack();
        return -EINVAL;
    }

    tmp_buf = kmalloc(size + 1, GFP_KERNEL | __GFP_NOWARN);
    if (!tmp_buf && size + 1 > PAGE_SIZE)
        tmp_buf = vmalloc(size + 1);
    if (!tmp_buf)
        return -ENOMEM;
    ((char *)tmp_buf)[size] = '\0';

    if (copy_from_user(tmp_buf, user_buf, size))
    {
        DBG_ERR(363, "tmp_buf:%p user_buf:%p size:%d access_ok:%d \n", tmp_buf, user_buf, size, access_ok(VERIFY_READ, user_buf, size));
        dump_stack();
        kvfree(tmp_buf);
        return -EFAULT;
    }

    if (!item->Ops.write)
    {
        printk("not register write!! for %s\n", __FUNCTION__);
        kvfree(tmp_buf);
        return -1;
    }

    ret = item->Ops.write(tmp_buf, *ppos, size);
    kvfree(tmp_buf);
    if (ret != size)
        DBG_ERR(379, "%s :%d \n", __FUNCTION__, 379);
    return ret;
}

static const struct file_operations _mi_commonraw_debug_fops = {
    .owner = THIS_MODULE,
    .open = commonraw_proc_open,
    .read = commonraw_proc_read,
    .write = commonraw_proc_write,
};

inline MI_S32 MI_COMMON_SetupDebugRawFile(const char *name, MI_S32 (*write)(const char *, MI_U64, size_t), MI_S32 (*read)(char *, MI_U64, size_t))
{
    int i;
    struct proc_dir_entry *entry;

    down(&s_commonraw_proc_mutex_lock);
    for (i = 0; i < MI_COMMON_PROC_ITEM_MAX; i++)
    {
        if (!s_commonraw_proc_items[i].entry)
        {
            strncpy(s_commonraw_proc_items[i].entry_name, name, 31);
            s_commonraw_proc_items[i].Ops.write = write;
            s_commonraw_proc_items[i].Ops.read = read;
            entry = proc_create_data(name, 0, g_pCOMMON_proc, &_mi_commonraw_debug_fops, &s_commonraw_proc_items[i]);
            if (!entry)
            {
                printk(KERN_ERR "failed  to  create  procfs  file  .\n");
                up(&s_commonraw_proc_mutex_lock);
                return MI_ERR_SYS_FAILED;
            }
            s_commonraw_proc_items[i].entry = entry;
            up(&s_commonraw_proc_mutex_lock);
            return MI_SUCCESS;
        }
    }
    up(&s_commonraw_proc_mutex_lock);
    DBG_INFO(412, "ERROR: add proc entry %s over LIMIT:%#x\n", name, MI_COMMON_PROC_ITEM_MAX);
    return MI_ERR_SYS_FAILED;
}
EXPORT_SYMBOL(MI_COMMON_SetupDebugRawFile);

inline MI_S32 MI_COMMON_UnloadDebugRawFile(const char *name)
{
    int i;

    down(&s_commonraw_proc_mutex_lock);
    for (i = 0; i < MI_COMMON_PROC_ITEM_MAX; i++)
    {
        if (!strncmp(s_commonraw_proc_items[i].entry_name, name, strlen(name) + 1))
        {
            remove_proc_entry(name, g_pCOMMON_proc);
            memset(&s_commonraw_proc_items[i], 0, sizeof(COMMONRAW_PROC_ITEM_S));
            up(&s_commonraw_proc_mutex_lock);
            return MI_SUCCESS;
        }
    }
    up(&s_commonraw_proc_mutex_lock);
    DBG_INFO(448, "ERROR: remove proc entry %s over LIMIT:%#x\n", name, MI_COMMON_PROC_ITEM_MAX);
    return MI_ERR_SYS_FAILED;
}
EXPORT_SYMBOL(MI_COMMON_UnloadDebugRawFile);

struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry)
{
    return proc_dir_entry;
}
EXPORT_SYMBOL(MI_COMMON_RealGetSelfDir);
