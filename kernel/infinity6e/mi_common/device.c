#include <linux/module.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/kmod.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "cam_sysfs.h"
#include "mi_sys_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"

#define MI_DEVICE_MAX_MINOR 64

#define MI_DEVICE_NAME_PREFIX "mi_"
#define MI_DEVICE_EXIT_TIMEOUT 200
/* more than the largest structure a command takes */
#define MI_DEVICE_MIN_ARG_SIZE 4096

static LIST_HEAD(device_list);
static DEFINE_MUTEX(device_mtx);
static struct class *device_class;
static int device_major;

static struct proc_dir_entry *root;
static struct proc_dir_entry *node;
static struct proc_dir_entry *module_version_file;

static MI_BOOL g_bTaskInExiting;
wait_queue_head_t g_miTaskInExitingEvent;

static unsigned long device_minors[BITS_TO_LONGS(MI_DEVICE_MAX_MINOR)];
/* open files of each device, under the device's own mutex: the wake lock is held as long as there is one */
static int device_users[MI_DEVICE_MAX_MINOR];

MI_S32 MI_SYS_Is_InsmodModule(const char *name)
{
    MI_DEVICE_Object_t *o;

    BUG_ON(!name);

    mutex_lock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        if (!memcmp(o->name, name, strlen(name)))
        {
            mutex_unlock(&device_mtx);
            return 1;
        }
    }
    mutex_unlock(&device_mtx);
    return 0;
}
EXPORT_SYMBOL(MI_SYS_Is_InsmodModule);

int MI_DEVICE_Register(MI_DEVICE_Object_t *device)
{
    int err;
    int i;

    mutex_lock(&device_mtx);
    i = find_first_zero_bit(device_minors, MI_DEVICE_MAX_MINOR);
    if (i >= MI_DEVICE_MAX_MINOR)
    {
        err = -EBUSY;
        goto out;
    }

    device->minor = MI_DEVICE_MAX_MINOR - 1 - i;
    set_bit(i, device_minors);

    device->this_device = CamDeviceCreate(device_class, NULL, MKDEV(device_major, device->minor), device,
                                          "mi_%s", device->name);
    if (IS_ERR(device->this_device))
    {
        err = PTR_ERR(device->this_device);
        clear_bit(i, device_minors);
        goto out;
    }

    list_add(&device->list, &device_list);
    err = 0;
out:
    mutex_unlock(&device_mtx);
    return err;
}
EXPORT_SYMBOL(MI_DEVICE_Register);

void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device)
{
    int i = MI_DEVICE_MAX_MINOR - 1 - device->minor;

    if (WARN_ON(list_empty(&device->list)))
        return;

    mutex_lock(&device_mtx);
    list_del(&device->list);
    CamDeviceDestroy(device_class, MKDEV(device_major, device->minor));
    if (i >= 0 && i < MI_DEVICE_MAX_MINOR)
        clear_bit(i, device_minors);
    mutex_unlock(&device_mtx);
}
EXPORT_SYMBOL(MI_DEVICE_Unregister);

static void MI_DEVICE_Wake_Lock(MI_DEVICE_Object_t *device)
{
    char au8Path[] = "/bin/sh";
    char *pau8Argv[] = {"/bin/sh", "-c", NULL, NULL};
    char *pau8Envp[] = {NULL};
    char au8Cmd[128];

    memset(au8Cmd, 0, sizeof(au8Cmd));
    sprintf(au8Cmd, "echo %s%s %s", MI_DEVICE_NAME_PREFIX, device->name, "> /sys/power/wake_lock");
    pau8Argv[2] = au8Cmd;
    call_usermodehelper(au8Path, pau8Argv, pau8Envp, UMH_WAIT_PROC);
}

static void MI_DEVICE_Wake_Unlock(MI_DEVICE_Object_t *device)
{
    char au8Path[] = "/bin/sh";
    char *pau8Argv[] = {"/bin/sh", "-c", NULL, NULL};
    char *pau8Envp[] = {NULL};
    char au8Cmd[128];

    memset(au8Cmd, 0, sizeof(au8Cmd));
    sprintf(au8Cmd, "echo %s%s %s", MI_DEVICE_NAME_PREFIX, device->name, "> /sys/power/wake_unlock");
    pau8Argv[2] = au8Cmd;
    call_usermodehelper(au8Path, pau8Argv, pau8Envp, UMH_WAIT_PROC);
}

static void MI_DEVICE_SetTaskExiting(void)
{
    if (current->flags & PF_EXITING)
        g_bTaskInExiting = TRUE;
}

static void MI_DEVICE_SetTaskExitDone(MI_DEVICE_Object_t *device)
{
    if (!memcmp(device->name, "sys", 3))
    {
        if (g_bTaskInExiting == TRUE && (current->flags & PF_EXITING))
        {
            g_bTaskInExiting = FALSE;
            wake_up_all(&g_miTaskInExitingEvent);
        }
    }
}

/* The module that holds the device object. The object has no field for it. */
static struct module *MI_DEVICE_GetOwner(MI_DEVICE_Object_t *device)
{
    struct module *owner;

    preempt_disable();
    owner = __module_address((unsigned long)device);
    preempt_enable();
    return owner;
}

static int MI_DEVICE_Open(struct inode *inode, struct file *filp)
{
    int minor = iminor(inode);
    MI_DEVICE_Object_t *o;
    MI_DEVICE_Object_t *device = NULL;
    MI_DEVICE_File_t *f;

    if ((filp->f_flags & O_ACCMODE) != O_RDWR)
        return -EACCES;

    f = kzalloc(sizeof(MI_DEVICE_File_t), GFP_KERNEL);
    if (!f)
        return -ENOMEM;

    mutex_lock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        if (o->minor == minor)
        {
            /* the module stays as long as the file is open */
            if (try_module_get(MI_DEVICE_GetOwner(o)))
                device = o;
            break;
        }
    }
    mutex_unlock(&device_mtx);

    if (!device)
    {
        kfree(f);
        return -ENODEV;
    }
    f->stClient.pstDevice = device;
    f->stClient.tid = current->pid;
    f->stClient.pid = current->tgid;
    filp->private_data = f;

    wait_event_timeout(g_miTaskInExitingEvent, !g_bTaskInExiting, MI_DEVICE_EXIT_TIMEOUT);

    mutex_lock(device->pstMutex);
    if (device->connected)
    {
        device->connected(&f->stClient);
        if (!device_users[minor]++)
            MI_DEVICE_Wake_Lock(device);
    }
    mutex_unlock(device->pstMutex);

    return 0;
}

static int MI_DEVICE_Release(struct inode *inode, struct file *filp)
{
    int minor = iminor(inode);
    MI_DEVICE_File_t *f = filp->private_data;
    MI_DEVICE_Object_t *device;

    filp->private_data = NULL;
    if (!g_bTaskInExiting)
        MI_DEVICE_SetTaskExiting();

    if (f)
    {
        device = f->stClient.pstDevice;

        mutex_lock(device->pstMutex);
        if (device->disconnected)
            device->disconnected(&f->stClient);
        if (device->connected && !--device_users[minor])
            MI_DEVICE_Wake_Unlock(device);
        MI_DEVICE_SetTaskExitDone(device);
        kfree(f);
        mutex_unlock(device->pstMutex);
        module_put(MI_DEVICE_GetOwner(device));
    }
    return 0;
}

static long MI_DEVICE_Ioctl(struct file *filp, unsigned int cmd, unsigned long ptr)
{
    MI_DEVICE_File_t *f = filp->private_data;
    int findex = _IOC_NR(cmd);
    long rval;

    if (_IOC_TYPE(cmd) != 'i' || findex >= f->stClient.pstDevice->table_size
        || !f->stClient.pstDevice->ioctl_table[findex])
        return -EIO;

    {
        MI_DEVICE_Context_t env = {.eFrom = E_MI_COMMON_CALL_FROM_IOCTL};
        void *arg;

        if (ptr)
        {
            struct
            {
                int len;
                unsigned long long ptr;
            } tr;

            if (copy_from_user(&tr, (void __user *)ptr, sizeof(tr)))
                return -EFAULT;
            if (tr.len > _IOC_SIZE(cmd))
            {
                printk(KERN_ERR "write cmd(0x%08x) overflow!", cmd);
                return -EINVAL;
            }
            if (tr.len > 4096)
                printk(KERN_WARNING "write cmd(0x%08x) Send Big Data size(%d)!", cmd, tr.len);

            if (_IOC_DIR(cmd) & _IOC_WRITE)
            {
                if (!tr.len)
                {
                    printk(KERN_ERR "write cmd(0x%08x) send null data!", cmd);
                    return -EINVAL;
                }
            }
            else if (!(_IOC_DIR(cmd) & _IOC_READ))
            {
                printk(KERN_ERR "send a buffer to cmd(0x%08x) with_IOC_TYPE_NONE!\n", cmd);
                return -EINVAL;
            }
            /* the length is the caller's word, the command may use more */
            arg = kzalloc(max(tr.len, MI_DEVICE_MIN_ARG_SIZE), GFP_KERNEL);
            if (!arg)
                return -ENOMEM;
            if ((_IOC_DIR(cmd) & _IOC_WRITE) && copy_from_user(arg, (void __user *)(unsigned long)tr.ptr, tr.len))
            {
                kfree(arg);
                return -EFAULT;
            }
            env.strModuleName = "common";
            env.pstClient = &f->stClient;
            rval = f->stClient.pstDevice->ioctl_table[findex](&env, arg);
            if ((_IOC_DIR(cmd) & _IOC_READ) && copy_to_user((void __user *)(unsigned long)tr.ptr, arg, tr.len))
                rval = -EFAULT;
            kfree(arg);
        }
        else
        {
            env.strModuleName = "common";
            env.pstClient = &f->stClient;
            /* the number may be that of a command that expects an argument */
            arg = kzalloc(MI_DEVICE_MIN_ARG_SIZE, GFP_KERNEL);
            if (!arg)
                return -ENOMEM;
            rval = f->stClient.pstDevice->ioctl_table[findex](&env, arg);
            kfree(arg);
        }
        if (env.pstMutex)
            mutex_unlock(env.pstMutex);
    }
    return rval;
}

static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .llseek = noop_llseek,
    .unlocked_ioctl = MI_DEVICE_Ioctl,
    .open = MI_DEVICE_Open,
    .release = MI_DEVICE_Release,
};

static ssize_t number_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    unsigned int n;

    if (kstrtouint_from_user(buf, size, 0, &n))
        return -EINVAL;
    {
        MI_DBG_LEVEL_e *level = PDE_DATA(filp->f_inode);

        *level = n;
    }
    return size;
}

static int number_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%d\n", *(MI_DBG_LEVEL_e *)m->private);
    return 0;
}

static int number_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, number_show, PDE_DATA(inode));
}

const struct file_operations mi_device_number_ops = {
    .owner = THIS_MODULE,
    .open = number_open,
    .read = seq_read,
    .write = number_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_number_ops);

/* the last character is the line end, it goes */
static ssize_t debug_str_write(char *pstr, const char __user *buf, size_t size)
{
    size_t len = min_t(size_t, size, 256);

    if (!len)
        return 0;
    if (copy_from_user(pstr, buf, len))
        return -EFAULT;
    pstr[len - 1] = '\0';
    return size;
}

static ssize_t debug_file_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    return debug_str_write(PDE_DATA(filp->f_inode), buf, size);
}

static int debug_file_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%s\n", (char *)m->private);
    return 0;
}

static int debug_file_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, debug_file_show, PDE_DATA(inode));
}

const struct file_operations mi_device_debug_file_ops = {
    .owner = THIS_MODULE,
    .open = debug_file_open,
    .read = seq_read,
    .write = debug_file_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_debug_file_ops);

static ssize_t debug_func_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    return debug_str_write(PDE_DATA(filp->f_inode), buf, size);
}

static int debug_func_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%s\n", (char *)m->private);
    return 0;
}

static int debug_func_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, debug_func_show, PDE_DATA(inode));
}

const struct file_operations mi_device_debug_func_ops = {
    .owner = THIS_MODULE,
    .open = debug_func_open,
    .read = seq_read,
    .write = debug_func_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_debug_func_ops);

static ssize_t version_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    return size;
}

static int version_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%s\n", (char *)m->private);
    return 0;
}

static int version_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, version_show, PDE_DATA(inode));
}

const struct file_operations mi_device_version_ops = {
    .owner = THIS_MODULE,
    .open = version_open,
    .read = seq_read,
    .write = version_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_version_ops);

struct proc_dir_entry *MI_DEVICE_GetProcModuleDir(void)
{
    return root;
}
EXPORT_SYMBOL(MI_DEVICE_GetProcModuleDir);

static int core_module_resume(struct device *dev)
{
    MI_DEVICE_Object_t *o;
    MI_DEVICE_Object_t *device = NULL;
    char name[32];

    mutex_lock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        snprintf(name, sizeof(name), "mi_%s", o->name);
        if (!memcmp(name, dev_name(dev), strlen(dev_name(dev))))
        {
            device = o;
            break;
        }
    }
    mutex_unlock(&device_mtx);

    if (!device)
        return 0;

    mutex_lock(device->pstMutex);
    if (device->resume)
        device->resume();
    mutex_unlock(device->pstMutex);

    return 0;
}

static int core_module_suspend(struct device *dev, pm_message_t state)
{
    MI_DEVICE_Object_t *o;
    MI_DEVICE_Object_t *device = NULL;
    char name[32];

    mutex_lock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        snprintf(name, sizeof(name), "mi_%s", o->name);
        if (!memcmp(name, dev_name(dev), strlen(dev_name(dev))))
        {
            device = o;
            break;
        }
    }
    mutex_unlock(&device_mtx);

    if (!device)
        return 0;

    mutex_lock(device->pstMutex);
    if (device->suspend)
        device->suspend();
    mutex_unlock(device->pstMutex);

    return 0;
}

static int __init core_module_init(void)
{
    int err;

    init_waitqueue_head(&g_miTaskInExitingEvent);

    device_class = CamClassCreate(THIS_MODULE, "mi");
    if (IS_ERR(device_class))
    {
        err = PTR_ERR(device_class);
        goto fail_class;
    }
    device_class->resume = core_module_resume;
    device_class->suspend = core_module_suspend;

    device_major = register_chrdev(0, "mi", &fops);
    err = -EIO;
    if (device_major <= 0)
        goto fail_chrdev;

    root = proc_mkdir("mi_modules", NULL);
    if (!root)
        goto fail_proc;

    node = proc_mkdir("mi_common", root);
    if (!node)
        goto fail_proc;

    module_version_file = proc_create_data("module_version_file", 0640, node, &mi_device_version_ops,
                                           "Sigmastar Module mi_common version: project_commit.ceb04c4 sdk_commit.dc99390 build_time.20220607095149");
    return 0;

fail_proc:
    printk(KERN_ERR "failed create /proc/mi_modules\n");
    unregister_chrdev(device_major, "mi");
fail_chrdev:
    printk(KERN_ERR "unable to get mi device\n");
    CamClassDestroy(device_class);
fail_class:
    printk(KERN_ERR "fail create class\n");
    return err;
}

static void __exit core_module_exit(void)
{
    proc_remove(module_version_file);
    proc_remove(node);
    proc_remove(root);
    unregister_chrdev(device_major, "mi");
    CamClassDestroy(device_class);
}

module_init(core_module_init);
module_exit(core_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");
